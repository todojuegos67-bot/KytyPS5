#ifndef EMULATOR_SRC_GRAPHICS_HOST_GPU_RENDERER_STREAMBUFFER_H_
#define EMULATOR_SRC_GRAPHICS_HOST_GPU_RENDERER_STREAMBUFFER_H_

#include "common/abi.h"
#include "common/common.h"
#include "graphics/host_gpu/vulkanCommon.h"

#include <atomic>
#include <chrono>
#include <cstdint>
#include <optional>
#include <span>
#include <utility>
#include <vector>

VK_DEFINE_HANDLE(VmaAllocation)

namespace Libs::Graphics {

class CommandBuffer;
class CommandScheduler;
struct StreamBufferTestAccess;
struct GraphicContext;

enum class MemoryUsage : uint8_t {
	DeviceLocal,
	Upload,
	Download,
	Stream,
};

inline constexpr vk::BufferUsageFlags ReadFlags =
    vk::BufferUsageFlagBits::eTransferSrc | vk::BufferUsageFlagBits::eUniformBuffer |
    vk::BufferUsageFlagBits::eIndexBuffer | vk::BufferUsageFlagBits::eVertexBuffer |
    vk::BufferUsageFlagBits::eIndirectBuffer;

inline constexpr vk::BufferUsageFlags AllFlags =
    ReadFlags | vk::BufferUsageFlagBits::eTransferDst | vk::BufferUsageFlagBits::eStorageBuffer;

class Buffer {
public:
	Buffer(GraphicContext& graphics, CommandScheduler& scheduler, MemoryUsage usage,
	       uint64_t cpu_address, vk::BufferUsageFlags flags, uint64_t size);
	// A game buffer bound to `allocation` (a defragmentation pass's destination: BufferCache::Defragment).
	Buffer(GraphicContext& graphics, CommandScheduler& scheduler, uint64_t cpu_address, vk::BufferUsageFlags flags,
	       uint64_t size, VmaAllocation allocation);
	~Buffer();
	KYTY_CLASS_NO_COPY(Buffer);

	[[nodiscard]] VmaAllocation Allocation() const noexcept { return m_allocation; }
	// Defragmentation: the allocation it is destroyed without (a moved buffer's memory, which the pass frees), and the
	// one it takes (the moved allocation, now at its memory).
	void                        ReleaseAllocation() noexcept { m_allocation = nullptr; }
	void                        AdoptAllocation(VmaAllocation allocation) noexcept { m_allocation = allocation; }

	[[nodiscard]] vk::Buffer         Handle() const noexcept { return m_buffer; }
	[[nodiscard]] uint64_t           Size() const noexcept { return m_size; }
	[[nodiscard]] std::span<uint8_t> Mapped() const noexcept { return m_mapped; }
	[[nodiscard]] bool               IsCoherent() const noexcept { return m_coherent; }
	// A device-local buffer that got system memory (video memory over budget when it was made): the GPU reads it over
	// the bus.
	[[nodiscard]] bool               IsInSystemMemory() const noexcept { return m_in_system_memory; }
	// (mem-22) Su memoria es de video (los anillos "flujo": video visible por la CPU).
	[[nodiscard]] bool               IsInVideoMemory() const noexcept { return m_in_video_memory; }
	[[nodiscard]] bool               HasDeviceAddress() const noexcept { return m_device_address != 0; }
	[[nodiscard]] MemoryUsage        Usage() const noexcept { return m_usage; }
	[[nodiscard]] uint64_t           CpuAddress() const noexcept { return m_cpu_address; }
	[[nodiscard]] vk::DeviceAddress BufferDeviceAddress() const noexcept;
	[[nodiscard]] uint64_t           Offset(uint64_t address) const noexcept {
		return address - m_cpu_address;
	}
	[[nodiscard]] bool IsInBounds(uint64_t address, uint64_t size) const noexcept;
	void               IncreaseStreamScore(int score) noexcept { stream_score += score; }
	[[nodiscard]] int  StreamScore() const noexcept { return stream_score; }
	void               Write(uint64_t offset, const void* source, uint64_t size);
	void               Flush(uint64_t offset, uint64_t size);
	void               Invalidate(uint64_t offset, uint64_t size);
	void CopyFrom(CommandBuffer& command, const Buffer& source, uint64_t source_offset,
	              uint64_t destination_offset, uint64_t size,
	              vk::AccessFlags source_before      = vk::AccessFlagBits::eMemoryWrite,
	              vk::AccessFlags destination_before = vk::AccessFlagBits::eMemoryRead |
	                                                   vk::AccessFlagBits::eMemoryWrite,
	              vk::AccessFlags source_after       = vk::AccessFlagBits::eMemoryRead |
	                                                   vk::AccessFlagBits::eMemoryWrite,
	              vk::AccessFlags destination_after  = vk::AccessFlagBits::eMemoryRead |
	                                                   vk::AccessFlagBits::eMemoryWrite);
	// A guest copy in a run of copies (CommandBuffer::CopyRunHandle: the run's barriers).
	void CopyInRun(CommandBuffer& command, const Buffer& source, uint64_t source_offset, uint64_t destination_offset,
	               uint64_t size);
	void Fill(uint64_t offset, uint64_t size, uint32_t value);

	// BufferCache state lives directly on the resource (is_deleted also read by a speculative translation's thread).
	std::atomic<bool> is_deleted {false};
	int    stream_score = 0;
	size_t lru_id       = 0;
	// The flip of its last use (BufferCache::TouchBuffer: bound, or read through pointers from its pages,
	// EnsureBdaReadable), not the stale-buffer retirement's pass over it.
	mutable uint64_t used_tick = 0;
	// A shader read it through the BDA page table while no buffer held its pages (FaultManager): such reads touch no
	// LRU entry, so the stale-buffer retirement passes it over (BufferCache::RunGarbageCollector).
	bool bda_read = false;
	// The command buffer (CommandScheduler::CommandSerial) that last recorded a copy or fill into it or an image's
	// bytes (TextureCache::DownloadImageData): writes that need not synchronize their pages first (a shader's write
	// does, BufferCache::ObtainBuffer). Uploads into it then stay in order in that buffer (UploadPrologue).
	uint64_t written_serial = 0;

protected:
	[[nodiscard]] GraphicContext&   Graphics() const noexcept { return *m_graphics; }
	[[nodiscard]] CommandScheduler& Scheduler() const noexcept { return *m_scheduler; }

private:
	[[nodiscard]] vk::BufferMemoryBarrier Barrier(uint64_t offset, uint64_t size,
	                                              vk::AccessFlags source,
	                                              vk::AccessFlags destination) const;

	GraphicContext*               m_graphics    = nullptr;
	CommandScheduler*             m_scheduler   = nullptr;
	MemoryUsage                   m_usage       = MemoryUsage::DeviceLocal;
	uint64_t                      m_cpu_address = 0;
	vk::DeviceAddress             m_device_address = 0;
	vk::Buffer                    m_buffer     = nullptr;
	VmaAllocation                 m_allocation = nullptr;
	uint64_t                      m_size;
	bool                          m_coherent = false;
	bool                          m_in_system_memory = false;
	bool                          m_in_video_memory  = false;
	std::span<uint8_t>            m_mapped;
};

class StreamBuffer final: public Buffer {
public:
	StreamBuffer(GraphicContext& graphics, CommandScheduler& scheduler, MemoryUsage usage,
	             uint64_t size, vk::BufferUsageFlags flags = AllFlags);
	// (ram-emulador) El anillo se borra de la tabla de la linea [ram-emulador].
	~StreamBuffer();

	[[nodiscard]] std::pair<uint8_t*, uint64_t> Map(uint64_t size, uint64_t alignment = 0,
	                                                bool allow_wait = true);
	void                                        Commit();
	[[nodiscard]] uint64_t Copy(const void* source, uint64_t size, uint64_t alignment = 0);
	// Copy without waiting for the GPU: none (nothing mapped or committed) when the ring's space is still in use. A
	// speculation's thread uses it: it may hold a lock the GPU thread takes (the catalog), and the tick it would wait
	// for may be one only the GPU thread submits.
	[[nodiscard]] std::optional<uint64_t> TryCopy(const void* source, uint64_t size, uint64_t alignment = 0);
	// KYTY_STAGING_STATS: an upload the caller sends around the ring (a temporary buffer, the
	// large path), counted with its use.
	void NoteBypass(uint64_t size);
	// What was fenced with `pending` (a speculative translation's work: CommandScheduler::PendingTick and up) gets
	// `tick`.
	void ResolvePendingTicks(uint64_t pending, uint64_t tick) noexcept;

private:
	friend struct StreamBufferTestAccess;

	struct Watch {
		uint64_t tick        = 0;
		uint64_t upper_bound = 0;
	};

	[[nodiscard]] static bool NormalizeReservation(bool coherent, uint64_t atom, uint64_t& size,
	                                               uint64_t& alignment);
	[[nodiscard]] bool        WaitPendingOperations(const std::vector<Watch>& watches,
	                                                std::optional<size_t>     invalidation_mark,
	                                                uint64_t requested_upper_bound, bool allow_wait,
	                                                size_t& wait_cursor, uint64_t& wait_bound);

	// KYTY_STAGING_STATS=1 (diagnostics): an upload ring's use, printed each 10 s (Map): the bytes
	// through it, its laps, the waits for the GPU, the most in flight (reserved and not yet read
	// by the GPU: the size it needs), the reservations refused (too large, or a wait not allowed)
	// and the uploads sent around it.
	struct UseStats {
		uint64_t bytes = 0, maps = 0, laps = 0, waits = 0, wait_us = 0, largest = 0;
		uint64_t second_bytes = 0, busiest = 0, in_flight = 0;
		uint64_t refused = 0, refused_bytes = 0, bypassed = 0, bypassed_bytes = 0;
		std::chrono::steady_clock::time_point since {}, second {};
	};
	[[nodiscard]] uint64_t InFlight();
	void                   NoteUse(uint64_t size, bool wrap);
	void                   NoteRefusal(uint64_t size);

	UseStats              m_use;
	// (ram-emulador) Su sitio en la tabla de anillos (-1: sin mapear o tabla llena) y su mayor reserva hasta ahora.
	int                   m_ram_id    = -1;
	uint64_t              m_ram_mayor = 0;
	uint64_t              m_offset      = 0;
	uint64_t              m_mapped_size = 0;
	std::vector<Watch>    m_current_watches;
	size_t                m_current_watch_cursor = 0;
	std::optional<size_t> m_invalidation_mark;
	std::vector<Watch>    m_previous_watches;
	size_t                m_wait_cursor = 0;
	uint64_t              m_wait_bound  = 0;
};

// The buffer reclaimer frees no memory from HoldBufferFrees (false: a free runs now) to ReleaseBufferFrees: a defragmentation
// pass's moves must stay allocated until it ends (BufferCache::Defragment; streamBuffer.cpp).
[[nodiscard]] bool HoldBufferFrees();
void               ReleaseBufferFrees();

} // namespace Libs::Graphics

#endif // EMULATOR_SRC_GRAPHICS_HOST_GPU_RENDERER_STREAMBUFFER_H_
