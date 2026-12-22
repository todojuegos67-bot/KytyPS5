#include "kernel/memory.h"
#include "local/mem-guard.h" // Traido de todojuegos67-bot/kytyps5 (GPL-2): MemGuard::RetryOs (memoryAddressSpace.inc)
#include "live-census.h"
#include "live-counters.h"
#include "gpu-idle.h"
#include "hoist-watch.h"
#include "live-trace.h"
#include "time-census.h"
#include "fresh-memory.h"

#include "common/assert.h"
#include "common/hostException.h"
#include "common/logging/log.h"
#include "common/magicEnum.h"
#include "common/stringUtils.h"
#include "common/threads.h"
#include "common/virtualMemory.h"
#include "graphics/guest_gpu/graphicsRun.h"
#include "graphics/host_gpu/renderer/cache/gpuResourceManager.h"
#include "graphics/host_gpu/renderer/demonsSouls.h"
#include "libs/errno.h"
#include "libs/libs.h"
#include "native-resource-state.h"
#include "texture-offload.h"
#include "textura-final.h" // (textura-final)
#include "write-guard.h"
#include "speculation-state.h"
#include "weave.h"

#include <algorithm>
#include <array>
#include <atomic>
#include <bit>
#include <chrono>
#include <cstddef>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <map>
#include <memory>
#include <mutex>
#include <condition_variable>
#include <deque>
#include <shared_mutex>
#include <thread>
#include <vector>

#include <immintrin.h>

#if KYTY_PLATFORM == KYTY_PLATFORM_WINDOWS
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h> // IWYU pragma: keep
#include <psapi.h>   // (K32QueryWorkingSetEx: CountReadGuardRace)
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

// (fork-weave-port, 12-17) native-memory.h at file scope: included inside Libs::LibKernel::Memory it made a second
// NativeMemory::Store() (Libs::LibKernel::Memory::NativeMemory), so the [ram] line (ds-metricas.h, ::NativeMemory) read
// a null store: "comprometida 0.0 GB (toda, sin mem-nativa)" with mem-nativa active. One Store() for the whole exe now.
#include "local/native-memory.h"
#include "local/local-platform.h" // (ramsim) SetWorkingSetLimits, RamBallastBytes
#include "local/ram-margen.h"    // (ram-margen) margen de RAM para Windows: guardas, suelo residente, minimo duro

extern "C" {
extern volatile std::atomic_uint32_t kyty_local_speculate_mode; // KYTY_SPECULATE (graphics/guest_gpu/speculation.cpp)
}

namespace Libs::LibKernel::Memory {

extern "C" {
// 1: small host-copy reads of guest backing take a lock-free read transaction
// with a cached translation instead of the backing mutex.
[[gnu::used]] volatile std::atomic_uint32_t kyty_local_backing_read_mode {1};
// 1: a partial unmap of a view (Windows) leaves the range parked in the view instead of unmapping the whole view and
// mapping its other parts again (GuestBackingStore::UnmapOne); 2: parked no-access (a stray access faults, for
// debugging). 0: views with nothing parked yet are split at once, as before (a view holding parked ranges keeps parking).
[[gnu::used]] volatile std::atomic_uint32_t kyty_local_park_unmaps {1};
// Windows (KYTY_READ_GUARD=0 turns it off): a guest view's no access (the GPU trackers' read protection of pages the GPU
// wrote, the texture offload's holds) is a guard page over read-only instead, armed again at once by the fault it raises
// and the page given its trackers' protection once the fault is served (hostException.cpp). Bug check 0x1A/0x41202
// (issues #5, #50: a no-access page of a paged section view) came with no access only: the stand-alone reproducer
// (_transfer/bsod-tests/ptetest4) blue-screened a 32 GB laptop under paging in 15, 529 and 656 s, and ran 1800 s with
// guard pages, and 1800 s with read-only / read-write only, under the same or heavier paging; the emulator itself with
// a RAM hog leaving ~0.4 GB free (16 GB policies, deaths and world trips) blue-screened in 7.4 min without guards (the
// desktop in 5.5) and ran 22 min with them (10-23). (The texture offload's backing view takes guards too:
// texture-offload.h Protect.) A live change applies to the protections made after it (guards made before are still
// served).
// On by default with 20 GiB of RAM or less only (the PC's, not LocalPlatform::EmulatorMemory as the other savings: with
// that, v20261029 gave guards to a 24 GB PC whose other programs held the rest, its RAM then ran full, the hot reads
// below stood aside, and textures were there one frame and gone the next, issue #242; KYTY_READ_GUARD=1|0 sets it): a
// guard is gone from its page the moment
// it raises the fault, and other threads read the page meanwhile without one. The game reads GPU-written pages from
// several threads at once: with guards, whole areas lost their light, screen tiles turned black or the picture showed at
// twice its size (issues #157, #158, #159; reproduced at the Tower of Latria with a 1080p render and DLSS: black and
// dark frames from the second point of the tour, every frame right without guards), and putting the guard back without
// waiting (f2ecf299) did not help. The blue screen needs the RAM to run full: the PCs with little of it keep the guards.
// With guards, the pages the game reads back keep no access, their memory locked in RAM (kyty_local_hot_reads below):
// the same tour with guards read a page before its guard was back ~0.9 times a frame, with them 0.001, every frame right.
[[gnu::used]] volatile std::atomic_uint32_t kyty_local_read_guard {[] {
	// (The emulator's RAM measured here, before main: what other programs hold, not yet what the emulator took.)
	LocalPlatform::PrimeEmulatorMemory(); // (fluidez1: the value is fixed at the first call after main)
	if (const char* value = std::getenv("KYTY_READ_GUARD"); value != nullptr && *value != '\0') return value[0] == '0' ? 0u : 1u;
	const auto ram = LocalPlatform::PhysicalMemory();
	return ram != 0 && ram <= (uint64_t {20} << 30u) ? 1u : 0u;
}()};
// KYTY_HOT_READS (live kyty_local_hot_reads, on by default): with guard pages, the pages the game read back lately keep
// no access instead, their page of the backing view locked in RAM (GuestAddressSpace::NoteRead), while the PC has 1.5 GiB
// of RAM left or more (KYTY_HOT_READS_MIN_AVAIL_MB, GuestAddressSpace::HotReadsPressure). 0: guards everywhere.
[[gnu::used]] volatile std::atomic_uint32_t kyty_local_hot_reads {[] {
	const char* value = std::getenv("KYTY_HOT_READS");
	return value != nullptr && value[0] == '0' ? 0u : 1u;
}()};
}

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
static Graphics::GpuResourceManager* g_gpu_resources               = nullptr;

// Every out-of-memory answer to the guest, on stdout (the first 64): a game that does not expect one
// can carry a null pointer into its data and crash much later, elsewhere.
static int NoMemory(const char* function, int line) {
	static std::atomic<uint32_t> logged {0};
	if (logged.fetch_add(1, std::memory_order_relaxed) < 64) {
		std::printf("Memory: ENOMEM to the guest from %s (memory.cpp:%d)\n", function, line);
		std::fflush(stdout);
	}
	return KERNEL_ERROR_ENOMEM;
}

// The latest GPU write-backs into guest memory, for crash reports: a pointer a game structure lost could
// have been overwritten by one.
struct WriteBackRecord {
	int64_t     ns;
	uint64_t    vaddr, size;
	const char* source;
};
static constexpr size_t      WriteBackRecords = 8192;
static WriteBackRecord        g_write_backs[WriteBackRecords];
static std::atomic<uint64_t> g_write_back_count {0};

static Graphics::GpuResourceManager& GetGpuResources() {
	EXIT_IF(g_gpu_resources == nullptr);
	return *g_gpu_resources;
}

static bool IsGpuAddressRange(uint64_t vaddr, uint64_t size) {
	constexpr uint64_t GPU_ADDRESS_LIMIT = 1ull << 40u;
	return vaddr != 0 && size != 0 && vaddr < GPU_ADDRESS_LIMIT && size < GPU_ADDRESS_LIMIT - vaddr;
}

// KYTY_BATCH_MAP_SYNCS (live batch_map_syncs; -1, the default: 2 under KYTY_SPECULATE=4, 0 otherwise): a KernelBatchMap2
// call's MAP_DIRECT entries into wholly reserved ranges have their GPU-side unmaps done in one GPU-thread command before
// the entries run (hoisted: what an entry's own UnmapGpuRange would do, earlier, over memory nothing maps) and their
// GPU-side maps in one after them (deferred), not two SendCommandSyncs an entry (one Demon's Souls level load's frame:
// ~160 entries, ~320 round trips, ~20 ms of the render thread's frame). Entries that overlap another, or are not fixed
// MAP_DIRECT into reserved memory, run as before; so does every call of fewer than two such entries. (2: the UNMAP entries
// too; one the call never runs, because an entry before it failed, has its GPU side rolled back: RollBackHoistedUnmaps.)
struct BatchGpuSyncs {
	bool                                       active = false, unmaps = false; // (unmaps: batch_map_syncs 2)
	std::vector<std::pair<uint64_t, uint64_t>> hoisted, maps;
	// (batch_map_syncs 2: each UNMAP entry whose GPU side the call unmapped up front: its index, span and committed ranges,
	// for the rollback of one the call never ran.)
	struct HoistedUnmap {
		int                                        index = 0;
		uint64_t                                   start = 0, size = 0;
		std::vector<std::pair<uint64_t, uint64_t>> committed;
	};
	std::vector<HoistedUnmap> unmap_entries;
	[[nodiscard]] bool Hoisted(uint64_t vaddr, uint64_t size) const {
		for (const auto& [begin, bytes]: hoisted)
			if (vaddr >= begin && size <= bytes && vaddr - begin <= bytes - size) return true;
		return false;
	}
};
static thread_local BatchGpuSyncs t_batch_gpu;

static void MapGpuRange(uint64_t vaddr, uint64_t size) {
	if (g_gpu_resources == nullptr || !IsGpuAddressRange(vaddr, size)) {
		return;
	}
	if (t_batch_gpu.active && t_batch_gpu.Hoisted(vaddr, size)) {
		t_batch_gpu.maps.emplace_back(vaddr, size); // (batch_map_syncs: with the call's others, after its entries)
		return;
	}
	const auto start = __rdtsc();
	GetGpuResources().MapMemory(vaddr, size);
	LiveCounters::Add(LiveCounters::GpuMapKt, (__rdtsc() - start) >> 10u);
}

// `releasing`: the range is unmapped or decommitted right after (GpuResourceManager::UnmapMemory).
static void UnmapGpuRange(uint64_t vaddr, uint64_t size, bool releasing = false) {
	if (g_gpu_resources == nullptr || !IsGpuAddressRange(vaddr, size)) {
		return;
	}
	if (t_batch_gpu.active && (!releasing || t_batch_gpu.unmaps) && t_batch_gpu.Hoisted(vaddr, size)) {
		// (The hoist check: a buffer or image registered over the range since the hoist would outlive the OS unmap that
		// follows: the entry's own GPU unmap then runs, as the per-entry path does.)
		if (!HoistWatch::Touched(vaddr, size)) {
			return;
		}
	}
	const auto start = __rdtsc();
	GetGpuResources().UnmapMemory(vaddr, size, releasing);
	LiveCounters::Add(LiveCounters::GpuUnmapKt, (__rdtsc() - start) >> 10u);
}

// A releasing UnmapGpuRange left the pages' host protection to the unmap; when the unmap fails
// they stay mapped, so they get their trackers' protection back.
static void RestoreGpuRangeProtection(uint64_t vaddr, uint64_t size) {
	if (g_gpu_resources == nullptr || !IsGpuAddressRange(vaddr, size)) {
		return;
	}
	GetGpuResources().SyncProtection(vaddr, size);
}

// batch_map_syncs 2, at the call's end: the UNMAP entries after entry `ran` (where the call stopped) never ran, but their
// GPU side was unmapped up front as a release (no protection restored): their trackers' protection is synced back, as
// KernelMunmap's failure does, and their committed ranges are mapped on the GPU again (with the call's deferred maps).
static void RollBackHoistedUnmaps(int ran) {
	for (const auto& entry: t_batch_gpu.unmap_entries) {
		if (entry.index <= ran) continue;
		RestoreGpuRangeProtection(entry.start, entry.size);
		for (const auto& [start, size]: entry.committed) MapGpuRange(start, size);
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

#if defined(KYTY_VIRTUAL_MEMORY_ALLOCATION_TESTS)
static uint32_t g_test_backing_store_unmaps_before_failure = UINT32_MAX;
#endif

#include "local/native-memory.h"
#include "memoryAddressSpace.inc"

void ReleaseFrameGenAddressHole() {
#if KYTY_PLATFORM == KYTY_PLATFORM_WINDOWS
	if (g_frame_gen_hole != nullptr) {
		VirtualFree(std::exchange(g_frame_gen_hole, nullptr), 0, MEM_RELEASE);
		std::printf("Memory: 64 GiB above the guest released for the Vulkan device (KYTY_FG_ADDRESS_HOLE=0: none)\n");
		std::fflush(stdout);
	}
#endif
}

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

// The guest's virtual ranges, sorted and disjoint, keyed by their start. A tree: a streamed texture pool leaves tens of
// thousands of ranges (one per direct mapping, never merged), and as a sorted vector each insertion or removal moved
// the ranges after it (~80 bytes each): up to ~10 ms per munmap, 70 ms of a frame when the game unmapped and mapped
// hundreds of pages at once, growing with play time (0.3-0.8 s stalls after world switches).
class VirtualRanges {
public:
	VirtualRanges() = default;
	~VirtualRanges() {
		for (auto& chunk: m_committed) delete[] chunk.load(std::memory_order_relaxed);
	}
	KYTY_CLASS_NO_COPY(VirtualRanges);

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

	// (ram-desglose, 12-21) Diagnostics: up to `max` ranges whose start is `from` or more, in address order, appended to
	// `out`; returns the address to go on from (0: no more). The mutex is held for those `max` ranges only (the caller
	// asks a few hundred at a time: a map or unmap of the game's waits microseconds, not the whole tree's walk).
	uint64_t Slice(uint64_t from, size_t max, std::vector<GuestRangeInfo>* out) {
		Common::LockGuard lock(m_mutex);
		auto              it = m_ranges.lower_bound(from);
		for (size_t n = 0; it != m_ranges.end() && n < max; ++it, ++n) {
			const Range&   range = it->second;
			GuestRangeInfo info {};
			info.start       = range.start;
			info.size        = range.size;
			info.offset      = range.offset;
			info.protection  = range.protection;
			info.memory_type = range.memory_type;
			info.type        = static_cast<int>(range.type);
			info.committed   = IsCommittedRangeType(range.type);
			std::memcpy(info.name, range.name, sizeof(info.name));
			out->push_back(info);
		}
		return it != m_ranges.end() ? it->first : 0;
	}

	// Diagnostics (live `ranges`): every range, one tab-separated row each.
	void Dump(FILE* file) {
		Common::LockGuard lock(m_mutex);
		std::fprintf(file, "start\tsize\toffset\tprotection\tmemory_type\ttype\tname\n");
		for (const auto& [start, range]: m_ranges)
			std::fprintf(file, "0x%llx\t0x%llx\t0x%llx\t0x%x\t%d\t%d\t%s\n", static_cast<unsigned long long>(range.start),
			             static_cast<unsigned long long>(range.size), static_cast<unsigned long long>(range.offset),
			             static_cast<unsigned>(range.protection), range.memory_type, static_cast<int>(range.type), range.name);
	}

	bool Add(uint64_t start, uint64_t size, uint64_t offset, int protection, int memory_type,
	         VirtualRangeType type, const char* name, bool disallow_merge = false) {
		Common::LockGuard lock(m_mutex);
		Mutation          mutation(*this);

		if (start == 0 || size == 0) {
			return false;
		}
		auto position = m_ranges.lower_bound(start);
		if ((position != m_ranges.end() &&
		     VirtualRangesOverlap(start, size, position->second.start, position->second.size)) ||
		    (position != m_ranges.begin() &&
		     VirtualRangesOverlap(start, size, std::prev(position)->second.start,
		                          std::prev(position)->second.size))) {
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
		MergeAroundUnlocked(m_ranges.emplace_hint(position, start, r));
		if (IsCommittedRangeType(type)) MarkCommittedUnlocked(start, size, true);
		return true;
	}

	bool Remove(uint64_t start, uint64_t size) {
		Common::LockGuard lock(m_mutex);
		Mutation          mutation(*this);

		const auto position = m_ranges.find(start);
		if (position != m_ranges.end() && position->second.size == size) {
			if (IsCommittedRangeType(position->second.type)) MarkCommittedUnlocked(start, size, false);
			m_ranges.erase(position);
			return true;
		}
		return RemoveUnlocked(start, size);
	}

	bool HasOverlap(uint64_t start, uint64_t size) {
		Common::LockGuard lock(m_mutex);

		return FindOverlap(start, size) != nullptr;
	}

	bool QueryOverlap(uint64_t start, uint64_t size, Range* out) {
		EXIT_IF(out == nullptr);
		Common::LockGuard lock(m_mutex);

		const auto* overlap = FindOverlap(start, size);
		if (overlap == nullptr) {
			return false;
		}
		*out = *overlap;
		return true;
	}

	bool ReleaseReserved(uint64_t start, uint64_t size) {
		Common::LockGuard lock(m_mutex);
		Mutation          mutation(*this);

		// Ranges start at distinct addresses: only the one starting at `start` can match.
		const auto position = m_ranges.find(start);
		if (position != m_ranges.end() && position->second.size == size &&
		    IsReservedRangeType(position->second.type)) {
			m_ranges.erase(position);
		}
		return true;
	}

	bool ConsumeReserved(uint64_t start, uint64_t size,
	                     VirtualRangeType type = VirtualRangeType::Reserved) {
		Common::LockGuard lock(m_mutex);
		Mutation          mutation(*this);

		// Disjoint ranges: only the one containing `start` can contain the request.
		auto        end = End(start, size);
		const auto* r   = FindContainingUnlocked(start, type);
		if (r != nullptr && end <= End(r->start, r->size)) {
			RemoveUnlocked(start, size);
			return true;
		}

		return false;
	}

	bool ConsumeReservedSpan(uint64_t start, uint64_t size, Range* first_range = nullptr,
	                         VirtualRangeType type = VirtualRangeType::Reserved) {
		Common::LockGuard lock(m_mutex);
		Mutation          mutation(*this);

		if (size == 0) {
			return false;
		}

		auto current = start;
		auto end     = End(start, size);
		while (current < end) {
			const Range* candidate = FindContainingUnlocked(current, type);
			if (candidate == nullptr) {
				return false;
			}
			if (current == start && first_range != nullptr) {
				*first_range = *candidate;
			}
			current = std::min(end, End(candidate->start, candidate->size));
		}

		RemoveUnlocked(start, size);
		return true;
	}

	void Rename(uint64_t start, uint64_t size, const char* name) {
		Common::LockGuard lock(m_mutex);
		Mutation          mutation(*this);

		const auto position = m_ranges.find(start);
		if (position != m_ranges.end() && position->second.size == size) {
			CopyVirtualRangeName(position->second.name, name);
			MergeAroundUnlocked(position);
			return;
		}
		EditUnlocked(start, size, [name](Range* r) { CopyVirtualRangeName(r->name, name); });
	}

	void Protect(uint64_t start, uint64_t size, int protection) {
		Common::LockGuard lock(m_mutex);
		Mutation          mutation(*this);

		EditUnlocked(start, size, [protection](Range* r) { r->protection = protection; });
	}

	void SetMemoryType(uint64_t start, uint64_t size, int memory_type) {
		Common::LockGuard lock(m_mutex);
		Mutation          mutation(*this);

		EditUnlocked(start, size, [memory_type](Range* r) { r->memory_type = memory_type; });
	}

	bool Query(uint64_t addr, int flags, Range* out) {
		EXIT_IF(out == nullptr);

		Common::LockGuard lock(m_mutex);

		auto next = m_ranges.upper_bound(addr);
		if (next != m_ranges.begin()) {
			const auto& current = std::prev(next)->second;
			if (addr < End(current.start, current.size)) {
				*out = current;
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

		Common::LockGuard lock(m_mutex);
		out->clear();
		if (start == 0 || size == 0 || size > UINT64_MAX - start) {
			return false;
		}

		const auto end     = start + size;
		auto       current = start;
		// Ranges are sorted and disjoint: start at the last one beginning at or before `start`.
		auto first = m_ranges.upper_bound(start);
		if (first != m_ranges.begin()) {
			--first;
		}
		for (auto it = first; it != m_ranges.end(); ++it) {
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

	// The end of the committed virtual range `virtual_addr` lies in (0: none), itself, not the ranges after it.
	uint64_t MappingEnd(uint64_t virtual_addr) {
		thread_local std::array<std::pair<uint64_t, uint64_t>, 16> cache {};       // (begin, end) by address
		thread_local std::array<std::pair<uint64_t, uint64_t>, 16> cache_stamp {}; // (identity, epoch)
		const auto slot  = ((virtual_addr >> 20) ^ (virtual_addr >> 32)) & 15u;
		const auto epoch = m_epoch.load(std::memory_order_acquire);
		if (!(epoch & 1) && cache_stamp[slot] == std::pair {m_identity, epoch} && virtual_addr >= cache[slot].first &&
		    virtual_addr < cache[slot].second)
			return cache[slot].second;
		Common::LockGuard lock(m_mutex);
		auto vma = m_ranges.upper_bound(virtual_addr);
		if (vma == m_ranges.begin()) return 0;
		--vma;
		const auto& range   = vma->second;
		const auto  vma_end = End(range.start, range.size);
		if (virtual_addr < range.start || virtual_addr >= vma_end || !IsCommittedRangeType(range.type)) return 0;
		cache[slot]       = {range.start, vma_end};
		cache_stamp[slot] = {m_identity, m_epoch.load(std::memory_order_relaxed)};
		return vma_end;
	}

	uint64_t ClampRangeSize(uint64_t virtual_addr, uint64_t size) {
		if (virtual_addr == 0 || size == 0 || size > UINT64_MAX - virtual_addr) {
			return 0;
		}
		if (FullyCommitted(virtual_addr, size)) {
			return size;
		}
		struct CachedRange {
			uint64_t identity = 0, epoch = 0, begin = 0, end = 0;
		};
		thread_local std::array<CachedRange, 128> cache;
		auto& entry = cache[((virtual_addr >> 18) ^ (virtual_addr >> 30)) & 127];
		{
			const auto epoch = m_epoch.load(std::memory_order_acquire);
			// Only fully contained committed requests can bypass the lookup.
			// Clamped/invalid requests still use the original locked walk.
			if (!(epoch & 1) && entry.identity == m_identity && entry.epoch == epoch &&
			    virtual_addr >= entry.begin && virtual_addr < entry.end &&
			    size <= entry.end - virtual_addr)
				return size;
		}
		Common::LockGuard lock(m_mutex);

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

		const auto cache_begin  = vma->second.start;
		auto       cache_end    = vma_end;
		uint64_t   clamped_size = std::min(size, vma_end - virtual_addr);
		uint64_t   expected     = virtual_addr + clamped_size;
		++vma;

		while (vma != m_ranges.end() && vma->second.start == expected && IsCommittedRangeType(vma->second.type) &&
		       clamped_size < size) {
			cache_end        = End(vma->second.start, vma->second.size);
			const auto chunk = std::min(size - clamped_size, vma->second.size);
			clamped_size += chunk;
			expected += chunk;
			++vma;
		}

		entry = {m_identity, m_epoch.load(std::memory_order_relaxed), cache_begin, cache_end};
		return clamped_size;
	}

	struct Part {
		uint64_t address        = 0;
		uint64_t size           = 0;
		bool     private_memory = false; // stacks, code, runtime memory: no backing view
	};
	// The committed parts of [virtual_addr, virtual_addr + size), in order, adjacent ones of a kind merged.
	void CommittedParts(uint64_t virtual_addr, uint64_t size, std::vector<Part>* out) {
		out->clear();
		if (size == 0 || size > UINT64_MAX - virtual_addr) {
			return;
		}
		const auto        end = virtual_addr + size;
		Common::LockGuard lock(m_mutex);
		auto              it  = m_ranges.upper_bound(virtual_addr);
		if (it != m_ranges.begin()) {
			--it;
		}
		for (; it != m_ranges.end() && it->second.start < end; ++it) {
			const auto& range     = it->second;
			const auto  range_end = End(range.start, range.size);
			if (range_end <= virtual_addr || !IsCommittedRangeType(range.type)) {
				continue;
			}
			const auto begin          = std::max(range.start, virtual_addr);
			const auto finish         = std::min(range_end, end);
			const bool private_memory = IsPrivateCommittedRangeType(range.type);
			if (!out->empty() && out->back().address + out->back().size == begin &&
			    out->back().private_memory == private_memory) {
				out->back().size += finish - begin;
			} else {
				out->push_back({begin, finish - begin, private_memory});
			}
		}
	}

	uint64_t CountPageTableEntries(bool gpu) {
		Common::LockGuard lock(m_mutex);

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
	using Ranges   = std::map<uint64_t, Range>;
	using Iterator = Ranges::iterator;

	// Writers already hold m_mutex. Odd epochs make concurrent cache readers
	// take that lock; the final release invalidates every previous interval.
	struct Mutation {
		VirtualRanges& owner;
		explicit Mutation(VirtualRanges& ranges): owner(ranges) {
			owner.m_epoch.fetch_add(1, std::memory_order_acq_rel);
		}
		~Mutation() { owner.m_epoch.fetch_add(1, std::memory_order_release); }
	};
	inline static std::atomic<uint64_t> s_next_identity {1};
	const uint64_t        m_identity = s_next_identity.fetch_add(1, std::memory_order_relaxed);
	std::atomic<uint64_t> m_epoch {2};

	static uint64_t End(uint64_t start, uint64_t size) {
		return (UINT64_MAX - start < size ? UINT64_MAX : start + size);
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

	static void AddPiece(std::vector<Range>* ranges, const Range& source, uint64_t start,
	                     uint64_t end) {
		EXIT_IF(ranges == nullptr);

		if (end <= start) {
			return;
		}

		Range piece = source;
		piece.start = start;
		piece.size  = end - start;
		if (piece.type == VirtualRangeType::Direct) {
			piece.offset += start - source.start;
		}
		ranges->push_back(piece);
	}

	// `it` with the adjacent ranges it can merge with (its predecessor first, then its successors).
	void MergeAroundUnlocked(Iterator it) {
		if (it == m_ranges.end()) {
			return;
		}
		if (it != m_ranges.begin()) {
			const auto previous = std::prev(it);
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

	// The ranges overlapping [start, start + size): [first, last) (sorted, disjoint, never empty).
	// Only the range containing `start` can begin before it.
	std::pair<Iterator, Iterator> OverlapSpan(uint64_t start, uint64_t size) {
		const auto end   = End(start, size);
		auto       first = m_ranges.upper_bound(start);
		if (first != m_ranges.begin() && End(std::prev(first)->second.start, std::prev(first)->second.size) > start) {
			--first;
		}
		auto last = first;
		while (last != m_ranges.end() && last->second.start < end) {
			++last;
		}
		return {first, last};
	}

	// Replaces [first, last) with `pieces` (in order, inside the replaced span), then merges what the change can have
	// made mergeable: the pieces and their two neighbours. Every other adjacent pair was already unmergeable (each
	// mutation merges around what it changed), so this equals merging the whole list.
	void SpliceUnlocked(Iterator first, Iterator last, const std::vector<Range>& pieces) {
		for (auto it = first; it != last; ++it) {
			if (IsCommittedRangeType(it->second.type)) MarkCommittedUnlocked(it->second.start, it->second.size, false);
		}
		for (const auto& piece: pieces) {
			if (IsCommittedRangeType(piece.type)) MarkCommittedUnlocked(piece.start, piece.size, true);
		}
		auto hint = m_ranges.erase(first, last);
		if (pieces.empty()) {
			return; // (a gap now separates the neighbours)
		}
		Iterator inserted_first = m_ranges.end();
		for (const auto& piece: pieces) {
			const auto it = m_ranges.emplace_hint(hint, piece.start, piece);
			if (inserted_first == m_ranges.end()) inserted_first = it;
			hint = std::next(it);
		}
		// Merge within [the range before the first piece, the range after the last piece].
		const auto stop_key = pieces.back().start;
		auto       it       = inserted_first != m_ranges.begin() ? std::prev(inserted_first) : inserted_first;
		while (it != m_ranges.end() && it->first <= stop_key) {
			const auto next = std::next(it);
			if (next == m_ranges.end()) {
				break;
			}
			if (End(it->second.start, it->second.size) == next->second.start &&
			    SameMergeKey(it->second, next->second)) {
				it->second.size += next->second.size;
				m_ranges.erase(next);
			} else {
				it = next;
			}
		}
	}

	template <typename EditFunc>
	void EditUnlocked(uint64_t start, uint64_t size, EditFunc edit) {
		if (size == 0) {
			return;
		}

		const auto [first, last] = OverlapSpan(start, size);
		if (first == last) {
			return;
		}
		std::vector<Range> pieces;
		auto               edit_end = End(start, size);
		for (auto i = first; i != last; ++i) {
			const auto r     = i->second;
			auto       r_end = End(r.start, r.size);

			auto mid_start = std::max(start, r.start);
			auto mid_end   = std::min(edit_end, r_end);

			AddPiece(&pieces, r, r.start, mid_start);

			Range mid = r;
			mid.start = mid_start;
			mid.size  = mid_end - mid_start;
			if (mid.type == VirtualRangeType::Direct) {
				mid.offset += mid_start - r.start;
			}
			edit(&mid);
			pieces.push_back(mid);

			AddPiece(&pieces, r, mid_end, r_end);
		}
		SpliceUnlocked(first, last, pieces);
	}

	bool RemoveUnlocked(uint64_t start, uint64_t size) {
		if (size == 0) {
			return false;
		}

		const auto [first, last] = OverlapSpan(start, size);
		if (first == last) {
			return false;
		}
		// Only the first overlapping range can keep a head and only the last one a tail.
		std::vector<Range> pieces;
		const auto         rem_end = End(start, size);
		const auto         head    = first->second;
		const auto         tail    = std::prev(last)->second;
		AddPiece(&pieces, head, head.start, std::max(start, head.start));
		AddPiece(&pieces, tail, std::min(rem_end, End(tail.start, tail.size)), End(tail.start, tail.size));
		SpliceUnlocked(first, last, pieces);
		return true;
	}

	// The range of `type` that contains `address`, or null.
	const Range* FindContainingUnlocked(uint64_t address, VirtualRangeType type) {
		const auto [first, last] = OverlapSpan(address, 1);
		if (first == last || first->second.type != type || first->second.start > address) {
			return nullptr;
		}
		return &first->second;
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

	// Committed pages (a bit per 4 KiB page, set for pages a committed range covers whole, by 1 GiB chunk), read without
	// the lock: a request on set pages only is fully committed. Written under m_mutex: cleared for each committed range
	// that goes before set for each one that comes, so a reader racing a change sees the pages before or after it (or
	// clear: the locked path answers). Guest addresses past the chunks take the locked path.
	static constexpr uint64_t CommittedPageBits = 12, CommittedChunkBits = 30, CommittedChunks = 1024;
	static constexpr uint64_t CommittedChunkWords = uint64_t {1} << (CommittedChunkBits - CommittedPageBits - 6);
	std::array<std::atomic<std::atomic<uint64_t>*>, CommittedChunks> m_committed {};
	// Raised after the bits change: the whole bitmap's generation and each chunk's (CommittedGranules).
	std::atomic<uint64_t>                                m_commit_generation {1};
	std::array<std::atomic<uint64_t>, CommittedChunks> m_chunk_generations {};
	// CommittedGranules' copy: each chunk's granule bits as of its generation then, the bitmap generation they were
	// read at, and the version of the granules (raised when a chunk's bits change).
	struct ChunkGranules {
		uint64_t                                         generation = 0;
		std::array<uint64_t, CommittedChunkWords / 512> mask {};
	};
	std::mutex                                   m_granule_mutex;
	std::array<ChunkGranules, CommittedChunks> m_granule_chunks {};
	std::atomic<uint64_t>                        m_granules_read_at {0}, m_granule_version {1};

public:
	// Memory::CommittedGranules (`*version`: the granules' version the caller has). Bits read without m_mutex: a change
	// racing this call raises the generation after its bits, so the next call reads them again.
	bool CommittedGranules(uint64_t* version, std::vector<uint32_t>* out) {
		static_assert(CommittedGranuleBits - CommittedPageBits == 9, "a granule is 8 bitmap words");
		if (m_commit_generation.load(std::memory_order_acquire) == m_granules_read_at.load(std::memory_order_acquire) &&
		    m_granule_version.load(std::memory_order_acquire) == *version)
			return false;
		std::lock_guard lock(m_granule_mutex);
		const auto now = m_commit_generation.load(std::memory_order_acquire);
		if (now != m_granules_read_at.load(std::memory_order_relaxed)) {
			bool changed = false;
			for (size_t index = 0; index < CommittedChunks; ++index) {
				auto&      cached           = m_granule_chunks[index];
				const auto chunk_generation = m_chunk_generations[index].load(std::memory_order_acquire);
				if (chunk_generation == cached.generation) continue;
				cached.generation = chunk_generation;
				decltype(cached.mask) mask {};
				if (const auto* words = m_committed[index].load(std::memory_order_acquire); words != nullptr) {
					for (uint64_t word = 0; word < CommittedChunkWords; ++word)
						if (words[word].load(std::memory_order_relaxed) != 0) mask[word / 512] |= uint64_t {1} << (word / 8 % 64);
				}
				if (mask != cached.mask) {
					cached.mask = mask;
					changed     = true;
				}
			}
			if (changed) m_granule_version.fetch_add(1, std::memory_order_release);
			m_granules_read_at.store(now, std::memory_order_release);
		}
		if (m_granule_version.load(std::memory_order_relaxed) == *version) return false;
		*version = m_granule_version.load(std::memory_order_relaxed);
		out->clear();
		for (size_t index = 0; index < CommittedChunks; ++index) {
			for (size_t part = 0; part < m_granule_chunks[index].mask.size(); ++part) {
				for (auto bits = m_granule_chunks[index].mask[part]; bits != 0; bits &= bits - 1) {
					out->push_back(static_cast<uint32_t>((index << (CommittedChunkBits - CommittedGranuleBits)) + part * 64 +
					                                     static_cast<uint64_t>(std::countr_zero(bits))));
				}
			}
		}
		return true;
	}

private:
	void MarkCommittedUnlocked(uint64_t start, uint64_t size, bool on) {
		struct Raise {
			VirtualRanges& owner;
			~Raise() { owner.m_commit_generation.fetch_add(1, std::memory_order_release); }
		} raise {*this};
		const auto end = End(start, size);
		// Set: the pages the range covers whole; cleared: every page it touches.
		auto first = on ? (start + (uint64_t {1} << CommittedPageBits) - 1) >> CommittedPageBits : start >> CommittedPageBits;
		auto last  = on ? end >> CommittedPageBits : (end + (uint64_t {1} << CommittedPageBits) - 1) >> CommittedPageBits;
		last       = std::min<uint64_t>(last, CommittedChunks << (CommittedChunkBits - CommittedPageBits));
		for (auto page = first; page < last;) {
			const auto chunk_index = page >> (CommittedChunkBits - CommittedPageBits);
			auto*      chunk       = m_committed[chunk_index].load(std::memory_order_acquire);
			const auto chunk_end   = (chunk_index + 1) << (CommittedChunkBits - CommittedPageBits);
			const auto stop        = std::min(last, chunk_end);
			if (chunk == nullptr) {
				if (!on) {
					page = stop;
					continue;
				}
				chunk = new std::atomic<uint64_t>[CommittedChunkWords] {};
				m_committed[chunk_index].store(chunk, std::memory_order_release);
			}
			for (; page < stop;) {
				const auto local = page - (chunk_index << (CommittedChunkBits - CommittedPageBits));
				const auto bit   = local & 63u;
				const auto count = std::min<uint64_t>(64 - bit, stop - page);
				const auto mask  = (count == 64 ? ~uint64_t {0} : ((uint64_t {1} << count) - 1)) << bit;
				if (on)
					chunk[local >> 6].fetch_or(mask, std::memory_order_release);
				else
					chunk[local >> 6].fetch_and(~mask, std::memory_order_release);
				page += count;
			}
			m_chunk_generations[chunk_index].fetch_add(1, std::memory_order_release);
		}
	}

	[[nodiscard]] bool FullyCommitted(uint64_t start, uint64_t size) const {
		const auto first = start >> CommittedPageBits;
		const auto last  = (start + size - 1) >> CommittedPageBits; // (inclusive; size != 0, no overflow: checked)
		if (last >= (CommittedChunks << (CommittedChunkBits - CommittedPageBits))) return false;
		for (auto page = first; page <= last;) {
			const auto chunk_index = page >> (CommittedChunkBits - CommittedPageBits);
			const auto* chunk      = m_committed[chunk_index].load(std::memory_order_acquire);
			if (chunk == nullptr) return false;
			const auto stop = std::min(last + 1, (chunk_index + 1) << (CommittedChunkBits - CommittedPageBits));
			for (; page < stop;) {
				const auto local = page - (chunk_index << (CommittedChunkBits - CommittedPageBits));
				const auto bit   = local & 63u;
				const auto count = std::min<uint64_t>(64 - bit, stop - page);
				const auto mask  = (count == 64 ? ~uint64_t {0} : ((uint64_t {1} << count) - 1)) << bit;
				if ((chunk[local >> 6].load(std::memory_order_acquire) & mask) != mask) return false;
				page += count;
			}
		}
		return true;
	}

	Ranges        m_ranges;
	Common::Mutex m_mutex;
};

#if defined(KYTY_VIRTUAL_MEMORY_ALLOCATION_TESTS)
static uint32_t g_test_physical_memory_unmaps_before_failure = UINT32_MAX;
static bool     g_test_fail_next_fixed_reserve_range_add     = false;
#endif

class PhysicalMemory {
public:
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
		bool                pool_expansion;
		char                name[KERNEL_MAXIMUM_NAME_LENGTH];
	};

	PhysicalMemory() {
		EXIT_NOT_IMPLEMENTED(!Common::Thread::IsMainThread());
		m_free.emplace(0, Size());
	}
	virtual ~PhysicalMemory() = default;

	KYTY_CLASS_NO_COPY(PhysicalMemory);

	static constexpr uint64_t TotalSize() { return static_cast<uint64_t>(13824) * 1024 * 1024; }
	static uint64_t           Size() {
		EXIT_IF(g_flexible_memory_size >= TotalSize());
		return TotalSize() - g_flexible_memory_size;
	}

	bool Alloc(uint64_t search_start, uint64_t search_end, size_t len, size_t alignment,
	           uint64_t* phys_addr_out, int memory_type, bool pool_expansion = false);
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
	[[nodiscard]] const std::map<uint64_t, AllocatedBlock>& GetMappings() const { return m_mappings; }

private:
	void ConsumeFreeRange(std::map<uint64_t, uint64_t>::iterator range, uint64_t start,
	                      uint64_t size);
	void AddFreeRange(uint64_t start, uint64_t size);

	std::map<uint64_t, AllocatedBlock> m_physical;
	std::map<uint64_t, uint64_t>       m_free;
	// The mappings overlapping [vaddr, vaddr + len), in order (m_mutex held).
	template <typename Func>
	void ForEachMappingOverlapping(uint64_t vaddr, uint64_t len, Func&& func) {
		auto it = m_mappings.upper_bound(vaddr);
		if (it != m_mappings.begin() && std::prev(it)->second.map_vaddr + std::prev(it)->second.map_size > vaddr) {
			--it;
		}
		for (; it != m_mappings.end() && it->second.map_vaddr < vaddr + len; ++it) {
			if (VirtualRangesOverlap(vaddr, len, it->second.map_vaddr, it->second.map_size)) func(it->second);
		}
	}
	// The mappings by their virtual address (disjoint): a vector scanned at every map, unmap and protection change
	// held tens of thousands of streamed-texture mappings (~130 bytes each).
	std::map<uint64_t, AllocatedBlock> m_mappings;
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

	FlexibleMemory(): m_backing_high_water(PhysicalMemory::Size()) {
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
	// The end of the highest backing any mapping was given (Map: what is above it is still the section's zero pages).
	uint64_t                     m_backing_high_water = 0;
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
// The lock above, taken by the guest's memory calls; the threads waiting for it counted (release_gate).
static std::atomic<int32_t> g_memory_operation_waiters {0};
struct MemoryOperationLock {
	MemoryOperationLock() {
		if (g_memory_operation_mutex.try_lock()) return;
		g_memory_operation_waiters.fetch_add(1, std::memory_order_acq_rel);
		g_memory_operation_mutex.lock();
		g_memory_operation_waiters.fetch_sub(1, std::memory_order_acq_rel);
	}
	~MemoryOperationLock() { g_memory_operation_mutex.unlock(); }
	MemoryOperationLock(const MemoryOperationLock&)            = delete;
	MemoryOperationLock& operator=(const MemoryOperationLock&) = delete;
};

#if KYTY_PLATFORM == KYTY_PLATFORM_WINDOWS
// park_whole_views: one parked view released under the guest memory operations' lock (a guest map waiting for a busy
// range holds it: the release must not mark its view busy first), one view per acquisition (a guest call waits for at
// most one release).
static void ReleaseParkedView(uint64_t vaddr, uint64_t size) {
	std::lock_guard<std::recursive_mutex> lock(g_memory_operation_mutex);
	if (g_guest_address_space != nullptr) g_guest_address_space->ReleaseParkedView(vaddr, size);
}
// release_gate: the release above only when no guest thread waits on the lock and it is free (never queued behind a guest
// call); false: not started. The lock is held for the whole release, as above.
static bool TryReleaseParkedView(uint64_t vaddr, uint64_t size) {
	if (g_memory_operation_waiters.load(std::memory_order_acquire) != 0 || !g_memory_operation_mutex.try_lock()) return false;
	ReleaseParkedView(vaddr, size); // (recursive: its own lock takes the lock a second time)
	g_memory_operation_mutex.unlock();
	return true;
}
#endif

// The base address the PS5 kernel hands out for hint-less user mappings. Guest code can
// assume mappings it did not place explicitly are at or above this (Sony's libc rejects a
// heap below it), so hint-less searches must not fall back to the low system-managed range.
static constexpr uint64_t GUEST_DEFAULT_MAP_BASE = 0x200000000ull;

// The guest's own placements: the ranges it asked the kernel for as one unit (a hint-less mapping or reservation where
// FindGuestFreeRange put it; a fixed one outside every placement), whatever the virtual ranges merge or split since
// (adjacent flexible mappings or reservations of one kind merge there, a reservation mapped piece by piece is split).
// Which allocations end up adjacent is first-fit in lock-arrival order and differs from boot to boot; a placement does
// not (leap_guest_edge, BufferCache::ResolveOverlaps; the live `buffers` report). A new placement replaces the parts of
// older ones it overlaps (memory unmapped and placed again); an unmap that covers a placement whole removes it; a fixed
// mapping inside one placement is a part of it (a pool or reservation the game maps piece by piece). Its own lock, a
// leaf: taken under the memory operations' lock by the guest's calls, and by the GPU thread's lookups.
// Kept only with KYTY_LEAP_GUEST_EDGE set non-zero at start-up (read once, before any guest memory call): otherwise,
// the default, nothing here runs on any guest call (no lock, no insert or erase) and GuestPlacement knows no placement.
static const bool g_guest_placements_kept = [] {
	const char* value = std::getenv("KYTY_LEAP_GUEST_EDGE");
	return value != nullptr && *value != '\0' && std::strtoll(value, nullptr, 10) != 0;
}();
class GuestPlacements {
public:
	void Place(uint64_t start, uint64_t size) {
		if (!g_guest_placements_kept || size == 0 || UINT64_MAX - start < size) return;
		const auto      end = start + size;
		std::lock_guard lock(m_mutex);
		auto            it = m_by_start.upper_bound(start);
		if (it != m_by_start.begin()) --it;
		while (it != m_by_start.end() && it->first < end) {
			const auto [from, to] = *it;
			if (to <= start) {
				++it;
				continue;
			}
			it = m_by_start.erase(it);
			if (from < start) m_by_start.emplace(from, start);
			if (to > end) m_by_start.emplace(end, to);
		}
		m_by_start.emplace(start, end);
	}
	void PlaceFixed(uint64_t start, uint64_t size) {
		if (!g_guest_placements_kept || size == 0 || UINT64_MAX - start < size) return;
		{
			std::lock_guard lock(m_mutex);
			if (const auto it = m_by_start.upper_bound(start); it != m_by_start.begin() && std::prev(it)->second >= start + size)
				return;
		}
		Place(start, size);
	}
	void RemoveWithin(uint64_t start, uint64_t size) {
		if (!g_guest_placements_kept || size == 0 || UINT64_MAX - start < size) return;
		const auto      end = start + size;
		std::lock_guard lock(m_mutex);
		for (auto it = m_by_start.lower_bound(start); it != m_by_start.end() && it->first < end;)
			it = it->second <= end ? m_by_start.erase(it) : std::next(it);
	}
	bool Find(uint64_t address, uint64_t* base, uint64_t* size) {
		if (!g_guest_placements_kept) return false;
		std::lock_guard lock(m_mutex);
		auto            it = m_by_start.upper_bound(address);
		if (it == m_by_start.begin()) return false;
		--it;
		if (address >= it->second) return false;
		*base = it->first;
		*size = it->second - it->first;
		return true;
	}

private:
	std::mutex                   m_mutex;
	std::map<uint64_t, uint64_t> m_by_start; // start -> end, disjoint
};
// (Never freed: the GPU thread may look one up while statics are destroyed at exit.)
static GuestPlacements& g_guest_placements = *new GuestPlacements;

bool GuestPlacement(uint64_t vaddr, uint64_t* base, uint64_t* size) {
	return base != nullptr && size != nullptr && g_guest_placements.Find(vaddr, base, size);
}

bool GuestPlacementsKept() {
	return g_guest_placements_kept;
}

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

bool WriteGuestRanges(const char* path) {
	if (g_virtual_ranges == nullptr || path == nullptr) return false;
	FILE* file = std::fopen(path, "w");
	if (file == nullptr) return false;
	g_virtual_ranges->Dump(file);
	std::fclose(file);
	return true;
}

uint64_t SliceGuestRanges(uint64_t from, size_t max, std::vector<GuestRangeInfo>* out) {
	if (g_virtual_ranges == nullptr || out == nullptr || max == 0) return 0;
	return g_virtual_ranges->Slice(from, max, out);
}

bool BackingView(uint64_t* base, uint64_t* size) {
	if (g_guest_address_space == nullptr || base == nullptr || size == nullptr) return false;
	*base = g_guest_address_space->GetBackingBase();
	*size = g_guest_address_space->GetBackingSize();
	return *base != 0 && *size != 0;
}

bool GuestRangeAccess(uint64_t vaddr, uint64_t size, bool* gpu, bool* cpu_write) {
	std::vector<VirtualRanges::Range> ranges;
	if (g_virtual_ranges == nullptr || gpu == nullptr || cpu_write == nullptr || !g_virtual_ranges->QuerySpan(vaddr, size, &ranges))
		return false;
	*gpu       = false;
	*cpu_write = false;
	for (const auto& range: ranges) {
		*gpu       = *gpu || (range.protection & (PROT_GPU_READ | PROT_GPU_WRITE)) != 0;
		*cpu_write = *cpu_write || (range.protection & PROT_CPU_WRITE) != 0;
	}
	return true;
}

bool TryWriteBacking(uint64_t vaddr, const void* data, uint64_t size) {
	// (Ranges the texture or file offload took there given back first, dropped ones it writes part
	// of read back: their backing view has no access, and a write-back in a fault handler - a guest
	// readback's - cannot fault.)
	TextureOffload::OnHostAccess(vaddr, size, false, true);
	TexturaFinal::Terminar(vaddr, size, TexturaFinal::Causa::Host); // (textura-final)
	return g_guest_address_space != nullptr &&
	       g_guest_address_space->TryWriteBacking(vaddr, data, size);
}

bool TryWriteBackingNoWait(uint64_t vaddr, uint64_t size, const uint8_t* data, const BackingPart* parts, size_t count,
                           bool dry) {
	// (With an offload on, never: its ranges' backing views may have no access, and giving them back can wait.)
	if (TextureOffload::AnyEnabled()) return false;
	return g_guest_address_space != nullptr && g_guest_address_space->TryWriteBackingNoWait(vaddr, size, data, parts, count, dry);
}

bool TryWriteCpuBacking(uint64_t vaddr, const void* data, uint64_t size) {
	TextureOffload::OnHostAccess(vaddr, size, false, true); // (TryWriteBacking)
	TexturaFinal::Terminar(vaddr, size, TexturaFinal::Causa::Host); // (textura-final)
	return g_guest_address_space != nullptr &&
	       g_guest_address_space->TryWriteCpuBacking(vaddr, data, size);
}

[[gnu::noinline]] bool TryReadBacking(uint64_t vaddr, void* data, uint64_t size) {
	// Diagnostic (live timecensus, source BackingRead): which code reads the backing, how much.
	if (size >= 0x10000) KYTY_TIME_CENSUS(BackingRead, size);
	TexturaFinal::Lectura(vaddr, size, "TryReadBacking"); // (textura-final: diagnostico)
	return g_guest_address_space != nullptr &&
	       g_guest_address_space->TryReadBacking(vaddr, data, size);
}

const uint8_t* TryGetBackingPointer(uint64_t vaddr, uint64_t size) {
	return g_guest_address_space != nullptr ? g_guest_address_space->BackingPointer(vaddr, size) : nullptr;
}

uint64_t BackingMappingEnd(uint64_t vaddr) {
	return g_guest_address_space != nullptr ? g_guest_address_space->BackingMappingEnd(vaddr) : 0;
}

uint8_t* SpareBackingPointer(uint64_t address) {
	return g_guest_address_space != nullptr ? g_guest_address_space->SpareBackingPointer(address)
	                                        : nullptr;
}

bool DiscardBacking(uint64_t address, uint64_t size) {
	return g_guest_address_space != nullptr && g_guest_address_space->DiscardBacking(address, size);
}

void TrimGuestRange(uint64_t vaddr, uint64_t size) {
#if KYTY_PLATFORM == KYTY_PLATFORM_WINDOWS
	if (size != 0) ParkedRangeTrimmer::Trim(vaddr, size);
#else
	(void)vaddr, (void)size;
#endif
}

bool TryGetBackingPieces(uint64_t vaddr, uint64_t size, std::vector<std::pair<const uint8_t*, uint64_t>>& pieces) {
	return g_guest_address_space != nullptr && g_guest_address_space->BackingPieces(vaddr, size, pieces);
}

bool TryReadBackingToHost(uint64_t vaddr, void* data, uint64_t size) {
	TexturaFinal::Lectura(vaddr, size, "TryReadBackingToHost"); // (textura-final: diagnostico)
	return g_guest_address_space != nullptr &&
	       g_guest_address_space->TryReadBackingToHost(vaddr, data, size);
}

#if !defined(_WIN32)
bool TryReadBackingCached(uint64_t vaddr, void* data, uint64_t size) {
	return g_guest_address_space != nullptr && g_guest_address_space->TryReadBackingCached(vaddr, data, size);
}
#endif

// A speculative translation's CPU read of guest memory no GPU work wrote: not memory its own work or its guest
// memory writes write (both wait for its commit), and noted (speculation-state.h: a hole that writes it stops the
// commit before the reading segment).
static bool SpeculationReadsClean(uint64_t vaddr, uint64_t size) {
	auto* spec = Graphics::Spec::Current();
	if (spec == nullptr) return true;
	if (spec->WrittenIntersects(vaddr, size) || spec->JournalIntersects(vaddr, size)) return false;
	spec->NoteCleanRead(vaddr, size);
	return true;
}

bool TryReadGpuCleanBackingToHost(uint64_t vaddr, void* data, uint64_t size) {
	if (g_gpu_resources != nullptr && IsGpuAddressRange(vaddr, size)) {
		// (A weave thread's read is proven too: both caches' tests take the lock another thread's question needs.)
		if (!(Graphics::GuestGpu::IsTranslatingThread() || Weave::OffGpuThread()) ||
		    GetGpuResources().GetBufferCache().HasGpuDirtyBytes(vaddr, size) ||
		    GetGpuResources().GetTextureCache().IsRegionGpuModified(vaddr, size)) {
			return false;
		}
		// A speculation's clean read over a target its own draws left to their commits' acquisition: in order an earlier
		// draw's FindRenderTarget / FindDepthTarget marks the image GPU-modified and IsRegionGpuModified refuses the read
		// (the lookup goes on unspecialized, the span unread); a worker's draw leaves that mark to its commit, so the test
		// above passes it. Refused, as in order. (Mode 0: the plain global, no thread-local.)
		if (::kyty_local_speculate_mode.load(std::memory_order_relaxed) != 0 &&
		    Graphics::TextureCache::SpecTargetOver(vaddr, size))
			return false;
		if (!SpeculationReadsClean(vaddr, size)) return false;
	}
	return TryReadBackingToHost(vaddr, data, size);
}

bool IsUniqueGuestBackingRange(uint64_t vaddr, uint64_t size) {
	return g_guest_address_space != nullptr && g_guest_address_space->IsUniqueBackingRange(vaddr, size);
}

bool IsUniqueGuestBackingRangeAcrossMappings(uint64_t vaddr, uint64_t size) {
	if (g_guest_address_space == nullptr) return false;
	// KYTY_COPIA_UNICA (render-22, 1 por defecto; 0 como antes): primero la pregunta de un solo mapeo, que recuerda por hilo
	// si el mapeo entero es unico (IsUniqueRange) y no recorre el arbol de cobertura en cada copia lineal (~700 por
	// fotograma, tres preguntas cada una; perfil 20261222-001148-755: 0,07 ms por fotograma, mas de la mitad en ese arbol). Un si
	// suyo es un si de esta: un rango dentro de un solo mapeo es el primer y unico trozo de su recorrido, con la misma prueba.
	// Un no (varios mapeos, o un byte con dos) lo decide el recorrido de siempre.
	static const bool corta = [] {
		const char* value = std::getenv("KYTY_COPIA_UNICA");
		return value == nullptr || value[0] != '0';
	}();
	if (corta && g_guest_address_space->IsUniqueBackingRange(vaddr, size)) return true;
	return g_guest_address_space->IsUniqueBackingRangeAcrossMappings(vaddr, size);
}

void PostLevelUploadAhead(uint64_t vaddr, uint64_t size) {
	if (g_gpu_resources != nullptr) g_gpu_resources->PostLevelUploadAhead(vaddr, size);
}

// `data` is host memory (every caller reads into a local or a scratch vector): the lock-free
// host read applies; the guest-destination variant took both backing locks for each word.
bool TryReadGpuCleanBackingOnWatchedPage(uint64_t vaddr, void* data, uint64_t size) {
	return g_gpu_resources != nullptr && Graphics::GuestGpu::IsTranslatingThread() &&
	       IsGpuAddressRange(vaddr, size) && g_gpu_resources->HasReadWatchers(vaddr, size) &&
	       TryReadGpuCleanBackingToHost(vaddr, data, size);
}

bool ReadFaults(uint64_t vaddr, uint64_t size) {
	return g_gpu_resources != nullptr && IsGpuAddressRange(vaddr, size) && g_gpu_resources->HasReadWatchers(vaddr, size);
}

// batch_busy_once: a batch thread waiting for the GPU thread closes its busy section meanwhile (graphicsRun.cpp).
bool BatchBusySuspend() { return g_guest_address_space != nullptr && g_guest_address_space->BatchSectionSuspend(); }
void BatchBusyResume() {
	if (g_guest_address_space != nullptr) g_guest_address_space->BatchSectionResume();
}

// A translating thread's read of guest memory no read watcher guards (its callers looked), none on
// a fault. Linux (KYTY_SPEC_BACKING_READS, live spec_backing_reads 1): through the backing view
// first, as the scout reads; a GuardedCopy there is a pread of /proc/self/mem, a system call per
// read under the mmap lock (half the speculation threads' time in mode 4, 11-14). 0: GuardedCopy
// only, as before.
static bool CopyUnwatched(uint64_t vaddr, void* data, uint64_t size) {
#if !defined(_WIN32)
	static auto& backing = LiveSwitch::Find("spec_backing_reads", 1);
	if (backing.load(std::memory_order_relaxed) != 0 && TryReadBackingToHost(vaddr, data, size))
		return true;
#endif
	return Common::GuardedCopy(data, reinterpret_cast<const void*>(vaddr), size) == 0;
}

bool TryReadGuestNoFault(uint64_t vaddr, void* data, uint64_t size) {
	if (data == nullptr || size == 0 || !Graphics::GuestGpu::IsTranslatingThread() || Graphics::GuestGpu::IsGpuThread())
		return false;
	// (As TryReadGpuShaderSpan's raw form: a page no read watcher guards holds what the GPU thread reads there; a guarded
	// copy, a fault refused. A read-watched one only through its clean backing.)
	if (g_gpu_resources == nullptr || !IsGpuAddressRange(vaddr, size) ||
	    (!g_gpu_resources->HasReadWatchers(vaddr, size) && SpeculationReadsClean(vaddr, size)))
		// (No image test on a page no read watcher guards: images put no read watcher on their pages and a read fault
		// reads back buffers only (GpuResourceManager's fault: BufferCache::ReadMemory), so the in-order read there is a
		// plain load whatever image the open segment renders into or stores to: the same bytes as this copy.)
		return CopyUnwatched(vaddr, data, size);
	if (TryReadGpuCleanBackingToHost(vaddr, data, size)) return true;
	// spec_nofault_journal: refused only for the speculations' pending processor writes over it (none of their GPU work's,
	// no GPU-dirty bytes): the words as ReadJournaled gives them, over the clean backing. No image over the words either,
	// GPU-modified or not: an earlier draw or dispatch of the open segment may render into or store to one there, noted
	// only at its commit, where the in-order read faults and downloads the image. (The journal does not record whether
	// that image write came before or after the processor write: any image refuses. Tested last: only on words the
	// journal would otherwise serve.)
	if (auto* spec = Graphics::Spec::Current(); spec != nullptr && Graphics::Spec::NoFaultJournalOn() && vaddr % 4 == 0 &&
	                                            size % 4 == 0 && size <= 64 &&
	                                            !GetGpuResources().GetBufferCache().HasGpuDirtyBytes(vaddr, size) &&
	                                            spec->JournalIntersects(vaddr, size) && !spec->WrittenIntersects(vaddr, size) &&
	                                            !GetGpuResources().GetTextureCache().IsRegionImageBacked(vaddr, size)) {
		Graphics::Spec::t_backing_copy = [](void* out, uint64_t address, uint64_t bytes) {
			return TryReadBackingToHost(address, out, bytes);
		};
		const bool served = spec->ReadJournaled(vaddr, static_cast<uint32_t>(size / 4), static_cast<uint32_t*>(data));
		Graphics::Spec::t_backing_copy = nullptr;
		return served;
	}
	return false;
}

// (No image over the word, GPU-modified or not: an earlier draw or dispatch of the open segment may render into or store to
// one there, and an image's write is noted only at its commit (the written set holds buffer writes), so both reads would
// take the stale word where the in-order read faults and downloads the image. Raw FLAT / GLOBAL stores never run: the
// SPIR-V emitter fails a program with one.)
bool SrtVerifyEligible(uint64_t vaddr, uint64_t size) {
	return g_gpu_resources != nullptr && IsGpuAddressRange(vaddr, size) &&
	       GetGpuResources().GetBufferCache().HasGpuDirtyBytes(vaddr, size) &&
	       !GetGpuResources().GetTextureCache().IsRegionImageBacked(vaddr, size);
}

bool TryReadGpuShaderSpan(uint64_t vaddr, void* data, uint64_t size, bool clean) {
	if (!data || size < 8 || size > (clean ? 4096u : 64u) || size % 4 != 0 || !g_gpu_resources ||
	    !Graphics::GuestGpu::IsTranslatingThread() || !IsGpuAddressRange(vaddr, size))
		return false;
	if (!clean && !g_gpu_resources->HasReadWatchers(vaddr, size) && SpeculationReadsClean(vaddr, size)) {
		// A speculation's thread: the GPU thread may read-protect the page after the look above (work it commits
		// writes it), and a fault there waits for the GPU thread, which may wait for this thread (a mode 4 hang at the
		// stone arch, 11-01): a guarded read, none on a fault (the caller's word reads refuse the speculation).
		if (!Graphics::GuestGpu::IsGpuThread()) return CopyUnwatched(vaddr, data, size);
		// 8..64 bytes of whole words: fixed-size moves inline, a variable-size memcpy is a CRT call
		// (thousands of SRT span reads per frame).
		auto*       out = static_cast<uint8_t*>(data);
		const auto* in  = reinterpret_cast<const uint8_t*>(vaddr);
		uint64_t    at  = 0;
		for (; at + 8 <= size; at += 8) std::memcpy(out + at, in + at, 8);
		if (at < size) std::memcpy(out + at, in + at, 4);
		return true;
	}
	return TryReadGpuCleanBackingToHost(vaddr, data, size);
}

thread_local uint64_t g_srt_shader_hash = 0;

// A speculative translation (speculation-state.h) reads guest memory as it is: words the GPU wrote need the GPU first
// (the translation that follows waits for it). Out of line, so SyncGpuCleanBacking keeps main's body.
[[gnu::noinline]] static bool SyncGpuCleanBackingSpec(uint64_t vaddr, uint64_t size) {
	if (GetGpuResources().GetTextureCache().IsRegionGpuModified(vaddr, size) ||
	    GetGpuResources().GetBufferCache().HasGpuDirtyBytes(vaddr, size) ||
	    (!Graphics::GuestGpu::IsGpuThread() && ReadFaults(vaddr, size)) || !SpeculationReadsClean(vaddr, size))
		Graphics::Spec::Refuse("GPU-written guest memory");
	return true;
}

bool SyncGpuCleanBacking(uint64_t vaddr, uint64_t size) {
	if (g_gpu_resources == nullptr || !IsGpuAddressRange(vaddr, size)) {
		return true;
	}
	// (A plain global first, not the thread-local state on every call: KYTY_SPECULATE unset, main's path. The mode is set
	// before a speculation starts and cleared only when its results are discarded.)
	if (::kyty_local_speculate_mode.load(std::memory_order_relaxed) != 0 && Graphics::Spec::Current() != nullptr)
		[[unlikely]] return SyncGpuCleanBackingSpec(vaddr, size);
	if (!Graphics::GuestGpu::IsGpuThread() ||
	    GetGpuResources().GetTextureCache().IsRegionGpuModified(vaddr, size)) {
		return false;
	}
	// No page of it read-watched: no GPU-written bytes of a buffer over it (their pages are, from the write on: a CPU
	// read faults), as NativeXprReader's direct reads take it. (The command processor asks for every indirect register
	// table, ~11K a frame at 1-1, in memory the CPU writes: each a search of the GPU-written ranges.)
	if (!GetGpuResources().HasReadWatchers(vaddr, size)) return true;
	if (GetGpuResources().GetBufferCache().HasGpuDirtyBytes(vaddr, size)) {
		// KYTY_SYNC_LOG: which shader's resource evaluation drains the GPU for its words.
		static const bool log = std::getenv("KYTY_SYNC_LOG") != nullptr;
		static std::atomic<uint32_t> logged {0};
		if (log && logged.fetch_add(1, std::memory_order_relaxed) < 400) {
			std::printf("SRT sync download: shader=0x%016llx addr=0x%llx size=0x%llx\n",
			            static_cast<unsigned long long>(g_srt_shader_hash), static_cast<unsigned long long>(vaddr),
			            static_cast<unsigned long long>(size));
		}
		GetGpuResources().GetBufferCache().ReadMemory(vaddr, size);
	}
	return true;
}

uint64_t MappingEnd(uint64_t vaddr) {
	return g_virtual_ranges != nullptr ? g_virtual_ranges->MappingEnd(vaddr) : 0;
}

uint64_t ClampRangeSize(uint64_t vaddr, uint64_t size) {
	EXIT_IF(g_virtual_ranges == nullptr);

	const auto clamped_size = g_virtual_ranges->ClampRangeSize(vaddr, size);
	if (clamped_size == 0) {
		// A descriptor over memory the guest has released (a dispatch in a newly streamed area
		// stopped the emulator here): the caller binds nothing, as for a null descriptor.
		static std::atomic<uint32_t> logged {0};
		if (logged.fetch_add(1, std::memory_order_relaxed) < 32) {
			std::printf("Memory: buffer range at an unmapped address ignored, addr=0x%016" PRIx64 " size=0x%016" PRIx64
			            "\n",
			            vaddr, size);
		}
		return 0;
	}
	if (clamped_size != size) {
		LOGF("Memory: clamped buffer range addr=0x%016" PRIx64 " size=0x%016" PRIx64
		     " to 0x%016" PRIx64 "\n",
		     vaddr, size, clamped_size);
	}
	return clamped_size;
}

bool IsFullyMapped(uint64_t vaddr, uint64_t size) {
	return g_virtual_ranges == nullptr || g_virtual_ranges->ClampRangeSize(vaddr, size) == size;
}

bool CommittedGranules(uint64_t* version, std::vector<uint32_t>* out) {
	return g_virtual_ranges != nullptr && g_virtual_ranges->CommittedGranules(version, out);
}

void MappedParts(uint64_t vaddr, uint64_t size, std::vector<std::pair<uint64_t, uint64_t>>* parts) {
	parts->clear();
	if (g_virtual_ranges == nullptr) {
		parts->emplace_back(vaddr, size);
		return;
	}
	std::vector<VirtualRanges::Part> committed;
	g_virtual_ranges->CommittedParts(vaddr, size, &committed);
	for (const auto& part: committed) {
		if (!parts->empty() && parts->back().first + parts->back().second == part.address) {
			parts->back().second += part.size;
		} else {
			parts->emplace_back(part.address, part.size);
		}
	}
}

// Private memory has no backing view: written at its own address, each page made writable for the
// copy (and executable: it may be code another thread runs) and given its protection back.
static bool WritePrivate(uint64_t vaddr, const uint8_t* data, uint64_t size) {
	constexpr uint64_t PageSize = 0x1000;
	for (uint64_t at = vaddr, end = vaddr + size; at < end;) {
		const auto          next = std::min((at & ~(PageSize - 1)) + PageSize, end);
		VirtualMemory::Mode mode = VirtualMemory::Mode::NoAccess;
		if (!VirtualMemory::Protect(at, next - at, VirtualMemory::Mode::ExecuteReadWrite, &mode)) {
			return false;
		}
		std::memcpy(reinterpret_cast<void*>(at), data + (at - vaddr), next - at);
		if (mode != VirtualMemory::Mode::ExecuteReadWrite) VirtualMemory::Protect(at, next - at, mode);
		at = next;
	}
	return true;
}

bool PrintWriteBacksOverlapping(uint64_t vaddr, uint64_t size) {
	const auto count = g_write_back_count.load(std::memory_order_acquire);
	const auto now   = std::chrono::steady_clock::now().time_since_epoch().count();
	bool       any   = false;
	for (uint64_t i = count; i > 0 && count - i < WriteBackRecords; --i) {
		const auto record = g_write_backs[(i - 1) % WriteBackRecords];
		if (record.size == 0 || record.vaddr >= vaddr + size || vaddr >= record.vaddr + record.size) continue;
		std::printf("  write-back %s 0x%016" PRIx64 "+0x%" PRIx64 " %.1f ms before (#%" PRIu64 " of %" PRIu64 ")\n",
		            record.source != nullptr ? record.source : "?", record.vaddr, record.size,
		            static_cast<double>(now - record.ns) / 1e6, i, count);
		any = true;
	}
	return any;
}

void WriteBacking(uint64_t vaddr, const void* data, uint64_t size, const char* source) noexcept {
	const auto index = g_write_back_count.fetch_add(1, std::memory_order_relaxed);
	g_write_backs[index % WriteBackRecords] = {std::chrono::steady_clock::now().time_since_epoch().count(),
	                                          vaddr, size, source};
	if (TryWriteBacking(vaddr, data, size)) {
		return;
	}
	// GPU results (readbacks, downloads) the backing view does not take whole: private memory (a
	// thread's stack or TLS, where the game can have the GPU write a fence or a result) is written at
	// its own address. What the guest unmapped meanwhile, or what takes neither write, is dropped.
	std::vector<VirtualRanges::Part> parts;
	if (g_virtual_ranges != nullptr) g_virtual_ranges->CommittedParts(vaddr, size, &parts);
	uint64_t written = 0;
	for (const auto& part: parts) {
		const auto* source = static_cast<const uint8_t*>(data) + (part.address - vaddr);
		bool        done   = part.private_memory ? WritePrivate(part.address, source, part.size)
		                                         : TryWriteBacking(part.address, source, part.size);
		if (!done && !part.private_memory && g_guest_address_space != nullptr) {
			// A partial unmap of the part's view (Windows) takes the mapping entries of its other parts away until they
			// are mapped again, under the address-space lock: written once that change is done.
			g_guest_address_space->WaitForChanges(part.address, part.size);
			done = TryWriteBacking(part.address, source, part.size);
			if (done) LiveCounters::Add(LiveCounters::WriteBackRetries);
		}
		if (done) written += part.size;
	}
	if (written == size) {
		return;
	}
	static std::atomic<uint32_t> logged {0};
	if (logged.fetch_add(1, std::memory_order_relaxed) < 64) {
		std::printf("Memory: GPU data for guest memory dropped, addr=0x%016" PRIx64 " size=0x%" PRIx64
		            " (0x%" PRIx64 " bytes written; committed parts %zu) caller=%p\n",
		            vaddr, size, written, parts.size(), __builtin_return_address(0));
	}
}

void InvalidateMemory(uint64_t vaddr, uint64_t size) {
	if (size == 0) {
		return;
	}
	(void)GetGpuResources().InvalidateMemory(vaddr, size);
}

void InvalidateMemoryForWrite(uint64_t vaddr, uint64_t size) {
	if (size == 0) {
		return;
	}
	(void)GetGpuResources().InvalidateMemoryForWrite(vaddr, size);
}

bool PrepareHostOverwrite(uint64_t vaddr, uint64_t size) {
	if (size == 0 || UINT64_MAX - vaddr < size || g_gpu_resources == nullptr) return false;
#if KYTY_PLATFORM == KYTY_PLATFORM_WINDOWS
	// From the first page a store would fault on to the end of the last one, of those the trackers protect: by the
	// pages' state. (A VirtualQuery walk cost more than the reads at start-up - the kernel scans a region's page table to
	// its end - 88% of the AMPR thread's time while the game loaded on a laptop.) A page the guest itself protects faults
	// as before.
	uint64_t first = 0, end = 0;
	if (g_gpu_resources->WatchedSpan(vaddr, size, &first, &end)) {
		first = std::max(first, vaddr);
		end   = std::min(end, vaddr + size);
		(void)g_gpu_resources->InvalidateMemoryForWrite(first, end - first);
		return true;
	}
	return false;
#elif defined(__linux__)
	// Linux the same, with KYTY_LINUX_COALESCE_MPROTECT (on unless 0): the tracked span made writable in one go, its
	// pages' protection changes coalesced (ProtectMappedUnlocked), instead of a fault for each page the store reaches.
	static const bool enabled = [] {
		const char* value = std::getenv("KYTY_LINUX_COALESCE_MPROTECT");
		return value == nullptr || value[0] != '0';
	}();
	if (enabled) {
		uint64_t first = 0, end = 0;
		if (g_gpu_resources->WatchedSpan(vaddr, size, &first, &end)) {
			first = std::max(first, vaddr);
			end   = std::min(end, vaddr + size);
			(void)g_gpu_resources->InvalidateMemoryForWrite(first, end - first);
			return true;
		}
	}
	return false;
#else
	return false;
#endif
}

void FinishHostOverwrite(uint64_t vaddr, uint64_t size, bool prepared) {
	static const bool enabled = [] {
		const char* value = std::getenv("KYTY_HOST_WRITE_REFRESH");
		return value == nullptr || value[0] != '0';
	}();
	if (!enabled || size == 0 || UINT64_MAX - vaddr < size || g_gpu_resources == nullptr) return;
	if (!prepared && size < 256u * 1024u) return;
	// Buffers too, not only images: the GPU-decoded archstone videos read their bitstream (streamed in by file reads)
	// as a storage buffer, and a stale copy of it decoded as garbage until the next key frame.
	(void)TryPrepareHostOverwrite(vaddr, size); // (the bytes there are the new ones: GPU copies are dropped, not read back)
}

bool TryPrepareHostWrite(uint64_t vaddr, uint64_t size) {
	return g_gpu_resources != nullptr && IsGpuAddressRange(vaddr, size) &&
	       g_gpu_resources->InvalidateMemory(vaddr, size);
}

bool TryPrepareHostImageWrite(uint64_t vaddr, uint64_t size) {
	return g_gpu_resources != nullptr && IsGpuAddressRange(vaddr, size) && g_gpu_resources->InvalidateImages(vaddr, size);
}

bool GuestRangeWatched(uint64_t vaddr, uint64_t size) {
	uint64_t first = 0, end = 0;
	return g_gpu_resources != nullptr && IsGpuAddressRange(vaddr, size) &&
	       g_gpu_resources->WatchedSpan(vaddr, size, &first, &end);
}

bool TryPrepareHostOverwrite(uint64_t vaddr, uint64_t size) {
	return g_gpu_resources != nullptr && IsGpuAddressRange(vaddr, size) &&
	       g_gpu_resources->InvalidateMemoryForWrite(vaddr, size);
}

void NoteGameFree(uint64_t vaddr, uint64_t size) {
	uint64_t first = 0, end = 0;
	if (g_gpu_resources != nullptr && size != 0 && IsGpuAddressRange(vaddr, size) &&
	    g_gpu_resources->WatchedSpan(vaddr, size, &first, &end))
		g_gpu_resources->FreedByGame(vaddr, size);
}

#if KYTY_PLATFORM == KYTY_PLATFORM_WINDOWS
// The emulator's view of the backing store: its only guards are the texture offload's (texture-offload.h Protect).
static bool InBackingView(uint64_t address) {
	if (g_guest_address_space == nullptr) return false;
	const uint64_t base = g_guest_address_space->GetBackingBase();
	return base != 0 && address >= base && address - base < g_guest_address_space->GetBackingSize();
}

// KYTY_READ_GUARD (kyty_local_read_guard): a guest view's page whose guard raised a fault, guarded again at once (one
// of the backing view by the texture offload, which knows whether its range is still to be guarded).
static bool ArmReadGuard(uint64_t address) {
	if (InBackingView(address)) {
		TextureOffload::RearmBackingGuard(address);
		return true;
	}
	if (g_guest_address_space == nullptr || !IsGpuAddressRange(address, 1) || !g_guest_address_space->ArmReadGuard(address))
		return false;
	LiveCounters::Add(LiveCounters::ReadGuardFaults);
	return true;
}

// ... and once the fault was served, its trackers' protection, if the page still has a guard (a guard armed again can
// outlive a change another thread made meanwhile; the fault's own service mostly gave the page its access already).
static void SettleReadGuard(uint64_t address) {
	constexpr uint64_t Page = 0x1000;
	if (InBackingView(address)) return; // (the texture offload's: no trackers there)
	MEMORY_BASIC_INFORMATION info {};
	if (VirtualQuery(reinterpret_cast<const void*>(address & ~(Page - 1)), &info, sizeof(info)) != sizeof(info) ||
	    (info.Protect & PAGE_GUARD) == 0 || g_gpu_resources == nullptr)
		return;
	LiveCounters::Add(LiveCounters::ReadGuardSettles);
	g_gpu_resources->SettleProtection(address);
}
#endif

void InstallGpuResources(Graphics::GpuResourceManager* resources) noexcept {
	EXIT_IF(resources != nullptr && g_gpu_resources != nullptr);
	g_gpu_resources = resources;
#if KYTY_PLATFORM == KYTY_PLATFORM_WINDOWS
	// (Installed whatever the switch: guards made while it was on are served after it changed.)
	if (resources != nullptr) {
		Common::HostException::SetReadGuardHandlers(ArmReadGuard, SettleReadGuard);
		std::printf(kyty_local_read_guard.load(std::memory_order_relaxed) == 0
		                ? "Memory: guest pages kept from reads by no access (KYTY_READ_GUARD=1: guard pages)\n"
		            : kyty_local_hot_reads.load(std::memory_order_relaxed) != 0
		                ? "Memory: guest pages kept from reads by guard pages, those read back lately by no access, "
		                  "locked in RAM, while 1.5 GiB of RAM or more is left (KYTY_READ_GUARD=0: no access everywhere, "
		                  "KYTY_HOT_READS=0: guards everywhere, KYTY_HOT_READS_MIN_AVAIL_MB: another limit)\n"
		                : "Memory: guest pages kept from reads by guard pages (KYTY_READ_GUARD=0: no access)\n");
	}
#endif
}

bool IsGuestMappedAfterChanges(uint64_t vaddr) {
	return g_guest_address_space != nullptr && g_guest_address_space->IsMappedAfterChanges(vaddr);
}

bool InRemapWindow(uint64_t vaddr) noexcept {
	const auto begin = g_remap_window_begin.load(std::memory_order_acquire);
	return begin != 0 && vaddr >= begin && vaddr < g_remap_window_end.load(std::memory_order_relaxed);
}

bool HandleGpuFault(Graphics::PageFaultAccess access, uint64_t fault_vaddr, uint64_t rip, uint64_t rsp) noexcept {
	if (g_gpu_resources == nullptr) return false;
	// (spec_thread_gpu_faults, a mode-4 tripwire: noted only under KYTY_SPECULATE != 0; mode 0 runs the base's fault path.)
	const bool                          note    = ::kyty_local_speculate_mode.load(std::memory_order_relaxed) != 0;
	const Graphics::GuestGpu::FaultSite site {fault_vaddr, rip, rsp};
	const auto*                         outer   = note ? Graphics::GuestGpu::NoteFault(&site) : nullptr;
	const bool                          handled = g_gpu_resources->HandleFault(access, fault_vaddr);
	if (note) Graphics::GuestGpu::NoteFault(outer);
	if (!handled) return false;
#if KYTY_PLATFORM == KYTY_PLATFORM_WINDOWS
	// (A page read back: it keeps no access a while, GuestAddressSpace::NoteRead.)
	if (access == Graphics::PageFaultAccess::Read && kyty_local_read_guard.load(std::memory_order_relaxed) != 0 &&
	    kyty_local_hot_reads.load(std::memory_order_relaxed) != 0 && g_guest_address_space != nullptr &&
	    IsGpuAddressRange(fault_vaddr, 1))
		g_guest_address_space->NoteRead(fault_vaddr);
#endif
	return true;
}

void CoolHotReads() {
#if KYTY_PLATFORM == KYTY_PLATFORM_WINDOWS
	if (g_guest_address_space != nullptr) g_guest_address_space->CoolHotReads();
#endif
}

bool ReadGuardsOn() {
#if KYTY_PLATFORM == KYTY_PLATFORM_WINDOWS
	return kyty_local_read_guard.load(std::memory_order_relaxed) != 0;
#else
	return false;
#endif
}

void DropHotReadsBacking(uint64_t backing, uint64_t size) {
#if KYTY_PLATFORM == KYTY_PLATFORM_WINDOWS
	if (g_guest_address_space != nullptr) g_guest_address_space->DropHotBacking(backing, size);
#else
	(void)backing, (void)size;
#endif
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
// PRT pool residency has two representations: logical ranges and host backing.
// Publish their transitions together. Never hold this across Map/UnmapGpuRange:
// the renderer can read PRT while a guest writer waits for SendCommandSync.
static std::mutex                                          g_prt_residency_mutex;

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

// The guest's own protection of [vaddr, vaddr + size) (one guest mapping), whatever it is.
bool RestoreGuestProtection(uint64_t vaddr, uint64_t size) {
	VirtualRanges::Range range {};
	if (g_virtual_ranges == nullptr || g_guest_address_space == nullptr || !g_virtual_ranges->Query(vaddr, 0, &range) ||
	    range.start > vaddr || vaddr + size > range.start + range.size) {
		return false;
	}
	const bool read = (range.protection & PROT_CPU_READ) != 0, write = (range.protection & PROT_CPU_WRITE) != 0;
	const auto mode = (range.protection & PROT_CPU_EXEC) != 0
	                      ? (write ? VirtualMemory::Mode::ExecuteReadWrite
	                               : read ? VirtualMemory::Mode::ExecuteRead : VirtualMemory::Mode::Execute)
	                      : (write ? VirtualMemory::Mode::ReadWrite
	                               : read ? VirtualMemory::Mode::Read : VirtualMemory::Mode::NoAccess);
	return g_guest_address_space->ProtectTransient(vaddr, size, mode);
}

bool RestoreGuestWritable(uint64_t vaddr, uint64_t size) {
	VirtualRanges::Range range {};
	if (g_virtual_ranges == nullptr || g_guest_address_space == nullptr ||
	    !g_virtual_ranges->Query(vaddr, 0, &range) || (range.protection & PROT_CPU_WRITE) == 0 ||
	    range.start > vaddr || vaddr + size > range.start + range.size) {
		return false;
	}
	const auto mode = (range.protection & PROT_CPU_EXEC) != 0 ? VirtualMemory::Mode::ExecuteReadWrite
	                                                          : VirtualMemory::Mode::ReadWrite;
	return g_guest_address_space->ProtectTransient(vaddr, size, mode);
}

bool TryReadMappedOrZero(uint64_t vaddr, void* data, uint64_t size) {
	return g_guest_address_space != nullptr && g_guest_address_space->TryReadSparseBacking(vaddr, data, size);
}

bool TryReadPrtBacking(uint64_t vaddr, void* data, uint64_t size, const char** failure_reason) {
	const auto fail = [failure_reason](const char* reason) {
		if (failure_reason != nullptr) *failure_reason = reason;
		return false;
	};
	std::lock_guard residency_lock(g_prt_residency_mutex);
	std::vector<VirtualRanges::Range> ranges;
	if (g_guest_address_space == nullptr || g_virtual_ranges == nullptr)
		return fail("uninitialized-memory");
	if (!IsInPrtAperture(vaddr, size)) return fail("outside-aperture");
	if (!g_virtual_ranges->QuerySpan(vaddr, size, &ranges)) return fail("missing-logical-ownership");
	if (std::any_of(ranges.begin(), ranges.end(), [](const auto& range) {
		    return !IsReservedRangeType(range.type) &&
		           !g_guest_address_space->BackingContains(range.start, range.size);
	    })) {
		return fail("missing-committed-backing");
	}
	if (!g_guest_address_space->TryReadSparseBacking(vaddr, data, size))
		return fail("sparse-backing-copy-failed");
	if (failure_reason != nullptr) *failure_reason = nullptr;
	return true;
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

#if KYTY_PLATFORM == KYTY_PLATFORM_WINDOWS
// KYTY_RESIDENT_MB=<n> (a test, off by default; the launcher's Experimental "Keep memory resident", with
// KYTY_WORKING_SET_TRIM=0): Windows keeps at least n MiB of the emulator in RAM (a hard minimum working set, at most 2/5
// of the RAM). A fork's measure against the MEMORY_MANAGEMENT blue screen (0x1A/0x41202, issues #5 and #50), whose stack
// is a protection change of a guest page Windows had taken out of the working set under memory pressure; unverified,
// and the RAM it keeps the rest of the PC does without.
// (ram-margen, 12-21) El vigia del minimo duro (KYTY_RAM_SEGURA parte 2, por defecto encendido): un hilo mira cada 250 ms la RAM
// disponible del PC. 2 s seguidos por debajo de 512 MiB: el minimo pasa a blando (Windows puede recortar al emulador en
// vez de quedarse el sistema entero sin memoria: con el minimo duro nada del emulador se podia tocar y a Windows solo le
// quedaba paginar a todos los demas, log 20261221-021153-372: "disponible 0.0 GB" y reinicio del PC); 30 s seguidos por
// encima de 2 GiB: vuelve a duro. Solo cambia el indicador duro/blando del minimo, con los tamanos que haya puestos; las
// paginas bloqueadas (lecturas calientes) siguen bloqueadas. Decisiones: local/ram-margen.h (PasoMinimo).
static void WatchResidentFloor(uint64_t floor) {
	std::thread([floor] {
		LocalPlatform::SetThreadName("Kyty.MargenRam");
		const RamMargen::MinimoCfg cfg {};
		RamMargen::MinimoEstado    state {};
		for (;;) {
			std::this_thread::sleep_for(std::chrono::milliseconds(250));
			MEMORYSTATUSEX status {sizeof(status)};
			if (!GlobalMemoryStatusEx(&status)) continue;
			const auto action = RamMargen::PasoMinimo(cfg, state, status.ullAvailPhys);
			if (action == RamMargen::Accion::Nada) continue;
			SIZE_T minimum = 0, maximum = 0;
			DWORD  flags   = 0;
			if (GetProcessWorkingSetSizeEx(GetCurrentProcess(), &minimum, &maximum, &flags) == 0) continue;
			// (ramsim) El maximo leido lleva el lastre: SetWorkingSetLimits lo quiere sin el (como AllowHotReadLocks). El
			// minimo no se lee: es el suelo de KeepResident mas el margen de AllowHotReadLocks (40 MiB), siempre el mismo (el
			// leido lleva ademas lo que la simulacion le suma, y volver a pasarlo lo haria crecer en cada cambio).
			const SIZE_T ballast = static_cast<SIZE_T>(LocalPlatform::RamBallastBytes());
			maximum -= std::min(maximum, ballast);
			minimum = static_cast<SIZE_T>(floor + (uint64_t {40} << 20u));
			maximum = std::max(maximum, minimum + (SIZE_T {16} << 20u));
			const bool  soften = action == RamMargen::Accion::Ablandar;
			const DWORD wanted = (flags & ~static_cast<DWORD>(QUOTA_LIMITS_HARDWS_MIN_ENABLE | QUOTA_LIMITS_HARDWS_MIN_DISABLE)) |
			                     (soften ? QUOTA_LIMITS_HARDWS_MIN_DISABLE : QUOTA_LIMITS_HARDWS_MIN_ENABLE);
			const bool  set    = LocalPlatform::SetWorkingSetLimits(minimum, maximum, wanted);
			if (state.cambios <= 16)
				std::printf("[ram-margen] %llu MiB disponibles en el PC: el minimo en RAM del emulador (%llu MiB, KYTY_RESIDENT_MB) "
				            "pasa a %s%s (KYTY_RAM_SEGURA=5: siempre duro, como antes)\n",
				            static_cast<unsigned long long>(status.ullAvailPhys >> 20u),
				            static_cast<unsigned long long>(minimum >> 20u),
				            soften ? "blando: Windows puede recortar al emulador en vez de quedarse sin memoria"
				                   : "duro otra vez: vuelve a haber RAM",
				            set ? "" : " (Windows lo rechazo)");
			std::fflush(stdout);
		}
	}).detach();
}

static void KeepResident() {
	const char* value = std::getenv("KYTY_RESIDENT_MB");
	uint64_t    floor = value != nullptr ? std::strtoull(value, nullptr, 10) << 20u : 0;
	if (floor == 0) return;
	MEMORYSTATUSEX status {sizeof(status)};
	if (!GlobalMemoryStatusEx(&status)) return;
	// (ram-margen, 12-21) A lo sumo 2/5 de la RAM de la SESION (la simulada con KYTY_SIMULATE_RAM_MB): un PC de 16 GB real
	// se queda en 6522 MiB, y el simulado en un PC de 64 GB se quedaba con los 8192 enteros (2/5 de 64 GB no recorta).
	const uint64_t session_ram = RamMargen::Encendido(RamMargen::Minimo) ? LocalPlatform::PhysicalMemory() : 0;
	floor = RamMargen::SueloResidente(floor, session_ram != 0 ? std::min<uint64_t>(session_ram, status.ullTotalPhys) : status.ullTotalPhys);
	// (ramsim) Por SetWorkingSetLimits: con la RAM simulada, en terminos del juego (sin el lastre) y con su tope.
	const bool set = LocalPlatform::SetWorkingSetLimits(floor, status.ullTotalPhys,
	                                                    QUOTA_LIMITS_HARDWS_MIN_ENABLE | QUOTA_LIMITS_HARDWS_MAX_DISABLE);
	std::printf("Memory: %llu MiB of the emulator kept in RAM at least (KYTY_RESIDENT_MB)%s\n",
	            static_cast<unsigned long long>(floor >> 20u), set ? "" : ": refused by Windows");
	if (!set) std::printf("Memory: SetProcessWorkingSetSizeEx failed (error %lu)\n", GetLastError());
	if (set && RamMargen::Encendido(RamMargen::Minimo)) WatchResidentFloor(floor);
}

// (ram-margen, 12-21) Las guardas de lectura con la RAM de la SESION. kyty_local_read_guard se decide antes de main con
// el entorno heredado: la sesion pone KYTY_SIMULATE_RAM_MB despues (ds-settings), asi que un PC de 64 GB con 16 GB
// simulados arrancaba SIN guardas ("Memory: guest pages kept from reads by no access", log 20261221-021153-372) cuando un
// PC de 16 GB real las lleva. Sin guardas, una pagina sin acceso de una vista de seccion que Windows saca de RAM es la
// pantalla azul 0x1A/0x41202 documentada arriba (7,4 min con ~0,4 GB libres), y esa sesion jugo 6,5 min con 0,0-0,8 GB
// disponibles y el PC se reinicio. Aqui, ya con el entorno de la sesion y antes de crear el espacio del juego (ninguna
// proteccion hecha aun): si KYTY_READ_GUARD no esta puesta, guardas con 20 GiB o menos de RAM de la sesion. Un PC real sin
// simulacion sale igual que antes (misma cifra). KYTY_RAM_SEGURA=0 (o sin su parte 1): lo decidido antes de main.
static void SessionReadGuard() {
	if (!RamMargen::Encendido(RamMargen::Guardas)) return;
	if (const char* value = std::getenv("KYTY_READ_GUARD"); value != nullptr && *value != '\0') return;
	const uint32_t now = kyty_local_read_guard.load(std::memory_order_relaxed);
	// (La de la sesion, nunca mas que la real de este PC; una cifra ilegible o 0 no cambia nada.)
	uint64_t       ram = LocalPlatform::PhysicalMemory();
	MEMORYSTATUSEX status {sizeof(status)};
	if (GlobalMemoryStatusEx(&status) && status.ullTotalPhys != 0) ram = std::min<uint64_t>(ram, status.ullTotalPhys);
	if (ram == 0) return;
	const uint32_t wanted = RamMargen::GuardasPorRam(ram) ? 1u : 0u;
	if (wanted == now) return;
	kyty_local_read_guard.store(wanted, std::memory_order_relaxed);
	std::printf("[ram-margen] guardas de lectura %s: la sesion tiene %llu MiB de RAM (antes de main se decidio %s con el entorno "
	            "heredado; KYTY_READ_GUARD=0|1 lo fija)\n",
	            wanted != 0 ? "ENCENDIDAS" : "apagadas", static_cast<unsigned long long>(ram >> 20u),
	            now != 0 ? "encendidas" : "apagadas");
	std::fflush(stdout);
}

// The pages read back lately are locked in RAM (KYTY_HOT_READS, GuestAddressSpace::NoteRead): Windows locks no more than
// the minimum working set holds, a few hundred KiB unless raised.
static void AllowHotReadLocks() {
	SIZE_T minimum = 0, maximum = 0;
	DWORD  flags   = 0;
	if (GetProcessWorkingSetSizeEx(GetCurrentProcess(), &minimum, &maximum, &flags) == 0) return;
	constexpr SIZE_T Budget = SIZE_T {40} << 20u; // 8192 pages and room
	// (ramsim) Con la RAM simulada los tamanos leidos llevan el lastre: SetWorkingSetLimits los quiere sin el.
	const SIZE_T ballast = static_cast<SIZE_T>(LocalPlatform::RamBallastBytes());
	minimum -= std::min(minimum, ballast);
	maximum -= std::min(maximum, ballast);
	if (!LocalPlatform::SetWorkingSetLimits(minimum + Budget, std::max(maximum, minimum + Budget), flags))
		std::printf("Memory: SetProcessWorkingSetSizeEx for the locked pages failed (error %lu)\n", GetLastError());
}
#endif

void Initialize() {
	g_flexible_memory_size_frozen = true;
#if KYTY_PLATFORM == KYTY_PLATFORM_WINDOWS
	SessionReadGuard();
	KeepResident();
	AllowHotReadLocks();
#endif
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

	MemoryOperationLock memory_operation_lock;

	g_alloc_callback = alloc_func;
	g_free_callback  = free_func;

	g_physical_memory->GetMutex().Lock();
	for (const auto& [mapped_vaddr, b]: g_physical_memory->GetMappings()) {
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
                           uint64_t* phys_addr_out, int memory_type, bool pool_expansion) {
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
		b.pool_expansion = pool_expansion;

		ConsumeFreeRange(range, free_pos, len);
		EXIT_IF(!m_physical.emplace(b.start_addr, b).second);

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

void PhysicalMemory::ConsumeFreeRange(std::map<uint64_t, uint64_t>::iterator range, uint64_t start,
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

void PhysicalMemory::AddFreeRange(uint64_t start, uint64_t size) {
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
	if (b.pool_expansion || start < b.start_addr || start >= b.start_addr + b.size ||
	    len > b.start_addr + b.size - start) {
		return false;
	}

	if (start == b.start_addr && len == b.size) {
		*vaddr    = b.map_vaddr;
		*size     = b.map_size;
		*gpu_mode = b.gpu_mode;

		m_physical.erase(it);
		AddFreeRange(start, len);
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
		AddFreeRange(start, len);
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
		AddFreeRange(start, len);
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
		AddFreeRange(start, len);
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
	while (current < phys_addr + len) {
		auto block = m_physical.upper_bound(current);
		if (block == m_physical.begin()) {
			return false;
		}
		--block;
		const auto block_end = block->second.start_addr + block->second.size;
		if (block->second.pool_expansion || current < block->second.start_addr ||
		    current >= block_end) {
			return false;
		}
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
	m_mappings.insert_or_assign(vaddr, mapping); // (a stale record at that address is replaced)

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
		if (block->second.pool_expansion || current < block->second.start_addr ||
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
	if (it == m_physical.end() || !it->second.pool_expansion || it->second.size != len) {
		return false;
	}
	m_physical.erase(it);
	AddFreeRange(phys_addr, len);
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
		if (block->second.pool_expansion || current < block->second.start_addr ||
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
		const bool still_mapped = std::any_of(m_mappings.begin(), m_mappings.end(), [host_vaddr, host_size](const auto& entry) {
			return entry.second.host_vaddr == host_vaddr && entry.second.host_size == host_size;
		});
		if (!still_mapped) {
			*host_vaddr_to_release = host_vaddr;
		}
	};

	// The one mapping containing `vaddr` (they are disjoint).
	auto it = m_mappings.upper_bound(vaddr);
	if (it == m_mappings.begin()) {
		return false;
	}
	--it;
	auto& b = it->second;
	if (b.map_vaddr == vaddr && b.map_size == size) {
		*gpu_mode             = b.gpu_mode;
		const auto host_vaddr = b.host_vaddr;
		const auto host_size  = b.host_size;

		m_mappings.erase(it);
		set_host_release_if_last(host_vaddr, host_size);

		return true;
	}
	if (vaddr > b.map_vaddr && vaddr + size < b.map_vaddr + b.map_size) {
		*gpu_mode = b.gpu_mode;

		AllocatedBlock right = b;
		right.start_addr += (vaddr + size) - b.map_vaddr;
		right.size      = b.map_vaddr + b.map_size - (vaddr + size);
		right.map_size  = right.size;
		right.map_vaddr = vaddr + size;

		b.size     = vaddr - b.map_vaddr;
		b.map_size = b.size;
		m_mappings.insert_or_assign(right.map_vaddr, right);
		return true;
	}
	if (vaddr == b.map_vaddr && size < b.map_size) {
		*gpu_mode = b.gpu_mode;

		AllocatedBlock rest = b;
		rest.start_addr += size;
		rest.size -= size;
		rest.map_vaddr += size;
		rest.map_size -= size;
		m_mappings.erase(it);
		m_mappings.insert_or_assign(rest.map_vaddr, rest);
		return true;
	}
	if (vaddr > b.map_vaddr && vaddr + size == b.map_vaddr + b.map_size) {
		*gpu_mode = b.gpu_mode;

		b.size     = vaddr - b.map_vaddr;
		b.map_size = b.size;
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

	const auto                  end = vaddr + size;
	std::vector<AllocatedBlock> updated;
	// The mappings the range overlaps (disjoint: from the one containing `vaddr`), replaced by their pieces.
	auto it = m_mappings.upper_bound(vaddr);
	if (it != m_mappings.begin() && std::prev(it)->second.map_vaddr + std::prev(it)->second.map_size > vaddr) {
		--it;
	}
	while (it != m_mappings.end() && it->second.map_vaddr < end) {
		const auto block     = it->second;
		const auto block_end = block.map_vaddr + block.map_size;
		if (!VirtualRangesOverlap(vaddr, size, block.map_vaddr, block.map_size)) {
			++it;
			continue;
		}
		it                       = m_mappings.erase(it);
		const auto overlap_start = std::max(vaddr, block.map_vaddr);
		const auto overlap_end   = std::min(end, block_end);
		if (block.map_vaddr < overlap_start) {
			auto left     = block;
			left.size     = overlap_start - block.map_vaddr;
			left.map_size = left.size;
			updated.push_back(left);
		}
		auto middle       = block;
		middle.start_addr = block.start_addr + overlap_start - block.map_vaddr;
		middle.size       = overlap_end - overlap_start;
		middle.map_vaddr  = overlap_start;
		middle.map_size   = middle.size;
		middle.prot       = prot;
		middle.mode       = mode;
		middle.gpu_mode   = gpu_mode;
		updated.push_back(middle);
		if (overlap_end < block_end) {
			auto right       = block;
			right.start_addr = block.start_addr + overlap_end - block.map_vaddr;
			right.size       = block_end - overlap_end;
			right.map_vaddr  = overlap_end;
			right.map_size   = right.size;
			updated.push_back(right);
		}
	}
	for (const auto& piece: updated) {
		m_mappings.insert_or_assign(piece.map_vaddr, piece);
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
	for (const auto& [mapped_vaddr, m]: m_mappings) {
		if (!VirtualRangesOverlap(phys_addr, len, m.start_addr, m.size)) {
			continue;
		}

		const uint64_t overlap_start = std::max<uint64_t>(phys_addr, m.start_addr);
		const uint64_t overlap_end   = std::min<uint64_t>(phys_addr + len, m.start_addr + m.size);
		AllocatedBlock part          = m;
		part.start_addr              = overlap_start;
		part.size                    = overlap_end - overlap_start;
		part.map_vaddr += overlap_start - m.start_addr;
		part.map_size = part.size;
		mappings.push_back(part);
	}

	std::sort(mappings.begin(), mappings.end(),
	          [](const auto& a, const auto& b) { return a.map_vaddr < b.map_vaddr; });
	return mappings;
}

bool PhysicalMemory::Find(uint64_t vaddr, uint64_t* base_addr, size_t* len, int* prot,
                          VirtualMemory::Mode* mode, GpuAccessMode* gpu_mode) {
	Common::LockGuard lock(m_mutex);

	auto it = m_mappings.upper_bound(vaddr);
	if (it == m_mappings.begin()) {
		return false;
	}
	const auto& b = std::prev(it)->second;
	if (vaddr < b.map_vaddr || vaddr >= b.map_vaddr + b.map_size) {
		return false;
	}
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

void PhysicalMemory::SetVirtualRangeName(uint64_t vaddr, uint64_t len, const char* name) {
	Common::LockGuard lock(m_mutex);

	ForEachMappingOverlapping(vaddr, len, [name](AllocatedBlock& b) { CopyVirtualRangeName(b.name, name); });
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
		// Only backing an earlier mapping had needs zeroing: past the high-water mark of the blocks handed out, the
		// section's pages were never written and read zero. Demon's Souls maps 532 MiB at start-up: zeroing it took
		// 265 ms and made all of it resident at once.
		const uint64_t used = m_backing_high_water > block.backing_offset
		                          ? std::min(block.map_size, m_backing_high_water - block.backing_offset)
		                          : 0;
		if (used != 0 && !g_guest_address_space->ZeroBacking(block.backing_offset, used)) {
			for (auto it = mapped.rbegin(); it != mapped.rend(); ++it) {
				EXIT_IF(!g_guest_address_space->UnmapBacking(it->map_vaddr, it->map_size));
			}
			return false;
		}
		m_backing_high_water = std::max(m_backing_high_water, block.backing_offset + block.map_size);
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

	ForEachMappingOverlapping(vaddr, len, [memory_type](AllocatedBlock& b) { b.memory_type = memory_type; });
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

	MemoryOperationLock memory_operation_lock;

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
		return NoMemory(__func__, __LINE__);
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

	auto                 in_addr              = reinterpret_cast<uint64_t>(*addr_in_out);
	uint64_t             out_addr             = 0;
	bool                 consumed_reservation = false;
	VirtualRanges::Range consumed_range {};
	std::unique_lock residency_lock(g_prt_residency_mutex, std::defer_lock);

	if ((flags & GUEST_MAP_FIXED) != 0) {
		if (in_addr == 0 || (in_addr & (PAGE_SIZE - 1)) != 0 ||
		    (in_addr & (map_alignment - 1u)) != 0) {
			return KERNEL_ERROR_EINVAL;
		}
		if ((flags & GUEST_MAP_NO_OVERWRITE) != 0 && g_virtual_ranges->HasOverlap(in_addr, len)) {
			return NoMemory(__func__, __LINE__);
		}
		std::vector<VirtualRanges::Range> reserved_ranges;
		if (g_virtual_ranges->QuerySpan(in_addr, len, &reserved_ranges) &&
		    std::all_of(reserved_ranges.begin(), reserved_ranges.end(), [](const auto& range) {
			    return range.type == VirtualRangeType::Reserved;
		    })) {
			UnmapGpuRange(in_addr, len);
			residency_lock.lock();
			consumed_range = reserved_ranges.front();
			if (g_virtual_ranges->ConsumeReservedSpan(in_addr, len)) {
				consumed_reservation = true;
				out_addr             = in_addr;
			}
		}
		if (!consumed_reservation) {
			if (residency_lock.owns_lock()) residency_lock.unlock();
			if (ReplaceFixedRangeWithReserved(in_addr, len)) {
				residency_lock.lock();
				if (g_virtual_ranges->ConsumeReservedSpan(in_addr, len, &consumed_range)) {
					consumed_reservation = true;
					out_addr             = in_addr;
				}
			}
		}
	} else {
		const auto search_addr = (in_addr != 0 ? in_addr : DEFAULT_PS5_BASE);
		out_addr               = FindGuestFreeRange(search_addr, len, map_alignment);
		if (out_addr != 0) {
			UnmapGpuRange(out_addr, len);
			residency_lock.lock();
		}
	}

	*addr_in_out = reinterpret_cast<void*>(out_addr);

	if (out_addr == 0) {
		if (consumed_reservation) {
			g_virtual_ranges->Add(in_addr, len, 0, 0, 0, VirtualRangeType::Reserved,
			                      consumed_range.name);
		}
		return NoMemory(__func__, __LINE__);
	}

	if (!g_flexible_memory->Map(out_addr, len, prot, mode, gpu_mode, name)) {
		LOGF_COLOR(Log::Color::Red, "\t [Fail]\n");
		if (consumed_reservation) {
			EXIT_IF(!g_virtual_ranges->Add(out_addr, len, 0, 0, 0, VirtualRangeType::Reserved,
			                               consumed_range.name));
		}
		return NoMemory(__func__, __LINE__);
	}

	if (!g_virtual_ranges->Add(out_addr, len, 0, prot, 0, VirtualRangeType::Flexible, name,
	                           (map_flags & GUEST_MAP_NO_COALESCE) != 0)) {
		GpuAccessMode rollback_gpu_mode = GpuAccessMode::NoAccess;
		EXIT_IF(!g_flexible_memory->Unmap(out_addr, len, &rollback_gpu_mode));
		if (consumed_reservation) {
			EXIT_IF(!g_virtual_ranges->Add(out_addr, len, 0, 0, 0, VirtualRangeType::Reserved,
			                               consumed_range.name));
		}
		return KERNEL_ERROR_EBUSY;
	}

	LOGF("\t in_addr  = 0x%016" PRIx64 "\n"
	     "\t out_addr = 0x%016" PRIx64 "\n"
	     "\t size     = %" PRIu64 "\n"
	     "\t mode     = %s\n"
	     "\t flags    = 0x%08" PRIx32 "\n"
	     "\t name     = %s\n"
	     "\t gpu_mode = %s\n",
	     in_addr, out_addr, len, Common::EnumName(mode).c_str(), static_cast<uint32_t>(flags), name,
	     Common::EnumName(gpu_mode).c_str());

	if ((flags & GUEST_MAP_FIXED) != 0) {
		g_guest_placements.PlaceFixed(out_addr, len);
	} else {
		g_guest_placements.Place(out_addr, len);
	}

	residency_lock.unlock();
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

	MemoryOperationLock memory_operation_lock;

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

	MemoryOperationLock memory_operation_lock;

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

	MemoryOperationLock memory_operation_lock;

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

static int UnmapRange(uint64_t vaddr, size_t len, const VirtualRanges::Range& range);

static int UnmapMemoryRange(uint64_t vaddr, size_t len) {
	if (len == 0 || UINT64_MAX - vaddr < len) {
		return KERNEL_ERROR_EINVAL;
	}

	// The virtual ranges it spans, one after the other. (A call level for each, as this was, overflowed a job fiber's
	// stack: the game unmapped a streaming pool of 866 ranges in one call in the Nexus, 10-12.)
	for (;;) {
		VirtualRanges::Range range {};
		if (!g_virtual_ranges->Query(vaddr, 0, &range)) {
			return KERNEL_ERROR_EACCES;
		}
		const auto chunk_len = std::min<uint64_t>(len, range.size - (vaddr - range.start));
		if (chunk_len == 0) {
			return KERNEL_ERROR_EINVAL;
		}
		if (const int ret = UnmapRange(vaddr, chunk_len, range); ret != OK || chunk_len == len) {
			return ret;
		}
		vaddr += chunk_len;
		len -= chunk_len;
	}
}

// [vaddr, vaddr + len) of one virtual range.
static int UnmapRange(uint64_t vaddr, size_t len, const VirtualRanges::Range& range) {
	if (IsReservedRangeType(range.type)) {
		if (!g_guest_address_space->ReleaseFree(vaddr, len)) {
			return KERNEL_ERROR_EACCES;
		}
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
		if (DecodeMemoryProtection(range.protection, &direct_mode, &direct_gpu) &&
		    g_guest_address_space->BackingContains(vaddr, len) &&
		    g_guest_address_space->UnmapBacking(vaddr, len)) {
			if (g_physical_memory->Unmap(vaddr, len, &gpu_mode)) {
				owner_unmapped = true;
			} else {
				EXIT_IF(!g_guest_address_space->MapBacking(vaddr, len, direct_offset, direct_mode));
			}
		}
	} else if (range.type == VirtualRangeType::Stack) {
		owner_unmapped = g_guest_address_space->ReleaseCommitted(vaddr, len);
	} else {
		uint64_t ignored_host = 0;
		owner_unmapped        = g_flexible_memory->Unmap(vaddr, len, &gpu_mode, &ignored_host);
	}
	if (!owner_unmapped) {
		return KERNEL_ERROR_EACCES;
	}

	g_virtual_ranges->Remove(vaddr, len);

	if (g_free_callback != nullptr && IsCommittedRangeType(range.type)) {
		g_free_callback(vaddr, len);
	}
	if (range.type == VirtualRangeType::Pooled) {
		MemoryPoolSubtractCommitted(len);
	}

	return OK;
}

int KYTY_SYSV_ABI KernelMunmap(uint64_t vaddr, size_t len) {
	PRINT_NAME();

	MemoryOperationLock memory_operation_lock;

	LOGF("\t start = 0x%016" PRIx64 "\n"
	     "\t len   = 0x%016" PRIx64 "\n",
	     vaddr, len);

	if (len == 0 || UINT64_MAX - vaddr < len) {
		return KERNEL_ERROR_EINVAL;
	}
	std::vector<VirtualRanges::Range> ranges;
	if (!g_virtual_ranges->QuerySpan(vaddr, len, &ranges)) {
		return KERNEL_ERROR_EACCES;
	}
	UnmapGpuRange(vaddr, len, true);
	const int result = UnmapMemoryRange(vaddr, len);
	if (result != OK) {
		RestoreGpuRangeProtection(vaddr, len);
	} else {
		g_guest_placements.RemoveWithin(vaddr, len);
	}
	return result;
}

// The direct memory the game is told it has (sceKernelGetDirectMemorySize; sceKernelAvailableDirectMemorySize and
// sceKernelAllocateMainDirectMemory search below it): for Demon's Souls 12 GiB, a base PS5's (other games: all of it,
// as before). Demon's Souls' engine takes all it is told
// at start-up (PlatformPageAllocator::Init, eboot 0x80c200, whose constants are a base PS5's 0x300000000 and a PS5 Pro's
// 0x34c000000; on a devkit, whose GPI switch says so, more counts as debug memory) and over a session writes nearly all
// of it: its texture streamer keeps loading textures until ~400 MiB are left (texturePoolLowMemoryLimitMiBs +
// texturePoolLowMemStopStreamingOffsetMiBs). Told the 12.5 GiB of before (13.5 less the 1 GiB flexible memory), the
// half GiB more only became texture cache: Boletaria and four worlds (16 GB policy) ended 0.46 GB lower in the PC's
// memory at 12 GiB, the streamer at 3.5 instead of 4.0 GiB; four of the heaviest maps toured clean, and 1-3 walked at
// 62.0 fps against 58.2 back to back (58.3 at 12 GiB an hour before: the same within the runs' spread). (Told 11 GiB it
// held 2.4-2.8 GiB and Boletaria's memory fell by 1.2 GiB; the crashes once put on it came from the kill tour, whose
// suicide kills break the game's physics at any size.) KYTY_DIRECT_MEMORY_MB=<n>: n MiB (0: all of it, 12.5 GiB).
static uint64_t ReportedDirectMemorySize() {
	static const uint64_t cap = [] {
		constexpr uint64_t Base = uint64_t {12} << 30u;
		const char*        value = std::getenv("KYTY_DIRECT_MEMORY_MB");
		if (value == nullptr || *value == '\0') return Libs::Graphics::DemonsSouls::IsSupportedGame() ? Base : ~uint64_t {0};
		const uint64_t mib = std::strtoull(value, nullptr, 10);
		if (mib == 0) return ~uint64_t {0};
		std::printf("Direct memory: at most %llu MiB told to the game (KYTY_DIRECT_MEMORY_MB)\n",
		            static_cast<unsigned long long>(mib));
		std::fflush(stdout);
		return mib << 20u;
	}();
	return std::min<uint64_t>(PhysicalMemory::Size(), cap);
}

size_t KYTY_SYSV_ABI KernelGetDirectMemorySize() {
	PRINT_NAME();

	return ReportedDirectMemorySize();
}

int KYTY_SYSV_ABI KernelAvailableDirectMemorySize(int64_t search_start, int64_t search_end,
                                                  size_t alignment, int64_t* phys_addr_out,
                                                  size_t* size_out) {
	PRINT_NAME();

	MemoryOperationLock memory_operation_lock;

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

	search_end = std::min<int64_t>(search_end, static_cast<int64_t>(ReportedDirectMemorySize()));
	if (search_end <= search_start) {
		LOGF_COLOR(Log::Color::Red, "\t[Fail]\n");
		return NoMemory(__func__, __LINE__);
	}

	uint64_t phys_addr = 0;
	uint64_t size      = 0;
	if (!g_physical_memory->Available(static_cast<uint64_t>(search_start),
	                                  static_cast<uint64_t>(search_end), alignment, &phys_addr,
	                                  &size)) {
		LOGF_COLOR(Log::Color::Red, "\t[Fail]\n");
		return NoMemory(__func__, __LINE__);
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

	MemoryOperationLock memory_operation_lock;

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

	MemoryOperationLock memory_operation_lock;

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

int KYTY_SYSV_ABI KernelAllocateDirectMemory(int64_t search_start, int64_t search_end, size_t len,
                                             size_t alignment, int memory_type,
                                             int64_t* phys_addr_out) {
	PRINT_NAME();

	MemoryOperationLock memory_operation_lock;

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
	if (!g_physical_memory->Alloc(search_start, search_end, len, alignment, &addr, memory_type)) {
		LOGF_COLOR(Log::Color::Red, "\t[Fail]\n");
		return KERNEL_ERROR_EAGAIN;
	}

	*phys_addr_out = static_cast<int64_t>(addr);

	LOGF_COLOR(Log::Color::Green, "\tphys_addr    = %016" PRIx64 "\n\t[Ok]\n", addr);

	return OK;
}

int KYTY_SYSV_ABI KernelAllocateMainDirectMemory(size_t len, size_t alignment, int memory_type,
                                                 int64_t* phys_addr_out) {
	PRINT_NAME();

	MemoryOperationLock memory_operation_lock;

	LOGF("\t len          = 0x%016" PRIx64 "\n"
	     "\t alignment    = 0x%016" PRIx64 "\n"
	     "\t memory_type  = %d\n",
	     len, alignment, memory_type);

	return KernelAllocateDirectMemory(0, static_cast<int64_t>(ReportedDirectMemorySize()), len,
	                                  alignment, memory_type, phys_addr_out);
}

static int ReleaseDirectMemoryInternal(int64_t start, size_t len) {
	MemoryOperationLock memory_operation_lock;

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
		g_guest_placements.RemoveWithin(alias.map_vaddr, alias.map_size);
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

	MemoryOperationLock memory_operation_lock;
	// (KYTY_COMMIT_PEREZOSO, local/native-memory.h: GPU memory's never committed granules may stay reserved until their
	// first access. Ghidra: Demon's Souls maps all of its GPU memory with CPU and GPU read/write, 0xf3, FUN_0090d9a0.)
	const NativeMemory::LazyHint lazy_hint((prot & (PROT_GPU_READ | PROT_GPU_WRITE)) != 0);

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
	if (!g_physical_memory->CanMapDirect(static_cast<uint64_t>(direct_memory_start), len)) {
		return NoMemory(__func__, __LINE__);
	}

	auto                 in_addr              = reinterpret_cast<uint64_t>(*addr);
	uint64_t             out_addr             = 0;
	bool                 shared_backing       = false;
	bool                 consumed_reservation = false;
	VirtualRanges::Range consumed_range {};
	auto                 shared_failure = GuestBackingStore::FailureReason::None;
	std::unique_lock residency_lock(g_prt_residency_mutex, std::defer_lock);
	// Direct mappings must remain views of the single backing object. Anonymous fallbacks break
	// aliasing and lose direct-memory contents when a range is unmapped and mapped again.
	auto map_shared_fixed = [&](uint64_t target_addr) -> bool {
		return g_guest_address_space->MapBacking(target_addr, len, direct_memory_start, mode,
		                                         &shared_failure);
	};
	auto map_consumed_reserved_fixed = [&]() {
		if (map_shared_fixed(in_addr)) {
			out_addr       = in_addr;
			shared_backing = true;
		}
	};

	if (fixed) {
		if (in_addr == 0 || (in_addr & (PAGE_SIZE - 1u)) != 0 ||
		    (alignment != 0 && in_addr % alignment != 0)) {
			return KERNEL_ERROR_EINVAL;
		}
		if (no_overwrite && g_virtual_ranges->HasOverlap(in_addr, len)) {
			return NoMemory(__func__, __LINE__);
		}

		std::vector<VirtualRanges::Range> reserved_ranges;
		if (g_virtual_ranges->QuerySpan(in_addr, len, &reserved_ranges) &&
		    std::all_of(reserved_ranges.begin(), reserved_ranges.end(), [](const auto& range) {
			    return range.type == VirtualRangeType::Reserved;
		    })) {
			UnmapGpuRange(in_addr, len);
			residency_lock.lock();
			consumed_range = reserved_ranges.front();
			if (g_virtual_ranges->ConsumeReservedSpan(in_addr, len)) {
				consumed_reservation = true;
				map_consumed_reserved_fixed();
			}
		}
		if (!consumed_reservation) {
			if (residency_lock.owns_lock()) residency_lock.unlock();
			if (ReplaceFixedRangeWithReserved(in_addr, len)) {
				residency_lock.lock();
				if (g_virtual_ranges->ConsumeReservedSpan(in_addr, len, &consumed_range)) {
					consumed_reservation = true;
					map_consumed_reserved_fixed();
				}
			}
		}
		if (!consumed_reservation) {
			return NoMemory(__func__, __LINE__);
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
			residency_lock.lock();
			consumed_range = reserved_ranges.front();
			if (g_virtual_ranges->ConsumeReservedSpan(in_addr, len)) {
				consumed_reservation = true;
				if (map_shared_fixed(in_addr)) {
					out_addr       = in_addr;
					shared_backing = true;
				}
			}
		}
		if (!consumed_reservation) {
			if (residency_lock.owns_lock()) residency_lock.unlock();
			out_addr = FindGuestFreeRange(in_addr, len, alignment);
			if (out_addr != 0) {
				UnmapGpuRange(out_addr, len);
				residency_lock.lock();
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
	     Common::EnumName(mode).c_str(), static_cast<uint32_t>(flags), alignment,
	     Common::EnumName(gpu_mode).c_str(), shared_backing ? "yes" : "no", shared_reason);

	if (out_addr == 0) {
		if (consumed_reservation) {
			g_virtual_ranges->Add(in_addr, len, 0, 0, 0, VirtualRangeType::Reserved,
			                      consumed_range.name);
		}
		return NoMemory(__func__, __LINE__);
	}

	if (!g_physical_memory->Map(out_addr, direct_memory_start, len, prot, mode, gpu_mode)) {
		LOGF_COLOR(Log::Color::Red, "\t [Fail]\n");
		EXIT_IF(!g_guest_address_space->UnmapBacking(out_addr, len));
		if (consumed_reservation) {
			EXIT_IF(!g_virtual_ranges->Add(in_addr, len, 0, 0, 0, VirtualRangeType::Reserved,
			                               consumed_range.name));
		}
		return KERNEL_ERROR_EBUSY;
	}

	PhysicalMemory::AllocatedBlock mapped_block {};
	g_physical_memory->Find(direct_memory_start, false, &mapped_block);
	if (!g_virtual_ranges->Add(out_addr, len, direct_memory_start, prot, mapped_block.memory_type,
	                           VirtualRangeType::Direct, "")) {
		GpuAccessMode rollback_gpu_mode = GpuAccessMode::NoAccess;
		EXIT_IF(!g_physical_memory->Unmap(out_addr, len, &rollback_gpu_mode));
		EXIT_IF(!g_guest_address_space->UnmapBacking(out_addr, len));
		if (consumed_reservation) {
			EXIT_IF(!g_virtual_ranges->Add(in_addr, len, 0, 0, 0, VirtualRangeType::Reserved,
			                               consumed_range.name));
		}
		return KERNEL_ERROR_EBUSY;
	}

	if (fixed || consumed_reservation) {
		g_guest_placements.PlaceFixed(out_addr, len);
	} else {
		g_guest_placements.Place(out_addr, len);
	}

	residency_lock.unlock();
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

	MemoryOperationLock memory_operation_lock;

	LOGF("\t type = %d\n", type);

	auto ret = KernelMapDirectMemory(addr, len, prot, flags, direct_memory_start, alignment);
	if (ret == OK && addr != nullptr && *addr != nullptr) {
		const auto out_addr = reinterpret_cast<uint64_t>(*addr);
		g_physical_memory->SetVirtualRangeMemoryType(out_addr, len, type);
		g_virtual_ranges->SetMemoryType(out_addr, len, type);
	}

	return ret;
}

int KYTY_SYSV_ABI KernelMapNamedDirectMemory(void** addr, size_t len, int prot, int flags,
                                             int64_t direct_memory_start, size_t alignment,
                                             const char* name) {
	PRINT_NAME();

	MemoryOperationLock memory_operation_lock;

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

	MemoryOperationLock memory_operation_lock;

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

	// Existing pages remain logically owned throughout a successful replacement
	// (or its rollback). Readers must not observe the temporary Remove/Add gap or
	// a backing view halfway through replacement. GPU drains precede this lock.
	// (unmap_replace_releasing, -1, the default: on under KYTY_SPECULATE=4, off in every other mode; EXACT) the replaced
	// pages leave the host mapping right after this (or a failed replacement maps them again with the guest's own
	// protection): their watchers go either way, so restoring each watched page's protection first (a VirtualProtect a
	// run, ~10 us each while the streamer works) is skipped, as for a release. A failed replacement leaves the chunks it
	// never unmapped with the trackers' old protection and no watcher: the rollback syncs the range back first, as
	// KernelMunmap's failure does (pageManager.h's contract).
	static auto&  replace_releasing = LiveSwitch::Find("unmap_replace_releasing", -1);
	const int64_t replace_value     = replace_releasing.load(std::memory_order_relaxed);
	const bool    releasing =
	    replace_value < 0 ? ::kyty_local_speculate_mode.load(std::memory_order_relaxed) == 4 : replace_value != 0;
	UnmapGpuRange(start, size, releasing);
	std::unique_lock residency_lock(g_prt_residency_mutex);
	auto restore_chunks = [&chunks, &residency_lock, releasing, start, size]() -> bool {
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
			residency_lock.unlock();
			if (releasing) RestoreGpuRangeProtection(start, size);
			for (const auto& chunk: chunks) {
				if (IsCommittedRangeType(chunk.range.type)) {
					MapGpuRange(chunk.range.start, chunk.range.size);
				}
			}
		}
		return ok;
	};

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
			           Common::EnumName(chunk.range.type).c_str());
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

	residency_lock.unlock();
	for (const auto& chunk: chunks) {
		if (g_free_callback != nullptr && IsCommittedRangeType(chunk.range.type)) {
			g_free_callback(chunk.range.start, chunk.range.size);
		}
	}

	return true;
}

int KYTY_SYSV_ABI KernelReserveVirtualRange(void** addr, size_t len, int flags, size_t alignment) {
	PRINT_NAME();

	MemoryOperationLock memory_operation_lock;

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
			return NoMemory(__func__, __LINE__);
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
		return NoMemory(__func__, __LINE__);
	}

	if (!range_already_added &&
	    !g_virtual_ranges->Add(out_addr, len, 0, 0, 0, VirtualRangeType::Reserved, "anon")) {
		return KERNEL_ERROR_EBUSY;
	}
	if ((flags & GUEST_MAP_FIXED) != 0) {
		g_guest_placements.PlaceFixed(out_addr, len);
	} else {
		g_guest_placements.Place(out_addr, len);
	}

	*addr = reinterpret_cast<void*>(out_addr);

	LOGF("\t out_addr  = 0x%016" PRIx64 "\n", out_addr);

	return OK;
}

#if defined(KYTY_VIRTUAL_MEMORY_ALLOCATION_TESTS)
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

int KYTY_SYSV_ABI KernelVirtualQuery(const void* addr, int flags, VirtualQueryInfo* info,
                                     uint64_t info_size) {
	PRINT_NAME();

	MemoryOperationLock memory_operation_lock;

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

	MemoryOperationLock memory_operation_lock;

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

	MemoryOperationLock memory_operation_lock;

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
	MemoryOperationLock memory_operation_lock;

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
	if (fixed) {
		g_guest_placements.PlaceFixed(vaddr, mapped_size);
	} else {
		g_guest_placements.Place(vaddr, mapped_size);
	}
	MapGpuRange(vaddr, mapped_size);
	return vaddr;
}

uint64_t AllocateProgramMemory(uint64_t search_addr, uint64_t size, VirtualMemory::Mode mode,
                               const char* name) {
	return AllocateGuestRuntimeMemory(search_addr, size, mode, name, VirtualRangeType::Code, false);
}

void SetProgramMemoryProtection(uint64_t vaddr, uint64_t size, VirtualMemory::Mode mode) {
	MemoryOperationLock memory_operation_lock;

	const auto ranges = RequireGuestRuntimeMemory(vaddr, size);
	if (std::any_of(ranges.begin(), ranges.end(),
	                [](const auto& range) { return range.type != VirtualRangeType::Code; })) {
		EXIT("program-memory range is not fully mapped: addr=0x%016" PRIx64 " size=0x%016" PRIx64
		     "\n",
		     vaddr, size);
	}

	const auto host_mode = VirtualMemory::IsExecute(mode) ? VirtualMemory::Mode::ExecuteReadWrite
	                                                      : VirtualMemory::Mode::ReadWrite;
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
	MemoryOperationLock memory_operation_lock;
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
	if (!g_guest_address_space->Protect(aligned_addr, aligned_size, mode)) {
		return false;
	}
	g_virtual_ranges->Protect(aligned_addr, aligned_size, ProgramProtection(mode));
	return true;
}

bool ProtectGuestHostMemory(uint64_t vaddr, uint64_t size, VirtualMemory::Mode mode) {
	return g_guest_address_space != nullptr &&
	       g_guest_address_space->ProtectTransient(vaddr, size, mode);
}

bool FreeGuestMemory(uint64_t vaddr, uint64_t size) {
	MemoryOperationLock memory_operation_lock;

	constexpr uint64_t GuestPageSize = 0x4000;
	if (vaddr == 0 || size == 0 || size > UINT64_MAX - (GuestPageSize - 1u)) {
		return false;
	}
	const auto mapped_size = (size + GuestPageSize - 1u) & ~(GuestPageSize - 1u);
	(void)RequireGuestRuntimeMemory(vaddr, mapped_size);
	UnmapGpuRange(vaddr, mapped_size, true);
	const bool freed = FreeGuestMemoryOwner(vaddr, mapped_size);
	if (!freed) {
		RestoreGpuRangeProtection(vaddr, mapped_size);
	} else {
		g_guest_placements.RemoveWithin(vaddr, mapped_size);
	}
	return freed;
}

int KYTY_SYSV_ABI KernelMprotect(const void* addr, size_t len, int prot) {
	PRINT_NAME();

	MemoryOperationLock memory_operation_lock;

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
	// (Fresh memory: bytes the CPU may write from now on without a write watch count as written, before it can.)
	if ((prot & PROT_CPU_WRITE) != 0) FreshMemory::MarkGuestRange(aligned_addr, aligned_len);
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
	bool ok = g_guest_address_space->ProtectKeepingWatched(aligned_addr, aligned_len, mode);

	if (!ok) {
		EXIT("host memory-protection update failed: addr=0x%016" PRIx64 " size=0x%016" PRIx64
		     " prot=0x%08x\n",
		     aligned_addr, aligned_len, prot);
	}
	// A writable page the GPU tracker watches would stop reporting CPU writes.
	if (g_gpu_resources != nullptr && IsGpuAddressRange(aligned_addr, aligned_len)) {
		g_gpu_resources->ReapplyProtection(aligned_addr, aligned_len);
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

	LOGF("\t prot: %s -> %s\n", Common::EnumName(old_mode).c_str(), Common::EnumName(mode).c_str());

	return OK;
}

int KYTY_SYSV_ABI KernelMtypeprotect(const void* addr, size_t len, int type, int prot) {
	PRINT_NAME();

	MemoryOperationLock memory_operation_lock;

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

	MemoryOperationLock memory_operation_lock;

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

	// batch_map_syncs: the fixed MAP_DIRECT entries into wholly reserved, 16 KiB-aligned GPU ranges that overlap no other
	// entry, their GPU-side unmaps now in one command; their GPU-side maps gathered (MapGpuRange) and made in one at
	// the end, however the call ends.
	static auto& batch_switch = LiveSwitch::Find("batch_map_syncs", -1); // (-1: 2 under KYTY_SPECULATE=4, 0 otherwise)
	const int64_t batch_mode  = ModeFourDefault(batch_switch, 2);
	struct BatchScope {
		int ran = INT32_MAX; // (the entry the call stopped at: batch_map_syncs 2's UNMAP entries after it never ran)
		~BatchScope() {
			if (!t_batch_gpu.active) return;
			RollBackHoistedUnmaps(ran); // (their maps deferred with the others, below)
			t_batch_gpu.active = false;
			if (!t_batch_gpu.maps.empty()) GetGpuResources().MapMemoryBatch(t_batch_gpu.maps);
			HoistWatch::End();
			t_batch_gpu.hoisted.clear();
			t_batch_gpu.maps.clear();
			t_batch_gpu.unmap_entries.clear();
			t_batch_gpu.unmaps = false;
		}
	} batch_scope;
	if (batch_mode != 0 && g_gpu_resources != nullptr && num_entries >= 2 &&
	    (flags & 0x10) != 0 && !t_batch_gpu.active) {
		std::vector<std::pair<uint64_t, uint64_t>> spans; // every entry's span, for the overlap test
		spans.reserve(static_cast<size_t>(num_entries));
		for (int i = 0; i < num_entries; i++)
			if (entries[i].length != 0) spans.emplace_back(reinterpret_cast<uint64_t>(entries[i].start), entries[i].length);
		std::ranges::sort(spans);
		bool overlap = false;
		for (size_t i = 1; i < spans.size() && !overlap; i++) overlap = spans[i].first < spans[i - 1].first + spans[i - 1].second;
		if (!overlap) {
			// (2: the UNMAP entries too, whose span the virtual ranges know, as KernelMunmap checks before its GPU
			// unmap; theirs in a releasing command of their own, as KernelMunmap's is.)
			std::vector<std::pair<uint64_t, uint64_t>> unmapped;
			const bool with_unmaps = batch_mode >= 2;
			for (int i = 0; i < num_entries; i++) {
				const auto& entry = entries[i];
				const auto  start = reinterpret_cast<uint64_t>(entry.start);
				std::vector<VirtualRanges::Range> reserved;
				if (entry.operation == MAP_OP_MAP_DIRECT && start != 0 && ((start | entry.length) & 0x3fffu) == 0 &&
				    entry.length != 0 && IsGpuAddressRange(start, entry.length) &&
				    g_virtual_ranges->QuerySpan(start, entry.length, &reserved) &&
				    std::ranges::all_of(reserved, [](const auto& r) { return r.type == VirtualRangeType::Reserved; }))
					t_batch_gpu.hoisted.emplace_back(start, entry.length);
				else if (with_unmaps && entry.operation == MAP_OP_UNMAP && entry.length != 0 &&
				         UINT64_MAX - start >= entry.length && IsGpuAddressRange(start, entry.length) &&
				         g_virtual_ranges->QuerySpan(start, entry.length, &reserved)) {
					unmapped.emplace_back(start, entry.length);
					auto& hoisted_unmap = t_batch_gpu.unmap_entries.emplace_back();
					hoisted_unmap.index = i;
					hoisted_unmap.start = start;
					hoisted_unmap.size  = entry.length;
					for (const auto& r: reserved)
						if (IsCommittedRangeType(r.type)) hoisted_unmap.committed.emplace_back(r.start, r.size);
				}
			}
			if (t_batch_gpu.hoisted.size() + unmapped.size() >= 2) {
				// (Watched before the GPU unmaps are sent: a buffer or image registered over a range while they run is seen.)
				auto watched = t_batch_gpu.hoisted;
				watched.insert(watched.end(), unmapped.begin(), unmapped.end());
				HoistWatch::Begin(watched);
				if (!t_batch_gpu.hoisted.empty()) GetGpuResources().UnmapMemoryBatch(t_batch_gpu.hoisted);
				if (!unmapped.empty()) {
					GetGpuResources().UnmapMemoryBatch(unmapped, true);
					t_batch_gpu.unmaps = true;
				}
				t_batch_gpu.hoisted = std::move(watched);
				t_batch_gpu.active  = true;
			} else {
				t_batch_gpu.hoisted.clear();
				t_batch_gpu.unmap_entries.clear();
			}
		}
	}

	// KYTY_BATCH_BUSY_ONCE (live batch_busy_once, N entries per section; 0, the default in every mode: off; only with
	// KYTY_PROTECT_SERIAL): the entries' maps and unmaps in busy sections (GuestAddressSpace::BatchEntry). Ends before
	// batch_scope's GPU map command (declared after it). (Off by default: a section's busy range stays registered while
	// the loop body writes guest memory and runs PROTECT entries, so a write fault there can wait in HandleFault on a
	// region lock whose holder waits in ProtectTransient for the section to end.)
	struct BusySection {
		bool on = false;
		~BusySection() {
			if (on) g_guest_address_space->BatchSectionEnd();
		}
	} busy_section;
	static auto& per_switch = LiveSwitch::Find("batch_busy_once", 0);
	if (const auto per = per_switch.load(std::memory_order_relaxed);
	    per > 0 && num_entries >= 2 && g_guest_address_space != nullptr && GuestAddressSpace::BatchSectionsAllowed()) {
		const auto per_section = std::min<int64_t>(per, 1 << 30);
		g_guest_address_space->BatchSectionBegin(static_cast<uint32_t>(per_section));
		busy_section.on = true;
	}

	int processed = 0;

	for (int i = 0; i < num_entries; i++, processed++) {
		auto* entry = &entries[i];

		LOGF("\t [%d] start = %p, offset = 0x%016" PRIx64 ", length = 0x%016" PRIx64
		     ", prot = 0x%02" PRIx32 ", type = 0x%02" PRIx32 ", op = %d\n",
		     i, entry->start, entry->offset, entry->length,
		     static_cast<uint32_t>(entry->protection), static_cast<uint32_t>(entry->type),
		     entry->operation);

		if (entry->length == 0 || entry->operation < MAP_OP_MAP_DIRECT ||
		    entry->operation > MAP_OP_TYPE_PROTECT) {
			break;
		}

		int result = OK;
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
			batch_scope.ran = i;
			if (num_entries_out != nullptr) {
				*num_entries_out = processed;
			}
			return result;
		}
	}
	batch_scope.ran = processed; // (an entry that stopped the loop: those after it never ran)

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

static bool IsPowerOfTwo(uint64_t value) {
	return value != 0 && (value & (value - 1u)) == 0;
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

	MemoryOperationLock memory_operation_lock;

	constexpr uint64_t POOL_PAGE_SIZE = 0x10000;
	if (search_start < 0 || search_end <= search_start || len == 0 ||
	    (len & (POOL_PAGE_SIZE - 1u)) != 0 || phys_addr_out == nullptr ||
	    (alignment != 0 &&
	     (!IsPowerOfTwo(alignment) || (alignment & (POOL_PAGE_SIZE - 1u)) != 0))) {
		return KERNEL_ERROR_EINVAL;
	}
	if (static_cast<uint64_t>(search_end - search_start) < len) {
		return NoMemory(__func__, __LINE__);
	}

	const auto effective_alignment = (alignment != 0 ? alignment : POOL_PAGE_SIZE);
	uint64_t   phys_addr           = 0;
	if (!g_physical_memory->Alloc(static_cast<uint64_t>(search_start),
	                              static_cast<uint64_t>(search_end), len, effective_alignment,
	                              &phys_addr, 0, true)) {
		return NoMemory(__func__, __LINE__);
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

	MemoryOperationLock memory_operation_lock;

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
	    (!IsPowerOfTwo(alignment) || !IsAligned(alignment, POOL_RESERVE_ALIGNMENT))) {
		return KERNEL_ERROR_EINVAL;
	}

	void*      out_addr          = addr_in;
	const auto reserve_alignment = (alignment != 0 ? alignment : POOL_RESERVE_ALIGNMENT);
	const int  ret = KernelReserveVirtualRange(&out_addr, len, flags, reserve_alignment);
	if (ret == OK) {
		// Retagging a valid reservation also removes and re-adds its logical span.
		// KernelReserveVirtualRange has already completed any required GPU drain.
		std::lock_guard residency_lock(g_prt_residency_mutex);
		const auto           out_vaddr = reinterpret_cast<uint64_t>(out_addr);
		VirtualRanges::Range reserved_range {};
		if (!g_virtual_ranges->Query(out_vaddr, 0, &reserved_range) ||
		    reserved_range.start != out_vaddr || reserved_range.size != len ||
		    !IsReservedRangeType(reserved_range.type)) {
			return KERNEL_ERROR_EBUSY;
		}
		g_virtual_ranges->Remove(out_vaddr, len);
		if (!g_virtual_ranges->Add(out_vaddr, len, 0, 0, 0, VirtualRangeType::PoolReserved,
		                           reserved_range.name)) {
			g_virtual_ranges->Add(out_vaddr, len, reserved_range.offset, reserved_range.protection,
			                      reserved_range.memory_type, reserved_range.type,
			                      reserved_range.name);
			return KERNEL_ERROR_EBUSY;
		}
		*addr_out = out_addr;
		LOGF("\t out_addr  = 0x%016" PRIx64 "\n", reinterpret_cast<uint64_t>(out_addr));
	}

	return ret;
}

int KYTY_SYSV_ABI KernelMemoryPoolCommit(void* addr, size_t len, int type, int prot, int flags) {
	PRINT_NAME();

	MemoryOperationLock memory_operation_lock;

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
	    old_range.type != VirtualRangeType::PoolReserved) {
		return KERNEL_ERROR_EACCES;
	}

	std::unique_lock residency_lock(g_prt_residency_mutex);
	if (!g_virtual_ranges->ConsumeReserved(vaddr, len, VirtualRangeType::PoolReserved)) {
		return KERNEL_ERROR_EACCES;
	}

	std::vector<PooledMemory::Mapping> mappings;
	if (!g_pooled_memory->Allocate(vaddr, len, gpu_mode, &mappings)) {
		g_virtual_ranges->Add(vaddr, len, 0, 0, 0, VirtualRangeType::PoolReserved, old_range.name);
		return NoMemory(__func__, __LINE__);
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
		g_virtual_ranges->Add(vaddr, len, 0, 0, 0, VirtualRangeType::PoolReserved, old_range.name);
	};

	for (const auto& mapping: mappings) {
		auto       failure_reason = GuestBackingStore::FailureReason::None;
		const bool ok = g_guest_address_space->MapBacking(mapping.vaddr, mapping.size,
		                                                  mapping.phys_addr, mode, &failure_reason);
		if (!ok) {
			LOGF_COLOR(Log::Color::Red, "\t pool backing map failed: %s\n",
			           GuestBackingStore::GetFailureReasonName(failure_reason));
			rollback();
			return NoMemory(__func__, __LINE__);
		}
		mapped.push_back(mapping);
	}

	if (!g_virtual_ranges->Add(vaddr, len, 0, prot, type, VirtualRangeType::Pooled,
	                           old_range.name)) {
		rollback();
		return KERNEL_ERROR_EBUSY;
	}
	residency_lock.unlock();

	MapGpuRange(vaddr, len);

	if (g_alloc_callback != nullptr) {
		g_alloc_callback(vaddr, len);
	}

	g_memory_pool_committed.fetch_add(len, std::memory_order_relaxed);

	return OK;
}

static int DecommitPoolRange(uint64_t vaddr, size_t len, const VirtualRanges::Range& old_range);

static int DecommitMemoryPoolRange(uint64_t vaddr, size_t len) {
	// The virtual ranges it spans, one after the other (as UnmapMemoryRange: not a call level each).
	for (;;) {
		VirtualRanges::Range old_range {};
		if (!g_virtual_ranges->Query(vaddr, 0, &old_range)) {
			return KERNEL_ERROR_EACCES;
		}
		const auto chunk_len = std::min<uint64_t>(len, old_range.size - (vaddr - old_range.start));
		if (chunk_len == 0) {
			return KERNEL_ERROR_EINVAL;
		}
		// (A reserved part has nothing committed.)
		if (old_range.type != VirtualRangeType::PoolReserved) {
			if (old_range.type != VirtualRangeType::Pooled) {
				return KERNEL_ERROR_EACCES;
			}
			if (const int ret = DecommitPoolRange(vaddr, chunk_len, old_range); ret != OK) {
				return ret;
			}
		}
		if (chunk_len == len) {
			return OK;
		}
		vaddr += chunk_len;
		len -= chunk_len;
	}
}

// [vaddr, vaddr + len) of one pooled virtual range.
static int DecommitPoolRange(uint64_t vaddr, size_t len, const VirtualRanges::Range& old_range) {
	std::vector<PooledMemory::Mapping> mappings;
	if (!g_pooled_memory->Query(vaddr, len, &mappings)) {
		return KERNEL_ERROR_EACCES;
	}

	VirtualMemory::Mode mode        = VirtualMemory::Mode::NoAccess;
	GpuAccessMode       decoded_gpu = GpuAccessMode::NoAccess;
	if (!DecodeMemoryProtection(old_range.protection, &mode, &decoded_gpu)) {
		return KERNEL_ERROR_EACCES;
	}
	// KernelMemoryPoolDecommit already drained GPU work before entering here.
	std::unique_lock residency_lock(g_prt_residency_mutex);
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
	residency_lock.unlock();

	if (g_free_callback != nullptr) {
		g_free_callback(vaddr, len);
	}

	MemoryPoolSubtractCommitted(len);
	return OK;
}

int KYTY_SYSV_ABI KernelMemoryPoolDecommit(void* addr, size_t len, int flags) {
	PRINT_NAME();

	MemoryOperationLock memory_operation_lock;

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

	UnmapGpuRange(vaddr, len, true);
	const int result = DecommitMemoryPoolRange(vaddr, len);
	if (result != OK) {
		RestoreGpuRangeProtection(vaddr, len);
	}
	return result;
}

int KYTY_SYSV_ABI KernelMemoryPoolBatch(const KernelMemoryPoolBatchEntry* entries, int num_entries,
                                        int* num_entries_out, int flags) {
	PRINT_NAME();

	MemoryOperationLock memory_operation_lock;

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

	MemoryOperationLock memory_operation_lock;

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


// Traído de todojuegos67-bot/kytyps5 (GPL-2)
bool NativeGuardedRead(void* destination, const void* guest, uint64_t size) {
	if (size == 0) return true;
	if (destination == nullptr || guest == nullptr) return false;
	return Common::GuardedCopy(destination, guest, size) == 0;
}

bool NativeMemoryEnabled() {
	return false;
}

bool NativeOffloadWrite(uint64_t /*vaddr*/, const void* /*data*/, uint64_t /*size*/) {
	return false;
}

} // namespace Libs::LibKernel::Memory
