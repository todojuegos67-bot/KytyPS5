#include "graphics/host_gpu/renderer/cache/bufferCache.h"
#include "slow-log.h"

#include "native-buffer-residency.h"
#include "live-census.h"
#include "live-counters.h"
#include "live-switch.h"
#include "hoist-watch.h"
#include "mode-toggle.h"
#include "live-trace.h"
#include "live-trace-gpu.h"
#include "native-resource-state.h"
#include "async-upload.h"
#include "write-guard.h"
#include "parallel-pages.h"
#include "readback-queue.h"
#include "result-snapshots.h"
#include "prestamo-vectores.h" // (render-22b: KYTY_PRESTAMO)
#include "lecturas-gpu.h" // (KYTY_LECTURAS_GPU)
#include "local-platform.h"
#include "fresh-memory.h"
#include "texture-offload.h"
#include "weave.h"
#include "mallas-nativas.h" // (mallas-nativas: KYTY_MALLAS_NATIVAS) Traído de todojuegos67-bot/kytyps5 (GPL-2)
#ifdef KYTY_LOCAL_VULKAN_RECORDING
#include "vulkan-recording.h"
#endif
#include "graphics/host_gpu/bdaDirtyRegions.h"
#include "gpu_tiler_shaders/lod_stats_pack_spv.h"

extern "C" {
extern volatile std::atomic_uint32_t kyty_local_speculate_mode; // KYTY_SPECULATE (graphics/guest_gpu/speculation.cpp)
volatile std::atomic<uint32_t> kyty_local_buffer_residency_mode {1};
volatile std::atomic<uint32_t> kyty_local_copy_feedback_mode {1};
[[gnu::used]] volatile std::atomic<uint32_t> kyty_local_readback_detach_mode {1};
[[gnu::used]] volatile std::atomic<uint32_t> kyty_local_async_write_readback_mode {1};
[[gnu::used]] volatile std::atomic<uint32_t> kyty_local_readback_slots_mode {1};
[[gnu::used]] volatile std::atomic<uint32_t> kyty_local_async_upload_mode {2};
// 1: RangeSet fast paths (rangeSet.h) for the GPU-modified range set.
[[gnu::used]] volatile std::atomic<uint32_t> kyty_local_range_set_fast_mode {1};
[[gnu::used]] volatile std::atomic<uint32_t> kyty_local_async_reprotect_mode {1};
// 1: a guest readback whose window meets an image falls back to the request's own pages.
[[gnu::used]] volatile std::atomic<uint32_t> kyty_local_readback_narrow_mode {1};
// KYTY_READBACK_QUEUE (readback-queue.h): 1: readbacks whose bytes no in-flight GPU work writes
// copy on the transfer queue.
[[gnu::used]] volatile std::atomic<uint32_t> kyty_local_readback_queue_mode {1};
// KYTY_READBACK_SPAN: 1: a guest readback window also takes the host buffers next to the
// request's. 2: 1 while read guards are off (KYTY_READ_GUARD, LibKernel::Memory::ReadGuardsOn),
// else 0. 0 (default): off. Issue #222: on Linux (no read guards) the Nexus floor's runes turned
// to grainy noise around the player in 2 runs of 3 with it on, clean with it off. Clean in 3 runs
// of 3 with KYTY_READBACK_QUEUE=0, still broken in 1 of 2 with only the widened windows on the
// graphics queue: with the span on, every readback takes the graphics queue (BeginGuestReadback).
// Not seen on Windows.
[[gnu::used]] volatile std::atomic<uint32_t> kyty_local_readback_span_mode {0};
// 1: pack the LOD report on the GPU instead of a CPU wait and copy.
volatile std::atomic<uint32_t> kyty_local_async_lod_stats_mode {1};
// 1: shader constants stream through a host-visible upload ring.
[[gnu::used]] volatile std::atomic_uint32_t kyty_local_stream_upload_mode {1};
// KYTY_UPLOAD_LANES (local/async-upload.h): 1 = one upload lane (default), 2 = two, 3 = two with the order checks.
[[gnu::used]] volatile std::atomic<uint32_t> kyty_local_upload_lanes {1};
extern volatile std::atomic_uint32_t kyty_local_frame_pipeline_mode;
extern volatile std::atomic<uint32_t> kyty_local_buffer_reclaim_mode; // KYTY_BUFFER_RECLAIM (streamBuffer.cpp)
}

#include "common/assert.h"
#include "common/guardedCopy.h"
#include "common/logging/log.h"
#include "common/profiler.h"
#include "graphics/guest_gpu/graphicsRun.h"
#include "graphics/guest_gpu/scout.h"
#include "graphics/host_gpu/graphicContext.h"
#include "graphics/host_gpu/renderer/cache/textureCache.h"
#include "graphics/host_gpu/renderer/commandScheduler.h"
#include "graphics/host_gpu/renderer/render.h"
#include "graphics/host_gpu/renderer/renderContext.h"
#include "graphics/host_gpu/vulkanCommon.h"
#include "kernel/memory.h"

#include <tuple>
#include <algorithm>
#include <array>
#include <bit>
#include <type_traits>
#include <chrono>
#include <cinttypes>
#include <cstdio>
#include <cstring>
#include <deque>
#include <fmt/format.h>
#include <string>
#include <memory>
#include <mutex>
#include <unordered_map>
#include <utility>
#include <vector>
#include "speculation-state.h"
#include "ram-duenos.h" // (ram-duenos)
#include "local/memoria-ahorro.h" // (mem-22)

namespace Libs::Graphics {

// Every read of the buffer page table goes through LoadOwner: one 8-byte load of the entry.
// A speculation's thread reads a page-table entry once, as one 8-byte load: the GPU thread may clear it (an unregister)
// between two plain reads, and a second read then names no slot (SlotVector::operator[]'s EXIT on a worker, a
// terminate).
static BufferId LoadOwner(const BufferId* owner) noexcept {
	static_assert(sizeof(BufferId) == sizeof(uint64_t) && std::is_trivially_copyable_v<BufferId>);
	if (owner == nullptr) return {};
	// (seq_cst: after EnterPacket's store)
	return std::bit_cast<BufferId>(__atomic_load_n(reinterpret_cast<const uint64_t*>(owner), __ATOMIC_SEQ_CST));
}

namespace {

constexpr uint64_t MiB           = 1024 * 1024;
constexpr uint64_t GdsBufferSize = 64 * 1024;

// AsyncUpload call (context: the guest address): an image span with unmapped parts (a streamed
// texture pool) into staging, the mapped parts as they are and the rest as zeros.
void ReadMappedOrZeroCall(void* context, uint64_t destination, uint64_t size) {
	auto* target = reinterpret_cast<uint8_t*>(destination);
	if (!Libs::LibKernel::Memory::TryReadMappedOrZero(reinterpret_cast<uint64_t>(context), target, size)) {
		std::memset(target, 0, size);
	}
}

// DownloadBufferMemory can process priority operations while waiting. Its
// exact intervals are retired after the entire copy batch, so a reentrant
// query must use the page tracker until that transaction has finished.
thread_local uint32_t native_buffer_download_depth = 0;
struct NativeBufferDownloadScope {
	NativeBufferDownloadScope() { ++native_buffer_download_depth; }
	~NativeBufferDownloadScope() { --native_buffer_download_depth; }
};

// KYTY_STAGING_MB: the staging ring's size in MiB, 16 or more (pinned system memory; default 512, 128 with an
// integrated GPU). Uploads past it take a temporary buffer or the large path (KYTY_STAGING_STATS=1 counts them);
// TextureCache uploads images from half its size in pieces through it (ChunkedUploadMin). An integrated GPU's video
// memory is the same RAM: the ring's 512 MiB were taken from the game's (a Steam Deck at 1-1: 128 MiB gave 365-426 MiB
// of RAM back, the 1080p output's uploads at 360p fitting easily).
uint64_t StagingRingSize(const GraphicContext& graphics) {
	const char* value = std::getenv("KYTY_STAGING_MB");
	const auto  mib = value != nullptr && value[0] != '\0' ? std::strtoull(value, nullptr, 10) : 0;
	if (mib >= 16) return mib * MiB;
	// (traído de todojuegos67-bot/kytyps5, GPL-2) KYTY_STAGING_RING_MB=<n> (64-2048), the old fork's name for the same ring:
	// the launcher sets 128 on PCs of 20 GB or less (or simulated 8 / 16 GB) and 256 with KYTY_MH_COPIAS=1. Unset: as before.
	if (const char* ring = std::getenv("KYTY_STAGING_RING_MB"); ring != nullptr && ring[0] != '\0') {
		const uint64_t v = std::strtoull(ring, nullptr, 10);
		if (v >= 64 && v <= 2048) return v * MiB;
	}
	return (graphics.GetPhysicalDeviceProperties().deviceType == vk::PhysicalDeviceType::eIntegratedGpu ? 128 : 512) * MiB;
}

// The weave's views of the buffer cache, kept here rather than in it (there is one, GpuResourceManager's), written by
// the GPU thread only while the weave is enabled (from the start-up gates on).
// The pending readbacks as a weave thread reads them, written at each change of the slots (PublishGuestReadbacks)
// under a sequence word, odd while it writes: each request's pages, or its bounds when it has more than PublishedPages
// of them (begin, end pairs); PublishedReadbackOver reads them.
constexpr size_t PublishedPages = 4, PublishedSlots = 32; // (BufferCache::GuestReadbackSlots, asserted at the write)
struct PublishedReadbacks {
	std::atomic<uint64_t>                                                             sequence {0};
	std::atomic<uint32_t>                                                             active {0};
	std::array<std::array<std::atomic<uint64_t>, PublishedPages * 2>, PublishedSlots> ranges {};
};
PublishedReadbacks g_published_readbacks;
// Each registration change's span by its epoch, the last RegistrationLog of them (RegisteredOverSince; written by
// ChangeRegister before the epoch's release).
constexpr uint64_t RegistrationLog = 1024;
struct LoggedRegistration {
	uint64_t epoch = 0, address = 0, size = 0;
};
std::array<LoggedRegistration, RegistrationLog> g_registration_log {};

} // namespace

void BufferCache::WriteDataBuffer(Buffer& buffer, uint64_t address, const void* source,
                                  uint64_t size) {
	auto* bytes = static_cast<const uint8_t*>(source);
	while (size != 0) {
		const auto chunk  = std::min(size, m_staging_buffer.Size());
		const auto offset = m_staging_buffer.Copy(bytes, chunk, 4);
		buffer.CopyFrom(m_scheduler.Current(), m_staging_buffer, offset, buffer.Offset(address),
		                chunk, vk::AccessFlagBits::eHostWrite);
		bytes += chunk;
		address += chunk;
		size -= chunk;
	}
}

struct BufferCache::DownloadCopy {
	Buffer*  buffer        = nullptr;
	uint64_t source_offset = 0;
	uint64_t address       = 0;
	uint64_t size          = 0;
};

struct BufferCache::GuestReadback {
	struct Part { uint64_t address, size, offset; };
	std::vector<Part> parts;
	std::vector<GuestRange> pages;
	uint64_t begin = 0, size = 0, tick = 0, packed_size = 0;
	// KYTY_READBACK_QUEUE: the copy-engine value that completes the copy (0: graphics queue
	// at `tick`), and the graphics tick it waited for.
	uint64_t queue_value = 0, producer_tick = 0;
	size_t slot = 0;
	Buffer* download = nullptr;
	std::atomic<bool> copying {false};
	std::atomic<bool> copied {false};
	// Detach protocol: the reader claims the copy (Pending -> Copying) after the GPU
	// finished; the GPU thread may detach a request whose copy has not started
	// (Pending -> Detached). A detached copy never writes the backing: its pages stay
	// GPU-owned, so the reader faults again and reads the newer GPU state.
	enum State : uint32_t { Pending, Copying, Detached };
	std::atomic<uint32_t> state {Pending};
	// KYTY_RESULT_SNAPSHOTS: served from the snapshot ring (`download`), the parts at their slots, `tick` the copies'; the
	// slots pinned until it is finished; `snapshot_verify`: checked at its finish (result_snapshots_verify).
	bool                  snapshot        = false;
	bool                  snapshot_verify = false;
	std::vector<uint32_t> snapshot_slots;
	// Some of the request's pages hold bytes of [address, address + bytes): its bounds, then its pages. What a range
	// asks of a pending request before it is finished (DrainGuestReadback) or answered (GuestReadbackOver).
	[[nodiscard]] bool Holds(uint64_t address, uint64_t bytes) const {
		if (address >= begin + size || (address < begin && bytes <= begin - address)) return false;
		return std::ranges::any_of(pages, [&](const GuestRange& page) {
			return address < page.End() && (address >= page.address || bytes > page.address - address);
		});
	}
};

// A freed range whose GPU-written bytes are on their way to guest memory (BeginFreedReadback): its pages, the bytes copied
// (at their offsets in m_freed_ring), the graphics tick of the copies, and the bytes GPU work wrote since (`stale`).
struct BufferCache::FreedReadback {
	uint64_t                         begin = 0, size = 0;
	uint64_t                         first = 0, last = 0;
	std::vector<GuestReadback::Part> parts;
	uint64_t                         ring_offset = 0, packed = 0, ring_end = 0;
	uint64_t                         tick        = 0;
	RangeSet                         stale;
	RangeSet                         older_written; // (KYTY_FREED_READBACK_BYTE_GATE's counts: an older one's bytes written back)
};

// A value kept between calls on this thread for its storage (a vector's capacity): a call takes it out of `home` and
// puts it back, so a nested call gets an empty one of its own. (A guest readback's vectors and range set made ~10 heap
// allocations: 1% of the GPU thread on the 1-1 walk.)
template <typename T>
class ScratchValue {
public:
	explicit ScratchValue(T& home): m_home(home), m_value(std::move(home)) {}
	~ScratchValue() { m_home = std::move(m_value); }
	ScratchValue(const ScratchValue&)            = delete;
	ScratchValue& operator=(const ScratchValue&) = delete;
	T& operator*() { return m_value; }

private:
	T& m_home;
	T  m_value;
};

// With the frame pipeline, guest reads of GPU-written memory are copied out
// asynchronously; read-only GPU bindings may overlap the copy.
static bool GuestReadbacksEnabled() {
	return kyty_local_frame_pipeline_mode.load(std::memory_order_relaxed) != 0;
}

std::shared_ptr<BufferCache::GuestReadback> BufferCache::BeginGuestReadback(
    uint64_t address, uint64_t size, bool* completed) {
	if (completed) *completed = false;
	constexpr uint64_t WindowSize = 512 * 1024;
	constexpr uint64_t Capacity = 2 * WindowSize;
	if (!m_resources || !GuestRange {address, size}.Valid() || size > WindowSize) {
		LiveCounters::Add(LiveCounters::RbRejectSize);
		return {};
	}
	if (!GuestReadbacksEnabled()) return {};
	for (size_t slot = 0; slot < GuestReadbackSlots; ++slot) {
		const auto& pending = m_guest_readbacks[slot];
		if (!pending) continue;
		if (pending->copied.load(std::memory_order_acquire)) {
			FinishGuestReadback(slot);
			continue;
		}
		if (std::ranges::any_of(pending->pages, [&](const GuestRange& page) {
			return address >= page.address && address < page.End() && size <= page.End() - address;
		})) {
			return pending;
		}
	}
	// A request spanning several pending page spans cannot share just one ticket.
	DrainGuestReadback(address, size);
	auto& buffer = m_slot_buffers[FindBuffer(address, size)];
	auto begin = std::max(address & ~(WindowSize - 1), buffer.CpuAddress());
	auto end = std::min(std::max(begin + WindowSize, address + size),
	                          buffer.CpuAddress() + buffer.Size());
	// KYTY_READBACK_SPAN: the window also takes the registered host buffers next to this one, up
	// to the aligned window. The guest reads a region of 16 KiB buffers one after another: a
	// fault, a request and a copy each otherwise. Only a wider window that is one mapping with no
	// GPU-written image is taken; else the window stays this buffer's, as without the switch.
	const auto owner_at = [&](uint64_t at) -> Buffer* {
		const BufferId owner_snapshot = LoadOwner(m_page_table.Find(at >> PageTable::kPageBits)); // (one read: LoadOwner)
		const auto*    owner          = owner_snapshot ? &owner_snapshot : nullptr;
		if (owner == nullptr || !*owner) return nullptr;
		auto& next = m_slot_buffers[*owner];
		return !next.is_deleted && next.IsInBounds(at, 1) ? &next : nullptr;
	};
	bool       spans     = false;
	const auto span_mode = kyty_local_readback_span_mode.load(std::memory_order_relaxed);
	const bool span_on   = span_mode == 1 || (span_mode == 2 && !LibKernel::Memory::ReadGuardsOn());
	if (span_on) {
		const auto window_begin = address & ~(WindowSize - 1);
		const auto window_end   = window_begin + WindowSize;
		auto       wide_begin   = begin;
		auto       wide_end     = end;
		while (wide_begin > window_begin) {
			const auto* next = owner_at(wide_begin - 1);
			if (next == nullptr) break;
			wide_begin = std::max(window_begin, next->CpuAddress());
		}
		while (wide_end < window_end) {
			const auto* next = owner_at(wide_end);
			if (next == nullptr) break;
			wide_end = std::min(window_end, next->CpuAddress() + next->Size());
		}
		if ((wide_begin != begin || wide_end != end) &&
		    m_resources->IsMapped(wide_begin, wide_end - wide_begin) &&
		    LibKernel::Memory::IsUniqueGuestBackingRange(wide_begin, wide_end - wide_begin) &&
		    !m_texture_cache.HasGpuWrittenImageOverlap(wide_begin, wide_end - wide_begin)) {
			begin = wide_begin;
			end   = wide_end;
			spans = true;
		}
	}
	if (!m_resources->IsMapped(begin, end - begin) ||
	    !LibKernel::Memory::IsUniqueGuestBackingRange(begin, end - begin)) {
		// The widening is speculative: a buffer registered over memory the game has since unmapped in part (or maps
		// again elsewhere) fails the window, while the pages around the request may still be one mapping. The window
		// keeps those (page by page outwards from the request's): the guest reads such memory page after page, and a
		// window of the request's pages alone faulted again at each next page (3x the write faults, 5x the readbacks).
		const auto good = [&](uint64_t page_begin, uint64_t page_end) {
			return m_resources->IsMapped(page_begin, page_end - page_begin) &&
			       LibKernel::Memory::IsUniqueGuestBackingRange(page_begin, page_end - page_begin);
		};
		auto first = std::max(address & ~(TRACKER_PAGE_SIZE - 1), buffer.CpuAddress());
		auto last  = std::min((address + size + TRACKER_PAGE_SIZE - 1) & ~(TRACKER_PAGE_SIZE - 1),
		                      buffer.CpuAddress() + buffer.Size());
		if (!good(first, last)) {
			LiveCounters::Add(LiveCounters::RbRejectBacking);
			return {};
		}
		while (first > begin && good(first - std::min(TRACKER_PAGE_SIZE, first - begin), first))
			first -= std::min(TRACKER_PAGE_SIZE, first - begin);
		while (last < end && good(last, last + std::min(TRACKER_PAGE_SIZE, end - last)))
			last += std::min(TRACKER_PAGE_SIZE, end - last);
		begin = first;
		end   = last;
		LiveCounters::Add(LiveCounters::RbWindowNarrowed);
	}
	// Only an image the GPU wrote holds bytes the buffer lacks. Other images over the pages
	// (textures the game streams in, images the buffer is newer than) take no part in the
	// copy, as in the synchronous download, and FindImage drains the copy before any use of
	// them. Refusing them sent 1-byte guest reads of texture pages (~5 a frame) to a
	// render-thread download of ~70 us each.
	if (m_texture_cache.HasGpuWrittenImageOverlap(begin, end - begin)) {
		// KYTY_READBACK_NARROW: the widening is speculative; an image elsewhere in the window
		// leaves the request's own pages, if no image covers them, to an asynchronous copy.
		const bool narrow = kyty_local_readback_narrow_mode.load(std::memory_order_relaxed) != 0;
		if (narrow) {
			begin = std::max(address & ~(TRACKER_PAGE_SIZE - 1), buffer.CpuAddress());
			end   = std::min((address + size + TRACKER_PAGE_SIZE - 1) & ~(TRACKER_PAGE_SIZE - 1),
			               buffer.CpuAddress() + buffer.Size());
		}
		if (!narrow || m_texture_cache.HasGpuWrittenImageOverlap(begin, end - begin)) {
			LiveCounters::Add(LiveCounters::RbRejectImage);
			return {};
		}
	}
	thread_local RangeSet   available_home;
	ScratchValue            available_scratch(available_home);
	auto&                   available_pages = *available_scratch;
	available_pages.Clear();
	m_memory_tracker.ForEachDownloadRange<false>(begin, end - begin,
	    [&](uint64_t a, uint64_t bytes) noexcept {
		    m_memory_tracker.ValidateGpuDirtyPages(m_gpu_modified_ranges, a, bytes, "guest readback");
	    },
	    [&](uint64_t a, uint64_t bytes) noexcept {
		    available_pages.Add(a, bytes);
	    });
	// Widening is speculative: pages another ticket already covers must not cause
	// this unrelated request to wait or download the same bytes a second time.
	for (const auto& pending: m_guest_readbacks) {
		if (pending) for (const auto& page: pending->pages)
			available_pages.Subtract(page.address, page.size);
	}
	// KYTY_READBACK_QUEUE: the bytes written back are those of these pages (the window's others are at most copied as
	// envelope fill, never written back): they take the transfer queue while no unfinished GPU write overlaps them,
	// whatever other writes in the window do (at Latria the culling's next stage writing the window sent ~4 readbacks
	// a frame of final bytes behind the whole graphics queue, ~1.2 ms each). When one does but the requested pages'
	// bytes are final, the pieces it overlaps stay GPU-owned for a later request.
	thread_local std::vector<std::pair<uint64_t, uint64_t>> runs_home;
	ScratchValue                                            runs_scratch(runs_home);
	auto&                                                   runs = *runs_scratch;
	runs.clear();
	available_pages.ForEach([&](uint64_t a, uint64_t e) { runs.emplace_back(a, e); });
	// (With the span on, every readback takes the graphics queue: below.)
	if (const auto queue_mode = kyty_local_readback_queue_mode.load(std::memory_order_relaxed);
	    !span_on && queue_mode == 1 && m_graphics.readback_queue != nullptr && m_gpu_writes_on &&
	    m_gpu_writes_from != UINT64_MAX && !runs.empty()) {
		auto& master = m_scheduler.GetMasterSemaphore();
		master.Refresh();
		const uint64_t completed  = master.KnownGpuTick();
		const uint64_t page_begin = address & ~(TRACKER_PAGE_SIZE - 1);
		const uint64_t page_end   = (address + size + TRACKER_PAGE_SIZE - 1) & ~(TRACKER_PAGE_SIZE - 1);
		if (completed >= m_gpu_writes_from && InflightWriteTick(page_begin, page_end, completed, true) == 0) {
			constexpr uint64_t Piece = uint64_t {1} << GpuWriteGranuleBits;
			const auto         drop  = [&](uint64_t from, uint64_t to) {
				if (from < to && InflightWriteTick(from, to, completed, true) != 0) available_pages.Subtract(from, to - from);
			};
			bool narrowed = false;
			for (const auto& [run_begin, run_end]: runs) {
				if (InflightWriteTick(run_begin, run_end, completed, true) == 0) continue;
				narrowed = true;
				// (By write granule, the requested pages apart.)
				for (uint64_t at = run_begin; at < run_end;) {
					const uint64_t next = std::min(run_end, (at / Piece + 1) * Piece);
					if (next <= page_begin || at >= page_end) {
						drop(at, next);
					} else {
						drop(at, std::max(at, page_begin));
						drop(std::min(next, page_end), next);
					}
					at = next;
				}
			}
			if (narrowed) {
				LiveCounters::Add(LiveCounters::RbNarrowed);
				runs.clear();
				available_pages.ForEach([&](uint64_t a, uint64_t e) { runs.emplace_back(a, e); });
			}
		}
	}
	thread_local std::vector<DownloadCopy> copies_home;
	ScratchValue                           copies_scratch(copies_home);
	auto&                                  copies = *copies_scratch;
	copies.clear();
	std::vector<GuestRange> pages;
	pages.reserve(available_pages.Count());
	available_pages.ForEach([&](uint64_t a, uint64_t end) { pages.push_back({a, end - a}); });
	m_gpu_modified_ranges.ForEachIntersection(available_pages, [&](RangeSet::Range range) {
		if (!spans) {
			copies.push_back({&buffer, buffer.Offset(range.address), range.address, range.size});
			return;
		}
		// A copy per host buffer (the window is the buffers found above, all registered).
		for (uint64_t at = range.address, range_end = range.address + range.size; at < range_end;) {
			auto* owner = buffer.IsInBounds(at, 1) ? &buffer : owner_at(at);
			EXIT_IF(owner == nullptr);
			const auto next = std::min(range_end, owner->CpuAddress() + owner->Size());
			copies.push_back({owner, owner->Offset(at), at, next - at});
			at = next;
		}
	});
	if (copies.empty()) {
		if (completed) *completed = true;
		return {};
	}
	// The copies' envelopes in packed regions, one region for envelopes less than 64 KiB apart (the
	// bytes between are copied too and never written back): GPU writes split a window into up to
	// thousands of small ranges, a copy command each otherwise (seconds of driver calls in one frame).
	// The parts place each copy's bytes in the download.
	struct Envelope {
		Buffer*  buffer;
		uint64_t source, size, cursor;
	};
	constexpr uint64_t                 Gap = 64 * 1024;
	thread_local std::vector<Envelope> envelopes_home;
	ScratchValue                       envelopes_scratch(envelopes_home);
	auto&                              envelopes = *envelopes_scratch;
	envelopes.clear();
	std::vector<GuestReadback::Part> parts;
	parts.reserve(copies.size());
	uint64_t packed_size = 0;
	for (const auto& copy: copies) {
		const auto [source_begin, envelope_size] = DownloadEnvelope(copy);
		if (!envelopes.empty() && copy.buffer == envelopes.back().buffer &&
		    source_begin <= envelopes.back().source + envelopes.back().size + Gap) {
			auto&      last = envelopes.back();
			const auto end  = std::max(last.source + last.size, source_begin + envelope_size);
			packed_size += AlignDownload(end - last.source) - AlignDownload(last.size);
			last.size = end - last.source;
		} else {
			envelopes.push_back({copy.buffer, source_begin, envelope_size, packed_size});
			packed_size += AlignDownload(envelope_size);
		}
		parts.push_back({copy.address, copy.size, envelopes.back().cursor + copy.source_offset - envelopes.back().source});
		if (packed_size > Capacity) {
			LiveCounters::Add(LiveCounters::RbRejectCapacity);
			return {};
		}
	}
	LiveCounters::Add(LiveCounters::ReadbackRegions, envelopes.size());
	if (envelopes.front().buffer != envelopes.back().buffer)
		LiveCounters::Add(LiveCounters::RbSpans);
	// KYTY_READBACK_SLOTS: when every slot is pending, the render thread waits for the
	// oldest copy (a GPU tick). Bursts from many guest threads fill the original eight.
	const size_t slots = kyty_local_readback_slots_mode.load(std::memory_order_relaxed) != 0
	                         ? GuestReadbackSlots
	                         : 8;
	size_t slot = 0;
	while (slot < slots && m_guest_readbacks[slot]) ++slot;
	if (slot == slots) {
		slot = 0;
		for (size_t i = 1; i < slots; ++i)
			if (m_guest_readbacks[i]->tick < m_guest_readbacks[slot]->tick) slot = i;
		LiveCounters::Add(LiveCounters::ReadbackEvictions);
		FinishGuestReadback(slot);
	}
	auto& download = m_guest_downloads[slot];
	if (!download)
		download = std::make_unique<Buffer>(m_graphics, m_scheduler,
		    MemoryUsage::Download, 0, vk::BufferUsageFlagBits::eTransferDst, Capacity);
	// A detached copy-engine request may still write this slot.
	if (m_download_queue_values[slot] != 0) {
		m_readback_queue->Wait(m_download_queue_values[slot]);
		m_download_queue_values[slot] = 0;
	}
	auto request = std::make_shared<GuestReadback>();
	request->begin = begin;
	request->size = end - begin;
	request->pages = std::move(pages);
	request->slot = slot;
	request->download = download.get();
	request->packed_size = packed_size;
	// KYTY_READBACK_QUEUE: bytes whose writers the GPU finished
	// need not wait behind the rest of the graphics queue. Not while KYTY_READBACK_SPAN is on: its widened windows and
	// the single-buffer ones over the same pages copied on both queues, which may finish in either order, and stale
	// bytes went back to the game (issue #222: the Nexus floor's runes grainy on Linux; with the span, clean in 3 runs of
	// 3 with every readback on the graphics queue, broken in 1 of 2 with only the widened windows there). The graphics
	// queue copies after all earlier work, in order.
	if (!span_on && ReadbackQueueReady(runs, true, request->producer_tick)) {
		// Also after the slot's last graphics-queue copy (it is submitted: that path flushes).
		request->producer_tick = std::max(request->producer_tick, m_download_ticks[slot]);
		thread_local std::vector<ReadbackQueue::Queue::Region> regions_home;
		ScratchValue                                           regions_scratch(regions_home);
		auto&                                                  regions = *regions_scratch;
		regions.clear();
		for (const auto& envelope: envelopes)
			regions.push_back(
			    {envelope.buffer->Handle(), {envelope.source, envelope.cursor, envelope.size}});
		request->parts = std::move(parts);
		request->queue_value = m_readback_queue->Copy(
		    regions, download->Handle(), m_scheduler.GetMasterSemaphore().Handle(), request->producer_tick,
		    m_scheduler.GetMasterSemaphore().KnownGpuTick() >= request->producer_tick);
		LiveTrace::Event(LiveTrace::RbFast, begin, (end - begin) | request->producer_tick << 32u);
		m_download_queue_values[slot] = request->queue_value;
		request->tick                 = m_scheduler.CurrentTick();
		if (LiveTrace::WriteTicks())
			LiveTrace::Event(LiveTrace::ReadbackTicks, address, size | request->tick << 32u);
		m_guest_readbacks[slot] = request;
		m_active_guest_readbacks |= 1u << slot;
		if (Weave::Enabled()) PublishGuestReadbacks();
		LiveCounters::Add(LiveCounters::AsyncReadbacks);
		return request;
	}
	for (const auto& envelope: envelopes)
		download->CopyFrom(m_scheduler.Current(), *envelope.buffer, envelope.source,
		                   envelope.cursor, envelope.size, vk::AccessFlagBits::eMemoryWrite,
		                   vk::AccessFlagBits::eHostRead,
		                   vk::AccessFlagBits::eMemoryRead | vk::AccessFlagBits::eMemoryWrite,
		                   vk::AccessFlagBits::eHostRead);
	request->parts = std::move(parts);
	request->tick = m_scheduler.CurrentTick();
	m_download_ticks[slot] = request->tick;
	if (LiveTrace::WriteTicks()) LiveTrace::Event(LiveTrace::ReadbackTicks, address, size | request->tick << 32u);
	m_scheduler.Flush();
	// Keep GPU ownership and page protection until the caller has copied every byte.
	// Subsequent accesses to this window must retire this request before proceeding.
	m_guest_readbacks[slot] = request;
	m_active_guest_readbacks |= 1u << slot;
	if (Weave::Enabled()) PublishGuestReadbacks();
	LiveCounters::Add(LiveCounters::AsyncReadbacks);
	return request;
}

// Local diagnostic: every GPU write into guest buffers (tracew), noted or not.
static void TraceGpuWrite(uint64_t vaddr, uint64_t size, uint64_t tick) {
	if (LiveTrace::WriteTicks()) LiveTrace::Event(LiveTrace::GpuWrite, vaddr, size | tick << 32u);
}

void BufferCache::ResetGpuWrites() {
	m_gpu_writes_base += m_gpu_writes.size(); // (the counters' last numbers stay below it)
	m_gpu_writes.clear();
	m_gpu_writes_head = m_gpu_writes_stamped = 0;
	m_gpu_big_writes.clear();
	m_gpu_write_stamps.clear();
}

// The tick of the write at `index` (UINT64_MAX: not stamped yet).
uint64_t BufferCache::GpuWriteTick(size_t index) const {
	if (index >= m_gpu_writes_stamped) return UINT64_MAX;
	const auto number = m_gpu_writes_base + index;
	const auto stamp  = std::upper_bound(m_gpu_write_stamps.begin(), m_gpu_write_stamps.end(), number,
	                                     [](uint64_t value, const auto& entry) { return value < entry.first; });
	return stamp != m_gpu_write_stamps.end() ? stamp->second : UINT64_MAX;
}

#if defined(_WIN32)
extern "C" __declspec(dllimport) unsigned short __stdcall RtlCaptureStackBackTrace(unsigned long, unsigned long, void**,
                                                                                    unsigned long*);
#endif

// KYTY_GPU_WRITE_WATCH=<hex begin>-<hex end> (diagnostics): the GPU writes (written buffer bindings) that cover a part
// of the range, each new (address, size, caller chain) once: WRITE-WATCH lines (the first 64).
static void LogGpuWriteWatch(uint64_t vaddr, uint64_t size) {
#if defined(_WIN32)
	static const auto watch = [] {
		std::pair<uint64_t, uint64_t> range {0, 0};
		if (const char* text = std::getenv("KYTY_GPU_WRITE_WATCH"); text != nullptr) {
			char* end    = nullptr;
			range.first  = std::strtoull(text, &end, 16);
			range.second = end != nullptr && *end == '-' ? std::strtoull(end + 1, nullptr, 16) : 0;
		}
		return range;
	}();
	if (watch.second <= watch.first || vaddr >= watch.second || vaddr + size <= watch.first) return;
	std::array<void*, 12> frames {};
	unsigned long         hash  = 0;
	const auto            count = RtlCaptureStackBackTrace(1, static_cast<unsigned long>(frames.size()), frames.data(), &hash);
	static std::mutex                   mutex;
	static std::unordered_map<uint64_t, uint32_t> seen;
	const uint64_t key = (vaddr * 31 + size) * 1000003 + hash;
	{
		std::lock_guard lock(mutex);
		if (seen.size() >= 64 && !seen.contains(key)) return;
		if (seen[key]++ != 0) return;
	}
	std::string text = fmt::format("WRITE-WATCH addr=0x{:x} size=0x{:x} srt_shader=0x{:x}:", vaddr, size,
	                               Libs::LibKernel::Memory::g_srt_shader_hash);
	for (unsigned i = 0; i < count; i++) {
		const auto address = reinterpret_cast<uint64_t>(frames[i]);
		text += address >= 0x140000000ull && address < 0x150000000ull ? fmt::format(" exe+0x{:x}", address - 0x140000000ull)
		                                                               : fmt::format(" 0x{:x}", address);
	}
	std::printf("%s\n", text.c_str());
	std::fflush(stdout);
#else
	(void)vaddr, (void)size;
#endif
}

// KYTY_READBACK_QUEUE. GPU thread, inside a command: the write is recorded at or after the
// current tick, so its tick is only set at the next point between commands. Every GPU write
// into a guest buffer is noted: shader writes, uploads, image copies and buffer joins.
void BufferCache::NoteGpuWrite(uint64_t vaddr, uint64_t size) {
	// (Bytes of a pending freed range written again: never written back from its copies.)
	if (vaddr < m_freed_hi && m_freed_lo < vaddr + size) [[unlikely]] NoteFreedWrite(vaddr, size);
	LogGpuWriteWatch(vaddr, size);
	TraceGpuWrite(vaddr, size, m_scheduler.CurrentTick());
	if (kyty_local_readback_queue_mode.load(std::memory_order_relaxed) == 0 || m_graphics.readback_queue == nullptr) {
		if (m_gpu_writes_on) {
			m_gpu_writes_on = false;
			ResetGpuWrites();
		}
		return;
	}
	// Starting, or no point between commands for very long: forget what is not stamped and
	// refuse the fast path until everything recorded so far has completed.
	constexpr size_t Limit = size_t {1} << 20;
	if (!m_gpu_writes_on || m_gpu_writes.size() - m_gpu_writes_head >= Limit) {
		m_gpu_writes_on = true;
		ResetGpuWrites();
		m_gpu_writes_from = UINT64_MAX;
	}
	// Writes not stamped yet all get the same tick at the next point between commands: a range
	// noted again before then (a dispatch run writing the same buffers) adds nothing.
	for (size_t i = m_gpu_writes.size(), last = std::max(m_gpu_writes_stamped, i > 4 ? i - 4 : 0); i > last; --i)
		if (m_gpu_writes[i - 1].begin == vaddr && m_gpu_writes[i - 1].end == vaddr + size) return;
	const bool big = ((vaddr + size - 1) >> GpuWriteGranuleBits) - (vaddr >> GpuWriteGranuleBits) >= GpuWriteSpan;
	m_gpu_writes.push_back({vaddr, vaddr + size, big});
	if (big) {
		m_gpu_big_writes.push_back(m_gpu_writes_base + m_gpu_writes.size() - 1);
	} else {
		const auto number = m_gpu_writes_base + m_gpu_writes.size(); // (1 + the write's)
		for (auto g = vaddr >> GpuWriteGranuleBits; g <= (vaddr + size - 1) >> GpuWriteGranuleBits; ++g)
			m_gpu_write_last[GpuWriteCounter(g)] = number;
	}
}


// KYTY_READBACK_QUEUE. GPU thread: the latest tick of a possibly unfinished GPU write
// overlapping [begin, end); 0 when there is none. Between commands (guest readbacks run there)
// every noted write is recorded by now and gets its tick; inside a command an undated write
// may still be recorded later, so it yields UINT64_MAX.
uint64_t BufferCache::InflightWriteTick(uint64_t begin, uint64_t end, uint64_t completed,
                                        bool between_commands) {
	if (between_commands) {
		const uint64_t current = m_scheduler.CurrentTick();
		if (m_gpu_writes_stamped < m_gpu_writes.size()) {
			const auto end = m_gpu_writes_base + m_gpu_writes.size();
			if (!m_gpu_write_stamps.empty() && m_gpu_write_stamps.back().second == current)
				m_gpu_write_stamps.back().first = end;
			else
				m_gpu_write_stamps.emplace_back(end, current);
			m_gpu_writes_stamped = m_gpu_writes.size();
		}
		if (m_gpu_writes_from == UINT64_MAX) m_gpu_writes_from = current;
	}
	// Stamps never decrease: the completed writes are a prefix of the dated ones.
	while (!m_gpu_write_stamps.empty() && m_gpu_write_stamps.front().second <= completed) {
		m_gpu_writes_head = static_cast<size_t>(m_gpu_write_stamps.front().first - m_gpu_writes_base);
		m_gpu_write_stamps.pop_front();
	}
	if (m_gpu_writes_head >= 4096 && m_gpu_writes_head * 2 >= m_gpu_writes.size()) {
		m_gpu_writes.erase(m_gpu_writes.begin(), m_gpu_writes.begin() + static_cast<std::ptrdiff_t>(m_gpu_writes_head));
		m_gpu_writes_stamped -= m_gpu_writes_head;
		m_gpu_writes_base += m_gpu_writes_head;
		m_gpu_writes_head = 0;
	}
	// Ticks grow with the index (undated writes are last): the latest overlapping write has the largest.
	const auto tick_of = [&](size_t index) { return GpuWriteTick(index); };
	if (end <= begin) {
		for (size_t i = m_gpu_writes.size(); i > m_gpu_writes_head; --i) {
			const auto& write = m_gpu_writes[i - 1];
			if (write.begin < end && begin < write.end) return tick_of(i - 1);
		}
		return 0;
	}
	// The big writes (not in m_gpu_write_last), from their own list: the latest overlapping one.
	while (!m_gpu_big_writes.empty() && m_gpu_big_writes.front() < m_gpu_writes_base + m_gpu_writes_head)
		m_gpu_big_writes.pop_front();
	size_t found = 0; // 1 + the index of the latest overlapping write found
	for (auto it = m_gpu_big_writes.rbegin(); it != m_gpu_big_writes.rend(); ++it) {
		const auto  index = static_cast<size_t>(*it - m_gpu_writes_base);
		const auto& write = m_gpu_writes[index];
		if (write.begin < end && begin < write.end) {
			found = index + 1;
			break;
		}
	}
	// The last small write in the range's granules completed (the in-flight writes are the log's tail): none in flight
	// overlaps it. Else none after that one does (a later one would be the last there), and one before the overlapping
	// big write is older than it.
	uint64_t last = 0;
	for (auto g = begin >> GpuWriteGranuleBits; g <= (end - 1) >> GpuWriteGranuleBits; ++g)
		last = std::max(last, m_gpu_write_last[GpuWriteCounter(g)]);
	if (last > m_gpu_writes_base + m_gpu_writes_head) {
		const auto start = static_cast<size_t>(std::min<uint64_t>(last - m_gpu_writes_base, m_gpu_writes.size()));
		for (size_t i = start; i > std::max(m_gpu_writes_head, found); --i) {
			const auto& write = m_gpu_writes[i - 1];
			if (!write.big && write.begin < end && begin < write.end) {
				found = i;
				break;
			}
		}
	}
	return found == 0 ? 0 : tick_of(found - 1);
}

bool BufferCache::ReadbackQueueReady(std::span<const std::pair<uint64_t, uint64_t>> ranges,
                                     bool between_commands, uint64_t& wait_tick) {
	const auto mode = kyty_local_readback_queue_mode.load(std::memory_order_relaxed);
	if (mode == 0 || m_graphics.readback_queue == nullptr || !m_gpu_writes_on) return false;
	auto& master = m_scheduler.GetMasterSemaphore();
	master.Refresh();
	const uint64_t completed = master.KnownGpuTick();
	uint64_t       producer  = 0;
	for (const auto& [begin, end]: ranges)
		producer = std::max(producer, InflightWriteTick(begin, end, completed, between_commands));
	// Writes before the log started are dated only once everything recorded then completed.
	if (m_gpu_writes_from == UINT64_MAX || completed < m_gpu_writes_from) return false;
	// An unfinished writer of the bytes: the graphics queue copies them after it.
	if (producer != 0) return false;
	if (!m_readback_queue) m_readback_queue = std::make_unique<ReadbackQueue::Queue>(m_graphics);
	LiveCounters::Add(LiveCounters::RbQueueDone);
	wait_tick = completed;
	return true;
}

void BufferCache::CopyGuestReadback(const std::shared_ptr<GuestReadback>& request) {
	if (request->copying.exchange(true, std::memory_order_acq_rel)) {
		while (!request->copied.load(std::memory_order_acquire)) request->copied.wait(false);
		return;
	}
	if (request->queue_value != 0) {
		m_readback_queue->Wait(request->queue_value);
		m_scheduler.WaitPriorityOperations(request->producer_tick);
	} else {
		m_scheduler.GetMasterSemaphore().Wait(request->tick);
		m_scheduler.WaitPriorityOperations(request->tick);
	}
	uint32_t pending = GuestReadback::Pending;
	if (request->state.compare_exchange_strong(pending, GuestReadback::Copying, std::memory_order_acq_rel)) {
		if (request->snapshot) [[unlikely]] {
			for (const auto& part: request->parts) request->download->Invalidate(part.offset, part.size);
		} else {
			request->download->Invalidate(0, request->packed_size);
		}
		const auto* source = request->download->Mapped().data();
		for (const auto& part: request->parts) WriteBackGpuOwned(part.address, source + part.offset, part.size, "readback");
	}
	request->copied.store(true, std::memory_order_release);
	request->copied.notify_all();
}

void BufferCache::DrainGuestReadback(uint64_t address, uint64_t size, bool gpu_read_only, bool gpu_write) {
	// Read-only bindings use device bytes. Pending copies retain GPU ownership
	// and CPU-clean pages, so synchronization cannot upload over those bytes. (A speculative translation's ranges
	// are obtained again when it is committed.)
	if (!m_active_guest_readbacks || gpu_read_only || Spec::Current() != nullptr) return;
	for (size_t slot = 0; slot < GuestReadbackSlots; ++slot) {
		const auto& request = m_guest_readbacks[slot];
		if (!request) continue;
		if (address != 0 && !request->Holds(address, size)) continue;
		FinishGuestReadback(slot, gpu_write && kyty_local_readback_detach_mode.load(std::memory_order_relaxed) != 0);
	}
}

void BufferCache::FinishGuestReadback(size_t slot, bool detach, bool verify_snapshot) {
	auto request = m_guest_readbacks[slot];
	if (!request) return;
	uint32_t pending = GuestReadback::Pending;
	if (detach && !request->copied.load(std::memory_order_acquire) &&
	    request->state.compare_exchange_strong(pending, GuestReadback::Detached, std::memory_order_acq_rel)) {
		// The pages stay GPU-owned (ranges and page marks untouched): the next GPU
		// write keeps them so, and a reader faults again for the newer bytes.
		LiveCounters::Add(LiveCounters::ReadbackDetaches);
		if (request->snapshot) [[unlikely]] UnpinResultSnapshot(*request); // (its reader never copies now)
		m_guest_readbacks[slot].reset();
		m_active_guest_readbacks &= ~(1u << slot);
		if (Weave::Enabled()) PublishGuestReadbacks();
		return;
	}
	if (!request->copied.load(std::memory_order_acquire)) {
		// (The game thread copying may wait for an asynchronous texture restore under its
		// write-back, which nothing would submit while this thread waits.)
		TextureOffload::SubmitRestores();
		LiveCensus::Scope census(LiveCensus::ReadbackWait, reinterpret_cast<uint64_t>(__builtin_return_address(0)),
		                         reinterpret_cast<uint64_t>(__builtin_return_address(1)));
		LiveCensus::WaitScope waiting(LiveCensus::WaitReadback);
		while (!request->copied.load(std::memory_order_acquire)) request->copied.wait(false);
	}
	if (request->snapshot) [[unlikely]] {
		// (Copied: the ring's slots are free again. The verify reads the bytes the reader wrote back, still GPU-owned
		// pages no thread could write since, against a synchronous readback of the same bytes.)
		if (verify_snapshot && request->snapshot_verify &&
		    request->state.load(std::memory_order_acquire) == GuestReadback::Copying) {
			std::vector<DownloadCopy> copies;
			std::vector<uint8_t>      expected;
			if (IsRegionRegistered(request->begin, request->size)) {
				auto& buffer = m_slot_buffers[FindBuffer(request->begin, request->size)];
				for (const auto& part: request->parts) {
					const auto* now = LibKernel::Memory::TryGetBackingPointer(part.address, part.size);
					if (now == nullptr || !buffer.IsInBounds(part.address, part.size)) {
						copies.clear();
						break;
					}
					copies.push_back({&buffer, buffer.Offset(part.address), part.address, part.size});
					expected.insert(expected.end(), now, now + part.size);
				}
			}
			if (!copies.empty()) VerifyResultSnapshot(copies, expected, request->tick);
		}
		UnpinResultSnapshot(*request);
	}
	LiveCounters::Add(LiveCounters::ReadbackParts, request->parts.size());
	LiveCounters::Add(LiveCounters::GpuRangeEntries, m_gpu_modified_ranges.Count());
	{
		const std::unique_lock lock(m_gpu_modified_mutex);
		m_gpu_modified_ranges.SubtractSorted(request->parts);
		++m_gpu_coverage_epoch;
	}
	// The renderer may have dirtied other pages in the widened window since handoff.
	for (const auto& page: request->pages)
		m_memory_tracker.UnmarkRegionAsGpuModified(page.address, page.size);
	m_guest_readbacks[slot].reset();
	m_active_guest_readbacks &= ~(1u << slot);
	if (Weave::Enabled()) PublishGuestReadbacks();
}

bool BufferCache::GuestReadbackOver(uint64_t vaddr, uint64_t size) const {
	// (A weave thread: the slots are the GPU thread's and change under it; it reads their published copy.)
	if (Weave::OffGpuThread()) return PublishedReadbackOver(vaddr, size);
	if (!m_active_guest_readbacks) return false;
	return std::ranges::any_of(m_guest_readbacks,
	                           [&](const auto& request) { return request && request->Holds(vaddr, size); });
}

// The GPU thread, after each change of the readback slots while the weave is enabled (from start-up on, so the copy
// is current whenever a worker runs, after a resume too): the pending requests as a seqlock, the sequence word odd
// while the ranges are written. A request is published by its pages, or by its bounds past PublishedPages of them.
void BufferCache::PublishGuestReadbacks() {
	static_assert(PublishedSlots == GuestReadbackSlots);
	auto&      published = g_published_readbacks;
	const auto sequence  = published.sequence.load(std::memory_order_relaxed);
	published.sequence.store(sequence + 1, std::memory_order_relaxed);
	std::atomic_thread_fence(std::memory_order_release);
	published.active.store(m_active_guest_readbacks, std::memory_order_relaxed);
	for (size_t slot = 0; slot < GuestReadbackSlots; ++slot) {
		const auto& request = m_guest_readbacks[slot];
		if (((m_active_guest_readbacks >> slot) & 1u) == 0 || !request) continue;
		auto&      ranges   = published.ranges[slot];
		const bool by_pages = request->pages.size() <= PublishedPages;
		for (size_t i = 0; i < PublishedPages; ++i) {
			uint64_t begin = 0, end = 0;
			if (by_pages && i < request->pages.size()) {
				begin = request->pages[i].address;
				end   = request->pages[i].End();
			} else if (!by_pages && i == 0) {
				begin = request->begin;
				end   = request->begin + request->size;
			}
			ranges[i * 2].store(begin, std::memory_order_relaxed);
			ranges[i * 2 + 1].store(end, std::memory_order_relaxed);
		}
	}
	published.sequence.store(sequence + 2, std::memory_order_release);
}

// A weave thread's GuestReadbackOver: the published ranges read whole between two equal even sequence words (a range
// meeting a request's published pages or bounds is over it). Yes when the GPU thread kept writing through every try.
bool BufferCache::PublishedReadbackOver(uint64_t vaddr, uint64_t size) const {
	const auto& published = g_published_readbacks;
	for (uint32_t attempt = 0; attempt < 64; ++attempt) {
		const auto sequence = published.sequence.load(std::memory_order_acquire);
		if ((sequence & 1u) != 0) continue;
		bool       over   = false;
		const auto active = published.active.load(std::memory_order_relaxed);
		for (size_t slot = 0; slot < GuestReadbackSlots && !over; ++slot) {
			if (((active >> slot) & 1u) == 0) continue;
			const auto& ranges = published.ranges[slot];
			for (size_t i = 0; i < PublishedPages && !over; ++i) {
				const auto begin = ranges[i * 2].load(std::memory_order_relaxed);
				const auto end   = ranges[i * 2 + 1].load(std::memory_order_relaxed);
				over             = begin < end && vaddr < end && begin < vaddr + size;
			}
		}
		std::atomic_thread_fence(std::memory_order_acquire);
		if (published.sequence.load(std::memory_order_relaxed) == sequence) return over;
	}
	return true;
}

// All metadata and mapped reads belong to the GPU thread. A slot is reused only
// after its copy tick completes; speculative copies never publish CPU ownership.
struct BufferCache::CopyFeedback {
	static constexpr uint64_t SlotSize = 64 * 1024;
	static constexpr size_t SlotCount = 512;
	struct Slot {
		uint64_t address = 0, size = 0, tick = 0, mapping_epoch = 0;
		vk::Buffer owner = nullptr;
	};
	Buffer download;
	std::array<Slot, SlotCount> slots {};
	// S299 (KYTY_SELF_SERVE): each slot's fields published for a game thread's probe, a seqlock each: the generation
	// is odd while the GPU thread writes them. Written wherever `slots` change (Publish), and emptied the moment a slot
	// is chosen for reuse, before the copy into it is recorded.
	struct Published {
		std::atomic<uint64_t> generation {0}, address {0}, size {0}, tick {0}, mapping_epoch {0};
	};
	std::array<Published, SlotCount> published {};
	void Publish(size_t i) {
		auto&       p = published[i];
		const auto& s = slots[i];
		const auto  g = p.generation.load(std::memory_order_relaxed);
		p.generation.store(g + 1, std::memory_order_relaxed);
		std::atomic_thread_fence(std::memory_order_release);
		p.address.store(s.address, std::memory_order_relaxed);
		p.size.store(s.size, std::memory_order_relaxed);
		p.tick.store(s.tick, std::memory_order_relaxed);
		p.mapping_epoch.store(s.mapping_epoch, std::memory_order_relaxed);
		p.generation.store(g + 2, std::memory_order_release);
	}
	void PublishEmpty(size_t i) {
		auto&      p = published[i];
		const auto g = p.generation.load(std::memory_order_relaxed);
		p.generation.store(g + 1, std::memory_order_relaxed);
		std::atomic_thread_fence(std::memory_order_release);
		p.address.store(0, std::memory_order_relaxed);
		p.generation.store(g + 2, std::memory_order_release);
	}
	// Slot of each snapshot by its guest address, sorted by address (at most SlotCount entries:
	// a search of one array, where a map walked cold tree nodes on every GPU write).
	std::vector<std::pair<uint64_t, size_t>> index;
	size_t cursor = 0;
	[[nodiscard]] auto UpperBound(uint64_t address) {
		return std::upper_bound(index.begin(), index.end(), address,
		                        [](uint64_t value, const auto& entry) { return value < entry.first; });
	}
	[[nodiscard]] auto LowerBound(uint64_t address) {
		return std::lower_bound(index.begin(), index.end(), address,
		                        [](const auto& entry, uint64_t value) { return entry.first < value; });
	}
	bool Erase(uint64_t address) {
		const auto it = LowerBound(address);
		if (it == index.end() || it->first != address) return false;
		index.erase(it);
		return true;
	}
	bool Insert(uint64_t address, size_t slot) {
		const auto it = LowerBound(address);
		if (it != index.end() && it->first == address) return false;
		index.insert(it, {address, slot});
		return true;
	}
	// Index entries per 16 MiB granule, hashed into 4096 counters: a range whose granules count
	// none overlaps no entry, and the walk of the index (a cold tree) is skipped. Counters two
	// granules share only cost that walk.
	std::array<uint16_t, 4096> granules {};
	void Count(const Slot& slot, int delta) {
		for (uint64_t g = slot.address >> 24u; g <= (slot.address + slot.size - 1) >> 24u; ++g)
			granules[g & 4095u] = static_cast<uint16_t>(granules[g & 4095u] + delta);
	}
	[[nodiscard]] bool MayOverlap(uint64_t vaddr, uint64_t size) const {
		const uint64_t first = vaddr >> 24u, last = (vaddr + size - 1) >> 24u;
		if (size == 0 || last - first >= granules.size()) return true;
		for (uint64_t g = first; g <= last; ++g)
			if (granules[g & 4095u] != 0) return true;
		return false;
	}
	CopyFeedback(GraphicContext& graphics, CommandScheduler& scheduler)
	    : download(graphics, scheduler, MemoryUsage::Download, 0,
	               vk::BufferUsageFlagBits::eTransferDst, SlotCount * SlotSize) {
		// Each slot has a separate non-coherent atom, even when adjacent slots are in flight.
		const auto atom = graphics.physical_device_properties.limits.nonCoherentAtomSize;
		EXIT_IF(atom == 0 || SlotSize % atom != 0);
	}
};

void BufferCache::InvalidateCopyFeedback(uint64_t vaddr, uint64_t size) {
	if (m_snap_on) [[unlikely]] InvalidateResultSnapshots(vaddr, size); // (KYTY_RESULT_SNAPSHOTS: the same sites)
	if (!m_copy_feedback || m_copy_feedback->index.empty()) return;
	auto& feedback = *m_copy_feedback;
	if (!feedback.MayOverlap(vaddr, size)) return;
	auto it = feedback.LowerBound(vaddr);
	if (it != feedback.index.begin()) {
		const auto prior = std::prev(it);
		const auto& slot = feedback.slots[prior->second];
		if (slot.address + slot.size > vaddr) it = prior;
	}
	auto last = it;
	for (; last != feedback.index.end() && last->first < vaddr + size; ++last) {
		feedback.Count(feedback.slots[last->second], -1);
		feedback.slots[last->second].address = 0;
		feedback.PublishEmpty(last->second);
	}
	feedback.index.erase(it, last);
}

void BufferCache::ScheduleCopyFeedback(uint64_t vaddr, uint64_t size) {
	if (kyty_local_copy_feedback_mode.load(std::memory_order_relaxed) == 0) return;
	if (auto* spec = Spec::Current()) return void(spec->feedbacks.push_back({vaddr, vaddr + size})); // (at its commit)
	const auto mapping_epoch = m_resources ? m_resources->MappingEpoch() : 0;
	if (!m_resources || !GuestRange {vaddr, size}.Valid() ||
	    ((vaddr | size) & 3u) != 0 || size > CopyFeedback::SlotSize ||
	    !m_gpu_modified_ranges.Contains(vaddr, size) ||
	    m_texture_cache.HasTrackedDataOverlap(vaddr, size) ||
	    !m_resources->IsMapped(vaddr, size) ||
	    !LibKernel::Memory::IsUniqueGuestBackingRange(vaddr, size)) {
		return;
	}
	const BufferId owner_snapshot = LoadOwner(m_page_table.Find(vaddr >> PageTable::kPageBits)); // (one read: LoadOwner)
	const auto*    owner_id       = owner_snapshot ? &owner_snapshot : nullptr;
	auto* owner = owner_id && *owner_id ? m_slot_buffers.try_get(*owner_id) : nullptr;
	if (!owner || owner->is_deleted || !owner->IsInBounds(vaddr, size)) {
		return;
	}
	if (!m_copy_feedback) {
		m_copy_feedback = std::make_unique<CopyFeedback>(m_graphics, m_scheduler);
		m_copy_feedback_published.store(m_copy_feedback.get(), std::memory_order_release);
	}
	auto& feedback = *m_copy_feedback;
	auto& master = m_scheduler.GetMasterSemaphore();
	size_t selected = CopyFeedback::SlotCount;
	for (unsigned refresh = 0; refresh < 2 && selected == CopyFeedback::SlotCount; ++refresh) {
		if (refresh) master.Refresh();
		const auto completed = master.KnownGpuTick();
		// Prefer an invalidated slot, then evict an old completed snapshot if necessary.
		for (unsigned evict = 0; evict < 2 && selected == CopyFeedback::SlotCount; ++evict) {
			for (size_t n = 0; n < CopyFeedback::SlotCount; ++n) {
				const auto i = (feedback.cursor + n) % CopyFeedback::SlotCount;
				const auto& slot = feedback.slots[i];
				if (slot.tick <= completed && (evict || slot.address == 0)) {
					selected = i;
					break;
				}
			}
		}
	}
	if (selected == CopyFeedback::SlotCount) {
		return; // Never submit or wait merely to obtain speculative storage.
	}
	if (m_resources->MappingEpoch() != mapping_epoch) return;
	auto& slot = feedback.slots[selected];
	if (slot.address && feedback.Erase(slot.address)) {
		feedback.Count(slot, -1);
	}
	feedback.PublishEmpty(selected);
	InvalidateCopyFeedback(vaddr, size);
	auto& command = m_scheduler.Current();
	if (command.InCopyRun()) {
		// The copy just made is in the open run: the snapshot follows the run's copies (CommandBuffer::CopyAfterRun).
		feedback.download.written_serial = m_scheduler.CommandSerial();
		command.CopyAfterRun(owner->Handle(), owner->Offset(vaddr), feedback.download.Handle(),
		                     selected * CopyFeedback::SlotSize, size);
	} else if (static auto& batch = LiveSwitch::Find("feedback_batch", 0);
	           batch.load(std::memory_order_relaxed) != 0 && CommandScheduler::ThreadRecorder() == nullptr) {
		// KYTY_FEEDBACK_BATCH (live feedback_batch, default off; not on a recorder's thread: a speculation's buffers
		// keep the snapshot in place): the snapshot is copied
		// as the open buffer closes, with the others there behind one barrier each side, not behind two of its own
		// here. Later work in the buffer that writes the range invalidates the slot (InvalidateCopyFeedback), so what
		// the copy reads then is what it would read here whenever the slot is still used. (The source outlives the
		// buffer: DeleteBuffer defers.)
		feedback.download.written_serial = m_scheduler.CommandSerial();
		m_feedback_batch.push_back({owner->Handle(), owner->Offset(vaddr), selected * CopyFeedback::SlotSize, size});
	} else {
		feedback.download.CopyFrom(command, *owner, owner->Offset(vaddr), selected * CopyFeedback::SlotSize, size,
		                           vk::AccessFlagBits::eMemoryWrite,
		                           vk::AccessFlagBits::eMemoryWrite | vk::AccessFlagBits::eHostRead,
		                           vk::AccessFlagBits::eMemoryRead | vk::AccessFlagBits::eMemoryWrite,
		                           vk::AccessFlagBits::eHostRead);
	}
	slot = {vaddr, size, m_scheduler.CurrentTick(), mapping_epoch, owner->Handle()};
	if (feedback.Insert(vaddr, selected)) feedback.Count(slot, 1);
	feedback.Publish(selected);
	feedback.cursor = (selected + 1) % CopyFeedback::SlotCount;
	if (static auto& eager = LiveSwitch::Find("eager_feedback", 0);
	    eager.load(std::memory_order_relaxed) != 0) {
		if (m_eager_feedback.size() >= CopyFeedback::SlotCount) m_eager_feedback.pop_front();
		m_eager_feedback.push_back({selected, vaddr, size, slot.tick});
	}
}

// KYTY_EAGER_FEEDBACK. A snapshot is written back only once its tick completed and while its slot still holds it: a
// later GPU write over the range invalidates the slot (InvalidateCopyFeedback), so no later write is in flight.
// TryGuestReadFromFeedback publishes only GPU-modified, CPU-clean bytes and unprotects as a fault's read would.
void BufferCache::WriteBackCompletedFeedback(bool may_wait) {
	// (Called between guest packets: nothing to do until the oldest snapshot's tick completes.)
	if (m_eager_feedback.empty() || m_eager_feedback.front().tick > m_scheduler.GetMasterSemaphore().KnownGpuTick()) return;
	static auto& eager  = LiveSwitch::Find("eager_feedback", 0);
	static auto& verify = LiveSwitch::Find("eager_feedback_verify", 0);
	if (eager.load(std::memory_order_relaxed) == 0 || !m_copy_feedback) {
		m_eager_feedback.clear();
		return;
	}
	const auto completed = m_scheduler.GetMasterSemaphore().KnownGpuTick();
	while (!m_eager_feedback.empty() && m_eager_feedback.front().tick <= completed) {
		const auto entry = m_eager_feedback.front();
		m_eager_feedback.pop_front();
		const auto& slot = m_copy_feedback->slots[entry.slot];
		if (slot.address != entry.address || slot.tick != entry.tick) {
			LiveCounters::Add(LiveCounters::EagerStale);
		} else if (!IsRegionRegistered(entry.address, entry.size) ||
		           !m_memory_tracker.IsRegionGpuModified(entry.address, entry.size)) {
			LiveCounters::Add(LiveCounters::EagerClean);
		} else if (const auto every = verify.load(std::memory_order_relaxed);
		           may_wait && every > 0 && ++m_eager_verify_count % static_cast<uint64_t>(every) == 0 &&
		           VerifyEagerFeedback(entry)) {
			LiveCounters::Add(LiveCounters::EagerWritten);
		} else if (TryGuestReadFromFeedback(entry.address, entry.size, false)) {
			LiveCounters::Add(LiveCounters::EagerWritten);
		} else {
			LiveCounters::Add(LiveCounters::EagerRefused);
		}
	}
}

// KYTY_EAGER_FEEDBACK_VERIFY (live eager_feedback_verify N, default 0): every Nth write-back, the snapshot's bytes
// against what a fault's read would fetch with no snapshot at that moment: the source buffer's GPU-written bytes read
// back now (DownloadBufferMemory, synchronous: the verify arm's time is not the lever's). Those bytes, read back, are
// what the guest gets; a byte the snapshot holds otherwise is counted (eager_mismatch, a line for the first 8). False
// when it did not run (the write-back then as usual).
bool BufferCache::VerifyEagerFeedback(const EagerFeedback& entry) {
	auto&      feedback = *m_copy_feedback;
	const auto begin    = entry.address & ~(TRACKER_PAGE_SIZE - 1);
	const auto end      = (entry.address + entry.size + TRACKER_PAGE_SIZE - 1) & ~(TRACKER_PAGE_SIZE - 1);
	if (m_scheduler.Current().InCopyRun() || Spec::Current() != nullptr) return false;
	for (const auto& pending: m_guest_readbacks)
		if (pending && pending->begin < end && begin < pending->begin + pending->size) return false;
	auto& buffer = m_slot_buffers[FindBuffer(entry.address, entry.size)];
	if (!buffer.IsInBounds(begin, end - begin)) return false;
	// Every GPU-written byte of its pages read back (the protection goes for the pages whole, as a fault's read would
	// drop it); the snapshot compared over its own range, the GPU-written bytes in it.
	std::vector<DownloadCopy> copies;
	m_gpu_modified_ranges.ForEachIntersection(begin, end - begin, [&](RangeSet::Range range) {
		copies.push_back({&buffer, buffer.Offset(range.address), range.address, range.size});
	});
	if (copies.empty()) return false;
	struct Compared {
		uint64_t address, size, at;
	};
	std::vector<Compared> compared;
	std::vector<uint8_t>  snapshot;
	for (const auto& copy: copies) {
		const auto first = std::max(copy.address, entry.address);
		const auto last  = std::min(copy.address + copy.size, entry.address + entry.size);
		if (first >= last) continue;
		const auto offset = entry.slot * CopyFeedback::SlotSize + (first - entry.address);
		feedback.download.Invalidate(offset, last - first);
		const auto* from = feedback.download.Mapped().data() + offset;
		compared.push_back({first, last - first, snapshot.size()});
		snapshot.insert(snapshot.end(), from, from + (last - first));
	}
	LiveCounters::Add(LiveCounters::SyncDownloads);
	DownloadBufferMemory(copies);
	uint64_t mismatched = 0;
	for (const auto& part: compared) {
		const auto* now = LibKernel::Memory::TryGetBackingPointer(part.address, part.size);
		if (now == nullptr) continue; // (unmapped meanwhile: nothing to compare)
		for (uint64_t i = 0; i < part.size; ++i) mismatched += now[i] != snapshot[part.at + i] ? 1u : 0u;
	}
	{
		const std::unique_lock lock(m_gpu_modified_mutex);
		m_gpu_modified_ranges.SubtractSorted(copies);
		++m_gpu_coverage_epoch;
	}
	m_memory_tracker.UnmarkRegionAsGpuModified(begin, end - begin);
	LiveCounters::Add(LiveCounters::EagerVerified);
	if (mismatched != 0) {
		LiveCounters::Add(LiveCounters::EagerMismatch);
		static std::atomic<uint32_t> reports {0};
		if (reports.fetch_add(1, std::memory_order_relaxed) < 8)
			std::printf("EAGER_FEEDBACK_MISMATCH address=0x%llx size=0x%llx bytes=%llu tick=%llu\n",
			            static_cast<unsigned long long>(entry.address), static_cast<unsigned long long>(entry.size),
			            static_cast<unsigned long long>(mismatched), static_cast<unsigned long long>(entry.tick));
	}
	return true;
}

void BufferCache::FlushFeedbackBatch(CommandBuffer& command) {
	if (m_feedback_batch.empty()) return;
	const auto native = command.Handle();
	// As Buffer::CopyFrom's barriers, once for the batch: what wrote the sources (and the host's reads of the slots)
	// before the copies, the copies before what reads the slots after (the host).
	vk::MemoryBarrier before {};
	before.srcAccessMask = vk::AccessFlagBits::eMemoryWrite | vk::AccessFlagBits::eHostRead;
	before.dstAccessMask = vk::AccessFlagBits::eTransferRead | vk::AccessFlagBits::eTransferWrite;
	native.pipelineBarrier(vk::PipelineStageFlagBits::eAllCommands | vk::PipelineStageFlagBits::eHost,
	                       vk::PipelineStageFlagBits::eTransfer, vk::DependencyFlagBits::eByRegion, 1, &before, 0, nullptr,
	                       0, nullptr);
	const vk::Buffer destination = m_copy_feedback->download.Handle();
	for (const auto& copy: m_feedback_batch) {
		const vk::BufferCopy region {copy.source_offset, copy.destination_offset, copy.size};
		native.copyBuffer(copy.source, destination, 1, &region);
	}
	vk::MemoryBarrier after {};
	after.srcAccessMask = vk::AccessFlagBits::eTransferRead | vk::AccessFlagBits::eTransferWrite;
	after.dstAccessMask =
	    vk::AccessFlagBits::eMemoryRead | vk::AccessFlagBits::eMemoryWrite | vk::AccessFlagBits::eHostRead;
	native.pipelineBarrier(vk::PipelineStageFlagBits::eTransfer,
	                       vk::PipelineStageFlagBits::eAllCommands | vk::PipelineStageFlagBits::eHost,
	                       vk::DependencyFlagBits::eByRegion, 1, &after, 0, nullptr, 0, nullptr);
	LiveCounters::Add(LiveCounters::FeedbackBatches);
	m_feedback_batch.clear();
}

bool BufferCache::TryReadCopyFeedback(Buffer& buffer, uint64_t vaddr, uint64_t size) {
	if (kyty_local_copy_feedback_mode.load(std::memory_order_relaxed) == 0 || !m_copy_feedback || !m_resources)
		return false;
	const auto begin = vaddr & ~(TRACKER_PAGE_SIZE - 1);
	const auto end = (vaddr + size + TRACKER_PAGE_SIZE - 1) & ~(TRACKER_PAGE_SIZE - 1);
	if (!buffer.IsInBounds(begin, end - begin) || end - begin > CopyFeedback::SlotSize ||
	    m_texture_cache.HasTrackedDataOverlap(begin, end - begin)) {
		return false;
	}
	std::vector<DownloadCopy> copies;
	m_memory_tracker.ForEachDownloadRange<false>(begin, end - begin,
	    [&](uint64_t address, uint64_t bytes) noexcept {
		    m_memory_tracker.ValidateGpuDirtyPages(m_gpu_modified_ranges, address, bytes,
		                                           "copy feedback");
	    },
	    [&](uint64_t address, uint64_t bytes) noexcept {
		    m_gpu_modified_ranges.ForEachIntersection(address, bytes, [&](RangeSet::Range range) {
			    copies.push_back({&buffer, buffer.Offset(range.address), range.address, range.size});
		    });
	    });
	if (copies.empty()) return false;
	struct Part { uint64_t address, size, offset; };
	std::vector<Part> parts;
	auto& feedback = *m_copy_feedback;
	const auto mapping_epoch = m_resources->MappingEpoch();
	uint64_t latest_tick = 0;
	for (const auto& copy: copies) {
		auto cursor = copy.address;
		while (cursor < copy.address + copy.size) {
			auto it = feedback.UpperBound(cursor);
			if (it == feedback.index.begin()) return false;
			--it;
			const auto& slot = feedback.slots[it->second];
			if (cursor >= slot.address + slot.size) return false;
			// A snapshot of memory unmapped since (every remap unmaps first) is another mapping's. Mappings elsewhere
			// change nothing in it: the global mapping epoch, which the game's streaming moves every frame or two,
			// dropped every snapshot then (half of the 1-1 walk's frames read their ~60 snapshotted result pages back
			// on the copy engine, ~80 us each, on the thread that submits the main batch).
			if (slot.owner != buffer.Handle() || m_resources->UnmappedSince(slot.mapping_epoch, slot.address, slot.size) ||
			    !m_resources->IsMapped(slot.address, slot.size) ||
			    !LibKernel::Memory::IsUniqueGuestBackingRange(slot.address, slot.size)) {
				return false;
			}
			const auto bytes = std::min(copy.address + copy.size, slot.address + slot.size) - cursor;
			parts.push_back({cursor, bytes, it->second * CopyFeedback::SlotSize + cursor - slot.address});
			latest_tick = std::max(latest_tick, slot.tick);
			cursor += bytes;
		}
	}
	if (!m_scheduler.IsFree(latest_tick)) return false;
	m_scheduler.WaitPriorityOperations(latest_tick);
	if (m_resources->MappingEpoch() != mapping_epoch) return false;
	for (const auto& part: parts) feedback.download.Invalidate(part.offset, part.size);
	for (const auto& part: parts) {
		WriteBackGpuOwned(part.address, feedback.download.Mapped().data() + part.offset, part.size, "feedback");
	}
	{
		const std::unique_lock lock(m_gpu_modified_mutex);
		m_gpu_modified_ranges.SubtractSorted(copies);
		++m_gpu_coverage_epoch;
	}
	// Only complete dirty-page coverage allows dropping protection. CPU-clean bytes
	// are never published from the snapshot. Any later upload/GPU write invalidates it.
	m_memory_tracker.UnmarkRegionAsGpuModified(begin, end - begin);
	return true;
}

// GPU thread: a guest access to bytes a copy-feedback snapshot holds (copied after their last GPU
// write, the copy complete) is served from it at once, instead of a transfer and a second command
// for the reader; the whole snapshot then, whose other pages would fault one by one. Not while a
// pending readback covers the pages: its copy would land later.
bool BufferCache::TryGuestReadFromFeedback(uint64_t vaddr, uint64_t size, bool is_write) {
	DrainSelfServed(); // (KYTY_SELF_SERVE: the ranges as the game threads' serves left them)
	if (!m_copy_feedback || m_copy_feedback->index.empty()) return false;
	auto& feedback = *m_copy_feedback;
	if (!feedback.MayOverlap(vaddr, size) || !IsRegionRegistered(vaddr, size)) return false;
	auto first = vaddr, last = vaddr + size;
	if (auto it = feedback.UpperBound(vaddr); it != feedback.index.begin()) {
		const auto& slot = feedback.slots[std::prev(it)->second];
		if (slot.address <= vaddr && vaddr < slot.address + slot.size) {
			first = std::min(first, slot.address);
			last  = std::max(last, slot.address + slot.size);
		}
	}
	const auto begin = first & ~(TRACKER_PAGE_SIZE - 1);
	const auto end   = (last + TRACKER_PAGE_SIZE - 1) & ~(TRACKER_PAGE_SIZE - 1);
	for (const auto& pending: m_guest_readbacks)
		if (pending && pending->begin < end && begin < pending->begin + pending->size) return false;
	auto& buffer = m_slot_buffers[FindBuffer(vaddr, size)];
	if (last - first == size || !buffer.IsInBounds(first, last - first) || !TryReadCopyFeedback(buffer, first, last - first)) {
		if (!TryReadCopyFeedback(buffer, vaddr, size)) return false;
	}
	if (is_write) m_memory_tracker.MarkRegionAsCpuModified(vaddr, size);
	return true;
}

// KYTY_SNAP_ENVIO (local/lecturas-gpu.h: log 20261220-224253-683, puente del dragon: "instantanea-espera" 6,5 lecturas por
// fotograma a ~6 ms cada una, 38-43 ms/fot de los hilos del juego en MasterSemaphore::Wait). La copia de la instantanea se
// graba tras la barrera global del juego, pero el buffer sigue abierto (CompleteDraws/CompleteDispatch lo alargan hasta 8
// lotes mientras la GPU esta ocupada, KYTY_FLUSH_DEFER difiere las etiquetas): su tick es el del buffer entero, con todos
// los draws grabados despues. Enviado justo tras la copia, el tick es el de la copia. Mismos comandos, mismo orden, mismos
// datos: solo un envio mas (en una barrera global, donde la GPU ya se vacia). 0: como antes.
bool BufferCache::SnapSubmitWanted() {
	static const uint32_t limite = [] {
		const char* v   = std::getenv("KYTY_SNAP_ENVIO");
		const char* max = std::getenv("KYTY_SNAP_ENVIO_MAX");
		const bool  on  = v == nullptr || v[0] == '\0' || v[0] != '0';
		uint32_t    n   = max != nullptr && max[0] != '\0' ? static_cast<uint32_t>(std::strtoul(max, nullptr, 10)) : 32u;
		if (!on) n = 0;
		std::printf("[snap-envio] KYTY_SNAP_ENVIO=%s: %s (hasta %u envios por fotograma)\n", v != nullptr ? v : "(sin poner, 1)",
		            n != 0 ? "el buffer con copias de resultados que el juego lee se envia en cuanto se graban" : "apagado (como antes)",
		            n);
		std::fflush(stdout);
		return n;
	}();
	if (limite == 0 || !GuestGpu::IsGpuThread() || m_snap_submits >= limite) return false;
	++m_snap_submits;
	LecturasGpu::EnvioAdelantado();
	return true;
}

// KYTY_RESULT_SNAPSHOTS (src/local/result-snapshots.h): the GPU thread's, as copy feedback's. At each flip: the value for
// the next frame. Back to 0, nothing stays indexed, pending or marked, and no hook runs; the ring and its pins stay.
void BufferCache::SnapshotFrameSlow() {
	if (!GuestGpu::IsGpuThread()) return; // (a pass on another thread: not the GPU thread's frame)
	m_snap_submits = 0; // (KYTY_SNAP_ENVIO: the count is a frame's)
	auto mode = m_snap_switch->load(std::memory_order_relaxed);
	if (mode < 0 || mode > 2 || ::kyty_local_speculate_mode.load(std::memory_order_relaxed) == 4) mode = 0;
	if (mode == 0) {
		if (m_snap_on) {
			m_result_snapshots->Reset();
			m_snap_on   = m_snap_pending = false;
			m_snap_mode = 0;
		}
		return;
	}
	if (!m_result_snapshots) {
		// Each slot a non-coherent atom of its own, as copy feedback's.
		const auto atom = m_graphics.physical_device_properties.limits.nonCoherentAtomSize;
		EXIT_IF(atom == 0 || ResultSnapshots::PageSize % atom != 0);
		m_result_snapshots = std::make_unique<ResultSnapshots>();
		// KYTY_SNAP_GRANDES (1 por defecto; 0 como antes): las escrituras de la GPU de mas de 64 KiB apuntan sus paginas que
		// el juego leyo hace poco (NoteResultWrite), con un anillo del doble (16 MiB de memoria de descarga).
		{
			const char* v                   = std::getenv("KYTY_SNAP_GRANDES");
			m_result_snapshots->grandes     = v == nullptr || v[0] == '\0' || v[0] != '0';
			m_result_snapshots->slot_count  = m_result_snapshots->grandes ? ResultSnapshots::SlotMax : ResultSnapshots::SlotCount;
			std::printf("[snap-grandes] KYTY_SNAP_GRANDES=%s: %s\n", v != nullptr ? v : "(sin poner, 1)",
			            m_result_snapshots->grandes
			                ? "las escrituras de la GPU de mas de 64 KiB apuntan las paginas que el juego lee (instantanea en vez de "
			                  "lectura asincrona)"
			                : "apagado (como antes)");
		}
		m_snap_ring = std::make_unique<Buffer>(m_graphics, m_scheduler, MemoryUsage::Download, 0,
		                                       vk::BufferUsageFlagBits::eTransferDst,
		                                       uint64_t {m_result_snapshots->slot_count} * ResultSnapshots::PageSize);
		SetVulkanObjectNameF(m_graphics.device, m_snap_ring->Handle(), "Kyty.ResultSnapshots");
		std::printf("Result snapshots: %u page slots of %llu KiB made (result_snapshots=%lld)\n", m_result_snapshots->slot_count,
		            static_cast<unsigned long long>(ResultSnapshots::PageSize >> 10u), static_cast<long long>(mode));
		std::fflush(stdout);
	}
	m_snap_mode  = mode;
	m_snap_on    = true;
	m_result_snapshots->NewFrame();
}

// A guest read fault (ReadMemory, on the GPU thread): its 64 KiB blocks marked with the frame.
void BufferCache::MarkResultRead(uint64_t vaddr, uint64_t size) {
	auto& snaps = *m_result_snapshots;
	snaps.MarkRead(vaddr);
	if (size > 1 && ((vaddr + size - 1) >> ResultSnapshots::BlockBits) != (vaddr >> ResultSnapshots::BlockBits))
		snaps.MarkRead(vaddr + size - 1);
	if (snaps.grandes) { // (KYTY_SNAP_GRANDES: the pages too)
		snaps.MarkReadPage(vaddr);
		if (size > 1 && ((vaddr + size - 1) >> ResultSnapshots::PageBits) != (vaddr >> ResultSnapshots::PageBits))
			snaps.MarkReadPage(vaddr + size - 1);
	}
	ResultSnapshots::Count(ResultSnapshots::Marks);
}

// A GPU write bound for the open buffer (ObtainBuffer's written paths, after InvalidateCopyFeedback): 64 KiB or less into a
// block marked lately, its whole pages in `buffer` noted (a page the buffer shares with another isn't: one snapshot is
// one buffer's page).
void BufferCache::NoteResultWrite(uint64_t vaddr, uint64_t size, const Buffer& buffer) {
	using RS    = ResultSnapshots;
	auto& snaps = *m_result_snapshots;
	// (KYTY_LECTURAS_GPU: una escritura grande en un bloque que el juego lee no se apunta; se cuenta.)
	if (size > RS::MaxWrite && LecturasGpu::On() && Spec::Current() == nullptr && (snaps.Marked(vaddr) || snaps.Marked(vaddr + size - 1)))
		LecturasGpu::EscrituraGrande(size);
	// KYTY_SNAP_GRANDES (log 20261221-004450-059, puente del dragon: 'asincrona' ~8,7 lecturas/fot a ~4 ms, 31,6 ms/fot de los
	// hilos del juego, eboot+0xad8c20; 50-60 escrituras/fot de la GPU de hasta 1,8 MiB sobre los bloques que lee, que no se
	// apuntaban): de una escritura grande se apuntan solo sus paginas que el juego leyo en los ultimos 8 fotogramas (marca
	// por pagina), recorriendo solo sus bloques de 64 KiB marcados; como mucho 256 paginas por escritura. Sin datos viejos:
	// la escritura ya quito (InvalidateCopyFeedback, antes de esto) toda instantanea de su rango; lo apuntado se copia tras
	// la siguiente barrera y una pagina sin copia no se sirve (TryServeResultSnapshot), va por la lectura de siempre.
	if (size > RS::MaxWrite && snaps.grandes && size != 0 && Spec::Current() == nullptr) {
		const uint64_t lo = std::max(vaddr & ~RS::PageMask, (buffer.CpuAddress() + RS::PageMask) & ~RS::PageMask);
		const uint64_t hi = std::min((vaddr + size + RS::PageMask) & ~RS::PageMask,
		                             (buffer.CpuAddress() + buffer.Size()) & ~RS::PageMask);
		// KYTY_NOTAS_SUPER (1 por defecto): los tramos de 4 MiB sin ninguna lectura del juego en los ultimos 8 fotogramas se
		// pasan de una vez; las paginas apuntadas son las mismas. 0: bloque a bloque, como antes. 2: las dos maneras y
		// comparar (una diferencia se dice en el log y vale la de antes).
		static const uint32_t por_super = [] {
			const char*    v = std::getenv("KYTY_NOTAS_SUPER");
			const uint32_t m = v == nullptr || v[0] == '\0' ? 1u : v[0] == '2' ? 2u : v[0] == '1' ? 1u : 0u;
			std::printf("[notas-super] KYTY_NOTAS_SUPER=%s: %s\n", v != nullptr ? v : "(sin poner, 1)",
			            m == 0   ? "apagado (bloque a bloque, como antes)"
			            : m == 2 ? "comprobando: las dos maneras y comparar"
			                     : "encendido: tramos de 4 MiB sin lecturas pasados de una vez");
			return m;
		}();
		if (por_super == 2) [[unlikely]] {
			thread_local std::vector<uint64_t> antes, ahora;
			antes.clear(), ahora.clear();
			snaps.EachMarkedPage(lo, hi, 256, false, [&](uint64_t page) { antes.push_back(page); });
			snaps.EachMarkedPage(lo, hi, 256, true, [&](uint64_t page) { ahora.push_back(page); });
			static uint64_t comparadas = 0, distintas = 0;
			if (antes != ahora && ++distintas <= 16)
				std::printf("[notas-super] DISTINTO: escritura 0x%llx+0x%llx: %zu paginas antes, %zu ahora\n",
				            static_cast<unsigned long long>(vaddr), static_cast<unsigned long long>(size), antes.size(), ahora.size());
			if ((++comparadas & 0xfffffu) == 0)
				std::printf("[notas-super] %llu escrituras comparadas, %llu distintas (deben ser 0)\n",
				            static_cast<unsigned long long>(comparadas), static_cast<unsigned long long>(distintas));
		}
		uint64_t noted = 0;
		snaps.EachMarkedPage(lo, hi, 256, por_super == 1,
		                     [&](uint64_t page) { noted += snaps.Note(page, buffer.Handle(), buffer.Offset(page)) ? 1u : 0u; });
		if (noted != 0) {
			m_snap_pending = true;
			RS::Count(RS::Notes, noted);
			LecturasGpu::GrandeApuntada(noted);
		}
		return;
	}
	if (size == 0 || size > RS::MaxWrite || Spec::Current() != nullptr) return;
	if (!snaps.Marked(vaddr) && !snaps.Marked(vaddr + size - 1)) return;
	const uint64_t lo    = std::max(vaddr & ~RS::PageMask, (buffer.CpuAddress() + RS::PageMask) & ~RS::PageMask);
	const uint64_t hi    = std::min((vaddr + size + RS::PageMask) & ~RS::PageMask,
	                                (buffer.CpuAddress() + buffer.Size()) & ~RS::PageMask);
	uint64_t       noted = 0;
	for (uint64_t page = lo; page < hi; page += RS::PageSize)
		noted += snaps.Note(page, buffer.Handle(), buffer.Offset(page)) ? 1u : 0u;
	if (noted != 0) {
		m_snap_pending = true;
		RS::Count(RS::Notes, noted);
	}
}

void BufferCache::InvalidateResultSnapshots(uint64_t vaddr, uint64_t size) {
	m_result_snapshots->Invalidate(vaddr, size);
}

// The pending pages copied into the ring now: after a global barrier (everything recorded before it complete and visible
// to the copies), or at a buffer's close behind a drain (value 2). Runs whose slots are still in flight or pinned are
// dropped, never waited for. The pages copied.
uint64_t BufferCache::FlushResultSnapshotsNow(CommandBuffer& command) {
	using RS = ResultSnapshots;
	// (A speculation's recorder or another thread: not the GPU thread's stream; the notes wait for its next barrier.)
	if (CommandScheduler::ThreadRecorder() != nullptr || !GuestGpu::IsGpuThread()) return 0;
	auto& snaps    = *m_result_snapshots;
	m_snap_pending = false;
	thread_local std::vector<RS::Run> runs;
	snaps.TakeRuns(runs);
	if (runs.empty()) return 0;
	auto&          master        = m_scheduler.GetMasterSemaphore();
	uint64_t       completed     = master.KnownGpuTick();
	bool           refreshed     = false;
	const uint64_t tick          = m_scheduler.CurrentTick();
	const uint64_t mapping_epoch = m_resources ? m_resources->MappingEpoch() : 0;
	thread_local std::vector<vk::BufferCopy>                regions;
	thread_local std::vector<std::pair<vk::Buffer, size_t>> groups; // (each owner's regions, in order)
	regions.clear();
	groups.clear();
	uint64_t placed = 0, dropped = 0;
	for (size_t i = 0; i < runs.size(); ++i) {
		const auto& run = runs[i];
		auto        at  = snaps.Reserve(run.pages, completed);
		if (at == RS::None && !refreshed) {
			master.Refresh();
			completed = master.KnownGpuTick();
			refreshed = true;
			at        = snaps.Reserve(run.pages, completed);
		}
		if (at == RS::None) {
			for (size_t j = i; j < runs.size(); ++j) dropped += runs[j].pages;
			break;
		}
		snaps.Place(at, run, tick, mapping_epoch);
		if (groups.empty() || groups.back().first != run.owner) groups.emplace_back(run.owner, 0);
		regions.push_back({run.offset, uint64_t {at} * RS::PageSize, uint64_t {run.pages} * RS::PageSize});
		++groups.back().second;
		placed += run.pages;
	}
	if (dropped != 0) RS::Count(RS::NoSlot, dropped);
	if (regions.empty()) return 0;
	const auto       native = command.Handle();
	const vk::Buffer ring   = m_snap_ring->Handle();
	size_t           first  = 0;
	for (const auto& [owner, n]: groups) {
		native.copyBuffer(owner, ring, static_cast<uint32_t>(n), regions.data() + first);
		first += n;
	}
	m_snap_copied = true;
	RS::Count(RS::Copies, regions.size());
	RS::Count(RS::Pages, placed);
	RS::Count(RS::Flushes);
	return placed;
}

// The scheduler's epilogue (the open buffer closing for submission, outside a render pass): pages still pending copied
// behind a drain (value 2) or dropped; then, if the buffer holds copies, one barrier making them visible to the host
// (CommandBuffer::FlushRunTail's form).
void BufferCache::CloseResultSnapshots(CommandBuffer& command) {
	using RS = ResultSnapshots;
	if (m_snap_pending) {
		if (m_snap_mode == 2 && m_result_snapshots->pending_live == 0) {
			// (Every note dropped since: nothing to copy, and no drain. The dropped entries go, as TakeRuns empties them, or
			// the next notes would find the pending list full.)
			(void)m_result_snapshots->DropPending();
			m_snap_pending = false;
		} else if (m_snap_mode == 2) {
			vk::MemoryBarrier drain {};
			drain.srcAccessMask = vk::AccessFlagBits::eMemoryWrite;
			drain.dstAccessMask = vk::AccessFlagBits::eTransferRead;
			command.Handle().pipelineBarrier(vk::PipelineStageFlagBits::eAllCommands, vk::PipelineStageFlagBits::eTransfer,
			                                 {}, 1, &drain, 0, nullptr, 0, nullptr);
			RS::Count(RS::CloseCopied, FlushResultSnapshotsNow(command));
		} else {
			RS::Count(RS::CloseDropped, m_result_snapshots->DropPending());
			m_snap_pending = false;
		}
	}
	if (m_snap_copied) {
		vk::MemoryBarrier host {};
		host.srcAccessMask = vk::AccessFlagBits::eTransferWrite;
		host.dstAccessMask = vk::AccessFlagBits::eHostRead;
		command.Handle().pipelineBarrier(vk::PipelineStageFlagBits::eTransfer, vk::PipelineStageFlagBits::eHost, {}, 1,
		                                 &host, 0, nullptr, 0, nullptr);
		m_snap_copied = false;
	}
}

// A guest fault (ReadMemory's first command, after copy feedback declined), values 1 and 2: served from the ring when
// every GPU-written byte of its pages is held by a snapshot (copied after its last GPU write, still indexed, the same
// buffer, not unmapped since), with the window's other pages so held: the 512 KiB window today's readback of the fault
// would take (BeginGuestReadback), so a serve publishes a subset of what that readback would. The copies' tick done: the
// bytes written back now, as TryReadCopyFeedback does. Else a readback request whose copy is the snapshot's (`request`):
// the caller's thread waits for that tick and copies, and the request's second command finishes it, as today's.
// False: declined (today's path runs).
bool BufferCache::TryServeResultSnapshot(uint64_t vaddr, uint64_t size, bool is_write,
                                         std::shared_ptr<GuestReadback>& request) {
	using RS             = ResultSnapshots;
	auto&          snaps = *m_result_snapshots;
	const uint64_t first = vaddr & ~RS::PageMask;
	const uint64_t last  = (vaddr + size + RS::PageMask) & ~RS::PageMask;
	{
		bool any = false;
		for (uint64_t page = first; page < last && !any; page += RS::PageSize) any = snaps.index.Find(page) != RS::None;
		if (!any) return false; // (no snapshot of its pages: not counted as declined)
	}
	const auto decline = [] {
		RS::Count(RS::Declined);
		return false;
	};
	if (size == 0 || !m_resources || !IsRegionRegistered(vaddr, size)) return decline();
	auto& buffer = m_slot_buffers[FindBuffer(vaddr, size)];
	if (!buffer.IsInBounds(first, last - first) || !m_resources->IsMapped(first, last - first) ||
	    !LibKernel::Memory::IsUniqueGuestBackingRange(first, last - first) ||
	    m_texture_cache.HasTrackedDataOverlap(first, last - first)) {
		return decline();
	}
	constexpr uint64_t Window       = 512 * 1024;
	const uint64_t     buffer_first = (buffer.CpuAddress() + RS::PageMask) & ~RS::PageMask;
	const uint64_t     buffer_last  = (buffer.CpuAddress() + buffer.Size()) & ~RS::PageMask;
	const uint64_t     window_begin = std::max(vaddr & ~(Window - 1), buffer_first);
	const uint64_t     window_end   = std::min(std::max(window_begin + Window, last), buffer_last);
	// The window's GPU-written pages (the tracker's), then each one's snapshot.
	Prestamo::Vector<std::pair<uint64_t, uint64_t>> dirty_loan;
	auto&                                           dirty = dirty_loan.v;
	m_memory_tracker.ForEachDownloadRange<false>(window_begin, window_end - window_begin,
	    [&](uint64_t a, uint64_t bytes) noexcept {
		    m_memory_tracker.ValidateGpuDirtyPages(m_gpu_modified_ranges, a, bytes, "result snapshot");
	    },
	    [&](uint64_t a, uint64_t bytes) noexcept { dirty.emplace_back(a, a + bytes); });
	const auto readback_over = [&](uint64_t page) {
		for (auto active = m_active_guest_readbacks; active != 0; active &= active - 1) {
			const auto& pending = m_guest_readbacks[std::countr_zero(active)];
			if (pending && pending->begin < page + RS::PageSize && page < pending->begin + pending->size) return true;
		}
		return false;
	};
	struct Served {
		uint64_t page;
		uint32_t slot;
	};
	Prestamo::Vector<Served> served_loan;
	auto&                    served = served_loan.v;
	uint64_t                 own    = 0;
	for (const auto& [from, to]: dirty) {
		for (uint64_t page = from & ~RS::PageMask; page < to; page += RS::PageSize) {
			const bool mine = page >= first && page < last;
			const auto s    = snaps.index.Find(page);
			bool       held = s != RS::None;
			if (held) {
				const auto& slot = snaps.slots[s];
				held = slot.owner == buffer.Handle() && snaps.pending_index.Find(page) == RS::None &&
				       !m_resources->UnmappedSince(slot.mapping_epoch, page, RS::PageSize) && !readback_over(page);
			}
			if (!held) {
				if (mine) return decline();
				continue;
			}
			served.push_back({page, s});
			own += mine ? 1u : 0u;
		}
	}
	if (own == 0) return decline(); // (no GPU-written page of its own left)
	// The window's other pages by runs: mapped as one backing, no tracked image data over them, else left out.
	{
		size_t out = 0;
		for (size_t i = 0; i < served.size();) {
			size_t j = i + 1;
			while (j < served.size() && served[j].page == served[j - 1].page + RS::PageSize) ++j;
			const uint64_t run_begin = served[i].page, run_bytes = served[j - 1].page + RS::PageSize - run_begin;
			const bool     whole = run_begin >= first && run_begin + run_bytes <= last;
			const bool     ok    = whole || (m_resources->IsMapped(run_begin, run_bytes) &&
			                          LibKernel::Memory::IsUniqueGuestBackingRange(run_begin, run_bytes) &&
			                          !m_texture_cache.HasTrackedDataOverlap(run_begin, run_bytes));
			for (size_t k = i; k < j; ++k)
				if (ok || (served[k].page >= first && served[k].page < last)) served[out++] = served[k];
			i = j;
		}
		served.resize(out);
	}
	// The parts: each page's GPU-written bytes, at its slot.
	Prestamo::Vector<GuestReadback::Part> parts_loan; // (si la peticion se las lleva, no vuelven)
	auto&                                 parts = parts_loan.v;
	parts.reserve(served.size());
	uint64_t latest = 0, beside = 0;
	for (const auto& [page, s]: served) {
		m_gpu_modified_ranges.ForEachIntersection(page, RS::PageSize, [&](RangeSet::Range range) {
			parts.push_back({range.address, range.size, uint64_t {s} * RS::PageSize + (range.address - page)});
		});
		latest = std::max(latest, snaps.slots[s].tick);
		beside += page < first || page >= last ? 1u : 0u;
	}
	if (parts.empty()) return decline();
	const auto every  = m_snap_verify->load(std::memory_order_relaxed);
	const bool verify = every > 0 && ++m_snap_verify_count % static_cast<uint64_t>(every) == 0;
	auto&      ring   = *m_snap_ring;
	if (m_scheduler.IsFree(latest)) {
		const auto mapping_epoch = m_resources->MappingEpoch();
		m_scheduler.WaitPriorityOperations(latest);
		if (m_resources->MappingEpoch() != mapping_epoch) return decline();
		for (const auto& part: parts) ring.Invalidate(part.offset, part.size);
		if (verify) {
			// (The guest gets the synchronous readback's bytes; the snapshot's are compared with them.)
			std::vector<DownloadCopy> copies;
			std::vector<uint8_t>      expected;
			for (const auto& part: parts) {
				copies.push_back({&buffer, buffer.Offset(part.address), part.address, part.size});
				const auto* from = ring.Mapped().data() + part.offset;
				expected.insert(expected.end(), from, from + part.size);
			}
			VerifyResultSnapshot(copies, expected, latest);
		} else {
			for (const auto& part: parts)
				WriteBackGpuOwned(part.address, ring.Mapped().data() + part.offset, part.size, "snapshot");
		}
		{
			const std::unique_lock lock(m_gpu_modified_mutex);
			m_gpu_modified_ranges.SubtractSorted(parts);
			++m_gpu_coverage_epoch;
		}
		for (size_t i = 0; i < served.size();) {
			size_t j = i + 1;
			while (j < served.size() && served[j].page == served[j - 1].page + RS::PageSize) ++j;
			m_memory_tracker.UnmarkRegionAsGpuModified(served[i].page, served[j - 1].page + RS::PageSize - served[i].page);
			i = j;
		}
		if (is_write) m_memory_tracker.MarkRegionAsCpuModified(vaddr, size);
		RS::Count(RS::ServedNow);
		if (beside != 0) RS::Count(RS::WindowPages, beside);
		return true;
	}
	// The copies' tick not done: a readback request with the snapshot as its copy (its slots pinned until it finishes).
	const size_t limit = kyty_local_readback_slots_mode.load(std::memory_order_relaxed) != 0 ? GuestReadbackSlots : 8;
	size_t       slot  = 0;
	while (slot < limit && m_guest_readbacks[slot]) ++slot;
	if (slot == limit) return decline();
	auto made   = std::make_shared<GuestReadback>();
	made->begin = served.front().page;
	made->size  = served.back().page + RS::PageSize - made->begin;
	for (const auto& [page, s]: served) {
		if (!made->pages.empty() && made->pages.back().End() == page)
			made->pages.back().size += RS::PageSize;
		else
			made->pages.push_back({page, RS::PageSize});
		made->snapshot_slots.push_back(s);
		++snaps.slots[s].pins;
	}
	made->parts           = std::move(parts);
	made->slot            = slot;
	made->download        = m_snap_ring.get();
	made->tick            = latest;
	made->producer_tick   = latest;
	made->snapshot        = true;
	made->snapshot_verify = verify;
	// (The copies' buffer still open: submitted now, as today's readback's copy is; its close makes them visible.)
	const bool open = latest >= m_scheduler.CurrentTick();
	if (open) m_scheduler.Flush();
	m_guest_readbacks[slot] = made;
	m_active_guest_readbacks |= 1u << slot;
	if (Weave::Enabled()) PublishGuestReadbacks();
	request = std::move(made);
	RS::Count(RS::ServedWait);
	if (open) RS::Count(RS::ServedFlush);
	if (beside != 0) RS::Count(RS::WindowPages, beside);
	return true;
}

void BufferCache::UnpinResultSnapshot(GuestReadback& request) {
	if (m_result_snapshots)
		for (const auto s: request.snapshot_slots) {
			auto& pins = m_result_snapshots->slots[s].pins;
			if (pins != 0) --pins;
		}
	request.snapshot_slots.clear();
}

// live result_snapshots_verify N: every Nth serve's bytes (`expected`, at `copies` in order) against a synchronous
// readback of the same bytes now (DownloadBufferMemory, which writes them back: the guest gets the readback's). The
// pages are still GPU-owned, and no GPU write was bound over them since the snapshot (it would have unindexed it).
void BufferCache::VerifyResultSnapshot(std::span<const DownloadCopy> copies, std::span<const uint8_t> expected,
                                       uint64_t tick) {
	using RS = ResultSnapshots;
	LiveCounters::Add(LiveCounters::SyncDownloads);
	DownloadBufferMemory(copies);
	uint64_t mismatched = 0, at = 0;
	for (const auto& copy: copies) {
		if (const auto* now = LibKernel::Memory::TryGetBackingPointer(copy.address, copy.size); now != nullptr)
			for (uint64_t i = 0; i < copy.size; ++i) mismatched += now[i] != expected[at + i] ? 1u : 0u;
		at += copy.size;
	}
	RS::Count(RS::Verified);
	if (mismatched != 0) {
		RS::Count(RS::Mismatch);
		static std::atomic<uint32_t> reports {0};
		if (reports.fetch_add(1, std::memory_order_relaxed) < 8) {
			std::printf("RESULT_SNAPSHOT_MISMATCH address=0x%llx end=0x%llx parts=%llu bytes=%llu tick=%llu\n",
			            static_cast<unsigned long long>(copies.front().address),
			            static_cast<unsigned long long>(copies.back().address + copies.back().size),
			            static_cast<unsigned long long>(copies.size()), static_cast<unsigned long long>(mismatched),
			            static_cast<unsigned long long>(tick));
			std::fflush(stdout);
		}
	}
}

void BufferCache::Register(BufferId id) {
	ChangeRegister<true>(id);
	// (Its allocation names it: a defragmentation pass's moves are allocations.)
	if (m_graphics.game_buffer_pool != nullptr && m_slot_buffers[id].Allocation() != nullptr)
		vmaSetAllocationUserData(m_graphics.allocator, m_slot_buffers[id].Allocation(),
		                         reinterpret_cast<void*>((uint64_t {id.index} << 32u) | id.generation));
	// (As before below 12 GiB of budget, where GPU buffers ignore it: one in system memory had no video memory at all;
	// and without the driver's figures, which give no room to move one into.)
	if (!m_graphics.small_video_memory && m_graphics.CanReportMemoryUsage() && m_slot_buffers[id].IsInSystemMemory())
		m_spilled.push_back(id);
}

void BufferCache::Unregister(BufferId id) {
	++m_unregister_epoch;
	ChangeRegister<false>(id);
}

template <bool insert>
void BufferCache::ChangeRegister(BufferId id) {
	DrainGuestReadback(m_slot_buffers[id].CpuAddress(), m_slot_buffers[id].Size());
	m_sync_buffers_valid = false;
	if (!m_sync_changes_lost) {
		if (m_sync_changes.size() < 256)
			m_sync_changes.push_back({id, m_slot_buffers[id].CpuAddress(), m_slot_buffers[id].Size(), insert});
		else
			m_sync_changes_lost = true;
	}
	// The epoch is published after the regions' epochs below (not raised first): a speculative translation's thread
	// reads it beside these stores, and an epoch it read must already cover every region store of that epoch. Raised
	// first, a worker re-proving a held table entry could read a region's old epoch, then this one, and keep it as the
	// entry's proof: the entry then held the device address of a buffer since unregistered until another registration
	// in that region (seconds), and no later commit check stopped it (VK_ERROR_DEVICE_LOST, a device fault on a
	// destroyed buffer). The render thread alone registers, so a plain load and store is the increment.
	// The page table first, one 8-byte store an entry (a speculation's thread reads it concurrently: LoadOwner), then the
	// epochs: a speculation that acquires the new epoch then reads the new entry (an unregister's cleared one); one that
	// read the old entry took the old epoch, which its commit's registration check finds moved.
	PageTable::PageRange pages {};
	EXIT_IF(!PageTable::TryGetPageRange(m_slot_buffers[id].CpuAddress(), m_slot_buffers[id].Size(), pages));
	for (size_t page = pages.first; page < pages.last_exclusive; ++page) {
		const BufferId entry = insert ? id : BufferId {};
		__atomic_store_n(reinterpret_cast<uint64_t*>(&m_page_table[page]), std::bit_cast<uint64_t>(entry), __ATOMIC_RELEASE);
	}
	const auto epoch = m_registration_epoch.load(std::memory_order_relaxed) + 1;
	// spec_exact_reg_stop: the granules' epochs, for RegisteredSinceExact (KYTY_SPECULATE=4 only).
	if (::kyty_local_speculate_mode.load(std::memory_order_relaxed) == 4) {
		constexpr uint64_t leaf_mask = (uint64_t {1} << RegLeafBits) - 1;
		const auto         begin     = m_slot_buffers[id].CpuAddress();
		const auto         bytes     = m_slot_buffers[id].Size();
		if (bytes != 0)
			for (uint64_t g = begin >> RegGranuleBits, last = (begin + bytes - 1) >> RegGranuleBits; g <= last; ++g) {
				auto& leaf = m_reg_granule_epochs[g >> RegLeafBits];
				if (!leaf) leaf = std::make_unique<uint64_t[]>(leaf_mask + 1);
				leaf[g & leaf_mask] = epoch;
			}
	}
	// KYTY_BDA_SPAN_CAP (live bda_span_cap; -1, the default: 4096 under KYTY_SPECULATE=4, else 0; 0: 64 as before; N: N)
	// the spans kept for the BDA preparation; past them it rebuilds its requests over the whole address space.
	static auto& span_cap = LiveSwitch::Find("bda_span_cap", -1);
	const auto   cap      = span_cap.load(std::memory_order_relaxed);
	const size_t keep     = cap > 0 ? static_cast<size_t>(cap) : cap == 0 ? 64u
	                      : kyty_local_speculate_mode.load(std::memory_order_relaxed) == 4 ? 4096u : 64u;
	if (m_registration_spans.size() < keep) {
		m_registration_spans.push_back({m_slot_buffers[id].CpuAddress(), m_slot_buffers[id].Size()});
	} else {
		m_registration_spans_lost = true;
	}
	// Region requests prove their state against the registration epoch of their own region: only the
	// requests of these regions need to be synchronized again.
	// (The upload lanes split protections by this region: its region managers' and the page manager's locks.)
	static_assert(AsyncUpload::Worker::LaneRegion == TRACKER_REGION_SIZE);
	for (auto region = m_slot_buffers[id].CpuAddress() / TRACKER_REGION_SIZE,
	          last   = (m_slot_buffers[id].CpuAddress() + m_slot_buffers[id].Size() - 1) / TRACKER_REGION_SIZE;
	     region <= last && region < TRACKER_ADDRESS_SIZE / TRACKER_REGION_SIZE; ++region) {
		m_region_registrations[region].store(epoch, std::memory_order_release);
		BdaDirtyRegions::Mark(region);
	}
	// While the weave is enabled, the change's span by its epoch (RegisteredOverSince), before the epoch is published.
	if (Weave::Enabled())
		g_registration_log[epoch % RegistrationLog] = {epoch, m_slot_buffers[id].CpuAddress(),
		                                               m_slot_buffers[id].Size()};
	m_registration_epoch.store(epoch, std::memory_order_release);
	LiveCounters::Add(LiveCounters::BufferRegistrations);
	auto& buffer = m_slot_buffers[id];
	// The batch's hoist check: a registration over a hoisted range of a KernelBatchMap2 call in progress marks it touched.
	if constexpr (insert) (void)HoistWatch::NoteRegistration(buffer.CpuAddress(), buffer.Size());
	if (static const bool log_registrations = std::getenv("KYTY_BUFREG_LOG") != nullptr; log_registrations)
		std::printf("[tsc %llu] BUFREG %c addr=0x%llx size=0x%llx\n", static_cast<unsigned long long>(__rdtsc()),
		            insert ? '+' : '-', static_cast<unsigned long long>(buffer.CpuAddress()),
		            static_cast<unsigned long long>(buffer.Size()));
	if constexpr (!insert) InvalidateCopyFeedback(buffer.CpuAddress(), buffer.Size());
	const auto size_pages = pages.last_exclusive - pages.first;
	if constexpr (insert) {
		const auto [it, inserted] = m_buffers.emplace(buffer.CpuAddress(), id);
		(void)it;
		EXIT_IF(!inserted);
		m_total_used_memory += buffer.Size();
		buffer.lru_id = m_lru_cache.Insert(id, m_gc_tick);
		std::vector<vk::DeviceAddress> addresses;
		addresses.reserve(size_pages);
		for (uint64_t i = 0; i < size_pages; ++i) {
			addresses.push_back(buffer.BufferDeviceAddress() + (i << CACHING_PAGEBITS));
		}
		if (pages.last_exclusive * sizeof(vk::DeviceAddress) > GetBdaPageTableBuffer()->Size()) {
			GrowBdaTable(pages.last_exclusive);
		}
		WriteBdaEntries(pages.first, size_pages, addresses.data());
	} else {
		const auto found = m_buffers.find(buffer.CpuAddress());
		EXIT_IF(found == m_buffers.end() || found->second != id);
		m_buffers.erase(found);
		EXIT_IF(buffer.Size() > m_total_used_memory);
		m_total_used_memory -= buffer.Size();
		m_lru_cache.Free(buffer.lru_id);
		WriteBdaEntries(pages.first, size_pages, nullptr);
		buffer.is_deleted = true;
	}
}

bool BufferCache::IsGpuMapped(uint64_t vaddr, uint64_t size) const noexcept {
	return m_resources == nullptr || m_resources->IsMapped(vaddr, size);
}

void BufferCache::TouchBuffer(const Buffer& buffer) {
	if (!buffer.is_deleted) {
		m_lru_cache.Touch(buffer.lru_id, m_gc_tick);
		buffer.used_tick = m_gc_tick;
	}
}

void BufferCache::DeleteBuffer(BufferId id) {
	auto* buffer = m_slot_buffers.try_get(id);
	if (buffer == nullptr || buffer->is_deleted) {
		return;
	}
	std::erase(m_spilled, id);
	Unregister(id);
	// KYTY_READBACK_QUEUE: a copy on the transfer queue may still read it after the graphics timeline
	// passes (it waits on that timeline only for the bytes' last writer). Freed then, its memory was
	// in use again on GPUs short of VRAM (frequent GC): VK_ERROR_DEVICE_LOST.
	const uint64_t readback = m_readback_queue ? m_readback_queue->Submitted() : 0;
	// (A speculation's packet may still read it: Spec::PacketNow.)
	const auto     packet   = Spec::PacketNow();
	const auto     erase    = [this, id, readback, packet] {
		if (readback != 0 && m_readback_queue) m_readback_queue->Wait(readback);
		m_retired.emplace_back(id, packet);
		EraseRetired();
	};
	if (m_scheduler.Active()) {
		m_scheduler.DeferOperation(erase);
	} else {
		erase();
	}
}

std::pair<uint64_t, uint64_t> BufferCache::DownloadEnvelope(const DownloadCopy& copy) {
	if (copy.buffer == nullptr || copy.size == 0 || copy.source_offset > copy.buffer->Size() ||
	    copy.size > copy.buffer->Size() - copy.source_offset) {
		EXIT("BufferCache: invalid download copy\n");
	}
	const auto begin = copy.source_offset & ~uint64_t {3};
	if (copy.source_offset > UINT64_MAX - copy.size ||
	    copy.source_offset + copy.size > UINT64_MAX - 3) {
		EXIT("BufferCache: download copy alignment overflow\n");
	}
	const auto end = (copy.source_offset + copy.size + 3) & ~uint64_t {3};
	if (end > copy.buffer->Size()) {
		EXIT("BufferCache: aligned download copy exceeds its owner\n");
	}
	return {begin, end - begin};
}

// GPU data into guest memory, only on pages the GPU still owns. Every write-back path gives pages back to
// the CPU only after writing them, so a CPU-owned page here holds what the CPU wrote since the copy was
// taken (or nothing the GPU ever wrote): the stale GPU bytes would overwrite newer game data, which shows
// up much later as a broken game structure (a null pointer in a job worker while streaming). Logged.
// S299 (KYTY_SELF_SERVE) guard 1: a write-back counted in flight over its range's regions for this scope, from before its
// ownership check to after its write, the raise sequentially consistent and fenced. A game thread's serve, under the
// region's lock, fences and reads the count: either it sees this one and declines, or this check comes after its
// give-back and finds the pages CPU-owned (one of the two must see the other).
struct BufferCache::WriteBackInFlight {
	std::array<std::atomic<uint32_t>, SelfServeRegions>& counts;
	uint64_t                                             first = 0, n = 0;
	WriteBackInFlight(std::array<std::atomic<uint32_t>, SelfServeRegions>& c, uint64_t address, uint64_t size): counts(c) {
		if (size == 0) return;
		first = address / TRACKER_REGION_SIZE;
		n     = std::min<uint64_t>((address + size - 1) / TRACKER_REGION_SIZE - first + 1, SelfServeRegions);
		for (uint64_t k = 0; k < n; ++k) counts[(first + k) % SelfServeRegions].fetch_add(1, std::memory_order_seq_cst);
		std::atomic_thread_fence(std::memory_order_seq_cst);
	}
	~WriteBackInFlight() {
		for (uint64_t k = 0; k < n; ++k) counts[(first + k) % SelfServeRegions].fetch_sub(1, std::memory_order_release);
	}
	KYTY_CLASS_NO_COPY(WriteBackInFlight);
};

void BufferCache::WriteBackGpuOwned(uint64_t address, const uint8_t* data, uint64_t size, const char* source) {
	const WriteBackInFlight in_flight(m_write_backs_in_flight, address, size); // (S299 guard 1)
	if (m_memory_tracker.IsRegionFullyGpuModified(address, size)) {
		LibKernel::Memory::WriteBacking(address, data, size, source);
		if (Scout::Running()) Scout::NoteHostWrite(address, size, true);
		return;
	}
	uint64_t skipped = 0;
	for (uint64_t at = address, end = address + size; at < end;) {
		const auto next = std::min((at & ~(TRACKER_PAGE_SIZE - 1)) + TRACKER_PAGE_SIZE, end);
		if (m_memory_tracker.IsRegionFullyGpuModified(at, next - at)) {
			LibKernel::Memory::WriteBacking(at, data + (at - address), next - at, source);
		} else {
			skipped += next - at;
		}
		at = next;
	}
	if (Scout::Running()) Scout::NoteHostWrite(address, size, true);
	LiveCounters::Add(LiveCounters::WriteBackSkips, skipped);
	static std::atomic<uint32_t> logged {0};
	if (logged.fetch_add(1, std::memory_order_relaxed) < 64) {
		std::printf("BufferCache: %s write-back skipped 0x%" PRIx64 " of 0x%" PRIx64 " bytes at 0x%016" PRIx64
		            ": CPU-owned pages\n",
		            source, skipped, size, address);
		std::fflush(stdout);
	}
}

void BufferCache::DownloadBufferMemory(std::span<const DownloadCopy> copies) {
	NativeBufferDownloadScope native_download_scope;
	std::vector<DownloadCopy> batch;
	batch.reserve(copies.size());
	uint64_t                  packed_size = 0;
	auto&                     download    = m_download_buffer;
	const auto flush = [&] {
		const auto [mapped, base_offset] = download.Map(packed_size, DOWNLOAD_ALIGNMENT);
		EXIT_IF(mapped == nullptr);
		uint64_t cursor = 0;
		// KYTY_READBACK_QUEUE: bytes no unfinished GPU write touches copy on the transfer queue
		// instead of draining the graphics queue. This may run inside a command.
		std::vector<std::pair<uint64_t, uint64_t>> ranges;
		ranges.reserve(batch.size());
		for (const auto& copy: batch) ranges.emplace_back(copy.address, copy.address + copy.size);
		if (uint64_t wait_tick = 0; ReadbackQueueReady(ranges, false, wait_tick)) {
			std::vector<ReadbackQueue::Queue::Region> regions;
			regions.reserve(batch.size());
			for (const auto& copy: batch) {
				const auto [source_begin, envelope_size] = DownloadEnvelope(copy);
				regions.push_back({copy.buffer->Handle(), {source_begin, base_offset + cursor, envelope_size}});
				cursor += AlignDownload(envelope_size);
			}
			download.Commit();
			if (LiveTrace::WriteTicks())
				for (const auto& copy: batch)
					LiveTrace::Event(LiveTrace::SyncReadback, copy.address, copy.size | m_scheduler.CurrentTick() << 32u);
			m_readback_queue->Wait(m_readback_queue->Copy(regions, download.Handle(),
			                                              m_scheduler.GetMasterSemaphore().Handle(), wait_tick));
			m_scheduler.WaitPriorityOperations(wait_tick);
		} else {
			for (const auto& copy: batch) {
				const auto [source_begin, envelope_size] = DownloadEnvelope(copy);
				download.CopyFrom(m_scheduler.Current(), *copy.buffer, source_begin, base_offset + cursor,
				                  envelope_size, vk::AccessFlagBits::eMemoryWrite, vk::AccessFlags {},
				                  vk::AccessFlagBits::eMemoryRead | vk::AccessFlagBits::eMemoryWrite,
				                  vk::AccessFlagBits::eHostRead);
				cursor += AlignDownload(envelope_size);
			}
			download.Commit();
			const auto completion_tick = m_scheduler.CurrentTick();
			if (LiveTrace::WriteTicks())
				for (const auto& copy: batch)
					LiveTrace::Event(LiveTrace::SyncReadback, copy.address, copy.size | completion_tick << 32u);
			m_scheduler.Finish();
			m_scheduler.WaitPriorityOperations(completion_tick);
		}
		cursor = 0;
		for (const auto& copy: batch) {
			const auto [source_begin, envelope_size] = DownloadEnvelope(copy);
			const auto offset = cursor + copy.source_offset - source_begin;
			download.Invalidate(base_offset + offset, copy.size);
			WriteBackGpuOwned(copy.address, mapped + offset, copy.size, "download");
			cursor += AlignDownload(envelope_size);
		}
		batch.clear();
		packed_size = 0;
	};
	for (auto copy: copies) {
		while (copy.size != 0) {
			const auto available = download.Size() - packed_size;
			const auto prefix    = copy.source_offset & 3u;
			const auto bytes     = std::min(copy.size, available - prefix);
			DownloadCopy part {copy.buffer, copy.source_offset, copy.address, bytes};
			const auto [source_begin, envelope_size] = DownloadEnvelope(part);
			(void)source_begin;
			packed_size += AlignDownload(envelope_size);
			batch.push_back(part);
			copy.source_offset += bytes;
			copy.address += bytes;
			copy.size -= bytes;
			if (packed_size == download.Size()) {
				flush();
			}
		}
	}
	if (!batch.empty()) {
		flush();
	}
	{
		const std::unique_lock lock(m_gpu_modified_mutex);
		m_gpu_modified_ranges.SubtractSorted(copies);
		++m_gpu_coverage_epoch;
	}
}

bool BufferCache::TryReportLodStatsOnGpu(uint64_t address, bool reset) {
    const LiveTrace::MarkSite site(LiveTrace::SiteLodStats);
    constexpr uint64_t ReportSize = 0x840;
    if (address % 4 || !m_resources || !m_resources->IsMapped(address, ReportSize) ||
        !LibKernel::Memory::IsUniqueGuestBackingRange(address, ReportSize) ||
        m_texture_cache.HasTrackedDataOverlap(address, ReportSize)) return false;
    if (!m_lod_pack_pipeline) {
        std::array<vk::DescriptorSetLayoutBinding, 2> bindings {};
        for (uint32_t i = 0; i < bindings.size(); ++i)
            bindings[i] = {i, vk::DescriptorType::eStorageBuffer, 1, vk::ShaderStageFlagBits::eCompute, nullptr};
        vk::DescriptorSetLayoutCreateInfo descriptors {};
        descriptors.flags = vk::DescriptorSetLayoutCreateFlagBits::ePushDescriptorKHR;
        descriptors.bindingCount = bindings.size(); descriptors.pBindings = bindings.data();
        RequireVulkanSuccess(m_graphics.device.createDescriptorSetLayout(&descriptors, nullptr, &m_lod_pack_descriptors),
                             "create LOD report descriptors");
        vk::PushConstantRange push {vk::ShaderStageFlagBits::eCompute, 0, 8};
        vk::PipelineLayoutCreateInfo layout {};
        layout.setLayoutCount = 1; layout.pSetLayouts = &m_lod_pack_descriptors;
        layout.pushConstantRangeCount = 1; layout.pPushConstantRanges = &push;
        RequireVulkanSuccess(m_graphics.device.createPipelineLayout(&layout, nullptr, &m_lod_pack_layout),
                             "create LOD report pipeline layout");
        vk::ShaderModuleCreateInfo shader {};
        shader.codeSize = sizeof(LOD_STATS_PACK_SPV); shader.pCode = LOD_STATS_PACK_SPV;
        vk::ShaderModule module;
        RequireVulkanSuccess(m_graphics.device.createShaderModule(&shader, nullptr, &module), "create LOD report shader");
        vk::ComputePipelineCreateInfo pipeline {};
        pipeline.stage.stage = vk::ShaderStageFlagBits::eCompute;
        pipeline.stage.module = module; pipeline.stage.pName = "main";
        // (The subgroup size the game's compute pipelines require here: GraphicContext::InternalComputeSubgroupSize.)
        vk::PipelineShaderStageRequiredSubgroupSizeCreateInfo subgroup {};
        subgroup.requiredSubgroupSize = m_graphics.InternalComputeSubgroupSize();
        if (subgroup.requiredSubgroupSize != 0) pipeline.stage.pNext = &subgroup;
        pipeline.layout = m_lod_pack_layout;
        RequireVulkanSuccess(m_graphics.device.createComputePipelines(nullptr, 1, &pipeline, nullptr, &m_lod_pack_pipeline),
                             "create LOD report pipeline");
        m_graphics.device.destroyShaderModule(module, nullptr);
    }
    // The output remains GPU-owned until the normal checked readback path
    // publishes all bytes. A CPU polling the ready word faults and waits for
    // this dispatch; never publish readiness on the CPU before GPU completion.
    const auto [output, offset] = ObtainBuffer(address, ReportSize, true);
    const auto alignment = m_graphics.GetPhysicalDeviceProperties().limits.minStorageBufferOffsetAlignment;
    const auto base = offset & ~(alignment - 1);
    const uint32_t constants[] {uint32_t((offset - base) / 4), reset ? 1u : 0u};
    const vk::DescriptorBufferInfo buffers[] {{m_lod_stats_buffer.Handle(), 0, 256 * 16},
                                             {output->Handle(), base, offset - base + ReportSize}};
    std::array<vk::WriteDescriptorSet, 2> writes {};
    for (uint32_t i = 0; i < writes.size(); ++i) {
        writes[i].dstBinding = i; writes[i].descriptorCount = 1;
        writes[i].descriptorType = vk::DescriptorType::eStorageBuffer; writes[i].pBufferInfo = &buffers[i];
    }
    m_scheduler.EndRendering();
    const auto command = m_scheduler.Current().Handle();
    vk::MemoryBarrier barrier {};
    barrier.srcAccessMask = vk::AccessFlagBits::eMemoryRead | vk::AccessFlagBits::eMemoryWrite;
    barrier.dstAccessMask = vk::AccessFlagBits::eShaderRead | vk::AccessFlagBits::eShaderWrite;
    command.pipelineBarrier(vk::PipelineStageFlagBits::eAllCommands, vk::PipelineStageFlagBits::eComputeShader,
                            {}, 1, &barrier, 0, nullptr, 0, nullptr);
    command.bindPipeline(vk::PipelineBindPoint::eCompute, m_lod_pack_pipeline);
    command.pushDescriptorSetKHR(vk::PipelineBindPoint::eCompute, m_lod_pack_layout, 0, writes);
    command.pushConstants(m_lod_pack_layout, vk::ShaderStageFlagBits::eCompute, 0, sizeof(constants), constants);
    command.dispatch(4, 1, 1);
    barrier.srcAccessMask = vk::AccessFlagBits::eShaderRead | vk::AccessFlagBits::eShaderWrite;
    barrier.dstAccessMask = vk::AccessFlagBits::eMemoryRead | vk::AccessFlagBits::eMemoryWrite;
    command.pipelineBarrier(vk::PipelineStageFlagBits::eComputeShader, vk::PipelineStageFlagBits::eAllCommands,
                            {}, 1, &barrier, 0, nullptr, 0, nullptr);
    return true;
}

void BufferCache::ReportLodStats(void* dst, uint32_t size, bool reset) {
	// Pack the 64-byte completion header and 256 eight-byte LOD counters.
	// The command processor keeps other packet layouts on the existing path.
	EXIT_IF(dst == nullptr || size != 0x840);
	if (kyty_local_async_lod_stats_mode.load(std::memory_order_relaxed) &&
	    TryReportLodStatsOnGpu(reinterpret_cast<uint64_t>(dst), reset))
		return;
	auto& command = m_scheduler.Current();
	command.EndRendering();
	vk::BufferMemoryBarrier barrier {};
	barrier.srcAccessMask = vk::AccessFlagBits::eShaderWrite;
	barrier.dstAccessMask = vk::AccessFlagBits::eHostRead;
	barrier.srcQueueFamilyIndex = barrier.dstQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED;
	barrier.buffer = m_lod_stats_buffer.Handle();
	barrier.size = 256 * 16;
	command.Handle().pipelineBarrier(vk::PipelineStageFlagBits::eAllCommands,
	    vk::PipelineStageFlagBits::eHost, {}, 0, nullptr, 1, &barrier, 0, nullptr);
	m_scheduler.Finish();
	m_lod_stats_buffer.Invalidate(0, 256 * 16);
	auto* words = reinterpret_cast<uint32_t*>(m_lod_stats_buffer.Mapped().data());
	// (The report is a guest memory write of the emulator's: logged for the speculations that read it, upstream #288 F4.)
	Spec::NoteHostWrite(reinterpret_cast<uint64_t>(dst), size);
	std::memset(dst, 0, size);
	const uint32_t ready = 1;
	std::memcpy(dst, &ready, sizeof(ready));
	for (uint32_t i = 0; i < 256; ++i) {
		const uint64_t entry = (uint64_t(words[i * 4] & 15u) << 56u) |
		    (uint64_t(std::min(words[i * 4 + 1], 0xffffffu)) << 32u) | words[i * 4 + 1];
		std::memcpy(static_cast<uint8_t*>(dst) + 64 + i * 8, &entry, sizeof(entry));
		if (reset) {
			words[i * 4] = 15;
			words[i * 4 + 1] = words[i * 4 + 2] = words[i * 4 + 3] = 0;
		}
	}
	// (After the 256 counters: the whole report is written.)
	if (Scout::Running()) Scout::NoteHostWrite(reinterpret_cast<uint64_t>(dst), size); // (KYTY_SCOUT: every emulator write)
	if (reset) m_lod_stats_buffer.Flush(0, 256 * 16);
}

static BufferCache* g_sync_cache = nullptr;

// The guest addresses the BDA page table covers at first: 128 GiB, 64 MiB of video memory instead of the 512 MiB of
// the whole 1 TiB. The PS5's kernel places mappings in its system-managed range by default (to 32 GiB); Demon's Souls
// registers buffers there, by its executable (36 GiB) and at the start of the user range among its PRT pages (66 GiB).
// 1-1 tours with 8 GB (KYTY_SIMULATE_VRAM_MB=8192) back to back: walk 63.6 -> 68.9 fps, spin 62.1 -> 67.7, points under
// 60 fps 44 -> 24 of 84 (the route's middle third 54.3 -> 63.8, 27 of 29 points faster; its last third even: the room
// filled up again). A registration past it grows it (GrowBdaTable; 1-1 starting at 12 GiB grew three times while
// loading, no error). KYTY_BDA_TABLE_GIB=<n>: n GiB at first (tests of the growth).
static uint64_t InitialBdaTableBytes() {
	constexpr uint64_t Whole = BufferCache::BDA_PAGETABLE_SIZE;
	const char* value   = std::getenv("KYTY_BDA_TABLE_GIB");
	uint64_t    covered = value != nullptr && value[0] != '\0' ? std::strtoull(value, nullptr, 10) << 30u
	                                                           : uint64_t {128} << 30u;
	covered = std::clamp<uint64_t>(covered, uint64_t {1} << 30u, uint64_t {1} << 40u);
	return std::min(Whole, (covered >> BufferCache::CACHING_PAGEBITS) * sizeof(vk::DeviceAddress));
}

void BufferCache::WriteBdaEntries(uint64_t first, uint64_t count, const vk::DeviceAddress* entries) {
	// (The first table's memory may have held other data: zero before its first entry.)
	if (!m_bda_zeroed) {
		m_bda_zeroed = true;
		auto& table  = *m_bda_tables.front();
		table.Fill(0, table.Size(), 0);
	}
	if (count == 0) return;
	// KYTY_HOT_CONSTANTS: a registration over a holed page leaves its hole (hot-constants.h).
	if (entries != nullptr && m_hot.HoledCount() != 0) [[unlikely]] {
		thread_local std::vector<vk::DeviceAddress> masked;
		masked.assign(entries, entries + count);
		if (m_hot.MaskHoles(first, masked)) entries = masked.data();
	}
	for (const auto& table: m_bda_tables) {
		const uint64_t held = table->Size() / sizeof(vk::DeviceAddress);
		if (first >= held) continue;
		const uint64_t part = std::min(count, held - first);
		if (entries != nullptr) {
			WriteDataBuffer(*table, first * sizeof(vk::DeviceAddress), entries, part * sizeof(vk::DeviceAddress));
		} else {
			table->Fill(first * sizeof(vk::DeviceAddress), part * sizeof(vk::DeviceAddress), 0);
		}
	}
}

// A registration past the newest table: a table twice its size at least (to the whole 1 TiB), the old entries copied,
// the rest zero, takes its place. The old one stays and is written alike (WriteBdaEntries): a set made with it - a
// native record's, a table set, one written into a command buffer already recorded - reads right entries for what it
// covers and zero past it, as before, never a freed buffer's; native records and table sets made before are made again
// before their next use (their generation: NativeXprValidate, NativeXprDraw, TableValidateSet).
void BufferCache::GrowBdaTable(uint64_t entries) {
	if (!m_bda_zeroed) WriteBdaEntries(0, 0, nullptr);
	auto*    old   = GetBdaPageTableBuffer();
	uint64_t bytes = old->Size();
	while (bytes < entries * sizeof(vk::DeviceAddress) && bytes < BDA_PAGETABLE_SIZE) bytes *= 2;
	bytes      = std::min(bytes, BDA_PAGETABLE_SIZE);
	auto table = std::make_unique<Buffer>(m_graphics, m_scheduler, MemoryUsage::DeviceLocal, 0, AllFlags, bytes);
	SetVulkanObjectNameF(m_graphics.device, table->Handle(), "BDA Page Table Buffer");
	table->CopyFrom(m_scheduler.Current(), *old, 0, 0, old->Size());
	table->Fill(old->Size(), bytes - old->Size(), 0);
	m_bda_table.store(table.get(), std::memory_order_release);
	m_bda_tables.push_back(std::move(table));
	s_bda_table_generation.fetch_add(1, std::memory_order_acq_rel);
	std::printf("BDA page table: %llu MiB for guest addresses up to %llu GiB (a buffer at 0x%llx)\n",
	            static_cast<unsigned long long>(bytes >> 20u),
	            static_cast<unsigned long long>((bytes / sizeof(vk::DeviceAddress)) >> (30u - CACHING_PAGEBITS)),
	            static_cast<unsigned long long>((entries - 1) << CACHING_PAGEBITS));
	std::fflush(stdout);
}

// KYTY_HOT_CONSTANTS (hot-constants.h): holes and lifts in one batch. Recorded as WriteBdaEntries' writes are, on the GPU
// thread into the open command buffer with rendering ended, behind barriers from all commands to the copy and back: a
// draw recorded after it reads the new entries, one recorded before it the old.
void BufferCache::WriteBdaScattered(std::span<const std::pair<uint64_t, vk::DeviceAddress>> entries) {
	if (entries.empty()) return;
	if (!m_bda_zeroed) WriteBdaEntries(0, 0, nullptr);
	constexpr uint64_t                         Entry = sizeof(vk::DeviceAddress);
	thread_local std::vector<vk::DeviceAddress> values;
	thread_local std::vector<vk::BufferCopy>    runs, part;
	values.clear();
	runs.clear();
	for (const auto& [page, value]: entries) {
		if (!runs.empty() && runs.back().dstOffset + runs.back().size == page * Entry) {
			runs.back().size += Entry;
		} else {
			runs.emplace_back(values.size() * Entry, page * Entry, Entry);
		}
		values.push_back(value);
	}
	const uint64_t bytes  = values.size() * Entry;
	const uint64_t offset = m_staging_buffer.Copy(values.data(), bytes, Entry);
	auto&          command = m_scheduler.Current();
	command.EndRendering();
	const auto native  = command.Handle();
	const auto barrier = [](vk::Buffer buffer, uint64_t at, uint64_t size, vk::AccessFlags source, vk::AccessFlags destination) {
		vk::BufferMemoryBarrier b {};
		b.srcAccessMask       = source;
		b.dstAccessMask       = destination;
		b.srcQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED;
		b.dstQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED;
		b.buffer              = buffer;
		b.offset              = at;
		b.size                = size;
		return b;
	};
	const auto any = vk::AccessFlagBits::eMemoryRead | vk::AccessFlagBits::eMemoryWrite;
	for (const auto& table: m_bda_tables) {
		part.clear();
		uint64_t low = UINT64_MAX, high = 0;
		for (auto run: runs) {
			if (run.dstOffset >= table->Size()) break; // (sorted: the rest lie past it too)
			run.size = std::min(run.size, table->Size() - run.dstOffset);
			run.srcOffset += offset;
			low  = std::min(low, run.dstOffset);
			high = std::max(high, run.dstOffset + run.size);
			part.push_back(run);
		}
		if (part.empty()) continue;
		table->written_serial = m_scheduler.CommandSerial();
		const vk::BufferMemoryBarrier before[] = {
		    barrier(m_staging_buffer.Handle(), offset, bytes, vk::AccessFlagBits::eHostWrite, vk::AccessFlagBits::eTransferRead),
		    barrier(table->Handle(), low, high - low, any, vk::AccessFlagBits::eTransferWrite),
		};
		native.pipelineBarrier(vk::PipelineStageFlagBits::eAllCommands | vk::PipelineStageFlagBits::eHost,
		                       vk::PipelineStageFlagBits::eTransfer, vk::DependencyFlagBits::eByRegion, 0, nullptr, 2, before,
		                       0, nullptr);
		native.copyBuffer(m_staging_buffer.Handle(), table->Handle(), static_cast<uint32_t>(part.size()), part.data());
		const vk::BufferMemoryBarrier after[] = {
		    barrier(m_staging_buffer.Handle(), offset, bytes, vk::AccessFlagBits::eTransferRead, any),
		    barrier(table->Handle(), low, high - low, vk::AccessFlagBits::eTransferWrite, any),
		};
		native.pipelineBarrier(vk::PipelineStageFlagBits::eTransfer, vk::PipelineStageFlagBits::eAllCommands,
		                       vk::DependencyFlagBits::eByRegion, 0, nullptr, 2, after, 0, nullptr);
	}
}

// (ChangeRegister's entries: the buffer's device address advanced by 16 KiB a page from the page of its start.)
vk::DeviceAddress BufferCache::BdaEntryOf(uint64_t page) {
	const BufferId owner  = LoadOwner(m_page_table.Find(page)); // (one read: LoadOwner)
	const auto*    buffer = owner ? m_slot_buffers.try_get(owner) : nullptr;
	if (buffer == nullptr) return 0;
	return buffer->BufferDeviceAddress() + ((page - (buffer->CpuAddress() >> CACHING_PAGEBITS)) << CACHING_PAGEBITS);
}

BufferCache::BufferCache(GraphicContext& graphics, CommandScheduler& scheduler,
                         PageManager& page_manager, TextureCache& texture_cache,
                         GpuResourceManager* resources)
    : m_graphics(graphics), m_scheduler(scheduler), m_fault_manager(graphics, scheduler, *this),
      m_gds_buffer(graphics, scheduler, MemoryUsage::Stream, 0, AllFlags, GdsBufferSize),
      m_lod_stats_buffer(graphics, scheduler, MemoryUsage::Stream, 0, AllFlags, 256 * 16),
      m_memory_tracker(page_manager),
      m_staging_buffer(graphics, scheduler, MemoryUsage::Upload, StagingRingSize(graphics),
                       AllFlags | vk::BufferUsageFlagBits::eShaderDeviceAddress),
      m_host_shader_upload(graphics, scheduler, MemoryUsage::Upload, 64 * MiB),
      m_table_upload(graphics, scheduler, MemoryUsage::Upload, 32 * MiB,
                     AllFlags | vk::BufferUsageFlagBits::eShaderDeviceAddress),
      m_staging_device(graphics, scheduler, MemoryUsage::Stream, 64 * MiB,
                       AllFlags | vk::BufferUsageFlagBits::eShaderDeviceAddress),
      m_download_buffer(graphics, scheduler, MemoryUsage::Download, 32 * MiB),
      m_texture_cache(texture_cache), m_resources(resources) {
	{
		m_bda_tables.push_back(std::make_unique<Buffer>(graphics, scheduler, MemoryUsage::DeviceLocal, 0, AllFlags,
		                                                InitialBdaTableBytes()));
		m_bda_table.store(m_bda_tables.back().get(), std::memory_order_release);
	}
	// (mem-22) Al arrancar, como antes (pedir memoria de video jugando puede tardar); el de flujo de 64 MiB, solo si hace falta.
	if (MemoriaAhorro::FlujoBytes() == 0) (void)StreamRing();
	else (void)SmallStreamRing();
	(void)CopyRing();
	m_scheduler.SetPrologueHook([this](vk::CommandBuffer command) { FlushPrologueCopies(command); });
	m_scheduler.SetEpilogueHook([this](CommandBuffer& command) {
		FlushFeedbackBatch(command);
		if (m_snap_pending || m_snap_copied) [[unlikely]] CloseResultSnapshots(command); // (KYTY_RESULT_SNAPSHOTS)
	});
	// KYTY_RESULT_SNAPSHOTS (live result_snapshots, 2 with the weave) and its check (live result_snapshots_verify N, default 0),
	// made here so a `set` reaches them from the first frame.
	m_snap_switch = &LiveSwitch::FindBase("result_snapshots");
	m_snap_verify = &LiveSwitch::Find("result_snapshots_verify", 0);
	m_gpu_modified_ranges.AllowFastPath();
	m_hot_switch = &LiveSwitch::FindBase("hot_constants"); // (KYTY_HOT_CONSTANTS: made here, so a `set` reaches it at once)
	m_args_switch = &LiveSwitch::FindBase("args_upload"); // (KYTY_ARGS_UPLOAD: the same)
	m_self_serve_switch = &LiveSwitch::FindBase("self_serve"); // (KYTY_SELF_SERVE: the same)
	g_sync_cache = this;
	LiveCounters::g_sync_report = [] {
		if (g_sync_cache != nullptr) g_sync_cache->PrintSyncState();
	};
	LiveCounters::g_buffer_report = [](const char* path) {
		if (g_sync_cache != nullptr) g_sync_cache->WriteBufferReport(path);
	};
	std::memset(m_gds_buffer.Mapped().data(), 0, static_cast<size_t>(m_gds_buffer.Size()));
	m_gds_buffer.Flush(0, m_gds_buffer.Size());
	std::memset(m_lod_stats_buffer.Mapped().data(), 0, 256 * 16);
	for (uint32_t i = 0; i < 256; ++i) {
		reinterpret_cast<uint32_t*>(m_lod_stats_buffer.Mapped().data())[i * 4] = 15;
	}
	m_lod_stats_buffer.Flush(0, 256 * 16);
	SetVulkanObjectNameF(m_graphics.device, GetBdaPageTableBuffer()->Handle(),
	                     "BDA Page Table Buffer");
	const auto null_id =
	    m_slot_buffers.insert(m_graphics, m_scheduler, MemoryUsage::DeviceLocal, 0, AllFlags, 16);
	EXIT_IF(null_id != NULL_BUFFER_ID);
	SetVulkanObjectNameF(m_graphics.device, GetBuffer(null_id).Handle(), "Kyty.NullBuffer");
	if (!m_graphics.CanReportMemoryUsage()) {
		return;
	}
	constexpr int64_t GiB              = 1024ll * 1024 * 1024;
	constexpr int64_t target_threshold = 8 * GiB;
	const auto        budget =
	    static_cast<int64_t>(std::min<uint64_t>(m_graphics.GetStartMemoryBudget(), INT64_MAX));
	const auto threshold = std::min(budget, target_threshold);
	const auto expected  = std::min(budget - 6 * threshold / 10, budget - GiB);
	const auto critical  = std::min(budget - 2 * threshold / 10, budget - GiB / 2);
	m_trigger_gc_memory  = static_cast<uint64_t>(std::max<int64_t>(expected, GiB));
	m_critical_gc_memory = static_cast<uint64_t>(std::max<int64_t>(critical, 2 * GiB));
}

BufferCache::~BufferCache() {
	DrainSelfServed(/*marks=*/false); // (KYTY_SELF_SERVE: the served bytes out of the ranges checked below)
	LiveCounters::g_buffer_report = nullptr;
	LiveCounters::g_sync_report = nullptr;
	g_sync_cache                = nullptr;
	DrainGuestReadback();
	m_readback_queue.reset();
    m_graphics.device.destroyPipeline(m_lod_pack_pipeline, nullptr);
    m_graphics.device.destroyPipelineLayout(m_lod_pack_layout, nullptr);
    m_graphics.device.destroyDescriptorSetLayout(m_lod_pack_descriptors, nullptr);
	if (!m_gpu_modified_ranges.Empty()) {
		EXIT("BufferCache: destroyed with pending GPU-modified ranges\n");
	}
	for (const auto& [vaddr, id]: m_buffers) {
		(void)vaddr;
		const auto& buffer = m_slot_buffers[id];
		if (m_memory_tracker.IsRegionGpuModified(buffer.CpuAddress(), buffer.Size())) {
			EXIT("BufferCache: destroyed with GPU-modified buffer\n");
		}
	}
	m_buffers.clear();
}

void BufferCache::WriteBufferReport(const char* path) {
	m_scheduler.Context().GetGpu().SendCommandSync([this, path] {
		FILE* file = std::fopen(path, "wb");
		if (file == nullptr) return;
		std::fputs("id\taddress\tsize\tlru_tick\tgc_tick\tmapped\tgpu_modified\tcpu_modified\tbda_read\tmapped_bytes\tmapped_parts\t"
		           "used_tick\n",
		           file);
		std::vector<std::pair<uint64_t, uint64_t>> parts;
		m_slot_buffers.ForEach([&](BufferId id, const Buffer& buffer) {
			if (buffer.is_deleted || buffer.CpuAddress() == 0) return;
			const auto address = buffer.CpuAddress(), size = buffer.Size();
			// (How much of it guest mappings cover, in how many pieces: video memory over unmapped guest memory.)
			LibKernel::Memory::MappedParts(address, size, &parts);
			uint64_t mapped_bytes = 0;
			for (const auto& part: parts) mapped_bytes += part.second;
			std::fprintf(file, "%u\t0x%" PRIx64 "\t%" PRIu64 "\t%" PRIu64 "\t%" PRIu64 "\t%d\t%d\t%d\t%d\t%" PRIu64 "\t%zu\t%" PRIu64 "\n",
			             id.index, address, size, m_lru_cache.TickOf(buffer.lru_id), m_gc_tick,
			             LibKernel::Memory::IsFullyMapped(address, size) ? 1 : 0,
			             m_memory_tracker.IsRegionGpuModified(address, size) ? 1 : 0,
			             m_memory_tracker.IsRegionCpuModified(address, size) ? 1 : 0, buffer.bda_read ? 1 : 0, mapped_bytes,
			             parts.size(), buffer.used_tick);
		});
		std::fclose(file);
	});
}

void BufferCache::PrintSyncState() {
	auto&    master = m_scheduler.GetMasterSemaphore();
	uint64_t gpu    = 0;
	(void)m_graphics.device.getSemaphoreCounterValue(master.Handle(), &gpu);
	uint64_t queued = 0, done = 0;
#ifdef KYTY_LOCAL_VULKAN_RECORDING
	queued = LocalVulkanRecording::DeferredSubmitsQueued();
	done   = LocalVulkanRecording::DeferredSubmitsDone();
#endif
	std::printf("SYNC master gpu=%" PRIu64 " known=%" PRIu64 " current=%" PRIu64 " deferred queued=%" PRIu64 " done=%" PRIu64
	            " upload pushed=%" PRIu64 "\n",
	            gpu, master.KnownGpuTick(), m_scheduler.CurrentTick(), queued, done, AsyncUpload::SubmitSequence());
	if (m_readback_queue)
		std::printf("SYNC readback queue submitted=%" PRIu64 " counter=%" PRIu64 "\n", m_readback_queue->Submitted(),
		            m_readback_queue->Counter());
	for (size_t slot = 0; slot < GuestReadbackSlots; ++slot) {
		const auto request = m_guest_readbacks[slot];
		if (!request) continue;
		std::printf("SYNC readback slot=%zu begin=0x%" PRIx64 " size=0x%" PRIx64 " tick=%" PRIu64 " producer=%" PRIu64
		            " queue_value=%" PRIu64 " copying=%d copied=%d state=%u\n",
		            slot, request->begin, request->size, request->tick, request->producer_tick, request->queue_value,
		            request->copying.load() ? 1 : 0, request->copied.load() ? 1 : 0, request->state.load());
	}
	std::fflush(stdout);
}

void BufferCache::InvalidateMemory(uint64_t vaddr, uint64_t size) {
	if (!GuestRange {vaddr, size}.Valid()) {
		EXIT("BufferCache: invalid memory-invalidation range\n");
	}
	m_memory_tracker.InvalidateRegion(vaddr, size,
	                                  [this, vaddr, size] { ReadMemory(vaddr, size, true); });
}

// The game's large memmoves (DemonsSoulsCopy, >= 256 KiB) prepare their destination this way: at 1-1 a few a frame of
// 4 MiB into memory GPU work had written, each read back first on the GPU thread (~200 us of its time: the copy and the
// wait for it) for bytes the memmove then overwrote.
void BufferCache::InvalidateMemoryForWrite(uint64_t vaddr, uint64_t size) {
	if (!GuestRange {vaddr, size}.Valid()) {
		EXIT("BufferCache: invalid memory-invalidation range\n");
	}
	bool requested = false; // (the range, once for all of its regions)
	m_memory_tracker.InvalidateRegion(vaddr, size, [&] {
		if (std::exchange(requested, true)) return;
		if (GuestGpu::IsGpuThread()) {
			DiscardGpuWrites(vaddr, size);
			return;
		}
		m_scheduler.Context().GetGpu().SendCommandSync([this, vaddr, size] { DiscardGpuWrites(vaddr, size); });
	});
}

// As ReadMemoryOnGpu for a write, but only the GPU-written bytes of the first and last page outside [vaddr, vaddr +
// size) are read back (the rest of those pages); the others are dropped: the write replaces them. A GPU write still
// under way to the range races the guest's write on the console too.
void BufferCache::DiscardGpuWrites(uint64_t vaddr, uint64_t size) {
	LiveCensus::Scope census(LiveCensus::SyncDownload, vaddr >> 20u << 20u, 2);
	SlowLog::Scope    slow([&](double ms) {
		std::printf("SLOW DiscardGpuWrites %.1f ms addr=0x%llx size=0x%llx\n", ms, static_cast<unsigned long long>(vaddr),
		            static_cast<unsigned long long>(size));
	});
	const auto end   = vaddr + size;
	const auto first = vaddr & ~(TRACKER_PAGE_SIZE - 1);
	const auto last  = (end + TRACKER_PAGE_SIZE - 1) & ~(TRACKER_PAGE_SIZE - 1);
	// (A guest readback of these pages under way writes back onto pages still GPU-owned: finished first.)
	DrainGuestReadback(first, last - first);
	if (!IsRegionRegistered(vaddr, size)) {
		return;
	}
	std::vector<DownloadCopy> copies;
	for (const auto& [begin, stop]: {std::pair {first, vaddr}, std::pair {end, last}}) {
		if (begin >= stop || !m_gpu_modified_ranges.Intersects(begin, stop - begin)) continue;
		// (The buffer of that page alone: one over the whole range would merge every buffer in it.)
		auto& buffer = m_slot_buffers[FindBuffer(begin & ~(TRACKER_PAGE_SIZE - 1), TRACKER_PAGE_SIZE)];
		m_gpu_modified_ranges.ForEachIntersection(begin, stop - begin, [&](RangeSet::Range range) {
			copies.push_back({&buffer, buffer.Offset(range.address), range.address, range.size});
		});
	}
	if (!copies.empty()) {
		LiveCounters::Add(LiveCounters::SyncDownloads);
		DownloadBufferMemory(copies);
	}
	uint64_t dropped = 0;
	{
		const std::unique_lock lock(m_gpu_modified_mutex);
		m_gpu_modified_ranges.ForEachIntersection(first, last - first, [&](RangeSet::Range range) { dropped += range.size; });
		m_gpu_modified_ranges.Subtract(first, last - first);
		++m_gpu_coverage_epoch;
	}
	LiveCounters::Add(LiveCounters::DiscardedGpuBytes, dropped);
	InvalidateCopyFeedback(first, last - first);
	m_memory_tracker.UnmarkRegionAsGpuModified(first, last - first);
	m_memory_tracker.MarkRegionAsCpuModified(vaddr, size);
}

// GpuResourceManager::UnmapMemory, after InvalidateMemory: the buffers the unmapped range holds whole go. Nothing the
// guest maps reaches them any more (the BDA page table drops them with the registration), and kept they stayed in
// video memory for good (the collector waits for a frame without BDA shaders, which this game never has): at 1-1, 151
// buffers of 2.5 GiB after 12 minutes. Their GPU-written bytes were read back by InvalidateMemory; one still GPU-owned
// stays. A buffer the range holds in part stays (its mapped rest is still the game's).
uint64_t BufferCache::DeleteUnmappedBuffers(uint64_t vaddr, uint64_t size) {
	if (size == 0 || UINT64_MAX - vaddr < size) return 0;
	if (m_hot_mode != 0) [[unlikely]] // (KYTY_HOT_CONSTANTS: the range's pages forgotten)
		m_hot.Forget(vaddr, size, [this](uint64_t base) { HotGiveBack(base); });
	const auto end = vaddr + size;
	std::vector<BufferId> ids;
	uint64_t              bytes = 0;
	for (auto it = m_buffers.lower_bound(vaddr); it != m_buffers.end() && it->first < end; ++it) {
		const auto& buffer = m_slot_buffers[it->second];
		if (buffer.is_deleted || buffer.CpuAddress() + buffer.Size() > end ||
		    m_memory_tracker.IsRegionGpuModified(buffer.CpuAddress(), buffer.Size()))
			continue;
		ids.push_back(it->second);
	}
	for (const auto id: ids) {
		auto& buffer = m_slot_buffers[id];
		bytes += buffer.Size();
		m_memory_tracker.UntrackMemory(buffer.CpuAddress(), buffer.Size());
		DeleteBuffer(id);
	}
	LiveCounters::Add(LiveCounters::UnmapBufferDeletes, ids.size());
	return bytes;
}

// A buffer the unmapped range holds in part stays for its mapped rest, and joins of buffers next to it grew it on (stream
// leaps over memory the game maps and unmaps as it streams): at 1-1, partly unmapped buffers of 3.6 GiB of the 4.9 GiB
// registered after 9 rounds of the user's route (36 minutes), one of 1.2 GiB, all kept by the collector (GPU-owned
// bytes, read through BDA); with this, 1.1 of 2.3 GiB after 5 rounds (3.1 of 4.3 before), the route's last points 45 ->
// 56 fps in the fifth. Once mapped in no more than half of it, it is cut to its mapped runs: new buffers with its
// bytes copied on the GPU (as a join copies them; the BDA page table points at them), so the bytes copied are at most
// the bytes freed. Its unmapped bytes are nobody's: their GPU-owned ones were read back when unmapped (InvalidateMemory),
// and a buffer with some there left is kept as it is.
uint64_t BufferCache::SplitUnmappedBuffers(uint64_t vaddr, uint64_t size, FreeBlocksQuery free_blocks, FreeBlockSplits* splits,
                                           bool read_back_over) {
	if (m_resources == nullptr || size == 0 || UINT64_MAX - vaddr < size) return 0;
	const auto            end = vaddr + size;
	std::vector<BufferId> candidates;
	uint64_t              cut = 0, lowest = vaddr, highest = end;
	auto                  it = m_buffers.lower_bound(vaddr);
	if (it != m_buffers.begin()) {
		const auto& buffer = m_slot_buffers[std::prev(it)->second];
		if (buffer.CpuAddress() + buffer.Size() > vaddr) candidates.push_back(std::prev(it)->second);
	}
	for (; it != m_buffers.end() && it->first < end; ++it) {
		const auto& buffer = m_slot_buffers[it->second];
		if (buffer.CpuAddress() + buffer.Size() > end) candidates.push_back(it->second);
	}
	for (const auto id: candidates) {
		lowest  = std::min(lowest, m_slot_buffers[id].CpuAddress());
		highest = std::max(highest, m_slot_buffers[id].CpuAddress() + m_slot_buffers[id].Size());
	}
	// Mapped runs closer than the game's 64 KiB pages stay one buffer. (A stream leap no longer joins them again over the
	// gap: ResolveOverlaps. With 2 MiB here a pool mapping 256 KiB of each MiB stayed whole: 1-1 after two world trips,
	// 349 MiB of video memory held for unmapped bytes.)
	constexpr uint64_t Gap = CACHING_PAGESIZE * 4;
	// (A freed range's: the game's free blocks over the candidates, its allocator's lists read once for all of them, and
	// only for one of a MiB or more that would stay otherwise.)
	constexpr uint64_t                         MinFreeBlockSplit = uint64_t {1} << 20u;
	std::vector<std::pair<uint64_t, uint64_t>> free_list;
	bool                                       listed = false, have_list = false;
	for (const auto id: candidates) {
		const auto& old = m_slot_buffers[id];
		if (old.is_deleted) continue;
		const auto begin = old.CpuAddress(), stop = begin + old.Size();
		RangeSet   mapped;
		m_resources->MappedRanges(begin, stop - begin, mapped);
		mapped.Subtract(vaddr, size); // (not subtracted yet: UnmapMemory does it after this)
		std::vector<std::pair<uint64_t, uint64_t>> pieces;
		uint64_t                                   kept = 0;
		const auto                                 cut_pieces = [&] {
			pieces.clear();
			mapped.ForEach([&](uint64_t from, uint64_t to) {
				from = std::max(begin, from & ~(CACHING_PAGESIZE - 1));
				to   = std::min(stop, (to + CACHING_PAGESIZE - 1) & ~(CACHING_PAGESIZE - 1));
				if (!pieces.empty() && from <= pieces.back().second + Gap) {
					pieces.back().second = std::max(pieces.back().second, to);
				} else if (from < to) {
					pieces.emplace_back(from, to);
				}
			});
			kept = 0;
			for (const auto& [from, to]: pieces) kept += to - from;
		};
		cut_pieces();
		bool over_free_blocks = false;
		if (kept * 2 > stop - begin) {
			// A buffer over freed blocks next to each other (the game's GPU heap gives three of 120 MiB back at a world load,
			// one at a time, and one buffer of 360 MiB was over them; each block alone left it two thirds mapped) or over
			// blocks freed before: their bytes are nobody's as this one's. Their GPU-written bytes read back first, as for
			// this one, and their pages left CPU-dirty for whatever buffer the next owner's use makes there (as the cut-off
			// bytes of this range are).
			if (free_blocks == nullptr || stop - begin < MinFreeBlockSplit) continue;
			if (!std::exchange(listed, true)) {
				have_list = free_blocks(lowest, highest, &free_list);
				if (splits != nullptr) splits->lists++;
			}
			if (!have_list) continue;
			std::vector<std::pair<uint64_t, uint64_t>> over;
			for (const auto& [address, bytes]: free_list) {
				const auto from = std::max(begin, address), to = std::min(stop, address + bytes);
				if (from < to) over.emplace_back(from, to - from);
			}
			if (over.empty()) continue;
			for (const auto& [address, bytes]: over) mapped.Subtract(address, bytes);
			cut_pieces();
			if (kept * 2 > stop - begin) continue;
			if (!read_back_over && std::ranges::any_of(over, [&](const auto& block) {
				    return m_memory_tracker.IsRegionGpuModified(block.first, block.second);
			    }))
				continue;
			for (const auto& [address, bytes]: over) InvalidateMemory(address, bytes);
			if (m_slot_buffers[id].is_deleted) continue;
			over_free_blocks = true;
		}
		// (GPU-owned bytes outside the pieces would be lost with it.)
		bool owned_outside = false;
		uint64_t at = begin;
		for (const auto& [from, to]: pieces) {
			owned_outside = owned_outside || (from > at && m_gpu_modified_ranges.Intersects(at, from - at));
			at            = to;
		}
		if (owned_outside || (stop > at && m_gpu_modified_ranges.Intersects(at, stop - at))) continue;
		// New buffers first (inserting can move the slots: the old one is looked up again after), then the copies, the
		// old one out, the new ones in (CreateBuffer's order).
		std::vector<BufferId> ids;
		for (const auto& [from, to]: pieces) {
			ids.push_back(m_slot_buffers.insert(m_graphics, m_scheduler, MemoryUsage::DeviceLocal, from,
			                                    AllFlags | vk::BufferUsageFlagBits::eShaderDeviceAddress, to - from));
		}
		const auto& source = m_slot_buffers[id];
		for (size_t i = 0; i < ids.size(); ++i) {
			auto&      piece        = m_slot_buffers[ids[i]];
			const auto [from, to]   = pieces[i];
			piece.bda_read          = source.bda_read;
			SetVulkanObjectNameF(m_graphics.device, piece.Handle(), "Kyty.GameBuffer[guest=0x{:016x} size=0x{:x}]", from,
			                     to - from);
			piece.CopyFrom(m_scheduler.Current(), source, from - begin, 0, to - from);
			NoteGpuWrite(from, to - from); // (as JoinOverlap)
		}
		LiveCounters::Add(LiveCounters::UnmapBufferSplits);
		LiveCounters::Add(LiveCounters::UnmapSplitFreedBytes, stop - begin - kept);
		cut += stop - begin - kept;
		if (over_free_blocks && splits != nullptr) splits->cut += stop - begin - kept;
		DeleteBuffer(id);
		for (const auto piece: ids) Register(piece);
	}
	return cut;
}

// Demon's Souls' page allocator keeps the pages of a block it takes back mapped and hands them to the next pool that asks.
// A buffer over a freed block stayed for good when shaders had read it through pointers (a BDA-read buffer goes only with
// its memory unmapped), and joins grew the next ones over it: the game's GPU heap moves three of its 120 MiB blocks at
// each world load, other pools took the old ones over, and a buffer of 120 MiB stayed over each (11-07/08 long runs, an
// 8 GB card with reduced texture streaming: the buffers grew from ~2 GiB to 3.1-3.4 in 40 loads, those BDA shaders read
// from 1 to 2.3-2.7, past the video memory budget; Boletaria 60 -> 35-52 fps). The bytes there are nobody's until the
// game takes them again: GPU-written ones read back first all the same (an older submission still to run may read them:
// commands run between its packets), unless dropped (`read_back` false). A buffer over this block and others free too
// (`free_blocks`, the allocator's lists) is cut to the rest or goes: with this block alone two of 300-360 MiB stayed over
// the GPU heap's old blocks, joins growing them on (BDA-read buffers of 16 MiB or more 0.55 -> 1.0 GiB in 42 loads; with
// the lists 0.54-0.86, no trend). 11-08, 16 GiB of RAM: buffers 1.5-1.9 GiB, Boletaria 60 fps; ~2 s of the GPU thread
// an hour, the most for one block 27 ms (one of the GPU heap's, at a load). A range with GPU-written bytes is left pending
// instead (BeginFreedReadback): no wait for them here.
uint64_t BufferCache::DropFreedRange(uint64_t vaddr, uint64_t size, bool read_back, FreeBlocksQuery free_blocks,
                                     FreeBlockSplits* splits) {
	if (size == 0 || UINT64_MAX - vaddr < size || !IsRegionRegistered(vaddr, size)) return 0;
	if (m_hot_mode != 0) [[unlikely]] // (KYTY_HOT_CONSTANTS: the block's pages forgotten at the free)
		m_hot.Forget(vaddr, size, [this](uint64_t base) { HotGiveBack(base); });
	if (read_back) {
		static auto& async = LiveSwitch::Find("freed_readback_async", 1);
		if (async.load(std::memory_order_relaxed) != 0 && BeginFreedReadback(vaddr, size)) return 0;
		InvalidateMemory(vaddr, size);
	} else {
		DiscardGpuWrites(vaddr, size);
	}
	const auto deleted = DeleteUnmappedBuffers(vaddr, size);
	return deleted + SplitUnmappedBuffers(vaddr, size, free_blocks, splits);
}

// KYTY_ENGINE_FREE_BUFFERS=1 (live freed_readback_async, default 1; 0: read back at the free, as before): a freed range's
// GPU-written bytes taken without a wait. The read back at the free took a buffer made over the whole range (a lookup
// over it joins every buffer in it) and a drain of the graphics queue for the download: 4-24 ms of the GPU thread for one
// of the GPU heap's blocks at a world load, ~100 ms in 30 s of a player's walk (issue #368). Here the copies of the
// GPU-written bytes of its pages go into the open command buffer from the buffers that hold them (the page table's owners)
// into a ring in host memory (KYTY_FREED_READBACK_MB, default 128, 64 with 16 GiB of RAM or less; 0: off), and nothing
// else changes: its pages stay GPU-owned and its buffers registered, so whatever uses the range before the copies completed finds it as with no free
// (a fault reads it back, GPU work reads the buffers). Once they completed, while the GPU thread has nothing else to do
// (ServiceFreedReadback), the copied bytes go back on the pages the GPU still owns, except those GPU work wrote since
// (`stale`, from NoteGpuWrite: shader writes, uploads, joins, image copies, a speculation's committed writes), and the
// range's buffers go as DropFreedRange's do. An image the GPU wrote over those bytes is not downloaded meanwhile
// (TextureCache::SafeToDownload refuses over GPU-dirty buffer bytes), so its bytes reach guest memory after them, as with
// the read back at the free. False (nothing done): read it back now.
bool BufferCache::BeginFreedReadback(uint64_t vaddr, uint64_t size) {
	// (128 MiB where the emulator has more than 16 GiB of RAM, else 64: an area load's burst of frees filled 64, and the
	// next freed block of the GPU heap took the read back at the free, 9.6 ms.)
	static const uint64_t capacity = []() -> uint64_t {
		const char* value = std::getenv("KYTY_FREED_READBACK_MB");
		if (value != nullptr && value[0] != '\0') return std::strtoull(value, nullptr, 10) * MiB;
		return (LocalPlatform::EmulatorMemory() > (uint64_t {16} << 30u) ? 128 : 64) * MiB;
	}();
	const auto first = vaddr & ~(TRACKER_PAGE_SIZE - 1);
	const auto last  = (vaddr + size + TRACKER_PAGE_SIZE - 1) & ~(TRACKER_PAGE_SIZE - 1);
	if (capacity == 0 || m_resources == nullptr || !m_memory_tracker.IsRegionGpuModified(first, last - first)) return false;
	// (A guest readback of these pages under way writes back onto pages still GPU-owned: finished first.)
	DrainGuestReadback(first, last - first);
	const auto owner_at = [&](uint64_t at) -> Buffer* {
		const BufferId owner = LoadOwner(m_page_table.Find(at >> PageTable::kPageBits)); // (one read: LoadOwner)
		if (!owner) return nullptr;
		auto& buffer = m_slot_buffers[owner];
		return !buffer.is_deleted && buffer.IsInBounds(at, 1) ? &buffer : nullptr;
	};
	thread_local std::vector<DownloadCopy> copies_home;
	ScratchValue                           copies_scratch(copies_home);
	auto&                                  copies = *copies_scratch;
	copies.clear();
	bool unowned = false;
	m_memory_tracker.ForEachDownloadRange<false>(first, last - first, [&](uint64_t address, uint64_t bytes) noexcept {
		m_gpu_modified_ranges.ForEachIntersection(address, bytes, [&](RangeSet::Range range) {
			for (uint64_t at = range.address, end = range.address + range.size; at < end && !unowned;) {
				auto* owner = owner_at(at);
				if (owner == nullptr) {
					unowned = true;
					break;
				}
				const auto next = std::min(end, owner->CpuAddress() + owner->Size());
				copies.push_back({owner, owner->Offset(at), at, next - at});
				at = next;
			}
		});
	});
	if (unowned || copies.empty()) return false;
	// The copies' envelopes packed, one for envelopes of a buffer less than 64 KiB apart (BeginGuestReadback's).
	struct Envelope {
		Buffer*  buffer;
		uint64_t source, size, cursor;
	};
	constexpr uint64_t                 Gap = 64 * 1024;
	thread_local std::vector<Envelope> envelopes_home;
	ScratchValue                       envelopes_scratch(envelopes_home);
	auto&                              envelopes = *envelopes_scratch;
	envelopes.clear();
	std::vector<GuestReadback::Part> parts;
	parts.reserve(copies.size());
	uint64_t packed = 0;
	for (const auto& copy: copies) {
		const auto [source_begin, envelope_size] = DownloadEnvelope(copy);
		if (!envelopes.empty() && copy.buffer == envelopes.back().buffer && source_begin >= envelopes.back().source &&
		    source_begin <= envelopes.back().source + envelopes.back().size + Gap) {
			auto&      envelope = envelopes.back();
			const auto end      = std::max(envelope.source + envelope.size, source_begin + envelope_size);
			packed += AlignDownload(end - envelope.source) - AlignDownload(envelope.size);
			envelope.size = end - envelope.source;
		} else {
			envelopes.push_back({copy.buffer, source_begin, envelope_size, packed});
			packed += AlignDownload(envelope_size);
		}
		parts.push_back({copy.address, copy.size, envelopes.back().cursor + copy.source_offset - envelopes.back().source});
	}
	// Room in the ring, in order (a range that does not fit before its end starts the next lap).
	if (m_freed_readbacks.empty()) m_freed_ring_head = m_freed_ring_tail = 0;
	uint64_t start = m_freed_ring_head;
	if (start % capacity + packed > capacity) start += capacity - start % capacity;
	if (packed > capacity || start + packed - m_freed_ring_tail > capacity) {
		m_freed_counts.at_free++;
		return false;
	}
	if (!m_freed_ring) {
		m_freed_ring = std::make_unique<Buffer>(m_graphics, m_scheduler, MemoryUsage::Download, 0,
		                                        vk::BufferUsageFlagBits::eTransferDst, capacity);
		SetVulkanObjectNameF(m_graphics.device, m_freed_ring->Handle(), "Kyty.FreedReadbacks");
	}
	m_freed_ring_head    = start + packed;
	const uint64_t base  = start % capacity;
	auto&          command = m_scheduler.Current();
	command.EndRendering();
	const auto native = command.Handle();
	// (As FlushFeedbackBatch's barriers: what wrote the sources before the copies, the copies before the host's reads and
	// what writes the sources next.)
	vk::MemoryBarrier before {};
	before.srcAccessMask = vk::AccessFlagBits::eMemoryWrite | vk::AccessFlagBits::eHostRead;
	before.dstAccessMask = vk::AccessFlagBits::eTransferRead | vk::AccessFlagBits::eTransferWrite;
	native.pipelineBarrier(vk::PipelineStageFlagBits::eAllCommands | vk::PipelineStageFlagBits::eHost,
	                       vk::PipelineStageFlagBits::eTransfer, vk::DependencyFlagBits::eByRegion, 1, &before, 0, nullptr, 0,
	                       nullptr);
	thread_local std::vector<vk::BufferCopy> regions;
	for (size_t i = 0; i < envelopes.size();) {
		regions.clear();
		size_t next = i;
		for (; next < envelopes.size() && envelopes[next].buffer == envelopes[i].buffer; ++next)
			regions.push_back({envelopes[next].source, base + envelopes[next].cursor, envelopes[next].size});
		native.copyBuffer(envelopes[i].buffer->Handle(), m_freed_ring->Handle(), static_cast<uint32_t>(regions.size()),
		                  regions.data());
		i = next;
	}
	vk::MemoryBarrier after {};
	after.srcAccessMask = vk::AccessFlagBits::eTransferRead | vk::AccessFlagBits::eTransferWrite;
	after.dstAccessMask = vk::AccessFlagBits::eMemoryRead | vk::AccessFlagBits::eMemoryWrite | vk::AccessFlagBits::eHostRead;
	native.pipelineBarrier(vk::PipelineStageFlagBits::eTransfer,
	                       vk::PipelineStageFlagBits::eAllCommands | vk::PipelineStageFlagBits::eHost,
	                       vk::DependencyFlagBits::eByRegion, 1, &after, 0, nullptr, 0, nullptr);
	auto entry = std::make_unique<FreedReadback>();
	entry->begin       = vaddr;
	entry->size        = size;
	entry->first       = first;
	entry->last        = last;
	entry->ring_offset = base;
	entry->packed      = packed;
	entry->ring_end    = m_freed_ring_head;
	entry->tick        = m_scheduler.CurrentTick();
	for (auto& part: parts) part.offset += base;
	entry->parts = std::move(parts);
	m_freed_readbacks.push_back(std::move(entry));
	m_freed_lo = std::min(m_freed_lo, first);
	m_freed_hi = std::max(m_freed_hi, last);
	m_freed_counts.pending++;
	m_freed_counts.pending_bytes += packed;
	// The range's regions with no GPU-written page CPU-owned now, as the read back at the free made them (the next owner's
	// writes take no fault there); the others once the bytes went back.
	m_memory_tracker.InvalidateRegion(vaddr, size, [] {});
	return true;
}

void BufferCache::NoteFreedWrite(uint64_t vaddr, uint64_t size) {
	const auto end = vaddr + size;
	for (auto& entry: m_freed_readbacks) {
		if (vaddr >= entry->last || end <= entry->first) continue;
		const auto from = std::max(vaddr, entry->first), to = std::min(end, entry->last);
		entry->stale.Add(from, to - from);
	}
}

void BufferCache::UpdateFreedBounds() {
	m_freed_lo = UINT64_MAX;
	m_freed_hi = 0;
	for (const auto& entry: m_freed_readbacks) {
		m_freed_lo = std::min(m_freed_lo, entry->first);
		m_freed_hi = std::max(m_freed_hi, entry->last);
	}
}

bool BufferCache::FreedReadbackReady() {
	return !m_freed_readbacks.empty() && m_scheduler.IsFree(m_freed_readbacks.front()->tick);
}

bool BufferCache::FreedReadbackSubmitted() const {
	return !m_freed_readbacks.empty() && m_freed_readbacks.front()->tick < m_scheduler.CurrentTick();
}

bool BufferCache::ServiceFreedReadback(FreeBlocksQuery free_blocks, FreeBlockSplits* splits, uint64_t* let_go) {
	if (!FreedReadbackReady()) return false;
	const std::unique_ptr<FreedReadback> entry = std::move(m_freed_readbacks.front());
	m_freed_readbacks.pop_front();
	m_freed_ring_tail = entry->ring_end;
	UpdateFreedBounds();
	m_freed_counts.serviced++;
	// (A texture's download recorded before the copies writes back first, as for a guest readback. One of an image over
	// these bytes waits for them: TextureCache::SafeToDownload refuses while they are GPU-dirty, so an image the GPU wrote
	// there reaches guest memory after them, as with the read back at the free.)
	m_scheduler.WaitPriorityOperations(entry->tick);
	m_freed_ring->Invalidate(entry->ring_offset, entry->packed);
	const uint8_t* ring = m_freed_ring->Mapped().data();
	// The bytes written back, merged in address order (the parts are).
	thread_local std::vector<RangeSet::Range> written_home;
	ScratchValue                              written_scratch(written_home);
	auto&                                     written = *written_scratch;
	written.clear();
	uint64_t   skipped = 0;
	const auto write   = [&](const GuestReadback::Part& part, uint64_t from, uint64_t to) {
		if (from >= to) return;
		LibKernel::Memory::WriteBacking(from, ring + part.offset + (from - part.address), to - from, "freed");
		if (Scout::Running()) Scout::NoteHostWrite(from, to - from, true);
		m_freed_counts.written_bytes += to - from;
		if (!written.empty() && written.back().address + written.back().size == from)
			written.back().size += to - from;
		else
			written.push_back({from, to - from});
	};
	// KYTY_FREED_READBACK_BYTE_GATE (default 1, every mode; 0: the page gate alone, as before; read once): the bytes of a
	// page the GPU owns go back only where they are still GPU-written themselves (m_gpu_modified_ranges). A page's GPU bit
	// does not say which of its bytes the GPU owns: a page given to the CPU since the free (a fault's readback, a memmove's
	// DiscardGpuWrites) and then written by the CPU and again in part by GPU work is GPU-owned again as a whole page, and
	// `stale` holds only the GPU's new bytes, so the page gate put the copies' old bytes over the CPU's new ones on the
	// rest of it (a reused block: a header the game writes, a tail a dispatch writes). Every path that gives GPU-written
	// bytes to the CPU takes them out of m_gpu_modified_ranges, and the one that adds them (ObtainBuffer) notes them in
	// `stale` too: a byte still in it and not in `stale` holds what the GPU wrote before the free. One range-set lookup per
	// part (its runs clipped to the pages the page gate passes), while the GPU thread has nothing else to do.
	static const bool byte_gate = [] {
		const char* value = std::getenv("KYTY_FREED_READBACK_BYTE_GATE");
		const bool  on    = value == nullptr || value[0] != '0';
		std::printf("Engine frees: a freed range's bytes written back only where the GPU still owns them byte by byte: %s "
		            "(KYTY_FREED_READBACK_BYTE_GATE=%s)\n",
		            on ? "on" : "off", on ? "0 turns it off" : "0");
		std::fflush(stdout);
		return on;
	}();
	// [from, to) less the bytes GPU work wrote since, run by run.
	const auto for_each_fresh = [&](uint64_t from, uint64_t to, auto&& func) {
		entry->stale.ForEachIntersection(from, to - from, [&](RangeSet::Range range) {
			if (from < range.address) func(from, range.address);
			from = range.address + range.size;
		});
		if (from < to) func(from, to);
	};
	thread_local std::vector<RangeSet::Range> owned_home;
	ScratchValue                              owned_scratch(owned_home);
	auto&                                     owned = *owned_scratch;
	// Bytes the page gate wrote that the byte gate leaves: CPU-owned since the free (the first 16 runs logged), or written
	// back already by an older pending entry over the same bytes (`older_written`: the same bytes, as GPU work wrote none
	// between the two frees, else the older one's `stale` held them; counted apart, not logged).
	static uint32_t refused_logged = 0; // (GPU thread)
	const auto      refuse_cpu     = [&](uint64_t from, uint64_t to) {
		m_freed_counts.refused_bytes += to - from;
		if (refused_logged >= 16) return;
		++refused_logged;
		std::printf("Engine frees: freed bytes not written back at 0x%llx (%llu bytes, page 0x%llx, freed at tick %llu): "
		            "CPU-owned since the free, the page GPU-written again (KYTY_FREED_READBACK_BYTE_GATE; %u of the first 16)\n",
		            static_cast<unsigned long long>(from), static_cast<unsigned long long>(to - from),
		            static_cast<unsigned long long>(from & ~(TRACKER_PAGE_SIZE - 1)),
		            static_cast<unsigned long long>(entry->tick), refused_logged);
		std::fflush(stdout);
	};
	const auto refuse = [&](uint64_t from, uint64_t to) {
		entry->older_written.ForEachIntersection(from, to - from, [&](RangeSet::Range range) {
			if (from < range.address) refuse_cpu(from, range.address);
			m_freed_counts.older_bytes += range.size;
			from = range.address + range.size;
		});
		if (from < to) refuse_cpu(from, to);
	};
	// The part's runs still GPU-written (`owned`, looked up once a part), from `owned_next` on: the ones before ended
	// before the pages already passed (the pages come in address order).
	size_t owned_next = 0;
	// [from, to) of a part on pages the GPU owns, less the bytes GPU work wrote since (and with the byte gate, those no
	// longer GPU-written).
	const auto write_fresh = [&](const GuestReadback::Part& part, uint64_t from, uint64_t to) {
		if (!byte_gate) {
			entry->stale.ForEachIntersection(from, to - from, [&](RangeSet::Range range) {
				write(part, from, range.address);
				skipped += range.size;
				from = range.address + range.size;
			});
			write(part, from, to);
			return;
		}
		uint64_t   fresh       = 0; // (written or refused: the bytes the page gate wrote)
		const auto write_owned = [&](uint64_t a, uint64_t b) {
			write(part, a, b);
			fresh += b - a;
		};
		const auto refuse_fresh = [&](uint64_t a, uint64_t b) {
			refuse(a, b);
			fresh += b - a;
		};
		while (owned_next < owned.size() && owned[owned_next].address + owned[owned_next].size <= from) ++owned_next;
		uint64_t at = from;
		for (size_t i = owned_next; i < owned.size() && owned[i].address < to; ++i) {
			const auto begin = std::max(owned[i].address, from), end = std::min(owned[i].address + owned[i].size, to);
			if (at < begin) for_each_fresh(at, begin, refuse_fresh);
			for_each_fresh(begin, end, write_owned);
			at = end;
		}
		if (at < to) for_each_fresh(at, to, refuse_fresh);
		skipped += (to - from) - fresh; // (`stale`'s, as the page gate counts them)
	};
	for (const auto& part: entry->parts) {
		// (S299 guard 1: its page checks below, then LibKernel::Memory::WriteBacking, as WriteBackGpuOwned's.)
		const WriteBackInFlight in_flight(m_write_backs_in_flight, part.address, part.size);
		if (byte_gate) {
			owned.clear();
			owned_next = 0;
			const std::shared_lock lock(m_gpu_modified_mutex);
			m_gpu_modified_ranges.ForEachIntersection(part.address, part.size, [&](RangeSet::Range range) { owned.push_back(range); });
		}
		// Only on pages the GPU still owns: a fault's readback gave the others to the CPU, which may have written them since.
		if (m_memory_tracker.IsRegionFullyGpuModified(part.address, part.size)) {
			write_fresh(part, part.address, part.address + part.size);
			continue;
		}
		for (uint64_t at = part.address, end = part.address + part.size; at < end;) {
			const auto next = std::min((at & ~(TRACKER_PAGE_SIZE - 1)) + TRACKER_PAGE_SIZE, end);
			if (m_memory_tracker.IsRegionFullyGpuModified(at, next - at))
				write_fresh(part, at, next);
			else
				skipped += next - at;
			at = next;
		}
	}
	m_freed_counts.stale_bytes += skipped;
	// (The byte gate's counts: the bytes written back here, on the pending entries over them, which refuse them then as
	// written back already, not as CPU-owned.)
	if (byte_gate && !written.empty()) {
		const auto low = written.front().address, high = written.back().address + written.back().size;
		for (auto& later: m_freed_readbacks) {
			if (high <= later->first || later->last <= low) continue;
			for (const auto& range: written) {
				const auto from = std::max(range.address, later->first), to = std::min(range.address + range.size, later->last);
				if (from < to) later->older_written.Add(from, to - from);
			}
		}
	}
	if (!written.empty()) {
		{
			const std::unique_lock lock(m_gpu_modified_mutex);
			m_gpu_modified_ranges.SubtractSorted(written);
			++m_gpu_coverage_epoch;
		}
		// The pages with no GPU-written byte left are the CPU's again.
		for (const auto& range: written) {
			const auto page_begin = range.address & ~(TRACKER_PAGE_SIZE - 1);
			const auto page_end   = (range.address + range.size + TRACKER_PAGE_SIZE - 1) & ~(TRACKER_PAGE_SIZE - 1);
			if (!m_gpu_modified_ranges.Intersects(page_begin, page_end - page_begin)) {
				m_memory_tracker.UnmarkRegionAsGpuModified(page_begin, page_end - page_begin);
				continue;
			}
			for (uint64_t page = page_begin; page < page_end; page += TRACKER_PAGE_SIZE)
				if (!m_gpu_modified_ranges.Intersects(page, TRACKER_PAGE_SIZE))
					m_memory_tracker.UnmarkRegionAsGpuModified(page, TRACKER_PAGE_SIZE);
		}
	}
	// (Unmapped since: UnmapMemory let its buffers go.)
	if (m_resources == nullptr || !m_resources->IsMapped(entry->begin, entry->size)) return true;
	// GPU-written bytes left inside it (not only on a page it shares with its neighbours): GPU work wrote it again, it is in
	// use again.
	const auto inner_first = (entry->begin + TRACKER_PAGE_SIZE - 1) & ~(TRACKER_PAGE_SIZE - 1);
	const auto inner_last  = (entry->begin + entry->size) & ~(TRACKER_PAGE_SIZE - 1);
	if (inner_first < inner_last && m_memory_tracker.IsRegionGpuModified(inner_first, inner_last - inner_first)) {
		m_freed_counts.kept++;
		return true;
	}
	m_memory_tracker.InvalidateRegion(entry->begin, entry->size, [] {}); // (CPU-owned where no GPU-written page is left)
	const auto deleted = DeleteUnmappedBuffers(entry->begin, entry->size);
	*let_go += deleted + SplitUnmappedBuffers(entry->begin, entry->size, free_blocks, splits, false);
	return true;
}

// S299 (KYTY_SELF_SERVE): a serve as planned on the faulting thread (SelfServe): the slot, read consistently; its pages
// [begin, end), one tracker region's; the GPU-written bytes there (all of them the slot's), as parts from `begin` and as
// ranges; the slot's bytes for them, at the parts' offsets of `bytes`; the region's write-recording count read first.
struct BufferCache::SelfServePlan {
	size_t                                      slot       = 0;
	uint64_t                                    generation = 0, address = 0, size = 0, begin = 0, end = 0, writes = 0;
	std::vector<LibKernel::Memory::BackingPart> parts;
	std::vector<RangeSet::Range>                ranges;
	std::vector<uint8_t>                        bytes;
};

// S299 (KYTY_SELF_SERVE, stage 1b): on a game thread, before its guest read's command. The read served on this thread
// from a completed copy-feedback slot that holds it, as the GPU thread's serve gives it (TryGuestReadFromFeedback,
// TryReadCopyFeedback): the slot's page range, its GPU-written bytes written back from the slot and the pages given
// back, under the region's lock (LOCKS.md 3). Every failure declines to today's command, counted by reason. `serve`
// (value 1): served, true, and posted under the lock for the GPU thread to retire (DrainSelfServed), an observation
// point first, as today's serve is (a guest command: ProcessCommands moves the observation epoch before it; else the
// table path's ring copies shared on that epoch outlive what the game writes after learning the result).
// Else (value 2): every check and lock, nothing written or given back; true when it would have served, the slot's bytes
// then in `plan` for SelfServeCompare.
bool BufferCache::SelfServe(uint64_t vaddr, uint64_t size, bool serve, SelfServePlan& plan) {
	const auto decline = [](LiveCounters::Id reason) {
		LiveCounters::Add(reason);
		return false;
	};
	LiveCounters::Add(LiveCounters::SelfServeTried);
	auto* feedback = m_copy_feedback_published.load(std::memory_order_acquire);
	if (feedback == nullptr || size == 0 || m_resources == nullptr) return decline(LiveCounters::SelfServeNoSlot);
	// One slot holding the whole read, read consistently (its seqlock: the generation even and unchanged across).
	const uint64_t last = vaddr + size;
	bool           torn = false, partial = false, found = false;
	uint64_t       tick = 0, epoch = 0;
	for (size_t i = 0; i < CopyFeedback::SlotCount && !found; ++i) {
		const auto& p  = feedback->published[i];
		const auto  g1 = p.generation.load(std::memory_order_acquire);
		if ((g1 & 1u) != 0) {
			torn = true;
			continue;
		}
		const auto a = p.address.load(std::memory_order_relaxed);
		const auto s = p.size.load(std::memory_order_relaxed);
		const auto t = p.tick.load(std::memory_order_relaxed);
		const auto e = p.mapping_epoch.load(std::memory_order_relaxed);
		std::atomic_thread_fence(std::memory_order_acquire);
		if (p.generation.load(std::memory_order_relaxed) != g1) {
			torn = true;
			continue;
		}
		if (a == 0 || a >= last || a + s <= vaddr) continue;
		if (a <= vaddr && last <= a + s) {
			found           = true;
			plan.slot       = i;
			plan.generation = g1;
			plan.address    = a;
			plan.size       = s;
			tick            = t;
			epoch           = e;
		} else {
			partial = true;
		}
	}
	if (!found)
		return decline(partial ? LiveCounters::SelfServePartial
		                       : torn ? LiveCounters::SelfServeTorn : LiveCounters::SelfServeNoSlot);
	// Its copy complete (no wait); the mapping epoch unchanged since it was made (stricter than UnmappedSince).
	if (!m_scheduler.GetMasterSemaphore().IsFree(tick)) return decline(LiveCounters::SelfServeTick);
	if (m_resources->MappingEpoch() != epoch) return decline(LiveCounters::SelfServeMapping);
	LiveCounters::Add(LiveCounters::SelfServeWould);
	// Armed (PageManager::SelfServeEnter): the GPU thread brackets its writes (guard 3) and checks its deferred no
	// access (guard 2) until this leaves. The weave publishes the guest readbacks read below.
	if (!Weave::Enabled() || !PageManager::SelfServeEnter()) return decline(LiveCounters::SelfServeUnarmed);
	struct Leave {
		~Leave() { PageManager::SelfServeLeave(); }
	} leave;
	plan.begin = plan.address & ~(TRACKER_PAGE_SIZE - 1);
	plan.end   = (plan.address + plan.size + TRACKER_PAGE_SIZE - 1) & ~(TRACKER_PAGE_SIZE - 1);
	if (plan.begin / TRACKER_REGION_SIZE != (plan.end - 1) / TRACKER_REGION_SIZE) return decline(LiveCounters::SelfServePartial);
	const auto region = SelfServeRegion(plan.begin);
	// No GPU write being recorded in the region now (guard 3): it may have marked pages whose bytes aren't in the ranges
	// yet. One that begins later shows under the lock.
	plan.writes = m_gpu_writes_recording[region].load(std::memory_order_seq_cst);
	if ((plan.writes & 0xffffffffu) != 0) return decline(LiveCounters::SelfServeWriting);
	// The GPU-written bytes of the pages, read under the ranges' lock: all of them the slot's (TryReadCopyFeedback needs
	// a snapshot for each; this serve takes one slot).
	plan.parts.clear();
	plan.ranges.clear();
	bool outside = false;
	{
		const std::shared_lock lock(m_gpu_modified_mutex);
		m_gpu_modified_ranges.ForEachIntersection(plan.begin, plan.end - plan.begin, [&](RangeSet::Range range) {
			if (range.address < plan.address || range.address + range.size > plan.address + plan.size) {
				outside = true;
				return;
			}
			plan.parts.push_back({range.address - plan.begin, range.size});
			plan.ranges.push_back(range);
		});
	}
	if (outside) return decline(LiveCounters::SelfServeRanges);
	if (plan.parts.empty()) return decline(LiveCounters::SelfServeNotGpu);
	// No image over the pages (TryReadCopyFeedback's test), the texture cache's lock taken only if free.
	if (bool image = true; !m_texture_cache.TryTrackedDataOverlap(plan.begin, plan.end - plan.begin, &image) || image)
		return decline(LiveCounters::SelfServeImage);
	// The copy's priority operations run (the GPU thread's serve and CopyGuestReadback wait for them too); the slot's
	// bytes copied out, then the slot read again: reused or invalidated since, declined.
	m_scheduler.WaitPriorityOperations(tick);
	plan.bytes.resize(plan.end - plan.begin);
	const auto slot_base = plan.slot * CopyFeedback::SlotSize;
	for (const auto& part: plan.parts) {
		const auto offset = slot_base + (plan.begin + part.offset - plan.address);
		feedback->download.Invalidate(offset, part.size);
		std::memcpy(plan.bytes.data() + part.offset, feedback->download.Mapped().data() + offset, part.size);
	}
	std::atomic_thread_fence(std::memory_order_acquire);
	if (feedback->published[plan.slot].generation.load(std::memory_order_relaxed) != plan.generation)
		return decline(LiveCounters::SelfServeChanged);
	// Write memos over the region spent before the check below (guard 3): a write that tests its memo after it marks
	// its pages again.
	m_self_serve_gives[region].fetch_add(1, std::memory_order_seq_cst);
	// (Value 1: the retire's entry made before the lock, posted under it.)
	SelfServed entry;
	if (serve) entry = {vaddr, size, plan.ranges};
	const auto outcome = m_memory_tracker.TryUnderRegionLock(
	    plan.begin, LiveCounters::SelfServeRegionBusy, [&](RegionManager& manager) -> LiveCounters::Id {
		    std::atomic_thread_fence(std::memory_order_seq_cst);
		    if (m_gpu_writes_recording[region].load(std::memory_order_seq_cst) != plan.writes)
			    return LiveCounters::SelfServeWriting;
		    if (m_write_backs_in_flight[region].load(std::memory_order_seq_cst) != 0) return LiveCounters::SelfServeWriteBacks;
		    if (feedback->published[plan.slot].generation.load(std::memory_order_acquire) != plan.generation ||
		        m_resources->MappingEpoch() != epoch)
			    return LiveCounters::SelfServeChanged;
		    if (PublishedReadbackOver(plan.begin, plan.end - plan.begin)) return LiveCounters::SelfServeReadback;
		    // The faulting page and every page with GPU-written bytes still GPU-owned (a page given back since may hold
		    // what the game wrote there; the ranges lag a give-back until the GPU thread retires it).
		    const auto base = manager.GetCpuAddr();
		    if (!manager.IsModified<DirtySource::Gpu, true>((vaddr & ~(TRACKER_PAGE_SIZE - 1)) - base, TRACKER_PAGE_SIZE))
			    return LiveCounters::SelfServeNotGpu;
		    for (const auto& part: plan.parts)
			    if (!manager.IsModified<DirtySource::Gpu, true>(plan.begin + part.offset - base, part.size))
				    return LiveCounters::SelfServeNotGpu;
		    if (!LibKernel::Memory::TryWriteBackingNoWait(plan.begin, plan.end - plan.begin, plan.bytes.data(), plan.parts.data(),
		                                                  plan.parts.size(), /*dry=*/!serve))
			    return LiveCounters::SelfServeBacking;
		    if (!serve) return LiveCounters::SelfServeReady;
		    // An observation point before anything reads the pages (S299's first serve, without it, gave wrong pictures).
		    PageManager::SelfServeObserved();
		    // Written back (the backing's locks already released); given back as the GPU thread's serve gives them, and
		    // posted before the region's lock goes (see SelfServed).
		    manager.ChangeState<DirtySource::Gpu, false>(plan.begin, plan.end - plan.begin);
		    {
			    const std::lock_guard lock(m_self_served_mutex);
			    m_self_served.push_back(std::move(entry));
			    m_self_served_any.store(true, std::memory_order_release);
		    }
		    return LiveCounters::SelfServed;
	    });
	LiveCounters::Add(outcome);
	if (outcome != LiveCounters::SelfServed) return outcome == LiveCounters::SelfServeReady;
	if (Scout::Running())
		for (const auto& range: plan.ranges) Scout::NoteHostWrite(range.address, range.size, true);
	return true;
}

// S299 (KYTY_SELF_SERVE, value 1): the GPU thread retires the serves posted (see SelfServed): their bytes out of the
// ranges, whole (no GPU write since added any of them: each retires first), then the reads marked (`marks`; else held).
void BufferCache::DrainSelfServed(bool marks) {
	if (marks && !m_self_served_marks.empty()) [[unlikely]] {
		if (m_snap_on) for (const auto& [read_vaddr, read_size]: m_self_served_marks) MarkResultRead(read_vaddr, read_size);
		m_self_served_marks.clear();
	}
	if (!m_self_served_any.load(std::memory_order_acquire)) return;
	thread_local std::vector<SelfServed> served;
	{
		const std::lock_guard lock(m_self_served_mutex);
		served.swap(m_self_served);
		m_self_served_any.store(false, std::memory_order_relaxed);
	}
	{
		// (No move of m_gpu_coverage_epoch: it would spend every write memo; a serve already moved the gives of its
		// region, which spend the memos over it, WriteMemo::gives.)
		const std::unique_lock lock(m_gpu_modified_mutex);
		for (const auto& entry: served) m_gpu_modified_ranges.SubtractSorted(entry.ranges);
	}
	LiveCounters::Add(LiveCounters::SelfServeRetired, served.size());
	if (!marks) LiveCounters::Add(LiveCounters::SelfServeRetiredEarly, served.size());
	for (const auto& entry: served) {
		if (!m_snap_on) break;
		if (marks) MarkResultRead(entry.read_vaddr, entry.read_size);
		else m_self_served_marks.emplace_back(entry.read_vaddr, entry.read_size);
	}
	served.clear();
}

// S299 (KYTY_SELF_SERVE, value 2): after today's command, the bytes it left in guest memory against the slot's (`plan`,
// a dry serve's). Compared only where settled: a part's pages neither GPU- nor CPU-dirty, the region's epoch (moved by
// every page made CPU-dirty, every host write to one and every give-back) the same before and after the reads, the
// slot unchanged. A read with a part that differs counts once (self_serve_mismatch); the first 16 are logged. `plant`
// (value 3): every 64th compared read gets one byte of its first part changed first (self_serve_planted), so the
// compare is seen to count a difference.
void BufferCache::SelfServeCompare(SelfServePlan& plan, bool plant) {
	auto*      feedback = m_copy_feedback_published.load(std::memory_order_acquire);
	const auto epoch    = m_memory_tracker.RegionEpoch(plan.begin);
	if (feedback == nullptr || epoch == 0) return void(LiveCounters::Add(LiveCounters::SelfServeUnsettled));
	thread_local std::vector<uint8_t> now;
	thread_local std::vector<size_t>  read;
	now.resize(plan.end - plan.begin);
	read.clear();
	for (size_t i = 0; i < plan.parts.size(); ++i) {
		const auto& part    = plan.parts[i];
		const auto  address = plan.begin + part.offset;
		if (m_memory_tracker.IsRegionGpuModified(address, part.size) ||
		    m_memory_tracker.IsRegionCpuModifiedNoCreate(address, part.size))
			continue;
		if (LibKernel::Memory::TryReadBackingToHost(address, now.data() + part.offset, part.size)) read.push_back(i);
	}
	std::atomic_thread_fence(std::memory_order_acquire);
	if (read.empty() || m_memory_tracker.RegionEpoch(plan.begin) != epoch ||
	    feedback->published[plan.slot].generation.load(std::memory_order_acquire) != plan.generation)
		return void(LiveCounters::Add(LiveCounters::SelfServeUnsettled));
	LiveCounters::Add(LiveCounters::SelfServeCompared);
	bool planted = false;
	if (static std::atomic<uint64_t> compared {0}; plant && compared.fetch_add(1, std::memory_order_relaxed) % 64 == 0) {
		plan.bytes[plan.parts[read.front()].offset] ^= 0x5au;
		planted = true;
		LiveCounters::Add(LiveCounters::SelfServePlanted);
	}
	for (const auto i: read) {
		const auto& part = plan.parts[i];
		if (std::memcmp(now.data() + part.offset, plan.bytes.data() + part.offset, part.size) == 0) continue;
		LiveCounters::Add(LiveCounters::SelfServeMismatch);
		// (Logged apart: the first 16 differences found with no plant, the first 4 of the planted reads.)
		static std::atomic<uint32_t> logged {0}, logged_planted {0};
		if ((planted ? logged_planted : logged).fetch_add(1, std::memory_order_relaxed) < (planted ? 4u : 16u)) {
			uint64_t at = 0;
			while (at < part.size && now[part.offset + at] == plan.bytes[part.offset + at]) ++at;
			std::printf("S299 self_serve %s: 0x%016" PRIx64 "+0x%" PRIx64 " (slot %zu at 0x%016" PRIx64 "+0x%" PRIx64
			            ", generation %" PRIu64 "), first at +0x%" PRIx64 ": slot 0x%02x, memory 0x%02x\n",
			            planted ? "planted difference" : "mismatch", plan.begin + part.offset, part.size, plan.slot,
			            plan.address, plan.size, plan.generation, at, plan.bytes[part.offset + at], now[part.offset + at]);
			std::fflush(stdout);
		}
		return;
	}
}

// S299 (KYTY_SELF_SERVE): see the declaration.
void BufferCache::SelfServeBetweenPacketsSlow() {
	m_self_serve_on = m_self_serve_switch->load(std::memory_order_relaxed) != 0;
	if (m_self_serve_on != PageManager::SelfServeArmed()) [[unlikely]] PageManager::SelfServeArm(m_self_serve_on);
	DrainSelfServed();
}

void BufferCache::ReadMemory(uint64_t vaddr, uint64_t size, bool is_write) {
	if (!GuestGpu::IsGpuThread() && CommandScheduler::InDeferredOperation()) {
		EXIT("unsupported buffer readback from an asynchronous GPU completion, "
		     "addr=0x%016" PRIx64 " size=0x%016" PRIx64 "\n",
		     vaddr, size);
	}
	// A write takes the same asynchronous copy (KYTY_ASYNC_WRITE_READBACK): the
	// GPU thread records the download instead of draining the GPU; the writer
	// waits and copies, then the written range becomes CPU-owned.
	const bool async_write = is_write && kyty_local_async_write_readback_mode.load(std::memory_order_relaxed) != 0;
	const bool guest       = !GuestGpu::IsGpuThread();
	if (guest) LiveTrace::Event(LiveTrace::GuestReadback, 1, vaddr);
	struct TraceEnd {
		bool     on;
		uint64_t vaddr;
		~TraceEnd() {
			if (on) LiveTrace::Event(LiveTrace::GuestReadback, 0, vaddr);
		}
	} trace_end {guest, vaddr};
	// The thread's whole wait (KYTY_SLOW_LOG_MS): the GPU thread's turn, the GPU work before the copy, the copy.
	SlowLog::Scope slow([&](double ms) {
		std::printf("SLOW ReadMemory %.1f ms addr=0x%llx size=0x%llx write=%d %s\n", ms, static_cast<unsigned long long>(vaddr),
		            static_cast<unsigned long long>(size), is_write ? 1 : 0, guest ? "guest" : "render");
	});
	if ((!is_write || async_write) && !GuestGpu::IsGpuThread() && GuestReadbacksEnabled()) {
		// S299 (KYTY_SELF_SERVE, live self_serve, 1 with the weave): 1 serves the read on this thread when a completed
		// copy-feedback slot holds it (SelfServe), an observation point as today's serve is; 2 makes every check and
		// lock of that serve, writes nothing, and compares the slot's bytes with what the command below leaves
		// (SelfServeCompare; 3: with a planted difference now and then).
		static auto&               self_serve = LiveSwitch::FindBase("self_serve");
		thread_local SelfServePlan plan;
		const auto                 serve_mode = is_write ? 0 : self_serve.load(std::memory_order_relaxed);
		const bool                 serving    = serve_mode == 1;
		const bool planned = serve_mode != 0 && SelfServe(vaddr, size, serving, plan);
		// (KYTY_LECTURAS_GPU, local/lecturas-gpu.h: como se sirvio y cuanto espero cada parte; solo mide.)
		const bool medir = LecturasGpu::On();
		if (planned && serving) {
			if (medir) LecturasGpu::t_fase.como = LecturasGpu::AutoServida;
			return;
		}
		std::shared_ptr<GuestReadback> request;
		auto& gpu = m_scheduler.Context().GetGpu();
		uint32_t       como  = LecturasGpu::NadaQueCopiar;
		const uint64_t t0    = medir ? LecturasGpu::AhoraNs() : 0;
		gpu.SendCommandSync([&] {
			if (m_snap_on) [[unlikely]] MarkResultRead(vaddr, size);
			if (TryGuestReadFromFeedback(vaddr, size, is_write)) return void(como = LecturasGpu::CopiaAnticipada);
			if (m_snap_on) [[unlikely]] {
				if (TryServeResultSnapshot(vaddr, size, is_write, request))
					return void(como = request ? LecturasGpu::InstantaneaEspera : LecturasGpu::InstantaneaYa);
			}
			bool completed = false;
			request = BeginGuestReadback(vaddr, size, &completed);
			if (request) como = LecturasGpu::LecturaAsincrona;
			if (!request && (is_write || !completed)) {
				como = LecturasGpu::LecturaSincrona;
				LiveCounters::Add(LiveCounters::SyncReadsGuest);
				ReadMemoryOnGpu(vaddr, size, is_write);
			}
		});
		const uint64_t t1 = medir ? LecturasGpu::AhoraNs() : 0;
		uint64_t       t2 = t1, t3 = t1;
		if (request) {
			CopyGuestReadback(request);
			if (medir) t2 = LecturasGpu::AhoraNs();
			gpu.SendCommandSync([this, request, vaddr, size, is_write] {
				// An overlapping access may already have retired this request.
				if (m_guest_readbacks[request->slot] == request) FinishGuestReadback(request->slot, false, true);
				if (is_write) FinishWriteReadback(vaddr, size);
			});
			if (medir) t3 = LecturasGpu::AhoraNs();
		}
		if (medir) {
			auto& f     = LecturasGpu::t_fase;
			f.como      = como;
			f.orden1_ns += t1 - t0;
			f.copia_ns  += t2 - t1;
			f.orden2_ns += t3 - t2;
		}
		if (planned) SelfServeCompare(plan, serve_mode == 3);
		return;
	}
	LiveCounters::Add(GuestGpu::IsGpuThread() ? LiveCounters::SyncReadsRender : LiveCounters::SyncReadsGuest);
	m_scheduler.Context().GetGpu().SendCommandSync([this, vaddr, size, is_write] {
		ReadMemoryOnGpu(vaddr, size, is_write);
	});
}

// GPU thread, after an asynchronous readback for a guest write: the tail of
// ReadMemoryOnGpu(is_write). A range the readback left GPU-owned (detached, or
// outside its window) is downloaded as before.
void BufferCache::FinishWriteReadback(uint64_t vaddr, uint64_t size) {
	if (!IsRegionRegistered(vaddr, size)) return;
	if (m_memory_tracker.IsRegionGpuModified(vaddr, size)) {
		ReadMemoryOnGpu(vaddr, size, true);
		return;
	}
	m_memory_tracker.MarkRegionAsCpuModified(vaddr, size);
}

// KYTY_SYNC_STACK (diagnostics): the host frames of each caller chain of the render thread's synchronous downloads
// (SYNC-STACK lines, exe offsets for the linker map; 64 chains), printed at its 1st, 2nd, 4th, ... call with the count.
static void LogSyncStack(uint64_t vaddr, uint64_t size, bool is_write) {
#if defined(_WIN32)
	std::array<void*, 14> frames {};
	unsigned long         hash  = 0;
	const auto            count = RtlCaptureStackBackTrace(2, static_cast<unsigned long>(frames.size()), frames.data(), &hash);
	static std::mutex                        mutex;
	static std::unordered_map<unsigned long, uint32_t> seen;
	uint32_t calls = 0;
	{
		std::lock_guard lock(mutex);
		if (seen.size() >= 64 && !seen.contains(hash)) return;
		calls = ++seen[hash];
		if ((calls & (calls - 1)) != 0) return;
	}
	std::string text = fmt::format("SYNC-STACK addr=0x{:x} size=0x{:x} write={} calls={}:", vaddr, size, is_write ? 1 : 0, calls);
	for (unsigned i = 0; i < count; i++) {
		const auto address = reinterpret_cast<uint64_t>(frames[i]);
		text += address >= 0x140000000ull && address < 0x150000000ull ? fmt::format(" exe+0x{:x}", address - 0x140000000ull)
		                                                               : fmt::format(" 0x{:x}", address);
	}
	std::printf("%s\n", text.c_str());
	std::fflush(stdout);
#else
	(void)vaddr, (void)size, (void)is_write;
#endif
}

void BufferCache::ReadMemoryOnGpu(uint64_t vaddr, uint64_t size, bool is_write) {
	static const bool sync_stack = std::getenv("KYTY_SYNC_STACK") != nullptr;
	if (sync_stack && GuestGpu::IsGpuThread()) LogSyncStack(vaddr, size, is_write);
	LiveCensus::Scope census(LiveCensus::SyncDownload, vaddr >> 20u << 20u, is_write);
	LiveCensus::WaitScope waiting(LiveCensus::WaitDownload);
	DrainGuestReadback();
	if (is_write && !IsRegionRegistered(vaddr, size)) {
		return;
	}
	auto& buffer = m_slot_buffers[FindBuffer(vaddr, size)];
	if (TryReadCopyFeedback(buffer, vaddr, size)) {
		if (is_write) m_memory_tracker.MarkRegionAsCpuModified(vaddr, size);
		return;
	}

	// Widen nearby CPU reads so they share one GPU drain.
	constexpr uint64_t WindowSize   = 512 * 1024;
	const auto         buffer_begin = buffer.CpuAddress();
	const auto         buffer_end   = buffer_begin + buffer.Size();
	const auto         window_begin = std::max(vaddr & ~(WindowSize - 1), buffer_begin);
	const auto window_end = std::min(std::max(window_begin + WindowSize, vaddr + size), buffer_end);

	std::vector<DownloadCopy> copies;
	m_memory_tracker.ForEachDownloadRange<false>(
	    window_begin, window_end - window_begin,
	    [&](uint64_t address, uint64_t bytes) noexcept {
		    m_memory_tracker.ValidateGpuDirtyPages(m_gpu_modified_ranges, address, bytes,
		                                           "memory invalidation");
	    },
	    [&](uint64_t address, uint64_t bytes) noexcept {
		    m_gpu_modified_ranges.ForEachIntersection(address, bytes, [&](RangeSet::Range range) {
			    copies.push_back(
			        {&buffer, buffer.Offset(range.address), range.address, range.size});
		    });
	    });
	if (!copies.empty()) {
		LiveCounters::Add(LiveCounters::SyncDownloads);
		DownloadBufferMemory(copies);
		// The enumeration covered whole dirty pages and every exact interval on them.
		m_memory_tracker.UnmarkRegionAsGpuModified(window_begin, window_end - window_begin);
	}
	if (is_write) {
		m_memory_tracker.MarkRegionAsCpuModified(vaddr, size);
	}
}

BufferId BufferCache::FindBuffer(uint64_t vaddr, uint64_t size) {
	// (A speculative translation's lookup out of line, behind a plain global: KYTY_SPECULATE unset, main's body.)
	if (::kyty_local_speculate_mode.load(std::memory_order_relaxed) != 0 && Spec::Current() != nullptr) [[unlikely]]
		return FindBufferSpec(vaddr, size);
	// Registration changes still drain separately before retiring an owner.
	DrainGuestReadback(vaddr, size, true);
	if (vaddr == 0) {
		return NULL_BUFFER_ID;
	}
	if (!GuestRange {vaddr, size}.Valid()) {
		EXIT("BufferCache: invalid buffer discovery request\n");
	}
	const BufferId owner_snapshot = LoadOwner(m_page_table.Find(vaddr >> PageTable::kPageBits)); // (one read: LoadOwner)
	const auto*    owner          = owner_snapshot ? &owner_snapshot : nullptr;
	if (owner != nullptr && *owner) {
		auto& buffer = m_slot_buffers[*owner];
		if (buffer.IsInBounds(vaddr, size)) {
			return *owner;
		}
	}
	// (mallas-nativas, KYTY_MALLAS_NATIVAS=1) Un rango de una malla del juego sin buffer: el buffer sobre la malla entera,
	// por este mismo camino (lo registra Register, lo ven lector y workers del weave por la tabla de paginas), y solo
	// si nada registrado toca el bloque ampliado (ninguna union). local/mallas-nativas.h.
	if (MallasNativas::On()) [[unlikely]] {
		uint64_t block_lo = 0, block_hi = 0, lo = 0, hi = 0;
		uint32_t sections = 0;
		if (MallasNativas::Find(vaddr, size, &block_lo, &block_hi, &sections)) {
			const auto any_overlap = [&](uint64_t a, uint64_t b) {
				auto it = m_buffers.lower_bound(a);
				if (it != m_buffers.begin()) {
					const auto& previous = m_slot_buffers[std::prev(it)->second];
					if (previous.CpuAddress() + previous.Size() > a) return true;
				}
				return it != m_buffers.end() && it->first < b;
			};
			if (MallasNativas::Decide(CACHING_PAGESIZE, vaddr, size, block_lo, block_hi, any_overlap, &lo, &hi)) {
				auto&          r          = MallasNativas::Get();
				const uint64_t unregister = m_unregister_epoch;
				const auto     id         = CreateBuffer(lo, hi - lo);
				if (m_unregister_epoch != unregister) r.joins_by_widen.fetch_add(1, std::memory_order_relaxed);
				const uint64_t nlo = vaddr / TRACKER_REGION_SIZE, nhi = (vaddr + size - 1) / TRACKER_REGION_SIZE;
				r.regions_extra.fetch_add((nlo - lo / TRACKER_REGION_SIZE) + ((hi - 1) / TRACKER_REGION_SIZE - nhi),
				                          std::memory_order_relaxed);
				r.widened.fetch_add(1, std::memory_order_relaxed);
				r.widened_bytes.fetch_add(hi - lo, std::memory_order_relaxed);
				r.requested_bytes.fetch_add(((vaddr + size + CACHING_PAGESIZE - 1) & ~(CACHING_PAGESIZE - 1)) -
				                                (vaddr & ~(CACHING_PAGESIZE - 1)),
				                            std::memory_order_relaxed);
				r.avoided.fetch_add(sections > 0 ? sections - 1 : 0, std::memory_order_relaxed);
				MallasNativas::MarkWidened(block_lo);
				MallasNativas::MaybeLog();
				return id;
			}
		}
	}
	return CreateBuffer(vaddr, size);
}

// A speculative translation's FindBuffer: no drain (its work reads the buffer on the GPU, after its commit), the range
// noted (its commit checks nothing registered over it since), nothing registered.

BufferId BufferCache::RegisteredBuffer(uint64_t vaddr, uint64_t size) {
	const BufferId owner = LoadOwner(m_page_table.Find(vaddr >> PageTable::kPageBits)); // (one read: LoadOwner)
	if (!owner) return {};
	const auto* buffer = m_slot_buffers.try_get(owner); // (its slot gone since: no buffer, the null id)
	return buffer != nullptr && buffer->IsInBounds(vaddr, size) ? owner : BufferId {};
}

std::pair<const Buffer*, BufferId> BufferCache::FindLiveBuffer(uint64_t vaddr, uint64_t size) const {
	if (vaddr == 0 || !GuestRange {vaddr, size}.Valid()) return {nullptr, BufferId {}};
	// (A weave worker's lookup, unlocked: the entry read once (LoadOwner), and an unregister marks the buffer deleted
	// before its slot is retired; the slot is erased only once no worker inside a draw may hold it, EraseRetired.)
	const BufferId owner = LoadOwner(m_page_table.Find(vaddr >> PageTable::kPageBits)); // (one read: LoadOwner)
	if (!owner) return {nullptr, BufferId {}};
	const auto* buffer = m_slot_buffers.try_get(owner);
	if (buffer == nullptr || buffer->is_deleted || !buffer->IsInBounds(vaddr, size)) return {nullptr, BufferId {}};
	return {buffer, owner};
}

BufferId BufferCache::FindBufferSpec(uint64_t vaddr, uint64_t size) {
	if (vaddr == 0) {
		return NULL_BUFFER_ID;
	}
	if (!GuestRange {vaddr, size}.Valid()) {
		EXIT("BufferCache: invalid buffer discovery request\n");
	}
	const BufferId owner = LoadOwner(m_page_table.Find(vaddr >> PageTable::kPageBits)); // (one read: LoadOwner)
	if (owner) {
		// (Its slot gone since: unregistered and retired meanwhile. Refused: the hole runs it.)
		const auto* buffer = m_slot_buffers.try_get(owner);
		if (buffer == nullptr) return Spec::Refuse("buffer registration (unregistered meanwhile)"), NULL_BUFFER_ID;
		if (buffer->IsInBounds(vaddr, size)) {
			if (!Spec::t_no_range) {
				auto* spec = Spec::Current();
				spec->NoteBufferRange(vaddr, size); // (spec_reloc_refs: the caller records it)
				// (Its callers record the buffer's handle (dispatch-indirect arguments): never relocated.)
				spec->NoteUnrel(vaddr, size);
			}
			return owner;
		}
	}
	PostAhead(vaddr, size);
	return Spec::Refuse("buffer registration"), NULL_BUFFER_ID;
}

// (spec_buffer_ahead: 2 under KYTY_SPECULATE=4, 0 otherwise.)
static int64_t BufferAhead() {
	if (!Spec::On()) return 0;
	return kyty_local_speculate_mode.load(std::memory_order_relaxed) == 4 ? 2 : 0;
}

void BufferCache::PostAhead(uint64_t vaddr, uint64_t size) {
	if (BufferAhead() == 0 || !GuestRange {vaddr, size}.Valid()) return;
	std::scoped_lock lock(m_ahead_mutex);
	if (m_ahead.size() >= 512) return;
	for (const auto& [a, b]: m_ahead)
		if (vaddr >= a && vaddr + size <= a + b) return; // (posted already)
	m_ahead.emplace_back(vaddr, size);
}

// The GPU thread, at a commit (a command buffer open): each posted range still without a buffer and overlapping none is
// registered as CreateBuffer registers one (the caching pages it spans), without the joins CreateBuffer makes (their
// copies); one that overlaps a buffer is left to its use in order.
void BufferCache::ServeAhead() {
	std::vector<std::pair<uint64_t, uint64_t>> ranges;
	{
		std::scoped_lock lock(m_ahead_mutex);
		if (m_ahead.empty()) return;
		ranges.swap(m_ahead);
	}
	for (auto [vaddr, size]: ranges) {
		const auto end = (vaddr + size + CACHING_PAGESIZE - 1) & ~(CACHING_PAGESIZE - 1);
		vaddr &= ~(CACHING_PAGESIZE - 1);
		size               = end - vaddr;
		const auto overlap = ResolveOverlaps(vaddr, size);
		if (overlap.first != overlap.last || overlap.begin != vaddr || overlap.end != end) {
			continue;
		}
		const auto id = m_slot_buffers.insert(m_graphics, m_scheduler, MemoryUsage::DeviceLocal, vaddr,
		                                      AllFlags | vk::BufferUsageFlagBits::eShaderDeviceAddress, size);
		SetVulkanObjectNameF(m_graphics.device, m_slot_buffers[id].Handle(), "Kyty.GameBuffer[guest=0x{:016x} size=0x{:x} ahead]",
		                     vaddr, size);
		Register(id);
	}
}

BufferCache::OverlapResult BufferCache::ResolveOverlaps(uint64_t vaddr, uint64_t size) {
	static constexpr int      StreamLeapThreshold = 16;
	static constexpr uint64_t StreamLeapSize      = CACHING_PAGESIZE * 128;

	auto       begin      = vaddr;
	auto       end        = vaddr + size;
	const auto find_first = [&](uint64_t address) {
		auto first = m_buffers.lower_bound(address);
		if (first != m_buffers.begin()) {
			const auto  previous = std::prev(first);
			const auto& buffer   = m_slot_buffers[previous->second];
			if (buffer.CpuAddress() + buffer.Size() > address) {
				first = previous;
			}
		}
		return first;
	};
	// KYTY_LEAP_GUEST_EDGE (live leap_guest_edge; 0, the default in every mode: as before): the padding below - the
	// stream leap and the room - stays inside the guest's own placement the request lies in (LibKernel::Memory::
	// GuestPlacement: the range one hint-less mapping or reservation got): to the right up to the end of the placement
	// of the request's first byte, to the left down to the start of the placement of its last byte. Without it the
	// padding runs to the end of the mapped run, over whatever allocation sits next to the request's, and which one does
	// is first-fit in lock-arrival order (memory.cpp FindGuestFreeRange): one boot's 120 MiB pool became a 136 MiB buffer
	// by joining a separate 16 MiB allocation that sat at its end that boot, another boot's only a 2.5 MiB one. Only
	// padding is bounded: the request and the buffers it overlaps are joined as before, across an edge too (a request
	// over two placements stays one buffer), and memory with no placement known pads as before.
	// The placements are kept only when KYTY_LEAP_GUEST_EDGE is on at start-up (memory.cpp): set on live in a boot that
	// started without it, the switch does nothing (said once); set off live, padding is unbounded again.
	static auto& guest_edge   = LiveSwitch::Find("leap_guest_edge", 0);
	bool         edges_known  = false;
	bool         edge_clamped = false; // (a leap the edge shortened: one left with no bytes is no stream leap, below)
	uint64_t     edge_left = 0, edge_right = UINT64_MAX;
	const auto   guest_edges = [&] {
		if (std::exchange(edges_known, true) || guest_edge.load(std::memory_order_relaxed) == 0) return;
		if (!LibKernel::Memory::GuestPlacementsKept()) {
			static std::atomic_bool said {false};
			if (!said.exchange(true))
				std::printf("leap_guest_edge: on, but KYTY_LEAP_GUEST_EDGE was off at start-up: no guest placements kept, "
				            "padding unbounded\n");
			return;
		}
		uint64_t base = 0, bytes = 0;
		if (LibKernel::Memory::GuestPlacement(vaddr, &base, &bytes)) edge_right = base + bytes;
		if (LibKernel::Memory::GuestPlacement(vaddr + size - 1, &base, &bytes)) edge_left = base;
	};
	// A leap covers memory the game maps only (its run from the edge): over an unmapped gap it joined the buffers of
	// pieces mapped apart into one that held the gaps in video memory too (1-1 after two world trips: a pool mapping 256
	// KiB of each MiB in one buffer of 369 MiB, 236 MiB of it unmapped; 349 MiB in 29 buffers).
	const auto leap_right = [&](uint64_t from, uint64_t to) {
		guest_edges();
		if (edge_right < to) {
			edge_clamped = true;
			to           = std::max(from, edge_right);
		}
		if (to <= from) return from;
		if (m_resources == nullptr) return to;
		RangeSet mapped;
		m_resources->MappedRanges(from, to - from, mapped);
		uint64_t reach = from;
		mapped.ForEach([&](uint64_t a, uint64_t b) {
			if (a <= reach) reach = std::max(reach, std::min(b, to));
		});
		return reach & ~(CACHING_PAGESIZE - 1);
	};
	const auto leap_left = [&](uint64_t from, uint64_t to) {
		guest_edges();
		if (edge_left > from) {
			edge_clamped = true;
			from         = std::min(to, edge_left);
		}
		if (from >= to) return to;
		if (m_resources == nullptr) return from;
		RangeSet mapped;
		m_resources->MappedRanges(from, to - from, mapped);
		uint64_t reach = to;
		std::vector<std::pair<uint64_t, uint64_t>> runs;
		mapped.ForEach([&](uint64_t a, uint64_t b) { runs.emplace_back(a, b); });
		for (auto it = runs.rbegin(); it != runs.rend() && it->second >= reach; ++it) reach = std::min(reach, std::max(it->first, from));
		return (reach + CACHING_PAGESIZE - 1) & ~(CACHING_PAGESIZE - 1);
	};
	auto     first           = find_first(begin);
	auto     last            = first;
	int      stream_score    = 0;
	bool     has_stream_leap = false;
	uint64_t largest         = 0; // the biggest buffer joined, and which way the request goes past it
	bool     grows_right = false, grows_left = false;
	for (; last != m_buffers.end() && last->first < end; ++last) {
		const auto& buffer        = m_slot_buffers[last->second];
		const auto  buffer_begin  = buffer.CpuAddress();
		const auto  buffer_end    = buffer_begin + buffer.Size();
		const bool  expands_left  = buffer_begin < begin;
		const bool  expands_right = buffer_end > end;
		if (buffer.Size() > largest) {
			largest     = buffer.Size();
			grows_right = expands_left;
			grows_left  = expands_right;
		}
		begin                     = std::min(begin, buffer_begin);
		end                       = std::max(end, buffer_end);
		if (!has_stream_leap && (stream_score += buffer.StreamScore()) > StreamLeapThreshold) {
			has_stream_leap = true;
			edge_clamped    = false;
			const auto leap_begin = begin, leap_end = end;
			// Fix the shadPS4 bug that reserves space opposite to the incoming stream's growth.
			// The old buffer extending left of the request predicts growth to the right, and vice versa.
			if (expands_left) {
				end = std::max(end, leap_right(end, end + std::min(StreamLeapSize, PageTable::kAddressSpaceSize - end)));
			}
			if (expands_right) {
				const auto minimum = CACHING_PAGESIZE * 2;
				if (begin > minimum) {
					begin = std::min(begin, leap_left(begin - std::min(StreamLeapSize, begin - minimum), begin));
				}
				first = find_first(begin);
				begin = std::min(begin, first->first);
			}
			// (leap_guest_edge: a leap the placement's edge left with no bytes is none: the stream scores still carry
			// and the room below still applies, as for a buffer that never leapt.)
			if (edge_clamped && begin == leap_begin && end == leap_end) has_stream_leap = false;
		}
	}
	// A big buffer growing (a pool the game fills over minutes: one of 638 MB made whole again six times up to 910 MB, on
	// a GPU near its budget each time in system memory first, then moved back: frames of 100-135 ms, issue #215): room
	// for an eighth more where it grows, over mapped memory only, and the buffers there joined too. The 16 GB tour (1-1,
	// worlds 2-1 to 5-1, Nexus, 1-1): 18 buffers of 64 MiB and up made again instead of 35, video memory the same.
	// KYTY_BUFFER_ROOM: 1 (the default) the room joins the buffers in it, and each joined one's far end widens it on (a
	// cascade: "a buffer of 119 MiB grows to 120 MiB, 480 MiB more as room"); 2 the room only up to the next buffer, none
	// joined for it (a 12 GB card's 28-minute world tour: buffers +379 MiB at the same place instead of +460; most of
	// the growth is BDA-read buffers in use, not the room); 0 no room.
	static const int room_mode = [] {
		const char* value = std::getenv("KYTY_BUFFER_ROOM");
		return value != nullptr && (value[0] == '0' || value[0] == '2') ? value[0] - '0' : 1;
	}();
	static constexpr uint64_t BigBuffer = uint64_t {64} << 20u;
	if (room_mode != 0 && !has_stream_leap && largest >= BigBuffer && end - begin > largest) {
		const auto room   = (end - begin) / 8;
		const auto before = end - begin;
		// Mode 2: up to the next buffer on that side (its edge, not past it).
		uint64_t right_cap = PageTable::kAddressSpaceSize, left_cap = 0;
		if (room_mode == 2) {
			if (const auto next = m_buffers.lower_bound(end); next != m_buffers.end()) right_cap = next->first;
			if (const auto at = m_buffers.lower_bound(begin); at != m_buffers.begin()) {
				const auto& previous = m_slot_buffers[std::prev(at)->second];
				left_cap             = previous.CpuAddress() + previous.Size();
			}
		}
		// (Never an empty range: MappedRanges refuses one.)
		if (grows_right && room != 0 && end < right_cap)
			end = std::max(end, leap_right(end, end + std::min(room, right_cap - end)));
		if (grows_left && room != 0 && begin > room && begin > left_cap) {
			begin = std::min(begin, leap_left(std::max(begin - room, left_cap), begin));
			first = find_first(begin);
			begin = std::min(begin, first->first);
		}
		for (; last != m_buffers.end() && last->first < end; ++last) {
			const auto& buffer = m_slot_buffers[last->second];
			end                = std::max(end, buffer.CpuAddress() + buffer.Size());
		}
		if (end - begin >= uint64_t {256} << 20u)
			std::printf("Buffers: a buffer of %llu MiB grows to %llu MiB, %llu MiB more as room\n",
			            static_cast<unsigned long long>(largest >> 20u), static_cast<unsigned long long>(before >> 20u),
			            static_cast<unsigned long long>((end - begin - before) >> 20u));
	}
	return {first, last, begin, end, has_stream_leap};
}

void BufferCache::JoinOverlap(BufferId new_id, BufferId overlap_id, bool accumulate_stream_score) {
	auto& new_buffer = m_slot_buffers[new_id];
	auto& overlap    = m_slot_buffers[overlap_id];
	if (accumulate_stream_score) {
		new_buffer.IncreaseStreamScore(overlap.StreamScore() + 1);
	}
	new_buffer.bda_read |= overlap.bda_read;
	new_buffer.CopyFrom(m_scheduler.Current(), overlap, 0,
	                    overlap.CpuAddress() - new_buffer.CpuAddress(), overlap.Size());
	// The new owner holds these bytes only once the copy ran.
	NoteGpuWrite(overlap.CpuAddress(), overlap.Size());
	DeleteBuffer(overlap_id);
}

BufferId BufferCache::CreateBuffer(uint64_t vaddr, uint64_t size) {
	EXIT_IF(m_scheduler.Current().IsInvalid());
	const auto end = (vaddr + size + CACHING_PAGESIZE - 1) & ~(CACHING_PAGESIZE - 1);
	vaddr &= ~(CACHING_PAGESIZE - 1);
	size               = end - vaddr;
	const auto overlap = ResolveOverlaps(vaddr, size);

	const auto id = m_slot_buffers.insert(
	    m_graphics, m_scheduler, MemoryUsage::DeviceLocal, overlap.begin,
	    AllFlags | vk::BufferUsageFlagBits::eShaderDeviceAddress, overlap.end - overlap.begin);
	const auto& buffer = m_slot_buffers[id];
	SetVulkanObjectNameF(m_graphics.device, buffer.Handle(),
	                     "Kyty.GameBuffer[guest=0x{:016x} size=0x{:x}]", overlap.begin,
	                     overlap.end - overlap.begin);
	for (auto it = overlap.first; it != overlap.last;) {
		const auto old_id = (it++)->second;
		JoinOverlap(id, old_id, !overlap.has_stream_leap);
	}
	Register(id);
	return id;
}

BufferCache::RelocUpload BufferCache::UploadRelocated(BufferId id, uint64_t vaddr, uint64_t size) {
	auto* buffer = GetBufferIfLive(id);
	EXIT_IF(buffer == nullptr || !buffer->IsInBounds(vaddr, size));
	// (The commit's thread, the GPU thread, outside any speculative translation: else refused, nothing done.)
	if (!GuestGpu::IsGpuThread() || Spec::Current() != nullptr) return RelocUpload::Refused;
	// GPU-written bytes over the range (written by work recorded before this point and the pages GPU-owned, or exact
	// ranges): the in-order read takes the device's bytes there, which the live buffer may not hold. Refused.
	if (m_memory_tracker.IsRegionGpuModified(vaddr, size) || m_gpu_modified_ranges.Intersects(vaddr, size))
		return RelocUpload::Refused;
	// A guest readback pending over it (its pages GPU-owned until it lands): refused, never drained here.
	if (m_active_guest_readbacks != 0)
		for (const auto& request: m_guest_readbacks) {
			if (!request || vaddr >= request->begin + request->size || (vaddr < request->begin && size <= request->begin - vaddr))
				continue;
			if (std::ranges::any_of(request->pages, [&](const GuestRange& page) {
				    return vaddr < page.End() && (vaddr >= page.address || size > page.address - vaddr);
			    }))
				return RelocUpload::Refused;
		}
	// Texture bytes the offload must bring back or wait for (a flush of the open buffer, a restore): refused.
	if (TextureOffload::MustWaitBeforeRead(vaddr, size) || TextureOffload::Overlaps(vaddr, size)) return RelocUpload::Refused;
	// (ObtainBuffer's for a read, not texel: DrainGuestReadback returns for a read-only binding, then its buffer path.)
	TouchBuffer(*buffer);
	(void)SynchronizeBuffer(*buffer, vaddr, size, false, false);
	return m_memory_tracker.IsRegionCpuModified(vaddr, size) ? RelocUpload::StillDirty : RelocUpload::Uploaded;
}

bool BufferCache::SynchronizeBuffer(Buffer& buffer, uint64_t vaddr, uint64_t size, bool is_written,
                                    bool is_texel_buffer) {
	if (!is_written && !m_memory_tracker.IsRegionCpuModified(vaddr, size)) {
		// CPU cleanliness does not prove that an aliased image is current.
		return is_texel_buffer && SynchronizeBufferFromImage(buffer, vaddr, size);
	}
	bool fully_gpu_modified = false;
	if (is_written && kyty_local_buffer_residency_mode.load(std::memory_order_relaxed) != 0 &&
	    native_buffer_download_depth == 0 && !PageManager::SelfServeArmed() && m_gpu_modified_ranges.Contains(vaddr, size)) {
		// (S299, KYTY_SELF_SERVE: not while game threads' serves are armed. A serve gives pages back before the GPU thread
		// retires its bytes from the ranges; the page query below then decides, after the write's bracket.)
		// Exact ranges are added only after SynchronizeBuffer marks their
		// pages GPU-owned. Readback subtracts them before clearing page
		// ownership; CPU writes and unmapping take that readback path.
		// A complete byte cover is sufficient, while a hole or partial
		// cover still takes the original page query.
		fully_gpu_modified = true;
	}
	if (is_written && (fully_gpu_modified || m_memory_tracker.IsRegionFullyGpuModified(vaddr, size))) {
		// ObtainBuffer still records the exact write range and invalidates its epoch.
		return false;
	}
	// Only mapped guest memory is read. Pages the guest unmapped stay CPU-dirty (UnmapMemory
	// invalidates them) until memory is mapped there again, and an image's range can reach into
	// them: a texture of a streamed pool whose layers the game released while respawning. The
	// guest mappings tell (a PRT aperture is mapped for the GPU as a whole, its pages one by one);
	// not GpuResourceManager's ranges, whose lock PrepareBdaReadRanges holds around this.
	if (LibKernel::Memory::IsFullyMapped(vaddr, size)) {
		UploadDirtyRanges(buffer, vaddr, size, is_written);
	} else {
		std::vector<std::pair<uint64_t, uint64_t>> parts;
		LibKernel::Memory::MappedParts(vaddr, size, &parts);
		for (const auto& [address, bytes]: parts) UploadDirtyRanges(buffer, address, bytes, is_written);
	}
	if (is_texel_buffer && !is_written) {
		return SynchronizeBufferFromImage(buffer, vaddr, size);
	}
	return false;
}

// The CPU-dirty pages of a mapped range copied into the buffer (the written ones then GPU-owned).
void BufferCache::UploadDirtyRanges(Buffer& buffer, uint64_t vaddr, uint64_t size, bool is_written) {
	// Texture bytes of an image that went come back asynchronously (texture-offload.h): read after they land, not the
	// discarded pages' zeros (dark textures after a death's reload under a small video memory budget). The restore's
	// download is submitted first; the offload worker writes the bytes back when the GPU is done.
	if (TextureOffload::MustWaitBeforeRead(vaddr, size) && GuestGpu::IsGpuThread() && !CommandScheduler::InDeferredOperation()) {
		TextureOffload::NoteReadWait(size);
		m_scheduler.Flush();
		TextureOffload::WaitRestores(vaddr, size);
	}
	// Texture bytes dropped from RAM that the upload reads (a buffer over an offloaded texture's
	// memory, its pages CPU-dirty since the buffer was registered) come back first, on this thread:
	// the upload worker cannot wait for a restore and would read the dropped pages' zeros (a
	// 4096x4096x5 texture array of 320 MiB while Boletaria loaded).
	if (GuestGpu::IsGpuThread() && !CommandScheduler::InDeferredOperation() &&
	    TextureOffload::Overlaps(vaddr, size)) {
		if (const auto restore = TextureOffload::Get().restore.load(std::memory_order_acquire);
		    restore != nullptr)
			restore(vaddr, size, TextureOffload::Touch::BufferUpload);
	}
	// Reused per thread: the memory tracker refuses a nested upload (CheckNotInUploadCallback).
	thread_local std::vector<vk::BufferCopy> copies;
	copies.clear();
	uint64_t                    total_size = 0;
	uint64_t                    last_dirty = 0;
	vk::Buffer                  source;
	const Buffer*               ring = nullptr; // (the staging ring the copies read)
	// The backing mapping the last run piece was in, from its address to its end: runs mostly lie in one mapping, which
	// nothing unmaps meanwhile (a guest unmap waits for this thread). Found through the backing store's translations, which
	// TryGetBackingPointer then finds it in. (The guest ranges' MappingEnd for every run was 1.6% of the render thread at
	// Latria, more as the game's direct memory gets cut finer at every level load.)
	uint64_t mapping_from = 0, mapping_end = 0;
	const auto mapping_end_of = [&](uint64_t address) {
		if (address < mapping_from || address >= mapping_end) {
			mapping_from = address;
			mapping_end  = LibKernel::Memory::BackingMappingEnd(address);
		}
		return mapping_end;
	};
	m_memory_tracker.ForEachUploadRange(
	    vaddr, size, is_written,
	    [&](uint64_t address, uint64_t bytes) noexcept {
		    // A run over consecutive mappings (the game maps its heaps a few hundred KiB at a time) in a copy per
		    // mapping: each has a backing pointer of its own, so the upload worker reads them and takes their write
		    // protections (UploadCopies); one copy over a boundary had none, and all of the upload's bytes were read and
		    // its pages protected on this thread (Latria standing: ReapplyProtection 6% of the render thread).
		    for (uint64_t at = 0; at < bytes;) {
			    const uint64_t end   = mapping_end_of(address + at);
			    const uint64_t piece = end > address + at ? std::min(bytes - at, end - (address + at)) : bytes - at;
			    copies.emplace_back(total_size, buffer.Offset(address + at), piece);
			    total_size += piece;
			    at += piece;
		    }
	    },
	    [&]() noexcept { source = UploadCopies(buffer, copies, total_size, &ring); }, &last_dirty);
	if (source) {
		// The pieces of one run (split at mapping boundaries for the upload worker's reads, which UploadCopies pushed)
		// are adjacent in the staging ring and in the buffer: one copy region each run from here on. (The game's
		// mappings get finer at every level load: 434 -> 586 copies a frame at Stonefang over four rounds.)
		size_t merged = 0;
		for (const auto& copy: copies) {
			if (merged != 0 && copies[merged - 1].srcOffset + copies[merged - 1].size == copy.srcOffset &&
			    copies[merged - 1].dstOffset + copies[merged - 1].size == copy.dstOffset) {
				copies[merged - 1].size += copy.size;
			} else {
				copies[merged++] = copy;
			}
		}
		copies.resize(merged);
		for (const auto& copy: copies) {
			InvalidateCopyFeedback(buffer.CpuAddress() + copy.dstOffset, copy.size);
			NoteGpuWrite(buffer.CpuAddress() + copy.dstOffset, copy.size);
		}
		// Pages dirty since before the open command buffer began: copied ahead of all its commands.
		if (const auto prologue = m_scheduler.UploadPrologue(last_dirty, buffer.written_serial)) {
			// By device address, all of the prologue's as one command (FlushPrologueCopies): a copy command per buffer
			// was ~1 us of GPU time each, ~200 in one prologue of the async culling chain at 1-1 (~175 us there).
			if (m_graphics.copy_memory_indirect_enabled && ring != nullptr && ring->HasDeviceAddress() &&
			    buffer.HasDeviceAddress()) {
				const auto from = ring->BufferDeviceAddress(), to = buffer.BufferDeviceAddress();
				uint64_t   bits = from | to;
				for (const auto& copy: copies) bits |= copy.srcOffset | copy.dstOffset | copy.size;
				// (Addresses and sizes of an indirect copy are dword aligned: else copy commands.)
				if ((bits & 3u) == 0) {
					for (const auto& copy: copies)
						m_prologue_copies.push_back({from + copy.srcOffset, to + copy.dstOffset, copy.size});
					return;
				}
			}
			prologue.copyBuffer(source, buffer.Handle(), static_cast<uint32_t>(copies.size()), copies.data());
			return;
		}
		LiveCounters::Add(LiveCounters::InOrderUploads);
		LiveCounters::Add(LiveCounters::InOrderUploadBytes, total_size);
		auto& command = m_scheduler.Current();
		command.EndRendering();
		const auto native = command.Handle();
		vk::BufferMemoryBarrier before {};
		before.srcAccessMask = vk::AccessFlagBits::eMemoryRead | vk::AccessFlagBits::eMemoryWrite |
		                       vk::AccessFlagBits::eTransferRead |
		                       vk::AccessFlagBits::eTransferWrite;
		before.dstAccessMask       = vk::AccessFlagBits::eTransferWrite;
		before.srcQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED;
		before.dstQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED;
		before.buffer              = buffer.Handle();
		before.offset              = 0;
		before.size                = buffer.Size();
		native.pipelineBarrier(vk::PipelineStageFlagBits::eAllCommands,
		                       vk::PipelineStageFlagBits::eTransfer,
		                       vk::DependencyFlagBits::eByRegion, 0, nullptr, 1, &before, 0, nullptr);
		native.copyBuffer(source, buffer.Handle(), static_cast<uint32_t>(copies.size()),
		                  copies.data());
		auto after          = before;
		after.srcAccessMask = vk::AccessFlagBits::eTransferWrite;
		after.dstAccessMask = vk::AccessFlagBits::eMemoryRead | vk::AccessFlagBits::eMemoryWrite;
		native.pipelineBarrier(vk::PipelineStageFlagBits::eTransfer,
		                       vk::PipelineStageFlagBits::eAllCommands,
		                       vk::DependencyFlagBits::eByRegion, 0, nullptr, 1, &after, 0, nullptr);
	}
}

// KYTY_HOT_CONSTANTS (src/local/hot-constants.h): SynchronizeBuffer for the BDA syncs inside HotOpen's scope (read-only,
// not texel: SynchronizeBuffersInRange's call), its uploads made by UploadDirtyRangesExcept. Its twin is SynchronizeBuffer:
// a change there belongs here too.
void BufferCache::SynchronizeBufferHot(Buffer& buffer, uint64_t vaddr, uint64_t size) {
	if (!m_memory_tracker.IsRegionCpuModified(vaddr, size)) return;
	if (LibKernel::Memory::IsFullyMapped(vaddr, size)) {
		UploadDirtyRangesExcept(buffer, vaddr, size);
		return;
	}
	std::vector<std::pair<uint64_t, uint64_t>> parts;
	LibKernel::Memory::MappedParts(vaddr, size, &parts);
	for (const auto& [address, bytes]: parts) UploadDirtyRangesExcept(buffer, address, bytes);
}

// KYTY_HOT_CONSTANTS (hot-constants.h): UploadDirtyRanges for a read-only upload by a BDA sync inside HotOpen's scope.
// Each region's hot pages stay CPU-dirty and writable (MemoryTracker::ForEachUploadRangeExcept; counted, hot_skipped, and
// the region marked as holding skipped pages). What it uploads is noted (HotConstants::NoteUpload). Its twin is
// UploadDirtyRanges: a change there belongs here too.
void BufferCache::UploadDirtyRangesExcept(Buffer& buffer, uint64_t vaddr, uint64_t size) {
	// Texture bytes of an image that went come back asynchronously (texture-offload.h): read after they land, not the
	// discarded pages' zeros (dark textures after a death's reload under a small video memory budget). The restore's
	// download is submitted first; the offload worker writes the bytes back when the GPU is done.
	if (TextureOffload::MustWaitBeforeRead(vaddr, size) && GuestGpu::IsGpuThread() && !CommandScheduler::InDeferredOperation()) {
		TextureOffload::NoteReadWait(size);
		m_scheduler.Flush();
		TextureOffload::WaitRestores(vaddr, size);
	}
	// Texture bytes dropped from RAM that the upload reads (a buffer over an offloaded texture's
	// memory, its pages CPU-dirty since the buffer was registered) come back first, on this thread:
	// the upload worker cannot wait for a restore and would read the dropped pages' zeros (a
	// 4096x4096x5 texture array of 320 MiB while Boletaria loaded).
	if (GuestGpu::IsGpuThread() && !CommandScheduler::InDeferredOperation() &&
	    TextureOffload::Overlaps(vaddr, size)) {
		if (const auto restore = TextureOffload::Get().restore.load(std::memory_order_acquire);
		    restore != nullptr)
			restore(vaddr, size, TextureOffload::Touch::BufferUpload);
	}
	// Reused per thread: the memory tracker refuses a nested upload (CheckNotInUploadCallback).
	thread_local std::vector<vk::BufferCopy> copies;
	copies.clear();
	uint64_t                    total_size = 0;
	uint64_t                    last_dirty = 0;
	vk::Buffer                  source;
	const Buffer*               ring = nullptr; // (the staging ring the copies read)
	// The backing mapping the last run piece was in, from its address to its end: runs mostly lie in one mapping, which
	// nothing unmaps meanwhile (a guest unmap waits for this thread). Found through the backing store's translations, which
	// TryGetBackingPointer then finds it in. (The guest ranges' MappingEnd for every run was 1.6% of the render thread at
	// Latria, more as the game's direct memory gets cut finer at every level load.)
	uint64_t mapping_from = 0, mapping_end = 0;
	const auto mapping_end_of = [&](uint64_t address) {
		if (address < mapping_from || address >= mapping_end) {
			mapping_from = address;
			mapping_end  = LibKernel::Memory::BackingMappingEnd(address);
		}
		return mapping_end;
	};
	m_memory_tracker.ForEachUploadRangeExcept(
	    vaddr, size, [this](uint64_t region) { return m_hot.Keep(region); },
	    [this](uint64_t region, size_t pages) {
		    LiveCounters::Add(LiveCounters::HotSkipped, pages);
		    m_hot.Skipped(region);
	    },
	    [&](uint64_t address, uint64_t bytes) noexcept {
		    // A run over consecutive mappings (the game maps its heaps a few hundred KiB at a time) in a copy per
		    // mapping: each has a backing pointer of its own, so the upload worker reads them and takes their write
		    // protections (UploadCopies); one copy over a boundary had none, and all of the upload's bytes were read and
		    // its pages protected on this thread (Latria standing: ReapplyProtection 6% of the render thread).
		    for (uint64_t at = 0; at < bytes;) {
			    const uint64_t end   = mapping_end_of(address + at);
			    const uint64_t piece = end > address + at ? std::min(bytes - at, end - (address + at)) : bytes - at;
			    copies.emplace_back(total_size, buffer.Offset(address + at), piece);
			    total_size += piece;
			    at += piece;
		    }
	    },
	    [&]() noexcept { source = UploadCopies(buffer, copies, total_size, &ring); }, &last_dirty);
	if (source) {
		// The pieces of one run (split at mapping boundaries for the upload worker's reads, which UploadCopies pushed)
		// are adjacent in the staging ring and in the buffer: one copy region each run from here on. (The game's
		// mappings get finer at every level load: 434 -> 586 copies a frame at Stonefang over four rounds.)
		size_t merged = 0;
		for (const auto& copy: copies) {
			if (merged != 0 && copies[merged - 1].srcOffset + copies[merged - 1].size == copy.srcOffset &&
			    copies[merged - 1].dstOffset + copies[merged - 1].size == copy.dstOffset) {
				copies[merged - 1].size += copy.size;
			} else {
				copies[merged++] = copy;
			}
		}
		copies.resize(merged);
		for (const auto& copy: copies) {
			InvalidateCopyFeedback(buffer.CpuAddress() + copy.dstOffset, copy.size);
			NoteGpuWrite(buffer.CpuAddress() + copy.dstOffset, copy.size);
			m_hot.NoteUpload(buffer.CpuAddress() + copy.dstOffset, copy.size, buffer.bda_read);
		}
		// Pages dirty since before the open command buffer began: copied ahead of all its commands.
		if (const auto prologue = m_scheduler.UploadPrologue(last_dirty, buffer.written_serial)) {
			// By device address, all of the prologue's as one command (FlushPrologueCopies): a copy command per buffer
			// was ~1 us of GPU time each, ~200 in one prologue of the async culling chain at 1-1 (~175 us there).
			if (m_graphics.copy_memory_indirect_enabled && ring != nullptr && ring->HasDeviceAddress() &&
			    buffer.HasDeviceAddress()) {
				const auto from = ring->BufferDeviceAddress(), to = buffer.BufferDeviceAddress();
				uint64_t   bits = from | to;
				for (const auto& copy: copies) bits |= copy.srcOffset | copy.dstOffset | copy.size;
				// (Addresses and sizes of an indirect copy are dword aligned: else copy commands.)
				if ((bits & 3u) == 0) {
					for (const auto& copy: copies)
						m_prologue_copies.push_back({from + copy.srcOffset, to + copy.dstOffset, copy.size});
					return;
				}
			}
			prologue.copyBuffer(source, buffer.Handle(), static_cast<uint32_t>(copies.size()), copies.data());
			return;
		}
		LiveCounters::Add(LiveCounters::InOrderUploads);
		LiveCounters::Add(LiveCounters::InOrderUploadBytes, total_size);
		auto& command = m_scheduler.Current();
		command.EndRendering();
		const auto native = command.Handle();
		vk::BufferMemoryBarrier before {};
		before.srcAccessMask = vk::AccessFlagBits::eMemoryRead | vk::AccessFlagBits::eMemoryWrite |
		                       vk::AccessFlagBits::eTransferRead |
		                       vk::AccessFlagBits::eTransferWrite;
		before.dstAccessMask       = vk::AccessFlagBits::eTransferWrite;
		before.srcQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED;
		before.dstQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED;
		before.buffer              = buffer.Handle();
		before.offset              = 0;
		before.size                = buffer.Size();
		native.pipelineBarrier(vk::PipelineStageFlagBits::eAllCommands,
		                       vk::PipelineStageFlagBits::eTransfer,
		                       vk::DependencyFlagBits::eByRegion, 0, nullptr, 1, &before, 0, nullptr);
		native.copyBuffer(source, buffer.Handle(), static_cast<uint32_t>(copies.size()),
		                  copies.data());
		auto after          = before;
		after.srcAccessMask = vk::AccessFlagBits::eTransferWrite;
		after.dstAccessMask = vk::AccessFlagBits::eMemoryRead | vk::AccessFlagBits::eMemoryWrite;
		native.pipelineBarrier(vk::PipelineStageFlagBits::eTransfer,
		                       vk::PipelineStageFlagBits::eAllCommands,
		                       vk::DependencyFlagBits::eByRegion, 0, nullptr, 1, &after, 0, nullptr);
	}
}

namespace {
struct IndirectCopies {
	VkCommandBuffer command;
	VkDeviceAddress list;
	uint32_t        count;
};
void ReplayIndirectCopies(std::span<const LocalVulkanRecording::Segment> segments,
                          const vk::detail::DispatchLoaderDynamic& dispatch) {
	const auto& copies = *static_cast<const IndirectCopies*>(segments[0].data);
	dispatch.vkCmdCopyMemoryIndirectNV(copies.command, copies.list, copies.count, sizeof(VkCopyMemoryIndirectCommandNV));
}
} // namespace

// The closing upload prologue's copies (UploadDirtyRanges), from a list in the table ring, as one command recorded in
// order with the prologue's other commands (the recording worker replays it).
void BufferCache::FlushPrologueCopies(vk::CommandBuffer command) {
	if (m_prologue_copies.empty()) return;
	const auto bytes          = m_prologue_copies.size() * sizeof(VkCopyMemoryIndirectCommandNV);
	auto [mapped, offset]     = m_table_upload.Map(bytes, 16);
	EXIT_IF(mapped == nullptr);
	std::memcpy(mapped, m_prologue_copies.data(), bytes);
	m_table_upload.Commit();
	const IndirectCopies copies {command, m_table_upload.BufferDeviceAddress() + offset,
	                             static_cast<uint32_t>(m_prologue_copies.size())};
	m_prologue_copies.clear();
	const LocalVulkanRecording::Segment segments[] {{&copies, sizeof(copies)}};
	if (!LocalVulkanRecording::EnqueueDeferred(ReplayIndirectCopies, segments, false)) {
		LocalVulkanRecording::Drain();
		ReplayIndirectCopies(segments, VULKAN_HPP_DEFAULT_DISPATCHER);
	}
}

// An upload's source bytes (a CPU-dirty range) into host memory, from inside the memory tracker's upload callback: through
// the backing view, whatever the guest range's protection, else through the guest view without faulting. A read of the
// guest view that faulted re-entered the tracker from the callback (another tracker's page protection: the fault
// handler read GPU data back) and ended the emulator (10-12, Tower of Latria, third visit). Bytes not readable at all (no
// mapping) are uploaded as zeros, reported.
// An async upload of `size` backing-view bytes from `source` into staging `target` (guest `vaddr`): the fresh memory
// in it (src/local/fresh-memory.h, bytes nobody wrote) filled with zeros here instead of read by the worker, whose read
// made those pages resident.
// (bloques) KYTY_FRESH_ZERO_ASYNC_KB: desde cuantos KiB seguidos de memoria nunca escrita (FreshMemory) los ceros de una
// subida los pone el hilo de subidas y no el de render (por defecto 1024; 0: nunca, como antes). Log 20261221-014852-678:
// en los fotogramas con [tiron-pila] que suben mucho, el memset de PushUploadCopy son 15 de 73 muestras del hilo de render
// (entrada al mundo, 109,1 ms, 556 MB; 749 MiB de ceros en esa carga) y 7 de 40 (60,6 ms, 124 MB + 418 MB). El trabajo es
// una llamada de tipo Read (su trozo de staging y sus paginas, como ReadMappedOrZeroCall): cada envio espera a los
// trabajos puestos antes, igual que a las copias. Con las CPUs ocupadas (puerta de giro cerrada: KYTY_UPLOAD_HELP hace
// entonces los trabajos en el hilo de render, y una llamada no la puede hacer) se queda aqui, como antes.
static uint64_t FreshZeroAsyncMin() {
	static const uint64_t minimum = [] {
		const char*    value = std::getenv("KYTY_FRESH_ZERO_ASYNC_KB");
		const uint64_t kib   = value != nullptr && *value != '\0' ? std::strtoull(value, nullptr, 10) : 1024;
		return kib == 0 || kib > (uint64_t {1} << 30u) ? UINT64_MAX : kib << 10u;
	}();
	return SpinGate::g_open.load(std::memory_order_relaxed) ? minimum : UINT64_MAX;
}
static void FreshZeroCall(void* /*context*/, uint64_t destination, uint64_t size) {
	std::memset(reinterpret_cast<void*>(destination), 0, size);
}
// (Hilo de render.) Una linea [ceros-fondo] al empezar y cada 256 MiB mas.
static void NoteFreshZeroAsync(uint64_t bytes) {
	static uint64_t total = 0, jobs = 0, told = 0;
	const bool first = total == 0;
	total += bytes;
	++jobs;
	if (!first && total - told < (uint64_t {256} << 20u)) return;
	told = total;
	std::printf("[ceros-fondo] %llu MiB de ceros de subidas (memoria nunca escrita) puestos por el hilo de subidas en %llu "
	            "trabajos, no por el de render (KYTY_FRESH_ZERO_ASYNC_KB, 0 = como antes)\n",
	            static_cast<unsigned long long>(total >> 20u), static_cast<unsigned long long>(jobs));
	std::fflush(stdout);
}

static void PushUploadCopy(uint8_t* target, const uint8_t* source, uint64_t size, uint64_t vaddr) {
	thread_local std::vector<std::tuple<uint64_t, uint64_t, bool>> runs;
	runs.clear();
	bool any_fresh = false;
	if (FreshMemory::ForEachBackingRun(source, size,
	                                   [&](uint64_t offset, uint64_t bytes, bool fresh) {
		                                   runs.emplace_back(offset, bytes, fresh);
		                                   any_fresh = any_fresh || fresh;
	                                   }) &&
	    any_fresh) {
		// (bloques) Los ceros de los tramos grandes, tambien en el hilo de subidas (FreshZeroAsyncMin): los copiaba aqui el
		// hilo de render. Sus trabajos van detras de las copias de esta subida (destinos disjuntos: el orden entre ellos no
		// cuenta), para no partir la tanda de copias que el trabajador reparte.
		const uint64_t async_min = FreshZeroAsyncMin();
		bool           deferred  = false;
		for (const auto& [offset, bytes, fresh]: runs) {
			if (fresh) {
				FreshMemory::Get()->zero_upload_bytes.fetch_add(bytes, std::memory_order_relaxed);
				if (bytes >= async_min) {
					deferred = true;
					continue;
				}
				std::memset(target + offset, 0, bytes);
			} else {
				AsyncUpload::Get().Push(target + offset, source + offset, bytes, vaddr + offset);
			}
		}
		if (deferred) {
			for (const auto& [offset, bytes, fresh]: runs) {
				if (!fresh || bytes < async_min) continue;
				AsyncUpload::Get().PushCall(FreshZeroCall, nullptr, reinterpret_cast<uint64_t>(target + offset), bytes,
				                            vaddr + offset, bytes, AsyncUpload::Worker::JobKind::Read);
				NoteFreshZeroAsync(bytes);
			}
		}
		return;
	}
	AsyncUpload::Get().Push(target, source, size, vaddr);
}

static void ReadUploadSource(uint8_t* destination, uint64_t address, uint64_t size) {
	if (Libs::LibKernel::Memory::TryReadBackingToHost(address, destination, size)) return;
#if defined(_WIN32)
	if (const auto missed = Common::GuardedCopy(destination, reinterpret_cast<const void*>(address), size); missed != 0) {
		std::memset(destination + (size - missed), 0, missed);
		static std::atomic<uint32_t> reported {0};
		if (reported.fetch_add(1, std::memory_order_relaxed) < 8)
			std::printf("BufferCache: an upload's source 0x%llx+0x%llx is unreadable from +0x%llx: zeros uploaded\n",
			            static_cast<unsigned long long>(address), static_cast<unsigned long long>(size),
			            static_cast<unsigned long long>(size - missed));
	}
#else
	std::memcpy(destination, reinterpret_cast<const void*>(address), size);
#endif
}

vk::Buffer BufferCache::UploadCopies(Buffer& buffer, std::span<vk::BufferCopy> copies,
                                     uint64_t total_size, const Buffer** ring_used) {
	if (copies.empty()) {
		return nullptr;
	}
	LiveCounters::Add(LiveCounters::UploadCopies, copies.size());
	LiveCounters::Add(LiveCounters::UploadBytes, total_size);
	if (LiveCounters::g_granules_on.load(std::memory_order_relaxed)) {
		for (const auto& copy: copies) {
			LiveCounters::AddGranule(buffer.CpuAddress() + copy.dstOffset, LiveCounters::GUploadBytes, copy.size);
			LiveCounters::AddGranule(buffer.CpuAddress() + copy.dstOffset, LiveCounters::GUploadCalls, 1);
		}
	}

	// In video memory while that ring has room without waiting (its copies were ~1 ms of GPU work a frame at 1-1,
	// reading system memory across the bus, and the frame's chain waits on them), else in the host ring.
	auto* ring                 = &m_staging_device;
	auto [mapped, base_offset] = m_staging_device.Map(total_size, 4, false);
	if (mapped == nullptr) {
		ring                            = &m_staging_buffer;
		std::tie(mapped, base_offset) = m_staging_buffer.Map(total_size, 4);
	}
	auto& staging_ring = *ring;
	// KYTY_ASYNC_REPROTECT: the pages being copied were marked clean with their write
	// protection deferred. It precedes every copy: queued ahead of them when all go to the
	// worker, applied here otherwise.
	if (auto deferred = MemoryTracker::TakeDeferredProtects(); !deferred.empty()) {
		bool queued = mapped != nullptr && AsyncUpload::Enabled() && staging_ring.IsCoherent();
		for (const auto& copy: copies)
			queued = queued && LibKernel::Memory::TryGetBackingPointer(buffer.CpuAddress() + copy.dstOffset, copy.size);
		for (const auto& item: deferred) {
			if (queued && item.written) {
				// KYTY_SPEC_PROTECT_ASYNC: a written buffer's arm, ahead of its copies as the others; its job leaves a no
				// access still pending on the GPU thread to that flush (RegionManager::ApplyDeferredWrittenProtection).
				LiveCounters::Add(LiveCounters::Wa1Queued);
				PageManager::NoteWrittenArmQueued(); // (the GPU thread keeps the pages' marks until the job ran)
				AsyncUpload::Get().PushProtection(
				    [](void* manager, uint64_t address, uint64_t size) {
					    static_cast<RegionManager*>(manager)->ApplyDeferredWrittenProtection(address, size);
				    },
				    item.manager, item.address, item.size, item.address, item.size,
				    // (KYTY_SPEC_UPLOAD_PIPE: `count` of them over adjacent ranges as one; never with a read-only buffer's.)
				    [](void* manager, uint64_t address, uint64_t size, uint64_t count) {
					    static_cast<RegionManager*>(manager)->ApplyDeferredWrittenProtections(address, size,
					                                                                          static_cast<uint32_t>(count));
				    });
			} else if (queued) {
				AsyncUpload::Get().PushProtection(
				    [](void* manager, uint64_t address, uint64_t size) {
					    static_cast<RegionManager*>(manager)->ApplyDeferredProtection(address, size);
				    },
				    item.manager, item.address, item.size, item.address, item.size,
				    // (KYTY_SPEC_UPLOAD_PIPE: `count` of them over adjacent ranges as one.)
				    [](void* manager, uint64_t address, uint64_t size, uint64_t count) {
					    static_cast<RegionManager*>(manager)->ApplyDeferredProtections(address, size, static_cast<uint32_t>(count));
				    });
			} else {
				item.manager->ApplyDeferredProtection(item.address, item.size);
			}
		}
	}
	if (mapped != nullptr) {
		// KYTY_ASYNC_UPLOAD: the worker fills coherent staging memory from the backing view
		// before the submission that carries these copies; ranges without one copy here.
		const bool async = AsyncUpload::Enabled() && staging_ring.IsCoherent();
		for (auto& copy: copies) {
			const auto address = buffer.CpuAddress() + copy.dstOffset;
			const auto* source = async ? LibKernel::Memory::TryGetBackingPointer(address, copy.size) : nullptr;
			if (source != nullptr) {
				PushUploadCopy(mapped + copy.srcOffset, source, copy.size, address);
			} else {
				ReadUploadSource(mapped + copy.srcOffset, address, copy.size);
			}
			copy.srcOffset += base_offset;
		}
		if (async) AsyncUpload::Get().Kick();
		staging_ring.Commit();
		if (ring_used != nullptr) *ring_used = &staging_ring;
		return staging_ring.Handle();
	}

	m_staging_buffer.NoteBypass(total_size);
	auto temporary = std::make_unique<Buffer>(m_graphics, m_scheduler, MemoryUsage::Upload, 0,
	                                         vk::BufferUsageFlagBits::eTransferSrc, total_size);
	for (const auto& copy: copies) {
		ReadUploadSource(temporary->Mapped().data() + copy.srcOffset, buffer.CpuAddress() + copy.dstOffset, copy.size);
	}
	temporary->Flush(0, total_size);
	const auto handle = temporary->Handle();
	m_scheduler.DeferOperation([owner = std::move(temporary)]() mutable { owner.reset(); });
	return handle;
}

// A read through a pointer into memory no buffer holds misses the GPU's page table: it reads nothing (zeros) and leaves
// a fault, which gets those pages a buffer only once the submission's faults are processed (FaultManager). A Bink video's
// first decode read its blocks' flags that way, and the frames predicted from it kept the error until the video looped
// (issue #52: the archstone preview's colours wrong for 10 s whenever the decoder's memory was new to the GPU). So the
// start of each range a dispatch or a draw reads through pointers - 64 KiB from its base, its offsets known or not - is
// given a buffer with the guest's bytes before the work is recorded (GpuResourceManager::PrepareBdaReadRanges).
void BufferCache::EnsureBdaReadable(std::span<const GuestRange> ranges) {
	constexpr uint64_t HeadBytes = uint64_t {64} << 10u;
	const auto         held      = [this](uint64_t page) {
        const BufferId owner_snapshot = LoadOwner(m_page_table.Find(page)); // (one read: LoadOwner)
        const auto*    owner          = owner_snapshot ? &owner_snapshot : nullptr;
        return owner != nullptr && *owner;
	};
	for (const auto& range: ranges) {
		const auto last = (range.address + std::min(range.size, HeadBytes) - 1) >> PageTable::kPageBits;
		for (auto page = range.address >> PageTable::kPageBits; page <= last;) {
			if (held(page)) {
				++page;
				continue;
			}
			// (One buffer for a run of such pages.)
			auto end = page + 1;
			while (end <= last && !held(end)) ++end;
			const auto begin = page << PageTable::kPageBits, bytes = (end - page) << PageTable::kPageBits;
			if (IsGpuMapped(begin, bytes) && LibKernel::Memory::IsFullyMapped(begin, bytes)) {
				auto& buffer    = m_slot_buffers[FindBuffer(begin, bytes)];
				buffer.bda_read = true;
				TouchBuffer(buffer);
				(void)SynchronizeBuffer(buffer, begin, bytes, false, false);
			}
			page = end;
		}
	}
}

bool BufferCache::BdaHeadHeld(const GuestRange& range) const {
	constexpr uint64_t HeadBytes = uint64_t {64} << 10u; // (EnsureBdaReadable's)
	if (range.size == 0) return true;
	const auto last = (range.address + std::min(range.size, HeadBytes) - 1) >> PageTable::kPageBits;
	for (auto page = range.address >> PageTable::kPageBits; page <= last; ++page) {
		const BufferId owner = LoadOwner(m_page_table.Find(page)); // (one read: LoadOwner)
		if (!owner) return false;
	}
	return true;
}

void BufferCache::EnsureBufferContents(uint64_t vaddr, uint64_t size) {
	if (auto* spec = ::kyty_local_speculate_mode.load(std::memory_order_relaxed) != 0 ? Spec::Current() : nullptr) {
		// Made current when the speculative translation is committed (an earlier segment's guest memory writes
		// before it, the open segment's after its work).
		if (spec->open_journal_set.Intersects(vaddr, size)) return Spec::Refuse("memory the processor writes");
		if (m_memory_tracker.IsRegionCpuModified(vaddr, size) || spec->JournalIntersects(vaddr, size))
			spec->NoteCurrent(vaddr, size);
		return;
	}
	const auto id     = FindBuffer(vaddr, size);
	auto&      buffer = m_slot_buffers[id];
	TouchBuffer(buffer);
	(void)SynchronizeBuffer(buffer, vaddr, size, false, false);
}

// KYTY_ARGS_UPLOAD (bufferCache.h). ObtainBuffer reads a small range the guest wrote and no GPU work did from a copy in
// the shader upload ring and leaves its pages CPU-modified. For indirect draw arguments that state can last until the
// next load when nothing else uploads their pages: the GPU thread reads them through the ring every frame, and a weave worker
// refuses every draw whose arguments lie on CPU-modified pages (TableDraw's obtain), some hundreds a frame given back
// to the GPU thread. Uploaded here into their buffer, as TableDraw's index preparation does, the pages are clean again
// until the guest writes them. 0: today's path. Not under KYTY_SPECULATE (its own reads decide).
void BufferCache::EnsureArgsContents(uint64_t vaddr, uint64_t size) {
	if (m_args_switch->load(std::memory_order_relaxed) == 0) return;
	if (::kyty_local_speculate_mode.load(std::memory_order_relaxed) != 0) return;
	if (size == 0 || size > CACHING_PAGESIZE || !m_memory_tracker.IsRegionCpuModified(vaddr, size) ||
	    m_memory_tracker.IsRegionGpuModified(vaddr, size))
		return;
	LiveCounters::Add(LiveCounters::ArgsUploads);
	EnsureBufferContents(vaddr, size);
}

void BufferCache::SynchronizeAtTurn(uint64_t vaddr, uint64_t size) {
	// (EnsureBufferContents' mode-0 body is a read's, and the weave runs only while KYTY_SPECULATE is 0. The range's
	// buffer is the one the worker found, as the strand's registration test proved before its actions.)
	EnsureBufferContents(vaddr, size);
}

void BufferCache::EnsureTexelContents(uint64_t vaddr, uint64_t size) {
	EXIT_IF(Spec::Current() != nullptr);
	// (As ObtainBuffer's for a texel buffer read.)
	DrainGuestReadback(vaddr, size, false, false);
	const auto id     = FindBuffer(vaddr, size);
	auto&      buffer = m_slot_buffers[id];
	TouchBuffer(buffer);
	(void)SynchronizeBuffer(buffer, vaddr, size, false, true);
}

// KYTY_SPECULATE_TEXEL_SYNC (live speculate_texel_sync, on by default under KYTY_SPECULATE=4): ObtainBuffer's texel
// buffers over GPU-written images.
static bool TexelSync() {
	static auto& on = LiveSwitch::Find("speculate_texel_sync", [] {
		const char* value = std::getenv("KYTY_SPECULATE_TEXEL_SYNC");
		return value != nullptr ? std::atoll(value) : ModeToggle::Default("speculate_texel_sync");
	}());
	return on.load(std::memory_order_relaxed) != 0;
}

StreamBuffer& BufferCache::GetShaderUploadBuffer() noexcept {
	if (const auto* spec = Spec::Current(); spec != nullptr && spec->shader_upload != nullptr) return *spec->shader_upload;
	return kyty_local_stream_upload_mode.load(std::memory_order_relaxed) != 0 ? m_host_shader_upload
	                                                                        : StreamRing();
}

// (mem-22, memoria-ahorro.h) Un anillo, hecho la primera vez que se pide.
StreamBuffer& BufferCache::LazyRing(std::atomic<StreamBuffer*>& live, std::unique_ptr<StreamBuffer>& owner, MemoryUsage usage,
                                    uint64_t size, const char* name) {
	if (auto* ring = live.load(std::memory_order_acquire); ring != nullptr) [[likely]] return *ring;
	std::lock_guard lock(m_lazy_mutex);
	if (!owner) {
		owner = std::make_unique<StreamBuffer>(m_graphics, m_scheduler, usage, size);
		live.store(owner.get(), std::memory_order_release);
		std::printf("[mem-22] %s: %llu MiB en %s\n", name, static_cast<unsigned long long>(size >> 20u),
		            owner->IsInVideoMemory() ? "video" : "RAM");
		std::fflush(stdout);
	}
	return *owner;
}

StreamBuffer& BufferCache::SmallStreamRing() {
	return LazyRing(m_stream_small_live, m_stream_small, MemoryUsage::Stream, MemoriaAhorro::FlujoBytes(),
	                "anillo de flujo pequeno (indices del emulador)");
}

StreamBuffer& BufferCache::StreamRing() {
	return LazyRing(m_stream_live, m_stream_buffer, MemoryUsage::Stream, 64 * MiB, "anillo de flujo de siempre");
}

StreamBuffer& BufferCache::CopyRing() {
	const uint64_t size = MemoriaAhorro::CopiaBytes();
	return LazyRing(m_device_live, m_device_buffer, MemoryUsage::DeviceLocal, size != 0 ? size : 128 * MiB, "bufer de copias entre formatos");
}

std::pair<StreamBuffer*, uint64_t> BufferCache::CopyHostIndices(const void* data, uint64_t size, uint64_t alignment) {
	if (MemoriaAhorro::FlujoPequeno(size, MemoriaAhorro::FlujoBytes())) {
		auto& ring = SmallStreamRing();
		// (Lleno de trabajo que la GPU aun no hizo: no se espera, al de siempre.)
		if (const auto offset = ring.TryCopy(data, size, alignment)) return {&ring, *offset};
	}
	auto& ring = StreamRing();
	return {&ring, ring.Copy(data, size, alignment)};
}

BufferCache::FixedVideo BufferCache::FixedVideoBytes() const {
	FixedVideo out;
	const auto add = [&](const StreamBuffer* ring) {
		if (ring != nullptr && ring->IsInVideoMemory()) out.rings += ring->Size();
	};
	for (const auto* ring: {&m_staging_buffer, &m_host_shader_upload, &m_table_upload, &m_staging_device, &m_download_buffer}) add(ring);
	for (const auto* live: {&m_stream_live, &m_stream_small_live, &m_device_live}) add(live->load(std::memory_order_acquire));
	for (const auto& table: m_bda_tables) out.bda += table->Size();
	out.game = m_total_used_memory;
	return out;
}

StreamBuffer& BufferCache::GetTableUploadBuffer() noexcept {
	if (const auto* spec = Spec::Current(); spec != nullptr && spec->table_upload != nullptr) return *spec->table_upload;
	return m_table_upload;
}

// ObtainBuffer for a speculative translation (speculation-state.h), out of line so the normal path keeps main's body.
std::pair<Buffer*, uint64_t> BufferCache::ObtainBufferSpec(Spec::State& spec, uint64_t vaddr, uint64_t size,
                                                           bool is_written, bool is_texel_buffer) {
	// As ObtainBuffer: a small range the guest wrote, read from a copy in the (speculation's) ring, as no GPU work wrote
	// it (speculation-state.h) and with no guest memory write of the speculation pending over it.
	if (!is_written && size <= CACHING_PAGESIZE && !IsRegionGpuModified(vaddr, size) &&
	    m_memory_tracker.IsRegionCpuModified(vaddr, size) && !spec.JournalIntersects(vaddr, size)) {
		auto&      upload    = GetShaderUploadBuffer();
		const auto alignment = std::max<uint64_t>(
		    m_graphics.physical_device_properties.limits.minUniformBufferOffsetAlignment, 4);
		auto [mapped, offset] = upload.Map(size, alignment, false);
		if (mapped != nullptr && Libs::LibKernel::Memory::TryReadBackingToHost(vaddr, mapped, size)) {
			upload.Commit();
			spec.NoteCleanRead(vaddr, size);
			return {&upload, offset};
		}
	}
	// The registered buffer over the range, which its commit obtains again before the work (a range it reads made
	// current, one it writes made GPU-owned).
	const BufferId owner_id = LoadOwner(m_page_table.Find(vaddr >> PageTable::kPageBits)); // (one read: LoadOwner)
	const auto*    owner    = &owner_id; // (its later use names the buffer found here, not a re-read)
	auto*          buffer   = owner_id ? m_slot_buffers.try_get(owner_id) : nullptr;
	if (buffer == nullptr || buffer->is_deleted || !buffer->IsInBounds(vaddr, size)) {
		// spec_pending_buffers: a table V#'s range (the caller allows it) left to the commit, which obtains it in order,
		// unless what refuses a found buffer below refuses it too (its processor's writes over it; a texel range over a
		// GPU-written image).
		if (Spec::t_pending_ok && !(is_texel_buffer && m_texture_cache.HasGpuWrittenImageOverlap(vaddr, size)) &&
		    !spec.open_journal_set.Intersects(vaddr, size) && !(is_written && spec.open_copy_sources.Intersects(vaddr, size))) {
			Spec::t_pending_hit = true;
			// spec_buffer_ahead (under KYTY_SPECULATE=4): posted at first sight as well, for ServeAhead to
			// register at the next commit's start (no joins; one overlapping a buffer is skipped and left to the commit, as
			// before).
			if (BufferAhead() >= 2) PostAhead(vaddr, size);
			if (is_written) spec.NoteWritten(vaddr, size);
			return {nullptr, 0};
		}
		// spec_ring_index (under KYTY_SPECULATE=4 only): an index range no buffer holds yet, served from the speculation's
		// ring as the small range above is, and posted ahead for the GPU thread to register (an area change: ~220 index
		// lookup holes in one frame, each cutting a segment).
		if (kyty_local_speculate_mode.load(std::memory_order_relaxed) == 4 && !is_written && !is_texel_buffer &&
		    t_ahead_site == 3 && size <= (uint64_t {4} << 20u) &&
		    !IsRegionGpuModified(vaddr, size) && m_memory_tracker.IsRegionCpuModified(vaddr, size) &&
		    !spec.JournalIntersects(vaddr, size) && !spec.WrittenIntersects(vaddr, size)) {
			auto&      upload    = GetShaderUploadBuffer();
			const auto alignment = std::max<uint64_t>(
			    m_graphics.physical_device_properties.limits.minUniformBufferOffsetAlignment, 4);
			auto [mapped, offset] = upload.Map(size, alignment, false);
			if (mapped != nullptr && Libs::LibKernel::Memory::TryReadBackingToHost(vaddr, mapped, size)) {
				upload.Commit();
				spec.NoteCleanRead(vaddr, size);
				PostAhead(vaddr, size);
				return {&upload, offset};
			}
		}
		PostAhead(vaddr, size);
		return Spec::Refuse("buffer lookup"), std::pair<Buffer*, uint64_t> {nullptr, 0};
	}
	// A texel buffer over an image GPU work wrote: the normal path copies the image in at the draw. Its commit does that
	// before its work (KYTY_SPECULATE_TEXEL_SYNC) when its work does not use the image itself, nor writes the buffer;
	// else the draw is a hole. (Storage and target images over memory the game reads as texel buffers: 160-360 such
	// holes a frame in the slow-mode boots, ~0.4 ms of the GPU thread and as many segments, 2 Nov.)
	if (is_texel_buffer && m_texture_cache.HasGpuWrittenImageOverlap(vaddr, size)) {
		if (is_written || !TexelSync() || m_texture_cache.SpeculationUsesGpuWrittenImage(vaddr, size))
			return Spec::Refuse("buffer lookup"), std::pair<Buffer*, uint64_t> {nullptr, 0};
		spec.NoteTexelSync(vaddr, size);
	}
	// (An earlier segment's guest memory writes are made before its work, the open segment's after it, and its copies
	// read their sources then.)
	if (spec.open_journal_set.Intersects(vaddr, size) || (is_written && spec.open_copy_sources.Intersects(vaddr, size)))
		return Spec::Refuse("memory the processor writes"), std::pair<Buffer*, uint64_t> {nullptr, 0};
	if (is_written) spec.NoteWritten(vaddr, size);
	else if (m_memory_tracker.IsRegionCpuModified(vaddr, size) || spec.JournalIntersects(vaddr, size))
		spec.NoteCurrent(vaddr, size);
	if (spec.touched_buffers.empty() || spec.touched_buffers.back() != *owner) spec.touched_buffers.push_back(*owner);
	if (!Spec::t_no_range) {
		spec.NoteBufferRange(vaddr, size); // (spec_reloc_refs: the caller records it)
		// (A buffer reference the commit cannot relocate: not a V# (patched by its entry), not the table path's index
		// buffer or draw arguments (recorded as relocatable packets).)
		if (Spec::t_reloc_scope == 0) spec.NoteUnrel(vaddr, size);
	}
	return {buffer, buffer->Offset(vaddr)};
}

std::pair<Buffer*, uint64_t> BufferCache::ObtainBuffer(uint64_t vaddr, uint64_t size,
                                                       bool is_written, bool is_texel_buffer,
                                                       BufferId id) {
	// (A speculative translation's form out of line, behind a plain global: KYTY_SPECULATE unset, main's body.)
	if (::kyty_local_speculate_mode.load(std::memory_order_relaxed) != 0) [[unlikely]] {
		if (auto* spec = Spec::Current()) return ObtainBufferSpec(*spec, vaddr, size, is_written, is_texel_buffer);
	}
	DrainGuestReadback(vaddr, size, !is_written && !is_texel_buffer, is_written);
	if (LiveTrace::WriteTicks())
		LiveTrace::Event(LiveTrace::BufferUse, vaddr, size | (is_written ? uint64_t {1} << 63u : 0));
	auto& command = m_scheduler.Current();
	if (command.IsInvalid() || !GuestRange {vaddr, size}.Valid()) {
		EXIT("BufferCache: buffer request requires a recording command buffer\n");
	}
	if (!is_written && size <= CACHING_PAGESIZE &&
	    !m_memory_tracker.IsRegionGpuModified(vaddr, size) &&
	    m_memory_tracker.IsRegionCpuModified(vaddr, size)) {
		auto& upload = GetShaderUploadBuffer();
		const auto alignment = std::max<uint64_t>(
		    m_graphics.physical_device_properties.limits.minUniformBufferOffsetAlignment, 4);
		auto [mapped, offset] = upload.Map(size, alignment, false);
		if (mapped != nullptr && Libs::LibKernel::Memory::TryReadBackingToHost(vaddr, mapped, size)) {
			upload.Commit();
			return {&upload, offset};
		}
	}

	// A range written again with nothing changed since (m_write_memo): no lookup, synchronization or range Add. (The
	// light-loop chains write the same few shared blocks in every dispatch: ~2100 of ~3200 shader-written ranges a frame
	// at Latria were repeats, each a page-table lookup, a coverage query and a range Add; ~57% of them hit, Stonefang
	// standing 9.11 -> 8.91 ms render in the same process.)
	// S299 (KYTY_SELF_SERVE) guard 3: while serves are armed, the write's recording bracketed in its regions (raised,
	// sequentially consistent and fenced, before the memo's test; lowered after the Add).
	struct Recording {
		std::array<std::atomic<uint64_t>, SelfServeRegions>& counts;
		uint64_t                                             first = 0, n = 0;
		Recording(std::array<std::atomic<uint64_t>, SelfServeRegions>& c, bool on, uint64_t address, uint64_t size): counts(c) {
			if (!on || size == 0) return;
			first = address / TRACKER_REGION_SIZE;
			n     = std::min<uint64_t>((address + size - 1) / TRACKER_REGION_SIZE - first + 1, SelfServeRegions);
			for (uint64_t k = 0; k < n; ++k)
				counts[(first + k) % SelfServeRegions].fetch_add((uint64_t {1} << 32u) | 1u, std::memory_order_seq_cst);
			std::atomic_thread_fence(std::memory_order_seq_cst);
		}
		~Recording() {
			for (uint64_t k = 0; k < n; ++k) counts[(first + k) % SelfServeRegions].fetch_sub(1, std::memory_order_release);
		}
	} recording(m_gpu_writes_recording, is_written && PageManager::SelfServeArmed(), vaddr, size);
	auto& memo = m_write_memo[((vaddr >> 4u) ^ (size * 0x9e3779b97f4a7c15ull >> 40u)) % m_write_memo.size()];
	if (is_written && memo.vaddr == vaddr && memo.size == size && memo.texel == is_texel_buffer &&
	    memo.registration == RegistrationEpoch() && memo.coverage == m_gpu_coverage_epoch &&
	    memo.gives == SelfServeGivesOver(vaddr, size)) {
		if (auto* buffer = m_slot_buffers.try_get(memo.id); buffer != nullptr && !buffer->is_deleted && buffer->IsInBounds(vaddr, size)) {
			TouchBuffer(*buffer);
			InvalidateCopyFeedback(vaddr, size);
			NoteGpuWrite(vaddr, size);
			if (m_snap_on) [[unlikely]] NoteResultWrite(vaddr, size, *buffer);
			Spec::NoteGpuWrite(vaddr, size);
			// (No change-ring mark for the weave: the range stayed GPU-written since the write below that made this memo
			// and marked it, since every give-back moves m_gpu_coverage_epoch, so no worker's read of it could pass.)
			LiveCounters::AddGranule(vaddr, LiveCounters::GGpuWrites, 1);
			LiveCounters::AddGranule(vaddr, LiveCounters::GGpuWriteBytes, size);
			return {buffer, buffer->Offset(vaddr)};
		}
	}

	auto* buffer = m_slot_buffers.try_get(id);
	if (buffer == nullptr || buffer->is_deleted || !buffer->IsInBounds(vaddr, size)) {
		id     = FindBuffer(vaddr, size);
		buffer = &m_slot_buffers[id];
	}
	TouchBuffer(*buffer);
	(void)SynchronizeBuffer(*buffer, vaddr, size, is_written, is_texel_buffer);
	if (is_written) {
		// (Not Buffer::written_serial: the write's pages were synchronized above, none of them is a CPU-dirty page an
		// upload prologue copies later.)
		InvalidateCopyFeedback(vaddr, size);
		// (KYTY_SELF_SERVE: the serves posted by now retired before this write's bytes go in; see SelfServed.)
		DrainSelfServed(/*marks=*/false);
		{
			const std::unique_lock lock(m_gpu_modified_mutex);
			m_gpu_modified_ranges.Add(vaddr, size);
		}
		NoteGpuWrite(vaddr, size);
		if (m_snap_on) [[unlikely]] NoteResultWrite(vaddr, size, *buffer);
		Spec::NoteGpuWrite(vaddr, size);
		// (While workers run: the scout's change ring marks the range GPU-written, which the weave's open tests a
		// parcel's pages against; the tickets' test passes over the mark.)
		if (Weave::Active() && Scout::Running()) Scout::NoteGpuMark(vaddr, size);
		LiveCounters::AddGranule(vaddr, LiveCounters::GGpuWrites, 1);
		LiveCounters::AddGranule(vaddr, LiveCounters::GGpuWriteBytes, size);
		memo = {vaddr, size, RegistrationEpoch(), m_gpu_coverage_epoch, id, is_texel_buffer,
		        SelfServeGivesOver(vaddr, size)};
	}
	return {buffer, buffer->Offset(vaddr)};
}

std::pair<Buffer*, uint64_t> BufferCache::ObtainBufferForImage(uint64_t vaddr, uint64_t size, bool* refillable) {
	using Clock = std::chrono::steady_clock;
	Clock::time_point marks[4] {Clock::now()};
	const char*       path = "staging";
	SlowLog::Scope    slow([&](double ms) {
        const auto at = [&](int i) {
            return marks[i] == Clock::time_point {}
		               ? 0.0
		               : std::chrono::duration<double, std::milli>(marks[i] - marks[0]).count();
        };
        std::printf("SLOW ObtainBufferForImage %.1f ms addr=0x%llx size=0x%llx path=%s drain=%.1f gpu_check=%.1f "
		               "map=%.1f\n",
		               ms, static_cast<unsigned long long>(vaddr), static_cast<unsigned long long>(size), path,
		               at(1), at(2), at(3));
    }, SlowLog::HitchThreshold());
	DrainGuestReadback(vaddr, size);
	marks[1] = Clock::now();
	if (!GuestRange {vaddr, size}.Valid()) {
		EXIT("BufferCache: invalid image source\n");
	}
	const BufferId owner_snapshot = LoadOwner(m_page_table.Find(vaddr >> PageTable::kPageBits)); // (one read: LoadOwner)
	const auto*    owner          = owner_snapshot ? &owner_snapshot : nullptr;
	if (owner != nullptr && *owner) {
		auto& buffer = m_slot_buffers[*owner];
		if (buffer.IsInBounds(vaddr, size)) {
			path = "buffer";
			ApplyImageProtects();
			TouchBuffer(buffer);
			(void)SynchronizeBuffer(buffer, vaddr, size, false, false);
			return {&buffer, buffer.Offset(vaddr)};
		}
	}
	if (IsRegionGpuModified(vaddr, size)) {
		path = "gpu";
		ApplyImageProtects();
		return ObtainBuffer(vaddr, size, false, false);
	}
	// More than the whole staging ring holds (a texture over a streamed pool expanded to 1.35 GB while
	// playing in Boletaria, and the upload exited): a buffer over the range, which SynchronizeBuffer
	// fills a staging-sized piece at a time (a temporary buffer past that) and only where memory is mapped.
	if (size > m_staging_buffer.Size()) {
		path = "large";
		m_staging_buffer.NoteBypass(size);
		ApplyImageProtects();
		return ObtainBuffer(vaddr, size, false, false);
	}
	marks[2] = Clock::now();

	auto [staging, stage_offset] = m_staging_buffer.Map(size, 16);
	marks[3] = Clock::now();
	// KYTY_ASYNC_UPLOAD=2: the upload worker fills the staging copy too (the image upload only
	// records GPU work on it, and every submission waits for the copies pushed before it).
	if (staging != nullptr && kyty_local_async_upload_mode.load(std::memory_order_relaxed) >= 2 &&
	    m_staging_buffer.IsCoherent()) {
		if (!PushImageStagingCopies(staging, vaddr, size)) path = "sparse";
		AsyncUpload::Get().Kick();
		LiveCounters::Add(LiveCounters::AsyncImageBytes, size);
		m_staging_buffer.Commit();
		if (refillable != nullptr) *refillable = true;
		return {&m_staging_buffer, stage_offset};
	}
	const char* prt_failure = "not-attempted";
	ApplyImageProtects();
	if (staging == nullptr || (!Libs::LibKernel::Memory::TryReadBacking(vaddr, staging, size) &&
	                           !Libs::LibKernel::Memory::TryReadPrtBacking(vaddr, staging, size, &prt_failure))) {
		EXIT("BufferCache: failed to read mapped guest image backing: "
		     "address=0x%016" PRIx64 " size=0x%016" PRIx64
		     " staging=%p staging_capacity=0x%016" PRIx64 " mapped=%u prt_failure=%s\n",
		     vaddr, size, static_cast<void*>(staging), m_staging_buffer.Size(),
		     m_resources != nullptr && m_resources->IsMapped(vaddr, size), prt_failure);
	}
	m_staging_buffer.Commit();
	return {&m_staging_buffer, stage_offset};
}

void BufferCache::ApplyImageProtects() {
	for (const auto& range: m_image_protects) m_image_protect_manager->SyncProtection(range.address, range.size);
	m_image_protects.clear();
}

void BufferCache::QueueImageProtects(std::span<const StagingPiece> copied, bool whole_image) {
	if (m_image_protects.empty()) return;
	const auto page = whole_image ? m_image_protect_manager->GetPageSize() : 1;
	for (const auto& range: m_image_protects) {
		const bool read_whole = std::ranges::any_of(copied, [&](const StagingPiece& piece) {
			return range.address >= piece.vaddr / page * page &&
			       range.address + range.size <= (piece.vaddr + piece.size + page - 1) / page * page;
		});
		if (!read_whole) {
			m_image_protect_manager->SyncProtection(range.address, range.size);
			continue;
		}
		// (The page manager's protection of the pages as their watchers are then: the count of this one may be gone.)
		AsyncUpload::Get().PushProtection(
		    [](void* manager, uint64_t address, uint64_t bytes) {
			    static_cast<PageManager*>(manager)->SyncProtection(address, bytes);
		    },
		    m_image_protect_manager, range.address, range.size, range.address, range.size,
		    // (KYTY_SPEC_UPLOAD_PIPE: adjacent ones as one; it reads each page's watchers when it runs.)
		    [](void* manager, uint64_t address, uint64_t bytes, uint64_t) {
			    static_cast<PageManager*>(manager)->SyncProtection(address, bytes);
		    });
	}
	m_image_protects.clear();
}

bool BufferCache::PushImageStagingCopies(uint8_t* staging, uint64_t vaddr, uint64_t size) {
	const StagingPiece whole {vaddr, size, 0};
	QueueImageProtects({&whole, 1}, true);
	if (const auto* source = Libs::LibKernel::Memory::TryGetBackingPointer(vaddr, size)) {
		PushUploadCopy(staging, source, size, vaddr);
		return true;
	}
	if (Libs::LibKernel::Memory::TryGetBackingPieces(vaddr, size, m_backing_pieces)) {
		// Large images usually span several guest mappings.
		uint64_t offset = 0;
		for (const auto& [piece, bytes]: m_backing_pieces) {
			PushUploadCopy(staging + offset, piece, bytes, vaddr + offset);
			offset += bytes;
		}
		return true;
	}
	// Partly unmapped (a texture pool with released layers): the worker reads the mapped
	// parts; the render thread copied hundreds of MiB here synchronously before.
	AsyncUpload::Get().PushCall(ReadMappedOrZeroCall, reinterpret_cast<void*>(vaddr),
	                            reinterpret_cast<uint64_t>(staging), size, vaddr, size, AsyncUpload::Worker::JobKind::Read);
	return false;
}

bool BufferCache::RefillImageStaging(const Buffer& ring, uint64_t offset, uint64_t vaddr, uint64_t size) {
	// ObtainBufferForImage's staging path, in its order: not over a cached buffer holding the range or GPU-written pages.
	if (&ring != &m_staging_buffer || !GuestRange {vaddr, size}.Valid() || offset > ring.Size() ||
	    size > ring.Size() - offset || kyty_local_async_upload_mode.load(std::memory_order_relaxed) < 2 ||
	    !ring.IsCoherent())
		return false;
	DrainGuestReadback(vaddr, size);
	if (const BufferId owner = LoadOwner(m_page_table.Find(vaddr >> PageTable::kPageBits)); // (one read: LoadOwner)
	    owner && m_slot_buffers[owner].IsInBounds(vaddr, size))
		return false;
	if (IsRegionGpuModified(vaddr, size)) return false;
	(void)PushImageStagingCopies(ring.Mapped().data() + offset, vaddr, size);
	AsyncUpload::Get().Kick();
	LiveCounters::Add(LiveCounters::AsyncImageBytes, size);
	return true;
}

std::pair<Buffer*, uint64_t> BufferCache::StageImagePieces(const std::vector<StagingPiece>& pieces,
                                                           uint64_t total, const char** why) {
	static std::atomic<uint32_t> reports {0};
	const auto refuse = [&](const char* reason, uint64_t vaddr, uint64_t size, const Buffer* owner) {
		if (why != nullptr) *why = reason;
		if (reports.fetch_add(1, std::memory_order_relaxed) < 32)
			std::printf("StageImagePieces refused (%s): piece 0x%llx size 0x%llx, owner 0x%llx size 0x%llx\n", reason,
			            static_cast<unsigned long long>(vaddr), static_cast<unsigned long long>(size),
			            static_cast<unsigned long long>(owner != nullptr ? owner->CpuAddress() : 0),
			            static_cast<unsigned long long>(owner != nullptr ? owner->Size() : 0));
		return std::pair<Buffer*, uint64_t> {nullptr, 0};
	};
	for (const auto& piece: pieces) {
		if (!GuestRange {piece.vaddr, piece.size}.Valid() || piece.offset > total ||
		    piece.size > total - piece.offset) {
			EXIT("BufferCache: invalid image staging piece\n");
		}
		DrainGuestReadback(piece.vaddr, piece.size);
		// (A cached buffer over a piece holds no newer bytes than guest memory where none of them is GPU-written: the
		// buffer only takes CPU writes from it. Pieces in one refused before, and the whole image was uploaded: the
		// shadow-map pool at 4-2, inside a buffer over a texture pool, 320 MiB at every layer the game streamed.)
		if (IsRegionGpuModified(piece.vaddr, piece.size)) {
			// (One read: LoadOwner.)
			const BufferId owner_snapshot = LoadOwner(m_page_table.Find(piece.vaddr >> PageTable::kPageBits));
			const auto*    owner          = owner_snapshot ? &owner_snapshot : nullptr;
			return refuse("gpu", piece.vaddr, piece.size, owner != nullptr && *owner ? &m_slot_buffers[*owner] : nullptr);
		}
	}
	auto [staging, stage_offset] = m_staging_buffer.Map(total, 16);
	if (staging == nullptr) {
		return refuse("map", 0, total, nullptr);
	}
	const bool async = kyty_local_async_upload_mode.load(std::memory_order_relaxed) >= 2 &&
	                   m_staging_buffer.IsCoherent();
	// (Parts of the image: a deferred protection goes ahead of the worker's copies only of pages one of them reads whole.)
	if (async) {
		QueueImageProtects(pieces, false);
	} else {
		ApplyImageProtects();
	}
	bool queued = false;
	for (const auto& piece: pieces) {
		auto* target = staging + piece.offset;
		if (async) {
			if (const auto* source = Libs::LibKernel::Memory::TryGetBackingPointer(piece.vaddr, piece.size)) {
				PushUploadCopy(target, source, piece.size, piece.vaddr);
				queued = true;
				continue;
			}
			if (Libs::LibKernel::Memory::TryGetBackingPieces(piece.vaddr, piece.size, m_backing_pieces)) {
				uint64_t offset = 0;
				for (const auto& [source, bytes]: m_backing_pieces) {
					PushUploadCopy(target + offset, source, bytes, piece.vaddr + offset);
					offset += bytes;
				}
				queued = true;
				continue;
			}
		}
		// Part of the span is unmapped (a streamed texture pool layer the game released): those
		// pages read as zeros, the rest as they are. The unmapped pages are marked dirty again
		// when memory is mapped there (TextureCache::MapMemory).
		if (async) {
			AsyncUpload::Get().PushCall(ReadMappedOrZeroCall, reinterpret_cast<void*>(piece.vaddr),
			                            reinterpret_cast<uint64_t>(target), piece.size, piece.vaddr, piece.size,
			                            AsyncUpload::Worker::JobKind::Read);
			queued = true;
			continue;
		}
		ReadMappedOrZeroCall(reinterpret_cast<void*>(piece.vaddr), reinterpret_cast<uint64_t>(target),
		                     piece.size);
	}
	if (queued) {
		AsyncUpload::Get().Kick();
		LiveCounters::Add(LiveCounters::AsyncImageBytes, total);
	}
	m_staging_buffer.Commit();
	return {&m_staging_buffer, stage_offset};
}

void BufferCache::FillBuffer(uint64_t vaddr, uint64_t size, uint32_t value, bool is_gds) {
	if ((vaddr & 3u) != 0 || size == 0 || (size & 3u) != 0 || size > UINT64_MAX - vaddr) {
		EXIT("BufferCache: fill range must be dword aligned\n");
	}
	if (is_gds) {
		if (vaddr > m_gds_buffer.Size() || size > m_gds_buffer.Size() - vaddr) {
			EXIT("BufferCache: GDS fill range is out of bounds\n");
		}
		m_gds_buffer.Fill(vaddr, size, value);
		return;
	}
	if (vaddr == 0) {
		EXIT("BufferCache: invalid fill memory address\n");
	}
	(void)m_texture_cache.ClearMeta(vaddr, value);
	if (!IsRegionGpuModified(vaddr, size)) {
		// Access the guest mapping so write faults invalidate cached buffers and images.
		Spec::NoteHostWrite(vaddr, size);
		auto* destination = reinterpret_cast<uint32_t*>(vaddr);
		std::fill(destination, destination + size / sizeof(uint32_t), value);
		if (Scout::Running()) Scout::NoteHostWrite(vaddr, size);
		return;
	}

	// spec_copy_image_refuse: a speculation's GPU fill over image memory, as its GPU copy below (behind the plain global:
	// mode 0, no thread-local read).
	if (::kyty_local_speculate_mode.load(std::memory_order_relaxed) != 0 && Spec::Current() != nullptr &&
	    Spec::CopyImageRefuseOn() && m_texture_cache.HasTrackedDataOverlap(vaddr, size)) {
		LiveCounters::Add(LiveCounters::SpecFillIntoImageN);
		return Spec::Refuse("GPU fill over an image");
	}
	m_texture_cache.InvalidateMemoryFromGPU(vaddr, size, "fill");
	const auto id          = FindBuffer(vaddr, size);
	auto [dst, dst_offset] = ObtainBuffer(vaddr, size, true, true, id);
	EXIT_IF(dst == nullptr);
	dst->Fill(dst_offset, size, value);
}

void BufferCache::CopyBuffer(uint64_t dst_vaddr, uint64_t src_vaddr, uint64_t size, bool dst_gds,
                             bool src_gds) {
	const bool dst_memory = !dst_gds;
	const bool src_memory = !src_gds;
	if ((dst_memory && dst_vaddr == 0) || (src_memory && src_vaddr == 0) || size == 0 ||
	    ((dst_gds || src_gds) && ((dst_vaddr | src_vaddr | size) & 3u) != 0) ||
	    size > UINT64_MAX - dst_vaddr || size > UINT64_MAX - src_vaddr || (dst_gds && src_gds) ||
	    (dst_gds && (dst_vaddr > m_gds_buffer.Size() || size > m_gds_buffer.Size() - dst_vaddr)) ||
	    (src_gds && (src_vaddr > m_gds_buffer.Size() || size > m_gds_buffer.Size() - src_vaddr))) {
		EXIT("BufferCache: invalid copy range, src=0x%016" PRIx64 " dst=0x%016" PRIx64
		     " size=0x%016" PRIx64 " src_gds=%d dst_gds=%d\n",
		     src_vaddr, dst_vaddr, size, static_cast<int>(src_gds), static_cast<int>(dst_gds));
	}
	auto* const spec = Spec::Current();
	if (src_memory && dst_memory && !IsRegionGpuModified(dst_vaddr, size) &&
	    !IsRegionGpuModified(src_vaddr, size) && !m_texture_cache.FindImageFromRange(src_vaddr, size)) {
		if (spec != nullptr) {
			// A speculative translation's copy is made at its commit, in order with its other guest memory writes,
			// between ranges no GPU work wrote (speculation-state.h: work that writes them stops the commit first).
			// spec_copy_image_refuse (Spec::CopyImageRefuseOn): not over image memory. Journaled, it lands in the
			// segment's After, after its own work, which no binding test of the image saw coming (none asks the journal):
			// in order the copy dirties the image first and the binding uploads it. Refused, a dispatch's linear copy
			// (DemonsSouls TryLinearCopy) is a hole, made in order; the work after it, translated with the image clean,
			// stops at its commit (spec_set_cpu_dirty_stop). A DMA_DATA or COPY_DATA packet is no hole (Speculation's
			// IsHole): the speculation ends at it, and the GPU thread translates on from it in order.
			if (Spec::CopyImageRefuseOn()) {
				LiveCounters::Add(LiveCounters::SpecCopyJournaledN);
				if (m_texture_cache.HasTrackedDataOverlap(dst_vaddr, size)) {
					LiveCounters::Add(LiveCounters::SpecCopyIntoImageN);
					return Spec::Refuse("journaled copy over an image");
				}
			}
			spec->NoteCpuCopy(src_vaddr, size);
			spec->NoteCpuCopy(dst_vaddr, size);
			spec->Journal(dst_vaddr, src_vaddr, static_cast<uint32_t>(size), true);
			return;
		}
		CopyGuestMemory(dst_vaddr, src_vaddr, size);
		// (While workers run: the copy this thread made, which the weave compares with the reader's record of it.)
		if (Weave::Active()) Weave::t_copy_done = {.dst = dst_vaddr, .src = src_vaddr, .bytes = size, .path = 1};
		return;
	}
	if (Weave::Active()) Weave::t_copy_done = {.dst = dst_vaddr, .src = src_vaddr, .bytes = size, .path = 2};

	// spec_copy_image_refuse: nor a GPU copy over image memory. A speculation's InvalidateMemoryFromGPU only notes the
	// range, replayed in its segment's Before, after the commit's image checks ("GPU work wrote an image it uses"): an
	// image the segment binds after the copy was recorded without the upload the normal path's binding makes.
	if (spec != nullptr && dst_memory && Spec::CopyImageRefuseOn() && m_texture_cache.HasTrackedDataOverlap(dst_vaddr, size)) {
		LiveCounters::Add(LiveCounters::SpecGpuCopyIntoImageN);
		return Spec::Refuse("GPU copy over an image");
	}
	auto& command = m_scheduler.Current();
	if (dst_memory) {
		m_texture_cache.InvalidateMemoryFromGPU(dst_vaddr, size, "copy");
	}
	const auto src_id      = src_memory ? FindBuffer(src_vaddr, size) : BufferId {};
	const auto dst_id      = dst_memory ? FindBuffer(dst_vaddr, size) : BufferId {};
	auto [src, src_offset] = src_memory ? ObtainBuffer(src_vaddr, size, false, true, src_id)
	                                    : std::pair {&m_gds_buffer, src_vaddr};
	auto [dst, dst_offset] = dst_memory ? ObtainBuffer(dst_vaddr, size, true, true, dst_id)
	                                    : std::pair {&m_gds_buffer, dst_vaddr};
	if (spec != nullptr && spec->refused != nullptr) return; // (a buffer it would register)
	EXIT_IF(src == nullptr || dst == nullptr);
	if (src == dst && src_offset < dst_offset + size && dst_offset < src_offset + size) {
		EXIT("BufferCache: resolved Vulkan copy ranges overlap\n");
	}
	dst->CopyInRun(command, *src, src_offset, dst_offset, size);
}

// Copies from this size on compare their pages on helper threads too (ParallelPages): below it, waking them costs about
// what they would take off this thread.
static constexpr uint64_t ParallelCompareBytes = uint64_t {2} << 20u;
static constexpr uint64_t ParallelComparePages = 64; // (a chunk: 256 KiB)

// An in-order copy's bytes that change: the upload jobs pending over them (work recorded before the copy, whose bytes the
// upload worker has not taken yet) are done first, so that work reads the bytes from before the copy, as it does on the
// PS5; as a label's write waits for them (WriteGuestMemory). Only the runs written: a page the copy leaves as it was is
// the same for those jobs either way. (Found by CarpetHead reading mode 4's commit against the in-order path, PR #349's
// "known, not fixed": at 1-1 such jobs were pending, ~70 us a frame of waits when drained over the whole destination.)
// Live switch copy_drain_range (KYTY_COPY_DRAIN_RANGE=0: not waited for). (A function of its own: CopyGuestMemory keeps
// its shape, and with it its PGO profile.)
static void DrainCopyDestination(uint64_t vaddr, uint64_t size) {
	static auto& drain = LiveSwitch::Find("copy_drain_range", 1);
	if (drain.load(std::memory_order_relaxed) != 0) AsyncUpload::DrainRange(vaddr, size);
}

// KYTY_SPEC_LABEL_KNOWN_WRITER: CopyGuestMemory's keep-protection write for the GPU thread's other writes into watched
// pages (a commit's labels, WRITE_DATA and end-of-pipe labels, a linear copy's CPU-dirty runs), which faulted: the write
// window released the memory tracker's watch, and the next upload of the covering buffer armed it again (~36 pairs a
// frame on the GPU thread in play). Exact, as the fault would have it: the images over the range invalidated first
// (TextureCache::InvalidateMemory: pending downloads released, CPU aliases invalidated), the pages CPU-dirty
// (MarkRegionAsCpuDirtyKeepProtection: the epoch, the dirty clock and the BDA mark move as ChangeState moves them; only
// the written pages, where the window took up to 16), the bytes in the backing view (the guest's view shows them: the
// same memory; fresh granules marked written there, TryWrite*Backing; an offload's range given back first). The watch
// stays: the guest CPU's next write to the pages faults and drops it as for any dirty page, and the next upload finds
// them protected already. Not taken, the caller's write as before: no watcher on the range (it does not fault); a write
// guard on a page (its protection is not the page manager's); a read watcher (GPU-written bytes to read back first, an
// offload's hold, a read guard); a view a partial unmap is mapping again; GPU-modified pages (only this thread marks
// them, so a range found unmodified stays so until the write); no single backing mapping for the range.
bool BufferCache::WriteGuestKnownWriter(uint64_t vaddr, const void* data, uint64_t size, bool source_in_guest) {
	static auto& on = LiveSwitch::Find("spec_label_known_writer", ModeToggle::Default("spec_label_known_writer"));
	if (on.load(std::memory_order_relaxed) == 0 || !GuestGpu::IsGpuThread() || m_resources == nullptr || data == nullptr ||
	    size == 0 || !GuestRange {vaddr, size}.Valid())
		return false;
	uint64_t first = 0, end = 0;
	if (!m_resources->WatchedSpan(vaddr, size, &first, &end) || WriteGuard::GuardedBacking(vaddr, size) != nullptr ||
	    Libs::LibKernel::Memory::ReadFaults(vaddr, size) || Libs::LibKernel::Memory::InRemapWindow(vaddr) ||
	    Libs::LibKernel::Memory::InRemapWindow(vaddr + size - 1) || m_memory_tracker.IsRegionGpuModified(vaddr, size))
		return false;
	// (A source in guest memory read here, its faults served outside the backing write: GuardedWrite's order.)
	if (source_in_guest) {
		thread_local std::vector<uint8_t> bytes;
		bytes.resize(size);
		std::memcpy(bytes.data(), data, size);
		data = bytes.data();
	}
	// (As the write fault would: the images over the pages first.)
	m_texture_cache.InvalidateMemory(vaddr, size);
	if (!m_memory_tracker.MarkRegionAsCpuDirtyKeepProtection(vaddr, size)) return false;
	// (Not GPU-modified: no data writer writes these pages, so the CPU-owned writer first, as WriteGuardedBacking.)
	return Libs::LibKernel::Memory::TryWriteCpuBacking(vaddr, data, size) ||
	       Libs::LibKernel::Memory::TryWriteBacking(vaddr, data, size);
}

void BufferCache::CopyGuestMemory(uint64_t dst_vaddr, uint64_t src_vaddr, uint64_t size) {
	// The game's linear copies mostly rewrite what the destination already holds (95% of the bytes in the fixed
	// scene): only the destination pages whose bytes differ are written, so the others stay clean (no upload of their
	// bytes to the GPU again). A run of them with a write-protected page (uploaded since it was last written) is marked
	// CPU-dirty with its protection kept and written through the backing view: no write fault a page (~190 a frame at
	// 1-1) and no protection change, here or when it is uploaded again (the game rewrites these pages every frame).
	uint64_t   run = 0, run_end = 0;
	const auto write = [&] {
		if (run_end == run) return;
		const auto  address = dst_vaddr + run, bytes = run_end - run;
		const auto* from    = reinterpret_cast<const void*>(src_vaddr + run);
		DrainCopyDestination(address, bytes);
		// (Only what changes is a write a speculation may have read: Spec::HostWriteParts. The pages were read above.)
		Spec::HostWriteParts parts;
		parts.Find(address, from, bytes);
		if (!m_memory_tracker.IsRegionFullyCpuModified(address, bytes)) {
			// (As the write faults would: the images over the pages first.)
			m_texture_cache.InvalidateMemory(address, bytes);
			// (The pages are not GPU-modified, CopyBuffer checked: no GPU result is written back there.)
			if (m_memory_tracker.MarkRegionAsCpuDirtyKeepProtection(address, bytes) &&
			    (Libs::LibKernel::Memory::TryWriteCpuBacking(address, from, bytes) ||
			     Libs::LibKernel::Memory::TryWriteBacking(address, from, bytes))) {
				parts.Note();
				// (A linear copy's write, so noted: the weave's ring test passes over it for a parcel that read through
				// the copy.)
				if (Scout::Running()) Scout::NoteHostWrite(address, bytes, false, /*copy=*/true);
				return;
			}
			// (Memory the backing view does not hold: written through the guest's view, unprotected first.)
			InvalidateMemory(address, bytes);
		} else if (WriteGuestKnownWriter(address, from, bytes)) {
			// (KYTY_SPEC_LABEL_KNOWN_WRITER: CPU-dirty pages still watched, written the way above since their upload, are
			// written the same way again, their epoch moved by the mark: no write fault releasing the watch.)
			parts.Note();
			if (Scout::Running()) Scout::NoteHostWrite(address, bytes);
			return;
		}
		// (Pages CPU-dirty already change no state: their epoch moves, a copy of their bytes taken meanwhile is
		// stale. A linear copy is a dispatch, no point the observation epoch moves at.)
		m_memory_tracker.NoteHostWrite(address, bytes);
		std::memcpy(reinterpret_cast<void*>(address), from, bytes);
		parts.Note();
		if (Scout::Running()) Scout::NoteHostWrite(address, bytes, false, /*copy=*/true);
	};
	// Which destination pages differ: compared on helper threads too when the copy is large (the 4 MiB copy the culling
	// chain makes every frame, on the frame's critical path: 0.39 ms on this thread alone, 0.24 ms shared at Latria).
	const auto page_of = [&](uint64_t at) { return (dst_vaddr + at) / TRACKER_PAGE_SIZE - dst_vaddr / TRACKER_PAGE_SIZE; };
	thread_local std::vector<uint8_t> differs;
	// (Helpers only over pages no read faults on: a helper's fault waits for this thread's
	// readback, which waits for the helpers. CopyBuffer left out GPU-modified memory, so these are
	// the pages the texture and file offloads hold; this thread compares such a copy alone, its own
	// faults are served here. Only this thread adds holds.)
	const bool parallel = size >= ParallelCompareBytes &&
	                      !Libs::LibKernel::Memory::ReadFaults(dst_vaddr, size) &&
	                      !Libs::LibKernel::Memory::ReadFaults(src_vaddr, size);
	if (parallel) {
		struct Compare {
			uint64_t dst, src, size;
			uint8_t* differs;
		} compare {dst_vaddr, src_vaddr, size, nullptr};
		differs.assign(page_of(size - 1) + 1, 0);
		compare.differs = differs.data();
		const ParallelPages::Job pages = [](void* context, uint64_t first, uint64_t last) {
			const auto& job = *static_cast<const Compare*>(context);
			for (auto page = first; page < last; ++page) {
				const auto begin = page == 0 ? 0 : (job.dst / TRACKER_PAGE_SIZE + page) * TRACKER_PAGE_SIZE - job.dst;
				const auto end   = std::min((job.dst / TRACKER_PAGE_SIZE + page + 1) * TRACKER_PAGE_SIZE - job.dst, job.size);
				job.differs[page] = std::memcmp(reinterpret_cast<const void*>(job.dst + begin),
				                                reinterpret_cast<const void*>(job.src + begin), end - begin) != 0;
			}
		};
		ParallelPages::For(differs.size(), ParallelComparePages, pages, &compare);
	}
	for (uint64_t at = 0; at < size;) {
		const auto bytes = std::min(TRACKER_PAGE_SIZE - (dst_vaddr + at) % TRACKER_PAGE_SIZE, size - at);
		if (parallel ? differs[page_of(at)] != 0
		             : std::memcmp(reinterpret_cast<const void*>(dst_vaddr + at),
		                           reinterpret_cast<const void*>(src_vaddr + at), bytes) != 0) {
			if (at != run_end) {
				write();
				run = at;
			}
			run_end = at + bytes;
		}
		at += bytes;
	}
	write();
}

// (The guarded write's own fault path, TouchForWrite, marked the pages it found clean CPU-dirty, which moved their
// epochs; pages CPU-dirty already change no state: their epochs move here, as CopyGuestMemory's NoteHostWrite.)
void BufferCache::NoteGuardedCopyWrite(uint64_t vaddr, uint64_t size) {
	m_memory_tracker.NoteHostWrite(vaddr, size);
}

bool BufferCache::IsRegionRegistered(uint64_t vaddr, uint64_t size) {
	if (!GuestRange {vaddr, size}.Valid()) {
		EXIT("BufferCache: invalid registered-region query\n");
	}
	// A short range asks the page table: buffers cover whole caching pages (CreateBuffer aligns them, a split cuts at
	// mapping bounds) and registration fills their pages. (The map's search was 0.5% of the GPU thread at the 1-1
	// ramparts: every guest readback asks.)
	if (const auto first = vaddr >> PageTable::kPageBits, last = (vaddr + size - 1) >> PageTable::kPageBits;
	    last - first < 4) {
		for (auto page = first; page <= last; ++page)
			if (LoadOwner(m_page_table.Find(page))) return true; // (one read: LoadOwner)
		return false;
	}
	// Cached buffers are ordered and non-overlapping. The last buffer beginning before the query
	// end is therefore the only possible intersection.
	const auto candidate = m_buffers.lower_bound(vaddr + size);
	if (candidate == m_buffers.begin()) {
		return false;
	}
	const auto& [address, id] = *std::prev(candidate);
	return address + m_slot_buffers[id].Size() > vaddr;
}

bool BufferCache::IsRegionGpuModified(uint64_t vaddr, uint64_t size) {
	// (A speculative translation's own writes count.)
	const auto* spec = Spec::Current();
	return m_memory_tracker.IsRegionGpuModified(vaddr, size) || (spec != nullptr && spec->WrittenIntersects(vaddr, size));
}

bool BufferCache::HasGpuDirtyBytes(uint64_t vaddr, uint64_t size) {
	// (Another thread's question, a speculation's: under the lock the GPU thread changes them under.)
	if (!GuestGpu::IsGpuThread()) {
		const std::shared_lock lock(m_gpu_modified_mutex);
		return m_gpu_modified_ranges.Intersects(vaddr, size);
	}
	return m_gpu_modified_ranges.Intersects(vaddr, size);
}

bool BufferCache::IsRegionCpuModified(uint64_t vaddr, uint64_t size) {
	// (Not a range a speculative translation's commit makes current. Behind a plain global: KYTY_SPECULATE unset, no
	// thread-local read.)
	const auto* spec = ::kyty_local_speculate_mode.load(std::memory_order_relaxed) != 0 ? Spec::Current() : nullptr;
	return m_memory_tracker.IsRegionCpuModified(vaddr, size) && (spec == nullptr || !spec->current_set.Contains(vaddr, size));
}

// Per flip, whatever the memory use: the CPU-written buffers no binding used for StaleTime go (at most MaxRetirements a
// flip); with the video memory in use at the critical level or over it, after PressureTime and up to PressureRetirements
// (only then: ten seconds also retire what a turned camera left behind, re-registered when seen again at Latria).
// Idleness is counted in time, not flips: the 1800 flips it was are 2 minutes at an 8 GB laptop's 14 fps, where
// a 5-minute 1-1 tour left 0.5 GB of such buffers idle while the video memory in use went past the budget (8.0 GB of
// 7.25). Same exe, the 1800-flip rule against this, twice each: 14.8/17.3 -> 23.5/23.9 fps, render 45 -> 38.6 ms, frames
// over 100 ms 137/137 -> 25/21, region syncs 3650 -> 1900 a frame, buffers 2.9 -> 2.1 GB, bda_fault_pages 3.3/4.6 ->
// 3.0/2.0. At high frame rates the StaleTicks flips can come first. Never one used in the last MinTicks flips (a long
// frame is no idle time). The video memory in use is read every 30 flips.
// The collector below waits for a frame without BDA shaders, which this game never has, so every buffer it ever
// registered stayed; those inside the BDA shaders' unbounded read windows had their CPU-written pages uploaded and
// write-protected again at every BDA preparation (the game reuses that memory every frame). At 1-1, three rounds of the
// user's route (12 minutes): 3.8K -> 11.5K buffers, region syncs 1.4K -> 2.5K a frame, uploads 22 -> 32 MB a frame,
// 60.5 -> 48 fps; with this, ~5K buffers and 63 -> 60 fps. Passed over: GPU-owned bytes (their download is the
// collector's) and buffers BDA shaders read with no buffer registered (Buffer::bda_read: those reads touch no LRU
// entry, and one after the buffer went would read zeros once) - none faulted back over that route (bda_fault_pages ~0).
void BufferCache::RetireStaleBuffers(uint64_t tick) {
	constexpr auto     StaleTime           = std::chrono::seconds(30);
	constexpr auto     PressureTime        = std::chrono::seconds(10);
	constexpr size_t   MaxRetirements      = 64;
	constexpr size_t   PressureRetirements = 256;
	constexpr uint64_t MinTicks            = 120;
	constexpr uint64_t StaleTicks          = 1800;
	m_tick_clock.Begin(tick);
	if (tick % 30 == 0) {
		uint64_t video = 0, budget = 0;
		m_retire_pressure = m_graphics.QueryLocalVideoMemory(&video, &budget) && video >= m_critical_gc_memory;
	}
	if (tick <= MinTicks) return;
	const bool     pressure = m_retire_pressure;
	const uint64_t last     = m_tick_clock.Before(tick, pressure ? PressureTime : StaleTime);
	// (Never later than the StaleTicks rule it replaced: at 120 fps, 1800 flips are 15 s.)
	const uint64_t below = std::min(std::max(last, tick > StaleTicks ? tick - StaleTicks : 0), tick - MinTicks);
	const size_t   limit = pressure ? PressureRetirements : MaxRetirements;
	thread_local std::vector<BufferId> stale, kept;
	stale.clear();
	kept.clear();
	m_lru_cache.ForEachItemBelow(below, [&](BufferId id) {
		const auto& buffer = m_slot_buffers[id];
		if (buffer.is_deleted) return false;
		if (buffer.bda_read || m_memory_tracker.IsRegionGpuModified(buffer.CpuAddress(), buffer.Size()))
			kept.push_back(id);
		else
			stale.push_back(id);
		return stale.size() == limit;
	});
	// (The ones passed over go to the back of the list: the next flips' walks do not cross them again. Not a use: their
	// used_tick stays.)
	for (const auto id: kept) m_lru_cache.Touch(m_slot_buffers[id].lru_id, m_gc_tick);
	if (stale.empty()) return;
	for (const auto id: stale) {
		auto& buffer = m_slot_buffers[id];
		m_memory_tracker.UntrackMemory(buffer.CpuAddress(), buffer.Size());
		DeleteBuffer(id);
	}
	LiveCounters::Add(LiveCounters::GcBufferDeletes, stale.size());
}

void BufferCache::EraseRetired() {
	std::erase_if(m_retired, [&](const auto& retired) {
		if (!Spec::PacketsPassed(retired.second)) return false;
		// (A weave worker inside a draw may have found it before it was unregistered: kept until that draw ends.)
		if (Weave::Active() && Weave::HoldsSlot(Weave::Slot::Buffer, retired.first.index)) return false;
		// (A defragmentation move's new buffer destroyed before its pass ended: the pass frees the moved allocation, or,
		// ending on the worker thread, Defragment once it ended. Defragment.)
		for (const auto& move: m_defrag_moves) {
			if (move.destination != retired.first) continue;
			auto& buffer = m_slot_buffers[retired.first];
			if (m_defrag_ending.valid() && buffer.Allocation() != nullptr) m_defrag_free_later.push_back(buffer.Allocation());
			buffer.ReleaseAllocation();
		}
		m_slot_buffers.erase(retired.first);
		return true;
	});
}

bool BufferCache::MoveSpilledBufferBack() {
	// What a buffer moved back leaves of the budget: VMA's largest new block and the next frames' allocations. (A game
	// buffer in system memory is read over the bus every frame: 28 fps where there were 60 on a 16 GB GPU, until a
	// restart.)
	constexpr uint64_t Headroom = uint64_t {256} << 20u;
	// In use: read through the page table (bda_read: those reads leave no trace in the LRU), or bound in the last 600
	// flips (the texture collector's staleness).
	constexpr uint64_t InUseTicks = 600;
	if (m_spilled.empty()) {
		m_spilled_room = 0;
		return false;
	}
	const uint64_t room   = m_graphics.GetVideoMemoryRoom();
	uint64_t       needed = 0;
	BufferId       id {};
	bool           fits   = false;
	for (const auto spilled: m_spilled) {
		const auto& buffer = m_slot_buffers[spilled];
		if (!buffer.bda_read && m_lru_cache.TickOf(buffer.lru_id) + InUseTicks < m_gc_tick) continue;
		needed += buffer.Size();
		if (!fits && buffer.Size() + Headroom <= room) {
			id   = spilled;
			fits = true;
		}
	}
	// The room the ones in use need, which the texture collector makes (SpilledRoom).
	m_spilled_room = needed != 0 ? needed + Headroom : 0;
	// (On the command buffer being recorded, outside a speculation.)
	if (!fits || !m_scheduler.Active() || m_scheduler.Current().IsInvalid() || Spec::Current() != nullptr) {
		return false;
	}
	const auto begin    = m_slot_buffers[id].CpuAddress();
	const auto size     = m_slot_buffers[id].Size();
	const auto moved_id = m_slot_buffers.insert(m_graphics, m_scheduler, MemoryUsage::DeviceLocal, begin,
	                                            AllFlags | vk::BufferUsageFlagBits::eShaderDeviceAddress, size);
	if (m_slot_buffers[moved_id].IsInSystemMemory()) {
		m_slot_buffers.erase(moved_id);
		return false;
	}
	// SplitUnmappedBuffers' steps with one piece (the stream score kept: the same range): the copy, the old buffer out,
	// the new one in.
	auto&       moved  = m_slot_buffers[moved_id];
	const auto& source = m_slot_buffers[id];
	moved.bda_read     = source.bda_read;
	moved.IncreaseStreamScore(source.StreamScore());
	SetVulkanObjectNameF(m_graphics.device, moved.Handle(), "Kyty.GameBuffer[guest=0x{:016x} size=0x{:x}]", begin,
	                     size);
	moved.CopyFrom(m_scheduler.Current(), source, 0, 0, size);
	NoteGpuWrite(begin, size);
	DeleteBuffer(id);
	Register(moved_id);
	m_spilled_room = needed > size ? needed - size + Headroom : 0;
	std::printf("Vulkan: a GPU buffer is back in video memory (%llu bytes)\n", static_cast<unsigned long long>(size));
	return true;
}

// After the game frees memory its buffers go, and the blocks of the game buffers' pool stay as full as the buffers left
// in them: video memory nobody uses between them (1-1 after two world trips on an 8 GB GPU: 764 of 1,616 MiB free, 13 of
// 27 blocks 50-90% free). VMA's passes move buffers out of the emptiest blocks: a new buffer at a move's destination
// (holding the moved allocation, which points there once the pass ends), the bytes copied on the GPU, the old one out and
// the new one in (MoveSpilledBufferBack's steps). Once every old buffer of a pass is destroyed (the GPU done with it), a
// worker thread ends the pass: VMA frees their memory then and the blocks left empty (a driver call each, up to 18 ms on
// the GPU thread).
void BufferCache::Defragment(uint64_t tick) {
	constexpr uint64_t MinFree = uint64_t {256} << 20u, PassBytes = uint64_t {32} << 20u;
	const auto         pool    = m_graphics.game_buffer_pool;
	// (vram-huecos, local/defrag-gate.h) Con bloques fijos (KYTY_VRAM_HUECOS, vma.cpp): la puerta por bloque y FAST de 32.
	const uint64_t     block   = m_graphics.game_buffer_pool_block;
	auto*              allocator = m_graphics.allocator;
	if (pool == nullptr) return;
	// (mem-22) Por pasos (local/defrag-gate.h). (Sin el hilo que suelta los buferes, uno borrado con la pasada a medias se
	// llevaria una asignacion que VMA aun tiene en ella: entonces, de una vez.)
	const bool pasos = DefragGate::PorPasos() && kyty_local_buffer_reclaim_mode.load(std::memory_order_relaxed) != 0;
	if (pasos) {
		DefragGate::Fotograma(m_defrag_ritmo,
		                      std::chrono::duration_cast<std::chrono::nanoseconds>(std::chrono::steady_clock::now().time_since_epoch()).count(),
		                      LiveCounters::Value(LiveCounters::BufferRegistrations), m_defrag_propios);
		m_defrag_propios = 0;
	}
	if (m_defrag == nullptr && tick < m_defrag_next_check) return;
	if (m_defrag_ending.valid()) {
		if (m_defrag_ending.wait_for(std::chrono::seconds(0)) != std::future_status::ready) return;
		const auto result = m_defrag_ending.get();
		// (Moved allocations of new buffers destroyed while the pass ended: EraseRetired.)
		// (mem-22: en el hilo que suelta los buferes; una que vacia un bloque es un vkFreeMemory.)
		for (auto* allocation: m_defrag_free_later) {
			if (pasos) ReclaimRawBuffer(allocator, nullptr, allocation);
			else vmaFreeMemory(allocator, allocation);
		}
		m_defrag_free_later.clear();
		m_defrag_moves.clear();
		ReleaseBufferFrees();
		if (result != VK_INCOMPLETE) EndDefragmentation();
		return;
	}
	const auto start = std::chrono::steady_clock::now();
	struct Timed {
		BufferCache*                          cache;
		std::chrono::steady_clock::time_point start;
		bool                                  on    = false;
		double                                aviso = 4.0;
		uint32_t                              moves = 0, ignored = 0;
		double                                begin_ms = 0;
		~Timed() {
			if (!on) return;
			const double ms = std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - start).count();
			cache->m_defrag_ms += ms;
			cache->m_defrag_max_ms = std::max(cache->m_defrag_max_ms, ms);
			if (ms >= aviso)
				std::printf("Game buffers compacting: a flip's pass took %.2f ms (%u moves, %u ignored; VMA's pass begin %.2f "
				            "ms)\n",
				            ms, moves, ignored, begin_ms);
		}
	} timed {this, start};
	if (pasos) timed.aviso = 1.0;
	const bool a_medias = m_defrag_pass_open && m_defrag_cursor < m_defrag_pass.moveCount;
	if (m_defrag_pass_open && !a_medias) {
		for (const auto& move: m_defrag_moves)
			if (move.source && m_slot_buffers.is_allocated(move.source)) return; // (one the GPU may still read)
		// (A new buffer destroyed since: its memory and the moved allocation go with the pass. EraseRetired.)
		for (uint32_t i = 0; i < m_defrag_pass.moveCount; ++i)
			if (m_defrag_moves[i].destination && !m_slot_buffers.is_allocated(m_defrag_moves[i].destination))
				m_defrag_pass.pMoves[i].operation = VMA_DEFRAGMENTATION_MOVE_OPERATION_DESTROY;
		m_defrag_pass_open = false;
		m_defrag_ending    = std::async(std::launch::async, [allocator, context = m_defrag, pass = &m_defrag_pass] {
            return vmaEndDefragmentationPass(allocator, context, pass);
        });
		return;
	}
	if (m_defrag == nullptr && !a_medias) {
		m_defrag_next_check = tick + 120;
		VmaStatistics statistics {};
		vmaGetPoolStatistics(allocator, pool, &statistics);
		const uint64_t free = statistics.blockBytes - statistics.allocationBytes;
		// (More than after the last compaction: the rest it could not move.)
		if (block == 0 ? free < MinFree + m_defrag_free_after : !DefragGate::ShouldStart(m_defrag_gate, free, block)) return;
		VmaDefragmentationInfo info {};
		// (vram-huecos) FAST solo mueve de los ultimos bloques a los primeros (lo que vacia bloques); BALANCED busca ademas
		// dentro de cada bloque: "a flip's pass took 4.24 ms (34 moves; VMA's pass begin 3.99 ms)" en el log
		// 20261221-125542-559, el tiron de 4 ms en el hilo de render.
		info.flags                 = block != 0 ? VMA_DEFRAGMENTATION_FLAG_ALGORITHM_FAST_BIT : VMA_DEFRAGMENTATION_FLAG_ALGORITHM_BALANCED_BIT;
		info.pool                  = pool;
		info.maxBytesPerPass       = block != 0 ? DefragGate::PassBytes : PassBytes;
		info.maxAllocationsPerPass = block != 0 ? DefragGate::PassAllocations : 64;
		if (vmaBeginDefragmentation(allocator, &info, &m_defrag) != VK_SUCCESS) {
			m_defrag = nullptr;
			return;
		}
	}
	// (On the command buffer being recorded, outside a speculation: MoveSpilledBufferBack.)
	if (!m_scheduler.Active() || m_scheduler.Current().IsInvalid() || Spec::Current() != nullptr) return;
	uint32_t tope = UINT32_MAX;
	if (pasos) {
		const bool justo = m_defrag_ritmo.sequia + 1 >= DefragGate::EsperaUrgente &&
		                   m_graphics.GetVideoMemoryRoom() < DefragGate::SitioJusto;
		tope = DefragGate::Movimientos(m_defrag_ritmo, a_medias, justo);
		if (tope == 0) {
			if (!a_medias || !DefragGate::Abandona(m_defrag_ritmo)) return;
			// (Demasiado tiempo sin un fotograma bueno: la pasada termina con lo hecho, y lo que retiene se suelta.)
			for (; m_defrag_cursor < m_defrag_pass.moveCount; ++m_defrag_cursor) {
				m_defrag_pass.pMoves[m_defrag_cursor].operation = VMA_DEFRAGMENTATION_MOVE_OPERATION_IGNORE;
				m_defrag_ignored++;
			}
			return;
		}
	}
	timed.on = true;
	if (!a_medias) {
		// (The allocations of buffers erased before it stay till its end: their free on the reclaimer's thread waits.)
		if (!HoldBufferFrees()) {
			timed.on = false;
			return;
		}
		const auto begun = vmaBeginDefragmentationPass(allocator, m_defrag, &m_defrag_pass);
		timed.begin_ms   = std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - start).count();
		if (begun != VK_INCOMPLETE) {
			ReleaseBufferFrees();
			EndDefragmentation();
			return;
		}
		m_defrag_passes++;
		m_defrag_moves.assign(m_defrag_pass.moveCount, {});
		m_defrag_cursor    = 0;
		m_defrag_pass_open = true;
	}
	uint64_t   movidos = 0;
	const auto gastado = [&start] {
		return std::chrono::duration_cast<std::chrono::nanoseconds>(std::chrono::steady_clock::now() - start).count();
	};
	for (uint32_t& i = m_defrag_cursor; i < m_defrag_pass.moveCount; ++i) {
		auto&             move = m_defrag_pass.pMoves[i];
		VmaAllocationInfo info {};
		vmaGetAllocationInfo(allocator, move.srcAllocation, &info);
		const int64_t     antes = pasos ? gastado() : 0;
		if (pasos && DefragGate::PasoLleno(timed.moves, movidos, info.size, antes, tope)) break;
		const auto key = reinterpret_cast<uint64_t>(info.pUserData);
		const auto id  = BufferId {static_cast<uint32_t>(key >> 32u), static_cast<uint32_t>(key)};
		auto*      old = key != 0 ? m_slot_buffers.try_get(id) : nullptr;
		if (old == nullptr || old->Allocation() != move.srcAllocation) {
			move.operation = VMA_DEFRAGMENTATION_MOVE_OPERATION_IGNORE;
			timed.ignored++;
			m_defrag_ignored++;
			continue;
		}
		if (old->is_deleted) {
			// (Deleted, waiting for the GPU: the pass frees its memory, after it is destroyed. Destroyed first, it freed an
			// allocation the pass holds.)
			move.operation = VMA_DEFRAGMENTATION_MOVE_OPERATION_DESTROY;
			old->ReleaseAllocation();
			m_defrag_moves[i] = {id, {}};
			continue;
		}
		const auto begin    = old->CpuAddress();
		const auto size     = old->Size();
		// (mem-22) Con una lectura del juego pendiente en el, moverlo esperaria a que termine: se queda donde esta.
		if (pasos && GuestReadbackOver(begin, size)) {
			move.operation = VMA_DEFRAGMENTATION_MOVE_OPERATION_IGNORE;
			timed.ignored++;
			m_defrag_ignored++;
			continue;
		}
		const auto moved_id = m_slot_buffers.insert(m_graphics, m_scheduler, begin,
		                                            AllFlags | vk::BufferUsageFlagBits::eShaderDeviceAddress, size,
		                                            move.dstTmpAllocation);
		auto&       moved  = m_slot_buffers[moved_id];
		auto&       source = m_slot_buffers[id];
		moved.AdoptAllocation(move.srcAllocation);
		moved.bda_read = source.bda_read;
		moved.IncreaseStreamScore(source.StreamScore());
		SetVulkanObjectNameF(m_graphics.device, moved.Handle(), "Kyty.GameBuffer[guest=0x{:016x} size=0x{:x}]", begin,
		                     size);
		moved.CopyFrom(m_scheduler.Current(), source, 0, 0, size);
		NoteGpuWrite(begin, size);
		// (Its memory is the pass's now: destroyed, it leaves it.)
		source.ReleaseAllocation();
		DeleteBuffer(id);
		Register(moved_id);
		m_defrag_moves[i] = {id, moved_id};
		timed.moves++;
		if (pasos) {
			movidos += info.size;
			m_defrag_propios += 2;
			m_defrag_move_max_ms = std::max(m_defrag_move_max_ms, static_cast<double>(gastado() - antes) / 1e6);
		}
	}
}

void BufferCache::EndDefragmentation() {
	if (m_defrag == nullptr) return;
	VmaDefragmentationStats stats {};
	vmaEndDefragmentation(m_graphics.allocator, m_defrag, &stats);
	m_defrag = nullptr;
	VmaStatistics statistics {};
	vmaGetPoolStatistics(m_graphics.allocator, m_graphics.game_buffer_pool, &statistics);
	m_defrag_free_after = statistics.blockBytes - statistics.allocationBytes;
	DefragGate::Finished(m_defrag_gate, m_defrag_free_after, stats.deviceMemoryBlocksFreed, stats.bytesFreed); // (vram-huecos)
	std::printf("Game buffers compacted: %u moved (%llu MiB, %u ignored), %u blocks freed (%llu MiB); %llu MiB of %llu MiB "
	            "free; %u passes, %.1f ms (at most %.2f in a flip, %.2f a move; %llu flips put off)\n",
	            stats.allocationsMoved, static_cast<unsigned long long>(stats.bytesMoved >> 20u), m_defrag_ignored,
	            stats.deviceMemoryBlocksFreed, static_cast<unsigned long long>(stats.bytesFreed >> 20u),
	            static_cast<unsigned long long>(m_defrag_free_after >> 20u),
	            static_cast<unsigned long long>(statistics.blockBytes >> 20u), m_defrag_passes, m_defrag_ms, m_defrag_max_ms,
	            m_defrag_move_max_ms, static_cast<unsigned long long>(m_defrag_ritmo.aplazados));
	m_defrag_passes = m_defrag_ignored = 0;
	m_defrag_move_max_ms = 0;
	m_defrag_ritmo.aplazados = 0;
	m_defrag_ms = m_defrag_max_ms = 0;
}

void BufferCache::RunGarbageCollector(bool collect) {
	DrainSelfServed(); // (KYTY_SELF_SERVE: ranges and pages agree for the debug build's ValidateGpuDirtyOwnership below)
	EraseRetired();
	const auto tick = m_gc_tick++;
	if (m_hot_mode != 0 || m_hot_switch->load(std::memory_order_relaxed) != 0) [[unlikely]]
		HotFrame(static_cast<uint32_t>(tick)); // (KYTY_HOT_CONSTANTS)
	RetireStaleBuffers(tick);
	// The game buffers in system memory are looked at every 60 flips, collection or not (this game's frames all read
	// guest memory through device addresses). At the end of a submission its command buffer still records
	// (EndSubmission, before the flush).
	if (tick % 60 == 0) (void)MoveSpilledBufferBack();
	Defragment(tick);
	// (ram-duenos) Cada 10 s, la foto de los rangos del juego que tienen bufer (dos copias: RAM y VRAM) para la linea
	// [ram-desglose] "por dueno": direcciones y tamanos de la tabla, sin leer memoria del juego.
	if (RamDuenos::Encendido()) {
		static std::chrono::steady_clock::time_point ultima {};
		if (const auto ahora = std::chrono::steady_clock::now(); ahora - ultima >= std::chrono::seconds(10)) {
			ultima = ahora;
			static std::vector<RamDuenos::Rango> duenos;
			duenos.clear();
			m_slot_buffers.ForEach([&](BufferId /*id*/, const Buffer& buffer) {
				if (buffer.is_deleted.load(std::memory_order_relaxed) || buffer.CpuAddress() == 0 || buffer.Size() == 0) return;
				duenos.push_back({buffer.CpuAddress(), buffer.CpuAddress() + buffer.Size(), RamDuenos::Bufer});
			});
			RamDuenos::PublicarBuferes(duenos);
		}
	}
	if (!collect) {
		return;
	}
	if (m_graphics.CanReportMemoryUsage()) {
		m_total_used_memory = m_graphics.GetDeviceMemoryUsage();
	}
	if (m_total_used_memory < m_trigger_gc_memory) {
		return;
	}
	// Most collection checks do no work. Only a real collection can enumerate
	// pending dirty bytes or retire their owner, so only that path needs a drain.
	DrainGuestReadback();

	const bool     aggressive = m_total_used_memory >= m_critical_gc_memory;
	const uint64_t age        = std::min<uint64_t>(aggressive ? 80 : 160, tick);
	const size_t   limit      = aggressive ? 64 : 32;

	std::vector<BufferId> dirty_buffers;
	std::vector<DownloadCopy> copies;
	size_t                    retire_count = 0;
	m_lru_cache.ForEachItemBelow(tick - age, [&](BufferId id) {
		auto& buffer = m_slot_buffers[id];
		EXIT_IF(buffer.is_deleted);
		// (Not while game threads' serves are armed: one may give pages back during this walk, and the ranges hold their
		// bytes until the next retire, so the two directions disagree for a moment. KYTY_SELF_SERVE, the debug build's.)
		if (!PageManager::SelfServeArmed())
			m_memory_tracker.ValidateGpuDirtyOwnership(m_gpu_modified_ranges, buffer.CpuAddress(), buffer.Size(),
			                                           "garbage collection");
		const bool dirty = m_memory_tracker.IsRegionGpuModified(buffer.CpuAddress(), buffer.Size());
		if (dirty && !aggressive) {
			return false;
		}
		if (dirty) {
			m_memory_tracker.ForEachDownloadRange<false>(
			    buffer.CpuAddress(), buffer.Size(),
			    [&](uint64_t dirty_address, uint64_t dirty_size) noexcept {
				    m_memory_tracker.ValidateGpuDirtyPages(m_gpu_modified_ranges, dirty_address,
				                                           dirty_size, "garbage collection");
			    },
			    [&](uint64_t dirty_address, uint64_t dirty_size) noexcept {
				    m_gpu_modified_ranges.ForEachIntersection(
				        dirty_address, dirty_size, [&](RangeSet::Range range) {
					    copies.push_back({&buffer, range.address - buffer.CpuAddress(),
					                      range.address, range.size});
				        });
				});
			dirty_buffers.push_back(id);
		} else {
			m_memory_tracker.UntrackMemory(buffer.CpuAddress(), buffer.Size());
			DeleteBuffer(id);
		}
		return ++retire_count == limit;
	});
	LiveCounters::Add(LiveCounters::GcBufferDeletes, retire_count);
	if (dirty_buffers.empty()) {
		return;
	}

	// (KYTY_SELF_SERVE: a game thread's serve can give all their GPU-owned pages back between the test above and the
	// download's look at the pages: nothing left to download.)
	EXIT_IF(copies.empty() && !PageManager::SelfServeArmed());
	if (!copies.empty()) DownloadBufferMemory(copies);
	// (KYTY_SELF_SERVE: the pages given back first, then the serves retired: one that gave pages back before the unmark
	// posted under the region lock the unmark took after it, and none can give them back after it.)
	for (const auto id: dirty_buffers) {
		const auto& buffer = m_slot_buffers[id];
		m_memory_tracker.UnmarkRegionAsGpuModified(buffer.CpuAddress(), buffer.Size());
	}
	DrainSelfServed(/*marks=*/false);
	for (const auto id: dirty_buffers) {
		auto& buffer = m_slot_buffers[id];
		if (m_memory_tracker.IsRegionGpuModified(buffer.CpuAddress(), buffer.Size()) ||
		    m_gpu_modified_ranges.Intersects(buffer.CpuAddress(), buffer.Size())) {
			EXIT("BufferCache: garbage collection retained GPU ownership\n");
		}
		m_memory_tracker.UntrackMemory(buffer.CpuAddress(), buffer.Size());
		// Freed once the GPU is done with it: a download on the readback queue (KYTY_READBACK_QUEUE)
		// waits only for the last write, not for the reads in flight or the commands recorded so far.
		DeleteBuffer(id);
	}
}

void BufferCache::ProcessFaultBuffer() {
	// This records into FaultManager's own buffer. Its later registration callbacks
	// pass through ChangeRegister, which drains before changing a guest owner.
	m_fault_manager.ProcessFaultBuffer();
}

void BufferCache::MappedRanges(uint64_t vaddr, uint64_t size, RangeSet& out) const {
	if (m_resources != nullptr) m_resources->MappedRanges(vaddr, size, out);
}

void BufferCache::CollectMappedRegisteredRanges(const RangeSet& mapped, uint64_t begin, uint64_t end,
                                                std::vector<RangeSet::Range>& ranges) const {
	ranges.clear();
	auto it = m_buffers.upper_bound(begin);
	if (it != m_buffers.begin()) --it; // (the last buffer starting before `begin` may reach into it)
	for (; it != m_buffers.end() && it->first < end; ++it) {
		const auto first = std::max(it->first, begin), last = std::min(it->first + m_slot_buffers[it->second].Size(), end);
		if (first >= last) continue;
		mapped.ForEachIntersection(first, last - first, [&](RangeSet::Range range) {
			if (!ranges.empty() && ranges.back().address + ranges.back().size == range.address)
				ranges.back().size += range.size;
			else ranges.push_back(range);
		});
	}
}

bool BufferCache::TakeRegistrationSpans(std::vector<GuestRange>& spans) {
	spans.insert(spans.end(), m_registration_spans.begin(), m_registration_spans.end());
	m_registration_spans.clear();
	return !std::exchange(m_registration_spans_lost, false);
}

uint32_t BufferCache::RegisteredOverSince(uint64_t epoch, uint64_t vaddr, uint64_t size) const {
	// (Each epoch after `epoch` is one change, read newest first; a slot holding another epoch is a change the log
	// never held, one made before the weave was enabled.)
	const auto now = m_registration_epoch.load(std::memory_order_relaxed);
	if (epoch > now || now - epoch > RegistrationLog) return 2;
	for (auto at = now; at > epoch; --at) {
		const auto& logged = g_registration_log[at % RegistrationLog];
		if (logged.epoch != at) return 2;
		if (logged.address < vaddr + size && vaddr < logged.address + logged.size) return 1;
	}
	return 0;
}

void BufferCache::SynchronizeRegionRequest(SyncRegionRequest& request) {
	SlowLog::Scope slow([&](double ms) {
		std::printf("SLOW SynchronizeRegionRequest %.1f ms addr=0x%llx size=0x%llx\n", ms,
		            static_cast<unsigned long long>(request.address), static_cast<unsigned long long>(request.size));
	});
	DrainGuestReadback(request.address, request.size, true);
	const auto epoch = m_memory_tracker.CpuModificationEpoch(request.address, request.size);
	// A request lies in one tracker region: registrations elsewhere do not touch its buffers.
	const auto registered = RegionRegistrationEpoch(request.address);
	if (epoch != 0 && request.cpu_epoch == epoch && request.registration_epoch == registered) {
		LiveCounters::Add(LiveCounters::RegionSkips);
		return;
	}
	LiveCounters::Add(LiveCounters::RegionSyncs);
	// KYTY_HOT_CONSTANTS: inside a bounded BDA preparation's scope (HotOpen) hot pages stay dirty (hot-constants.h).
	if (m_hot_scope) [[unlikely]]
		SynchronizeBuffersInRangeHot(request.address, request.size);
	else
		SynchronizeBuffersInRange(request.address, request.size);
	request.cpu_epoch = 0;
	if (epoch != 0 && RegionRegistrationEpoch(request.address) == registered &&
	    m_memory_tracker.CpuModificationEpoch(request.address, request.size) == epoch) {
		request.cpu_epoch = epoch;
		request.registration_epoch = registered;
	}
}

// The index's pieces of a buffer: its range split at tracker region boundaries.
template <typename Fn>
static void ForEachSyncPiece(uint64_t address, uint64_t size, Fn&& fn) {
	const auto end = address + size;
	for (auto start = address; start < end;) {
		const auto finish = std::min(end, (start / TRACKER_REGION_SIZE + 1) * TRACKER_REGION_SIZE);
		fn(start, finish);
		start = finish;
	}
}

// The registration changes into the index, in order; false when one does not fit it (pieces not where they would be:
// the caller rebuilds). Pieces are sorted by address and disjoint, as registered buffers are.
bool BufferCache::ApplySyncChanges() {
	for (const auto& change: m_sync_changes) {
		const auto end = change.address + change.size;
		const auto first = std::lower_bound(m_sync_buffers.begin(), m_sync_buffers.end(), change.address,
		                                    [](const SyncBuffer& piece, uint64_t address) { return piece.start < address; });
		const auto at    = static_cast<size_t>(first - m_sync_buffers.begin());
		if (!change.insert) {
			auto last = at;
			while (last < m_sync_buffers.size() && m_sync_buffers[last].id == change.id && m_sync_buffers[last].start < end)
				++last;
			if (last == at || m_sync_buffers[at].start != change.address || m_sync_buffers[last - 1].end != end) return false;
			m_sync_buffers.erase(m_sync_buffers.begin() + static_cast<ptrdiff_t>(at),
			                     m_sync_buffers.begin() + static_cast<ptrdiff_t>(last));
			m_sync_stamps.erase(m_sync_stamps.begin() + static_cast<ptrdiff_t>(at),
			                    m_sync_stamps.begin() + static_cast<ptrdiff_t>(last));
			continue;
		}
		auto* buffer = m_slot_buffers.try_get(change.id);
		if (buffer == nullptr) continue; // (erased since: its removal follows, and finds nothing either)
		if ((at > 0 && m_sync_buffers[at - 1].end > change.address) ||
		    (at < m_sync_buffers.size() && m_sync_buffers[at].start < end))
			return false;
		size_t count = 0;
		ForEachSyncPiece(change.address, change.size, [&](uint64_t, uint64_t) { ++count; });
		m_sync_buffers.insert(m_sync_buffers.begin() + static_cast<ptrdiff_t>(at), count, SyncBuffer {});
		m_sync_stamps.insert(m_sync_stamps.begin() + static_cast<ptrdiff_t>(at), count, SyncStamp {});
		auto piece = at;
		ForEachSyncPiece(change.address, change.size,
		                 [&](uint64_t start, uint64_t finish) { m_sync_buffers[piece++] = {start, finish, buffer, change.id}; });
	}
	return true;
}

void BufferCache::SynchronizeBuffersInRange(uint64_t vaddr, uint64_t size) {
	DrainGuestReadback(vaddr, size, true);
	if (!m_sync_buffers_valid && !m_sync_changes_lost && ApplySyncChanges()) {
		m_sync_changes.clear();
		m_sync_buffers_valid = true;
	}
	if (!m_sync_buffers_valid) {
		// The pieces of buffers that stayed registered keep their stamps: a stamp is about its own buffer's
		// contents against the CPU epoch of its region, which another buffer's registration does not move.
		std::swap(m_sync_buffers, m_old_sync_buffers);
		std::swap(m_sync_stamps, m_old_sync_stamps);
		m_sync_buffers.clear();
		m_sync_stamps.clear();
		m_sync_buffers.reserve(m_buffers.size());
		size_t old = 0;
		for (const auto& [address, id]: m_buffers) {
			auto& buffer = m_slot_buffers[id];
			const auto end = address + buffer.Size();
			for (auto start = address; start < end;) {
				const auto finish = std::min(end, (start / TRACKER_REGION_SIZE + 1) * TRACKER_REGION_SIZE);
				while (old < m_old_sync_buffers.size() && m_old_sync_buffers[old].start < start) ++old;
				const bool kept = old < m_old_sync_buffers.size() && m_old_sync_buffers[old].start == start &&
				                  m_old_sync_buffers[old].end == finish && m_old_sync_buffers[old].id == id;
				m_sync_buffers.push_back({start, finish, &buffer, id});
				m_sync_stamps.push_back(kept ? m_old_sync_stamps[old] : SyncStamp {});
				start = finish;
			}
		}
		m_sync_buffers_valid = true;
		m_sync_changes.clear();
		m_sync_changes_lost = false;
	}
	const auto end = vaddr + size;

	auto it = std::lower_bound(m_sync_buffers.begin(), m_sync_buffers.end(), vaddr,
	                           [](const SyncBuffer& buffer, uint64_t address) {
		                           return buffer.end <= address;
	                           });
	for (; it != m_sync_buffers.end() && it->start < end; ++it) {
		const auto start  = std::max(it->start, vaddr);
		const auto finish = std::min(it->end, end);
		if (start < finish) {
			SyncStamp* stamp = nullptr;
			uint64_t epoch = 0;
			{
				stamp = &m_sync_stamps[static_cast<size_t>(it - m_sync_buffers.begin())];
				epoch = m_memory_tracker.CpuModificationEpoch(start, finish - start);
				if (epoch != 0 && stamp->epoch == epoch && start >= stamp->begin && finish <= stamp->end) continue;
			}
			(void)SynchronizeBuffer(*it->buffer, start, finish - start, false, false);
			if (stamp != nullptr && epoch != 0 && m_sync_buffers_valid &&
			    m_memory_tracker.CpuModificationEpoch(start, finish - start) == epoch) {
				*stamp = {start, finish, epoch};
			}
		}
	}

}

// KYTY_HOT_CONSTANTS (hot-constants.h): SynchronizeBuffersInRange inside HotOpen's scope, each piece synced by
// SynchronizeBufferHot. Its twin is SynchronizeBuffersInRange: a change there belongs here too.
void BufferCache::SynchronizeBuffersInRangeHot(uint64_t vaddr, uint64_t size) {
	DrainGuestReadback(vaddr, size, true);
	if (!m_sync_buffers_valid && !m_sync_changes_lost && ApplySyncChanges()) {
		m_sync_changes.clear();
		m_sync_buffers_valid = true;
	}
	if (!m_sync_buffers_valid) {
		// The pieces of buffers that stayed registered keep their stamps: a stamp is about its own buffer's
		// contents against the CPU epoch of its region, which another buffer's registration does not move.
		std::swap(m_sync_buffers, m_old_sync_buffers);
		std::swap(m_sync_stamps, m_old_sync_stamps);
		m_sync_buffers.clear();
		m_sync_stamps.clear();
		m_sync_buffers.reserve(m_buffers.size());
		size_t old = 0;
		for (const auto& [address, id]: m_buffers) {
			auto& buffer = m_slot_buffers[id];
			const auto end = address + buffer.Size();
			for (auto start = address; start < end;) {
				const auto finish = std::min(end, (start / TRACKER_REGION_SIZE + 1) * TRACKER_REGION_SIZE);
				while (old < m_old_sync_buffers.size() && m_old_sync_buffers[old].start < start) ++old;
				const bool kept = old < m_old_sync_buffers.size() && m_old_sync_buffers[old].start == start &&
				                  m_old_sync_buffers[old].end == finish && m_old_sync_buffers[old].id == id;
				m_sync_buffers.push_back({start, finish, &buffer, id});
				m_sync_stamps.push_back(kept ? m_old_sync_stamps[old] : SyncStamp {});
				start = finish;
			}
		}
		m_sync_buffers_valid = true;
		m_sync_changes.clear();
		m_sync_changes_lost = false;
	}
	const auto end = vaddr + size;

	auto it = std::lower_bound(m_sync_buffers.begin(), m_sync_buffers.end(), vaddr,
	                           [](const SyncBuffer& buffer, uint64_t address) {
		                           return buffer.end <= address;
	                           });
	for (; it != m_sync_buffers.end() && it->start < end; ++it) {
		const auto start  = std::max(it->start, vaddr);
		const auto finish = std::min(it->end, end);
		if (start < finish) {
			SyncStamp* stamp = nullptr;
			uint64_t epoch = 0;
			{
				stamp = &m_sync_stamps[static_cast<size_t>(it - m_sync_buffers.begin())];
				epoch = m_memory_tracker.CpuModificationEpoch(start, finish - start);
				if (epoch != 0 && stamp->epoch == epoch && start >= stamp->begin && finish <= stamp->end) continue;
			}
			SynchronizeBufferHot(*it->buffer, start, finish - start);
			if (stamp != nullptr && epoch != 0 && m_sync_buffers_valid &&
			    m_memory_tracker.CpuModificationEpoch(start, finish - start) == epoch) {
				*stamp = {start, finish, epoch};
			}
		}
	}
}

bool BufferCache::HotOpenSlow(std::span<const GuestRange> ranges) {
	if (HotMode() == 0) return false;
	const auto back = [this](uint64_t base) { HotGiveBack(base); };
	m_hot.Faults(back);
	m_hot.Heads(ranges, back);
	if (m_hot.LiftsDue()) [[unlikely]] HotApply(false); // (before this preparation's syncs and its draw)
	m_hot_scope = true;
	return true;
}

void BufferCache::HotFullSlow() {
	if (HotMode() == 0) return;
	const auto back = [this](uint64_t base) { HotGiveBack(base); };
	m_hot.Faults(back);
	m_hot.Full(back);
	if (m_hot.LiftsDue()) [[unlikely]] HotApply(false);
}

int64_t BufferCache::HotMode() {
	auto mode = m_hot_switch->load(std::memory_order_relaxed);
	if (mode != 1 || ::kyty_local_speculate_mode.load(std::memory_order_relaxed) == 4) mode = 0;
	if (mode != m_hot_mode) [[unlikely]] {
		const auto back = [this](uint64_t base) { HotGiveBack(base); };
		HotReport(); // (the table as it stood, when its report is due)
		if (mode == 0) {
			m_hot.Clear(back);
			HotApply(false); // (every hole lifted at once)
		}
		m_hot_mode = mode;
	}
	return mode;
}

void BufferCache::HotGiveBack(uint64_t base) {
	const auto from = std::max<uint64_t>(base, 1); // (GuestRange's address 0 is none: region 0 from its second byte)
	m_memory_tracker.NoteHostWrite(from, base + TRACKER_REGION_SIZE - from);
	BdaDirtyRegions::Mark(base / TRACKER_REGION_SIZE);
}

void BufferCache::HotApply(bool flip) {
	if (flip ? !m_hot.Due() : !m_hot.LiftsDue()) return;
	thread_local std::vector<std::pair<uint64_t, vk::DeviceAddress>> entries;
	entries.clear();
	m_hot.Lifts([&](uint64_t page) { entries.emplace_back(page, BdaEntryOf(page)); });
	if (flip) m_hot.Holes([&](uint64_t page) { entries.emplace_back(page, vk::DeviceAddress {0}); });
	if (entries.empty()) return;
	// By page, a page lifted and holed in one batch holed (the later).
	std::stable_sort(entries.begin(), entries.end(), [](const auto& a, const auto& b) { return a.first < b.first; });
	size_t kept = 0;
	for (const auto& entry: entries) {
		if (kept != 0 && entries[kept - 1].first == entry.first) {
			entries[kept - 1] = entry;
		} else {
			entries[kept++] = entry;
		}
	}
	entries.resize(kept);
	if (!flip) {
		LiveCounters::Add(LiveCounters::HotLiftWrites);
		m_hot.NoteMidFrameWrite();
	}
	WriteBdaScattered(entries);
}

void BufferCache::HotFrame(uint32_t tick) {
	if (HotMode() == 0) return;
	const auto back = [this](uint64_t base) { HotGiveBack(base); };
	m_hot.Faults(back);
	m_hot.Frame(tick, back);
	HotApply(true); // (the lifts owed, then the holes due: recorded after every draw of this frame)
	HotReport();
}

void BufferCache::HotReport() {
	m_hot.Report(m_hot_mode, [this](uint64_t address, uint64_t* begin, uint64_t* bytes, bool* bda_read) {
		const BufferId owner  = LoadOwner(m_page_table.Find(address >> PageTable::kPageBits)); // (one read: LoadOwner)
		const auto*    buffer = owner ? m_slot_buffers.try_get(owner) : nullptr;
		if (buffer == nullptr) return false;
		*begin    = buffer->CpuAddress();
		*bytes    = buffer->Size();
		*bda_read = buffer->bda_read;
		return true;
	});
}

} // namespace Libs::Graphics
