#pragma once
// (monton-censo) The Vulkan driver's host memory by scope: VkAllocationCallbacks for vkCreateDevice / vkDestroyDevice
// (vulkanWindow.cpp), only with KYTY_MONTON_CENSO=1 (KYTY_MONTON_CENSO_VK=0 leaves them out). See monton-censo.h.
#if defined(_WIN32)
#include "monton-censo.h"
#include <vulkan/vulkan.h>
#include <malloc.h>

namespace MontonCenso {

struct VkHeader {
	uint64_t size;
	uint32_t scope;
	uint32_t pad;
};
static_assert(sizeof(VkHeader) == 16);
inline void* VKAPI_CALL VkAlloc(void* /*user*/, size_t size, size_t alignment, VkSystemAllocationScope scope) {
	const size_t align = alignment < 16 ? 16 : alignment;
	auto*        base  = static_cast<uint8_t*>(_aligned_offset_malloc(size + sizeof(VkHeader), align, sizeof(VkHeader)));
	if (base == nullptr) return nullptr;
	const uint32_t s = static_cast<uint32_t>(scope) < 5 ? static_cast<uint32_t>(scope) : 4;
	*reinterpret_cast<VkHeader*>(base) = {size, s, 0};
	g_vk_live[s].fetch_add(static_cast<int64_t>(size), std::memory_order_relaxed);
	g_vk_count[s].fetch_add(1, std::memory_order_relaxed);
	g_vk_calls.fetch_add(1, std::memory_order_relaxed);
	return base + sizeof(VkHeader);
}
inline void VKAPI_CALL VkFree(void* /*user*/, void* memory) {
	if (memory == nullptr) return;
	auto*           base = static_cast<uint8_t*>(memory) - sizeof(VkHeader);
	const VkHeader& h    = *reinterpret_cast<VkHeader*>(base);
	g_vk_live[h.scope].fetch_sub(static_cast<int64_t>(h.size), std::memory_order_relaxed);
	g_vk_count[h.scope].fetch_sub(1, std::memory_order_relaxed);
	_aligned_free(base);
}
inline void* VKAPI_CALL VkRealloc(void* user, void* original, size_t size, size_t alignment, VkSystemAllocationScope scope) {
	if (original == nullptr) return VkAlloc(user, size, alignment, scope);
	if (size == 0) {
		VkFree(user, original);
		return nullptr;
	}
	void* fresh = VkAlloc(user, size, alignment, scope);
	if (fresh == nullptr) return nullptr; // (the original stays valid, as the spec asks)
	const uint64_t old = reinterpret_cast<VkHeader*>(static_cast<uint8_t*>(original) - sizeof(VkHeader))->size;
	std::memcpy(fresh, original, static_cast<size_t>(old < size ? old : size));
	VkFree(user, original);
	return fresh;
}
inline void VKAPI_CALL VkInternalAlloc(void* /*user*/, size_t size, VkInternalAllocationType /*type*/, VkSystemAllocationScope /*scope*/) {
	g_vk_live[5].fetch_add(static_cast<int64_t>(size), std::memory_order_relaxed);
	g_vk_count[5].fetch_add(1, std::memory_order_relaxed);
}
inline void VKAPI_CALL VkInternalFree(void* /*user*/, size_t size, VkInternalAllocationType /*type*/, VkSystemAllocationScope /*scope*/) {
	g_vk_live[5].fetch_sub(static_cast<int64_t>(size), std::memory_order_relaxed);
	g_vk_count[5].fetch_sub(1, std::memory_order_relaxed);
}
// The callbacks for vkCreateDevice and its vkDestroyDevice (the same answer for both: decided once), or nullptr.
inline const VkAllocationCallbacks* VkCallbacks() {
	static const VkAllocationCallbacks* callbacks = []() -> const VkAllocationCallbacks* {
		if (!EnvIs("KYTY_MONTON_CENSO", '1') || EnvIs("KYTY_MONTON_CENSO_VK", '0')) return nullptr;
		static VkAllocationCallbacks c {};
		c.pfnAllocation         = &VkAlloc;
		c.pfnReallocation       = &VkRealloc;
		c.pfnFree               = &VkFree;
		c.pfnInternalAllocation = &VkInternalAlloc;
		c.pfnInternalFree       = &VkInternalFree;
		g_vk_on.store(true, std::memory_order_relaxed);
		return &c;
	}();
	return callbacks;
}

} // namespace MontonCenso
#endif
