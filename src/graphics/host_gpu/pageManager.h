#ifndef EMULATOR_SRC_GRAPHICS_HOST_GPU_PAGEMANAGER_H_
#define EMULATOR_SRC_GRAPHICS_HOST_GPU_PAGEMANAGER_H_

#include "common/common.h"
#include "common/virtualMemory.h"
#include "graphics/host_gpu/regionDefinitions.h"

#include <atomic>
#include <cstddef>
#include <memory>
#include <utility>
#include <vector>

namespace Libs::Graphics {

// KYTY_PROTECT_STATS=1 (or KYTY_FPS_LOG's diagnostics), [fault-census] (v445m, counters only):
// every access violation on guest memory that reaches the tracker (PageManager::ResolveStale, the
// first step of the fault handler) is counted by page, guest thread, read or write, and what the
// tracker held for the page at that moment (GPU-dirty: read-watched; CPU-clean: write-watched).
// The handler writes a fixed table of atomics only. The report (every 5 s, on the GPU thread)
// prints the totals and the ten heaviest entries, each with the buffer that owns the page now.
namespace FaultCensus {
[[nodiscard]] bool Enabled() noexcept;
// Writes what owns the guest page at `address` into `out` (the buffer cache's answer).
using Describe = void (*)(void* context, uint64_t address, char* out, size_t size);
void Report(void* context, Describe describe);
} // namespace FaultCensus

enum class PageFaultAccess { Read, Write, Execute, Unknown };

enum class ProtectDrainReason : uint8_t {
	Submit,
	ReadbackSubmit,
	Fault,
	GuestWrite,
	GuestSignal,
	Mapping,
	ToggleOff,
	SynchronousProtection,
	Count
};

// Waits until the helper has applied every queued protection request. Calls are cheap when the
// helper has not been started or there is nothing queued.
void DrainProtectionHelper(ProtectDrainReason reason) noexcept;

// KYTY_FPS_LOG diagnostics: the caller a protection change is attributed to ([page-protect]).
inline thread_local const char* t_protect_reason = nullptr;
struct ProtectReasonScope {
	const char* previous;
	explicit ProtectReasonScope(const char* reason) noexcept: previous(t_protect_reason) {
		t_protect_reason = reason;
	}
	~ProtectReasonScope() { t_protect_reason = previous; }
	ProtectReasonScope(const ProtectReasonScope&)            = delete;
	ProtectReasonScope& operator=(const ProtectReasonScope&) = delete;
};

// KYTY_LAZY_READ_RELEASE=1: a page whose last read watcher goes away on this thread while the flag
// is set (the GPU write bitmap releasing pages a written binding marked but the GPU did not write)
// keeps its no-access protection, "stale", instead of going back to read-only. The same pages are
// marked again by the next frame's binding, which then needs no protection change either: in the
// sewer that pair was ~80 ms of the GPU thread a second. A CPU access to a stale page faults once
// and gets the protection the counts ask for (ResolveStale, first thing in the fault handler).
bool LazyReadReleaseEnabled() noexcept;
inline thread_local bool t_lazy_read_release = false;
struct LazyReadReleaseScope {
	bool previous;
	LazyReadReleaseScope() noexcept: previous(t_lazy_read_release) { t_lazy_read_release = true; }
	~LazyReadReleaseScope() { t_lazy_read_release = previous; }
	LazyReadReleaseScope(const LazyReadReleaseScope&)            = delete;
	LazyReadReleaseScope& operator=(const LazyReadReleaseScope&) = delete;
};

// [page-protect] stats: the line of the tracker call behind a protection change (0: none).
inline thread_local uint32_t t_protect_line = 0;
struct ProtectLineScope {
	uint32_t previous;
	explicit ProtectLineScope(uint32_t line) noexcept: previous(t_protect_line) { t_protect_line = line; }
	~ProtectLineScope() { t_protect_line = previous; }
	ProtectLineScope(const ProtectLineScope&)            = delete;
	ProtectLineScope& operator=(const ProtectLineScope&) = delete;
};

class PageManager final {
public:
	PageManager();
	// The owner must stop all PageManager callers before destruction.
	~PageManager();

	KYTY_CLASS_NO_COPY(PageManager);

	[[nodiscard]] uint64_t GetPageSize() const;

	// ---- wolv-weave-b pieza (c) (KYTY_WEAVE): lecturas vigiladas. Adaptado de DevList1454/KytyPS5 (weave-base
	// 7bc1a47b2, PageManager: HasReadWatchers, ReadGranules, WatchedRuns, WatchedSpan, Reapply/Sync/SettleProtection),
	// GPL-2, sobre el estado de Wolverine (readWatchMirror.h). The mirror exists only when KYTY_WEAVE was on when this
	// tracker was made (MirrorOn); without it every answer below is the conservative one and nothing is maintained.
	// "Owned": a page whose guest bytes are not current (a read watcher: GPU-written, or tex-offload's hold; or
	// buf-single's offload bit). A weave thread reads such a page only through the GPU thread.
	[[nodiscard]] bool MirrorOn() const noexcept;
	// Some page of the range owned (a hint; without the mirror: true).
	[[nodiscard]] bool HasReadWatchers(uint64_t vaddr, uint64_t size) const noexcept;
	// HasReadWatchers' filter, for callers that test it inline: bit g of word g / 64 is clear when no page of the
	// 64 KiB granule g is owned. Without the mirror: every bit set (one 32 MiB table, made at the first call).
	static constexpr uint64_t                  READ_GRANULE_BITS = 16;
	[[nodiscard]] const std::atomic<uint64_t>* ReadGranules() const noexcept;
	// A watched read (seqlock over the range's regions): BeginWatchedRead false = owned or changing, do not read; after
	// the copy, EndWatchedRead false = some page of the range changed state meanwhile, the copy is not to be used.
	[[nodiscard]] bool BeginWatchedRead(uint64_t vaddr, uint64_t size, uint64_t* stamp) const noexcept;
	[[nodiscard]] bool EndWatchedRead(uint64_t vaddr, uint64_t size, uint64_t stamp) const noexcept;
	// The runs of pages of [vaddr, vaddr + size) a watcher holds, with their protection (the other pages left out), from
	// the mirror without the regions' locks: for a caller holding the guest address-space lock (a region's lock holder
	// may wait for it in its protection call). False (runs untouched) without the mirror.
	struct WatchedRun {
		uint64_t                    address = 0, size = 0;
		Common::VirtualMemory::Mode mode    = Common::VirtualMemory::Mode::NoAccess;
	};
	[[nodiscard]] bool WatchedRuns(uint64_t vaddr, uint64_t size, std::vector<WatchedRun>* runs) const;
	// From the first to the end of the last page of the range the trackers protect (by the pages' state, under each
	// region's lock: no system call). False when none.
	[[nodiscard]] bool WatchedSpan(uint64_t vaddr, uint64_t size, uint64_t* first, uint64_t* end) const noexcept;
	// The watched pages' protection applied again (ResyncHostProtection).
	void ReapplyProtection(uint64_t vaddr, uint64_t size);
	// Every page of the range set to its state's protection, the unwatched ones to the guest's own.
	void SyncProtection(uint64_t vaddr, uint64_t size);
	// The page's protection as its state has it (the guest's own when unwatched), under its region's lock.
	void SettleProtection(uint64_t vaddr) noexcept;

	template <bool track>
	void UpdatePageWatchers(uint64_t vaddr, uint64_t size);
	template <bool track, bool is_read = false>
	void UpdatePageWatchersForRegion(uint64_t base_addr, RegionBits& mask);

	// [tex-offload] (cache/texOffload.h): access watchers (no access) over whole pages, as the GPU-written
	// tracking uses them; one host protection change per run of pages (queued to the protection helper).
	template <bool track>
	void UpdateAccessWatchers(uint64_t vaddr, uint64_t size);
	// [buf-single] (cache/bufSingle.h): no access while set, apart from the watcher counts (a page the tracker
	// read-watches for GPU-written bytes can be offloaded too, and the other way round).
	template <bool track>
	void UpdateOffloadWatchers(uint64_t vaddr, uint64_t size);

	// Whether the page holding vaddr is read-protected for tracking. Unlocked: a hint that can
	// be stale by the time the caller acts on it.
	[[nodiscard]] bool IsReadWatched(uint64_t vaddr) const noexcept;

	// The host protection of [vaddr, vaddr + size) was replaced behind the tracker (a view mapped
	// again with its own access by a partial unmap, a guest mprotect that allows writes): the
	// watched pages get the protection their counts ask for again, so CPU writes to them fault
	// (and reach the GPU) once more. Unwatched pages keep what they were given. Any thread,
	// outside the guest address-space lock.
	void ResyncHostProtection(uint64_t vaddr, uint64_t size);

	// Fault handler, before anything else: resolves LazyReadRelease pages and retries spurious
	// faults whose current tracker permission already allows the access.
	[[nodiscard]] bool ResolveStale(uint64_t vaddr, PageFaultAccess access) noexcept;
	// The range is about to be unmapped: its stale pages get their real protection first.
	void ForgetStale(uint64_t vaddr, uint64_t size) noexcept;
	// A guest mapping or permission change makes any delayed-release fault marker obsolete.
	void ForgetProtectionFaults(uint64_t vaddr, uint64_t size) noexcept;

	// KYTY_NATIVE_MEMORY (kernel/memoryAddressSpace.inc, NativeMem): [vaddr, vaddr + size) is (on) or
	// stops being (off) private write-watched guest memory. The tracker regions wholly inside it leave
	// their CPU-clean pages writable: no read-only protection, no write fault (VERIFY: kept).
	static void SetNativeRange(uint64_t vaddr, uint64_t size, bool on) noexcept;
	// KYTY_NATIVE_MEMORY, the GPU thread at each submission slice: the CPU-clean pages of native
	// regions the game wrote since the last sweep (GetWriteWatch + reset), as runs of whole pages,
	// for the caches to invalidate (as their write faults did). VERIFY: nothing is returned; the
	// sweep checks that the write watch saw every page a write fault saw (NoteVerifyWriteFault).
	void SweepNativeWrites(std::vector<std::pair<uint64_t, uint64_t>>* runs);
	// KYTY_NATIVE_MEMORY_VERIFY / stats: a CPU write fault on a tracked page (RenderContext::HandleFault).
	void NoteWriteFault(uint64_t vaddr) noexcept;

private:
	struct Impl;
	std::unique_ptr<Impl> m_impl;
};

} // namespace Libs::Graphics

#endif // EMULATOR_SRC_GRAPHICS_HOST_GPU_PAGEMANAGER_H_
