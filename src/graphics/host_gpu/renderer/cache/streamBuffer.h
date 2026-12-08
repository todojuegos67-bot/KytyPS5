#ifndef EMULATOR_SRC_GRAPHICS_HOST_GPU_RENDERER_STREAMBUFFER_H_
#define EMULATOR_SRC_GRAPHICS_HOST_GPU_RENDERER_STREAMBUFFER_H_

#include "lane-sync.h"
#include "common/abi.h"
#include "common/common.h"
#include "graphics/host_gpu/vulkanCommon.h"

#include <atomic>
#include <cstdint>
#include <memory>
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
	// Video memory bound page by page as it is used (Buffer::MakeResident); a page with none reads zero and drops writes
	// (GraphicContext::sparse_residency_buffers).
	SparseDeviceLocal,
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
	// (tiron7) Host memory imported as a buffer (VK_EXT_external_memory_host): `memory` and `buffer` are owned and freed with it.
	Buffer(GraphicContext& graphics, CommandScheduler& scheduler, uint64_t cpu_address, vk::Buffer buffer,
	       vk::DeviceMemory memory, uint64_t size);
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
	// MemoryUsage::SparseDeviceLocal: binds video memory to the pages of [offset, offset + size) without any and zeroes
	// them (a fill recorded in the current command buffer, whose submission waits for the binding on the GPU:
	// CommandScheduler::WaitBeforeNextSubmit). Other buffers: nothing.
	void MakeResident(uint64_t offset, uint64_t size);

	// BufferCache state lives directly on the resource (is_deleted also read by a speculative translation's thread).
	std::atomic<bool> is_deleted {false};
	LaneSync::Marks   lane_marks; // KYTY_ASYNC_COMPUTE (lane-sync.h)
	int    stream_score = 0;
	size_t lru_id       = 0;
	// A shader read it through the BDA page table while no buffer held its pages (FaultManager): such reads touch no
	// LRU entry, so the stale-buffer retirement passes it over (BufferCache::RunGarbageCollector).
	bool bda_read = false;
	// (BDA-RETIRO) Ultimo uso REAL visto por la preparacion BDA (ms de steady_clock; 0 = aun no visto). El recolector
	// no lo toca: TouchBuffer del recolector no cuenta como uso (BufferCache::RetireStaleBuffers).
	mutable int64_t bda_use_ms = 0; // (puesto por BufferCache::TouchBuffer, uso real; no por el recolector)
	bool    bda_contado = false; // (BDA-RETIRO) ya mirado por el recolector una vez
	// (mundo-retiro) m_gc_tick del recolector en el ultimo uso REAL (BufferCache::TouchBufferNow, el registro, la cabeza
	// de una lectura BDA sobre el): el toque del recolector a los que guarda no lo cambia (RetireStaleBuffers).
	mutable uint64_t uso_tick = 0;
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
	std::span<uint8_t>            m_mapped;
	vk::DeviceMemory              m_imported = nullptr; // (tiron7)
	struct Sparse;
	std::unique_ptr<Sparse> m_sparse;
};

class StreamBuffer final: public Buffer {
public:
	StreamBuffer(GraphicContext& graphics, CommandScheduler& scheduler, MemoryUsage usage,
	             uint64_t size, vk::BufferUsageFlags flags = AllFlags);

	[[nodiscard]] std::pair<uint8_t*, uint64_t> Map(uint64_t size, uint64_t alignment = 0,
	                                                bool allow_wait = true);
	void                                        Commit();
	[[nodiscard]] uint64_t Copy(const void* source, uint64_t size, uint64_t alignment = 0);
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
