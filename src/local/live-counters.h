#pragma once
// Local diagnostic event counters (printed per frame by the live `measure` command).
// Relaxed increments from any thread.

#include <atomic>
#include <cstdint>
#include <cstdlib>

extern "C" {
extern volatile std::atomic_uint32_t kyty_local_speculate_mode; // KYTY_SPECULATE (graphics/guest_gpu/speculation.cpp)
}

namespace LiveCounters {

enum Id : uint32_t {
	WindowFault,        // guest write faults served by the CPU write window
	WindowPages,        // pages those windows made writable
	WriteFault,         // other guest write faults (buffer/texture invalidation)
	ReadFault,          // guest read faults (GPU-modified pages)
	Reprotect,          // region CPU-tracking re-arms that changed page state
	ReprotectPages,     // pages re-armed
	Unprotect,          // region CPU-tracking releases that changed page state
	UnprotectPages,     // pages released
	ProtectCalls,       // address-space protection changes (mprotect)
	ProtectCallsRender, // ... issued by the render thread
	UploadCopies,       // buffer upload copies
	UploadBytes,        // buffer upload bytes
	SyncDownloads,      // synchronous GPU downloads for guest access
	AsyncReadbacks,     // asynchronous guest readbacks started
	ReadbackDetaches,   // pending guest readbacks detached by a GPU write
	ReadbackEvictions,  // readbacks that waited for the oldest pending slot
	DispatchAfterDispatch, // dispatches whose previous draw/dispatch was a dispatch
	DispatchSameShader,    // ... of the same compute shader
	Pm4Suspends,           // PM4 executions suspended (WAIT_REG_MEM and similar)
	SubmissionRequeues,    // submissions put back blocked
	GuestCommands,         // host commands run for guest threads (SendCommand)
	RenderReadFaults,      // read faults taken by the render thread itself
	SrtWatchedReads,       // SRT word reads on watched (GPU-owned neighbour) pages
	Submissions,           // submissions processed (slices)
	BufferRegistrations,   // buffer cache registrations and unregistrations
	BdaRebuilds,           // BDA region list rebuilds (mapping or registration changed)
	RegionSyncs,           // BDA region requests that re-synchronized their buffers
	RegionSkips,           // ... proven unchanged by their epochs
	BdaFullSyncs,          // unbounded BDA preparations (every region)
	BdaRangeCalls,         // bounded BDA preparations
	BdaRanges,             // ... their ranges
	BdaRangeMiB,           // ... their total size in MiB
	ProtectCallsGfx,       // protection changes by the render thread inside the graphics queue
	SyncReadsGuest,        // synchronous GPU reads for guest accesses (no asynchronous readback)
	SyncReadsRender,       // ... for the render thread's own reads (indirect arguments, SRT words)
	RbRejectSize,          // guest readbacks refused: larger than a window
	RbRejectBacking,       // ... unmapped or aliased backing
	RbRejectImage,         // ... an image overlaps the window
	RbRejectCapacity,      // ... more than the download capacity
	RbQueueDone,           // guest readbacks on the copy engine: no GPU write of the bytes in flight
	IndirectTables,        // indirect register tables / command buffers synchronized before parsing
	DirectDraws,           // prepared draws recorded directly (not as a recording packet)
	MeshDraws,             // ... of them, mesh-shader draws
	BackingReadBytes,      // bytes of backing reads of 64 KiB and more (texture and buffer initialization)
	BackingReadUs,         // ... their copy time in microseconds (page faults of the backing view)
	XprTries,              // native XPR lookups (NativeXprTry)
	XprHits,               // ... emitted natively
	XprMissKey,            // ... no record for the draw's key
	XprMissState,          // ... no captured draw state / pipeline for the state key
	XprMissTarget,         // ... a target image changed or is also sampled
	XprMissValidate,       // ... the record's words or resources failed validation (record dropped)
	XprStores,             // records stored after a normal-path draw
	Vblanks,               // video-out vblanks signalled (present thread)
	AsyncImageBytes,       // image staging bytes copied by the upload worker (KYTY_ASYNC_UPLOAD=2)
	BackingLockWaits,      // render-thread waits for the guest backing store mutex
	BackingLockWaitUs,     // ... their time in microseconds
	BackingHoldZeroUs,     // backing store mutex held to zero new allocations (any thread), microseconds
	BackingHoldWriteUs,    // ... held for backing writes (GPU readback results)
	BackingHoldMapUs,      // ... held for mapping changes
	UnmapFinishes,         // guest unmaps that waited for a download of an image over the range (GpuResourceManager::UnmapMemory)
	UnmapFinishUs,         // ... their wait in microseconds
	PartialDirtyFaults,    // CPU writes into large images recorded as dirty ranges (KYTY_PARTIAL_IMAGE_DIRTY)
	PartialUploads,        // ... refreshes that uploaded only the dirty subresources
	PartialUploadBytes,    // ... guest bytes those refreshes staged
	PartialFallbacks,      // ... refreshes that fell back to the whole image
	PartialUnmaps,         // unmaps inside a large image that kept it (only the unmapped span dirty)
	StaleProtectRepairs,   // write faults on unwatched pages given the guest's protection back
	ReadbackParts,         // GPU-modified ranges a finished guest readback subtracted
	GpuRangeEntries,       // entries of the GPU-modified range set, summed at each finished readback
	TextureUnmaps,         // TextureCache::UnmapMemory calls
	TextureUnmapUs,        // ... their time in microseconds
	TextureUnmapDeletes,   // ... images they deleted
	FullUploads,           // whole-image uploads (InitializeImage)
	FullUploadBytes,       // ... their guest bytes
	AsyncPipelines,        // pipelines handed to the compile workers (KYTY_ASYNC_XPR_PIPELINES)
	XprStorePending,       // native XPR stores skipped while their pipeline variant compiles
	DispatchKeyNew,        // dispatches whose (shader, user data, groups) last frame did not dispatch (KYTY_DISPATCH_KEYS)
	DispatchKeySame,       // ... repeated from last frame with the same materialized resources
	DispatchKeyChanged,    // ... repeated with other resources
	DrawKeyNew,            // KYTY_DISPATCH_KEYS: a DrawIndex object key (native XPR key) not drawn last frame
	DrawKeySame,           // ... drawn last frame too
	XprDirectTries,        // native records tried for a direct indexed draw (DRAW_INDEX_2 / _OFFSET_2)
	XprDirectHits,         // ... emitted from the record
	XprStored,             // native records inserted by a store
	XprRefuseProgram,      // stores refused: stage layout, DMA/GDS or written resources
	XprRefuseReads,        // ... the SRT read log (alignment, span or total size)
	XprRefuseBind,         // ... resource binding for the record's set
	XprRefuseDraw,         // store requests the normal path did not store (mesh, non-indexed, vertex buffers)
	XprRelocated,          // uses of relocatable native records (KYTY_NATIVE_XPR_RELOCATE)
	XprRelocatedStored,    // ... relocated records stored
	DepthOverlaps,         // images recreated between depth and colour use (ResolveDepthOverlap)
	DepthOverlapBytes,     // ... their guest bytes
	XprMissBlocked,        // native record misses (xpr_miss_key) of a pair that never stores (blocked, unstorable)
	XprMissRefused,        // ... of a relocated key whose store was refused lately
	XprMissUnseen,         // ... of a key no earlier frame drew (no store yet)
	XprMissBudget,         // native record store requests past the frame's budget (KYTY_NATIVE_XPR_STORE_BUDGET)
	ReadbackRegions,       // copy regions of the guest readbacks started (their parts' envelopes merged)
	TableDraws,            // draws the table path emitted (src/local/table-xpr.inc)
	TableEvaluations,      // table image sets made (T#/S# words not seen in the last second)
	TableStores,           // normal-path draws the table path asked to store
	TableContinued,        // ... of them drawn as a clean continuation of the previous one (TableContinue)
	TableStoreVariant,     // table store requests for a pair or draw state not compiled yet
	TableStoreTargets,     // ... for a draw state whose targets changed
	TableRefusedSets,      // table draws whose image set is refused (another specialization, a target image)
	TableDispatches,       // dispatches the table path emitted
	TableRegistered,       // table draws and dispatches left to the normal path: a buffer lookup registered a buffer
	RenderPasses,          // render passes begun (CommandBuffer::BeginRendering)
	WriteBackSkips,        // bytes of GPU write-backs not written: their pages were CPU-owned (BufferCache::WriteBackGpuOwned)
	BackingWriteWaits,     // render-thread waits for the backing store's data mutex to write (backing_lock_waits: the others)
	BackingWriteWaitUs,    // ... their time in microseconds
	GcImageDeletes,        // images the texture cache's garbage collection deleted (video memory pressure)
	GcBufferDeletes,       // buffers the buffer cache's garbage collection deleted or retired
	ImageRefills,          // whole-image refreshes that refilled the staging copy of an upload still unsubmitted
	ImageRefillBytes,      // ... their guest bytes (InitializeImage)
	InOrderUploads,        // buffer uploads recorded in order (not in the upload prologue): a barrier pair each
	InOrderUploadBytes,    // ... their bytes
	LevelRefreshes,        // sampled-view refreshes that left the levels below the view dirty (RefreshTextureLevels)
	LevelSkippedBytes,     // ... the guest bytes of those levels when they were left
	TableNoSet,            // table draws left to the normal path without an image set (programs compiling, validation)
	TableDrawNative,       // ... after another refusal inside TableDraw (evaluation, blocks, targets, transit)
	TableStoreDeferred,    // table store requests left for a later frame (programs compiling, one a pair a frame, budget)
	UploadWaitUs,          // microseconds threads waited for the upload worker's copies (the recording worker's submissions)
	UploadBusyUs,          // ... the upload worker spent running its jobs
	RecordWaitUs,          // ... producers waited for the recording worker (a full stream, a drain)
	UploadCallUs,          // ... the upload worker spent in calls (deferred write protections, partly mapped reads)
	UploadSharedRuns,      // runs of upload copies of 1 MiB or more, shared with the helper threads
	UploadGuardStops,      // guarded upload copies stopped at a page the guest mapping cannot read
	TableProofMismatches,  // table set image uses a proof held for that a full check failed (KYTY_TABLE_SET_PROOFS=2)
	TableRingCopies,       // guest-written V# ranges table mode copied into the table upload ring (TableXpr::RingCopy)
	TableRingBytes,        // ... their bytes
	TableRingShared,       // uses that read a copy an earlier use made (no copy)
	TableRingSharedBytes,  // ... their bytes
	RbNarrowed,            // guest readback windows left pieces an unfinished GPU write overlaps to a later request
	RbWindowNarrowed,      // guest readback windows over memory not one mapping any more, cut to the mapped pages around the request
	UnmapBufferDeletes,    // buffers deleted because the guest unmapped all of their memory
	BdaFaultPages,         // 16 KiB pages BDA shaders read with no buffer registered (read as zeros; registered after)
	BackingSpanWrites,     // backing data writes over several guest mappings (written a mapping at a time)
	DiscardedGpuBytes,     // GPU-written bytes a host write replaced whole, dropped instead of read back
	GuestMoveBytes,        // bytes the game's large memmoves (>= 256 KiB, DemonsSoulsCopy) moved
	GuestMoveSameBytes,    // ... into pages that already held them (left clean: kyty_local_move_compare)
	GuestMoveGpuBytes,     // ... into pages the GPU wrote
	UnmapBufferSplits,     // buffers cut to their mapped parts after a guest unmap (BufferCache::SplitUnmappedBuffers)
	UnmapSplitFreedBytes,  // ... the unmapped bytes they no longer hold
	ShortcutMismatches,    // verified shortcuts that disagreed (kyty_local_state_key_cache / targets_shortcut 2)
	RemappedViews,         // views a partial unmap mapped again (Windows: the view's other parts, GuestBackingStore::UnmapOne)
	WriteBackRetries,      // GPU write-backs written after waiting for a partial unmap of their view (Memory::WriteBacking)
	RemapWindowWrites,     // write faults on watched pages of a view being mapped again (unseen when it came back writable)
	DownloadPagesReleased, // pages of a pending image download a CPU write took first (not written back: TryDownloadImage)
	AddressSpaceHolds,     // exclusive holds of the guest address-space lock (map, unmap, commit, release, guest mprotect)
	AddressSpaceHoldKt,    // ... their time, TSC ticks / 1024
	AddressSpaceWaits,     // the trackers' protection changes that waited for that lock (ProtectTransient)
	AddressSpaceWaitKt,    // ... their wait, TSC ticks / 1024
	AddressSpaceWaitKtRender, // ... the render thread's
	AddressSpaceUnmapHoldKt,  // time of backing unmaps (UnmapBacking: its system calls), TSC ticks / 1024
	AddressSpaceBusyWaits, // waits for a backing map or unmap over the same range (its system calls run without the lock)
	GpuUnmapKt,            // guest unmaps' GPU-side part (UnmapGpuRange: the GPU thread's turn and its work), TSC / 1024
	GpuMapKt,              // guest maps' GPU-side part (MapGpuRange), TSC ticks / 1024
	PlaceholderCalls,      // placeholder splits and coalesces of the guest address space (VirtualFree)
	PlaceholderKt,         // ... their time, TSC ticks / 1024
	ParkedUnmaps,          // partial unmaps of a view left parked in it (GuestBackingStore::UnmapOne)
	ParkedReleases,        // views unmapped whole once nothing of them stayed mapped (their parked ranges with them)
	ParkedSplits,          // views split for real: something mapped over a range parked in them (Materialize)
	TimelineQueries,       // timeline semaphore reads (vkGetSemaphoreCounterValue: a system call on Linux' RADV, issue #80)
	TimelineQueriesRender, // ... by the render thread
	UploadSleeps,          // times the upload worker went to sleep (its next push pays a wake-up system call)
	RecordSleeps,          // ... the recording worker (its next publish)
	SpinGateShuts,         // times the workers stopped spinning: the process's CPUs had fewer than three idle (spin-gate.h)
	ReadGuardFaults,       // KYTY_READ_GUARD: faults of guest pages' read guards (each armed again at once)
	ReadGuardSettles,      // ... served pages still guarded after, given their trackers' protection
	ReadHotLocks,          // KYTY_HOT_READS: guest pages read back, their backing pages locked (no access, not guards)
	ReadHotCools,          // ... not read back for a while: guards again, unlocked
	ReadHotFull,           // ... read back but not locked: as many locked already (GuestAddressSpace::HotReadsMax)
	UnmappedUploadBytes,   // whole-image upload bytes over unmapped guest memory, zeros written on the GPU instead
	Presents,              // frames the presenter gave the swapchain (Windows: its own thread with direct presentation off)
	PresentsReplaced,      // ... frames a newer one replaced while they waited, never shown
	PresentsNotDue,        // ... frames dropped because the display could not take them yet
	ReadGuardRaces,        // KYTY_READ_GUARD_RACES=1: read guard faults whose page another thread read before it was guarded again
	RbSpans,               // KYTY_READBACK_SPAN: readbacks copied from more than one host buffer
	GuestBarrierCs,        // the game's compute partial flushes (full barriers: CommandProcessor::EmitGlobalBarrier)
	GuestBarrierGfx,       // ... vertex and pixel partial flushes (full barriers)
	GuestBarrierCache,     // ... render target cache flush events (full barriers)
	GuestBarrierRelease,   // ... end-of-pipe releases with a cache action (full barriers)
	UploadHelpUs,          // the render thread's time running upload jobs itself while it drained them (AsyncUpload::Drain)
	TableGatherMemoHits,   // KYTY_TABLE_GATHER_MEMO (table-xpr.inc TableGather): V#s whose words equalled the last gathered at their index (no hash)
	ScoutChecks,           // table draws TableDraw evaluated with the scout running (KYTY_SCOUT, scout.h)
	ScoutUsed,             // ... whose ticket held (1: used; 2: compared)
	ScoutLostNoView,       // ... none: the pair has no view (not the flat form)
	ScoutLostMissing,      // ... none: the scout made no ticket for the draw
	ScoutLostIdentity,     // ... another packet's
	ScoutLostPair,         // ... another view's (the pair packed again or reset)
	ScoutLostRegisters,    // ... other user data than the render thread's
	ScoutLostEpoch,        // ... the mapping epoch moved
	ScoutLostWatched,      // ... a page of its tables has read watchers now
	ScoutMismatches,       // KYTY_SCOUT=2: tickets that differ from the render thread's evaluation
	ScoutMismatchRefused,  // ... the render thread's evaluation failed
	ScoutMismatchSlots,    // ... in the slots
	ScoutMismatchWords,    // ... in the T#/S# words
	ScoutMismatchLod,      // ... in the LOD statistics words
	ScoutMismatchEntries,  // ... in the V#s or their entries
	ScoutSubmissions,      // the scout thread: submissions it walked
	ScoutDrawPackets,      // ... draw packets in them
	ScoutTickets,          // ... tickets made
	ScoutTicketWords,      // ... their data words
	ScoutNotTable,         // ... draws with tessellation or no vertex program (none)
	ScoutNoView,           // ... draws whose pair it has no view of
	ScoutConstant,         // ... draws while a submission with constant engine commands may be unfinished
	ScoutBehind,           // ... draws the render thread reached first
	ScoutRefused,          // ... draws whose tables are unmapped or out of their bounds
	ScoutShort,            // ... draws whose tables a guarded copy could not read
	ScoutTooBig,           // ... draws whose ticket would not fit
	ScoutWaitsPassed,      // ... waits on words the stream wrote
	ScoutWaitsStopped,     // ... other waits and rewinds, where it waited for the render thread
	ScoutRewinds,          // ... rewinds
	ScoutAbandoned,        // ... submissions it left unwalked or part-walked (render thread past, memory unreadable)
	ScoutLeadStalls,       // ... draws it waited at (the lead or the ticket ring full)
	ScoutFeedFull,         // submissions not fed: the scout's feed was full
	ScoutNoViewOther,      // ... draws whose pair's directory entry holds another pair's view
	ScoutLostWritten,      // table draws whose ticket's pages the emulator wrote after the scout read them
	ScoutMissUnwalked,     // no ticket at TableDraw, by the scout's reason (scout.h Reason, in its order): none noted
	ScoutMissTicket,       // ... it made one (not found)
	ScoutMissNotNative,    // ... not a native draw packet
	ScoutMissContinuation, // ... a run's later packet
	ScoutMissNotTable,     // ... tessellation or no vertex program
	ScoutMissConstant,     // ... constant engine commands pending
	ScoutMissBehind,       // ... the render thread there first
	ScoutMissNoViewEmpty,  // ... no view in the directory entry
	ScoutMissNoViewOther,  // ... another pair's view there
	ScoutMissRefused,      // ... unmapped or out of bounds
	ScoutMissShort,        // ... a guarded copy stopped short
	ScoutMissTooBig,       // ... too big
	ScoutMissFenced,       // ... a submission before it not walked whole (State::fence)
	ScoutBackingRanges,    // the scout thread: ranges on watched pages it read from the backing
	ScoutBackingTickets,   // ... tickets with such a range
	ScoutUsedBacking,      // table draws whose ticket held with such a range (counted in ScoutUsed too)
	ScoutLostDirty,        // ... none: such a range has GPU-written bytes now
	ScoutLostChanged,      // ... none: such a range's bytes differ from the ticket's now
	ScoutWriteBacks,       // GPU results copied into guest memory, noted in the scout's write ring
	ScoutLostWriteBack,    // table draws whose ticket such a write refused (counted in ScoutLostWritten too)
	ScoutWaitChecks,       // KYTY_SCOUT=2 (Scout::CheckWait): queue 0's met waits the scout's rule passes
	ScoutWaitChanged,      // ... of which a word holds another value than the command processor's last
	ScoutWaitOther,        // ... queue 0's met waits it doesn't pass
	ScoutMismatchApply,    // KYTY_SCOUT=2: tickets whose slots are right and whose apply's block differs
	ScoutApplyRuns,        // ... compared tickets: their stages' runs
	ScoutApplySegments,    // ... and their segments
	ScoutStoodDown,        // the scout thread: submissions it left or didn't walk while the spin gate was shut (spin-gate.h)
	ScoutFenced,           // KYTY_SCOUT: draws with no ticket while a submission before them was not walked whole (State::fence)
	EagerWritten,           // live eager_feedback: completed snapshots written back before any fault
	EagerStale,             // ... dropped: the slot invalidated (a later GPU write) or reused
	EagerClean,             // ... dropped: no GPU-modified page left (a fault or a CPU write took it first)
	EagerRefused,           // ... refused by TryGuestReadFromFeedback (a pending readback, unregistered, ...)
	EagerVerified,          // live eager_feedback_verify N: write-backs checked against a synchronous readback
	EagerMismatch,          // ... whose snapshot bytes differed (zero is the bar)
	FeedbackBatches,        // copy-feedback batches recorded as an open buffer closed (KYTY_FEEDBACK_BATCH)
	SerialsUnattributed,    // image state changes no image was named for (every serial sum moves: KYTY_TABLE_SERIALS)
	SerialsSkipped,         // dirty table draws' targets or set checks a serial sum proved unneeded (the epoch had moved)
	SerialsUnsafe,          // KYTY_TABLE_SERIALS=2: ... that the check then needed (refused, or moved an image): must be 0
	SerialsExtra,           // KYTY_TABLE_SERIALS=2: checks the sum asked for that the epoch had not
	TableMemoHits,          // KYTY_TABLE_MEMO (table-xpr.inc TableTry): table draws that took their pair and key's last variant, state and set
	TableMemoVerified,      // live table_memo_verify N: table memo hits whose variant, draw state and set were looked up the full way as well
	TableMemoMismatch,      // ... that differed (a TABLE_MEMO_MISMATCH line each, the first 8; the full path's taken)
	Pm4RegfileFast,        // KYTY_PM4_REGFILE: indirect-table register values stored without their handler call (raw / ign)
	Pm4RegfileMismatch,    // ... KYTY_PM4_REGFILE=2: values whose handler result differed from the plain store (must stay 0)
	UploadLaneRuns,        // KYTY_UPLOAD_LANES: runs whose write protections were split over the two upload lanes
	UploadLaneJobs,        // ... protection jobs the second lane ran
	UploadLaneMismatch,    // ... =3: order-rule violations found (must stay 0)
	UploadLaneJoinUs,      // ... the worker's wait for the second lane after its own lane's jobs, us
	UploadLaneFutexJoins,  // ... joins that outlasted the spin and slept on the futex
	DrawIndirectTables,   // live spec_draw_indirect: DRAW_INDIRECT (non-indexed) packets drawn as table draws, any thread
	DrawIndirectVerified, // live spec_draw_indirect_verify: those table draws checked against the normal path's (VerifyDrawIndirect)
	DrawIndirectMismatch, // ... that differed in a field it checks (a DRAW_INDIRECT_VERIFY line each, the first 8)
	SpecOneSetVerified,   // live spec_read_one_set_verify N: reads pending_set cleared, every Nth put through the four searches
	SpecOneSetMismatch,   // ... of them, ones the four searches did not clear (a SPEC_ONE_SET_MISMATCH line each, the first 8)
	KeptPasses,            // segments that recorded nothing, the open buffer and its pass kept (KYTY_SPECULATE_KEEP_PASS)
	FillBufferClears,      // image-clear fills over plain buffer memory made as transfer fills (KYTY_FILL_BUFFER_CLEARS)
	SpecWalkDirect,       // live spec_walk_from_stamp: clean-read walks the latest stamp's entry answered
	SpecCommitVerified,   // live spec_commit_verify N: filter skips and stamp-led walks checked the old way as well
	SpecCommitMismatch,   // ... that disagreed (zero is the bar)
	AddressSpaceBusyWaitKt,  // kilo-TSC-ticks protection changes waited for a map, unmap or trim under way (WaitNotBusy)
	AddressSpaceUnmapWaitKt, // ... guest unmaps waited for another one (GuestAddressSpace::UnmapBacking)
	AddressSpaceUnmapCallKt, // ... in their views' unmaps (GuestBackingStore::Unmap)
	AddressSpaceMapCallKt,   // ... guest maps in their placeholder splits and view maps (MapBacking)
	AddressSpaceTrimKt,      // ... Kyty.Trim in VirtualUnlock of parked ranges (TrimParked), each 16 MiB a busy window
	GuestSyncQueueKt,        // kilo-TSC-ticks the GPU thread's waited-for guest commands (SendCommandSync) waited for it
	GuestSyncRunKt,          // ... ran on it
	GuestSyncWakeKt,         // ... from their end until the waiting thread ran again
	SpecThreadGpuFaults,  // faults of a non-GPU host thread (a speculation's) whose handling waited for the GPU thread
	                      // (SendCommandSync): a SPEC_THREAD_GPU_FAULT line each, the first 8 (zero is the bar)
	SpecIndirectTableChanged, // a speculation's indirect register table read after its check other than the observer's
	                          // earlier copy: the draw state shadow invalidated (GuardTable)
	SpecCpuDirtyStopsDefinite, // spec_set_cpu_dirty_stop: commits stopped at an image the CPU wrote since its segment
	                           // found it (CPU-dirty)
	SpecCpuDirtyStopsMaybe,    // ... maybe-dirty only, its guest edges' hash moved
	SpecCopyJournaledN,  // live spec_copy_image_refuse: copies a speculation would journal (CopyBuffer's CPU branch),
	                     // refused ones included
	SpecCopyIntoImageN,  // ... refused there, their destination over image memory
	SpecGpuCopyIntoImageN, // ... a speculation's GPU copies refused over image memory (CopyBuffer's GPU branch)
	SpecFillIntoImageN,    // ... a speculation's GPU fills refused over image memory (FillBuffer)
	SpecImageOpenWritesN,  // ... worker sets refused for an image its open segment writes (journal, written ranges)
	SpecImageOpenWritesReusedN, // ... worker draws refused reusing a set with such an image (TableTransit)
	SpecTargetOpenWritesN, // ... worker draws refused for such a target (NativeXprEmitTargets)
	SpecPendingReuseRefusedN, // live spec_set_cpu_dirty_stop: worker draws refused reusing their own set with pending
	                          // slots in a later segment than the one that proposed it (TableTransit)
	SpecStencilModifiedStops, // live spec_copy_image_refuse: commits stopped at an image whose stencil plane GPU work
	                          // wrote since its segment found it
	SpecTargetStencilN,       // ... worker draws refused into a target whose stencil plane is stencil-modified
	SpecImageGoneInBeforeN,   // a commit's Before found an image of the segment's entries erased or replaced, or
	                          // unregistered in that Before (ReclaimImageMemory under a failed creation there), not one
	                          // unregistered before it and still alive: no barrier on it, the segment stopped before the
	                          // splice (target_failed)
	SpecPendingReuseFreshN,   // live spec_set_cpu_dirty_stop: worker draws whose own set with pending slots, proposed in
	                          // an earlier segment, was resolved afresh in theirs (TableSet) instead of refused
	SpecImageUnregisteredStops, // live spec_set_cpu_dirty_stop: commits stopped at an image unregistered or replaced since
	                            // its entry, whatever the resolution epoch says (Changed)
	SpecChangedImageStamped, // Changed's stamps (mode 4): segments whose image checks the overlap epochs answered
	SpecChangedHullHits,     // ... segments whose hull an unmap since met, or the list could not answer: per item
	SpecChangedHullSkips,    // ... segments whose per-item unmap tests the hull skipped
	SpecChangedFromChecked,  // ... calls after Before checked from the first call's epochs
	Rp1Handed,          // KYTY_SPEC_PROTECT_ASYNC: no-access ranges handed to the upload worker at a submission
	Rp1Failed,          // ... a handed range's protection that failed (fatal: counted, then the emulator ends)
	Wa1Queued,          // ... a written buffer's upload ranges whose write-watch arm went to the upload worker
	AsSerialBroadStale, // protections whose wait for maps and unmaps was the broad one under protect_serial_pressure only
	                    // because the pressure sample was stale (SerialBroad's staleness fallback)
	SpecCompletedKeptSnapshotN, // live spec_completed_snapshot: Before's K1 keeps by the completion's snapshot (part-transited)
	SpecCompletedKeptWholeN,    // Before's K1 keeps as before (whole, the completion's layout, shader read)
	SpecCompletedStopDiffersN,  // live spec_completed_snapshot: K1 stops, the state not the snapshot (or snapshots differ)
	TexcacheDrainsN,      // KYTY_SPEC_TEXCACHE_SHARED: the texture cache lock's exclusive takes and window closes that
	                      // found readers inside and waited them out
	TexcacheDrainNs,      // ... their waits, ns
	SpecPoolLayersPassDirtyN,    // spec_pool_layers: depth-array uses the CPU-dirty stop passed (its bound layers clean)
	SpecPoolLayersPassUnmappedN, // ... the unmap stop passed (no unmap since over its bound layers)
	SpecPoolLayersStopDirtyN,    // ... depth-array uses with a known span that stopped on the CPU-dirty test all the same
	SpecPoolLayersStopUnmappedN, // ... that stopped on the unmap test all the same
	SpecPoolLayersSpanUnknownN,  // ... depth-array uses at either stop whose layer span is unknown (whole, or no range)
	// ... with a known span, refused (each use counted once, by its first refusal): an access not as a depth attachment,
	// by the first such access's kind (sampled, storage, transfer, General layout, shader read folded into the attachment
	// access, other); a pending target (not layers2) on it; a pending slot over its bytes; completed to it in Before; not
	// UploadDepthPartial's kind; the texture cache's lock busy (its try failed)
	SpecPoolLayersRefusedSampledN,
	SpecPoolLayersRefusedStorageN,
	SpecPoolLayersRefusedTransferN,
	SpecPoolLayersRefusedGeneralN,
	SpecPoolLayersRefusedFoldedN,
	SpecPoolLayersRefusedOtherAccessN,
	SpecPoolLayersRefusedPendingTargetN,
	SpecPoolLayersRefusedPendingSlotN,
	SpecPoolLayersRefusedCompletedN,
	SpecPoolLayersRefusedKindN,
	SpecPoolLayersRefusedBusyN, // (the cache's lock held by another thread: try_lock_shared / try_lock refused)
	SpecPoolLayersNontargetCleanN, // ... of the uses refused for an access not as a depth attachment: the array not CPU-dirty
	SpecPoolLayersHeldReadN,       // ... DepthLayersClean reads under a hold of the cache's lock the GPU thread had already
	SpecPoolLayersTryReadN,        // ... DepthLayersClean reads under the cache's lock taken by its try (shared mode off)
	SpecPoolLayersHeldSharedN,     // ... DepthLayersClean reads under a shared take by its try (shared mode on)
	// KYTY_SPEC_PAIR_PUSH_FIT (GetGraphicsPrograms' retry, per retry lookup): the pair's programs taken; the reduced pixel
	// program or the vertex program pending; the reduced pixel program refused; reduced, no earlier cursor; the vertex
	// program refused at the earlier cursor; and Get's find passing over a refusal made at another cursor
	SpecPairPushFitTaken,
	SpecPairPushFitPending,
	SpecPairPushFitPsRefused,
	SpecPairPushFitNoGain,
	SpecPairPushFitVsRefused,
	SpecPairPushFitOtherCursor,
	SpecPairPushFitDraws, // table draws of a pair whose programs are the retry's (the reduced pixel form), any thread
	// KYTY_SPEC_PAIR_DENSE_INDIRECT (a vertex or pixel table program's dense indirect image, any thread): TableEvaluate's
	// enumerations (a stage of a draw) taken; declined (the draw to the normal path): the table not readable (or its heap
	// form), more candidates than the 16 elements, another reason; enumerations with more than 15 distinct non-null T#s;
	// with minority-class candidates nulled; TableResolveSet's sets resolved for a dense pair, refused as another
	// specialization, refused for candidates not found among the elements; dense table jobs compiled, and their time
	SpecPairDenseTaken,
	SpecPairDenseUnreadable,
	SpecPairDenseOverCapacity,
	SpecPairDenseRefusedOther,
	SpecPairDenseWide,
	SpecPairDenseShapeDrops,
	SpecPairDenseSetMisses,
	SpecPairDenseShapeRefused,
	SpecPairDenseSetDiffer,
	SpecPairDenseCompiles,
	SpecPairDenseCompileUs,
	// ... per draw: declined for KYTY_TABLE_INDIRECT=0, for keys over 64 or a mapping that does not pair up; per refused
	// vertex / pixel table translation with the switch on (RunTableJob, by the refusal's text): another root form, more
	// than 4 roots, the image's form (written / dynamic mips / storage), its search, its elements (not 16), its address, a
	// candidate without its root, the push constants
	SpecPairDenseRefusedIndirectOff,
	SpecPairDenseRefusedKeys,
	SpecPairDenseRootForm,
	SpecPairDenseRootRoots,
	SpecPairDenseRootImage,
	SpecPairDenseRootSearch,
	SpecPairDenseRootElements,
	SpecPairDenseRootAddress,
	SpecPairDenseRootCandidate,
	SpecPairDenseRootPush,
	SpecPairRefusedHolesN, // holes run whose refusal is 'table: pair refused' (Speculation::RunHole; any switch)
	// The weave (KYTY_WEAVE, weave.h), each counted once a parcel or a strand.
	WeaveParcels,                  // parcels the reader cut and published
	WeaveParcelsOpened,            // parcels the GPU thread opened
	WeaveParcelsRefusedRegisters,  // ... refused at the open: the start registers not the GPU thread's
	WeaveParcelsRefusedMapping,    // ... the mapping moved over its pages
	WeaveParcelsRefusedShaders,    // ... a shader registered at one of its programs
	WeaveParcelsRefusedImageStart, // ... an image began inside a range it bound
	WeaveParcelsRefusedBda,        // ... the device-address table moved
	WeaveParcelsRefusedCopies,     // ... a linear copy it read through didn't run as the reader recorded it
	WeaveParcelsRefusedRing,       // ... the scout's write ring holds a write over its pages
	WeaveParcelsRefusedFreed,      // ... an object it used freed since (or the free log turned over)
	WeaveParcelsRefusedLate,       // ... its worker not done within the wait, by its pace
	WeaveParcelsRefusedCapture,    // ... at the draw packet: a capture or dump, predicated skipping, the table path off
	WeaveParcelsGateSkipped,       // parcels a worker took while the spin gate was shut (made all the same)
	WeaveStrandsSpliced,           // strands spliced (whole or a prefix)
	WeaveStrandsCut,               // strands whose test failed at a draw (the rest made by the GPU thread)
	WeaveDrawsSpliced,             // draw packets spliced
	WeaveDrawsOwn,                 // draw packets the GPU thread made itself inside open parcels
	WeaveHoles,                    // draws a worker left as holes
	WeaveHolesBuffers,             // ... for a buffer it could not take as it is
	WeaveHolesRing,                // ... for its slab or a copy into it
	WeaveSlabRefused,              // parcels whose worker found no slab in its ring
	WeaveSafepoints,               // holds the GPU thread took while workers ran (Weave::Hold)
	WeavePlacementsSkipped,        // targets or a set's images the turn left as they were, their notes holding
	WeavePageChainsFallbacks,      // parcels tested whose worker's page chains filled its table: noted today's way
	WeaveKeepTaken,                // KYTY_WEAVE_KEEP_DIRTY: V#s over 16 KiB a worker took over CPU-dirty pages (E)
	WeaveKeepUploads,              // ... held V#s the turn uploaded instead of cutting (E)
	WeaveKeepPending,              // ... takes and tests passed by own pages that a queued protection alone refused (F)
	// KYTY_HOT_CONSTANTS (hot-constants.h): pages are its 16 KiB pages unless named.
	HotPages,       // hot, summed at each flip (a frame: the number hot)
	HotNew,         // made hot
	HotLapsed,      // leases ended
	HotSkipped,     // 4 KiB tracker pages a BDA sync left dirty (at 2: would have left)
	HotHeadKept,    // banned: within 64 KiB of a BDA range's base (once each)
	HotFullKept,    // hot pages in regions an unbounded BDA preparation gave back
	HotBdaRead,     // made hot in a buffer marked pointer-read
	HotRegionsFull, // uploads not noted: the table had no room for their region
	HotHoles,       // holes made: hot pages' BDA page table entries written 0, at a flip (skipped from then)
	HotLifts,       // holes lifted: the entries written again (the owner's, or 0 where no buffer holds the page)
	HotLiftWrites,  // lifts written mid-frame (a preparation's batch, before its syncs)
	HotHoleFaults,  // pointer reads of a hole (faulted): the page banned and lifted
	// KYTY_RESULT_SNAPSHOTS (result-snapshots.h; in ResultSnapshots::Stat's order).
	SnapMarks,        // read faults marked
	SnapNotes,        // pages noted
	SnapCopies,       // copy regions recorded (runs of pages)
	SnapPages,        // pages copied
	SnapFlushes,      // flushes that copied (behind a barrier or at a close)
	SnapCloseCopied,  // value 2: pages copied at a buffer's close
	SnapCloseDropped, // values 1, 3: pages still pending at a buffer's close, dropped
	SnapNoSlot,       // pages dropped: no free slot
	SnapServedNow,    // faults served at once
	SnapServedWait,   // faults served by a request waiting for the copies' tick
	SnapServedFlush,  // ... of them, the copies' buffer submitted first
	SnapDeclined,     // faults with a snapshot of one of their pages, not served
	SnapWindowPages,  // pages served beside a fault's own
	SnapVerified,     // live result_snapshots_verify N: serves checked against a synchronous readback
	SnapMismatch,     // ... whose bytes differed (zero is the bar)
	ArgsUploads,      // KYTY_ARGS_UPLOAD: indirect argument ranges uploaded before the GPU thread read them
	WeaveReclaimsSkipped, // KYTY_WEAVE_TURN_CUTS bit 1: the GPU thread's reclaims skipped
	WeaveIndexLists, // KYTY_WEAVE_TURN_CUTS bit 2: strand tests that walked a worker's list of CPU-index draws
	WeaveMarkedParts, // KYTY_WEAVE_TURN_CUTS bit 4: parts whose layouts pushed on the worker's marks
	WeaveSkipTallies, // KYTY_WEAVE_TURN_CUTS bit 8: spliced parts skipped by the tally and the log's sums
	SnapCoarsePassed, // result snapshots: 4 MiB superblocks an invalidation passed over
	WeaveTurnListParts, // KYTY_WEAVE_TURN_LISTS bit 2: marked parts whose layouts loop walked the worker's events
	WeaveTurnListEvents, // ... the events walked
	WeaveTurnListVerified, // ... at bit 4: marked parts whose events were compared with the marks
	WeaveTurnListMismatch, // ... of them, a difference (zero is the bar)
	WeaveIndirectTables, // KYTY_WEAVE_DRAW_INDIRECT: DRAW_INDIRECT packets drawn as table draws
	WeaveIndirectRefused, // ... of GPU-written arguments the table path refused (its handler's)
	WeaveIndirectCpu, // ... of arguments the normal path reads on the CPU (its handler's)
	WeaveIndirectVerified, // ... at 2: records checked against a fresh lookup
	WeaveIndirectMismatch, // ... of them, another buffer or offset (zero is the bar)
	// S299 (KYTY_SELF_SERVE): a game thread's guest reads probed for a copy-feedback self-serve, and the answers.
	SelfServeTried,
	SelfServeWould,
	SelfServeNoSlot,
	SelfServePartial,
	SelfServeTorn,
	SelfServeTick,
	SelfServeMapping,
	// S299 stage 1b: the serve past the probe. Declines by reason, then what was served or compared.
	SelfServeUnarmed,     // the GPU thread hasn't armed the serves (or the weave is off)
	SelfServeWriting,     // a GPU write was being recorded in the region (or one began since the probe)
	SelfServeRanges,      // GPU-written bytes of the slot's pages lie outside the slot
	SelfServeImage,       // an image over the pages, or the texture cache's lock held
	SelfServeReadback,    // a guest readback pending over the pages
	SelfServeRegionBusy,  // the region's lock held, or no region tracked there
	SelfServeChanged,     // the slot or the mapping changed before the give-back
	SelfServeWriteBacks,  // a write-back in flight in the region
	SelfServeNotGpu,      // a page to give back isn't GPU-owned (or none of its bytes is GPU-written)
	SelfServeBacking,     // the backing's locks held, a reader's slot over the pages, an alias, several mappings
	SelfServeReady,       // value 2: every check and lock passed, nothing written
	SelfServed,           // value 1: served on the faulting thread
	SelfServeCompared,    // value 2: reads whose slot bytes were compared with what today's path left
	SelfServeUnsettled,   // value 2: not compared (pages dirty again, the region's epoch or the slot moved)
	SelfServeMismatch,    // value 2: compared reads whose bytes differ (zero is the bar)
	SelfServePlanted,     // value 3: compared reads given a planted difference (each must count as a mismatch)
	SelfServeRetired,     // value 1: serves the GPU thread retired (the ranges subtracted)
	SelfServeRetiredEarly, // value 1: of them, retired by a GPU write over their region (after its mark, before its add)
	SelfServeNaSkipped,   // guard 2: pages a deferred no-access left alone (their state no longer wants it)
	WeaveContractStrands,  // KYTY_WEAVE_CONTRACT: strands its worker made contract ones
	WeaveContractToday,    // ... strands left today's: their first draw's ranges at two layouts
	WeaveContractDeclines, // ... draws made holes: a range their strand used at another layout
	WeaveContractMarked,   // ... the turn's calls for marked draws (its placements)
	WeaveContractOwnParts, // ... a contract strand's late or resumed parts, left to the GPU thread
	WeaveContractChecked,  // value 2: the turn's calls measured (unmarked first uses, and marked ones again)
	WeaveContractMismatch, // value 2: of them, a call that moved the images epoch itself (zero is the bar)
	WeaveContractOthers,   // value 2, 3: checked calls during which only another thread moved it (no mismatch)
	WeaveContractPlanted,  // value 3: moves planted in checked calls' windows (each must be a mismatch)
	WeaveSecondaries,         // KYTY_WEAVE_SECONDARIES: whole strands executed from their workers' secondaries
	WeaveSecondariesRecorded, // ... secondaries the workers recorded
	WeaveSecondariesUnused,   // ... of them, released unexecuted (the strand replayed, cut or dropped)
	WeaveSecondariesPasses,   // ... strands not recorded: a later draw of theirs begins a pass
	WeaveSecondariesFormats,  // ... strands not recorded: their first draw's state doesn't know the pass's formats
	WeaveSecondariesStencil,  // ... strands not recorded: a draw of theirs tests stencil
	WeaveSecondariesFailed,   // ... strands not recorded: no secondary (pool, cap, begin, record or end failed)
	WeaveSecondariesMoved,    // ... strands not recorded: since their first draw a pair, set, state, slot or pipeline went
	WeaveLeanLists,           // KYTY_WEAVE_LEAN_MAKE bit 1: parcels whose end deduplicated its lists by hash
	WeaveLeanListsIn,         // ... their objects and touches before (each draw's, with repeats)
	WeaveLeanListsOut,        // ... and after (each once)
	WeaveLeanKeys,            // KYTY_WEAVE_LEAN_MAKE bit 4: a worker's draw-state keys from the observer's changes
	WeaveLeanKeysKept,        // ... of them, with no change of the context or the configuration to hash
	WeaveLeanKeysVerified,    // ... bit 8: of them, checked against the full key
	WeaveLeanKeyMismatches,   // ... of those, different (zero is the bar; the full key kept)
	XprMissTableWait,         // (tirones) native record store requests not made: the draw's table store waits its turn
	                          // (KYTY_XPR_TABLE_WAIT_FRAMES); the normal path draws it meanwhile
	Count
};

inline constexpr const char* Names[Count] = {
    "window_faults", "window_pages",     "write_faults",     "read_faults",   "reprotects",
    "reprotect_pages", "unprotects",     "unprotect_pages",  "protect_calls", "protect_calls_render",
    "upload_copies", "upload_bytes",     "sync_downloads",   "async_readbacks", "readback_detaches", "readback_evictions", "dispatch_after_dispatch", "dispatch_same_shader", "pm4_suspends", "submission_requeues", "guest_commands", "render_read_faults", "srt_watched_reads", "submission_slices", "buffer_registrations", "bda_rebuilds", "region_syncs", "region_skips", "bda_full_syncs", "bda_range_calls", "bda_ranges", "bda_range_mib", "protect_calls_gfx", "sync_reads_guest", "sync_reads_render", "rb_reject_size", "rb_reject_backing", "rb_reject_image", "rb_reject_capacity", "rb_queue_done", "indirect_tables", "direct_draws", "mesh_draws", "backing_read_bytes", "backing_read_us", "xpr_tries", "xpr_hits", "xpr_miss_key", "xpr_miss_state", "xpr_miss_target", "xpr_miss_validate", "xpr_stores", "vblanks", "async_image_bytes", "backing_lock_waits", "backing_lock_wait_us", "backing_hold_zero_us", "backing_hold_write_us", "backing_hold_map_us", "unmap_finishes", "unmap_finish_us", "partial_dirty_faults", "partial_uploads", "partial_upload_bytes", "partial_fallbacks", "partial_unmaps", "stale_protect_repairs", "readback_parts", "gpu_range_entries", "texture_unmaps", "texture_unmap_us", "texture_unmap_deletes", "full_uploads", "full_upload_bytes", "async_pipelines", "xpr_store_pending", "dispatch_key_new", "dispatch_key_same", "dispatch_key_changed", "draw_key_new", "draw_key_same", "xpr_direct_tries", "xpr_direct_hits", "xpr_stored", "xpr_refuse_program", "xpr_refuse_reads", "xpr_refuse_bind", "xpr_refuse_draw", "xpr_relocated", "xpr_relocated_stored", "depth_overlaps", "depth_overlap_bytes", "xpr_miss_blocked", "xpr_miss_refused", "xpr_miss_unseen", "xpr_miss_budget", "readback_regions", "table_draws", "table_evals", "table_stores", "table_continued", "table_store_variant", "table_store_targets", "table_refused_sets", "table_dispatches", "table_registered", "render_passes", "writeback_skips", "backing_write_waits", "backing_write_wait_us", "gc_image_deletes", "gc_buffer_deletes", "image_refills", "image_refill_bytes", "inorder_uploads", "inorder_upload_bytes", "level_refreshes", "level_skipped_bytes", "table_no_set", "table_draw_native", "table_store_deferred", "upload_wait_us", "upload_busy_us", "record_wait_us", "upload_call_us", "upload_shared_runs", "upload_guard_stops", "table_proof_mismatches", "table_ring_copies", "table_ring_bytes", "table_ring_shared", "table_ring_shared_bytes", "rb_narrowed", "rb_window_narrowed", "unmap_buffer_deletes", "bda_fault_pages", "backing_span_writes", "discarded_gpu_bytes", "guest_move_bytes", "guest_move_same_bytes", "guest_move_gpu_bytes", "unmap_buffer_splits", "unmap_split_freed_bytes", "shortcut_mismatches", "remapped_views", "write_back_retries", "remap_window_writes", "download_pages_released", "address_space_holds", "address_space_hold_kt", "address_space_waits", "address_space_wait_kt", "address_space_wait_kt_render", "address_space_unmap_hold_kt", "address_space_busy_waits", "gpu_unmap_kt", "gpu_map_kt", "placeholder_calls", "placeholder_kt", "parked_unmaps", "parked_releases", "parked_splits", "timeline_queries", "timeline_queries_render", "upload_sleeps", "record_sleeps", "spin_gate_shuts", "read_guard_faults", "read_guard_settles", "read_hot_locks", "read_hot_cools", "read_hot_full", "unmapped_upload_bytes", "presents", "presents_replaced", "presents_not_due", "read_guard_races", "rb_spans", "gb_cs", "gb_gfx", "gb_cache", "gb_release", "upload_help_us", "table_gather_memo_hits", "scout_checks", "scout_used", "scout_lost_noview", "scout_lost_missing", "scout_lost_identity", "scout_lost_pair", "scout_lost_registers", "scout_lost_epoch", "scout_lost_watched", "scout_mismatches", "scout_mm_refused", "scout_mm_slots", "scout_mm_words", "scout_mm_lod", "scout_mm_entries", "scout_submissions", "scout_draw_packets", "scout_tickets", "scout_ticket_words", "scout_not_table", "scout_noview", "scout_constant", "scout_behind", "scout_refused", "scout_short", "scout_too_big", "scout_waits_passed", "scout_waits_stopped", "scout_rewinds", "scout_abandoned", "scout_lead_stalls", "scout_feed_full", "scout_noview_other", "scout_lost_written", "scout_miss_unwalked", "scout_miss_ticket", "scout_miss_not_native", "scout_miss_continuation", "scout_miss_not_table", "scout_miss_constant", "scout_miss_behind", "scout_miss_noview_empty", "scout_miss_noview_other", "scout_miss_refused", "scout_miss_short", "scout_miss_too_big", "scout_miss_fenced", "scout_backing_ranges", "scout_backing_tickets", "scout_used_backing", "scout_lost_dirty", "scout_lost_changed", "scout_write_backs", "scout_lost_write_back", "scout_wait_checks", "scout_wait_changed", "scout_wait_other", "scout_mm_apply", "scout_apply_runs", "scout_apply_segments", "scout_stood_down", "scout_fenced", "eager_written", "eager_stale", "eager_clean", "eager_refused", "eager_verified", "eager_mismatch", "feedback_batches", "serials_unattributed", "serials_skipped", "serials_unsafe", "serials_extra", "table_memo_hits", "table_memo_verified", "table_memo_mismatch", "pm4_regfile_fast", "pm4_regfile_mismatch", "upload_lane_runs", "upload_lane_jobs", "upload_lane_mismatch", "upload_lane_join_us", "upload_lane_futex_joins", "draw_indirect_tables", "draw_indirect_verified", "draw_indirect_mismatch", "spec_one_set_verified", "spec_one_set_mismatch", "kept_passes", "fill_buffer_clears", "spec_walk_direct", "spec_commit_verified", "spec_commit_mismatch", "address_space_busy_wait_kt", "address_space_unmap_wait_kt", "address_space_unmap_call_kt", "address_space_map_call_kt", "address_space_trim_kt", "guest_sync_queue_kt", "guest_sync_run_kt", "guest_sync_wake_kt", "spec_thread_gpu_faults", "spec_indirect_table_changed", "spec_cpu_dirty_stops_definite", "spec_cpu_dirty_stops_maybe", "spec_copy_journaled_n", "spec_copy_into_image_n", "spec_gpu_copy_into_image_n", "spec_fill_into_image_n", "spec_image_open_writes_n", "spec_image_open_writes_reused_n", "spec_target_open_writes_n", "spec_pending_reuse_refused_n", "spec_stencil_modified_stops", "spec_target_stencil_n", "spec_image_gone_in_before_n", "spec_pending_reuse_fresh_n", "spec_image_unregistered_stops", "spec_changed_image_stamped", "spec_changed_hull_hits", "spec_changed_hull_skips", "spec_changed_from_checked", "rp1_handed", "rp1_failed", "wa1_queued", "as_serial_broad_stale", "spec_completed_kept_snapshot_n", "spec_completed_kept_whole_n", "spec_completed_stop_differs_n", "texcache_drains_n", "texcache_drain_ns", "spec_pool_layers_pass_dirty_n", "spec_pool_layers_pass_unmapped_n", "spec_pool_layers_stop_dirty_n", "spec_pool_layers_stop_unmapped_n", "spec_pool_layers_span_unknown_n", "spec_pool_layers_refused_sampled_n", "spec_pool_layers_refused_storage_n", "spec_pool_layers_refused_transfer_n", "spec_pool_layers_refused_general_n", "spec_pool_layers_refused_folded_n", "spec_pool_layers_refused_other_access_n", "spec_pool_layers_refused_pending_target_n", "spec_pool_layers_refused_pending_slot_n", "spec_pool_layers_refused_completed_n", "spec_pool_layers_refused_kind_n", "spec_pool_layers_refused_busy_n", "spec_pool_layers_nontarget_clean_n", "spec_pool_layers_held_read_n", "spec_pool_layers_try_read_n", "spec_pool_layers_held_shared_n", "spec_pair_push_fit_taken", "spec_pair_push_fit_pending", "spec_pair_push_fit_ps_refused", "spec_pair_push_fit_no_gain", "spec_pair_push_fit_vs_refused", "spec_pair_push_fit_other_cursor", "spec_pair_push_fit_draws_n", "spec_pair_dense_taken", "spec_pair_dense_unreadable", "spec_pair_dense_over_capacity", "spec_pair_dense_refused_other", "spec_pair_dense_wide", "spec_pair_dense_shape_drops", "spec_pair_dense_set_misses", "spec_pair_dense_shape_refused", "spec_pair_dense_set_differ", "spec_pair_dense_compiles", "spec_pair_dense_compile_us", "spec_pair_dense_refused_indirect_off", "spec_pair_dense_refused_keys", "spec_pair_dense_root_form", "spec_pair_dense_root_roots", "spec_pair_dense_root_image", "spec_pair_dense_root_search", "spec_pair_dense_root_elements", "spec_pair_dense_root_address", "spec_pair_dense_root_candidate", "spec_pair_dense_root_push", "spec_pair_refused_holes_n", "weave_parcels", "weave_parcels_opened", "weave_parcels_refused_registers", "weave_parcels_refused_mapping", "weave_parcels_refused_shaders", "weave_parcels_refused_image_start", "weave_parcels_refused_bda", "weave_parcels_refused_copies", "weave_parcels_refused_ring", "weave_parcels_refused_freed", "weave_parcels_refused_late", "weave_parcels_refused_capture", "weave_parcels_gate_skipped", "weave_strands_spliced", "weave_strands_cut", "weave_draws_spliced", "weave_draws_own", "weave_holes", "weave_holes_buffers", "weave_holes_ring", "weave_slab_refused", "weave_safepoints", "weave_placements_skipped", "weave_page_chains_fallbacks", "weave_keep_taken", "weave_keep_uploads", "weave_keep_pending", "hot_pages", "hot_new", "hot_lapsed", "hot_skipped", "hot_head_kept", "hot_full_kept", "hot_bda_read", "hot_regions_full", "hot_holes", "hot_lifts", "hot_lift_writes", "hot_hole_faults", "snap_marks", "snap_notes", "snap_copies", "snap_pages", "snap_flushes", "snap_close_copied", "snap_close_dropped", "snap_no_slot", "snap_served_now", "snap_served_wait", "snap_served_flush", "snap_declined", "snap_window_pages", "snap_verified", "snap_mismatch", "args_uploads", "weave_reclaims_skipped", "weave_index_lists", "weave_marked_parts", "weave_skip_tallies", "snap_coarse_passed", "weave_turn_list_parts", "weave_turn_list_events", "weave_turn_list_verified", "weave_turn_list_mismatch", "weave_indirect_tables", "weave_indirect_refused", "weave_indirect_cpu", "weave_indirect_verified", "weave_indirect_mismatch", "self_serve_tried", "self_serve_would", "self_serve_no_slot", "self_serve_partial", "self_serve_torn", "self_serve_tick", "self_serve_mapping", "self_serve_unarmed", "self_serve_writing", "self_serve_ranges", "self_serve_image", "self_serve_readback", "self_serve_region_busy", "self_serve_changed", "self_serve_write_backs", "self_serve_not_gpu", "self_serve_backing", "self_serve_ready", "self_served", "self_serve_compared", "self_serve_unsettled", "self_serve_mismatch", "self_serve_planted", "self_serve_retired", "self_serve_retired_early", "self_serve_na_skipped", "weave_contract_strands", "weave_contract_today", "weave_contract_declines", "weave_contract_marked", "weave_contract_own_parts", "weave_contract_checked", "weave_contract_mismatch", "weave_contract_others", "weave_contract_planted", "weave_secondaries", "weave_secondaries_recorded", "weave_secondaries_unused", "weave_secondaries_passes", "weave_secondaries_formats", "weave_secondaries_stencil", "weave_secondaries_failed", "weave_secondaries_moved", "weave_lean_lists", "weave_lean_lists_in", "weave_lean_lists_out", "weave_lean_keys", "weave_lean_keys_kept", "weave_lean_keys_verified", "weave_lean_key_mismatches", "xpr_miss_table_wait"};

inline std::atomic<uint64_t> g_values[Count];
// The render thread's counts: it is their only writer, so an increment needs no locked
// instruction (a locked add also drains the store buffer). Readers add both (Value).
inline std::atomic<uint64_t> g_render_values[Count];
inline thread_local bool     g_single_writer = false; // set on the render thread (live-control.h Start)
// Local diagnostic (KYTY_DISPATCH_KEYS): classify every dispatch against last frame's (renderCompute.cpp).
inline std::atomic_bool g_dispatch_keys_on {std::getenv("KYTY_DISPATCH_KEYS") != nullptr};
// Live `vma <path>`: writes the GPU allocator's detailed statistics (set by vma.cpp).
inline void (*g_vma_report)(const char* path) = nullptr;
// Live "images <path>": the texture cache's images as a tab-separated table (TextureCache::WriteReport).
inline void (*g_image_report)(const char* path) = nullptr;
// Live "buffers <path>": the buffer cache's buffers as a tab-separated table (BufferCache::WriteBufferReport).
inline void (*g_buffer_report)(const char* path) = nullptr;
// Live "objects": counts of what the pipeline cache keeps for the session (PipelineCache), and shader modules alive.
inline void (*g_objects_report)(uint64_t id) = nullptr;
inline std::atomic<int64_t> g_shader_modules {0};
// Live "sync": the GPU timelines, deferred submissions and pending guest readbacks (BufferCache::PrintSyncState):
// where a stalled GPU thread waits.
inline void (*g_sync_report)() = nullptr;
// Render thread: the last draw (0) or dispatch shader address.
inline thread_local uint64_t g_last_dispatch_shader = 0;

inline void Add(Id id, uint64_t n = 1) {
	if (g_single_writer) {
		auto& value = g_render_values[id];
		value.store(value.load(std::memory_order_relaxed) + n, std::memory_order_relaxed);
		return;
	}
	g_values[id].fetch_add(n, std::memory_order_relaxed);
}
[[nodiscard]] inline uint64_t Value(size_t id) {
	return g_values[id].load(std::memory_order_relaxed) + g_render_values[id].load(std::memory_order_relaxed);
}

// Per 1 MiB granule (hashed, tagged): what cycles where.
enum GranuleField : uint32_t { GWindowPages, GReprotectPages, GUploadBytes, GUploadCalls, GGpuWrites, GGpuWriteBytes, GFields };
struct Granule {
	std::atomic<uint64_t> tag {0};
	std::atomic<uint64_t> values[GFields] {};
};
inline std::atomic_bool g_granules_on {false};
inline Granule          g_granules[4096];
inline std::atomic<uint64_t> g_granule_overflow {0};

inline void AddGranule(uint64_t address, GranuleField field, uint64_t n) {
	if (!g_granules_on.load(std::memory_order_relaxed)) return;
	const uint64_t key = (address >> 20u) + 1;
	for (uint64_t probe = 0; probe < 8; ++probe) {
		auto& granule = g_granules[(key * 0x9e3779b97f4a7c15ull >> 52u) + probe & 4095u];
		auto  tag     = granule.tag.load(std::memory_order_relaxed);
		if (tag == 0 && granule.tag.compare_exchange_strong(tag, key)) tag = key;
		if (tag != key) continue;
		granule.values[field].fetch_add(n, std::memory_order_relaxed);
		return;
	}
	g_granule_overflow.fetch_add(1, std::memory_order_relaxed);
}

// PM4 packets per opcode (render thread; relaxed atomics so the live thread can read).
inline std::atomic<uint64_t> g_pm4[256];
inline void AddPm4(uint32_t opcode) {
	// Only the render thread counts: no locked add. (A speculation's threads and state pass skip it: their unlocked adds
	// to the render thread's counts moved its cache lines between up to ten threads on every packet.)
	// (KYTY_SPECULATE unset or 0: only the render thread runs packets; the global first, no thread-local read.)
	if (kyty_local_speculate_mode.load(std::memory_order_relaxed) != 0 && !g_single_writer) return;
	auto& value = g_pm4[opcode & 0xffu];
	value.store(value.load(std::memory_order_relaxed) + 1, std::memory_order_relaxed);
}
// `n` packets of one opcode at once (the weave's skip of a spliced part, KYTY_WEAVE_TURN_CUTS bit 8).
inline void AddPm4(uint32_t opcode, uint64_t n) {
	if (kyty_local_speculate_mode.load(std::memory_order_relaxed) != 0 && !g_single_writer) return;
	auto& value = g_pm4[opcode & 0xffu];
	value.store(value.load(std::memory_order_relaxed) + n, std::memory_order_relaxed);
}

} // namespace LiveCounters
