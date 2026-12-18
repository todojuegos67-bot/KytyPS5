#ifndef EMULATOR_SRC_GRAPHICS_HOST_GPU_RENDERER_BUFFERCACHE_H_
#define EMULATOR_SRC_GRAPHICS_HOST_GPU_RENDERER_BUFFERCACHE_H_

#include "local/weave.h" // wolv-weave-b (2f)
#include "local/weave-draw.h" // wolv-weave-b (2f-b): las losas de los workers
#include "common/abi.h"
#include "common/common.h"
#include "common/lruCache.h"
#include "common/slotVector.h"
#include "graphics/host_gpu/memoryTracker.h"
#include "graphics/host_gpu/rangeSet.h"
#include "graphics/host_gpu/renderer/cache/bufSingle.h"
#include "graphics/host_gpu/renderer/cache/bufferCachePages.h"
#include "graphics/host_gpu/renderer/cache/faultManager.h"
#include "graphics/host_gpu/renderer/cache/multiLevelPageTable.h"
#include "graphics/host_gpu/renderer/cache/streamBuffer.h"
#include "graphics/host_gpu/renderer/cache/weaveEpochs.h"

#include <array>
#include <atomic>
#include <deque>
#include <functional>
#include <map>
#include <memory>
#include <mutex>
#include <shared_mutex>
#include <unordered_map>
#include <unordered_set>
#include <span>
#include <string>
#include <unordered_map>
#include <chrono>
#include <utility>
#include <vector>
#include <thread>

namespace Libs::Graphics {

// KYTY_UPLOAD_WORKER: the number of upload reads queued so far (0 when off), and a wait until the
// reads before that number are done (bufferCache.cpp).
[[nodiscard]] uint64_t UploadWorkerPushed();
void                   WaitUploadWorker(uint64_t upto);

// v445o (KYTY_SYNC_STATS_LOCAL): adds the calling thread's per-sync [floor] counts to the shared
// counters (bufferCache.cpp RecordSync). Called at every guest flip.
void FoldSyncCounters() noexcept;

struct GraphicContext;
class CommandScheduler;
class TextureCache;

using BufferId = Common::SlotId;
inline constexpr BufferId NULL_BUFFER_ID {0};

struct ReadbackCauseSample; // bufferCache.cpp (KYTY_READBACK_CAUSE)
struct ExactVerifySample;   // bufferCache.cpp (KYTY_EXACT_WRITE_RANGES_VERIFY)

// The tick of the latest early SRT wait (copy of a few bytes), to label the GPU thread's waits.
extern std::atomic<uint64_t> g_srt_last_early_tick;

class BufferCache {
public:
	// Buffers unregistered so far (a join retires the buffers it absorbs; unmaps and the collector
	// delete them): a draw or dispatch whose bindings were resolved before the count moved may
	// hold a retired buffer (KYTY_REBIND_AFTER_JOIN, RenderExecutor).
	[[nodiscard]] uint64_t UnregisterEpoch() const noexcept { return m_unregister_epoch; }

	// ---- wolv-weave-b pieza (d) (KYTY_WEAVE): registro de buferes por epocas. Adaptado de DevList1454/KytyPS5
	// (weave-base 7bc1a47b2, BufferCache: RegistrationEpoch, RegisteredSince, RegisteredSinceExact,
	// RegionRegistrationEpoch, RegisteredBuffer, GetBufferIfLive, TouchSpeculated), GPL-2 (weaveEpochs.h). Kept only
	// when KYTY_WEAVE was on when the cache was made; without it the epochs are 0 and every "since" answers true (a
	// weave commit then refuses: nothing is proven). The GPU thread alone registers; the epochs may be read anywhere.
	// buf-single: an offloaded buffer's pages are owned to the PageManager's mirror (HasReadWatchers): a weave read of
	// them refuses there; its registration is a registration as any.
	[[nodiscard]] bool     WeaveEpochsOn() const noexcept { return m_weave_regs != nullptr; }
	[[nodiscard]] uint64_t RegistrationEpoch() const noexcept { return m_weave_regs ? m_weave_regs->Epoch() : 0; }
	[[nodiscard]] uint64_t RegionRegistrationEpoch(uint64_t vaddr) const noexcept {
		return m_weave_regs ? m_weave_regs->RegionEpoch(vaddr) : 0;
	}
	// A buffer registered or unregistered in the tracker regions of the range since `epoch`.
	[[nodiscard]] bool RegisteredSince(uint64_t vaddr, uint64_t size, uint64_t epoch) const noexcept {
		return !m_weave_regs || m_weave_regs->Since(vaddr, size, epoch);
	}
	// The same over the range's 16 KiB granules (the GPU thread's).
	[[nodiscard]] bool RegisteredSinceExact(uint64_t vaddr, uint64_t size, uint64_t epoch) const {
		return !m_weave_regs || m_weave_regs->SinceExact(vaddr, size, epoch);
	}
	// The registered buffer FindBuffer would take for the range (its page-table entry read once), or the null id. GPU
	// thread (a worker reads the entry the same way only with the weave's slot holds, weave.h).
	[[nodiscard]] BufferId RegisteredBuffer(uint64_t vaddr, uint64_t size);
	// wolv-weave-b (2c): ObtainBuffer de un worker del weave (dentro de su DrawScope), sin crear ni subir nada: el bufer y
	// desplazamiento que ObtainBuffer daria para una lectura que no sube, copia ni cambia nada; si no, {nullptr, 0} y el
	// motivo (la parcela se desconfia). El uso del bufer (TouchBuffer, last_use_tick) lo hace el hilo GPU al empalmar.
	enum class WeaveBufferMiss : uint8_t { None, Written, Texel, Offload, Invalid, Null, Zone, Absent, Untracked, Modified, Lazy, Sparse, Shared };
	[[nodiscard]] static const char* WeaveBufferMissName(WeaveBufferMiss miss) noexcept {
		constexpr const char* names[] = {"ninguno", "escrito", "texel", "tex-offload", "rango", "nulo", "zona",
		                                 "bufer-no-creado", "sin-seguimiento", "subida", "residencia", "disperso", "compartido"};
		return names[static_cast<uint32_t>(miss)];
	}
	[[nodiscard]] std::pair<Buffer*, uint64_t> ObtainBufferNoCreate(uint64_t vaddr, uint64_t size, bool is_written,
	                                                               bool is_texel_buffer, BufferId id,
	                                                               WeaveBufferMiss& miss, BufferId* found_id = nullptr,
	                                                               bool* modified = nullptr);
// ---- wolv-weave-b (18-12c) solo weave
	// (18/12 c) La subida como deuda: con `modified` no nulo, una region modificada (CPU o GPU) no es fallo: se da el
	// bufer de la cache y *modified = true; el hilo GPU la sincroniza al empalmar (WeavePayBufferDebt).
	// Hilo GPU, al empalmar y en orden: lo que ObtainBuffer haria para la lectura (SynchronizeBuffer del bufer).
	void WeavePayBufferDebt(BufferId id, uint64_t vaddr, uint64_t size);
	// wolv-weave-c (paso 3): una escritura de bufer de un worker, pagada en orden al empalmar.
	void WeavePayBufferWrite(BufferId id, uint64_t vaddr, uint64_t written_vaddr, uint64_t written_size);
// ---- fin (18-12c)
// ---- wolv-weave-b (17-12) solo weave
	// La subida pequena de un worker al anillo de su losa (como el atajo del stream buffer), su comprobacion al empalmar
	// (hilo GPU) y la linea [weave] subida. Definidas en weaveTurn.cpp (solo las llama el weave).
	[[nodiscard]] std::pair<Buffer*, uint64_t> WeaveStreamCopy(uint64_t vaddr, uint64_t size, bool needs_device_address);
	[[nodiscard]] bool                         WeaveStreamStill(uint64_t vaddr, uint64_t size);
	[[nodiscard]] static std::string           WeaveTakeUploadStats();
// ---- fin (17-12)
	[[nodiscard]] Buffer*  GetBufferIfLive(BufferId id) {
		auto* buffer = m_slot_buffers.try_get(id);
		return buffer != nullptr && !buffer->is_deleted ? buffer : nullptr;
	}
	// A weave translation's use of the buffer, when it is committed (as ObtainBuffer's TouchBuffer).
	void TouchSpeculated(BufferId id) {
		if (auto* buffer = m_slot_buffers.try_get(id); buffer != nullptr && !buffer->is_deleted) TouchBuffer(*buffer);
	}
	// ---- wolv-weave-b (2h) solo weave
	// The splice's use of a buffer a worker read (weaveTurn.cpp): its last-use tick and TouchBuffer, as ObtainBuffer.
	void WeaveCommitUse(BufferId id);
	// ---- fin (2h)
	static constexpr uint32_t CACHING_PAGEBITS  = 14;
	static constexpr uint64_t CACHING_PAGESIZE  = uint64_t {1} << CACHING_PAGEBITS;
	static constexpr uint64_t CACHING_NUMPAGES  = (LOWER_ADDRESS_SIZE + LibKernel::Memory::kExtendedMemorySize) >> CACHING_PAGEBITS;
	static_assert(CACHING_PAGEBITS == BufferCachePages::kPageBits &&
	              CACHING_NUMPAGES == BufferCachePages::kNumPages &&
	              LOWER_ADDRESS_SIZE == BufferCachePages::kLowerAddressSize &&
	              LibKernel::Memory::kExtendedMemoryBase == BufferCachePages::kExtendedMemoryBase,
	              "bufferCachePages.h is out of date");
	static constexpr uint64_t BDA_PAGETABLE_SIZE =
	    CACHING_NUMPAGES * sizeof(vk::DeviceAddress);

	static constexpr uint64_t PageIndex(uint64_t address) {
		return (address < LOWER_ADDRESS_SIZE
		            ? address
		            : address - LibKernel::Memory::kExtendedMemoryBase + LOWER_ADDRESS_SIZE) >>
		       CACHING_PAGEBITS;
	}
	static constexpr uint64_t GuestAddress(uint64_t offset) {
		return offset < LOWER_ADDRESS_SIZE
		           ? offset
		           : offset - LOWER_ADDRESS_SIZE + LibKernel::Memory::kExtendedMemoryBase;
	}

	BufferCache(GraphicContext& graphics, CommandScheduler& scheduler, PageManager& page_manager,
	            TextureCache& texture_cache);
	~BufferCache();
	KYTY_CLASS_NO_COPY(BufferCache);

	void                   InvalidateMemory(uint64_t vaddr, uint64_t size);
	// KYTY_FAULT_BENCH (faultBench.cpp) only: what a read-only sync that finds nothing to upload
	// does to the tracker for the range, and no more: its CPU-dirty pages become CPU-clean and
	// write-watched, so the next CPU write to them faults. Any thread.
	void                   FaultBenchArm(uint64_t vaddr, uint64_t size);
	// RenderContext: what a CPU write fault on [vaddr, vaddr + size) does (buffer cache, texture
	// cache, bindless table), for host code about to write guest memory itself (CopyBuffer).
	std::function<void(uint64_t, uint64_t)> on_cpu_write_range;
	void                   ReadMemory(uint64_t vaddr, uint64_t size, bool is_write = false);
	[[nodiscard]] Buffer&  GetBuffer(BufferId id) { return m_slot_buffers[id]; }
	// v386 [mem-census]: what the cache holds.
	[[nodiscard]] uint64_t TotalUsedMemory() const noexcept { return m_total_used_memory; }
	// KYTY_BUFFER_SPARSE_MB: the size from which game buffers are sparse (0: never), and the bytes of
	// all-zero guest memory not uploaded into them so far.
	static uint64_t BufferSparseBytes();
	static uint64_t SparseZeroSkippedBytes();
	void            CommitSparse(Buffer& buffer, uint64_t vaddr, uint64_t size);
	// KYTY_SPARSE_WRITE_HINT: the guest bytes a known dispatch really writes in a sparse buffer it
	// binds whole as written (Wolverine RT CS 2ea3957af2daf690); set before its bind, cleared after.
	void            PrepareSparseWriteHint(uint64_t shader_hash, const uint32_t* user_sgpr, uint32_t sgpr_count,
	                                       uint32_t groups_x, uint32_t threads_x);
	static void     ClearSparseWriteHint();
	[[nodiscard]] size_t   BufferCount() const noexcept { return m_slot_buffers.size(); }
	// v0.5b: true when [vaddr, vaddr+size) overlaps a live host zone without fitting inside it
	// (KYTY_ZONE_CROSS_SNAPSHOT=0: always false).
	[[nodiscard]] bool CrossesHostZone(uint64_t vaddr, uint64_t size);
	[[nodiscard]] BufferId FindBuffer(uint64_t vaddr, uint64_t size);
	// The existing buffer holding [vaddr, vaddr + size), or NULL_BUFFER_ID; never creates one
	// (diagnostics: KYTY_BUFFER_PROBE).
	[[nodiscard]] BufferId PeekBuffer(uint64_t vaddr, uint64_t size);
	// needs_device_address: the caller reads the data through a buffer device address, which
	// the stream buffer used for small CPU-written reads does not have.
	[[nodiscard]] std::pair<Buffer*, uint64_t> ObtainBuffer(uint64_t vaddr, uint64_t size,
	                                                        bool     is_written,
	                                                        bool     is_texel_buffer      = false,
	                                                        BufferId id                   = {},
	                                                        bool     needs_device_address = false);
	// A written binding of which the shader's stores reach only [written_vaddr, written_vaddr +
	// written_size): the whole range is synchronized, only that part becomes GPU-written.
	[[nodiscard]] std::pair<Buffer*, uint64_t> ObtainBufferWritten(uint64_t vaddr, uint64_t size,
	                                                               uint64_t written_vaddr,
	                                                               uint64_t written_size,
	                                                               BufferId id = {});
	[[nodiscard]] StreamBuffer&                GetUtilityBuffer(MemoryUsage usage) noexcept {
		switch (usage) {
			case MemoryUsage::Upload: return m_staging_buffer;
			case MemoryUsage::Stream:
				// wolv-weave-b (2f-b): un worker del weave, el anillo de su losa (weave-draw.cpp).
				if (Weave::OffGpuThread()) [[unlikely]]
					return Weave::DrawBodies::SlabRing();
				return m_stream_buffer;
			case MemoryUsage::Download: return m_download_buffer;
			case MemoryUsage::DeviceLocal: return m_device_buffer;
		}
		EXIT("BufferCache: invalid utility-buffer usage\n");
	}
	[[nodiscard]] const Buffer* GetGdsBuffer() const noexcept { return &m_gds_buffer; }
	[[nodiscard]] Buffer*       GetGdsBuffer() noexcept { return &m_gds_buffer; }
	[[nodiscard]] Buffer* GetBdaPageTableBuffer() {
		ClearBdaPageTableOnce();
		return &m_bda_pagetable_buffer;
	}
	// v443l: the guest address table starts as zeroes (no page is there). The device does not hand
	// out zeroed memory, and the table was never cleared: the entry of a page no buffer had ever
	// been registered for was whatever the memory held, which a shader then took for the page's
	// device address (g443m: guest 0x10a080dad8 -> dev 0x500001b73). Before the table's first write
	// or binding, on the GPU thread (as the fault buffer's, FaultManager::GetFaultBuffer).
	// KYTY_BDA_TABLE_CLEAR=0: not cleared, as before.
	void ClearBdaPageTableOnce();
	// KYTY_BDA_TABLE_SPARSE: bytes of the table with device memory (its size when not sparse).
	[[nodiscard]] uint64_t BdaTableCommittedBytes() const noexcept { return m_bda_pagetable_buffer.CommittedBytes(); }
	[[nodiscard]] bool     BdaTableSparse() const noexcept { return m_bda_pagetable_buffer.IsSparse(); }
	// Sparse table: memory for [offset, offset + size) before entries are written there.
	void CommitBdaTable(uint64_t offset, uint64_t size);
	[[nodiscard]] Buffer* GetFaultBuffer() noexcept { return m_fault_manager.GetFaultBuffer(); }
	[[nodiscard]] std::pair<Buffer*, uint64_t> ObtainBufferForImage(uint64_t vaddr, uint64_t size);
	// GPU write bitmap (KYTY_WRITE_BITMAP=1, rework.md Phase 2 first step): one bit per 4 KiB
	// guest page below 1 TiB, set by shaders through bindings whose writes the host cannot bound.
	// Its device address, or 0 when it is off or unavailable.
	[[nodiscard]] vk::DeviceAddress WriteBitmapAddress();
	// KYTY_SRT_VERIFY: the report buffer verifying shaders write when a value the host used
	// differs from the GPU's (count, hash low, hash high), host-coherent; 0 when unavailable.
	[[nodiscard]] vk::DeviceAddress SrtVerifyReportAddress();
	// The shader the report names when its count changed since the last call, or 0; `detail`
	// gets the first differing pair's index, the host's value and the GPU's.
	[[nodiscard]] uint64_t TakeSrtVerifyReport(std::array<uint32_t, 3>* detail = nullptr);
	// The guard-trip report (IR::BindingLayout::loop_guard, LoopGuard.h): its device address for
	// the shader data (0: unavailable), and the new trips since the last call, tallied per shader
	// and printed ([loop-guard]); at_loss prints the whole tally.
	[[nodiscard]] vk::DeviceAddress LoopGuardReportAddress();
	void                            TakeLoopGuardReport(bool at_loss = false);
	// ObtainBuffer for such a written binding: its pages become bitmap-tracked, so a guest read
	// of a page the GPU did not write needs no download (ReadMemoryStep).
	[[nodiscard]] std::pair<Buffer*, uint64_t> ObtainBufferTracked(uint64_t vaddr, uint64_t size,
	                                                               BufferId id);
	void FillBuffer(uint64_t vaddr, uint64_t size, uint32_t value, bool is_gds);
	void CopyBuffer(uint64_t dst_vaddr, uint64_t src_vaddr, uint64_t size, bool dst_gds,
	                bool src_gds);
	// Cache-index and exact dirty-range queries require GPU-thread serialization.
	[[nodiscard]] bool              IsRegionRegistered(uint64_t vaddr, uint64_t size);
	[[nodiscard]] bool              HasGpuDirtyBytes(uint64_t vaddr, uint64_t size);
	// The same, under the dirty-range lock: for a GPU-read delegate (Memory::SetGpuReadDelegate).
	[[nodiscard]] bool              HasGpuDirtyBytesShared(uint64_t vaddr, uint64_t size);
	[[nodiscard]] static bool       DirtyFilterConfigured();
	// Whether an asynchronous download of bytes in the range is still in flight: those bytes are
	// no longer GPU-dirty, but guest memory holds them only once the download is published.
	[[nodiscard]] bool              HasPendingDownload(uint64_t vaddr, uint64_t size);
	// [tex-offload] (texOffload.h), GPU thread: 1 the GPU reads guest memory directly over the range (shared
	// buffer, host zone, placed ring memory), 2 a buffer is registered there or holds GPU-written or downloading
	// bytes, 0 none.
	[[nodiscard]] int               TexOffloadConflict(uint64_t vaddr, uint64_t size);
	// GPU thread: waits until no download of bytes in the range is in flight (published).
	void                            WaitDownloadsLanded(uint64_t vaddr, uint64_t size);
	// GPU thread, before it reads guest bytes on the host (indirect arguments, COND_EXEC): shared
	// buffers are not page-protected, so a read there does not fault into a sync. Waits for the
	// GPU writes to them recorded so far.
	void WaitSharedWrites(uint64_t vaddr, uint64_t size);
	// GPU thread (KYTY_SRT_DEFER): records and submits the download of the GPU-written bytes of
	// [vaddr, vaddr + size) without waiting. Returns the tick to wait for (its completion and
	// priority operations publish the bytes), or 0 when the bytes can be read now.
	[[nodiscard]] uint64_t StartSrtReadback(uint64_t vaddr, uint64_t size);
	// KYTY_SRT_EARLY_READBACK (default on): an SRT read that had to wait for GPU-written bytes is
	// registered; from then on, right after the draw/dispatch that writes them is recorded, a copy
	// of those few bytes goes to a host-visible buffer at the end of that command buffer, so the
	// next read waits for that command buffer only, not for the whole queue (see .cpp).
	static bool SrtEarlyEnabled();
	void        SrtEarlyRegister(uint64_t vaddr, uint64_t size);
	// GPU thread. 1: out filled with the bytes the GPU left (exact); 2: *wait_tick is an earlier
	// tick after which they will be; 0: not known, the ordinary path.
	int         SrtEarlyRead(uint64_t vaddr, uint32_t* out, uint64_t size, uint64_t* wait_tick);
	// After a draw/dispatch is recorded (same thread as its writes were marked).
	void        SrtEarlyComplete();
	// Before a command buffer is submitted (CommandScheduler hook).
	void        SrtEarlyRecordCopies();
	void        SrtEarlyNoteWrite(uint64_t vaddr, uint64_t size, bool coarse = false);
	void        SrtEarlyRecordCopiesLocked();
	void        SrtEarlyAddLocked(uint64_t vaddr, uint64_t size, bool ring, int64_t now);
	// GPU thread (KYTY_GPU_SIZED_DYNAMIC): see Memory::PeekGpuDword.
	[[nodiscard]] uint32_t PeekDword(uint64_t vaddr);
	// Diagnostics: the write-tracking state of the page holding vaddr.
	[[nodiscard]] std::string DescribeWriteState(uint64_t vaddr);
	// Any thread: none of the bytes is GPU-written, or on its way back from the GPU, so guest
	// memory holds their current value even when their page is protected.
	[[nodiscard]] bool              IsCleanForConcurrentRead(uint64_t vaddr, uint64_t size) const;
	[[nodiscard]] bool              IsRegionCpuModified(uint64_t vaddr, uint64_t size);
	[[nodiscard]] bool              IsRegionGpuModified(uint64_t vaddr, uint64_t size);
	// KYTY_VERTEX_VERIFY=<n> (GPU thread, off unless set): every n-th draw, the bytes the draw
	// binds for its vertex, index and read-only storage ranges are copied back from the host
	// buffer and compared with guest memory ([vertex-verify] lines). 0: off.
	[[nodiscard]] static uint32_t   VertexVerifyInterval();
	// At the start of a draw: decides whether this draw's ranges are checked.
	void                            VertexVerifyArm();
	void                            VertexVerifyDisarm() noexcept { m_vertex_verify_armed = false; }
	[[nodiscard]] bool              VertexVerifyArmed() const noexcept { return m_vertex_verify_armed; }
	// A range the armed draw binds: guest [address, address + size) is at host_offset of host.
	// Records a copy of (a window of) it into the current command buffer and compares the copy
	// with guest memory when the GPU has run it. Changes nothing the draw reads.
	[[nodiscard]] int               VertexVerifyGpuOwner(uint64_t address, uint64_t size);
	void                            VertexVerifyRange(const char* kind, uint32_t slot, uint64_t shader,
	                                                  uint64_t address, uint64_t size, vk::Buffer host,
	                                                  uint64_t host_offset);
	// The next sync of the range uploads it from guest memory (KYTY_SYNC_TOGGLE_MODE=upload).
	void                            MarkRegionCpuModified(uint64_t vaddr, uint64_t size) {
		if (Weave::OffGpuThread()) [[unlikely]] Weave::Refuse("region-cpu"); // wolv-weave-b (2f): hilo GPU, en orden
		m_memory_tracker.MarkRegionAsCpuModified(vaddr, size);
	}
	void                            ProcessFaultBuffer();
	// GPU thread: writes bytes on a page protected because the GPU wrote to it, without
	// downloading the page: the host copy through the backing store, the GPU copy in the command
	// stream, after the GPU's earlier writes. Bytes the GPU had written are then current on both
	// sides and no longer need a download. False when there is nothing to save (the page is not
	// protected as GPU-written) or it would be wrong (a download of these bytes is in flight, or
	// no cached buffer covers them); the caller then writes normally.
	[[nodiscard]] bool              WriteClean(uint64_t vaddr, const void* data, uint64_t size);
	[[nodiscard]] ShaderFaultReport CollectFaults() { return m_fault_manager.CollectFaults(); }
	[[nodiscard]] uint64_t          UnattributedFaults() const noexcept {
		return m_fault_manager.UnattributedFaults();
	}
	[[nodiscard]] uint64_t UnbackableFaults() const noexcept {
		return m_fault_manager.UnbackableFaults();
	}
	uint64_t                        SynchronizeBuffersInRange(uint64_t vaddr, uint64_t size);
	// Same, but visits only the tracker regions that may hold CPU-dirty pages.
	void                            SynchronizeCpuDirtyBuffersInRange(uint64_t vaddr, uint64_t size);
	// The BDA walk over every mapped range, limited to regions with new CPU writes.
	void                            SynchronizeTouchedMappedBuffers(const RangeSet& mapped);
	static bool                     BdaTouchedEnabled();
	static uint64_t                 BufferWindowBytes();
	static constexpr uint64_t       ResidentBlockBits = 16; // 64 KB
	// Window buffers: makes the blocks of [vaddr, vaddr + size) resident (page-table entries
	// written in stream order). Returns how many blocks became resident.
	uint64_t                        EnsureResident(Buffer& buffer, uint64_t vaddr, uint64_t size);
	void                            MakeRangeResident(uint64_t vaddr, uint64_t size);
	// G6 (KYTY_G6): a buffer a shader reads only through the GPU address table. Keeps it present
	// (created if missing), resident over the range and in use by this recording (the GC sees
	// it); no sync: the CPU's writes reach it through RenderContext::PrepareBda. Only window
	// buffers (KYTY_BUFFER_WINDOW_MB) qualify, as they hold the guest's bytes from creation;
	// false otherwise, and the caller binds the buffer as before.
	bool                            PrepareTableRead(uint64_t vaddr, uint64_t size, BufferId id);
	void                            RunGarbageCollector();
	void                            BufCensusReport(); // [buf-censo], KYTY_BUF_CENSUS=1, cada 5 s
	// [buf-single] (bufSingle.h, KYTY_BUF_SINGLE=1), hilo de la GPU: una vez por fotograma (vueltas y comprobaciones
	// que llegaron, nuevas comprobaciones de ventanas quietas, linea [buf-single]).
	void                            RunBufSingle();
	// Hilo de la GPU (o renderizador tomado): toda ventana soltada sobre [vaddr, vaddr + size) vuelve a la RAM del
	// juego (descargada de la GPU y esperada) antes de volver.
	void                            BufSingleRestoreRange(uint64_t vaddr, uint64_t size, BufSingle::Kind kind);
	void                            RtHeapPrescanStep(); // KYTY_RT_HEAP_PRESCAN=1 (GPU thread)
	// Diagnostics, GPU thread: makes guest memory current for [vaddr, vaddr + size) by
	// downloading what the GPU wrote there (drains the GPU).
	void                            DownloadRangeForDiagnostics(uint64_t vaddr, uint64_t size);
	// Diagnostics (GPU thread): the GPU copy of [vaddr, vaddr + size) as the cached buffer holding
	// it has it now, waiting for the GPU; false when no single buffer holds the range.
	bool                            PeekGpuCopy(uint64_t vaddr, uint64_t size, std::vector<uint32_t>& out);
	// Diagnostics (GPU thread): the GPU's BDA page table entry of vaddr's page, and the device
	// address the cached buffer holding that page expects there (0 when none holds it); waits
	// for the GPU. False when the table has no such page.
	bool PeekBdaEntry(uint64_t vaddr, uint64_t& entry, uint64_t& expected);
	// Diagnostics (GPU thread): records copies of the GPU's bytes of each guest range, and of
	// [raw_offset, raw_offset + raw_size) of the host buffer raw, behind all work recorded so far,
	// and calls done with them once that work has run (no wait). A range no single cached buffer
	// holds comes back empty.
	using SnapshotDone = std::function<void(std::vector<std::vector<uint32_t>>&, std::vector<uint32_t>&)>;
	void SnapshotGpu(const std::vector<std::pair<uint64_t, uint64_t>>& ranges, vk::Buffer raw,
	                 uint64_t raw_offset, uint64_t raw_size, SnapshotDone done);

	// Diagnostics: the guest shader whose bindings are being prepared on this thread, if any.
	inline static thread_local uint64_t s_diag_shader_hash = 0;
	// v445s ([readback-cause]): its stage, a ShaderType as a number (0: none or unknown).
	inline static thread_local uint8_t s_diag_shader_stage = 0;
	// v445s, KYTY_FAST_FINISH_CLEANREAD / toggle mode "ffclean" (only with fastfinish on). Fault
	// handler of a game thread, for a read that faulted on a page watched because the GPU wrote to
	// it: 1 when the page had no GPU-written bytes left and its protection is lifted (the access
	// runs again), 2 under KYTY_FAST_FINISH_VERIFY when it would have been (the caller sends the
	// ordinary readback step, which is compared), 0 otherwise (the caller emulates the load).
	[[nodiscard]] static bool FastFinishCleanReadEnabled();
	[[nodiscard]] int         TryFastFinishCleanRead(uint64_t fault_vaddr);
	// The lifted page is still read-watched (another watcher): counted, the load is emulated.
	static void               NoteCleanReadStillWatched();

	// A ReadMemoryStep result with this bit set names a copy-queue readback (see bufferCache.cpp)
	// for the caller to complete, instead of a tick to wait for.
	static constexpr uint64_t CopyReadbackMarker = uint64_t {1} << 63u;
	// Any thread: waits for a copy-queue readback and publishes its bytes to guest memory (once;
	// true means a normal, non-snapshot copy's bytes are published, including an already-done marker).
	bool CompleteCopyReadback(uint64_t marker);
	// GPU thread, at the end of a submission: records the downloads of the windows the game
	// threads keep reading back that the submission wrote to (KYTY_EAGER_READBACK).
	void EagerDownloads();
	// GPU thread, before guest memory is unmapped: drops the shared buffers over it (their
	// imports point into that memory).
	void UnmapShared(uint64_t vaddr, uint64_t size);
	// GPU thread: whether an unmap of the range drops a shared buffer (an import of the guest
	// memory itself, freed at once), the one case an unmap must drain the GPU for (F4.1).
	[[nodiscard]] bool HasSharedBuffersIn(uint64_t vaddr, uint64_t size) const {
		return IsShared(vaddr, size);
	}

private:
	// Shared buffers (KYTY_SHARED_BUFFERS=1): a small buffer the game threads keep reading back is
	// replaced by one over the guest's own memory (VK_EXT_external_memory_host), so GPU writes land
	// in guest memory and the reads no longer wait for downloads. GPU thread only.
	[[nodiscard]] bool IsShared(uint64_t vaddr, uint64_t size) const {
		return !m_shared_ranges.Empty() && m_shared_ranges.Intersects(vaddr, size);
	}
	// A game-thread readback of this buffer: votes for sharing it, and shares it at enough votes.
	// True when the buffer is shared now and the read may proceed.
	bool VoteShared(BufferId id, bool is_write = false);
	// KYTY_SHARE_WRITE_FAULTS (on by default with KYTY_SHARED_BUFFERS): buffers shared because
	// game-thread WRITES waited for a GPU writer, and the GPU thread's waits on them (us), to
	// drop one that makes the GPU thread wait (once per frame, ShareRewrittenBuffers).
	std::unordered_map<uint64_t, uint64_t> m_write_shared_wait_us;
	uint64_t                               m_write_shared_window = 0;
	void NoteWriteSharedWait(uint64_t begin, uint64_t us);
	void DropSlowWriteShared();
	uint64_t m_unregister_epoch = 0; // UnregisterEpoch()
	// wolv-weave-b (d): only with KYTY_WEAVE (bufferCache.cpp, the constructor's member initializer).
	std::unique_ptr<WeaveEpochs::BufferRegistrations> m_weave_regs;
	void WeaveNoteRegistration(BufferId id, bool insert);
	// Replaces the buffer with one over guest memory (the core of VoteShared).
	bool ShareBuffer(BufferId id, const char* reason);
	// KYTY_SHARE_WRITTEN=1: buffers uploaded from CPU-dirty pages in consecutive frames.
	struct UploadStreak {
		uint64_t last_frame = 0; // presented frame of the latest upload
		uint32_t frames     = 0;
	};
	uint64_t m_streak_frame = 0;
	uint32_t m_share_written_count = 0;
	std::unordered_map<uint64_t, UploadStreak> m_upload_streaks; // by buffer start
	std::mutex                                 m_upload_streaks_mutex; // SynchronizeBuffer runs on the scanner too
	void NoteCpuUpload(const Buffer& buffer, bool uploaded, bool gpu_written);
	std::unordered_set<uint64_t> m_gpu_written_buffers; // by start: bound as written at least once
	void ShareRewrittenBuffers(); // GPU thread, once per frame (RunGarbageCollector)
	RangeSet                                   m_shared_ranges;
	std::unordered_map<uint64_t, uint32_t>     m_shared_votes;
	std::unordered_map<uint64_t, uint32_t>     m_shared_attempts;
	// The tick of the latest GPU write recorded into each shared buffer, until it completes.
	std::unordered_map<uint64_t, uint64_t>     m_shared_write_ticks;
	// Host zones (KYTY_HOST_ZONES=1, after Revivedx 31cf25b7): guest ranges the game's threads
	// keep writing (per-object constants) get one shared buffer over the guest's own memory, so
	// their pages stay writable (no write faults, no uploads, no re-protection) and the GPU reads
	// the bytes when it runs, as on the console. A zone falls back to normal buffers for good when
	// a buffer would cross it or it holds GPU-written bytes.
	struct HostZone {
		uint64_t begin  = 0;
		uint64_t size   = 0;
		BufferId id     = NULL_BUFFER_ID;
		bool     has_id = false;
		bool     failed = false;
		uint32_t waits  = 0; // not mapped (or not in one mapping) yet
		bool     placed = false; // KYTY_WOLV_RING_NATIVE: over placed video memory
		void*    memory = nullptr; // its VkDeviceMemory
		bool     single   = false; // [buf-single] parte 2 (KYTY_BUF_SINGLE_HOST_RANGES)
		bool     imported = false; // [buf-single]: counted in the [buf-single] line
	};
	std::vector<HostZone> m_host_zones;
	// [buf-single]: ventanas vigiladas o soltadas (begin -> entrada), vueltas en curso, comprobaciones en curso y los
	// huecos fijos de descarga de 2 MB (hechos una vez: sin reservas en el hilo de la GPU por ventana).
	struct BufSingleBack {
		std::shared_ptr<Buffer>               staging;
		uint64_t                              end    = 0;
		uint64_t                              offset = 0; // en staging (compartido por las ventanas de un borrado)
		uint64_t                              tick   = 0;
		BufSingle::Kind                       kind = BufSingle::Kind::Other;
		std::chrono::steady_clock::time_point start;
	};
	struct BufSingleCheck {
		uint64_t token  = 0;
		uint64_t begin  = 0;
		uint64_t end    = 0;
		uint32_t slot   = 0;
		uint32_t frame  = 0; // reloj BufSingle::g_frame al grabar la descarga
		uint64_t tick   = 0;
		bool     posted = false; // en el trabajador
	};
	std::map<uint64_t, BufSingle::Entry>  m_bs_dropped;
	std::map<uint64_t, BufSingleBack>     m_bs_restoring;
	std::vector<BufSingleCheck>           m_bs_checks;
	std::vector<std::unique_ptr<Buffer>>  m_bs_slots;
	std::vector<bool>                     m_bs_slot_busy;
	uint64_t                              m_bs_token  = 0;
	std::unordered_set<uint64_t>          m_bs_churn;
	std::map<uint64_t, BufferId>          m_bs_zombie_of; // ventana -> bufer retirado que la tiene en VRAM
	std::vector<BufferId>                 m_bs_zombies; // ventanas de espejos borrados/unidos: no se sueltan mas
	uint64_t                              m_bs_cursor = 0;
	PageManager*                          m_bs_pages  = nullptr;
	[[nodiscard]] bool                    BufSingleRecordCopy(Buffer& buffer, uint64_t vaddr, uint64_t size, Buffer& dst, uint64_t dst_offset = 0);
	[[nodiscard]] Buffer*                 BufSingleOwner(uint64_t vaddr, uint64_t size);
	bool BufSingleStartRestore(uint64_t begin, BufSingle::Kind kind, Buffer* from,
	                           const std::shared_ptr<Buffer>& shared = nullptr, uint64_t shared_offset = 0);
	void BufSingleFinishRestore(uint64_t begin, bool wait);
	void BufSingleUnwatch(uint64_t begin, uint64_t end);
	// Borrado/recolector: true = el bufer tiene ventanas que solo viven en su VRAM; queda vivo (sin registrar) hasta
	// que vuelvan y RunBufSingle lo libera. El que llama no lo libera.
	[[nodiscard]] bool BufSingleRetire(BufferId id);
	[[nodiscard]] bool BufSingleEligible(uint64_t begin, uint64_t end, bool count);
	[[nodiscard]] static bool BufSingleHostAligned(GraphicContext& graphics, const void* pointer, uint64_t size);
	uint64_t              m_ring_generation = 0; // RingNative::Generation() the zones reflect
	void                  SyncRingZones();
	HostZone*             FindHostZone(uint64_t vaddr, uint64_t size);
	static bool           HostZonesInWindows();
	bool                  CreateHostZoneBuffer(HostZone& zone);
	void                  DropHostZone(HostZone& zone, const char* reason);
	// v0.5b: a read crossing a zone's edge is served from a snapshot; the zone stays.
	[[nodiscard]] std::pair<Buffer*, uint64_t> SnapshotZoneCrossing(uint64_t vaddr, uint64_t size,
	                                                                bool needs_device_address);
	friend struct BufferCacheTestAccess;

	void ReleaseBuffer(BufferId id);
	bool IsBufferInvalid(BufferId id) const {
		const auto* buffer = m_slot_buffers.try_get(id);
		return buffer == nullptr || buffer->is_deleted;
	}

	using BufferMap = std::map<uint64_t, BufferId>;
	struct OverlapResult {
		BufferMap::iterator first;
		BufferMap::iterator last;
		uint64_t            begin;
		uint64_t            end;
		bool                has_stream_leap;
	};

	using PageTable = MultiLevelPageTable<BufferId, CACHING_PAGEBITS, 44, 20>;
	static_assert(CACHING_PAGESIZE == (uint64_t {1} << PageTable::kPageBits));
	void WriteDataBuffer(Buffer& buffer, uint64_t address, const void* source, uint64_t size);
	// Records bytes a binding makes GPU-written; caller holds m_gpu_write_state_mutex across the
	// preceding tracker mark and this range publication.
	void MarkGpuWritten(uint64_t vaddr, uint64_t size, bool tracked = false);
	// ReadMemoryStep: drops the pages of the readback window the bitmap shows the GPU did not
	// write. True with wait_tick set when an asynchronous caller must first wait for that tick.
	// v445t: clean_page, the faulting pages hold no GPU-written bytes and no download (the caller
	// lifts them whatever the bitmap says): KYTY_BITMAP_CLEAN_LIFT then skips the wait.
	bool RefineWithWriteBitmap(const Buffer& buffer, uint64_t vaddr, uint64_t size, bool async,
	                           uint64_t& wait_tick, bool clean_page = false);
	// When a submission has completed: tracked pages its shaders did not write are released
	// (no longer GPU-written, no longer protected). GPU thread.
	void SettleWriteBitmap(uint64_t completed_tick);
	// Whole pages whose GPU-written bytes were synced (downloaded or overwritten) leave
	// m_bitmap_written. Caller holds m_dirty_ranges_mutex.
	void ClearWriteBits(uint64_t vaddr, uint64_t size);
	// Once per frame (GPU thread): the next epoch's bitmap moves its bits into m_bitmap_written
	// and is cleared, then takes the frame's writes.
	void AdvanceWriteBitmapEra();
	// The written bits of [word_begin, word_end) ORed over all epochs (or of only_epoch), read
	// with streaming loads.
	void LoadWrittenWords(uint64_t word_begin, uint64_t word_end, std::vector<uint32_t>& out,
	                      int only_epoch = -1) const;
	uint64_t m_bitmap_settle_frame = UINT64_MAX;
	// Eras: one per frame. At each era's end the GPU copies the era's bitmap words to host-cached
	// staging and zeroes them, in command order, so each copy holds exactly the pages that era
	// wrote (the host never reads the bitmap itself: device memory, ~1 us a word).
	// m_bitmap_written: pages known written and not synced since.
	static constexpr uint32_t                          WriteBitmapEpochs = 1;
	uint64_t                                           m_bitmap_era      = 0;
	std::array<uint64_t, 4>                            m_era_start_tick {};
	// region -> last era it was marked in; erased once that era's copy is processed
	std::unordered_map<uint64_t, uint64_t>             m_region_era;
	RangeSet                                           m_bitmap_written;
	struct BitmapCopy {
		uint64_t                                   era  = 0;
		uint64_t                                   tick = 0;
		std::unique_ptr<Buffer>                    staging;
		std::vector<std::pair<uint64_t, uint64_t>> spans;   // bitmap word ranges
		std::vector<uint64_t>                      offsets; // their first word in staging
	};
	std::deque<BitmapCopy>                 m_bitmap_copies;
	std::vector<std::unique_ptr<Buffer>>   m_bitmap_staging_pool;
	// Write prediction (KYTY_WRITE_PREDICT, on with the bitmap): unbounded written bindings
	// protect only the pages the GPU wrote in recent eras; a page written outside them is
	// protected when its era's copy is processed.
	RangeSet                               m_predicted;
	uint64_t                               m_predicted_generation = 0;
	// v445c (KYTY_TRACKED_RANGE_MEMO): where m_predicted changed, oldest first, so a tracked binding
	// can tell a change inside its range from one elsewhere (ObtainBufferTracked). Kept only with
	// the memo, its verify or KYTY_QUEUE_STATS. Changes up to m_predicted_log_floor are not in it.
	// Under m_dirty_ranges_mutex, as m_predicted.
	struct PredictedChange {
		uint64_t generation = 0; // m_predicted_generation after the change
		uint64_t begin      = 0;
		uint64_t end        = 0;
	};
	std::vector<PredictedChange> m_predicted_log;
	uint64_t                     m_predicted_log_floor = 0;
	// Every change of m_predicted goes through here, right after it (it moves the generation).
	void               NotePredictedChange(uint64_t begin, uint64_t bytes);
	[[nodiscard]] bool PredictedChangedIn(uint64_t since_generation, uint64_t vaddr, uint64_t size) const;
	std::unordered_map<uint64_t, uint64_t> m_predict_seen; // page -> last era written
	std::unordered_map<uint64_t, uint64_t> m_predict_seen_blocks; // 32-page block -> last era
	struct BindingPrediction {
		uint64_t era        = 0; // era + 1 it was last marked in
		uint64_t generation = 0; // of m_predicted then
		uint32_t eras_seen  = 0; // the first eras mark it whole, to learn its writes
	};
	std::unordered_map<uint64_t, BindingPrediction> m_predict_marked;
	// Tracked bindings obtained so far, and per page the count when WaitSharedWrites last
	// protected it: a page is protected again only after another tracked binding.
	uint64_t                                        m_tracked_serial = 0;
	std::unordered_map<uint64_t, uint64_t>          m_host_read_serial;
	void               ProcessBitmapCopies();
	void               ProcessBitmapCopy(BitmapCopy& copy);
	[[nodiscard]] bool PredictWrites() const;
	void TouchBuffer(const Buffer& buffer);
	[[nodiscard]] OverlapResult ResolveOverlaps(uint64_t vaddr, uint64_t size);
	void JoinOverlap(BufferId new_id, BufferId overlap_id, bool accumulate_stream_score);
	[[nodiscard]] BufferId CreateBuffer(uint64_t vaddr, uint64_t size);
	void                   Register(BufferId id);
	void                   Unregister(BufferId id);
	template <bool insert>
	void                     ChangeRegister(BufferId id);
	void                     DeleteBuffer(BufferId id);
	[[nodiscard]] bool       SynchronizeBuffer(Buffer& buffer, uint64_t vaddr, uint64_t size,
	                                           bool is_written, bool is_texel_buffer);
	void SynchronizeAndMarkWritten(Buffer& buffer,
	                               std::span<const std::pair<uint64_t, uint64_t>> ranges);
	[[nodiscard]] vk::Buffer UploadCopies(Buffer& buffer, std::span<vk::BufferCopy> copies,
	                                      uint64_t total_size);
	[[nodiscard]] bool SynchronizeBufferFromImage(Buffer& buffer, uint64_t vaddr, uint64_t size);
	// One readback attempt on the GPU thread: 0 when done, else the tick to wait for.
	[[nodiscard]] uint64_t ReadMemoryStep(uint64_t vaddr, uint64_t size, bool is_write,
	                                      bool from_gpu_thread, bool async);
	// Game-thread only, after a normal copy-queue readback published its bytes.
	// v445s: lift = false only evaluates the predicate (same locks), for KYTY_FAST_FINISH_VERIFY.
	[[nodiscard]] bool FastFinishReadback(uint64_t vaddr, uint64_t size, bool lift = true);
	// v445s, KYTY_READBACK_CAUSE ([readback-cause]; GPU thread). What a game thread's readback is
	// about to wait for on the main queue, and after the wait whether the write bitmap shows the
	// faulting page written.
	void NoteReadbackCauseWait(ReadbackCauseSample& sample, int reason, uint64_t vaddr, uint64_t size,
	                           uint64_t window_begin, uint64_t window_end);
	void ResolveReadbackCause(const ReadbackCauseSample& sample);
	// 1 / 0: the page's bit in the write bitmap as the GPU has left it so far; -1: no bitmap there.
	[[nodiscard]] int WriteBitmapLiveBit(uint64_t page) const;
	// Synchronous downloads publish before returning; asynchronous callers wait before reuse.
	template <bool async>
	[[nodiscard]] bool DownloadBufferMemory(Buffer& buffer, uint64_t vaddr, uint64_t size);
	template <bool async>
	[[nodiscard]] bool DownloadBufferWindow(Buffer& buffer, uint64_t vaddr, uint64_t size);
	template <bool async>
	void DownloadBufferCopies(Buffer& buffer, std::vector<vk::BufferCopy> copies,
	                          uint64_t total_size);

	// Copy-queue readbacks (KYTY_COPY_QUEUE_READBACK, default on). GPU thread: when every GPU
	// write to the window has executed, copies its GPU-written bytes on the second queue and
	// returns the readback's marker (0: not taken, the caller downloads as before).
	// v445t: exact_finished, the caller has found no unfinished write reaching the window by the
	// writes' own ranges (ExactReadbackWindow); the 1 MiB block ticks are not asked.
	[[nodiscard]] uint64_t TryCopyQueueReadback(Buffer& buffer, uint64_t window_begin,
	                                            uint64_t window_end, bool exact_finished = false);
	// GPU thread: the marker of an unfinished copy-queue readback overlapping the range, or 0.
	[[nodiscard]] uint64_t FindCopyReadback(uint64_t vaddr, uint64_t size) const;
	// Any thread: waits until no copy-queue readback is reading a cache buffer (before one is
	// destroyed). Does not publish.
	void                   WaitCopyReadbacks();
	// GPU thread: the tick the bytes MarkGpuWritten records are written in, by 1 MiB block.
	void                   NoteGpuWriteTick(uint64_t vaddr, uint64_t size);
	[[nodiscard]] uint64_t LatestGpuWriteTick(uint64_t begin, uint64_t end) const;
	// v445t (KYTY_EXACT_WRITE_RANGES / toggle mode "exactrange"; GPU thread). The writes
	// NoteGpuWriteTick is told of, each with its own range and tick, while their ticks may still
	// run (tick order). The block ticks above say "a writer still runs" for a whole 1 MiB block
	// (and the readback asks them over its 4 MiB window); this log says where.
	struct PendingWrite {
		uint64_t begin;
		uint64_t end;
		uint64_t tick;
	};
	std::deque<PendingWrite> m_pending_writes;
	// Entries dropped at the log's cap: until this tick has finished every range counts as reached.
	uint64_t m_pending_writes_overflow = 0;
	void     NotePendingWrite(uint64_t begin, uint64_t end, uint64_t tick);
	// Narrows [window_begin, window_end) to its largest part around the pages [page_begin,
	// page_end) that no unfinished write reaches, on page bounds. False when one reaches the pages
	// themselves (the readback has to wait for it) or the log cannot tell.
	[[nodiscard]] bool ExactReadbackWindow(uint64_t page_begin, uint64_t page_end, uint64_t& window_begin,
	                                       uint64_t& window_end);
	// KYTY_EXACT_WRITE_RANGES_VERIFY: the GPU's bytes of the window now, copied on the copy queue
	// (nothing else changes); the main-queue download that follows compares its bytes with them
	// when it publishes.
	[[nodiscard]] std::shared_ptr<ExactVerifySample> TakeExactVerifySample(Buffer& buffer, uint64_t page,
	                                                                      uint64_t window_begin,
	                                                                      uint64_t window_end);
	std::shared_ptr<ExactVerifySample> m_exact_verify_pending;
	struct CopyReadbackSlot {
		std::mutex                  mutex;
		std::atomic<uint32_t>       busy {0};
		uint32_t                    generation = 0;
		vk::CommandPool             pool       = nullptr;
		vk::CommandBuffer           command    = nullptr;
		vk::CommandPool             dma_pool    = nullptr; // KYTY_DMA_READBACK
		vk::CommandBuffer           dma_command = nullptr;
		vk::Fence                   fence      = nullptr;
		std::unique_ptr<Buffer>     staging;
		uint64_t                    buffer_address = 0;
		uint64_t                    window_begin   = 0;
		uint64_t                    window_end     = 0;
		uint64_t                    total_size     = 0;
		std::vector<vk::BufferCopy> copies;
		bool                        snapshot       = false; // KYTY_READ_SNAPSHOT
		// KYTY_READBACK_SUBMIT_THREAD (v445q): 0 while the worker thread has not yet submitted
		// the slot's copy; the fence is not waited for before.
		std::atomic<uint32_t>       submitted {1};
	};
	// KYTY_READ_SNAPSHOT: the GPU's current bytes of a window whose writers are still running,
	// copied without waiting for them; and the windows whose snapshot is in guest memory, waiting
	// for the GPU thread to let reads through.
	[[nodiscard]] uint64_t TrySnapshotReadback(Buffer& buffer, uint64_t window_begin,
	                                           uint64_t window_end);
	std::mutex                                        m_snapshot_mutex;
	std::vector<std::pair<uint64_t, uint64_t>>        m_snapshots_ready;
	static constexpr uint32_t CopyReadbackSlots = 8;
	std::array<CopyReadbackSlot, CopyReadbackSlots>   m_copy_slots;
	std::atomic<uint32_t>                             m_copy_in_flight {0};
	std::unordered_map<uint64_t, uint64_t>            m_write_ticks;
	// Writes too large to note block by block: begin, end, tick.
	std::vector<std::array<uint64_t, 3>>              m_large_writes;
	void                                              NoteHotReadback(uint64_t vaddr);
	void                                              NoteEagerWrite(uint64_t vaddr, uint64_t size);
	std::unordered_map<uint64_t, uint64_t>            m_hot_windows;
	std::unordered_set<uint64_t>                      m_eager_pending;
	uint64_t                                          m_eager_count  = 0;
	uint64_t                                          m_copy_taken   = 0;
	uint64_t                                          m_copy_busy    = 0;
	uint64_t                                          m_copy_running = 0;
	uint64_t m_dma_inflight = 0; // v314
	uint64_t m_narrow_copies = 0; // v315
	uint64_t m_narrow_refused = 0;

	GraphicContext&                                    m_graphics;
	CommandScheduler&                                  m_scheduler;
	FaultManager                                       m_fault_manager;
	Buffer                                             m_gds_buffer;
	Buffer                                             m_bda_pagetable_buffer;
	bool                                               m_bda_pagetable_cleared = false;
	Common::SlotVector<Buffer>                         m_slot_buffers;
	// wolv-weave-b (2c): toda alta y baja de m_slot_buffers (un std::deque: su mapa cambia) con los workers del weave
	// fuera de sus draws (Weave::Hold; nada sin Weave::Active()).
	// (Definidas en bufferCache.cpp, el unico que las usa.)
	template <typename... Args>
	[[nodiscard]] BufferId WeaveSlotInsert(Args&&... args);
	void                   WeaveSlotErase(BufferId id);
	Common::LeastRecentlyUsedCache<BufferId, uint64_t> m_lru_cache;
	BufferMap                                          m_buffers;
	struct GcStats {
		uint64_t runs = 0, aggressive = 0, deleted = 0, waits = 0, created = 0;
		double   wait_ms = 0.0;
		std::chrono::steady_clock::time_point last = std::chrono::steady_clock::now();
	} m_gc_stats;
	PageTable                                          m_page_table;
	RangeSet                                           m_gpu_modified_ranges;
	// Serializes tracker marks and byte-range publication against the post-copy lift.
	std::mutex                                         m_gpu_write_state_mutex;
	// Bytes whose download is recorded but not yet in guest memory.
	RangeSet                                           m_downloading_ranges;
	// Every in-flight download's ranges, one entry each: m_downloading_ranges is their union. A
	// publication removes only its own entries (ISSUES #26: the first of two downloads of one
	// window cleared the range while the second was in flight; a game thread then took the
	// page as current, wrote it, and the second publication put older GPU bytes over that).
	std::vector<std::pair<uint64_t, uint64_t>>         m_downloading_list;
	// Whether m_downloading_ranges holds anything, set under m_dirty_ranges_mutex after each change:
	// HasPendingDownload (every clean guest read of the SRT walks and draw-prep checks) answers
	// without the lock while nothing downloads.
	std::atomic<bool>                                  m_downloading_any {false};
	void NoteDownloading() {
		m_downloading_any.store(!m_downloading_ranges.Empty(), std::memory_order_release);
	}
	// Write bitmap (WriteBitmapAddress): the buffer, the whole pages whose GPU writes all came
	// through tracked bindings, and per 4 MiB region the last tick a tracked binding wrote it.
	// Guarded by m_dirty_ranges_mutex, as m_gpu_modified_ranges.
	std::unique_ptr<Buffer>                            m_write_bitmap;
	std::unique_ptr<Buffer>                            m_srt_verify_report;
	bool                                               m_srt_verify_report_failed = false;
	uint32_t                                           m_srt_verify_reports_seen  = 0;
	std::unique_ptr<Buffer>                            m_loop_guard_report;
	bool                                               m_loop_guard_report_failed = false;
	uint32_t                                           m_loop_guard_seen          = 0;
	uint64_t                                           m_loop_guard_frame         = 0;
	std::unordered_map<uint64_t, uint32_t>             m_loop_guard_trips;
	bool                                               m_write_bitmap_failed = false;
	RangeSet                                           m_bitmap_tracked;
	std::unordered_map<uint64_t, uint64_t>             m_bitmap_ticks;
	// Tracked written bindings whose ticks may still run, in tick order (KYTY_BITMAP_RANGE_TICKS):
	// a readback waits for the writers of its window, not for any writer of its 4 MiB region.
	struct PendingBitmapWrite {
		uint64_t begin;
		uint64_t end;
		uint64_t tick;
	};
	std::deque<PendingBitmapWrite>                     m_pending_bitmap_writes;
	bool m_narrow_window = false; // RefineWithWriteBitmap: download only the faulting pages
	bool m_srt_readback  = false; // StartSrtReadback is asking (KYTY_SRT_NARROW_READBACK)
	uint64_t                                           m_bitmap_dropped_pages = 0;
	uint64_t                                           m_bitmap_written_pages = 0;
	// The tick of the latest asynchronous readback (KYTY_ASYNC_READBACK); GPU thread only.
	uint64_t                                           m_last_async_download_tick = 0;
	std::atomic<uint64_t>                              m_download_publish_tick {0}; // latest download's publication tick
	// PeekDword: a small host-visible buffer of dword copies, one slot per guest address.
	struct PeekSlot {
		uint32_t index = 0;
		uint64_t tick  = 0;
		uint32_t value = 0;
	};
	std::unique_ptr<Buffer>                            m_peek_buffer;
	struct SrtEarlyEntry {
		uint64_t        size       = 0;
		uint32_t        slot       = 0;
		uint64_t        write_seq  = 1; // the registering read's writer is not copied
		uint64_t        ready_seq  = 0; // writes recorded in full (promoted)
		uint64_t        copy_seq   = 0; // writes the copy at copy_tick holds
		uint64_t        copy_tick  = 0;
		bool            armed      = false;
		std::thread::id armed_by {};
		bool            disabled   = false;
		uint32_t        uses       = 0;
		bool            verify     = false;
		uint64_t        verify_seq = 0;
		uint32_t        expect[16] {};
		uint64_t        last_use   = 0;
		int64_t         last_read_ms = 0; // copies are recorded only for entries read recently
		uint8_t         skip       = 0;   // why the last promotion made no copy (SrtEarlySkip)
		bool            ring       = false; // created by a ring prediction (SrtEarlyRing)
	};
	// A guest ring (e.g. 380b6ffba703cef1: 4 B at 0x11870xxx9c, a new chunk of 0x6c00 every frame):
	// reads of one 1 MB window at addresses that differ by multiples of `stride`. A write that
	// covers phase + k * stride creates that entry before the read asks for it.
	struct SrtEarlyRing {
		uint64_t last_addr    = 0;
		uint64_t stride       = 0;
		uint64_t size         = 0;
		int64_t  last_read_ms = 0;
		uint32_t uses         = 0;
	};
	// v-srtregion (12-14, KYTY_SRT_REGION, default on): the ring predictions created nothing
	// ("anillo creadas 0", "anillo-nueva" 46/s): the reads do not land on phase + k * stride. A
	// region is a 1 MB window with waited reads: every non-coarse write into the window arms it
	// (same counters as an entry); once those writes are recorded in full, the next submit copies a
	// span (64-256 KB) around the latest read to a host-visible buffer. Any read inside the copied
	// span takes its bytes when no write into the window was marked since (write_seq == copy_seq).
	struct SrtRegion {
		bool            used       = false;
		uint64_t        window     = 0;
		uint64_t        write_seq  = 1;
		uint64_t        ready_seq  = 0;
		uint64_t        copy_seq   = 0;
		uint64_t        copy_tick  = 0;
		uint64_t        copy_lo    = 0;
		uint64_t        copy_hi    = 0;
		uint64_t        span_lo    = 0; // the tracked span (the copy covers it)
		uint64_t        span_hi    = 0;
		bool            armed      = false;
		std::thread::id armed_by {};
		bool            disabled   = false;
		uint64_t        last_read  = 0;
		int64_t         last_read_ms = 0;
		uint32_t        uses       = 0;
		uint32_t        verified   = 0;
		bool            pv         = false; // a verification pending (the ordinary read compares it)
		uint64_t        pv_addr    = 0;
		uint64_t        pv_size    = 0;
		uint32_t        pv_expect[16] {};
	};
	static constexpr uint32_t kSrtRegions       = 8;
	static constexpr uint64_t kSrtRegionMaxSpan = uint64_t {256} << 10u;
	static bool SrtRegionEnabled();
	void        SrtRegionLearnLocked(uint64_t vaddr, uint64_t size, int64_t now);
	void        SrtRegionVerifyLocked(uint64_t vaddr, uint64_t size, bool dirty, bool downloading);
	// -1: not in a region (caller goes on); 0/1/2 as SrtEarlyRead.
	int         SrtRegionReadLocked(uint64_t vaddr, uint32_t* out, uint64_t size, uint64_t* wait_tick, bool dirty,
	                                bool downloading, std::unique_lock<std::mutex>& lock);
	std::array<SrtRegion, kSrtRegions>                 m_srt_regions {};
	std::unique_ptr<Buffer>                            m_srt_region_buffer;
	std::unordered_map<uint64_t, SrtEarlyRing>         m_srt_early_rings;
	std::mutex                                         m_srt_early_mutex;
	std::map<uint64_t, SrtEarlyEntry>                  m_srt_early;
	std::atomic<uint32_t>                              m_srt_early_count {0};
	std::atomic<uint32_t>                              m_srt_early_armed {0};
	std::atomic<uint32_t>                              m_srt_early_ready {0};
	uint64_t                                           m_srt_early_seq   = 1;
	uint64_t                                           m_srt_early_clock = 0;
	std::vector<uint32_t>                              m_srt_early_free_slots;
	std::unique_ptr<Buffer>                            m_srt_early_buffer;
	std::unordered_map<uint64_t, PeekSlot>             m_peek_slots;
	// Guards changes to both range sets (GPU thread and download completions) against
	// IsCleanForConcurrentRead; the GPU thread reads them without it.
	mutable std::shared_mutex                          m_dirty_ranges_mutex;
	MemoryTracker                                      m_memory_tracker;
	StreamBuffer                                       m_staging_buffer;
	// Guest reads UploadCopies leaves to the recording thread: staging destination, guest
	// address, bytes.
	struct UploadRead {
		uint8_t* destination;
		uint64_t address;
		uint64_t size;
	};
	std::vector<UploadRead> m_upload_reads;
	StreamBuffer                                       m_stream_buffer;
	StreamBuffer                                       m_download_buffer;
	bool                                               m_vertex_verify_armed  = false;
	uint32_t                                           m_vertex_verify_ranges = 0;
	uint64_t                                           m_vertex_verify_draw   = 0;
	StreamBuffer                                       m_device_buffer;
	TextureCache&                                      m_texture_cache;
	uint64_t                                           m_total_used_memory = 0;
	uint64_t m_trigger_gc_memory  = 1ull * 1024 * 1024 * 1024;
	uint64_t m_critical_gc_memory = 2ull * 1024 * 1024 * 1024;
	// As configured; the ones above come down while memory is short (as in the texture cache).
	uint64_t m_base_trigger_gc_memory     = 0;
	uint64_t m_base_critical_gc_memory    = 0;
	uint64_t m_applied_trigger_gc_memory  = UINT64_MAX; // as in the texture cache
	uint64_t m_applied_critical_gc_memory = UINT64_MAX;
	uint64_t m_gc_tick            = 0;
	// The LRU clock: presented frames, advanced by the collector's own ticks as well so a
	// stretch without presents still ages its entries.
	[[nodiscard]] uint64_t LruClock() const noexcept;
};

} // namespace Libs::Graphics

#endif // EMULATOR_SRC_GRAPHICS_HOST_GPU_RENDERER_BUFFERCACHE_H_
