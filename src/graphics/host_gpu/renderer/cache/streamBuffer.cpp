#include "graphics/guest_gpu/mt/prohibidoGrabar.h" // (PROHIBIDO GRABAR: docs/MH-BUFFERS.md)
#include "graphics/host_gpu/renderer/cache/streamBuffer.h"

#include "common/assert.h"
#include "common/profiler.h"
#include "graphics/host_gpu/graphicContext.h"
#include "graphics/host_gpu/renderer/commandScheduler.h"
#include "device-fault.h"
#include "local/mem-guard.h"
#ifdef KYTY_LOCAL_VULKAN_RECORDING
#include "vulkan-recording.h"
#include "local/vram-drv.h" // (VRAM-DRV)
#include "local/ram-dueno.h" // (ram-dueno2) owner of each host-visible block in [ram-emu]
#include "local/tej-repro.h"
#endif

#include <atomic>
#include <condition_variable>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <limits>
#include <mutex>
#include <numeric>
#include <thread>
#include <vector>
#include <vk_mem_alloc.h>

#define VRAM_EMU_OWNER ::VramEmu::kOtro
#include "local/vram-emu.h" // (VRAM-EMU) cada Buffer apuntado por su uso (Buffer::Buffer, SetNext)
namespace PGrab = ::Kyty::Libs::Graphics::Mt::Prohibido; // (PROHIBIDO GRABAR)

extern "C" {
// KYTY_BUFFER_RECLAIM: 1: a retired buffer's memory is freed on a worker thread. Freeing a
// dedicated allocation is a kernel call (~0.1 ms on Windows) the render thread paid for every
// such buffer the cache retired while the game streams. VMA synchronizes internally, and a buffer
// is destroyed only after the GPU is done with it.
[[gnu::used]] volatile std::atomic<uint32_t> kyty_local_buffer_reclaim_mode {0};
}

namespace Libs::Graphics {

namespace {

class BufferReclaimer {
public:
	~BufferReclaimer() {
		{
			std::lock_guard lock(m_mutex);
			m_stop = true;
		}
		m_wake.notify_one();
		if (m_thread.joinable()) m_thread.join();
	}
	void Push(VmaAllocator allocator, VkBuffer buffer, VmaAllocation allocation) {
		{
			std::lock_guard lock(m_mutex);
			if (!m_thread.joinable()) m_thread = std::thread([this] { Run(); });
			m_pending.push_back({allocator, buffer, allocation});
		}
		m_wake.notify_one();
	}
	// Returns once every pushed buffer is destroyed (before the allocator goes away).
	void Flush() {
		Release();
		std::unique_lock lock(m_mutex);
		m_idle.wait(lock, [this] { return m_pending.empty() && !m_busy; });
	}
	// BufferCache::Defragment: no memory is freed here while a pass over the game buffers' pool is open; what is pushed
	// meanwhile waits for its end. A pass names allocations of erased buffers waiting here, and VMA reads its moves till
	// the pass ends: freed meanwhile, they were read freed (8 GB GPUs: access violations in vmaGetAllocationInfo from
	// Defragment, its block gone, 10-23). False while frees are queued or run: the pass waits for a later flip. (Begun
	// over them, a pass lists allocations of erased buffers, which Defragment can only ignore: each takes a move of the
	// pass's 64, and VMA counts its block as one it cannot empty.)
	bool TryHold() {
		const std::unique_lock freeing(m_free_mutex, std::try_to_lock);
		if (!freeing.owns_lock()) return false;
		{
			const std::lock_guard lock(m_mutex);
			if (!m_pending.empty() || m_busy) return false;
		}
		m_hold = true;
		return true;
	}
	void Release() {
		std::vector<Item> held;
		{
			const std::lock_guard freeing(m_free_mutex);
			m_hold = false;
			held.swap(m_held);
		}
		if (held.empty()) return;
		{
			const std::lock_guard lock(m_mutex);
			m_pending.insert(m_pending.end(), held.begin(), held.end());
		}
		m_wake.notify_one();
	}

private:
	struct Item {
		VmaAllocator  allocator;
		VkBuffer      buffer;
		VmaAllocation allocation;
	};
	void Run() {
		std::vector<Item> batch;
		std::unique_lock  lock(m_mutex);
		for (;;) {
			m_wake.wait(lock, [this] { return m_stop || !m_pending.empty(); });
			if (m_pending.empty() && m_stop) return;
			batch.swap(m_pending);
			m_busy = true;
			lock.unlock();
			for (const auto& item: batch) {
				const std::lock_guard freeing(m_free_mutex);
				if (m_hold && item.allocation != nullptr) {
					m_held.push_back(item);
					continue;
				}
				vmaDestroyBuffer(item.allocator, item.buffer, item.allocation);
			}
			batch.clear();
			lock.lock();
			m_busy = false;
			m_idle.notify_all();
		}
	}
	std::mutex              m_mutex;
	std::condition_variable m_wake, m_idle;
	std::vector<Item>       m_pending;
	bool                    m_busy = false, m_stop = false;
	std::thread             m_thread;
	std::mutex              m_free_mutex; // (held over each free: TryHold)
	std::vector<Item>       m_held;
	bool                    m_hold = false;
};

BufferReclaimer& Reclaimer() {
	static BufferReclaimer reclaimer;
	return reclaimer;
}

constexpr size_t WATCHES_INITIAL_RESERVE = 0x4000;
constexpr size_t WATCHES_RESERVE_CHUNK   = 0x1000;

[[nodiscard]] VmaAllocationCreateFlags AllocationFlags(MemoryUsage usage) {
	switch (usage) {
		case MemoryUsage::Upload:
		case MemoryUsage::Stream:
			return VMA_ALLOCATION_CREATE_MAPPED_BIT |
			       VMA_ALLOCATION_CREATE_HOST_ACCESS_SEQUENTIAL_WRITE_BIT;
		case MemoryUsage::Download:
			return VMA_ALLOCATION_CREATE_MAPPED_BIT | VMA_ALLOCATION_CREATE_HOST_ACCESS_RANDOM_BIT;
		case MemoryUsage::DeviceLocal:
		case MemoryUsage::SparseDeviceLocal: return {};
	}
	return {};
}

[[nodiscard]] VmaMemoryUsage AllocationUsage(MemoryUsage usage) {
	switch (usage) {
		case MemoryUsage::DeviceLocal:
		case MemoryUsage::SparseDeviceLocal:
		case MemoryUsage::Stream: return VMA_MEMORY_USAGE_AUTO_PREFER_DEVICE;
		case MemoryUsage::Upload:
		case MemoryUsage::Download: return VMA_MEMORY_USAGE_AUTO_PREFER_HOST;
	}
	return VMA_MEMORY_USAGE_AUTO_PREFER_DEVICE;
}

[[nodiscard]] bool AlignUp(uint64_t value, uint64_t alignment, uint64_t& result) {
	if (alignment == 0) {
		result = value;
		return true;
	}
	const auto remainder = value % alignment;
	if (remainder == 0) {
		result = value;
		return true;
	}
	const auto increment = alignment - remainder;
	if (value > std::numeric_limits<uint64_t>::max() - increment) {
		return false;
	}
	result = value + increment;
	return true;
}

// Pages of video memory bound to a sparse buffer as it is used, from chunks of SparseChunkPages pages.
constexpr uint32_t SparseChunkPages = 32;

// KYTY_TEST_BUFFER_SPILL_MB: the least size of the next buffer made in system memory (0: none; Buffer::Buffer).
std::atomic<uint64_t> g_forced_spill_bytes {[] {
	const char* value = std::getenv("KYTY_TEST_BUFFER_SPILL_MB");
	const auto  mib   = value != nullptr ? std::strtoull(value, nullptr, 10) : 0ull; // ("-1": ULLONG_MAX, off)
	return mib < (uint64_t {1} << 44u) ? mib << 20u : uint64_t {0};
}()};

[[nodiscard]] bool TakeForcedSpill(uint64_t size) {
	auto least = g_forced_spill_bytes.load(std::memory_order_relaxed);
	while (least != 0 && size >= least) {
		if (g_forced_spill_bytes.compare_exchange_weak(least, 0, std::memory_order_relaxed)) return true;
	}
	return false;
}

// (BUF-RAM) BufferCache::BufRamPass: el siguiente bufer del juego de este hilo va a memoria del sistema (tipos sin
// DEVICE_LOCAL), por el mismo camino que KYTY_TEST_BUFFER_SPILL_MB.
thread_local bool g_buf_ram_next = false;

} // namespace

void BufferForceSystemMemory(bool on) { g_buf_ram_next = on; }

struct Buffer::Sparse {
	uint64_t                    page_size   = 0;
	uint32_t                    memory_type = 0;
	std::vector<uint8_t>        resident; // per page
	std::vector<VkDeviceMemory> chunks;
	uint32_t                    free_in_chunk = 0; // pages of the last chunk not bound yet
	VkSemaphore                 timeline      = VK_NULL_HANDLE;
	uint64_t                    value         = 0;
};

Buffer::Buffer(GraphicContext& graphics, CommandScheduler& scheduler, MemoryUsage usage,
               uint64_t cpu_address, vk::BufferUsageFlags flags, uint64_t size)
    : m_graphics(&graphics), m_scheduler(&scheduler), m_usage(usage), m_cpu_address(cpu_address),
      m_size(size) {
	KYTY_PROFILER_FUNCTION();
	EXIT_IF(graphics.allocator == nullptr || size == 0);
	EXIT_IF(usage == MemoryUsage::SparseDeviceLocal && !graphics.sparse_residency_buffers);

	vk::BufferCreateInfo buffer_info {};
	buffer_info.size        = size;
	buffer_info.usage       = flags;
	// KYTY_READBACK_QUEUE: the transfer queue reads guest buffers and writes download buffers.
	const uint32_t families[] {graphics.queue_family, graphics.readback_family};
	if (graphics.readback_family != static_cast<uint32_t>(-1)) {
		buffer_info.sharingMode           = vk::SharingMode::eConcurrent;
		buffer_info.queueFamilyIndexCount = 2;
		buffer_info.pQueueFamilyIndices   = families;
	}

	// A buffer with device addresses is placed in VMA's blocks as any other (the allocator is made with buffer device
	// addresses; VMA itself gives a big one its own memory). Each its own allocation, as before, cost a kernel call:
	// ~100 us a buffer (2.4 us placed), 8400 buffers while a save loads and 100-400 in a frame where the game streams
	// a new area.
	const bool              with_bda = bool(flags & vk::BufferUsageFlagBits::eShaderDeviceAddress);
	// On a GPU short of video memory a GPU buffer asks for video memory whatever VMA's budget says, and goes elsewhere
	// only when the driver has none: NVIDIA counts what its system memory type holds, the textures put there
	// (GraphicContext::CreateImage), under the video memory heap's usage, so the budget sent buffers to system memory
	// while there was room (Shrine of Storms with 8 GB: 2 buffers, 140 MB).
	const bool ignore_budget = usage == MemoryUsage::DeviceLocal && graphics.small_video_memory;
	VmaAllocationCreateInfo allocation_info {};
	allocation_info.flags = (ignore_budget ? VmaAllocationCreateFlags {} : VMA_ALLOCATION_CREATE_WITHIN_BUDGET_BIT) |
	                        AllocationFlags(usage);
	allocation_info.usage = AllocationUsage(usage);
	allocation_info.preferredFlags = usage == MemoryUsage::DeviceLocal
	                                     ? VkMemoryPropertyFlags {}
	                                     : VK_MEMORY_PROPERTY_HOST_COHERENT_BIT;

	if (usage == MemoryUsage::SparseDeviceLocal) {
		const auto native_device = static_cast<VkDevice>(graphics.device);
		buffer_info.flags        = vk::BufferCreateFlagBits::eSparseBinding | vk::BufferCreateFlagBits::eSparseResidency;
		VkBuffer   sparse_buffer = VK_NULL_HANDLE;
		const auto raw           = static_cast<VkBufferCreateInfo>(buffer_info);
		EXIT_NOT_IMPLEMENTED(VULKAN_HPP_DEFAULT_DISPATCHER.vkCreateBuffer(native_device, &raw, nullptr, &sparse_buffer) != VK_SUCCESS);
		m_buffer = sparse_buffer;
		VkMemoryRequirements requirements {};
		VULKAN_HPP_DEFAULT_DISPATCHER.vkGetBufferMemoryRequirements(native_device, sparse_buffer, &requirements);
		m_sparse            = std::make_unique<Sparse>();
		m_sparse->page_size = requirements.alignment;
		EXIT_IF(m_sparse->page_size == 0);
		m_sparse->resident.resize((size + m_sparse->page_size - 1) / m_sparse->page_size);
		const auto& memory     = graphics.physical_device_memory_properties;
		uint32_t    type_index = UINT32_MAX;
		for (uint32_t i = 0; i < memory.memoryTypeCount && type_index == UINT32_MAX; ++i) {
			const auto properties = static_cast<VkMemoryPropertyFlags>(memory.memoryTypes[i].propertyFlags);
			if ((requirements.memoryTypeBits & (1u << i)) != 0 && properties == VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT)
				type_index = i;
		}
		for (uint32_t i = 0; i < memory.memoryTypeCount && type_index == UINT32_MAX; ++i) {
			const auto properties = static_cast<VkMemoryPropertyFlags>(memory.memoryTypes[i].propertyFlags);
			if ((requirements.memoryTypeBits & (1u << i)) != 0 && (properties & VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT) != 0)
				type_index = i;
		}
		EXIT_NOT_IMPLEMENTED(type_index == UINT32_MAX);
		m_sparse->memory_type = type_index;
		VkSemaphoreTypeCreateInfo timeline {VK_STRUCTURE_TYPE_SEMAPHORE_TYPE_CREATE_INFO};
		timeline.semaphoreType = VK_SEMAPHORE_TYPE_TIMELINE;
		VkSemaphoreCreateInfo semaphore {VK_STRUCTURE_TYPE_SEMAPHORE_CREATE_INFO};
		semaphore.pNext = &timeline;
		EXIT_NOT_IMPLEMENTED(VULKAN_HPP_DEFAULT_DISPATCHER.vkCreateSemaphore(native_device, &semaphore, nullptr, &m_sparse->timeline) != VK_SUCCESS);
		if (flags & vk::BufferUsageFlagBits::eShaderDeviceAddress) {
			vk::BufferDeviceAddressInfo address_info {};
			address_info.buffer = m_buffer;
			m_device_address    = graphics.device.getBufferAddress(address_info);
		}
		return;
	}

	// KYTY_TEST_BUFFER_SPILL_MB=<n> (a test): the first game buffer (device-local, with device addresses and a guest
	// address) of at least n MiB is made in the memory types without video memory, as one is when video memory is
	// full, so that its move back can be watched (BufferCache::MoveSpilledBufferBack). (A GPU without such types: no
	// change.)
	const bool forced_spill =
	    usage == MemoryUsage::DeviceLocal && with_bda && cpu_address != 0 && (g_buf_ram_next || TakeForcedSpill(size));
	if (forced_spill) {
		const auto& memory = graphics.physical_device_memory_properties;
		for (uint32_t i = 0; i < memory.memoryTypeCount; ++i) {
			const auto properties = static_cast<VkMemoryPropertyFlags>(memory.memoryTypes[i].propertyFlags);
			if ((properties & VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT) == 0) allocation_info.memoryTypeBits |= 1u << i;
		}
		allocation_info.usage = VMA_MEMORY_USAGE_AUTO_PREFER_HOST;
	}

	// A game buffer goes in the game buffers' pool (graphicContext.h), with no room there where VMA puts it.
	if (usage == MemoryUsage::DeviceLocal && with_bda && cpu_address != 0 && !forced_spill)
		allocation_info.pool = graphics.game_buffer_pool;

	VmaAllocationInfo allocation_result {};
	VkBuffer          native_buffer = VK_NULL_HANDLE;
	// (VRAM-EMU) Dueno de esta asignacion (si no va al pool de bufferes del juego, que se cuenta aparte).
	(void)::VramEmu::SetNext(usage == MemoryUsage::Stream        ? ::VramEmu::kAnillos
	                         : usage != MemoryUsage::DeviceLocal ? ::VramEmu::kOtro
	                         : cpu_address != 0                  ? ::VramEmu::kBufJuegoFuera
	                                                             : ::VramEmu::kBufEmu);
	// (ram-dueno2) Owner label of the memory VMA allocates for it (the [ram-emu] line names the block with it).
	const char* ram_label = usage == MemoryUsage::Upload ? (size >= (uint64_t {256} << 20u) ? "emu:anillo subida imagenes (Upload)"
	                                                                                        : "emu:subida/staging (Upload)")
	                        : usage == MemoryUsage::Download ? "emu:lectura GPU->CPU (Download)"
	                        : usage == MemoryUsage::Stream   ? "emu:anillo stream"
	                        : forced_spill || cpu_address != 0 ? "emu:buffer del juego en RAM-GPU"
	                                                         : "emu:buffer GPU del emulador";
	RamDueno::VkLabel ram_dueno(ram_label);
	// (ANILLO-REBAR, KYTY_ANILLO_REBAR, on by default; =0 off) The image upload ring (Upload, >= 256 MiB, CPU
	// writes only, sequentially) in video memory the CPU can write (ReBAR: DEVICE_LOCAL|HOST_VISIBLE) instead of system
	// RAM: the game's bytes go straight to VRAM, without the 768 MiB copy in the process's RAM ([ram-emu] 0x8261000000
	// 768/768, log 20261201-071405) and the GPU's copy reads VRAM instead of PCIe. Without ReBAR room VMA falls back.
	static const bool anillo_rebar = [&graphics] {
		// (ram-dueno3) On by default (log 20261201-083444: ring in ReBAR, process private RAM 11.47 -> 10.76 GB,
		// frames 15.9 ms, max 21, no spikes); =0 puts it back in RAM. Without ReBAR room it falls back to RAM.
		// (vram2, 12-07) APAGADO por defecto (=1 lo enciende): en ReBAR son +768 MiB de VRAM que el build del 28/11 (log
		// 20261207-200048-664, anillo en RAM) no gastaba ([vram-emu] "otros 768 (1)" en 20261207-194541-324).
		const char* v = std::getenv("KYTY_ANILLO_REBAR");
		// (12-12, el usuario) ENCENDIDO por defecto solo en graficas de 16 GB o mas (la 8e0949f lo tenia: mas rendimiento);
		// en las de 12 GB o menos sigue apagado. KYTY_ANILLO_REBAR=0/1 manda.
		const bool  on = v != nullptr ? v[0] == '1' : graphics.vram_mas_de_8gb;
		std::printf("[anillo-rebar] KYTY_ANILLO_REBAR=%d: anillo de subida de imagenes en %s\n", on ? 1 : 0,
		            on ? "VRAM escribible por la CPU (ReBAR), fuera de la RAM" : "RAM del sistema (como antes)");
		std::fflush(stdout);
		return on;
	}();
	const bool rebar_ring = anillo_rebar && graphics.vram_mas_de_8gb && usage == MemoryUsage::Upload && size >= (uint64_t {256} << 20u);
	if (rebar_ring) {
		allocation_info.usage         = VMA_MEMORY_USAGE_AUTO_PREFER_DEVICE;
		allocation_info.requiredFlags = VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT | VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT;
		allocation_info.flags &= ~VMA_ALLOCATION_CREATE_WITHIN_BUDGET_BIT;
	}
	const auto        create        = [&] {
		return vmaCreateBuffer(graphics.allocator, static_cast<const VkBufferCreateInfo*>(buffer_info),
		                       &allocation_info, &native_buffer, &m_allocation, &allocation_result) == VK_SUCCESS;
	};
	bool created = create();
	if (rebar_ring) {
		std::printf("[anillo-rebar] anillo %llu MiB: %s\n", static_cast<unsigned long long>(size >> 20u),
		            created ? "en ReBAR (VRAM)" : "sin sitio en ReBAR, va a RAM como antes");
		std::fflush(stdout);
		if (!created) {
			allocation_info.usage         = AllocationUsage(usage);
			allocation_info.requiredFlags = 0;
			created                       = create();
		}
	}
	if (!created && allocation_info.pool != nullptr) {
		allocation_info.pool = nullptr;
		created              = create();
	}
	// Over the video memory budget VMA places it in system memory; when even that fails, without
	// the images kept for reuse and over budget.
	if (!created) {
		graphics.TrimImagePool();
		allocation_info.flags &= ~VMA_ALLOCATION_CREATE_WITHIN_BUDGET_BIT;
		created = create();
		if (!created) graphics.ReportMemoryFallback("a buffer could not be created", size);
	}
	// Still refused: release passes (MemGuard: caches, pools, the heaps) and more tries; then the clear out-of-memory
	// message instead of an exit with no word on the cause.
	for (int attempt = 0; !created; ++attempt) {
		if (!MemGuard::ShouldRetry("a GPU buffer (vmaCreateBuffer)", size, attempt))
			MemGuard::FatalOutOfMemory("a GPU buffer (vmaCreateBuffer)", size);
		graphics.TrimImagePool();
		created = create();
	}
	EXIT_NOT_IMPLEMENTED(native_buffer == VK_NULL_HANDLE);

	m_buffer = native_buffer;
	if (with_bda) {
		vk::BufferDeviceAddressInfo address_info {};
		address_info.buffer = m_buffer;
		m_device_address    = graphics.device.getBufferAddress(address_info);
		EXIT_IF(m_device_address == 0);
		DeviceFault::NoteCreated(m_device_address, size, cpu_address);
	}

	VkMemoryPropertyFlags properties = 0;
	vmaGetAllocationMemoryProperties(graphics.allocator, m_allocation, &properties);
	m_coherent = (properties & VK_MEMORY_PROPERTY_HOST_COHERENT_BIT) != 0;
	if (usage == MemoryUsage::DeviceLocal && (properties & VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT) == 0) {
		m_in_system_memory = true;
		if (!g_buf_ram_next) graphics.ReportMemoryFallback(forced_spill ? "a GPU buffer is in system memory (KYTY_TEST_BUFFER_SPILL_MB)"
		                                           : "a GPU buffer is in system memory",
		                              size);
	}
	if (allocation_result.pMappedData != nullptr) {
		m_mapped = {static_cast<uint8_t*>(allocation_result.pMappedData),
		            static_cast<size_t>(size)};
	}
}

Buffer::Buffer(GraphicContext& graphics, CommandScheduler& scheduler, uint64_t cpu_address, vk::BufferUsageFlags flags,
               uint64_t size, VmaAllocation allocation)
    : m_graphics(&graphics), m_scheduler(&scheduler), m_usage(MemoryUsage::DeviceLocal), m_cpu_address(cpu_address),
      m_size(size) {
	EXIT_IF(graphics.allocator == nullptr || size == 0 || allocation == nullptr);
	// (As the constructor above makes one: the same requirements, those the destination was reserved with.)
	vk::BufferCreateInfo buffer_info {};
	buffer_info.size  = size;
	buffer_info.usage = flags;
	const uint32_t families[] {graphics.queue_family, graphics.readback_family};
	if (graphics.readback_family != static_cast<uint32_t>(-1)) {
		buffer_info.sharingMode           = vk::SharingMode::eConcurrent;
		buffer_info.queueFamilyIndexCount = 2;
		buffer_info.pQueueFamilyIndices   = families;
	}
	const auto native_device = static_cast<VkDevice>(graphics.device);
	const auto raw           = static_cast<VkBufferCreateInfo>(buffer_info);
	VkBuffer   native_buffer = VK_NULL_HANDLE;
	EXIT_NOT_IMPLEMENTED(VULKAN_HPP_DEFAULT_DISPATCHER.vkCreateBuffer(native_device, &raw, nullptr, &native_buffer) != VK_SUCCESS);
	EXIT_NOT_IMPLEMENTED(vmaBindBufferMemory(graphics.allocator, allocation, native_buffer) != VK_SUCCESS);
	m_buffer     = native_buffer;
	m_allocation = allocation;
	if (flags & vk::BufferUsageFlagBits::eShaderDeviceAddress) {
		vk::BufferDeviceAddressInfo address_info {};
		address_info.buffer = m_buffer;
		m_device_address    = graphics.device.getBufferAddress(address_info);
		EXIT_IF(m_device_address == 0);
		DeviceFault::NoteCreated(m_device_address, size, cpu_address);
	}
}

Buffer::Buffer(GraphicContext& graphics, CommandScheduler& scheduler, uint64_t cpu_address, vk::Buffer buffer,
               vk::DeviceMemory memory, uint64_t size)
    : m_graphics(&graphics), m_scheduler(&scheduler), m_usage(MemoryUsage::Upload), m_cpu_address(cpu_address),
      m_buffer(buffer), m_size(size), m_coherent(true), m_in_system_memory(true), m_imported(memory) {}

Buffer::~Buffer() {
	if (m_imported) { // (tiron7: freed after the GPU work that read it, BufferCache)
		const auto native_device = static_cast<VkDevice>(m_graphics->device);
		VULKAN_HPP_DEFAULT_DISPATCHER.vkDestroyBuffer(native_device, static_cast<VkBuffer>(m_buffer), nullptr);
		VULKAN_HPP_DEFAULT_DISPATCHER.vkFreeMemory(native_device, static_cast<VkDeviceMemory>(m_imported), nullptr);
		return;
	}
	DeviceFault::NoteDestroyed(m_device_address);
	if (m_sparse) {
		const auto native_device = static_cast<VkDevice>(m_graphics->device);
		VULKAN_HPP_DEFAULT_DISPATCHER.vkDestroyBuffer(native_device, static_cast<VkBuffer>(m_buffer), nullptr);
		for (const auto chunk: m_sparse->chunks) VULKAN_HPP_DEFAULT_DISPATCHER.vkFreeMemory(native_device, chunk, nullptr);
		VULKAN_HPP_DEFAULT_DISPATCHER.vkDestroySemaphore(native_device, m_sparse->timeline, nullptr);
		return;
	}
	if (m_buffer != nullptr) {
		if (kyty_local_buffer_reclaim_mode.load(std::memory_order_relaxed) != 0) {
			Reclaimer().Push(m_graphics->allocator, m_buffer, m_allocation);
		} else {
			vmaDestroyBuffer(m_graphics->allocator, m_buffer, m_allocation);
		}
	}
}

void FlushBufferReclaimer() {
	if (PGrab::Necesita(PGrab::Punto::Flush)) return; // (PROHIBIDO GRABAR: antes de tocar estado)
	Reclaimer().Flush();
}

bool HoldBufferFrees() {
	return Reclaimer().TryHold();
}

void ReleaseBufferFrees() {
	Reclaimer().Release();
}

vk::DeviceAddress Buffer::BufferDeviceAddress() const noexcept {
	EXIT_IF(m_device_address == 0);
	return m_device_address;
}

bool Buffer::IsInBounds(uint64_t address, uint64_t size) const noexcept {
	return address >= m_cpu_address && size <= Size() && address - m_cpu_address <= Size() - size;
}

void Buffer::Write(uint64_t offset, const void* source, uint64_t size) {
	if (PGrab::Necesita(PGrab::Punto::Subida)) return; // (PROHIBIDO GRABAR: antes de tocar estado)
	EXIT_IF(source == nullptr || m_mapped.empty() || offset > Size() || size > Size() - offset);
	std::memcpy(m_mapped.data() + offset, source, static_cast<size_t>(size));
	Flush(offset, size);
}

void Buffer::Flush(uint64_t offset, uint64_t size) {
	if (PGrab::Necesita(PGrab::Punto::Flush)) return; // (PROHIBIDO GRABAR: antes de tocar estado)
	EXIT_IF(m_mapped.empty() || offset > Size() || size > Size() - offset);
	if (!IsCoherent() && size != 0) {
		const auto result =
		    vmaFlushAllocation(m_graphics->allocator, m_allocation, offset, size);
		EXIT_NOT_IMPLEMENTED(static_cast<vk::Result>(result) != vk::Result::eSuccess);
	}
}

void Buffer::Invalidate(uint64_t offset, uint64_t size) {
	EXIT_IF(m_mapped.empty() || offset > Size() || size > Size() - offset);
	if (!IsCoherent() && size != 0) {
		const auto result =
		    vmaInvalidateAllocation(m_graphics->allocator, m_allocation, offset, size);
		EXIT_NOT_IMPLEMENTED(static_cast<vk::Result>(result) != vk::Result::eSuccess);
	}
}

vk::BufferMemoryBarrier Buffer::Barrier(uint64_t offset, uint64_t size, vk::AccessFlags source,
                                        vk::AccessFlags destination) const {
	if (Handle() == nullptr || size == 0 || offset > Size() || size > Size() - offset) {
		EXIT("Buffer: invalid DMA barrier, handle=%p offset=0x%016" PRIx64 " size=0x%016" PRIx64
		     " capacity=0x%016" PRIx64 "\n",
		     static_cast<const void*>(Handle()), offset, size, Size());
	}
	vk::BufferMemoryBarrier barrier {};
	barrier.srcAccessMask       = source;
	barrier.dstAccessMask       = destination;
	barrier.srcQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED;
	barrier.dstQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED;
	barrier.buffer              = Handle();
	barrier.offset              = offset;
	barrier.size                = size;
	return barrier;
}

void Buffer::CopyFrom(CommandBuffer& command, const Buffer& source, uint64_t source_offset,
                      uint64_t destination_offset, uint64_t size, vk::AccessFlags source_before,
                      vk::AccessFlags destination_before, vk::AccessFlags source_after,
                      vk::AccessFlags destination_after) {
	if (PGrab::Necesita(PGrab::Punto::Copia)) return; // (PROHIBIDO GRABAR: antes de tocar estado)
	if (size == 0 || source_offset > source.Size() || size > source.Size() - source_offset ||
	    destination_offset > Size() || size > Size() - destination_offset) {
		EXIT("Buffer: invalid copy range\n");
	}
	if (source.Handle() == Handle() && source_offset < destination_offset + size &&
	    destination_offset < source_offset + size) {
		EXIT("Buffer: overlapping self-copy\n");
	}
	written_serial = Scheduler().CommandSerial();
	command.EndRendering();
	const vk::BufferMemoryBarrier before[] = {
	    source.Barrier(source_offset, size, source_before, vk::AccessFlagBits::eTransferRead),
	    Barrier(destination_offset, size, destination_before, vk::AccessFlagBits::eTransferWrite),
	};
	const auto host_access  = vk::AccessFlagBits::eHostRead | vk::AccessFlagBits::eHostWrite;
	auto       before_stage = vk::PipelineStageFlags {vk::PipelineStageFlagBits::eAllCommands};
	if (static_cast<bool>((source_before | destination_before) & host_access)) {
		before_stage |= vk::PipelineStageFlagBits::eHost;
	}
	const auto native = command.Handle();
	native.pipelineBarrier(before_stage, vk::PipelineStageFlagBits::eTransfer,
	                       vk::DependencyFlagBits::eByRegion, 0, nullptr, 2, before, 0, nullptr);
	const vk::BufferCopy copy {source_offset, destination_offset, size};
	native.copyBuffer(source.Handle(), Handle(), 1, &copy);
	const vk::BufferMemoryBarrier after[] = {
	    source.Barrier(source_offset, size, vk::AccessFlagBits::eTransferRead, source_after),
	    Barrier(destination_offset, size, vk::AccessFlagBits::eTransferWrite, destination_after),
	};
	auto after_stage = vk::PipelineStageFlags {vk::PipelineStageFlagBits::eAllCommands};
	if (static_cast<bool>((source_after | destination_after) & host_access)) {
		after_stage |= vk::PipelineStageFlagBits::eHost;
	}
	native.pipelineBarrier(vk::PipelineStageFlagBits::eTransfer, after_stage,
	                       vk::DependencyFlagBits::eByRegion, 0, nullptr, 2, after, 0, nullptr);
}

void Buffer::CopyInRun(CommandBuffer& command, const Buffer& source, uint64_t source_offset,
                       uint64_t destination_offset, uint64_t size) {
	if (PGrab::Necesita(PGrab::Punto::Copia)) return; // (PROHIBIDO GRABAR: antes de tocar estado)
	if (size == 0 || source_offset > source.Size() || size > source.Size() - source_offset ||
	    destination_offset > Size() || size > Size() - destination_offset) {
		EXIT("Buffer: invalid copy range\n");
	}
	if (source.Handle() == Handle() && source_offset < destination_offset + size &&
	    destination_offset < source_offset + size) {
		EXIT("Buffer: overlapping self-copy\n");
	}
	written_serial = Scheduler().CommandSerial();
	command.EndRendering();
	const vk::BufferCopy copy {source_offset, destination_offset, size};
	command.CopyRunHandle(source.Handle(), source_offset, Handle(), destination_offset, size)
	    .copyBuffer(source.Handle(), Handle(), 1, &copy);
}

void Buffer::Fill(uint64_t offset, uint64_t size, uint32_t value) {
	if (PGrab::Necesita(PGrab::Punto::Limpieza)) return; // (PROHIBIDO GRABAR: antes de tocar estado)
	if (((offset | size) & 3u) != 0) {
		EXIT("Buffer: fill range must be dword aligned\n");
	}
	auto& command = Scheduler().Current();
	written_serial = Scheduler().CommandSerial();
	command.EndRendering();
	const auto before =
	    Barrier(offset, size, vk::AccessFlagBits::eMemoryRead | vk::AccessFlagBits::eMemoryWrite,
	            vk::AccessFlagBits::eTransferWrite);
	const auto native = command.Handle();
	native.pipelineBarrier(vk::PipelineStageFlagBits::eAllCommands,
	                       vk::PipelineStageFlagBits::eTransfer, vk::DependencyFlagBits::eByRegion,
	                       0, nullptr, 1, &before, 0, nullptr);
	native.fillBuffer(Handle(), offset, size, value);
	const auto after = Barrier(offset, size, vk::AccessFlagBits::eTransferWrite,
	                           vk::AccessFlagBits::eMemoryRead | vk::AccessFlagBits::eMemoryWrite);
	native.pipelineBarrier(vk::PipelineStageFlagBits::eTransfer,
	                       vk::PipelineStageFlagBits::eAllCommands,
	                       vk::DependencyFlagBits::eByRegion, 0, nullptr, 1, &after, 0, nullptr);
}

void Buffer::MakeResident(uint64_t offset, uint64_t size) {
	if (PGrab::Necesita(PGrab::Punto::Otro)) return; // (PROHIBIDO GRABAR: antes de tocar estado)
	if (!m_sparse || size == 0 || offset >= m_size) return;
	auto&          sparse = *m_sparse;
	const uint64_t first  = offset / sparse.page_size;
	const uint64_t last   = std::min((offset + size - 1) / sparse.page_size, uint64_t {sparse.resident.size() - 1});
	std::vector<VkSparseMemoryBind> binds;
	for (uint64_t page = first; page <= last; ++page) {
		if (sparse.resident[page] != 0) continue;
		if (sparse.free_in_chunk == 0) {
			VkMemoryAllocateInfo allocate {VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO};
			allocate.allocationSize  = sparse.page_size * SparseChunkPages;
			allocate.memoryTypeIndex = sparse.memory_type;
			VkDeviceMemory chunk     = VK_NULL_HANDLE;
			VramDrv::Scope vram_drv(VramDrv::CatSparseBuf); // (VRAM-DRV)
			// (Refused: release passes and more tries, then the clear out-of-memory message, MemGuard.)
			for (int attempt = 0; VULKAN_HPP_DEFAULT_DISPATCHER.vkAllocateMemory(static_cast<VkDevice>(m_graphics->device),
			                                                                     &allocate, nullptr, &chunk) != VK_SUCCESS;
			     ++attempt) {
				if (!MemGuard::ShouldRetry("sparse buffer memory (vkAllocateMemory)", allocate.allocationSize, attempt))
					MemGuard::FatalOutOfMemory("sparse buffer memory (vkAllocateMemory)", allocate.allocationSize);
			}
			sparse.chunks.push_back(chunk);
			sparse.free_in_chunk = SparseChunkPages;
		}
		const uint64_t slot = SparseChunkPages - sparse.free_in_chunk--;
		binds.push_back({page * sparse.page_size, sparse.page_size, sparse.chunks.back(), slot * sparse.page_size, 0});
		sparse.resident[page] = 1;
	}
	if (binds.empty()) return;
	VkSparseBufferMemoryBindInfo buffer_bind {static_cast<VkBuffer>(m_buffer), static_cast<uint32_t>(binds.size()),
	                                          binds.data()};
	const uint64_t                signal = ++sparse.value;
	VkTimelineSemaphoreSubmitInfo timeline {VK_STRUCTURE_TYPE_TIMELINE_SEMAPHORE_SUBMIT_INFO};
	timeline.signalSemaphoreValueCount = 1;
	timeline.pSignalSemaphoreValues    = &signal;
	VkBindSparseInfo info {VK_STRUCTURE_TYPE_BIND_SPARSE_INFO};
	info.pNext                = &timeline;
	info.bufferBindCount      = 1;
	info.pBufferBinds         = &buffer_bind;
	info.signalSemaphoreCount = 1;
	info.pSignalSemaphores    = &sparse.timeline;
	VkResult result           = VK_SUCCESS;
	{
		// (The queue the recording worker submits on, and not through the recording layer: its direct call first drains
		// the stream, whose submissions wait for this lock.)
		Common::LockGuard lock(m_graphics->queue_mutex);
#ifdef KYTY_LOCAL_VULKAN_RECORDING
		const auto& dispatch = LocalVulkanRecording::DirectDispatch();
#else
		const auto& dispatch = VULKAN_HPP_DEFAULT_DISPATCHER;
#endif
		result = dispatch.vkQueueBindSparse(static_cast<VkQueue>(m_graphics->queue), 1, &info, VK_NULL_HANDLE);
	}
	if (result == VK_ERROR_DEVICE_LOST) DeviceFault::Report();
	EXIT_NOT_IMPLEMENTED(result != VK_SUCCESS);
	// The submission of what is recorded next (the zeroing below, the caller's writes) waits for the binding on the GPU:
	// binding operations keep no order with command buffers but through semaphores. (A wait here, on the CPU, behind
	// everything queued before it: 1-1 loading 14 -> 141 s.) Earlier submissions see the pages bound or not, zero
	// either way (strict residency).
	Scheduler().WaitBeforeNextSubmit(vk::Semaphore(sparse.timeline), signal);
	// New memory, zeroed: an entry nobody wrote is a page no buffer holds.
	for (const auto& bind: binds) Fill(bind.resourceOffset, std::min(bind.size, m_size - bind.resourceOffset) & ~uint64_t {3}, 0);
}

StreamBuffer::StreamBuffer(GraphicContext& graphics, CommandScheduler& scheduler, MemoryUsage usage,
                           uint64_t size, vk::BufferUsageFlags flags)
    : Buffer(graphics, scheduler, usage, 0, flags, size),
      m_current_watches(WATCHES_INITIAL_RESERVE), m_previous_watches(WATCHES_INITIAL_RESERVE) {}

bool StreamBuffer::NormalizeReservation(bool coherent, uint64_t atom, uint64_t& size,
                                        uint64_t& alignment) {
	if (coherent) {
		return true;
	}
	if (!AlignUp(size, atom, size)) {
		return false;
	}
	const auto divisor = std::gcd(alignment, atom);
	if (alignment != 0 && alignment / divisor > UINT64_MAX / atom) {
		return false;
	}
	alignment = alignment == 0 ? atom : alignment / divisor * atom;
	return true;
}

std::pair<uint8_t*, uint64_t> StreamBuffer::Map(uint64_t size, uint64_t alignment,
                                                bool allow_wait) {
	if (PGrab::Necesita(PGrab::Punto::Subida)) return std::pair<uint8_t*, uint64_t> {nullptr, 0}; // (PROHIBIDO GRABAR: antes de tocar estado)
	if (Mapped().empty()) {
		return {nullptr, 0};
	}
	uint64_t   mapped_size = size;
	const auto atom        = Graphics().physical_device_properties.limits.nonCoherentAtomSize;
	if (!NormalizeReservation(IsCoherent(), atom, mapped_size, alignment)) {
		return {nullptr, 0};
	}
	if (mapped_size > Size()) {
		return {nullptr, 0};
	}

	uint64_t aligned_offset = 0;
	if (!AlignUp(m_offset, alignment, aligned_offset)) {
		return {nullptr, 0};
	}

	const bool wrap = aligned_offset > Size() - mapped_size;
	if (wrap) {
		aligned_offset = 0;
	}

	auto wait_cursor = wrap ? size_t {0} : m_wait_cursor;
	auto wait_bound  = wrap ? uint64_t {0} : m_wait_bound;
	auto invalidation_mark =
	    wrap ? std::optional<size_t> {m_current_watch_cursor} : m_invalidation_mark;
	auto& pending_watches = wrap ? m_current_watches : m_previous_watches;
	if (!WaitPendingOperations(pending_watches, invalidation_mark, aligned_offset + mapped_size,
	                           allow_wait, wait_cursor, wait_bound)) {
		return {nullptr, 0};
	}

	if (wrap) {
		m_invalidation_mark    = invalidation_mark;
		m_current_watch_cursor = 0;
		std::swap(m_previous_watches, m_current_watches);
	}
	m_wait_cursor = wait_cursor;
	m_wait_bound  = wait_bound;
	m_offset      = aligned_offset;
	m_mapped_size = mapped_size;
	return {Mapped().data() + m_offset, m_offset};
}

void StreamBuffer::Commit() {
	if (PGrab::Necesita(PGrab::Punto::Subida)) return; // (PROHIBIDO GRABAR: antes de tocar estado)
	if (Usage() != MemoryUsage::Download && m_mapped_size != 0) {
		Flush(m_offset, m_mapped_size);
	}

	m_offset += m_mapped_size;
	const auto tick = Scheduler().CurrentTick();
	if (m_current_watch_cursor != 0 && m_current_watches[m_current_watch_cursor - 1].tick == tick) {
		m_current_watches[m_current_watch_cursor - 1].upper_bound = m_offset;
		return;
	}
	if (m_current_watch_cursor + 1 >= m_current_watches.size()) {
		m_current_watches.resize(m_current_watches.size() + WATCHES_RESERVE_CHUNK);
	}
	auto& watch       = m_current_watches[m_current_watch_cursor++];
	watch.upper_bound = m_offset;
	watch.tick        = tick;
}

void StreamBuffer::ResolvePendingTicks(uint64_t pending, uint64_t tick) noexcept {
	if (PGrab::Necesita(PGrab::Punto::Otro)) return; // (PROHIBIDO GRABAR: antes de tocar estado)
	for (auto* watches: {&m_current_watches, &m_previous_watches})
		for (auto& watch: *watches)
			if (watch.tick == pending) watch.tick = tick;
}

uint64_t StreamBuffer::Copy(const void* source, uint64_t size, uint64_t alignment) {
	if (PGrab::Necesita(PGrab::Punto::Subida)) return 0; // (PROHIBIDO GRABAR: antes de tocar estado)
	EXIT_IF(source == nullptr);
	const auto [data, offset] = Map(size, alignment);
	EXIT_IF(data == nullptr);
	std::memcpy(data, source, static_cast<size_t>(size));
	Commit();
	if (auto* srcs = TejRepro::t_srcs; srcs != nullptr) { // (tej-vb: solo el trabajador con KYTY_TEJ=4)
		const auto a = reinterpret_cast<uint64_t>(source);
		srcs->emplace_back(a, a + size);
	}
	// (tej-repro A3b, KYTY_TEJ=3) hash del ORIGEN (memoria del host), nunca del anillo mapeado (combinado en escritura)
	if (TejRepro::t_rec || TejRepro::t_note) // (A4: t_note, apuntar tambien entre paquetes muestreados)
		TejRepro::ContentNote(reinterpret_cast<uint64_t>(static_cast<VkBuffer>(Handle())), HasDeviceAddress() ? BufferDeviceAddress() : 0,
		                      offset, static_cast<const uint8_t*>(source), size);
	return offset;
}

bool StreamBuffer::WaitPendingOperations(const std::vector<Watch>& watches,
                                         std::optional<size_t>     invalidation_mark,
                                         uint64_t requested_upper_bound, bool allow_wait,
                                         size_t& wait_cursor, uint64_t& wait_bound) {
	if (PGrab::Necesita(PGrab::Punto::Otro)) return false; // (PROHIBIDO GRABAR: antes de tocar estado)
	if (!invalidation_mark.has_value()) {
		return true;
	}
	while (requested_upper_bound > wait_bound && wait_cursor < *invalidation_mark) {
		const auto& watch = watches[wait_cursor];
		if (!Scheduler().IsFree(watch.tick) && !allow_wait) {
			return false;
		}
		Scheduler().Wait(watch.tick);
		if (Usage() == MemoryUsage::Download) {
			Scheduler().WaitPriorityOperations(watch.tick);
		}
		wait_bound = watch.upper_bound;
		++wait_cursor;
	}
	return true;
}

} // namespace Libs::Graphics
