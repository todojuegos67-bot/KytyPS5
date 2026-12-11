#ifndef EMULATOR_SRC_GRAPHICS_HOST_GPU_PAGEMANAGER_H_
#define EMULATOR_SRC_GRAPHICS_HOST_GPU_PAGEMANAGER_H_

#include "common/common.h"
#include "common/virtualMemory.h"
#include "graphics/host_gpu/regionDefinitions.h"

#include <atomic>
#include <memory>
#include <vector>

namespace Libs::Graphics {

enum class PageFaultAccess { Read, Write, Execute, Unknown };

class PageManager final {
public:
	PageManager();
	// The owner must stop all PageManager callers before destruction.
	~PageManager();

	KYTY_CLASS_NO_COPY(PageManager);

	[[nodiscard]] uint64_t GetPageSize() const;
	// A hint only: callers must still check exact GPU ownership before reading
	// a backing alias. A missing hint retains the normal faulting guest load.
	[[nodiscard]] bool HasReadWatchers(uint64_t vaddr, uint64_t size) const noexcept;
	// HasReadWatchers' filter, for callers that test it inline: bit g of word g / 64 is clear when no page of the
	// 64 KiB granule g (of the tracker's address space) has read watchers.
	static constexpr uint64_t                   READ_GRANULE_BITS = 16;
	[[nodiscard]] const std::atomic<uint64_t>* ReadGranules() const noexcept;

	// Restores the watchers' protection after the host protection of watched pages was
	// changed behind the tracker's back (a guest mprotect). Unwatched pages keep theirs.
	void ReapplyProtection(uint64_t vaddr, uint64_t size);

	// KYTY_ASYNC_REPROTECT: while a sink is set on this thread, adding write watchers
	// updates the page state but records the address ranges instead of changing the host
	// protection; ReapplyProtection of those ranges applies the current state later.
	struct DeferredRange {
		uint64_t address = 0, size = 0;
	};
	static void SetDeferredWriteProtectSink(std::vector<DeferredRange>* sink) noexcept;
	// KYTY_SPEC_PROTECT_ASYNC (live spec_protect_async; KYTY_SPECULATE=4 only): the calling thread (the GPU thread,
	// deferring its read protections and keeping their per-page marks) may hand an upload of a buffer GPU work writes its
	// write protection as KYTY_ASYNC_REPROTECT hands a read-only one's (MemoryTracker::ForEachUploadRange); the job is
	// ReapplyWrittenProtection: ReapplyProtection, except that a page whose no access the GPU thread still holds pending
	// gets its write watchers' protection (read-only), the no access left to that flush.
	// `jobs`: the queued jobs this call does (NoteWrittenArmQueued counts each as it is pushed; merged ones together).
	[[nodiscard]] static bool WrittenArmAsync() noexcept;
	static void               NoteWrittenArmQueued() noexcept;
	void                      ReapplyWrittenProtection(uint64_t vaddr, uint64_t size, uint32_t jobs);

	// Sets every page of the range to its watchers' current protection (writable when none).
	void SyncProtection(uint64_t vaddr, uint64_t size);

	// The runs of pages of [vaddr, vaddr + size) a watcher holds, with their watchers' protection (the other pages left
	// out), by the pages' state read without their regions' locks: for a caller holding the guest address-space lock,
	// which every protection change of the trackers waits for, so that one made meanwhile is applied after the caller's.
	struct WatchedRun {
		uint64_t                    address = 0, size = 0;
		Common::VirtualMemory::Mode mode    = Common::VirtualMemory::Mode::NoAccess;
	};
	void WatchedRuns(uint64_t vaddr, uint64_t size, std::vector<WatchedRun>* runs) const;

	// While set on this thread, watchers released inside [begin, end) update the page state
	// without making the pages writable on the host: the range is about to be unmapped, which
	// drops its protection anyway (a texture pool made of 64 KiB mappings cost one VirtualProtect
	// per mapping for each image the unmap deleted). Protections are still applied: a skipped one
	// would leave a watched page writable and writes to it unseen. If the unmap fails, the caller
	// syncs the range (SyncProtection). end == 0 clears it.
	static void SetUnmappingRange(uint64_t begin, uint64_t end) noexcept;
	// While set on this thread (the GPU thread), the read protection of pages GPU work will write (no access) waits,
	// with the others pending, for FlushDeferredProtection or for another protection of its pages (which comes after
	// it): a range next to a pending one extends it (consecutive dispatches writing adjacent ranges made a
	// VirtualProtect call each, ~110 a frame at 1-1; a write protection between two of them, or another buffer's
	// range, ended the one range pending before). The work runs on the GPU and the guest can learn that it ran only
	// after a submission, a label or a guest command of the GPU thread: it flushes before each of them.
	static void DeferReadProtection(bool on) noexcept;
	static void FlushDeferredProtection() noexcept;
	// KYTY_SPEC_PROTECT_ASYNC (live spec_protect_async; KYTY_SPECULATE=4 only): as FlushDeferredProtection, at a
	// submission (CommandScheduler::SubmitBuffers, before it takes its upload sequence): the pending no-access ranges
	// handed to the upload worker, each a job `push` queues there, instead of applied here. Each is applied once, by the
	// job or by the GPU thread's next other flush (FlushDeferredProtection, DeferReadProtection(false)), whichever comes
	// first; the job ends only once it is applied. True: some were handed (the caller wakes the worker). Off, or no worker
	// (`push` null): FlushDeferredProtection's work.
	using HandPush = void (*)(void (*call)(void*, uint64_t, uint64_t), void* context, uint64_t vaddr, uint64_t size);
	static bool FlushDeferredProtectionAtSubmit(HandPush push) noexcept;
	// The calling thread's deferred read protections over [vaddr, vaddr + size) applied now (the
	// texture offload's hold in force at once); the others stay pending.
	static void FlushDeferredProtection(uint64_t vaddr, uint64_t size) noexcept;
	// Moves with each flush of the calling thread's deferred read protections: on the GPU thread, before each point at
	// which the guest can learn that work it submitted ran (above). Until then the guest writes no memory that work
	// reads: guest memory the GPU thread's translation reads twice in one epoch was not changed by the guest in
	// between, unless the guest raced its own GPU work. A game thread's own serve of GPU results (S299,
	// KYTY_SELF_SERVE) is such a point too: SelfServeObserved, before the serve gives its pages back, moves every
	// thread's epoch (a count added to it).
	[[nodiscard]] static uint64_t ObservationEpoch() noexcept;
	static void                   SelfServeObserved() noexcept;
	// S299 (KYTY_SELF_SERVE) guard 2: game threads' serves (BufferCache::SelfServe), armed by the GPU thread between
	// packets. A serve gives GPU-written pages back on its own thread: their read watcher goes, under the page's region
	// lock, while this thread may still hold a no access for them pending (DeferReadProtection), which its flush would
	// apply after the give-back, unchecked, leaving a page the GPU no longer owns without access. Armed, the GPU thread
	// applies each pending no access page by page under the region's lock, only where the page's state still gives it
	// (as a handed range's job does). SelfServeArm (the GPU thread, between packets, never inside a buffer lookup): on or
	// off as asked, a full flush first; off waits while a serve is inside (it stays armed, tried again at the next call).
	// SelfServeEnter / SelfServeLeave (a game thread): around a serve, which goes ahead only when Enter returns true.
	static void SelfServeArm(bool on) noexcept;
	[[nodiscard]] static bool SelfServeArmed() noexcept;
	[[nodiscard]] static bool SelfServeEnter() noexcept;
	static void               SelfServeLeave() noexcept;
	// A write fault on a page no watcher holds: its host protection is not the trackers'. Gives
	// the page the guest's own protection back (writable if the guest's is) and returns true;
	// false when the page is watched. Checked and changed under the page's lock, so a watcher
	// protecting the page meanwhile is not undone.
	[[nodiscard]] bool RestoreIfUnwatched(uint64_t vaddr) noexcept;
	// The page's protection as its watchers have it, or the guest's own when none holds it, under the page's lock
	// (KYTY_READ_GUARD: a guard armed again after its fault may outlive a change another thread made meanwhile).
	void SettleProtection(uint64_t vaddr) noexcept;
	// From the first to the end of the last page of [vaddr, vaddr + size) a watcher holds (its host protection is the
	// trackers'), by the pages' state: no system call. False when no page of the range has one.
	[[nodiscard]] bool WatchedSpan(uint64_t vaddr, uint64_t size, uint64_t* first, uint64_t* end) const noexcept;

	template <bool track>
	void UpdatePageWatchers(uint64_t vaddr, uint64_t size);
	// The texture offload's hold on whole pages (texture-offload.h): no access while it lasts, a
	// count of its own beside the watchers (the memory tracker's read watcher of a page GPU work
	// wrote stays its own); reads of them fault (HasReadWatchers). `reapply` (a release): the
	// offload changed the pages' host protection (a touch made them readable), so every page gets
	// its protection again, the ones whose protection the release does not change too.
	template <bool track, bool reapply = false>
	void UpdateReadWatchers(uint64_t vaddr, uint64_t size);
	template <bool track, bool is_read = false>
	void UpdatePageWatchersForRegion(uint64_t base_addr, RegionBits& mask);

private:
	struct Impl;
	std::unique_ptr<Impl> m_impl;
};

} // namespace Libs::Graphics

#endif // EMULATOR_SRC_GRAPHICS_HOST_GPU_PAGEMANAGER_H_
