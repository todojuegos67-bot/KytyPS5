#include "kernel/memory.h"
#include "local/fresh-memory.h"
#include "graphics/host_gpu/renderer/bufCensus.h"
#include "loader/systemContent.h"

#include "common/assert.h"
#include "common/proConfig.h"
#include "common/logging/log.h"
#include "common/stringUtils.h"
#include "common/threads.h"
#include "common/virtualMemory.h"
#include "graphics/guest_gpu/graphicsRun.h"
#include "graphics/host_gpu/renderer/renderContext.h"
#include "graphics/host_gpu/renderer/drawPipe.h"
#include "graphics/host_gpu/renderer/cache/texOffload.h"
#include "graphics/host_gpu/renderer/cache/bufSingle.h"
#include "graphics/host_gpu/ringNative.h"
#include "kernel/guestWait.h"
#include "kernel/pthread.h"
#include "libs/errno.h"
#include "libs/libs.h"

#include <algorithm>
#include <array>
#include <atomic>
#include <bit>
#include <cinttypes>
#include <chrono>
#include <cstddef>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <list>
#include <magic_enum.hpp>
#include <map>
#include <optional>
#include <memory>
#include <mutex>
#include <shared_mutex>
#include <string>
#include <thread>
#include <vector>

#if KYTY_PLATFORM == KYTY_PLATFORM_WINDOWS
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h> // IWYU pragma: keep
#ifndef MEM_RESERVE_PLACEHOLDER
#define MEM_RESERVE_PLACEHOLDER 0x00040000
#endif
#ifndef MEM_REPLACE_PLACEHOLDER
#define MEM_REPLACE_PLACEHOLDER 0x00004000
#endif
#ifndef MEM_PRESERVE_PLACEHOLDER
#define MEM_PRESERVE_PLACEHOLDER 0x00000002
#endif
#ifndef MEM_COALESCE_PLACEHOLDERS
#define MEM_COALESCE_PLACEHOLDERS 0x00000001
#endif
#elif KYTY_PLATFORM == KYTY_PLATFORM_LINUX
#include <cerrno>
#include <fcntl.h>
#include <sys/mman.h>
#include <sys/syscall.h>
#include <unistd.h>
#endif

namespace Libs::LibKernel::Memory {

namespace VirtualMemory = Common::VirtualMemory;

LIB_NAME("libkernel", "libkernel");

constexpr int PROT_CPU_READ  = 0x01;
constexpr int PROT_CPU_WRITE = 0x02;
constexpr int PROT_CPU_EXEC  = 0x04;
constexpr int PROT_GPU_READ  = 0x10;
constexpr int PROT_GPU_WRITE = 0x20;

enum class GpuAccessMode { NoAccess, Read, Write, ReadWrite };

constexpr uint64_t PAGE_TABLE_POOL_SIZE   = 4ull * 1024ull * 1024ull * 1024ull;
constexpr uint64_t PAGE_TABLE_GRANULARITY = 2ull * 1024ull * 1024ull;
constexpr int      PAGE_TABLE_POOL_ENTRIES =
    static_cast<int>(PAGE_TABLE_POOL_SIZE / PAGE_TABLE_GRANULARITY);
constexpr uint64_t DEFAULT_FLEXIBLE_MEMORY_SIZE = 1ull * 1024ull * 1024ull * 1024ull;

static uint64_t                      g_flexible_memory_size        = DEFAULT_FLEXIBLE_MEMORY_SIZE;
static bool                          g_flexible_memory_size_frozen = false;
static Graphics::RenderContext*       g_gpu_resources               = nullptr;

static Graphics::RenderContext& GetGpuResources() {
	EXIT_IF(g_gpu_resources == nullptr);
	return *g_gpu_resources;
}

static bool IsGpuAddressRange(uint64_t vaddr, uint64_t size) {
	return Graphics::GuestRange {vaddr, size}.Valid();
}

// Diagnostics: time this thread spent in the GPU side of maps and unmaps (MapCostSnapshot).
thread_local uint64_t t_gpu_map_ns = 0, t_gpu_unmap_ns = 0, t_gpu_unmaps = 0;
thread_local uint64_t t_lock_wait_ns = 0, t_replace_ns = 0, t_backing_ns = 0;
// Named steps of a direct map (MapCost::steps): can-map, query, physical map, find, publish,
// set physical memory type, set range memory type.
thread_local uint64_t t_step_ns[8] = {};
// KernelMunmap (MapCost::munmap_ns, unmap_steps).
thread_local uint64_t t_munmap_ns = 0, t_munmaps = 0;
thread_local uint64_t t_unmap_step_ns[6] = {};
// Partial unmaps of a Windows view (the rest of the view mapped again) and the page-tracker
// protection resync of those remapped parts.
thread_local uint64_t t_splits = 0, t_split_bytes = 0, t_split_ns = 0, t_resync_ns = 0;
// Host backing of a map: committing the backing section, mapping the view, protecting it.
thread_local uint64_t t_commit_ns = 0, t_commit_bytes = 0, t_mapview_ns = 0, t_mapviews = 0, t_view_protect_ns = 0;

static uint64_t CostNowNs() {
	return static_cast<uint64_t>(std::chrono::duration_cast<std::chrono::nanoseconds>(
	                                 std::chrono::steady_clock::now().time_since_epoch())
	                                 .count());
}

struct StepCost {
	int      step;
	uint64_t begin = CostNowNs();
	~StepCost() { t_step_ns[step] += CostNowNs() - begin; }
};

struct UnmapStepCost {
	int      step;
	uint64_t begin = CostNowNs();
	~UnmapStepCost() { t_unmap_step_ns[step] += CostNowNs() - begin; }
};

MapCost MapCostSnapshot() {
	MapCost cost {t_gpu_map_ns, t_gpu_unmap_ns, t_gpu_unmaps, t_lock_wait_ns, t_replace_ns, t_backing_ns};
	for (int i = 0; i < 8; i++) {
		cost.steps[i] = t_step_ns[i];
	}
	cost.commit_ns       = t_commit_ns;
	cost.commit_bytes    = t_commit_bytes;
	cost.mapview_ns      = t_mapview_ns;
	cost.mapviews        = t_mapviews;
	cost.view_protect_ns = t_view_protect_ns;
	cost.splits      = t_splits;
	cost.split_bytes = t_split_bytes;
	cost.split_ns    = t_split_ns;
	cost.resync_ns   = t_resync_ns;
	cost.munmap_ns = t_munmap_ns;
	cost.munmaps   = t_munmaps;
	for (int i = 0; i < 6; i++) {
		cost.unmap_steps[i] = t_unmap_step_ns[i];
	}
	return cost;
}

static void MapGpuRange(uint64_t vaddr, uint64_t size) {
	if (g_gpu_resources == nullptr || !IsGpuAddressRange(vaddr, size)) {
		return;
	}
	const auto begin = CostNowNs();
	GetGpuResources().MapMemory(vaddr, size);
	t_gpu_map_ns += CostNowNs() - begin;
}

void PrepareGpuUnmap(std::span<const std::pair<uint64_t, uint64_t>> ranges) {
	if (g_gpu_resources == nullptr || ranges.empty()) {
		return;
	}
	const auto begin = CostNowNs();
	g_gpu_resources->UnmapMemoryRanges(ranges);
	t_gpu_unmap_ns += CostNowNs() - begin;
}

static void UnmapGpuRange(uint64_t vaddr, uint64_t size) {
	if (g_gpu_resources == nullptr || !IsGpuAddressRange(vaddr, size)) {
		return;
	}
	const auto begin = CostNowNs();
	GetGpuResources().UnmapMemory(vaddr, size);
	t_gpu_unmap_ns += CostNowNs() - begin;
	t_gpu_unmaps++;
}

// KYTY_REMAP_TRACKER_PROTECTION=0 turns it off: after a range's host protection was replaced
// behind the page tracker (the neighbours of a partly unmapped Windows view mapped again with the
// view's access, views an unmap rolled back, a guest mprotect that allows writes), its watched
// pages get the tracker's protection back. Without it CPU writes to still-tracked buffers there
// stopped faulting and the GPU kept using stale bytes. From Jetsku d0111331 (chenxiao07
// 3f3825158 / e6dfd8e6b).
static bool RemapTrackerProtectionEnabled() {
	static const bool enabled = [] {
		const auto* value = std::getenv("KYTY_REMAP_TRACKER_PROTECTION");
		return value == nullptr || !(value[0] == '0' && value[1] == '\0');
	}();
	return enabled;
}

static void ResyncGpuRangeProtection(uint64_t vaddr, uint64_t size) {
	if (g_gpu_resources == nullptr || !IsGpuAddressRange(vaddr, size) ||
	    !RemapTrackerProtectionEnabled()) {
		return;
	}
	static std::atomic<uint32_t> logged {0};
	if (logged.fetch_add(1, std::memory_order_relaxed) < 8) {
		LOGF("Remap protection: resync 0x%016" PRIx64 " size 0x%" PRIx64 " (first 8 logged)\n", vaddr,
		     size);
	}
	GetGpuResources().ResyncHostProtection(vaddr, size);
}

static void TexOffloadTouch(uint64_t vaddr, uint64_t size, bool write);

static void ForgetGpuProtectionFaults(uint64_t vaddr, uint64_t size) {
	// [tex-offload]: a guest protection change replaces the host protection of the range (a page left
	// readable would show dropped bytes): its textures come back first.
	TexOffloadTouch(vaddr, size, true);
	if (g_gpu_resources != nullptr && IsGpuAddressRange(vaddr, size)) {
		g_gpu_resources->ForgetProtectionFaults(vaddr, size);
	}
}

static bool DecodeMemoryProtection(int prot, VirtualMemory::Mode* mode, GpuAccessMode* gpu_mode) {
	EXIT_IF(mode == nullptr);
	EXIT_IF(gpu_mode == nullptr);

	bool cpu_read  = (prot & PROT_CPU_READ) != 0;
	bool cpu_write = (prot & PROT_CPU_WRITE) != 0;
	bool cpu_exec  = (prot & PROT_CPU_EXEC) != 0;
	bool gpu_read  = (prot & PROT_GPU_READ) != 0;
	bool gpu_write = (prot & PROT_GPU_WRITE) != 0;

	if ((prot &
	     (PROT_CPU_READ | PROT_CPU_WRITE | PROT_CPU_EXEC | PROT_GPU_READ | PROT_GPU_WRITE)) == 0 &&
	    prot != 0) {
		return false;
	}

	if (gpu_read && gpu_write) {
		*gpu_mode = GpuAccessMode::ReadWrite;
	} else if (gpu_read) {
		*gpu_mode = GpuAccessMode::Read;
	} else if (gpu_write) {
		*gpu_mode = GpuAccessMode::Write;
	} else {
		*gpu_mode = GpuAccessMode::NoAccess;
	}

	bool host_read  = cpu_read || gpu_read;
	bool host_write = cpu_write || gpu_write;

	if (host_write) {
		host_read = true;
	}

	*mode = VirtualMemory::Mode::NoAccess;
	if (cpu_exec) {
		*mode = (host_write ? VirtualMemory::Mode::ExecuteReadWrite
		                    : (host_read ? VirtualMemory::Mode::ExecuteRead
		                                 : VirtualMemory::Mode::Execute));
	} else if (host_write) {
		*mode = VirtualMemory::Mode::ReadWrite;
	} else if (host_read) {
		*mode = VirtualMemory::Mode::Read;
	}

	return true;
}

static void CopyVirtualRangeName(char* dst, const char* name) {
	EXIT_IF(dst == nullptr);

	std::memset(dst, 0, KERNEL_MAXIMUM_NAME_LENGTH);

	if (name != nullptr) {
		std::strncpy(dst, name, KERNEL_MAXIMUM_NAME_LENGTH - 1);
	}
}

static bool VirtualRangesOverlap(uint64_t left_start, uint64_t left_size, uint64_t right_start,
                                 uint64_t right_size) {
	if (left_size == 0 || right_size == 0) {
		return false;
	}

	auto left_end = (UINT64_MAX - left_start < left_size ? UINT64_MAX : left_start + left_size);
	auto right_end =
	    (UINT64_MAX - right_start < right_size ? UINT64_MAX : right_start + right_size);

	return left_start < right_end && right_start < left_end;
}

// KYTY_MEMLOCK_LOG=<ms> also reports long holds of, and waits for, the address-space and backing
// store mutexes ([mem-mutex] lines), naming the threads.
static uint32_t MemLockLogMs();
static const char* CurrentThreadLabel() {
	thread_local std::string label = [] {
		char name[64] = "host";
		if (auto self = Libs::LibKernel::PthreadSelfOrNull(); self != nullptr) {
			if (Libs::LibKernel::PthreadGetname(self, name) != 0) {
				std::snprintf(name, sizeof(name), "guest");
			}
			return std::string(name);
		}
#if KYTY_PLATFORM == KYTY_PLATFORM_WINDOWS
		PWSTR description = nullptr;
		if (SUCCEEDED(GetThreadDescription(GetCurrentThread(), &description)) && description != nullptr) {
			char utf8[64] = {};
			WideCharToMultiByte(CP_UTF8, 0, description, -1, utf8, sizeof(utf8) - 1, nullptr, nullptr);
			LocalFree(description);
			if (utf8[0] != 0) {
				return std::string("host ") + utf8;
			}
		}
		std::snprintf(name, sizeof(name), "host %lu", static_cast<unsigned long>(GetCurrentThreadId()));
#endif
		return std::string(name);
	}();
	return label.c_str();
}
static std::atomic<uint32_t> g_mem_mutex_lines {0};

class DiagMutex {
public:
	explicit DiagMutex(const char* name): m_name(name) {}
	void lock() {
		const auto limit = MemLockLogMs();
		if (limit == 0) {
			m_mutex.lock();
			return;
		}
		if (!m_mutex.try_lock()) {
			const char* holder       = m_holder.load(std::memory_order_relaxed);
			const char* holder_where = m_where_shared.load(std::memory_order_relaxed);
			const auto  begin        = CostNowNs();
			m_mutex.lock();
			const auto waited = CostNowNs() - begin;
			if (waited >= uint64_t {limit} * 1000000u && g_mem_mutex_lines.fetch_add(1) < 256u) {
				const char* shared = m_last_shared.load(std::memory_order_relaxed);
				std::fprintf(stderr, "[mem-mutex] %s: %s waited %.1f ms (held by %s in %s)\n", m_name,
				             CurrentThreadLabel(), static_cast<double>(waited) / 1e6,
				             holder != nullptr ? holder : (shared != nullptr ? shared : "?"),
				             holder_where != nullptr ? holder_where : (holder == nullptr ? "shared" : "?"));
			}
		}
		Acquired();
	}
	bool try_lock() {
		if (!m_mutex.try_lock()) {
			return false;
		}
		if (MemLockLogMs() != 0) {
			Acquired();
		}
		return true;
	}
	void unlock() {
		if (const auto limit = MemLockLogMs(); limit != 0 && m_since != 0) {
			const auto held = CostNowNs() - m_since;
			m_since         = 0;
			m_holder.store(nullptr, std::memory_order_relaxed);
			const char* where = m_where != nullptr ? m_where : "?";
			m_where           = nullptr;
			m_where_shared.store(nullptr, std::memory_order_relaxed);
			if (held >= uint64_t {limit} * 1000000u && g_mem_mutex_lines.fetch_add(1) < 256u) {
				std::fprintf(stderr, "[mem-mutex] %s: %s held it %.1f ms in %s\n", m_name, CurrentThreadLabel(),
				             static_cast<double>(held) / 1e6, where);
			}
		}
		m_mutex.unlock();
	}
	// Shared holders only read the lock's tables (the page tracker's protection changes: the
	// tracker orders those itself, per region). Exclusive holders still wait for every shared one.
	void lock_shared() {
		const auto limit = MemLockLogMs();
		if (limit == 0) {
			m_mutex.lock_shared();
			return;
		}
		if (!m_mutex.try_lock_shared()) {
			const char* holder       = m_holder.load(std::memory_order_relaxed);
			const char* holder_where = m_where_shared.load(std::memory_order_relaxed);
			const auto  begin        = CostNowNs();
			m_mutex.lock_shared();
			const auto waited = CostNowNs() - begin;
			if (waited >= uint64_t {limit} * 1000000u && g_mem_mutex_lines.fetch_add(1) < 256u) {
				std::fprintf(stderr, "[mem-mutex] %s: %s waited %.1f ms shared (held by %s in %s)\n", m_name,
				             CurrentThreadLabel(), static_cast<double>(waited) / 1e6, holder != nullptr ? holder : "?",
				             holder_where != nullptr ? holder_where : "?");
			}
		}
		m_last_shared.store(CurrentThreadLabel(), std::memory_order_relaxed);
	}
	void unlock_shared() { m_mutex.unlock_shared(); }
	void SetWhere(const char* where) {
		if (m_since != 0) {
			m_where = where;
			m_where_shared.store(where, std::memory_order_relaxed);
		}
	}

private:
	void Acquired() {
		m_since = CostNowNs();
		m_holder.store(CurrentThreadLabel(), std::memory_order_relaxed);
	}
	std::shared_mutex        m_mutex;
	const char*              m_name;
	uint64_t                 m_since = 0;
	const char*              m_where = nullptr;
	std::atomic<const char*> m_holder {nullptr};
	std::atomic<const char*> m_where_shared {nullptr};
	std::atomic<const char*> m_last_shared {nullptr};
};

// KYTY_ADDRESS_SPACE_SHARED=0: the page tracker's protection changes take the address-space lock
// exclusively again (before v49 they did; shared lets them run beside each other and beside the
// address-space queries, while maps, unmaps and guest mprotect still wait for them).
static bool AddressSpaceSharedProtect() {
	static const bool on = [] {
		const char* value = std::getenv("KYTY_ADDRESS_SPACE_SHARED");
		return value == nullptr || value[0] != '0';
	}();
	return on;
}

class DiagSharedLockGuard {
public:
	DiagSharedLockGuard(DiagMutex& mutex, const char* where): m_mutex(mutex), m_shared(AddressSpaceSharedProtect()) {
		if (m_shared) {
			m_mutex.lock_shared();
		} else {
			m_mutex.lock();
			m_mutex.SetWhere(where);
		}
	}
	~DiagSharedLockGuard() {
		if (m_shared) {
			m_mutex.unlock_shared();
		} else {
			m_mutex.unlock();
		}
	}
	DiagSharedLockGuard(const DiagSharedLockGuard&)            = delete;
	DiagSharedLockGuard& operator=(const DiagSharedLockGuard&) = delete;

private:
	DiagMutex& m_mutex;
	bool       m_shared;
};

class DiagLockGuard {
public:
	DiagLockGuard(DiagMutex& mutex, const char* where): m_mutex(mutex) {
		m_mutex.lock();
		m_mutex.SetWhere(where);
	}
	~DiagLockGuard() { m_mutex.unlock(); }
	DiagLockGuard(const DiagLockGuard&)            = delete;
	DiagLockGuard& operator=(const DiagLockGuard&) = delete;

private:
	DiagMutex& m_mutex;
};

#if defined(KYTY_VIRTUAL_MEMORY_ALLOCATION_TESTS)
static uint32_t        g_test_backing_store_unmaps_before_failure = UINT32_MAX;
static callback_func_t g_test_before_backing_map                   = nullptr;
#endif

#include "memoryAddressSpace.inc"

enum class VirtualRangeType {
	Reserved,
	PoolReserved,
	Direct,
	Flexible,
	Pooled,
	Stack,
	Code,
	Runtime,
};

static bool IsReservedRangeType(VirtualRangeType type) {
	return type == VirtualRangeType::Reserved || type == VirtualRangeType::PoolReserved;
}

static bool IsPooledRangeType(VirtualRangeType type) {
	return type == VirtualRangeType::Pooled || type == VirtualRangeType::PoolReserved;
}

static bool IsCommittedRangeType(VirtualRangeType type) {
	return !IsReservedRangeType(type);
}

static bool IsPrivateCommittedRangeType(VirtualRangeType type) {
	return type == VirtualRangeType::Stack || type == VirtualRangeType::Code ||
	       type == VirtualRangeType::Runtime;
}

#if defined(KYTY_VIRTUAL_MEMORY_ALLOCATION_TESTS)
static bool g_test_fail_next_range_replace = false;
#endif

// Crash diagnostics: the last guest mapping changes (DescribeUnhandledFault prints those that
// touch the faulting address).
struct RangeHistoryEntry {
	uint64_t start = 0;
	uint64_t size  = 0;
	uint64_t micros = 0;
	uint32_t thread = 0;
	char     op     = 0; // 'A' add, 'R' remove, 'S' replace span, 'P' protect
	int      type   = 0;
	int      protection = 0;
};
static std::array<RangeHistoryEntry, 4096> g_range_history {};
static std::atomic<uint64_t>                g_range_history_next {0};

static uint32_t RangeHistoryThread() {
#if KYTY_PLATFORM == KYTY_PLATFORM_WINDOWS
	return static_cast<uint32_t>(GetCurrentThreadId());
#else
	return 0;
#endif
}

static uint64_t RangeHistoryMicros() {
	static const auto start = std::chrono::steady_clock::now();
	return static_cast<uint64_t>(std::chrono::duration_cast<std::chrono::microseconds>(
	                                 std::chrono::steady_clock::now() - start)
	                                 .count());
}

// Extended memory (AMM's range) has a ring of its own: other mappings cycle the shared one fast.
static std::array<RangeHistoryEntry, 16384> g_extended_history {};
static std::atomic<uint64_t>                 g_extended_history_next {0};

static void RecordRangeChange(char op, uint64_t start, uint64_t size, int type, int protection) {
	const RangeHistoryEntry value {start, size, RangeHistoryMicros(), RangeHistoryThread(), op, type,
	                               protection};
	const auto index = g_range_history_next.fetch_add(1, std::memory_order_relaxed);
	g_range_history[index % g_range_history.size()] = value;
	if (start + size > kExtendedMemoryBase && start < kExtendedMemoryBase + kExtendedMemorySize) {
		const auto ext = g_extended_history_next.fetch_add(1, std::memory_order_relaxed);
		g_extended_history[ext % g_extended_history.size()] = value;
	}
}

class VirtualRanges {
public:
	struct Range {
		uint64_t         start          = 0;
		uint64_t         size           = 0;
		uint64_t         offset         = 0;
		int              protection     = 0;
		int              memory_type    = 0;
		VirtualRangeType type           = VirtualRangeType::Reserved;
		bool             disallow_merge = false;
		char             name[KERNEL_MAXIMUM_NAME_LENGTH];
	};

	// The ranges are kept in an ordered map: the game streams by mapping and unmapping memory
	// hundreds of times a second, and direct ranges never merge, so there are tens of thousands of
	// them. Each change used to copy the whole vector (and sort it to merge), ~0.1 ms a change and
	// ~0.35 ms an AMM map; a batch of 63 maps took 25 ms and later maps queued behind it long
	// enough for the game to write into memory not mapped yet (Wolverine's render thread crash).

	bool Add(uint64_t start, uint64_t size, uint64_t offset, int protection, int memory_type,
	         VirtualRangeType type, const char* name, bool disallow_merge = false) {
		DiagLockGuard lock(m_mutex, __func__);
		RecordRangeChange('A', start, size, static_cast<int>(type), protection);
		m_generation.fetch_add(1, std::memory_order_acq_rel);
		BumpCoverageUnlocked(start, size);

		if (start == 0 || size == 0) {
			return false;
		}
		if (FindOverlap(start, size) != nullptr) {
			return false;
		}

		Range r {};
		r.start          = start;
		r.size           = size;
		r.offset         = offset;
		r.protection     = protection;
		r.memory_type    = memory_type;
		r.type           = type;
		r.disallow_merge = disallow_merge;
		CopyVirtualRangeName(r.name, name);
		MergeAroundUnlocked(m_ranges.emplace(start, r).first);
		UpdateSpansUnlocked(start, size);
		return true;
	}

	bool Remove(uint64_t start, uint64_t size) {
		DiagLockGuard lock(m_mutex, __func__);
		RecordRangeChange('R', start, size, 0, 0);
		m_generation.fetch_add(1, std::memory_order_acq_rel);
		BumpCoverageUnlocked(start, size);

		if (const auto it = m_ranges.find(start); it != m_ranges.end() && it->second.size == size) {
			m_ranges.erase(it);
			UpdateSpansUnlocked(start, size);
			return true;
		}
		const bool removed = RemoveUnlocked(start, size);
		UpdateSpansUnlocked(start, size);
		return removed;
	}

	bool HasOverlap(uint64_t start, uint64_t size) {
		DiagLockGuard lock(m_mutex, __func__);

		return FindOverlap(start, size) != nullptr;
	}

	bool QueryOverlap(uint64_t start, uint64_t size, Range* out) {
		EXIT_IF(out == nullptr);
		DiagLockGuard lock(m_mutex, __func__);

		const auto* overlap = FindOverlap(start, size);
		if (overlap == nullptr) {
			return false;
		}
		*out = *overlap;
		return true;
	}

	bool ReleaseReserved(uint64_t start, uint64_t size) {
		DiagLockGuard lock(m_mutex, __func__);
		m_generation.fetch_add(1, std::memory_order_acq_rel);
		BumpCoverageUnlocked(start, size);

		if (const auto it = m_ranges.find(start); it != m_ranges.end() &&
		                                          it->second.size == size &&
		                                          IsReservedRangeType(it->second.type)) {
			m_ranges.erase(it);
		}
		return true;
	}

	bool ReplaceSpan(uint64_t start, uint64_t size, VirtualRangeType expected_type,
	                 uint64_t offset, int protection, int memory_type, VirtualRangeType type,
	                 const char* name, bool disallow_merge = false) {
		DiagLockGuard lock(m_mutex, __func__);
		RecordRangeChange('S', start, size, static_cast<int>(type), protection);
		m_generation.fetch_add(1, std::memory_order_acq_rel);
		BumpCoverageUnlocked(start, size);

		if (start == 0 || size == 0 || size > UINT64_MAX - start) {
			return false;
		}

		auto       current = start;
		const auto end     = start + size;
		while (current < end) {
			const auto it = Containing(current);
			if (it == m_ranges.end() || it->second.type != expected_type) {
				return false;
			}
			current = std::min(end, End(it->second.start, it->second.size));
		}

#if defined(KYTY_VIRTUAL_MEMORY_ALLOCATION_TESTS)
		if (g_test_fail_next_range_replace) {
			g_test_fail_next_range_replace = false;
			return false;
		}
#endif
		Range replacement {};
		replacement.start          = start;
		replacement.size           = size;
		replacement.offset         = offset;
		replacement.protection     = protection;
		replacement.memory_type    = memory_type;
		replacement.type           = type;
		replacement.disallow_merge = disallow_merge;
		CopyVirtualRangeName(replacement.name, name);
		RemoveUnlocked(start, size);
		MergeAroundUnlocked(m_ranges.emplace(start, replacement).first);
		UpdateSpansUnlocked(start, size);
		return true;
	}

	void Rename(uint64_t start, uint64_t size, const char* name) {
		DiagLockGuard lock(m_mutex, __func__);
		m_generation.fetch_add(1, std::memory_order_acq_rel);

		if (const auto it = m_ranges.find(start); it != m_ranges.end() && it->second.size == size) {
			CopyVirtualRangeName(it->second.name, name);
			MergeAroundUnlocked(it);
			return;
		}
		EditUnlocked(start, size, [name](Range* r) { CopyVirtualRangeName(r->name, name); });
	}

	void Protect(uint64_t start, uint64_t size, int protection) {
		DiagLockGuard lock(m_mutex, __func__);
		RecordRangeChange('P', start, size, 0, protection);
		m_generation.fetch_add(1, std::memory_order_acq_rel);

		EditUnlocked(start, size, [protection](Range* r) { r->protection = protection; });
	}

	void SetMemoryType(uint64_t start, uint64_t size, int memory_type) {
		DiagLockGuard lock(m_mutex, __func__);
		m_generation.fetch_add(1, std::memory_order_acq_rel);

		EditUnlocked(start, size, [memory_type](Range* r) { r->memory_type = memory_type; });
	}

	bool Query(uint64_t addr, int flags, Range* out) {
		EXIT_IF(out == nullptr);

		DiagLockGuard lock(m_mutex, __func__);

		auto next = m_ranges.upper_bound(addr);
		if (next != m_ranges.begin()) {
			auto current = std::prev(next);
			if (addr < End(current->second.start, current->second.size)) {
				*out = current->second;
				return true;
			}
		}
		if (flags != 1 || next == m_ranges.end()) {
			return false;
		}

		*out = next->second;
		return true;
	}

	bool QuerySpan(uint64_t start, uint64_t size, std::vector<Range>* out) {
		EXIT_IF(out == nullptr);

		DiagLockGuard lock(m_mutex, __func__);
		out->clear();
		if (start == 0 || size == 0 || size > UINT64_MAX - start) {
			return false;
		}

		const auto end     = start + size;
		auto       current = start;
		auto       it      = m_ranges.upper_bound(start);
		if (it != m_ranges.begin()) {
			--it;
		}
		for (; it != m_ranges.end(); ++it) {
			const auto& range     = it->second;
			const auto  range_end = End(range.start, range.size);
			if (range_end <= current) {
				continue;
			}
			if (range.start > current) {
				break;
			}

			Range part = range;
			part.start = current;
			part.size  = std::min(end, range_end) - current;
			if (part.type == VirtualRangeType::Direct) {
				part.offset += current - range.start;
			}
			out->push_back(part);
			current += part.size;
			if (current == end) {
				return true;
			}
		}

		out->clear();
		return false;
	}

	[[nodiscard]] uint64_t Generation() const noexcept {
		return m_generation.load(std::memory_order_acquire);
	}

	// Bumped only by the changes that can change which bytes are committed (add, remove,
	// replace, release); protection, name and memory type changes leave it.
	[[nodiscard]] uint64_t CoverageGeneration() const noexcept {
		return m_coverage_generation.load(std::memory_order_acquire);
	}

	// The game maps and unmaps memory hundreds of times a second, almost never under the buffer
	// a draw binds; every such change used to void every remembered TryClampRangeSize answer, and
	// each miss rebuilt the merged spans of tens of thousands of ranges: 24-26 % of the GPU
	// thread in Mac's 10-26 play (FindBacking/TryClampRangeSize in the KYTY_SAMPLE profile).
	// Each change is kept in a ring (generation, start, end), its generation written last; an
	// entry overwritten or not yet written makes the walk report failure.
	// Calls f(start, end) for each coverage change in (from, to]; false when one is not in the
	// ring any more (or not written yet), and the caller must assume everything changed.
	template <typename F>
	bool ForEachCoverageChange(uint64_t from, uint64_t to, F&& f) const {
		if (to < from || to - from >= kCoverageRing) {
			return false;
		}
		for (uint64_t generation = from + 1; generation <= to; generation++) {
			const auto& entry = m_coverage_ring[generation % kCoverageRing];
			if (entry.generation.load(std::memory_order_acquire) != generation) {
				return false;
			}
			const auto change_start = entry.start.load(std::memory_order_relaxed);
			const auto change_end   = entry.end.load(std::memory_order_relaxed);
			std::atomic_thread_fence(std::memory_order_acquire);
			if (entry.generation.load(std::memory_order_relaxed) != generation) {
				return false;
			}
			f(change_start, change_end);
		}
		return true;
	}

	uint64_t ClampRangeSize(uint64_t virtual_addr, uint64_t size) {
		DiagLockGuard lock(m_mutex, __func__);

		if (virtual_addr == 0 || size == 0 || size > UINT64_MAX - virtual_addr) {
			return 0;
		}
		// Committed bytes as merged spans, rebuilt after coverage changed: a heap-wide descriptor
		// spans thousands of mappings, and while the game streams (it maps memory hundreds of
		// times a second) the per-thread answers of TryClampRangeSize keep missing, so the walk
		// below ran under the lock at ~4 us a call (the helicopter cut, 2026-10-09).
		// KYTY_CLAMP_SPANS=0 walks the ranges as before.
		static const bool spans = [] {
			const char* value = std::getenv("KYTY_CLAMP_SPANS");
			return value == nullptr || value[0] != '0';
		}();
		if (spans && IncrementalSpans()) {
			return SpanClampUnlocked(virtual_addr, size);
		}
		if (spans) {
			const auto generation = m_coverage_generation.load(std::memory_order_relaxed);
			if (m_spans_generation != generation) {
				RebuildSpansUnlocked();
				m_spans_generation = generation;
			}
			auto span = std::upper_bound(
			    m_spans.begin(), m_spans.end(), virtual_addr,
			    [](uint64_t value, const Span& candidate) { return value < candidate.start; });
			if (span == m_spans.begin()) {
				return 0;
			}
			--span;
			return virtual_addr < span->end ? std::min(size, span->end - virtual_addr) : 0;
		}

		auto vma = m_ranges.upper_bound(virtual_addr);
		if (vma == m_ranges.begin()) {
			return 0;
		}
		--vma;

		const auto vma_end = End(vma->second.start, vma->second.size);
		if (virtual_addr < vma->second.start || virtual_addr >= vma_end ||
		    !IsCommittedRangeType(vma->second.type)) {
			return 0;
		}

		uint64_t clamped_size = std::min(size, vma_end - virtual_addr);
		uint64_t expected     = virtual_addr + clamped_size;
		++vma;

		while (vma != m_ranges.end() && vma->second.start == expected &&
		       IsCommittedRangeType(vma->second.type) && clamped_size < size) {
			const auto chunk = std::min(size - clamped_size, vma->second.size);
			clamped_size += chunk;
			expected += chunk;
			++vma;
		}

		return clamped_size;
	}

	// ClampRangeSize over the merged spans without the lock: each thread keeps a copy of the spans,
	// refreshed when committed coverage changes (the game maps memory hundreds of times a second,
	// so per-call answers kept missing into the locked walk; one copy per change is cheaper).
	uint64_t ClampRangeSizeSnapshot(uint64_t virtual_addr, uint64_t size) {
		if (virtual_addr == 0 || size == 0 || size > UINT64_MAX - virtual_addr) {
			return 0;
		}
		// The spans kept up to date change by change: one locked lookup, no copy (the copy, and
		// the rebuild of every span after each of the game's hundreds of map calls a second, were
		// most of what was left of TryClampRangeSize, ~10 % of the GPU thread, 10-26 06:04).
		if (IncrementalSpans()) {
			DiagLockGuard lock(m_mutex, __func__);
			return SpanClampUnlocked(virtual_addr, size);
		}
		thread_local std::vector<Span> local;
		thread_local uint64_t          local_generation = 0;
		if (local_generation != m_coverage_generation.load(std::memory_order_acquire)) {
			DiagLockGuard lock(m_mutex, __func__);
			const auto        generation = m_coverage_generation.load(std::memory_order_relaxed);
			if (m_spans_generation != generation) {
				RebuildSpansUnlocked();
				m_spans_generation = generation;
			}
			local            = m_spans;
			local_generation = generation;
		}
		auto span = std::upper_bound(
		    local.begin(), local.end(), virtual_addr,
		    [](uint64_t value, const Span& candidate) { return value < candidate.start; });
		if (span == local.begin()) {
			return 0;
		}
		--span;
		return virtual_addr < span->end ? std::min(size, span->end - virtual_addr) : 0;
	}

	uint64_t CountPageTableEntries(bool gpu) {
		DiagLockGuard lock(m_mutex, __func__);

		uint64_t used = 0;
		for (const auto& [key, r]: m_ranges) {
			if (!IsCommittedRangeType(r.type) || r.size == 0) {
				continue;
			}

			const bool has_cpu_access =
			    (r.protection & (PROT_CPU_READ | PROT_CPU_WRITE | PROT_CPU_EXEC)) != 0;
			const bool has_gpu_access = (r.protection & (PROT_GPU_READ | PROT_GPU_WRITE)) != 0;
			if (gpu ? !has_gpu_access : !has_cpu_access) {
				continue;
			}

			const auto end         = End(r.start, r.size);
			const auto first_entry = r.start / PAGE_TABLE_GRANULARITY;
			const auto last_entry  = (end - 1) / PAGE_TABLE_GRANULARITY;
			used += last_entry - first_entry + 1;
		}

		return used;
	}

private:
	using RangeMap = std::map<uint64_t, Range>;

	static uint64_t End(uint64_t start, uint64_t size) {
		return (UINT64_MAX - start < size ? UINT64_MAX : start + size);
	}

	// Maximal runs of adjacent committed ranges, as ClampRangeSize's walk joins them.
	struct Span {
		uint64_t start = 0;
		uint64_t end   = 0;
	};
	void RebuildSpansUnlocked() {
		m_spans.clear();
		for (const auto& [key, r]: m_ranges) {
			if (!IsCommittedRangeType(r.type) || r.size == 0) {
				continue;
			}
			const auto end = End(r.start, r.size);
			if (!m_spans.empty() && m_spans.back().end == r.start) {
				m_spans.back().end = end;
			} else {
				m_spans.push_back({r.start, end});
			}
		}
	}

	// KYTY_CLAMP_INCREMENTAL=0: rebuild every span after each coverage change, as before.
	static bool IncrementalSpans() {
		static const bool enabled = [] {
			const char* value = std::getenv("KYTY_CLAMP_INCREMENTAL");
			return value == nullptr || value[0] != '0';
		}();
		return enabled;
	}

	// The committed coverage as maximal spans (start -> end), the same spans RebuildSpansUnlocked
	// makes, but kept up to date by each change instead of rebuilt from every range: a change of
	// [start, end) only changes which points inside it are committed, so the spans that overlap
	// it are cut back to its edges, its committed pieces are inserted, and the pieces join the
	// spans that touch them. Built on the first query.
	std::map<uint64_t, uint64_t> m_span_map;
	bool                         m_span_map_valid = false;

	void BuildSpanMapUnlocked() {
		m_span_map.clear();
		RebuildSpansUnlocked();
		for (const auto& span: m_spans) {
			m_span_map.emplace_hint(m_span_map.end(), span.start, span.end);
		}
		m_spans.clear();
		m_spans_generation = 0;
		m_span_map_valid   = true;
	}

	void InsertSpanPieceUnlocked(uint64_t start, uint64_t end) {
		auto next = m_span_map.lower_bound(start);
		if (next != m_span_map.begin()) {
			auto previous = std::prev(next);
			if (previous->second == start) {
				start = previous->first;
				m_span_map.erase(previous);
			}
		}
		if (next != m_span_map.end() && next->first == end) {
			end = next->second;
			m_span_map.erase(next);
		}
		m_span_map.emplace(start, end);
	}

	void UpdateSpansUnlocked(uint64_t start, uint64_t size) {
		if (!m_span_map_valid || size == 0) {
			return;
		}
		const auto end = End(start, size);
		// Cut the spans overlapping [start, end) back to its edges.
		auto span = m_span_map.upper_bound(start);
		if (span != m_span_map.begin()) {
			auto previous = std::prev(span);
			if (previous->second > start) {
				span = previous;
			}
		}
		std::array<std::pair<uint64_t, uint64_t>, 2> kept {};
		size_t                                       kept_count = 0;
		while (span != m_span_map.end() && span->first < end) {
			if (span->first < start) {
				kept[kept_count++] = {span->first, start};
			}
			if (span->second > end) {
				kept[kept_count++] = {end, span->second};
			}
			span = m_span_map.erase(span);
		}
		for (size_t i = 0; i < kept_count; i++) {
			m_span_map.emplace(kept[i].first, kept[i].second);
		}
		// Insert the committed pieces of [start, end).
		auto range = m_ranges.upper_bound(start);
		if (range != m_ranges.begin()) {
			auto previous = std::prev(range);
			if (End(previous->second.start, previous->second.size) > start) {
				range = previous;
			}
		}
		for (; range != m_ranges.end() && range->first < end; ++range) {
			const auto& r = range->second;
			if (!IsCommittedRangeType(r.type) || r.size == 0) {
				continue;
			}
			const auto piece_start = std::max(start, r.start);
			const auto piece_end   = std::min(end, End(r.start, r.size));
			if (piece_start < piece_end) {
				InsertSpanPieceUnlocked(piece_start, piece_end);
			}
		}
	}

	uint64_t SpanClampUnlocked(uint64_t virtual_addr, uint64_t size) {
		if (!m_span_map_valid) {
			BuildSpanMapUnlocked();
		}
		auto span = m_span_map.upper_bound(virtual_addr);
		if (span == m_span_map.begin()) {
			return 0;
		}
		--span;
		return virtual_addr < span->second ? std::min(size, span->second - virtual_addr) : 0;
	}

	static bool SameMergeKey(const Range& left, const Range& right) {
		if (left.disallow_merge || right.disallow_merge || left.type == VirtualRangeType::Direct ||
		    right.type == VirtualRangeType::Direct) {
			return false;
		}

		return left.type == right.type && left.protection == right.protection &&
		       left.memory_type == right.memory_type &&
		       std::strncmp(left.name, right.name, KERNEL_MAXIMUM_NAME_LENGTH) == 0;
	}

	// The range containing addr, or end().
	RangeMap::iterator Containing(uint64_t addr) {
		auto it = m_ranges.upper_bound(addr);
		if (it == m_ranges.begin()) {
			return m_ranges.end();
		}
		--it;
		return addr < End(it->second.start, it->second.size) ? it : m_ranges.end();
	}

	// Splits the range containing addr in two at addr (when addr is strictly inside it).
	void SplitAt(uint64_t addr) {
		const auto it = Containing(addr);
		if (it == m_ranges.end() || it->second.start == addr) {
			return;
		}
		auto&      left      = it->second;
		const auto left_end  = End(left.start, left.size);
		Range      right     = left;
		right.start          = addr;
		right.size           = left_end - addr;
		if (right.type == VirtualRangeType::Direct) {
			right.offset += addr - left.start;
		}
		left.size = addr - left.start;
		m_ranges.emplace_hint(std::next(it), addr, right);
	}

	// Merges the range at `it` with its mergeable neighbours.
	void MergeAroundUnlocked(RangeMap::iterator it) {
		if (it == m_ranges.end()) {
			return;
		}
		if (it != m_ranges.begin()) {
			auto previous = std::prev(it);
			if (End(previous->second.start, previous->second.size) == it->second.start &&
			    SameMergeKey(previous->second, it->second)) {
				previous->second.size += it->second.size;
				m_ranges.erase(it);
				it = previous;
			}
		}
		for (auto next = std::next(it); next != m_ranges.end(); next = std::next(it)) {
			if (End(it->second.start, it->second.size) != next->second.start ||
			    !SameMergeKey(it->second, next->second)) {
				break;
			}
			it->second.size += next->second.size;
			m_ranges.erase(next);
		}
	}

	template <typename EditFunc>
	void EditUnlocked(uint64_t start, uint64_t size, EditFunc edit) {
		if (size == 0) {
			return;
		}
		const auto end = End(start, size);
		SplitAt(start);
		SplitAt(end);
		std::vector<uint64_t> edited;
		for (auto it = m_ranges.lower_bound(start); it != m_ranges.end() && it->first < end; ++it) {
			edit(&it->second);
			edited.push_back(it->first);
		}
		// Merge each edited range with its neighbours (and the pieces the splits left).
		if (!edited.empty()) {
			if (auto it = m_ranges.lower_bound(start); it != m_ranges.begin()) {
				MergeAroundUnlocked(std::prev(it));
			}
		}
		for (const auto key: edited) {
			if (const auto it = m_ranges.find(key); it != m_ranges.end()) {
				MergeAroundUnlocked(it);
			}
		}
	}

	bool RemoveUnlocked(uint64_t start, uint64_t size) {
		if (size == 0) {
			return false;
		}
		const auto end = End(start, size);
		SplitAt(start);
		SplitAt(end);
		auto first = m_ranges.lower_bound(start);
		auto last  = first;
		while (last != m_ranges.end() && last->first < end) {
			++last;
		}
		const bool removed = first != last;
		m_ranges.erase(first, last);
		return removed;
	}

	Range* FindOverlap(uint64_t start, uint64_t size) {
		auto position = m_ranges.lower_bound(start);
		if (position != m_ranges.end() &&
		    VirtualRangesOverlap(start, size, position->second.start, position->second.size)) {
			return &position->second;
		}
		if (position != m_ranges.begin()) {
			auto previous = std::prev(position);
			if (VirtualRangesOverlap(start, size, previous->second.start, previous->second.size)) {
				return &previous->second;
			}
		}
		return nullptr;
	}

	RangeMap      m_ranges;
	DiagMutex m_mutex {"range table"};
	// Bumped by every change of the ranges.
	std::atomic<uint64_t> m_generation {1};
	// Bumped by the changes of committed coverage (CoverageGeneration): TryClampRangeSize's
	// per-thread answers and m_spans are valid while it is unchanged.
	std::atomic<uint64_t> m_coverage_generation {1};
	// The last kCoverageRing coverage changes (CoverageUnchangedSince); written under m_mutex.
	static constexpr uint64_t kCoverageRing = 4096;
	struct CoverageChange {
		std::atomic<uint64_t> generation {0};
		std::atomic<uint64_t> start {0};
		std::atomic<uint64_t> end {0};
	};
	std::array<CoverageChange, kCoverageRing> m_coverage_ring {};

	void BumpCoverageUnlocked(uint64_t start, uint64_t size) {
		const auto generation = m_coverage_generation.fetch_add(1, std::memory_order_acq_rel) + 1;
		auto&      entry      = m_coverage_ring[generation % kCoverageRing];
		entry.generation.store(0, std::memory_order_relaxed);
		std::atomic_thread_fence(std::memory_order_release);
		entry.start.store(start, std::memory_order_relaxed);
		entry.end.store(size > UINT64_MAX - start ? UINT64_MAX : start + size, std::memory_order_relaxed);
		entry.generation.store(generation, std::memory_order_release);
	}
	std::vector<Span>     m_spans;
	uint64_t              m_spans_generation = 0;
};

#if defined(KYTY_VIRTUAL_MEMORY_ALLOCATION_TESTS)
static uint32_t g_test_physical_memory_unmaps_before_failure = UINT32_MAX;
static bool     g_test_fail_next_fixed_reserve_range_add     = false;
#endif

class PhysicalMemory {
public:
	enum class AllocationKind { Direct, Pooled, Automatic };
	using PhysicalRanges = std::vector<std::pair<uint64_t, uint64_t>>;

	struct AllocatedBlock {
		uint64_t            start_addr;
		uint64_t            size;
		uint64_t            map_vaddr;
		uint64_t            map_size;
		uint64_t            host_vaddr;
		uint64_t            host_size;
		int                 prot;
		VirtualMemory::Mode mode;
		GpuAccessMode       gpu_mode;
		int                 memory_type;
		AllocationKind      kind;
		char                name[KERNEL_MAXIMUM_NAME_LENGTH];
	};

	PhysicalMemory() {
		EXIT_NOT_IMPLEMENTED(!Common::Thread::IsMainThread());
		m_free.emplace(0, Size());
	}
	virtual ~PhysicalMemory() = default;

	KYTY_CLASS_NO_COPY(PhysicalMemory);

	// PS5 Pro mode (--trinity, a title that supports it) gives the game 1216 MiB more, as upstream does.
	static uint64_t TotalSize() {
		return (static_cast<uint64_t>(13824) + (Loader::SystemContentIsTrinityMode() ? 1216u : 0u)) *
		       1024 * 1024;
	}
	static uint64_t           Size() {
		EXIT_IF(g_flexible_memory_size >= TotalSize());
		return TotalSize() - g_flexible_memory_size;
	}

	bool Alloc(uint64_t search_start, uint64_t search_end, size_t len, size_t alignment,
	           uint64_t* phys_addr_out, int memory_type,
	           AllocationKind kind = AllocationKind::Direct);
	bool ReserveAutomatic(uint64_t size, PhysicalRanges* ranges);
	void RestoreAutomatic(const PhysicalRanges& ranges);
	bool Available(uint64_t search_start, uint64_t search_end, size_t alignment,
	               uint64_t* phys_addr_out, uint64_t* size_out);
	bool Release(uint64_t start, size_t len, uint64_t* vaddr, uint64_t* size,
	             GpuAccessMode* gpu_mode);
	bool Map(uint64_t vaddr, uint64_t phys_addr, size_t len, int prot, VirtualMemory::Mode mode,
	         GpuAccessMode gpu_mode);
	bool Unmap(uint64_t vaddr, uint64_t size, GpuAccessMode* gpu_mode,
	           uint64_t* host_vaddr_to_release = nullptr);
	bool Find(uint64_t vaddr, uint64_t* base_addr, size_t* len, int* prot,
	          VirtualMemory::Mode* mode, GpuAccessMode* gpu_mode);
	bool Find(uint64_t phys_addr, bool next, PhysicalMemory::AllocatedBlock* out);
	bool CanMapDirect(uint64_t phys_addr, size_t len);
	bool ReleasePoolExpansion(uint64_t phys_addr, size_t len);
	bool GetAllocatedSpan(uint64_t phys_addr, size_t len, std::vector<AllocatedBlock>* blocks);
	std::vector<AllocatedBlock> FindMappings(uint64_t phys_addr, size_t len);
	void ProtectMapping(uint64_t vaddr, uint64_t size, int prot, VirtualMemory::Mode mode,
	                    GpuAccessMode gpu_mode);
	void SetVirtualRangeName(uint64_t vaddr, uint64_t len, const char* name);
	void SetVirtualRangeMemoryType(uint64_t vaddr, uint64_t len, int memory_type);

	[[nodiscard]] Common::Mutex&                            GetMutex() { return m_mutex; }
	[[nodiscard]] const std::map<uint64_t, AllocatedBlock>& GetPhysicalBlocks() const {
		return m_physical;
	}
	// In the order the mappings were made (a split's right part last), as before v438zk.
	using MappingList = std::list<AllocatedBlock>;
	[[nodiscard]] const MappingList& GetMappings() const { return m_mappings; }

private:
	static void RemoveFreeRange(std::map<uint64_t, uint64_t>& ranges, uint64_t start,
	                            uint64_t size);
	static void AddFreeRange(std::map<uint64_t, uint64_t>& ranges, uint64_t start, uint64_t size);
	void        ReclaimAutomatic(uint64_t start, uint64_t size);

	// v438zk (S4): an unmap searched every mapping, erased from the middle of a vector, searched
	// them all again for the host address and, for automatic memory, a third time: ~0.13 ms a
	// call with the title's thousands of mappings, 2,200-5,800 calls in one frame when it frees an
	// area (Mac's play of 11-16: frames of 180-275 ms with the GPU thread idle). The mappings are
	// now a list in the same order, with three indexes kept under m_mutex:
	// - by guest address, used only while no two mappings overlap in guest addresses (checked at
	//   every insert; one overlap ever seen and the search is the old one from then on): the
	//   first mapping in list order that holds an address is then the only one that does;
	// - by physical address, for the mappings over a physical range (ReclaimAutomatic);
	// - how many mappings carry each host range (the last-user test of Unmap).
	// KYTY_UNMAP_INDEX=0: the searches of before (on the list); =verify: both, and an exit when
	// they differ.
	// v438zm (Build C): two more things went through every mapping, and on the list of v438zk
	// each step of that is a cache miss: SetVirtualRangeMemoryType at every direct map ("set
	// physical type": 334 us a map in Mac's play of 11-17, 34 us in the play of 11-16 before the
	// list) and ReclaimAutomatic's walk, whose window was the largest mapping ever made, so one
	// large mapping made it the whole index ("owner": 1.2 ms an unmap, 0.3 before). 45 s of that
	// play went there, in frames of 290-440 ms with the GPU thread idle.
	// - By physical address the mappings are now kept by size class (class c: size <= 2^c). A
	//   mapping over [start, end) begins below end and above start - 2^c, so each class is asked
	//   for that window only: exact with any overlaps, and no mapping's size widens another's
	//   window. A mapping that shrinks in place stays in its class (still an upper bound).
	// - By guest address the ranges use m_by_vaddr, while the mappings are disjoint there.
	// KYTY_UNMAP_INDEX=verify also runs the walk over every mapping for each of these and exits
	// on a difference; =0 is the walk alone.
	static constexpr uint32_t PhysClasses = 49;
	[[nodiscard]] static uint32_t PhysClass(uint64_t size) {
		return size <= 1 ? 0u : std::min<uint32_t>(PhysClasses - 1, static_cast<uint32_t>(std::bit_width(size - 1)));
	}
	template <typename Function>
	void ForEachPhysOverlap(uint64_t start, uint64_t end, Function&& function);
	// The mappings that overlap [vaddr, vaddr + len) in guest addresses, from the index; false
	// when the index cannot answer (off, or the mappings are not disjoint) and nothing was called.
	template <typename Function>
	bool ForEachVaddrOverlap(uint64_t vaddr, uint64_t len, Function&& function);
	// The same by a walk over every mapping, in list order.
	[[nodiscard]] std::vector<MappingList::iterator> WalkVaddrOverlap(uint64_t vaddr, uint64_t len);
	void                                 IndexAdd(MappingList::iterator it);
	void                                 IndexRemove(MappingList::iterator it); // before its keys change
	// [direct-map], once a minute at a map: how large each structure a map or an unmap touches
	// is, so that a cost that grows with play time can be matched to the one that grew.
	void                                 ReportSizes();
	[[nodiscard]] MappingList::iterator  FindForUnmap(uint64_t vaddr, uint64_t size);
	[[nodiscard]] bool                   HostRangeMapped(uint64_t host_vaddr, uint64_t host_size);
	[[nodiscard]] static int             UnmapIndexMode(); // 0 off, 1 on, 2 verify

	std::map<uint64_t, AllocatedBlock> m_physical;
	std::map<uint64_t, uint64_t>       m_free;
	std::map<uint64_t, uint64_t>       m_automatic_free;
	MappingList                        m_mappings;
	std::map<uint64_t, MappingList::iterator>             m_by_vaddr; // map_vaddr; while m_vaddr_disjoint
	bool                                                  m_vaddr_disjoint = true;
	std::array<std::multimap<uint64_t, MappingList::iterator>, PhysClasses> m_by_phys; // start_addr, by size class
	std::map<std::pair<uint64_t, uint64_t>, uint32_t>     m_host_refs; // {host_vaddr, host_size} -> mappings
	Common::Mutex                      m_mutex;
};

class FlexibleMemory {
public:
	struct AllocatedBlock {
		uint64_t            map_vaddr;
		uint64_t            map_size;
		uint64_t            backing_offset;
		uint64_t            host_vaddr;
		uint64_t            host_size;
		int                 prot;
		VirtualMemory::Mode mode;
		GpuAccessMode       gpu_mode;
		char                name[KERNEL_MAXIMUM_NAME_LENGTH];
	};

	FlexibleMemory() {
		EXIT_NOT_IMPLEMENTED(!Common::Thread::IsMainThread());
		m_free.emplace(PhysicalMemory::Size(), Size());
	}
	virtual ~FlexibleMemory() = default;

	KYTY_CLASS_NO_COPY(FlexibleMemory);

	static uint64_t Size() { return g_flexible_memory_size; }
	uint64_t        Available();

	bool Map(uint64_t vaddr, size_t len, int prot, VirtualMemory::Mode mode, GpuAccessMode gpu_mode,
	         const char* name);
	bool Unmap(uint64_t vaddr, uint64_t size, GpuAccessMode* gpu_mode,
	           uint64_t* host_vaddr_to_release = nullptr);
	bool Find(uint64_t vaddr, uint64_t* base_addr, size_t* len, int* prot,
	          VirtualMemory::Mode* mode, GpuAccessMode* gpu_mode);
	bool Snapshot(uint64_t vaddr, uint64_t size, std::vector<AllocatedBlock>* blocks);
	bool Restore(const std::vector<AllocatedBlock>& blocks);
	void Protect(uint64_t vaddr, uint64_t size, int prot, VirtualMemory::Mode mode,
	             GpuAccessMode gpu_mode);
	void SetVirtualRangeName(uint64_t vaddr, uint64_t len, const char* name);

	[[nodiscard]] Common::Mutex&                     GetMutex() { return m_mutex; }
	[[nodiscard]] const std::vector<AllocatedBlock>& GetBlocks() const { return m_allocated; }

private:
	void ConsumeFreeRange(std::map<uint64_t, uint64_t>::iterator range, uint64_t start,
	                      uint64_t size);
	void AddFreeRange(uint64_t start, uint64_t size);

	std::vector<AllocatedBlock>  m_allocated;
	std::map<uint64_t, uint64_t> m_free;
	uint64_t                     m_allocated_total = 0;
	Common::Mutex                m_mutex;
};

class PooledMemory {
public:
	struct Mapping {
		uint64_t      vaddr;
		uint64_t      size;
		uint64_t      phys_addr;
		GpuAccessMode gpu_mode;
	};

	void                   Expand(uint64_t phys_addr, uint64_t size);
	bool                   ReleaseExpansion(uint64_t phys_addr, uint64_t size);
	bool                   Allocate(uint64_t vaddr, uint64_t size, GpuAccessMode gpu_mode,
	                                std::vector<Mapping>* mappings);
	bool                   Query(uint64_t vaddr, uint64_t size, std::vector<Mapping>* mappings);
	bool                   Release(uint64_t vaddr, uint64_t size, GpuAccessMode* gpu_mode);
	[[nodiscard]] uint64_t Available();
	[[nodiscard]] std::vector<Mapping> GetMappings();

private:
	struct PhysicalRange {
		uint64_t start;
		uint64_t size;
	};

	void AddFreeUnlocked(uint64_t start, uint64_t size);
	bool QueryUnlocked(uint64_t vaddr, uint64_t size, std::vector<Mapping>* mappings) const;

	std::vector<PhysicalRange> m_free;
	std::vector<PhysicalRange> m_expansions;
	std::vector<Mapping>       m_mappings;
	Common::Mutex              m_mutex;
};

static std::unique_ptr<PhysicalMemory>    g_physical_memory;
static std::unique_ptr<FlexibleMemory>    g_flexible_memory;
static std::unique_ptr<PooledMemory>      g_pooled_memory;
static std::unique_ptr<VirtualRanges>     g_virtual_ranges;
static std::unique_ptr<GuestAddressSpace> g_guest_address_space;
static callback_func_t                    g_alloc_callback        = nullptr;
static callback_func_t                    g_free_callback         = nullptr;
static std::atomic<uint64_t>              g_memory_pool_committed = 0;
static void                               MemoryPoolSubtractCommitted(uint64_t len);
// Keep host mappings, physical blocks, placeholders, and virtual ranges in step.
static std::recursive_mutex g_memory_operation_mutex;

// KYTY_MEMLOCK_LOG=<ms>: report holds of the memory-operation lock, and waits for it, longer than
// that ([mem-lock] lines, the first 256), naming the function that held it.
static uint32_t MemLockLogMs() {
	static const uint32_t ms = [] {
		const char* value = std::getenv("KYTY_MEMLOCK_LOG");
		return value != nullptr ? static_cast<uint32_t>(std::strtoul(value, nullptr, 10)) : 0u;
	}();
	return ms;
}
static std::atomic<const char*> g_memlock_holder {nullptr};
static std::atomic<uint64_t>    g_memlock_since_ns {0};
static thread_local uint32_t    t_memlock_depth = 0;
static std::atomic<uint32_t>    g_memlock_lines {0};

class MemoryOperationLock {
public:
	explicit MemoryOperationLock(const char* where) {
		const auto limit_ms = MemLockLogMs();
		if (limit_ms == 0 || t_memlock_depth != 0) {
			if (GuestWait::Enabled()) [[unlikely]] {
				// KYTY_GUEST_WAIT_STATS: only a lock that finds the mutex held is timed (mem-lock).
				if (!g_memory_operation_mutex.try_lock()) {
					const GuestWait::Scope guest_wait(GuestWait::Prim::MemLock);
					g_memory_operation_mutex.lock();
				}
			} else {
				g_memory_operation_mutex.lock();
			}
			t_memlock_depth++;
			return;
		}
		const auto wait_begin = CostNowNs();
		if (!g_memory_operation_mutex.try_lock()) {
			const char* holder       = g_memlock_holder.load(std::memory_order_relaxed);
			const auto  holder_since = g_memlock_since_ns.load(std::memory_order_relaxed);
			const GuestWait::Scope guest_wait(GuestWait::Prim::MemLock);
			g_memory_operation_mutex.lock();
			const auto waited = CostNowNs() - wait_begin;
			if (waited >= uint64_t {limit_ms} * 1000000u && g_memlock_lines.fetch_add(1) < 256u) {
				std::fprintf(stderr, "[mem-lock] %s waited %.1f ms for %s (held %.1f ms when it started waiting)\n",
				             where, static_cast<double>(waited) / 1e6, holder != nullptr ? holder : "?",
				             holder_since != 0 && wait_begin > holder_since
				                 ? static_cast<double>(wait_begin - holder_since) / 1e6
				                 : 0.0);
			}
		}
		t_memlock_depth++;
		m_where = where;
		m_begin = CostNowNs();
		m_splits0 = t_splits;
		m_split_ns0 = t_split_ns;
		m_resync_ns0 = t_resync_ns;
		m_bytes0 = t_split_bytes;
		g_memlock_holder.store(where, std::memory_order_relaxed);
		g_memlock_since_ns.store(m_begin, std::memory_order_relaxed);
	}
	~MemoryOperationLock() {
		if (m_where != nullptr) {
			const auto held = CostNowNs() - m_begin;
			g_memlock_holder.store(nullptr, std::memory_order_relaxed);
			g_memlock_since_ns.store(0, std::memory_order_relaxed);
			if (held >= uint64_t {MemLockLogMs()} * 1000000u && g_memlock_lines.fetch_add(1) < 256u) {
				std::fprintf(stderr,
				             "[mem-lock] %s held it %.1f ms (view splits %llu, %.1f MB mapped again, %.1f ms; "
				             "protection resync %.1f ms)\n",
				             m_where, static_cast<double>(held) / 1e6,
				             static_cast<unsigned long long>(t_splits - m_splits0),
				             static_cast<double>(t_split_bytes - m_bytes0) / 1048576.0,
				             static_cast<double>(t_split_ns - m_split_ns0) / 1e6,
				             static_cast<double>(t_resync_ns - m_resync_ns0) / 1e6);
			}
		}
		t_memlock_depth--;
		g_memory_operation_mutex.unlock();
	}
	MemoryOperationLock(const MemoryOperationLock&)            = delete;
	MemoryOperationLock& operator=(const MemoryOperationLock&) = delete;

private:
	const char* m_where = nullptr;
	uint64_t    m_begin = 0;
	uint64_t    m_splits0 = 0, m_split_ns0 = 0, m_resync_ns0 = 0, m_bytes0 = 0;
};

// The base address the PS5 kernel hands out for hint-less user mappings. Guest code can
// assume mappings it did not place explicitly are at or above this (Sony's libc rejects a
// heap below it), so hint-less searches must not fall back to the low system-managed range.
static constexpr uint64_t GUEST_DEFAULT_MAP_BASE = 0x200000000ull;

static uint64_t FindGuestFreeRange(uint64_t search_addr, uint64_t size, uint64_t alignment) {
	EXIT_IF(g_guest_address_space == nullptr || g_virtual_ranges == nullptr);

	auto find_in = [&](uint64_t begin, uint64_t end) {
		auto current = begin;
		while (current < end && size <= end - current) {
			const auto candidate =
			    g_guest_address_space->FindFreeAligned(current, end, size, alignment);
			if (candidate == 0) {
				return uint64_t {0};
			}
			VirtualRanges::Range overlap {};
			if (!g_virtual_ranges->QueryOverlap(candidate, size, &overlap)) {
				return candidate;
			}
			const auto overlap_end = overlap.start + overlap.size;
			if (overlap_end <= current) {
				return uint64_t {0};
			}
			current = overlap_end;
		}
		return uint64_t {0};
	};

	if (search_addr != 0) {
		return find_in(search_addr, HOST_USER_MAX + 1u);
	}
	auto addr = find_in(GUEST_DEFAULT_MAP_BASE, HOST_SYSTEM_MANAGED_MAX + 1u);
	if (addr == 0) {
		addr = find_in(HOST_USER_MIN, HOST_USER_MAX + 1u);
	}
	return addr;
}

GuestRamCensus GetGuestRamCensus() {
	GuestRamCensus c;
	if (g_guest_address_space) {
		c.backing_size      = g_guest_address_space->GetBackingSize();
		c.backing_committed = g_guest_address_space->BackingCommittedBytes();
		g_guest_address_space->MappedTotals(&c.mapped_backing, &c.mapped_private);
	}
	return c;
}

static thread_local bool t_gpu_read_delegate = false;

// [tex-offload] (KYTY_TEX_OFFLOAD, cache/texOffload.h): una lectura o escritura del emulador sobre el respaldo de
// una textura soltada la trae de vuelta de la GPU antes (los bytes del respaldo de esas paginas no valen).
// [buf-single] (KYTY_BUF_SINGLE, cache/bufSingle.h): toda lectura o escritura del emulador sobre el respaldo cuenta
// como actividad de CPU de su ventana (no se suelta mientras se use), y una ventana soltada vuelve antes de la GPU.
static void BufSingleTouch(uint64_t vaddr, uint64_t size, bool write) {
	if (Graphics::TexOffload::t_restoring || !Graphics::BufSingle::Enabled()) {
		return;
	}
	Graphics::BufSingle::NoteCpu(vaddr, size);
	if (!Graphics::BufSingle::Overlaps(vaddr, size)) {
		return;
	}
	// Los delegados de lectura (DrawPrepScanner, CP con el renderizador soltado) piden la vuelta como en sus fallos
	// de GPU (ReacquireScope o SendCommandSync). Los ayudantes que el hilo de la GPU espera y StagePrep
	// (t_no_restore: sus llamadas ya fallan antes, TexOffloadRefused) no pueden.
	if (Graphics::TexOffload::t_helper || Graphics::TexOffload::t_no_restore || g_gpu_resources == nullptr) {
		Graphics::BufSingle::NoteHelperMiss(vaddr, size);
		return;
	}
	g_gpu_resources->BufSingleRestore(vaddr, size,
	                                  write ? Graphics::BufSingle::Kind::EmuWrite : Graphics::BufSingle::Kind::EmuRead);
}

// [tex-offload] t_no_restore (StagePrep): true si el acceso debe fallar en vez de pedir la vuelta.
static bool TexOffloadRefused(uint64_t vaddr, uint64_t size) {
	return Graphics::TexOffload::t_no_restore && !Graphics::TexOffload::t_restoring &&
	       (Graphics::TexOffload::Overlaps(vaddr, size) || Graphics::BufSingle::Overlaps(vaddr, size));
}

// [tex-offload] + [buf-single]: algo soltado (o armandose) en el rango, y la generacion de los dos registros (cambia
// con cada alta o baja: una alta a media lectura invalida la lectura).
static bool OffloadOverlaps(uint64_t vaddr, uint64_t size) {
	return Graphics::TexOffload::Overlaps(vaddr, size) || Graphics::BufSingle::Overlaps(vaddr, size);
}
static bool OffloadAnyEnabled() {
	return Graphics::TexOffload::Enabled() || Graphics::BufSingle::Enabled();
}
struct OffloadGeneration {
	uint64_t tex = Graphics::TexOffload::Generation();
	uint64_t buf = Graphics::BufSingle::Generation();
	[[nodiscard]] bool Same() const {
		return tex == Graphics::TexOffload::Generation() && buf == Graphics::BufSingle::Generation();
	}
};

static void TexOffloadTouch(uint64_t vaddr, uint64_t size, bool write) {
	BufSingleTouch(vaddr, size, write);
	if (Graphics::TexOffload::t_restoring || !Graphics::TexOffload::Enabled()) {
		return;
	}
	if (Graphics::TexOffload::t_helper) {
		Graphics::TexOffload::NoteHelperRange(vaddr, size); // (estas texturas no se sueltan)
	}
	if (!Graphics::TexOffload::Overlaps(vaddr, size)) {
		return;
	}
	// Los delegados de lectura (DrawPrepScanner, CP con el renderizador soltado) piden la vuelta como sus fallos
	// de GPU (ReacquireScope o SendCommandSync: el hilo de la GPU no los espera). Solo los ayudantes no pueden.
	if (Graphics::TexOffload::t_helper || Graphics::TexOffload::t_no_restore || g_gpu_resources == nullptr) {
		Graphics::TexOffload::NoteHelperMiss(vaddr, size); // (t_no_restore no llega: sus llamadas fallan antes)
		return;
	}
	g_gpu_resources->TexOffloadRestore(vaddr, size,
	                                   write ? Graphics::TexOffload::Kind::EmuWrite : Graphics::TexOffload::Kind::EmuRead);
}

bool HandleTexOffloadFault(uint64_t fault_vaddr) noexcept {
	const uint64_t page = fault_vaddr & ~uint64_t {0xfff};
	const bool     tex  = Graphics::TexOffload::Overlaps(page, 0x1000);
	const bool     buf  = Graphics::BufSingle::Overlaps(page, 0x1000); // [buf-single]
	if (g_gpu_resources == nullptr || (!tex && !buf)) {
		return false;
	}
	if (Graphics::TexOffload::t_helper || Graphics::TexOffload::t_no_restore) {
		if (tex) {
			Graphics::TexOffload::NoteHelperMiss(page, 0x1000);
		}
		Graphics::TexOffload::NoteHelperRange(page, 0x1000);
		if (buf) {
			Graphics::BufSingle::NoteHelperMiss(page, 0x1000);
		}
		return false;
	}
	// (un delegado de lectura, DrawPrepScanner o CP con el renderizador soltado, sigue el camino normal: TexOffloadRestore
	// y BufSingleRestore toman el renderizador con ReacquireScope o piden la vuelta con SendCommandSync)
	if (tex) {
		g_gpu_resources->TexOffloadRestore(page, 0x1000, Graphics::TexOffload::Kind::CpuFault);
	}
	if (buf) {
		// Solo la ventana tocada (2 MB como mucho) vuelve de la GPU.
		Graphics::BufSingle::NoteCpu(page, 0x1000);
		g_gpu_resources->BufSingleRestore(page, 0x1000, Graphics::BufSingle::Kind::CpuFault);
	}
	// Devuelta: el acceso se repite (la pagina ya tiene sus bytes). Si no se pudo, el fallo sigue su camino.
	return !Graphics::TexOffload::Overlaps(page, 0x1000) && !Graphics::BufSingle::Overlaps(page, 0x1000);
}

bool TexOffloadBackingOk(uint64_t vaddr, uint64_t size) {
	if (g_guest_address_space == nullptr || g_guest_address_space->FindBacking(vaddr, size) == nullptr) {
		return false;
	}
	// Memoria directa con otro mapeo virtual: el juego podria leerla por la otra direccion sin fallar aqui.
	return FindDirectMemoryAliases(vaddr, size).size() <= 1;
}

bool TexOffloadDiscard(uint64_t vaddr, uint64_t size) {
	if (g_guest_address_space == nullptr || size == 0) {
		return false;
	}
	auto* backing = const_cast<uint8_t*>(g_guest_address_space->FindBacking(vaddr, size));
	if (backing == nullptr || (reinterpret_cast<uint64_t>(backing) & 0xfffu) != 0) {
		return false;
	}
#if KYTY_PLATFORM == KYTY_PLATFORM_WINDOWS
	// DiscardVirtualMemory (8.1+, buscada en tiempo de ejecucion) o MEM_RESET: el contenido deja de importar y no
	// va al archivo de paginacion; fuera del working set de las dos vistas (respaldo y juego) se libera ya.
	using DiscardFn         = DWORD(WINAPI*)(PVOID, SIZE_T);
	static const auto discard = reinterpret_cast<DiscardFn>(
	    reinterpret_cast<void*>(GetProcAddress(GetModuleHandleA("kernel32.dll"), "DiscardVirtualMemory")));
	bool done = discard != nullptr && discard(backing, size) == ERROR_SUCCESS;
	if (!done) {
		done = VirtualAlloc(backing, size, MEM_RESET, PAGE_READWRITE) != nullptr;
	}
	if (done) {
		(void)VirtualUnlock(backing, size);                       // (falla "no bloqueada": sale del working set)
		(void)VirtualUnlock(reinterpret_cast<void*>(vaddr), size); // (vista del juego, sin acceso: puede fallar)
	}
	return done;
#elif defined(__APPLE__)
	(void)vaddr;
	return false;
#else
	(void)vaddr;
	return madvise(backing, size, MADV_REMOVE) == 0;
#endif
}

bool TryWriteBacking(uint64_t vaddr, const void* data, uint64_t size) {
	if (TexOffloadRefused(vaddr, size)) {
		return false;
	}
	TexOffloadTouch(vaddr, size, true);
	Graphics::DrainProtectionHelper(Graphics::ProtectDrainReason::GuestWrite);
	return g_guest_address_space != nullptr &&
	       g_guest_address_space->TryWriteBacking(vaddr, data, size);
}

// KYTY_DRAW_PIPE: the command processor asks about GPU-written memory while the draw thread
// (which owns the buffer cache) still runs draws: let it finish first, unless the renderer mutex is
// held (the draw thread is between draws then).
static void DrawPipeDrainForGpuState() {
	if (Graphics::DrawPipe::InFlightHere() && !Graphics::RenderContext::HoldsRenderer()) {
		Graphics::DrawPipe::Drain(Graphics::DrawPipe::Reason::GpuState);
	}
}

bool TryReadBacking(uint64_t vaddr, void* data, uint64_t size) {
	if (Graphics::TexOffload::t_no_restore && OffloadAnyEnabled() && !Graphics::TexOffload::t_restoring) {
		// (StagePrep) validada: falla sobre una textura o ventana soltada o si un registro cambio a media lectura.
		const OffloadGeneration generation;
		if (OffloadOverlaps(vaddr, size)) {
			return false;
		}
		Graphics::BufSingle::NoteCpu(vaddr, size);
		return g_guest_address_space != nullptr && g_guest_address_space->TryReadBacking(vaddr, data, size) &&
		       generation.Same() && !OffloadOverlaps(vaddr, size);
	}
	TexOffloadTouch(vaddr, size, false);
	return g_guest_address_space != nullptr &&
	       g_guest_address_space->TryReadBacking(vaddr, data, size);
}

// --- Vista de respaldo del weave. Copiado/adaptado de DevList1454/KytyPS5 (weave-base, GPL-2):
// TryGetBackingPointer/TryWriteCpuBacking/BackingView/BackingMappingEnd del fork, sobre el GuestBackingStore de
// Wolverine (la misma memoria que el hilo GPU). Sin efectos laterales de tex-offload (no "toca" ni restaura): lo
// soltado devuelve nullptr/false y el weave desconfia de esa parcela.
const uint8_t* TryGetBackingPointer(uint64_t vaddr, uint64_t size) {
	if (g_guest_address_space == nullptr || OffloadOverlaps(vaddr, size)) {
		return nullptr;
	}
	return g_guest_address_space->FindBacking(vaddr, size);
}

bool TryWriteCpuBacking(uint64_t vaddr, const void* data, uint64_t size) {
	if (data == nullptr || size == 0 || g_guest_address_space == nullptr || OffloadOverlaps(vaddr, size)) {
		return false;
	}
	auto* backing = const_cast<uint8_t*>(g_guest_address_space->FindBacking(vaddr, size));
	if (backing == nullptr) {
		return false; // (como el fork: un solo mapeo o nada)
	}
	if (!g_guest_address_space->TryWriteBacking(vaddr, data, size)) {
		return false;
	}
	FreshMemory::MarkBacking(reinterpret_cast<uint64_t>(backing), size);
	return true;
}

bool BackingView(uint64_t* base, uint64_t* size) {
	if (g_guest_address_space == nullptr || base == nullptr || size == nullptr) return false;
	*base = g_guest_address_space->GetBackingBase();
	*size = g_guest_address_space->GetBackingSize();
	return *base != 0 && *size != 0;
}

uint64_t BackingMappingEnd(uint64_t vaddr) {
	return g_guest_address_space != nullptr ? g_guest_address_space->BackingMappingEnd(vaddr) : 0;
}

bool TryReadBufferBacking(uint64_t vaddr, void* data, uint64_t size) {
	if (g_gpu_resources != nullptr && IsGpuAddressRange(vaddr, size)) {
		if (!Graphics::GuestGpu::IsGpuThread()) {
			return false;
		}
		DrawPipeDrainForGpuState();
		auto& buffers = GetGpuResources().GetBufferCache();
		if (buffers.HasGpuDirtyBytes(vaddr, size)) {
			buffers.ReadMemory(vaddr, size);
		} else if (buffers.HasPendingDownload(vaddr, size)) {
			// Downloading: current in guest memory only once published.
			buffers.WaitDownloadsLanded(vaddr, size);
		}
	}
	return TryReadBacking(vaddr, data, size);
}

uint64_t StartGpuBufferReadback(uint64_t vaddr, uint64_t size) {
	if (g_gpu_resources == nullptr || !IsGpuAddressRange(vaddr, size) ||
	    !Graphics::GuestGpu::IsGpuThread()) {
		return 0;
	}
	DrawPipeDrainForGpuState();
	return GetGpuResources().GetBufferCache().StartSrtReadback(vaddr, size);
}

int TryEarlyGpuBufferRead(uint64_t vaddr, uint32_t* out, uint64_t size, uint64_t* wait_tick) {
	if (g_gpu_resources == nullptr || !IsGpuAddressRange(vaddr, size) || !Graphics::GuestGpu::IsGpuThread()) {
		return 0;
	}
	DrawPipeDrainForGpuState(); // queued draws' writes marked (and promoted) first
	return GetGpuResources().GetBufferCache().SrtEarlyRead(vaddr, out, size, wait_tick);
}

void NoteSrtWaitedRead(uint64_t vaddr, uint64_t size) {
	if (g_gpu_resources == nullptr || !IsGpuAddressRange(vaddr, size) || !Graphics::GuestGpu::IsGpuThread()) {
		return;
	}
	GetGpuResources().GetBufferCache().SrtEarlyRegister(vaddr, size);
}

uint32_t PeekGpuDword(uint64_t vaddr) {
	if (g_gpu_resources == nullptr || !IsGpuAddressRange(vaddr, sizeof(uint32_t)) ||
	    !Graphics::GuestGpu::IsGpuThread()) {
		return 0;
	}
	DrawPipeDrainForGpuState();
	return GetGpuResources().GetBufferCache().PeekDword(vaddr);
}

bool IsGpuBufferWritten(uint64_t vaddr, uint64_t size) {
	if (g_gpu_resources == nullptr || !IsGpuAddressRange(vaddr, size)) {
		return false;
	}
	if (t_gpu_read_delegate) {
		// A queued draw's writes are not marked until the draw thread records it.
		return Graphics::DrawPipe::PendingWriteOverlaps(vaddr, size) ||
		       GetGpuResources().GetBufferCache().HasGpuDirtyBytesShared(vaddr, size);
	}
	if (!Graphics::GuestGpu::IsGpuThread()) {
		return false;
	}
	DrawPipeDrainForGpuState();
	return GetGpuResources().GetBufferCache().HasGpuDirtyBytes(vaddr, size);
}

bool IsGpuBufferPending(uint64_t vaddr, uint64_t size) {
	if (g_gpu_resources == nullptr || !IsGpuAddressRange(vaddr, size)) {
		return false;
	}
	if (t_gpu_read_delegate || !Graphics::GuestGpu::IsGpuThread()) {
		return IsGpuBufferWritten(vaddr, size);
	}
	DrawPipeDrainForGpuState();
	auto& buffers = GetGpuResources().GetBufferCache();
	return buffers.HasGpuDirtyBytes(vaddr, size) || buffers.HasPendingDownload(vaddr, size);
}

void SetGpuReadDelegate(bool delegate) {
	t_gpu_read_delegate = delegate;
}

// Whether [vaddr, vaddr + size) may hold GPU-written bytes, for the GPU thread or its delegate
// (true for any other thread: it cannot ask).
static bool MaybeGpuDirtyForClean(uint64_t vaddr, uint64_t size) {
	if (g_gpu_resources == nullptr || !IsGpuAddressRange(vaddr, size)) {
		return false;
	}
	auto& buffers = GetGpuResources().GetBufferCache();
	// Bytes still downloading are not current in the backing yet either.
	if (t_gpu_read_delegate) {
		return Graphics::DrawPipe::PendingWriteOverlaps(vaddr, size) ||
		       buffers.HasGpuDirtyBytesShared(vaddr, size) || buffers.HasPendingDownload(vaddr, size);
	}
	if (!Graphics::GuestGpu::IsGpuThread()) {
		return true;
	}
	DrawPipeDrainForGpuState();
	return buffers.HasGpuDirtyBytes(vaddr, size) || buffers.HasPendingDownload(vaddr, size);
}

const uint8_t* FindBacking(uint64_t vaddr, uint64_t size) {
	if (TexOffloadRefused(vaddr, size)) {
		return nullptr;
	}
	TexOffloadTouch(vaddr, size, false);
	return g_guest_address_space != nullptr ? g_guest_address_space->FindBacking(vaddr, size) : nullptr;
}

const uint8_t* FindGpuCleanBacking(uint64_t vaddr, uint64_t size) {
	if (g_guest_address_space == nullptr || MaybeGpuDirtyForClean(vaddr, size)) {
		return nullptr;
	}
	// [tex-offload] una textura soltada no es "limpia": el que lee repite por el camino exacto. El puntero que se
	// devuelve vive dentro de un TexOffload::CleanReadScope (el trabajador no suelta hasta que el recorrido acaba).
	// [buf-single] igual: una ventana soltada o armandose no es "limpia" (el trabajador espera a los CleanReadScope).
	if (OffloadOverlaps(vaddr, size)) {
		return nullptr;
	}
	Graphics::BufSingle::NoteCpu(vaddr, size);
	return g_guest_address_space->FindBacking(vaddr, size);
}

// [tex-offload]: lectura validada: falla si una textura soltada solapa el rango o el registro cambio mientras se
// leia (una entrada nueva puede soltar las paginas a media lectura).
static bool TexOffloadCleanRead(uint64_t vaddr, void* data, uint64_t size) {
	if (!OffloadAnyEnabled()) {
		return TryReadBacking(vaddr, data, size);
	}
	const OffloadGeneration generation;
	if (OffloadOverlaps(vaddr, size)) {
		return false;
	}
	Graphics::BufSingle::NoteCpu(vaddr, size);
	if (g_guest_address_space == nullptr || !g_guest_address_space->TryReadBacking(vaddr, data, size)) {
		return false;
	}
	return generation.Same() && !OffloadOverlaps(vaddr, size);
}

bool TryReadGpuCleanBacking(uint64_t vaddr, void* data, uint64_t size) {
	return !MaybeGpuDirtyForClean(vaddr, size) && TexOffloadCleanRead(vaddr, data, size);
}

// wolv-weave-b (2d): la lectura limpia de un worker del weave (no es el hilo GPU ni su delegado: no espera a nadie).
// Lo mismo que pregunta el delegado (escrituras pendientes del DrawPipe, bytes escritos por la GPU, descargas en curso;
// las tres con sus candados), sin anotar nada (sin BufSingle::NoteCpu) y sin tex-offload/buf-single (con cualquiera
// de los dos encendido el worker no lee: 2i). Los bytes pueden quedar viejos mientras el juego o la GPU siguen: el
// empalme (2h) los vuelve a leer en el hilo GPU por el camino exacto (WeaveProgramReadsStill) antes de aceptar.
bool TryReadGpuCleanBackingWeave(uint64_t vaddr, void* data, uint64_t size) {
	if (g_guest_address_space == nullptr || data == nullptr || OffloadAnyEnabled()) {
		return false;
	}
	if (g_gpu_resources != nullptr && IsGpuAddressRange(vaddr, size)) {
		auto& buffers = GetGpuResources().GetBufferCache();
		if (Graphics::DrawPipe::PendingWriteOverlaps(vaddr, size) || buffers.HasGpuDirtyBytesShared(vaddr, size) ||
		    buffers.HasPendingDownload(vaddr, size)) {
			return false;
		}
	}
	return g_guest_address_space->TryReadBacking(vaddr, data, size);
}

bool TryReadCleanFaultingBytes(uint64_t fault_vaddr, uint64_t vaddr, void* data, uint64_t size) {
	return g_gpu_resources != nullptr &&
	       g_gpu_resources->CanServeCleanRead(fault_vaddr, vaddr, size) &&
	       TexOffloadCleanRead(vaddr, data, size);
}

int TryLiftCleanFaultingPage(uint64_t fault_vaddr) noexcept {
	return g_gpu_resources != nullptr ? g_gpu_resources->TryLiftCleanReadPage(fault_vaddr) : 0;
}

uint64_t TryClampRangeSize(uint64_t vaddr, uint64_t size) {
	EXIT_IF(g_virtual_ranges == nullptr);

	// Every buffer of every draw asks; a heap-wide descriptor spans thousands of mappings, each
	// walked under the lock (3.8 % of the GPU thread in the jungle, 2026-10-03). The answer stays
	// valid until the ranges change, so each thread remembers its recent ones.
	struct Answer {
		uint64_t generation = 0;
		uint64_t vaddr      = 0;
		uint64_t size       = 0;
		uint64_t clamped    = 0;
	};
	// KYTY_CLAMP_CACHE=0 walks the ranges every time, as before.
	static const bool cached = [] {
		const char* value = std::getenv("KYTY_CLAMP_CACHE");
		return value == nullptr || value[0] != '0';
	}();
	// 1024 entries (64 before): a frame binds thousands of distinct ranges.
	thread_local std::array<Answer, 1024> answers {};
	// KYTY_CLAMP_RING=0: any coverage change voids every answer, as before. Otherwise, when this
	// thread first sees a newer coverage generation, it walks the changes since the last one it
	// saw once and voids only the answers they touch (v146 walked them again for every query:
	// the same ~25 % of the GPU thread, 10-26 05:44 profile).
	static const bool ring = [] {
		const char* value = std::getenv("KYTY_CLAMP_RING");
		return value == nullptr || value[0] != '0';
	}();
	thread_local uint64_t seen = 0;
	const auto generation = g_virtual_ranges->CoverageGeneration();
	if (seen != generation) {
		const bool walked =
		    ring && seen != 0 &&
		    g_virtual_ranges->ForEachCoverageChange(seen, generation, [](uint64_t start, uint64_t end) {
			    for (auto& stale: answers) {
				    if (stale.generation != 0 && stale.vaddr <= end &&
				        (stale.size > UINT64_MAX - stale.vaddr ? UINT64_MAX : stale.vaddr + stale.size) >= start) {
					    stale.generation = 0;
				    }
			    }
		    });
		if (!walked) {
			for (auto& stale: answers) {
				stale.generation = 0;
			}
		}
		seen = generation;
	}
	auto& answer = answers[((vaddr >> 12u) ^ (vaddr >> 22u) ^ (size >> 12u) ^ size) & 1023u];
	if (cached && answer.generation != 0 && answer.vaddr == vaddr && answer.size == size) {
		return answer.clamped;
	}
	// KYTY_CLAMP_SNAPSHOT=0: the locked lookup, as before.
	static const bool snapshot = [] {
		const char* value  = std::getenv("KYTY_CLAMP_SNAPSHOT");
		const char* spans  = std::getenv("KYTY_CLAMP_SPANS");
		return (value == nullptr || value[0] != '0') && (spans == nullptr || spans[0] != '0');
	}();
	const auto clamped_size = snapshot ? g_virtual_ranges->ClampRangeSizeSnapshot(vaddr, size)
	                                   : g_virtual_ranges->ClampRangeSize(vaddr, size);
	answer                  = {generation, vaddr, size, clamped_size};
	if (clamped_size != 0 && clamped_size != size) {
		LOGF("Memory: clamped buffer range addr=0x%016" PRIx64 " size=0x%016" PRIx64
		     " to 0x%016" PRIx64 "\n",
		     vaddr, size, clamped_size);
	}
	return clamped_size;
}

bool IsCommittedRange(uint64_t vaddr, uint64_t size) {
	// No guest memory map (unit tests that drive the libraries on host memory): nothing to check.
	if (g_virtual_ranges == nullptr) {
		return true;
	}

	return size == 0 || g_virtual_ranges->ClampRangeSize(vaddr, size) == size;
}

uint64_t ClampRangeSize(uint64_t vaddr, uint64_t size) {
	const auto clamped_size = TryClampRangeSize(vaddr, size);
	if (clamped_size == 0) {
		EXIT("Memory: attempted to access invalid address 0x%016" PRIx64 " with size 0x%016" PRIx64
		     "\n",
		     vaddr, size);
	}
	return clamped_size;
}

void WriteBacking(uint64_t vaddr, const void* data, uint64_t size) noexcept {
	if (!TryWriteBacking(vaddr, data, size)) {
		EXIT("Memory: required direct-backing write failed, addr=0x%016" PRIx64
		     " size=0x%016" PRIx64 "\n",
		     vaddr, size);
	}
}

// Diagnostics: every virtual mapping of the direct memory behind [vaddr, vaddr + size), as
// (virtual address, size) pairs; empty when the range is not direct memory.
std::vector<std::pair<uint64_t, uint64_t>> FindDirectMemoryAliases(uint64_t vaddr, uint64_t size) {
	std::vector<std::pair<uint64_t, uint64_t>> result;
	if (g_physical_memory == nullptr) {
		return result;
	}
	uint64_t phys = 0;
	bool     found = false;
	{
		g_physical_memory->GetMutex().Lock();
		for (const auto& b: g_physical_memory->GetMappings()) {
			if (b.map_vaddr != 0 && vaddr >= b.map_vaddr && vaddr < b.map_vaddr + b.map_size) {
				phys  = b.start_addr + (vaddr - b.map_vaddr);
				found = true;
				break;
			}
		}
		g_physical_memory->GetMutex().Unlock();
	}
	if (!found) {
		return result;
	}
	for (const auto& m: g_physical_memory->FindMappings(phys, size)) {
		result.emplace_back(m.map_vaddr, m.map_size);
	}
	return result;
}

void InvalidateMemory(uint64_t vaddr, uint64_t size) {
	if (size == 0) {
		return;
	}
	// [buf-single]: la memoria va a cambiar por fuera (APR, mapas): las ventanas soltadas vuelven antes (el tracker
	// marcara las paginas como escritas por la CPU y una subida leeria la RAM soltada).
	BufSingleTouch(vaddr, size, true);
	(void)GetGpuResources().InvalidateMemory(vaddr, size);
}

void InstallGpuResources(Graphics::RenderContext* resources) noexcept {
	EXIT_IF(resources != nullptr && g_gpu_resources != nullptr);
	g_gpu_resources = resources;
}

static std::atomic<void (*)(uint64_t)> g_unhandled_fault_hook {nullptr};

void SetUnhandledFaultHook(void (*hook)(uint64_t vaddr)) {
	g_unhandled_fault_hook.store(hook);
}

static std::atomic<bool (*)(uint64_t)> g_queued_map_resolver {nullptr};

void SetQueuedMapResolver(bool (*resolver)(uint64_t vaddr)) {
	g_queued_map_resolver.store(resolver);
}

bool ResolveQueuedMap(uint64_t vaddr) {
	const auto resolver = g_queued_map_resolver.load();
	return resolver != nullptr && vaddr != 0 && resolver(vaddr);
}

void DescribeUnhandledFault(uint64_t vaddr) {
	std::printf("--- Guest memory at 0x%016" PRIx64 " ---\n", vaddr);
	if (g_virtual_ranges != nullptr) {
		VirtualRanges::Range range {};
		if (g_virtual_ranges->Query(vaddr, 0, &range)) {
			std::printf("guest range: 0x%016" PRIx64 "..0x%016" PRIx64 " type=%s prot=0x%x "
			            "memory_type=%d offset=0x%" PRIx64 " name=%s\n",
			            range.start, range.start + range.size,
			            std::string(magic_enum::enum_name(range.type)).c_str(), range.protection,
			            range.memory_type, range.offset, range.name);
		} else {
			std::printf("guest range: none (not mapped in the guest's map)\n");
		}
	}
#if KYTY_PLATFORM == KYTY_PLATFORM_WINDOWS
	MEMORY_BASIC_INFORMATION info {};
	if (VirtualQuery(reinterpret_cast<const void*>(vaddr), &info, sizeof(info)) != 0) {
		std::printf("host: base=%p alloc_base=%p size=0x%zx state=0x%lx protect=0x%lx "
		            "type=0x%lx\n",
		            info.BaseAddress, info.AllocationBase, static_cast<size_t>(info.RegionSize),
		            info.State, info.Protect, info.Type);
	}
#endif
	const auto now   = RangeHistoryMicros();
	const auto next  = g_range_history_next.load(std::memory_order_relaxed);
	const auto count = std::min<uint64_t>(next, g_range_history.size());
	std::printf("guest mapping changes touching it (newest last, of the last %" PRIu64 "; now=%" PRIu64
	            " us, faulting thread %u):\n",
	            count, now, RangeHistoryThread());
	for (uint64_t i = next - count; i < next; i++) {
		const auto& entry = g_range_history[i % g_range_history.size()];
		if (vaddr >= entry.start && vaddr - entry.start < entry.size) {
			std::printf("  %c 0x%016" PRIx64 " size=0x%" PRIx64 " type=%d prot=0x%x thread=%u "
			            "%" PRIu64 " us ago\n",
			            entry.op, entry.start, entry.size, entry.type, entry.protection,
			            entry.thread, now - entry.micros);
		}
	}
	const auto ext_next  = g_extended_history_next.load(std::memory_order_relaxed);
	const auto ext_count = std::min<uint64_t>(ext_next, g_extended_history.size());
	std::printf("extended-memory changes within 1 MiB of it (newest last, of the last %" PRIu64 "):\n",
	            ext_count);
	uint32_t shown = 0;
	for (uint64_t i = ext_next - ext_count; i < ext_next; i++) {
		const auto& entry = g_extended_history[i % g_extended_history.size()];
		const auto  lo    = entry.start > 0x100000 ? entry.start - 0x100000 : 0;
		if (vaddr >= lo && vaddr < entry.start + entry.size + 0x100000 && shown++ < 48) {
			std::printf("  %c 0x%016" PRIx64 " size=0x%" PRIx64 " type=%d prot=0x%x thread=%u "
			            "%" PRIu64 " us ago\n",
			            entry.op, entry.start, entry.size, entry.type, entry.protection,
			            entry.thread, now - entry.micros);
		}
	}
	std::fflush(stdout);
	if (auto* hook = g_unhandled_fault_hook.load(); hook != nullptr) {
		hook(vaddr);
	}
}

bool HandleGpuFault(Graphics::PageFaultAccess access, uint64_t fault_vaddr) noexcept {
	return g_gpu_resources != nullptr && g_gpu_resources->HandleFault(access, fault_vaddr);
}

bool ResolveGpuStaleFault(Graphics::PageFaultAccess access, uint64_t fault_vaddr) noexcept {
	// The first step of every tracked-page fault: on the command processor with draws in flight,
	// the handling below runs on the draw thread's caches (KYTY_DRAW_PIPE).
	DrawPipeDrainForGpuState();
	Graphics::BufCensus::NoteFault(fault_vaddr, access == Graphics::PageFaultAccess::Write); // [buf-censo]
	Graphics::BufSingle::NoteCpu(fault_vaddr & ~uint64_t {0xfff}, 0x1000);                     // [buf-single]
	return g_gpu_resources != nullptr && g_gpu_resources->ResolveStaleFault(access, fault_vaddr);
}

struct PrtAperture {
	uint64_t address = 0;
	uint64_t size    = 0;
};

constexpr int      PRT_APERTURE_MAX_INDEX = 2;
constexpr uint64_t PRT_PAGE_SIZE          = 0x4000;
constexpr uint64_t PRT_APERTURE_START     = 0x0f00000000ull;
constexpr uint64_t PRT_APERTURE_END       = 0xfc00000000ull;

static std::array<PrtAperture, PRT_APERTURE_MAX_INDEX + 1> g_prt_apertures {};
static Common::Mutex                                       g_prt_aperture_mutex;

static bool IsInPrtAperture(uint64_t address, uint64_t size = 1) {
	if (size == 0 || UINT64_MAX - address < size) {
		return false;
	}
	Common::LockGuard lock(g_prt_aperture_mutex);

	for (const auto& aperture: g_prt_apertures) {
		if (address >= aperture.address) {
			const auto offset = address - aperture.address;
			if (offset < aperture.size && size <= aperture.size - offset) {
				return true;
			}
		}
	}

	return false;
}

bool TryReadSparseBacking(uint64_t vaddr, void* data, uint64_t size) {
	if (TexOffloadRefused(vaddr, size)) {
		return false;
	}
	TexOffloadTouch(vaddr, size, false);
	return g_guest_address_space->TryReadSparseBacking(vaddr, data, size);
}

static bool SelfTestSub64SharedPlaceholderAlias() {
#if KYTY_PLATFORM == KYTY_PLATFORM_WINDOWS
	constexpr uint64_t PageSize    = 0x4000;
	const auto         granularity = g_guest_address_space->GetGranularity();
	if (granularity < PageSize * 2u) {
		LOGF_COLOR(
		    Log::Color::Yellow,
		    "\t direct-memory sub-64K placeholder self-test skipped: granularity too small\n");
		return true;
	}

	const auto base = FindGuestFreeRange(0, granularity, granularity);
	if (base == 0) {
		LOGF_COLOR(Log::Color::Red,
		           "\t direct-memory sub-64K placeholder self-test: reserve unavailable\n");
		return false;
	}

	const auto alias          = base + PageSize;
	bool       ok             = false;
	auto       failure_reason = GuestBackingStore::FailureReason::None;
	if (g_guest_address_space->MapBacking(alias, PageSize, PageSize, VirtualMemory::Mode::ReadWrite,
	                                      &failure_reason)) {
		auto* ptr = reinterpret_cast<uint64_t*>(alias);
		*ptr      = 0x4b59545953553634ull; // "KYTYSU64"
		ok        = (*ptr == 0x4b59545953553634ull);
		std::memset(ptr, 0, PageSize);

		ok = g_guest_address_space->UnmapBacking(alias, PageSize) && ok;
	}

	LOGF_COLOR(
	    ok ? Log::Color::Green : Log::Color::Red,
	    "\t direct-memory sub-64K placeholder self-test: %s%s%s\n", ok ? "ok" : "failed",
	    ok ? "" : ", reason = ", ok ? "" : GuestBackingStore::GetFailureReasonName(failure_reason));
	return ok;
#else
	return true;
#endif
}

static bool ReplaceFixedRangeWithReserved(uint64_t start, uint64_t size);

void ReleaseFrameGenAddressHole() {
	if (g_guest_address_space != nullptr) g_guest_address_space->ReleaseFrameGenHole();
}

void Initialize() {
	g_flexible_memory_size_frozen = true;
	VirtualMemory::Init();
	g_guest_address_space = std::make_unique<GuestAddressSpace>(PhysicalMemory::TotalSize());
	g_physical_memory     = std::make_unique<PhysicalMemory>();
	g_flexible_memory     = std::make_unique<FlexibleMemory>();
	g_pooled_memory       = std::make_unique<PooledMemory>();
	g_virtual_ranges      = std::make_unique<VirtualRanges>();
	EXIT_IF(!g_guest_address_space->SelfTest());
	EXIT_IF(!SelfTestSub64SharedPlaceholderAlias());
}

void Shutdown() {
	g_pooled_memory.reset();
	g_flexible_memory.reset();
	g_physical_memory.reset();
	g_virtual_ranges.reset();
	g_guest_address_space.reset();
}

struct AlignedPos {
	uint64_t value = 0;
	bool     valid = false;
};

static constexpr AlignedPos GetAlignedPos(uint64_t pos, size_t alignment) {
	if (alignment == 0) {
		return {pos, true};
	}

	const auto remainder = pos % alignment;
	const auto increment = (remainder != 0 ? alignment - remainder : 0);
	if (increment > UINT64_MAX - pos) {
		return {};
	}

	return {pos + increment, true};
}

static_assert(!GetAlignedPos(UINT64_MAX - 1, 4).valid);

void RegisterCallbacks(callback_func_t alloc_func, callback_func_t free_func) {
	EXIT_IF(g_alloc_callback != nullptr || g_free_callback != nullptr);
	EXIT_IF(alloc_func == nullptr || free_func == nullptr);

	MemoryOperationLock memory_operation_lock(__func__);

	g_alloc_callback = alloc_func;
	g_free_callback  = free_func;

	g_physical_memory->GetMutex().Lock();
	for (const auto& b: g_physical_memory->GetMappings()) {
		if (b.map_vaddr != 0 && b.map_size != 0) {
			g_alloc_callback(b.map_vaddr, b.map_size);
		}
	}
	g_physical_memory->GetMutex().Unlock();

	g_flexible_memory->GetMutex().Lock();
	for (const auto& b: g_flexible_memory->GetBlocks()) {
		g_alloc_callback(b.map_vaddr, b.map_size);
	}
	g_flexible_memory->GetMutex().Unlock();

	for (const auto& mapping: g_pooled_memory->GetMappings()) {
		g_alloc_callback(mapping.vaddr, mapping.size);
	}
}

void SetFlexibleMemorySize(uint64_t size) {
	constexpr uint64_t GuestPageSize = 0x4000;
	EXIT_IF(g_flexible_memory_size_frozen || g_guest_address_space != nullptr);
	EXIT_IF(size == 0 || (size & (GuestPageSize - 1u)) != 0 || size >= PhysicalMemory::TotalSize());
	g_flexible_memory_size = size;
	LOGF("\t flexible memory size = 0x%016" PRIx64 " (%" PRIu64 " MiB)\n", size,
	     size / (1024ull * 1024ull));
}

bool PhysicalMemory::Alloc(uint64_t search_start, uint64_t search_end, size_t len, size_t alignment,
                           uint64_t* phys_addr_out, int memory_type, AllocationKind kind) {
	if (phys_addr_out == nullptr) {
		return false;
	}

	Common::LockGuard lock(m_mutex);

	search_end = std::min<uint64_t>(search_end, Size());
	if (search_start >= search_end) {
		return false;
	}

	auto range = m_free.upper_bound(search_start);
	if (range != m_free.begin()) {
		range--;
	}
	for (; range != m_free.end() && range->first < search_end; ++range) {
		const auto range_end   = std::min<uint64_t>(range->first + range->second, search_end);
		const auto lower_bound = std::max(range->first, search_start);
		const auto aligned     = GetAlignedPos(lower_bound, alignment);
		const auto free_pos    = aligned.value;
		if (!aligned.valid || free_pos < lower_bound || free_pos > range_end ||
		    len > range_end - free_pos) {
			continue;
		}

		AllocatedBlock b {};
		b.size           = len;
		b.start_addr     = free_pos;
		b.gpu_mode       = GpuAccessMode::NoAccess;
		b.map_size       = 0;
		b.map_vaddr      = 0;
		b.prot           = 0;
		b.mode           = VirtualMemory::Mode::NoAccess;
		b.memory_type    = memory_type;
		b.kind           = kind;

		RemoveFreeRange(m_free, free_pos, len);
		EXIT_IF(!m_physical.emplace(b.start_addr, b).second);
		if (kind == AllocationKind::Automatic) {
			AddFreeRange(m_automatic_free, free_pos, len);
		}

		*phys_addr_out = free_pos;
		return true;
	}

	return false;
}

bool PhysicalMemory::Available(uint64_t search_start, uint64_t search_end, size_t alignment,
                               uint64_t* phys_addr_out, uint64_t* size_out) {
	if (phys_addr_out == nullptr || size_out == nullptr) {
		return false;
	}

	Common::LockGuard lock(m_mutex);

	search_end = std::min<uint64_t>(search_end, Size());
	if (search_start >= search_end) {
		return false;
	}

	uint64_t best_addr = 0;
	uint64_t best_size = 0;

	for (const auto& [range_start, range_size]: m_free) {
		if (range_start >= search_end) {
			break;
		}
		const auto range_end   = std::min<uint64_t>(range_start + range_size, search_end);
		const auto lower_bound = std::max(range_start, search_start);
		const auto aligned     = GetAlignedPos(lower_bound, alignment);
		const auto free_pos    = aligned.value;
		if (aligned.valid && free_pos >= lower_bound && free_pos < range_end &&
		    range_end - free_pos > best_size) {
			best_addr = free_pos;
			best_size = range_end - free_pos;
		}
	}

	if (best_size == 0) {
		return false;
	}

	*phys_addr_out = best_addr;
	*size_out      = best_size;
	return true;
}

void PhysicalMemory::RemoveFreeRange(std::map<uint64_t, uint64_t>& ranges, uint64_t start,
                                     uint64_t size) {
	const auto end   = start + size;
	auto       range = ranges.upper_bound(start);
	if (range != ranges.begin()) {
		--range;
	}
	while (range != ranges.end() && range->first < end) {
		const auto range_start = range->first;
		const auto range_end   = range_start + range->second;
		if (range_end <= start) {
			++range;
			continue;
		}
		range = ranges.erase(range);
		if (range_start < start) {
			ranges.emplace(range_start, start - range_start);
		}
		if (end < range_end) {
			ranges.emplace(end, range_end - end);
		}
	}
}

void PhysicalMemory::AddFreeRange(std::map<uint64_t, uint64_t>& ranges, uint64_t start,
                                  uint64_t size) {
	auto end  = start + size;
	auto next = ranges.lower_bound(start);
	if (next != ranges.begin()) {
		auto previous = std::prev(next);
		if (previous->first + previous->second >= start) {
			start = previous->first;
			end   = std::max(end, previous->first + previous->second);
			next  = ranges.erase(previous);
		}
	}
	while (next != ranges.end() && next->first <= end) {
		end  = std::max(end, next->first + next->second);
		next = ranges.erase(next);
	}
	ranges.emplace(start, end - start);
}

bool PhysicalMemory::ReserveAutomatic(uint64_t size, PhysicalRanges* ranges) {
	Common::LockGuard lock(m_mutex);
	for (const auto& [start, available]: m_automatic_free) {
		const auto length = std::min(size, available);
		ranges->emplace_back(start, length);
		size -= length;
		if (size == 0) {
			for (const auto& [offset, length]: *ranges) {
				RemoveFreeRange(m_automatic_free, offset, length);
			}
			return true;
		}
	}
	ranges->clear();
	return false;
}

void PhysicalMemory::RestoreAutomatic(const PhysicalRanges& ranges) {
	Common::LockGuard lock(m_mutex);
	for (const auto& [start, size]: ranges) {
		AddFreeRange(m_automatic_free, start, size);
	}
}

void PhysicalMemory::ReclaimAutomatic(uint64_t start, uint64_t size) {
	const auto end   = start + size;
	auto       owner = m_physical.upper_bound(start);
	if (owner != m_physical.begin()) {
		--owner;
	}
	bool automatic = false;
	for (; owner != m_physical.end() && owner->first < end; ++owner) {
		const auto& block = owner->second;
		if (block.kind != AllocationKind::Automatic || block.start_addr + block.size <= start) {
			continue;
		}
		const auto first = std::max(start, block.start_addr);
		const auto last  = std::min(end, block.start_addr + block.size);
		AddFreeRange(m_automatic_free, first, last - first);
		automatic = true;
	}
	if (automatic) {
		const auto keep_mapped = [&](const AllocatedBlock& mapping) {
			const auto first = std::max(start, mapping.start_addr);
			const auto last  = std::min(end, mapping.start_addr + mapping.size);
			if (first < last) {
				RemoveFreeRange(m_automatic_free, first, last - first);
			}
		};
		const int mode = UnmapIndexMode();
		if (mode == 0) {
			for (const auto& mapping: m_mappings) {
				keep_mapped(mapping);
			}
		} else {
			// The removals commute, so their order (by class and physical address here, list
			// order before) does not change the free ranges.
			std::map<uint64_t, uint64_t> walked;
			if (mode == 2) {
				walked = m_automatic_free;
				for (const auto& mapping: m_mappings) {
					const auto first = std::max(start, mapping.start_addr);
					const auto last  = std::min(end, mapping.start_addr + mapping.size);
					if (first < last) {
						RemoveFreeRange(walked, first, last - first);
					}
				}
			}
			ForEachPhysOverlap(start, end, [&](MappingList::iterator mapping) { keep_mapped(*mapping); });
			if (mode == 2 && walked != m_automatic_free) {
				EXIT("PhysicalMemory: the physical index and the walk leave different free ranges at 0x%016" PRIx64
				     "+0x%" PRIx64 "\n",
				     start, size);
			}
		}
	}
}

int PhysicalMemory::UnmapIndexMode() {
	static const int mode = [] {
		const char* value = std::getenv("KYTY_UNMAP_INDEX");
		if (value == nullptr) {
			return 1;
		}
		return value[0] == '0' ? 0 : (std::strcmp(value, "verify") == 0 ? 2 : 1);
	}();
	return mode;
}

template <typename Function>
void PhysicalMemory::ForEachPhysOverlap(uint64_t start, uint64_t end, Function&& function) {
	for (uint32_t c = 0; c < PhysClasses; c++) {
		const auto& index = m_by_phys[c];
		if (index.empty()) {
			continue;
		}
		// No mapping of this class is larger than 2^c (the last class: any size, asked whole).
		const uint64_t reach = uint64_t {1} << c;
		const uint64_t from  = c + 1 == PhysClasses || start < reach ? 0 : start - reach + 1;
		for (auto it = index.lower_bound(from); it != index.end() && it->first < end; ++it) {
			const auto& mapping = *it->second;
			if (mapping.size != 0 && mapping.start_addr + mapping.size > start) {
				function(it->second);
			}
		}
	}
}

std::vector<PhysicalMemory::MappingList::iterator> PhysicalMemory::WalkVaddrOverlap(uint64_t vaddr,
                                                                                    uint64_t len) {
	std::vector<MappingList::iterator> found;
	for (auto it = m_mappings.begin(); it != m_mappings.end(); ++it) {
		if (VirtualRangesOverlap(vaddr, len, it->map_vaddr, it->map_size)) {
			found.push_back(it);
		}
	}
	return found;
}

template <typename Function>
bool PhysicalMemory::ForEachVaddrOverlap(uint64_t vaddr, uint64_t len, Function&& function) {
	const int mode = UnmapIndexMode();
	if (mode == 0 || !m_vaddr_disjoint || len == 0 || UINT64_MAX - vaddr < len) {
		return false;
	}
	// Disjoint mappings in address order: the one that begins at or below vaddr, and those that
	// begin inside the range. Collected first: the callers may change the list.
	std::vector<MappingList::iterator> found;
	auto                               at = m_by_vaddr.upper_bound(vaddr);
	if (at != m_by_vaddr.begin()) {
		--at;
	}
	for (; at != m_by_vaddr.end() && at->first < vaddr + len; ++at) {
		if (VirtualRangesOverlap(vaddr, len, at->second->map_vaddr, at->second->map_size)) {
			found.push_back(at->second);
		}
	}
	if (mode == 2) {
		auto walked = WalkVaddrOverlap(vaddr, len);
		auto sorted = found;
		const auto by_node = [](MappingList::iterator a, MappingList::iterator b) { return &*a < &*b; };
		std::sort(walked.begin(), walked.end(), by_node);
		std::sort(sorted.begin(), sorted.end(), by_node);
		if (walked != sorted) {
			EXIT("PhysicalMemory: the guest-address index and the walk find different mappings at 0x%016" PRIx64
			     "+0x%" PRIx64 " (%zu and %zu)\n",
			     vaddr, len, sorted.size(), walked.size());
		}
	}
	for (const auto it: found) {
		function(it);
	}
	return true;
}

void PhysicalMemory::ReportSizes() {
	static const auto start = std::chrono::steady_clock::now();
	static auto       last  = start;
	const auto        now   = std::chrono::steady_clock::now();
	if (now - last < std::chrono::seconds(60)) {
		return;
	}
	last = now;
	uint64_t largest = 0;
	uint32_t classes = 0;
	for (uint32_t c = 0; c < PhysClasses; c++) {
		if (!m_by_phys[c].empty()) {
			classes++;
			largest = c;
		}
	}
	std::fprintf(stderr,
	             "[direct-map] t=%.0f mappings %zu (in %u size classes, the largest up to 2^%llu bytes; guest index %zu%s) | "
	             "physical blocks %zu | free ranges %zu, automatic free %zu | host ranges %zu\n",
	             std::chrono::duration<double>(now - start).count(), m_mappings.size(), classes,
	             static_cast<unsigned long long>(largest), m_by_vaddr.size(),
	             m_vaddr_disjoint ? "" : ", off: mappings overlap", m_physical.size(), m_free.size(),
	             m_automatic_free.size(), m_host_refs.size());
}

void PhysicalMemory::IndexAdd(MappingList::iterator it) {
	const auto& b = *it;
	m_by_phys[PhysClass(b.size)].emplace(b.start_addr, it);
	if (b.host_vaddr != 0 && b.host_size != 0) {
		m_host_refs[{b.host_vaddr, b.host_size}]++;
	}
	if (!m_vaddr_disjoint) {
		return;
	}
	// Disjoint from its neighbours in guest-address order (and not empty: an empty mapping holds
	// no address, but it would hide the one below it from FindForUnmap).
	const auto next = m_by_vaddr.lower_bound(b.map_vaddr);
	bool       ok   = b.map_size != 0 && (next == m_by_vaddr.end() || next->first >= b.map_vaddr + b.map_size);
	if (ok && next != m_by_vaddr.begin()) {
		const auto& below = *std::prev(next)->second;
		ok                = below.map_vaddr + below.map_size <= b.map_vaddr;
	}
	if (ok) {
		m_by_vaddr.emplace_hint(next, b.map_vaddr, it);
	} else {
		m_vaddr_disjoint = false;
		m_by_vaddr.clear();
		std::fprintf(stderr,
		             "[unmap-index] mappings overlap in guest addresses (0x%" PRIx64 "+0x%" PRIx64
		             "): unmaps search every mapping from now on, as before v438zk\n",
		             b.map_vaddr, b.map_size);
	}
}

void PhysicalMemory::IndexRemove(MappingList::iterator it) {
	const auto& b = *it;
	// In the class of its size when it was added: its size now, or a larger one (it shrank).
	// The smaller classes are asked last, only so that a mistake here cannot leave the entry.
	bool       removed = false;
	const auto own     = PhysClass(b.size);
	for (uint32_t n = 0; n < PhysClasses && !removed; n++) {
		const uint32_t c = (own + n) % PhysClasses;
		for (auto [at, last] = m_by_phys[c].equal_range(b.start_addr); at != last; ++at) {
			if (at->second == it) {
				m_by_phys[c].erase(at);
				removed = true;
				break;
			}
		}
	}
	EXIT_IF(!removed);
	if (b.host_vaddr != 0 && b.host_size != 0) {
		if (const auto refs = m_host_refs.find({b.host_vaddr, b.host_size});
		    refs != m_host_refs.end() && --refs->second == 0) {
			m_host_refs.erase(refs);
		}
	}
	if (m_vaddr_disjoint) {
		if (const auto at = m_by_vaddr.find(b.map_vaddr); at != m_by_vaddr.end() && at->second == it) {
			m_by_vaddr.erase(at);
		}
	}
}

// The first mapping in list order that holds [vaddr, vaddr + size), or end().
PhysicalMemory::MappingList::iterator PhysicalMemory::FindForUnmap(uint64_t vaddr, uint64_t size) {
	const auto holds = [vaddr, size](const AllocatedBlock& b) {
		return !(vaddr < b.map_vaddr || vaddr >= b.map_vaddr + b.map_size || size > b.map_vaddr + b.map_size - vaddr);
	};
	const auto search = [&] {
		return std::find_if(m_mappings.begin(), m_mappings.end(), holds);
	};
	const int mode = UnmapIndexMode();
	if (mode == 0 || !m_vaddr_disjoint) {
		return search();
	}
	// Disjoint mappings: only the one with the highest start at or below vaddr can hold it.
	auto       found = m_mappings.end();
	const auto above = m_by_vaddr.upper_bound(vaddr);
	if (above != m_by_vaddr.begin() && holds(*std::prev(above)->second)) {
		found = std::prev(above)->second;
	}
	if (mode == 2 && found != search()) {
		EXIT("PhysicalMemory: the unmap index and the search disagree at 0x%016" PRIx64 "+0x%" PRIx64 "\n", vaddr, size);
	}
	return found;
}

bool PhysicalMemory::HostRangeMapped(uint64_t host_vaddr, uint64_t host_size) {
	const auto search = [&] {
		return std::any_of(m_mappings.begin(), m_mappings.end(), [host_vaddr, host_size](const auto& block) {
			return block.host_vaddr == host_vaddr && block.host_size == host_size;
		});
	};
	const int mode = UnmapIndexMode();
	if (mode == 0) {
		return search();
	}
	const bool mapped = m_host_refs.contains({host_vaddr, host_size});
	if (mode == 2 && mapped != search()) {
		EXIT("PhysicalMemory: the host-range count and the search disagree at 0x%016" PRIx64 "+0x%" PRIx64 "\n",
		     host_vaddr, host_size);
	}
	return mapped;
}

bool PhysicalMemory::Release(uint64_t start, size_t len, uint64_t* vaddr, uint64_t* size,
                             GpuAccessMode* gpu_mode) {
	EXIT_IF(vaddr == nullptr);
	EXIT_IF(size == nullptr);
	EXIT_IF(gpu_mode == nullptr);

	Common::LockGuard lock(m_mutex);

	auto next = m_physical.upper_bound(start);
	if (next == m_physical.begin()) {
		return false;
	}
	auto  it = std::prev(next);
	auto& b  = it->second;
	if (b.kind == AllocationKind::Pooled || start < b.start_addr ||
	    start >= b.start_addr + b.size || len > b.start_addr + b.size - start) {
		return false;
	}

	if (b.kind == AllocationKind::Automatic) {
		RemoveFreeRange(m_automatic_free, start, len);
	}

	if (start == b.start_addr && len == b.size) {
		*vaddr    = b.map_vaddr;
		*size     = b.map_size;
		*gpu_mode = b.gpu_mode;

		m_physical.erase(it);
		AddFreeRange(m_free, start, len);
		return true;
	}
	if (start > b.start_addr && start + len < b.start_addr + b.size) {
		auto old_start = b.start_addr;
		auto old_end   = b.start_addr + b.size;

		*vaddr    = (b.map_vaddr != 0 ? b.map_vaddr + (start - old_start) : 0);
		*size     = (b.map_vaddr != 0 ? len : 0);
		*gpu_mode = b.gpu_mode;

		AllocatedBlock right = b;
		right.start_addr     = start + len;
		right.size           = old_end - right.start_addr;
		if (right.map_vaddr != 0) {
			right.map_vaddr += right.start_addr - old_start;
			right.map_size = right.size;
		}

		b.size = start - old_start;
		if (b.map_vaddr != 0) {
			b.map_size = b.size;
		}

		m_physical.emplace(right.start_addr, right);
		AddFreeRange(m_free, start, len);
		return true;
	}
	if (start == b.start_addr && len < b.size) {
		*vaddr    = b.map_vaddr;
		*size     = (b.map_vaddr != 0 ? len : 0);
		*gpu_mode = b.gpu_mode;

		AllocatedBlock remaining = b;
		m_physical.erase(it);
		remaining.start_addr += len;
		remaining.size -= len;
		if (remaining.map_vaddr != 0) {
			remaining.map_vaddr += len;
			remaining.map_size -= len;
		}
		m_physical.emplace(remaining.start_addr, remaining);
		AddFreeRange(m_free, start, len);
		return true;
	}
	if (start > b.start_addr && start + len == b.start_addr + b.size) {
		*vaddr    = (b.map_vaddr != 0 ? b.map_vaddr + (start - b.start_addr) : 0);
		*size     = (b.map_vaddr != 0 ? len : 0);
		*gpu_mode = b.gpu_mode;

		b.size = start - b.start_addr;
		if (b.map_vaddr != 0) {
			b.map_size = b.size;
		}
		AddFreeRange(m_free, start, len);
		return true;
	}

	return false;
}

bool PhysicalMemory::Map(uint64_t vaddr, uint64_t phys_addr, size_t len, int prot,
                         VirtualMemory::Mode mode, GpuAccessMode gpu_mode) {
	Common::LockGuard lock(m_mutex);

	if (len == 0 || UINT64_MAX - phys_addr < len) {
		return false;
	}

	auto current = phys_addr;
	auto next    = m_physical.upper_bound(current);
	if (next == m_physical.begin()) {
		return false;
	}
	auto first = std::prev(next);
	bool has_automatic = false;
	while (current < phys_addr + len) {
		auto block = m_physical.upper_bound(current);
		if (block == m_physical.begin()) {
			return false;
		}
		--block;
		const auto block_end = block->second.start_addr + block->second.size;
		if (block->second.kind == AllocationKind::Pooled || current < block->second.start_addr ||
		    current >= block_end) {
			return false;
		}
		has_automatic |= block->second.kind == AllocationKind::Automatic;
		current = std::min<uint64_t>(phys_addr + len, block_end);
		if (current < phys_addr + len) {
			const auto following = std::next(block);
			if (following == m_physical.end() || following->second.start_addr != current) {
				return false;
			}
		}
	}

	AllocatedBlock mapping = first->second;
	mapping.start_addr     = phys_addr;
	mapping.size           = len;
	mapping.map_vaddr      = vaddr;
	mapping.map_size       = len;
	mapping.host_vaddr     = vaddr;
	mapping.host_size      = len;
	mapping.prot           = prot;
	mapping.mode           = mode;
	mapping.gpu_mode       = gpu_mode;
	m_mappings.push_back(mapping);
	IndexAdd(std::prev(m_mappings.end()));
	ReportSizes();
	if (has_automatic) {
		RemoveFreeRange(m_automatic_free, phys_addr, len);
	}

	return true;
}

bool PhysicalMemory::CanMapDirect(uint64_t phys_addr, size_t len) {
	Common::LockGuard lock(m_mutex);

	if (len == 0 || UINT64_MAX - phys_addr < len) {
		return false;
	}

	const auto end     = phys_addr + len;
	auto       current = phys_addr;
	while (current < end) {
		auto block = m_physical.upper_bound(current);
		if (block == m_physical.begin()) {
			return false;
		}
		--block;
		const auto block_end = block->second.start_addr + block->second.size;
		if (block->second.kind == AllocationKind::Pooled || current < block->second.start_addr ||
		    current >= block_end) {
			return false;
		}
		current = std::min(end, block_end);
		if (current < end) {
			const auto following = std::next(block);
			if (following == m_physical.end() || following->second.start_addr != current) {
				return false;
			}
		}
	}
	return true;
}

bool PhysicalMemory::ReleasePoolExpansion(uint64_t phys_addr, size_t len) {
	Common::LockGuard lock(m_mutex);
	const auto        it = m_physical.find(phys_addr);
	if (it == m_physical.end() || it->second.kind != AllocationKind::Pooled ||
	    it->second.size != len) {
		return false;
	}
	m_physical.erase(it);
	AddFreeRange(m_free, phys_addr, len);
	return true;
}

bool PhysicalMemory::GetAllocatedSpan(uint64_t phys_addr, size_t len,
                                      std::vector<AllocatedBlock>* blocks) {
	EXIT_IF(blocks == nullptr);
	blocks->clear();
	if (len == 0 || UINT64_MAX - phys_addr < len) {
		return false;
	}

	Common::LockGuard lock(m_mutex);
	const auto        end     = phys_addr + len;
	auto              current = phys_addr;
	while (current < end) {
		auto block = m_physical.upper_bound(current);
		if (block == m_physical.begin()) {
			blocks->clear();
			return false;
		}
		--block;
		const auto block_end = block->second.start_addr + block->second.size;
		if (block->second.kind == AllocationKind::Pooled || current < block->second.start_addr ||
		    current >= block_end) {
			blocks->clear();
			return false;
		}

		auto part       = block->second;
		part.start_addr = current;
		part.size       = std::min(end, block_end) - current;
		blocks->push_back(part);
		current += part.size;
		if (current < end) {
			const auto following = std::next(block);
			if (following == m_physical.end() || following->second.start_addr != current) {
				blocks->clear();
				return false;
			}
		}
	}
	return true;
}

bool PhysicalMemory::Unmap(uint64_t vaddr, uint64_t size, GpuAccessMode* gpu_mode,
                           uint64_t* host_vaddr_to_release) {
#if defined(KYTY_VIRTUAL_MEMORY_ALLOCATION_TESTS)
	if (g_test_physical_memory_unmaps_before_failure == 0) {
		g_test_physical_memory_unmaps_before_failure = UINT32_MAX;
		return false;
	}
	if (g_test_physical_memory_unmaps_before_failure != UINT32_MAX) {
		g_test_physical_memory_unmaps_before_failure--;
	}
#endif

	EXIT_IF(gpu_mode == nullptr);

	Common::LockGuard lock(m_mutex);

	if (host_vaddr_to_release != nullptr) {
		*host_vaddr_to_release = 0;
	}

	auto set_host_release_if_last = [this, host_vaddr_to_release](uint64_t host_vaddr,
	                                                              uint64_t host_size) {
		if (host_vaddr_to_release == nullptr || host_vaddr == 0 || host_size == 0) {
			return;
		}
		if (!HostRangeMapped(host_vaddr, host_size)) {
			*host_vaddr_to_release = host_vaddr;
		}
	};

	// v438zk: found through the index (FindForUnmap); what is done with it is as before, with the
	// indexes following every change of a mapping's start or of the list.
	if (const auto it = FindForUnmap(vaddr, size); it != m_mappings.end()) {
		auto& b = *it;
		*gpu_mode             = b.gpu_mode;
		const auto phys_addr  = b.start_addr + vaddr - b.map_vaddr;
		const auto host_vaddr = b.host_vaddr;
		const auto host_size  = b.host_size;
		if (vaddr == b.map_vaddr && size == b.map_size) {
			IndexRemove(it);
			m_mappings.erase(it);
			set_host_release_if_last(host_vaddr, host_size);
		} else if (vaddr > b.map_vaddr && vaddr + size < b.map_vaddr + b.map_size) {
			AllocatedBlock right = b;
			right.start_addr += (vaddr + size) - b.map_vaddr;
			right.size      = b.map_vaddr + b.map_size - (vaddr + size);
			right.map_size  = right.size;
			right.map_vaddr = vaddr + size;
			b.size     = vaddr - b.map_vaddr; // shrinks in place: its keys stay
			b.map_size = b.size;
			m_mappings.push_back(right);
			IndexAdd(std::prev(m_mappings.end()));
		} else if (vaddr == b.map_vaddr) {
			IndexRemove(it);
			b.start_addr += size;
			b.size -= size;
			b.map_vaddr += size;
			b.map_size -= size;
			IndexAdd(it);
		} else {
			b.size     = vaddr - b.map_vaddr; // shrinks in place: its keys stay
			b.map_size = b.size;
		}
		ReclaimAutomatic(phys_addr, size);
		return true;
	}

	return false;
}

void PhysicalMemory::ProtectMapping(uint64_t vaddr, uint64_t size, int prot,
                                    VirtualMemory::Mode mode, GpuAccessMode gpu_mode) {
	Common::LockGuard lock(m_mutex);
	if (size == 0 || UINT64_MAX - vaddr < size) {
		return;
	}

	// v438zk: in place. Each mapping the range touches becomes its left, middle and right parts
	// at its own position, the order the rebuilt vector had.
	const auto end = vaddr + size;
	// v438zm: the mappings the range touches come from the guest-address index when it can answer;
	// what happens to each is unchanged, and it happens at the mapping's own place in the list.
	const auto split = [&](MappingList::iterator it) {
		const AllocatedBlock block     = *it;
		const auto           block_end = block.map_vaddr + block.map_size;
		IndexRemove(it);
		const auto overlap_start = std::max(vaddr, block.map_vaddr);
		const auto overlap_end   = std::min(end, block_end);
		if (block.map_vaddr < overlap_start) {
			auto left     = block;
			left.size     = overlap_start - block.map_vaddr;
			left.map_size = left.size;
			IndexAdd(m_mappings.insert(it, left));
		}
		auto middle       = block;
		middle.start_addr = block.start_addr + overlap_start - block.map_vaddr;
		middle.size       = overlap_end - overlap_start;
		middle.map_vaddr  = overlap_start;
		middle.map_size   = middle.size;
		middle.prot       = prot;
		middle.mode       = mode;
		middle.gpu_mode   = gpu_mode;
		*it               = middle;
		IndexAdd(it);
		++it;
		if (overlap_end < block_end) {
			auto right       = block;
			right.start_addr = block.start_addr + overlap_end - block.map_vaddr;
			right.size       = block_end - overlap_end;
			right.map_vaddr  = overlap_end;
			right.map_size   = right.size;
			IndexAdd(m_mappings.insert(it, right));
		}
	};
	if (ForEachVaddrOverlap(vaddr, size, split)) {
		return;
	}
	for (auto it = m_mappings.begin(); it != m_mappings.end();) {
		const auto next = std::next(it);
		if (VirtualRangesOverlap(vaddr, size, it->map_vaddr, it->map_size)) {
			split(it); // its right part, if any, goes in before `next`
		}
		it = next;
	}
}

bool PhysicalMemory::Find(uint64_t phys_addr, bool next, AllocatedBlock* out) {
	EXIT_IF(out == nullptr);

	Common::LockGuard lock(m_mutex);

	auto following = m_physical.upper_bound(phys_addr);
	if (following != m_physical.begin()) {
		const auto& block = std::prev(following)->second;
		if (phys_addr < block.start_addr + block.size) {
			*out = block;
			return true;
		}
	}

	if (next && following != m_physical.end()) {
		*out = following->second;
		return true;
	}

	return false;
}

std::vector<PhysicalMemory::AllocatedBlock> PhysicalMemory::FindMappings(uint64_t phys_addr,
                                                                         size_t   len) {
	Common::LockGuard lock(m_mutex);

	std::vector<AllocatedBlock> mappings;
	const auto                  add = [&](const AllocatedBlock& m) {
		if (!VirtualRangesOverlap(phys_addr, len, m.start_addr, m.size)) {
			return;
		}

		const uint64_t overlap_start = std::max<uint64_t>(phys_addr, m.start_addr);
		const uint64_t overlap_end   = std::min<uint64_t>(phys_addr + len, m.start_addr + m.size);
		AllocatedBlock part          = m;
		part.start_addr              = overlap_start;
		part.size                    = overlap_end - overlap_start;
		part.map_vaddr += overlap_start - m.start_addr;
		part.map_size = part.size;
		mappings.push_back(part);
	};
	const auto by_vaddr = [](const auto& a, const auto& b) { return a.map_vaddr < b.map_vaddr; };
	// v438zm: from the physical index while the mappings are disjoint in guest addresses (the
	// parts then have different map_vaddr, so the sort below has one result whatever the order
	// they were found in). Otherwise, and for a range that wraps, the walk as before.
	const int mode = UnmapIndexMode();
	if (mode != 0 && m_vaddr_disjoint && len != 0 && UINT64_MAX - phys_addr >= len) {
		ForEachPhysOverlap(phys_addr, phys_addr + len, [&](MappingList::iterator m) { add(*m); });
		std::sort(mappings.begin(), mappings.end(), by_vaddr);
		if (mode == 2) {
			auto found = std::move(mappings);
			mappings.clear();
			for (const auto& m: m_mappings) {
				add(m);
			}
			std::sort(mappings.begin(), mappings.end(), by_vaddr);
			const bool same = found.size() == mappings.size() &&
			                  std::equal(found.begin(), found.end(), mappings.begin(), [](const auto& a, const auto& b) {
				                  return a.start_addr == b.start_addr && a.size == b.size && a.map_vaddr == b.map_vaddr &&
				                         a.map_size == b.map_size && a.host_vaddr == b.host_vaddr &&
				                         a.host_size == b.host_size && a.prot == b.prot && a.mode == b.mode &&
				                         a.gpu_mode == b.gpu_mode && a.memory_type == b.memory_type &&
				                         a.kind == b.kind && std::memcmp(a.name, b.name, sizeof(a.name)) == 0;
			                  });
			if (!same) {
				EXIT("PhysicalMemory: the physical index and the walk find different mappings at 0x%016" PRIx64
				     "+0x%zx\n",
				     phys_addr, len);
			}
		}
		return mappings;
	}
	for (const auto& m: m_mappings) {
		add(m);
	}

	std::sort(mappings.begin(), mappings.end(), by_vaddr);
	return mappings;
}

bool PhysicalMemory::Find(uint64_t vaddr, uint64_t* base_addr, size_t* len, int* prot,
                          VirtualMemory::Mode* mode, GpuAccessMode* gpu_mode) {
	Common::LockGuard lock(m_mutex);

	// After Z0mbieee547/KytyPS5-zm-perf 3e95adcc7: the lookup by guest address goes through the
	// m_by_vaddr index (O(log N)) while the mappings are disjoint, as Unmap does (FindForUnmap with
	// one byte is the same test, and with KYTY_UNMAP_INDEX=verify it is checked against the walk).
	// KYTY_UNMAP_INDEX=0 or KYTY_FIND_INDEX=0: the walk over every mapping, as before.
	static const bool find_index = [] {
		const char* value = std::getenv("KYTY_FIND_INDEX");
		return value == nullptr || value[0] != '0';
	}();
	if (find_index && UnmapIndexMode() != 0 && m_vaddr_disjoint) {
		const auto it = FindForUnmap(vaddr, 1);
		if (it == m_mappings.end()) {
			return false;
		}
		const auto& b = *it;
		if (base_addr != nullptr) *base_addr = b.map_vaddr;
		if (len != nullptr) *len = b.map_size;
		if (prot != nullptr) *prot = b.prot;
		if (mode != nullptr) *mode = b.mode;
		if (gpu_mode != nullptr) *gpu_mode = b.gpu_mode;
		return true;
	}

	return std::any_of(m_mappings.begin(), m_mappings.end(),
	                   [vaddr, base_addr, len, prot, mode, gpu_mode](auto& b) {
		                   if (vaddr >= b.map_vaddr && vaddr < b.map_vaddr + b.map_size) {
			                   if (base_addr != nullptr) {
				                   *base_addr = b.map_vaddr;
			                   }
			                   if (len != nullptr) {
				                   *len = b.map_size;
			                   }
			                   if (prot != nullptr) {
				                   *prot = b.prot;
			                   }
			                   if (mode != nullptr) {
				                   *mode = b.mode;
			                   }
			                   if (gpu_mode != nullptr) {
				                   *gpu_mode = b.gpu_mode;
			                   }

			                   return true;
		                   }
		                   return false;
	                   });
}

void PhysicalMemory::SetVirtualRangeName(uint64_t vaddr, uint64_t len, const char* name) {
	Common::LockGuard lock(m_mutex);

	if (ForEachVaddrOverlap(vaddr, len, [&](MappingList::iterator b) { CopyVirtualRangeName(b->name, name); })) {
		return;
	}
	for (auto& b: m_mappings) {
		if (VirtualRangesOverlap(vaddr, len, b.map_vaddr, b.map_size)) {
			CopyVirtualRangeName(b.name, name);
		}
	}
}

bool FlexibleMemory::Map(uint64_t vaddr, size_t len, int prot, VirtualMemory::Mode mode,
                         GpuAccessMode gpu_mode, const char* name) {
	Common::LockGuard lock(m_mutex);

	const auto available = (Size() >= m_allocated_total ? Size() - m_allocated_total : 0);
	if (len == 0 || len > available) {
		LOGF_COLOR(Log::Color::Red,
		           "\t flexible memory exhausted: configured = 0x%016" PRIx64
		           ", allocated = 0x%016" PRIx64 ", available = 0x%016" PRIx64
		           ", requested = 0x%016" PRIx64 "\n",
		           Size(), m_allocated_total, available, static_cast<uint64_t>(len));
		return false;
	}

	std::vector<AllocatedBlock> blocks;
	auto                        current   = vaddr;
	auto                        remaining = static_cast<uint64_t>(len);
	for (const auto& [backing_offset, free_size]: m_free) {
		if (remaining == 0) {
			break;
		}
		const auto     chunk = std::min(remaining, free_size);
		AllocatedBlock block {};
		block.map_vaddr      = current;
		block.map_size       = chunk;
		block.backing_offset = backing_offset;
		block.host_vaddr     = vaddr;
		block.host_size      = len;
		block.prot           = prot;
		block.mode           = mode;
		block.gpu_mode       = gpu_mode;
		CopyVirtualRangeName(block.name, name);
		blocks.push_back(block);
		current += chunk;
		remaining -= chunk;
	}
	if (remaining != 0) {
		return false;
	}

	std::vector<AllocatedBlock> mapped;
	for (const auto& block: blocks) {
		if (!g_guest_address_space->ZeroBacking(block.backing_offset, block.map_size)) {
			for (auto it = mapped.rbegin(); it != mapped.rend(); ++it) {
				EXIT_IF(!g_guest_address_space->UnmapBacking(it->map_vaddr, it->map_size));
			}
			return false;
		}
		if (!g_guest_address_space->MapBacking(block.map_vaddr, block.map_size,
		                                       block.backing_offset, block.mode)) {
			for (auto it = mapped.rbegin(); it != mapped.rend(); ++it) {
				EXIT_IF(!g_guest_address_space->UnmapBacking(it->map_vaddr, it->map_size));
			}
			return false;
		}
		mapped.push_back(block);
	}

	for (const auto& block: blocks) {
		auto next = m_free.upper_bound(block.backing_offset);
		EXIT_IF(next == m_free.begin());
		auto range = std::prev(next);
		EXIT_IF(block.backing_offset < range->first ||
		        block.map_size > range->first + range->second - block.backing_offset);
		ConsumeFreeRange(range, block.backing_offset, block.map_size);
		m_allocated.push_back(block);
	}
	std::sort(m_allocated.begin(), m_allocated.end(),
	          [](const auto& left, const auto& right) { return left.map_vaddr < right.map_vaddr; });
	m_allocated_total += len;

	return true;
}

bool FlexibleMemory::Unmap(uint64_t vaddr, uint64_t size, GpuAccessMode* gpu_mode,
                           uint64_t* host_vaddr_to_release) {
	EXIT_IF(gpu_mode == nullptr);

	Common::LockGuard lock(m_mutex);

	if (host_vaddr_to_release != nullptr) {
		*host_vaddr_to_release = 0;
	}
	if (size == 0 || UINT64_MAX - vaddr < size) {
		return false;
	}

	const auto end     = vaddr + size;
	auto       current = vaddr;
	bool       found   = false;
	for (const auto& block: m_allocated) {
		if (block.map_vaddr + block.map_size <= current) {
			continue;
		}
		if (block.map_vaddr > current || block.map_vaddr >= end) {
			break;
		}
		if (!found) {
			*gpu_mode = block.gpu_mode;
			found     = true;
		}
		current = std::min(end, block.map_vaddr + block.map_size);
		if (current == end) {
			break;
		}
	}
	if (!found || current != end || !g_guest_address_space->UnmapBacking(vaddr, size)) {
		return false;
	}

	std::vector<AllocatedBlock> remaining;
	remaining.reserve(m_allocated.size() + 1);
	uint64_t removed = 0;
	for (const auto& block: m_allocated) {
		const auto block_end = block.map_vaddr + block.map_size;
		if (!VirtualRangesOverlap(vaddr, size, block.map_vaddr, block.map_size)) {
			remaining.push_back(block);
			continue;
		}
		const auto overlap_start = std::max(vaddr, block.map_vaddr);
		const auto overlap_end   = std::min(end, block_end);
		const auto overlap_size  = overlap_end - overlap_start;
		AddFreeRange(block.backing_offset + overlap_start - block.map_vaddr, overlap_size);
		removed += overlap_size;

		if (block.map_vaddr < overlap_start) {
			auto left     = block;
			left.map_size = overlap_start - block.map_vaddr;
			remaining.push_back(left);
		}
		if (overlap_end < block_end) {
			auto right           = block;
			right.map_vaddr      = overlap_end;
			right.map_size       = block_end - overlap_end;
			right.backing_offset = block.backing_offset + overlap_end - block.map_vaddr;
			remaining.push_back(right);
		}
	}
	EXIT_IF(removed != size || removed > m_allocated_total);
	m_allocated = std::move(remaining);
	m_allocated_total -= removed;
	return true;
}

void FlexibleMemory::ConsumeFreeRange(std::map<uint64_t, uint64_t>::iterator range, uint64_t start,
                                      uint64_t size) {
	const auto range_start = range->first;
	const auto range_end   = range->first + range->second;
	m_free.erase(range);
	if (range_start < start) {
		m_free.emplace(range_start, start - range_start);
	}
	if (start + size < range_end) {
		m_free.emplace(start + size, range_end - start - size);
	}
}

void FlexibleMemory::AddFreeRange(uint64_t start, uint64_t size) {
	auto end  = start + size;
	auto next = m_free.lower_bound(start);
	if (next != m_free.begin()) {
		auto previous = std::prev(next);
		if (previous->first + previous->second >= start) {
			start = previous->first;
			end   = std::max(end, previous->first + previous->second);
			next  = m_free.erase(previous);
		}
	}
	while (next != m_free.end() && next->first <= end) {
		end  = std::max(end, next->first + next->second);
		next = m_free.erase(next);
	}
	m_free.emplace(start, end - start);
}

bool FlexibleMemory::Snapshot(uint64_t vaddr, uint64_t size, std::vector<AllocatedBlock>* blocks) {
	EXIT_IF(blocks == nullptr);
	Common::LockGuard lock(m_mutex);
	blocks->clear();
	if (size == 0 || UINT64_MAX - vaddr < size) {
		return false;
	}

	const auto end     = vaddr + size;
	auto       current = vaddr;
	for (const auto& block: m_allocated) {
		const auto block_end = block.map_vaddr + block.map_size;
		if (block_end <= current) {
			continue;
		}
		if (block.map_vaddr > current || block.map_vaddr >= end) {
			break;
		}
		const auto part_end = std::min(end, block_end);
		auto       part     = block;
		part.map_vaddr      = current;
		part.map_size       = part_end - current;
		part.backing_offset += current - block.map_vaddr;
		blocks->push_back(part);
		current = part_end;
		if (current == end) {
			return true;
		}
	}
	blocks->clear();
	return false;
}

bool FlexibleMemory::Restore(const std::vector<AllocatedBlock>& blocks) {
	Common::LockGuard lock(m_mutex);
	if (blocks.empty()) {
		return false;
	}

	for (const auto& block: blocks) {
		auto next = m_free.upper_bound(block.backing_offset);
		if (next == m_free.begin()) {
			return false;
		}
		const auto range = std::prev(next);
		if (block.backing_offset < range->first ||
		    block.map_size > range->first + range->second - block.backing_offset) {
			return false;
		}
	}

	std::vector<AllocatedBlock> mapped;
	for (const auto& block: blocks) {
		if (!g_guest_address_space->MapBacking(block.map_vaddr, block.map_size,
		                                       block.backing_offset, block.mode)) {
			for (auto it = mapped.rbegin(); it != mapped.rend(); ++it) {
				EXIT_IF(!g_guest_address_space->UnmapBacking(it->map_vaddr, it->map_size));
			}
			return false;
		}
		mapped.push_back(block);
	}

	for (const auto& block: blocks) {
		auto next = m_free.upper_bound(block.backing_offset);
		EXIT_IF(next == m_free.begin());
		auto range = std::prev(next);
		ConsumeFreeRange(range, block.backing_offset, block.map_size);
		m_allocated.push_back(block);
		m_allocated_total += block.map_size;
	}
	std::sort(m_allocated.begin(), m_allocated.end(),
	          [](const auto& left, const auto& right) { return left.map_vaddr < right.map_vaddr; });
	return true;
}

void FlexibleMemory::Protect(uint64_t vaddr, uint64_t size, int prot, VirtualMemory::Mode mode,
                             GpuAccessMode gpu_mode) {
	Common::LockGuard lock(m_mutex);
	if (size == 0 || UINT64_MAX - vaddr < size) {
		return;
	}

	const auto                  end = vaddr + size;
	std::vector<AllocatedBlock> updated;
	updated.reserve(m_allocated.size() + 2);
	for (const auto& block: m_allocated) {
		const auto block_end = block.map_vaddr + block.map_size;
		if (!VirtualRangesOverlap(vaddr, size, block.map_vaddr, block.map_size)) {
			updated.push_back(block);
			continue;
		}
		const auto overlap_start = std::max(vaddr, block.map_vaddr);
		const auto overlap_end   = std::min(end, block_end);
		if (block.map_vaddr < overlap_start) {
			auto left     = block;
			left.map_size = overlap_start - block.map_vaddr;
			updated.push_back(left);
		}
		auto middle           = block;
		middle.map_vaddr      = overlap_start;
		middle.map_size       = overlap_end - overlap_start;
		middle.backing_offset = block.backing_offset + overlap_start - block.map_vaddr;
		middle.prot           = prot;
		middle.mode           = mode;
		middle.gpu_mode       = gpu_mode;
		updated.push_back(middle);
		if (overlap_end < block_end) {
			auto right           = block;
			right.map_vaddr      = overlap_end;
			right.map_size       = block_end - overlap_end;
			right.backing_offset = block.backing_offset + overlap_end - block.map_vaddr;
			updated.push_back(right);
		}
	}
	m_allocated = std::move(updated);
}

bool FlexibleMemory::Find(uint64_t vaddr, uint64_t* base_addr, size_t* len, int* prot,
                          VirtualMemory::Mode* mode, GpuAccessMode* gpu_mode) {
	Common::LockGuard lock(m_mutex);

	return std::any_of(m_allocated.begin(), m_allocated.end(),
	                   [vaddr, base_addr, len, prot, mode, gpu_mode](auto& b) {
		                   if (vaddr >= b.map_vaddr && vaddr < b.map_vaddr + b.map_size) {
			                   if (base_addr != nullptr) {
				                   *base_addr = b.map_vaddr;
			                   }
			                   if (len != nullptr) {
				                   *len = b.map_size;
			                   }
			                   if (prot != nullptr) {
				                   *prot = b.prot;
			                   }
			                   if (mode != nullptr) {
				                   *mode = b.mode;
			                   }
			                   if (gpu_mode != nullptr) {
				                   *gpu_mode = b.gpu_mode;
			                   }

			                   return true;
		                   }
		                   return false;
	                   });
}

void FlexibleMemory::SetVirtualRangeName(uint64_t vaddr, uint64_t len, const char* name) {
	Common::LockGuard lock(m_mutex);

	for (auto& b: m_allocated) {
		if (VirtualRangesOverlap(vaddr, len, b.map_vaddr, b.map_size)) {
			CopyVirtualRangeName(b.name, name);
		}
	}
}

void PhysicalMemory::SetVirtualRangeMemoryType(uint64_t vaddr, uint64_t len, int memory_type) {
	Common::LockGuard lock(m_mutex);

	if (ForEachVaddrOverlap(vaddr, len, [&](MappingList::iterator b) { b->memory_type = memory_type; })) {
		return;
	}
	for (auto& b: m_mappings) {
		if (VirtualRangesOverlap(vaddr, len, b.map_vaddr, b.map_size)) {
			b.memory_type = memory_type;
		}
	}
}

uint64_t FlexibleMemory::Available() {
	Common::LockGuard lock(m_mutex);

	return (Size() >= m_allocated_total ? Size() - m_allocated_total : 0);
}

void PooledMemory::AddFreeUnlocked(uint64_t start, uint64_t size) {
	if (size == 0) {
		return;
	}

	m_free.push_back({start, size});
	std::sort(m_free.begin(), m_free.end(),
	          [](const auto& left, const auto& right) { return left.start < right.start; });

	std::vector<PhysicalRange> merged;
	for (const auto& range: m_free) {
		if (!merged.empty() && range.start <= merged.back().start + merged.back().size) {
			const auto end =
			    std::max(merged.back().start + merged.back().size, range.start + range.size);
			merged.back().size = end - merged.back().start;
		} else {
			merged.push_back(range);
		}
	}
	m_free = std::move(merged);
}

void PooledMemory::Expand(uint64_t phys_addr, uint64_t size) {
	Common::LockGuard lock(m_mutex);
	m_expansions.push_back({phys_addr, size});
	AddFreeUnlocked(phys_addr, size);
}

bool PooledMemory::ReleaseExpansion(uint64_t phys_addr, uint64_t size) {
	Common::LockGuard lock(m_mutex);
	const auto        expansion = std::find_if(m_expansions.begin(), m_expansions.end(),
	                                           [phys_addr, size](const auto& range) {
		                                    return range.start == phys_addr && range.size == size;
	                                           });
	if (expansion == m_expansions.end()) {
		return false;
	}
	if (std::any_of(m_mappings.begin(), m_mappings.end(), [phys_addr, size](const auto& mapping) {
		    return VirtualRangesOverlap(phys_addr, size, mapping.phys_addr, mapping.size);
	    })) {
		return false;
	}

	const auto end = phys_addr + size;
	const auto free_range =
	    std::find_if(m_free.begin(), m_free.end(), [phys_addr, end](const auto& r) {
		    return phys_addr >= r.start && end <= r.start + r.size;
	    });
	if (free_range == m_free.end()) {
		return false;
	}

	const auto old        = *free_range;
	const auto old_end    = old.start + old.size;
	const auto left_size  = phys_addr - old.start;
	const auto right_size = old_end - end;
	m_free.erase(free_range);
	if (left_size != 0) {
		m_free.push_back({old.start, left_size});
	}
	if (right_size != 0) {
		m_free.push_back({end, right_size});
	}
	std::sort(m_free.begin(), m_free.end(),
	          [](const auto& left, const auto& right) { return left.start < right.start; });
	m_expansions.erase(expansion);
	return true;
}

bool PooledMemory::Allocate(uint64_t vaddr, uint64_t size, GpuAccessMode gpu_mode,
                            std::vector<Mapping>* mappings) {
	EXIT_IF(mappings == nullptr);
	mappings->clear();
	if (vaddr == 0 || size == 0 || UINT64_MAX - vaddr < size) {
		return false;
	}

	Common::LockGuard lock(m_mutex);
	auto              free      = m_free;
	auto              current   = vaddr;
	auto              remaining = size;
	for (auto& range: free) {
		if (remaining == 0 || range.size == 0) {
			continue;
		}
		const auto part_size = std::min(range.size, remaining);
		mappings->push_back({current, part_size, range.start, gpu_mode});
		range.start += part_size;
		range.size -= part_size;
		current += part_size;
		remaining -= part_size;
	}
	if (remaining != 0) {
		mappings->clear();
		return false;
	}

	free.erase(
	    std::remove_if(free.begin(), free.end(), [](const auto& range) { return range.size == 0; }),
	    free.end());
	m_free = std::move(free);
	m_mappings.insert(m_mappings.end(), mappings->begin(), mappings->end());
	return true;
}

bool PooledMemory::QueryUnlocked(uint64_t vaddr, uint64_t size,
                                 std::vector<Mapping>* mappings) const {
	EXIT_IF(mappings == nullptr);
	mappings->clear();
	if (vaddr == 0 || size == 0 || UINT64_MAX - vaddr < size) {
		return false;
	}

	const auto end     = vaddr + size;
	auto       current = vaddr;
	while (current < end) {
		const auto it =
		    std::find_if(m_mappings.begin(), m_mappings.end(), [current](const auto& m) {
			    return current >= m.vaddr && current < m.vaddr + m.size;
		    });
		if (it == m_mappings.end()) {
			mappings->clear();
			return false;
		}
		const auto part_size = std::min(end, it->vaddr + it->size) - current;
		mappings->push_back(
		    {current, part_size, it->phys_addr + (current - it->vaddr), it->gpu_mode});
		current += part_size;
	}
	return true;
}

bool PooledMemory::Query(uint64_t vaddr, uint64_t size, std::vector<Mapping>* mappings) {
	Common::LockGuard lock(m_mutex);
	return QueryUnlocked(vaddr, size, mappings);
}

bool PooledMemory::Release(uint64_t vaddr, uint64_t size, GpuAccessMode* gpu_mode) {
	EXIT_IF(gpu_mode == nullptr);

	Common::LockGuard    lock(m_mutex);
	std::vector<Mapping> released;
	if (!QueryUnlocked(vaddr, size, &released)) {
		return false;
	}

	*gpu_mode                = released.front().gpu_mode;
	const auto           end = vaddr + size;
	std::vector<Mapping> kept;
	for (const auto& mapping: m_mappings) {
		const auto mapping_end = mapping.vaddr + mapping.size;
		const auto cut_start   = std::max(vaddr, mapping.vaddr);
		const auto cut_end     = std::min(end, mapping_end);
		if (cut_start >= cut_end) {
			kept.push_back(mapping);
			continue;
		}
		if (mapping.vaddr < cut_start) {
			auto left = mapping;
			left.size = cut_start - mapping.vaddr;
			kept.push_back(left);
		}
		if (cut_end < mapping_end) {
			auto right      = mapping;
			right.vaddr     = cut_end;
			right.size      = mapping_end - cut_end;
			right.phys_addr = mapping.phys_addr + (cut_end - mapping.vaddr);
			kept.push_back(right);
		}
	}
	m_mappings = std::move(kept);
	for (const auto& mapping: released) {
		AddFreeUnlocked(mapping.phys_addr, mapping.size);
	}
	return true;
}

uint64_t PooledMemory::Available() {
	Common::LockGuard lock(m_mutex);
	uint64_t          available = 0;
	for (const auto& range: m_free) {
		available += range.size;
	}
	return available;
}

std::vector<PooledMemory::Mapping> PooledMemory::GetMappings() {
	Common::LockGuard lock(m_mutex);
	return m_mappings;
}

static bool UnmapPooledBackingTransactional(const std::vector<PooledMemory::Mapping>& mappings,
                                            VirtualMemory::Mode                       mode) {
	std::vector<PooledMemory::Mapping> removed;
	for (const auto& mapping: mappings) {
		if (!g_guest_address_space->UnmapBacking(mapping.vaddr, mapping.size)) {
			for (auto it = removed.rbegin(); it != removed.rend(); ++it) {
				auto       failure_reason = GuestBackingStore::FailureReason::None;
				const bool restored       = g_guest_address_space->MapBacking(
				    it->vaddr, it->size, it->phys_addr, mode, &failure_reason);
				if (!restored) {
					EXIT("pooled-memory unmap rollback failed: %s\n",
					     GuestBackingStore::GetFailureReasonName(failure_reason));
				}
			}
			return false;
		}
		removed.push_back(mapping);
	}
	return true;
}

int32_t KYTY_SYSV_ABI KernelMapNamedFlexibleMemory(void** addr_in_out, size_t len, int prot,
                                                   int flags, const char* name) {
	PRINT_NAME();

	MemoryOperationLock memory_operation_lock(__func__);

	EXIT_NOT_IMPLEMENTED(addr_in_out == nullptr);

	constexpr size_t   PAGE_SIZE                = 0x4000;
	constexpr size_t   MAXIMUM_NAME_SIZE        = 32;
	constexpr uint64_t DEFAULT_PS5_BASE         = 0x200000000;
	constexpr uint32_t GUEST_MAP_FIXED          = 0x10;
	constexpr uint32_t GUEST_MAP_NO_OVERWRITE   = 0x80;
	constexpr uint32_t GUEST_MAP_DMEM_COMPAT    = 0x400;
	constexpr uint32_t GUEST_MAP_UNKNOWN_8000   = 0x8000;
	constexpr uint32_t GUEST_MAP_NO_COALESCE    = 0x400000;
	constexpr uint32_t GUEST_MAP_ALIGNMENT_MASK = 0xff000000;
	constexpr uint32_t SUPPORTED_MAP_BITS       = GUEST_MAP_FIXED | GUEST_MAP_NO_OVERWRITE |
	                                              GUEST_MAP_DMEM_COMPAT | GUEST_MAP_UNKNOWN_8000 |
	                                              GUEST_MAP_NO_COALESCE | GUEST_MAP_ALIGNMENT_MASK;

	if (len == 0 || (len & (PAGE_SIZE - 1)) != 0) {
		return KERNEL_ERROR_EINVAL;
	}
	if (len > g_flexible_memory->Available()) {
		return KERNEL_ERROR_ENOMEM;
	}

	if (name == nullptr) {
		return KERNEL_ERROR_EFAULT;
	}

	if (std::strlen(name) >= MAXIMUM_NAME_SIZE) {
		return KERNEL_ERROR_ENAMETOOLONG;
	}

	const auto map_flags       = static_cast<uint32_t>(flags);
	const auto alignment_shift = (map_flags & GUEST_MAP_ALIGNMENT_MASK) >> 24u;
	if ((map_flags & ~SUPPORTED_MAP_BITS) != 0 ||
	    (alignment_shift != 0 && (alignment_shift < 14 || alignment_shift > 31))) {
		LOGF_COLOR(Log::Color::Red, "\t unsupported flags = 0x%08" PRIx32 "\n", map_flags);
		return KERNEL_ERROR_EINVAL;
	}
	const uint64_t map_alignment =
	    alignment_shift != 0 ? uint64_t {1} << alignment_shift : PAGE_SIZE;

	VirtualMemory::Mode mode     = VirtualMemory::Mode::NoAccess;
	GpuAccessMode       gpu_mode = GpuAccessMode::NoAccess;

	if (!DecodeMemoryProtection(prot, &mode, &gpu_mode)) {
		EXIT("unknown prot: %d\n", prot);
	}

	auto     in_addr         = reinterpret_cast<uint64_t>(*addr_in_out);
	uint64_t out_addr        = 0;
	bool     reserved_target = false;

	if ((flags & GUEST_MAP_FIXED) != 0) {
		if (in_addr == 0 || (in_addr & (PAGE_SIZE - 1)) != 0 ||
		    (in_addr & (map_alignment - 1u)) != 0) {
			return KERNEL_ERROR_EINVAL;
		}
		if ((flags & GUEST_MAP_NO_OVERWRITE) != 0 && g_virtual_ranges->HasOverlap(in_addr, len)) {
			return KERNEL_ERROR_ENOMEM;
		}
		std::vector<VirtualRanges::Range> reserved_ranges;
		if (g_virtual_ranges->QuerySpan(in_addr, len, &reserved_ranges) &&
		    std::all_of(reserved_ranges.begin(), reserved_ranges.end(), [](const auto& range) {
			    return range.type == VirtualRangeType::Reserved;
		    })) {
			UnmapGpuRange(in_addr, len);
			reserved_target = true;
			out_addr        = in_addr;
		}
		if (!reserved_target && ReplaceFixedRangeWithReserved(in_addr, len)) {
			reserved_target = true;
			out_addr        = in_addr;
		}
	} else {
		const auto search_addr = (in_addr != 0 ? in_addr : DEFAULT_PS5_BASE);
		out_addr               = FindGuestFreeRange(search_addr, len, map_alignment);
		if (out_addr != 0) {
			UnmapGpuRange(out_addr, len);
		}
	}

	*addr_in_out = reinterpret_cast<void*>(out_addr);

	if (out_addr == 0) {
		return KERNEL_ERROR_ENOMEM;
	}

	if (!g_flexible_memory->Map(out_addr, len, prot, mode, gpu_mode, name)) {
		LOGF_COLOR(Log::Color::Red, "\t [Fail]\n");
		return KERNEL_ERROR_ENOMEM;
	}

	const bool published = reserved_target
	                           ? g_virtual_ranges->ReplaceSpan(
	                                 out_addr, len, VirtualRangeType::Reserved, 0, prot, 0,
	                                 VirtualRangeType::Flexible, name,
	                                 (map_flags & GUEST_MAP_NO_COALESCE) != 0)
	                           : g_virtual_ranges->Add(out_addr, len, 0, prot, 0,
	                                                   VirtualRangeType::Flexible, name,
	                                                   (map_flags & GUEST_MAP_NO_COALESCE) != 0);
	if (!published) {
		GpuAccessMode rollback_gpu_mode = GpuAccessMode::NoAccess;
		EXIT_IF(!g_flexible_memory->Unmap(out_addr, len, &rollback_gpu_mode));
		return KERNEL_ERROR_EBUSY;
	}

	LOGF("\t in_addr  = 0x%016" PRIx64 "\n"
	     "\t out_addr = 0x%016" PRIx64 "\n"
	     "\t size     = %" PRIu64 "\n"
	     "\t mode     = %s\n"
	     "\t flags    = 0x%08" PRIx32 "\n"
	     "\t name     = %s\n"
	     "\t gpu_mode = %s\n",
	     in_addr, out_addr, len, magic_enum::enum_name(mode), static_cast<uint32_t>(flags), name,
	     magic_enum::enum_name(gpu_mode));

	MapGpuRange(out_addr, len);

	if (g_alloc_callback != nullptr) {
		g_alloc_callback(out_addr, len);
	}

	return OK;
}

int KYTY_SYSV_ABI KernelMapFlexibleMemory(void** addr_in_out, size_t len, int prot, int flags) {
	return KernelMapNamedFlexibleMemory(addr_in_out, len, prot, flags, "");
}

int KYTY_SYSV_ABI KernelSetPrtAperture(int index, void* addr, size_t len) {
	PRINT_NAME();

	MemoryOperationLock memory_operation_lock(__func__);

	const auto address = reinterpret_cast<uint64_t>(addr);

	LOGF("\t index = %d\n"
	     "\t addr  = 0x%016" PRIx64 "\n"
	     "\t len   = 0x%016" PRIx64 "\n",
	     index, address, static_cast<uint64_t>(len));

	if (index < 0 || index > PRT_APERTURE_MAX_INDEX) {
		return KERNEL_ERROR_EINVAL;
	}

	if (len != 0 && (address == 0 || (address & (PRT_PAGE_SIZE - 1u)) != 0 ||
	                 (len & (PRT_PAGE_SIZE - 1u)) != 0 || address < PRT_APERTURE_START ||
	                 len > PRT_APERTURE_END - address)) {
		return KERNEL_ERROR_EINVAL;
	}

	PrtAperture old {};
	{
		Common::LockGuard lock(g_prt_aperture_mutex);
		old = g_prt_apertures[static_cast<size_t>(index)];
	}
	if (old.size != 0) {
		UnmapGpuRange(old.address, old.size);
	}
	{
		Common::LockGuard lock(g_prt_aperture_mutex);
		g_prt_apertures[static_cast<size_t>(index)] =
		    len == 0 ? PrtAperture {} : PrtAperture {address, static_cast<uint64_t>(len)};
	}
	if (len != 0) {
		MapGpuRange(address, len);
	}

	LOGF_COLOR(Log::Color::Green, "\t[Ok]\n");

	return OK;
}

int KYTY_SYSV_ABI KernelGetPrtAperture(int index, void** addr, size_t* len) {
	PRINT_NAME();

	LOGF("\t index = %d\n"
	     "\t addr  = %p\n"
	     "\t len   = %p\n",
	     index, static_cast<void*>(addr), static_cast<void*>(len));

	if (index < 0 || index > PRT_APERTURE_MAX_INDEX) {
		return KERNEL_ERROR_EINVAL;
	}

	if (addr == nullptr || len == nullptr) {
		return KERNEL_ERROR_EFAULT;
	}

	PrtAperture aperture {};
	{
		Common::LockGuard lock(g_prt_aperture_mutex);
		aperture = g_prt_apertures[static_cast<size_t>(index)];
	}

	*addr = reinterpret_cast<void*>(aperture.address);
	*len  = static_cast<size_t>(aperture.size);

	LOGF_COLOR(Log::Color::Green,
	           "\t *addr = 0x%016" PRIx64 "\n"
	           "\t *len  = 0x%016" PRIx64 "\n"
	           "\t[Ok]\n",
	           aperture.address, aperture.size);

	return OK;
}

int KYTY_SYSV_ABI KernelSetVirtualRangeName(const void* addr, uint64_t len, const char* name) {
	PRINT_NAME();

	MemoryOperationLock memory_operation_lock(__func__);

	auto vaddr = reinterpret_cast<uint64_t>(addr);

	LOGF("\t addr = 0x%016" PRIx64 "\n"
	     "\t len  = 0x%016" PRIx64 "\n"
	     "\t name = %s\n",
	     vaddr, len, name != nullptr ? name : "(null)");

	if (name == nullptr) {
		return KERNEL_ERROR_EFAULT;
	}

	if (std::strlen(name) >= KERNEL_MAXIMUM_NAME_LENGTH) {
		return KERNEL_ERROR_ENAMETOOLONG;
	}

	g_physical_memory->SetVirtualRangeName(vaddr, len, name);
	g_flexible_memory->SetVirtualRangeName(vaddr, len, name);
	g_virtual_ranges->Rename(vaddr, len, name);

	return OK;
}

int KYTY_SYSV_ABI KernelClearVirtualRangeName(const void* addr, uint64_t len) {
	PRINT_NAME();

	MemoryOperationLock memory_operation_lock(__func__);

	auto vaddr = reinterpret_cast<uint64_t>(addr);

	LOGF("\t addr = 0x%016" PRIx64 "\n"
	     "\t len  = 0x%016" PRIx64 "\n",
	     vaddr, len);

	g_physical_memory->SetVirtualRangeName(vaddr, len, "");
	g_flexible_memory->SetVirtualRangeName(vaddr, len, "");
	g_virtual_ranges->Rename(vaddr, len, "");

	return OK;
}

static bool FreeGuestMemoryOwner(uint64_t vaddr, uint64_t size) {
	return g_guest_address_space->ReleaseCommitted(vaddr, size) &&
	       g_virtual_ranges->Remove(vaddr, size);
}

static int UnmapMemoryRange(uint64_t vaddr, size_t len) {
	if (len == 0 || UINT64_MAX - vaddr < len) {
		return KERNEL_ERROR_EINVAL;
	}

	VirtualRanges::Range range {};
	if (UnmapStepCost cost {1}; !g_virtual_ranges->Query(vaddr, 0, &range)) {
		return KERNEL_ERROR_EACCES;
	}
	const auto chunk_len = std::min<uint64_t>(len, range.size - (vaddr - range.start));
	if (chunk_len < len) {
		const int ret = UnmapMemoryRange(vaddr, chunk_len);
		return ret == OK ? UnmapMemoryRange(vaddr + chunk_len, len - chunk_len) : ret;
	}
	if (IsReservedRangeType(range.type)) {
		if (UnmapStepCost cost {2}; !g_guest_address_space->ReleaseFree(vaddr, len)) {
			return KERNEL_ERROR_EACCES;
		}
		UnmapStepCost cost {4};
		g_virtual_ranges->Remove(vaddr, len);
		return OK;
	}
	if (range.type == VirtualRangeType::Code || range.type == VirtualRangeType::Runtime) {
		return FreeGuestMemoryOwner(vaddr, len) ? OK : KERNEL_ERROR_EACCES;
	}

	GpuAccessMode gpu_mode       = GpuAccessMode::NoAccess;
	bool          owner_unmapped = false;
	if (range.type == VirtualRangeType::Pooled) {
		std::vector<PooledMemory::Mapping> mappings;
		if (g_pooled_memory->Query(vaddr, len, &mappings)) {
			VirtualMemory::Mode mode        = VirtualMemory::Mode::NoAccess;
			GpuAccessMode       decoded_gpu = GpuAccessMode::NoAccess;
			owner_unmapped = DecodeMemoryProtection(range.protection, &mode, &decoded_gpu) &&
			                 UnmapPooledBackingTransactional(mappings, mode);
			if (owner_unmapped && !g_pooled_memory->Release(vaddr, len, &gpu_mode)) {
				EXIT("failed to release unmapped pooled-memory range\n");
			}
		}
		if (!owner_unmapped) {
			return KERNEL_ERROR_EACCES;
		}
	} else if (range.type == VirtualRangeType::Direct) {
		VirtualMemory::Mode direct_mode   = VirtualMemory::Mode::NoAccess;
		GpuAccessMode       direct_gpu    = GpuAccessMode::NoAccess;
		const auto          direct_offset = range.offset + vaddr - range.start;
		bool backing_unmapped = false;
		{
			UnmapStepCost cost {2};
			backing_unmapped = DecodeMemoryProtection(range.protection, &direct_mode, &direct_gpu) &&
			                   g_guest_address_space->BackingContains(vaddr, len) &&
			                   g_guest_address_space->UnmapBacking(vaddr, len);
		}
		if (backing_unmapped) {
			uint64_t ignored_host = 0;
			UnmapStepCost cost {3};
			if (g_physical_memory->Unmap(vaddr, len, &gpu_mode, &ignored_host)) {
				owner_unmapped = true;
			} else {
				EXIT_IF(!g_guest_address_space->MapBacking(vaddr, len, direct_offset, direct_mode));
			}
		}
	} else if (range.type == VirtualRangeType::Stack) {
		owner_unmapped = g_guest_address_space->ReleaseCommitted(vaddr, len);
	} else {
		uint64_t      ignored_host = 0;
		UnmapStepCost cost {3};
		owner_unmapped = g_flexible_memory->Unmap(vaddr, len, &gpu_mode, &ignored_host);
	}
	if (!owner_unmapped) {
		return KERNEL_ERROR_EACCES;
	}

	{
		UnmapStepCost cost {4};
		g_virtual_ranges->Remove(vaddr, len);
	}

	if (g_free_callback != nullptr && IsCommittedRangeType(range.type)) {
		UnmapStepCost cost {5};
		g_free_callback(vaddr, len);
	}
	if (range.type == VirtualRangeType::Pooled) {
		MemoryPoolSubtractCommitted(len);
	}

	return OK;
}

int KYTY_SYSV_ABI KernelMunmap(uint64_t vaddr, size_t len) {
	PRINT_NAME();

	const auto munmap_begin = CostNowNs();
	struct MunmapCost {
		uint64_t begin;
		~MunmapCost() {
			t_munmap_ns += CostNowNs() - begin;
			t_munmaps++;
		}
	} munmap_cost {munmap_begin};
	std::optional<MemoryOperationLock> memory_operation_lock;
	{
		UnmapStepCost cost {0};
		memory_operation_lock.emplace(__func__);
	}

	LOGF("\t start = 0x%016" PRIx64 "\n"
	     "\t len   = 0x%016" PRIx64 "\n",
	     vaddr, len);

	if (len == 0 || UINT64_MAX - vaddr < len) {
		return KERNEL_ERROR_EINVAL;
	}
	std::vector<VirtualRanges::Range> ranges;
	if (UnmapStepCost cost {1}; !g_virtual_ranges->QuerySpan(vaddr, len, &ranges)) {
		return KERNEL_ERROR_EACCES;
	}
	UnmapGpuRange(vaddr, len);
	return UnmapMemoryRange(vaddr, len);
}

size_t KYTY_SYSV_ABI KernelGetDirectMemorySize() {
	PRINT_NAME();

	return PhysicalMemory::Size();
}

int KYTY_SYSV_ABI KernelAvailableDirectMemorySize(int64_t search_start, int64_t search_end,
                                                  size_t alignment, int64_t* phys_addr_out,
                                                  size_t* size_out) {
	PRINT_NAME();

	MemoryOperationLock memory_operation_lock(__func__);

	LOGF("\t search_start = 0x%016" PRIx64 "\n"
	     "\t search_end   = 0x%016" PRIx64 "\n"
	     "\t alignment    = 0x%016" PRIx64 "\n",
	     search_start, search_end, static_cast<uint64_t>(alignment));

	if (phys_addr_out == nullptr || size_out == nullptr) {
		return KERNEL_ERROR_EINVAL;
	}

	*phys_addr_out = 0;
	*size_out      = 0;

	if (search_start < 0 || search_end < 0) {
		return KERNEL_ERROR_EINVAL;
	}

	if (search_end <= search_start) {
		LOGF_COLOR(Log::Color::Red, "\t[Fail]\n");
		return KERNEL_ERROR_ENOMEM;
	}

	uint64_t phys_addr = 0;
	uint64_t size      = 0;
	if (!g_physical_memory->Available(static_cast<uint64_t>(search_start),
	                                  static_cast<uint64_t>(search_end), alignment, &phys_addr,
	                                  &size)) {
		LOGF_COLOR(Log::Color::Red, "\t[Fail]\n");
		return KERNEL_ERROR_ENOMEM;
	}

	*phys_addr_out = static_cast<int64_t>(phys_addr);
	*size_out      = static_cast<size_t>(size);

	LOGF_COLOR(Log::Color::Green,
	           "\t phys_addr = 0x%016" PRIx64 "\n"
	           "\t size      = 0x%016" PRIx64 "\n"
	           "\t[Ok]\n",
	           phys_addr, size);

	return OK;
}

int KYTY_SYSV_ABI KernelGetPageTableStats(int* cpu_total, int* cpu_available, int* gpu_total,
                                          int* gpu_available) {
	PRINT_NAME();

	MemoryOperationLock memory_operation_lock(__func__);

	if (cpu_total == nullptr || cpu_available == nullptr || gpu_total == nullptr ||
	    gpu_available == nullptr) {
		return KERNEL_ERROR_EFAULT;
	}

	const auto cpu_used =
	    (g_virtual_ranges != nullptr ? g_virtual_ranges->CountPageTableEntries(false) : 0);
	const auto gpu_used =
	    (g_virtual_ranges != nullptr ? g_virtual_ranges->CountPageTableEntries(true) : 0);

	*cpu_total     = PAGE_TABLE_POOL_ENTRIES;
	*gpu_total     = PAGE_TABLE_POOL_ENTRIES;
	*cpu_available = PAGE_TABLE_POOL_ENTRIES -
	                 static_cast<int>(std::min<uint64_t>(cpu_used, PAGE_TABLE_POOL_ENTRIES));
	*gpu_available = PAGE_TABLE_POOL_ENTRIES -
	                 static_cast<int>(std::min<uint64_t>(gpu_used, PAGE_TABLE_POOL_ENTRIES));

	LOGF_COLOR(Log::Color::Green,
	           "\t cpu_total     = %d\n"
	           "\t cpu_available = %d\n"
	           "\t gpu_total     = %d\n"
	           "\t gpu_available = %d\n"
	           "\t[Ok]\n",
	           *cpu_total, *cpu_available, *gpu_total, *gpu_available);

	return OK;
}

int KYTY_SYSV_ABI KernelDirectMemoryQuery(int64_t offset, int flags, void* info, size_t info_size) {
	PRINT_NAME();

	MemoryOperationLock memory_operation_lock(__func__);

	LOGF("\t offset    = 0x%016" PRIx64 "\n"
	     "\t flags     = 0x%08" PRIx32 "\n"
	     "\t info_size = 0x%016" PRIx64 "\n",
	     offset, flags, info_size);

	struct QueryInfo {
		int64_t start;
		int64_t end;
		int     memory_type;
	};

	if (offset < 0 || (flags != 0 && flags != 1) || info_size != sizeof(QueryInfo) ||
	    info == nullptr) {
		return KERNEL_ERROR_EINVAL;
	}

	auto* query_info = static_cast<QueryInfo*>(info);

	PhysicalMemory::AllocatedBlock block {};
	{
		Common::LockGuard lock(g_physical_memory->GetMutex());
		const auto&       blocks  = g_physical_memory->GetPhysicalBlocks();
		auto              current = blocks.upper_bound(static_cast<uint64_t>(offset));
		if (current != blocks.begin()) {
			auto previous = std::prev(current);
			if (static_cast<uint64_t>(offset) <
			    previous->second.start_addr + previous->second.size) {
				current = previous;
			}
		}
		if (current == blocks.end() ||
		    (flags == 0 && (static_cast<uint64_t>(offset) < current->second.start_addr ||
		                    static_cast<uint64_t>(offset) >=
		                        current->second.start_addr + current->second.size))) {
			if (flags == 1 && static_cast<uint64_t>(offset) < PhysicalMemory::Size()) {
				query_info->start       = static_cast<int64_t>(PhysicalMemory::Size());
				query_info->end         = static_cast<int64_t>(PhysicalMemory::Size());
				query_info->memory_type = 0;
				LOGF_COLOR(Log::Color::Green, "\t terminal    = true\n\t[Ok]\n");
				return OK;
			}

			LOGF_COLOR(Log::Color::Red, "\t[Fail]\n");
			return KERNEL_ERROR_EACCES;
		}

		block        = current->second;
		uint64_t end = block.start_addr + block.size;
		for (auto following = std::next(current);
		     following != blocks.end() && following->second.start_addr == end &&
		     following->second.memory_type == block.memory_type;
		     ++following) {
			end += following->second.size;
		}
		block.size = end - block.start_addr;
	}

	query_info->start       = static_cast<int64_t>(block.start_addr);
	query_info->end         = static_cast<int64_t>(block.start_addr + block.size);
	query_info->memory_type = block.memory_type;

	LOGF_COLOR(Log::Color::Green,
	           "\t start       = %016" PRIx64 "\n"
	           "\t end         = %016" PRIx64 "\n"
	           "\t memory_type = %d\n"
	           "\t[Ok]\n",
	           query_info->start, query_info->end, query_info->memory_type);

	return OK;
}

int AllocateDirectMemory(int64_t search_start, int64_t search_end, size_t len, size_t alignment,
                         int memory_type, int64_t* phys_addr_out, bool automatic) {

	MemoryOperationLock memory_operation_lock(__func__);

	LOGF("\t search_start = 0x%016" PRIx64 "\n"
	     "\t search_end   = 0x%016" PRIx64 "\n"
	     "\t len          = 0x%016" PRIx64 "\n"
	     "\t alignment    = 0x%016" PRIx64 "\n"
	     "\t memory_type  = %d\n",
	     search_start, search_end, len, alignment, memory_type);

	constexpr uint64_t PAGE_SIZE = 0x4000;
	if (search_start < 0 || search_end <= search_start || len == 0 ||
	    (len & (PAGE_SIZE - 1u)) != 0 || (alignment != 0 && (alignment & (PAGE_SIZE - 1u)) != 0) ||
	    phys_addr_out == nullptr) {
		return KERNEL_ERROR_EINVAL;
	}

	uint64_t addr = 0;
	const auto kind = automatic ? PhysicalMemory::AllocationKind::Automatic
	                            : PhysicalMemory::AllocationKind::Direct;
	if (!g_physical_memory->Alloc(search_start, search_end, len, alignment, &addr, memory_type,
	                              kind)) {
		LOGF_COLOR(Log::Color::Red, "\t[Fail]\n");
		return KERNEL_ERROR_EAGAIN;
	}

	*phys_addr_out = static_cast<int64_t>(addr);

	LOGF_COLOR(Log::Color::Green, "\tphys_addr    = %016" PRIx64 "\n\t[Ok]\n", addr);

	return OK;
}

int KYTY_SYSV_ABI KernelAllocateDirectMemory(int64_t search_start, int64_t search_end, size_t len,
                                             size_t alignment, int memory_type,
                                             int64_t* phys_addr_out) {
	PRINT_NAME();
	return AllocateDirectMemory(search_start, search_end, len, alignment, memory_type,
	                            phys_addr_out);
}

int KYTY_SYSV_ABI KernelAllocateMainDirectMemory(size_t len, size_t alignment, int memory_type,
                                                 int64_t* phys_addr_out) {
	PRINT_NAME();

	MemoryOperationLock memory_operation_lock(__func__);

	LOGF("\t len          = 0x%016" PRIx64 "\n"
	     "\t alignment    = 0x%016" PRIx64 "\n"
	     "\t memory_type  = %d\n",
	     len, alignment, memory_type);

	return KernelAllocateDirectMemory(0, static_cast<int64_t>(PhysicalMemory::Size()), len,
	                                  alignment, memory_type, phys_addr_out);
}

static int ReleaseDirectMemoryInternal(int64_t start, size_t len) {
	MemoryOperationLock memory_operation_lock(__func__);

	if (g_pooled_memory->ReleaseExpansion(static_cast<uint64_t>(start), len)) {
		if (!g_physical_memory->ReleasePoolExpansion(static_cast<uint64_t>(start), len)) {
			EXIT("failed to release physical pool expansion\n");
		}
		return OK;
	}

	std::vector<PhysicalMemory::AllocatedBlock> allocated_span;
	if (!g_physical_memory->GetAllocatedSpan(static_cast<uint64_t>(start), len, &allocated_span)) {
		return KERNEL_ERROR_EACCES;
	}

	const auto mapped_aliases = g_physical_memory->FindMappings(start, len);
	for (const auto& alias: mapped_aliases) {
		VirtualRanges::Range range {};
		if (!g_guest_address_space->BackingContains(alias.map_vaddr, alias.map_size) ||
		    !g_virtual_ranges->Query(alias.map_vaddr, 0, &range) ||
		    range.type != VirtualRangeType::Direct ||
		    alias.map_size > range.start + range.size - alias.map_vaddr) {
			EXIT("direct-memory alias escaped guest address-space ownership\n");
		}
	}

	for (const auto& alias: mapped_aliases) {
		UnmapGpuRange(alias.map_vaddr, alias.map_size);
	}

	auto restore_gpu_aliases = [&mapped_aliases]() {
		for (const auto& alias: mapped_aliases) {
			MapGpuRange(alias.map_vaddr, alias.map_size);
		}
	};
	auto restore_owner_aliases = [](const std::vector<PhysicalMemory::AllocatedBlock>& aliases) {
		for (auto it = aliases.rbegin(); it != aliases.rend(); ++it) {
			EXIT_IF(!g_guest_address_space->MapBacking(it->map_vaddr, it->map_size, it->start_addr,
			                                           it->mode));
		}
	};

	std::vector<PhysicalMemory::AllocatedBlock> owner_unmapped;
	for (const auto& alias: mapped_aliases) {
		if (!g_guest_address_space->UnmapBacking(alias.map_vaddr, alias.map_size)) {
			restore_owner_aliases(owner_unmapped);
			restore_gpu_aliases();
			return KERNEL_ERROR_EACCES;
		}
		owner_unmapped.push_back(alias);
	}

	std::vector<PhysicalMemory::AllocatedBlock> metadata_unmapped;
	for (const auto& alias: mapped_aliases) {
		GpuAccessMode alias_gpu_mode = GpuAccessMode::NoAccess;
		if (!g_physical_memory->Unmap(alias.map_vaddr, alias.map_size, &alias_gpu_mode)) {
			for (const auto& removed: metadata_unmapped) {
				EXIT_IF(!g_physical_memory->Map(removed.map_vaddr, removed.start_addr,
				                                removed.map_size, removed.prot, removed.mode,
				                                removed.gpu_mode));
			}
			restore_owner_aliases(owner_unmapped);
			restore_gpu_aliases();
			return KERNEL_ERROR_EACCES;
		}
		metadata_unmapped.push_back(alias);
	}

	for (const auto& alias: mapped_aliases) {
		EXIT_IF(!g_virtual_ranges->Remove(alias.map_vaddr, alias.map_size));
	}

	for (const auto& block: allocated_span) {
		uint64_t      unused_vaddr = 0;
		uint64_t      unused_size  = 0;
		GpuAccessMode unused_gpu   = GpuAccessMode::NoAccess;
		EXIT_IF(!g_physical_memory->Release(block.start_addr, block.size, &unused_vaddr,
		                                    &unused_size, &unused_gpu));
	}

	if (g_free_callback != nullptr) {
		for (const auto& alias: mapped_aliases) {
			g_free_callback(alias.map_vaddr, alias.map_size);
		}
	}

	return OK;
}

static int ValidateDirectReleaseRange(int64_t start, size_t len) {
	constexpr uint64_t PAGE_SIZE = 0x4000;
	return start < 0 || (static_cast<uint64_t>(start) & (PAGE_SIZE - 1u)) != 0 ||
	               (len & (PAGE_SIZE - 1u)) != 0
	           ? KERNEL_ERROR_EINVAL
	           : OK;
}

int KYTY_SYSV_ABI KernelReleaseDirectMemory(int64_t start, size_t len) {
	PRINT_NAME();

	LOGF("\t start = 0x%016" PRIx64 "\n"
	     "\t len   = 0x%016" PRIx64 "\n",
	     start, len);

	const int validation = ValidateDirectReleaseRange(start, len);
	if (validation != OK) {
		return validation;
	}
	if (len != 0) {
		(void)ReleaseDirectMemoryInternal(start, len);
	}
	return OK;
}

int KYTY_SYSV_ABI KernelCheckedReleaseDirectMemory(int64_t start, size_t len) {
	PRINT_NAME();

	LOGF("\t start = 0x%016" PRIx64 "\n"
	     "\t len   = 0x%016" PRIx64 "\n",
	     start, len);

	const int validation = ValidateDirectReleaseRange(start, len);
	if (validation != OK || len == 0) {
		return validation;
	}

	const int result = ReleaseDirectMemoryInternal(start, len);
	return result == KERNEL_ERROR_EACCES ? KERNEL_ERROR_ENOENT : result;
}

int KYTY_SYSV_ABI KernelMapDirectMemory(void** addr, size_t len, int prot, int flags,
                                        int64_t direct_memory_start, size_t alignment) {
	PRINT_NAME();

	MemoryOperationLock memory_operation_lock(__func__);

	if (addr == nullptr) {
		return KERNEL_ERROR_EFAULT;
	}
	constexpr uint64_t PAGE_SIZE              = 0x4000;
	constexpr int      GUEST_MAP_FIXED        = 0x10;
	constexpr int      GUEST_MAP_NO_OVERWRITE = 0x80;

	if (len == 0 || (len & (PAGE_SIZE - 1u)) != 0 || direct_memory_start < 0 ||
	    (static_cast<uint64_t>(direct_memory_start) & (PAGE_SIZE - 1u)) != 0 ||
	    (alignment != 0 && (alignment & (alignment - 1u)) != 0 &&
	     (alignment & (PAGE_SIZE - 1u)) != 0)) {
		return KERNEL_ERROR_EINVAL;
	}
	if ((prot & PROT_CPU_EXEC) != 0) {
		return KERNEL_ERROR_EACCES;
	}

	bool fixed        = ((flags & GUEST_MAP_FIXED) != 0);
	bool no_overwrite = ((flags & GUEST_MAP_NO_OVERWRITE) != 0);

	VirtualMemory::Mode mode     = VirtualMemory::Mode::NoAccess;
	GpuAccessMode       gpu_mode = GpuAccessMode::NoAccess;

	if (!DecodeMemoryProtection(prot, &mode, &gpu_mode)) {
		return KERNEL_ERROR_EINVAL;
	}
	if (StepCost cost {0};
	    !g_physical_memory->CanMapDirect(static_cast<uint64_t>(direct_memory_start), len)) {
		return KERNEL_ERROR_ENOMEM;
	}

	auto     in_addr         = reinterpret_cast<uint64_t>(*addr);
	uint64_t out_addr        = 0;
	bool     shared_backing  = false;
	bool     reserved_target = false;
	auto     shared_failure  = GuestBackingStore::FailureReason::None;
	// Direct mappings must remain views of the single backing object. Anonymous fallbacks break
	// aliasing and lose direct-memory contents when a range is unmapped and mapped again.
	auto map_shared_fixed = [&](uint64_t target_addr) -> bool {
		const auto begin  = CostNowNs();
		const bool mapped = g_guest_address_space->MapBacking(target_addr, len, direct_memory_start,
		                                                      mode, &shared_failure);
		t_backing_ns += CostNowNs() - begin;
		return mapped;
	};
	std::vector<PhysicalMemory::AllocatedBlock> replaced_mappings;
	auto restore_mappings = [&](size_t count, bool restore_views) {
		for (size_t index = 0; index < count; ++index) {
			const auto& old = replaced_mappings[index];
			if (restore_views) {
				EXIT_IF(!g_guest_address_space->MapBacking(old.map_vaddr, old.map_size,
				                                           old.start_addr, old.mode));
			}
			EXIT_IF(!g_physical_memory->Map(old.map_vaddr, old.start_addr, old.map_size,
			                               old.prot, old.mode, old.gpu_mode));
			g_physical_memory->SetVirtualRangeName(old.map_vaddr, old.map_size, old.name);
			g_physical_memory->SetVirtualRangeMemoryType(old.map_vaddr, old.map_size,
			                                          old.memory_type);
		}
		MapGpuRange(in_addr, len);
	};
	if (fixed) {
		if (in_addr == 0 || (in_addr & (PAGE_SIZE - 1u)) != 0 ||
		    (alignment != 0 && in_addr % alignment != 0)) {
			return KERNEL_ERROR_EINVAL;
		}
		if (no_overwrite && g_virtual_ranges->HasOverlap(in_addr, len)) {
			return KERNEL_ERROR_ENOMEM;
		}

		std::vector<VirtualRanges::Range> reserved_ranges;
#if KYTY_PLATFORM == KYTY_PLATFORM_LINUX
		if (g_virtual_ranges->QuerySpan(in_addr, len, &reserved_ranges) &&
		    std::all_of(reserved_ranges.begin(), reserved_ranges.end(), [](const auto& range) {
			    return range.type == VirtualRangeType::Direct;
		    })) {
			uint64_t covered = 0;
			{
				Common::LockGuard lock(g_physical_memory->GetMutex());
				for (const auto& mapping: g_physical_memory->GetMappings()) {
					const auto start = std::max(in_addr, mapping.map_vaddr);
					const auto end = std::min(in_addr + len, mapping.map_vaddr + mapping.map_size);
					if (start >= end) {
						continue;
					}
					auto old = mapping;
					old.start_addr += start - old.map_vaddr;
					old.map_vaddr = start;
					old.size = old.map_size = end - start;
					covered += old.map_size;
					replaced_mappings.push_back(old);
				}
			}
			if (covered != len) {
				return KERNEL_ERROR_EBUSY;
			}
			UnmapGpuRange(in_addr, len);
			for (size_t index = 0; index < replaced_mappings.size(); ++index) {
				const auto& old = replaced_mappings[index];
				GpuAccessMode old_gpu_mode = GpuAccessMode::NoAccess;
				if (!g_physical_memory->Unmap(old.map_vaddr, old.map_size, &old_gpu_mode)) {
					restore_mappings(index, false);
					return KERNEL_ERROR_EBUSY;
				}
			}
			// Keep the old view accessible until mmap atomically replaces it. In particular,
			// do not publish a temporary reserved/PROT_NONE range between two direct views.
			if (!map_shared_fixed(in_addr)) {
				restore_mappings(replaced_mappings.size(), true);
				return KERNEL_ERROR_ENOMEM;
			}
			out_addr       = in_addr;
			shared_backing = true;
		} else
#endif
		{
			bool all_reserved = false;
			{
				StepCost cost {1};
				all_reserved = g_virtual_ranges->QuerySpan(in_addr, len, &reserved_ranges) &&
				               std::all_of(reserved_ranges.begin(), reserved_ranges.end(),
				                           [](const auto& range) {
					                           return range.type == VirtualRangeType::Reserved;
				                           });
			}
			if (all_reserved) {
				UnmapGpuRange(in_addr, len);
				reserved_target = true;
			}
			if (!reserved_target) {
				const auto begin = CostNowNs();
				reserved_target  = ReplaceFixedRangeWithReserved(in_addr, len);
				t_replace_ns += CostNowNs() - begin;
			}
			if (!reserved_target) {
				return KERNEL_ERROR_ENOMEM;
			}
			if (map_shared_fixed(in_addr)) {
				out_addr       = in_addr;
				shared_backing = true;
			}
		}
	} else {
		constexpr size_t DEFAULT_ALIGNMENT = 0x4000;
		alignment                          = (alignment != 0 ? alignment : DEFAULT_ALIGNMENT);
		std::vector<VirtualRanges::Range> reserved_ranges;
		if (in_addr != 0 && g_virtual_ranges->QuerySpan(in_addr, len, &reserved_ranges) &&
		    std::all_of(reserved_ranges.begin(), reserved_ranges.end(), [](const auto& range) {
			    return range.type == VirtualRangeType::Reserved;
		    })) {
			UnmapGpuRange(in_addr, len);
			reserved_target = true;
			if (map_shared_fixed(in_addr)) {
				out_addr       = in_addr;
				shared_backing = true;
			}
		}
		if (!reserved_target) {
			out_addr = FindGuestFreeRange(in_addr, len, alignment);
			if (out_addr != 0) {
				UnmapGpuRange(out_addr, len);
				shared_backing = map_shared_fixed(out_addr);
				if (!shared_backing) {
					out_addr = 0;
				}
			}
		}
	}

	*addr = reinterpret_cast<void*>(out_addr);

	const char* shared_reason = "n/a";
	if (!shared_backing) {
		shared_reason = GuestBackingStore::GetFailureReasonName(shared_failure);
	}

	LOGF("\t in_addr  = 0x%016" PRIx64 "\n"
	     "\t out_addr = 0x%016" PRIx64 "\n"
	     "\t dmem     = 0x%016" PRIx64 "\n"
	     "\t size     = 0x%016" PRIx64 "\n"
	     "\t mode     = %s\n"
	     "\t flags    = 0x%08" PRIx32 "\n"
	     "\t align    = 0x%016" PRIx64 "\n"
	     "\t gpu_mode = %s\n"
	     "\t shared   = %s\n"
	     "\t reason   = %s\n",
	     in_addr, out_addr, static_cast<uint64_t>(direct_memory_start), len,
	     magic_enum::enum_name(mode), static_cast<uint32_t>(flags), alignment,
	     magic_enum::enum_name(gpu_mode), shared_backing ? "yes" : "no", shared_reason);

	if (out_addr == 0) {
		return KERNEL_ERROR_ENOMEM;
	}

	if (StepCost cost {2};
	    !g_physical_memory->Map(out_addr, direct_memory_start, len, prot, mode, gpu_mode)) {
		LOGF_COLOR(Log::Color::Red, "\t [Fail]\n");
		if (replaced_mappings.empty()) {
			EXIT_IF(!g_guest_address_space->UnmapBacking(out_addr, len));
		} else {
			restore_mappings(replaced_mappings.size(), true);
		}
		return KERNEL_ERROR_EBUSY;
	}

	PhysicalMemory::AllocatedBlock mapped_block {};
	{
		StepCost cost {3};
		g_physical_memory->Find(direct_memory_start, false, &mapped_block);
	}
	StepCost   publish_cost {4};
	const bool published = !replaced_mappings.empty() || reserved_target
	                           ? g_virtual_ranges->ReplaceSpan(
	                                 out_addr, len, replaced_mappings.empty()
	                                                    ? VirtualRangeType::Reserved
	                                                    : VirtualRangeType::Direct,
	                                 direct_memory_start,
	                                 prot, mapped_block.memory_type, VirtualRangeType::Direct, "")
	                           : g_virtual_ranges->Add(out_addr, len, direct_memory_start, prot,
	                                                   mapped_block.memory_type,
	                                                   VirtualRangeType::Direct, "");
	if (!published) {
		GpuAccessMode rollback_gpu_mode = GpuAccessMode::NoAccess;
		EXIT_IF(!g_physical_memory->Unmap(out_addr, len, &rollback_gpu_mode));
		if (replaced_mappings.empty()) {
			EXIT_IF(!g_guest_address_space->UnmapBacking(out_addr, len));
		} else {
			restore_mappings(replaced_mappings.size(), true);
		}
		return KERNEL_ERROR_EBUSY;
	}

	MapGpuRange(out_addr, len);

	if (g_alloc_callback != nullptr) {
		g_alloc_callback(out_addr, len);
	}

	LOGF_COLOR(Log::Color::Green, "\t [Ok]\n");

	return OK;
}

int KYTY_SYSV_ABI KernelMapDirectMemory2(void** addr, size_t len, int type, int prot, int flags,
                                         int64_t direct_memory_start, size_t alignment) {
	PRINT_NAME();

	const auto lock_begin = CostNowNs();
	MemoryOperationLock memory_operation_lock(__func__);
	t_lock_wait_ns += CostNowNs() - lock_begin;

	LOGF("\t type = %d\n", type);

	auto ret = KernelMapDirectMemory(addr, len, prot, flags, direct_memory_start, alignment);
	if (ret == OK && addr != nullptr && *addr != nullptr) {
		const auto out_addr = reinterpret_cast<uint64_t>(*addr);
		{
			StepCost cost {5};
			g_physical_memory->SetVirtualRangeMemoryType(out_addr, len, type);
		}
		StepCost cost {6};
		g_virtual_ranges->SetMemoryType(out_addr, len, type);
	}

	return ret;
}

int MapAutomaticMemory(uint64_t vaddr, size_t size, int type, int prot) {
	MemoryOperationLock memory_operation_lock(__func__);
	constexpr uint64_t                    page_size = 0x4000;
	if (size == 0 || (vaddr & (page_size - 1)) != 0 || (size & (page_size - 1)) != 0 ||
	    vaddr < kExtendedMemoryBase || vaddr >= kExtendedMemoryBase + kExtendedMemorySize ||
	    size > kExtendedMemoryBase + kExtendedMemorySize - vaddr) {
		return KERNEL_ERROR_EINVAL;
	}

	PhysicalMemory::PhysicalRanges ranges;
	if (!g_physical_memory->ReserveAutomatic(size, &ranges)) {
		return KERNEL_ERROR_EAGAIN;
	}
	uint64_t mapped = 0;
	for (const auto& [offset, length]: ranges) {
		void*     address = reinterpret_cast<void*>(vaddr + mapped);
		const int result  = KernelMapDirectMemory2(&address, length, type, prot, 0x10,
		                                           static_cast<int64_t>(offset), page_size);
		if (result != OK) {
			if (mapped != 0) {
				EXIT_IF(KernelMunmap(vaddr, mapped) != OK);
			}
			g_physical_memory->RestoreAutomatic(ranges);
			return result;
		}
		mapped += length;
	}
	return OK;
}

int KYTY_SYSV_ABI KernelMapNamedDirectMemory(void** addr, size_t len, int prot, int flags,
                                             int64_t direct_memory_start, size_t alignment,
                                             const char* name) {
	PRINT_NAME();

	MemoryOperationLock memory_operation_lock(__func__);

	LOGF("\t name = %s\n", name != nullptr ? name : "(null)");

	if (name == nullptr) {
		return KERNEL_ERROR_EFAULT;
	}

	if (std::strlen(name) >= KERNEL_MAXIMUM_NAME_LENGTH) {
		return KERNEL_ERROR_ENAMETOOLONG;
	}

	auto ret = KernelMapDirectMemory(addr, len, prot, flags, direct_memory_start, alignment);
	if (ret == OK && addr != nullptr) {
		g_physical_memory->SetVirtualRangeName(reinterpret_cast<uint64_t>(*addr), len, name);
		g_virtual_ranges->Rename(reinterpret_cast<uint64_t>(*addr), len, name);
	}

	return ret;
}

int KYTY_SYSV_ABI KernelIsAddressSanitizerEnabled() {
	PRINT_NAME();

	return 0;
}

int KYTY_SYSV_ABI KernelQueryMemoryProtection(void* addr, void** start, void** end, int* prot) {
	PRINT_NAME();

	MemoryOperationLock memory_operation_lock(__func__);

	EXIT_NOT_IMPLEMENTED(addr == nullptr);

	VirtualRanges::Range range {};
	if (!g_virtual_ranges->Query(reinterpret_cast<uint64_t>(addr), 0, &range)) {
		return KERNEL_ERROR_EACCES;
	}

	if (start != nullptr) {
		*start = reinterpret_cast<void*>(range.start);
	}
	if (end != nullptr) {
		*end = reinterpret_cast<void*>(range.start + range.size);
	}
	if (prot != nullptr) {
		*prot = range.protection;
	}

	return OK;
}

static bool ReplaceFixedRangeWithReserved(uint64_t start, uint64_t size) {

	struct ReplacedChunk {
		VirtualRanges::Range                        range {};
		VirtualMemory::Mode                         mode     = VirtualMemory::Mode::NoAccess;
		GpuAccessMode                               gpu_mode = GpuAccessMode::NoAccess;
		std::vector<FlexibleMemory::AllocatedBlock> flexible_blocks;
		bool                                        host_unmapped    = false;
		bool                                        backend_unmapped = false;
	};

	std::vector<ReplacedChunk> chunks;
	const auto                 end     = start + size;
	auto                       current = start;

	while (current < end) {
		VirtualRanges::Range range {};
		if (!g_virtual_ranges->Query(current, 1, &range)) {
			break;
		}
		if (range.start >= end) {
			break;
		}
		if (current < range.start) {
			current = std::min<uint64_t>(end, range.start);
			continue;
		}

		const auto range_end = range.start + range.size;
		const auto chunk     = std::min<uint64_t>(end, range_end) - current;

		ReplacedChunk replaced {};
		replaced.range       = range;
		replaced.range.start = current;
		replaced.range.size  = chunk;
		if (range.type == VirtualRangeType::Direct) {
			replaced.range.offset += current - range.start;
		}
		DecodeMemoryProtection(replaced.range.protection, &replaced.mode, &replaced.gpu_mode);
		if (range.type == VirtualRangeType::Direct &&
		    !g_guest_address_space->BackingContains(current, chunk)) {
			return false;
		}
		if (range.type == VirtualRangeType::Flexible &&
		    !g_flexible_memory->Snapshot(current, chunk, &replaced.flexible_blocks)) {
			return false;
		}
		if (range.type == VirtualRangeType::Pooled) {
			EXIT("reserve-fixed replacement of pooled memory is unsupported: addr=0x%016" PRIx64
			     " size=0x%016" PRIx64 "\n",
			     replaced.range.start, replaced.range.size);
		}
		chunks.push_back(replaced);

		current += chunk;
	}

	auto restore_chunks = [&chunks]() -> bool {
		bool ok = true;
		for (auto it = chunks.rbegin(); it != chunks.rend(); ++it) {
			const auto& chunk            = *it;
			bool        host_restored    = true;
			bool        backend_restored = true;

			if (chunk.range.type == VirtualRangeType::Direct) {
				if (chunk.host_unmapped) {
					host_restored = g_guest_address_space->MapBacking(
					    chunk.range.start, chunk.range.size, chunk.range.offset, chunk.mode);
				}
				if (chunk.backend_unmapped) {
					backend_restored = g_physical_memory->Map(
					    chunk.range.start, chunk.range.offset, chunk.range.size,
					    chunk.range.protection, chunk.mode, chunk.gpu_mode);
				}
			} else if (chunk.range.type == VirtualRangeType::Flexible && chunk.backend_unmapped) {
				host_restored = backend_restored =
				    g_flexible_memory->Restore(chunk.flexible_blocks);
			} else if (IsPrivateCommittedRangeType(chunk.range.type) && chunk.host_unmapped) {
				host_restored =
				    g_guest_address_space->Commit(chunk.range.start, chunk.range.size, chunk.mode);
			}
			ok = host_restored && backend_restored && ok;
		}

		for (const auto& chunk: chunks) {
			const bool range_restored = g_virtual_ranges->Add(
			    chunk.range.start, chunk.range.size, chunk.range.offset, chunk.range.protection,
			    chunk.range.memory_type, chunk.range.type, chunk.range.name,
			    chunk.range.disallow_merge);
			ok = range_restored && ok;
		}
		if (ok) {
			for (const auto& chunk: chunks) {
				if (IsCommittedRangeType(chunk.range.type)) {
					MapGpuRange(chunk.range.start, chunk.range.size);
				}
			}
		}
		return ok;
	};

	UnmapGpuRange(start, size);
	g_virtual_ranges->Remove(start, size);

	for (auto& chunk: chunks) {
		GpuAccessMode gpu_mode = GpuAccessMode::NoAccess;
		bool          unmapped = true;

		if (chunk.range.type == VirtualRangeType::Direct) {
			if (!g_guest_address_space->UnmapBacking(chunk.range.start, chunk.range.size)) {
				unmapped = false;
			} else {
				chunk.host_unmapped = true;
			}
			if (unmapped) {
				unmapped = g_physical_memory->Unmap(chunk.range.start, chunk.range.size, &gpu_mode);
				chunk.gpu_mode         = gpu_mode;
				chunk.backend_unmapped = unmapped;
			}
		} else if (chunk.range.type == VirtualRangeType::Flexible) {
			unmapped = g_flexible_memory->Unmap(chunk.range.start, chunk.range.size, &gpu_mode);
			chunk.host_unmapped    = unmapped;
			chunk.backend_unmapped = unmapped;
			chunk.gpu_mode         = gpu_mode;
		} else if (IsPrivateCommittedRangeType(chunk.range.type)) {
			unmapped = g_guest_address_space->ReleaseCommitted(chunk.range.start, chunk.range.size);
			chunk.host_unmapped    = unmapped;
			chunk.backend_unmapped = unmapped;
		} else if (IsReservedRangeType(chunk.range.type)) {
			unmapped = g_guest_address_space->ReleaseFree(chunk.range.start, chunk.range.size);
		} else {
			unmapped = false;
		}
		if (chunk.range.type == VirtualRangeType::Direct) {
			chunk.gpu_mode         = gpu_mode;
			chunk.backend_unmapped = chunk.backend_unmapped && unmapped;
		}

		if (!unmapped) {
			LOGF_COLOR(Log::Color::Red,
			           "\t reserve-fixed replace: backend unmap failed at 0x%016" PRIx64
			           ", size=0x%016" PRIx64 ", type=%s\n",
			           chunk.range.start, chunk.range.size,
			           magic_enum::enum_name(chunk.range.type));
			if (!restore_chunks()) {
				EXIT("reserve-fixed backend-unmap rollback failed\n");
			}
			return false;
		}
	}

	if (!g_guest_address_space->ReserveFixed(start, size)) {
		if (!restore_chunks()) {
			EXIT("reserve-fixed host-reservation rollback failed\n");
		}
		return false;
	}

	bool range_added = false;
#if defined(KYTY_VIRTUAL_MEMORY_ALLOCATION_TESTS)
	if (g_test_fail_next_fixed_reserve_range_add) {
		g_test_fail_next_fixed_reserve_range_add = false;
	} else
#endif
	{
		range_added =
		    g_virtual_ranges->Add(start, size, 0, 0, 0, VirtualRangeType::Reserved, "anon");
	}
	if (!range_added) {
		LOGF_COLOR(Log::Color::Red,
		           "\t reserve-fixed replace: range add failed at 0x%016" PRIx64
		           ", size=0x%016" PRIx64 "\n",
		           start, size);
		if (!restore_chunks()) {
			EXIT("reserve-fixed range-registration rollback failed\n");
		}
		auto free_start = start;
		for (const auto& chunk: chunks) {
			if (free_start < chunk.range.start &&
			    !g_guest_address_space->ReleaseFree(free_start, chunk.range.start - free_start)) {
				EXIT("reserve-fixed range-registration gap cleanup failed\n");
			}
			free_start = chunk.range.start + chunk.range.size;
		}
		if (free_start < start + size &&
		    !g_guest_address_space->ReleaseFree(free_start, start + size - free_start)) {
			EXIT("reserve-fixed range-registration tail cleanup failed\n");
		}
		return false;
	}

	for (const auto& chunk: chunks) {
		if (g_free_callback != nullptr && IsCommittedRangeType(chunk.range.type)) {
			g_free_callback(chunk.range.start, chunk.range.size);
		}
	}

	return true;
}

int KYTY_SYSV_ABI KernelReserveVirtualRange(void** addr, size_t len, int flags, size_t alignment) {
	PRINT_NAME();

	MemoryOperationLock memory_operation_lock(__func__);

	const auto in_addr = (addr != nullptr ? reinterpret_cast<uint64_t>(*addr) : 0);

	LOGF("\t in_addr   = 0x%016" PRIx64 "\n"
	     "\t len       = 0x%016" PRIx64 "\n"
	     "\t flags     = 0x%08" PRIx32 "\n"
	     "\t alignment = 0x%016" PRIx64 "\n",
	     in_addr, len, flags, alignment);

	constexpr size_t PAGE_SIZE              = 0x4000;
	constexpr int    GUEST_MAP_FIXED        = 0x10;
	constexpr int    GUEST_MAP_NO_OVERWRITE = 0x80;

	if (addr == nullptr || len == 0 || (len & (PAGE_SIZE - 1)) != 0) {
		return KERNEL_ERROR_EINVAL;
	}
	if (alignment != 0 && (alignment & (alignment - 1)) != 0 &&
	    (alignment & (PAGE_SIZE - 1)) != 0) {
		return KERNEL_ERROR_EINVAL;
	}

	uint64_t out_addr            = 0;
	bool     range_already_added = false;
	if ((flags & GUEST_MAP_FIXED) != 0) {
		if (in_addr == 0 || (in_addr & (PAGE_SIZE - 1)) != 0) {
			return KERNEL_ERROR_EINVAL;
		}
		if ((flags & GUEST_MAP_NO_OVERWRITE) != 0 && g_virtual_ranges->HasOverlap(in_addr, len)) {
			return KERNEL_ERROR_ENOMEM;
		}
		if (ReplaceFixedRangeWithReserved(in_addr, len)) {
			out_addr            = in_addr;
			range_already_added = true;
		}
	} else {
		alignment = (alignment != 0 ? alignment : PAGE_SIZE);
		out_addr  = FindGuestFreeRange(in_addr, len, alignment);
		if (out_addr != 0) {
			UnmapGpuRange(out_addr, len);
		}
	}

	if (out_addr == 0) {
		return KERNEL_ERROR_ENOMEM;
	}

	if (!range_already_added &&
	    !g_virtual_ranges->Add(out_addr, len, 0, 0, 0, VirtualRangeType::Reserved, "anon")) {
		return KERNEL_ERROR_EBUSY;
	}

	*addr = reinterpret_cast<void*>(out_addr);

	LOGF("\t out_addr  = 0x%016" PRIx64 "\n", out_addr);

	return OK;
}

#if defined(KYTY_VIRTUAL_MEMORY_ALLOCATION_TESTS)
void TestBeforeNextBackingMap(callback_func_t callback) {
	g_test_before_backing_map = callback;
}

void TestFailNextPhysicalMemoryUnmap() {
	TestFailPhysicalMemoryUnmapAfter(0);
}

void TestFailPhysicalMemoryUnmapAfter(uint32_t successful_unmaps) {
	g_test_physical_memory_unmaps_before_failure = successful_unmaps;
}

void TestFailGuestBackingStoreUnmapAfter(uint32_t successful_unmaps) {
	g_test_backing_store_unmaps_before_failure = successful_unmaps;
}

void TestFailNextFixedReserveRangeRegistration() {
	g_test_fail_next_fixed_reserve_range_add = true;
}

void TestFailNextVirtualRangeReplacement() {
	g_test_fail_next_range_replace = true;
}

bool TestPlaceholderRangeIsFree(uint64_t vaddr, uint64_t size) {
	return g_guest_address_space->TestContainsFree(vaddr, size);
}

bool TestGuestAddressRangeIsOwned(uint64_t vaddr, uint64_t size) {
	return g_guest_address_space->Owns(vaddr, size);
}

bool TestGuestBackingOutsideAddressSpace() {
	return !g_guest_address_space->OverlapsOwned(g_guest_address_space->GetBackingBase(),
	                                             g_guest_address_space->GetBackingSize());
}

uint64_t TestGuestBackingSize() {
	return g_guest_address_space->GetBackingSize();
}

bool TestGuestFreeRangeBounds() {
	return GuestFreeRangeContains(0x10000, 0x20000, 0x18000, 0x4000) &&
	       !GuestFreeRangeContains(0x10000, 0x20000, 0x40000, 0x4000) &&
	       !GuestFreeRangeContains(UINT64_MAX - 0x1000, 0x2000, UINT64_MAX - 0x800, 0x400);
}
#endif

std::vector<std::pair<uint64_t, uint64_t>> CommittedRanges() {
	std::vector<std::pair<uint64_t, uint64_t>> result;
	if (g_virtual_ranges == nullptr) {
		return result;
	}
	uint64_t             addr = 0;
	VirtualRanges::Range range {};
	while (g_virtual_ranges->Query(addr, 1, &range)) {
		if (IsCommittedRangeType(range.type) && range.size != 0) {
			result.emplace_back(range.start, range.size);
		}
		const uint64_t next = range.start + range.size;
		if (next <= addr) break;
		addr = next;
	}
	return result;
}

int KYTY_SYSV_ABI KernelVirtualQuery(const void* addr, int flags, VirtualQueryInfo* info,
                                     uint64_t info_size) {
	PRINT_NAME();

	MemoryOperationLock memory_operation_lock(__func__);

	auto vaddr = reinterpret_cast<uint64_t>(addr);

	LOGF("\t addr      = 0x%016" PRIx64 "\n"
	     "\t flags     = 0x%08" PRIx32 "\n"
	     "\t info_size = 0x%016" PRIx64 "\n",
	     vaddr, flags, info_size);

	if (info == nullptr || info_size != sizeof(VirtualQueryInfo) || (flags != 0 && flags != 1)) {
		return KERNEL_ERROR_EINVAL;
	}

	VirtualRanges::Range candidate {};
	if (!g_virtual_ranges->Query(vaddr, flags, &candidate)) {
		return KERNEL_ERROR_EACCES;
	}

	std::memset(info, 0, sizeof(VirtualQueryInfo));
	info->start        = candidate.start;
	info->end          = candidate.start + candidate.size;
	info->offset       = candidate.offset;
	info->protection   = candidate.protection;
	info->memory_type  = candidate.memory_type;
	info->is_flexible  = (candidate.type == VirtualRangeType::Flexible ? 1 : 0);
	info->is_direct    = (candidate.type == VirtualRangeType::Direct ? 1 : 0);
	info->is_stack     = (candidate.type == VirtualRangeType::Stack ? 1 : 0);
	info->is_pooled    = (IsPooledRangeType(candidate.type) ? 1 : 0);
	info->is_committed = (IsCommittedRangeType(candidate.type) ? 1 : 0);
	info->is_gpu_prt   = IsInPrtAperture(vaddr);
	CopyVirtualRangeName(info->name, candidate.name);

	static std::atomic<uint32_t> log_count {0};
	if (log_count.fetch_add(1) < 64) {
		LOGF("\t start       = 0x%016" PRIx64 "\n"
		     "\t end         = 0x%016" PRIx64 "\n"
		     "\t offset      = 0x%016" PRIx64 "\n"
		     "\t protection  = 0x%08" PRIx32 "\n"
		     "\t memory_type = %d\n"
		     "\t flexible    = %d\n"
		     "\t direct      = %d\n"
		     "\t name        = %s\n",
		     static_cast<uint64_t>(info->start), static_cast<uint64_t>(info->end), info->offset,
		     info->protection, info->memory_type, static_cast<int>(info->is_flexible),
		     static_cast<int>(info->is_direct), info->name);
	}

	return OK;
}

int KYTY_SYSV_ABI KernelIsStack(void* addr, void** start, void** end) {
	PRINT_NAME();

	MemoryOperationLock memory_operation_lock(__func__);

	auto vaddr = reinterpret_cast<uint64_t>(addr);

	LOGF("\t addr = 0x%016" PRIx64 "\n", vaddr);

	VirtualRanges::Range candidate {};
	if (!g_virtual_ranges->Query(vaddr, 0, &candidate)) {
		return KERNEL_ERROR_EACCES;
	}

	uint64_t stack_start = 0;
	uint64_t stack_end   = 0;
	if (candidate.type == VirtualRangeType::Stack) {
		stack_start = candidate.start;
		stack_end   = candidate.start + candidate.size;
	}

	if (start != nullptr) {
		*start = reinterpret_cast<void*>(stack_start);
	}

	if (end != nullptr) {
		*end = reinterpret_cast<void*>(stack_end);
	}

	LOGF("\t start = 0x%016" PRIx64 "\n"
	     "\t end   = 0x%016" PRIx64 "\n",
	     stack_start, stack_end);

	return OK;
}

int KYTY_SYSV_ABI KernelAvailableFlexibleMemorySize(size_t* size) {
	PRINT_NAME();

	MemoryOperationLock memory_operation_lock(__func__);

	if (size == nullptr) {
		return KERNEL_ERROR_EINVAL;
	}

	*size = g_flexible_memory->Available();

	LOGF("\t *size = 0x%016" PRIx64 "\n", *size);

	return OK;
}

int KYTY_SYSV_ABI KernelConfiguredFlexibleMemorySize(size_t* size) {
	PRINT_NAME();

	if (size == nullptr) {
		return KERNEL_ERROR_EINVAL;
	}

	*size = FlexibleMemory::Size();

	LOGF("\t *size = 0x%016" PRIx64 "\n", *size);

	return OK;
}

static int ProgramProtection(VirtualMemory::Mode mode) {
	const auto protection = static_cast<int>(mode);
	if ((protection & ~(PROT_CPU_READ | PROT_CPU_WRITE | PROT_CPU_EXEC)) != 0) {
		EXIT("unsupported program-memory protection: 0x%08x\n", protection);
	}
	return protection;
}

static std::vector<VirtualRanges::Range> RequireGuestRuntimeMemory(uint64_t vaddr, uint64_t size) {
	std::vector<VirtualRanges::Range> ranges;
	if (g_virtual_ranges == nullptr || !g_virtual_ranges->QuerySpan(vaddr, size, &ranges) ||
	    std::any_of(ranges.begin(), ranges.end(), [](const auto& range) {
		    return range.type != VirtualRangeType::Code && range.type != VirtualRangeType::Runtime;
	    })) {
		EXIT("guest runtime range is not fully mapped: addr=0x%016" PRIx64 " size=0x%016" PRIx64
		     "\n",
		     vaddr, size);
	}
	return ranges;
}

static uint64_t AllocateGuestRuntimeMemory(uint64_t search_addr, uint64_t size,
                                           VirtualMemory::Mode mode, const char* name,
                                           VirtualRangeType type, bool fixed) {
	MemoryOperationLock memory_operation_lock(__func__);

	constexpr uint64_t GuestPageSize = 0x4000;
	if (size == 0 || size > UINT64_MAX - (GuestPageSize - 1u) || name == nullptr ||
	    (fixed && (search_addr == 0 || (search_addr & (GuestPageSize - 1u)) != 0))) {
		return 0;
	}
	const auto mapped_size = (size + GuestPageSize - 1u) & ~(GuestPageSize - 1u);
	const auto vaddr =
	    fixed ? search_addr : FindGuestFreeRange(search_addr, mapped_size, GuestPageSize);
	if (vaddr == 0 || g_virtual_ranges->HasOverlap(vaddr, mapped_size)) {
		return 0;
	}
	UnmapGpuRange(vaddr, mapped_size);
	if (!g_guest_address_space->Commit(vaddr, mapped_size, mode)) {
		return 0;
	}
	if (!g_virtual_ranges->Add(vaddr, mapped_size, 0, ProgramProtection(mode), 0, type, name)) {
		EXIT_IF(!g_guest_address_space->ReleaseCommitted(vaddr, mapped_size));
		return 0;
	}
	MapGpuRange(vaddr, mapped_size);
	return vaddr;
}

uint64_t AllocateProgramMemory(uint64_t search_addr, uint64_t size, VirtualMemory::Mode mode,
                               const char* name) {
	return AllocateGuestRuntimeMemory(search_addr, size, mode, name, VirtualRangeType::Code, false);
}

void SetProgramMemoryProtection(uint64_t vaddr, uint64_t size, VirtualMemory::Mode mode) {
	MemoryOperationLock memory_operation_lock(__func__);

	const auto ranges = RequireGuestRuntimeMemory(vaddr, size);
	if (std::any_of(ranges.begin(), ranges.end(),
	                [](const auto& range) { return range.type != VirtualRangeType::Code; })) {
		EXIT("program-memory range is not fully mapped: addr=0x%016" PRIx64 " size=0x%016" PRIx64
		     "\n",
		     vaddr, size);
	}

	const auto host_mode = VirtualMemory::IsExecute(mode) ? VirtualMemory::Mode::ExecuteReadWrite
	                                                      : VirtualMemory::Mode::ReadWrite;
	ForgetGpuProtectionFaults(vaddr, size);
	EXIT_IF(!g_guest_address_space->Protect(vaddr, size, host_mode));
	g_virtual_ranges->Protect(vaddr, size, ProgramProtection(mode));
}

uint64_t AllocateRuntimeMemory(uint64_t search_addr, uint64_t size, VirtualMemory::Mode mode,
                               const char* name, bool fixed) {
	return AllocateGuestRuntimeMemory(search_addr, size, mode, name, VirtualRangeType::Runtime,
	                                  fixed);
}

uint64_t AllocateGuestStackMemory(uint64_t search_addr, uint64_t size, VirtualMemory::Mode mode,
                                  const char* name) {
	const auto vaddr =
	    AllocateGuestRuntimeMemory(search_addr, size, mode, name, VirtualRangeType::Stack, false);
	if (vaddr != 0 && g_alloc_callback != nullptr) {
		g_alloc_callback(vaddr, size);
	}
	return vaddr;
}

bool ProtectGuestMemory(uint64_t vaddr, uint64_t size, VirtualMemory::Mode mode,
                        VirtualMemory::Mode* old_mode) {
	MemoryOperationLock memory_operation_lock(__func__);
	constexpr uint64_t                    GuestPageSize = 0x4000;
	if (vaddr == 0 || size == 0 || size > UINT64_MAX - (vaddr & (GuestPageSize - 1u))) {
		return false;
	}
	const auto aligned_addr = vaddr & ~(GuestPageSize - 1u);
	const auto aligned_size =
	    (size + (vaddr - aligned_addr) + GuestPageSize - 1u) & ~(GuestPageSize - 1u);
	const auto ranges = RequireGuestRuntimeMemory(aligned_addr, aligned_size);
	if (old_mode != nullptr) {
		*old_mode = static_cast<VirtualMemory::Mode>(
		    ranges.front().protection & (PROT_CPU_READ | PROT_CPU_WRITE | PROT_CPU_EXEC));
	}
	ForgetGpuProtectionFaults(aligned_addr, aligned_size);
	if (!g_guest_address_space->Protect(aligned_addr, aligned_size, mode)) {
		return false;
	}
	g_virtual_ranges->Protect(aligned_addr, aligned_size, ProgramProtection(mode));
	return true;
}

bool ProtectGuestHostMemory(uint64_t vaddr, uint64_t size, VirtualMemory::Mode mode) {
	Graphics::BufSingle::g_protects.fetch_add(1, std::memory_order_relaxed); // [buf-single] VirtualProtect/s
	return g_guest_address_space != nullptr &&
	       g_guest_address_space->ProtectTransient(vaddr, size, mode);
}

bool NativeMemoryEnabled() noexcept {
	return NativeMem::Requested() && !NativeMem::Verify();
}
bool NativeMemoryVerify() noexcept {
	return NativeMem::Verify();
}
bool NativeMemoryStats() noexcept {
	return NativeMem::Stats();
}
void NativeMemoryRanges(std::vector<std::pair<uint64_t, uint64_t>>* out) {
	out->clear();
	std::shared_lock lock(NativeMem::g_ranges_mutex);
	for (const auto& [v, s]: NativeMem::g_ranges) out->emplace_back(v, s);
}
bool NativeTakeWritten([[maybe_unused]] uint64_t vaddr, [[maybe_unused]] uint64_t size,
                       [[maybe_unused]] std::vector<uint64_t>* pages) noexcept {
#if KYTY_PLATFORM == KYTY_PLATFORM_WINDOWS
	constexpr ULONG_PTR             Batch = 65536;
	thread_local std::vector<void*> found(Batch);
	const auto                      t0  = CostNowNs();
	const uint64_t                  end = vaddr + size;
	bool                            ok  = true;
	for (uint64_t from = vaddr; from < end;) {
		ULONG_PTR count       = Batch;
		DWORD     granularity = 0;
		NativeMem::g_counters.watch_calls.fetch_add(1, std::memory_order_relaxed);
		if (GetWriteWatch(WRITE_WATCH_FLAG_RESET, reinterpret_cast<void*>(from), end - from, found.data(), &count,
		                  &granularity) != 0) {
			ok = false;
			static std::atomic<uint32_t> said {0};
			if (said.fetch_add(1) < 4) {
				std::fprintf(stderr, "[native-memory] GetWriteWatch 0x%016llx+0x%llx failed: 0x%08x\n",
				             static_cast<unsigned long long>(from), static_cast<unsigned long long>(end - from),
				             static_cast<unsigned>(GetLastError()));
			}
			break;
		}
		for (ULONG_PTR i = 0; i < count; ++i) pages->push_back(reinterpret_cast<uint64_t>(found[i]));
		NativeMem::g_counters.watch_pages.fetch_add(count, std::memory_order_relaxed);
		if (count < Batch) break;
		from = reinterpret_cast<uint64_t>(found[count - 1]) + 0x1000u;
	}
	NativeMem::g_counters.watch_ns.fetch_add(CostNowNs() - t0, std::memory_order_relaxed);
	return ok;
#else
	return false;
#endif
}
void NativeMemoryReport(double seconds, const char* extra) {
	auto&      c  = NativeMem::g_counters;
	const auto s  = seconds > 0 ? seconds : 1.0;
	const auto pc = c.protect_calls.exchange(0);
	const auto pn = c.protect_ns.exchange(0);
	const auto wc = c.watch_calls.exchange(0);
	const auto wn = c.watch_ns.exchange(0);
	const auto wp = c.watch_pages.exchange(0);
	std::fprintf(stderr,
	             "[native-memory] %s | VirtualProtect (tracker) %.0f/s %.2f ms/s | GetWriteWatch %.0f/s %.2f ms/s, "
	             "pages written %.0f/s | native maps %llu (%llu MB) refused %llu unmapped %llu to-view %llu, copies %.1f ms "
	             "| guarded copies %llu (opened %llu) | %s\n",
	             NativeMemoryEnabled() ? "ON" : (NativeMemoryVerify() ? "VERIFY" : "off (stats)"), static_cast<double>(pc) / s,
	             static_cast<double>(pn) / 1e6 / s, static_cast<double>(wc) / s, static_cast<double>(wn) / 1e6 / s,
	             static_cast<double>(wp) / s, static_cast<unsigned long long>(c.maps.load()),
	             static_cast<unsigned long long>(c.map_bytes.load() >> 20u), static_cast<unsigned long long>(c.fallbacks.load()),
	             static_cast<unsigned long long>(c.unmaps.load()), static_cast<unsigned long long>(c.demotes.load()),
	             static_cast<double>(c.copy_ns.load()) / 1e6, static_cast<unsigned long long>(c.guarded.exchange(0)),
	             static_cast<unsigned long long>(c.guarded_opened.exchange(0)), extra != nullptr ? extra : "");
}

bool FreeGuestMemory(uint64_t vaddr, uint64_t size) {
	MemoryOperationLock memory_operation_lock(__func__);

	constexpr uint64_t GuestPageSize = 0x4000;
	if (vaddr == 0 || size == 0 || size > UINT64_MAX - (GuestPageSize - 1u)) {
		return false;
	}
	const auto mapped_size = (size + GuestPageSize - 1u) & ~(GuestPageSize - 1u);
	(void)RequireGuestRuntimeMemory(vaddr, mapped_size);
	UnmapGpuRange(vaddr, mapped_size);
	return FreeGuestMemoryOwner(vaddr, mapped_size);
}

int KYTY_SYSV_ABI KernelMprotect(const void* addr, size_t len, int prot) {
	PRINT_NAME();

	MemoryOperationLock memory_operation_lock(__func__);

	auto vaddr = reinterpret_cast<uint64_t>(addr);

	LOGF("\t addr = 0x%016" PRIx64 "\n"
	     "\t len  = 0x%016" PRIx64 "\n",
	     vaddr, static_cast<uint64_t>(len));

	constexpr uint64_t PAGE_SIZE    = 0x4000;
	auto               aligned_addr = vaddr & ~(PAGE_SIZE - 1);
	const auto         page_offset  = vaddr - aligned_addr;
	if (len > UINT64_MAX - page_offset || len + page_offset > UINT64_MAX - (PAGE_SIZE - 1)) {
		EXIT("memory-protection range overflows: addr=0x%016" PRIx64 " size=0x%016" PRIx64 "\n",
		     vaddr, static_cast<uint64_t>(len));
	}
	auto aligned_len = (len + page_offset + PAGE_SIZE - 1) & ~(PAGE_SIZE - 1);

	if (aligned_len == 0) {
		return OK;
	}

	VirtualMemory::Mode mode     = VirtualMemory::Mode::NoAccess;
	GpuAccessMode       gpu_mode = GpuAccessMode::NoAccess;

	if (!DecodeMemoryProtection(prot, &mode, &gpu_mode)) {
		return KERNEL_ERROR_EINVAL;
	}
	std::vector<VirtualRanges::Range> old_ranges;
	if (!g_virtual_ranges->QuerySpan(aligned_addr, aligned_len, &old_ranges) ||
	    std::any_of(old_ranges.begin(), old_ranges.end(),
	                [](const auto& range) { return !IsCommittedRangeType(range.type); })) {
		EXIT("memory-protection range is not fully mapped: addr=0x%016" PRIx64 " size=0x%016" PRIx64
		     "\n",
		     aligned_addr, aligned_len);
	}
	const auto old_mode = static_cast<VirtualMemory::Mode>(
	    old_ranges.front().protection & (PROT_CPU_READ | PROT_CPU_WRITE | PROT_CPU_EXEC));
	ForgetGpuProtectionFaults(aligned_addr, aligned_len);
	bool ok = g_guest_address_space->Protect(aligned_addr, aligned_len, mode);

	if (!ok) {
		EXIT("host memory-protection update failed: addr=0x%016" PRIx64 " size=0x%016" PRIx64
		     " prot=0x%08x\n",
		     aligned_addr, aligned_len, prot);
	}
	for (const auto& old_range: old_ranges) {
		if (old_range.type == VirtualRangeType::Direct) {
			g_physical_memory->ProtectMapping(old_range.start, old_range.size, prot, mode,
			                                  gpu_mode);
		} else if (old_range.type == VirtualRangeType::Flexible) {
			g_flexible_memory->Protect(old_range.start, old_range.size, prot, mode, gpu_mode);
		}
	}
	g_virtual_ranges->Protect(aligned_addr, aligned_len, prot);
	// A writable guest protection replaced the tracker's on watched pages: their CPU writes
	// would stop faulting.
	if ((prot & PROT_CPU_WRITE) != 0) {
		ResyncGpuRangeProtection(aligned_addr, aligned_len);
	}

	LOGF("\t prot: %s -> %s\n", magic_enum::enum_name(old_mode), magic_enum::enum_name(mode));

	return OK;
}

int KYTY_SYSV_ABI KernelMtypeprotect(const void* addr, size_t len, int type, int prot) {
	PRINT_NAME();

	MemoryOperationLock memory_operation_lock(__func__);

	LOGF("\t addr = 0x%016" PRIx64 "\n"
	     "\t len  = 0x%016" PRIx64 "\n"
	     "\t type = 0x%08" PRIx32 "\n"
	     "\t prot = 0x%08" PRIx32 "\n",
	     reinterpret_cast<uint64_t>(addr), static_cast<uint64_t>(len), static_cast<uint32_t>(type),
	     static_cast<uint32_t>(prot));

	return KernelMprotect(addr, len, prot);
}

int KYTY_SYSV_ABI KernelBatchMap2(KernelBatchMapEntry* entries, int num_entries,
                                  int* num_entries_out, int flags) {
	PRINT_NAME();

	MemoryOperationLock memory_operation_lock(__func__);

	LOGF("\t entries         = %p\n"
	     "\t num_entries     = %d\n"
	     "\t num_entries_out = %p\n"
	     "\t flags           = 0x%08" PRIx32 "\n",
	     static_cast<void*>(entries), num_entries, static_cast<void*>(num_entries_out),
	     static_cast<uint32_t>(flags));

	enum MemoryOpTypes {
		MAP_OP_MAP_DIRECT   = 0,
		MAP_OP_UNMAP        = 1,
		MAP_OP_PROTECT      = 2,
		MAP_OP_MAP_FLEXIBLE = 3,
		MAP_OP_TYPE_PROTECT = 4,
	};

	if (entries == nullptr || num_entries < 0) {
		return KERNEL_ERROR_EINVAL;
	}

	int processed = 0;

	// KYTY_MEMLOCK_LOG=<ms>: a batch that took longer reports its operations and where the time went.
	const auto batch_begin = CostNowNs();
	const auto cost_begin  = MapCostSnapshot();
	uint64_t   op_ns[5] {};
	uint32_t   op_count[5] {};
	uint64_t   op_bytes[5] {};
	struct BatchReport {
		const uint64_t& begin;
		const MapCost&  cost0;
		uint64_t*       ns;
		uint32_t*       count;
		uint64_t*       bytes;
		~BatchReport() {
			const auto limit = MemLockLogMs();
			const auto total = CostNowNs() - begin;
			static std::atomic<uint32_t> lines {0};
			if (limit == 0 || total < uint64_t {limit} * 1000000u || lines.fetch_add(1) >= 128u) {
				return;
			}
			const auto c = MapCostSnapshot();
			const auto d = [](uint64_t a, uint64_t b) { return static_cast<double>(b - a) / 1e6; };
			std::fprintf(stderr,
			             "[batch-map] %.1f ms: map %u (%.1f MB) %.1f ms, unmap %u (%.1f MB) %.1f ms, protect %u %.1f "
			             "ms, flexible %u %.1f ms, type-protect %u %.1f ms | replace %.1f, host backing %.1f, "
			             "can-map %.1f, query %.1f, physical map %.1f, find %.1f, publish+ %.1f, gpu map %.1f, gpu "
			             "unmap %.1f, munmap lock %.1f, munmap backing %.1f, owner %.1f, range table %.1f ms | host: "
			             "commit %.1f ms (%.1f MB), map view %.1f ms (%llu), protect view %.1f ms\n",
			             static_cast<double>(total) / 1e6, count[0], static_cast<double>(bytes[0]) / 1048576.0,
			             static_cast<double>(ns[0]) / 1e6, count[1], static_cast<double>(bytes[1]) / 1048576.0,
			             static_cast<double>(ns[1]) / 1e6, count[2], static_cast<double>(ns[2]) / 1e6, count[3],
			             static_cast<double>(ns[3]) / 1e6, count[4], static_cast<double>(ns[4]) / 1e6,
			             d(cost0.replace_ns, c.replace_ns), d(cost0.backing_ns, c.backing_ns),
			             d(cost0.steps[0], c.steps[0]), d(cost0.steps[1], c.steps[1]),
			             d(cost0.steps[2], c.steps[2]), d(cost0.steps[3], c.steps[3]),
			             d(cost0.steps[4], c.steps[4]), d(cost0.gpu_map_ns, c.gpu_map_ns),
			             d(cost0.gpu_unmap_ns, c.gpu_unmap_ns), d(cost0.unmap_steps[0], c.unmap_steps[0]),
			             d(cost0.unmap_steps[2], c.unmap_steps[2]), d(cost0.unmap_steps[3], c.unmap_steps[3]),
			             d(cost0.unmap_steps[4], c.unmap_steps[4]), d(cost0.commit_ns, c.commit_ns),
			             static_cast<double>(c.commit_bytes - cost0.commit_bytes) / 1048576.0,
			             d(cost0.mapview_ns, c.mapview_ns), static_cast<unsigned long long>(c.mapviews - cost0.mapviews),
			             d(cost0.view_protect_ns, c.view_protect_ns));
		}
	} batch_report {batch_begin, cost_begin, op_ns, op_count, op_bytes};

	// The GPU side of each run of unmap entries is done in one GPU-thread trip ahead of the run
	// (PrepareGpuUnmap), instead of one trip per entry: a batch of 512 unmaps spent 46 of its 58 ms
	// in those trips (cutscene, 2026-10-18). KYTY_BATCHMAP_GPU_UNMAP=0: one trip per entry.
	static const bool batch_gpu_unmap = [] {
		const char* value = std::getenv("KYTY_BATCHMAP_GPU_UNMAP");
		return value == nullptr || value[0] != '0';
	}();
	std::vector<std::pair<uint64_t, uint64_t>> run_ranges;

	for (int i = 0; i < num_entries; i++, processed++) {
		auto* entry = &entries[i];

		if (batch_gpu_unmap && entry->operation == MAP_OP_UNMAP &&
		    (i == 0 || entries[i - 1].operation != MAP_OP_UNMAP)) {
			run_ranges.clear();
			for (int next = i; next < num_entries && entries[next].operation == MAP_OP_UNMAP; next++) {
				const auto start = reinterpret_cast<uint64_t>(entries[next].start);
				const auto size  = static_cast<uint64_t>(entries[next].length);
				if (size == 0) {
					break;
				}
				if (UINT64_MAX - start >= size && IsGpuAddressRange(start, size)) {
					run_ranges.emplace_back(start, size);
				}
			}
			PrepareGpuUnmap(run_ranges);
		}

		LOGF("\t [%d] start = %p, offset = 0x%016" PRIx64 ", length = 0x%016" PRIx64
		     ", prot = 0x%02" PRIx32 ", type = 0x%02" PRIx32 ", op = %d\n",
		     i, entry->start, entry->offset, entry->length,
		     static_cast<uint32_t>(entry->protection), static_cast<uint32_t>(entry->type),
		     entry->operation);

		if (entry->length == 0 || entry->operation < MAP_OP_MAP_DIRECT ||
		    entry->operation > MAP_OP_TYPE_PROTECT) {
			break;
		}

		int        result   = OK;
		const auto op_begin = CostNowNs();
		struct OpCost {
			uint64_t begin;
			uint64_t* ns;
			~OpCost() { *ns += CostNowNs() - begin; }
		} op_cost {op_begin, &op_ns[entry->operation]};
		op_count[entry->operation]++;
		op_bytes[entry->operation] += entry->length;
		switch (entry->operation) {
			case MAP_OP_MAP_DIRECT:
				result = KernelMapNamedDirectMemory(&entry->start, entry->length, entry->protection,
				                                    flags, static_cast<int64_t>(entry->offset), 0,
				                                    "anon");
				break;
			case MAP_OP_UNMAP:
				result = KernelMunmap(reinterpret_cast<uint64_t>(entry->start), entry->length);
				break;
			case MAP_OP_PROTECT:
				result = KernelMprotect(entry->start, entry->length, entry->protection);
				break;
			case MAP_OP_MAP_FLEXIBLE:
				result = KernelMapNamedFlexibleMemory(&entry->start, entry->length,
				                                      entry->protection, flags, "anon");
				break;
			case MAP_OP_TYPE_PROTECT:
				result =
				    KernelMtypeprotect(entry->start, entry->length, entry->type, entry->protection);
				break;
			default: result = KERNEL_ERROR_EINVAL; break;
		}

		if (result != OK) {
			if (num_entries_out != nullptr) {
				*num_entries_out = processed;
			}
			return result;
		}
	}

	if (num_entries_out != nullptr) {
		*num_entries_out = processed;
	}

	return (processed == num_entries ? OK : KERNEL_ERROR_EINVAL);
}

int KYTY_SYSV_ABI KernelBatchMap(KernelBatchMapEntry* entries, int num_entries,
                                 int* num_entries_out) {
	constexpr int GUEST_MAP_FIXED = 0x10;
	return KernelBatchMap2(entries, num_entries, num_entries_out, GUEST_MAP_FIXED);
}

static bool IsAligned(uint64_t value, uint64_t alignment) {
	return alignment == 0 || (value & (alignment - 1u)) == 0;
}

static void MemoryPoolSubtractCommitted(uint64_t len) {
	auto current = g_memory_pool_committed.load(std::memory_order_relaxed);
	while (current != 0) {
		const auto next = (current > len ? current - len : 0);
		if (g_memory_pool_committed.compare_exchange_weak(current, next,
		                                                  std::memory_order_relaxed)) {
			return;
		}
	}
}

int KYTY_SYSV_ABI KernelMemoryPoolExpand(int64_t search_start, int64_t search_end, size_t len,
                                         size_t alignment, int64_t* phys_addr_out) {
	PRINT_NAME();

	MemoryOperationLock memory_operation_lock(__func__);

	constexpr uint64_t POOL_PAGE_SIZE = 0x10000;
	if (search_start < 0 || search_end <= search_start || len == 0 ||
	    (len & (POOL_PAGE_SIZE - 1u)) != 0 || phys_addr_out == nullptr ||
	    (alignment != 0 &&
	     (!std::has_single_bit(alignment) || (alignment & (POOL_PAGE_SIZE - 1u)) != 0))) {
		return KERNEL_ERROR_EINVAL;
	}
	if (static_cast<uint64_t>(search_end - search_start) < len) {
		return KERNEL_ERROR_ENOMEM;
	}

	const auto effective_alignment = (alignment != 0 ? alignment : POOL_PAGE_SIZE);
	uint64_t   phys_addr           = 0;
	if (!g_physical_memory->Alloc(static_cast<uint64_t>(search_start),
	                              static_cast<uint64_t>(search_end), len, effective_alignment,
	                              &phys_addr, 0, PhysicalMemory::AllocationKind::Pooled)) {
		return KERNEL_ERROR_ENOMEM;
	}

	g_pooled_memory->Expand(phys_addr, len);
	*phys_addr_out = static_cast<int64_t>(phys_addr);

	LOGF("\t search_start = 0x%016" PRIx64 "\n"
	     "\t search_end   = 0x%016" PRIx64 "\n"
	     "\t len          = 0x%016" PRIx64 "\n"
	     "\t alignment    = 0x%016" PRIx64 "\n"
	     "\t phys_addr    = 0x%016" PRIx64 "\n",
	     search_start, search_end, static_cast<uint64_t>(len), static_cast<uint64_t>(alignment),
	     phys_addr);
	return OK;
}

int KYTY_SYSV_ABI KernelMemoryPoolReserve(void* addr_in, size_t len, size_t alignment, int flags,
                                          void** addr_out) {
	PRINT_NAME();

	MemoryOperationLock memory_operation_lock(__func__);

	LOGF("\t addr_in   = 0x%016" PRIx64 "\n"
	     "\t len       = 0x%016" PRIx64 "\n"
	     "\t alignment = 0x%016" PRIx64 "\n"
	     "\t flags     = 0x%08" PRIx32 "\n"
	     "\t addr_out  = %p\n",
	     reinterpret_cast<uint64_t>(addr_in), static_cast<uint64_t>(len),
	     static_cast<uint64_t>(alignment), static_cast<uint32_t>(flags),
	     static_cast<void*>(addr_out));

	constexpr uint64_t POOL_RESERVE_ALIGNMENT = 0x200000;

	if (addr_out == nullptr || len == 0 || !IsAligned(len, POOL_RESERVE_ALIGNMENT)) {
		return KERNEL_ERROR_EINVAL;
	}
	if (alignment != 0 &&
	    (!std::has_single_bit(alignment) || !IsAligned(alignment, POOL_RESERVE_ALIGNMENT))) {
		return KERNEL_ERROR_EINVAL;
	}

	void*      out_addr          = addr_in;
	const auto reserve_alignment = (alignment != 0 ? alignment : POOL_RESERVE_ALIGNMENT);
	const int  ret = KernelReserveVirtualRange(&out_addr, len, flags, reserve_alignment);
	if (ret == OK) {
		const auto           out_vaddr = reinterpret_cast<uint64_t>(out_addr);
		VirtualRanges::Range reserved_range {};
		if (!g_virtual_ranges->Query(out_vaddr, 0, &reserved_range) ||
		    reserved_range.start != out_vaddr || reserved_range.size != len ||
		    !IsReservedRangeType(reserved_range.type)) {
			return KERNEL_ERROR_EBUSY;
		}
		if (!g_virtual_ranges->ReplaceSpan(out_vaddr, len, VirtualRangeType::Reserved, 0, 0, 0,
		                                   VirtualRangeType::PoolReserved, reserved_range.name)) {
			return KERNEL_ERROR_EBUSY;
		}
		*addr_out = out_addr;
		LOGF("\t out_addr  = 0x%016" PRIx64 "\n", reinterpret_cast<uint64_t>(out_addr));
	}

	return ret;
}

int KYTY_SYSV_ABI KernelMemoryPoolCommit(void* addr, size_t len, int type, int prot, int flags) {
	PRINT_NAME();

	MemoryOperationLock memory_operation_lock(__func__);

	LOGF("\t addr  = 0x%016" PRIx64 "\n"
	     "\t len   = 0x%016" PRIx64 "\n"
	     "\t type  = 0x%08" PRIx32 "\n"
	     "\t prot  = 0x%08" PRIx32 "\n"
	     "\t flags = 0x%08" PRIx32 "\n",
	     reinterpret_cast<uint64_t>(addr), static_cast<uint64_t>(len), static_cast<uint32_t>(type),
	     static_cast<uint32_t>(prot), static_cast<uint32_t>(flags));

	constexpr uint64_t POOL_COMMIT_ALIGNMENT = 0x10000;
	constexpr int      PROT_CPU_EXEC         = 0x04;

	if (addr == nullptr || len == 0 || !IsAligned(len, POOL_COMMIT_ALIGNMENT) ||
	    (prot & PROT_CPU_EXEC) != 0) {
		return KERNEL_ERROR_EINVAL;
	}

	VirtualMemory::Mode mode     = VirtualMemory::Mode::NoAccess;
	GpuAccessMode       gpu_mode = GpuAccessMode::NoAccess;
	if (!DecodeMemoryProtection(prot, &mode, &gpu_mode)) {
		return KERNEL_ERROR_EINVAL;
	}

	const auto vaddr = reinterpret_cast<uint64_t>(addr);

	VirtualRanges::Range old_range {};
	if (!g_virtual_ranges->Query(vaddr, 0, &old_range) ||
	    old_range.type != VirtualRangeType::PoolReserved ||
	    len > old_range.size - (vaddr - old_range.start)) {
		return KERNEL_ERROR_EACCES;
	}

	std::vector<PooledMemory::Mapping> mappings;
	if (!g_pooled_memory->Allocate(vaddr, len, gpu_mode, &mappings)) {
		return KERNEL_ERROR_ENOMEM;
	}

	std::vector<PooledMemory::Mapping> mapped;
	auto                               rollback = [&]() {
		if (!UnmapPooledBackingTransactional(mapped, mode)) {
			EXIT("failed to roll back pooled-memory backing maps\n");
		}
		GpuAccessMode rollback_gpu_mode = GpuAccessMode::NoAccess;
		if (!g_pooled_memory->Release(vaddr, len, &rollback_gpu_mode)) {
			EXIT("failed to release pooled-memory rollback allocation\n");
		}
	};

	for (const auto& mapping: mappings) {
		auto       failure_reason = GuestBackingStore::FailureReason::None;
		const bool ok = g_guest_address_space->MapBacking(mapping.vaddr, mapping.size,
		                                                  mapping.phys_addr, mode, &failure_reason);
		if (!ok) {
			LOGF_COLOR(Log::Color::Red, "\t pool backing map failed: %s\n",
			           GuestBackingStore::GetFailureReasonName(failure_reason));
			rollback();
			return KERNEL_ERROR_ENOMEM;
		}
		mapped.push_back(mapping);
	}

	if (!g_virtual_ranges->ReplaceSpan(vaddr, len, VirtualRangeType::PoolReserved, 0, prot, type,
	                                   VirtualRangeType::Pooled, old_range.name)) {
		rollback();
		return KERNEL_ERROR_EBUSY;
	}

	MapGpuRange(vaddr, len);

	if (g_alloc_callback != nullptr) {
		g_alloc_callback(vaddr, len);
	}

	g_memory_pool_committed.fetch_add(len, std::memory_order_relaxed);

	return OK;
}

static int DecommitMemoryPoolRange(uint64_t vaddr, size_t len) {
	VirtualRanges::Range old_range {};
	if (!g_virtual_ranges->Query(vaddr, 0, &old_range)) {
		return KERNEL_ERROR_EACCES;
	}
	const auto chunk_len = std::min<uint64_t>(len, old_range.size - (vaddr - old_range.start));
	if (old_range.type == VirtualRangeType::PoolReserved) {
		return chunk_len < len ? DecommitMemoryPoolRange(vaddr + chunk_len, len - chunk_len) : OK;
	}
	if (old_range.type != VirtualRangeType::Pooled) {
		return KERNEL_ERROR_EACCES;
	}
	if (chunk_len < len) {
		const int ret = DecommitMemoryPoolRange(vaddr, chunk_len);
		return ret == OK ? DecommitMemoryPoolRange(vaddr + chunk_len, len - chunk_len) : ret;
	}

	std::vector<PooledMemory::Mapping> mappings;
	if (!g_pooled_memory->Query(vaddr, len, &mappings)) {
		return KERNEL_ERROR_EACCES;
	}

	VirtualMemory::Mode mode        = VirtualMemory::Mode::NoAccess;
	GpuAccessMode       decoded_gpu = GpuAccessMode::NoAccess;
	if (!DecodeMemoryProtection(old_range.protection, &mode, &decoded_gpu)) {
		return KERNEL_ERROR_EACCES;
	}
	if (!UnmapPooledBackingTransactional(mappings, mode)) {
		EXIT("pooled-memory backing transaction failed after GPU unmap: addr=0x%016" PRIx64
		     " size=0x%016" PRIx64 "\n",
		     vaddr, len);
	}

	GpuAccessMode gpu_mode = GpuAccessMode::NoAccess;
	if (!g_pooled_memory->Release(vaddr, len, &gpu_mode)) {
		EXIT("failed to release decommitted pooled-memory range\n");
	}

	g_virtual_ranges->Remove(vaddr, len);
	g_virtual_ranges->Add(vaddr, len, 0, 0, 0, VirtualRangeType::PoolReserved, old_range.name);

	if (g_free_callback != nullptr) {
		g_free_callback(vaddr, len);
	}

	MemoryPoolSubtractCommitted(len);
	return OK;
}

int KYTY_SYSV_ABI KernelMemoryPoolDecommit(void* addr, size_t len, int flags) {
	PRINT_NAME();

	MemoryOperationLock memory_operation_lock(__func__);

	LOGF("\t addr  = 0x%016" PRIx64 "\n"
	     "\t len   = 0x%016" PRIx64 "\n"
	     "\t flags = 0x%08" PRIx32 "\n",
	     reinterpret_cast<uint64_t>(addr), static_cast<uint64_t>(len),
	     static_cast<uint32_t>(flags));

	constexpr uint64_t POOL_COMMIT_ALIGNMENT = 0x10000;

	if (addr == nullptr || len == 0 || !IsAligned(len, POOL_COMMIT_ALIGNMENT)) {
		return KERNEL_ERROR_EINVAL;
	}

	const auto vaddr = reinterpret_cast<uint64_t>(addr);
	if (UINT64_MAX - vaddr < len) {
		return KERNEL_ERROR_EINVAL;
	}
	const auto end  = vaddr + len;
	auto       scan = vaddr;
	while (scan < end) {
		VirtualRanges::Range scan_range {};
		if (!g_virtual_ranges->Query(scan, 0, &scan_range) ||
		    (scan_range.type != VirtualRangeType::Pooled &&
		     scan_range.type != VirtualRangeType::PoolReserved)) {
			return KERNEL_ERROR_EACCES;
		}
		const auto next = std::min(end, scan_range.start + scan_range.size);
		if (next <= scan) {
			return KERNEL_ERROR_EACCES;
		}
		scan = next;
	}

	UnmapGpuRange(vaddr, len);
	return DecommitMemoryPoolRange(vaddr, len);
}

int KYTY_SYSV_ABI KernelMemoryPoolBatch(const KernelMemoryPoolBatchEntry* entries, int num_entries,
                                        int* num_entries_out, int flags) {
	PRINT_NAME();

	MemoryOperationLock memory_operation_lock(__func__);

	if (entries == nullptr || num_entries < 0) {
		return KERNEL_ERROR_EINVAL;
	}

	enum MemoryPoolOp {
		POOL_OP_COMMIT       = 1,
		POOL_OP_DECOMMIT     = 2,
		POOL_OP_PROTECT      = 3,
		POOL_OP_TYPE_PROTECT = 4,
		POOL_OP_MOVE         = 5,
	};

	int processed = 0;
	int result    = OK;

	for (int i = 0; i < num_entries; i++, processed++) {
		const auto& entry = entries[i];
		switch (entry.op) {
			case POOL_OP_COMMIT:
				result = KernelMemoryPoolCommit(entry.commit.addr, entry.commit.len,
				                                entry.commit.type, entry.commit.prot, entry.flags);
				break;
			case POOL_OP_DECOMMIT:
				result =
				    KernelMemoryPoolDecommit(entry.decommit.addr, entry.decommit.len, entry.flags);
				break;
			case POOL_OP_PROTECT:
				result = KernelMprotect(entry.protect.addr, entry.protect.len, entry.protect.prot);
				break;
			case POOL_OP_TYPE_PROTECT:
				result = KernelMtypeprotect(entry.type_protect.addr, entry.type_protect.len,
				                            entry.type_protect.type, entry.type_protect.prot);
				break;
			case POOL_OP_MOVE:
			default: result = KERNEL_ERROR_EINVAL; break;
		}

		if (result != OK) {
			break;
		}
	}

	if (num_entries_out != nullptr) {
		*num_entries_out = processed;
	}

	(void)flags;
	return result;
}

int KYTY_SYSV_ABI KernelMemoryPoolGetBlockStats(KernelMemoryPoolBlockStats* output,
                                                size_t                      output_size) {
	PRINT_NAME();

	MemoryOperationLock memory_operation_lock(__func__);

	if (output == nullptr && output_size != 0) {
		return KERNEL_ERROR_EFAULT;
	}

	KernelMemoryPoolBlockStats stats {};
	constexpr uint64_t         BLOCK_SIZE = 0x10000;
	const uint64_t             committed  = g_memory_pool_committed.load(std::memory_order_relaxed);
	const uint64_t available = (g_pooled_memory != nullptr ? g_pooled_memory->Available() : 0);

	stats.available_flushed_blocks = static_cast<int32_t>(available / BLOCK_SIZE);
	stats.available_cached_blocks  = 0;
	stats.allocated_flushed_blocks = static_cast<int32_t>(committed / BLOCK_SIZE);
	stats.allocated_cached_blocks  = 0;

	const auto copy_size = std::min(output_size, sizeof(stats));
	if (copy_size != 0) {
		std::memcpy(output, &stats, copy_size);
	}

	return OK;
}

} // namespace Libs::LibKernel::Memory
