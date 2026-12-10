#include "graphics/host_gpu/ringNative.h"

#include "common/assert.h"
#include "common/hostException.h"
#include "graphics/host_gpu/graphicContext.h"

#include <atomic>
#include <chrono>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <mutex>
#include <vector>

#if KYTY_PLATFORM == KYTY_PLATFORM_WINDOWS
#include <windows.h>
#endif

namespace Libs::Graphics::RingNative {

namespace {

struct Live {
	uint64_t       vaddr  = 0;
	uint64_t       size   = 0;
	VkDeviceMemory memory = VK_NULL_HANDLE;
};

std::mutex                  g_mutex;
std::vector<Live>           g_live;
std::vector<VkDeviceMemory> g_retired; // unmapped; freed at the next placement (GPU long done) or never
std::atomic<uint64_t>       g_generation {1};
std::atomic<GraphicContext*> g_graphics {nullptr};
std::atomic<uint64_t>       g_placed_bytes {0};
std::atomic<uint32_t>       g_refusals {0};
const char*                 g_last_refusal = "none yet";

void Refuse(uint64_t vaddr, uint64_t size, const char* why) {
	g_last_refusal = why;
	if (g_refusals.fetch_add(1) < 8) {
		std::fprintf(stderr, "[ring-native] 0x%llx+%llu MB stays a normal view: %s\n",
		             static_cast<unsigned long long>(vaddr), static_cast<unsigned long long>(size >> 20u), why);
	}
}

uint32_t FindType(const GraphicContext& g) {
	const auto& p    = g.physical_device_memory_properties;
	const auto  want = VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT | VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT |
	                  VK_MEMORY_PROPERTY_HOST_COHERENT_BIT;
	uint32_t best = UINT32_MAX;
	uint64_t best_heap = 0;
	for (uint32_t i = 0; i < p.memoryTypeCount; i++) {
		const auto flags = static_cast<VkMemoryPropertyFlags>(p.memoryTypes[i].propertyFlags);
		if ((flags & want) != want) {
			continue;
		}
		const auto heap = static_cast<uint64_t>(p.memoryHeaps[p.memoryTypes[i].heapIndex].size);
		// The big heap (resizable BAR), not the 256 MB window.
		if (best == UINT32_MAX || heap > best_heap) {
			best      = i;
			best_heap = heap;
		}
	}
	return (best != UINT32_MAX && best_heap > (uint64_t {1} << 30u)) ? best : UINT32_MAX;
}

#if KYTY_PLATFORM == KYTY_PLATFORM_WINDOWS
using VirtualAlloc2_t = PVOID(WINAPI*)(HANDLE, PVOID, SIZE_T, ULONG, ULONG, MEM_EXTENDED_PARAMETER*, ULONG);
VirtualAlloc2_t ResolveVirtualAlloc2() {
	static auto fn = reinterpret_cast<VirtualAlloc2_t>(
	    GetProcAddress(GetModuleHandleA("kernelbase.dll"), "VirtualAlloc2"));
	return fn;
}
#ifndef MEM_RESERVE_PLACEHOLDER
#define MEM_RESERVE_PLACEHOLDER 0x00040000
#endif
#ifndef MEM_PRESERVE_PLACEHOLDER
#define MEM_PRESERVE_PLACEHOLDER 0x00000002
#endif
bool ReservePlaceholder(uint64_t vaddr, uint64_t size) {
	auto* va2 = ResolveVirtualAlloc2();
	if (va2 == nullptr) {
		return false;
	}
	void* p = va2(GetCurrentProcess(), reinterpret_cast<void*>(vaddr), size, MEM_RESERVE | MEM_RESERVE_PLACEHOLDER,
	              PAGE_NOACCESS, nullptr, 0);
	return p == reinterpret_cast<void*>(vaddr);
}
#endif

bool PlacedMap(GraphicContext& g, VkDeviceMemory memory, uint64_t vaddr) {
	const auto device = static_cast<VkDevice>(g.device);
	auto       map2   = reinterpret_cast<PFN_vkMapMemory2KHR>(VULKAN_HPP_DEFAULT_DISPATCHER.vkGetDeviceProcAddr(device, "vkMapMemory2KHR"));
	if (map2 == nullptr) {
		return false;
	}
	VkMemoryMapPlacedInfoEXT placed {};
	placed.sType          = VK_STRUCTURE_TYPE_MEMORY_MAP_PLACED_INFO_EXT;
	placed.pPlacedAddress = reinterpret_cast<void*>(vaddr);
	VkMemoryMapInfoKHR info {};
	info.sType  = VK_STRUCTURE_TYPE_MEMORY_MAP_INFO_KHR;
	info.pNext  = &placed;
	info.flags  = VK_MEMORY_MAP_PLACED_BIT_EXT;
	info.memory = memory;
	info.offset = 0;
	info.size   = VK_WHOLE_SIZE;
	void* data  = nullptr;
	return map2(device, &info, &data) == VK_SUCCESS && data == reinterpret_cast<void*>(vaddr);
}

void Unmap(GraphicContext& g, VkDeviceMemory memory) {
	const auto device = static_cast<VkDevice>(g.device);
	auto unmap2 = reinterpret_cast<PFN_vkUnmapMemory2KHR>(VULKAN_HPP_DEFAULT_DISPATCHER.vkGetDeviceProcAddr(device, "vkUnmapMemory2KHR"));
	if (unmap2 != nullptr) {
		VkMemoryUnmapInfoKHR info {};
		info.sType  = VK_STRUCTURE_TYPE_MEMORY_UNMAP_INFO_KHR;
		info.memory = memory;
		(void)unmap2(device, &info);
	} else {
		VULKAN_HPP_DEFAULT_DISPATCHER.vkUnmapMemory(device, memory);
	}
}

} // namespace

bool Enabled() noexcept {
	static const bool on = [] {
		const char* v = std::getenv("KYTY_WOLV_RING_NATIVE");
		return v == nullptr || v[0] != '0';
	}();
	return on;
}

bool Wanted(uint64_t vaddr, uint64_t size) noexcept {
	static const std::pair<uint64_t, uint64_t> range = [] {
		std::pair<uint64_t, uint64_t> r {0x12c0000000ull, 0x12c8000000ull};
		if (const char* s = std::getenv("KYTY_WOLV_RING_NATIVE_RANGE"); s != nullptr) {
			char* end = nullptr;
			r.first   = std::strtoull(s, &end, 16);
			r.second  = (end != nullptr && *end == '-') ? std::strtoull(end + 1, nullptr, 16) : r.first;
		}
		return r;
	}();
	return Enabled() && size != 0 && vaddr >= range.first && vaddr + size <= range.second;
}

void SetGraphics(GraphicContext* graphics) noexcept {
	g_graphics.store(graphics, std::memory_order_release);
	if (graphics != nullptr && Enabled()) {
		std::fprintf(stderr,
		             "[ring-native] device: VK_EXT_map_memory_placed %s, placed alignment 0x%llx, "
		             "device-local host-visible coherent type %s\n",
		             graphics->map_memory_placed_enabled ? "on" : "NOT AVAILABLE",
		             static_cast<unsigned long long>(graphics->min_placed_memory_map_alignment),
		             FindType(*graphics) != UINT32_MAX ? "found (resizable BAR)" : "NOT FOUND (no resizable BAR)");
	}
}

bool MapPlaced(uint64_t vaddr, uint64_t size, const uint8_t* init) noexcept {
#if KYTY_PLATFORM == KYTY_PLATFORM_WINDOWS
	auto* g = g_graphics.load(std::memory_order_acquire);
	if (g == nullptr) {
		Refuse(vaddr, size, "mapped before the Vulkan device exists");
		return false;
	}
	if (!g->map_memory_placed_enabled) {
		Refuse(vaddr, size, "the driver has no VK_EXT_map_memory_placed");
		return false;
	}
	const uint64_t align = std::max<uint64_t>(g->min_placed_memory_map_alignment, 4096u);
	if (vaddr % align != 0 || size % align != 0) {
		Refuse(vaddr, size, "range not aligned to the placed-map alignment");
		return false;
	}
	const auto type = FindType(*g);
	if (type == UINT32_MAX) {
		Refuse(vaddr, size, "no device-local host-visible coherent memory (resizable BAR off)");
		return false;
	}
	const auto device = static_cast<VkDevice>(g->device);
	std::lock_guard lock(g_mutex);
	for (auto m: g_retired) {
		VULKAN_HPP_DEFAULT_DISPATCHER.vkFreeMemory(device, m, nullptr);
	}
	g_retired.clear();
	VkMemoryAllocateFlagsInfo flags {};
	flags.sType = VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_FLAGS_INFO;
	flags.flags = VK_MEMORY_ALLOCATE_DEVICE_ADDRESS_BIT;
	VkMemoryAllocateInfo allocate {};
	allocate.sType           = VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO;
	allocate.pNext           = &flags;
	allocate.allocationSize  = size;
	allocate.memoryTypeIndex = type;
	VkDeviceMemory memory    = VK_NULL_HANDLE;
	if (VULKAN_HPP_DEFAULT_DISPATCHER.vkAllocateMemory(device, &allocate, nullptr, &memory) != VK_SUCCESS) {
		Refuse(vaddr, size, "vkAllocateMemory refused");
		return false;
	}
	// 1) over the placeholder; 2) the placeholder released, then the placement.
	bool ok = PlacedMap(*g, memory, vaddr);
	if (!ok && VirtualFree(reinterpret_cast<void*>(vaddr), 0, MEM_RELEASE) != 0) {
		ok = PlacedMap(*g, memory, vaddr);
		if (!ok) {
			EXIT_IF(!ReservePlaceholder(vaddr, size));
		}
	}
	if (!ok) {
		VULKAN_HPP_DEFAULT_DISPATCHER.vkFreeMemory(device, memory, nullptr);
		Refuse(vaddr, size, "the driver refused the placement at the guest address");
		return false;
	}
	if (init != nullptr) {
		std::memcpy(reinterpret_cast<void*>(vaddr), init, size);
	} else {
		std::memset(reinterpret_cast<void*>(vaddr), 0, size);
	}
	g_live.push_back({vaddr, size, memory});
	g_placed_bytes.fetch_add(size);
	g_generation.fetch_add(1);
	Common::HostException::SetWatchRange(vaddr, vaddr + size);
	std::fprintf(stderr, "[ring-native] 0x%llx+%llu MB placed in video memory at its guest address (type %u)\n",
	             static_cast<unsigned long long>(vaddr), static_cast<unsigned long long>(size >> 20u), type);
	return true;
#else
	(void)vaddr;
	(void)size;
	(void)init;
	return false;
#endif
}

bool UnmapPlaced(uint64_t vaddr, uint64_t size, uint8_t* out) noexcept {
#if KYTY_PLATFORM == KYTY_PLATFORM_WINDOWS
	auto* g = g_graphics.load(std::memory_order_acquire);
	std::lock_guard lock(g_mutex);
	for (auto it = g_live.begin(); it != g_live.end(); ++it) {
		if (it->vaddr != vaddr || it->size != size) {
			continue;
		}
		if (out != nullptr) {
			std::memcpy(out, reinterpret_cast<const void*>(vaddr), size);
		}
		Unmap(*g, it->memory);
		// The range must be a placeholder again for the address space.
		MEMORY_BASIC_INFORMATION mbi {};
		if (VirtualQuery(reinterpret_cast<void*>(vaddr), &mbi, sizeof(mbi)) != 0 && mbi.State != MEM_FREE) {
			(void)VirtualFree(reinterpret_cast<void*>(vaddr), 0, MEM_RELEASE);
		}
		EXIT_IF(!ReservePlaceholder(vaddr, size));
		g_retired.push_back(it->memory);
		g_placed_bytes.fetch_sub(size);
		g_live.erase(it);
		g_generation.fetch_add(1);
		Common::HostException::SetWatchRange(0, 0);
		std::fprintf(stderr, "[ring-native] 0x%llx+%llu MB unmapped (bytes back to the section)\n",
		             static_cast<unsigned long long>(vaddr), static_cast<unsigned long long>(size >> 20u));
		return true;
	}
#else
	(void)vaddr;
	(void)size;
	(void)out;
#endif
	return false;
}

bool Find(uint64_t vaddr, uint64_t size, Placement* out) noexcept {
	if (g_placed_bytes.load(std::memory_order_relaxed) == 0) {
		return false;
	}
	std::lock_guard lock(g_mutex);
	for (const auto& l: g_live) {
		if (vaddr < l.vaddr + l.size && l.vaddr < vaddr + size) {
			if (out != nullptr) {
				*out = {l.vaddr, l.size, reinterpret_cast<void*>(l.memory), g_generation.load()};
			}
			return true;
		}
	}
	return false;
}

uint64_t Generation() noexcept {
	return g_generation.load(std::memory_order_acquire);
}

void Report() noexcept {
	if (!Enabled()) {
		return;
	}
	using Clock = std::chrono::steady_clock;
	static auto     last   = Clock::now();
	static uint64_t last_f = 0;
	const auto      now    = Clock::now();
	const double    secs   = std::chrono::duration<double>(now - last).count();
	if (secs < 5.0) {
		return;
	}
	const auto faults = Common::HostException::WatchRangeFaults();
	std::fprintf(stderr, "[ring-native] %llu MB native (%zu ranges), write faults left in it %.0f/s, all write faults %.0f/s%s%s\n",
	             static_cast<unsigned long long>(g_placed_bytes.load() >> 20u), g_live.size(),
	             static_cast<double>(faults.first - last_f) / secs,
	             static_cast<double>(Common::HostException::TakeWriteFaults()) / secs,
	             g_placed_bytes.load() == 0 ? "; not native: " : "",
	             g_placed_bytes.load() == 0 ? g_last_refusal : "");
	last_f = faults.first;
	last   = now;
}

} // namespace Libs::Graphics::RingNative
