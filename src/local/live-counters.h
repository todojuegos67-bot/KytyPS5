#pragma once
// Local diagnostic event counters (printed per frame by the live `measure` command).
// Relaxed increments from any thread.

#include <atomic>
#include <cstdint>
#include <chrono>
#include <cstdlib>

#include "local/diag-barato.h"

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
	RbQueueInflight,       // ... waiting only for their last writer (KYTY_READBACK_QUEUE=2)
	RbQueueVerified,       // copy-engine copies compared with a graphics-queue copy (mode 3)
	RbQueueMismatch,       // ... that differed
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
	AliasRebuilds,         // rebuilds of the guest backing alias intervals (IsUniqueGuestBackingRange)
	AliasRebuildUs,        // ... their time in microseconds
	AliasMaps,             // ... guest mappings summed over the rebuilds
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
	ImageInitUs,           // render thread: TextureCache::InitializeImage (uploads), microseconds
	BufferSyncUs,          // render thread: BufferCache::SynchronizeBuffer past its clean check, microseconds
	DrawUs,                // render thread: RenderExecutor::ExecutePreparedDraw, microseconds
	RegionSyncUs,          // render thread: BufferCache::SynchronizeRegionRequest past its skip check, microseconds
	AsyncDrawWaitUs,       // render thread: draws waiting for a pipeline a worker compiles (KYTY_ASYNC_DRAW_PIPELINES), microseconds
	AsyncDrawSkips,        // ... draws skipped because their pipeline was still compiling
	QueueLockUs,           // render thread: waits for the submission queue's lock (GuestGpu::ThreadRun), microseconds
	TranslateUs,           // render thread: shader translations it waited for (PipelineCache, WaitCompile), microseconds
	Translates,            // ... their count
	ComputePipelineUs,     // render thread: compute pipelines created synchronously, microseconds
	ComputePipelines,      // ... their count
	GraphicsPipelineUs,    // render thread: graphics pipelines created synchronously, microseconds
	GraphicsPipelines,     // ... their count
	FlipSlotWaitUs,        // render thread: waits for a free video-out flip slot (presents behind), microseconds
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
	SparseUploadPieces,    // pieces (mapped parts and holes) of partly unmapped image spans pushed as copies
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
	TableWrittenMemo,      // written V#s of table dispatches and draws taken from the memo (no ObtainBuffer; TableBlocks)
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
	TableGatherMemoHits,   // KYTY_TABLE_GATHER_MEMO (table-xpr.inc TableGather): V#s whose words equalled the last gathered at their index (no hash)
	Pm4RegfileFast,        // KYTY_PM4_REGFILE: indirect-table register values stored without their handler call (raw / ign)
	Pm4RegfileMismatch,    // ... KYTY_PM4_REGFILE=2: values whose handler result differed from the plain store (must stay 0)
	UploadLaneRuns,        // KYTY_UPLOAD_LANES: runs whose write protections were split over the two upload lanes
	UploadLaneJobs,        // ... protection jobs the second lane ran
	UploadLaneMismatch,    // ... =3: order-rule violations found (must stay 0)
	UploadLaneJoinUs,      // ... the worker's wait for the second lane after its own lane's jobs, us
	UploadLaneFutexJoins,  // ... joins that outlasted the spin and slept on the futex
	UploadSleeps,
	SpinGateShuts,
	UploadHelpUs,
	EagerWritten,           // live eager_feedback: completed snapshots written back before any fault
	EagerStale,             // ... dropped: the slot invalidated (a later GPU write) or reused
	EagerClean,             // ... dropped: no GPU-modified page left (a fault or a CPU write took it first)
	EagerRefused,           // ... refused by TryGuestReadFromFeedback (a pending readback, unregistered, ...)
	EagerVerified,          // live eager_feedback_verify N: write-backs checked against a synchronous readback
	EagerMismatch,          // ... whose snapshot bytes differed (zero is the bar)
	FeedbackBatches,        // copy-feedback batches recorded as an open buffer closed (KYTY_FEEDBACK_BATCH)
	XprStoreUs,             // (giro) render thread: whole NativeXprStore, us
	XprPipelineUs,          // (giro) ... of it, the pipeline variant lookup/creation call, us
	TableStoreUs,           // (giro) render thread: whole TableStore (store of a table variant), us
	// Copiado de DevList1454/KytyPS5 (weave-base, GPL-2): contadores del scout y del weave.
	RecordSleeps,
	ReadGuardFaults,
	ReadGuardSettles,
	ReadHotLocks,
	ReadHotCools,
	ReadHotFull,
	UnmappedUploadBytes,
	Presents,
	PresentsReplaced,
	PresentsNotDue,
	ReadGuardRaces,
	RbSpans,
	GuestBarrierCs,
	GuestBarrierGfx,
	GuestBarrierCache,
	GuestBarrierRelease,
	ScoutChecks,
	ScoutUsed,
	ScoutLostNoView,
	ScoutLostMissing,
	ScoutLostIdentity,
	ScoutLostPair,
	ScoutLostRegisters,
	ScoutLostEpoch,
	ScoutLostWatched,
	ScoutMismatches,
	ScoutMismatchRefused,
	ScoutMismatchSlots,
	ScoutMismatchWords,
	ScoutMismatchLod,
	ScoutMismatchEntries,
	ScoutSubmissions,
	ScoutDrawPackets,
	ScoutTickets,
	ScoutTicketWords,
	ScoutNotTable,
	ScoutNoView,
	ScoutConstant,
	ScoutBehind,
	ScoutRefused,
	ScoutShort,
	ScoutTooBig,
	ScoutWaitsPassed,
	ScoutWaitsStopped,
	ScoutRewinds,
	ScoutAbandoned,
	ScoutLeadStalls,
	ScoutFeedFull,
	ScoutNoViewOther,
	ScoutLostWritten,
	ScoutMissUnwalked,
	ScoutMissTicket,
	ScoutMissNotNative,
	ScoutMissContinuation,
	ScoutMissNotTable,
	ScoutMissConstant,
	ScoutMissBehind,
	ScoutMissNoViewEmpty,
	ScoutMissNoViewOther,
	ScoutMissRefused,
	ScoutMissShort,
	ScoutMissTooBig,
	ScoutMissFenced,
	ScoutBackingRanges,
	ScoutBackingTickets,
	ScoutUsedBacking,
	ScoutLostDirty,
	ScoutLostChanged,
	ScoutWriteBacks,
	ScoutLostWriteBack,
	ScoutWaitChecks,
	ScoutWaitChanged,
	ScoutWaitOther,
	ScoutMismatchApply,
	ScoutApplyRuns,
	ScoutApplySegments,
	ScoutStoodDown,
	ScoutFenced,
	SerialsUnattributed,
	SerialsSkipped,
	SerialsUnsafe,
	SerialsExtra,
	TableMemoHits,
	TableMemoVerified,
	TableMemoMismatch,
	DrawIndirectTables,
	DrawIndirectVerified,
	DrawIndirectMismatch,
	SpecOneSetVerified,
	SpecOneSetMismatch,
	KeptPasses,
	FillBufferClears,
	SpecWalkDirect,
	SpecCommitVerified,
	SpecCommitMismatch,
	AddressSpaceBusyWaitKt,
	AddressSpaceUnmapWaitKt,
	AddressSpaceUnmapCallKt,
	AddressSpaceMapCallKt,
	AddressSpaceTrimKt,
	GuestSyncQueueKt,
	GuestSyncRunKt,
	GuestSyncWakeKt,
	SpecThreadGpuFaults,
	SpecIndirectTableChanged,
	SpecCpuDirtyStopsDefinite,
	SpecCpuDirtyStopsMaybe,
	SpecCopyJournaledN,
	SpecCopyIntoImageN,
	SpecGpuCopyIntoImageN,
	SpecFillIntoImageN,
	SpecImageOpenWritesN,
	SpecImageOpenWritesReusedN,
	SpecTargetOpenWritesN,
	SpecPendingReuseRefusedN,
	SpecStencilModifiedStops,
	SpecTargetStencilN,
	SpecImageGoneInBeforeN,
	SpecPendingReuseFreshN,
	SpecImageUnregisteredStops,
	SpecChangedImageStamped,
	SpecChangedHullHits,
	SpecChangedHullSkips,
	SpecChangedFromChecked,
	Rp1Handed,
	Rp1Failed,
	Wa1Queued,
	AsSerialBroadStale,
	SpecCompletedKeptSnapshotN,
	SpecCompletedKeptWholeN,
	SpecCompletedStopDiffersN,
	TexcacheDrainsN,
	TexcacheDrainNs,
	SpecPoolLayersPassDirtyN,
	SpecPoolLayersPassUnmappedN,
	SpecPoolLayersStopDirtyN,
	SpecPoolLayersStopUnmappedN,
	SpecPoolLayersSpanUnknownN,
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
	SpecPoolLayersRefusedBusyN,
	SpecPoolLayersNontargetCleanN,
	SpecPoolLayersHeldReadN,
	SpecPoolLayersTryReadN,
	SpecPoolLayersHeldSharedN,
	SpecPairPushFitTaken,
	SpecPairPushFitPending,
	SpecPairPushFitPsRefused,
	SpecPairPushFitNoGain,
	SpecPairPushFitVsRefused,
	SpecPairPushFitOtherCursor,
	SpecPairPushFitDraws,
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
	SpecPairRefusedHolesN,
	WeaveParcels,
	WeaveParcelsOpened,
	WeaveParcelsRefusedRegisters,
	WeaveParcelsRefusedMapping,
	WeaveParcelsRefusedShaders,
	WeaveParcelsRefusedImageStart,
	WeaveParcelsRefusedBda,
	WeaveParcelsRefusedCopies,
	WeaveParcelsRefusedRing,
	WeaveParcelsRefusedFreed,
	WeaveParcelsRefusedLate,
	WeaveParcelsRefusedCapture,
	WeaveParcelsGateSkipped,
	WeaveStrandsSpliced,
	WeaveStrandsCut,
	WeaveDrawsSpliced,
	WeaveDrawsOwn,
	WeaveHoles,
	WeaveHolesBuffers,
	WeaveHolesRing,
	WeaveSlabRefused,
	WeaveSafepoints,
	WeavePlacementsSkipped,
	WeavePageChainsFallbacks,
	WeaveKeepTaken,
	WeaveKeepUploads,
	WeaveKeepPending,
	HotPages,
	HotNew,
	HotLapsed,
	HotSkipped,
	HotHeadKept,
	HotFullKept,
	HotBdaRead,
	HotRegionsFull,
	HotHoles,
	HotLifts,
	HotLiftWrites,
	HotHoleFaults,
	SnapMarks,
	SnapNotes,
	SnapCopies,
	SnapPages,
	SnapFlushes,
	SnapCloseCopied,
	SnapCloseDropped,
	SnapNoSlot,
	SnapServedNow,
	SnapServedWait,
	SnapServedFlush,
	SnapDeclined,
	SnapWindowPages,
	SnapVerified,
	SnapMismatch,
	ArgsUploads,
	WeaveReclaimsSkipped,
	WeaveIndexLists,
	WeaveMarkedParts,
	WeaveSkipTallies,
	SnapCoarsePassed,
	WeaveTurnListParts,
	WeaveTurnListEvents,
	WeaveTurnListVerified,
	WeaveTurnListMismatch,
	WeaveIndirectTables,
	WeaveIndirectRefused,
	WeaveIndirectCpu,
	WeaveIndirectVerified,
	WeaveIndirectMismatch,
	SelfServeTried,
	SelfServeWould,
	SelfServeNoSlot,
	SelfServePartial,
	SelfServeTorn,
	SelfServeTick,
	SelfServeMapping,
	SelfServeUnarmed,
	SelfServeWriting,
	SelfServeRanges,
	SelfServeImage,
	SelfServeReadback,
	SelfServeRegionBusy,
	SelfServeChanged,
	SelfServeWriteBacks,
	SelfServeNotGpu,
	SelfServeBacking,
	SelfServeReady,
	SelfServed,
	SelfServeCompared,
	SelfServeUnsettled,
	SelfServeMismatch,
	SelfServePlanted,
	SelfServeRetired,
	SelfServeRetiredEarly,
	SelfServeNaSkipped,
	WeaveContractStrands,
	WeaveContractToday,
	WeaveContractDeclines,
	WeaveContractMarked,
	WeaveContractOwnParts,
	WeaveContractChecked,
	WeaveContractMismatch,
	WeaveContractOthers,
	WeaveContractPlanted,
	WeaveSecondaries,
	WeaveSecondariesRecorded,
	WeaveSecondariesUnused,
	WeaveSecondariesPasses,
	WeaveSecondariesFormats,
	WeaveSecondariesStencil,
	WeaveSecondariesFailed,
	WeaveSecondariesMoved,
	WeaveLeanLists,
	WeaveLeanListsIn,
	WeaveLeanListsOut,
	WeaveLeanKeys,
	WeaveLeanKeysKept,
	WeaveLeanKeysVerified,
	WeaveLeanKeyMismatches,
	Count
};

inline constexpr const char* Names[Count] = {
    "window_faults", "window_pages", "write_faults", "read_faults", "reprotects", "reprotect_pages", "unprotects", "unprotect_pages", "protect_calls", "protect_calls_render", "upload_copies", "upload_bytes", "sync_downloads", "async_readbacks", "readback_detaches", "readback_evictions", "dispatch_after_dispatch", "dispatch_same_shader", "pm4_suspends", "submission_requeues", "guest_commands", "render_read_faults", "srt_watched_reads", "submission_slices", "buffer_registrations", "bda_rebuilds", "region_syncs", "region_skips", "bda_full_syncs", "bda_range_calls", "bda_ranges", "bda_range_mib", "protect_calls_gfx", "sync_reads_guest", "sync_reads_render", "rb_reject_size", "rb_reject_backing", "rb_reject_image", "rb_reject_capacity", "rb_queue_done", "rb_queue_inflight", "rb_queue_verified", "rb_queue_mismatch", "indirect_tables", "direct_draws", "mesh_draws", "backing_read_bytes", "backing_read_us", "xpr_tries", "xpr_hits", "xpr_miss_key", "xpr_miss_state", "xpr_miss_target", "xpr_miss_validate", "xpr_stores", "vblanks", "async_image_bytes", "backing_lock_waits", "backing_lock_wait_us", "backing_hold_zero_us", "backing_hold_write_us", "backing_hold_map_us", "alias_rebuilds", "alias_rebuild_us", "alias_maps", "unmap_finishes", "unmap_finish_us", "partial_dirty_faults", "partial_uploads", "partial_upload_bytes", "partial_fallbacks", "partial_unmaps", "stale_protect_repairs", "readback_parts", "gpu_range_entries", "texture_unmaps", "texture_unmap_us", "texture_unmap_deletes", "full_uploads", "full_upload_bytes", "async_pipelines", "xpr_store_pending", "dispatch_key_new", "dispatch_key_same", "dispatch_key_changed", "draw_key_new", "draw_key_same", "xpr_direct_tries", "xpr_direct_hits", "xpr_stored", "xpr_refuse_program", "xpr_refuse_reads", "xpr_refuse_bind", "xpr_refuse_draw", "xpr_relocated", "xpr_relocated_stored", "depth_overlaps", "depth_overlap_bytes", "xpr_miss_blocked", "xpr_miss_refused", "xpr_miss_unseen", "xpr_miss_budget", "readback_regions", "table_draws", "table_evals", "table_stores", "table_continued", "table_store_variant", "table_store_targets", "table_refused_sets", "table_dispatches", "table_registered", "render_passes", "writeback_skips", "backing_write_waits", "backing_write_wait_us", "gc_image_deletes", "gc_buffer_deletes", "image_refills", "image_refill_bytes", "image_init_us", "buffer_sync_us", "draw_us", "region_sync_us", "async_draw_wait_us", "async_draw_skips", "queue_lock_us", "translate_us", "translates", "compute_pipeline_us", "compute_pipelines", "graphics_pipeline_us", "graphics_pipelines", "flip_slot_wait_us", "inorder_uploads", "inorder_upload_bytes", "level_refreshes", "level_skipped_bytes", "table_no_set", "table_draw_native", "table_store_deferred", "upload_wait_us", "upload_busy_us", "record_wait_us", "upload_call_us", "upload_shared_runs", "upload_guard_stops", "sparse_upload_pieces", "table_proof_mismatches", "table_ring_copies", "table_ring_bytes", "table_ring_shared", "table_ring_shared_bytes", "rb_narrowed", "rb_window_narrowed", "unmap_buffer_deletes", "bda_fault_pages", "backing_span_writes", "discarded_gpu_bytes", "guest_move_bytes", "guest_move_same_bytes", "guest_move_gpu_bytes", "unmap_buffer_splits", "unmap_split_freed_bytes", "table_written_memo", "shortcut_mismatches", "remapped_views", "write_back_retries", "remap_window_writes", "download_pages_released", "address_space_holds", "address_space_hold_kt", "address_space_waits", "address_space_wait_kt", "address_space_wait_kt_render", "address_space_unmap_hold_kt", "address_space_busy_waits", "gpu_unmap_kt", "gpu_map_kt", "placeholder_calls", "placeholder_kt", "parked_unmaps", "parked_releases", "parked_splits", "timeline_queries", "timeline_queries_render", "table_gather_memo_hits", "pm4_regfile_fast", "pm4_regfile_mismatch", "upload_lane_runs", "upload_lane_jobs", "upload_lane_mismatch", "upload_lane_join_us", "upload_lane_futex_joins", "upload_sleeps", "spin_gate_shuts", "upload_help_us", "eager_written", "eager_stale", "eager_clean", "eager_refused", "eager_verified", "eager_mismatch", "feedback_batches", "xpr_store_us", "xpr_pipeline_us", "table_store_us", "record_sleeps", "read_guard_faults", "read_guard_settles", "read_hot_locks", "read_hot_cools", "read_hot_full", "unmapped_upload_bytes", "presents", "presents_replaced", "presents_not_due", "read_guard_races", "rb_spans", "gb_cs", "gb_gfx", "gb_cache", "gb_release", "scout_checks", "scout_used", "scout_lost_noview", "scout_lost_missing", "scout_lost_identity", "scout_lost_pair", "scout_lost_registers", "scout_lost_epoch", "scout_lost_watched", "scout_mismatches", "scout_mm_refused", "scout_mm_slots", "scout_mm_words", "scout_mm_lod", "scout_mm_entries", "scout_submissions", "scout_draw_packets", "scout_tickets", "scout_ticket_words", "scout_not_table", "scout_noview", "scout_constant", "scout_behind", "scout_refused", "scout_short", "scout_too_big", "scout_waits_passed", "scout_waits_stopped", "scout_rewinds", "scout_abandoned", "scout_lead_stalls", "scout_feed_full", "scout_noview_other", "scout_lost_written", "scout_miss_unwalked", "scout_miss_ticket", "scout_miss_not_native", "scout_miss_continuation", "scout_miss_not_table", "scout_miss_constant", "scout_miss_behind", "scout_miss_noview_empty", "scout_miss_noview_other", "scout_miss_refused", "scout_miss_short", "scout_miss_too_big", "scout_miss_fenced", "scout_backing_ranges", "scout_backing_tickets", "scout_used_backing", "scout_lost_dirty", "scout_lost_changed", "scout_write_backs", "scout_lost_write_back", "scout_wait_checks", "scout_wait_changed", "scout_wait_other", "scout_mm_apply", "scout_apply_runs", "scout_apply_segments", "scout_stood_down", "scout_fenced", "serials_unattributed", "serials_skipped", "serials_unsafe", "serials_extra", "table_memo_hits", "table_memo_verified", "table_memo_mismatch", "draw_indirect_tables", "draw_indirect_verified", "draw_indirect_mismatch", "spec_one_set_verified", "spec_one_set_mismatch", "kept_passes", "fill_buffer_clears", "spec_walk_direct", "spec_commit_verified", "spec_commit_mismatch", "address_space_busy_wait_kt", "address_space_unmap_wait_kt", "address_space_unmap_call_kt", "address_space_map_call_kt", "address_space_trim_kt", "guest_sync_queue_kt", "guest_sync_run_kt", "guest_sync_wake_kt", "spec_thread_gpu_faults", "spec_indirect_table_changed", "spec_cpu_dirty_stops_definite", "spec_cpu_dirty_stops_maybe", "spec_copy_journaled_n", "spec_copy_into_image_n", "spec_gpu_copy_into_image_n", "spec_fill_into_image_n", "spec_image_open_writes_n", "spec_image_open_writes_reused_n", "spec_target_open_writes_n", "spec_pending_reuse_refused_n", "spec_stencil_modified_stops", "spec_target_stencil_n", "spec_image_gone_in_before_n", "spec_pending_reuse_fresh_n", "spec_image_unregistered_stops", "spec_changed_image_stamped", "spec_changed_hull_hits", "spec_changed_hull_skips", "spec_changed_from_checked", "rp1_handed", "rp1_failed", "wa1_queued", "as_serial_broad_stale", "spec_completed_kept_snapshot_n", "spec_completed_kept_whole_n", "spec_completed_stop_differs_n", "texcache_drains_n", "texcache_drain_ns", "spec_pool_layers_pass_dirty_n", "spec_pool_layers_pass_unmapped_n", "spec_pool_layers_stop_dirty_n", "spec_pool_layers_stop_unmapped_n", "spec_pool_layers_span_unknown_n", "spec_pool_layers_refused_sampled_n", "spec_pool_layers_refused_storage_n", "spec_pool_layers_refused_transfer_n", "spec_pool_layers_refused_general_n", "spec_pool_layers_refused_folded_n", "spec_pool_layers_refused_other_access_n", "spec_pool_layers_refused_pending_target_n", "spec_pool_layers_refused_pending_slot_n", "spec_pool_layers_refused_completed_n", "spec_pool_layers_refused_kind_n", "spec_pool_layers_refused_busy_n", "spec_pool_layers_nontarget_clean_n", "spec_pool_layers_held_read_n", "spec_pool_layers_try_read_n", "spec_pool_layers_held_shared_n", "spec_pair_push_fit_taken", "spec_pair_push_fit_pending", "spec_pair_push_fit_ps_refused", "spec_pair_push_fit_no_gain", "spec_pair_push_fit_vs_refused", "spec_pair_push_fit_other_cursor", "spec_pair_push_fit_draws_n", "spec_pair_dense_taken", "spec_pair_dense_unreadable", "spec_pair_dense_over_capacity", "spec_pair_dense_refused_other", "spec_pair_dense_wide", "spec_pair_dense_shape_drops", "spec_pair_dense_set_misses", "spec_pair_dense_shape_refused", "spec_pair_dense_set_differ", "spec_pair_dense_compiles", "spec_pair_dense_compile_us", "spec_pair_dense_refused_indirect_off", "spec_pair_dense_refused_keys", "spec_pair_dense_root_form", "spec_pair_dense_root_roots", "spec_pair_dense_root_image", "spec_pair_dense_root_search", "spec_pair_dense_root_elements", "spec_pair_dense_root_address", "spec_pair_dense_root_candidate", "spec_pair_dense_root_push", "spec_pair_refused_holes_n", "weave_parcels", "weave_parcels_opened", "weave_parcels_refused_registers", "weave_parcels_refused_mapping", "weave_parcels_refused_shaders", "weave_parcels_refused_image_start", "weave_parcels_refused_bda", "weave_parcels_refused_copies", "weave_parcels_refused_ring", "weave_parcels_refused_freed", "weave_parcels_refused_late", "weave_parcels_refused_capture", "weave_parcels_gate_skipped", "weave_strands_spliced", "weave_strands_cut", "weave_draws_spliced", "weave_draws_own", "weave_holes", "weave_holes_buffers", "weave_holes_ring", "weave_slab_refused", "weave_safepoints", "weave_placements_skipped", "weave_page_chains_fallbacks", "weave_keep_taken", "weave_keep_uploads", "weave_keep_pending", "hot_pages", "hot_new", "hot_lapsed", "hot_skipped", "hot_head_kept", "hot_full_kept", "hot_bda_read", "hot_regions_full", "hot_holes", "hot_lifts", "hot_lift_writes", "hot_hole_faults", "snap_marks", "snap_notes", "snap_copies", "snap_pages", "snap_flushes", "snap_close_copied", "snap_close_dropped", "snap_no_slot", "snap_served_now", "snap_served_wait", "snap_served_flush", "snap_declined", "snap_window_pages", "snap_verified", "snap_mismatch", "args_uploads", "weave_reclaims_skipped", "weave_index_lists", "weave_marked_parts", "weave_skip_tallies", "snap_coarse_passed", "weave_turn_list_parts", "weave_turn_list_events", "weave_turn_list_verified", "weave_turn_list_mismatch", "weave_indirect_tables", "weave_indirect_refused", "weave_indirect_cpu", "weave_indirect_verified", "weave_indirect_mismatch", "self_serve_tried", "self_serve_would", "self_serve_no_slot", "self_serve_partial", "self_serve_torn", "self_serve_tick", "self_serve_mapping", "self_serve_unarmed", "self_serve_writing", "self_serve_ranges", "self_serve_image", "self_serve_readback", "self_serve_region_busy", "self_serve_changed", "self_serve_write_backs", "self_serve_not_gpu", "self_serve_backing", "self_serve_ready", "self_served", "self_serve_compared", "self_serve_unsettled", "self_serve_mismatch", "self_serve_planted", "self_serve_retired", "self_serve_retired_early", "self_serve_na_skipped", "weave_contract_strands", "weave_contract_today", "weave_contract_declines", "weave_contract_marked", "weave_contract_own_parts", "weave_contract_checked", "weave_contract_mismatch", "weave_contract_others", "weave_contract_planted", "weave_secondaries", "weave_secondaries_recorded", "weave_secondaries_unused", "weave_secondaries_passes", "weave_secondaries_formats", "weave_secondaries_stencil", "weave_secondaries_failed", "weave_secondaries_moved", "weave_lean_lists", "weave_lean_lists_in", "weave_lean_lists_out", "weave_lean_keys", "weave_lean_keys_kept", "weave_lean_keys_verified", "weave_lean_key_mismatches"};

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
// Adds the scope's duration in microseconds to a counter (the SLOW Frame line's phases).
// (diag-barato, reloj-tsc) __rdtsc() once the TSC is calibrated against steady_clock (first second of use; invariant TSC
// only; KYTY_RELOJ_TSC=0: steady_clock always): the same microseconds, truncated per scope, without two QPC reads.
struct ScopedUs {
	Id       id;
	bool     tsc;
	uint64_t start;
	explicit ScopedUs(Id id): id(id), tsc(DiagBarato::RelojTsc()), start(tsc ? __rdtsc() : static_cast<uint64_t>(DiagBarato::SteadyNs())) {}
	~ScopedUs() {
		if (tsc) {
			const uint64_t end = __rdtsc();
			Add(id, end > start ? static_cast<uint64_t>(static_cast<double>(end - start) *
			                                            DiagBarato::g_flags.us_per_tick.load(std::memory_order_relaxed))
			                    : 0);
			return;
		}
		const int64_t now = DiagBarato::SteadyNs();
		Add(id, now > static_cast<int64_t>(start) ? static_cast<uint64_t>((now - static_cast<int64_t>(start)) / 1000) : 0);
		if (DiagBarato::RelojCalibrando()) DiagBarato::Calibrar();
	}
};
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
	// Only the render thread counts: no locked add.
	auto& value = g_pm4[opcode & 0xffu];
	value.store(value.load(std::memory_order_relaxed) + 1, std::memory_order_relaxed);
}
// `n` packets of `opcode` at once (the weave's parcels, weave-order.inc; adaptado de DevList1454/KytyPS5, GPL-2).
inline void AddPm4(uint32_t opcode, uint64_t n) {
	auto& value = g_pm4[opcode & 0xffu];
	value.store(value.load(std::memory_order_relaxed) + n, std::memory_order_relaxed);
}

} // namespace LiveCounters
