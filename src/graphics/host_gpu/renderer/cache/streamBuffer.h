#ifndef EMULATOR_SRC_GRAPHICS_HOST_GPU_RENDERER_STREAMBUFFER_H_
#define EMULATOR_SRC_GRAPHICS_HOST_GPU_RENDERER_STREAMBUFFER_H_

#include "common/abi.h"
#include "common/common.h"
#include "graphics/host_gpu/vulkanCommon.h"

#include <algorithm>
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
	// A buffer over host memory the guest also uses (VK_EXT_external_memory_host): the GPU reads and
	// writes the guest's own bytes, so nothing is uploaded or read back. Handle() is null when the
	// driver refuses the import.
	struct ImportHostMemory {};
	Buffer(GraphicContext& graphics, CommandScheduler& scheduler, uint64_t cpu_address,
	       void* host_pointer, vk::BufferUsageFlags flags, uint64_t size, ImportHostMemory);
	// The Vulkan half of an import (create, import, bind), with no Buffer and no shared state, so a
	// worker thread can pay it (v-carga: 55-95 ms per 4 MB host zone on the GPU thread at the first
	// load). False, with nothing left behind, when the driver refuses.
	struct ImportedRange {
		VkBuffer       buffer   = VK_NULL_HANDLE;
		VkDeviceMemory memory   = VK_NULL_HANDLE;
		bool           coherent = false;
	};
	static bool ImportHostRange(GraphicContext& graphics, void* host_pointer, vk::BufferUsageFlags flags,
	                            uint64_t size, ImportedRange& out);
	static void DestroyImportedRange(GraphicContext& graphics, ImportedRange& range) noexcept;
	// Adopts what ImportHostRange made (owned: freed as an import is).
	struct AdoptImport {};
	Buffer(GraphicContext& graphics, CommandScheduler& scheduler, uint64_t cpu_address, const ImportedRange& range,
	       vk::BufferUsageFlags flags, uint64_t size, AdoptImport);
	// KYTY_BDA_TABLE_SPARSE: adopts a sparse residency buffer made by GraphicContext::CreateSparseBuffer,
	// with no memory yet; MakeResident gives parts of it zeroed memory.
	// KYTY_WOLV_RING_NATIVE: a buffer bound to placed video memory the guest maps at cpu_address
	// (graphics/host_gpu/ringNative.h). Shared like an import; the memory is not the buffer's.
	struct BorrowedMemory {};
	Buffer(GraphicContext& graphics, CommandScheduler& scheduler, uint64_t cpu_address, VkDeviceMemory memory,
	       vk::BufferUsageFlags flags, uint64_t size, BorrowedMemory);
	struct SparseResidency {};
	Buffer(GraphicContext& graphics, CommandScheduler& scheduler, vk::Buffer sparse_buffer, uint64_t size,
	       uint64_t granularity, uint32_t memory_type_bits, SparseResidency);
	~Buffer();
	KYTY_CLASS_NO_COPY(Buffer);

	[[nodiscard]] bool     IsSparse() const noexcept { return m_sparse_granularity != 0; }
	// Bytes of the buffer with memory (sparse), or its size.
	[[nodiscard]] uint64_t CommittedBytes() const noexcept { return IsSparse() ? m_sparse_committed : m_size; }
	// Sparse only: [offset, offset + size) has zeroed memory before any command recorded after this
	// runs (chunks of kSparseChunk). False if the device gave no memory.
	bool MakeResident(uint64_t offset, uint64_t size);
	static constexpr uint64_t kSparseChunk = uint64_t {1} << 20u;
	// Sparse only: the chunk holding byte `offset` has memory.
	[[nodiscard]] bool IsChunkResident(uint64_t offset) const noexcept {
		const auto chunk = std::max(kSparseChunk, m_sparse_granularity);
		return offset < m_size && m_sparse_chunks[static_cast<size_t>(offset / chunk)];
	}
	[[nodiscard]] uint64_t SparseChunkBytes() const noexcept { return std::max(kSparseChunk, m_sparse_granularity); }
	// KYTY_BUFFER_SPARSE_MB: a sparse game buffer gets its guest address and device address (BDA),
	// as the plain constructor gives them; its bytes counted in GameSparseStats.
	void AdoptGameAddress(uint64_t cpu_address);
	struct GameSparseStats {
		uint64_t buffers   = 0;
		uint64_t virtual_  = 0;
		uint64_t committed = 0;
	};
	static GameSparseStats GetGameSparseStats() noexcept;

	[[nodiscard]] bool IsShared() const noexcept { return m_imported != VK_NULL_HANDLE; }
	// Frees the import now (its host memory is about to go away); the GPU must be idle.
	void ReleaseImport() noexcept;

	[[nodiscard]] vk::Buffer         Handle() const noexcept { return m_buffer; }
	[[nodiscard]] uint64_t           Size() const noexcept { return m_size; }
	[[nodiscard]] std::span<uint8_t> Mapped() const noexcept { return m_mapped; }
	[[nodiscard]] bool               IsCoherent() const noexcept { return m_coherent; }
	[[nodiscard]] MemoryUsage        Usage() const noexcept { return m_usage; }
	[[nodiscard]] uint64_t           CpuAddress() const noexcept { return m_cpu_address; }
	[[nodiscard]] vk::DeviceAddress BufferDeviceAddress() const noexcept;
	[[nodiscard]] bool HasDeviceAddress() const noexcept { return m_device_address != 0; }
	[[nodiscard]] uint64_t           Offset(uint64_t address) const noexcept {
		return address - m_cpu_address;
	}
	[[nodiscard]] bool IsInBounds(uint64_t address, uint64_t size) const noexcept;
	void               IncreaseStreamScore(int score) noexcept { stream_score += score; }
	[[nodiscard]] int  StreamScore() const noexcept { return stream_score; }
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
	void Fill(uint64_t offset, uint64_t size, uint32_t value);

	// BufferCache state lives directly on the resource.
	bool   is_deleted   = false;
	// KYTY_BUFFER_WINDOW_MB: a window buffer is lazily resident - only 64 KB blocks a binding
	// synced or a BDA fault named have page-table entries and are walked by the BDA sync.
	bool                  lazy_resident = false;
	std::vector<uint64_t> resident_blocks;
	// Bit w set: resident_blocks[w] is all ones (bits past the buffer's end count as resident),
	// so a range check skips 4,096 resident blocks (256 MB) per summary word.
	std::vector<uint64_t> resident_full;
	// The last scheduler tick a draw or dispatch bound the buffer in (the buffer cache's).
	uint64_t last_use_tick = 0;
	int    stream_score = 0;
	size_t lru_id       = 0;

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
	VkDeviceMemory                m_imported   = VK_NULL_HANDLE;
	bool                          m_borrowed   = false; // m_imported is not ours (BorrowedMemory)
	uint64_t                      m_size;
	bool                          m_coherent = false;
	std::span<uint8_t>            m_mapped;
	bool                          m_ram_noted = false; // [ram-owners] tag registered for m_mapped
	uint64_t                      m_sparse_granularity = 0;
	uint32_t                      m_sparse_type_bits   = 0;
	uint64_t                      m_sparse_committed   = 0;
	std::vector<bool>             m_sparse_chunks;
	std::vector<VmaAllocation>    m_sparse_allocations;
	bool                          m_game_sparse = false;
};

class StreamBuffer final: public Buffer {
public:
	StreamBuffer(GraphicContext& graphics, CommandScheduler& scheduler, MemoryUsage usage,
	             uint64_t size);

	[[nodiscard]] std::pair<uint8_t*, uint64_t> Map(uint64_t size, uint64_t alignment = 0,
	                                                bool allow_wait = true);
	void                                        Commit();
	[[nodiscard]] uint64_t Copy(const void* source, uint64_t size, uint64_t alignment = 0);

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

} // namespace Libs::Graphics

#endif // EMULATOR_SRC_GRAPHICS_HOST_GPU_RENDERER_STREAMBUFFER_H_
