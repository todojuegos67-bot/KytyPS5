// Generated; edit generate-vulkan-recording.py, not this file.
static VKAPI_ATTR VkResult VKAPI_CALL Wrapped_vkCreateInstance(const VkInstanceCreateInfo* pCreateInfo, const VkAllocationCallbacks* pAllocator, VkInstance* pInstance) {
    BeforeDirect();
    return original.vkCreateInstance(pCreateInfo, pAllocator, pInstance);
}
static VKAPI_ATTR void VKAPI_CALL Wrapped_vkDestroyInstance(VkInstance instance, const VkAllocationCallbacks* pAllocator) {
    BeforeDirect();
    return original.vkDestroyInstance(instance, pAllocator);
}
static VKAPI_ATTR VkResult VKAPI_CALL Wrapped_vkEnumeratePhysicalDevices(VkInstance instance, uint32_t* pPhysicalDeviceCount, VkPhysicalDevice* pPhysicalDevices) {
    BeforeDirect();
    return original.vkEnumeratePhysicalDevices(instance, pPhysicalDeviceCount, pPhysicalDevices);
}
static VKAPI_ATTR void VKAPI_CALL Wrapped_vkGetPhysicalDeviceFeatures(VkPhysicalDevice physicalDevice, VkPhysicalDeviceFeatures* pFeatures) {
    BeforeDirect();
    return original.vkGetPhysicalDeviceFeatures(physicalDevice, pFeatures);
}
static VKAPI_ATTR void VKAPI_CALL Wrapped_vkGetPhysicalDeviceFormatProperties(VkPhysicalDevice physicalDevice, VkFormat format, VkFormatProperties* pFormatProperties) {
    BeforeDirect();
    return original.vkGetPhysicalDeviceFormatProperties(physicalDevice, format, pFormatProperties);
}
static VKAPI_ATTR VkResult VKAPI_CALL Wrapped_vkGetPhysicalDeviceImageFormatProperties(VkPhysicalDevice physicalDevice, VkFormat format, VkImageType type, VkImageTiling tiling, VkImageUsageFlags usage, VkImageCreateFlags flags, VkImageFormatProperties* pImageFormatProperties) {
    BeforeDirect();
    return original.vkGetPhysicalDeviceImageFormatProperties(physicalDevice, format, type, tiling, usage, flags, pImageFormatProperties);
}
static VKAPI_ATTR void VKAPI_CALL Wrapped_vkGetPhysicalDeviceProperties(VkPhysicalDevice physicalDevice, VkPhysicalDeviceProperties* pProperties) {
    BeforeDirect();
    return original.vkGetPhysicalDeviceProperties(physicalDevice, pProperties);
}
static VKAPI_ATTR void VKAPI_CALL Wrapped_vkGetPhysicalDeviceQueueFamilyProperties(VkPhysicalDevice physicalDevice, uint32_t* pQueueFamilyPropertyCount, VkQueueFamilyProperties* pQueueFamilyProperties) {
    BeforeDirect();
    return original.vkGetPhysicalDeviceQueueFamilyProperties(physicalDevice, pQueueFamilyPropertyCount, pQueueFamilyProperties);
}
static VKAPI_ATTR void VKAPI_CALL Wrapped_vkGetPhysicalDeviceMemoryProperties(VkPhysicalDevice physicalDevice, VkPhysicalDeviceMemoryProperties* pMemoryProperties) {
    BeforeDirect();
    return original.vkGetPhysicalDeviceMemoryProperties(physicalDevice, pMemoryProperties);
}
static VKAPI_ATTR PFN_vkVoidFunction VKAPI_CALL Wrapped_vkGetInstanceProcAddr(VkInstance instance, const char* pName) {
    BeforeDirect();
    return original.vkGetInstanceProcAddr(instance, pName);
}
static VKAPI_ATTR PFN_vkVoidFunction VKAPI_CALL Wrapped_vkGetDeviceProcAddr(VkDevice device, const char* pName) {
    BeforeDirect();
    return original.vkGetDeviceProcAddr(device, pName);
}
static VKAPI_ATTR VkResult VKAPI_CALL Wrapped_vkCreateDevice(VkPhysicalDevice physicalDevice, const VkDeviceCreateInfo* pCreateInfo, const VkAllocationCallbacks* pAllocator, VkDevice* pDevice) {
    BeforeDirect();
    return original.vkCreateDevice(physicalDevice, pCreateInfo, pAllocator, pDevice);
}
static VKAPI_ATTR void VKAPI_CALL Wrapped_vkDestroyDevice(VkDevice device, const VkAllocationCallbacks* pAllocator) {
    BeforeDirect();
    return original.vkDestroyDevice(device, pAllocator);
}
static VKAPI_ATTR VkResult VKAPI_CALL Wrapped_vkEnumerateInstanceExtensionProperties(const char* pLayerName, uint32_t* pPropertyCount, VkExtensionProperties* pProperties) {
    BeforeDirect();
    return original.vkEnumerateInstanceExtensionProperties(pLayerName, pPropertyCount, pProperties);
}
static VKAPI_ATTR VkResult VKAPI_CALL Wrapped_vkEnumerateDeviceExtensionProperties(VkPhysicalDevice physicalDevice, const char* pLayerName, uint32_t* pPropertyCount, VkExtensionProperties* pProperties) {
    BeforeDirect();
    return original.vkEnumerateDeviceExtensionProperties(physicalDevice, pLayerName, pPropertyCount, pProperties);
}
static VKAPI_ATTR VkResult VKAPI_CALL Wrapped_vkEnumerateInstanceLayerProperties(uint32_t* pPropertyCount, VkLayerProperties* pProperties) {
    BeforeDirect();
    return original.vkEnumerateInstanceLayerProperties(pPropertyCount, pProperties);
}
static VKAPI_ATTR VkResult VKAPI_CALL Wrapped_vkEnumerateDeviceLayerProperties(VkPhysicalDevice physicalDevice, uint32_t* pPropertyCount, VkLayerProperties* pProperties) {
    BeforeDirect();
    return original.vkEnumerateDeviceLayerProperties(physicalDevice, pPropertyCount, pProperties);
}
static VKAPI_ATTR void VKAPI_CALL Wrapped_vkGetDeviceQueue(VkDevice device, uint32_t queueFamilyIndex, uint32_t queueIndex, VkQueue* pQueue) {
    BeforeDirect();
    return original.vkGetDeviceQueue(device, queueFamilyIndex, queueIndex, pQueue);
}
static VKAPI_ATTR VkResult VKAPI_CALL Wrapped_vkQueueSubmit(VkQueue queue, uint32_t submitCount, const VkSubmitInfo* pSubmits, VkFence fence) {
    BeforeDirect();
    return original.vkQueueSubmit(queue, submitCount, pSubmits, fence);
}
static VKAPI_ATTR VkResult VKAPI_CALL Wrapped_vkQueueWaitIdle(VkQueue queue) {
    BeforeDirect();
    return original.vkQueueWaitIdle(queue);
}
static VKAPI_ATTR VkResult VKAPI_CALL Wrapped_vkDeviceWaitIdle(VkDevice device) {
    BeforeDirect();
    return original.vkDeviceWaitIdle(device);
}
static VKAPI_ATTR VkResult VKAPI_CALL Wrapped_vkAllocateMemory(VkDevice device, const VkMemoryAllocateInfo* pAllocateInfo, const VkAllocationCallbacks* pAllocator, VkDeviceMemory* pMemory) {
    BeforeDirect();
    return original.vkAllocateMemory(device, pAllocateInfo, pAllocator, pMemory);
}
static VKAPI_ATTR void VKAPI_CALL Wrapped_vkFreeMemory(VkDevice device, VkDeviceMemory memory, const VkAllocationCallbacks* pAllocator) {
    BeforeDirect();
    return original.vkFreeMemory(device, memory, pAllocator);
}
static VKAPI_ATTR VkResult VKAPI_CALL Wrapped_vkMapMemory(VkDevice device, VkDeviceMemory memory, VkDeviceSize offset, VkDeviceSize size, VkMemoryMapFlags flags, void** ppData) {
    BeforeDirect();
    return original.vkMapMemory(device, memory, offset, size, flags, ppData);
}
static VKAPI_ATTR void VKAPI_CALL Wrapped_vkUnmapMemory(VkDevice device, VkDeviceMemory memory) {
    BeforeDirect();
    return original.vkUnmapMemory(device, memory);
}
static VKAPI_ATTR VkResult VKAPI_CALL Wrapped_vkFlushMappedMemoryRanges(VkDevice device, uint32_t memoryRangeCount, const VkMappedMemoryRange* pMemoryRanges) {
    BeforeDirect();
    return original.vkFlushMappedMemoryRanges(device, memoryRangeCount, pMemoryRanges);
}
static VKAPI_ATTR VkResult VKAPI_CALL Wrapped_vkInvalidateMappedMemoryRanges(VkDevice device, uint32_t memoryRangeCount, const VkMappedMemoryRange* pMemoryRanges) {
    BeforeDirect();
    return original.vkInvalidateMappedMemoryRanges(device, memoryRangeCount, pMemoryRanges);
}
static VKAPI_ATTR void VKAPI_CALL Wrapped_vkGetDeviceMemoryCommitment(VkDevice device, VkDeviceMemory memory, VkDeviceSize* pCommittedMemoryInBytes) {
    BeforeDirect();
    return original.vkGetDeviceMemoryCommitment(device, memory, pCommittedMemoryInBytes);
}
static VKAPI_ATTR VkResult VKAPI_CALL Wrapped_vkBindBufferMemory(VkDevice device, VkBuffer buffer, VkDeviceMemory memory, VkDeviceSize memoryOffset) {
    BeforeDirect();
    return original.vkBindBufferMemory(device, buffer, memory, memoryOffset);
}
static VKAPI_ATTR VkResult VKAPI_CALL Wrapped_vkBindImageMemory(VkDevice device, VkImage image, VkDeviceMemory memory, VkDeviceSize memoryOffset) {
    BeforeDirect();
    return original.vkBindImageMemory(device, image, memory, memoryOffset);
}
static VKAPI_ATTR void VKAPI_CALL Wrapped_vkGetBufferMemoryRequirements(VkDevice device, VkBuffer buffer, VkMemoryRequirements* pMemoryRequirements) {
    BeforeDirect();
    return original.vkGetBufferMemoryRequirements(device, buffer, pMemoryRequirements);
}
static VKAPI_ATTR void VKAPI_CALL Wrapped_vkGetImageMemoryRequirements(VkDevice device, VkImage image, VkMemoryRequirements* pMemoryRequirements) {
    BeforeDirect();
    return original.vkGetImageMemoryRequirements(device, image, pMemoryRequirements);
}
static VKAPI_ATTR void VKAPI_CALL Wrapped_vkGetImageSparseMemoryRequirements(VkDevice device, VkImage image, uint32_t* pSparseMemoryRequirementCount, VkSparseImageMemoryRequirements* pSparseMemoryRequirements) {
    BeforeDirect();
    return original.vkGetImageSparseMemoryRequirements(device, image, pSparseMemoryRequirementCount, pSparseMemoryRequirements);
}
static VKAPI_ATTR void VKAPI_CALL Wrapped_vkGetPhysicalDeviceSparseImageFormatProperties(VkPhysicalDevice physicalDevice, VkFormat format, VkImageType type, VkSampleCountFlagBits samples, VkImageUsageFlags usage, VkImageTiling tiling, uint32_t* pPropertyCount, VkSparseImageFormatProperties* pProperties) {
    BeforeDirect();
    return original.vkGetPhysicalDeviceSparseImageFormatProperties(physicalDevice, format, type, samples, usage, tiling, pPropertyCount, pProperties);
}
static VKAPI_ATTR VkResult VKAPI_CALL Wrapped_vkQueueBindSparse(VkQueue queue, uint32_t bindInfoCount, const VkBindSparseInfo* pBindInfo, VkFence fence) {
    BeforeDirect();
    return original.vkQueueBindSparse(queue, bindInfoCount, pBindInfo, fence);
}
static VKAPI_ATTR VkResult VKAPI_CALL Wrapped_vkCreateFence(VkDevice device, const VkFenceCreateInfo* pCreateInfo, const VkAllocationCallbacks* pAllocator, VkFence* pFence) {
    BeforeDirect();
    return original.vkCreateFence(device, pCreateInfo, pAllocator, pFence);
}
static VKAPI_ATTR void VKAPI_CALL Wrapped_vkDestroyFence(VkDevice device, VkFence fence, const VkAllocationCallbacks* pAllocator) {
    BeforeDirect();
    return original.vkDestroyFence(device, fence, pAllocator);
}
static VKAPI_ATTR VkResult VKAPI_CALL Wrapped_vkResetFences(VkDevice device, uint32_t fenceCount, const VkFence* pFences) {
    BeforeDirect();
    return original.vkResetFences(device, fenceCount, pFences);
}
static VKAPI_ATTR VkResult VKAPI_CALL Wrapped_vkGetFenceStatus(VkDevice device, VkFence fence) {
    BeforeDirect();
    return original.vkGetFenceStatus(device, fence);
}
static VKAPI_ATTR VkResult VKAPI_CALL Wrapped_vkWaitForFences(VkDevice device, uint32_t fenceCount, const VkFence* pFences, VkBool32 waitAll, uint64_t timeout) {
    BeforeDirect();
    return original.vkWaitForFences(device, fenceCount, pFences, waitAll, timeout);
}
static VKAPI_ATTR VkResult VKAPI_CALL Wrapped_vkCreateSemaphore(VkDevice device, const VkSemaphoreCreateInfo* pCreateInfo, const VkAllocationCallbacks* pAllocator, VkSemaphore* pSemaphore) {
    BeforeDirect();
    return original.vkCreateSemaphore(device, pCreateInfo, pAllocator, pSemaphore);
}
static VKAPI_ATTR void VKAPI_CALL Wrapped_vkDestroySemaphore(VkDevice device, VkSemaphore semaphore, const VkAllocationCallbacks* pAllocator) {
    BeforeDirect();
    return original.vkDestroySemaphore(device, semaphore, pAllocator);
}
static VKAPI_ATTR VkResult VKAPI_CALL Wrapped_vkCreateQueryPool(VkDevice device, const VkQueryPoolCreateInfo* pCreateInfo, const VkAllocationCallbacks* pAllocator, VkQueryPool* pQueryPool) {
    BeforeDirect();
    return original.vkCreateQueryPool(device, pCreateInfo, pAllocator, pQueryPool);
}
static VKAPI_ATTR void VKAPI_CALL Wrapped_vkDestroyQueryPool(VkDevice device, VkQueryPool queryPool, const VkAllocationCallbacks* pAllocator) {
    BeforeDirect();
    return original.vkDestroyQueryPool(device, queryPool, pAllocator);
}
static VKAPI_ATTR VkResult VKAPI_CALL Wrapped_vkGetQueryPoolResults(VkDevice device, VkQueryPool queryPool, uint32_t firstQuery, uint32_t queryCount, size_t dataSize, void* pData, VkDeviceSize stride, VkQueryResultFlags flags) {
    BeforeDirect();
    return original.vkGetQueryPoolResults(device, queryPool, firstQuery, queryCount, dataSize, pData, stride, flags);
}
static VKAPI_ATTR VkResult VKAPI_CALL Wrapped_vkCreateBuffer(VkDevice device, const VkBufferCreateInfo* pCreateInfo, const VkAllocationCallbacks* pAllocator, VkBuffer* pBuffer) {
    BeforeDirect();
    return original.vkCreateBuffer(device, pCreateInfo, pAllocator, pBuffer);
}
static VKAPI_ATTR void VKAPI_CALL Wrapped_vkDestroyBuffer(VkDevice device, VkBuffer buffer, const VkAllocationCallbacks* pAllocator) {
    BeforeDirect();
    return original.vkDestroyBuffer(device, buffer, pAllocator);
}
static VKAPI_ATTR VkResult VKAPI_CALL Wrapped_vkCreateImage(VkDevice device, const VkImageCreateInfo* pCreateInfo, const VkAllocationCallbacks* pAllocator, VkImage* pImage) {
    BeforeDirect();
    return original.vkCreateImage(device, pCreateInfo, pAllocator, pImage);
}
static VKAPI_ATTR void VKAPI_CALL Wrapped_vkDestroyImage(VkDevice device, VkImage image, const VkAllocationCallbacks* pAllocator) {
    BeforeDirect();
    return original.vkDestroyImage(device, image, pAllocator);
}
static VKAPI_ATTR void VKAPI_CALL Wrapped_vkGetImageSubresourceLayout(VkDevice device, VkImage image, const VkImageSubresource* pSubresource, VkSubresourceLayout* pLayout) {
    BeforeDirect();
    return original.vkGetImageSubresourceLayout(device, image, pSubresource, pLayout);
}
static VKAPI_ATTR VkResult VKAPI_CALL Wrapped_vkCreateImageView(VkDevice device, const VkImageViewCreateInfo* pCreateInfo, const VkAllocationCallbacks* pAllocator, VkImageView* pView) {
    return original.vkCreateImageView(device, pCreateInfo, pAllocator, pView);
}
static VKAPI_ATTR void VKAPI_CALL Wrapped_vkDestroyImageView(VkDevice device, VkImageView imageView, const VkAllocationCallbacks* pAllocator) {
    auto capture = [&](Writer& writer) {
        writer.Command([=] { original.vkDestroyImageView(device, imageView, nullptr); });
    };
    if (auto* stream = pAllocator == nullptr ? (kyty_local_speculate_mode.load(std::memory_order_relaxed) != 0 && t_passive ? nullptr : RecordingStream()) : nullptr) {
        if (stream->Enqueue(capture)) { return; }
    }
    BeforeDirect();
    return original.vkDestroyImageView(device, imageView, pAllocator);
}
static VKAPI_ATTR VkResult VKAPI_CALL Wrapped_vkCreateCommandPool(VkDevice device, const VkCommandPoolCreateInfo* pCreateInfo, const VkAllocationCallbacks* pAllocator, VkCommandPool* pCommandPool) {
    BeforeDirect();
    return original.vkCreateCommandPool(device, pCreateInfo, pAllocator, pCommandPool);
}
static VKAPI_ATTR void VKAPI_CALL Wrapped_vkDestroyCommandPool(VkDevice device, VkCommandPool commandPool, const VkAllocationCallbacks* pAllocator) {
    BeforeDirect();
    return original.vkDestroyCommandPool(device, commandPool, pAllocator);
}
static VKAPI_ATTR VkResult VKAPI_CALL Wrapped_vkResetCommandPool(VkDevice device, VkCommandPool commandPool, VkCommandPoolResetFlags flags) {
    BeforeDirect();
    return original.vkResetCommandPool(device, commandPool, flags);
}
static VKAPI_ATTR VkResult VKAPI_CALL Wrapped_vkAllocateCommandBuffers(VkDevice device, const VkCommandBufferAllocateInfo* pAllocateInfo, VkCommandBuffer* pCommandBuffers) {
    BeforeDirect();
    return original.vkAllocateCommandBuffers(device, pAllocateInfo, pCommandBuffers);
}
static VKAPI_ATTR void VKAPI_CALL Wrapped_vkFreeCommandBuffers(VkDevice device, VkCommandPool commandPool, uint32_t commandBufferCount, const VkCommandBuffer* pCommandBuffers) {
    BeforeDirect();
    return original.vkFreeCommandBuffers(device, commandPool, commandBufferCount, pCommandBuffers);
}
static VKAPI_ATTR VkResult VKAPI_CALL Wrapped_vkBeginCommandBuffer(VkCommandBuffer commandBuffer, const VkCommandBufferBeginInfo* pBeginInfo) {
    if (commandBuffer == Placeholder() && t_passive) [[unlikely]] { FailPassiveSegment(); return VK_ERROR_UNKNOWN; }
    if (commandBuffer == Marker()) [[unlikely]] { FailApart(); return VK_ERROR_UNKNOWN; }
    BeforeDirect();
    return original.vkBeginCommandBuffer(commandBuffer, pBeginInfo);
}
static VKAPI_ATTR VkResult VKAPI_CALL Wrapped_vkEndCommandBuffer(VkCommandBuffer commandBuffer) {
    if (commandBuffer == Placeholder() && t_passive) [[unlikely]] { FailPassiveSegment(); return VK_ERROR_UNKNOWN; }
    if (commandBuffer == Marker()) [[unlikely]] { FailApart(); return VK_ERROR_UNKNOWN; }
    BeforeDirect();
    return original.vkEndCommandBuffer(commandBuffer);
}
static VKAPI_ATTR VkResult VKAPI_CALL Wrapped_vkResetCommandBuffer(VkCommandBuffer commandBuffer, VkCommandBufferResetFlags flags) {
    if (commandBuffer == Placeholder() && t_passive) [[unlikely]] { FailPassiveSegment(); return VK_ERROR_UNKNOWN; }
    if (commandBuffer == Marker()) [[unlikely]] { FailApart(); return VK_ERROR_UNKNOWN; }
    BeforeDirect();
    return original.vkResetCommandBuffer(commandBuffer, flags);
}
static VKAPI_ATTR void VKAPI_CALL Wrapped_vkCmdCopyBuffer(VkCommandBuffer commandBuffer, VkBuffer srcBuffer, VkBuffer dstBuffer, uint32_t regionCount, const VkBufferCopy* pRegions) {
    ++g_writing_calls;
    auto capture = [&](Writer& writer) {
        auto copied_pRegions = writer.Copy(pRegions, regionCount);
        writer.Command([=] { original.vkCmdCopyBuffer(ResolveCommand(commandBuffer), srcBuffer, dstBuffer, regionCount, copied_pRegions); });
    };
    if (auto* stream = RecordingStream()) {
        if (stream->Enqueue(capture)) { return; }
    } else if (auto* apart = ApartStream()) [[unlikely]] {
        apart->Enqueue(capture);
        return;
    }
    if (commandBuffer == Placeholder() && t_passive) [[unlikely]] { FailPassiveSegment(); return; }
    if (commandBuffer == Marker()) [[unlikely]] { FailApart(); return; }
    BeforeDirect();
    return original.vkCmdCopyBuffer(commandBuffer, srcBuffer, dstBuffer, regionCount, pRegions);
}
static VKAPI_ATTR void VKAPI_CALL Wrapped_vkCmdCopyImage(VkCommandBuffer commandBuffer, VkImage srcImage, VkImageLayout srcImageLayout, VkImage dstImage, VkImageLayout dstImageLayout, uint32_t regionCount, const VkImageCopy* pRegions) {
    ++g_writing_calls;
    auto capture = [&](Writer& writer) {
        auto copied_pRegions = writer.Copy(pRegions, regionCount);
        writer.Command([=] { original.vkCmdCopyImage(ResolveCommand(commandBuffer), srcImage, srcImageLayout, dstImage, dstImageLayout, regionCount, copied_pRegions); });
    };
    if (auto* stream = RecordingStream()) {
        if (stream->Enqueue(capture)) { return; }
    } else if (auto* apart = ApartStream()) [[unlikely]] {
        apart->Enqueue(capture);
        return;
    }
    if (commandBuffer == Placeholder() && t_passive) [[unlikely]] { FailPassiveSegment(); return; }
    if (commandBuffer == Marker()) [[unlikely]] { FailApart(); return; }
    BeforeDirect();
    return original.vkCmdCopyImage(commandBuffer, srcImage, srcImageLayout, dstImage, dstImageLayout, regionCount, pRegions);
}
static VKAPI_ATTR void VKAPI_CALL Wrapped_vkCmdCopyBufferToImage(VkCommandBuffer commandBuffer, VkBuffer srcBuffer, VkImage dstImage, VkImageLayout dstImageLayout, uint32_t regionCount, const VkBufferImageCopy* pRegions) {
    ++g_writing_calls;
    auto capture = [&](Writer& writer) {
        auto copied_pRegions = writer.Copy(pRegions, regionCount);
        writer.Command([=] { original.vkCmdCopyBufferToImage(ResolveCommand(commandBuffer), srcBuffer, dstImage, dstImageLayout, regionCount, copied_pRegions); });
    };
    if (auto* stream = RecordingStream()) {
        if (stream->Enqueue(capture)) { return; }
    } else if (auto* apart = ApartStream()) [[unlikely]] {
        apart->Enqueue(capture);
        return;
    }
    if (commandBuffer == Placeholder() && t_passive) [[unlikely]] { FailPassiveSegment(); return; }
    if (commandBuffer == Marker()) [[unlikely]] { FailApart(); return; }
    BeforeDirect();
    return original.vkCmdCopyBufferToImage(commandBuffer, srcBuffer, dstImage, dstImageLayout, regionCount, pRegions);
}
static VKAPI_ATTR void VKAPI_CALL Wrapped_vkCmdCopyImageToBuffer(VkCommandBuffer commandBuffer, VkImage srcImage, VkImageLayout srcImageLayout, VkBuffer dstBuffer, uint32_t regionCount, const VkBufferImageCopy* pRegions) {
    ++g_writing_calls;
    auto capture = [&](Writer& writer) {
        auto copied_pRegions = writer.Copy(pRegions, regionCount);
        writer.Command([=] { original.vkCmdCopyImageToBuffer(ResolveCommand(commandBuffer), srcImage, srcImageLayout, dstBuffer, regionCount, copied_pRegions); });
    };
    if (auto* stream = RecordingStream()) {
        if (stream->Enqueue(capture)) { return; }
    } else if (auto* apart = ApartStream()) [[unlikely]] {
        apart->Enqueue(capture);
        return;
    }
    if (commandBuffer == Placeholder() && t_passive) [[unlikely]] { FailPassiveSegment(); return; }
    if (commandBuffer == Marker()) [[unlikely]] { FailApart(); return; }
    BeforeDirect();
    return original.vkCmdCopyImageToBuffer(commandBuffer, srcImage, srcImageLayout, dstBuffer, regionCount, pRegions);
}
static VKAPI_ATTR void VKAPI_CALL Wrapped_vkCmdUpdateBuffer(VkCommandBuffer commandBuffer, VkBuffer dstBuffer, VkDeviceSize dstOffset, VkDeviceSize dataSize, const void* pData) {
    ++g_writing_calls;
    auto capture = [&](Writer& writer) {
        auto copied_pData = writer.Copy(pData, dataSize);
        writer.Command([=] { original.vkCmdUpdateBuffer(ResolveCommand(commandBuffer), dstBuffer, dstOffset, dataSize, copied_pData); });
    };
    if (auto* stream = RecordingStream()) {
        if (stream->Enqueue(capture)) { return; }
    } else if (auto* apart = ApartStream()) [[unlikely]] {
        apart->Enqueue(capture);
        return;
    }
    if (commandBuffer == Placeholder() && t_passive) [[unlikely]] { FailPassiveSegment(); return; }
    if (commandBuffer == Marker()) [[unlikely]] { FailApart(); return; }
    BeforeDirect();
    return original.vkCmdUpdateBuffer(commandBuffer, dstBuffer, dstOffset, dataSize, pData);
}
static VKAPI_ATTR void VKAPI_CALL Wrapped_vkCmdFillBuffer(VkCommandBuffer commandBuffer, VkBuffer dstBuffer, VkDeviceSize dstOffset, VkDeviceSize size, uint32_t data) {
    ++g_writing_calls;
    auto capture = [&](Writer& writer) {
        writer.Command([=] { original.vkCmdFillBuffer(ResolveCommand(commandBuffer), dstBuffer, dstOffset, size, data); });
    };
    if (auto* stream = RecordingStream()) {
        if (stream->Enqueue(capture)) { return; }
    } else if (auto* apart = ApartStream()) [[unlikely]] {
        apart->Enqueue(capture);
        return;
    }
    if (commandBuffer == Placeholder() && t_passive) [[unlikely]] { FailPassiveSegment(); return; }
    if (commandBuffer == Marker()) [[unlikely]] { FailApart(); return; }
    BeforeDirect();
    return original.vkCmdFillBuffer(commandBuffer, dstBuffer, dstOffset, size, data);
}
static VKAPI_ATTR void VKAPI_CALL Wrapped_vkCmdPipelineBarrier(VkCommandBuffer commandBuffer, VkPipelineStageFlags srcStageMask, VkPipelineStageFlags dstStageMask, VkDependencyFlags dependencyFlags, uint32_t memoryBarrierCount, const VkMemoryBarrier* pMemoryBarriers, uint32_t bufferMemoryBarrierCount, const VkBufferMemoryBarrier* pBufferMemoryBarriers, uint32_t imageMemoryBarrierCount, const VkImageMemoryBarrier* pImageMemoryBarriers) {
    ++g_sync_calls;
    auto capture = [&](Writer& writer) {
        auto copied_pMemoryBarriers = writer.Copy(pMemoryBarriers, memoryBarrierCount);
        auto copied_pBufferMemoryBarriers = writer.Copy(pBufferMemoryBarriers, bufferMemoryBarrierCount);
        auto copied_pImageMemoryBarriers = writer.Copy(pImageMemoryBarriers, imageMemoryBarrierCount);
        writer.Command([=] { original.vkCmdPipelineBarrier(ResolveCommand(commandBuffer), srcStageMask, dstStageMask, dependencyFlags, memoryBarrierCount, copied_pMemoryBarriers, bufferMemoryBarrierCount, copied_pBufferMemoryBarriers, imageMemoryBarrierCount, copied_pImageMemoryBarriers); });
    };
    if (auto* stream = RecordingStream()) {
        if (stream->Enqueue(capture)) { return; }
    } else if (auto* apart = ApartStream()) [[unlikely]] {
        apart->Enqueue(capture);
        return;
    }
    if (commandBuffer == Placeholder() && t_passive) [[unlikely]] { FailPassiveSegment(); return; }
    if (commandBuffer == Marker()) [[unlikely]] { FailApart(); return; }
    BeforeDirect();
    return original.vkCmdPipelineBarrier(commandBuffer, srcStageMask, dstStageMask, dependencyFlags, memoryBarrierCount, pMemoryBarriers, bufferMemoryBarrierCount, pBufferMemoryBarriers, imageMemoryBarrierCount, pImageMemoryBarriers);
}
static VKAPI_ATTR void VKAPI_CALL Wrapped_vkCmdBeginQuery(VkCommandBuffer commandBuffer, VkQueryPool queryPool, uint32_t query, VkQueryControlFlags flags) {
    auto capture = [&](Writer& writer) {
        writer.Command([=] { original.vkCmdBeginQuery(ResolveCommand(commandBuffer), queryPool, query, flags); });
    };
    if (auto* stream = RecordingStream()) {
        if (stream->Enqueue(capture)) { return; }
    } else if (auto* apart = ApartStream()) [[unlikely]] {
        apart->Enqueue(capture);
        return;
    }
    if (commandBuffer == Placeholder() && t_passive) [[unlikely]] { FailPassiveSegment(); return; }
    if (commandBuffer == Marker()) [[unlikely]] { FailApart(); return; }
    BeforeDirect();
    return original.vkCmdBeginQuery(commandBuffer, queryPool, query, flags);
}
static VKAPI_ATTR void VKAPI_CALL Wrapped_vkCmdEndQuery(VkCommandBuffer commandBuffer, VkQueryPool queryPool, uint32_t query) {
    auto capture = [&](Writer& writer) {
        writer.Command([=] { original.vkCmdEndQuery(ResolveCommand(commandBuffer), queryPool, query); });
    };
    if (auto* stream = RecordingStream()) {
        if (stream->Enqueue(capture)) { return; }
    } else if (auto* apart = ApartStream()) [[unlikely]] {
        apart->Enqueue(capture);
        return;
    }
    if (commandBuffer == Placeholder() && t_passive) [[unlikely]] { FailPassiveSegment(); return; }
    if (commandBuffer == Marker()) [[unlikely]] { FailApart(); return; }
    BeforeDirect();
    return original.vkCmdEndQuery(commandBuffer, queryPool, query);
}
static VKAPI_ATTR void VKAPI_CALL Wrapped_vkCmdResetQueryPool(VkCommandBuffer commandBuffer, VkQueryPool queryPool, uint32_t firstQuery, uint32_t queryCount) {
    auto capture = [&](Writer& writer) {
        writer.Command([=] { original.vkCmdResetQueryPool(ResolveCommand(commandBuffer), queryPool, firstQuery, queryCount); });
    };
    if (auto* stream = RecordingStream()) {
        if (stream->Enqueue(capture)) { return; }
    } else if (auto* apart = ApartStream()) [[unlikely]] {
        apart->Enqueue(capture);
        return;
    }
    if (commandBuffer == Placeholder() && t_passive) [[unlikely]] { FailPassiveSegment(); return; }
    if (commandBuffer == Marker()) [[unlikely]] { FailApart(); return; }
    BeforeDirect();
    return original.vkCmdResetQueryPool(commandBuffer, queryPool, firstQuery, queryCount);
}
static VKAPI_ATTR void VKAPI_CALL Wrapped_vkCmdWriteTimestamp(VkCommandBuffer commandBuffer, VkPipelineStageFlagBits pipelineStage, VkQueryPool queryPool, uint32_t query) {
    ++g_sync_calls;
    auto capture = [&](Writer& writer) {
        writer.Command([=] { original.vkCmdWriteTimestamp(ResolveCommand(commandBuffer), pipelineStage, queryPool, query); });
    };
    if (auto* stream = RecordingStream()) {
        if (stream->Enqueue(capture)) { return; }
    } else if (auto* apart = ApartStream()) [[unlikely]] {
        apart->Enqueue(capture);
        return;
    }
    if (commandBuffer == Placeholder() && t_passive) [[unlikely]] { FailPassiveSegment(); return; }
    if (commandBuffer == Marker()) [[unlikely]] { FailApart(); return; }
    BeforeDirect();
    return original.vkCmdWriteTimestamp(commandBuffer, pipelineStage, queryPool, query);
}
static VKAPI_ATTR void VKAPI_CALL Wrapped_vkCmdCopyQueryPoolResults(VkCommandBuffer commandBuffer, VkQueryPool queryPool, uint32_t firstQuery, uint32_t queryCount, VkBuffer dstBuffer, VkDeviceSize dstOffset, VkDeviceSize stride, VkQueryResultFlags flags) {
    ++g_writing_calls;
    auto capture = [&](Writer& writer) {
        writer.Command([=] { original.vkCmdCopyQueryPoolResults(ResolveCommand(commandBuffer), queryPool, firstQuery, queryCount, dstBuffer, dstOffset, stride, flags); });
    };
    if (auto* stream = RecordingStream()) {
        if (stream->Enqueue(capture)) { return; }
    } else if (auto* apart = ApartStream()) [[unlikely]] {
        apart->Enqueue(capture);
        return;
    }
    if (commandBuffer == Placeholder() && t_passive) [[unlikely]] { FailPassiveSegment(); return; }
    if (commandBuffer == Marker()) [[unlikely]] { FailApart(); return; }
    BeforeDirect();
    return original.vkCmdCopyQueryPoolResults(commandBuffer, queryPool, firstQuery, queryCount, dstBuffer, dstOffset, stride, flags);
}
static VKAPI_ATTR void VKAPI_CALL Wrapped_vkCmdExecuteCommands(VkCommandBuffer commandBuffer, uint32_t commandBufferCount, const VkCommandBuffer* pCommandBuffers) {
    ++g_writing_calls;
    auto capture = [&](Writer& writer) {
        auto copied_pCommandBuffers = writer.Copy(pCommandBuffers, commandBufferCount);
        writer.Command([=] { InvalidateRawState(); original.vkCmdExecuteCommands(ResolveCommand(commandBuffer), commandBufferCount, copied_pCommandBuffers); });
    };
    if (auto* stream = RecordingStream()) {
        if (stream->Enqueue(capture)) { return; }
    } else if (auto* apart = ApartStream()) [[unlikely]] {
        apart->Enqueue(capture);
        return;
    }
    if (commandBuffer == Placeholder() && t_passive) [[unlikely]] { FailPassiveSegment(); return; }
    if (commandBuffer == Marker()) [[unlikely]] { FailApart(); return; }
    BeforeDirect();
    return original.vkCmdExecuteCommands(commandBuffer, commandBufferCount, pCommandBuffers);
}
static VKAPI_ATTR VkResult VKAPI_CALL Wrapped_vkCreateEvent(VkDevice device, const VkEventCreateInfo* pCreateInfo, const VkAllocationCallbacks* pAllocator, VkEvent* pEvent) {
    BeforeDirect();
    return original.vkCreateEvent(device, pCreateInfo, pAllocator, pEvent);
}
static VKAPI_ATTR void VKAPI_CALL Wrapped_vkDestroyEvent(VkDevice device, VkEvent event, const VkAllocationCallbacks* pAllocator) {
    BeforeDirect();
    return original.vkDestroyEvent(device, event, pAllocator);
}
static VKAPI_ATTR VkResult VKAPI_CALL Wrapped_vkGetEventStatus(VkDevice device, VkEvent event) {
    BeforeDirect();
    return original.vkGetEventStatus(device, event);
}
static VKAPI_ATTR VkResult VKAPI_CALL Wrapped_vkSetEvent(VkDevice device, VkEvent event) {
    BeforeDirect();
    return original.vkSetEvent(device, event);
}
static VKAPI_ATTR VkResult VKAPI_CALL Wrapped_vkResetEvent(VkDevice device, VkEvent event) {
    BeforeDirect();
    return original.vkResetEvent(device, event);
}
static VKAPI_ATTR VkResult VKAPI_CALL Wrapped_vkCreateBufferView(VkDevice device, const VkBufferViewCreateInfo* pCreateInfo, const VkAllocationCallbacks* pAllocator, VkBufferView* pView) {
    BeforeDirect();
    return original.vkCreateBufferView(device, pCreateInfo, pAllocator, pView);
}
static VKAPI_ATTR void VKAPI_CALL Wrapped_vkDestroyBufferView(VkDevice device, VkBufferView bufferView, const VkAllocationCallbacks* pAllocator) {
    BeforeDirect();
    return original.vkDestroyBufferView(device, bufferView, pAllocator);
}
static VKAPI_ATTR VkResult VKAPI_CALL Wrapped_vkCreateShaderModule(VkDevice device, const VkShaderModuleCreateInfo* pCreateInfo, const VkAllocationCallbacks* pAllocator, VkShaderModule* pShaderModule) {
    BeforeDirect();
    return original.vkCreateShaderModule(device, pCreateInfo, pAllocator, pShaderModule);
}
static VKAPI_ATTR void VKAPI_CALL Wrapped_vkDestroyShaderModule(VkDevice device, VkShaderModule shaderModule, const VkAllocationCallbacks* pAllocator) {
    BeforeDirect();
    return original.vkDestroyShaderModule(device, shaderModule, pAllocator);
}
static VKAPI_ATTR VkResult VKAPI_CALL Wrapped_vkCreatePipelineCache(VkDevice device, const VkPipelineCacheCreateInfo* pCreateInfo, const VkAllocationCallbacks* pAllocator, VkPipelineCache* pPipelineCache) {
    BeforeDirect();
    return original.vkCreatePipelineCache(device, pCreateInfo, pAllocator, pPipelineCache);
}
static VKAPI_ATTR void VKAPI_CALL Wrapped_vkDestroyPipelineCache(VkDevice device, VkPipelineCache pipelineCache, const VkAllocationCallbacks* pAllocator) {
    BeforeDirect();
    return original.vkDestroyPipelineCache(device, pipelineCache, pAllocator);
}
static VKAPI_ATTR VkResult VKAPI_CALL Wrapped_vkGetPipelineCacheData(VkDevice device, VkPipelineCache pipelineCache, size_t* pDataSize, void* pData) {
    BeforeDirect();
    return original.vkGetPipelineCacheData(device, pipelineCache, pDataSize, pData);
}
static VKAPI_ATTR VkResult VKAPI_CALL Wrapped_vkMergePipelineCaches(VkDevice device, VkPipelineCache dstCache, uint32_t srcCacheCount, const VkPipelineCache* pSrcCaches) {
    BeforeDirect();
    return original.vkMergePipelineCaches(device, dstCache, srcCacheCount, pSrcCaches);
}
static VKAPI_ATTR VkResult VKAPI_CALL Wrapped_vkCreateComputePipelines(VkDevice device, VkPipelineCache pipelineCache, uint32_t createInfoCount, const VkComputePipelineCreateInfo* pCreateInfos, const VkAllocationCallbacks* pAllocator, VkPipeline* pPipelines) {
    BeforeDirect();
    return original.vkCreateComputePipelines(device, pipelineCache, createInfoCount, pCreateInfos, pAllocator, pPipelines);
}
static VKAPI_ATTR void VKAPI_CALL Wrapped_vkDestroyPipeline(VkDevice device, VkPipeline pipeline, const VkAllocationCallbacks* pAllocator) {
    BeforeDirect();
    return original.vkDestroyPipeline(device, pipeline, pAllocator);
}
static VKAPI_ATTR VkResult VKAPI_CALL Wrapped_vkCreatePipelineLayout(VkDevice device, const VkPipelineLayoutCreateInfo* pCreateInfo, const VkAllocationCallbacks* pAllocator, VkPipelineLayout* pPipelineLayout) {
    BeforeDirect();
    return original.vkCreatePipelineLayout(device, pCreateInfo, pAllocator, pPipelineLayout);
}
static VKAPI_ATTR void VKAPI_CALL Wrapped_vkDestroyPipelineLayout(VkDevice device, VkPipelineLayout pipelineLayout, const VkAllocationCallbacks* pAllocator) {
    BeforeDirect();
    return original.vkDestroyPipelineLayout(device, pipelineLayout, pAllocator);
}
static VKAPI_ATTR VkResult VKAPI_CALL Wrapped_vkCreateSampler(VkDevice device, const VkSamplerCreateInfo* pCreateInfo, const VkAllocationCallbacks* pAllocator, VkSampler* pSampler) {
    return original.vkCreateSampler(device, pCreateInfo, pAllocator, pSampler);
}
static VKAPI_ATTR void VKAPI_CALL Wrapped_vkDestroySampler(VkDevice device, VkSampler sampler, const VkAllocationCallbacks* pAllocator) {
    BeforeDirect();
    return original.vkDestroySampler(device, sampler, pAllocator);
}
static VKAPI_ATTR VkResult VKAPI_CALL Wrapped_vkCreateDescriptorSetLayout(VkDevice device, const VkDescriptorSetLayoutCreateInfo* pCreateInfo, const VkAllocationCallbacks* pAllocator, VkDescriptorSetLayout* pSetLayout) {
    return original.vkCreateDescriptorSetLayout(device, pCreateInfo, pAllocator, pSetLayout);
}
static VKAPI_ATTR void VKAPI_CALL Wrapped_vkDestroyDescriptorSetLayout(VkDevice device, VkDescriptorSetLayout descriptorSetLayout, const VkAllocationCallbacks* pAllocator) {
    BeforeDirect();
    return original.vkDestroyDescriptorSetLayout(device, descriptorSetLayout, pAllocator);
}
static VKAPI_ATTR VkResult VKAPI_CALL Wrapped_vkCreateDescriptorPool(VkDevice device, const VkDescriptorPoolCreateInfo* pCreateInfo, const VkAllocationCallbacks* pAllocator, VkDescriptorPool* pDescriptorPool) {
    BeforeDirect();
    return original.vkCreateDescriptorPool(device, pCreateInfo, pAllocator, pDescriptorPool);
}
static VKAPI_ATTR void VKAPI_CALL Wrapped_vkDestroyDescriptorPool(VkDevice device, VkDescriptorPool descriptorPool, const VkAllocationCallbacks* pAllocator) {
    BeforeDirect();
    return original.vkDestroyDescriptorPool(device, descriptorPool, pAllocator);
}
static VKAPI_ATTR VkResult VKAPI_CALL Wrapped_vkResetDescriptorPool(VkDevice device, VkDescriptorPool descriptorPool, VkDescriptorPoolResetFlags flags) {
    BeforeDirect();
    return original.vkResetDescriptorPool(device, descriptorPool, flags);
}
static VKAPI_ATTR VkResult VKAPI_CALL Wrapped_vkAllocateDescriptorSets(VkDevice device, const VkDescriptorSetAllocateInfo* pAllocateInfo, VkDescriptorSet* pDescriptorSets) {
    return original.vkAllocateDescriptorSets(device, pAllocateInfo, pDescriptorSets);
}
static VKAPI_ATTR VkResult VKAPI_CALL Wrapped_vkFreeDescriptorSets(VkDevice device, VkDescriptorPool descriptorPool, uint32_t descriptorSetCount, const VkDescriptorSet* pDescriptorSets) {
    return original.vkFreeDescriptorSets(device, descriptorPool, descriptorSetCount, pDescriptorSets);
}
static VKAPI_ATTR void VKAPI_CALL Wrapped_vkUpdateDescriptorSets(VkDevice device, uint32_t descriptorWriteCount, const VkWriteDescriptorSet* pDescriptorWrites, uint32_t descriptorCopyCount, const VkCopyDescriptorSet* pDescriptorCopies) {
    auto capture = [&](Writer& writer) {
        auto copied_pDescriptorWrites = writer.Copy(pDescriptorWrites, descriptorWriteCount);
        auto copied_pDescriptorCopies = writer.Copy(pDescriptorCopies, descriptorCopyCount);
        writer.Command([=] { original.vkUpdateDescriptorSets(device, descriptorWriteCount, copied_pDescriptorWrites, descriptorCopyCount, copied_pDescriptorCopies); });
    };
    if (auto* stream = (kyty_local_speculate_mode.load(std::memory_order_relaxed) != 0 && t_passive ? nullptr : RecordingStream())) {
        if (stream->Enqueue(capture)) { return; }
    }
    BeforeDirect();
    return original.vkUpdateDescriptorSets(device, descriptorWriteCount, pDescriptorWrites, descriptorCopyCount, pDescriptorCopies);
}
static VKAPI_ATTR void VKAPI_CALL Wrapped_vkCmdBindPipeline(VkCommandBuffer commandBuffer, VkPipelineBindPoint pipelineBindPoint, VkPipeline pipeline) {
    auto capture = [&](Writer& writer) {
        writer.Command([=] { InvalidateRawState(); original.vkCmdBindPipeline(ResolveCommand(commandBuffer), pipelineBindPoint, pipeline); });
    };
    if (auto* stream = RecordingStream()) {
        if (stream->Enqueue(capture)) { return; }
    } else if (auto* apart = ApartStream()) [[unlikely]] {
        apart->Enqueue(capture);
        return;
    }
    if (commandBuffer == Placeholder() && t_passive) [[unlikely]] { FailPassiveSegment(); return; }
    if (commandBuffer == Marker()) [[unlikely]] { FailApart(); return; }
    BeforeDirect();
    return original.vkCmdBindPipeline(commandBuffer, pipelineBindPoint, pipeline);
}
static VKAPI_ATTR void VKAPI_CALL Wrapped_vkCmdBindDescriptorSets(VkCommandBuffer commandBuffer, VkPipelineBindPoint pipelineBindPoint, VkPipelineLayout layout, uint32_t firstSet, uint32_t descriptorSetCount, const VkDescriptorSet* pDescriptorSets, uint32_t dynamicOffsetCount, const uint32_t* pDynamicOffsets) {
    auto capture = [&](Writer& writer) {
        auto copied_pDescriptorSets = writer.Copy(pDescriptorSets, descriptorSetCount);
        auto copied_pDynamicOffsets = writer.Copy(pDynamicOffsets, dynamicOffsetCount);
        writer.Command([=] { original.vkCmdBindDescriptorSets(ResolveCommand(commandBuffer), pipelineBindPoint, layout, firstSet, descriptorSetCount, copied_pDescriptorSets, dynamicOffsetCount, copied_pDynamicOffsets); });
    };
    if (auto* stream = RecordingStream()) {
        if (stream->Enqueue(capture)) { return; }
    } else if (auto* apart = ApartStream()) [[unlikely]] {
        apart->Enqueue(capture);
        return;
    }
    if (commandBuffer == Placeholder() && t_passive) [[unlikely]] { FailPassiveSegment(); return; }
    if (commandBuffer == Marker()) [[unlikely]] { FailApart(); return; }
    BeforeDirect();
    return original.vkCmdBindDescriptorSets(commandBuffer, pipelineBindPoint, layout, firstSet, descriptorSetCount, pDescriptorSets, dynamicOffsetCount, pDynamicOffsets);
}
static VKAPI_ATTR void VKAPI_CALL Wrapped_vkCmdClearColorImage(VkCommandBuffer commandBuffer, VkImage image, VkImageLayout imageLayout, const VkClearColorValue* pColor, uint32_t rangeCount, const VkImageSubresourceRange* pRanges) {
    ++g_writing_calls;
    auto capture = [&](Writer& writer) {
        auto copied_pColor = writer.Copy(pColor, 1);
        auto copied_pRanges = writer.Copy(pRanges, rangeCount);
        writer.Command([=] { original.vkCmdClearColorImage(ResolveCommand(commandBuffer), image, imageLayout, copied_pColor, rangeCount, copied_pRanges); });
    };
    if (auto* stream = RecordingStream()) {
        if (stream->Enqueue(capture)) { return; }
    } else if (auto* apart = ApartStream()) [[unlikely]] {
        apart->Enqueue(capture);
        return;
    }
    if (commandBuffer == Placeholder() && t_passive) [[unlikely]] { FailPassiveSegment(); return; }
    if (commandBuffer == Marker()) [[unlikely]] { FailApart(); return; }
    BeforeDirect();
    return original.vkCmdClearColorImage(commandBuffer, image, imageLayout, pColor, rangeCount, pRanges);
}
static VKAPI_ATTR void VKAPI_CALL Wrapped_vkCmdDispatch(VkCommandBuffer commandBuffer, uint32_t groupCountX, uint32_t groupCountY, uint32_t groupCountZ) {
    ++g_writing_calls;
    auto capture = [&](Writer& writer) {
        writer.Command([=] { original.vkCmdDispatch(ResolveCommand(commandBuffer), groupCountX, groupCountY, groupCountZ); });
    };
    if (auto* stream = RecordingStream()) {
        if (stream->Enqueue(capture)) { return; }
    } else if (auto* apart = ApartStream()) [[unlikely]] {
        apart->Enqueue(capture);
        return;
    }
    if (commandBuffer == Placeholder() && t_passive) [[unlikely]] { FailPassiveSegment(); return; }
    if (commandBuffer == Marker()) [[unlikely]] { FailApart(); return; }
    BeforeDirect();
    return original.vkCmdDispatch(commandBuffer, groupCountX, groupCountY, groupCountZ);
}
static VKAPI_ATTR void VKAPI_CALL Wrapped_vkCmdDispatchIndirect(VkCommandBuffer commandBuffer, VkBuffer buffer, VkDeviceSize offset) {
    ++g_writing_calls;
    auto capture = [&](Writer& writer) {
        writer.Command([=] { original.vkCmdDispatchIndirect(ResolveCommand(commandBuffer), buffer, offset); });
    };
    if (auto* stream = RecordingStream()) {
        if (stream->Enqueue(capture)) { return; }
    } else if (auto* apart = ApartStream()) [[unlikely]] {
        apart->Enqueue(capture);
        return;
    }
    if (commandBuffer == Placeholder() && t_passive) [[unlikely]] { FailPassiveSegment(); return; }
    if (commandBuffer == Marker()) [[unlikely]] { FailApart(); return; }
    BeforeDirect();
    return original.vkCmdDispatchIndirect(commandBuffer, buffer, offset);
}
static VKAPI_ATTR void VKAPI_CALL Wrapped_vkCmdSetEvent(VkCommandBuffer commandBuffer, VkEvent event, VkPipelineStageFlags stageMask) {
    auto capture = [&](Writer& writer) {
        writer.Command([=] { InvalidateRawState(); original.vkCmdSetEvent(ResolveCommand(commandBuffer), event, stageMask); });
    };
    if (auto* stream = RecordingStream()) {
        if (stream->Enqueue(capture)) { return; }
    } else if (auto* apart = ApartStream()) [[unlikely]] {
        apart->Enqueue(capture);
        return;
    }
    if (commandBuffer == Placeholder() && t_passive) [[unlikely]] { FailPassiveSegment(); return; }
    if (commandBuffer == Marker()) [[unlikely]] { FailApart(); return; }
    BeforeDirect();
    return original.vkCmdSetEvent(commandBuffer, event, stageMask);
}
static VKAPI_ATTR void VKAPI_CALL Wrapped_vkCmdResetEvent(VkCommandBuffer commandBuffer, VkEvent event, VkPipelineStageFlags stageMask) {
    auto capture = [&](Writer& writer) {
        writer.Command([=] { original.vkCmdResetEvent(ResolveCommand(commandBuffer), event, stageMask); });
    };
    if (auto* stream = RecordingStream()) {
        if (stream->Enqueue(capture)) { return; }
    } else if (auto* apart = ApartStream()) [[unlikely]] {
        apart->Enqueue(capture);
        return;
    }
    if (commandBuffer == Placeholder() && t_passive) [[unlikely]] { FailPassiveSegment(); return; }
    if (commandBuffer == Marker()) [[unlikely]] { FailApart(); return; }
    BeforeDirect();
    return original.vkCmdResetEvent(commandBuffer, event, stageMask);
}
static VKAPI_ATTR void VKAPI_CALL Wrapped_vkCmdWaitEvents(VkCommandBuffer commandBuffer, uint32_t eventCount, const VkEvent* pEvents, VkPipelineStageFlags srcStageMask, VkPipelineStageFlags dstStageMask, uint32_t memoryBarrierCount, const VkMemoryBarrier* pMemoryBarriers, uint32_t bufferMemoryBarrierCount, const VkBufferMemoryBarrier* pBufferMemoryBarriers, uint32_t imageMemoryBarrierCount, const VkImageMemoryBarrier* pImageMemoryBarriers) {
    auto capture = [&](Writer& writer) {
        auto copied_pEvents = writer.Copy(pEvents, eventCount);
        auto copied_pMemoryBarriers = writer.Copy(pMemoryBarriers, memoryBarrierCount);
        auto copied_pBufferMemoryBarriers = writer.Copy(pBufferMemoryBarriers, bufferMemoryBarrierCount);
        auto copied_pImageMemoryBarriers = writer.Copy(pImageMemoryBarriers, imageMemoryBarrierCount);
        writer.Command([=] { original.vkCmdWaitEvents(ResolveCommand(commandBuffer), eventCount, copied_pEvents, srcStageMask, dstStageMask, memoryBarrierCount, copied_pMemoryBarriers, bufferMemoryBarrierCount, copied_pBufferMemoryBarriers, imageMemoryBarrierCount, copied_pImageMemoryBarriers); });
    };
    if (auto* stream = RecordingStream()) {
        if (stream->Enqueue(capture)) { return; }
    } else if (auto* apart = ApartStream()) [[unlikely]] {
        apart->Enqueue(capture);
        return;
    }
    if (commandBuffer == Placeholder() && t_passive) [[unlikely]] { FailPassiveSegment(); return; }
    if (commandBuffer == Marker()) [[unlikely]] { FailApart(); return; }
    BeforeDirect();
    return original.vkCmdWaitEvents(commandBuffer, eventCount, pEvents, srcStageMask, dstStageMask, memoryBarrierCount, pMemoryBarriers, bufferMemoryBarrierCount, pBufferMemoryBarriers, imageMemoryBarrierCount, pImageMemoryBarriers);
}
static VKAPI_ATTR void VKAPI_CALL Wrapped_vkCmdPushConstants(VkCommandBuffer commandBuffer, VkPipelineLayout layout, VkShaderStageFlags stageFlags, uint32_t offset, uint32_t size, const void* pValues) {
    auto capture = [&](Writer& writer) {
        auto copied_pValues = writer.Copy(pValues, size);
        writer.Command([=] { original.vkCmdPushConstants(ResolveCommand(commandBuffer), layout, stageFlags, offset, size, copied_pValues); });
    };
    if (auto* stream = RecordingStream()) {
        if (stream->Enqueue(capture)) { return; }
    } else if (auto* apart = ApartStream()) [[unlikely]] {
        apart->Enqueue(capture);
        return;
    }
    if (commandBuffer == Placeholder() && t_passive) [[unlikely]] { FailPassiveSegment(); return; }
    if (commandBuffer == Marker()) [[unlikely]] { FailApart(); return; }
    BeforeDirect();
    return original.vkCmdPushConstants(commandBuffer, layout, stageFlags, offset, size, pValues);
}
static VKAPI_ATTR VkResult VKAPI_CALL Wrapped_vkCreateGraphicsPipelines(VkDevice device, VkPipelineCache pipelineCache, uint32_t createInfoCount, const VkGraphicsPipelineCreateInfo* pCreateInfos, const VkAllocationCallbacks* pAllocator, VkPipeline* pPipelines) {
    BeforeDirect();
    return original.vkCreateGraphicsPipelines(device, pipelineCache, createInfoCount, pCreateInfos, pAllocator, pPipelines);
}
static VKAPI_ATTR VkResult VKAPI_CALL Wrapped_vkCreateFramebuffer(VkDevice device, const VkFramebufferCreateInfo* pCreateInfo, const VkAllocationCallbacks* pAllocator, VkFramebuffer* pFramebuffer) {
    BeforeDirect();
    return original.vkCreateFramebuffer(device, pCreateInfo, pAllocator, pFramebuffer);
}
static VKAPI_ATTR void VKAPI_CALL Wrapped_vkDestroyFramebuffer(VkDevice device, VkFramebuffer framebuffer, const VkAllocationCallbacks* pAllocator) {
    BeforeDirect();
    return original.vkDestroyFramebuffer(device, framebuffer, pAllocator);
}
static VKAPI_ATTR VkResult VKAPI_CALL Wrapped_vkCreateRenderPass(VkDevice device, const VkRenderPassCreateInfo* pCreateInfo, const VkAllocationCallbacks* pAllocator, VkRenderPass* pRenderPass) {
    BeforeDirect();
    return original.vkCreateRenderPass(device, pCreateInfo, pAllocator, pRenderPass);
}
static VKAPI_ATTR void VKAPI_CALL Wrapped_vkDestroyRenderPass(VkDevice device, VkRenderPass renderPass, const VkAllocationCallbacks* pAllocator) {
    BeforeDirect();
    return original.vkDestroyRenderPass(device, renderPass, pAllocator);
}
static VKAPI_ATTR void VKAPI_CALL Wrapped_vkGetRenderAreaGranularity(VkDevice device, VkRenderPass renderPass, VkExtent2D* pGranularity) {
    BeforeDirect();
    return original.vkGetRenderAreaGranularity(device, renderPass, pGranularity);
}
static VKAPI_ATTR void VKAPI_CALL Wrapped_vkCmdSetViewport(VkCommandBuffer commandBuffer, uint32_t firstViewport, uint32_t viewportCount, const VkViewport* pViewports) {
    auto capture = [&](Writer& writer) {
        auto copied_pViewports = writer.Copy(pViewports, viewportCount);
        writer.Command([=] { InvalidateRawState(); original.vkCmdSetViewport(ResolveCommand(commandBuffer), firstViewport, viewportCount, copied_pViewports); });
    };
    if (auto* stream = RecordingStream()) {
        if (stream->Enqueue(capture)) { return; }
    } else if (auto* apart = ApartStream()) [[unlikely]] {
        apart->Enqueue(capture);
        return;
    }
    if (commandBuffer == Placeholder() && t_passive) [[unlikely]] { FailPassiveSegment(); return; }
    if (commandBuffer == Marker()) [[unlikely]] { FailApart(); return; }
    BeforeDirect();
    return original.vkCmdSetViewport(commandBuffer, firstViewport, viewportCount, pViewports);
}
static VKAPI_ATTR void VKAPI_CALL Wrapped_vkCmdSetScissor(VkCommandBuffer commandBuffer, uint32_t firstScissor, uint32_t scissorCount, const VkRect2D* pScissors) {
    auto capture = [&](Writer& writer) {
        auto copied_pScissors = writer.Copy(pScissors, scissorCount);
        writer.Command([=] { InvalidateRawState(); original.vkCmdSetScissor(ResolveCommand(commandBuffer), firstScissor, scissorCount, copied_pScissors); });
    };
    if (auto* stream = RecordingStream()) {
        if (stream->Enqueue(capture)) { return; }
    } else if (auto* apart = ApartStream()) [[unlikely]] {
        apart->Enqueue(capture);
        return;
    }
    if (commandBuffer == Placeholder() && t_passive) [[unlikely]] { FailPassiveSegment(); return; }
    if (commandBuffer == Marker()) [[unlikely]] { FailApart(); return; }
    BeforeDirect();
    return original.vkCmdSetScissor(commandBuffer, firstScissor, scissorCount, pScissors);
}
static VKAPI_ATTR void VKAPI_CALL Wrapped_vkCmdSetLineWidth(VkCommandBuffer commandBuffer, float lineWidth) {
    auto capture = [&](Writer& writer) {
        writer.Command([=] { InvalidateRawState(); original.vkCmdSetLineWidth(ResolveCommand(commandBuffer), lineWidth); });
    };
    if (auto* stream = RecordingStream()) {
        if (stream->Enqueue(capture)) { return; }
    } else if (auto* apart = ApartStream()) [[unlikely]] {
        apart->Enqueue(capture);
        return;
    }
    if (commandBuffer == Placeholder() && t_passive) [[unlikely]] { FailPassiveSegment(); return; }
    if (commandBuffer == Marker()) [[unlikely]] { FailApart(); return; }
    BeforeDirect();
    return original.vkCmdSetLineWidth(commandBuffer, lineWidth);
}
static VKAPI_ATTR void VKAPI_CALL Wrapped_vkCmdSetDepthBias(VkCommandBuffer commandBuffer, float depthBiasConstantFactor, float depthBiasClamp, float depthBiasSlopeFactor) {
    auto capture = [&](Writer& writer) {
        writer.Command([=] { InvalidateRawState(); original.vkCmdSetDepthBias(ResolveCommand(commandBuffer), depthBiasConstantFactor, depthBiasClamp, depthBiasSlopeFactor); });
    };
    if (auto* stream = RecordingStream()) {
        if (stream->Enqueue(capture)) { return; }
    } else if (auto* apart = ApartStream()) [[unlikely]] {
        apart->Enqueue(capture);
        return;
    }
    if (commandBuffer == Placeholder() && t_passive) [[unlikely]] { FailPassiveSegment(); return; }
    if (commandBuffer == Marker()) [[unlikely]] { FailApart(); return; }
    BeforeDirect();
    return original.vkCmdSetDepthBias(commandBuffer, depthBiasConstantFactor, depthBiasClamp, depthBiasSlopeFactor);
}
static VKAPI_ATTR void VKAPI_CALL Wrapped_vkCmdSetBlendConstants(VkCommandBuffer commandBuffer, const float blendConstants[4]) {
    auto capture = [&](Writer& writer) {
        auto copied_blendConstants = writer.Copy(blendConstants, 4);
        writer.Command([=] { InvalidateRawState(); original.vkCmdSetBlendConstants(ResolveCommand(commandBuffer), copied_blendConstants); });
    };
    if (auto* stream = RecordingStream()) {
        if (stream->Enqueue(capture)) { return; }
    } else if (auto* apart = ApartStream()) [[unlikely]] {
        apart->Enqueue(capture);
        return;
    }
    if (commandBuffer == Placeholder() && t_passive) [[unlikely]] { FailPassiveSegment(); return; }
    if (commandBuffer == Marker()) [[unlikely]] { FailApart(); return; }
    BeforeDirect();
    return original.vkCmdSetBlendConstants(commandBuffer, blendConstants);
}
static VKAPI_ATTR void VKAPI_CALL Wrapped_vkCmdSetDepthBounds(VkCommandBuffer commandBuffer, float minDepthBounds, float maxDepthBounds) {
    auto capture = [&](Writer& writer) {
        writer.Command([=] { InvalidateRawState(); original.vkCmdSetDepthBounds(ResolveCommand(commandBuffer), minDepthBounds, maxDepthBounds); });
    };
    if (auto* stream = RecordingStream()) {
        if (stream->Enqueue(capture)) { return; }
    } else if (auto* apart = ApartStream()) [[unlikely]] {
        apart->Enqueue(capture);
        return;
    }
    if (commandBuffer == Placeholder() && t_passive) [[unlikely]] { FailPassiveSegment(); return; }
    if (commandBuffer == Marker()) [[unlikely]] { FailApart(); return; }
    BeforeDirect();
    return original.vkCmdSetDepthBounds(commandBuffer, minDepthBounds, maxDepthBounds);
}
static VKAPI_ATTR void VKAPI_CALL Wrapped_vkCmdSetStencilCompareMask(VkCommandBuffer commandBuffer, VkStencilFaceFlags faceMask, uint32_t compareMask) {
    auto capture = [&](Writer& writer) {
        writer.Command([=] { InvalidateRawState(); original.vkCmdSetStencilCompareMask(ResolveCommand(commandBuffer), faceMask, compareMask); });
    };
    if (auto* stream = RecordingStream()) {
        if (stream->Enqueue(capture)) { return; }
    } else if (auto* apart = ApartStream()) [[unlikely]] {
        apart->Enqueue(capture);
        return;
    }
    if (commandBuffer == Placeholder() && t_passive) [[unlikely]] { FailPassiveSegment(); return; }
    if (commandBuffer == Marker()) [[unlikely]] { FailApart(); return; }
    BeforeDirect();
    return original.vkCmdSetStencilCompareMask(commandBuffer, faceMask, compareMask);
}
static VKAPI_ATTR void VKAPI_CALL Wrapped_vkCmdSetStencilWriteMask(VkCommandBuffer commandBuffer, VkStencilFaceFlags faceMask, uint32_t writeMask) {
    auto capture = [&](Writer& writer) {
        writer.Command([=] { InvalidateRawState(); original.vkCmdSetStencilWriteMask(ResolveCommand(commandBuffer), faceMask, writeMask); });
    };
    if (auto* stream = RecordingStream()) {
        if (stream->Enqueue(capture)) { return; }
    } else if (auto* apart = ApartStream()) [[unlikely]] {
        apart->Enqueue(capture);
        return;
    }
    if (commandBuffer == Placeholder() && t_passive) [[unlikely]] { FailPassiveSegment(); return; }
    if (commandBuffer == Marker()) [[unlikely]] { FailApart(); return; }
    BeforeDirect();
    return original.vkCmdSetStencilWriteMask(commandBuffer, faceMask, writeMask);
}
static VKAPI_ATTR void VKAPI_CALL Wrapped_vkCmdSetStencilReference(VkCommandBuffer commandBuffer, VkStencilFaceFlags faceMask, uint32_t reference) {
    auto capture = [&](Writer& writer) {
        writer.Command([=] { InvalidateRawState(); original.vkCmdSetStencilReference(ResolveCommand(commandBuffer), faceMask, reference); });
    };
    if (auto* stream = RecordingStream()) {
        if (stream->Enqueue(capture)) { return; }
    } else if (auto* apart = ApartStream()) [[unlikely]] {
        apart->Enqueue(capture);
        return;
    }
    if (commandBuffer == Placeholder() && t_passive) [[unlikely]] { FailPassiveSegment(); return; }
    if (commandBuffer == Marker()) [[unlikely]] { FailApart(); return; }
    BeforeDirect();
    return original.vkCmdSetStencilReference(commandBuffer, faceMask, reference);
}
static VKAPI_ATTR void VKAPI_CALL Wrapped_vkCmdBindIndexBuffer(VkCommandBuffer commandBuffer, VkBuffer buffer, VkDeviceSize offset, VkIndexType indexType) {
    auto capture = [&](Writer& writer) {
        writer.Command([=] { original.vkCmdBindIndexBuffer(ResolveCommand(commandBuffer), buffer, offset, indexType); });
    };
    if (auto* stream = RecordingStream()) {
        if (stream->Enqueue(capture)) { return; }
    } else if (auto* apart = ApartStream()) [[unlikely]] {
        apart->Enqueue(capture);
        return;
    }
    if (commandBuffer == Placeholder() && t_passive) [[unlikely]] { FailPassiveSegment(); return; }
    if (commandBuffer == Marker()) [[unlikely]] { FailApart(); return; }
    BeforeDirect();
    return original.vkCmdBindIndexBuffer(commandBuffer, buffer, offset, indexType);
}
static VKAPI_ATTR void VKAPI_CALL Wrapped_vkCmdBindVertexBuffers(VkCommandBuffer commandBuffer, uint32_t firstBinding, uint32_t bindingCount, const VkBuffer* pBuffers, const VkDeviceSize* pOffsets) {
    auto capture = [&](Writer& writer) {
        auto copied_pBuffers = writer.Copy(pBuffers, bindingCount);
        auto copied_pOffsets = writer.Copy(pOffsets, bindingCount);
        writer.Command([=] { original.vkCmdBindVertexBuffers(ResolveCommand(commandBuffer), firstBinding, bindingCount, copied_pBuffers, copied_pOffsets); });
    };
    if (auto* stream = RecordingStream()) {
        if (stream->Enqueue(capture)) { return; }
    } else if (auto* apart = ApartStream()) [[unlikely]] {
        apart->Enqueue(capture);
        return;
    }
    if (commandBuffer == Placeholder() && t_passive) [[unlikely]] { FailPassiveSegment(); return; }
    if (commandBuffer == Marker()) [[unlikely]] { FailApart(); return; }
    BeforeDirect();
    return original.vkCmdBindVertexBuffers(commandBuffer, firstBinding, bindingCount, pBuffers, pOffsets);
}
static VKAPI_ATTR void VKAPI_CALL Wrapped_vkCmdDraw(VkCommandBuffer commandBuffer, uint32_t vertexCount, uint32_t instanceCount, uint32_t firstVertex, uint32_t firstInstance) {
    ++g_writing_calls;
    auto capture = [&](Writer& writer) {
        writer.Command([=] { original.vkCmdDraw(ResolveCommand(commandBuffer), vertexCount, instanceCount, firstVertex, firstInstance); });
    };
    if (auto* stream = RecordingStream()) {
        if (stream->Enqueue(capture)) { return; }
    } else if (auto* apart = ApartStream()) [[unlikely]] {
        apart->Enqueue(capture);
        return;
    }
    if (commandBuffer == Placeholder() && t_passive) [[unlikely]] { FailPassiveSegment(); return; }
    if (commandBuffer == Marker()) [[unlikely]] { FailApart(); return; }
    BeforeDirect();
    return original.vkCmdDraw(commandBuffer, vertexCount, instanceCount, firstVertex, firstInstance);
}
static VKAPI_ATTR void VKAPI_CALL Wrapped_vkCmdDrawIndexed(VkCommandBuffer commandBuffer, uint32_t indexCount, uint32_t instanceCount, uint32_t firstIndex, int32_t vertexOffset, uint32_t firstInstance) {
    ++g_writing_calls;
    auto capture = [&](Writer& writer) {
        writer.Command([=] { original.vkCmdDrawIndexed(ResolveCommand(commandBuffer), indexCount, instanceCount, firstIndex, vertexOffset, firstInstance); });
    };
    if (auto* stream = RecordingStream()) {
        if (stream->Enqueue(capture)) { return; }
    } else if (auto* apart = ApartStream()) [[unlikely]] {
        apart->Enqueue(capture);
        return;
    }
    if (commandBuffer == Placeholder() && t_passive) [[unlikely]] { FailPassiveSegment(); return; }
    if (commandBuffer == Marker()) [[unlikely]] { FailApart(); return; }
    BeforeDirect();
    return original.vkCmdDrawIndexed(commandBuffer, indexCount, instanceCount, firstIndex, vertexOffset, firstInstance);
}
static VKAPI_ATTR void VKAPI_CALL Wrapped_vkCmdDrawIndirect(VkCommandBuffer commandBuffer, VkBuffer buffer, VkDeviceSize offset, uint32_t drawCount, uint32_t stride) {
    ++g_writing_calls;
    auto capture = [&](Writer& writer) {
        writer.Command([=] { original.vkCmdDrawIndirect(ResolveCommand(commandBuffer), buffer, offset, drawCount, stride); });
    };
    if (auto* stream = RecordingStream()) {
        if (stream->Enqueue(capture)) { return; }
    } else if (auto* apart = ApartStream()) [[unlikely]] {
        apart->Enqueue(capture);
        return;
    }
    if (commandBuffer == Placeholder() && t_passive) [[unlikely]] { FailPassiveSegment(); return; }
    if (commandBuffer == Marker()) [[unlikely]] { FailApart(); return; }
    BeforeDirect();
    return original.vkCmdDrawIndirect(commandBuffer, buffer, offset, drawCount, stride);
}
static VKAPI_ATTR void VKAPI_CALL Wrapped_vkCmdDrawIndexedIndirect(VkCommandBuffer commandBuffer, VkBuffer buffer, VkDeviceSize offset, uint32_t drawCount, uint32_t stride) {
    ++g_writing_calls;
    auto capture = [&](Writer& writer) {
        writer.Command([=] { original.vkCmdDrawIndexedIndirect(ResolveCommand(commandBuffer), buffer, offset, drawCount, stride); });
    };
    if (auto* stream = RecordingStream()) {
        if (stream->Enqueue(capture)) { return; }
    } else if (auto* apart = ApartStream()) [[unlikely]] {
        apart->Enqueue(capture);
        return;
    }
    if (commandBuffer == Placeholder() && t_passive) [[unlikely]] { FailPassiveSegment(); return; }
    if (commandBuffer == Marker()) [[unlikely]] { FailApart(); return; }
    BeforeDirect();
    return original.vkCmdDrawIndexedIndirect(commandBuffer, buffer, offset, drawCount, stride);
}
static VKAPI_ATTR void VKAPI_CALL Wrapped_vkCmdBlitImage(VkCommandBuffer commandBuffer, VkImage srcImage, VkImageLayout srcImageLayout, VkImage dstImage, VkImageLayout dstImageLayout, uint32_t regionCount, const VkImageBlit* pRegions, VkFilter filter) {
    ++g_writing_calls;
    auto capture = [&](Writer& writer) {
        auto copied_pRegions = writer.Copy(pRegions, regionCount);
        writer.Command([=] { original.vkCmdBlitImage(ResolveCommand(commandBuffer), srcImage, srcImageLayout, dstImage, dstImageLayout, regionCount, copied_pRegions, filter); });
    };
    if (auto* stream = RecordingStream()) {
        if (stream->Enqueue(capture)) { return; }
    } else if (auto* apart = ApartStream()) [[unlikely]] {
        apart->Enqueue(capture);
        return;
    }
    if (commandBuffer == Placeholder() && t_passive) [[unlikely]] { FailPassiveSegment(); return; }
    if (commandBuffer == Marker()) [[unlikely]] { FailApart(); return; }
    BeforeDirect();
    return original.vkCmdBlitImage(commandBuffer, srcImage, srcImageLayout, dstImage, dstImageLayout, regionCount, pRegions, filter);
}
static VKAPI_ATTR void VKAPI_CALL Wrapped_vkCmdClearDepthStencilImage(VkCommandBuffer commandBuffer, VkImage image, VkImageLayout imageLayout, const VkClearDepthStencilValue* pDepthStencil, uint32_t rangeCount, const VkImageSubresourceRange* pRanges) {
    ++g_writing_calls;
    auto capture = [&](Writer& writer) {
        auto copied_pDepthStencil = writer.Copy(pDepthStencil, 1);
        auto copied_pRanges = writer.Copy(pRanges, rangeCount);
        writer.Command([=] { original.vkCmdClearDepthStencilImage(ResolveCommand(commandBuffer), image, imageLayout, copied_pDepthStencil, rangeCount, copied_pRanges); });
    };
    if (auto* stream = RecordingStream()) {
        if (stream->Enqueue(capture)) { return; }
    } else if (auto* apart = ApartStream()) [[unlikely]] {
        apart->Enqueue(capture);
        return;
    }
    if (commandBuffer == Placeholder() && t_passive) [[unlikely]] { FailPassiveSegment(); return; }
    if (commandBuffer == Marker()) [[unlikely]] { FailApart(); return; }
    BeforeDirect();
    return original.vkCmdClearDepthStencilImage(commandBuffer, image, imageLayout, pDepthStencil, rangeCount, pRanges);
}
static VKAPI_ATTR void VKAPI_CALL Wrapped_vkCmdClearAttachments(VkCommandBuffer commandBuffer, uint32_t attachmentCount, const VkClearAttachment* pAttachments, uint32_t rectCount, const VkClearRect* pRects) {
    ++g_writing_calls;
    auto capture = [&](Writer& writer) {
        auto copied_pAttachments = writer.Copy(pAttachments, attachmentCount);
        auto copied_pRects = writer.Copy(pRects, rectCount);
        writer.Command([=] { original.vkCmdClearAttachments(ResolveCommand(commandBuffer), attachmentCount, copied_pAttachments, rectCount, copied_pRects); });
    };
    if (auto* stream = RecordingStream()) {
        if (stream->Enqueue(capture)) { return; }
    } else if (auto* apart = ApartStream()) [[unlikely]] {
        apart->Enqueue(capture);
        return;
    }
    if (commandBuffer == Placeholder() && t_passive) [[unlikely]] { FailPassiveSegment(); return; }
    if (commandBuffer == Marker()) [[unlikely]] { FailApart(); return; }
    BeforeDirect();
    return original.vkCmdClearAttachments(commandBuffer, attachmentCount, pAttachments, rectCount, pRects);
}
static VKAPI_ATTR void VKAPI_CALL Wrapped_vkCmdResolveImage(VkCommandBuffer commandBuffer, VkImage srcImage, VkImageLayout srcImageLayout, VkImage dstImage, VkImageLayout dstImageLayout, uint32_t regionCount, const VkImageResolve* pRegions) {
    ++g_writing_calls;
    auto capture = [&](Writer& writer) {
        auto copied_pRegions = writer.Copy(pRegions, regionCount);
        writer.Command([=] { original.vkCmdResolveImage(ResolveCommand(commandBuffer), srcImage, srcImageLayout, dstImage, dstImageLayout, regionCount, copied_pRegions); });
    };
    if (auto* stream = RecordingStream()) {
        if (stream->Enqueue(capture)) { return; }
    } else if (auto* apart = ApartStream()) [[unlikely]] {
        apart->Enqueue(capture);
        return;
    }
    if (commandBuffer == Placeholder() && t_passive) [[unlikely]] { FailPassiveSegment(); return; }
    if (commandBuffer == Marker()) [[unlikely]] { FailApart(); return; }
    BeforeDirect();
    return original.vkCmdResolveImage(commandBuffer, srcImage, srcImageLayout, dstImage, dstImageLayout, regionCount, pRegions);
}
static VKAPI_ATTR void VKAPI_CALL Wrapped_vkCmdBeginRenderPass(VkCommandBuffer commandBuffer, const VkRenderPassBeginInfo* pRenderPassBegin, VkSubpassContents contents) {
    if (commandBuffer == Placeholder() && t_passive) [[unlikely]] { FailPassiveSegment(); return; }
    if (commandBuffer == Marker()) [[unlikely]] { FailApart(); return; }
    BeforeDirect();
    return original.vkCmdBeginRenderPass(commandBuffer, pRenderPassBegin, contents);
}
static VKAPI_ATTR void VKAPI_CALL Wrapped_vkCmdNextSubpass(VkCommandBuffer commandBuffer, VkSubpassContents contents) {
    auto capture = [&](Writer& writer) {
        writer.Command([=] { InvalidateRawState(); original.vkCmdNextSubpass(ResolveCommand(commandBuffer), contents); });
    };
    if (auto* stream = RecordingStream()) {
        if (stream->Enqueue(capture)) { return; }
    } else if (auto* apart = ApartStream()) [[unlikely]] {
        apart->Enqueue(capture);
        return;
    }
    if (commandBuffer == Placeholder() && t_passive) [[unlikely]] { FailPassiveSegment(); return; }
    if (commandBuffer == Marker()) [[unlikely]] { FailApart(); return; }
    BeforeDirect();
    return original.vkCmdNextSubpass(commandBuffer, contents);
}
static VKAPI_ATTR void VKAPI_CALL Wrapped_vkCmdEndRenderPass(VkCommandBuffer commandBuffer) {
    auto capture = [&](Writer& writer) {
        writer.Command([=] { original.vkCmdEndRenderPass(ResolveCommand(commandBuffer)); });
    };
    if (auto* stream = RecordingStream()) {
        if (stream->Enqueue(capture)) { return; }
    } else if (auto* apart = ApartStream()) [[unlikely]] {
        apart->Enqueue(capture);
        return;
    }
    if (commandBuffer == Placeholder() && t_passive) [[unlikely]] { FailPassiveSegment(); return; }
    if (commandBuffer == Marker()) [[unlikely]] { FailApart(); return; }
    BeforeDirect();
    return original.vkCmdEndRenderPass(commandBuffer);
}
static VKAPI_ATTR VkResult VKAPI_CALL Wrapped_vkEnumerateInstanceVersion(uint32_t* pApiVersion) {
    BeforeDirect();
    return original.vkEnumerateInstanceVersion(pApiVersion);
}
static VKAPI_ATTR VkResult VKAPI_CALL Wrapped_vkBindBufferMemory2(VkDevice device, uint32_t bindInfoCount, const VkBindBufferMemoryInfo* pBindInfos) {
    BeforeDirect();
    return original.vkBindBufferMemory2(device, bindInfoCount, pBindInfos);
}
static VKAPI_ATTR VkResult VKAPI_CALL Wrapped_vkBindImageMemory2(VkDevice device, uint32_t bindInfoCount, const VkBindImageMemoryInfo* pBindInfos) {
    BeforeDirect();
    return original.vkBindImageMemory2(device, bindInfoCount, pBindInfos);
}
static VKAPI_ATTR void VKAPI_CALL Wrapped_vkGetDeviceGroupPeerMemoryFeatures(VkDevice device, uint32_t heapIndex, uint32_t localDeviceIndex, uint32_t remoteDeviceIndex, VkPeerMemoryFeatureFlags* pPeerMemoryFeatures) {
    BeforeDirect();
    return original.vkGetDeviceGroupPeerMemoryFeatures(device, heapIndex, localDeviceIndex, remoteDeviceIndex, pPeerMemoryFeatures);
}
static VKAPI_ATTR void VKAPI_CALL Wrapped_vkCmdSetDeviceMask(VkCommandBuffer commandBuffer, uint32_t deviceMask) {
    auto capture = [&](Writer& writer) {
        writer.Command([=] { InvalidateRawState(); original.vkCmdSetDeviceMask(ResolveCommand(commandBuffer), deviceMask); });
    };
    if (auto* stream = RecordingStream()) {
        if (stream->Enqueue(capture)) { return; }
    } else if (auto* apart = ApartStream()) [[unlikely]] {
        apart->Enqueue(capture);
        return;
    }
    if (commandBuffer == Placeholder() && t_passive) [[unlikely]] { FailPassiveSegment(); return; }
    if (commandBuffer == Marker()) [[unlikely]] { FailApart(); return; }
    BeforeDirect();
    return original.vkCmdSetDeviceMask(commandBuffer, deviceMask);
}
static VKAPI_ATTR VkResult VKAPI_CALL Wrapped_vkEnumeratePhysicalDeviceGroups(VkInstance instance, uint32_t* pPhysicalDeviceGroupCount, VkPhysicalDeviceGroupProperties* pPhysicalDeviceGroupProperties) {
    BeforeDirect();
    return original.vkEnumeratePhysicalDeviceGroups(instance, pPhysicalDeviceGroupCount, pPhysicalDeviceGroupProperties);
}
static VKAPI_ATTR void VKAPI_CALL Wrapped_vkGetImageMemoryRequirements2(VkDevice device, const VkImageMemoryRequirementsInfo2* pInfo, VkMemoryRequirements2* pMemoryRequirements) {
    BeforeDirect();
    return original.vkGetImageMemoryRequirements2(device, pInfo, pMemoryRequirements);
}
static VKAPI_ATTR void VKAPI_CALL Wrapped_vkGetBufferMemoryRequirements2(VkDevice device, const VkBufferMemoryRequirementsInfo2* pInfo, VkMemoryRequirements2* pMemoryRequirements) {
    BeforeDirect();
    return original.vkGetBufferMemoryRequirements2(device, pInfo, pMemoryRequirements);
}
static VKAPI_ATTR void VKAPI_CALL Wrapped_vkGetImageSparseMemoryRequirements2(VkDevice device, const VkImageSparseMemoryRequirementsInfo2* pInfo, uint32_t* pSparseMemoryRequirementCount, VkSparseImageMemoryRequirements2* pSparseMemoryRequirements) {
    BeforeDirect();
    return original.vkGetImageSparseMemoryRequirements2(device, pInfo, pSparseMemoryRequirementCount, pSparseMemoryRequirements);
}
static VKAPI_ATTR void VKAPI_CALL Wrapped_vkGetPhysicalDeviceFeatures2(VkPhysicalDevice physicalDevice, VkPhysicalDeviceFeatures2* pFeatures) {
    BeforeDirect();
    return original.vkGetPhysicalDeviceFeatures2(physicalDevice, pFeatures);
}
static VKAPI_ATTR void VKAPI_CALL Wrapped_vkGetPhysicalDeviceProperties2(VkPhysicalDevice physicalDevice, VkPhysicalDeviceProperties2* pProperties) {
    BeforeDirect();
    return original.vkGetPhysicalDeviceProperties2(physicalDevice, pProperties);
}
static VKAPI_ATTR void VKAPI_CALL Wrapped_vkGetPhysicalDeviceFormatProperties2(VkPhysicalDevice physicalDevice, VkFormat format, VkFormatProperties2* pFormatProperties) {
    BeforeDirect();
    return original.vkGetPhysicalDeviceFormatProperties2(physicalDevice, format, pFormatProperties);
}
static VKAPI_ATTR VkResult VKAPI_CALL Wrapped_vkGetPhysicalDeviceImageFormatProperties2(VkPhysicalDevice physicalDevice, const VkPhysicalDeviceImageFormatInfo2* pImageFormatInfo, VkImageFormatProperties2* pImageFormatProperties) {
    BeforeDirect();
    return original.vkGetPhysicalDeviceImageFormatProperties2(physicalDevice, pImageFormatInfo, pImageFormatProperties);
}
static VKAPI_ATTR void VKAPI_CALL Wrapped_vkGetPhysicalDeviceQueueFamilyProperties2(VkPhysicalDevice physicalDevice, uint32_t* pQueueFamilyPropertyCount, VkQueueFamilyProperties2* pQueueFamilyProperties) {
    BeforeDirect();
    return original.vkGetPhysicalDeviceQueueFamilyProperties2(physicalDevice, pQueueFamilyPropertyCount, pQueueFamilyProperties);
}
static VKAPI_ATTR void VKAPI_CALL Wrapped_vkGetPhysicalDeviceMemoryProperties2(VkPhysicalDevice physicalDevice, VkPhysicalDeviceMemoryProperties2* pMemoryProperties) {
    BeforeDirect();
    return original.vkGetPhysicalDeviceMemoryProperties2(physicalDevice, pMemoryProperties);
}
static VKAPI_ATTR void VKAPI_CALL Wrapped_vkGetPhysicalDeviceSparseImageFormatProperties2(VkPhysicalDevice physicalDevice, const VkPhysicalDeviceSparseImageFormatInfo2* pFormatInfo, uint32_t* pPropertyCount, VkSparseImageFormatProperties2* pProperties) {
    BeforeDirect();
    return original.vkGetPhysicalDeviceSparseImageFormatProperties2(physicalDevice, pFormatInfo, pPropertyCount, pProperties);
}
static VKAPI_ATTR void VKAPI_CALL Wrapped_vkTrimCommandPool(VkDevice device, VkCommandPool commandPool, VkCommandPoolTrimFlags flags) {
    BeforeDirect();
    return original.vkTrimCommandPool(device, commandPool, flags);
}
static VKAPI_ATTR void VKAPI_CALL Wrapped_vkGetDeviceQueue2(VkDevice device, const VkDeviceQueueInfo2* pQueueInfo, VkQueue* pQueue) {
    BeforeDirect();
    return original.vkGetDeviceQueue2(device, pQueueInfo, pQueue);
}
static VKAPI_ATTR void VKAPI_CALL Wrapped_vkGetPhysicalDeviceExternalBufferProperties(VkPhysicalDevice physicalDevice, const VkPhysicalDeviceExternalBufferInfo* pExternalBufferInfo, VkExternalBufferProperties* pExternalBufferProperties) {
    BeforeDirect();
    return original.vkGetPhysicalDeviceExternalBufferProperties(physicalDevice, pExternalBufferInfo, pExternalBufferProperties);
}
static VKAPI_ATTR void VKAPI_CALL Wrapped_vkGetPhysicalDeviceExternalFenceProperties(VkPhysicalDevice physicalDevice, const VkPhysicalDeviceExternalFenceInfo* pExternalFenceInfo, VkExternalFenceProperties* pExternalFenceProperties) {
    BeforeDirect();
    return original.vkGetPhysicalDeviceExternalFenceProperties(physicalDevice, pExternalFenceInfo, pExternalFenceProperties);
}
static VKAPI_ATTR void VKAPI_CALL Wrapped_vkGetPhysicalDeviceExternalSemaphoreProperties(VkPhysicalDevice physicalDevice, const VkPhysicalDeviceExternalSemaphoreInfo* pExternalSemaphoreInfo, VkExternalSemaphoreProperties* pExternalSemaphoreProperties) {
    BeforeDirect();
    return original.vkGetPhysicalDeviceExternalSemaphoreProperties(physicalDevice, pExternalSemaphoreInfo, pExternalSemaphoreProperties);
}
static VKAPI_ATTR void VKAPI_CALL Wrapped_vkCmdDispatchBase(VkCommandBuffer commandBuffer, uint32_t baseGroupX, uint32_t baseGroupY, uint32_t baseGroupZ, uint32_t groupCountX, uint32_t groupCountY, uint32_t groupCountZ) {
    ++g_writing_calls;
    auto capture = [&](Writer& writer) {
        writer.Command([=] { original.vkCmdDispatchBase(ResolveCommand(commandBuffer), baseGroupX, baseGroupY, baseGroupZ, groupCountX, groupCountY, groupCountZ); });
    };
    if (auto* stream = RecordingStream()) {
        if (stream->Enqueue(capture)) { return; }
    } else if (auto* apart = ApartStream()) [[unlikely]] {
        apart->Enqueue(capture);
        return;
    }
    if (commandBuffer == Placeholder() && t_passive) [[unlikely]] { FailPassiveSegment(); return; }
    if (commandBuffer == Marker()) [[unlikely]] { FailApart(); return; }
    BeforeDirect();
    return original.vkCmdDispatchBase(commandBuffer, baseGroupX, baseGroupY, baseGroupZ, groupCountX, groupCountY, groupCountZ);
}
static VKAPI_ATTR VkResult VKAPI_CALL Wrapped_vkCreateDescriptorUpdateTemplate(VkDevice device, const VkDescriptorUpdateTemplateCreateInfo* pCreateInfo, const VkAllocationCallbacks* pAllocator, VkDescriptorUpdateTemplate* pDescriptorUpdateTemplate) {
    BeforeDirect();
    return original.vkCreateDescriptorUpdateTemplate(device, pCreateInfo, pAllocator, pDescriptorUpdateTemplate);
}
static VKAPI_ATTR void VKAPI_CALL Wrapped_vkDestroyDescriptorUpdateTemplate(VkDevice device, VkDescriptorUpdateTemplate descriptorUpdateTemplate, const VkAllocationCallbacks* pAllocator) {
    BeforeDirect();
    return original.vkDestroyDescriptorUpdateTemplate(device, descriptorUpdateTemplate, pAllocator);
}
static VKAPI_ATTR void VKAPI_CALL Wrapped_vkUpdateDescriptorSetWithTemplate(VkDevice device, VkDescriptorSet descriptorSet, VkDescriptorUpdateTemplate descriptorUpdateTemplate, const void* pData) {
    BeforeDirect();
    return original.vkUpdateDescriptorSetWithTemplate(device, descriptorSet, descriptorUpdateTemplate, pData);
}
static VKAPI_ATTR void VKAPI_CALL Wrapped_vkGetDescriptorSetLayoutSupport(VkDevice device, const VkDescriptorSetLayoutCreateInfo* pCreateInfo, VkDescriptorSetLayoutSupport* pSupport) {
    BeforeDirect();
    return original.vkGetDescriptorSetLayoutSupport(device, pCreateInfo, pSupport);
}
static VKAPI_ATTR VkResult VKAPI_CALL Wrapped_vkCreateSamplerYcbcrConversion(VkDevice device, const VkSamplerYcbcrConversionCreateInfo* pCreateInfo, const VkAllocationCallbacks* pAllocator, VkSamplerYcbcrConversion* pYcbcrConversion) {
    BeforeDirect();
    return original.vkCreateSamplerYcbcrConversion(device, pCreateInfo, pAllocator, pYcbcrConversion);
}
static VKAPI_ATTR void VKAPI_CALL Wrapped_vkDestroySamplerYcbcrConversion(VkDevice device, VkSamplerYcbcrConversion ycbcrConversion, const VkAllocationCallbacks* pAllocator) {
    BeforeDirect();
    return original.vkDestroySamplerYcbcrConversion(device, ycbcrConversion, pAllocator);
}
static VKAPI_ATTR void VKAPI_CALL Wrapped_vkResetQueryPool(VkDevice device, VkQueryPool queryPool, uint32_t firstQuery, uint32_t queryCount) {
    BeforeDirect();
    return original.vkResetQueryPool(device, queryPool, firstQuery, queryCount);
}
static VKAPI_ATTR VkResult VKAPI_CALL Wrapped_vkGetSemaphoreCounterValue(VkDevice device, VkSemaphore semaphore, uint64_t* pValue) {
    return original.vkGetSemaphoreCounterValue(device, semaphore, pValue);
}
static VKAPI_ATTR VkResult VKAPI_CALL Wrapped_vkWaitSemaphores(VkDevice device, const VkSemaphoreWaitInfo* pWaitInfo, uint64_t timeout) {
    return original.vkWaitSemaphores(device, pWaitInfo, timeout);
}
static VKAPI_ATTR VkResult VKAPI_CALL Wrapped_vkSignalSemaphore(VkDevice device, const VkSemaphoreSignalInfo* pSignalInfo) {
    BeforeDirect();
    return original.vkSignalSemaphore(device, pSignalInfo);
}
static VKAPI_ATTR VkDeviceAddress VKAPI_CALL Wrapped_vkGetBufferDeviceAddress(VkDevice device, const VkBufferDeviceAddressInfo* pInfo) {
    return original.vkGetBufferDeviceAddress(device, pInfo);
}
static VKAPI_ATTR uint64_t VKAPI_CALL Wrapped_vkGetBufferOpaqueCaptureAddress(VkDevice device, const VkBufferDeviceAddressInfo* pInfo) {
    BeforeDirect();
    return original.vkGetBufferOpaqueCaptureAddress(device, pInfo);
}
static VKAPI_ATTR uint64_t VKAPI_CALL Wrapped_vkGetDeviceMemoryOpaqueCaptureAddress(VkDevice device, const VkDeviceMemoryOpaqueCaptureAddressInfo* pInfo) {
    BeforeDirect();
    return original.vkGetDeviceMemoryOpaqueCaptureAddress(device, pInfo);
}
static VKAPI_ATTR void VKAPI_CALL Wrapped_vkCmdDrawIndirectCount(VkCommandBuffer commandBuffer, VkBuffer buffer, VkDeviceSize offset, VkBuffer countBuffer, VkDeviceSize countBufferOffset, uint32_t maxDrawCount, uint32_t stride) {
    ++g_writing_calls;
    auto capture = [&](Writer& writer) {
        writer.Command([=] { original.vkCmdDrawIndirectCount(ResolveCommand(commandBuffer), buffer, offset, countBuffer, countBufferOffset, maxDrawCount, stride); });
    };
    if (auto* stream = RecordingStream()) {
        if (stream->Enqueue(capture)) { return; }
    } else if (auto* apart = ApartStream()) [[unlikely]] {
        apart->Enqueue(capture);
        return;
    }
    if (commandBuffer == Placeholder() && t_passive) [[unlikely]] { FailPassiveSegment(); return; }
    if (commandBuffer == Marker()) [[unlikely]] { FailApart(); return; }
    BeforeDirect();
    return original.vkCmdDrawIndirectCount(commandBuffer, buffer, offset, countBuffer, countBufferOffset, maxDrawCount, stride);
}
static VKAPI_ATTR void VKAPI_CALL Wrapped_vkCmdDrawIndexedIndirectCount(VkCommandBuffer commandBuffer, VkBuffer buffer, VkDeviceSize offset, VkBuffer countBuffer, VkDeviceSize countBufferOffset, uint32_t maxDrawCount, uint32_t stride) {
    ++g_writing_calls;
    auto capture = [&](Writer& writer) {
        writer.Command([=] { original.vkCmdDrawIndexedIndirectCount(ResolveCommand(commandBuffer), buffer, offset, countBuffer, countBufferOffset, maxDrawCount, stride); });
    };
    if (auto* stream = RecordingStream()) {
        if (stream->Enqueue(capture)) { return; }
    } else if (auto* apart = ApartStream()) [[unlikely]] {
        apart->Enqueue(capture);
        return;
    }
    if (commandBuffer == Placeholder() && t_passive) [[unlikely]] { FailPassiveSegment(); return; }
    if (commandBuffer == Marker()) [[unlikely]] { FailApart(); return; }
    BeforeDirect();
    return original.vkCmdDrawIndexedIndirectCount(commandBuffer, buffer, offset, countBuffer, countBufferOffset, maxDrawCount, stride);
}
static VKAPI_ATTR VkResult VKAPI_CALL Wrapped_vkCreateRenderPass2(VkDevice device, const VkRenderPassCreateInfo2* pCreateInfo, const VkAllocationCallbacks* pAllocator, VkRenderPass* pRenderPass) {
    BeforeDirect();
    return original.vkCreateRenderPass2(device, pCreateInfo, pAllocator, pRenderPass);
}
static VKAPI_ATTR void VKAPI_CALL Wrapped_vkCmdBeginRenderPass2(VkCommandBuffer commandBuffer, const VkRenderPassBeginInfo*      pRenderPassBegin, const VkSubpassBeginInfo*      pSubpassBeginInfo) {
    if (commandBuffer == Placeholder() && t_passive) [[unlikely]] { FailPassiveSegment(); return; }
    if (commandBuffer == Marker()) [[unlikely]] { FailApart(); return; }
    BeforeDirect();
    return original.vkCmdBeginRenderPass2(commandBuffer, pRenderPassBegin, pSubpassBeginInfo);
}
static VKAPI_ATTR void VKAPI_CALL Wrapped_vkCmdNextSubpass2(VkCommandBuffer commandBuffer, const VkSubpassBeginInfo*      pSubpassBeginInfo, const VkSubpassEndInfo*        pSubpassEndInfo) {
    auto capture = [&](Writer& writer) {
        auto copied_pSubpassBeginInfo = writer.Copy(pSubpassBeginInfo, 1);
        auto copied_pSubpassEndInfo = writer.Copy(pSubpassEndInfo, 1);
        writer.Command([=] { InvalidateRawState(); original.vkCmdNextSubpass2(ResolveCommand(commandBuffer), copied_pSubpassBeginInfo, copied_pSubpassEndInfo); });
    };
    if (auto* stream = RecordingStream()) {
        if (stream->Enqueue(capture)) { return; }
    } else if (auto* apart = ApartStream()) [[unlikely]] {
        apart->Enqueue(capture);
        return;
    }
    if (commandBuffer == Placeholder() && t_passive) [[unlikely]] { FailPassiveSegment(); return; }
    if (commandBuffer == Marker()) [[unlikely]] { FailApart(); return; }
    BeforeDirect();
    return original.vkCmdNextSubpass2(commandBuffer, pSubpassBeginInfo, pSubpassEndInfo);
}
static VKAPI_ATTR void VKAPI_CALL Wrapped_vkCmdEndRenderPass2(VkCommandBuffer commandBuffer, const VkSubpassEndInfo*        pSubpassEndInfo) {
    auto capture = [&](Writer& writer) {
        auto copied_pSubpassEndInfo = writer.Copy(pSubpassEndInfo, 1);
        writer.Command([=] { original.vkCmdEndRenderPass2(ResolveCommand(commandBuffer), copied_pSubpassEndInfo); });
    };
    if (auto* stream = RecordingStream()) {
        if (stream->Enqueue(capture)) { return; }
    } else if (auto* apart = ApartStream()) [[unlikely]] {
        apart->Enqueue(capture);
        return;
    }
    if (commandBuffer == Placeholder() && t_passive) [[unlikely]] { FailPassiveSegment(); return; }
    if (commandBuffer == Marker()) [[unlikely]] { FailApart(); return; }
    BeforeDirect();
    return original.vkCmdEndRenderPass2(commandBuffer, pSubpassEndInfo);
}
static VKAPI_ATTR VkResult VKAPI_CALL Wrapped_vkGetPhysicalDeviceToolProperties(VkPhysicalDevice physicalDevice, uint32_t* pToolCount, VkPhysicalDeviceToolProperties* pToolProperties) {
    BeforeDirect();
    return original.vkGetPhysicalDeviceToolProperties(physicalDevice, pToolCount, pToolProperties);
}
static VKAPI_ATTR VkResult VKAPI_CALL Wrapped_vkCreatePrivateDataSlot(VkDevice device, const VkPrivateDataSlotCreateInfo* pCreateInfo, const VkAllocationCallbacks* pAllocator, VkPrivateDataSlot* pPrivateDataSlot) {
    BeforeDirect();
    return original.vkCreatePrivateDataSlot(device, pCreateInfo, pAllocator, pPrivateDataSlot);
}
static VKAPI_ATTR void VKAPI_CALL Wrapped_vkDestroyPrivateDataSlot(VkDevice device, VkPrivateDataSlot privateDataSlot, const VkAllocationCallbacks* pAllocator) {
    BeforeDirect();
    return original.vkDestroyPrivateDataSlot(device, privateDataSlot, pAllocator);
}
static VKAPI_ATTR VkResult VKAPI_CALL Wrapped_vkSetPrivateData(VkDevice device, VkObjectType objectType, uint64_t objectHandle, VkPrivateDataSlot privateDataSlot, uint64_t data) {
    BeforeDirect();
    return original.vkSetPrivateData(device, objectType, objectHandle, privateDataSlot, data);
}
static VKAPI_ATTR void VKAPI_CALL Wrapped_vkGetPrivateData(VkDevice device, VkObjectType objectType, uint64_t objectHandle, VkPrivateDataSlot privateDataSlot, uint64_t* pData) {
    BeforeDirect();
    return original.vkGetPrivateData(device, objectType, objectHandle, privateDataSlot, pData);
}
static VKAPI_ATTR void VKAPI_CALL Wrapped_vkCmdPipelineBarrier2(VkCommandBuffer                   commandBuffer, const VkDependencyInfo*                             pDependencyInfo) {
    ++g_sync_calls;
    auto capture = [&](Writer& writer) {
        auto copied_pDependencyInfo = writer.Copy(pDependencyInfo, 1);
        writer.Command([=] { original.vkCmdPipelineBarrier2(ResolveCommand(commandBuffer), copied_pDependencyInfo); });
    };
    if (auto* stream = RecordingStream()) {
        if (stream->Enqueue(capture)) { return; }
    } else if (auto* apart = ApartStream()) [[unlikely]] {
        apart->Enqueue(capture);
        return;
    }
    if (commandBuffer == Placeholder() && t_passive) [[unlikely]] { FailPassiveSegment(); return; }
    if (commandBuffer == Marker()) [[unlikely]] { FailApart(); return; }
    BeforeDirect();
    return original.vkCmdPipelineBarrier2(commandBuffer, pDependencyInfo);
}
static VKAPI_ATTR void VKAPI_CALL Wrapped_vkCmdWriteTimestamp2(VkCommandBuffer                   commandBuffer, VkPipelineStageFlags2               stage, VkQueryPool                                         queryPool, uint32_t                                            query) {
    ++g_sync_calls;
    auto capture = [&](Writer& writer) {
        writer.Command([=] { original.vkCmdWriteTimestamp2(ResolveCommand(commandBuffer), stage, queryPool, query); });
    };
    if (auto* stream = RecordingStream()) {
        if (stream->Enqueue(capture)) { return; }
    } else if (auto* apart = ApartStream()) [[unlikely]] {
        apart->Enqueue(capture);
        return;
    }
    if (commandBuffer == Placeholder() && t_passive) [[unlikely]] { FailPassiveSegment(); return; }
    if (commandBuffer == Marker()) [[unlikely]] { FailApart(); return; }
    BeforeDirect();
    return original.vkCmdWriteTimestamp2(commandBuffer, stage, queryPool, query);
}
static VKAPI_ATTR VkResult VKAPI_CALL Wrapped_vkQueueSubmit2(VkQueue                           queue, uint32_t                            submitCount, const VkSubmitInfo2*              pSubmits, VkFence           fence) {
    BeforeDirect();
    return original.vkQueueSubmit2(queue, submitCount, pSubmits, fence);
}
static VKAPI_ATTR void VKAPI_CALL Wrapped_vkCmdCopyBuffer2(VkCommandBuffer commandBuffer, const VkCopyBufferInfo2* pCopyBufferInfo) {
    ++g_writing_calls;
    if (commandBuffer == Placeholder() && t_passive) [[unlikely]] { FailPassiveSegment(); return; }
    if (commandBuffer == Marker()) [[unlikely]] { FailApart(); return; }
    BeforeDirect();
    return original.vkCmdCopyBuffer2(commandBuffer, pCopyBufferInfo);
}
static VKAPI_ATTR void VKAPI_CALL Wrapped_vkCmdCopyImage2(VkCommandBuffer commandBuffer, const VkCopyImageInfo2* pCopyImageInfo) {
    ++g_writing_calls;
    if (commandBuffer == Placeholder() && t_passive) [[unlikely]] { FailPassiveSegment(); return; }
    if (commandBuffer == Marker()) [[unlikely]] { FailApart(); return; }
    BeforeDirect();
    return original.vkCmdCopyImage2(commandBuffer, pCopyImageInfo);
}
static VKAPI_ATTR void VKAPI_CALL Wrapped_vkCmdCopyBufferToImage2(VkCommandBuffer commandBuffer, const VkCopyBufferToImageInfo2* pCopyBufferToImageInfo) {
    ++g_writing_calls;
    if (commandBuffer == Placeholder() && t_passive) [[unlikely]] { FailPassiveSegment(); return; }
    if (commandBuffer == Marker()) [[unlikely]] { FailApart(); return; }
    BeforeDirect();
    return original.vkCmdCopyBufferToImage2(commandBuffer, pCopyBufferToImageInfo);
}
static VKAPI_ATTR void VKAPI_CALL Wrapped_vkCmdCopyImageToBuffer2(VkCommandBuffer commandBuffer, const VkCopyImageToBufferInfo2* pCopyImageToBufferInfo) {
    ++g_writing_calls;
    if (commandBuffer == Placeholder() && t_passive) [[unlikely]] { FailPassiveSegment(); return; }
    if (commandBuffer == Marker()) [[unlikely]] { FailApart(); return; }
    BeforeDirect();
    return original.vkCmdCopyImageToBuffer2(commandBuffer, pCopyImageToBufferInfo);
}
static VKAPI_ATTR void VKAPI_CALL Wrapped_vkGetDeviceBufferMemoryRequirements(VkDevice device, const VkDeviceBufferMemoryRequirements* pInfo, VkMemoryRequirements2* pMemoryRequirements) {
    BeforeDirect();
    return original.vkGetDeviceBufferMemoryRequirements(device, pInfo, pMemoryRequirements);
}
static VKAPI_ATTR void VKAPI_CALL Wrapped_vkGetDeviceImageMemoryRequirements(VkDevice device, const VkDeviceImageMemoryRequirements* pInfo, VkMemoryRequirements2* pMemoryRequirements) {
    BeforeDirect();
    return original.vkGetDeviceImageMemoryRequirements(device, pInfo, pMemoryRequirements);
}
static VKAPI_ATTR void VKAPI_CALL Wrapped_vkGetDeviceImageSparseMemoryRequirements(VkDevice device, const VkDeviceImageMemoryRequirements* pInfo, uint32_t* pSparseMemoryRequirementCount, VkSparseImageMemoryRequirements2* pSparseMemoryRequirements) {
    BeforeDirect();
    return original.vkGetDeviceImageSparseMemoryRequirements(device, pInfo, pSparseMemoryRequirementCount, pSparseMemoryRequirements);
}
static VKAPI_ATTR void VKAPI_CALL Wrapped_vkCmdSetEvent2(VkCommandBuffer                   commandBuffer, VkEvent                                             event, const VkDependencyInfo*                             pDependencyInfo) {
    auto capture = [&](Writer& writer) {
        auto copied_pDependencyInfo = writer.Copy(pDependencyInfo, 1);
        writer.Command([=] { InvalidateRawState(); original.vkCmdSetEvent2(ResolveCommand(commandBuffer), event, copied_pDependencyInfo); });
    };
    if (auto* stream = RecordingStream()) {
        if (stream->Enqueue(capture)) { return; }
    } else if (auto* apart = ApartStream()) [[unlikely]] {
        apart->Enqueue(capture);
        return;
    }
    if (commandBuffer == Placeholder() && t_passive) [[unlikely]] { FailPassiveSegment(); return; }
    if (commandBuffer == Marker()) [[unlikely]] { FailApart(); return; }
    BeforeDirect();
    return original.vkCmdSetEvent2(commandBuffer, event, pDependencyInfo);
}
static VKAPI_ATTR void VKAPI_CALL Wrapped_vkCmdResetEvent2(VkCommandBuffer                   commandBuffer, VkEvent                                             event, VkPipelineStageFlags2               stageMask) {
    auto capture = [&](Writer& writer) {
        writer.Command([=] { original.vkCmdResetEvent2(ResolveCommand(commandBuffer), event, stageMask); });
    };
    if (auto* stream = RecordingStream()) {
        if (stream->Enqueue(capture)) { return; }
    } else if (auto* apart = ApartStream()) [[unlikely]] {
        apart->Enqueue(capture);
        return;
    }
    if (commandBuffer == Placeholder() && t_passive) [[unlikely]] { FailPassiveSegment(); return; }
    if (commandBuffer == Marker()) [[unlikely]] { FailApart(); return; }
    BeforeDirect();
    return original.vkCmdResetEvent2(commandBuffer, event, stageMask);
}
static VKAPI_ATTR void VKAPI_CALL Wrapped_vkCmdWaitEvents2(VkCommandBuffer                   commandBuffer, uint32_t                                            eventCount, const VkEvent*                     pEvents, const VkDependencyInfo*            pDependencyInfos) {
    auto capture = [&](Writer& writer) {
        auto copied_pEvents = writer.Copy(pEvents, eventCount);
        auto copied_pDependencyInfos = writer.Copy(pDependencyInfos, eventCount);
        writer.Command([=] { original.vkCmdWaitEvents2(ResolveCommand(commandBuffer), eventCount, copied_pEvents, copied_pDependencyInfos); });
    };
    if (auto* stream = RecordingStream()) {
        if (stream->Enqueue(capture)) { return; }
    } else if (auto* apart = ApartStream()) [[unlikely]] {
        apart->Enqueue(capture);
        return;
    }
    if (commandBuffer == Placeholder() && t_passive) [[unlikely]] { FailPassiveSegment(); return; }
    if (commandBuffer == Marker()) [[unlikely]] { FailApart(); return; }
    BeforeDirect();
    return original.vkCmdWaitEvents2(commandBuffer, eventCount, pEvents, pDependencyInfos);
}
static VKAPI_ATTR void VKAPI_CALL Wrapped_vkCmdBlitImage2(VkCommandBuffer commandBuffer, const VkBlitImageInfo2* pBlitImageInfo) {
    ++g_writing_calls;
    if (commandBuffer == Placeholder() && t_passive) [[unlikely]] { FailPassiveSegment(); return; }
    if (commandBuffer == Marker()) [[unlikely]] { FailApart(); return; }
    BeforeDirect();
    return original.vkCmdBlitImage2(commandBuffer, pBlitImageInfo);
}
static VKAPI_ATTR void VKAPI_CALL Wrapped_vkCmdResolveImage2(VkCommandBuffer commandBuffer, const VkResolveImageInfo2* pResolveImageInfo) {
    ++g_writing_calls;
    if (commandBuffer == Placeholder() && t_passive) [[unlikely]] { FailPassiveSegment(); return; }
    if (commandBuffer == Marker()) [[unlikely]] { FailApart(); return; }
    BeforeDirect();
    return original.vkCmdResolveImage2(commandBuffer, pResolveImageInfo);
}
static VKAPI_ATTR void VKAPI_CALL Wrapped_vkCmdBeginRendering(VkCommandBuffer                   commandBuffer, const VkRenderingInfo*                              pRenderingInfo) {
    ++g_sync_calls;
    auto capture = [&](Writer& writer) {
        auto copied_pRenderingInfo = writer.Copy(pRenderingInfo, 1);
        writer.Command([=] { original.vkCmdBeginRendering(ResolveCommand(commandBuffer), copied_pRenderingInfo); });
    };
    if (auto* stream = RecordingStream()) {
        if (stream->Enqueue(capture)) { return; }
    } else if (auto* apart = ApartStream()) [[unlikely]] {
        apart->Enqueue(capture);
        return;
    }
    if (commandBuffer == Placeholder() && t_passive) [[unlikely]] { FailPassiveSegment(); return; }
    if (commandBuffer == Marker()) [[unlikely]] { FailApart(); return; }
    BeforeDirect();
    return original.vkCmdBeginRendering(commandBuffer, pRenderingInfo);
}
static VKAPI_ATTR void VKAPI_CALL Wrapped_vkCmdEndRendering(VkCommandBuffer                   commandBuffer) {
    auto capture = [&](Writer& writer) {
        writer.Command([=] { original.vkCmdEndRendering(ResolveCommand(commandBuffer)); });
    };
    if (auto* stream = RecordingStream()) {
        if (stream->Enqueue(capture)) { return; }
    } else if (auto* apart = ApartStream()) [[unlikely]] {
        apart->Enqueue(capture);
        return;
    }
    if (commandBuffer == Placeholder() && t_passive) [[unlikely]] { FailPassiveSegment(); return; }
    if (commandBuffer == Marker()) [[unlikely]] { FailApart(); return; }
    BeforeDirect();
    return original.vkCmdEndRendering(commandBuffer);
}
static VKAPI_ATTR void VKAPI_CALL Wrapped_vkCmdSetCullMode(VkCommandBuffer commandBuffer, VkCullModeFlags cullMode) {
    auto capture = [&](Writer& writer) {
        writer.Command([=] { InvalidateRawState(); original.vkCmdSetCullMode(ResolveCommand(commandBuffer), cullMode); });
    };
    if (auto* stream = RecordingStream()) {
        if (stream->Enqueue(capture)) { return; }
    } else if (auto* apart = ApartStream()) [[unlikely]] {
        apart->Enqueue(capture);
        return;
    }
    if (commandBuffer == Placeholder() && t_passive) [[unlikely]] { FailPassiveSegment(); return; }
    if (commandBuffer == Marker()) [[unlikely]] { FailApart(); return; }
    BeforeDirect();
    return original.vkCmdSetCullMode(commandBuffer, cullMode);
}
static VKAPI_ATTR void VKAPI_CALL Wrapped_vkCmdSetFrontFace(VkCommandBuffer commandBuffer, VkFrontFace frontFace) {
    auto capture = [&](Writer& writer) {
        writer.Command([=] { InvalidateRawState(); original.vkCmdSetFrontFace(ResolveCommand(commandBuffer), frontFace); });
    };
    if (auto* stream = RecordingStream()) {
        if (stream->Enqueue(capture)) { return; }
    } else if (auto* apart = ApartStream()) [[unlikely]] {
        apart->Enqueue(capture);
        return;
    }
    if (commandBuffer == Placeholder() && t_passive) [[unlikely]] { FailPassiveSegment(); return; }
    if (commandBuffer == Marker()) [[unlikely]] { FailApart(); return; }
    BeforeDirect();
    return original.vkCmdSetFrontFace(commandBuffer, frontFace);
}
static VKAPI_ATTR void VKAPI_CALL Wrapped_vkCmdSetPrimitiveTopology(VkCommandBuffer commandBuffer, VkPrimitiveTopology primitiveTopology) {
    auto capture = [&](Writer& writer) {
        writer.Command([=] { InvalidateRawState(); original.vkCmdSetPrimitiveTopology(ResolveCommand(commandBuffer), primitiveTopology); });
    };
    if (auto* stream = RecordingStream()) {
        if (stream->Enqueue(capture)) { return; }
    } else if (auto* apart = ApartStream()) [[unlikely]] {
        apart->Enqueue(capture);
        return;
    }
    if (commandBuffer == Placeholder() && t_passive) [[unlikely]] { FailPassiveSegment(); return; }
    if (commandBuffer == Marker()) [[unlikely]] { FailApart(); return; }
    BeforeDirect();
    return original.vkCmdSetPrimitiveTopology(commandBuffer, primitiveTopology);
}
static VKAPI_ATTR void VKAPI_CALL Wrapped_vkCmdSetViewportWithCount(VkCommandBuffer commandBuffer, uint32_t viewportCount, const VkViewport* pViewports) {
    auto capture = [&](Writer& writer) {
        auto copied_pViewports = writer.Copy(pViewports, viewportCount);
        writer.Command([=] { InvalidateRawState(); original.vkCmdSetViewportWithCount(ResolveCommand(commandBuffer), viewportCount, copied_pViewports); });
    };
    if (auto* stream = RecordingStream()) {
        if (stream->Enqueue(capture)) { return; }
    } else if (auto* apart = ApartStream()) [[unlikely]] {
        apart->Enqueue(capture);
        return;
    }
    if (commandBuffer == Placeholder() && t_passive) [[unlikely]] { FailPassiveSegment(); return; }
    if (commandBuffer == Marker()) [[unlikely]] { FailApart(); return; }
    BeforeDirect();
    return original.vkCmdSetViewportWithCount(commandBuffer, viewportCount, pViewports);
}
static VKAPI_ATTR void VKAPI_CALL Wrapped_vkCmdSetScissorWithCount(VkCommandBuffer commandBuffer, uint32_t scissorCount, const VkRect2D* pScissors) {
    auto capture = [&](Writer& writer) {
        auto copied_pScissors = writer.Copy(pScissors, scissorCount);
        writer.Command([=] { InvalidateRawState(); original.vkCmdSetScissorWithCount(ResolveCommand(commandBuffer), scissorCount, copied_pScissors); });
    };
    if (auto* stream = RecordingStream()) {
        if (stream->Enqueue(capture)) { return; }
    } else if (auto* apart = ApartStream()) [[unlikely]] {
        apart->Enqueue(capture);
        return;
    }
    if (commandBuffer == Placeholder() && t_passive) [[unlikely]] { FailPassiveSegment(); return; }
    if (commandBuffer == Marker()) [[unlikely]] { FailApart(); return; }
    BeforeDirect();
    return original.vkCmdSetScissorWithCount(commandBuffer, scissorCount, pScissors);
}
static VKAPI_ATTR void VKAPI_CALL Wrapped_vkCmdBindVertexBuffers2(VkCommandBuffer commandBuffer, uint32_t firstBinding, uint32_t bindingCount, const VkBuffer* pBuffers, const VkDeviceSize* pOffsets, const VkDeviceSize* pSizes, const VkDeviceSize* pStrides) {
    auto capture = [&](Writer& writer) {
        auto copied_pBuffers = writer.Copy(pBuffers, bindingCount);
        auto copied_pOffsets = writer.Copy(pOffsets, bindingCount);
        auto copied_pSizes = writer.Copy(pSizes, bindingCount);
        auto copied_pStrides = writer.Copy(pStrides, bindingCount);
        writer.Command([=] { original.vkCmdBindVertexBuffers2(ResolveCommand(commandBuffer), firstBinding, bindingCount, copied_pBuffers, copied_pOffsets, copied_pSizes, copied_pStrides); });
    };
    if (auto* stream = RecordingStream()) {
        if (stream->Enqueue(capture)) { return; }
    } else if (auto* apart = ApartStream()) [[unlikely]] {
        apart->Enqueue(capture);
        return;
    }
    if (commandBuffer == Placeholder() && t_passive) [[unlikely]] { FailPassiveSegment(); return; }
    if (commandBuffer == Marker()) [[unlikely]] { FailApart(); return; }
    BeforeDirect();
    return original.vkCmdBindVertexBuffers2(commandBuffer, firstBinding, bindingCount, pBuffers, pOffsets, pSizes, pStrides);
}
static VKAPI_ATTR void VKAPI_CALL Wrapped_vkCmdSetDepthTestEnable(VkCommandBuffer commandBuffer, VkBool32 depthTestEnable) {
    auto capture = [&](Writer& writer) {
        writer.Command([=] { InvalidateRawState(); original.vkCmdSetDepthTestEnable(ResolveCommand(commandBuffer), depthTestEnable); });
    };
    if (auto* stream = RecordingStream()) {
        if (stream->Enqueue(capture)) { return; }
    } else if (auto* apart = ApartStream()) [[unlikely]] {
        apart->Enqueue(capture);
        return;
    }
    if (commandBuffer == Placeholder() && t_passive) [[unlikely]] { FailPassiveSegment(); return; }
    if (commandBuffer == Marker()) [[unlikely]] { FailApart(); return; }
    BeforeDirect();
    return original.vkCmdSetDepthTestEnable(commandBuffer, depthTestEnable);
}
static VKAPI_ATTR void VKAPI_CALL Wrapped_vkCmdSetDepthWriteEnable(VkCommandBuffer commandBuffer, VkBool32 depthWriteEnable) {
    auto capture = [&](Writer& writer) {
        writer.Command([=] { InvalidateRawState(); original.vkCmdSetDepthWriteEnable(ResolveCommand(commandBuffer), depthWriteEnable); });
    };
    if (auto* stream = RecordingStream()) {
        if (stream->Enqueue(capture)) { return; }
    } else if (auto* apart = ApartStream()) [[unlikely]] {
        apart->Enqueue(capture);
        return;
    }
    if (commandBuffer == Placeholder() && t_passive) [[unlikely]] { FailPassiveSegment(); return; }
    if (commandBuffer == Marker()) [[unlikely]] { FailApart(); return; }
    BeforeDirect();
    return original.vkCmdSetDepthWriteEnable(commandBuffer, depthWriteEnable);
}
static VKAPI_ATTR void VKAPI_CALL Wrapped_vkCmdSetDepthCompareOp(VkCommandBuffer commandBuffer, VkCompareOp depthCompareOp) {
    auto capture = [&](Writer& writer) {
        writer.Command([=] { InvalidateRawState(); original.vkCmdSetDepthCompareOp(ResolveCommand(commandBuffer), depthCompareOp); });
    };
    if (auto* stream = RecordingStream()) {
        if (stream->Enqueue(capture)) { return; }
    } else if (auto* apart = ApartStream()) [[unlikely]] {
        apart->Enqueue(capture);
        return;
    }
    if (commandBuffer == Placeholder() && t_passive) [[unlikely]] { FailPassiveSegment(); return; }
    if (commandBuffer == Marker()) [[unlikely]] { FailApart(); return; }
    BeforeDirect();
    return original.vkCmdSetDepthCompareOp(commandBuffer, depthCompareOp);
}
static VKAPI_ATTR void VKAPI_CALL Wrapped_vkCmdSetDepthBoundsTestEnable(VkCommandBuffer commandBuffer, VkBool32 depthBoundsTestEnable) {
    auto capture = [&](Writer& writer) {
        writer.Command([=] { InvalidateRawState(); original.vkCmdSetDepthBoundsTestEnable(ResolveCommand(commandBuffer), depthBoundsTestEnable); });
    };
    if (auto* stream = RecordingStream()) {
        if (stream->Enqueue(capture)) { return; }
    } else if (auto* apart = ApartStream()) [[unlikely]] {
        apart->Enqueue(capture);
        return;
    }
    if (commandBuffer == Placeholder() && t_passive) [[unlikely]] { FailPassiveSegment(); return; }
    if (commandBuffer == Marker()) [[unlikely]] { FailApart(); return; }
    BeforeDirect();
    return original.vkCmdSetDepthBoundsTestEnable(commandBuffer, depthBoundsTestEnable);
}
static VKAPI_ATTR void VKAPI_CALL Wrapped_vkCmdSetStencilTestEnable(VkCommandBuffer commandBuffer, VkBool32 stencilTestEnable) {
    auto capture = [&](Writer& writer) {
        writer.Command([=] { InvalidateRawState(); original.vkCmdSetStencilTestEnable(ResolveCommand(commandBuffer), stencilTestEnable); });
    };
    if (auto* stream = RecordingStream()) {
        if (stream->Enqueue(capture)) { return; }
    } else if (auto* apart = ApartStream()) [[unlikely]] {
        apart->Enqueue(capture);
        return;
    }
    if (commandBuffer == Placeholder() && t_passive) [[unlikely]] { FailPassiveSegment(); return; }
    if (commandBuffer == Marker()) [[unlikely]] { FailApart(); return; }
    BeforeDirect();
    return original.vkCmdSetStencilTestEnable(commandBuffer, stencilTestEnable);
}
static VKAPI_ATTR void VKAPI_CALL Wrapped_vkCmdSetStencilOp(VkCommandBuffer commandBuffer, VkStencilFaceFlags faceMask, VkStencilOp failOp, VkStencilOp passOp, VkStencilOp depthFailOp, VkCompareOp compareOp) {
    auto capture = [&](Writer& writer) {
        writer.Command([=] { InvalidateRawState(); original.vkCmdSetStencilOp(ResolveCommand(commandBuffer), faceMask, failOp, passOp, depthFailOp, compareOp); });
    };
    if (auto* stream = RecordingStream()) {
        if (stream->Enqueue(capture)) { return; }
    } else if (auto* apart = ApartStream()) [[unlikely]] {
        apart->Enqueue(capture);
        return;
    }
    if (commandBuffer == Placeholder() && t_passive) [[unlikely]] { FailPassiveSegment(); return; }
    if (commandBuffer == Marker()) [[unlikely]] { FailApart(); return; }
    BeforeDirect();
    return original.vkCmdSetStencilOp(commandBuffer, faceMask, failOp, passOp, depthFailOp, compareOp);
}
static VKAPI_ATTR void VKAPI_CALL Wrapped_vkCmdSetRasterizerDiscardEnable(VkCommandBuffer commandBuffer, VkBool32 rasterizerDiscardEnable) {
    auto capture = [&](Writer& writer) {
        writer.Command([=] { InvalidateRawState(); original.vkCmdSetRasterizerDiscardEnable(ResolveCommand(commandBuffer), rasterizerDiscardEnable); });
    };
    if (auto* stream = RecordingStream()) {
        if (stream->Enqueue(capture)) { return; }
    } else if (auto* apart = ApartStream()) [[unlikely]] {
        apart->Enqueue(capture);
        return;
    }
    if (commandBuffer == Placeholder() && t_passive) [[unlikely]] { FailPassiveSegment(); return; }
    if (commandBuffer == Marker()) [[unlikely]] { FailApart(); return; }
    BeforeDirect();
    return original.vkCmdSetRasterizerDiscardEnable(commandBuffer, rasterizerDiscardEnable);
}
static VKAPI_ATTR void VKAPI_CALL Wrapped_vkCmdSetDepthBiasEnable(VkCommandBuffer commandBuffer, VkBool32 depthBiasEnable) {
    auto capture = [&](Writer& writer) {
        writer.Command([=] { InvalidateRawState(); original.vkCmdSetDepthBiasEnable(ResolveCommand(commandBuffer), depthBiasEnable); });
    };
    if (auto* stream = RecordingStream()) {
        if (stream->Enqueue(capture)) { return; }
    } else if (auto* apart = ApartStream()) [[unlikely]] {
        apart->Enqueue(capture);
        return;
    }
    if (commandBuffer == Placeholder() && t_passive) [[unlikely]] { FailPassiveSegment(); return; }
    if (commandBuffer == Marker()) [[unlikely]] { FailApart(); return; }
    BeforeDirect();
    return original.vkCmdSetDepthBiasEnable(commandBuffer, depthBiasEnable);
}
static VKAPI_ATTR void VKAPI_CALL Wrapped_vkCmdSetPrimitiveRestartEnable(VkCommandBuffer commandBuffer, VkBool32 primitiveRestartEnable) {
    auto capture = [&](Writer& writer) {
        writer.Command([=] { InvalidateRawState(); original.vkCmdSetPrimitiveRestartEnable(ResolveCommand(commandBuffer), primitiveRestartEnable); });
    };
    if (auto* stream = RecordingStream()) {
        if (stream->Enqueue(capture)) { return; }
    } else if (auto* apart = ApartStream()) [[unlikely]] {
        apart->Enqueue(capture);
        return;
    }
    if (commandBuffer == Placeholder() && t_passive) [[unlikely]] { FailPassiveSegment(); return; }
    if (commandBuffer == Marker()) [[unlikely]] { FailApart(); return; }
    BeforeDirect();
    return original.vkCmdSetPrimitiveRestartEnable(commandBuffer, primitiveRestartEnable);
}
static VKAPI_ATTR VkResult VKAPI_CALL Wrapped_vkMapMemory2(VkDevice device, const VkMemoryMapInfo* pMemoryMapInfo, void** ppData) {
    BeforeDirect();
    return original.vkMapMemory2(device, pMemoryMapInfo, ppData);
}
static VKAPI_ATTR VkResult VKAPI_CALL Wrapped_vkUnmapMemory2(VkDevice device, const VkMemoryUnmapInfo* pMemoryUnmapInfo) {
    BeforeDirect();
    return original.vkUnmapMemory2(device, pMemoryUnmapInfo);
}
static VKAPI_ATTR void VKAPI_CALL Wrapped_vkGetDeviceImageSubresourceLayout(VkDevice device, const VkDeviceImageSubresourceInfo* pInfo, VkSubresourceLayout2* pLayout) {
    BeforeDirect();
    return original.vkGetDeviceImageSubresourceLayout(device, pInfo, pLayout);
}
static VKAPI_ATTR void VKAPI_CALL Wrapped_vkGetImageSubresourceLayout2(VkDevice device, VkImage image, const VkImageSubresource2* pSubresource, VkSubresourceLayout2* pLayout) {
    BeforeDirect();
    return original.vkGetImageSubresourceLayout2(device, image, pSubresource, pLayout);
}
static VKAPI_ATTR VkResult VKAPI_CALL Wrapped_vkCopyMemoryToImage(VkDevice device, const VkCopyMemoryToImageInfo*    pCopyMemoryToImageInfo) {
    BeforeDirect();
    return original.vkCopyMemoryToImage(device, pCopyMemoryToImageInfo);
}
static VKAPI_ATTR VkResult VKAPI_CALL Wrapped_vkCopyImageToMemory(VkDevice device, const VkCopyImageToMemoryInfo*    pCopyImageToMemoryInfo) {
    BeforeDirect();
    return original.vkCopyImageToMemory(device, pCopyImageToMemoryInfo);
}
static VKAPI_ATTR VkResult VKAPI_CALL Wrapped_vkCopyImageToImage(VkDevice device, const VkCopyImageToImageInfo*    pCopyImageToImageInfo) {
    BeforeDirect();
    return original.vkCopyImageToImage(device, pCopyImageToImageInfo);
}
static VKAPI_ATTR VkResult VKAPI_CALL Wrapped_vkTransitionImageLayout(VkDevice device, uint32_t transitionCount, const VkHostImageLayoutTransitionInfo*    pTransitions) {
    BeforeDirect();
    return original.vkTransitionImageLayout(device, transitionCount, pTransitions);
}
static VKAPI_ATTR void VKAPI_CALL Wrapped_vkCmdPushDescriptorSet(VkCommandBuffer commandBuffer, VkPipelineBindPoint pipelineBindPoint, VkPipelineLayout layout, uint32_t set, uint32_t descriptorWriteCount, const VkWriteDescriptorSet* pDescriptorWrites) {
    auto capture = [&](Writer& writer) {
        auto copied_pDescriptorWrites = writer.Copy(pDescriptorWrites, descriptorWriteCount);
        writer.Command([=] { original.vkCmdPushDescriptorSet(ResolveCommand(commandBuffer), pipelineBindPoint, layout, set, descriptorWriteCount, copied_pDescriptorWrites); });
    };
    if (auto* stream = RecordingStream()) {
        if (stream->Enqueue(capture)) { return; }
    } else if (auto* apart = ApartStream()) [[unlikely]] {
        apart->Enqueue(capture);
        return;
    }
    if (commandBuffer == Placeholder() && t_passive) [[unlikely]] { FailPassiveSegment(); return; }
    if (commandBuffer == Marker()) [[unlikely]] { FailApart(); return; }
    BeforeDirect();
    return original.vkCmdPushDescriptorSet(commandBuffer, pipelineBindPoint, layout, set, descriptorWriteCount, pDescriptorWrites);
}
static VKAPI_ATTR void VKAPI_CALL Wrapped_vkCmdPushDescriptorSetWithTemplate(VkCommandBuffer commandBuffer, VkDescriptorUpdateTemplate descriptorUpdateTemplate, VkPipelineLayout layout, uint32_t set, const void* pData) {
    if (commandBuffer == Placeholder() && t_passive) [[unlikely]] { FailPassiveSegment(); return; }
    if (commandBuffer == Marker()) [[unlikely]] { FailApart(); return; }
    BeforeDirect();
    return original.vkCmdPushDescriptorSetWithTemplate(commandBuffer, descriptorUpdateTemplate, layout, set, pData);
}
static VKAPI_ATTR void VKAPI_CALL Wrapped_vkCmdBindDescriptorSets2(VkCommandBuffer commandBuffer, const VkBindDescriptorSetsInfo*   pBindDescriptorSetsInfo) {
    if (commandBuffer == Placeholder() && t_passive) [[unlikely]] { FailPassiveSegment(); return; }
    if (commandBuffer == Marker()) [[unlikely]] { FailApart(); return; }
    BeforeDirect();
    return original.vkCmdBindDescriptorSets2(commandBuffer, pBindDescriptorSetsInfo);
}
static VKAPI_ATTR void VKAPI_CALL Wrapped_vkCmdPushConstants2(VkCommandBuffer commandBuffer, const VkPushConstantsInfo*        pPushConstantsInfo) {
    if (commandBuffer == Placeholder() && t_passive) [[unlikely]] { FailPassiveSegment(); return; }
    if (commandBuffer == Marker()) [[unlikely]] { FailApart(); return; }
    BeforeDirect();
    return original.vkCmdPushConstants2(commandBuffer, pPushConstantsInfo);
}
static VKAPI_ATTR void VKAPI_CALL Wrapped_vkCmdPushDescriptorSet2(VkCommandBuffer commandBuffer, const VkPushDescriptorSetInfo*    pPushDescriptorSetInfo) {
    if (commandBuffer == Placeholder() && t_passive) [[unlikely]] { FailPassiveSegment(); return; }
    if (commandBuffer == Marker()) [[unlikely]] { FailApart(); return; }
    BeforeDirect();
    return original.vkCmdPushDescriptorSet2(commandBuffer, pPushDescriptorSetInfo);
}
static VKAPI_ATTR void VKAPI_CALL Wrapped_vkCmdPushDescriptorSetWithTemplate2(VkCommandBuffer commandBuffer, const VkPushDescriptorSetWithTemplateInfo* pPushDescriptorSetWithTemplateInfo) {
    if (commandBuffer == Placeholder() && t_passive) [[unlikely]] { FailPassiveSegment(); return; }
    if (commandBuffer == Marker()) [[unlikely]] { FailApart(); return; }
    BeforeDirect();
    return original.vkCmdPushDescriptorSetWithTemplate2(commandBuffer, pPushDescriptorSetWithTemplateInfo);
}
static VKAPI_ATTR void VKAPI_CALL Wrapped_vkCmdSetLineStipple(VkCommandBuffer commandBuffer, uint32_t lineStippleFactor, uint16_t lineStipplePattern) {
    auto capture = [&](Writer& writer) {
        writer.Command([=] { InvalidateRawState(); original.vkCmdSetLineStipple(ResolveCommand(commandBuffer), lineStippleFactor, lineStipplePattern); });
    };
    if (auto* stream = RecordingStream()) {
        if (stream->Enqueue(capture)) { return; }
    } else if (auto* apart = ApartStream()) [[unlikely]] {
        apart->Enqueue(capture);
        return;
    }
    if (commandBuffer == Placeholder() && t_passive) [[unlikely]] { FailPassiveSegment(); return; }
    if (commandBuffer == Marker()) [[unlikely]] { FailApart(); return; }
    BeforeDirect();
    return original.vkCmdSetLineStipple(commandBuffer, lineStippleFactor, lineStipplePattern);
}
static VKAPI_ATTR void VKAPI_CALL Wrapped_vkCmdBindIndexBuffer2(VkCommandBuffer commandBuffer, VkBuffer buffer, VkDeviceSize offset, VkDeviceSize size, VkIndexType indexType) {
    auto capture = [&](Writer& writer) {
        writer.Command([=] { original.vkCmdBindIndexBuffer2(ResolveCommand(commandBuffer), buffer, offset, size, indexType); });
    };
    if (auto* stream = RecordingStream()) {
        if (stream->Enqueue(capture)) { return; }
    } else if (auto* apart = ApartStream()) [[unlikely]] {
        apart->Enqueue(capture);
        return;
    }
    if (commandBuffer == Placeholder() && t_passive) [[unlikely]] { FailPassiveSegment(); return; }
    if (commandBuffer == Marker()) [[unlikely]] { FailApart(); return; }
    BeforeDirect();
    return original.vkCmdBindIndexBuffer2(commandBuffer, buffer, offset, size, indexType);
}
static VKAPI_ATTR void VKAPI_CALL Wrapped_vkGetRenderingAreaGranularity(VkDevice device, const VkRenderingAreaInfo* pRenderingAreaInfo, VkExtent2D* pGranularity) {
    BeforeDirect();
    return original.vkGetRenderingAreaGranularity(device, pRenderingAreaInfo, pGranularity);
}
static VKAPI_ATTR void VKAPI_CALL Wrapped_vkCmdSetRenderingAttachmentLocations(VkCommandBuffer commandBuffer, const VkRenderingAttachmentLocationInfo* pLocationInfo) {
    if (commandBuffer == Placeholder() && t_passive) [[unlikely]] { FailPassiveSegment(); return; }
    if (commandBuffer == Marker()) [[unlikely]] { FailApart(); return; }
    BeforeDirect();
    return original.vkCmdSetRenderingAttachmentLocations(commandBuffer, pLocationInfo);
}
static VKAPI_ATTR void VKAPI_CALL Wrapped_vkCmdSetRenderingInputAttachmentIndices(VkCommandBuffer commandBuffer, const VkRenderingInputAttachmentIndexInfo* pInputAttachmentIndexInfo) {
    if (commandBuffer == Placeholder() && t_passive) [[unlikely]] { FailPassiveSegment(); return; }
    if (commandBuffer == Marker()) [[unlikely]] { FailApart(); return; }
    BeforeDirect();
    return original.vkCmdSetRenderingInputAttachmentIndices(commandBuffer, pInputAttachmentIndexInfo);
}
static VKAPI_ATTR void VKAPI_CALL Wrapped_vkDestroySurfaceKHR(VkInstance instance, VkSurfaceKHR surface, const VkAllocationCallbacks* pAllocator) {
    BeforeDirect();
    return original.vkDestroySurfaceKHR(instance, surface, pAllocator);
}
static VKAPI_ATTR VkResult VKAPI_CALL Wrapped_vkGetPhysicalDeviceSurfaceSupportKHR(VkPhysicalDevice physicalDevice, uint32_t queueFamilyIndex, VkSurfaceKHR surface, VkBool32* pSupported) {
    BeforeDirect();
    return original.vkGetPhysicalDeviceSurfaceSupportKHR(physicalDevice, queueFamilyIndex, surface, pSupported);
}
static VKAPI_ATTR VkResult VKAPI_CALL Wrapped_vkGetPhysicalDeviceSurfaceCapabilitiesKHR(VkPhysicalDevice physicalDevice, VkSurfaceKHR surface, VkSurfaceCapabilitiesKHR* pSurfaceCapabilities) {
    BeforeDirect();
    return original.vkGetPhysicalDeviceSurfaceCapabilitiesKHR(physicalDevice, surface, pSurfaceCapabilities);
}
static VKAPI_ATTR VkResult VKAPI_CALL Wrapped_vkGetPhysicalDeviceSurfaceFormatsKHR(VkPhysicalDevice physicalDevice, VkSurfaceKHR surface, uint32_t* pSurfaceFormatCount, VkSurfaceFormatKHR* pSurfaceFormats) {
    BeforeDirect();
    return original.vkGetPhysicalDeviceSurfaceFormatsKHR(physicalDevice, surface, pSurfaceFormatCount, pSurfaceFormats);
}
static VKAPI_ATTR VkResult VKAPI_CALL Wrapped_vkGetPhysicalDeviceSurfacePresentModesKHR(VkPhysicalDevice physicalDevice, VkSurfaceKHR surface, uint32_t* pPresentModeCount, VkPresentModeKHR* pPresentModes) {
    BeforeDirect();
    return original.vkGetPhysicalDeviceSurfacePresentModesKHR(physicalDevice, surface, pPresentModeCount, pPresentModes);
}
static VKAPI_ATTR VkResult VKAPI_CALL Wrapped_vkCreateSwapchainKHR(VkDevice device, const VkSwapchainCreateInfoKHR* pCreateInfo, const VkAllocationCallbacks* pAllocator, VkSwapchainKHR* pSwapchain) {
    BeforeDirect();
    return original.vkCreateSwapchainKHR(device, pCreateInfo, pAllocator, pSwapchain);
}
static VKAPI_ATTR void VKAPI_CALL Wrapped_vkDestroySwapchainKHR(VkDevice device, VkSwapchainKHR swapchain, const VkAllocationCallbacks* pAllocator) {
    BeforeDirect();
    return original.vkDestroySwapchainKHR(device, swapchain, pAllocator);
}
static VKAPI_ATTR VkResult VKAPI_CALL Wrapped_vkGetSwapchainImagesKHR(VkDevice device, VkSwapchainKHR swapchain, uint32_t* pSwapchainImageCount, VkImage* pSwapchainImages) {
    BeforeDirect();
    return original.vkGetSwapchainImagesKHR(device, swapchain, pSwapchainImageCount, pSwapchainImages);
}
static VKAPI_ATTR VkResult VKAPI_CALL Wrapped_vkAcquireNextImageKHR(VkDevice device, VkSwapchainKHR swapchain, uint64_t timeout, VkSemaphore semaphore, VkFence fence, uint32_t* pImageIndex) {
    BeforeDirect();
    return original.vkAcquireNextImageKHR(device, swapchain, timeout, semaphore, fence, pImageIndex);
}
static VKAPI_ATTR VkResult VKAPI_CALL Wrapped_vkQueuePresentKHR(VkQueue queue, const VkPresentInfoKHR* pPresentInfo) {
    BeforeDirect();
    return original.vkQueuePresentKHR(queue, pPresentInfo);
}
static VKAPI_ATTR VkResult VKAPI_CALL Wrapped_vkGetDeviceGroupPresentCapabilitiesKHR(VkDevice device, VkDeviceGroupPresentCapabilitiesKHR* pDeviceGroupPresentCapabilities) {
    BeforeDirect();
    return original.vkGetDeviceGroupPresentCapabilitiesKHR(device, pDeviceGroupPresentCapabilities);
}
static VKAPI_ATTR VkResult VKAPI_CALL Wrapped_vkGetDeviceGroupSurfacePresentModesKHR(VkDevice device, VkSurfaceKHR surface, VkDeviceGroupPresentModeFlagsKHR* pModes) {
    BeforeDirect();
    return original.vkGetDeviceGroupSurfacePresentModesKHR(device, surface, pModes);
}
static VKAPI_ATTR VkResult VKAPI_CALL Wrapped_vkGetPhysicalDevicePresentRectanglesKHR(VkPhysicalDevice physicalDevice, VkSurfaceKHR surface, uint32_t* pRectCount, VkRect2D* pRects) {
    BeforeDirect();
    return original.vkGetPhysicalDevicePresentRectanglesKHR(physicalDevice, surface, pRectCount, pRects);
}
static VKAPI_ATTR VkResult VKAPI_CALL Wrapped_vkAcquireNextImage2KHR(VkDevice device, const VkAcquireNextImageInfoKHR* pAcquireInfo, uint32_t* pImageIndex) {
    BeforeDirect();
    return original.vkAcquireNextImage2KHR(device, pAcquireInfo, pImageIndex);
}
static VKAPI_ATTR VkResult VKAPI_CALL Wrapped_vkGetPhysicalDeviceDisplayPropertiesKHR(VkPhysicalDevice physicalDevice, uint32_t* pPropertyCount, VkDisplayPropertiesKHR* pProperties) {
    BeforeDirect();
    return original.vkGetPhysicalDeviceDisplayPropertiesKHR(physicalDevice, pPropertyCount, pProperties);
}
static VKAPI_ATTR VkResult VKAPI_CALL Wrapped_vkGetPhysicalDeviceDisplayPlanePropertiesKHR(VkPhysicalDevice physicalDevice, uint32_t* pPropertyCount, VkDisplayPlanePropertiesKHR* pProperties) {
    BeforeDirect();
    return original.vkGetPhysicalDeviceDisplayPlanePropertiesKHR(physicalDevice, pPropertyCount, pProperties);
}
static VKAPI_ATTR VkResult VKAPI_CALL Wrapped_vkGetDisplayPlaneSupportedDisplaysKHR(VkPhysicalDevice physicalDevice, uint32_t planeIndex, uint32_t* pDisplayCount, VkDisplayKHR* pDisplays) {
    BeforeDirect();
    return original.vkGetDisplayPlaneSupportedDisplaysKHR(physicalDevice, planeIndex, pDisplayCount, pDisplays);
}
static VKAPI_ATTR VkResult VKAPI_CALL Wrapped_vkGetDisplayModePropertiesKHR(VkPhysicalDevice physicalDevice, VkDisplayKHR display, uint32_t* pPropertyCount, VkDisplayModePropertiesKHR* pProperties) {
    BeforeDirect();
    return original.vkGetDisplayModePropertiesKHR(physicalDevice, display, pPropertyCount, pProperties);
}
static VKAPI_ATTR VkResult VKAPI_CALL Wrapped_vkCreateDisplayModeKHR(VkPhysicalDevice physicalDevice, VkDisplayKHR display, const VkDisplayModeCreateInfoKHR* pCreateInfo, const VkAllocationCallbacks* pAllocator, VkDisplayModeKHR* pMode) {
    BeforeDirect();
    return original.vkCreateDisplayModeKHR(physicalDevice, display, pCreateInfo, pAllocator, pMode);
}
static VKAPI_ATTR VkResult VKAPI_CALL Wrapped_vkGetDisplayPlaneCapabilitiesKHR(VkPhysicalDevice physicalDevice, VkDisplayModeKHR mode, uint32_t planeIndex, VkDisplayPlaneCapabilitiesKHR* pCapabilities) {
    BeforeDirect();
    return original.vkGetDisplayPlaneCapabilitiesKHR(physicalDevice, mode, planeIndex, pCapabilities);
}
static VKAPI_ATTR VkResult VKAPI_CALL Wrapped_vkCreateDisplayPlaneSurfaceKHR(VkInstance instance, const VkDisplaySurfaceCreateInfoKHR* pCreateInfo, const VkAllocationCallbacks* pAllocator, VkSurfaceKHR* pSurface) {
    BeforeDirect();
    return original.vkCreateDisplayPlaneSurfaceKHR(instance, pCreateInfo, pAllocator, pSurface);
}
static VKAPI_ATTR VkResult VKAPI_CALL Wrapped_vkCreateSharedSwapchainsKHR(VkDevice device, uint32_t swapchainCount, const VkSwapchainCreateInfoKHR* pCreateInfos, const VkAllocationCallbacks* pAllocator, VkSwapchainKHR* pSwapchains) {
    BeforeDirect();
    return original.vkCreateSharedSwapchainsKHR(device, swapchainCount, pCreateInfos, pAllocator, pSwapchains);
}
#if defined( VK_USE_PLATFORM_XLIB_KHR )
static VKAPI_ATTR VkResult VKAPI_CALL Wrapped_vkCreateXlibSurfaceKHR(VkInstance instance, const VkXlibSurfaceCreateInfoKHR* pCreateInfo, const VkAllocationCallbacks* pAllocator, VkSurfaceKHR* pSurface) {
    BeforeDirect();
    return original.vkCreateXlibSurfaceKHR(instance, pCreateInfo, pAllocator, pSurface);
}
static VKAPI_ATTR VkBool32 VKAPI_CALL Wrapped_vkGetPhysicalDeviceXlibPresentationSupportKHR(VkPhysicalDevice physicalDevice, uint32_t queueFamilyIndex, Display* dpy, VisualID visualID) {
    BeforeDirect();
    return original.vkGetPhysicalDeviceXlibPresentationSupportKHR(physicalDevice, queueFamilyIndex, dpy, visualID);
}
#else
#endif /*VK_USE_PLATFORM_XLIB_KHR*/
#if defined( VK_USE_PLATFORM_XCB_KHR )
static VKAPI_ATTR VkResult VKAPI_CALL Wrapped_vkCreateXcbSurfaceKHR(VkInstance instance, const VkXcbSurfaceCreateInfoKHR* pCreateInfo, const VkAllocationCallbacks* pAllocator, VkSurfaceKHR* pSurface) {
    BeforeDirect();
    return original.vkCreateXcbSurfaceKHR(instance, pCreateInfo, pAllocator, pSurface);
}
static VKAPI_ATTR VkBool32 VKAPI_CALL Wrapped_vkGetPhysicalDeviceXcbPresentationSupportKHR(VkPhysicalDevice physicalDevice, uint32_t queueFamilyIndex, xcb_connection_t* connection, xcb_visualid_t visual_id) {
    BeforeDirect();
    return original.vkGetPhysicalDeviceXcbPresentationSupportKHR(physicalDevice, queueFamilyIndex, connection, visual_id);
}
#else
#endif /*VK_USE_PLATFORM_XCB_KHR*/
#if defined( VK_USE_PLATFORM_WAYLAND_KHR )
static VKAPI_ATTR VkResult VKAPI_CALL Wrapped_vkCreateWaylandSurfaceKHR(VkInstance instance, const VkWaylandSurfaceCreateInfoKHR* pCreateInfo, const VkAllocationCallbacks* pAllocator, VkSurfaceKHR* pSurface) {
    BeforeDirect();
    return original.vkCreateWaylandSurfaceKHR(instance, pCreateInfo, pAllocator, pSurface);
}
static VKAPI_ATTR VkBool32 VKAPI_CALL Wrapped_vkGetPhysicalDeviceWaylandPresentationSupportKHR(VkPhysicalDevice physicalDevice, uint32_t queueFamilyIndex, struct wl_display* display) {
    BeforeDirect();
    return original.vkGetPhysicalDeviceWaylandPresentationSupportKHR(physicalDevice, queueFamilyIndex, display);
}
#else
#endif /*VK_USE_PLATFORM_WAYLAND_KHR*/
#if defined( VK_USE_PLATFORM_ANDROID_KHR )
static VKAPI_ATTR VkResult VKAPI_CALL Wrapped_vkCreateAndroidSurfaceKHR(VkInstance instance, const VkAndroidSurfaceCreateInfoKHR* pCreateInfo, const VkAllocationCallbacks* pAllocator, VkSurfaceKHR* pSurface) {
    BeforeDirect();
    return original.vkCreateAndroidSurfaceKHR(instance, pCreateInfo, pAllocator, pSurface);
}
#else
#endif /*VK_USE_PLATFORM_ANDROID_KHR*/
#if defined( VK_USE_PLATFORM_WIN32_KHR )
static VKAPI_ATTR VkResult VKAPI_CALL Wrapped_vkCreateWin32SurfaceKHR(VkInstance instance, const VkWin32SurfaceCreateInfoKHR* pCreateInfo, const VkAllocationCallbacks* pAllocator, VkSurfaceKHR* pSurface) {
    BeforeDirect();
    return original.vkCreateWin32SurfaceKHR(instance, pCreateInfo, pAllocator, pSurface);
}
static VKAPI_ATTR VkBool32 VKAPI_CALL Wrapped_vkGetPhysicalDeviceWin32PresentationSupportKHR(VkPhysicalDevice physicalDevice, uint32_t queueFamilyIndex) {
    BeforeDirect();
    return original.vkGetPhysicalDeviceWin32PresentationSupportKHR(physicalDevice, queueFamilyIndex);
}
#else
#endif /*VK_USE_PLATFORM_WIN32_KHR*/
static VKAPI_ATTR VkResult VKAPI_CALL Wrapped_vkCreateDebugReportCallbackEXT(VkInstance instance, const VkDebugReportCallbackCreateInfoEXT* pCreateInfo, const VkAllocationCallbacks* pAllocator, VkDebugReportCallbackEXT* pCallback) {
    BeforeDirect();
    return original.vkCreateDebugReportCallbackEXT(instance, pCreateInfo, pAllocator, pCallback);
}
static VKAPI_ATTR void VKAPI_CALL Wrapped_vkDestroyDebugReportCallbackEXT(VkInstance instance, VkDebugReportCallbackEXT callback, const VkAllocationCallbacks* pAllocator) {
    BeforeDirect();
    return original.vkDestroyDebugReportCallbackEXT(instance, callback, pAllocator);
}
static VKAPI_ATTR void VKAPI_CALL Wrapped_vkDebugReportMessageEXT(VkInstance instance, VkDebugReportFlagsEXT flags, VkDebugReportObjectTypeEXT objectType, uint64_t object, size_t location, int32_t messageCode, const char* pLayerPrefix, const char* pMessage) {
    BeforeDirect();
    return original.vkDebugReportMessageEXT(instance, flags, objectType, object, location, messageCode, pLayerPrefix, pMessage);
}
static VKAPI_ATTR VkResult VKAPI_CALL Wrapped_vkDebugMarkerSetObjectTagEXT(VkDevice device, const VkDebugMarkerObjectTagInfoEXT* pTagInfo) {
    BeforeDirect();
    return original.vkDebugMarkerSetObjectTagEXT(device, pTagInfo);
}
static VKAPI_ATTR VkResult VKAPI_CALL Wrapped_vkDebugMarkerSetObjectNameEXT(VkDevice device, const VkDebugMarkerObjectNameInfoEXT* pNameInfo) {
    BeforeDirect();
    return original.vkDebugMarkerSetObjectNameEXT(device, pNameInfo);
}
static VKAPI_ATTR void VKAPI_CALL Wrapped_vkCmdDebugMarkerBeginEXT(VkCommandBuffer commandBuffer, const VkDebugMarkerMarkerInfoEXT* pMarkerInfo) {
    if (commandBuffer == Placeholder() && t_passive) [[unlikely]] { FailPassiveSegment(); return; }
    if (commandBuffer == Marker()) [[unlikely]] { FailApart(); return; }
    BeforeDirect();
    return original.vkCmdDebugMarkerBeginEXT(commandBuffer, pMarkerInfo);
}
static VKAPI_ATTR void VKAPI_CALL Wrapped_vkCmdDebugMarkerEndEXT(VkCommandBuffer commandBuffer) {
    auto capture = [&](Writer& writer) {
        writer.Command([=] { original.vkCmdDebugMarkerEndEXT(ResolveCommand(commandBuffer)); });
    };
    if (auto* stream = RecordingStream()) {
        if (stream->Enqueue(capture)) { return; }
    } else if (auto* apart = ApartStream()) [[unlikely]] {
        apart->Enqueue(capture);
        return;
    }
    if (commandBuffer == Placeholder() && t_passive) [[unlikely]] { FailPassiveSegment(); return; }
    if (commandBuffer == Marker()) [[unlikely]] { FailApart(); return; }
    BeforeDirect();
    return original.vkCmdDebugMarkerEndEXT(commandBuffer);
}
static VKAPI_ATTR void VKAPI_CALL Wrapped_vkCmdDebugMarkerInsertEXT(VkCommandBuffer commandBuffer, const VkDebugMarkerMarkerInfoEXT* pMarkerInfo) {
    if (commandBuffer == Placeholder() && t_passive) [[unlikely]] { FailPassiveSegment(); return; }
    if (commandBuffer == Marker()) [[unlikely]] { FailApart(); return; }
    BeforeDirect();
    return original.vkCmdDebugMarkerInsertEXT(commandBuffer, pMarkerInfo);
}
static VKAPI_ATTR VkResult VKAPI_CALL Wrapped_vkGetPhysicalDeviceVideoCapabilitiesKHR(VkPhysicalDevice physicalDevice, const VkVideoProfileInfoKHR* pVideoProfile, VkVideoCapabilitiesKHR* pCapabilities) {
    BeforeDirect();
    return original.vkGetPhysicalDeviceVideoCapabilitiesKHR(physicalDevice, pVideoProfile, pCapabilities);
}
static VKAPI_ATTR VkResult VKAPI_CALL Wrapped_vkGetPhysicalDeviceVideoFormatPropertiesKHR(VkPhysicalDevice physicalDevice, const VkPhysicalDeviceVideoFormatInfoKHR* pVideoFormatInfo, uint32_t* pVideoFormatPropertyCount, VkVideoFormatPropertiesKHR* pVideoFormatProperties) {
    BeforeDirect();
    return original.vkGetPhysicalDeviceVideoFormatPropertiesKHR(physicalDevice, pVideoFormatInfo, pVideoFormatPropertyCount, pVideoFormatProperties);
}
static VKAPI_ATTR VkResult VKAPI_CALL Wrapped_vkCreateVideoSessionKHR(VkDevice device, const VkVideoSessionCreateInfoKHR* pCreateInfo, const VkAllocationCallbacks* pAllocator, VkVideoSessionKHR* pVideoSession) {
    BeforeDirect();
    return original.vkCreateVideoSessionKHR(device, pCreateInfo, pAllocator, pVideoSession);
}
static VKAPI_ATTR void VKAPI_CALL Wrapped_vkDestroyVideoSessionKHR(VkDevice device, VkVideoSessionKHR videoSession, const VkAllocationCallbacks* pAllocator) {
    BeforeDirect();
    return original.vkDestroyVideoSessionKHR(device, videoSession, pAllocator);
}
static VKAPI_ATTR VkResult VKAPI_CALL Wrapped_vkGetVideoSessionMemoryRequirementsKHR(VkDevice device, VkVideoSessionKHR videoSession, uint32_t* pMemoryRequirementsCount, VkVideoSessionMemoryRequirementsKHR* pMemoryRequirements) {
    BeforeDirect();
    return original.vkGetVideoSessionMemoryRequirementsKHR(device, videoSession, pMemoryRequirementsCount, pMemoryRequirements);
}
static VKAPI_ATTR VkResult VKAPI_CALL Wrapped_vkBindVideoSessionMemoryKHR(VkDevice device, VkVideoSessionKHR videoSession, uint32_t bindSessionMemoryInfoCount, const VkBindVideoSessionMemoryInfoKHR* pBindSessionMemoryInfos) {
    BeforeDirect();
    return original.vkBindVideoSessionMemoryKHR(device, videoSession, bindSessionMemoryInfoCount, pBindSessionMemoryInfos);
}
static VKAPI_ATTR VkResult VKAPI_CALL Wrapped_vkCreateVideoSessionParametersKHR(VkDevice device, const VkVideoSessionParametersCreateInfoKHR* pCreateInfo, const VkAllocationCallbacks* pAllocator, VkVideoSessionParametersKHR* pVideoSessionParameters) {
    BeforeDirect();
    return original.vkCreateVideoSessionParametersKHR(device, pCreateInfo, pAllocator, pVideoSessionParameters);
}
static VKAPI_ATTR VkResult VKAPI_CALL Wrapped_vkUpdateVideoSessionParametersKHR(VkDevice device, VkVideoSessionParametersKHR videoSessionParameters, const VkVideoSessionParametersUpdateInfoKHR* pUpdateInfo) {
    BeforeDirect();
    return original.vkUpdateVideoSessionParametersKHR(device, videoSessionParameters, pUpdateInfo);
}
static VKAPI_ATTR void VKAPI_CALL Wrapped_vkDestroyVideoSessionParametersKHR(VkDevice device, VkVideoSessionParametersKHR videoSessionParameters, const VkAllocationCallbacks* pAllocator) {
    BeforeDirect();
    return original.vkDestroyVideoSessionParametersKHR(device, videoSessionParameters, pAllocator);
}
static VKAPI_ATTR void VKAPI_CALL Wrapped_vkCmdBeginVideoCodingKHR(VkCommandBuffer commandBuffer, const VkVideoBeginCodingInfoKHR* pBeginInfo) {
    if (commandBuffer == Placeholder() && t_passive) [[unlikely]] { FailPassiveSegment(); return; }
    if (commandBuffer == Marker()) [[unlikely]] { FailApart(); return; }
    BeforeDirect();
    return original.vkCmdBeginVideoCodingKHR(commandBuffer, pBeginInfo);
}
static VKAPI_ATTR void VKAPI_CALL Wrapped_vkCmdEndVideoCodingKHR(VkCommandBuffer commandBuffer, const VkVideoEndCodingInfoKHR* pEndCodingInfo) {
    auto capture = [&](Writer& writer) {
        auto copied_pEndCodingInfo = writer.Copy(pEndCodingInfo, 1);
        writer.Command([=] { original.vkCmdEndVideoCodingKHR(ResolveCommand(commandBuffer), copied_pEndCodingInfo); });
    };
    if (auto* stream = RecordingStream()) {
        if (stream->Enqueue(capture)) { return; }
    } else if (auto* apart = ApartStream()) [[unlikely]] {
        apart->Enqueue(capture);
        return;
    }
    if (commandBuffer == Placeholder() && t_passive) [[unlikely]] { FailPassiveSegment(); return; }
    if (commandBuffer == Marker()) [[unlikely]] { FailApart(); return; }
    BeforeDirect();
    return original.vkCmdEndVideoCodingKHR(commandBuffer, pEndCodingInfo);
}
static VKAPI_ATTR void VKAPI_CALL Wrapped_vkCmdControlVideoCodingKHR(VkCommandBuffer commandBuffer, const VkVideoCodingControlInfoKHR* pCodingControlInfo) {
    auto capture = [&](Writer& writer) {
        auto copied_pCodingControlInfo = writer.Copy(pCodingControlInfo, 1);
        writer.Command([=] { original.vkCmdControlVideoCodingKHR(ResolveCommand(commandBuffer), copied_pCodingControlInfo); });
    };
    if (auto* stream = RecordingStream()) {
        if (stream->Enqueue(capture)) { return; }
    } else if (auto* apart = ApartStream()) [[unlikely]] {
        apart->Enqueue(capture);
        return;
    }
    if (commandBuffer == Placeholder() && t_passive) [[unlikely]] { FailPassiveSegment(); return; }
    if (commandBuffer == Marker()) [[unlikely]] { FailApart(); return; }
    BeforeDirect();
    return original.vkCmdControlVideoCodingKHR(commandBuffer, pCodingControlInfo);
}
static VKAPI_ATTR void VKAPI_CALL Wrapped_vkCmdDecodeVideoKHR(VkCommandBuffer commandBuffer, const VkVideoDecodeInfoKHR* pDecodeInfo) {
    if (commandBuffer == Placeholder() && t_passive) [[unlikely]] { FailPassiveSegment(); return; }
    if (commandBuffer == Marker()) [[unlikely]] { FailApart(); return; }
    BeforeDirect();
    return original.vkCmdDecodeVideoKHR(commandBuffer, pDecodeInfo);
}
static VKAPI_ATTR void VKAPI_CALL Wrapped_vkCmdBindTransformFeedbackBuffersEXT(VkCommandBuffer commandBuffer, uint32_t firstBinding, uint32_t bindingCount, const VkBuffer* pBuffers, const VkDeviceSize* pOffsets, const VkDeviceSize* pSizes) {
    auto capture = [&](Writer& writer) {
        auto copied_pBuffers = writer.Copy(pBuffers, bindingCount);
        auto copied_pOffsets = writer.Copy(pOffsets, bindingCount);
        auto copied_pSizes = writer.Copy(pSizes, bindingCount);
        writer.Command([=] { original.vkCmdBindTransformFeedbackBuffersEXT(ResolveCommand(commandBuffer), firstBinding, bindingCount, copied_pBuffers, copied_pOffsets, copied_pSizes); });
    };
    if (auto* stream = RecordingStream()) {
        if (stream->Enqueue(capture)) { return; }
    } else if (auto* apart = ApartStream()) [[unlikely]] {
        apart->Enqueue(capture);
        return;
    }
    if (commandBuffer == Placeholder() && t_passive) [[unlikely]] { FailPassiveSegment(); return; }
    if (commandBuffer == Marker()) [[unlikely]] { FailApart(); return; }
    BeforeDirect();
    return original.vkCmdBindTransformFeedbackBuffersEXT(commandBuffer, firstBinding, bindingCount, pBuffers, pOffsets, pSizes);
}
static VKAPI_ATTR void VKAPI_CALL Wrapped_vkCmdBeginTransformFeedbackEXT(VkCommandBuffer commandBuffer, uint32_t firstCounterBuffer, uint32_t counterBufferCount, const VkBuffer* pCounterBuffers, const VkDeviceSize* pCounterBufferOffsets) {
    auto capture = [&](Writer& writer) {
        auto copied_pCounterBuffers = writer.Copy(pCounterBuffers, counterBufferCount);
        auto copied_pCounterBufferOffsets = writer.Copy(pCounterBufferOffsets, counterBufferCount);
        writer.Command([=] { original.vkCmdBeginTransformFeedbackEXT(ResolveCommand(commandBuffer), firstCounterBuffer, counterBufferCount, copied_pCounterBuffers, copied_pCounterBufferOffsets); });
    };
    if (auto* stream = RecordingStream()) {
        if (stream->Enqueue(capture)) { return; }
    } else if (auto* apart = ApartStream()) [[unlikely]] {
        apart->Enqueue(capture);
        return;
    }
    if (commandBuffer == Placeholder() && t_passive) [[unlikely]] { FailPassiveSegment(); return; }
    if (commandBuffer == Marker()) [[unlikely]] { FailApart(); return; }
    BeforeDirect();
    return original.vkCmdBeginTransformFeedbackEXT(commandBuffer, firstCounterBuffer, counterBufferCount, pCounterBuffers, pCounterBufferOffsets);
}
static VKAPI_ATTR void VKAPI_CALL Wrapped_vkCmdEndTransformFeedbackEXT(VkCommandBuffer commandBuffer, uint32_t firstCounterBuffer, uint32_t counterBufferCount, const VkBuffer* pCounterBuffers, const VkDeviceSize* pCounterBufferOffsets) {
    auto capture = [&](Writer& writer) {
        auto copied_pCounterBuffers = writer.Copy(pCounterBuffers, counterBufferCount);
        auto copied_pCounterBufferOffsets = writer.Copy(pCounterBufferOffsets, counterBufferCount);
        writer.Command([=] { original.vkCmdEndTransformFeedbackEXT(ResolveCommand(commandBuffer), firstCounterBuffer, counterBufferCount, copied_pCounterBuffers, copied_pCounterBufferOffsets); });
    };
    if (auto* stream = RecordingStream()) {
        if (stream->Enqueue(capture)) { return; }
    } else if (auto* apart = ApartStream()) [[unlikely]] {
        apart->Enqueue(capture);
        return;
    }
    if (commandBuffer == Placeholder() && t_passive) [[unlikely]] { FailPassiveSegment(); return; }
    if (commandBuffer == Marker()) [[unlikely]] { FailApart(); return; }
    BeforeDirect();
    return original.vkCmdEndTransformFeedbackEXT(commandBuffer, firstCounterBuffer, counterBufferCount, pCounterBuffers, pCounterBufferOffsets);
}
static VKAPI_ATTR void VKAPI_CALL Wrapped_vkCmdBeginQueryIndexedEXT(VkCommandBuffer commandBuffer, VkQueryPool queryPool, uint32_t query, VkQueryControlFlags flags, uint32_t index) {
    auto capture = [&](Writer& writer) {
        writer.Command([=] { original.vkCmdBeginQueryIndexedEXT(ResolveCommand(commandBuffer), queryPool, query, flags, index); });
    };
    if (auto* stream = RecordingStream()) {
        if (stream->Enqueue(capture)) { return; }
    } else if (auto* apart = ApartStream()) [[unlikely]] {
        apart->Enqueue(capture);
        return;
    }
    if (commandBuffer == Placeholder() && t_passive) [[unlikely]] { FailPassiveSegment(); return; }
    if (commandBuffer == Marker()) [[unlikely]] { FailApart(); return; }
    BeforeDirect();
    return original.vkCmdBeginQueryIndexedEXT(commandBuffer, queryPool, query, flags, index);
}
static VKAPI_ATTR void VKAPI_CALL Wrapped_vkCmdEndQueryIndexedEXT(VkCommandBuffer commandBuffer, VkQueryPool queryPool, uint32_t query, uint32_t index) {
    auto capture = [&](Writer& writer) {
        writer.Command([=] { original.vkCmdEndQueryIndexedEXT(ResolveCommand(commandBuffer), queryPool, query, index); });
    };
    if (auto* stream = RecordingStream()) {
        if (stream->Enqueue(capture)) { return; }
    } else if (auto* apart = ApartStream()) [[unlikely]] {
        apart->Enqueue(capture);
        return;
    }
    if (commandBuffer == Placeholder() && t_passive) [[unlikely]] { FailPassiveSegment(); return; }
    if (commandBuffer == Marker()) [[unlikely]] { FailApart(); return; }
    BeforeDirect();
    return original.vkCmdEndQueryIndexedEXT(commandBuffer, queryPool, query, index);
}
static VKAPI_ATTR void VKAPI_CALL Wrapped_vkCmdDrawIndirectByteCountEXT(VkCommandBuffer commandBuffer, uint32_t instanceCount, uint32_t firstInstance, VkBuffer counterBuffer, VkDeviceSize counterBufferOffset, uint32_t counterOffset, uint32_t vertexStride) {
    ++g_writing_calls;
    auto capture = [&](Writer& writer) {
        writer.Command([=] { original.vkCmdDrawIndirectByteCountEXT(ResolveCommand(commandBuffer), instanceCount, firstInstance, counterBuffer, counterBufferOffset, counterOffset, vertexStride); });
    };
    if (auto* stream = RecordingStream()) {
        if (stream->Enqueue(capture)) { return; }
    } else if (auto* apart = ApartStream()) [[unlikely]] {
        apart->Enqueue(capture);
        return;
    }
    if (commandBuffer == Placeholder() && t_passive) [[unlikely]] { FailPassiveSegment(); return; }
    if (commandBuffer == Marker()) [[unlikely]] { FailApart(); return; }
    BeforeDirect();
    return original.vkCmdDrawIndirectByteCountEXT(commandBuffer, instanceCount, firstInstance, counterBuffer, counterBufferOffset, counterOffset, vertexStride);
}
static VKAPI_ATTR VkResult VKAPI_CALL Wrapped_vkCreateCuModuleNVX(VkDevice device, const VkCuModuleCreateInfoNVX* pCreateInfo, const VkAllocationCallbacks* pAllocator, VkCuModuleNVX* pModule) {
    BeforeDirect();
    return original.vkCreateCuModuleNVX(device, pCreateInfo, pAllocator, pModule);
}
static VKAPI_ATTR VkResult VKAPI_CALL Wrapped_vkCreateCuFunctionNVX(VkDevice device, const VkCuFunctionCreateInfoNVX* pCreateInfo, const VkAllocationCallbacks* pAllocator, VkCuFunctionNVX* pFunction) {
    BeforeDirect();
    return original.vkCreateCuFunctionNVX(device, pCreateInfo, pAllocator, pFunction);
}
static VKAPI_ATTR void VKAPI_CALL Wrapped_vkDestroyCuModuleNVX(VkDevice device, VkCuModuleNVX module, const VkAllocationCallbacks* pAllocator) {
    BeforeDirect();
    return original.vkDestroyCuModuleNVX(device, module, pAllocator);
}
static VKAPI_ATTR void VKAPI_CALL Wrapped_vkDestroyCuFunctionNVX(VkDevice device, VkCuFunctionNVX function, const VkAllocationCallbacks* pAllocator) {
    BeforeDirect();
    return original.vkDestroyCuFunctionNVX(device, function, pAllocator);
}
static VKAPI_ATTR void VKAPI_CALL Wrapped_vkCmdCuLaunchKernelNVX(VkCommandBuffer commandBuffer, const VkCuLaunchInfoNVX* pLaunchInfo) {
    if (commandBuffer == Placeholder() && t_passive) [[unlikely]] { FailPassiveSegment(); return; }
    if (commandBuffer == Marker()) [[unlikely]] { FailApart(); return; }
    BeforeDirect();
    return original.vkCmdCuLaunchKernelNVX(commandBuffer, pLaunchInfo);
}
static VKAPI_ATTR uint32_t VKAPI_CALL Wrapped_vkGetImageViewHandleNVX(VkDevice device, const VkImageViewHandleInfoNVX* pInfo) {
    BeforeDirect();
    return original.vkGetImageViewHandleNVX(device, pInfo);
}
static VKAPI_ATTR uint64_t VKAPI_CALL Wrapped_vkGetImageViewHandle64NVX(VkDevice device, const VkImageViewHandleInfoNVX* pInfo) {
    BeforeDirect();
    return original.vkGetImageViewHandle64NVX(device, pInfo);
}
static VKAPI_ATTR VkResult VKAPI_CALL Wrapped_vkGetImageViewAddressNVX(VkDevice device, VkImageView imageView, VkImageViewAddressPropertiesNVX* pProperties) {
    BeforeDirect();
    return original.vkGetImageViewAddressNVX(device, imageView, pProperties);
}
static VKAPI_ATTR void VKAPI_CALL Wrapped_vkCmdDrawIndirectCountAMD(VkCommandBuffer commandBuffer, VkBuffer buffer, VkDeviceSize offset, VkBuffer countBuffer, VkDeviceSize countBufferOffset, uint32_t maxDrawCount, uint32_t stride) {
    ++g_writing_calls;
    auto capture = [&](Writer& writer) {
        writer.Command([=] { original.vkCmdDrawIndirectCountAMD(ResolveCommand(commandBuffer), buffer, offset, countBuffer, countBufferOffset, maxDrawCount, stride); });
    };
    if (auto* stream = RecordingStream()) {
        if (stream->Enqueue(capture)) { return; }
    } else if (auto* apart = ApartStream()) [[unlikely]] {
        apart->Enqueue(capture);
        return;
    }
    if (commandBuffer == Placeholder() && t_passive) [[unlikely]] { FailPassiveSegment(); return; }
    if (commandBuffer == Marker()) [[unlikely]] { FailApart(); return; }
    BeforeDirect();
    return original.vkCmdDrawIndirectCountAMD(commandBuffer, buffer, offset, countBuffer, countBufferOffset, maxDrawCount, stride);
}
static VKAPI_ATTR void VKAPI_CALL Wrapped_vkCmdDrawIndexedIndirectCountAMD(VkCommandBuffer commandBuffer, VkBuffer buffer, VkDeviceSize offset, VkBuffer countBuffer, VkDeviceSize countBufferOffset, uint32_t maxDrawCount, uint32_t stride) {
    ++g_writing_calls;
    auto capture = [&](Writer& writer) {
        writer.Command([=] { original.vkCmdDrawIndexedIndirectCountAMD(ResolveCommand(commandBuffer), buffer, offset, countBuffer, countBufferOffset, maxDrawCount, stride); });
    };
    if (auto* stream = RecordingStream()) {
        if (stream->Enqueue(capture)) { return; }
    } else if (auto* apart = ApartStream()) [[unlikely]] {
        apart->Enqueue(capture);
        return;
    }
    if (commandBuffer == Placeholder() && t_passive) [[unlikely]] { FailPassiveSegment(); return; }
    if (commandBuffer == Marker()) [[unlikely]] { FailApart(); return; }
    BeforeDirect();
    return original.vkCmdDrawIndexedIndirectCountAMD(commandBuffer, buffer, offset, countBuffer, countBufferOffset, maxDrawCount, stride);
}
static VKAPI_ATTR VkResult VKAPI_CALL Wrapped_vkGetShaderInfoAMD(VkDevice device, VkPipeline pipeline, VkShaderStageFlagBits shaderStage, VkShaderInfoTypeAMD infoType, size_t* pInfoSize, void* pInfo) {
    BeforeDirect();
    return original.vkGetShaderInfoAMD(device, pipeline, shaderStage, infoType, pInfoSize, pInfo);
}
static VKAPI_ATTR void VKAPI_CALL Wrapped_vkCmdBeginRenderingKHR(VkCommandBuffer                   commandBuffer, const VkRenderingInfo*                              pRenderingInfo) {
    ++g_sync_calls;
    auto capture = [&](Writer& writer) {
        auto copied_pRenderingInfo = writer.Copy(pRenderingInfo, 1);
        writer.Command([=] { original.vkCmdBeginRenderingKHR(ResolveCommand(commandBuffer), copied_pRenderingInfo); });
    };
    if (auto* stream = RecordingStream()) {
        if (stream->Enqueue(capture)) { return; }
    } else if (auto* apart = ApartStream()) [[unlikely]] {
        apart->Enqueue(capture);
        return;
    }
    if (commandBuffer == Placeholder() && t_passive) [[unlikely]] { FailPassiveSegment(); return; }
    if (commandBuffer == Marker()) [[unlikely]] { FailApart(); return; }
    BeforeDirect();
    return original.vkCmdBeginRenderingKHR(commandBuffer, pRenderingInfo);
}
static VKAPI_ATTR void VKAPI_CALL Wrapped_vkCmdEndRenderingKHR(VkCommandBuffer                   commandBuffer) {
    auto capture = [&](Writer& writer) {
        writer.Command([=] { original.vkCmdEndRenderingKHR(ResolveCommand(commandBuffer)); });
    };
    if (auto* stream = RecordingStream()) {
        if (stream->Enqueue(capture)) { return; }
    } else if (auto* apart = ApartStream()) [[unlikely]] {
        apart->Enqueue(capture);
        return;
    }
    if (commandBuffer == Placeholder() && t_passive) [[unlikely]] { FailPassiveSegment(); return; }
    if (commandBuffer == Marker()) [[unlikely]] { FailApart(); return; }
    BeforeDirect();
    return original.vkCmdEndRenderingKHR(commandBuffer);
}
#if defined( VK_USE_PLATFORM_GGP )
static VKAPI_ATTR VkResult VKAPI_CALL Wrapped_vkCreateStreamDescriptorSurfaceGGP(VkInstance instance, const VkStreamDescriptorSurfaceCreateInfoGGP* pCreateInfo, const VkAllocationCallbacks* pAllocator, VkSurfaceKHR* pSurface) {
    BeforeDirect();
    return original.vkCreateStreamDescriptorSurfaceGGP(instance, pCreateInfo, pAllocator, pSurface);
}
#else
#endif /*VK_USE_PLATFORM_GGP*/
static VKAPI_ATTR VkResult VKAPI_CALL Wrapped_vkGetPhysicalDeviceExternalImageFormatPropertiesNV(VkPhysicalDevice physicalDevice, VkFormat format, VkImageType type, VkImageTiling tiling, VkImageUsageFlags usage, VkImageCreateFlags flags, VkExternalMemoryHandleTypeFlagsNV externalHandleType, VkExternalImageFormatPropertiesNV* pExternalImageFormatProperties) {
    BeforeDirect();
    return original.vkGetPhysicalDeviceExternalImageFormatPropertiesNV(physicalDevice, format, type, tiling, usage, flags, externalHandleType, pExternalImageFormatProperties);
}
#if defined( VK_USE_PLATFORM_WIN32_KHR )
static VKAPI_ATTR VkResult VKAPI_CALL Wrapped_vkGetMemoryWin32HandleNV(VkDevice device, VkDeviceMemory memory, VkExternalMemoryHandleTypeFlagsNV handleType, HANDLE* pHandle) {
    BeforeDirect();
    return original.vkGetMemoryWin32HandleNV(device, memory, handleType, pHandle);
}
#else
#endif /*VK_USE_PLATFORM_WIN32_KHR*/
static VKAPI_ATTR void VKAPI_CALL Wrapped_vkGetPhysicalDeviceFeatures2KHR(VkPhysicalDevice physicalDevice, VkPhysicalDeviceFeatures2* pFeatures) {
    BeforeDirect();
    return original.vkGetPhysicalDeviceFeatures2KHR(physicalDevice, pFeatures);
}
static VKAPI_ATTR void VKAPI_CALL Wrapped_vkGetPhysicalDeviceProperties2KHR(VkPhysicalDevice physicalDevice, VkPhysicalDeviceProperties2* pProperties) {
    BeforeDirect();
    return original.vkGetPhysicalDeviceProperties2KHR(physicalDevice, pProperties);
}
static VKAPI_ATTR void VKAPI_CALL Wrapped_vkGetPhysicalDeviceFormatProperties2KHR(VkPhysicalDevice physicalDevice, VkFormat format, VkFormatProperties2* pFormatProperties) {
    BeforeDirect();
    return original.vkGetPhysicalDeviceFormatProperties2KHR(physicalDevice, format, pFormatProperties);
}
static VKAPI_ATTR VkResult VKAPI_CALL Wrapped_vkGetPhysicalDeviceImageFormatProperties2KHR(VkPhysicalDevice physicalDevice, const VkPhysicalDeviceImageFormatInfo2* pImageFormatInfo, VkImageFormatProperties2* pImageFormatProperties) {
    BeforeDirect();
    return original.vkGetPhysicalDeviceImageFormatProperties2KHR(physicalDevice, pImageFormatInfo, pImageFormatProperties);
}
static VKAPI_ATTR void VKAPI_CALL Wrapped_vkGetPhysicalDeviceQueueFamilyProperties2KHR(VkPhysicalDevice physicalDevice, uint32_t* pQueueFamilyPropertyCount, VkQueueFamilyProperties2* pQueueFamilyProperties) {
    BeforeDirect();
    return original.vkGetPhysicalDeviceQueueFamilyProperties2KHR(physicalDevice, pQueueFamilyPropertyCount, pQueueFamilyProperties);
}
static VKAPI_ATTR void VKAPI_CALL Wrapped_vkGetPhysicalDeviceMemoryProperties2KHR(VkPhysicalDevice physicalDevice, VkPhysicalDeviceMemoryProperties2* pMemoryProperties) {
    BeforeDirect();
    return original.vkGetPhysicalDeviceMemoryProperties2KHR(physicalDevice, pMemoryProperties);
}
static VKAPI_ATTR void VKAPI_CALL Wrapped_vkGetPhysicalDeviceSparseImageFormatProperties2KHR(VkPhysicalDevice physicalDevice, const VkPhysicalDeviceSparseImageFormatInfo2* pFormatInfo, uint32_t* pPropertyCount, VkSparseImageFormatProperties2* pProperties) {
    BeforeDirect();
    return original.vkGetPhysicalDeviceSparseImageFormatProperties2KHR(physicalDevice, pFormatInfo, pPropertyCount, pProperties);
}
static VKAPI_ATTR void VKAPI_CALL Wrapped_vkGetDeviceGroupPeerMemoryFeaturesKHR(VkDevice device, uint32_t heapIndex, uint32_t localDeviceIndex, uint32_t remoteDeviceIndex, VkPeerMemoryFeatureFlags* pPeerMemoryFeatures) {
    BeforeDirect();
    return original.vkGetDeviceGroupPeerMemoryFeaturesKHR(device, heapIndex, localDeviceIndex, remoteDeviceIndex, pPeerMemoryFeatures);
}
static VKAPI_ATTR void VKAPI_CALL Wrapped_vkCmdSetDeviceMaskKHR(VkCommandBuffer commandBuffer, uint32_t deviceMask) {
    auto capture = [&](Writer& writer) {
        writer.Command([=] { InvalidateRawState(); original.vkCmdSetDeviceMaskKHR(ResolveCommand(commandBuffer), deviceMask); });
    };
    if (auto* stream = RecordingStream()) {
        if (stream->Enqueue(capture)) { return; }
    } else if (auto* apart = ApartStream()) [[unlikely]] {
        apart->Enqueue(capture);
        return;
    }
    if (commandBuffer == Placeholder() && t_passive) [[unlikely]] { FailPassiveSegment(); return; }
    if (commandBuffer == Marker()) [[unlikely]] { FailApart(); return; }
    BeforeDirect();
    return original.vkCmdSetDeviceMaskKHR(commandBuffer, deviceMask);
}
static VKAPI_ATTR void VKAPI_CALL Wrapped_vkCmdDispatchBaseKHR(VkCommandBuffer commandBuffer, uint32_t baseGroupX, uint32_t baseGroupY, uint32_t baseGroupZ, uint32_t groupCountX, uint32_t groupCountY, uint32_t groupCountZ) {
    ++g_writing_calls;
    auto capture = [&](Writer& writer) {
        writer.Command([=] { original.vkCmdDispatchBaseKHR(ResolveCommand(commandBuffer), baseGroupX, baseGroupY, baseGroupZ, groupCountX, groupCountY, groupCountZ); });
    };
    if (auto* stream = RecordingStream()) {
        if (stream->Enqueue(capture)) { return; }
    } else if (auto* apart = ApartStream()) [[unlikely]] {
        apart->Enqueue(capture);
        return;
    }
    if (commandBuffer == Placeholder() && t_passive) [[unlikely]] { FailPassiveSegment(); return; }
    if (commandBuffer == Marker()) [[unlikely]] { FailApart(); return; }
    BeforeDirect();
    return original.vkCmdDispatchBaseKHR(commandBuffer, baseGroupX, baseGroupY, baseGroupZ, groupCountX, groupCountY, groupCountZ);
}
#if defined( VK_USE_PLATFORM_VI_NN )
static VKAPI_ATTR VkResult VKAPI_CALL Wrapped_vkCreateViSurfaceNN(VkInstance instance, const VkViSurfaceCreateInfoNN* pCreateInfo, const VkAllocationCallbacks* pAllocator, VkSurfaceKHR* pSurface) {
    BeforeDirect();
    return original.vkCreateViSurfaceNN(instance, pCreateInfo, pAllocator, pSurface);
}
#else
#endif /*VK_USE_PLATFORM_VI_NN*/
static VKAPI_ATTR void VKAPI_CALL Wrapped_vkTrimCommandPoolKHR(VkDevice device, VkCommandPool commandPool, VkCommandPoolTrimFlags flags) {
    BeforeDirect();
    return original.vkTrimCommandPoolKHR(device, commandPool, flags);
}
static VKAPI_ATTR VkResult VKAPI_CALL Wrapped_vkEnumeratePhysicalDeviceGroupsKHR(VkInstance instance, uint32_t* pPhysicalDeviceGroupCount, VkPhysicalDeviceGroupProperties* pPhysicalDeviceGroupProperties) {
    BeforeDirect();
    return original.vkEnumeratePhysicalDeviceGroupsKHR(instance, pPhysicalDeviceGroupCount, pPhysicalDeviceGroupProperties);
}
static VKAPI_ATTR void VKAPI_CALL Wrapped_vkGetPhysicalDeviceExternalBufferPropertiesKHR(VkPhysicalDevice physicalDevice, const VkPhysicalDeviceExternalBufferInfo* pExternalBufferInfo, VkExternalBufferProperties* pExternalBufferProperties) {
    BeforeDirect();
    return original.vkGetPhysicalDeviceExternalBufferPropertiesKHR(physicalDevice, pExternalBufferInfo, pExternalBufferProperties);
}
#if defined( VK_USE_PLATFORM_WIN32_KHR )
static VKAPI_ATTR VkResult VKAPI_CALL Wrapped_vkGetMemoryWin32HandleKHR(VkDevice device, const VkMemoryGetWin32HandleInfoKHR* pGetWin32HandleInfo, HANDLE* pHandle) {
    BeforeDirect();
    return original.vkGetMemoryWin32HandleKHR(device, pGetWin32HandleInfo, pHandle);
}
static VKAPI_ATTR VkResult VKAPI_CALL Wrapped_vkGetMemoryWin32HandlePropertiesKHR(VkDevice device, VkExternalMemoryHandleTypeFlagBits handleType, HANDLE handle, VkMemoryWin32HandlePropertiesKHR* pMemoryWin32HandleProperties) {
    BeforeDirect();
    return original.vkGetMemoryWin32HandlePropertiesKHR(device, handleType, handle, pMemoryWin32HandleProperties);
}
#else
#endif /*VK_USE_PLATFORM_WIN32_KHR*/
static VKAPI_ATTR VkResult VKAPI_CALL Wrapped_vkGetMemoryFdKHR(VkDevice device, const VkMemoryGetFdInfoKHR* pGetFdInfo, int* pFd) {
    BeforeDirect();
    return original.vkGetMemoryFdKHR(device, pGetFdInfo, pFd);
}
static VKAPI_ATTR VkResult VKAPI_CALL Wrapped_vkGetMemoryFdPropertiesKHR(VkDevice device, VkExternalMemoryHandleTypeFlagBits handleType, int fd, VkMemoryFdPropertiesKHR* pMemoryFdProperties) {
    BeforeDirect();
    return original.vkGetMemoryFdPropertiesKHR(device, handleType, fd, pMemoryFdProperties);
}
static VKAPI_ATTR void VKAPI_CALL Wrapped_vkGetPhysicalDeviceExternalSemaphorePropertiesKHR(VkPhysicalDevice physicalDevice, const VkPhysicalDeviceExternalSemaphoreInfo* pExternalSemaphoreInfo, VkExternalSemaphoreProperties* pExternalSemaphoreProperties) {
    BeforeDirect();
    return original.vkGetPhysicalDeviceExternalSemaphorePropertiesKHR(physicalDevice, pExternalSemaphoreInfo, pExternalSemaphoreProperties);
}
#if defined( VK_USE_PLATFORM_WIN32_KHR )
static VKAPI_ATTR VkResult VKAPI_CALL Wrapped_vkImportSemaphoreWin32HandleKHR(VkDevice device, const VkImportSemaphoreWin32HandleInfoKHR* pImportSemaphoreWin32HandleInfo) {
    BeforeDirect();
    return original.vkImportSemaphoreWin32HandleKHR(device, pImportSemaphoreWin32HandleInfo);
}
static VKAPI_ATTR VkResult VKAPI_CALL Wrapped_vkGetSemaphoreWin32HandleKHR(VkDevice device, const VkSemaphoreGetWin32HandleInfoKHR* pGetWin32HandleInfo, HANDLE* pHandle) {
    BeforeDirect();
    return original.vkGetSemaphoreWin32HandleKHR(device, pGetWin32HandleInfo, pHandle);
}
#else
#endif /*VK_USE_PLATFORM_WIN32_KHR*/
static VKAPI_ATTR VkResult VKAPI_CALL Wrapped_vkImportSemaphoreFdKHR(VkDevice device, const VkImportSemaphoreFdInfoKHR* pImportSemaphoreFdInfo) {
    BeforeDirect();
    return original.vkImportSemaphoreFdKHR(device, pImportSemaphoreFdInfo);
}
static VKAPI_ATTR VkResult VKAPI_CALL Wrapped_vkGetSemaphoreFdKHR(VkDevice device, const VkSemaphoreGetFdInfoKHR* pGetFdInfo, int* pFd) {
    BeforeDirect();
    return original.vkGetSemaphoreFdKHR(device, pGetFdInfo, pFd);
}
static VKAPI_ATTR void VKAPI_CALL Wrapped_vkCmdPushDescriptorSetKHR(VkCommandBuffer commandBuffer, VkPipelineBindPoint pipelineBindPoint, VkPipelineLayout layout, uint32_t set, uint32_t descriptorWriteCount, const VkWriteDescriptorSet* pDescriptorWrites) {
    auto capture = [&](Writer& writer) {
        auto copied_pDescriptorWrites = writer.Copy(pDescriptorWrites, descriptorWriteCount);
        writer.Command([=] { original.vkCmdPushDescriptorSetKHR(ResolveCommand(commandBuffer), pipelineBindPoint, layout, set, descriptorWriteCount, copied_pDescriptorWrites); });
    };
    if (auto* stream = RecordingStream()) {
        if (stream->Enqueue(capture)) { return; }
    } else if (auto* apart = ApartStream()) [[unlikely]] {
        apart->Enqueue(capture);
        return;
    }
    if (commandBuffer == Placeholder() && t_passive) [[unlikely]] { FailPassiveSegment(); return; }
    if (commandBuffer == Marker()) [[unlikely]] { FailApart(); return; }
    BeforeDirect();
    return original.vkCmdPushDescriptorSetKHR(commandBuffer, pipelineBindPoint, layout, set, descriptorWriteCount, pDescriptorWrites);
}
static VKAPI_ATTR void VKAPI_CALL Wrapped_vkCmdPushDescriptorSetWithTemplateKHR(VkCommandBuffer commandBuffer, VkDescriptorUpdateTemplate descriptorUpdateTemplate, VkPipelineLayout layout, uint32_t set, const void* pData) {
    if (commandBuffer == Placeholder() && t_passive) [[unlikely]] { FailPassiveSegment(); return; }
    if (commandBuffer == Marker()) [[unlikely]] { FailApart(); return; }
    BeforeDirect();
    return original.vkCmdPushDescriptorSetWithTemplateKHR(commandBuffer, descriptorUpdateTemplate, layout, set, pData);
}
static VKAPI_ATTR void VKAPI_CALL Wrapped_vkCmdBeginConditionalRenderingEXT(VkCommandBuffer commandBuffer, const VkConditionalRenderingBeginInfoEXT* pConditionalRenderingBegin) {
    auto capture = [&](Writer& writer) {
        auto copied_pConditionalRenderingBegin = writer.Copy(pConditionalRenderingBegin, 1);
        writer.Command([=] { original.vkCmdBeginConditionalRenderingEXT(ResolveCommand(commandBuffer), copied_pConditionalRenderingBegin); });
    };
    if (auto* stream = RecordingStream()) {
        if (stream->Enqueue(capture)) { return; }
    } else if (auto* apart = ApartStream()) [[unlikely]] {
        apart->Enqueue(capture);
        return;
    }
    if (commandBuffer == Placeholder() && t_passive) [[unlikely]] { FailPassiveSegment(); return; }
    if (commandBuffer == Marker()) [[unlikely]] { FailApart(); return; }
    BeforeDirect();
    return original.vkCmdBeginConditionalRenderingEXT(commandBuffer, pConditionalRenderingBegin);
}
static VKAPI_ATTR void VKAPI_CALL Wrapped_vkCmdEndConditionalRenderingEXT(VkCommandBuffer commandBuffer) {
    auto capture = [&](Writer& writer) {
        writer.Command([=] { original.vkCmdEndConditionalRenderingEXT(ResolveCommand(commandBuffer)); });
    };
    if (auto* stream = RecordingStream()) {
        if (stream->Enqueue(capture)) { return; }
    } else if (auto* apart = ApartStream()) [[unlikely]] {
        apart->Enqueue(capture);
        return;
    }
    if (commandBuffer == Placeholder() && t_passive) [[unlikely]] { FailPassiveSegment(); return; }
    if (commandBuffer == Marker()) [[unlikely]] { FailApart(); return; }
    BeforeDirect();
    return original.vkCmdEndConditionalRenderingEXT(commandBuffer);
}
static VKAPI_ATTR VkResult VKAPI_CALL Wrapped_vkCreateDescriptorUpdateTemplateKHR(VkDevice device, const VkDescriptorUpdateTemplateCreateInfo* pCreateInfo, const VkAllocationCallbacks* pAllocator, VkDescriptorUpdateTemplate* pDescriptorUpdateTemplate) {
    BeforeDirect();
    return original.vkCreateDescriptorUpdateTemplateKHR(device, pCreateInfo, pAllocator, pDescriptorUpdateTemplate);
}
static VKAPI_ATTR void VKAPI_CALL Wrapped_vkDestroyDescriptorUpdateTemplateKHR(VkDevice device, VkDescriptorUpdateTemplate descriptorUpdateTemplate, const VkAllocationCallbacks* pAllocator) {
    BeforeDirect();
    return original.vkDestroyDescriptorUpdateTemplateKHR(device, descriptorUpdateTemplate, pAllocator);
}
static VKAPI_ATTR void VKAPI_CALL Wrapped_vkUpdateDescriptorSetWithTemplateKHR(VkDevice device, VkDescriptorSet descriptorSet, VkDescriptorUpdateTemplate descriptorUpdateTemplate, const void* pData) {
    BeforeDirect();
    return original.vkUpdateDescriptorSetWithTemplateKHR(device, descriptorSet, descriptorUpdateTemplate, pData);
}
static VKAPI_ATTR void VKAPI_CALL Wrapped_vkCmdSetViewportWScalingNV(VkCommandBuffer commandBuffer, uint32_t firstViewport, uint32_t viewportCount, const VkViewportWScalingNV* pViewportWScalings) {
    auto capture = [&](Writer& writer) {
        auto copied_pViewportWScalings = writer.Copy(pViewportWScalings, viewportCount);
        writer.Command([=] { InvalidateRawState(); original.vkCmdSetViewportWScalingNV(ResolveCommand(commandBuffer), firstViewport, viewportCount, copied_pViewportWScalings); });
    };
    if (auto* stream = RecordingStream()) {
        if (stream->Enqueue(capture)) { return; }
    } else if (auto* apart = ApartStream()) [[unlikely]] {
        apart->Enqueue(capture);
        return;
    }
    if (commandBuffer == Placeholder() && t_passive) [[unlikely]] { FailPassiveSegment(); return; }
    if (commandBuffer == Marker()) [[unlikely]] { FailApart(); return; }
    BeforeDirect();
    return original.vkCmdSetViewportWScalingNV(commandBuffer, firstViewport, viewportCount, pViewportWScalings);
}
static VKAPI_ATTR VkResult VKAPI_CALL Wrapped_vkReleaseDisplayEXT(VkPhysicalDevice physicalDevice, VkDisplayKHR display) {
    BeforeDirect();
    return original.vkReleaseDisplayEXT(physicalDevice, display);
}
#if defined( VK_USE_PLATFORM_XLIB_XRANDR_EXT )
static VKAPI_ATTR VkResult VKAPI_CALL Wrapped_vkAcquireXlibDisplayEXT(VkPhysicalDevice physicalDevice, Display* dpy, VkDisplayKHR display) {
    BeforeDirect();
    return original.vkAcquireXlibDisplayEXT(physicalDevice, dpy, display);
}
static VKAPI_ATTR VkResult VKAPI_CALL Wrapped_vkGetRandROutputDisplayEXT(VkPhysicalDevice physicalDevice, Display* dpy, RROutput rrOutput, VkDisplayKHR* pDisplay) {
    BeforeDirect();
    return original.vkGetRandROutputDisplayEXT(physicalDevice, dpy, rrOutput, pDisplay);
}
#else
#endif /*VK_USE_PLATFORM_XLIB_XRANDR_EXT*/
static VKAPI_ATTR VkResult VKAPI_CALL Wrapped_vkGetPhysicalDeviceSurfaceCapabilities2EXT(VkPhysicalDevice physicalDevice, VkSurfaceKHR surface, VkSurfaceCapabilities2EXT* pSurfaceCapabilities) {
    BeforeDirect();
    return original.vkGetPhysicalDeviceSurfaceCapabilities2EXT(physicalDevice, surface, pSurfaceCapabilities);
}
static VKAPI_ATTR VkResult VKAPI_CALL Wrapped_vkDisplayPowerControlEXT(VkDevice device, VkDisplayKHR display, const VkDisplayPowerInfoEXT* pDisplayPowerInfo) {
    BeforeDirect();
    return original.vkDisplayPowerControlEXT(device, display, pDisplayPowerInfo);
}
static VKAPI_ATTR VkResult VKAPI_CALL Wrapped_vkRegisterDeviceEventEXT(VkDevice device, const VkDeviceEventInfoEXT* pDeviceEventInfo, const VkAllocationCallbacks* pAllocator, VkFence* pFence) {
    BeforeDirect();
    return original.vkRegisterDeviceEventEXT(device, pDeviceEventInfo, pAllocator, pFence);
}
static VKAPI_ATTR VkResult VKAPI_CALL Wrapped_vkRegisterDisplayEventEXT(VkDevice device, VkDisplayKHR display, const VkDisplayEventInfoEXT* pDisplayEventInfo, const VkAllocationCallbacks* pAllocator, VkFence* pFence) {
    BeforeDirect();
    return original.vkRegisterDisplayEventEXT(device, display, pDisplayEventInfo, pAllocator, pFence);
}
static VKAPI_ATTR VkResult VKAPI_CALL Wrapped_vkGetSwapchainCounterEXT(VkDevice device, VkSwapchainKHR swapchain, VkSurfaceCounterFlagBitsEXT counter, uint64_t* pCounterValue) {
    BeforeDirect();
    return original.vkGetSwapchainCounterEXT(device, swapchain, counter, pCounterValue);
}
static VKAPI_ATTR VkResult VKAPI_CALL Wrapped_vkGetRefreshCycleDurationGOOGLE(VkDevice device, VkSwapchainKHR swapchain, VkRefreshCycleDurationGOOGLE* pDisplayTimingProperties) {
    BeforeDirect();
    return original.vkGetRefreshCycleDurationGOOGLE(device, swapchain, pDisplayTimingProperties);
}
static VKAPI_ATTR VkResult VKAPI_CALL Wrapped_vkGetPastPresentationTimingGOOGLE(VkDevice device, VkSwapchainKHR swapchain, uint32_t* pPresentationTimingCount, VkPastPresentationTimingGOOGLE* pPresentationTimings) {
    BeforeDirect();
    return original.vkGetPastPresentationTimingGOOGLE(device, swapchain, pPresentationTimingCount, pPresentationTimings);
}
static VKAPI_ATTR void VKAPI_CALL Wrapped_vkCmdSetDiscardRectangleEXT(VkCommandBuffer commandBuffer, uint32_t firstDiscardRectangle, uint32_t discardRectangleCount, const VkRect2D* pDiscardRectangles) {
    auto capture = [&](Writer& writer) {
        auto copied_pDiscardRectangles = writer.Copy(pDiscardRectangles, discardRectangleCount);
        writer.Command([=] { InvalidateRawState(); original.vkCmdSetDiscardRectangleEXT(ResolveCommand(commandBuffer), firstDiscardRectangle, discardRectangleCount, copied_pDiscardRectangles); });
    };
    if (auto* stream = RecordingStream()) {
        if (stream->Enqueue(capture)) { return; }
    } else if (auto* apart = ApartStream()) [[unlikely]] {
        apart->Enqueue(capture);
        return;
    }
    if (commandBuffer == Placeholder() && t_passive) [[unlikely]] { FailPassiveSegment(); return; }
    if (commandBuffer == Marker()) [[unlikely]] { FailApart(); return; }
    BeforeDirect();
    return original.vkCmdSetDiscardRectangleEXT(commandBuffer, firstDiscardRectangle, discardRectangleCount, pDiscardRectangles);
}
static VKAPI_ATTR void VKAPI_CALL Wrapped_vkCmdSetDiscardRectangleEnableEXT(VkCommandBuffer commandBuffer, VkBool32 discardRectangleEnable) {
    auto capture = [&](Writer& writer) {
        writer.Command([=] { InvalidateRawState(); original.vkCmdSetDiscardRectangleEnableEXT(ResolveCommand(commandBuffer), discardRectangleEnable); });
    };
    if (auto* stream = RecordingStream()) {
        if (stream->Enqueue(capture)) { return; }
    } else if (auto* apart = ApartStream()) [[unlikely]] {
        apart->Enqueue(capture);
        return;
    }
    if (commandBuffer == Placeholder() && t_passive) [[unlikely]] { FailPassiveSegment(); return; }
    if (commandBuffer == Marker()) [[unlikely]] { FailApart(); return; }
    BeforeDirect();
    return original.vkCmdSetDiscardRectangleEnableEXT(commandBuffer, discardRectangleEnable);
}
static VKAPI_ATTR void VKAPI_CALL Wrapped_vkCmdSetDiscardRectangleModeEXT(VkCommandBuffer commandBuffer, VkDiscardRectangleModeEXT discardRectangleMode) {
    auto capture = [&](Writer& writer) {
        writer.Command([=] { InvalidateRawState(); original.vkCmdSetDiscardRectangleModeEXT(ResolveCommand(commandBuffer), discardRectangleMode); });
    };
    if (auto* stream = RecordingStream()) {
        if (stream->Enqueue(capture)) { return; }
    } else if (auto* apart = ApartStream()) [[unlikely]] {
        apart->Enqueue(capture);
        return;
    }
    if (commandBuffer == Placeholder() && t_passive) [[unlikely]] { FailPassiveSegment(); return; }
    if (commandBuffer == Marker()) [[unlikely]] { FailApart(); return; }
    BeforeDirect();
    return original.vkCmdSetDiscardRectangleModeEXT(commandBuffer, discardRectangleMode);
}
static VKAPI_ATTR void VKAPI_CALL Wrapped_vkSetHdrMetadataEXT(VkDevice device, uint32_t swapchainCount, const VkSwapchainKHR* pSwapchains, const VkHdrMetadataEXT* pMetadata) {
    BeforeDirect();
    return original.vkSetHdrMetadataEXT(device, swapchainCount, pSwapchains, pMetadata);
}
static VKAPI_ATTR VkResult VKAPI_CALL Wrapped_vkCreateRenderPass2KHR(VkDevice device, const VkRenderPassCreateInfo2* pCreateInfo, const VkAllocationCallbacks* pAllocator, VkRenderPass* pRenderPass) {
    BeforeDirect();
    return original.vkCreateRenderPass2KHR(device, pCreateInfo, pAllocator, pRenderPass);
}
static VKAPI_ATTR void VKAPI_CALL Wrapped_vkCmdBeginRenderPass2KHR(VkCommandBuffer commandBuffer, const VkRenderPassBeginInfo*      pRenderPassBegin, const VkSubpassBeginInfo*      pSubpassBeginInfo) {
    if (commandBuffer == Placeholder() && t_passive) [[unlikely]] { FailPassiveSegment(); return; }
    if (commandBuffer == Marker()) [[unlikely]] { FailApart(); return; }
    BeforeDirect();
    return original.vkCmdBeginRenderPass2KHR(commandBuffer, pRenderPassBegin, pSubpassBeginInfo);
}
static VKAPI_ATTR void VKAPI_CALL Wrapped_vkCmdNextSubpass2KHR(VkCommandBuffer commandBuffer, const VkSubpassBeginInfo*      pSubpassBeginInfo, const VkSubpassEndInfo*        pSubpassEndInfo) {
    auto capture = [&](Writer& writer) {
        auto copied_pSubpassBeginInfo = writer.Copy(pSubpassBeginInfo, 1);
        auto copied_pSubpassEndInfo = writer.Copy(pSubpassEndInfo, 1);
        writer.Command([=] { InvalidateRawState(); original.vkCmdNextSubpass2KHR(ResolveCommand(commandBuffer), copied_pSubpassBeginInfo, copied_pSubpassEndInfo); });
    };
    if (auto* stream = RecordingStream()) {
        if (stream->Enqueue(capture)) { return; }
    } else if (auto* apart = ApartStream()) [[unlikely]] {
        apart->Enqueue(capture);
        return;
    }
    if (commandBuffer == Placeholder() && t_passive) [[unlikely]] { FailPassiveSegment(); return; }
    if (commandBuffer == Marker()) [[unlikely]] { FailApart(); return; }
    BeforeDirect();
    return original.vkCmdNextSubpass2KHR(commandBuffer, pSubpassBeginInfo, pSubpassEndInfo);
}
static VKAPI_ATTR void VKAPI_CALL Wrapped_vkCmdEndRenderPass2KHR(VkCommandBuffer commandBuffer, const VkSubpassEndInfo*        pSubpassEndInfo) {
    auto capture = [&](Writer& writer) {
        auto copied_pSubpassEndInfo = writer.Copy(pSubpassEndInfo, 1);
        writer.Command([=] { original.vkCmdEndRenderPass2KHR(ResolveCommand(commandBuffer), copied_pSubpassEndInfo); });
    };
    if (auto* stream = RecordingStream()) {
        if (stream->Enqueue(capture)) { return; }
    } else if (auto* apart = ApartStream()) [[unlikely]] {
        apart->Enqueue(capture);
        return;
    }
    if (commandBuffer == Placeholder() && t_passive) [[unlikely]] { FailPassiveSegment(); return; }
    if (commandBuffer == Marker()) [[unlikely]] { FailApart(); return; }
    BeforeDirect();
    return original.vkCmdEndRenderPass2KHR(commandBuffer, pSubpassEndInfo);
}
static VKAPI_ATTR VkResult VKAPI_CALL Wrapped_vkGetSwapchainStatusKHR(VkDevice device, VkSwapchainKHR swapchain) {
    BeforeDirect();
    return original.vkGetSwapchainStatusKHR(device, swapchain);
}
static VKAPI_ATTR void VKAPI_CALL Wrapped_vkGetPhysicalDeviceExternalFencePropertiesKHR(VkPhysicalDevice physicalDevice, const VkPhysicalDeviceExternalFenceInfo* pExternalFenceInfo, VkExternalFenceProperties* pExternalFenceProperties) {
    BeforeDirect();
    return original.vkGetPhysicalDeviceExternalFencePropertiesKHR(physicalDevice, pExternalFenceInfo, pExternalFenceProperties);
}
#if defined( VK_USE_PLATFORM_WIN32_KHR )
static VKAPI_ATTR VkResult VKAPI_CALL Wrapped_vkImportFenceWin32HandleKHR(VkDevice device, const VkImportFenceWin32HandleInfoKHR* pImportFenceWin32HandleInfo) {
    BeforeDirect();
    return original.vkImportFenceWin32HandleKHR(device, pImportFenceWin32HandleInfo);
}
static VKAPI_ATTR VkResult VKAPI_CALL Wrapped_vkGetFenceWin32HandleKHR(VkDevice device, const VkFenceGetWin32HandleInfoKHR* pGetWin32HandleInfo, HANDLE* pHandle) {
    BeforeDirect();
    return original.vkGetFenceWin32HandleKHR(device, pGetWin32HandleInfo, pHandle);
}
#else
#endif /*VK_USE_PLATFORM_WIN32_KHR*/
static VKAPI_ATTR VkResult VKAPI_CALL Wrapped_vkImportFenceFdKHR(VkDevice device, const VkImportFenceFdInfoKHR* pImportFenceFdInfo) {
    BeforeDirect();
    return original.vkImportFenceFdKHR(device, pImportFenceFdInfo);
}
static VKAPI_ATTR VkResult VKAPI_CALL Wrapped_vkGetFenceFdKHR(VkDevice device, const VkFenceGetFdInfoKHR* pGetFdInfo, int* pFd) {
    BeforeDirect();
    return original.vkGetFenceFdKHR(device, pGetFdInfo, pFd);
}
static VKAPI_ATTR VkResult VKAPI_CALL Wrapped_vkEnumeratePhysicalDeviceQueueFamilyPerformanceQueryCountersKHR(VkPhysicalDevice physicalDevice, uint32_t queueFamilyIndex, uint32_t* pCounterCount, VkPerformanceCounterKHR* pCounters, VkPerformanceCounterDescriptionKHR* pCounterDescriptions) {
    BeforeDirect();
    return original.vkEnumeratePhysicalDeviceQueueFamilyPerformanceQueryCountersKHR(physicalDevice, queueFamilyIndex, pCounterCount, pCounters, pCounterDescriptions);
}
static VKAPI_ATTR void VKAPI_CALL Wrapped_vkGetPhysicalDeviceQueueFamilyPerformanceQueryPassesKHR(VkPhysicalDevice physicalDevice, const VkQueryPoolPerformanceCreateInfoKHR* pPerformanceQueryCreateInfo, uint32_t* pNumPasses) {
    BeforeDirect();
    return original.vkGetPhysicalDeviceQueueFamilyPerformanceQueryPassesKHR(physicalDevice, pPerformanceQueryCreateInfo, pNumPasses);
}
static VKAPI_ATTR VkResult VKAPI_CALL Wrapped_vkAcquireProfilingLockKHR(VkDevice device, const VkAcquireProfilingLockInfoKHR* pInfo) {
    BeforeDirect();
    return original.vkAcquireProfilingLockKHR(device, pInfo);
}
static VKAPI_ATTR void VKAPI_CALL Wrapped_vkReleaseProfilingLockKHR(VkDevice device) {
    BeforeDirect();
    return original.vkReleaseProfilingLockKHR(device);
}
static VKAPI_ATTR VkResult VKAPI_CALL Wrapped_vkGetPhysicalDeviceSurfaceCapabilities2KHR(VkPhysicalDevice physicalDevice, const VkPhysicalDeviceSurfaceInfo2KHR* pSurfaceInfo, VkSurfaceCapabilities2KHR* pSurfaceCapabilities) {
    BeforeDirect();
    return original.vkGetPhysicalDeviceSurfaceCapabilities2KHR(physicalDevice, pSurfaceInfo, pSurfaceCapabilities);
}
static VKAPI_ATTR VkResult VKAPI_CALL Wrapped_vkGetPhysicalDeviceSurfaceFormats2KHR(VkPhysicalDevice physicalDevice, const VkPhysicalDeviceSurfaceInfo2KHR* pSurfaceInfo, uint32_t* pSurfaceFormatCount, VkSurfaceFormat2KHR* pSurfaceFormats) {
    BeforeDirect();
    return original.vkGetPhysicalDeviceSurfaceFormats2KHR(physicalDevice, pSurfaceInfo, pSurfaceFormatCount, pSurfaceFormats);
}
static VKAPI_ATTR VkResult VKAPI_CALL Wrapped_vkGetPhysicalDeviceDisplayProperties2KHR(VkPhysicalDevice physicalDevice, uint32_t* pPropertyCount, VkDisplayProperties2KHR* pProperties) {
    BeforeDirect();
    return original.vkGetPhysicalDeviceDisplayProperties2KHR(physicalDevice, pPropertyCount, pProperties);
}
static VKAPI_ATTR VkResult VKAPI_CALL Wrapped_vkGetPhysicalDeviceDisplayPlaneProperties2KHR(VkPhysicalDevice physicalDevice, uint32_t* pPropertyCount, VkDisplayPlaneProperties2KHR* pProperties) {
    BeforeDirect();
    return original.vkGetPhysicalDeviceDisplayPlaneProperties2KHR(physicalDevice, pPropertyCount, pProperties);
}
static VKAPI_ATTR VkResult VKAPI_CALL Wrapped_vkGetDisplayModeProperties2KHR(VkPhysicalDevice physicalDevice, VkDisplayKHR display, uint32_t* pPropertyCount, VkDisplayModeProperties2KHR* pProperties) {
    BeforeDirect();
    return original.vkGetDisplayModeProperties2KHR(physicalDevice, display, pPropertyCount, pProperties);
}
static VKAPI_ATTR VkResult VKAPI_CALL Wrapped_vkGetDisplayPlaneCapabilities2KHR(VkPhysicalDevice physicalDevice, const VkDisplayPlaneInfo2KHR* pDisplayPlaneInfo, VkDisplayPlaneCapabilities2KHR* pCapabilities) {
    BeforeDirect();
    return original.vkGetDisplayPlaneCapabilities2KHR(physicalDevice, pDisplayPlaneInfo, pCapabilities);
}
#if defined( VK_USE_PLATFORM_IOS_MVK )
static VKAPI_ATTR VkResult VKAPI_CALL Wrapped_vkCreateIOSSurfaceMVK(VkInstance instance, const VkIOSSurfaceCreateInfoMVK* pCreateInfo, const VkAllocationCallbacks* pAllocator, VkSurfaceKHR* pSurface) {
    BeforeDirect();
    return original.vkCreateIOSSurfaceMVK(instance, pCreateInfo, pAllocator, pSurface);
}
#else
#endif /*VK_USE_PLATFORM_IOS_MVK*/
#if defined( VK_USE_PLATFORM_MACOS_MVK )
static VKAPI_ATTR VkResult VKAPI_CALL Wrapped_vkCreateMacOSSurfaceMVK(VkInstance instance, const VkMacOSSurfaceCreateInfoMVK* pCreateInfo, const VkAllocationCallbacks* pAllocator, VkSurfaceKHR* pSurface) {
    BeforeDirect();
    return original.vkCreateMacOSSurfaceMVK(instance, pCreateInfo, pAllocator, pSurface);
}
#else
#endif /*VK_USE_PLATFORM_MACOS_MVK*/
static VKAPI_ATTR VkResult VKAPI_CALL Wrapped_vkSetDebugUtilsObjectNameEXT(VkDevice device, const VkDebugUtilsObjectNameInfoEXT* pNameInfo) {
    BeforeDirect();
    return original.vkSetDebugUtilsObjectNameEXT(device, pNameInfo);
}
static VKAPI_ATTR VkResult VKAPI_CALL Wrapped_vkSetDebugUtilsObjectTagEXT(VkDevice device, const VkDebugUtilsObjectTagInfoEXT* pTagInfo) {
    BeforeDirect();
    return original.vkSetDebugUtilsObjectTagEXT(device, pTagInfo);
}
static VKAPI_ATTR void VKAPI_CALL Wrapped_vkQueueBeginDebugUtilsLabelEXT(VkQueue queue, const VkDebugUtilsLabelEXT* pLabelInfo) {
    BeforeDirect();
    return original.vkQueueBeginDebugUtilsLabelEXT(queue, pLabelInfo);
}
static VKAPI_ATTR void VKAPI_CALL Wrapped_vkQueueEndDebugUtilsLabelEXT(VkQueue queue) {
    BeforeDirect();
    return original.vkQueueEndDebugUtilsLabelEXT(queue);
}
static VKAPI_ATTR void VKAPI_CALL Wrapped_vkQueueInsertDebugUtilsLabelEXT(VkQueue queue, const VkDebugUtilsLabelEXT* pLabelInfo) {
    BeforeDirect();
    return original.vkQueueInsertDebugUtilsLabelEXT(queue, pLabelInfo);
}
static VKAPI_ATTR void VKAPI_CALL Wrapped_vkCmdBeginDebugUtilsLabelEXT(VkCommandBuffer commandBuffer, const VkDebugUtilsLabelEXT* pLabelInfo) {
    if (commandBuffer == Placeholder() && t_passive) [[unlikely]] { FailPassiveSegment(); return; }
    if (commandBuffer == Marker()) [[unlikely]] { FailApart(); return; }
    BeforeDirect();
    return original.vkCmdBeginDebugUtilsLabelEXT(commandBuffer, pLabelInfo);
}
static VKAPI_ATTR void VKAPI_CALL Wrapped_vkCmdEndDebugUtilsLabelEXT(VkCommandBuffer commandBuffer) {
    auto capture = [&](Writer& writer) {
        writer.Command([=] { original.vkCmdEndDebugUtilsLabelEXT(ResolveCommand(commandBuffer)); });
    };
    if (auto* stream = RecordingStream()) {
        if (stream->Enqueue(capture)) { return; }
    } else if (auto* apart = ApartStream()) [[unlikely]] {
        apart->Enqueue(capture);
        return;
    }
    if (commandBuffer == Placeholder() && t_passive) [[unlikely]] { FailPassiveSegment(); return; }
    if (commandBuffer == Marker()) [[unlikely]] { FailApart(); return; }
    BeforeDirect();
    return original.vkCmdEndDebugUtilsLabelEXT(commandBuffer);
}
static VKAPI_ATTR void VKAPI_CALL Wrapped_vkCmdInsertDebugUtilsLabelEXT(VkCommandBuffer commandBuffer, const VkDebugUtilsLabelEXT* pLabelInfo) {
    if (commandBuffer == Placeholder() && t_passive) [[unlikely]] { FailPassiveSegment(); return; }
    if (commandBuffer == Marker()) [[unlikely]] { FailApart(); return; }
    BeforeDirect();
    return original.vkCmdInsertDebugUtilsLabelEXT(commandBuffer, pLabelInfo);
}
static VKAPI_ATTR VkResult VKAPI_CALL Wrapped_vkCreateDebugUtilsMessengerEXT(VkInstance instance, const VkDebugUtilsMessengerCreateInfoEXT* pCreateInfo, const VkAllocationCallbacks* pAllocator, VkDebugUtilsMessengerEXT* pMessenger) {
    BeforeDirect();
    return original.vkCreateDebugUtilsMessengerEXT(instance, pCreateInfo, pAllocator, pMessenger);
}
static VKAPI_ATTR void VKAPI_CALL Wrapped_vkDestroyDebugUtilsMessengerEXT(VkInstance instance, VkDebugUtilsMessengerEXT messenger, const VkAllocationCallbacks* pAllocator) {
    BeforeDirect();
    return original.vkDestroyDebugUtilsMessengerEXT(instance, messenger, pAllocator);
}
static VKAPI_ATTR void VKAPI_CALL Wrapped_vkSubmitDebugUtilsMessageEXT(VkInstance instance, VkDebugUtilsMessageSeverityFlagBitsEXT messageSeverity, VkDebugUtilsMessageTypeFlagsEXT messageTypes, const VkDebugUtilsMessengerCallbackDataEXT* pCallbackData) {
    BeforeDirect();
    return original.vkSubmitDebugUtilsMessageEXT(instance, messageSeverity, messageTypes, pCallbackData);
}
#if defined( VK_USE_PLATFORM_ANDROID_KHR )
static VKAPI_ATTR VkResult VKAPI_CALL Wrapped_vkGetAndroidHardwareBufferPropertiesANDROID(VkDevice device, const struct AHardwareBuffer* buffer, VkAndroidHardwareBufferPropertiesANDROID* pProperties) {
    BeforeDirect();
    return original.vkGetAndroidHardwareBufferPropertiesANDROID(device, buffer, pProperties);
}
static VKAPI_ATTR VkResult VKAPI_CALL Wrapped_vkGetMemoryAndroidHardwareBufferANDROID(VkDevice device, const VkMemoryGetAndroidHardwareBufferInfoANDROID* pInfo, struct AHardwareBuffer** pBuffer) {
    BeforeDirect();
    return original.vkGetMemoryAndroidHardwareBufferANDROID(device, pInfo, pBuffer);
}
#else
#endif /*VK_USE_PLATFORM_ANDROID_KHR*/
#if defined( VK_ENABLE_BETA_EXTENSIONS )
static VKAPI_ATTR VkResult VKAPI_CALL Wrapped_vkCreateExecutionGraphPipelinesAMDX(VkDevice                                        device, VkPipelineCache pipelineCache, uint32_t                                        createInfoCount, const VkExecutionGraphPipelineCreateInfoAMDX* pCreateInfos, const VkAllocationCallbacks*    pAllocator, VkPipeline*               pPipelines) {
    BeforeDirect();
    return original.vkCreateExecutionGraphPipelinesAMDX(device, pipelineCache, createInfoCount, pCreateInfos, pAllocator, pPipelines);
}
static VKAPI_ATTR VkResult VKAPI_CALL Wrapped_vkGetExecutionGraphPipelineScratchSizeAMDX(VkDevice                                        device, VkPipeline                                      executionGraph, VkExecutionGraphPipelineScratchSizeAMDX*        pSizeInfo) {
    BeforeDirect();
    return original.vkGetExecutionGraphPipelineScratchSizeAMDX(device, executionGraph, pSizeInfo);
}
static VKAPI_ATTR VkResult VKAPI_CALL Wrapped_vkGetExecutionGraphPipelineNodeIndexAMDX(VkDevice                                        device, VkPipeline                                      executionGraph, const VkPipelineShaderStageNodeCreateInfoAMDX*  pNodeInfo, uint32_t*                                       pNodeIndex) {
    BeforeDirect();
    return original.vkGetExecutionGraphPipelineNodeIndexAMDX(device, executionGraph, pNodeInfo, pNodeIndex);
}
static VKAPI_ATTR void VKAPI_CALL Wrapped_vkCmdInitializeGraphScratchMemoryAMDX(VkCommandBuffer                                 commandBuffer, VkPipeline                                      executionGraph, VkDeviceAddress                                 scratch, VkDeviceSize                                    scratchSize) {
    auto capture = [&](Writer& writer) {
        writer.Command([=] { original.vkCmdInitializeGraphScratchMemoryAMDX(ResolveCommand(commandBuffer), executionGraph, scratch, scratchSize); });
    };
    if (auto* stream = RecordingStream()) {
        if (stream->Enqueue(capture)) { return; }
    } else if (auto* apart = ApartStream()) [[unlikely]] {
        apart->Enqueue(capture);
        return;
    }
    if (commandBuffer == Placeholder() && t_passive) [[unlikely]] { FailPassiveSegment(); return; }
    if (commandBuffer == Marker()) [[unlikely]] { FailApart(); return; }
    BeforeDirect();
    return original.vkCmdInitializeGraphScratchMemoryAMDX(commandBuffer, executionGraph, scratch, scratchSize);
}
static VKAPI_ATTR void VKAPI_CALL Wrapped_vkCmdDispatchGraphAMDX(VkCommandBuffer                                 commandBuffer, VkDeviceAddress                                 scratch, VkDeviceSize                                    scratchSize, const VkDispatchGraphCountInfoAMDX*             pCountInfo) {
    ++g_writing_calls;
    if (commandBuffer == Placeholder() && t_passive) [[unlikely]] { FailPassiveSegment(); return; }
    if (commandBuffer == Marker()) [[unlikely]] { FailApart(); return; }
    BeforeDirect();
    return original.vkCmdDispatchGraphAMDX(commandBuffer, scratch, scratchSize, pCountInfo);
}
static VKAPI_ATTR void VKAPI_CALL Wrapped_vkCmdDispatchGraphIndirectAMDX(VkCommandBuffer                                 commandBuffer, VkDeviceAddress                                 scratch, VkDeviceSize                                    scratchSize, const VkDispatchGraphCountInfoAMDX*             pCountInfo) {
    ++g_writing_calls;
    if (commandBuffer == Placeholder() && t_passive) [[unlikely]] { FailPassiveSegment(); return; }
    if (commandBuffer == Marker()) [[unlikely]] { FailApart(); return; }
    BeforeDirect();
    return original.vkCmdDispatchGraphIndirectAMDX(commandBuffer, scratch, scratchSize, pCountInfo);
}
static VKAPI_ATTR void VKAPI_CALL Wrapped_vkCmdDispatchGraphIndirectCountAMDX(VkCommandBuffer                                 commandBuffer, VkDeviceAddress                                 scratch, VkDeviceSize                                    scratchSize, VkDeviceAddress                                 countInfo) {
    ++g_writing_calls;
    auto capture = [&](Writer& writer) {
        writer.Command([=] { original.vkCmdDispatchGraphIndirectCountAMDX(ResolveCommand(commandBuffer), scratch, scratchSize, countInfo); });
    };
    if (auto* stream = RecordingStream()) {
        if (stream->Enqueue(capture)) { return; }
    } else if (auto* apart = ApartStream()) [[unlikely]] {
        apart->Enqueue(capture);
        return;
    }
    if (commandBuffer == Placeholder() && t_passive) [[unlikely]] { FailPassiveSegment(); return; }
    if (commandBuffer == Marker()) [[unlikely]] { FailApart(); return; }
    BeforeDirect();
    return original.vkCmdDispatchGraphIndirectCountAMDX(commandBuffer, scratch, scratchSize, countInfo);
}
#else
#endif /*VK_ENABLE_BETA_EXTENSIONS*/
static VKAPI_ATTR void VKAPI_CALL Wrapped_vkCmdSetSampleLocationsEXT(VkCommandBuffer commandBuffer, const VkSampleLocationsInfoEXT* pSampleLocationsInfo) {
    if (commandBuffer == Placeholder() && t_passive) [[unlikely]] { FailPassiveSegment(); return; }
    if (commandBuffer == Marker()) [[unlikely]] { FailApart(); return; }
    BeforeDirect();
    return original.vkCmdSetSampleLocationsEXT(commandBuffer, pSampleLocationsInfo);
}
static VKAPI_ATTR void VKAPI_CALL Wrapped_vkGetPhysicalDeviceMultisamplePropertiesEXT(VkPhysicalDevice physicalDevice, VkSampleCountFlagBits samples, VkMultisamplePropertiesEXT* pMultisampleProperties) {
    BeforeDirect();
    return original.vkGetPhysicalDeviceMultisamplePropertiesEXT(physicalDevice, samples, pMultisampleProperties);
}
static VKAPI_ATTR void VKAPI_CALL Wrapped_vkGetImageMemoryRequirements2KHR(VkDevice device, const VkImageMemoryRequirementsInfo2* pInfo, VkMemoryRequirements2* pMemoryRequirements) {
    BeforeDirect();
    return original.vkGetImageMemoryRequirements2KHR(device, pInfo, pMemoryRequirements);
}
static VKAPI_ATTR void VKAPI_CALL Wrapped_vkGetBufferMemoryRequirements2KHR(VkDevice device, const VkBufferMemoryRequirementsInfo2* pInfo, VkMemoryRequirements2* pMemoryRequirements) {
    BeforeDirect();
    return original.vkGetBufferMemoryRequirements2KHR(device, pInfo, pMemoryRequirements);
}
static VKAPI_ATTR void VKAPI_CALL Wrapped_vkGetImageSparseMemoryRequirements2KHR(VkDevice device, const VkImageSparseMemoryRequirementsInfo2* pInfo, uint32_t* pSparseMemoryRequirementCount, VkSparseImageMemoryRequirements2* pSparseMemoryRequirements) {
    BeforeDirect();
    return original.vkGetImageSparseMemoryRequirements2KHR(device, pInfo, pSparseMemoryRequirementCount, pSparseMemoryRequirements);
}
static VKAPI_ATTR VkResult VKAPI_CALL Wrapped_vkCreateAccelerationStructureKHR(VkDevice                                           device, const VkAccelerationStructureCreateInfoKHR*        pCreateInfo, const VkAllocationCallbacks*       pAllocator, VkAccelerationStructureKHR*                        pAccelerationStructure) {
    BeforeDirect();
    return original.vkCreateAccelerationStructureKHR(device, pCreateInfo, pAllocator, pAccelerationStructure);
}
static VKAPI_ATTR void VKAPI_CALL Wrapped_vkDestroyAccelerationStructureKHR(VkDevice device, VkAccelerationStructureKHR accelerationStructure, const VkAllocationCallbacks* pAllocator) {
    BeforeDirect();
    return original.vkDestroyAccelerationStructureKHR(device, accelerationStructure, pAllocator);
}
static VKAPI_ATTR void VKAPI_CALL Wrapped_vkCmdBuildAccelerationStructuresKHR(VkCommandBuffer                                    commandBuffer, uint32_t infoCount, const VkAccelerationStructureBuildGeometryInfoKHR* pInfos, const VkAccelerationStructureBuildRangeInfoKHR* const* ppBuildRangeInfos) {
    if (commandBuffer == Placeholder() && t_passive) [[unlikely]] { FailPassiveSegment(); return; }
    if (commandBuffer == Marker()) [[unlikely]] { FailApart(); return; }
    BeforeDirect();
    return original.vkCmdBuildAccelerationStructuresKHR(commandBuffer, infoCount, pInfos, ppBuildRangeInfos);
}
static VKAPI_ATTR void VKAPI_CALL Wrapped_vkCmdBuildAccelerationStructuresIndirectKHR(VkCommandBuffer                  commandBuffer, uint32_t                                           infoCount, const VkAccelerationStructureBuildGeometryInfoKHR* pInfos, const VkDeviceAddress*             pIndirectDeviceAddresses, const uint32_t*                    pIndirectStrides, const uint32_t* const*             ppMaxPrimitiveCounts) {
    if (commandBuffer == Placeholder() && t_passive) [[unlikely]] { FailPassiveSegment(); return; }
    if (commandBuffer == Marker()) [[unlikely]] { FailApart(); return; }
    BeforeDirect();
    return original.vkCmdBuildAccelerationStructuresIndirectKHR(commandBuffer, infoCount, pInfos, pIndirectDeviceAddresses, pIndirectStrides, ppMaxPrimitiveCounts);
}
static VKAPI_ATTR VkResult VKAPI_CALL Wrapped_vkBuildAccelerationStructuresKHR(VkDevice                                           device, VkDeferredOperationKHR deferredOperation, uint32_t infoCount, const VkAccelerationStructureBuildGeometryInfoKHR* pInfos, const VkAccelerationStructureBuildRangeInfoKHR* const* ppBuildRangeInfos) {
    BeforeDirect();
    return original.vkBuildAccelerationStructuresKHR(device, deferredOperation, infoCount, pInfos, ppBuildRangeInfos);
}
static VKAPI_ATTR VkResult VKAPI_CALL Wrapped_vkCopyAccelerationStructureKHR(VkDevice device, VkDeferredOperationKHR deferredOperation, const VkCopyAccelerationStructureInfoKHR* pInfo) {
    BeforeDirect();
    return original.vkCopyAccelerationStructureKHR(device, deferredOperation, pInfo);
}
static VKAPI_ATTR VkResult VKAPI_CALL Wrapped_vkCopyAccelerationStructureToMemoryKHR(VkDevice device, VkDeferredOperationKHR deferredOperation, const VkCopyAccelerationStructureToMemoryInfoKHR* pInfo) {
    BeforeDirect();
    return original.vkCopyAccelerationStructureToMemoryKHR(device, deferredOperation, pInfo);
}
static VKAPI_ATTR VkResult VKAPI_CALL Wrapped_vkCopyMemoryToAccelerationStructureKHR(VkDevice device, VkDeferredOperationKHR deferredOperation, const VkCopyMemoryToAccelerationStructureInfoKHR* pInfo) {
    BeforeDirect();
    return original.vkCopyMemoryToAccelerationStructureKHR(device, deferredOperation, pInfo);
}
static VKAPI_ATTR VkResult VKAPI_CALL Wrapped_vkWriteAccelerationStructuresPropertiesKHR(VkDevice device, uint32_t accelerationStructureCount, const VkAccelerationStructureKHR* pAccelerationStructures, VkQueryType  queryType, size_t       dataSize, void* pData, size_t stride) {
    BeforeDirect();
    return original.vkWriteAccelerationStructuresPropertiesKHR(device, accelerationStructureCount, pAccelerationStructures, queryType, dataSize, pData, stride);
}
static VKAPI_ATTR void VKAPI_CALL Wrapped_vkCmdCopyAccelerationStructureKHR(VkCommandBuffer commandBuffer, const VkCopyAccelerationStructureInfoKHR* pInfo) {
    ++g_writing_calls;
    auto capture = [&](Writer& writer) {
        auto copied_pInfo = writer.Copy(pInfo, 1);
        writer.Command([=] { original.vkCmdCopyAccelerationStructureKHR(ResolveCommand(commandBuffer), copied_pInfo); });
    };
    if (auto* stream = RecordingStream()) {
        if (stream->Enqueue(capture)) { return; }
    } else if (auto* apart = ApartStream()) [[unlikely]] {
        apart->Enqueue(capture);
        return;
    }
    if (commandBuffer == Placeholder() && t_passive) [[unlikely]] { FailPassiveSegment(); return; }
    if (commandBuffer == Marker()) [[unlikely]] { FailApart(); return; }
    BeforeDirect();
    return original.vkCmdCopyAccelerationStructureKHR(commandBuffer, pInfo);
}
static VKAPI_ATTR void VKAPI_CALL Wrapped_vkCmdCopyAccelerationStructureToMemoryKHR(VkCommandBuffer commandBuffer, const VkCopyAccelerationStructureToMemoryInfoKHR* pInfo) {
    ++g_writing_calls;
    if (commandBuffer == Placeholder() && t_passive) [[unlikely]] { FailPassiveSegment(); return; }
    if (commandBuffer == Marker()) [[unlikely]] { FailApart(); return; }
    BeforeDirect();
    return original.vkCmdCopyAccelerationStructureToMemoryKHR(commandBuffer, pInfo);
}
static VKAPI_ATTR void VKAPI_CALL Wrapped_vkCmdCopyMemoryToAccelerationStructureKHR(VkCommandBuffer commandBuffer, const VkCopyMemoryToAccelerationStructureInfoKHR* pInfo) {
    ++g_writing_calls;
    if (commandBuffer == Placeholder() && t_passive) [[unlikely]] { FailPassiveSegment(); return; }
    if (commandBuffer == Marker()) [[unlikely]] { FailApart(); return; }
    BeforeDirect();
    return original.vkCmdCopyMemoryToAccelerationStructureKHR(commandBuffer, pInfo);
}
static VKAPI_ATTR VkDeviceAddress VKAPI_CALL Wrapped_vkGetAccelerationStructureDeviceAddressKHR(VkDevice device, const VkAccelerationStructureDeviceAddressInfoKHR* pInfo) {
    BeforeDirect();
    return original.vkGetAccelerationStructureDeviceAddressKHR(device, pInfo);
}
static VKAPI_ATTR void VKAPI_CALL Wrapped_vkCmdWriteAccelerationStructuresPropertiesKHR(VkCommandBuffer commandBuffer, uint32_t accelerationStructureCount, const VkAccelerationStructureKHR* pAccelerationStructures, VkQueryType queryType, VkQueryPool queryPool, uint32_t firstQuery) {
    auto capture = [&](Writer& writer) {
        auto copied_pAccelerationStructures = writer.Copy(pAccelerationStructures, accelerationStructureCount);
        writer.Command([=] { original.vkCmdWriteAccelerationStructuresPropertiesKHR(ResolveCommand(commandBuffer), accelerationStructureCount, copied_pAccelerationStructures, queryType, queryPool, firstQuery); });
    };
    if (auto* stream = RecordingStream()) {
        if (stream->Enqueue(capture)) { return; }
    } else if (auto* apart = ApartStream()) [[unlikely]] {
        apart->Enqueue(capture);
        return;
    }
    if (commandBuffer == Placeholder() && t_passive) [[unlikely]] { FailPassiveSegment(); return; }
    if (commandBuffer == Marker()) [[unlikely]] { FailApart(); return; }
    BeforeDirect();
    return original.vkCmdWriteAccelerationStructuresPropertiesKHR(commandBuffer, accelerationStructureCount, pAccelerationStructures, queryType, queryPool, firstQuery);
}
static VKAPI_ATTR void VKAPI_CALL Wrapped_vkGetDeviceAccelerationStructureCompatibilityKHR(VkDevice device, const VkAccelerationStructureVersionInfoKHR* pVersionInfo, VkAccelerationStructureCompatibilityKHR* pCompatibility) {
    BeforeDirect();
    return original.vkGetDeviceAccelerationStructureCompatibilityKHR(device, pVersionInfo, pCompatibility);
}
static VKAPI_ATTR void VKAPI_CALL Wrapped_vkGetAccelerationStructureBuildSizesKHR(VkDevice                                            device, VkAccelerationStructureBuildTypeKHR                 buildType, const VkAccelerationStructureBuildGeometryInfoKHR*  pBuildInfo, const uint32_t*  pMaxPrimitiveCounts, VkAccelerationStructureBuildSizesInfoKHR*           pSizeInfo) {
    BeforeDirect();
    return original.vkGetAccelerationStructureBuildSizesKHR(device, buildType, pBuildInfo, pMaxPrimitiveCounts, pSizeInfo);
}
static VKAPI_ATTR void VKAPI_CALL Wrapped_vkCmdTraceRaysKHR(VkCommandBuffer commandBuffer, const VkStridedDeviceAddressRegionKHR* pRaygenShaderBindingTable, const VkStridedDeviceAddressRegionKHR* pMissShaderBindingTable, const VkStridedDeviceAddressRegionKHR* pHitShaderBindingTable, const VkStridedDeviceAddressRegionKHR* pCallableShaderBindingTable, uint32_t width, uint32_t height, uint32_t depth) {
    auto capture = [&](Writer& writer) {
        auto copied_pRaygenShaderBindingTable = writer.Copy(pRaygenShaderBindingTable, 1);
        auto copied_pMissShaderBindingTable = writer.Copy(pMissShaderBindingTable, 1);
        auto copied_pHitShaderBindingTable = writer.Copy(pHitShaderBindingTable, 1);
        auto copied_pCallableShaderBindingTable = writer.Copy(pCallableShaderBindingTable, 1);
        writer.Command([=] { original.vkCmdTraceRaysKHR(ResolveCommand(commandBuffer), copied_pRaygenShaderBindingTable, copied_pMissShaderBindingTable, copied_pHitShaderBindingTable, copied_pCallableShaderBindingTable, width, height, depth); });
    };
    if (auto* stream = RecordingStream()) {
        if (stream->Enqueue(capture)) { return; }
    } else if (auto* apart = ApartStream()) [[unlikely]] {
        apart->Enqueue(capture);
        return;
    }
    if (commandBuffer == Placeholder() && t_passive) [[unlikely]] { FailPassiveSegment(); return; }
    if (commandBuffer == Marker()) [[unlikely]] { FailApart(); return; }
    BeforeDirect();
    return original.vkCmdTraceRaysKHR(commandBuffer, pRaygenShaderBindingTable, pMissShaderBindingTable, pHitShaderBindingTable, pCallableShaderBindingTable, width, height, depth);
}
static VKAPI_ATTR VkResult VKAPI_CALL Wrapped_vkCreateRayTracingPipelinesKHR(VkDevice device, VkDeferredOperationKHR deferredOperation, VkPipelineCache pipelineCache, uint32_t createInfoCount, const VkRayTracingPipelineCreateInfoKHR* pCreateInfos, const VkAllocationCallbacks* pAllocator, VkPipeline* pPipelines) {
    BeforeDirect();
    return original.vkCreateRayTracingPipelinesKHR(device, deferredOperation, pipelineCache, createInfoCount, pCreateInfos, pAllocator, pPipelines);
}
static VKAPI_ATTR VkResult VKAPI_CALL Wrapped_vkGetRayTracingShaderGroupHandlesKHR(VkDevice device, VkPipeline pipeline, uint32_t firstGroup, uint32_t groupCount, size_t dataSize, void* pData) {
    BeforeDirect();
    return original.vkGetRayTracingShaderGroupHandlesKHR(device, pipeline, firstGroup, groupCount, dataSize, pData);
}
static VKAPI_ATTR VkResult VKAPI_CALL Wrapped_vkGetRayTracingCaptureReplayShaderGroupHandlesKHR(VkDevice device, VkPipeline pipeline, uint32_t firstGroup, uint32_t groupCount, size_t dataSize, void* pData) {
    BeforeDirect();
    return original.vkGetRayTracingCaptureReplayShaderGroupHandlesKHR(device, pipeline, firstGroup, groupCount, dataSize, pData);
}
static VKAPI_ATTR void VKAPI_CALL Wrapped_vkCmdTraceRaysIndirectKHR(VkCommandBuffer commandBuffer, const VkStridedDeviceAddressRegionKHR* pRaygenShaderBindingTable, const VkStridedDeviceAddressRegionKHR* pMissShaderBindingTable, const VkStridedDeviceAddressRegionKHR* pHitShaderBindingTable, const VkStridedDeviceAddressRegionKHR* pCallableShaderBindingTable, VkDeviceAddress indirectDeviceAddress) {
    auto capture = [&](Writer& writer) {
        auto copied_pRaygenShaderBindingTable = writer.Copy(pRaygenShaderBindingTable, 1);
        auto copied_pMissShaderBindingTable = writer.Copy(pMissShaderBindingTable, 1);
        auto copied_pHitShaderBindingTable = writer.Copy(pHitShaderBindingTable, 1);
        auto copied_pCallableShaderBindingTable = writer.Copy(pCallableShaderBindingTable, 1);
        writer.Command([=] { original.vkCmdTraceRaysIndirectKHR(ResolveCommand(commandBuffer), copied_pRaygenShaderBindingTable, copied_pMissShaderBindingTable, copied_pHitShaderBindingTable, copied_pCallableShaderBindingTable, indirectDeviceAddress); });
    };
    if (auto* stream = RecordingStream()) {
        if (stream->Enqueue(capture)) { return; }
    } else if (auto* apart = ApartStream()) [[unlikely]] {
        apart->Enqueue(capture);
        return;
    }
    if (commandBuffer == Placeholder() && t_passive) [[unlikely]] { FailPassiveSegment(); return; }
    if (commandBuffer == Marker()) [[unlikely]] { FailApart(); return; }
    BeforeDirect();
    return original.vkCmdTraceRaysIndirectKHR(commandBuffer, pRaygenShaderBindingTable, pMissShaderBindingTable, pHitShaderBindingTable, pCallableShaderBindingTable, indirectDeviceAddress);
}
static VKAPI_ATTR VkDeviceSize VKAPI_CALL Wrapped_vkGetRayTracingShaderGroupStackSizeKHR(VkDevice device, VkPipeline pipeline, uint32_t group, VkShaderGroupShaderKHR groupShader) {
    BeforeDirect();
    return original.vkGetRayTracingShaderGroupStackSizeKHR(device, pipeline, group, groupShader);
}
static VKAPI_ATTR void VKAPI_CALL Wrapped_vkCmdSetRayTracingPipelineStackSizeKHR(VkCommandBuffer commandBuffer, uint32_t pipelineStackSize) {
    auto capture = [&](Writer& writer) {
        writer.Command([=] { InvalidateRawState(); original.vkCmdSetRayTracingPipelineStackSizeKHR(ResolveCommand(commandBuffer), pipelineStackSize); });
    };
    if (auto* stream = RecordingStream()) {
        if (stream->Enqueue(capture)) { return; }
    } else if (auto* apart = ApartStream()) [[unlikely]] {
        apart->Enqueue(capture);
        return;
    }
    if (commandBuffer == Placeholder() && t_passive) [[unlikely]] { FailPassiveSegment(); return; }
    if (commandBuffer == Marker()) [[unlikely]] { FailApart(); return; }
    BeforeDirect();
    return original.vkCmdSetRayTracingPipelineStackSizeKHR(commandBuffer, pipelineStackSize);
}
static VKAPI_ATTR VkResult VKAPI_CALL Wrapped_vkCreateSamplerYcbcrConversionKHR(VkDevice device, const VkSamplerYcbcrConversionCreateInfo* pCreateInfo, const VkAllocationCallbacks* pAllocator, VkSamplerYcbcrConversion* pYcbcrConversion) {
    BeforeDirect();
    return original.vkCreateSamplerYcbcrConversionKHR(device, pCreateInfo, pAllocator, pYcbcrConversion);
}
static VKAPI_ATTR void VKAPI_CALL Wrapped_vkDestroySamplerYcbcrConversionKHR(VkDevice device, VkSamplerYcbcrConversion ycbcrConversion, const VkAllocationCallbacks* pAllocator) {
    BeforeDirect();
    return original.vkDestroySamplerYcbcrConversionKHR(device, ycbcrConversion, pAllocator);
}
static VKAPI_ATTR VkResult VKAPI_CALL Wrapped_vkBindBufferMemory2KHR(VkDevice device, uint32_t bindInfoCount, const VkBindBufferMemoryInfo* pBindInfos) {
    BeforeDirect();
    return original.vkBindBufferMemory2KHR(device, bindInfoCount, pBindInfos);
}
static VKAPI_ATTR VkResult VKAPI_CALL Wrapped_vkBindImageMemory2KHR(VkDevice device, uint32_t bindInfoCount, const VkBindImageMemoryInfo* pBindInfos) {
    BeforeDirect();
    return original.vkBindImageMemory2KHR(device, bindInfoCount, pBindInfos);
}
static VKAPI_ATTR VkResult VKAPI_CALL Wrapped_vkGetImageDrmFormatModifierPropertiesEXT(VkDevice device, VkImage image, VkImageDrmFormatModifierPropertiesEXT* pProperties) {
    BeforeDirect();
    return original.vkGetImageDrmFormatModifierPropertiesEXT(device, image, pProperties);
}
static VKAPI_ATTR VkResult VKAPI_CALL Wrapped_vkCreateValidationCacheEXT(VkDevice device, const VkValidationCacheCreateInfoEXT* pCreateInfo, const VkAllocationCallbacks* pAllocator, VkValidationCacheEXT* pValidationCache) {
    BeforeDirect();
    return original.vkCreateValidationCacheEXT(device, pCreateInfo, pAllocator, pValidationCache);
}
static VKAPI_ATTR void VKAPI_CALL Wrapped_vkDestroyValidationCacheEXT(VkDevice device, VkValidationCacheEXT validationCache, const VkAllocationCallbacks* pAllocator) {
    BeforeDirect();
    return original.vkDestroyValidationCacheEXT(device, validationCache, pAllocator);
}
static VKAPI_ATTR VkResult VKAPI_CALL Wrapped_vkMergeValidationCachesEXT(VkDevice device, VkValidationCacheEXT dstCache, uint32_t srcCacheCount, const VkValidationCacheEXT* pSrcCaches) {
    BeforeDirect();
    return original.vkMergeValidationCachesEXT(device, dstCache, srcCacheCount, pSrcCaches);
}
static VKAPI_ATTR VkResult VKAPI_CALL Wrapped_vkGetValidationCacheDataEXT(VkDevice device, VkValidationCacheEXT validationCache, size_t* pDataSize, void* pData) {
    BeforeDirect();
    return original.vkGetValidationCacheDataEXT(device, validationCache, pDataSize, pData);
}
static VKAPI_ATTR void VKAPI_CALL Wrapped_vkCmdBindShadingRateImageNV(VkCommandBuffer commandBuffer, VkImageView imageView, VkImageLayout imageLayout) {
    auto capture = [&](Writer& writer) {
        writer.Command([=] { original.vkCmdBindShadingRateImageNV(ResolveCommand(commandBuffer), imageView, imageLayout); });
    };
    if (auto* stream = RecordingStream()) {
        if (stream->Enqueue(capture)) { return; }
    } else if (auto* apart = ApartStream()) [[unlikely]] {
        apart->Enqueue(capture);
        return;
    }
    if (commandBuffer == Placeholder() && t_passive) [[unlikely]] { FailPassiveSegment(); return; }
    if (commandBuffer == Marker()) [[unlikely]] { FailApart(); return; }
    BeforeDirect();
    return original.vkCmdBindShadingRateImageNV(commandBuffer, imageView, imageLayout);
}
static VKAPI_ATTR void VKAPI_CALL Wrapped_vkCmdSetViewportShadingRatePaletteNV(VkCommandBuffer commandBuffer, uint32_t firstViewport, uint32_t viewportCount, const VkShadingRatePaletteNV* pShadingRatePalettes) {
    if (commandBuffer == Placeholder() && t_passive) [[unlikely]] { FailPassiveSegment(); return; }
    if (commandBuffer == Marker()) [[unlikely]] { FailApart(); return; }
    BeforeDirect();
    return original.vkCmdSetViewportShadingRatePaletteNV(commandBuffer, firstViewport, viewportCount, pShadingRatePalettes);
}
static VKAPI_ATTR void VKAPI_CALL Wrapped_vkCmdSetCoarseSampleOrderNV(VkCommandBuffer commandBuffer, VkCoarseSampleOrderTypeNV sampleOrderType, uint32_t customSampleOrderCount, const VkCoarseSampleOrderCustomNV* pCustomSampleOrders) {
    if (commandBuffer == Placeholder() && t_passive) [[unlikely]] { FailPassiveSegment(); return; }
    if (commandBuffer == Marker()) [[unlikely]] { FailApart(); return; }
    BeforeDirect();
    return original.vkCmdSetCoarseSampleOrderNV(commandBuffer, sampleOrderType, customSampleOrderCount, pCustomSampleOrders);
}
static VKAPI_ATTR VkResult VKAPI_CALL Wrapped_vkCreateAccelerationStructureNV(VkDevice device, const VkAccelerationStructureCreateInfoNV* pCreateInfo, const VkAllocationCallbacks* pAllocator, VkAccelerationStructureNV* pAccelerationStructure) {
    BeforeDirect();
    return original.vkCreateAccelerationStructureNV(device, pCreateInfo, pAllocator, pAccelerationStructure);
}
static VKAPI_ATTR void VKAPI_CALL Wrapped_vkDestroyAccelerationStructureNV(VkDevice device, VkAccelerationStructureNV accelerationStructure, const VkAllocationCallbacks* pAllocator) {
    BeforeDirect();
    return original.vkDestroyAccelerationStructureNV(device, accelerationStructure, pAllocator);
}
static VKAPI_ATTR void VKAPI_CALL Wrapped_vkGetAccelerationStructureMemoryRequirementsNV(VkDevice device, const VkAccelerationStructureMemoryRequirementsInfoNV* pInfo, VkMemoryRequirements2KHR* pMemoryRequirements) {
    BeforeDirect();
    return original.vkGetAccelerationStructureMemoryRequirementsNV(device, pInfo, pMemoryRequirements);
}
static VKAPI_ATTR VkResult VKAPI_CALL Wrapped_vkBindAccelerationStructureMemoryNV(VkDevice device, uint32_t bindInfoCount, const VkBindAccelerationStructureMemoryInfoNV* pBindInfos) {
    BeforeDirect();
    return original.vkBindAccelerationStructureMemoryNV(device, bindInfoCount, pBindInfos);
}
static VKAPI_ATTR void VKAPI_CALL Wrapped_vkCmdBuildAccelerationStructureNV(VkCommandBuffer commandBuffer, const VkAccelerationStructureInfoNV* pInfo, VkBuffer instanceData, VkDeviceSize instanceOffset, VkBool32 update, VkAccelerationStructureNV dst, VkAccelerationStructureNV src, VkBuffer scratch, VkDeviceSize scratchOffset) {
    if (commandBuffer == Placeholder() && t_passive) [[unlikely]] { FailPassiveSegment(); return; }
    if (commandBuffer == Marker()) [[unlikely]] { FailApart(); return; }
    BeforeDirect();
    return original.vkCmdBuildAccelerationStructureNV(commandBuffer, pInfo, instanceData, instanceOffset, update, dst, src, scratch, scratchOffset);
}
static VKAPI_ATTR void VKAPI_CALL Wrapped_vkCmdCopyAccelerationStructureNV(VkCommandBuffer commandBuffer, VkAccelerationStructureNV dst, VkAccelerationStructureNV src, VkCopyAccelerationStructureModeKHR mode) {
    ++g_writing_calls;
    auto capture = [&](Writer& writer) {
        writer.Command([=] { original.vkCmdCopyAccelerationStructureNV(ResolveCommand(commandBuffer), dst, src, mode); });
    };
    if (auto* stream = RecordingStream()) {
        if (stream->Enqueue(capture)) { return; }
    } else if (auto* apart = ApartStream()) [[unlikely]] {
        apart->Enqueue(capture);
        return;
    }
    if (commandBuffer == Placeholder() && t_passive) [[unlikely]] { FailPassiveSegment(); return; }
    if (commandBuffer == Marker()) [[unlikely]] { FailApart(); return; }
    BeforeDirect();
    return original.vkCmdCopyAccelerationStructureNV(commandBuffer, dst, src, mode);
}
static VKAPI_ATTR void VKAPI_CALL Wrapped_vkCmdTraceRaysNV(VkCommandBuffer commandBuffer, VkBuffer raygenShaderBindingTableBuffer, VkDeviceSize raygenShaderBindingOffset, VkBuffer missShaderBindingTableBuffer, VkDeviceSize missShaderBindingOffset, VkDeviceSize missShaderBindingStride, VkBuffer hitShaderBindingTableBuffer, VkDeviceSize hitShaderBindingOffset, VkDeviceSize hitShaderBindingStride, VkBuffer callableShaderBindingTableBuffer, VkDeviceSize callableShaderBindingOffset, VkDeviceSize callableShaderBindingStride, uint32_t width, uint32_t height, uint32_t depth) {
    auto capture = [&](Writer& writer) {
        writer.Command([=] { original.vkCmdTraceRaysNV(ResolveCommand(commandBuffer), raygenShaderBindingTableBuffer, raygenShaderBindingOffset, missShaderBindingTableBuffer, missShaderBindingOffset, missShaderBindingStride, hitShaderBindingTableBuffer, hitShaderBindingOffset, hitShaderBindingStride, callableShaderBindingTableBuffer, callableShaderBindingOffset, callableShaderBindingStride, width, height, depth); });
    };
    if (auto* stream = RecordingStream()) {
        if (stream->Enqueue(capture)) { return; }
    } else if (auto* apart = ApartStream()) [[unlikely]] {
        apart->Enqueue(capture);
        return;
    }
    if (commandBuffer == Placeholder() && t_passive) [[unlikely]] { FailPassiveSegment(); return; }
    if (commandBuffer == Marker()) [[unlikely]] { FailApart(); return; }
    BeforeDirect();
    return original.vkCmdTraceRaysNV(commandBuffer, raygenShaderBindingTableBuffer, raygenShaderBindingOffset, missShaderBindingTableBuffer, missShaderBindingOffset, missShaderBindingStride, hitShaderBindingTableBuffer, hitShaderBindingOffset, hitShaderBindingStride, callableShaderBindingTableBuffer, callableShaderBindingOffset, callableShaderBindingStride, width, height, depth);
}
static VKAPI_ATTR VkResult VKAPI_CALL Wrapped_vkCreateRayTracingPipelinesNV(VkDevice device, VkPipelineCache pipelineCache, uint32_t createInfoCount, const VkRayTracingPipelineCreateInfoNV* pCreateInfos, const VkAllocationCallbacks* pAllocator, VkPipeline* pPipelines) {
    BeforeDirect();
    return original.vkCreateRayTracingPipelinesNV(device, pipelineCache, createInfoCount, pCreateInfos, pAllocator, pPipelines);
}
static VKAPI_ATTR VkResult VKAPI_CALL Wrapped_vkGetRayTracingShaderGroupHandlesNV(VkDevice device, VkPipeline pipeline, uint32_t firstGroup, uint32_t groupCount, size_t dataSize, void* pData) {
    BeforeDirect();
    return original.vkGetRayTracingShaderGroupHandlesNV(device, pipeline, firstGroup, groupCount, dataSize, pData);
}
static VKAPI_ATTR VkResult VKAPI_CALL Wrapped_vkGetAccelerationStructureHandleNV(VkDevice device, VkAccelerationStructureNV accelerationStructure, size_t dataSize, void* pData) {
    BeforeDirect();
    return original.vkGetAccelerationStructureHandleNV(device, accelerationStructure, dataSize, pData);
}
static VKAPI_ATTR void VKAPI_CALL Wrapped_vkCmdWriteAccelerationStructuresPropertiesNV(VkCommandBuffer commandBuffer, uint32_t accelerationStructureCount, const VkAccelerationStructureNV* pAccelerationStructures, VkQueryType queryType, VkQueryPool queryPool, uint32_t firstQuery) {
    auto capture = [&](Writer& writer) {
        auto copied_pAccelerationStructures = writer.Copy(pAccelerationStructures, accelerationStructureCount);
        writer.Command([=] { original.vkCmdWriteAccelerationStructuresPropertiesNV(ResolveCommand(commandBuffer), accelerationStructureCount, copied_pAccelerationStructures, queryType, queryPool, firstQuery); });
    };
    if (auto* stream = RecordingStream()) {
        if (stream->Enqueue(capture)) { return; }
    } else if (auto* apart = ApartStream()) [[unlikely]] {
        apart->Enqueue(capture);
        return;
    }
    if (commandBuffer == Placeholder() && t_passive) [[unlikely]] { FailPassiveSegment(); return; }
    if (commandBuffer == Marker()) [[unlikely]] { FailApart(); return; }
    BeforeDirect();
    return original.vkCmdWriteAccelerationStructuresPropertiesNV(commandBuffer, accelerationStructureCount, pAccelerationStructures, queryType, queryPool, firstQuery);
}
static VKAPI_ATTR VkResult VKAPI_CALL Wrapped_vkCompileDeferredNV(VkDevice device, VkPipeline pipeline, uint32_t shader) {
    BeforeDirect();
    return original.vkCompileDeferredNV(device, pipeline, shader);
}
static VKAPI_ATTR void VKAPI_CALL Wrapped_vkGetDescriptorSetLayoutSupportKHR(VkDevice device, const VkDescriptorSetLayoutCreateInfo* pCreateInfo, VkDescriptorSetLayoutSupport* pSupport) {
    BeforeDirect();
    return original.vkGetDescriptorSetLayoutSupportKHR(device, pCreateInfo, pSupport);
}
static VKAPI_ATTR void VKAPI_CALL Wrapped_vkCmdDrawIndirectCountKHR(VkCommandBuffer commandBuffer, VkBuffer buffer, VkDeviceSize offset, VkBuffer countBuffer, VkDeviceSize countBufferOffset, uint32_t maxDrawCount, uint32_t stride) {
    ++g_writing_calls;
    auto capture = [&](Writer& writer) {
        writer.Command([=] { original.vkCmdDrawIndirectCountKHR(ResolveCommand(commandBuffer), buffer, offset, countBuffer, countBufferOffset, maxDrawCount, stride); });
    };
    if (auto* stream = RecordingStream()) {
        if (stream->Enqueue(capture)) { return; }
    } else if (auto* apart = ApartStream()) [[unlikely]] {
        apart->Enqueue(capture);
        return;
    }
    if (commandBuffer == Placeholder() && t_passive) [[unlikely]] { FailPassiveSegment(); return; }
    if (commandBuffer == Marker()) [[unlikely]] { FailApart(); return; }
    BeforeDirect();
    return original.vkCmdDrawIndirectCountKHR(commandBuffer, buffer, offset, countBuffer, countBufferOffset, maxDrawCount, stride);
}
static VKAPI_ATTR void VKAPI_CALL Wrapped_vkCmdDrawIndexedIndirectCountKHR(VkCommandBuffer commandBuffer, VkBuffer buffer, VkDeviceSize offset, VkBuffer countBuffer, VkDeviceSize countBufferOffset, uint32_t maxDrawCount, uint32_t stride) {
    ++g_writing_calls;
    auto capture = [&](Writer& writer) {
        writer.Command([=] { original.vkCmdDrawIndexedIndirectCountKHR(ResolveCommand(commandBuffer), buffer, offset, countBuffer, countBufferOffset, maxDrawCount, stride); });
    };
    if (auto* stream = RecordingStream()) {
        if (stream->Enqueue(capture)) { return; }
    } else if (auto* apart = ApartStream()) [[unlikely]] {
        apart->Enqueue(capture);
        return;
    }
    if (commandBuffer == Placeholder() && t_passive) [[unlikely]] { FailPassiveSegment(); return; }
    if (commandBuffer == Marker()) [[unlikely]] { FailApart(); return; }
    BeforeDirect();
    return original.vkCmdDrawIndexedIndirectCountKHR(commandBuffer, buffer, offset, countBuffer, countBufferOffset, maxDrawCount, stride);
}
static VKAPI_ATTR VkResult VKAPI_CALL Wrapped_vkGetMemoryHostPointerPropertiesEXT(VkDevice device, VkExternalMemoryHandleTypeFlagBits handleType, const void* pHostPointer, VkMemoryHostPointerPropertiesEXT* pMemoryHostPointerProperties) {
    BeforeDirect();
    return original.vkGetMemoryHostPointerPropertiesEXT(device, handleType, pHostPointer, pMemoryHostPointerProperties);
}
static VKAPI_ATTR void VKAPI_CALL Wrapped_vkCmdWriteBufferMarkerAMD(VkCommandBuffer commandBuffer, VkPipelineStageFlagBits pipelineStage, VkBuffer dstBuffer, VkDeviceSize dstOffset, uint32_t marker) {
    auto capture = [&](Writer& writer) {
        writer.Command([=] { original.vkCmdWriteBufferMarkerAMD(ResolveCommand(commandBuffer), pipelineStage, dstBuffer, dstOffset, marker); });
    };
    if (auto* stream = RecordingStream()) {
        if (stream->Enqueue(capture)) { return; }
    } else if (auto* apart = ApartStream()) [[unlikely]] {
        apart->Enqueue(capture);
        return;
    }
    if (commandBuffer == Placeholder() && t_passive) [[unlikely]] { FailPassiveSegment(); return; }
    if (commandBuffer == Marker()) [[unlikely]] { FailApart(); return; }
    BeforeDirect();
    return original.vkCmdWriteBufferMarkerAMD(commandBuffer, pipelineStage, dstBuffer, dstOffset, marker);
}
static VKAPI_ATTR void VKAPI_CALL Wrapped_vkCmdWriteBufferMarker2AMD(VkCommandBuffer                   commandBuffer, VkPipelineStageFlags2               stage, VkBuffer                                            dstBuffer, VkDeviceSize                                        dstOffset, uint32_t                                            marker) {
    auto capture = [&](Writer& writer) {
        writer.Command([=] { original.vkCmdWriteBufferMarker2AMD(ResolveCommand(commandBuffer), stage, dstBuffer, dstOffset, marker); });
    };
    if (auto* stream = RecordingStream()) {
        if (stream->Enqueue(capture)) { return; }
    } else if (auto* apart = ApartStream()) [[unlikely]] {
        apart->Enqueue(capture);
        return;
    }
    if (commandBuffer == Placeholder() && t_passive) [[unlikely]] { FailPassiveSegment(); return; }
    if (commandBuffer == Marker()) [[unlikely]] { FailApart(); return; }
    BeforeDirect();
    return original.vkCmdWriteBufferMarker2AMD(commandBuffer, stage, dstBuffer, dstOffset, marker);
}
static VKAPI_ATTR VkResult VKAPI_CALL Wrapped_vkGetPhysicalDeviceCalibrateableTimeDomainsEXT(VkPhysicalDevice physicalDevice, uint32_t* pTimeDomainCount, VkTimeDomainKHR* pTimeDomains) {
    BeforeDirect();
    return original.vkGetPhysicalDeviceCalibrateableTimeDomainsEXT(physicalDevice, pTimeDomainCount, pTimeDomains);
}
static VKAPI_ATTR VkResult VKAPI_CALL Wrapped_vkGetCalibratedTimestampsEXT(VkDevice device, uint32_t timestampCount, const VkCalibratedTimestampInfoKHR* pTimestampInfos, uint64_t* pTimestamps, uint64_t* pMaxDeviation) {
    BeforeDirect();
    return original.vkGetCalibratedTimestampsEXT(device, timestampCount, pTimestampInfos, pTimestamps, pMaxDeviation);
}
static VKAPI_ATTR void VKAPI_CALL Wrapped_vkCmdDrawMeshTasksNV(VkCommandBuffer commandBuffer, uint32_t taskCount, uint32_t firstTask) {
    ++g_writing_calls;
    auto capture = [&](Writer& writer) {
        writer.Command([=] { original.vkCmdDrawMeshTasksNV(ResolveCommand(commandBuffer), taskCount, firstTask); });
    };
    if (auto* stream = RecordingStream()) {
        if (stream->Enqueue(capture)) { return; }
    } else if (auto* apart = ApartStream()) [[unlikely]] {
        apart->Enqueue(capture);
        return;
    }
    if (commandBuffer == Placeholder() && t_passive) [[unlikely]] { FailPassiveSegment(); return; }
    if (commandBuffer == Marker()) [[unlikely]] { FailApart(); return; }
    BeforeDirect();
    return original.vkCmdDrawMeshTasksNV(commandBuffer, taskCount, firstTask);
}
static VKAPI_ATTR void VKAPI_CALL Wrapped_vkCmdDrawMeshTasksIndirectNV(VkCommandBuffer commandBuffer, VkBuffer buffer, VkDeviceSize offset, uint32_t drawCount, uint32_t stride) {
    ++g_writing_calls;
    auto capture = [&](Writer& writer) {
        writer.Command([=] { original.vkCmdDrawMeshTasksIndirectNV(ResolveCommand(commandBuffer), buffer, offset, drawCount, stride); });
    };
    if (auto* stream = RecordingStream()) {
        if (stream->Enqueue(capture)) { return; }
    } else if (auto* apart = ApartStream()) [[unlikely]] {
        apart->Enqueue(capture);
        return;
    }
    if (commandBuffer == Placeholder() && t_passive) [[unlikely]] { FailPassiveSegment(); return; }
    if (commandBuffer == Marker()) [[unlikely]] { FailApart(); return; }
    BeforeDirect();
    return original.vkCmdDrawMeshTasksIndirectNV(commandBuffer, buffer, offset, drawCount, stride);
}
static VKAPI_ATTR void VKAPI_CALL Wrapped_vkCmdDrawMeshTasksIndirectCountNV(VkCommandBuffer commandBuffer, VkBuffer buffer, VkDeviceSize offset, VkBuffer countBuffer, VkDeviceSize countBufferOffset, uint32_t maxDrawCount, uint32_t stride) {
    ++g_writing_calls;
    auto capture = [&](Writer& writer) {
        writer.Command([=] { original.vkCmdDrawMeshTasksIndirectCountNV(ResolveCommand(commandBuffer), buffer, offset, countBuffer, countBufferOffset, maxDrawCount, stride); });
    };
    if (auto* stream = RecordingStream()) {
        if (stream->Enqueue(capture)) { return; }
    } else if (auto* apart = ApartStream()) [[unlikely]] {
        apart->Enqueue(capture);
        return;
    }
    if (commandBuffer == Placeholder() && t_passive) [[unlikely]] { FailPassiveSegment(); return; }
    if (commandBuffer == Marker()) [[unlikely]] { FailApart(); return; }
    BeforeDirect();
    return original.vkCmdDrawMeshTasksIndirectCountNV(commandBuffer, buffer, offset, countBuffer, countBufferOffset, maxDrawCount, stride);
}
static VKAPI_ATTR void VKAPI_CALL Wrapped_vkCmdSetExclusiveScissorEnableNV(VkCommandBuffer commandBuffer, uint32_t firstExclusiveScissor, uint32_t exclusiveScissorCount, const VkBool32* pExclusiveScissorEnables) {
    auto capture = [&](Writer& writer) {
        auto copied_pExclusiveScissorEnables = writer.Copy(pExclusiveScissorEnables, exclusiveScissorCount);
        writer.Command([=] { InvalidateRawState(); original.vkCmdSetExclusiveScissorEnableNV(ResolveCommand(commandBuffer), firstExclusiveScissor, exclusiveScissorCount, copied_pExclusiveScissorEnables); });
    };
    if (auto* stream = RecordingStream()) {
        if (stream->Enqueue(capture)) { return; }
    } else if (auto* apart = ApartStream()) [[unlikely]] {
        apart->Enqueue(capture);
        return;
    }
    if (commandBuffer == Placeholder() && t_passive) [[unlikely]] { FailPassiveSegment(); return; }
    if (commandBuffer == Marker()) [[unlikely]] { FailApart(); return; }
    BeforeDirect();
    return original.vkCmdSetExclusiveScissorEnableNV(commandBuffer, firstExclusiveScissor, exclusiveScissorCount, pExclusiveScissorEnables);
}
static VKAPI_ATTR void VKAPI_CALL Wrapped_vkCmdSetExclusiveScissorNV(VkCommandBuffer commandBuffer, uint32_t firstExclusiveScissor, uint32_t exclusiveScissorCount, const VkRect2D* pExclusiveScissors) {
    auto capture = [&](Writer& writer) {
        auto copied_pExclusiveScissors = writer.Copy(pExclusiveScissors, exclusiveScissorCount);
        writer.Command([=] { InvalidateRawState(); original.vkCmdSetExclusiveScissorNV(ResolveCommand(commandBuffer), firstExclusiveScissor, exclusiveScissorCount, copied_pExclusiveScissors); });
    };
    if (auto* stream = RecordingStream()) {
        if (stream->Enqueue(capture)) { return; }
    } else if (auto* apart = ApartStream()) [[unlikely]] {
        apart->Enqueue(capture);
        return;
    }
    if (commandBuffer == Placeholder() && t_passive) [[unlikely]] { FailPassiveSegment(); return; }
    if (commandBuffer == Marker()) [[unlikely]] { FailApart(); return; }
    BeforeDirect();
    return original.vkCmdSetExclusiveScissorNV(commandBuffer, firstExclusiveScissor, exclusiveScissorCount, pExclusiveScissors);
}
static VKAPI_ATTR void VKAPI_CALL Wrapped_vkCmdSetCheckpointNV(VkCommandBuffer commandBuffer, const void* pCheckpointMarker) {
    if (commandBuffer == Placeholder() && t_passive) [[unlikely]] { FailPassiveSegment(); return; }
    if (commandBuffer == Marker()) [[unlikely]] { FailApart(); return; }
    BeforeDirect();
    return original.vkCmdSetCheckpointNV(commandBuffer, pCheckpointMarker);
}
static VKAPI_ATTR void VKAPI_CALL Wrapped_vkGetQueueCheckpointDataNV(VkQueue queue, uint32_t* pCheckpointDataCount, VkCheckpointDataNV* pCheckpointData) {
    BeforeDirect();
    return original.vkGetQueueCheckpointDataNV(queue, pCheckpointDataCount, pCheckpointData);
}
static VKAPI_ATTR void VKAPI_CALL Wrapped_vkGetQueueCheckpointData2NV(VkQueue queue, uint32_t* pCheckpointDataCount, VkCheckpointData2NV* pCheckpointData) {
    BeforeDirect();
    return original.vkGetQueueCheckpointData2NV(queue, pCheckpointDataCount, pCheckpointData);
}
static VKAPI_ATTR VkResult VKAPI_CALL Wrapped_vkGetSemaphoreCounterValueKHR(VkDevice device, VkSemaphore semaphore, uint64_t* pValue) {
    return original.vkGetSemaphoreCounterValueKHR(device, semaphore, pValue);
}
static VKAPI_ATTR VkResult VKAPI_CALL Wrapped_vkWaitSemaphoresKHR(VkDevice device, const VkSemaphoreWaitInfo* pWaitInfo, uint64_t timeout) {
    return original.vkWaitSemaphoresKHR(device, pWaitInfo, timeout);
}
static VKAPI_ATTR VkResult VKAPI_CALL Wrapped_vkSignalSemaphoreKHR(VkDevice device, const VkSemaphoreSignalInfo* pSignalInfo) {
    BeforeDirect();
    return original.vkSignalSemaphoreKHR(device, pSignalInfo);
}
static VKAPI_ATTR VkResult VKAPI_CALL Wrapped_vkSetSwapchainPresentTimingQueueSizeEXT(VkDevice device, VkSwapchainKHR swapchain, uint32_t size) {
    BeforeDirect();
    return original.vkSetSwapchainPresentTimingQueueSizeEXT(device, swapchain, size);
}
static VKAPI_ATTR VkResult VKAPI_CALL Wrapped_vkGetSwapchainTimingPropertiesEXT(VkDevice device, VkSwapchainKHR swapchain, VkSwapchainTimingPropertiesEXT* pSwapchainTimingProperties, uint64_t* pSwapchainTimingPropertiesCounter) {
    BeforeDirect();
    return original.vkGetSwapchainTimingPropertiesEXT(device, swapchain, pSwapchainTimingProperties, pSwapchainTimingPropertiesCounter);
}
static VKAPI_ATTR VkResult VKAPI_CALL Wrapped_vkGetSwapchainTimeDomainPropertiesEXT(VkDevice device, VkSwapchainKHR swapchain, VkSwapchainTimeDomainPropertiesEXT* pSwapchainTimeDomainProperties, uint64_t* pTimeDomainsCounter) {
    BeforeDirect();
    return original.vkGetSwapchainTimeDomainPropertiesEXT(device, swapchain, pSwapchainTimeDomainProperties, pTimeDomainsCounter);
}
static VKAPI_ATTR VkResult VKAPI_CALL Wrapped_vkGetPastPresentationTimingEXT(VkDevice device, const VkPastPresentationTimingInfoEXT* pPastPresentationTimingInfo, VkPastPresentationTimingPropertiesEXT* pPastPresentationTimingProperties) {
    BeforeDirect();
    return original.vkGetPastPresentationTimingEXT(device, pPastPresentationTimingInfo, pPastPresentationTimingProperties);
}
static VKAPI_ATTR VkResult VKAPI_CALL Wrapped_vkInitializePerformanceApiINTEL(VkDevice device, const VkInitializePerformanceApiInfoINTEL* pInitializeInfo) {
    BeforeDirect();
    return original.vkInitializePerformanceApiINTEL(device, pInitializeInfo);
}
static VKAPI_ATTR void VKAPI_CALL Wrapped_vkUninitializePerformanceApiINTEL(VkDevice device) {
    BeforeDirect();
    return original.vkUninitializePerformanceApiINTEL(device);
}
static VKAPI_ATTR VkResult VKAPI_CALL Wrapped_vkCmdSetPerformanceMarkerINTEL(VkCommandBuffer commandBuffer, const VkPerformanceMarkerInfoINTEL* pMarkerInfo) {
    if (commandBuffer == Placeholder() && t_passive) [[unlikely]] { FailPassiveSegment(); return VK_ERROR_UNKNOWN; }
    if (commandBuffer == Marker()) [[unlikely]] { FailApart(); return VK_ERROR_UNKNOWN; }
    BeforeDirect();
    return original.vkCmdSetPerformanceMarkerINTEL(commandBuffer, pMarkerInfo);
}
static VKAPI_ATTR VkResult VKAPI_CALL Wrapped_vkCmdSetPerformanceStreamMarkerINTEL(VkCommandBuffer commandBuffer, const VkPerformanceStreamMarkerInfoINTEL* pMarkerInfo) {
    if (commandBuffer == Placeholder() && t_passive) [[unlikely]] { FailPassiveSegment(); return VK_ERROR_UNKNOWN; }
    if (commandBuffer == Marker()) [[unlikely]] { FailApart(); return VK_ERROR_UNKNOWN; }
    BeforeDirect();
    return original.vkCmdSetPerformanceStreamMarkerINTEL(commandBuffer, pMarkerInfo);
}
static VKAPI_ATTR VkResult VKAPI_CALL Wrapped_vkCmdSetPerformanceOverrideINTEL(VkCommandBuffer commandBuffer, const VkPerformanceOverrideInfoINTEL* pOverrideInfo) {
    if (commandBuffer == Placeholder() && t_passive) [[unlikely]] { FailPassiveSegment(); return VK_ERROR_UNKNOWN; }
    if (commandBuffer == Marker()) [[unlikely]] { FailApart(); return VK_ERROR_UNKNOWN; }
    BeforeDirect();
    return original.vkCmdSetPerformanceOverrideINTEL(commandBuffer, pOverrideInfo);
}
static VKAPI_ATTR VkResult VKAPI_CALL Wrapped_vkAcquirePerformanceConfigurationINTEL(VkDevice device, const VkPerformanceConfigurationAcquireInfoINTEL* pAcquireInfo, VkPerformanceConfigurationINTEL* pConfiguration) {
    BeforeDirect();
    return original.vkAcquirePerformanceConfigurationINTEL(device, pAcquireInfo, pConfiguration);
}
static VKAPI_ATTR VkResult VKAPI_CALL Wrapped_vkReleasePerformanceConfigurationINTEL(VkDevice device, VkPerformanceConfigurationINTEL configuration) {
    BeforeDirect();
    return original.vkReleasePerformanceConfigurationINTEL(device, configuration);
}
static VKAPI_ATTR VkResult VKAPI_CALL Wrapped_vkQueueSetPerformanceConfigurationINTEL(VkQueue queue, VkPerformanceConfigurationINTEL configuration) {
    BeforeDirect();
    return original.vkQueueSetPerformanceConfigurationINTEL(queue, configuration);
}
static VKAPI_ATTR VkResult VKAPI_CALL Wrapped_vkGetPerformanceParameterINTEL(VkDevice device, VkPerformanceParameterTypeINTEL parameter, VkPerformanceValueINTEL* pValue) {
    BeforeDirect();
    return original.vkGetPerformanceParameterINTEL(device, parameter, pValue);
}
static VKAPI_ATTR void VKAPI_CALL Wrapped_vkSetLocalDimmingAMD(VkDevice device, VkSwapchainKHR swapChain, VkBool32 localDimmingEnable) {
    BeforeDirect();
    return original.vkSetLocalDimmingAMD(device, swapChain, localDimmingEnable);
}
#if defined( VK_USE_PLATFORM_FUCHSIA )
static VKAPI_ATTR VkResult VKAPI_CALL Wrapped_vkCreateImagePipeSurfaceFUCHSIA(VkInstance instance, const VkImagePipeSurfaceCreateInfoFUCHSIA* pCreateInfo, const VkAllocationCallbacks* pAllocator, VkSurfaceKHR* pSurface) {
    BeforeDirect();
    return original.vkCreateImagePipeSurfaceFUCHSIA(instance, pCreateInfo, pAllocator, pSurface);
}
#else
#endif /*VK_USE_PLATFORM_FUCHSIA*/
#if defined( VK_USE_PLATFORM_METAL_EXT )
static VKAPI_ATTR VkResult VKAPI_CALL Wrapped_vkCreateMetalSurfaceEXT(VkInstance instance, const VkMetalSurfaceCreateInfoEXT* pCreateInfo, const VkAllocationCallbacks* pAllocator, VkSurfaceKHR* pSurface) {
    BeforeDirect();
    return original.vkCreateMetalSurfaceEXT(instance, pCreateInfo, pAllocator, pSurface);
}
#else
#endif /*VK_USE_PLATFORM_METAL_EXT*/
static VKAPI_ATTR VkResult VKAPI_CALL Wrapped_vkGetPhysicalDeviceFragmentShadingRatesKHR(VkPhysicalDevice physicalDevice, uint32_t* pFragmentShadingRateCount, VkPhysicalDeviceFragmentShadingRateKHR* pFragmentShadingRates) {
    BeforeDirect();
    return original.vkGetPhysicalDeviceFragmentShadingRatesKHR(physicalDevice, pFragmentShadingRateCount, pFragmentShadingRates);
}
static VKAPI_ATTR void VKAPI_CALL Wrapped_vkCmdSetFragmentShadingRateKHR(VkCommandBuffer           commandBuffer, const VkExtent2D*                           pFragmentSize, const VkFragmentShadingRateCombinerOpKHR    combinerOps[2]) {
    auto capture = [&](Writer& writer) {
        auto copied_pFragmentSize = writer.Copy(pFragmentSize, 1);
        auto copied_combinerOps = writer.Copy(combinerOps, 2);
        writer.Command([=] { InvalidateRawState(); original.vkCmdSetFragmentShadingRateKHR(ResolveCommand(commandBuffer), copied_pFragmentSize, copied_combinerOps); });
    };
    if (auto* stream = RecordingStream()) {
        if (stream->Enqueue(capture)) { return; }
    } else if (auto* apart = ApartStream()) [[unlikely]] {
        apart->Enqueue(capture);
        return;
    }
    if (commandBuffer == Placeholder() && t_passive) [[unlikely]] { FailPassiveSegment(); return; }
    if (commandBuffer == Marker()) [[unlikely]] { FailApart(); return; }
    BeforeDirect();
    return original.vkCmdSetFragmentShadingRateKHR(commandBuffer, pFragmentSize, combinerOps);
}
static VKAPI_ATTR void VKAPI_CALL Wrapped_vkCmdSetRenderingAttachmentLocationsKHR(VkCommandBuffer commandBuffer, const VkRenderingAttachmentLocationInfo* pLocationInfo) {
    if (commandBuffer == Placeholder() && t_passive) [[unlikely]] { FailPassiveSegment(); return; }
    if (commandBuffer == Marker()) [[unlikely]] { FailApart(); return; }
    BeforeDirect();
    return original.vkCmdSetRenderingAttachmentLocationsKHR(commandBuffer, pLocationInfo);
}
static VKAPI_ATTR void VKAPI_CALL Wrapped_vkCmdSetRenderingInputAttachmentIndicesKHR(VkCommandBuffer commandBuffer, const VkRenderingInputAttachmentIndexInfo* pInputAttachmentIndexInfo) {
    if (commandBuffer == Placeholder() && t_passive) [[unlikely]] { FailPassiveSegment(); return; }
    if (commandBuffer == Marker()) [[unlikely]] { FailApart(); return; }
    BeforeDirect();
    return original.vkCmdSetRenderingInputAttachmentIndicesKHR(commandBuffer, pInputAttachmentIndexInfo);
}
static VKAPI_ATTR VkDeviceAddress VKAPI_CALL Wrapped_vkGetBufferDeviceAddressEXT(VkDevice device, const VkBufferDeviceAddressInfo* pInfo) {
    BeforeDirect();
    return original.vkGetBufferDeviceAddressEXT(device, pInfo);
}
static VKAPI_ATTR VkResult VKAPI_CALL Wrapped_vkGetPhysicalDeviceToolPropertiesEXT(VkPhysicalDevice physicalDevice, uint32_t* pToolCount, VkPhysicalDeviceToolProperties* pToolProperties) {
    BeforeDirect();
    return original.vkGetPhysicalDeviceToolPropertiesEXT(physicalDevice, pToolCount, pToolProperties);
}
static VKAPI_ATTR VkResult VKAPI_CALL Wrapped_vkWaitForPresentKHR(VkDevice device, VkSwapchainKHR swapchain, uint64_t presentId, uint64_t timeout) {
    BeforeDirect();
    return original.vkWaitForPresentKHR(device, swapchain, presentId, timeout);
}
static VKAPI_ATTR VkResult VKAPI_CALL Wrapped_vkGetPhysicalDeviceCooperativeMatrixPropertiesNV(VkPhysicalDevice physicalDevice, uint32_t* pPropertyCount, VkCooperativeMatrixPropertiesNV* pProperties) {
    BeforeDirect();
    return original.vkGetPhysicalDeviceCooperativeMatrixPropertiesNV(physicalDevice, pPropertyCount, pProperties);
}
static VKAPI_ATTR VkResult VKAPI_CALL Wrapped_vkGetPhysicalDeviceSupportedFramebufferMixedSamplesCombinationsNV(VkPhysicalDevice physicalDevice, uint32_t* pCombinationCount, VkFramebufferMixedSamplesCombinationNV* pCombinations) {
    BeforeDirect();
    return original.vkGetPhysicalDeviceSupportedFramebufferMixedSamplesCombinationsNV(physicalDevice, pCombinationCount, pCombinations);
}
#if defined( VK_USE_PLATFORM_WIN32_KHR )
static VKAPI_ATTR VkResult VKAPI_CALL Wrapped_vkGetPhysicalDeviceSurfacePresentModes2EXT(VkPhysicalDevice physicalDevice, const VkPhysicalDeviceSurfaceInfo2KHR* pSurfaceInfo, uint32_t* pPresentModeCount, VkPresentModeKHR* pPresentModes) {
    BeforeDirect();
    return original.vkGetPhysicalDeviceSurfacePresentModes2EXT(physicalDevice, pSurfaceInfo, pPresentModeCount, pPresentModes);
}
static VKAPI_ATTR VkResult VKAPI_CALL Wrapped_vkAcquireFullScreenExclusiveModeEXT(VkDevice device, VkSwapchainKHR swapchain) {
    BeforeDirect();
    return original.vkAcquireFullScreenExclusiveModeEXT(device, swapchain);
}
static VKAPI_ATTR VkResult VKAPI_CALL Wrapped_vkReleaseFullScreenExclusiveModeEXT(VkDevice device, VkSwapchainKHR swapchain) {
    BeforeDirect();
    return original.vkReleaseFullScreenExclusiveModeEXT(device, swapchain);
}
static VKAPI_ATTR VkResult VKAPI_CALL Wrapped_vkGetDeviceGroupSurfacePresentModes2EXT(VkDevice device, const VkPhysicalDeviceSurfaceInfo2KHR* pSurfaceInfo, VkDeviceGroupPresentModeFlagsKHR* pModes) {
    BeforeDirect();
    return original.vkGetDeviceGroupSurfacePresentModes2EXT(device, pSurfaceInfo, pModes);
}
#else
#endif /*VK_USE_PLATFORM_WIN32_KHR*/
static VKAPI_ATTR VkResult VKAPI_CALL Wrapped_vkCreateHeadlessSurfaceEXT(VkInstance instance, const VkHeadlessSurfaceCreateInfoEXT* pCreateInfo, const VkAllocationCallbacks* pAllocator, VkSurfaceKHR* pSurface) {
    BeforeDirect();
    return original.vkCreateHeadlessSurfaceEXT(instance, pCreateInfo, pAllocator, pSurface);
}
static VKAPI_ATTR VkDeviceAddress VKAPI_CALL Wrapped_vkGetBufferDeviceAddressKHR(VkDevice device, const VkBufferDeviceAddressInfo* pInfo) {
    return original.vkGetBufferDeviceAddressKHR(device, pInfo);
}
static VKAPI_ATTR uint64_t VKAPI_CALL Wrapped_vkGetBufferOpaqueCaptureAddressKHR(VkDevice device, const VkBufferDeviceAddressInfo* pInfo) {
    BeforeDirect();
    return original.vkGetBufferOpaqueCaptureAddressKHR(device, pInfo);
}
static VKAPI_ATTR uint64_t VKAPI_CALL Wrapped_vkGetDeviceMemoryOpaqueCaptureAddressKHR(VkDevice device, const VkDeviceMemoryOpaqueCaptureAddressInfo* pInfo) {
    BeforeDirect();
    return original.vkGetDeviceMemoryOpaqueCaptureAddressKHR(device, pInfo);
}
static VKAPI_ATTR void VKAPI_CALL Wrapped_vkCmdSetLineStippleEXT(VkCommandBuffer commandBuffer, uint32_t lineStippleFactor, uint16_t lineStipplePattern) {
    auto capture = [&](Writer& writer) {
        writer.Command([=] { InvalidateRawState(); original.vkCmdSetLineStippleEXT(ResolveCommand(commandBuffer), lineStippleFactor, lineStipplePattern); });
    };
    if (auto* stream = RecordingStream()) {
        if (stream->Enqueue(capture)) { return; }
    } else if (auto* apart = ApartStream()) [[unlikely]] {
        apart->Enqueue(capture);
        return;
    }
    if (commandBuffer == Placeholder() && t_passive) [[unlikely]] { FailPassiveSegment(); return; }
    if (commandBuffer == Marker()) [[unlikely]] { FailApart(); return; }
    BeforeDirect();
    return original.vkCmdSetLineStippleEXT(commandBuffer, lineStippleFactor, lineStipplePattern);
}
static VKAPI_ATTR void VKAPI_CALL Wrapped_vkResetQueryPoolEXT(VkDevice device, VkQueryPool queryPool, uint32_t firstQuery, uint32_t queryCount) {
    BeforeDirect();
    return original.vkResetQueryPoolEXT(device, queryPool, firstQuery, queryCount);
}
static VKAPI_ATTR void VKAPI_CALL Wrapped_vkCmdSetCullModeEXT(VkCommandBuffer commandBuffer, VkCullModeFlags cullMode) {
    auto capture = [&](Writer& writer) {
        writer.Command([=] { InvalidateRawState(); original.vkCmdSetCullModeEXT(ResolveCommand(commandBuffer), cullMode); });
    };
    if (auto* stream = RecordingStream()) {
        if (stream->Enqueue(capture)) { return; }
    } else if (auto* apart = ApartStream()) [[unlikely]] {
        apart->Enqueue(capture);
        return;
    }
    if (commandBuffer == Placeholder() && t_passive) [[unlikely]] { FailPassiveSegment(); return; }
    if (commandBuffer == Marker()) [[unlikely]] { FailApart(); return; }
    BeforeDirect();
    return original.vkCmdSetCullModeEXT(commandBuffer, cullMode);
}
static VKAPI_ATTR void VKAPI_CALL Wrapped_vkCmdSetFrontFaceEXT(VkCommandBuffer commandBuffer, VkFrontFace frontFace) {
    auto capture = [&](Writer& writer) {
        writer.Command([=] { InvalidateRawState(); original.vkCmdSetFrontFaceEXT(ResolveCommand(commandBuffer), frontFace); });
    };
    if (auto* stream = RecordingStream()) {
        if (stream->Enqueue(capture)) { return; }
    } else if (auto* apart = ApartStream()) [[unlikely]] {
        apart->Enqueue(capture);
        return;
    }
    if (commandBuffer == Placeholder() && t_passive) [[unlikely]] { FailPassiveSegment(); return; }
    if (commandBuffer == Marker()) [[unlikely]] { FailApart(); return; }
    BeforeDirect();
    return original.vkCmdSetFrontFaceEXT(commandBuffer, frontFace);
}
static VKAPI_ATTR void VKAPI_CALL Wrapped_vkCmdSetPrimitiveTopologyEXT(VkCommandBuffer commandBuffer, VkPrimitiveTopology primitiveTopology) {
    auto capture = [&](Writer& writer) {
        writer.Command([=] { InvalidateRawState(); original.vkCmdSetPrimitiveTopologyEXT(ResolveCommand(commandBuffer), primitiveTopology); });
    };
    if (auto* stream = RecordingStream()) {
        if (stream->Enqueue(capture)) { return; }
    } else if (auto* apart = ApartStream()) [[unlikely]] {
        apart->Enqueue(capture);
        return;
    }
    if (commandBuffer == Placeholder() && t_passive) [[unlikely]] { FailPassiveSegment(); return; }
    if (commandBuffer == Marker()) [[unlikely]] { FailApart(); return; }
    BeforeDirect();
    return original.vkCmdSetPrimitiveTopologyEXT(commandBuffer, primitiveTopology);
}
static VKAPI_ATTR void VKAPI_CALL Wrapped_vkCmdSetViewportWithCountEXT(VkCommandBuffer commandBuffer, uint32_t viewportCount, const VkViewport* pViewports) {
    auto capture = [&](Writer& writer) {
        auto copied_pViewports = writer.Copy(pViewports, viewportCount);
        writer.Command([=] { InvalidateRawState(); original.vkCmdSetViewportWithCountEXT(ResolveCommand(commandBuffer), viewportCount, copied_pViewports); });
    };
    if (auto* stream = RecordingStream()) {
        if (stream->Enqueue(capture)) { return; }
    } else if (auto* apart = ApartStream()) [[unlikely]] {
        apart->Enqueue(capture);
        return;
    }
    if (commandBuffer == Placeholder() && t_passive) [[unlikely]] { FailPassiveSegment(); return; }
    if (commandBuffer == Marker()) [[unlikely]] { FailApart(); return; }
    BeforeDirect();
    return original.vkCmdSetViewportWithCountEXT(commandBuffer, viewportCount, pViewports);
}
static VKAPI_ATTR void VKAPI_CALL Wrapped_vkCmdSetScissorWithCountEXT(VkCommandBuffer commandBuffer, uint32_t scissorCount, const VkRect2D* pScissors) {
    auto capture = [&](Writer& writer) {
        auto copied_pScissors = writer.Copy(pScissors, scissorCount);
        writer.Command([=] { InvalidateRawState(); original.vkCmdSetScissorWithCountEXT(ResolveCommand(commandBuffer), scissorCount, copied_pScissors); });
    };
    if (auto* stream = RecordingStream()) {
        if (stream->Enqueue(capture)) { return; }
    } else if (auto* apart = ApartStream()) [[unlikely]] {
        apart->Enqueue(capture);
        return;
    }
    if (commandBuffer == Placeholder() && t_passive) [[unlikely]] { FailPassiveSegment(); return; }
    if (commandBuffer == Marker()) [[unlikely]] { FailApart(); return; }
    BeforeDirect();
    return original.vkCmdSetScissorWithCountEXT(commandBuffer, scissorCount, pScissors);
}
static VKAPI_ATTR void VKAPI_CALL Wrapped_vkCmdBindVertexBuffers2EXT(VkCommandBuffer commandBuffer, uint32_t firstBinding, uint32_t bindingCount, const VkBuffer* pBuffers, const VkDeviceSize* pOffsets, const VkDeviceSize* pSizes, const VkDeviceSize* pStrides) {
    auto capture = [&](Writer& writer) {
        auto copied_pBuffers = writer.Copy(pBuffers, bindingCount);
        auto copied_pOffsets = writer.Copy(pOffsets, bindingCount);
        auto copied_pSizes = writer.Copy(pSizes, bindingCount);
        auto copied_pStrides = writer.Copy(pStrides, bindingCount);
        writer.Command([=] { original.vkCmdBindVertexBuffers2EXT(ResolveCommand(commandBuffer), firstBinding, bindingCount, copied_pBuffers, copied_pOffsets, copied_pSizes, copied_pStrides); });
    };
    if (auto* stream = RecordingStream()) {
        if (stream->Enqueue(capture)) { return; }
    } else if (auto* apart = ApartStream()) [[unlikely]] {
        apart->Enqueue(capture);
        return;
    }
    if (commandBuffer == Placeholder() && t_passive) [[unlikely]] { FailPassiveSegment(); return; }
    if (commandBuffer == Marker()) [[unlikely]] { FailApart(); return; }
    BeforeDirect();
    return original.vkCmdBindVertexBuffers2EXT(commandBuffer, firstBinding, bindingCount, pBuffers, pOffsets, pSizes, pStrides);
}
static VKAPI_ATTR void VKAPI_CALL Wrapped_vkCmdSetDepthTestEnableEXT(VkCommandBuffer commandBuffer, VkBool32 depthTestEnable) {
    auto capture = [&](Writer& writer) {
        writer.Command([=] { InvalidateRawState(); original.vkCmdSetDepthTestEnableEXT(ResolveCommand(commandBuffer), depthTestEnable); });
    };
    if (auto* stream = RecordingStream()) {
        if (stream->Enqueue(capture)) { return; }
    } else if (auto* apart = ApartStream()) [[unlikely]] {
        apart->Enqueue(capture);
        return;
    }
    if (commandBuffer == Placeholder() && t_passive) [[unlikely]] { FailPassiveSegment(); return; }
    if (commandBuffer == Marker()) [[unlikely]] { FailApart(); return; }
    BeforeDirect();
    return original.vkCmdSetDepthTestEnableEXT(commandBuffer, depthTestEnable);
}
static VKAPI_ATTR void VKAPI_CALL Wrapped_vkCmdSetDepthWriteEnableEXT(VkCommandBuffer commandBuffer, VkBool32 depthWriteEnable) {
    auto capture = [&](Writer& writer) {
        writer.Command([=] { InvalidateRawState(); original.vkCmdSetDepthWriteEnableEXT(ResolveCommand(commandBuffer), depthWriteEnable); });
    };
    if (auto* stream = RecordingStream()) {
        if (stream->Enqueue(capture)) { return; }
    } else if (auto* apart = ApartStream()) [[unlikely]] {
        apart->Enqueue(capture);
        return;
    }
    if (commandBuffer == Placeholder() && t_passive) [[unlikely]] { FailPassiveSegment(); return; }
    if (commandBuffer == Marker()) [[unlikely]] { FailApart(); return; }
    BeforeDirect();
    return original.vkCmdSetDepthWriteEnableEXT(commandBuffer, depthWriteEnable);
}
static VKAPI_ATTR void VKAPI_CALL Wrapped_vkCmdSetDepthCompareOpEXT(VkCommandBuffer commandBuffer, VkCompareOp depthCompareOp) {
    auto capture = [&](Writer& writer) {
        writer.Command([=] { InvalidateRawState(); original.vkCmdSetDepthCompareOpEXT(ResolveCommand(commandBuffer), depthCompareOp); });
    };
    if (auto* stream = RecordingStream()) {
        if (stream->Enqueue(capture)) { return; }
    } else if (auto* apart = ApartStream()) [[unlikely]] {
        apart->Enqueue(capture);
        return;
    }
    if (commandBuffer == Placeholder() && t_passive) [[unlikely]] { FailPassiveSegment(); return; }
    if (commandBuffer == Marker()) [[unlikely]] { FailApart(); return; }
    BeforeDirect();
    return original.vkCmdSetDepthCompareOpEXT(commandBuffer, depthCompareOp);
}
static VKAPI_ATTR void VKAPI_CALL Wrapped_vkCmdSetDepthBoundsTestEnableEXT(VkCommandBuffer commandBuffer, VkBool32 depthBoundsTestEnable) {
    auto capture = [&](Writer& writer) {
        writer.Command([=] { InvalidateRawState(); original.vkCmdSetDepthBoundsTestEnableEXT(ResolveCommand(commandBuffer), depthBoundsTestEnable); });
    };
    if (auto* stream = RecordingStream()) {
        if (stream->Enqueue(capture)) { return; }
    } else if (auto* apart = ApartStream()) [[unlikely]] {
        apart->Enqueue(capture);
        return;
    }
    if (commandBuffer == Placeholder() && t_passive) [[unlikely]] { FailPassiveSegment(); return; }
    if (commandBuffer == Marker()) [[unlikely]] { FailApart(); return; }
    BeforeDirect();
    return original.vkCmdSetDepthBoundsTestEnableEXT(commandBuffer, depthBoundsTestEnable);
}
static VKAPI_ATTR void VKAPI_CALL Wrapped_vkCmdSetStencilTestEnableEXT(VkCommandBuffer commandBuffer, VkBool32 stencilTestEnable) {
    auto capture = [&](Writer& writer) {
        writer.Command([=] { InvalidateRawState(); original.vkCmdSetStencilTestEnableEXT(ResolveCommand(commandBuffer), stencilTestEnable); });
    };
    if (auto* stream = RecordingStream()) {
        if (stream->Enqueue(capture)) { return; }
    } else if (auto* apart = ApartStream()) [[unlikely]] {
        apart->Enqueue(capture);
        return;
    }
    if (commandBuffer == Placeholder() && t_passive) [[unlikely]] { FailPassiveSegment(); return; }
    if (commandBuffer == Marker()) [[unlikely]] { FailApart(); return; }
    BeforeDirect();
    return original.vkCmdSetStencilTestEnableEXT(commandBuffer, stencilTestEnable);
}
static VKAPI_ATTR void VKAPI_CALL Wrapped_vkCmdSetStencilOpEXT(VkCommandBuffer commandBuffer, VkStencilFaceFlags faceMask, VkStencilOp failOp, VkStencilOp passOp, VkStencilOp depthFailOp, VkCompareOp compareOp) {
    auto capture = [&](Writer& writer) {
        writer.Command([=] { InvalidateRawState(); original.vkCmdSetStencilOpEXT(ResolveCommand(commandBuffer), faceMask, failOp, passOp, depthFailOp, compareOp); });
    };
    if (auto* stream = RecordingStream()) {
        if (stream->Enqueue(capture)) { return; }
    } else if (auto* apart = ApartStream()) [[unlikely]] {
        apart->Enqueue(capture);
        return;
    }
    if (commandBuffer == Placeholder() && t_passive) [[unlikely]] { FailPassiveSegment(); return; }
    if (commandBuffer == Marker()) [[unlikely]] { FailApart(); return; }
    BeforeDirect();
    return original.vkCmdSetStencilOpEXT(commandBuffer, faceMask, failOp, passOp, depthFailOp, compareOp);
}
static VKAPI_ATTR VkResult VKAPI_CALL Wrapped_vkCreateDeferredOperationKHR(VkDevice device, const VkAllocationCallbacks* pAllocator, VkDeferredOperationKHR* pDeferredOperation) {
    BeforeDirect();
    return original.vkCreateDeferredOperationKHR(device, pAllocator, pDeferredOperation);
}
static VKAPI_ATTR void VKAPI_CALL Wrapped_vkDestroyDeferredOperationKHR(VkDevice device, VkDeferredOperationKHR operation, const VkAllocationCallbacks* pAllocator) {
    BeforeDirect();
    return original.vkDestroyDeferredOperationKHR(device, operation, pAllocator);
}
static VKAPI_ATTR uint32_t VKAPI_CALL Wrapped_vkGetDeferredOperationMaxConcurrencyKHR(VkDevice device, VkDeferredOperationKHR operation) {
    BeforeDirect();
    return original.vkGetDeferredOperationMaxConcurrencyKHR(device, operation);
}
static VKAPI_ATTR VkResult VKAPI_CALL Wrapped_vkGetDeferredOperationResultKHR(VkDevice device, VkDeferredOperationKHR operation) {
    BeforeDirect();
    return original.vkGetDeferredOperationResultKHR(device, operation);
}
static VKAPI_ATTR VkResult VKAPI_CALL Wrapped_vkDeferredOperationJoinKHR(VkDevice device, VkDeferredOperationKHR operation) {
    BeforeDirect();
    return original.vkDeferredOperationJoinKHR(device, operation);
}
static VKAPI_ATTR VkResult VKAPI_CALL Wrapped_vkGetPipelineExecutablePropertiesKHR(VkDevice                        device, const VkPipelineInfoKHR*        pPipelineInfo, uint32_t* pExecutableCount, VkPipelineExecutablePropertiesKHR* pProperties) {
    BeforeDirect();
    return original.vkGetPipelineExecutablePropertiesKHR(device, pPipelineInfo, pExecutableCount, pProperties);
}
static VKAPI_ATTR VkResult VKAPI_CALL Wrapped_vkGetPipelineExecutableStatisticsKHR(VkDevice                        device, const VkPipelineExecutableInfoKHR*  pExecutableInfo, uint32_t* pStatisticCount, VkPipelineExecutableStatisticKHR* pStatistics) {
    BeforeDirect();
    return original.vkGetPipelineExecutableStatisticsKHR(device, pExecutableInfo, pStatisticCount, pStatistics);
}
static VKAPI_ATTR VkResult VKAPI_CALL Wrapped_vkGetPipelineExecutableInternalRepresentationsKHR(VkDevice                        device, const VkPipelineExecutableInfoKHR*  pExecutableInfo, uint32_t* pInternalRepresentationCount, VkPipelineExecutableInternalRepresentationKHR* pInternalRepresentations) {
    BeforeDirect();
    return original.vkGetPipelineExecutableInternalRepresentationsKHR(device, pExecutableInfo, pInternalRepresentationCount, pInternalRepresentations);
}
static VKAPI_ATTR VkResult VKAPI_CALL Wrapped_vkCopyMemoryToImageEXT(VkDevice device, const VkCopyMemoryToImageInfo*    pCopyMemoryToImageInfo) {
    BeforeDirect();
    return original.vkCopyMemoryToImageEXT(device, pCopyMemoryToImageInfo);
}
static VKAPI_ATTR VkResult VKAPI_CALL Wrapped_vkCopyImageToMemoryEXT(VkDevice device, const VkCopyImageToMemoryInfo*    pCopyImageToMemoryInfo) {
    BeforeDirect();
    return original.vkCopyImageToMemoryEXT(device, pCopyImageToMemoryInfo);
}
static VKAPI_ATTR VkResult VKAPI_CALL Wrapped_vkCopyImageToImageEXT(VkDevice device, const VkCopyImageToImageInfo*    pCopyImageToImageInfo) {
    BeforeDirect();
    return original.vkCopyImageToImageEXT(device, pCopyImageToImageInfo);
}
static VKAPI_ATTR VkResult VKAPI_CALL Wrapped_vkTransitionImageLayoutEXT(VkDevice device, uint32_t transitionCount, const VkHostImageLayoutTransitionInfo*    pTransitions) {
    BeforeDirect();
    return original.vkTransitionImageLayoutEXT(device, transitionCount, pTransitions);
}
static VKAPI_ATTR void VKAPI_CALL Wrapped_vkGetImageSubresourceLayout2EXT(VkDevice device, VkImage image, const VkImageSubresource2* pSubresource, VkSubresourceLayout2* pLayout) {
    BeforeDirect();
    return original.vkGetImageSubresourceLayout2EXT(device, image, pSubresource, pLayout);
}
static VKAPI_ATTR VkResult VKAPI_CALL Wrapped_vkMapMemory2KHR(VkDevice device, const VkMemoryMapInfo* pMemoryMapInfo, void** ppData) {
    BeforeDirect();
    return original.vkMapMemory2KHR(device, pMemoryMapInfo, ppData);
}
static VKAPI_ATTR VkResult VKAPI_CALL Wrapped_vkUnmapMemory2KHR(VkDevice device, const VkMemoryUnmapInfo* pMemoryUnmapInfo) {
    BeforeDirect();
    return original.vkUnmapMemory2KHR(device, pMemoryUnmapInfo);
}
static VKAPI_ATTR VkResult VKAPI_CALL Wrapped_vkReleaseSwapchainImagesEXT(VkDevice device, const VkReleaseSwapchainImagesInfoKHR* pReleaseInfo) {
    BeforeDirect();
    return original.vkReleaseSwapchainImagesEXT(device, pReleaseInfo);
}
static VKAPI_ATTR void VKAPI_CALL Wrapped_vkGetGeneratedCommandsMemoryRequirementsNV(VkDevice device, const VkGeneratedCommandsMemoryRequirementsInfoNV* pInfo, VkMemoryRequirements2* pMemoryRequirements) {
    BeforeDirect();
    return original.vkGetGeneratedCommandsMemoryRequirementsNV(device, pInfo, pMemoryRequirements);
}
static VKAPI_ATTR void VKAPI_CALL Wrapped_vkCmdPreprocessGeneratedCommandsNV(VkCommandBuffer commandBuffer, const VkGeneratedCommandsInfoNV* pGeneratedCommandsInfo) {
    if (commandBuffer == Placeholder() && t_passive) [[unlikely]] { FailPassiveSegment(); return; }
    if (commandBuffer == Marker()) [[unlikely]] { FailApart(); return; }
    BeforeDirect();
    return original.vkCmdPreprocessGeneratedCommandsNV(commandBuffer, pGeneratedCommandsInfo);
}
static VKAPI_ATTR void VKAPI_CALL Wrapped_vkCmdExecuteGeneratedCommandsNV(VkCommandBuffer commandBuffer, VkBool32 isPreprocessed, const VkGeneratedCommandsInfoNV* pGeneratedCommandsInfo) {
    if (commandBuffer == Placeholder() && t_passive) [[unlikely]] { FailPassiveSegment(); return; }
    if (commandBuffer == Marker()) [[unlikely]] { FailApart(); return; }
    BeforeDirect();
    return original.vkCmdExecuteGeneratedCommandsNV(commandBuffer, isPreprocessed, pGeneratedCommandsInfo);
}
static VKAPI_ATTR void VKAPI_CALL Wrapped_vkCmdBindPipelineShaderGroupNV(VkCommandBuffer commandBuffer, VkPipelineBindPoint pipelineBindPoint, VkPipeline pipeline, uint32_t groupIndex) {
    auto capture = [&](Writer& writer) {
        writer.Command([=] { InvalidateRawState(); original.vkCmdBindPipelineShaderGroupNV(ResolveCommand(commandBuffer), pipelineBindPoint, pipeline, groupIndex); });
    };
    if (auto* stream = RecordingStream()) {
        if (stream->Enqueue(capture)) { return; }
    } else if (auto* apart = ApartStream()) [[unlikely]] {
        apart->Enqueue(capture);
        return;
    }
    if (commandBuffer == Placeholder() && t_passive) [[unlikely]] { FailPassiveSegment(); return; }
    if (commandBuffer == Marker()) [[unlikely]] { FailApart(); return; }
    BeforeDirect();
    return original.vkCmdBindPipelineShaderGroupNV(commandBuffer, pipelineBindPoint, pipeline, groupIndex);
}
static VKAPI_ATTR VkResult VKAPI_CALL Wrapped_vkCreateIndirectCommandsLayoutNV(VkDevice device, const VkIndirectCommandsLayoutCreateInfoNV* pCreateInfo, const VkAllocationCallbacks* pAllocator, VkIndirectCommandsLayoutNV* pIndirectCommandsLayout) {
    BeforeDirect();
    return original.vkCreateIndirectCommandsLayoutNV(device, pCreateInfo, pAllocator, pIndirectCommandsLayout);
}
static VKAPI_ATTR void VKAPI_CALL Wrapped_vkDestroyIndirectCommandsLayoutNV(VkDevice device, VkIndirectCommandsLayoutNV indirectCommandsLayout, const VkAllocationCallbacks* pAllocator) {
    BeforeDirect();
    return original.vkDestroyIndirectCommandsLayoutNV(device, indirectCommandsLayout, pAllocator);
}
static VKAPI_ATTR void VKAPI_CALL Wrapped_vkCmdSetDepthBias2EXT(VkCommandBuffer commandBuffer, const VkDepthBiasInfoEXT*         pDepthBiasInfo) {
    auto capture = [&](Writer& writer) {
        auto copied_pDepthBiasInfo = writer.Copy(pDepthBiasInfo, 1);
        writer.Command([=] { InvalidateRawState(); original.vkCmdSetDepthBias2EXT(ResolveCommand(commandBuffer), copied_pDepthBiasInfo); });
    };
    if (auto* stream = RecordingStream()) {
        if (stream->Enqueue(capture)) { return; }
    } else if (auto* apart = ApartStream()) [[unlikely]] {
        apart->Enqueue(capture);
        return;
    }
    if (commandBuffer == Placeholder() && t_passive) [[unlikely]] { FailPassiveSegment(); return; }
    if (commandBuffer == Marker()) [[unlikely]] { FailApart(); return; }
    BeforeDirect();
    return original.vkCmdSetDepthBias2EXT(commandBuffer, pDepthBiasInfo);
}
static VKAPI_ATTR VkResult VKAPI_CALL Wrapped_vkAcquireDrmDisplayEXT(VkPhysicalDevice physicalDevice, int32_t drmFd, VkDisplayKHR display) {
    BeforeDirect();
    return original.vkAcquireDrmDisplayEXT(physicalDevice, drmFd, display);
}
static VKAPI_ATTR VkResult VKAPI_CALL Wrapped_vkGetDrmDisplayEXT(VkPhysicalDevice physicalDevice, int32_t drmFd, uint32_t connectorId, VkDisplayKHR* display) {
    BeforeDirect();
    return original.vkGetDrmDisplayEXT(physicalDevice, drmFd, connectorId, display);
}
static VKAPI_ATTR VkResult VKAPI_CALL Wrapped_vkCreatePrivateDataSlotEXT(VkDevice device, const VkPrivateDataSlotCreateInfo* pCreateInfo, const VkAllocationCallbacks* pAllocator, VkPrivateDataSlot* pPrivateDataSlot) {
    BeforeDirect();
    return original.vkCreatePrivateDataSlotEXT(device, pCreateInfo, pAllocator, pPrivateDataSlot);
}
static VKAPI_ATTR void VKAPI_CALL Wrapped_vkDestroyPrivateDataSlotEXT(VkDevice device, VkPrivateDataSlot privateDataSlot, const VkAllocationCallbacks* pAllocator) {
    BeforeDirect();
    return original.vkDestroyPrivateDataSlotEXT(device, privateDataSlot, pAllocator);
}
static VKAPI_ATTR VkResult VKAPI_CALL Wrapped_vkSetPrivateDataEXT(VkDevice device, VkObjectType objectType, uint64_t objectHandle, VkPrivateDataSlot privateDataSlot, uint64_t data) {
    BeforeDirect();
    return original.vkSetPrivateDataEXT(device, objectType, objectHandle, privateDataSlot, data);
}
static VKAPI_ATTR void VKAPI_CALL Wrapped_vkGetPrivateDataEXT(VkDevice device, VkObjectType objectType, uint64_t objectHandle, VkPrivateDataSlot privateDataSlot, uint64_t* pData) {
    BeforeDirect();
    return original.vkGetPrivateDataEXT(device, objectType, objectHandle, privateDataSlot, pData);
}
static VKAPI_ATTR VkResult VKAPI_CALL Wrapped_vkGetPhysicalDeviceVideoEncodeQualityLevelPropertiesKHR(VkPhysicalDevice physicalDevice, const VkPhysicalDeviceVideoEncodeQualityLevelInfoKHR* pQualityLevelInfo, VkVideoEncodeQualityLevelPropertiesKHR* pQualityLevelProperties) {
    BeforeDirect();
    return original.vkGetPhysicalDeviceVideoEncodeQualityLevelPropertiesKHR(physicalDevice, pQualityLevelInfo, pQualityLevelProperties);
}
static VKAPI_ATTR VkResult VKAPI_CALL Wrapped_vkGetEncodedVideoSessionParametersKHR(VkDevice device, const VkVideoEncodeSessionParametersGetInfoKHR* pVideoSessionParametersInfo, VkVideoEncodeSessionParametersFeedbackInfoKHR* pFeedbackInfo, size_t* pDataSize, void* pData) {
    BeforeDirect();
    return original.vkGetEncodedVideoSessionParametersKHR(device, pVideoSessionParametersInfo, pFeedbackInfo, pDataSize, pData);
}
static VKAPI_ATTR void VKAPI_CALL Wrapped_vkCmdEncodeVideoKHR(VkCommandBuffer commandBuffer, const VkVideoEncodeInfoKHR* pEncodeInfo) {
    if (commandBuffer == Placeholder() && t_passive) [[unlikely]] { FailPassiveSegment(); return; }
    if (commandBuffer == Marker()) [[unlikely]] { FailApart(); return; }
    BeforeDirect();
    return original.vkCmdEncodeVideoKHR(commandBuffer, pEncodeInfo);
}
#if defined( VK_ENABLE_BETA_EXTENSIONS )
static VKAPI_ATTR VkResult VKAPI_CALL Wrapped_vkCreateCudaModuleNV(VkDevice device, const VkCudaModuleCreateInfoNV* pCreateInfo, const VkAllocationCallbacks* pAllocator, VkCudaModuleNV* pModule) {
    BeforeDirect();
    return original.vkCreateCudaModuleNV(device, pCreateInfo, pAllocator, pModule);
}
static VKAPI_ATTR VkResult VKAPI_CALL Wrapped_vkGetCudaModuleCacheNV(VkDevice device, VkCudaModuleNV module, size_t* pCacheSize, void* pCacheData) {
    BeforeDirect();
    return original.vkGetCudaModuleCacheNV(device, module, pCacheSize, pCacheData);
}
static VKAPI_ATTR VkResult VKAPI_CALL Wrapped_vkCreateCudaFunctionNV(VkDevice device, const VkCudaFunctionCreateInfoNV* pCreateInfo, const VkAllocationCallbacks* pAllocator, VkCudaFunctionNV* pFunction) {
    BeforeDirect();
    return original.vkCreateCudaFunctionNV(device, pCreateInfo, pAllocator, pFunction);
}
static VKAPI_ATTR void VKAPI_CALL Wrapped_vkDestroyCudaModuleNV(VkDevice device, VkCudaModuleNV module, const VkAllocationCallbacks* pAllocator) {
    BeforeDirect();
    return original.vkDestroyCudaModuleNV(device, module, pAllocator);
}
static VKAPI_ATTR void VKAPI_CALL Wrapped_vkDestroyCudaFunctionNV(VkDevice device, VkCudaFunctionNV function, const VkAllocationCallbacks* pAllocator) {
    BeforeDirect();
    return original.vkDestroyCudaFunctionNV(device, function, pAllocator);
}
static VKAPI_ATTR void VKAPI_CALL Wrapped_vkCmdCudaLaunchKernelNV(VkCommandBuffer commandBuffer, const VkCudaLaunchInfoNV* pLaunchInfo) {
    if (commandBuffer == Placeholder() && t_passive) [[unlikely]] { FailPassiveSegment(); return; }
    if (commandBuffer == Marker()) [[unlikely]] { FailApart(); return; }
    BeforeDirect();
    return original.vkCmdCudaLaunchKernelNV(commandBuffer, pLaunchInfo);
}
#else
#endif /*VK_ENABLE_BETA_EXTENSIONS*/
static VKAPI_ATTR void VKAPI_CALL Wrapped_vkCmdDispatchTileQCOM(VkCommandBuffer commandBuffer, const VkDispatchTileInfoQCOM* pDispatchTileInfo) {
    ++g_writing_calls;
    auto capture = [&](Writer& writer) {
        auto copied_pDispatchTileInfo = writer.Copy(pDispatchTileInfo, 1);
        writer.Command([=] { original.vkCmdDispatchTileQCOM(ResolveCommand(commandBuffer), copied_pDispatchTileInfo); });
    };
    if (auto* stream = RecordingStream()) {
        if (stream->Enqueue(capture)) { return; }
    } else if (auto* apart = ApartStream()) [[unlikely]] {
        apart->Enqueue(capture);
        return;
    }
    if (commandBuffer == Placeholder() && t_passive) [[unlikely]] { FailPassiveSegment(); return; }
    if (commandBuffer == Marker()) [[unlikely]] { FailApart(); return; }
    BeforeDirect();
    return original.vkCmdDispatchTileQCOM(commandBuffer, pDispatchTileInfo);
}
static VKAPI_ATTR void VKAPI_CALL Wrapped_vkCmdBeginPerTileExecutionQCOM(VkCommandBuffer commandBuffer, const VkPerTileBeginInfoQCOM* pPerTileBeginInfo) {
    auto capture = [&](Writer& writer) {
        auto copied_pPerTileBeginInfo = writer.Copy(pPerTileBeginInfo, 1);
        writer.Command([=] { original.vkCmdBeginPerTileExecutionQCOM(ResolveCommand(commandBuffer), copied_pPerTileBeginInfo); });
    };
    if (auto* stream = RecordingStream()) {
        if (stream->Enqueue(capture)) { return; }
    } else if (auto* apart = ApartStream()) [[unlikely]] {
        apart->Enqueue(capture);
        return;
    }
    if (commandBuffer == Placeholder() && t_passive) [[unlikely]] { FailPassiveSegment(); return; }
    if (commandBuffer == Marker()) [[unlikely]] { FailApart(); return; }
    BeforeDirect();
    return original.vkCmdBeginPerTileExecutionQCOM(commandBuffer, pPerTileBeginInfo);
}
static VKAPI_ATTR void VKAPI_CALL Wrapped_vkCmdEndPerTileExecutionQCOM(VkCommandBuffer commandBuffer, const VkPerTileEndInfoQCOM* pPerTileEndInfo) {
    auto capture = [&](Writer& writer) {
        auto copied_pPerTileEndInfo = writer.Copy(pPerTileEndInfo, 1);
        writer.Command([=] { original.vkCmdEndPerTileExecutionQCOM(ResolveCommand(commandBuffer), copied_pPerTileEndInfo); });
    };
    if (auto* stream = RecordingStream()) {
        if (stream->Enqueue(capture)) { return; }
    } else if (auto* apart = ApartStream()) [[unlikely]] {
        apart->Enqueue(capture);
        return;
    }
    if (commandBuffer == Placeholder() && t_passive) [[unlikely]] { FailPassiveSegment(); return; }
    if (commandBuffer == Marker()) [[unlikely]] { FailApart(); return; }
    BeforeDirect();
    return original.vkCmdEndPerTileExecutionQCOM(commandBuffer, pPerTileEndInfo);
}
#if defined( VK_USE_PLATFORM_METAL_EXT )
static VKAPI_ATTR void VKAPI_CALL Wrapped_vkExportMetalObjectsEXT(VkDevice device, VkExportMetalObjectsInfoEXT* pMetalObjectsInfo) {
    BeforeDirect();
    return original.vkExportMetalObjectsEXT(device, pMetalObjectsInfo);
}
#else
#endif /*VK_USE_PLATFORM_METAL_EXT*/
static VKAPI_ATTR void VKAPI_CALL Wrapped_vkCmdSetEvent2KHR(VkCommandBuffer                   commandBuffer, VkEvent                                             event, const VkDependencyInfo*                             pDependencyInfo) {
    auto capture = [&](Writer& writer) {
        auto copied_pDependencyInfo = writer.Copy(pDependencyInfo, 1);
        writer.Command([=] { InvalidateRawState(); original.vkCmdSetEvent2KHR(ResolveCommand(commandBuffer), event, copied_pDependencyInfo); });
    };
    if (auto* stream = RecordingStream()) {
        if (stream->Enqueue(capture)) { return; }
    } else if (auto* apart = ApartStream()) [[unlikely]] {
        apart->Enqueue(capture);
        return;
    }
    if (commandBuffer == Placeholder() && t_passive) [[unlikely]] { FailPassiveSegment(); return; }
    if (commandBuffer == Marker()) [[unlikely]] { FailApart(); return; }
    BeforeDirect();
    return original.vkCmdSetEvent2KHR(commandBuffer, event, pDependencyInfo);
}
static VKAPI_ATTR void VKAPI_CALL Wrapped_vkCmdResetEvent2KHR(VkCommandBuffer                   commandBuffer, VkEvent                                             event, VkPipelineStageFlags2               stageMask) {
    auto capture = [&](Writer& writer) {
        writer.Command([=] { original.vkCmdResetEvent2KHR(ResolveCommand(commandBuffer), event, stageMask); });
    };
    if (auto* stream = RecordingStream()) {
        if (stream->Enqueue(capture)) { return; }
    } else if (auto* apart = ApartStream()) [[unlikely]] {
        apart->Enqueue(capture);
        return;
    }
    if (commandBuffer == Placeholder() && t_passive) [[unlikely]] { FailPassiveSegment(); return; }
    if (commandBuffer == Marker()) [[unlikely]] { FailApart(); return; }
    BeforeDirect();
    return original.vkCmdResetEvent2KHR(commandBuffer, event, stageMask);
}
static VKAPI_ATTR void VKAPI_CALL Wrapped_vkCmdWaitEvents2KHR(VkCommandBuffer                   commandBuffer, uint32_t                                            eventCount, const VkEvent*                     pEvents, const VkDependencyInfo*            pDependencyInfos) {
    auto capture = [&](Writer& writer) {
        auto copied_pEvents = writer.Copy(pEvents, eventCount);
        auto copied_pDependencyInfos = writer.Copy(pDependencyInfos, eventCount);
        writer.Command([=] { original.vkCmdWaitEvents2KHR(ResolveCommand(commandBuffer), eventCount, copied_pEvents, copied_pDependencyInfos); });
    };
    if (auto* stream = RecordingStream()) {
        if (stream->Enqueue(capture)) { return; }
    } else if (auto* apart = ApartStream()) [[unlikely]] {
        apart->Enqueue(capture);
        return;
    }
    if (commandBuffer == Placeholder() && t_passive) [[unlikely]] { FailPassiveSegment(); return; }
    if (commandBuffer == Marker()) [[unlikely]] { FailApart(); return; }
    BeforeDirect();
    return original.vkCmdWaitEvents2KHR(commandBuffer, eventCount, pEvents, pDependencyInfos);
}
static VKAPI_ATTR void VKAPI_CALL Wrapped_vkCmdPipelineBarrier2KHR(VkCommandBuffer                   commandBuffer, const VkDependencyInfo*                             pDependencyInfo) {
    ++g_sync_calls;
    auto capture = [&](Writer& writer) {
        auto copied_pDependencyInfo = writer.Copy(pDependencyInfo, 1);
        writer.Command([=] { original.vkCmdPipelineBarrier2KHR(ResolveCommand(commandBuffer), copied_pDependencyInfo); });
    };
    if (auto* stream = RecordingStream()) {
        if (stream->Enqueue(capture)) { return; }
    } else if (auto* apart = ApartStream()) [[unlikely]] {
        apart->Enqueue(capture);
        return;
    }
    if (commandBuffer == Placeholder() && t_passive) [[unlikely]] { FailPassiveSegment(); return; }
    if (commandBuffer == Marker()) [[unlikely]] { FailApart(); return; }
    BeforeDirect();
    return original.vkCmdPipelineBarrier2KHR(commandBuffer, pDependencyInfo);
}
static VKAPI_ATTR void VKAPI_CALL Wrapped_vkCmdWriteTimestamp2KHR(VkCommandBuffer                   commandBuffer, VkPipelineStageFlags2               stage, VkQueryPool                                         queryPool, uint32_t                                            query) {
    ++g_sync_calls;
    auto capture = [&](Writer& writer) {
        writer.Command([=] { original.vkCmdWriteTimestamp2KHR(ResolveCommand(commandBuffer), stage, queryPool, query); });
    };
    if (auto* stream = RecordingStream()) {
        if (stream->Enqueue(capture)) { return; }
    } else if (auto* apart = ApartStream()) [[unlikely]] {
        apart->Enqueue(capture);
        return;
    }
    if (commandBuffer == Placeholder() && t_passive) [[unlikely]] { FailPassiveSegment(); return; }
    if (commandBuffer == Marker()) [[unlikely]] { FailApart(); return; }
    BeforeDirect();
    return original.vkCmdWriteTimestamp2KHR(commandBuffer, stage, queryPool, query);
}
static VKAPI_ATTR VkResult VKAPI_CALL Wrapped_vkQueueSubmit2KHR(VkQueue                           queue, uint32_t                            submitCount, const VkSubmitInfo2*              pSubmits, VkFence           fence) {
    BeforeDirect();
    return original.vkQueueSubmit2KHR(queue, submitCount, pSubmits, fence);
}
static VKAPI_ATTR void VKAPI_CALL Wrapped_vkGetDescriptorSetLayoutSizeEXT(VkDevice device, VkDescriptorSetLayout layout, VkDeviceSize* pLayoutSizeInBytes) {
    BeforeDirect();
    return original.vkGetDescriptorSetLayoutSizeEXT(device, layout, pLayoutSizeInBytes);
}
static VKAPI_ATTR void VKAPI_CALL Wrapped_vkGetDescriptorSetLayoutBindingOffsetEXT(VkDevice device, VkDescriptorSetLayout layout, uint32_t binding, VkDeviceSize* pOffset) {
    BeforeDirect();
    return original.vkGetDescriptorSetLayoutBindingOffsetEXT(device, layout, binding, pOffset);
}
static VKAPI_ATTR void VKAPI_CALL Wrapped_vkGetDescriptorEXT(VkDevice device, const VkDescriptorGetInfoEXT* pDescriptorInfo, size_t dataSize, void* pDescriptor) {
    BeforeDirect();
    return original.vkGetDescriptorEXT(device, pDescriptorInfo, dataSize, pDescriptor);
}
static VKAPI_ATTR void VKAPI_CALL Wrapped_vkCmdBindDescriptorBuffersEXT(VkCommandBuffer commandBuffer, uint32_t bufferCount, const VkDescriptorBufferBindingInfoEXT* pBindingInfos) {
    auto capture = [&](Writer& writer) {
        auto copied_pBindingInfos = writer.Copy(pBindingInfos, bufferCount);
        writer.Command([=] { original.vkCmdBindDescriptorBuffersEXT(ResolveCommand(commandBuffer), bufferCount, copied_pBindingInfos); });
    };
    if (auto* stream = RecordingStream()) {
        if (stream->Enqueue(capture)) { return; }
    } else if (auto* apart = ApartStream()) [[unlikely]] {
        apart->Enqueue(capture);
        return;
    }
    if (commandBuffer == Placeholder() && t_passive) [[unlikely]] { FailPassiveSegment(); return; }
    if (commandBuffer == Marker()) [[unlikely]] { FailApart(); return; }
    BeforeDirect();
    return original.vkCmdBindDescriptorBuffersEXT(commandBuffer, bufferCount, pBindingInfos);
}
static VKAPI_ATTR void VKAPI_CALL Wrapped_vkCmdSetDescriptorBufferOffsetsEXT(VkCommandBuffer commandBuffer, VkPipelineBindPoint pipelineBindPoint, VkPipelineLayout layout, uint32_t firstSet, uint32_t setCount, const uint32_t* pBufferIndices, const VkDeviceSize* pOffsets) {
    auto capture = [&](Writer& writer) {
        auto copied_pBufferIndices = writer.Copy(pBufferIndices, setCount);
        auto copied_pOffsets = writer.Copy(pOffsets, setCount);
        writer.Command([=] { InvalidateRawState(); original.vkCmdSetDescriptorBufferOffsetsEXT(ResolveCommand(commandBuffer), pipelineBindPoint, layout, firstSet, setCount, copied_pBufferIndices, copied_pOffsets); });
    };
    if (auto* stream = RecordingStream()) {
        if (stream->Enqueue(capture)) { return; }
    } else if (auto* apart = ApartStream()) [[unlikely]] {
        apart->Enqueue(capture);
        return;
    }
    if (commandBuffer == Placeholder() && t_passive) [[unlikely]] { FailPassiveSegment(); return; }
    if (commandBuffer == Marker()) [[unlikely]] { FailApart(); return; }
    BeforeDirect();
    return original.vkCmdSetDescriptorBufferOffsetsEXT(commandBuffer, pipelineBindPoint, layout, firstSet, setCount, pBufferIndices, pOffsets);
}
static VKAPI_ATTR void VKAPI_CALL Wrapped_vkCmdBindDescriptorBufferEmbeddedSamplersEXT(VkCommandBuffer commandBuffer, VkPipelineBindPoint pipelineBindPoint, VkPipelineLayout layout, uint32_t set) {
    auto capture = [&](Writer& writer) {
        writer.Command([=] { original.vkCmdBindDescriptorBufferEmbeddedSamplersEXT(ResolveCommand(commandBuffer), pipelineBindPoint, layout, set); });
    };
    if (auto* stream = RecordingStream()) {
        if (stream->Enqueue(capture)) { return; }
    } else if (auto* apart = ApartStream()) [[unlikely]] {
        apart->Enqueue(capture);
        return;
    }
    if (commandBuffer == Placeholder() && t_passive) [[unlikely]] { FailPassiveSegment(); return; }
    if (commandBuffer == Marker()) [[unlikely]] { FailApart(); return; }
    BeforeDirect();
    return original.vkCmdBindDescriptorBufferEmbeddedSamplersEXT(commandBuffer, pipelineBindPoint, layout, set);
}
static VKAPI_ATTR VkResult VKAPI_CALL Wrapped_vkGetBufferOpaqueCaptureDescriptorDataEXT(VkDevice device, const VkBufferCaptureDescriptorDataInfoEXT* pInfo, void* pData) {
    BeforeDirect();
    return original.vkGetBufferOpaqueCaptureDescriptorDataEXT(device, pInfo, pData);
}
static VKAPI_ATTR VkResult VKAPI_CALL Wrapped_vkGetImageOpaqueCaptureDescriptorDataEXT(VkDevice device, const VkImageCaptureDescriptorDataInfoEXT* pInfo, void* pData) {
    BeforeDirect();
    return original.vkGetImageOpaqueCaptureDescriptorDataEXT(device, pInfo, pData);
}
static VKAPI_ATTR VkResult VKAPI_CALL Wrapped_vkGetImageViewOpaqueCaptureDescriptorDataEXT(VkDevice device, const VkImageViewCaptureDescriptorDataInfoEXT* pInfo, void* pData) {
    BeforeDirect();
    return original.vkGetImageViewOpaqueCaptureDescriptorDataEXT(device, pInfo, pData);
}
static VKAPI_ATTR VkResult VKAPI_CALL Wrapped_vkGetSamplerOpaqueCaptureDescriptorDataEXT(VkDevice device, const VkSamplerCaptureDescriptorDataInfoEXT* pInfo, void* pData) {
    BeforeDirect();
    return original.vkGetSamplerOpaqueCaptureDescriptorDataEXT(device, pInfo, pData);
}
static VKAPI_ATTR VkResult VKAPI_CALL Wrapped_vkGetAccelerationStructureOpaqueCaptureDescriptorDataEXT(VkDevice device, const VkAccelerationStructureCaptureDescriptorDataInfoEXT* pInfo, void* pData) {
    BeforeDirect();
    return original.vkGetAccelerationStructureOpaqueCaptureDescriptorDataEXT(device, pInfo, pData);
}
static VKAPI_ATTR void VKAPI_CALL Wrapped_vkCmdSetFragmentShadingRateEnumNV(VkCommandBuffer           commandBuffer, VkFragmentShadingRateNV                     shadingRate, const VkFragmentShadingRateCombinerOpKHR    combinerOps[2]) {
    auto capture = [&](Writer& writer) {
        auto copied_combinerOps = writer.Copy(combinerOps, 2);
        writer.Command([=] { InvalidateRawState(); original.vkCmdSetFragmentShadingRateEnumNV(ResolveCommand(commandBuffer), shadingRate, copied_combinerOps); });
    };
    if (auto* stream = RecordingStream()) {
        if (stream->Enqueue(capture)) { return; }
    } else if (auto* apart = ApartStream()) [[unlikely]] {
        apart->Enqueue(capture);
        return;
    }
    if (commandBuffer == Placeholder() && t_passive) [[unlikely]] { FailPassiveSegment(); return; }
    if (commandBuffer == Marker()) [[unlikely]] { FailApart(); return; }
    BeforeDirect();
    return original.vkCmdSetFragmentShadingRateEnumNV(commandBuffer, shadingRate, combinerOps);
}
static VKAPI_ATTR void VKAPI_CALL Wrapped_vkCmdDrawMeshTasksEXT(VkCommandBuffer commandBuffer, uint32_t groupCountX, uint32_t groupCountY, uint32_t groupCountZ) {
    ++g_writing_calls;
    auto capture = [&](Writer& writer) {
        writer.Command([=] { original.vkCmdDrawMeshTasksEXT(ResolveCommand(commandBuffer), groupCountX, groupCountY, groupCountZ); });
    };
    if (auto* stream = RecordingStream()) {
        if (stream->Enqueue(capture)) { return; }
    } else if (auto* apart = ApartStream()) [[unlikely]] {
        apart->Enqueue(capture);
        return;
    }
    if (commandBuffer == Placeholder() && t_passive) [[unlikely]] { FailPassiveSegment(); return; }
    if (commandBuffer == Marker()) [[unlikely]] { FailApart(); return; }
    BeforeDirect();
    return original.vkCmdDrawMeshTasksEXT(commandBuffer, groupCountX, groupCountY, groupCountZ);
}
static VKAPI_ATTR void VKAPI_CALL Wrapped_vkCmdDrawMeshTasksIndirectEXT(VkCommandBuffer commandBuffer, VkBuffer buffer, VkDeviceSize offset, uint32_t drawCount, uint32_t stride) {
    ++g_writing_calls;
    auto capture = [&](Writer& writer) {
        writer.Command([=] { original.vkCmdDrawMeshTasksIndirectEXT(ResolveCommand(commandBuffer), buffer, offset, drawCount, stride); });
    };
    if (auto* stream = RecordingStream()) {
        if (stream->Enqueue(capture)) { return; }
    } else if (auto* apart = ApartStream()) [[unlikely]] {
        apart->Enqueue(capture);
        return;
    }
    if (commandBuffer == Placeholder() && t_passive) [[unlikely]] { FailPassiveSegment(); return; }
    if (commandBuffer == Marker()) [[unlikely]] { FailApart(); return; }
    BeforeDirect();
    return original.vkCmdDrawMeshTasksIndirectEXT(commandBuffer, buffer, offset, drawCount, stride);
}
static VKAPI_ATTR void VKAPI_CALL Wrapped_vkCmdDrawMeshTasksIndirectCountEXT(VkCommandBuffer commandBuffer, VkBuffer buffer, VkDeviceSize offset, VkBuffer countBuffer, VkDeviceSize countBufferOffset, uint32_t maxDrawCount, uint32_t stride) {
    ++g_writing_calls;
    auto capture = [&](Writer& writer) {
        writer.Command([=] { original.vkCmdDrawMeshTasksIndirectCountEXT(ResolveCommand(commandBuffer), buffer, offset, countBuffer, countBufferOffset, maxDrawCount, stride); });
    };
    if (auto* stream = RecordingStream()) {
        if (stream->Enqueue(capture)) { return; }
    } else if (auto* apart = ApartStream()) [[unlikely]] {
        apart->Enqueue(capture);
        return;
    }
    if (commandBuffer == Placeholder() && t_passive) [[unlikely]] { FailPassiveSegment(); return; }
    if (commandBuffer == Marker()) [[unlikely]] { FailApart(); return; }
    BeforeDirect();
    return original.vkCmdDrawMeshTasksIndirectCountEXT(commandBuffer, buffer, offset, countBuffer, countBufferOffset, maxDrawCount, stride);
}
static VKAPI_ATTR void VKAPI_CALL Wrapped_vkCmdCopyBuffer2KHR(VkCommandBuffer commandBuffer, const VkCopyBufferInfo2* pCopyBufferInfo) {
    ++g_writing_calls;
    if (commandBuffer == Placeholder() && t_passive) [[unlikely]] { FailPassiveSegment(); return; }
    if (commandBuffer == Marker()) [[unlikely]] { FailApart(); return; }
    BeforeDirect();
    return original.vkCmdCopyBuffer2KHR(commandBuffer, pCopyBufferInfo);
}
static VKAPI_ATTR void VKAPI_CALL Wrapped_vkCmdCopyImage2KHR(VkCommandBuffer commandBuffer, const VkCopyImageInfo2* pCopyImageInfo) {
    ++g_writing_calls;
    if (commandBuffer == Placeholder() && t_passive) [[unlikely]] { FailPassiveSegment(); return; }
    if (commandBuffer == Marker()) [[unlikely]] { FailApart(); return; }
    BeforeDirect();
    return original.vkCmdCopyImage2KHR(commandBuffer, pCopyImageInfo);
}
static VKAPI_ATTR void VKAPI_CALL Wrapped_vkCmdCopyBufferToImage2KHR(VkCommandBuffer commandBuffer, const VkCopyBufferToImageInfo2* pCopyBufferToImageInfo) {
    ++g_writing_calls;
    if (commandBuffer == Placeholder() && t_passive) [[unlikely]] { FailPassiveSegment(); return; }
    if (commandBuffer == Marker()) [[unlikely]] { FailApart(); return; }
    BeforeDirect();
    return original.vkCmdCopyBufferToImage2KHR(commandBuffer, pCopyBufferToImageInfo);
}
static VKAPI_ATTR void VKAPI_CALL Wrapped_vkCmdCopyImageToBuffer2KHR(VkCommandBuffer commandBuffer, const VkCopyImageToBufferInfo2* pCopyImageToBufferInfo) {
    ++g_writing_calls;
    if (commandBuffer == Placeholder() && t_passive) [[unlikely]] { FailPassiveSegment(); return; }
    if (commandBuffer == Marker()) [[unlikely]] { FailApart(); return; }
    BeforeDirect();
    return original.vkCmdCopyImageToBuffer2KHR(commandBuffer, pCopyImageToBufferInfo);
}
static VKAPI_ATTR void VKAPI_CALL Wrapped_vkCmdBlitImage2KHR(VkCommandBuffer commandBuffer, const VkBlitImageInfo2* pBlitImageInfo) {
    ++g_writing_calls;
    if (commandBuffer == Placeholder() && t_passive) [[unlikely]] { FailPassiveSegment(); return; }
    if (commandBuffer == Marker()) [[unlikely]] { FailApart(); return; }
    BeforeDirect();
    return original.vkCmdBlitImage2KHR(commandBuffer, pBlitImageInfo);
}
static VKAPI_ATTR void VKAPI_CALL Wrapped_vkCmdResolveImage2KHR(VkCommandBuffer commandBuffer, const VkResolveImageInfo2* pResolveImageInfo) {
    ++g_writing_calls;
    if (commandBuffer == Placeholder() && t_passive) [[unlikely]] { FailPassiveSegment(); return; }
    if (commandBuffer == Marker()) [[unlikely]] { FailApart(); return; }
    BeforeDirect();
    return original.vkCmdResolveImage2KHR(commandBuffer, pResolveImageInfo);
}
static VKAPI_ATTR VkResult VKAPI_CALL Wrapped_vkGetDeviceFaultInfoEXT(VkDevice device, VkDeviceFaultCountsEXT* pFaultCounts, VkDeviceFaultInfoEXT* pFaultInfo) {
    BeforeDirect();
    return original.vkGetDeviceFaultInfoEXT(device, pFaultCounts, pFaultInfo);
}
#if defined( VK_USE_PLATFORM_WIN32_KHR )
static VKAPI_ATTR VkResult VKAPI_CALL Wrapped_vkAcquireWinrtDisplayNV(VkPhysicalDevice physicalDevice, VkDisplayKHR display) {
    BeforeDirect();
    return original.vkAcquireWinrtDisplayNV(physicalDevice, display);
}
static VKAPI_ATTR VkResult VKAPI_CALL Wrapped_vkGetWinrtDisplayNV(VkPhysicalDevice physicalDevice, uint32_t deviceRelativeId, VkDisplayKHR* pDisplay) {
    BeforeDirect();
    return original.vkGetWinrtDisplayNV(physicalDevice, deviceRelativeId, pDisplay);
}
#else
#endif /*VK_USE_PLATFORM_WIN32_KHR*/
#if defined( VK_USE_PLATFORM_DIRECTFB_EXT )
static VKAPI_ATTR VkResult VKAPI_CALL Wrapped_vkCreateDirectFBSurfaceEXT(VkInstance instance, const VkDirectFBSurfaceCreateInfoEXT* pCreateInfo, const VkAllocationCallbacks* pAllocator, VkSurfaceKHR* pSurface) {
    BeforeDirect();
    return original.vkCreateDirectFBSurfaceEXT(instance, pCreateInfo, pAllocator, pSurface);
}
static VKAPI_ATTR VkBool32 VKAPI_CALL Wrapped_vkGetPhysicalDeviceDirectFBPresentationSupportEXT(VkPhysicalDevice physicalDevice, uint32_t queueFamilyIndex, IDirectFB* dfb) {
    BeforeDirect();
    return original.vkGetPhysicalDeviceDirectFBPresentationSupportEXT(physicalDevice, queueFamilyIndex, dfb);
}
#else
#endif /*VK_USE_PLATFORM_DIRECTFB_EXT*/
static VKAPI_ATTR void VKAPI_CALL Wrapped_vkCmdSetVertexInputEXT(VkCommandBuffer commandBuffer, uint32_t vertexBindingDescriptionCount, const VkVertexInputBindingDescription2EXT* pVertexBindingDescriptions, uint32_t vertexAttributeDescriptionCount, const VkVertexInputAttributeDescription2EXT* pVertexAttributeDescriptions) {
    auto capture = [&](Writer& writer) {
        auto copied_pVertexBindingDescriptions = writer.Copy(pVertexBindingDescriptions, vertexBindingDescriptionCount);
        auto copied_pVertexAttributeDescriptions = writer.Copy(pVertexAttributeDescriptions, vertexAttributeDescriptionCount);
        writer.Command([=] { InvalidateRawState(); original.vkCmdSetVertexInputEXT(ResolveCommand(commandBuffer), vertexBindingDescriptionCount, copied_pVertexBindingDescriptions, vertexAttributeDescriptionCount, copied_pVertexAttributeDescriptions); });
    };
    if (auto* stream = RecordingStream()) {
        if (stream->Enqueue(capture)) { return; }
    } else if (auto* apart = ApartStream()) [[unlikely]] {
        apart->Enqueue(capture);
        return;
    }
    if (commandBuffer == Placeholder() && t_passive) [[unlikely]] { FailPassiveSegment(); return; }
    if (commandBuffer == Marker()) [[unlikely]] { FailApart(); return; }
    BeforeDirect();
    return original.vkCmdSetVertexInputEXT(commandBuffer, vertexBindingDescriptionCount, pVertexBindingDescriptions, vertexAttributeDescriptionCount, pVertexAttributeDescriptions);
}
#if defined( VK_USE_PLATFORM_FUCHSIA )
static VKAPI_ATTR VkResult VKAPI_CALL Wrapped_vkGetMemoryZirconHandleFUCHSIA(VkDevice device, const VkMemoryGetZirconHandleInfoFUCHSIA* pGetZirconHandleInfo, zx_handle_t* pZirconHandle) {
    BeforeDirect();
    return original.vkGetMemoryZirconHandleFUCHSIA(device, pGetZirconHandleInfo, pZirconHandle);
}
static VKAPI_ATTR VkResult VKAPI_CALL Wrapped_vkGetMemoryZirconHandlePropertiesFUCHSIA(VkDevice device, VkExternalMemoryHandleTypeFlagBits handleType, zx_handle_t zirconHandle, VkMemoryZirconHandlePropertiesFUCHSIA* pMemoryZirconHandleProperties) {
    BeforeDirect();
    return original.vkGetMemoryZirconHandlePropertiesFUCHSIA(device, handleType, zirconHandle, pMemoryZirconHandleProperties);
}
#else
#endif /*VK_USE_PLATFORM_FUCHSIA*/
#if defined( VK_USE_PLATFORM_FUCHSIA )
static VKAPI_ATTR VkResult VKAPI_CALL Wrapped_vkImportSemaphoreZirconHandleFUCHSIA(VkDevice device, const VkImportSemaphoreZirconHandleInfoFUCHSIA* pImportSemaphoreZirconHandleInfo) {
    BeforeDirect();
    return original.vkImportSemaphoreZirconHandleFUCHSIA(device, pImportSemaphoreZirconHandleInfo);
}
static VKAPI_ATTR VkResult VKAPI_CALL Wrapped_vkGetSemaphoreZirconHandleFUCHSIA(VkDevice device, const VkSemaphoreGetZirconHandleInfoFUCHSIA* pGetZirconHandleInfo, zx_handle_t* pZirconHandle) {
    BeforeDirect();
    return original.vkGetSemaphoreZirconHandleFUCHSIA(device, pGetZirconHandleInfo, pZirconHandle);
}
#else
#endif /*VK_USE_PLATFORM_FUCHSIA*/
#if defined( VK_USE_PLATFORM_FUCHSIA )
static VKAPI_ATTR VkResult VKAPI_CALL Wrapped_vkCreateBufferCollectionFUCHSIA(VkDevice device, const VkBufferCollectionCreateInfoFUCHSIA* pCreateInfo, const VkAllocationCallbacks* pAllocator, VkBufferCollectionFUCHSIA* pCollection) {
    BeforeDirect();
    return original.vkCreateBufferCollectionFUCHSIA(device, pCreateInfo, pAllocator, pCollection);
}
static VKAPI_ATTR VkResult VKAPI_CALL Wrapped_vkSetBufferCollectionImageConstraintsFUCHSIA(VkDevice device, VkBufferCollectionFUCHSIA collection, const VkImageConstraintsInfoFUCHSIA* pImageConstraintsInfo) {
    BeforeDirect();
    return original.vkSetBufferCollectionImageConstraintsFUCHSIA(device, collection, pImageConstraintsInfo);
}
static VKAPI_ATTR VkResult VKAPI_CALL Wrapped_vkSetBufferCollectionBufferConstraintsFUCHSIA(VkDevice device, VkBufferCollectionFUCHSIA collection, const VkBufferConstraintsInfoFUCHSIA* pBufferConstraintsInfo) {
    BeforeDirect();
    return original.vkSetBufferCollectionBufferConstraintsFUCHSIA(device, collection, pBufferConstraintsInfo);
}
static VKAPI_ATTR void VKAPI_CALL Wrapped_vkDestroyBufferCollectionFUCHSIA(VkDevice device, VkBufferCollectionFUCHSIA collection, const VkAllocationCallbacks* pAllocator) {
    BeforeDirect();
    return original.vkDestroyBufferCollectionFUCHSIA(device, collection, pAllocator);
}
static VKAPI_ATTR VkResult VKAPI_CALL Wrapped_vkGetBufferCollectionPropertiesFUCHSIA(VkDevice device, VkBufferCollectionFUCHSIA collection, VkBufferCollectionPropertiesFUCHSIA* pProperties) {
    BeforeDirect();
    return original.vkGetBufferCollectionPropertiesFUCHSIA(device, collection, pProperties);
}
#else
#endif /*VK_USE_PLATFORM_FUCHSIA*/
static VKAPI_ATTR VkResult VKAPI_CALL Wrapped_vkGetDeviceSubpassShadingMaxWorkgroupSizeHUAWEI(VkDevice device, VkRenderPass renderpass, VkExtent2D* pMaxWorkgroupSize) {
    BeforeDirect();
    return original.vkGetDeviceSubpassShadingMaxWorkgroupSizeHUAWEI(device, renderpass, pMaxWorkgroupSize);
}
static VKAPI_ATTR void VKAPI_CALL Wrapped_vkCmdSubpassShadingHUAWEI(VkCommandBuffer commandBuffer) {
    auto capture = [&](Writer& writer) {
        writer.Command([=] { original.vkCmdSubpassShadingHUAWEI(ResolveCommand(commandBuffer)); });
    };
    if (auto* stream = RecordingStream()) {
        if (stream->Enqueue(capture)) { return; }
    } else if (auto* apart = ApartStream()) [[unlikely]] {
        apart->Enqueue(capture);
        return;
    }
    if (commandBuffer == Placeholder() && t_passive) [[unlikely]] { FailPassiveSegment(); return; }
    if (commandBuffer == Marker()) [[unlikely]] { FailApart(); return; }
    BeforeDirect();
    return original.vkCmdSubpassShadingHUAWEI(commandBuffer);
}
static VKAPI_ATTR void VKAPI_CALL Wrapped_vkCmdBindInvocationMaskHUAWEI(VkCommandBuffer commandBuffer, VkImageView imageView, VkImageLayout imageLayout) {
    auto capture = [&](Writer& writer) {
        writer.Command([=] { original.vkCmdBindInvocationMaskHUAWEI(ResolveCommand(commandBuffer), imageView, imageLayout); });
    };
    if (auto* stream = RecordingStream()) {
        if (stream->Enqueue(capture)) { return; }
    } else if (auto* apart = ApartStream()) [[unlikely]] {
        apart->Enqueue(capture);
        return;
    }
    if (commandBuffer == Placeholder() && t_passive) [[unlikely]] { FailPassiveSegment(); return; }
    if (commandBuffer == Marker()) [[unlikely]] { FailApart(); return; }
    BeforeDirect();
    return original.vkCmdBindInvocationMaskHUAWEI(commandBuffer, imageView, imageLayout);
}
static VKAPI_ATTR VkResult VKAPI_CALL Wrapped_vkGetMemoryRemoteAddressNV(VkDevice device, const VkMemoryGetRemoteAddressInfoNV* pMemoryGetRemoteAddressInfo, VkRemoteAddressNV* pAddress) {
    BeforeDirect();
    return original.vkGetMemoryRemoteAddressNV(device, pMemoryGetRemoteAddressInfo, pAddress);
}
static VKAPI_ATTR VkResult VKAPI_CALL Wrapped_vkGetPipelinePropertiesEXT(VkDevice device, const VkPipelineInfoEXT* pPipelineInfo, VkBaseOutStructure* pPipelineProperties) {
    BeforeDirect();
    return original.vkGetPipelinePropertiesEXT(device, pPipelineInfo, pPipelineProperties);
}
static VKAPI_ATTR void VKAPI_CALL Wrapped_vkCmdSetPatchControlPointsEXT(VkCommandBuffer commandBuffer, uint32_t patchControlPoints) {
    auto capture = [&](Writer& writer) {
        writer.Command([=] { InvalidateRawState(); original.vkCmdSetPatchControlPointsEXT(ResolveCommand(commandBuffer), patchControlPoints); });
    };
    if (auto* stream = RecordingStream()) {
        if (stream->Enqueue(capture)) { return; }
    } else if (auto* apart = ApartStream()) [[unlikely]] {
        apart->Enqueue(capture);
        return;
    }
    if (commandBuffer == Placeholder() && t_passive) [[unlikely]] { FailPassiveSegment(); return; }
    if (commandBuffer == Marker()) [[unlikely]] { FailApart(); return; }
    BeforeDirect();
    return original.vkCmdSetPatchControlPointsEXT(commandBuffer, patchControlPoints);
}
static VKAPI_ATTR void VKAPI_CALL Wrapped_vkCmdSetRasterizerDiscardEnableEXT(VkCommandBuffer commandBuffer, VkBool32 rasterizerDiscardEnable) {
    auto capture = [&](Writer& writer) {
        writer.Command([=] { InvalidateRawState(); original.vkCmdSetRasterizerDiscardEnableEXT(ResolveCommand(commandBuffer), rasterizerDiscardEnable); });
    };
    if (auto* stream = RecordingStream()) {
        if (stream->Enqueue(capture)) { return; }
    } else if (auto* apart = ApartStream()) [[unlikely]] {
        apart->Enqueue(capture);
        return;
    }
    if (commandBuffer == Placeholder() && t_passive) [[unlikely]] { FailPassiveSegment(); return; }
    if (commandBuffer == Marker()) [[unlikely]] { FailApart(); return; }
    BeforeDirect();
    return original.vkCmdSetRasterizerDiscardEnableEXT(commandBuffer, rasterizerDiscardEnable);
}
static VKAPI_ATTR void VKAPI_CALL Wrapped_vkCmdSetDepthBiasEnableEXT(VkCommandBuffer commandBuffer, VkBool32 depthBiasEnable) {
    auto capture = [&](Writer& writer) {
        writer.Command([=] { InvalidateRawState(); original.vkCmdSetDepthBiasEnableEXT(ResolveCommand(commandBuffer), depthBiasEnable); });
    };
    if (auto* stream = RecordingStream()) {
        if (stream->Enqueue(capture)) { return; }
    } else if (auto* apart = ApartStream()) [[unlikely]] {
        apart->Enqueue(capture);
        return;
    }
    if (commandBuffer == Placeholder() && t_passive) [[unlikely]] { FailPassiveSegment(); return; }
    if (commandBuffer == Marker()) [[unlikely]] { FailApart(); return; }
    BeforeDirect();
    return original.vkCmdSetDepthBiasEnableEXT(commandBuffer, depthBiasEnable);
}
static VKAPI_ATTR void VKAPI_CALL Wrapped_vkCmdSetLogicOpEXT(VkCommandBuffer commandBuffer, VkLogicOp logicOp) {
    auto capture = [&](Writer& writer) {
        writer.Command([=] { InvalidateRawState(); original.vkCmdSetLogicOpEXT(ResolveCommand(commandBuffer), logicOp); });
    };
    if (auto* stream = RecordingStream()) {
        if (stream->Enqueue(capture)) { return; }
    } else if (auto* apart = ApartStream()) [[unlikely]] {
        apart->Enqueue(capture);
        return;
    }
    if (commandBuffer == Placeholder() && t_passive) [[unlikely]] { FailPassiveSegment(); return; }
    if (commandBuffer == Marker()) [[unlikely]] { FailApart(); return; }
    BeforeDirect();
    return original.vkCmdSetLogicOpEXT(commandBuffer, logicOp);
}
static VKAPI_ATTR void VKAPI_CALL Wrapped_vkCmdSetPrimitiveRestartEnableEXT(VkCommandBuffer commandBuffer, VkBool32 primitiveRestartEnable) {
    auto capture = [&](Writer& writer) {
        writer.Command([=] { InvalidateRawState(); original.vkCmdSetPrimitiveRestartEnableEXT(ResolveCommand(commandBuffer), primitiveRestartEnable); });
    };
    if (auto* stream = RecordingStream()) {
        if (stream->Enqueue(capture)) { return; }
    } else if (auto* apart = ApartStream()) [[unlikely]] {
        apart->Enqueue(capture);
        return;
    }
    if (commandBuffer == Placeholder() && t_passive) [[unlikely]] { FailPassiveSegment(); return; }
    if (commandBuffer == Marker()) [[unlikely]] { FailApart(); return; }
    BeforeDirect();
    return original.vkCmdSetPrimitiveRestartEnableEXT(commandBuffer, primitiveRestartEnable);
}
#if defined( VK_USE_PLATFORM_SCREEN_QNX )
static VKAPI_ATTR VkResult VKAPI_CALL Wrapped_vkCreateScreenSurfaceQNX(VkInstance instance, const VkScreenSurfaceCreateInfoQNX* pCreateInfo, const VkAllocationCallbacks* pAllocator, VkSurfaceKHR* pSurface) {
    BeforeDirect();
    return original.vkCreateScreenSurfaceQNX(instance, pCreateInfo, pAllocator, pSurface);
}
static VKAPI_ATTR VkBool32 VKAPI_CALL Wrapped_vkGetPhysicalDeviceScreenPresentationSupportQNX(VkPhysicalDevice physicalDevice, uint32_t queueFamilyIndex, struct _screen_window* window) {
    BeforeDirect();
    return original.vkGetPhysicalDeviceScreenPresentationSupportQNX(physicalDevice, queueFamilyIndex, window);
}
#else
#endif /*VK_USE_PLATFORM_SCREEN_QNX*/
static VKAPI_ATTR void VKAPI_CALL Wrapped_vkCmdSetColorWriteEnableEXT(VkCommandBuffer       commandBuffer, uint32_t                                attachmentCount, const VkBool32*   pColorWriteEnables) {
    auto capture = [&](Writer& writer) {
        auto copied_pColorWriteEnables = writer.Copy(pColorWriteEnables, attachmentCount);
        writer.Command([=] { InvalidateRawState(); original.vkCmdSetColorWriteEnableEXT(ResolveCommand(commandBuffer), attachmentCount, copied_pColorWriteEnables); });
    };
    if (auto* stream = RecordingStream()) {
        if (stream->Enqueue(capture)) { return; }
    } else if (auto* apart = ApartStream()) [[unlikely]] {
        apart->Enqueue(capture);
        return;
    }
    if (commandBuffer == Placeholder() && t_passive) [[unlikely]] { FailPassiveSegment(); return; }
    if (commandBuffer == Marker()) [[unlikely]] { FailApart(); return; }
    BeforeDirect();
    return original.vkCmdSetColorWriteEnableEXT(commandBuffer, attachmentCount, pColorWriteEnables);
}
static VKAPI_ATTR void VKAPI_CALL Wrapped_vkCmdTraceRaysIndirect2KHR(VkCommandBuffer commandBuffer, VkDeviceAddress indirectDeviceAddress) {
    auto capture = [&](Writer& writer) {
        writer.Command([=] { original.vkCmdTraceRaysIndirect2KHR(ResolveCommand(commandBuffer), indirectDeviceAddress); });
    };
    if (auto* stream = RecordingStream()) {
        if (stream->Enqueue(capture)) { return; }
    } else if (auto* apart = ApartStream()) [[unlikely]] {
        apart->Enqueue(capture);
        return;
    }
    if (commandBuffer == Placeholder() && t_passive) [[unlikely]] { FailPassiveSegment(); return; }
    if (commandBuffer == Marker()) [[unlikely]] { FailApart(); return; }
    BeforeDirect();
    return original.vkCmdTraceRaysIndirect2KHR(commandBuffer, indirectDeviceAddress);
}
static VKAPI_ATTR void VKAPI_CALL Wrapped_vkCmdDrawMultiEXT(VkCommandBuffer commandBuffer, uint32_t drawCount, const VkMultiDrawInfoEXT* pVertexInfo, uint32_t instanceCount, uint32_t firstInstance, uint32_t stride) {
    ++g_writing_calls;
    auto capture = [&](Writer& writer) {
        auto copied_pVertexInfo = writer.Copy(pVertexInfo, drawCount);
        writer.Command([=] { original.vkCmdDrawMultiEXT(ResolveCommand(commandBuffer), drawCount, copied_pVertexInfo, instanceCount, firstInstance, stride); });
    };
    if (auto* stream = RecordingStream()) {
        if (stream->Enqueue(capture)) { return; }
    } else if (auto* apart = ApartStream()) [[unlikely]] {
        apart->Enqueue(capture);
        return;
    }
    if (commandBuffer == Placeholder() && t_passive) [[unlikely]] { FailPassiveSegment(); return; }
    if (commandBuffer == Marker()) [[unlikely]] { FailApart(); return; }
    BeforeDirect();
    return original.vkCmdDrawMultiEXT(commandBuffer, drawCount, pVertexInfo, instanceCount, firstInstance, stride);
}
static VKAPI_ATTR void VKAPI_CALL Wrapped_vkCmdDrawMultiIndexedEXT(VkCommandBuffer commandBuffer, uint32_t drawCount, const VkMultiDrawIndexedInfoEXT* pIndexInfo, uint32_t instanceCount, uint32_t firstInstance, uint32_t stride, const int32_t* pVertexOffset) {
    ++g_writing_calls;
    auto capture = [&](Writer& writer) {
        auto copied_pIndexInfo = writer.Copy(pIndexInfo, drawCount);
        auto copied_pVertexOffset = writer.Copy(pVertexOffset, 1);
        writer.Command([=] { original.vkCmdDrawMultiIndexedEXT(ResolveCommand(commandBuffer), drawCount, copied_pIndexInfo, instanceCount, firstInstance, stride, copied_pVertexOffset); });
    };
    if (auto* stream = RecordingStream()) {
        if (stream->Enqueue(capture)) { return; }
    } else if (auto* apart = ApartStream()) [[unlikely]] {
        apart->Enqueue(capture);
        return;
    }
    if (commandBuffer == Placeholder() && t_passive) [[unlikely]] { FailPassiveSegment(); return; }
    if (commandBuffer == Marker()) [[unlikely]] { FailApart(); return; }
    BeforeDirect();
    return original.vkCmdDrawMultiIndexedEXT(commandBuffer, drawCount, pIndexInfo, instanceCount, firstInstance, stride, pVertexOffset);
}
static VKAPI_ATTR VkResult VKAPI_CALL Wrapped_vkCreateMicromapEXT(VkDevice                                           device, const VkMicromapCreateInfoEXT*        pCreateInfo, const VkAllocationCallbacks*       pAllocator, VkMicromapEXT*                        pMicromap) {
    BeforeDirect();
    return original.vkCreateMicromapEXT(device, pCreateInfo, pAllocator, pMicromap);
}
static VKAPI_ATTR void VKAPI_CALL Wrapped_vkDestroyMicromapEXT(VkDevice device, VkMicromapEXT micromap, const VkAllocationCallbacks* pAllocator) {
    BeforeDirect();
    return original.vkDestroyMicromapEXT(device, micromap, pAllocator);
}
static VKAPI_ATTR void VKAPI_CALL Wrapped_vkCmdBuildMicromapsEXT(VkCommandBuffer                                    commandBuffer, uint32_t infoCount, const VkMicromapBuildInfoEXT* pInfos) {
    if (commandBuffer == Placeholder() && t_passive) [[unlikely]] { FailPassiveSegment(); return; }
    if (commandBuffer == Marker()) [[unlikely]] { FailApart(); return; }
    BeforeDirect();
    return original.vkCmdBuildMicromapsEXT(commandBuffer, infoCount, pInfos);
}
static VKAPI_ATTR VkResult VKAPI_CALL Wrapped_vkBuildMicromapsEXT(VkDevice                                           device, VkDeferredOperationKHR deferredOperation, uint32_t infoCount, const VkMicromapBuildInfoEXT* pInfos) {
    BeforeDirect();
    return original.vkBuildMicromapsEXT(device, deferredOperation, infoCount, pInfos);
}
static VKAPI_ATTR VkResult VKAPI_CALL Wrapped_vkCopyMicromapEXT(VkDevice device, VkDeferredOperationKHR deferredOperation, const VkCopyMicromapInfoEXT* pInfo) {
    BeforeDirect();
    return original.vkCopyMicromapEXT(device, deferredOperation, pInfo);
}
static VKAPI_ATTR VkResult VKAPI_CALL Wrapped_vkCopyMicromapToMemoryEXT(VkDevice device, VkDeferredOperationKHR deferredOperation, const VkCopyMicromapToMemoryInfoEXT* pInfo) {
    BeforeDirect();
    return original.vkCopyMicromapToMemoryEXT(device, deferredOperation, pInfo);
}
static VKAPI_ATTR VkResult VKAPI_CALL Wrapped_vkCopyMemoryToMicromapEXT(VkDevice device, VkDeferredOperationKHR deferredOperation, const VkCopyMemoryToMicromapInfoEXT* pInfo) {
    BeforeDirect();
    return original.vkCopyMemoryToMicromapEXT(device, deferredOperation, pInfo);
}
static VKAPI_ATTR VkResult VKAPI_CALL Wrapped_vkWriteMicromapsPropertiesEXT(VkDevice device, uint32_t micromapCount, const VkMicromapEXT* pMicromaps, VkQueryType  queryType, size_t       dataSize, void* pData, size_t stride) {
    BeforeDirect();
    return original.vkWriteMicromapsPropertiesEXT(device, micromapCount, pMicromaps, queryType, dataSize, pData, stride);
}
static VKAPI_ATTR void VKAPI_CALL Wrapped_vkCmdCopyMicromapEXT(VkCommandBuffer commandBuffer, const VkCopyMicromapInfoEXT* pInfo) {
    ++g_writing_calls;
    auto capture = [&](Writer& writer) {
        auto copied_pInfo = writer.Copy(pInfo, 1);
        writer.Command([=] { original.vkCmdCopyMicromapEXT(ResolveCommand(commandBuffer), copied_pInfo); });
    };
    if (auto* stream = RecordingStream()) {
        if (stream->Enqueue(capture)) { return; }
    } else if (auto* apart = ApartStream()) [[unlikely]] {
        apart->Enqueue(capture);
        return;
    }
    if (commandBuffer == Placeholder() && t_passive) [[unlikely]] { FailPassiveSegment(); return; }
    if (commandBuffer == Marker()) [[unlikely]] { FailApart(); return; }
    BeforeDirect();
    return original.vkCmdCopyMicromapEXT(commandBuffer, pInfo);
}
static VKAPI_ATTR void VKAPI_CALL Wrapped_vkCmdCopyMicromapToMemoryEXT(VkCommandBuffer commandBuffer, const VkCopyMicromapToMemoryInfoEXT* pInfo) {
    ++g_writing_calls;
    if (commandBuffer == Placeholder() && t_passive) [[unlikely]] { FailPassiveSegment(); return; }
    if (commandBuffer == Marker()) [[unlikely]] { FailApart(); return; }
    BeforeDirect();
    return original.vkCmdCopyMicromapToMemoryEXT(commandBuffer, pInfo);
}
static VKAPI_ATTR void VKAPI_CALL Wrapped_vkCmdCopyMemoryToMicromapEXT(VkCommandBuffer commandBuffer, const VkCopyMemoryToMicromapInfoEXT* pInfo) {
    ++g_writing_calls;
    if (commandBuffer == Placeholder() && t_passive) [[unlikely]] { FailPassiveSegment(); return; }
    if (commandBuffer == Marker()) [[unlikely]] { FailApart(); return; }
    BeforeDirect();
    return original.vkCmdCopyMemoryToMicromapEXT(commandBuffer, pInfo);
}
static VKAPI_ATTR void VKAPI_CALL Wrapped_vkCmdWriteMicromapsPropertiesEXT(VkCommandBuffer commandBuffer, uint32_t micromapCount, const VkMicromapEXT* pMicromaps, VkQueryType queryType, VkQueryPool queryPool, uint32_t firstQuery) {
    auto capture = [&](Writer& writer) {
        auto copied_pMicromaps = writer.Copy(pMicromaps, micromapCount);
        writer.Command([=] { original.vkCmdWriteMicromapsPropertiesEXT(ResolveCommand(commandBuffer), micromapCount, copied_pMicromaps, queryType, queryPool, firstQuery); });
    };
    if (auto* stream = RecordingStream()) {
        if (stream->Enqueue(capture)) { return; }
    } else if (auto* apart = ApartStream()) [[unlikely]] {
        apart->Enqueue(capture);
        return;
    }
    if (commandBuffer == Placeholder() && t_passive) [[unlikely]] { FailPassiveSegment(); return; }
    if (commandBuffer == Marker()) [[unlikely]] { FailApart(); return; }
    BeforeDirect();
    return original.vkCmdWriteMicromapsPropertiesEXT(commandBuffer, micromapCount, pMicromaps, queryType, queryPool, firstQuery);
}
static VKAPI_ATTR void VKAPI_CALL Wrapped_vkGetDeviceMicromapCompatibilityEXT(VkDevice device, const VkMicromapVersionInfoEXT* pVersionInfo, VkAccelerationStructureCompatibilityKHR* pCompatibility) {
    BeforeDirect();
    return original.vkGetDeviceMicromapCompatibilityEXT(device, pVersionInfo, pCompatibility);
}
static VKAPI_ATTR void VKAPI_CALL Wrapped_vkGetMicromapBuildSizesEXT(VkDevice                                            device, VkAccelerationStructureBuildTypeKHR                 buildType, const VkMicromapBuildInfoEXT*  pBuildInfo, VkMicromapBuildSizesInfoEXT*           pSizeInfo) {
    BeforeDirect();
    return original.vkGetMicromapBuildSizesEXT(device, buildType, pBuildInfo, pSizeInfo);
}
static VKAPI_ATTR void VKAPI_CALL Wrapped_vkCmdDrawClusterHUAWEI(VkCommandBuffer commandBuffer, uint32_t groupCountX, uint32_t groupCountY, uint32_t groupCountZ) {
    ++g_writing_calls;
    auto capture = [&](Writer& writer) {
        writer.Command([=] { original.vkCmdDrawClusterHUAWEI(ResolveCommand(commandBuffer), groupCountX, groupCountY, groupCountZ); });
    };
    if (auto* stream = RecordingStream()) {
        if (stream->Enqueue(capture)) { return; }
    } else if (auto* apart = ApartStream()) [[unlikely]] {
        apart->Enqueue(capture);
        return;
    }
    if (commandBuffer == Placeholder() && t_passive) [[unlikely]] { FailPassiveSegment(); return; }
    if (commandBuffer == Marker()) [[unlikely]] { FailApart(); return; }
    BeforeDirect();
    return original.vkCmdDrawClusterHUAWEI(commandBuffer, groupCountX, groupCountY, groupCountZ);
}
static VKAPI_ATTR void VKAPI_CALL Wrapped_vkCmdDrawClusterIndirectHUAWEI(VkCommandBuffer commandBuffer, VkBuffer buffer, VkDeviceSize offset) {
    ++g_writing_calls;
    auto capture = [&](Writer& writer) {
        writer.Command([=] { original.vkCmdDrawClusterIndirectHUAWEI(ResolveCommand(commandBuffer), buffer, offset); });
    };
    if (auto* stream = RecordingStream()) {
        if (stream->Enqueue(capture)) { return; }
    } else if (auto* apart = ApartStream()) [[unlikely]] {
        apart->Enqueue(capture);
        return;
    }
    if (commandBuffer == Placeholder() && t_passive) [[unlikely]] { FailPassiveSegment(); return; }
    if (commandBuffer == Marker()) [[unlikely]] { FailApart(); return; }
    BeforeDirect();
    return original.vkCmdDrawClusterIndirectHUAWEI(commandBuffer, buffer, offset);
}
static VKAPI_ATTR void VKAPI_CALL Wrapped_vkSetDeviceMemoryPriorityEXT(VkDevice       device, VkDeviceMemory memory, float          priority) {
    BeforeDirect();
    return original.vkSetDeviceMemoryPriorityEXT(device, memory, priority);
}
static VKAPI_ATTR void VKAPI_CALL Wrapped_vkGetDeviceBufferMemoryRequirementsKHR(VkDevice device, const VkDeviceBufferMemoryRequirements* pInfo, VkMemoryRequirements2* pMemoryRequirements) {
    BeforeDirect();
    return original.vkGetDeviceBufferMemoryRequirementsKHR(device, pInfo, pMemoryRequirements);
}
static VKAPI_ATTR void VKAPI_CALL Wrapped_vkGetDeviceImageMemoryRequirementsKHR(VkDevice device, const VkDeviceImageMemoryRequirements* pInfo, VkMemoryRequirements2* pMemoryRequirements) {
    BeforeDirect();
    return original.vkGetDeviceImageMemoryRequirementsKHR(device, pInfo, pMemoryRequirements);
}
static VKAPI_ATTR void VKAPI_CALL Wrapped_vkGetDeviceImageSparseMemoryRequirementsKHR(VkDevice device, const VkDeviceImageMemoryRequirements* pInfo, uint32_t* pSparseMemoryRequirementCount, VkSparseImageMemoryRequirements2* pSparseMemoryRequirements) {
    BeforeDirect();
    return original.vkGetDeviceImageSparseMemoryRequirementsKHR(device, pInfo, pSparseMemoryRequirementCount, pSparseMemoryRequirements);
}
static VKAPI_ATTR void VKAPI_CALL Wrapped_vkGetDescriptorSetLayoutHostMappingInfoVALVE(VkDevice device, const VkDescriptorSetBindingReferenceVALVE* pBindingReference, VkDescriptorSetLayoutHostMappingInfoVALVE* pHostMapping) {
    BeforeDirect();
    return original.vkGetDescriptorSetLayoutHostMappingInfoVALVE(device, pBindingReference, pHostMapping);
}
static VKAPI_ATTR void VKAPI_CALL Wrapped_vkGetDescriptorSetHostMappingVALVE(VkDevice device, VkDescriptorSet descriptorSet, void** ppData) {
    BeforeDirect();
    return original.vkGetDescriptorSetHostMappingVALVE(device, descriptorSet, ppData);
}
static VKAPI_ATTR void VKAPI_CALL Wrapped_vkCmdCopyMemoryIndirectNV(VkCommandBuffer commandBuffer, VkDeviceAddress copyBufferAddress, uint32_t copyCount, uint32_t stride) {
    ++g_writing_calls;
    auto capture = [&](Writer& writer) {
        writer.Command([=] { original.vkCmdCopyMemoryIndirectNV(ResolveCommand(commandBuffer), copyBufferAddress, copyCount, stride); });
    };
    if (auto* stream = RecordingStream()) {
        if (stream->Enqueue(capture)) { return; }
    } else if (auto* apart = ApartStream()) [[unlikely]] {
        apart->Enqueue(capture);
        return;
    }
    if (commandBuffer == Placeholder() && t_passive) [[unlikely]] { FailPassiveSegment(); return; }
    if (commandBuffer == Marker()) [[unlikely]] { FailApart(); return; }
    BeforeDirect();
    return original.vkCmdCopyMemoryIndirectNV(commandBuffer, copyBufferAddress, copyCount, stride);
}
static VKAPI_ATTR void VKAPI_CALL Wrapped_vkCmdCopyMemoryToImageIndirectNV(VkCommandBuffer commandBuffer, VkDeviceAddress copyBufferAddress, uint32_t copyCount, uint32_t stride, VkImage dstImage, VkImageLayout dstImageLayout, const VkImageSubresourceLayers* pImageSubresources) {
    ++g_writing_calls;
    auto capture = [&](Writer& writer) {
        auto copied_pImageSubresources = writer.Copy(pImageSubresources, copyCount);
        writer.Command([=] { original.vkCmdCopyMemoryToImageIndirectNV(ResolveCommand(commandBuffer), copyBufferAddress, copyCount, stride, dstImage, dstImageLayout, copied_pImageSubresources); });
    };
    if (auto* stream = RecordingStream()) {
        if (stream->Enqueue(capture)) { return; }
    } else if (auto* apart = ApartStream()) [[unlikely]] {
        apart->Enqueue(capture);
        return;
    }
    if (commandBuffer == Placeholder() && t_passive) [[unlikely]] { FailPassiveSegment(); return; }
    if (commandBuffer == Marker()) [[unlikely]] { FailApart(); return; }
    BeforeDirect();
    return original.vkCmdCopyMemoryToImageIndirectNV(commandBuffer, copyBufferAddress, copyCount, stride, dstImage, dstImageLayout, pImageSubresources);
}
static VKAPI_ATTR void VKAPI_CALL Wrapped_vkCmdDecompressMemoryNV(VkCommandBuffer commandBuffer, uint32_t decompressRegionCount, const VkDecompressMemoryRegionNV* pDecompressMemoryRegions) {
    auto capture = [&](Writer& writer) {
        auto copied_pDecompressMemoryRegions = writer.Copy(pDecompressMemoryRegions, decompressRegionCount);
        writer.Command([=] { original.vkCmdDecompressMemoryNV(ResolveCommand(commandBuffer), decompressRegionCount, copied_pDecompressMemoryRegions); });
    };
    if (auto* stream = RecordingStream()) {
        if (stream->Enqueue(capture)) { return; }
    } else if (auto* apart = ApartStream()) [[unlikely]] {
        apart->Enqueue(capture);
        return;
    }
    if (commandBuffer == Placeholder() && t_passive) [[unlikely]] { FailPassiveSegment(); return; }
    if (commandBuffer == Marker()) [[unlikely]] { FailApart(); return; }
    BeforeDirect();
    return original.vkCmdDecompressMemoryNV(commandBuffer, decompressRegionCount, pDecompressMemoryRegions);
}
static VKAPI_ATTR void VKAPI_CALL Wrapped_vkCmdDecompressMemoryIndirectCountNV(VkCommandBuffer commandBuffer, VkDeviceAddress indirectCommandsAddress, VkDeviceAddress indirectCommandsCountAddress, uint32_t stride) {
    auto capture = [&](Writer& writer) {
        writer.Command([=] { original.vkCmdDecompressMemoryIndirectCountNV(ResolveCommand(commandBuffer), indirectCommandsAddress, indirectCommandsCountAddress, stride); });
    };
    if (auto* stream = RecordingStream()) {
        if (stream->Enqueue(capture)) { return; }
    } else if (auto* apart = ApartStream()) [[unlikely]] {
        apart->Enqueue(capture);
        return;
    }
    if (commandBuffer == Placeholder() && t_passive) [[unlikely]] { FailPassiveSegment(); return; }
    if (commandBuffer == Marker()) [[unlikely]] { FailApart(); return; }
    BeforeDirect();
    return original.vkCmdDecompressMemoryIndirectCountNV(commandBuffer, indirectCommandsAddress, indirectCommandsCountAddress, stride);
}
static VKAPI_ATTR void VKAPI_CALL Wrapped_vkGetPipelineIndirectMemoryRequirementsNV(VkDevice device, const VkComputePipelineCreateInfo* pCreateInfo, VkMemoryRequirements2* pMemoryRequirements) {
    BeforeDirect();
    return original.vkGetPipelineIndirectMemoryRequirementsNV(device, pCreateInfo, pMemoryRequirements);
}
static VKAPI_ATTR void VKAPI_CALL Wrapped_vkCmdUpdatePipelineIndirectBufferNV(VkCommandBuffer commandBuffer, VkPipelineBindPoint           pipelineBindPoint, VkPipeline                    pipeline) {
    auto capture = [&](Writer& writer) {
        writer.Command([=] { original.vkCmdUpdatePipelineIndirectBufferNV(ResolveCommand(commandBuffer), pipelineBindPoint, pipeline); });
    };
    if (auto* stream = RecordingStream()) {
        if (stream->Enqueue(capture)) { return; }
    } else if (auto* apart = ApartStream()) [[unlikely]] {
        apart->Enqueue(capture);
        return;
    }
    if (commandBuffer == Placeholder() && t_passive) [[unlikely]] { FailPassiveSegment(); return; }
    if (commandBuffer == Marker()) [[unlikely]] { FailApart(); return; }
    BeforeDirect();
    return original.vkCmdUpdatePipelineIndirectBufferNV(commandBuffer, pipelineBindPoint, pipeline);
}
static VKAPI_ATTR VkDeviceAddress VKAPI_CALL Wrapped_vkGetPipelineIndirectDeviceAddressNV(VkDevice device, const VkPipelineIndirectDeviceAddressInfoNV* pInfo) {
    BeforeDirect();
    return original.vkGetPipelineIndirectDeviceAddressNV(device, pInfo);
}
#if defined( VK_USE_PLATFORM_OHOS )
static VKAPI_ATTR VkResult VKAPI_CALL Wrapped_vkGetNativeBufferPropertiesOHOS(VkDevice device, const struct OH_NativeBuffer* buffer, VkNativeBufferPropertiesOHOS* pProperties) {
    BeforeDirect();
    return original.vkGetNativeBufferPropertiesOHOS(device, buffer, pProperties);
}
static VKAPI_ATTR VkResult VKAPI_CALL Wrapped_vkGetMemoryNativeBufferOHOS(VkDevice device, const VkMemoryGetNativeBufferInfoOHOS* pInfo, struct OH_NativeBuffer** pBuffer) {
    BeforeDirect();
    return original.vkGetMemoryNativeBufferOHOS(device, pInfo, pBuffer);
}
#else
#endif /*VK_USE_PLATFORM_OHOS*/
static VKAPI_ATTR void VKAPI_CALL Wrapped_vkCmdSetDepthClampEnableEXT(VkCommandBuffer commandBuffer, VkBool32 depthClampEnable) {
    auto capture = [&](Writer& writer) {
        writer.Command([=] { InvalidateRawState(); original.vkCmdSetDepthClampEnableEXT(ResolveCommand(commandBuffer), depthClampEnable); });
    };
    if (auto* stream = RecordingStream()) {
        if (stream->Enqueue(capture)) { return; }
    } else if (auto* apart = ApartStream()) [[unlikely]] {
        apart->Enqueue(capture);
        return;
    }
    if (commandBuffer == Placeholder() && t_passive) [[unlikely]] { FailPassiveSegment(); return; }
    if (commandBuffer == Marker()) [[unlikely]] { FailApart(); return; }
    BeforeDirect();
    return original.vkCmdSetDepthClampEnableEXT(commandBuffer, depthClampEnable);
}
static VKAPI_ATTR void VKAPI_CALL Wrapped_vkCmdSetPolygonModeEXT(VkCommandBuffer commandBuffer, VkPolygonMode polygonMode) {
    auto capture = [&](Writer& writer) {
        writer.Command([=] { InvalidateRawState(); original.vkCmdSetPolygonModeEXT(ResolveCommand(commandBuffer), polygonMode); });
    };
    if (auto* stream = RecordingStream()) {
        if (stream->Enqueue(capture)) { return; }
    } else if (auto* apart = ApartStream()) [[unlikely]] {
        apart->Enqueue(capture);
        return;
    }
    if (commandBuffer == Placeholder() && t_passive) [[unlikely]] { FailPassiveSegment(); return; }
    if (commandBuffer == Marker()) [[unlikely]] { FailApart(); return; }
    BeforeDirect();
    return original.vkCmdSetPolygonModeEXT(commandBuffer, polygonMode);
}
static VKAPI_ATTR void VKAPI_CALL Wrapped_vkCmdSetRasterizationSamplesEXT(VkCommandBuffer commandBuffer, VkSampleCountFlagBits  rasterizationSamples) {
    auto capture = [&](Writer& writer) {
        writer.Command([=] { InvalidateRawState(); original.vkCmdSetRasterizationSamplesEXT(ResolveCommand(commandBuffer), rasterizationSamples); });
    };
    if (auto* stream = RecordingStream()) {
        if (stream->Enqueue(capture)) { return; }
    } else if (auto* apart = ApartStream()) [[unlikely]] {
        apart->Enqueue(capture);
        return;
    }
    if (commandBuffer == Placeholder() && t_passive) [[unlikely]] { FailPassiveSegment(); return; }
    if (commandBuffer == Marker()) [[unlikely]] { FailApart(); return; }
    BeforeDirect();
    return original.vkCmdSetRasterizationSamplesEXT(commandBuffer, rasterizationSamples);
}
static VKAPI_ATTR void VKAPI_CALL Wrapped_vkCmdSetSampleMaskEXT(VkCommandBuffer commandBuffer, VkSampleCountFlagBits  samples, const VkSampleMask*    pSampleMask) {
    if (commandBuffer == Placeholder() && t_passive) [[unlikely]] { FailPassiveSegment(); return; }
    if (commandBuffer == Marker()) [[unlikely]] { FailApart(); return; }
    BeforeDirect();
    return original.vkCmdSetSampleMaskEXT(commandBuffer, samples, pSampleMask);
}
static VKAPI_ATTR void VKAPI_CALL Wrapped_vkCmdSetAlphaToCoverageEnableEXT(VkCommandBuffer commandBuffer, VkBool32 alphaToCoverageEnable) {
    auto capture = [&](Writer& writer) {
        writer.Command([=] { InvalidateRawState(); original.vkCmdSetAlphaToCoverageEnableEXT(ResolveCommand(commandBuffer), alphaToCoverageEnable); });
    };
    if (auto* stream = RecordingStream()) {
        if (stream->Enqueue(capture)) { return; }
    } else if (auto* apart = ApartStream()) [[unlikely]] {
        apart->Enqueue(capture);
        return;
    }
    if (commandBuffer == Placeholder() && t_passive) [[unlikely]] { FailPassiveSegment(); return; }
    if (commandBuffer == Marker()) [[unlikely]] { FailApart(); return; }
    BeforeDirect();
    return original.vkCmdSetAlphaToCoverageEnableEXT(commandBuffer, alphaToCoverageEnable);
}
static VKAPI_ATTR void VKAPI_CALL Wrapped_vkCmdSetAlphaToOneEnableEXT(VkCommandBuffer commandBuffer, VkBool32 alphaToOneEnable) {
    auto capture = [&](Writer& writer) {
        writer.Command([=] { InvalidateRawState(); original.vkCmdSetAlphaToOneEnableEXT(ResolveCommand(commandBuffer), alphaToOneEnable); });
    };
    if (auto* stream = RecordingStream()) {
        if (stream->Enqueue(capture)) { return; }
    } else if (auto* apart = ApartStream()) [[unlikely]] {
        apart->Enqueue(capture);
        return;
    }
    if (commandBuffer == Placeholder() && t_passive) [[unlikely]] { FailPassiveSegment(); return; }
    if (commandBuffer == Marker()) [[unlikely]] { FailApart(); return; }
    BeforeDirect();
    return original.vkCmdSetAlphaToOneEnableEXT(commandBuffer, alphaToOneEnable);
}
static VKAPI_ATTR void VKAPI_CALL Wrapped_vkCmdSetLogicOpEnableEXT(VkCommandBuffer commandBuffer, VkBool32 logicOpEnable) {
    auto capture = [&](Writer& writer) {
        writer.Command([=] { InvalidateRawState(); original.vkCmdSetLogicOpEnableEXT(ResolveCommand(commandBuffer), logicOpEnable); });
    };
    if (auto* stream = RecordingStream()) {
        if (stream->Enqueue(capture)) { return; }
    } else if (auto* apart = ApartStream()) [[unlikely]] {
        apart->Enqueue(capture);
        return;
    }
    if (commandBuffer == Placeholder() && t_passive) [[unlikely]] { FailPassiveSegment(); return; }
    if (commandBuffer == Marker()) [[unlikely]] { FailApart(); return; }
    BeforeDirect();
    return original.vkCmdSetLogicOpEnableEXT(commandBuffer, logicOpEnable);
}
static VKAPI_ATTR void VKAPI_CALL Wrapped_vkCmdSetColorBlendEnableEXT(VkCommandBuffer commandBuffer, uint32_t firstAttachment, uint32_t attachmentCount, const VkBool32* pColorBlendEnables) {
    auto capture = [&](Writer& writer) {
        auto copied_pColorBlendEnables = writer.Copy(pColorBlendEnables, attachmentCount);
        writer.Command([=] { InvalidateRawState(); original.vkCmdSetColorBlendEnableEXT(ResolveCommand(commandBuffer), firstAttachment, attachmentCount, copied_pColorBlendEnables); });
    };
    if (auto* stream = RecordingStream()) {
        if (stream->Enqueue(capture)) { return; }
    } else if (auto* apart = ApartStream()) [[unlikely]] {
        apart->Enqueue(capture);
        return;
    }
    if (commandBuffer == Placeholder() && t_passive) [[unlikely]] { FailPassiveSegment(); return; }
    if (commandBuffer == Marker()) [[unlikely]] { FailApart(); return; }
    BeforeDirect();
    return original.vkCmdSetColorBlendEnableEXT(commandBuffer, firstAttachment, attachmentCount, pColorBlendEnables);
}
static VKAPI_ATTR void VKAPI_CALL Wrapped_vkCmdSetColorBlendEquationEXT(VkCommandBuffer commandBuffer, uint32_t firstAttachment, uint32_t attachmentCount, const VkColorBlendEquationEXT* pColorBlendEquations) {
    auto capture = [&](Writer& writer) {
        auto copied_pColorBlendEquations = writer.Copy(pColorBlendEquations, attachmentCount);
        writer.Command([=] { InvalidateRawState(); original.vkCmdSetColorBlendEquationEXT(ResolveCommand(commandBuffer), firstAttachment, attachmentCount, copied_pColorBlendEquations); });
    };
    if (auto* stream = RecordingStream()) {
        if (stream->Enqueue(capture)) { return; }
    } else if (auto* apart = ApartStream()) [[unlikely]] {
        apart->Enqueue(capture);
        return;
    }
    if (commandBuffer == Placeholder() && t_passive) [[unlikely]] { FailPassiveSegment(); return; }
    if (commandBuffer == Marker()) [[unlikely]] { FailApart(); return; }
    BeforeDirect();
    return original.vkCmdSetColorBlendEquationEXT(commandBuffer, firstAttachment, attachmentCount, pColorBlendEquations);
}
static VKAPI_ATTR void VKAPI_CALL Wrapped_vkCmdSetColorWriteMaskEXT(VkCommandBuffer commandBuffer, uint32_t firstAttachment, uint32_t attachmentCount, const VkColorComponentFlags* pColorWriteMasks) {
    auto capture = [&](Writer& writer) {
        auto copied_pColorWriteMasks = writer.Copy(pColorWriteMasks, attachmentCount);
        writer.Command([=] { InvalidateRawState(); original.vkCmdSetColorWriteMaskEXT(ResolveCommand(commandBuffer), firstAttachment, attachmentCount, copied_pColorWriteMasks); });
    };
    if (auto* stream = RecordingStream()) {
        if (stream->Enqueue(capture)) { return; }
    } else if (auto* apart = ApartStream()) [[unlikely]] {
        apart->Enqueue(capture);
        return;
    }
    if (commandBuffer == Placeholder() && t_passive) [[unlikely]] { FailPassiveSegment(); return; }
    if (commandBuffer == Marker()) [[unlikely]] { FailApart(); return; }
    BeforeDirect();
    return original.vkCmdSetColorWriteMaskEXT(commandBuffer, firstAttachment, attachmentCount, pColorWriteMasks);
}
static VKAPI_ATTR void VKAPI_CALL Wrapped_vkCmdSetTessellationDomainOriginEXT(VkCommandBuffer commandBuffer, VkTessellationDomainOrigin domainOrigin) {
    auto capture = [&](Writer& writer) {
        writer.Command([=] { InvalidateRawState(); original.vkCmdSetTessellationDomainOriginEXT(ResolveCommand(commandBuffer), domainOrigin); });
    };
    if (auto* stream = RecordingStream()) {
        if (stream->Enqueue(capture)) { return; }
    } else if (auto* apart = ApartStream()) [[unlikely]] {
        apart->Enqueue(capture);
        return;
    }
    if (commandBuffer == Placeholder() && t_passive) [[unlikely]] { FailPassiveSegment(); return; }
    if (commandBuffer == Marker()) [[unlikely]] { FailApart(); return; }
    BeforeDirect();
    return original.vkCmdSetTessellationDomainOriginEXT(commandBuffer, domainOrigin);
}
static VKAPI_ATTR void VKAPI_CALL Wrapped_vkCmdSetRasterizationStreamEXT(VkCommandBuffer commandBuffer, uint32_t rasterizationStream) {
    auto capture = [&](Writer& writer) {
        writer.Command([=] { InvalidateRawState(); original.vkCmdSetRasterizationStreamEXT(ResolveCommand(commandBuffer), rasterizationStream); });
    };
    if (auto* stream = RecordingStream()) {
        if (stream->Enqueue(capture)) { return; }
    } else if (auto* apart = ApartStream()) [[unlikely]] {
        apart->Enqueue(capture);
        return;
    }
    if (commandBuffer == Placeholder() && t_passive) [[unlikely]] { FailPassiveSegment(); return; }
    if (commandBuffer == Marker()) [[unlikely]] { FailApart(); return; }
    BeforeDirect();
    return original.vkCmdSetRasterizationStreamEXT(commandBuffer, rasterizationStream);
}
static VKAPI_ATTR void VKAPI_CALL Wrapped_vkCmdSetConservativeRasterizationModeEXT(VkCommandBuffer commandBuffer, VkConservativeRasterizationModeEXT conservativeRasterizationMode) {
    auto capture = [&](Writer& writer) {
        writer.Command([=] { InvalidateRawState(); original.vkCmdSetConservativeRasterizationModeEXT(ResolveCommand(commandBuffer), conservativeRasterizationMode); });
    };
    if (auto* stream = RecordingStream()) {
        if (stream->Enqueue(capture)) { return; }
    } else if (auto* apart = ApartStream()) [[unlikely]] {
        apart->Enqueue(capture);
        return;
    }
    if (commandBuffer == Placeholder() && t_passive) [[unlikely]] { FailPassiveSegment(); return; }
    if (commandBuffer == Marker()) [[unlikely]] { FailApart(); return; }
    BeforeDirect();
    return original.vkCmdSetConservativeRasterizationModeEXT(commandBuffer, conservativeRasterizationMode);
}
static VKAPI_ATTR void VKAPI_CALL Wrapped_vkCmdSetExtraPrimitiveOverestimationSizeEXT(VkCommandBuffer commandBuffer, float extraPrimitiveOverestimationSize) {
    auto capture = [&](Writer& writer) {
        writer.Command([=] { InvalidateRawState(); original.vkCmdSetExtraPrimitiveOverestimationSizeEXT(ResolveCommand(commandBuffer), extraPrimitiveOverestimationSize); });
    };
    if (auto* stream = RecordingStream()) {
        if (stream->Enqueue(capture)) { return; }
    } else if (auto* apart = ApartStream()) [[unlikely]] {
        apart->Enqueue(capture);
        return;
    }
    if (commandBuffer == Placeholder() && t_passive) [[unlikely]] { FailPassiveSegment(); return; }
    if (commandBuffer == Marker()) [[unlikely]] { FailApart(); return; }
    BeforeDirect();
    return original.vkCmdSetExtraPrimitiveOverestimationSizeEXT(commandBuffer, extraPrimitiveOverestimationSize);
}
static VKAPI_ATTR void VKAPI_CALL Wrapped_vkCmdSetDepthClipEnableEXT(VkCommandBuffer commandBuffer, VkBool32 depthClipEnable) {
    auto capture = [&](Writer& writer) {
        writer.Command([=] { InvalidateRawState(); original.vkCmdSetDepthClipEnableEXT(ResolveCommand(commandBuffer), depthClipEnable); });
    };
    if (auto* stream = RecordingStream()) {
        if (stream->Enqueue(capture)) { return; }
    } else if (auto* apart = ApartStream()) [[unlikely]] {
        apart->Enqueue(capture);
        return;
    }
    if (commandBuffer == Placeholder() && t_passive) [[unlikely]] { FailPassiveSegment(); return; }
    if (commandBuffer == Marker()) [[unlikely]] { FailApart(); return; }
    BeforeDirect();
    return original.vkCmdSetDepthClipEnableEXT(commandBuffer, depthClipEnable);
}
static VKAPI_ATTR void VKAPI_CALL Wrapped_vkCmdSetSampleLocationsEnableEXT(VkCommandBuffer commandBuffer, VkBool32 sampleLocationsEnable) {
    auto capture = [&](Writer& writer) {
        writer.Command([=] { InvalidateRawState(); original.vkCmdSetSampleLocationsEnableEXT(ResolveCommand(commandBuffer), sampleLocationsEnable); });
    };
    if (auto* stream = RecordingStream()) {
        if (stream->Enqueue(capture)) { return; }
    } else if (auto* apart = ApartStream()) [[unlikely]] {
        apart->Enqueue(capture);
        return;
    }
    if (commandBuffer == Placeholder() && t_passive) [[unlikely]] { FailPassiveSegment(); return; }
    if (commandBuffer == Marker()) [[unlikely]] { FailApart(); return; }
    BeforeDirect();
    return original.vkCmdSetSampleLocationsEnableEXT(commandBuffer, sampleLocationsEnable);
}
static VKAPI_ATTR void VKAPI_CALL Wrapped_vkCmdSetColorBlendAdvancedEXT(VkCommandBuffer commandBuffer, uint32_t firstAttachment, uint32_t attachmentCount, const VkColorBlendAdvancedEXT* pColorBlendAdvanced) {
    auto capture = [&](Writer& writer) {
        auto copied_pColorBlendAdvanced = writer.Copy(pColorBlendAdvanced, attachmentCount);
        writer.Command([=] { InvalidateRawState(); original.vkCmdSetColorBlendAdvancedEXT(ResolveCommand(commandBuffer), firstAttachment, attachmentCount, copied_pColorBlendAdvanced); });
    };
    if (auto* stream = RecordingStream()) {
        if (stream->Enqueue(capture)) { return; }
    } else if (auto* apart = ApartStream()) [[unlikely]] {
        apart->Enqueue(capture);
        return;
    }
    if (commandBuffer == Placeholder() && t_passive) [[unlikely]] { FailPassiveSegment(); return; }
    if (commandBuffer == Marker()) [[unlikely]] { FailApart(); return; }
    BeforeDirect();
    return original.vkCmdSetColorBlendAdvancedEXT(commandBuffer, firstAttachment, attachmentCount, pColorBlendAdvanced);
}
static VKAPI_ATTR void VKAPI_CALL Wrapped_vkCmdSetProvokingVertexModeEXT(VkCommandBuffer commandBuffer, VkProvokingVertexModeEXT provokingVertexMode) {
    auto capture = [&](Writer& writer) {
        writer.Command([=] { InvalidateRawState(); original.vkCmdSetProvokingVertexModeEXT(ResolveCommand(commandBuffer), provokingVertexMode); });
    };
    if (auto* stream = RecordingStream()) {
        if (stream->Enqueue(capture)) { return; }
    } else if (auto* apart = ApartStream()) [[unlikely]] {
        apart->Enqueue(capture);
        return;
    }
    if (commandBuffer == Placeholder() && t_passive) [[unlikely]] { FailPassiveSegment(); return; }
    if (commandBuffer == Marker()) [[unlikely]] { FailApart(); return; }
    BeforeDirect();
    return original.vkCmdSetProvokingVertexModeEXT(commandBuffer, provokingVertexMode);
}
static VKAPI_ATTR void VKAPI_CALL Wrapped_vkCmdSetLineRasterizationModeEXT(VkCommandBuffer commandBuffer, VkLineRasterizationModeEXT lineRasterizationMode) {
    auto capture = [&](Writer& writer) {
        writer.Command([=] { InvalidateRawState(); original.vkCmdSetLineRasterizationModeEXT(ResolveCommand(commandBuffer), lineRasterizationMode); });
    };
    if (auto* stream = RecordingStream()) {
        if (stream->Enqueue(capture)) { return; }
    } else if (auto* apart = ApartStream()) [[unlikely]] {
        apart->Enqueue(capture);
        return;
    }
    if (commandBuffer == Placeholder() && t_passive) [[unlikely]] { FailPassiveSegment(); return; }
    if (commandBuffer == Marker()) [[unlikely]] { FailApart(); return; }
    BeforeDirect();
    return original.vkCmdSetLineRasterizationModeEXT(commandBuffer, lineRasterizationMode);
}
static VKAPI_ATTR void VKAPI_CALL Wrapped_vkCmdSetLineStippleEnableEXT(VkCommandBuffer commandBuffer, VkBool32 stippledLineEnable) {
    auto capture = [&](Writer& writer) {
        writer.Command([=] { InvalidateRawState(); original.vkCmdSetLineStippleEnableEXT(ResolveCommand(commandBuffer), stippledLineEnable); });
    };
    if (auto* stream = RecordingStream()) {
        if (stream->Enqueue(capture)) { return; }
    } else if (auto* apart = ApartStream()) [[unlikely]] {
        apart->Enqueue(capture);
        return;
    }
    if (commandBuffer == Placeholder() && t_passive) [[unlikely]] { FailPassiveSegment(); return; }
    if (commandBuffer == Marker()) [[unlikely]] { FailApart(); return; }
    BeforeDirect();
    return original.vkCmdSetLineStippleEnableEXT(commandBuffer, stippledLineEnable);
}
static VKAPI_ATTR void VKAPI_CALL Wrapped_vkCmdSetDepthClipNegativeOneToOneEXT(VkCommandBuffer commandBuffer, VkBool32 negativeOneToOne) {
    auto capture = [&](Writer& writer) {
        writer.Command([=] { InvalidateRawState(); original.vkCmdSetDepthClipNegativeOneToOneEXT(ResolveCommand(commandBuffer), negativeOneToOne); });
    };
    if (auto* stream = RecordingStream()) {
        if (stream->Enqueue(capture)) { return; }
    } else if (auto* apart = ApartStream()) [[unlikely]] {
        apart->Enqueue(capture);
        return;
    }
    if (commandBuffer == Placeholder() && t_passive) [[unlikely]] { FailPassiveSegment(); return; }
    if (commandBuffer == Marker()) [[unlikely]] { FailApart(); return; }
    BeforeDirect();
    return original.vkCmdSetDepthClipNegativeOneToOneEXT(commandBuffer, negativeOneToOne);
}
static VKAPI_ATTR void VKAPI_CALL Wrapped_vkCmdSetViewportWScalingEnableNV(VkCommandBuffer commandBuffer, VkBool32 viewportWScalingEnable) {
    auto capture = [&](Writer& writer) {
        writer.Command([=] { InvalidateRawState(); original.vkCmdSetViewportWScalingEnableNV(ResolveCommand(commandBuffer), viewportWScalingEnable); });
    };
    if (auto* stream = RecordingStream()) {
        if (stream->Enqueue(capture)) { return; }
    } else if (auto* apart = ApartStream()) [[unlikely]] {
        apart->Enqueue(capture);
        return;
    }
    if (commandBuffer == Placeholder() && t_passive) [[unlikely]] { FailPassiveSegment(); return; }
    if (commandBuffer == Marker()) [[unlikely]] { FailApart(); return; }
    BeforeDirect();
    return original.vkCmdSetViewportWScalingEnableNV(commandBuffer, viewportWScalingEnable);
}
static VKAPI_ATTR void VKAPI_CALL Wrapped_vkCmdSetViewportSwizzleNV(VkCommandBuffer commandBuffer, uint32_t firstViewport, uint32_t viewportCount, const VkViewportSwizzleNV* pViewportSwizzles) {
    auto capture = [&](Writer& writer) {
        auto copied_pViewportSwizzles = writer.Copy(pViewportSwizzles, viewportCount);
        writer.Command([=] { InvalidateRawState(); original.vkCmdSetViewportSwizzleNV(ResolveCommand(commandBuffer), firstViewport, viewportCount, copied_pViewportSwizzles); });
    };
    if (auto* stream = RecordingStream()) {
        if (stream->Enqueue(capture)) { return; }
    } else if (auto* apart = ApartStream()) [[unlikely]] {
        apart->Enqueue(capture);
        return;
    }
    if (commandBuffer == Placeholder() && t_passive) [[unlikely]] { FailPassiveSegment(); return; }
    if (commandBuffer == Marker()) [[unlikely]] { FailApart(); return; }
    BeforeDirect();
    return original.vkCmdSetViewportSwizzleNV(commandBuffer, firstViewport, viewportCount, pViewportSwizzles);
}
static VKAPI_ATTR void VKAPI_CALL Wrapped_vkCmdSetCoverageToColorEnableNV(VkCommandBuffer commandBuffer, VkBool32 coverageToColorEnable) {
    auto capture = [&](Writer& writer) {
        writer.Command([=] { InvalidateRawState(); original.vkCmdSetCoverageToColorEnableNV(ResolveCommand(commandBuffer), coverageToColorEnable); });
    };
    if (auto* stream = RecordingStream()) {
        if (stream->Enqueue(capture)) { return; }
    } else if (auto* apart = ApartStream()) [[unlikely]] {
        apart->Enqueue(capture);
        return;
    }
    if (commandBuffer == Placeholder() && t_passive) [[unlikely]] { FailPassiveSegment(); return; }
    if (commandBuffer == Marker()) [[unlikely]] { FailApart(); return; }
    BeforeDirect();
    return original.vkCmdSetCoverageToColorEnableNV(commandBuffer, coverageToColorEnable);
}
static VKAPI_ATTR void VKAPI_CALL Wrapped_vkCmdSetCoverageToColorLocationNV(VkCommandBuffer commandBuffer, uint32_t coverageToColorLocation) {
    auto capture = [&](Writer& writer) {
        writer.Command([=] { InvalidateRawState(); original.vkCmdSetCoverageToColorLocationNV(ResolveCommand(commandBuffer), coverageToColorLocation); });
    };
    if (auto* stream = RecordingStream()) {
        if (stream->Enqueue(capture)) { return; }
    } else if (auto* apart = ApartStream()) [[unlikely]] {
        apart->Enqueue(capture);
        return;
    }
    if (commandBuffer == Placeholder() && t_passive) [[unlikely]] { FailPassiveSegment(); return; }
    if (commandBuffer == Marker()) [[unlikely]] { FailApart(); return; }
    BeforeDirect();
    return original.vkCmdSetCoverageToColorLocationNV(commandBuffer, coverageToColorLocation);
}
static VKAPI_ATTR void VKAPI_CALL Wrapped_vkCmdSetCoverageModulationModeNV(VkCommandBuffer commandBuffer, VkCoverageModulationModeNV coverageModulationMode) {
    auto capture = [&](Writer& writer) {
        writer.Command([=] { InvalidateRawState(); original.vkCmdSetCoverageModulationModeNV(ResolveCommand(commandBuffer), coverageModulationMode); });
    };
    if (auto* stream = RecordingStream()) {
        if (stream->Enqueue(capture)) { return; }
    } else if (auto* apart = ApartStream()) [[unlikely]] {
        apart->Enqueue(capture);
        return;
    }
    if (commandBuffer == Placeholder() && t_passive) [[unlikely]] { FailPassiveSegment(); return; }
    if (commandBuffer == Marker()) [[unlikely]] { FailApart(); return; }
    BeforeDirect();
    return original.vkCmdSetCoverageModulationModeNV(commandBuffer, coverageModulationMode);
}
static VKAPI_ATTR void VKAPI_CALL Wrapped_vkCmdSetCoverageModulationTableEnableNV(VkCommandBuffer commandBuffer, VkBool32 coverageModulationTableEnable) {
    auto capture = [&](Writer& writer) {
        writer.Command([=] { InvalidateRawState(); original.vkCmdSetCoverageModulationTableEnableNV(ResolveCommand(commandBuffer), coverageModulationTableEnable); });
    };
    if (auto* stream = RecordingStream()) {
        if (stream->Enqueue(capture)) { return; }
    } else if (auto* apart = ApartStream()) [[unlikely]] {
        apart->Enqueue(capture);
        return;
    }
    if (commandBuffer == Placeholder() && t_passive) [[unlikely]] { FailPassiveSegment(); return; }
    if (commandBuffer == Marker()) [[unlikely]] { FailApart(); return; }
    BeforeDirect();
    return original.vkCmdSetCoverageModulationTableEnableNV(commandBuffer, coverageModulationTableEnable);
}
static VKAPI_ATTR void VKAPI_CALL Wrapped_vkCmdSetCoverageModulationTableNV(VkCommandBuffer commandBuffer, uint32_t coverageModulationTableCount, const float* pCoverageModulationTable) {
    auto capture = [&](Writer& writer) {
        auto copied_pCoverageModulationTable = writer.Copy(pCoverageModulationTable, coverageModulationTableCount);
        writer.Command([=] { InvalidateRawState(); original.vkCmdSetCoverageModulationTableNV(ResolveCommand(commandBuffer), coverageModulationTableCount, copied_pCoverageModulationTable); });
    };
    if (auto* stream = RecordingStream()) {
        if (stream->Enqueue(capture)) { return; }
    } else if (auto* apart = ApartStream()) [[unlikely]] {
        apart->Enqueue(capture);
        return;
    }
    if (commandBuffer == Placeholder() && t_passive) [[unlikely]] { FailPassiveSegment(); return; }
    if (commandBuffer == Marker()) [[unlikely]] { FailApart(); return; }
    BeforeDirect();
    return original.vkCmdSetCoverageModulationTableNV(commandBuffer, coverageModulationTableCount, pCoverageModulationTable);
}
static VKAPI_ATTR void VKAPI_CALL Wrapped_vkCmdSetShadingRateImageEnableNV(VkCommandBuffer commandBuffer, VkBool32 shadingRateImageEnable) {
    auto capture = [&](Writer& writer) {
        writer.Command([=] { InvalidateRawState(); original.vkCmdSetShadingRateImageEnableNV(ResolveCommand(commandBuffer), shadingRateImageEnable); });
    };
    if (auto* stream = RecordingStream()) {
        if (stream->Enqueue(capture)) { return; }
    } else if (auto* apart = ApartStream()) [[unlikely]] {
        apart->Enqueue(capture);
        return;
    }
    if (commandBuffer == Placeholder() && t_passive) [[unlikely]] { FailPassiveSegment(); return; }
    if (commandBuffer == Marker()) [[unlikely]] { FailApart(); return; }
    BeforeDirect();
    return original.vkCmdSetShadingRateImageEnableNV(commandBuffer, shadingRateImageEnable);
}
static VKAPI_ATTR void VKAPI_CALL Wrapped_vkCmdSetRepresentativeFragmentTestEnableNV(VkCommandBuffer commandBuffer, VkBool32 representativeFragmentTestEnable) {
    auto capture = [&](Writer& writer) {
        writer.Command([=] { InvalidateRawState(); original.vkCmdSetRepresentativeFragmentTestEnableNV(ResolveCommand(commandBuffer), representativeFragmentTestEnable); });
    };
    if (auto* stream = RecordingStream()) {
        if (stream->Enqueue(capture)) { return; }
    } else if (auto* apart = ApartStream()) [[unlikely]] {
        apart->Enqueue(capture);
        return;
    }
    if (commandBuffer == Placeholder() && t_passive) [[unlikely]] { FailPassiveSegment(); return; }
    if (commandBuffer == Marker()) [[unlikely]] { FailApart(); return; }
    BeforeDirect();
    return original.vkCmdSetRepresentativeFragmentTestEnableNV(commandBuffer, representativeFragmentTestEnable);
}
static VKAPI_ATTR void VKAPI_CALL Wrapped_vkCmdSetCoverageReductionModeNV(VkCommandBuffer commandBuffer, VkCoverageReductionModeNV coverageReductionMode) {
    auto capture = [&](Writer& writer) {
        writer.Command([=] { InvalidateRawState(); original.vkCmdSetCoverageReductionModeNV(ResolveCommand(commandBuffer), coverageReductionMode); });
    };
    if (auto* stream = RecordingStream()) {
        if (stream->Enqueue(capture)) { return; }
    } else if (auto* apart = ApartStream()) [[unlikely]] {
        apart->Enqueue(capture);
        return;
    }
    if (commandBuffer == Placeholder() && t_passive) [[unlikely]] { FailPassiveSegment(); return; }
    if (commandBuffer == Marker()) [[unlikely]] { FailApart(); return; }
    BeforeDirect();
    return original.vkCmdSetCoverageReductionModeNV(commandBuffer, coverageReductionMode);
}
static VKAPI_ATTR VkResult VKAPI_CALL Wrapped_vkCreateTensorARM(VkDevice device, const VkTensorCreateInfoARM* pCreateInfo, const VkAllocationCallbacks* pAllocator, VkTensorARM* pTensor) {
    BeforeDirect();
    return original.vkCreateTensorARM(device, pCreateInfo, pAllocator, pTensor);
}
static VKAPI_ATTR void VKAPI_CALL Wrapped_vkDestroyTensorARM(VkDevice device, VkTensorARM tensor, const VkAllocationCallbacks* pAllocator) {
    BeforeDirect();
    return original.vkDestroyTensorARM(device, tensor, pAllocator);
}
static VKAPI_ATTR VkResult VKAPI_CALL Wrapped_vkCreateTensorViewARM(VkDevice device, const VkTensorViewCreateInfoARM* pCreateInfo, const VkAllocationCallbacks* pAllocator, VkTensorViewARM* pView) {
    BeforeDirect();
    return original.vkCreateTensorViewARM(device, pCreateInfo, pAllocator, pView);
}
static VKAPI_ATTR void VKAPI_CALL Wrapped_vkDestroyTensorViewARM(VkDevice device, VkTensorViewARM tensorView, const VkAllocationCallbacks* pAllocator) {
    BeforeDirect();
    return original.vkDestroyTensorViewARM(device, tensorView, pAllocator);
}
static VKAPI_ATTR void VKAPI_CALL Wrapped_vkGetTensorMemoryRequirementsARM(VkDevice device, const VkTensorMemoryRequirementsInfoARM* pInfo, VkMemoryRequirements2* pMemoryRequirements) {
    BeforeDirect();
    return original.vkGetTensorMemoryRequirementsARM(device, pInfo, pMemoryRequirements);
}
static VKAPI_ATTR VkResult VKAPI_CALL Wrapped_vkBindTensorMemoryARM(VkDevice device, uint32_t bindInfoCount, const VkBindTensorMemoryInfoARM* pBindInfos) {
    BeforeDirect();
    return original.vkBindTensorMemoryARM(device, bindInfoCount, pBindInfos);
}
static VKAPI_ATTR void VKAPI_CALL Wrapped_vkGetDeviceTensorMemoryRequirementsARM(VkDevice device, const VkDeviceTensorMemoryRequirementsARM* pInfo, VkMemoryRequirements2* pMemoryRequirements) {
    BeforeDirect();
    return original.vkGetDeviceTensorMemoryRequirementsARM(device, pInfo, pMemoryRequirements);
}
static VKAPI_ATTR void VKAPI_CALL Wrapped_vkCmdCopyTensorARM(VkCommandBuffer commandBuffer, const VkCopyTensorInfoARM* pCopyTensorInfo) {
    ++g_writing_calls;
    if (commandBuffer == Placeholder() && t_passive) [[unlikely]] { FailPassiveSegment(); return; }
    if (commandBuffer == Marker()) [[unlikely]] { FailApart(); return; }
    BeforeDirect();
    return original.vkCmdCopyTensorARM(commandBuffer, pCopyTensorInfo);
}
static VKAPI_ATTR void VKAPI_CALL Wrapped_vkGetPhysicalDeviceExternalTensorPropertiesARM(VkPhysicalDevice                             physicalDevice, const VkPhysicalDeviceExternalTensorInfoARM* pExternalTensorInfo, VkExternalTensorPropertiesARM*               pExternalTensorProperties) {
    BeforeDirect();
    return original.vkGetPhysicalDeviceExternalTensorPropertiesARM(physicalDevice, pExternalTensorInfo, pExternalTensorProperties);
}
static VKAPI_ATTR VkResult VKAPI_CALL Wrapped_vkGetTensorOpaqueCaptureDescriptorDataARM(VkDevice                                    device, const VkTensorCaptureDescriptorDataInfoARM* pInfo, void*                                       pData) {
    BeforeDirect();
    return original.vkGetTensorOpaqueCaptureDescriptorDataARM(device, pInfo, pData);
}
static VKAPI_ATTR VkResult VKAPI_CALL Wrapped_vkGetTensorViewOpaqueCaptureDescriptorDataARM(VkDevice                                        device, const VkTensorViewCaptureDescriptorDataInfoARM* pInfo, void*                                           pData) {
    BeforeDirect();
    return original.vkGetTensorViewOpaqueCaptureDescriptorDataARM(device, pInfo, pData);
}
static VKAPI_ATTR void VKAPI_CALL Wrapped_vkGetShaderModuleIdentifierEXT(VkDevice device, VkShaderModule shaderModule, VkShaderModuleIdentifierEXT* pIdentifier) {
    BeforeDirect();
    return original.vkGetShaderModuleIdentifierEXT(device, shaderModule, pIdentifier);
}
static VKAPI_ATTR void VKAPI_CALL Wrapped_vkGetShaderModuleCreateInfoIdentifierEXT(VkDevice device, const VkShaderModuleCreateInfo* pCreateInfo, VkShaderModuleIdentifierEXT* pIdentifier) {
    BeforeDirect();
    return original.vkGetShaderModuleCreateInfoIdentifierEXT(device, pCreateInfo, pIdentifier);
}
static VKAPI_ATTR VkResult VKAPI_CALL Wrapped_vkGetPhysicalDeviceOpticalFlowImageFormatsNV(VkPhysicalDevice physicalDevice, const VkOpticalFlowImageFormatInfoNV* pOpticalFlowImageFormatInfo, uint32_t* pFormatCount, VkOpticalFlowImageFormatPropertiesNV* pImageFormatProperties) {
    BeforeDirect();
    return original.vkGetPhysicalDeviceOpticalFlowImageFormatsNV(physicalDevice, pOpticalFlowImageFormatInfo, pFormatCount, pImageFormatProperties);
}
static VKAPI_ATTR VkResult VKAPI_CALL Wrapped_vkCreateOpticalFlowSessionNV(VkDevice device, const VkOpticalFlowSessionCreateInfoNV* pCreateInfo, const VkAllocationCallbacks* pAllocator, VkOpticalFlowSessionNV* pSession) {
    BeforeDirect();
    return original.vkCreateOpticalFlowSessionNV(device, pCreateInfo, pAllocator, pSession);
}
static VKAPI_ATTR void VKAPI_CALL Wrapped_vkDestroyOpticalFlowSessionNV(VkDevice device, VkOpticalFlowSessionNV session, const VkAllocationCallbacks* pAllocator) {
    BeforeDirect();
    return original.vkDestroyOpticalFlowSessionNV(device, session, pAllocator);
}
static VKAPI_ATTR VkResult VKAPI_CALL Wrapped_vkBindOpticalFlowSessionImageNV(VkDevice device, VkOpticalFlowSessionNV session, VkOpticalFlowSessionBindingPointNV bindingPoint, VkImageView view, VkImageLayout layout) {
    BeforeDirect();
    return original.vkBindOpticalFlowSessionImageNV(device, session, bindingPoint, view, layout);
}
static VKAPI_ATTR void VKAPI_CALL Wrapped_vkCmdOpticalFlowExecuteNV(VkCommandBuffer commandBuffer, VkOpticalFlowSessionNV session, const VkOpticalFlowExecuteInfoNV* pExecuteInfo) {
    if (commandBuffer == Placeholder() && t_passive) [[unlikely]] { FailPassiveSegment(); return; }
    if (commandBuffer == Marker()) [[unlikely]] { FailApart(); return; }
    BeforeDirect();
    return original.vkCmdOpticalFlowExecuteNV(commandBuffer, session, pExecuteInfo);
}
static VKAPI_ATTR void VKAPI_CALL Wrapped_vkCmdBindIndexBuffer2KHR(VkCommandBuffer commandBuffer, VkBuffer buffer, VkDeviceSize offset, VkDeviceSize size, VkIndexType indexType) {
    auto capture = [&](Writer& writer) {
        writer.Command([=] { original.vkCmdBindIndexBuffer2KHR(ResolveCommand(commandBuffer), buffer, offset, size, indexType); });
    };
    if (auto* stream = RecordingStream()) {
        if (stream->Enqueue(capture)) { return; }
    } else if (auto* apart = ApartStream()) [[unlikely]] {
        apart->Enqueue(capture);
        return;
    }
    if (commandBuffer == Placeholder() && t_passive) [[unlikely]] { FailPassiveSegment(); return; }
    if (commandBuffer == Marker()) [[unlikely]] { FailApart(); return; }
    BeforeDirect();
    return original.vkCmdBindIndexBuffer2KHR(commandBuffer, buffer, offset, size, indexType);
}
static VKAPI_ATTR void VKAPI_CALL Wrapped_vkGetRenderingAreaGranularityKHR(VkDevice device, const VkRenderingAreaInfo* pRenderingAreaInfo, VkExtent2D* pGranularity) {
    BeforeDirect();
    return original.vkGetRenderingAreaGranularityKHR(device, pRenderingAreaInfo, pGranularity);
}
static VKAPI_ATTR void VKAPI_CALL Wrapped_vkGetDeviceImageSubresourceLayoutKHR(VkDevice device, const VkDeviceImageSubresourceInfo* pInfo, VkSubresourceLayout2* pLayout) {
    BeforeDirect();
    return original.vkGetDeviceImageSubresourceLayoutKHR(device, pInfo, pLayout);
}
static VKAPI_ATTR void VKAPI_CALL Wrapped_vkGetImageSubresourceLayout2KHR(VkDevice device, VkImage image, const VkImageSubresource2* pSubresource, VkSubresourceLayout2* pLayout) {
    BeforeDirect();
    return original.vkGetImageSubresourceLayout2KHR(device, image, pSubresource, pLayout);
}
static VKAPI_ATTR void VKAPI_CALL Wrapped_vkAntiLagUpdateAMD(VkDevice device, const VkAntiLagDataAMD* pData) {
    BeforeDirect();
    return original.vkAntiLagUpdateAMD(device, pData);
}
static VKAPI_ATTR VkResult VKAPI_CALL Wrapped_vkWaitForPresent2KHR(VkDevice device, VkSwapchainKHR swapchain, const VkPresentWait2InfoKHR* pPresentWait2Info) {
    BeforeDirect();
    return original.vkWaitForPresent2KHR(device, swapchain, pPresentWait2Info);
}
static VKAPI_ATTR VkResult VKAPI_CALL Wrapped_vkCreateShadersEXT(VkDevice device, uint32_t createInfoCount, const VkShaderCreateInfoEXT* pCreateInfos, const VkAllocationCallbacks* pAllocator, VkShaderEXT* pShaders) {
    BeforeDirect();
    return original.vkCreateShadersEXT(device, createInfoCount, pCreateInfos, pAllocator, pShaders);
}
static VKAPI_ATTR void VKAPI_CALL Wrapped_vkDestroyShaderEXT(VkDevice device, VkShaderEXT shader, const VkAllocationCallbacks* pAllocator) {
    BeforeDirect();
    return original.vkDestroyShaderEXT(device, shader, pAllocator);
}
static VKAPI_ATTR VkResult VKAPI_CALL Wrapped_vkGetShaderBinaryDataEXT(VkDevice device, VkShaderEXT shader, size_t* pDataSize, void* pData) {
    BeforeDirect();
    return original.vkGetShaderBinaryDataEXT(device, shader, pDataSize, pData);
}
static VKAPI_ATTR void VKAPI_CALL Wrapped_vkCmdBindShadersEXT(VkCommandBuffer commandBuffer, uint32_t stageCount, const VkShaderStageFlagBits* pStages, const VkShaderEXT* pShaders) {
    auto capture = [&](Writer& writer) {
        auto copied_pStages = writer.Copy(pStages, stageCount);
        auto copied_pShaders = writer.Copy(pShaders, stageCount);
        writer.Command([=] { InvalidateRawState(); original.vkCmdBindShadersEXT(ResolveCommand(commandBuffer), stageCount, copied_pStages, copied_pShaders); });
    };
    if (auto* stream = RecordingStream()) {
        if (stream->Enqueue(capture)) { return; }
    } else if (auto* apart = ApartStream()) [[unlikely]] {
        apart->Enqueue(capture);
        return;
    }
    if (commandBuffer == Placeholder() && t_passive) [[unlikely]] { FailPassiveSegment(); return; }
    if (commandBuffer == Marker()) [[unlikely]] { FailApart(); return; }
    BeforeDirect();
    return original.vkCmdBindShadersEXT(commandBuffer, stageCount, pStages, pShaders);
}
static VKAPI_ATTR void VKAPI_CALL Wrapped_vkCmdSetDepthClampRangeEXT(VkCommandBuffer commandBuffer, VkDepthClampModeEXT depthClampMode, const VkDepthClampRangeEXT* pDepthClampRange) {
    auto capture = [&](Writer& writer) {
        auto copied_pDepthClampRange = writer.Copy(pDepthClampRange, 1);
        writer.Command([=] { InvalidateRawState(); original.vkCmdSetDepthClampRangeEXT(ResolveCommand(commandBuffer), depthClampMode, copied_pDepthClampRange); });
    };
    if (auto* stream = RecordingStream()) {
        if (stream->Enqueue(capture)) { return; }
    } else if (auto* apart = ApartStream()) [[unlikely]] {
        apart->Enqueue(capture);
        return;
    }
    if (commandBuffer == Placeholder() && t_passive) [[unlikely]] { FailPassiveSegment(); return; }
    if (commandBuffer == Marker()) [[unlikely]] { FailApart(); return; }
    BeforeDirect();
    return original.vkCmdSetDepthClampRangeEXT(commandBuffer, depthClampMode, pDepthClampRange);
}
static VKAPI_ATTR VkResult VKAPI_CALL Wrapped_vkCreatePipelineBinariesKHR(VkDevice device, const VkPipelineBinaryCreateInfoKHR* pCreateInfo, const VkAllocationCallbacks* pAllocator, VkPipelineBinaryHandlesInfoKHR* pBinaries) {
    BeforeDirect();
    return original.vkCreatePipelineBinariesKHR(device, pCreateInfo, pAllocator, pBinaries);
}
static VKAPI_ATTR void VKAPI_CALL Wrapped_vkDestroyPipelineBinaryKHR(VkDevice device, VkPipelineBinaryKHR pipelineBinary, const VkAllocationCallbacks* pAllocator) {
    BeforeDirect();
    return original.vkDestroyPipelineBinaryKHR(device, pipelineBinary, pAllocator);
}
static VKAPI_ATTR VkResult VKAPI_CALL Wrapped_vkGetPipelineKeyKHR(VkDevice device, const VkPipelineCreateInfoKHR* pPipelineCreateInfo, VkPipelineBinaryKeyKHR* pPipelineKey) {
    BeforeDirect();
    return original.vkGetPipelineKeyKHR(device, pPipelineCreateInfo, pPipelineKey);
}
static VKAPI_ATTR VkResult VKAPI_CALL Wrapped_vkGetPipelineBinaryDataKHR(VkDevice device, const VkPipelineBinaryDataInfoKHR* pInfo, VkPipelineBinaryKeyKHR* pPipelineBinaryKey, size_t* pPipelineBinaryDataSize, void* pPipelineBinaryData) {
    BeforeDirect();
    return original.vkGetPipelineBinaryDataKHR(device, pInfo, pPipelineBinaryKey, pPipelineBinaryDataSize, pPipelineBinaryData);
}
static VKAPI_ATTR VkResult VKAPI_CALL Wrapped_vkReleaseCapturedPipelineDataKHR(VkDevice device, const VkReleaseCapturedPipelineDataInfoKHR* pInfo, const VkAllocationCallbacks* pAllocator) {
    BeforeDirect();
    return original.vkReleaseCapturedPipelineDataKHR(device, pInfo, pAllocator);
}
static VKAPI_ATTR VkResult VKAPI_CALL Wrapped_vkGetFramebufferTilePropertiesQCOM(VkDevice device, VkFramebuffer framebuffer, uint32_t* pPropertiesCount, VkTilePropertiesQCOM* pProperties) {
    BeforeDirect();
    return original.vkGetFramebufferTilePropertiesQCOM(device, framebuffer, pPropertiesCount, pProperties);
}
static VKAPI_ATTR VkResult VKAPI_CALL Wrapped_vkGetDynamicRenderingTilePropertiesQCOM(VkDevice device, const VkRenderingInfo* pRenderingInfo, VkTilePropertiesQCOM* pProperties) {
    BeforeDirect();
    return original.vkGetDynamicRenderingTilePropertiesQCOM(device, pRenderingInfo, pProperties);
}
static VKAPI_ATTR VkResult VKAPI_CALL Wrapped_vkReleaseSwapchainImagesKHR(VkDevice device, const VkReleaseSwapchainImagesInfoKHR* pReleaseInfo) {
    BeforeDirect();
    return original.vkReleaseSwapchainImagesKHR(device, pReleaseInfo);
}
static VKAPI_ATTR VkResult VKAPI_CALL Wrapped_vkGetPhysicalDeviceCooperativeVectorPropertiesNV(VkPhysicalDevice physicalDevice, uint32_t* pPropertyCount, VkCooperativeVectorPropertiesNV* pProperties) {
    BeforeDirect();
    return original.vkGetPhysicalDeviceCooperativeVectorPropertiesNV(physicalDevice, pPropertyCount, pProperties);
}
static VKAPI_ATTR VkResult VKAPI_CALL Wrapped_vkConvertCooperativeVectorMatrixNV(VkDevice device, const VkConvertCooperativeVectorMatrixInfoNV* pInfo) {
    BeforeDirect();
    return original.vkConvertCooperativeVectorMatrixNV(device, pInfo);
}
static VKAPI_ATTR void VKAPI_CALL Wrapped_vkCmdConvertCooperativeVectorMatrixNV(VkCommandBuffer commandBuffer, uint32_t infoCount, const VkConvertCooperativeVectorMatrixInfoNV* pInfos) {
    if (commandBuffer == Placeholder() && t_passive) [[unlikely]] { FailPassiveSegment(); return; }
    if (commandBuffer == Marker()) [[unlikely]] { FailApart(); return; }
    BeforeDirect();
    return original.vkCmdConvertCooperativeVectorMatrixNV(commandBuffer, infoCount, pInfos);
}
static VKAPI_ATTR VkResult VKAPI_CALL Wrapped_vkSetLatencySleepModeNV(VkDevice device, VkSwapchainKHR swapchain, const VkLatencySleepModeInfoNV* pSleepModeInfo) {
    BeforeDirect();
    return original.vkSetLatencySleepModeNV(device, swapchain, pSleepModeInfo);
}
static VKAPI_ATTR VkResult VKAPI_CALL Wrapped_vkLatencySleepNV(VkDevice device, VkSwapchainKHR swapchain, const VkLatencySleepInfoNV* pSleepInfo) {
    BeforeDirect();
    return original.vkLatencySleepNV(device, swapchain, pSleepInfo);
}
static VKAPI_ATTR void VKAPI_CALL Wrapped_vkSetLatencyMarkerNV(VkDevice device, VkSwapchainKHR swapchain, const VkSetLatencyMarkerInfoNV* pLatencyMarkerInfo) {
    BeforeDirect();
    return original.vkSetLatencyMarkerNV(device, swapchain, pLatencyMarkerInfo);
}
static VKAPI_ATTR void VKAPI_CALL Wrapped_vkGetLatencyTimingsNV(VkDevice device, VkSwapchainKHR swapchain, VkGetLatencyMarkerInfoNV* pLatencyMarkerInfo) {
    BeforeDirect();
    return original.vkGetLatencyTimingsNV(device, swapchain, pLatencyMarkerInfo);
}
static VKAPI_ATTR void VKAPI_CALL Wrapped_vkQueueNotifyOutOfBandNV(VkQueue queue, const VkOutOfBandQueueTypeInfoNV* pQueueTypeInfo) {
    BeforeDirect();
    return original.vkQueueNotifyOutOfBandNV(queue, pQueueTypeInfo);
}
static VKAPI_ATTR VkResult VKAPI_CALL Wrapped_vkGetPhysicalDeviceCooperativeMatrixPropertiesKHR(VkPhysicalDevice physicalDevice, uint32_t* pPropertyCount, VkCooperativeMatrixPropertiesKHR* pProperties) {
    BeforeDirect();
    return original.vkGetPhysicalDeviceCooperativeMatrixPropertiesKHR(physicalDevice, pPropertyCount, pProperties);
}
static VKAPI_ATTR VkResult VKAPI_CALL Wrapped_vkCreateDataGraphPipelinesARM(VkDevice               device, VkDeferredOperationKHR deferredOperation, VkPipelineCache        pipelineCache, uint32_t               createInfoCount, const VkDataGraphPipelineCreateInfoARM* pCreateInfos, const VkAllocationCallbacks* pAllocator, VkPipeline*     pPipelines) {
    BeforeDirect();
    return original.vkCreateDataGraphPipelinesARM(device, deferredOperation, pipelineCache, createInfoCount, pCreateInfos, pAllocator, pPipelines);
}
static VKAPI_ATTR VkResult VKAPI_CALL Wrapped_vkCreateDataGraphPipelineSessionARM(VkDevice                                     device, const VkDataGraphPipelineSessionCreateInfoARM*   pCreateInfo, const VkAllocationCallbacks* pAllocator, VkDataGraphPipelineSessionARM*                   pSession) {
    BeforeDirect();
    return original.vkCreateDataGraphPipelineSessionARM(device, pCreateInfo, pAllocator, pSession);
}
static VKAPI_ATTR VkResult VKAPI_CALL Wrapped_vkGetDataGraphPipelineSessionBindPointRequirementsARM(VkDevice device, const VkDataGraphPipelineSessionBindPointRequirementsInfoARM* pInfo, uint32_t* pBindPointRequirementCount, VkDataGraphPipelineSessionBindPointRequirementARM* pBindPointRequirements) {
    BeforeDirect();
    return original.vkGetDataGraphPipelineSessionBindPointRequirementsARM(device, pInfo, pBindPointRequirementCount, pBindPointRequirements);
}
static VKAPI_ATTR void VKAPI_CALL Wrapped_vkGetDataGraphPipelineSessionMemoryRequirementsARM(VkDevice device, const VkDataGraphPipelineSessionMemoryRequirementsInfoARM* pInfo, VkMemoryRequirements2* pMemoryRequirements) {
    BeforeDirect();
    return original.vkGetDataGraphPipelineSessionMemoryRequirementsARM(device, pInfo, pMemoryRequirements);
}
static VKAPI_ATTR VkResult VKAPI_CALL Wrapped_vkBindDataGraphPipelineSessionMemoryARM(VkDevice device, uint32_t bindInfoCount, const VkBindDataGraphPipelineSessionMemoryInfoARM* pBindInfos) {
    BeforeDirect();
    return original.vkBindDataGraphPipelineSessionMemoryARM(device, bindInfoCount, pBindInfos);
}
static VKAPI_ATTR void VKAPI_CALL Wrapped_vkDestroyDataGraphPipelineSessionARM(VkDevice device, VkDataGraphPipelineSessionARM session, const VkAllocationCallbacks* pAllocator) {
    BeforeDirect();
    return original.vkDestroyDataGraphPipelineSessionARM(device, session, pAllocator);
}
static VKAPI_ATTR void VKAPI_CALL Wrapped_vkCmdDispatchDataGraphARM(VkCommandBuffer commandBuffer, VkDataGraphPipelineSessionARM session, const VkDataGraphPipelineDispatchInfoARM* pInfo) {
    ++g_writing_calls;
    auto capture = [&](Writer& writer) {
        auto copied_pInfo = writer.Copy(pInfo, 1);
        writer.Command([=] { original.vkCmdDispatchDataGraphARM(ResolveCommand(commandBuffer), session, copied_pInfo); });
    };
    if (auto* stream = RecordingStream()) {
        if (stream->Enqueue(capture)) { return; }
    } else if (auto* apart = ApartStream()) [[unlikely]] {
        apart->Enqueue(capture);
        return;
    }
    if (commandBuffer == Placeholder() && t_passive) [[unlikely]] { FailPassiveSegment(); return; }
    if (commandBuffer == Marker()) [[unlikely]] { FailApart(); return; }
    BeforeDirect();
    return original.vkCmdDispatchDataGraphARM(commandBuffer, session, pInfo);
}
static VKAPI_ATTR VkResult VKAPI_CALL Wrapped_vkGetDataGraphPipelineAvailablePropertiesARM(VkDevice device, const VkDataGraphPipelineInfoARM* pPipelineInfo, uint32_t* pPropertiesCount, VkDataGraphPipelinePropertyARM* pProperties) {
    BeforeDirect();
    return original.vkGetDataGraphPipelineAvailablePropertiesARM(device, pPipelineInfo, pPropertiesCount, pProperties);
}
static VKAPI_ATTR VkResult VKAPI_CALL Wrapped_vkGetDataGraphPipelinePropertiesARM(VkDevice                          device, const VkDataGraphPipelineInfoARM* pPipelineInfo, uint32_t                          propertiesCount, VkDataGraphPipelinePropertyQueryResultARM* pProperties) {
    BeforeDirect();
    return original.vkGetDataGraphPipelinePropertiesARM(device, pPipelineInfo, propertiesCount, pProperties);
}
static VKAPI_ATTR VkResult VKAPI_CALL Wrapped_vkGetPhysicalDeviceQueueFamilyDataGraphPropertiesARM(VkPhysicalDevice                     physicalDevice, uint32_t                             queueFamilyIndex, uint32_t*                            pQueueFamilyDataGraphPropertyCount, VkQueueFamilyDataGraphPropertiesARM* pQueueFamilyDataGraphProperties) {
    BeforeDirect();
    return original.vkGetPhysicalDeviceQueueFamilyDataGraphPropertiesARM(physicalDevice, queueFamilyIndex, pQueueFamilyDataGraphPropertyCount, pQueueFamilyDataGraphProperties);
}
static VKAPI_ATTR void VKAPI_CALL Wrapped_vkGetPhysicalDeviceQueueFamilyDataGraphProcessingEnginePropertiesARM(VkPhysicalDevice                                 physicalDevice, const VkPhysicalDeviceQueueFamilyDataGraphProcessingEngineInfoARM* pQueueFamilyDataGraphProcessingEngineInfo, VkQueueFamilyDataGraphProcessingEnginePropertiesARM*               pQueueFamilyDataGraphProcessingEngineProperties) {
    BeforeDirect();
    return original.vkGetPhysicalDeviceQueueFamilyDataGraphProcessingEnginePropertiesARM(physicalDevice, pQueueFamilyDataGraphProcessingEngineInfo, pQueueFamilyDataGraphProcessingEngineProperties);
}
static VKAPI_ATTR void VKAPI_CALL Wrapped_vkCmdSetAttachmentFeedbackLoopEnableEXT(VkCommandBuffer commandBuffer, VkImageAspectFlags aspectMask) {
    auto capture = [&](Writer& writer) {
        writer.Command([=] { InvalidateRawState(); original.vkCmdSetAttachmentFeedbackLoopEnableEXT(ResolveCommand(commandBuffer), aspectMask); });
    };
    if (auto* stream = RecordingStream()) {
        if (stream->Enqueue(capture)) { return; }
    } else if (auto* apart = ApartStream()) [[unlikely]] {
        apart->Enqueue(capture);
        return;
    }
    if (commandBuffer == Placeholder() && t_passive) [[unlikely]] { FailPassiveSegment(); return; }
    if (commandBuffer == Marker()) [[unlikely]] { FailApart(); return; }
    BeforeDirect();
    return original.vkCmdSetAttachmentFeedbackLoopEnableEXT(commandBuffer, aspectMask);
}
#if defined( VK_USE_PLATFORM_SCREEN_QNX )
static VKAPI_ATTR VkResult VKAPI_CALL Wrapped_vkGetScreenBufferPropertiesQNX(VkDevice device, const struct _screen_buffer* buffer, VkScreenBufferPropertiesQNX* pProperties) {
    BeforeDirect();
    return original.vkGetScreenBufferPropertiesQNX(device, buffer, pProperties);
}
#else
#endif /*VK_USE_PLATFORM_SCREEN_QNX*/
static VKAPI_ATTR void VKAPI_CALL Wrapped_vkCmdSetLineStippleKHR(VkCommandBuffer commandBuffer, uint32_t lineStippleFactor, uint16_t lineStipplePattern) {
    auto capture = [&](Writer& writer) {
        writer.Command([=] { InvalidateRawState(); original.vkCmdSetLineStippleKHR(ResolveCommand(commandBuffer), lineStippleFactor, lineStipplePattern); });
    };
    if (auto* stream = RecordingStream()) {
        if (stream->Enqueue(capture)) { return; }
    } else if (auto* apart = ApartStream()) [[unlikely]] {
        apart->Enqueue(capture);
        return;
    }
    if (commandBuffer == Placeholder() && t_passive) [[unlikely]] { FailPassiveSegment(); return; }
    if (commandBuffer == Marker()) [[unlikely]] { FailApart(); return; }
    BeforeDirect();
    return original.vkCmdSetLineStippleKHR(commandBuffer, lineStippleFactor, lineStipplePattern);
}
static VKAPI_ATTR VkResult VKAPI_CALL Wrapped_vkGetPhysicalDeviceCalibrateableTimeDomainsKHR(VkPhysicalDevice physicalDevice, uint32_t* pTimeDomainCount, VkTimeDomainKHR* pTimeDomains) {
    BeforeDirect();
    return original.vkGetPhysicalDeviceCalibrateableTimeDomainsKHR(physicalDevice, pTimeDomainCount, pTimeDomains);
}
static VKAPI_ATTR VkResult VKAPI_CALL Wrapped_vkGetCalibratedTimestampsKHR(VkDevice device, uint32_t timestampCount, const VkCalibratedTimestampInfoKHR* pTimestampInfos, uint64_t* pTimestamps, uint64_t* pMaxDeviation) {
    BeforeDirect();
    return original.vkGetCalibratedTimestampsKHR(device, timestampCount, pTimestampInfos, pTimestamps, pMaxDeviation);
}
static VKAPI_ATTR void VKAPI_CALL Wrapped_vkCmdBindDescriptorSets2KHR(VkCommandBuffer commandBuffer, const VkBindDescriptorSetsInfo*   pBindDescriptorSetsInfo) {
    if (commandBuffer == Placeholder() && t_passive) [[unlikely]] { FailPassiveSegment(); return; }
    if (commandBuffer == Marker()) [[unlikely]] { FailApart(); return; }
    BeforeDirect();
    return original.vkCmdBindDescriptorSets2KHR(commandBuffer, pBindDescriptorSetsInfo);
}
static VKAPI_ATTR void VKAPI_CALL Wrapped_vkCmdPushConstants2KHR(VkCommandBuffer commandBuffer, const VkPushConstantsInfo*        pPushConstantsInfo) {
    if (commandBuffer == Placeholder() && t_passive) [[unlikely]] { FailPassiveSegment(); return; }
    if (commandBuffer == Marker()) [[unlikely]] { FailApart(); return; }
    BeforeDirect();
    return original.vkCmdPushConstants2KHR(commandBuffer, pPushConstantsInfo);
}
static VKAPI_ATTR void VKAPI_CALL Wrapped_vkCmdPushDescriptorSet2KHR(VkCommandBuffer commandBuffer, const VkPushDescriptorSetInfo*    pPushDescriptorSetInfo) {
    if (commandBuffer == Placeholder() && t_passive) [[unlikely]] { FailPassiveSegment(); return; }
    if (commandBuffer == Marker()) [[unlikely]] { FailApart(); return; }
    BeforeDirect();
    return original.vkCmdPushDescriptorSet2KHR(commandBuffer, pPushDescriptorSetInfo);
}
static VKAPI_ATTR void VKAPI_CALL Wrapped_vkCmdPushDescriptorSetWithTemplate2KHR(VkCommandBuffer commandBuffer, const VkPushDescriptorSetWithTemplateInfo* pPushDescriptorSetWithTemplateInfo) {
    if (commandBuffer == Placeholder() && t_passive) [[unlikely]] { FailPassiveSegment(); return; }
    if (commandBuffer == Marker()) [[unlikely]] { FailApart(); return; }
    BeforeDirect();
    return original.vkCmdPushDescriptorSetWithTemplate2KHR(commandBuffer, pPushDescriptorSetWithTemplateInfo);
}
static VKAPI_ATTR void VKAPI_CALL Wrapped_vkCmdSetDescriptorBufferOffsets2EXT(VkCommandBuffer commandBuffer, const VkSetDescriptorBufferOffsetsInfoEXT* pSetDescriptorBufferOffsetsInfo) {
    if (commandBuffer == Placeholder() && t_passive) [[unlikely]] { FailPassiveSegment(); return; }
    if (commandBuffer == Marker()) [[unlikely]] { FailApart(); return; }
    BeforeDirect();
    return original.vkCmdSetDescriptorBufferOffsets2EXT(commandBuffer, pSetDescriptorBufferOffsetsInfo);
}
static VKAPI_ATTR void VKAPI_CALL Wrapped_vkCmdBindDescriptorBufferEmbeddedSamplers2EXT(VkCommandBuffer commandBuffer, const VkBindDescriptorBufferEmbeddedSamplersInfoEXT* pBindDescriptorBufferEmbeddedSamplersInfo) {
    auto capture = [&](Writer& writer) {
        auto copied_pBindDescriptorBufferEmbeddedSamplersInfo = writer.Copy(pBindDescriptorBufferEmbeddedSamplersInfo, 1);
        writer.Command([=] { original.vkCmdBindDescriptorBufferEmbeddedSamplers2EXT(ResolveCommand(commandBuffer), copied_pBindDescriptorBufferEmbeddedSamplersInfo); });
    };
    if (auto* stream = RecordingStream()) {
        if (stream->Enqueue(capture)) { return; }
    } else if (auto* apart = ApartStream()) [[unlikely]] {
        apart->Enqueue(capture);
        return;
    }
    if (commandBuffer == Placeholder() && t_passive) [[unlikely]] { FailPassiveSegment(); return; }
    if (commandBuffer == Marker()) [[unlikely]] { FailApart(); return; }
    BeforeDirect();
    return original.vkCmdBindDescriptorBufferEmbeddedSamplers2EXT(commandBuffer, pBindDescriptorBufferEmbeddedSamplersInfo);
}
static VKAPI_ATTR void VKAPI_CALL Wrapped_vkCmdBindTileMemoryQCOM(VkCommandBuffer commandBuffer, const VkTileMemoryBindInfoQCOM* pTileMemoryBindInfo) {
    auto capture = [&](Writer& writer) {
        auto copied_pTileMemoryBindInfo = writer.Copy(pTileMemoryBindInfo, 1);
        writer.Command([=] { original.vkCmdBindTileMemoryQCOM(ResolveCommand(commandBuffer), copied_pTileMemoryBindInfo); });
    };
    if (auto* stream = RecordingStream()) {
        if (stream->Enqueue(capture)) { return; }
    } else if (auto* apart = ApartStream()) [[unlikely]] {
        apart->Enqueue(capture);
        return;
    }
    if (commandBuffer == Placeholder() && t_passive) [[unlikely]] { FailPassiveSegment(); return; }
    if (commandBuffer == Marker()) [[unlikely]] { FailApart(); return; }
    BeforeDirect();
    return original.vkCmdBindTileMemoryQCOM(commandBuffer, pTileMemoryBindInfo);
}
static VKAPI_ATTR void VKAPI_CALL Wrapped_vkCmdCopyMemoryIndirectKHR(VkCommandBuffer commandBuffer, const VkCopyMemoryIndirectInfoKHR* pCopyMemoryIndirectInfo) {
    ++g_writing_calls;
    auto capture = [&](Writer& writer) {
        auto copied_pCopyMemoryIndirectInfo = writer.Copy(pCopyMemoryIndirectInfo, 1);
        writer.Command([=] { original.vkCmdCopyMemoryIndirectKHR(ResolveCommand(commandBuffer), copied_pCopyMemoryIndirectInfo); });
    };
    if (auto* stream = RecordingStream()) {
        if (stream->Enqueue(capture)) { return; }
    } else if (auto* apart = ApartStream()) [[unlikely]] {
        apart->Enqueue(capture);
        return;
    }
    if (commandBuffer == Placeholder() && t_passive) [[unlikely]] { FailPassiveSegment(); return; }
    if (commandBuffer == Marker()) [[unlikely]] { FailApart(); return; }
    BeforeDirect();
    return original.vkCmdCopyMemoryIndirectKHR(commandBuffer, pCopyMemoryIndirectInfo);
}
static VKAPI_ATTR void VKAPI_CALL Wrapped_vkCmdCopyMemoryToImageIndirectKHR(VkCommandBuffer commandBuffer, const VkCopyMemoryToImageIndirectInfoKHR* pCopyMemoryToImageIndirectInfo) {
    ++g_writing_calls;
    if (commandBuffer == Placeholder() && t_passive) [[unlikely]] { FailPassiveSegment(); return; }
    if (commandBuffer == Marker()) [[unlikely]] { FailApart(); return; }
    BeforeDirect();
    return original.vkCmdCopyMemoryToImageIndirectKHR(commandBuffer, pCopyMemoryToImageIndirectInfo);
}
static VKAPI_ATTR void VKAPI_CALL Wrapped_vkCmdDecompressMemoryEXT(VkCommandBuffer commandBuffer, const VkDecompressMemoryInfoEXT* pDecompressMemoryInfoEXT) {
    if (commandBuffer == Placeholder() && t_passive) [[unlikely]] { FailPassiveSegment(); return; }
    if (commandBuffer == Marker()) [[unlikely]] { FailApart(); return; }
    BeforeDirect();
    return original.vkCmdDecompressMemoryEXT(commandBuffer, pDecompressMemoryInfoEXT);
}
static VKAPI_ATTR void VKAPI_CALL Wrapped_vkCmdDecompressMemoryIndirectCountEXT(VkCommandBuffer commandBuffer, VkMemoryDecompressionMethodFlagsEXT decompressionMethod, VkDeviceAddress indirectCommandsAddress, VkDeviceAddress indirectCommandsCountAddress, uint32_t maxDecompressionCount, uint32_t stride) {
    auto capture = [&](Writer& writer) {
        writer.Command([=] { original.vkCmdDecompressMemoryIndirectCountEXT(ResolveCommand(commandBuffer), decompressionMethod, indirectCommandsAddress, indirectCommandsCountAddress, maxDecompressionCount, stride); });
    };
    if (auto* stream = RecordingStream()) {
        if (stream->Enqueue(capture)) { return; }
    } else if (auto* apart = ApartStream()) [[unlikely]] {
        apart->Enqueue(capture);
        return;
    }
    if (commandBuffer == Placeholder() && t_passive) [[unlikely]] { FailPassiveSegment(); return; }
    if (commandBuffer == Marker()) [[unlikely]] { FailApart(); return; }
    BeforeDirect();
    return original.vkCmdDecompressMemoryIndirectCountEXT(commandBuffer, decompressionMethod, indirectCommandsAddress, indirectCommandsCountAddress, maxDecompressionCount, stride);
}
static VKAPI_ATTR VkResult VKAPI_CALL Wrapped_vkCreateExternalComputeQueueNV(VkDevice device, const VkExternalComputeQueueCreateInfoNV* pCreateInfo, const VkAllocationCallbacks* pAllocator, VkExternalComputeQueueNV* pExternalQueue) {
    BeforeDirect();
    return original.vkCreateExternalComputeQueueNV(device, pCreateInfo, pAllocator, pExternalQueue);
}
static VKAPI_ATTR void VKAPI_CALL Wrapped_vkDestroyExternalComputeQueueNV(VkDevice device, VkExternalComputeQueueNV externalQueue, const VkAllocationCallbacks* pAllocator) {
    BeforeDirect();
    return original.vkDestroyExternalComputeQueueNV(device, externalQueue, pAllocator);
}
static VKAPI_ATTR void VKAPI_CALL Wrapped_vkGetExternalComputeQueueDataNV(VkExternalComputeQueueNV externalQueue, VkExternalComputeQueueDataParamsNV* params, void* pData) {
    BeforeDirect();
    return original.vkGetExternalComputeQueueDataNV(externalQueue, params, pData);
}
static VKAPI_ATTR void VKAPI_CALL Wrapped_vkGetClusterAccelerationStructureBuildSizesNV(VkDevice device, const VkClusterAccelerationStructureInputInfoNV* pInfo, VkAccelerationStructureBuildSizesInfoKHR* pSizeInfo) {
    BeforeDirect();
    return original.vkGetClusterAccelerationStructureBuildSizesNV(device, pInfo, pSizeInfo);
}
static VKAPI_ATTR void VKAPI_CALL Wrapped_vkCmdBuildClusterAccelerationStructureIndirectNV(VkCommandBuffer                     commandBuffer, const VkClusterAccelerationStructureCommandsInfoNV*  pCommandInfos) {
    if (commandBuffer == Placeholder() && t_passive) [[unlikely]] { FailPassiveSegment(); return; }
    if (commandBuffer == Marker()) [[unlikely]] { FailApart(); return; }
    BeforeDirect();
    return original.vkCmdBuildClusterAccelerationStructureIndirectNV(commandBuffer, pCommandInfos);
}
static VKAPI_ATTR void VKAPI_CALL Wrapped_vkGetPartitionedAccelerationStructuresBuildSizesNV(VkDevice device, const VkPartitionedAccelerationStructureInstancesInputNV* pInfo, VkAccelerationStructureBuildSizesInfoKHR*                  pSizeInfo) {
    BeforeDirect();
    return original.vkGetPartitionedAccelerationStructuresBuildSizesNV(device, pInfo, pSizeInfo);
}
static VKAPI_ATTR void VKAPI_CALL Wrapped_vkCmdBuildPartitionedAccelerationStructuresNV(VkCommandBuffer                     commandBuffer, const VkBuildPartitionedAccelerationStructureInfoNV*  pBuildInfo) {
    if (commandBuffer == Placeholder() && t_passive) [[unlikely]] { FailPassiveSegment(); return; }
    if (commandBuffer == Marker()) [[unlikely]] { FailApart(); return; }
    BeforeDirect();
    return original.vkCmdBuildPartitionedAccelerationStructuresNV(commandBuffer, pBuildInfo);
}
static VKAPI_ATTR void VKAPI_CALL Wrapped_vkGetGeneratedCommandsMemoryRequirementsEXT(VkDevice device, const VkGeneratedCommandsMemoryRequirementsInfoEXT* pInfo, VkMemoryRequirements2* pMemoryRequirements) {
    BeforeDirect();
    return original.vkGetGeneratedCommandsMemoryRequirementsEXT(device, pInfo, pMemoryRequirements);
}
static VKAPI_ATTR void VKAPI_CALL Wrapped_vkCmdPreprocessGeneratedCommandsEXT(VkCommandBuffer commandBuffer, const VkGeneratedCommandsInfoEXT* pGeneratedCommandsInfo, VkCommandBuffer stateCommandBuffer) {
    auto capture = [&](Writer& writer) {
        auto copied_pGeneratedCommandsInfo = writer.Copy(pGeneratedCommandsInfo, 1);
        writer.Command([=] { original.vkCmdPreprocessGeneratedCommandsEXT(ResolveCommand(commandBuffer), copied_pGeneratedCommandsInfo, stateCommandBuffer); });
    };
    if (auto* stream = RecordingStream()) {
        if (stream->Enqueue(capture)) { return; }
    } else if (auto* apart = ApartStream()) [[unlikely]] {
        apart->Enqueue(capture);
        return;
    }
    if (commandBuffer == Placeholder() && t_passive) [[unlikely]] { FailPassiveSegment(); return; }
    if (commandBuffer == Marker()) [[unlikely]] { FailApart(); return; }
    BeforeDirect();
    return original.vkCmdPreprocessGeneratedCommandsEXT(commandBuffer, pGeneratedCommandsInfo, stateCommandBuffer);
}
static VKAPI_ATTR void VKAPI_CALL Wrapped_vkCmdExecuteGeneratedCommandsEXT(VkCommandBuffer commandBuffer, VkBool32 isPreprocessed, const VkGeneratedCommandsInfoEXT* pGeneratedCommandsInfo) {
    auto capture = [&](Writer& writer) {
        auto copied_pGeneratedCommandsInfo = writer.Copy(pGeneratedCommandsInfo, 1);
        writer.Command([=] { InvalidateRawState(); original.vkCmdExecuteGeneratedCommandsEXT(ResolveCommand(commandBuffer), isPreprocessed, copied_pGeneratedCommandsInfo); });
    };
    if (auto* stream = RecordingStream()) {
        if (stream->Enqueue(capture)) { return; }
    } else if (auto* apart = ApartStream()) [[unlikely]] {
        apart->Enqueue(capture);
        return;
    }
    if (commandBuffer == Placeholder() && t_passive) [[unlikely]] { FailPassiveSegment(); return; }
    if (commandBuffer == Marker()) [[unlikely]] { FailApart(); return; }
    BeforeDirect();
    return original.vkCmdExecuteGeneratedCommandsEXT(commandBuffer, isPreprocessed, pGeneratedCommandsInfo);
}
static VKAPI_ATTR VkResult VKAPI_CALL Wrapped_vkCreateIndirectCommandsLayoutEXT(VkDevice device, const VkIndirectCommandsLayoutCreateInfoEXT* pCreateInfo, const VkAllocationCallbacks* pAllocator, VkIndirectCommandsLayoutEXT* pIndirectCommandsLayout) {
    BeforeDirect();
    return original.vkCreateIndirectCommandsLayoutEXT(device, pCreateInfo, pAllocator, pIndirectCommandsLayout);
}
static VKAPI_ATTR void VKAPI_CALL Wrapped_vkDestroyIndirectCommandsLayoutEXT(VkDevice device, VkIndirectCommandsLayoutEXT indirectCommandsLayout, const VkAllocationCallbacks* pAllocator) {
    BeforeDirect();
    return original.vkDestroyIndirectCommandsLayoutEXT(device, indirectCommandsLayout, pAllocator);
}
static VKAPI_ATTR VkResult VKAPI_CALL Wrapped_vkCreateIndirectExecutionSetEXT(VkDevice device, const VkIndirectExecutionSetCreateInfoEXT* pCreateInfo, const VkAllocationCallbacks* pAllocator, VkIndirectExecutionSetEXT* pIndirectExecutionSet) {
    BeforeDirect();
    return original.vkCreateIndirectExecutionSetEXT(device, pCreateInfo, pAllocator, pIndirectExecutionSet);
}
static VKAPI_ATTR void VKAPI_CALL Wrapped_vkDestroyIndirectExecutionSetEXT(VkDevice device, VkIndirectExecutionSetEXT indirectExecutionSet, const VkAllocationCallbacks* pAllocator) {
    BeforeDirect();
    return original.vkDestroyIndirectExecutionSetEXT(device, indirectExecutionSet, pAllocator);
}
static VKAPI_ATTR void VKAPI_CALL Wrapped_vkUpdateIndirectExecutionSetPipelineEXT(VkDevice device, VkIndirectExecutionSetEXT indirectExecutionSet, uint32_t executionSetWriteCount, const VkWriteIndirectExecutionSetPipelineEXT* pExecutionSetWrites) {
    BeforeDirect();
    return original.vkUpdateIndirectExecutionSetPipelineEXT(device, indirectExecutionSet, executionSetWriteCount, pExecutionSetWrites);
}
static VKAPI_ATTR void VKAPI_CALL Wrapped_vkUpdateIndirectExecutionSetShaderEXT(VkDevice device, VkIndirectExecutionSetEXT indirectExecutionSet, uint32_t executionSetWriteCount, const VkWriteIndirectExecutionSetShaderEXT* pExecutionSetWrites) {
    BeforeDirect();
    return original.vkUpdateIndirectExecutionSetShaderEXT(device, indirectExecutionSet, executionSetWriteCount, pExecutionSetWrites);
}
#if defined( VK_USE_PLATFORM_OHOS )
static VKAPI_ATTR VkResult VKAPI_CALL Wrapped_vkCreateSurfaceOHOS(VkInstance instance, const VkSurfaceCreateInfoOHOS* pCreateInfo, const VkAllocationCallbacks* pAllocator, VkSurfaceKHR* pSurface) {
    BeforeDirect();
    return original.vkCreateSurfaceOHOS(instance, pCreateInfo, pAllocator, pSurface);
}
#else
#endif /*VK_USE_PLATFORM_OHOS*/
#if defined( VK_USE_PLATFORM_OHOS )
static VKAPI_ATTR VkResult VKAPI_CALL Wrapped_vkGetSwapchainGrallocUsageOHOS(VkDevice device, VkFormat format, VkImageUsageFlags imageUsage, uint64_t* grallocUsage) {
    BeforeDirect();
    return original.vkGetSwapchainGrallocUsageOHOS(device, format, imageUsage, grallocUsage);
}
static VKAPI_ATTR VkResult VKAPI_CALL Wrapped_vkAcquireImageOHOS(VkDevice device, VkImage image, int32_t nativeFenceFd, VkSemaphore semaphore, VkFence fence) {
    BeforeDirect();
    return original.vkAcquireImageOHOS(device, image, nativeFenceFd, semaphore, fence);
}
static VKAPI_ATTR VkResult VKAPI_CALL Wrapped_vkQueueSignalReleaseImageOHOS(VkQueue queue, uint32_t waitSemaphoreCount, const VkSemaphore* pWaitSemaphores, VkImage image, int32_t* pNativeFenceFd) {
    BeforeDirect();
    return original.vkQueueSignalReleaseImageOHOS(queue, waitSemaphoreCount, pWaitSemaphores, image, pNativeFenceFd);
}
#else
#endif /*VK_USE_PLATFORM_OHOS*/
static VKAPI_ATTR VkResult VKAPI_CALL Wrapped_vkGetPhysicalDeviceCooperativeMatrixFlexibleDimensionsPropertiesNV(VkPhysicalDevice physicalDevice, uint32_t* pPropertyCount, VkCooperativeMatrixFlexibleDimensionsPropertiesNV* pProperties) {
    BeforeDirect();
    return original.vkGetPhysicalDeviceCooperativeMatrixFlexibleDimensionsPropertiesNV(physicalDevice, pPropertyCount, pProperties);
}
#if defined( VK_USE_PLATFORM_METAL_EXT )
static VKAPI_ATTR VkResult VKAPI_CALL Wrapped_vkGetMemoryMetalHandleEXT(VkDevice device, const VkMemoryGetMetalHandleInfoEXT* pGetMetalHandleInfo, void** pHandle) {
    BeforeDirect();
    return original.vkGetMemoryMetalHandleEXT(device, pGetMetalHandleInfo, pHandle);
}
static VKAPI_ATTR VkResult VKAPI_CALL Wrapped_vkGetMemoryMetalHandlePropertiesEXT(VkDevice device, VkExternalMemoryHandleTypeFlagBits handleType, const void* pHandle, VkMemoryMetalHandlePropertiesEXT* pMemoryMetalHandleProperties) {
    BeforeDirect();
    return original.vkGetMemoryMetalHandlePropertiesEXT(device, handleType, pHandle, pMemoryMetalHandleProperties);
}
#else
#endif /*VK_USE_PLATFORM_METAL_EXT*/
static VKAPI_ATTR VkResult VKAPI_CALL Wrapped_vkEnumeratePhysicalDeviceQueueFamilyPerformanceCountersByRegionARM(VkPhysicalDevice physicalDevice, uint32_t queueFamilyIndex, uint32_t* pCounterCount, VkPerformanceCounterARM* pCounters, VkPerformanceCounterDescriptionARM* pCounterDescriptions) {
    BeforeDirect();
    return original.vkEnumeratePhysicalDeviceQueueFamilyPerformanceCountersByRegionARM(physicalDevice, queueFamilyIndex, pCounterCount, pCounters, pCounterDescriptions);
}
static VKAPI_ATTR void VKAPI_CALL Wrapped_vkCmdEndRendering2EXT(VkCommandBuffer                   commandBuffer, const VkRenderingEndInfoKHR*        pRenderingEndInfo) {
    auto capture = [&](Writer& writer) {
        auto copied_pRenderingEndInfo = writer.Copy(pRenderingEndInfo, 1);
        writer.Command([=] { original.vkCmdEndRendering2EXT(ResolveCommand(commandBuffer), copied_pRenderingEndInfo); });
    };
    if (auto* stream = RecordingStream()) {
        if (stream->Enqueue(capture)) { return; }
    } else if (auto* apart = ApartStream()) [[unlikely]] {
        apart->Enqueue(capture);
        return;
    }
    if (commandBuffer == Placeholder() && t_passive) [[unlikely]] { FailPassiveSegment(); return; }
    if (commandBuffer == Marker()) [[unlikely]] { FailApart(); return; }
    BeforeDirect();
    return original.vkCmdEndRendering2EXT(commandBuffer, pRenderingEndInfo);
}
static VKAPI_ATTR void VKAPI_CALL Wrapped_vkCmdBeginCustomResolveEXT(VkCommandBuffer commandBuffer, const VkBeginCustomResolveInfoEXT* pBeginCustomResolveInfo) {
    auto capture = [&](Writer& writer) {
        auto copied_pBeginCustomResolveInfo = writer.Copy(pBeginCustomResolveInfo, 1);
        writer.Command([=] { original.vkCmdBeginCustomResolveEXT(ResolveCommand(commandBuffer), copied_pBeginCustomResolveInfo); });
    };
    if (auto* stream = RecordingStream()) {
        if (stream->Enqueue(capture)) { return; }
    } else if (auto* apart = ApartStream()) [[unlikely]] {
        apart->Enqueue(capture);
        return;
    }
    if (commandBuffer == Placeholder() && t_passive) [[unlikely]] { FailPassiveSegment(); return; }
    if (commandBuffer == Marker()) [[unlikely]] { FailApart(); return; }
    BeforeDirect();
    return original.vkCmdBeginCustomResolveEXT(commandBuffer, pBeginCustomResolveInfo);
}
static VKAPI_ATTR void VKAPI_CALL Wrapped_vkCmdEndRendering2KHR(VkCommandBuffer                   commandBuffer, const VkRenderingEndInfoKHR*        pRenderingEndInfo) {
    auto capture = [&](Writer& writer) {
        auto copied_pRenderingEndInfo = writer.Copy(pRenderingEndInfo, 1);
        writer.Command([=] { original.vkCmdEndRendering2KHR(ResolveCommand(commandBuffer), copied_pRenderingEndInfo); });
    };
    if (auto* stream = RecordingStream()) {
        if (stream->Enqueue(capture)) { return; }
    } else if (auto* apart = ApartStream()) [[unlikely]] {
        apart->Enqueue(capture);
        return;
    }
    if (commandBuffer == Placeholder() && t_passive) [[unlikely]] { FailPassiveSegment(); return; }
    if (commandBuffer == Marker()) [[unlikely]] { FailApart(); return; }
    BeforeDirect();
    return original.vkCmdEndRendering2KHR(commandBuffer, pRenderingEndInfo);
}
void InstallDispatch() {
auto& dispatcher = VULKAN_HPP_DEFAULT_DISPATCHER;
original = dispatcher;
if (original.vkCreateInstance) dispatcher.vkCreateInstance = Wrapped_vkCreateInstance;
if (original.vkDestroyInstance) dispatcher.vkDestroyInstance = Wrapped_vkDestroyInstance;
if (original.vkEnumeratePhysicalDevices) dispatcher.vkEnumeratePhysicalDevices = Wrapped_vkEnumeratePhysicalDevices;
if (original.vkGetPhysicalDeviceFeatures) dispatcher.vkGetPhysicalDeviceFeatures = Wrapped_vkGetPhysicalDeviceFeatures;
if (original.vkGetPhysicalDeviceFormatProperties) dispatcher.vkGetPhysicalDeviceFormatProperties = Wrapped_vkGetPhysicalDeviceFormatProperties;
if (original.vkGetPhysicalDeviceImageFormatProperties) dispatcher.vkGetPhysicalDeviceImageFormatProperties = Wrapped_vkGetPhysicalDeviceImageFormatProperties;
if (original.vkGetPhysicalDeviceProperties) dispatcher.vkGetPhysicalDeviceProperties = Wrapped_vkGetPhysicalDeviceProperties;
if (original.vkGetPhysicalDeviceQueueFamilyProperties) dispatcher.vkGetPhysicalDeviceQueueFamilyProperties = Wrapped_vkGetPhysicalDeviceQueueFamilyProperties;
if (original.vkGetPhysicalDeviceMemoryProperties) dispatcher.vkGetPhysicalDeviceMemoryProperties = Wrapped_vkGetPhysicalDeviceMemoryProperties;
if (original.vkGetInstanceProcAddr) dispatcher.vkGetInstanceProcAddr = Wrapped_vkGetInstanceProcAddr;
if (original.vkGetDeviceProcAddr) dispatcher.vkGetDeviceProcAddr = Wrapped_vkGetDeviceProcAddr;
if (original.vkCreateDevice) dispatcher.vkCreateDevice = Wrapped_vkCreateDevice;
if (original.vkDestroyDevice) dispatcher.vkDestroyDevice = Wrapped_vkDestroyDevice;
if (original.vkEnumerateInstanceExtensionProperties) dispatcher.vkEnumerateInstanceExtensionProperties = Wrapped_vkEnumerateInstanceExtensionProperties;
if (original.vkEnumerateDeviceExtensionProperties) dispatcher.vkEnumerateDeviceExtensionProperties = Wrapped_vkEnumerateDeviceExtensionProperties;
if (original.vkEnumerateInstanceLayerProperties) dispatcher.vkEnumerateInstanceLayerProperties = Wrapped_vkEnumerateInstanceLayerProperties;
if (original.vkEnumerateDeviceLayerProperties) dispatcher.vkEnumerateDeviceLayerProperties = Wrapped_vkEnumerateDeviceLayerProperties;
if (original.vkGetDeviceQueue) dispatcher.vkGetDeviceQueue = Wrapped_vkGetDeviceQueue;
if (original.vkQueueSubmit) dispatcher.vkQueueSubmit = Wrapped_vkQueueSubmit;
if (original.vkQueueWaitIdle) dispatcher.vkQueueWaitIdle = Wrapped_vkQueueWaitIdle;
if (original.vkDeviceWaitIdle) dispatcher.vkDeviceWaitIdle = Wrapped_vkDeviceWaitIdle;
if (original.vkAllocateMemory) dispatcher.vkAllocateMemory = Wrapped_vkAllocateMemory;
if (original.vkFreeMemory) dispatcher.vkFreeMemory = Wrapped_vkFreeMemory;
if (original.vkMapMemory) dispatcher.vkMapMemory = Wrapped_vkMapMemory;
if (original.vkUnmapMemory) dispatcher.vkUnmapMemory = Wrapped_vkUnmapMemory;
if (original.vkFlushMappedMemoryRanges) dispatcher.vkFlushMappedMemoryRanges = Wrapped_vkFlushMappedMemoryRanges;
if (original.vkInvalidateMappedMemoryRanges) dispatcher.vkInvalidateMappedMemoryRanges = Wrapped_vkInvalidateMappedMemoryRanges;
if (original.vkGetDeviceMemoryCommitment) dispatcher.vkGetDeviceMemoryCommitment = Wrapped_vkGetDeviceMemoryCommitment;
if (original.vkBindBufferMemory) dispatcher.vkBindBufferMemory = Wrapped_vkBindBufferMemory;
if (original.vkBindImageMemory) dispatcher.vkBindImageMemory = Wrapped_vkBindImageMemory;
if (original.vkGetBufferMemoryRequirements) dispatcher.vkGetBufferMemoryRequirements = Wrapped_vkGetBufferMemoryRequirements;
if (original.vkGetImageMemoryRequirements) dispatcher.vkGetImageMemoryRequirements = Wrapped_vkGetImageMemoryRequirements;
if (original.vkGetImageSparseMemoryRequirements) dispatcher.vkGetImageSparseMemoryRequirements = Wrapped_vkGetImageSparseMemoryRequirements;
if (original.vkGetPhysicalDeviceSparseImageFormatProperties) dispatcher.vkGetPhysicalDeviceSparseImageFormatProperties = Wrapped_vkGetPhysicalDeviceSparseImageFormatProperties;
if (original.vkQueueBindSparse) dispatcher.vkQueueBindSparse = Wrapped_vkQueueBindSparse;
if (original.vkCreateFence) dispatcher.vkCreateFence = Wrapped_vkCreateFence;
if (original.vkDestroyFence) dispatcher.vkDestroyFence = Wrapped_vkDestroyFence;
if (original.vkResetFences) dispatcher.vkResetFences = Wrapped_vkResetFences;
if (original.vkGetFenceStatus) dispatcher.vkGetFenceStatus = Wrapped_vkGetFenceStatus;
if (original.vkWaitForFences) dispatcher.vkWaitForFences = Wrapped_vkWaitForFences;
if (original.vkCreateSemaphore) dispatcher.vkCreateSemaphore = Wrapped_vkCreateSemaphore;
if (original.vkDestroySemaphore) dispatcher.vkDestroySemaphore = Wrapped_vkDestroySemaphore;
if (original.vkCreateQueryPool) dispatcher.vkCreateQueryPool = Wrapped_vkCreateQueryPool;
if (original.vkDestroyQueryPool) dispatcher.vkDestroyQueryPool = Wrapped_vkDestroyQueryPool;
if (original.vkGetQueryPoolResults) dispatcher.vkGetQueryPoolResults = Wrapped_vkGetQueryPoolResults;
if (original.vkCreateBuffer) dispatcher.vkCreateBuffer = Wrapped_vkCreateBuffer;
if (original.vkDestroyBuffer) dispatcher.vkDestroyBuffer = Wrapped_vkDestroyBuffer;
if (original.vkCreateImage) dispatcher.vkCreateImage = Wrapped_vkCreateImage;
if (original.vkDestroyImage) dispatcher.vkDestroyImage = Wrapped_vkDestroyImage;
if (original.vkGetImageSubresourceLayout) dispatcher.vkGetImageSubresourceLayout = Wrapped_vkGetImageSubresourceLayout;
if (original.vkCreateImageView) dispatcher.vkCreateImageView = Wrapped_vkCreateImageView;
if (original.vkDestroyImageView) dispatcher.vkDestroyImageView = Wrapped_vkDestroyImageView;
if (original.vkCreateCommandPool) dispatcher.vkCreateCommandPool = Wrapped_vkCreateCommandPool;
if (original.vkDestroyCommandPool) dispatcher.vkDestroyCommandPool = Wrapped_vkDestroyCommandPool;
if (original.vkResetCommandPool) dispatcher.vkResetCommandPool = Wrapped_vkResetCommandPool;
if (original.vkAllocateCommandBuffers) dispatcher.vkAllocateCommandBuffers = Wrapped_vkAllocateCommandBuffers;
if (original.vkFreeCommandBuffers) dispatcher.vkFreeCommandBuffers = Wrapped_vkFreeCommandBuffers;
if (original.vkBeginCommandBuffer) dispatcher.vkBeginCommandBuffer = Wrapped_vkBeginCommandBuffer;
if (original.vkEndCommandBuffer) dispatcher.vkEndCommandBuffer = Wrapped_vkEndCommandBuffer;
if (original.vkResetCommandBuffer) dispatcher.vkResetCommandBuffer = Wrapped_vkResetCommandBuffer;
if (original.vkCmdCopyBuffer) dispatcher.vkCmdCopyBuffer = Wrapped_vkCmdCopyBuffer;
if (original.vkCmdCopyImage) dispatcher.vkCmdCopyImage = Wrapped_vkCmdCopyImage;
if (original.vkCmdCopyBufferToImage) dispatcher.vkCmdCopyBufferToImage = Wrapped_vkCmdCopyBufferToImage;
if (original.vkCmdCopyImageToBuffer) dispatcher.vkCmdCopyImageToBuffer = Wrapped_vkCmdCopyImageToBuffer;
if (original.vkCmdUpdateBuffer) dispatcher.vkCmdUpdateBuffer = Wrapped_vkCmdUpdateBuffer;
if (original.vkCmdFillBuffer) dispatcher.vkCmdFillBuffer = Wrapped_vkCmdFillBuffer;
if (original.vkCmdPipelineBarrier) dispatcher.vkCmdPipelineBarrier = Wrapped_vkCmdPipelineBarrier;
if (original.vkCmdBeginQuery) dispatcher.vkCmdBeginQuery = Wrapped_vkCmdBeginQuery;
if (original.vkCmdEndQuery) dispatcher.vkCmdEndQuery = Wrapped_vkCmdEndQuery;
if (original.vkCmdResetQueryPool) dispatcher.vkCmdResetQueryPool = Wrapped_vkCmdResetQueryPool;
if (original.vkCmdWriteTimestamp) dispatcher.vkCmdWriteTimestamp = Wrapped_vkCmdWriteTimestamp;
if (original.vkCmdCopyQueryPoolResults) dispatcher.vkCmdCopyQueryPoolResults = Wrapped_vkCmdCopyQueryPoolResults;
if (original.vkCmdExecuteCommands) dispatcher.vkCmdExecuteCommands = Wrapped_vkCmdExecuteCommands;
if (original.vkCreateEvent) dispatcher.vkCreateEvent = Wrapped_vkCreateEvent;
if (original.vkDestroyEvent) dispatcher.vkDestroyEvent = Wrapped_vkDestroyEvent;
if (original.vkGetEventStatus) dispatcher.vkGetEventStatus = Wrapped_vkGetEventStatus;
if (original.vkSetEvent) dispatcher.vkSetEvent = Wrapped_vkSetEvent;
if (original.vkResetEvent) dispatcher.vkResetEvent = Wrapped_vkResetEvent;
if (original.vkCreateBufferView) dispatcher.vkCreateBufferView = Wrapped_vkCreateBufferView;
if (original.vkDestroyBufferView) dispatcher.vkDestroyBufferView = Wrapped_vkDestroyBufferView;
if (original.vkCreateShaderModule) dispatcher.vkCreateShaderModule = Wrapped_vkCreateShaderModule;
if (original.vkDestroyShaderModule) dispatcher.vkDestroyShaderModule = Wrapped_vkDestroyShaderModule;
if (original.vkCreatePipelineCache) dispatcher.vkCreatePipelineCache = Wrapped_vkCreatePipelineCache;
if (original.vkDestroyPipelineCache) dispatcher.vkDestroyPipelineCache = Wrapped_vkDestroyPipelineCache;
if (original.vkGetPipelineCacheData) dispatcher.vkGetPipelineCacheData = Wrapped_vkGetPipelineCacheData;
if (original.vkMergePipelineCaches) dispatcher.vkMergePipelineCaches = Wrapped_vkMergePipelineCaches;
if (original.vkCreateComputePipelines) dispatcher.vkCreateComputePipelines = Wrapped_vkCreateComputePipelines;
if (original.vkDestroyPipeline) dispatcher.vkDestroyPipeline = Wrapped_vkDestroyPipeline;
if (original.vkCreatePipelineLayout) dispatcher.vkCreatePipelineLayout = Wrapped_vkCreatePipelineLayout;
if (original.vkDestroyPipelineLayout) dispatcher.vkDestroyPipelineLayout = Wrapped_vkDestroyPipelineLayout;
if (original.vkCreateSampler) dispatcher.vkCreateSampler = Wrapped_vkCreateSampler;
if (original.vkDestroySampler) dispatcher.vkDestroySampler = Wrapped_vkDestroySampler;
if (original.vkCreateDescriptorSetLayout) dispatcher.vkCreateDescriptorSetLayout = Wrapped_vkCreateDescriptorSetLayout;
if (original.vkDestroyDescriptorSetLayout) dispatcher.vkDestroyDescriptorSetLayout = Wrapped_vkDestroyDescriptorSetLayout;
if (original.vkCreateDescriptorPool) dispatcher.vkCreateDescriptorPool = Wrapped_vkCreateDescriptorPool;
if (original.vkDestroyDescriptorPool) dispatcher.vkDestroyDescriptorPool = Wrapped_vkDestroyDescriptorPool;
if (original.vkResetDescriptorPool) dispatcher.vkResetDescriptorPool = Wrapped_vkResetDescriptorPool;
if (original.vkAllocateDescriptorSets) dispatcher.vkAllocateDescriptorSets = Wrapped_vkAllocateDescriptorSets;
if (original.vkFreeDescriptorSets) dispatcher.vkFreeDescriptorSets = Wrapped_vkFreeDescriptorSets;
if (original.vkUpdateDescriptorSets) dispatcher.vkUpdateDescriptorSets = Wrapped_vkUpdateDescriptorSets;
if (original.vkCmdBindPipeline) dispatcher.vkCmdBindPipeline = Wrapped_vkCmdBindPipeline;
if (original.vkCmdBindDescriptorSets) dispatcher.vkCmdBindDescriptorSets = Wrapped_vkCmdBindDescriptorSets;
if (original.vkCmdClearColorImage) dispatcher.vkCmdClearColorImage = Wrapped_vkCmdClearColorImage;
if (original.vkCmdDispatch) dispatcher.vkCmdDispatch = Wrapped_vkCmdDispatch;
if (original.vkCmdDispatchIndirect) dispatcher.vkCmdDispatchIndirect = Wrapped_vkCmdDispatchIndirect;
if (original.vkCmdSetEvent) dispatcher.vkCmdSetEvent = Wrapped_vkCmdSetEvent;
if (original.vkCmdResetEvent) dispatcher.vkCmdResetEvent = Wrapped_vkCmdResetEvent;
if (original.vkCmdWaitEvents) dispatcher.vkCmdWaitEvents = Wrapped_vkCmdWaitEvents;
if (original.vkCmdPushConstants) dispatcher.vkCmdPushConstants = Wrapped_vkCmdPushConstants;
if (original.vkCreateGraphicsPipelines) dispatcher.vkCreateGraphicsPipelines = Wrapped_vkCreateGraphicsPipelines;
if (original.vkCreateFramebuffer) dispatcher.vkCreateFramebuffer = Wrapped_vkCreateFramebuffer;
if (original.vkDestroyFramebuffer) dispatcher.vkDestroyFramebuffer = Wrapped_vkDestroyFramebuffer;
if (original.vkCreateRenderPass) dispatcher.vkCreateRenderPass = Wrapped_vkCreateRenderPass;
if (original.vkDestroyRenderPass) dispatcher.vkDestroyRenderPass = Wrapped_vkDestroyRenderPass;
if (original.vkGetRenderAreaGranularity) dispatcher.vkGetRenderAreaGranularity = Wrapped_vkGetRenderAreaGranularity;
if (original.vkCmdSetViewport) dispatcher.vkCmdSetViewport = Wrapped_vkCmdSetViewport;
if (original.vkCmdSetScissor) dispatcher.vkCmdSetScissor = Wrapped_vkCmdSetScissor;
if (original.vkCmdSetLineWidth) dispatcher.vkCmdSetLineWidth = Wrapped_vkCmdSetLineWidth;
if (original.vkCmdSetDepthBias) dispatcher.vkCmdSetDepthBias = Wrapped_vkCmdSetDepthBias;
if (original.vkCmdSetBlendConstants) dispatcher.vkCmdSetBlendConstants = Wrapped_vkCmdSetBlendConstants;
if (original.vkCmdSetDepthBounds) dispatcher.vkCmdSetDepthBounds = Wrapped_vkCmdSetDepthBounds;
if (original.vkCmdSetStencilCompareMask) dispatcher.vkCmdSetStencilCompareMask = Wrapped_vkCmdSetStencilCompareMask;
if (original.vkCmdSetStencilWriteMask) dispatcher.vkCmdSetStencilWriteMask = Wrapped_vkCmdSetStencilWriteMask;
if (original.vkCmdSetStencilReference) dispatcher.vkCmdSetStencilReference = Wrapped_vkCmdSetStencilReference;
if (original.vkCmdBindIndexBuffer) dispatcher.vkCmdBindIndexBuffer = Wrapped_vkCmdBindIndexBuffer;
if (original.vkCmdBindVertexBuffers) dispatcher.vkCmdBindVertexBuffers = Wrapped_vkCmdBindVertexBuffers;
if (original.vkCmdDraw) dispatcher.vkCmdDraw = Wrapped_vkCmdDraw;
if (original.vkCmdDrawIndexed) dispatcher.vkCmdDrawIndexed = Wrapped_vkCmdDrawIndexed;
if (original.vkCmdDrawIndirect) dispatcher.vkCmdDrawIndirect = Wrapped_vkCmdDrawIndirect;
if (original.vkCmdDrawIndexedIndirect) dispatcher.vkCmdDrawIndexedIndirect = Wrapped_vkCmdDrawIndexedIndirect;
if (original.vkCmdBlitImage) dispatcher.vkCmdBlitImage = Wrapped_vkCmdBlitImage;
if (original.vkCmdClearDepthStencilImage) dispatcher.vkCmdClearDepthStencilImage = Wrapped_vkCmdClearDepthStencilImage;
if (original.vkCmdClearAttachments) dispatcher.vkCmdClearAttachments = Wrapped_vkCmdClearAttachments;
if (original.vkCmdResolveImage) dispatcher.vkCmdResolveImage = Wrapped_vkCmdResolveImage;
if (original.vkCmdBeginRenderPass) dispatcher.vkCmdBeginRenderPass = Wrapped_vkCmdBeginRenderPass;
if (original.vkCmdNextSubpass) dispatcher.vkCmdNextSubpass = Wrapped_vkCmdNextSubpass;
if (original.vkCmdEndRenderPass) dispatcher.vkCmdEndRenderPass = Wrapped_vkCmdEndRenderPass;
if (original.vkEnumerateInstanceVersion) dispatcher.vkEnumerateInstanceVersion = Wrapped_vkEnumerateInstanceVersion;
if (original.vkBindBufferMemory2) dispatcher.vkBindBufferMemory2 = Wrapped_vkBindBufferMemory2;
if (original.vkBindImageMemory2) dispatcher.vkBindImageMemory2 = Wrapped_vkBindImageMemory2;
if (original.vkGetDeviceGroupPeerMemoryFeatures) dispatcher.vkGetDeviceGroupPeerMemoryFeatures = Wrapped_vkGetDeviceGroupPeerMemoryFeatures;
if (original.vkCmdSetDeviceMask) dispatcher.vkCmdSetDeviceMask = Wrapped_vkCmdSetDeviceMask;
if (original.vkEnumeratePhysicalDeviceGroups) dispatcher.vkEnumeratePhysicalDeviceGroups = Wrapped_vkEnumeratePhysicalDeviceGroups;
if (original.vkGetImageMemoryRequirements2) dispatcher.vkGetImageMemoryRequirements2 = Wrapped_vkGetImageMemoryRequirements2;
if (original.vkGetBufferMemoryRequirements2) dispatcher.vkGetBufferMemoryRequirements2 = Wrapped_vkGetBufferMemoryRequirements2;
if (original.vkGetImageSparseMemoryRequirements2) dispatcher.vkGetImageSparseMemoryRequirements2 = Wrapped_vkGetImageSparseMemoryRequirements2;
if (original.vkGetPhysicalDeviceFeatures2) dispatcher.vkGetPhysicalDeviceFeatures2 = Wrapped_vkGetPhysicalDeviceFeatures2;
if (original.vkGetPhysicalDeviceProperties2) dispatcher.vkGetPhysicalDeviceProperties2 = Wrapped_vkGetPhysicalDeviceProperties2;
if (original.vkGetPhysicalDeviceFormatProperties2) dispatcher.vkGetPhysicalDeviceFormatProperties2 = Wrapped_vkGetPhysicalDeviceFormatProperties2;
if (original.vkGetPhysicalDeviceImageFormatProperties2) dispatcher.vkGetPhysicalDeviceImageFormatProperties2 = Wrapped_vkGetPhysicalDeviceImageFormatProperties2;
if (original.vkGetPhysicalDeviceQueueFamilyProperties2) dispatcher.vkGetPhysicalDeviceQueueFamilyProperties2 = Wrapped_vkGetPhysicalDeviceQueueFamilyProperties2;
if (original.vkGetPhysicalDeviceMemoryProperties2) dispatcher.vkGetPhysicalDeviceMemoryProperties2 = Wrapped_vkGetPhysicalDeviceMemoryProperties2;
if (original.vkGetPhysicalDeviceSparseImageFormatProperties2) dispatcher.vkGetPhysicalDeviceSparseImageFormatProperties2 = Wrapped_vkGetPhysicalDeviceSparseImageFormatProperties2;
if (original.vkTrimCommandPool) dispatcher.vkTrimCommandPool = Wrapped_vkTrimCommandPool;
if (original.vkGetDeviceQueue2) dispatcher.vkGetDeviceQueue2 = Wrapped_vkGetDeviceQueue2;
if (original.vkGetPhysicalDeviceExternalBufferProperties) dispatcher.vkGetPhysicalDeviceExternalBufferProperties = Wrapped_vkGetPhysicalDeviceExternalBufferProperties;
if (original.vkGetPhysicalDeviceExternalFenceProperties) dispatcher.vkGetPhysicalDeviceExternalFenceProperties = Wrapped_vkGetPhysicalDeviceExternalFenceProperties;
if (original.vkGetPhysicalDeviceExternalSemaphoreProperties) dispatcher.vkGetPhysicalDeviceExternalSemaphoreProperties = Wrapped_vkGetPhysicalDeviceExternalSemaphoreProperties;
if (original.vkCmdDispatchBase) dispatcher.vkCmdDispatchBase = Wrapped_vkCmdDispatchBase;
if (original.vkCreateDescriptorUpdateTemplate) dispatcher.vkCreateDescriptorUpdateTemplate = Wrapped_vkCreateDescriptorUpdateTemplate;
if (original.vkDestroyDescriptorUpdateTemplate) dispatcher.vkDestroyDescriptorUpdateTemplate = Wrapped_vkDestroyDescriptorUpdateTemplate;
if (original.vkUpdateDescriptorSetWithTemplate) dispatcher.vkUpdateDescriptorSetWithTemplate = Wrapped_vkUpdateDescriptorSetWithTemplate;
if (original.vkGetDescriptorSetLayoutSupport) dispatcher.vkGetDescriptorSetLayoutSupport = Wrapped_vkGetDescriptorSetLayoutSupport;
if (original.vkCreateSamplerYcbcrConversion) dispatcher.vkCreateSamplerYcbcrConversion = Wrapped_vkCreateSamplerYcbcrConversion;
if (original.vkDestroySamplerYcbcrConversion) dispatcher.vkDestroySamplerYcbcrConversion = Wrapped_vkDestroySamplerYcbcrConversion;
if (original.vkResetQueryPool) dispatcher.vkResetQueryPool = Wrapped_vkResetQueryPool;
if (original.vkGetSemaphoreCounterValue) dispatcher.vkGetSemaphoreCounterValue = Wrapped_vkGetSemaphoreCounterValue;
if (original.vkWaitSemaphores) dispatcher.vkWaitSemaphores = Wrapped_vkWaitSemaphores;
if (original.vkSignalSemaphore) dispatcher.vkSignalSemaphore = Wrapped_vkSignalSemaphore;
if (original.vkGetBufferDeviceAddress) dispatcher.vkGetBufferDeviceAddress = Wrapped_vkGetBufferDeviceAddress;
if (original.vkGetBufferOpaqueCaptureAddress) dispatcher.vkGetBufferOpaqueCaptureAddress = Wrapped_vkGetBufferOpaqueCaptureAddress;
if (original.vkGetDeviceMemoryOpaqueCaptureAddress) dispatcher.vkGetDeviceMemoryOpaqueCaptureAddress = Wrapped_vkGetDeviceMemoryOpaqueCaptureAddress;
if (original.vkCmdDrawIndirectCount) dispatcher.vkCmdDrawIndirectCount = Wrapped_vkCmdDrawIndirectCount;
if (original.vkCmdDrawIndexedIndirectCount) dispatcher.vkCmdDrawIndexedIndirectCount = Wrapped_vkCmdDrawIndexedIndirectCount;
if (original.vkCreateRenderPass2) dispatcher.vkCreateRenderPass2 = Wrapped_vkCreateRenderPass2;
if (original.vkCmdBeginRenderPass2) dispatcher.vkCmdBeginRenderPass2 = Wrapped_vkCmdBeginRenderPass2;
if (original.vkCmdNextSubpass2) dispatcher.vkCmdNextSubpass2 = Wrapped_vkCmdNextSubpass2;
if (original.vkCmdEndRenderPass2) dispatcher.vkCmdEndRenderPass2 = Wrapped_vkCmdEndRenderPass2;
if (original.vkGetPhysicalDeviceToolProperties) dispatcher.vkGetPhysicalDeviceToolProperties = Wrapped_vkGetPhysicalDeviceToolProperties;
if (original.vkCreatePrivateDataSlot) dispatcher.vkCreatePrivateDataSlot = Wrapped_vkCreatePrivateDataSlot;
if (original.vkDestroyPrivateDataSlot) dispatcher.vkDestroyPrivateDataSlot = Wrapped_vkDestroyPrivateDataSlot;
if (original.vkSetPrivateData) dispatcher.vkSetPrivateData = Wrapped_vkSetPrivateData;
if (original.vkGetPrivateData) dispatcher.vkGetPrivateData = Wrapped_vkGetPrivateData;
if (original.vkCmdPipelineBarrier2) dispatcher.vkCmdPipelineBarrier2 = Wrapped_vkCmdPipelineBarrier2;
if (original.vkCmdWriteTimestamp2) dispatcher.vkCmdWriteTimestamp2 = Wrapped_vkCmdWriteTimestamp2;
if (original.vkQueueSubmit2) dispatcher.vkQueueSubmit2 = Wrapped_vkQueueSubmit2;
if (original.vkCmdCopyBuffer2) dispatcher.vkCmdCopyBuffer2 = Wrapped_vkCmdCopyBuffer2;
if (original.vkCmdCopyImage2) dispatcher.vkCmdCopyImage2 = Wrapped_vkCmdCopyImage2;
if (original.vkCmdCopyBufferToImage2) dispatcher.vkCmdCopyBufferToImage2 = Wrapped_vkCmdCopyBufferToImage2;
if (original.vkCmdCopyImageToBuffer2) dispatcher.vkCmdCopyImageToBuffer2 = Wrapped_vkCmdCopyImageToBuffer2;
if (original.vkGetDeviceBufferMemoryRequirements) dispatcher.vkGetDeviceBufferMemoryRequirements = Wrapped_vkGetDeviceBufferMemoryRequirements;
if (original.vkGetDeviceImageMemoryRequirements) dispatcher.vkGetDeviceImageMemoryRequirements = Wrapped_vkGetDeviceImageMemoryRequirements;
if (original.vkGetDeviceImageSparseMemoryRequirements) dispatcher.vkGetDeviceImageSparseMemoryRequirements = Wrapped_vkGetDeviceImageSparseMemoryRequirements;
if (original.vkCmdSetEvent2) dispatcher.vkCmdSetEvent2 = Wrapped_vkCmdSetEvent2;
if (original.vkCmdResetEvent2) dispatcher.vkCmdResetEvent2 = Wrapped_vkCmdResetEvent2;
if (original.vkCmdWaitEvents2) dispatcher.vkCmdWaitEvents2 = Wrapped_vkCmdWaitEvents2;
if (original.vkCmdBlitImage2) dispatcher.vkCmdBlitImage2 = Wrapped_vkCmdBlitImage2;
if (original.vkCmdResolveImage2) dispatcher.vkCmdResolveImage2 = Wrapped_vkCmdResolveImage2;
if (original.vkCmdBeginRendering) dispatcher.vkCmdBeginRendering = Wrapped_vkCmdBeginRendering;
if (original.vkCmdEndRendering) dispatcher.vkCmdEndRendering = Wrapped_vkCmdEndRendering;
if (original.vkCmdSetCullMode) dispatcher.vkCmdSetCullMode = Wrapped_vkCmdSetCullMode;
if (original.vkCmdSetFrontFace) dispatcher.vkCmdSetFrontFace = Wrapped_vkCmdSetFrontFace;
if (original.vkCmdSetPrimitiveTopology) dispatcher.vkCmdSetPrimitiveTopology = Wrapped_vkCmdSetPrimitiveTopology;
if (original.vkCmdSetViewportWithCount) dispatcher.vkCmdSetViewportWithCount = Wrapped_vkCmdSetViewportWithCount;
if (original.vkCmdSetScissorWithCount) dispatcher.vkCmdSetScissorWithCount = Wrapped_vkCmdSetScissorWithCount;
if (original.vkCmdBindVertexBuffers2) dispatcher.vkCmdBindVertexBuffers2 = Wrapped_vkCmdBindVertexBuffers2;
if (original.vkCmdSetDepthTestEnable) dispatcher.vkCmdSetDepthTestEnable = Wrapped_vkCmdSetDepthTestEnable;
if (original.vkCmdSetDepthWriteEnable) dispatcher.vkCmdSetDepthWriteEnable = Wrapped_vkCmdSetDepthWriteEnable;
if (original.vkCmdSetDepthCompareOp) dispatcher.vkCmdSetDepthCompareOp = Wrapped_vkCmdSetDepthCompareOp;
if (original.vkCmdSetDepthBoundsTestEnable) dispatcher.vkCmdSetDepthBoundsTestEnable = Wrapped_vkCmdSetDepthBoundsTestEnable;
if (original.vkCmdSetStencilTestEnable) dispatcher.vkCmdSetStencilTestEnable = Wrapped_vkCmdSetStencilTestEnable;
if (original.vkCmdSetStencilOp) dispatcher.vkCmdSetStencilOp = Wrapped_vkCmdSetStencilOp;
if (original.vkCmdSetRasterizerDiscardEnable) dispatcher.vkCmdSetRasterizerDiscardEnable = Wrapped_vkCmdSetRasterizerDiscardEnable;
if (original.vkCmdSetDepthBiasEnable) dispatcher.vkCmdSetDepthBiasEnable = Wrapped_vkCmdSetDepthBiasEnable;
if (original.vkCmdSetPrimitiveRestartEnable) dispatcher.vkCmdSetPrimitiveRestartEnable = Wrapped_vkCmdSetPrimitiveRestartEnable;
if (original.vkMapMemory2) dispatcher.vkMapMemory2 = Wrapped_vkMapMemory2;
if (original.vkUnmapMemory2) dispatcher.vkUnmapMemory2 = Wrapped_vkUnmapMemory2;
if (original.vkGetDeviceImageSubresourceLayout) dispatcher.vkGetDeviceImageSubresourceLayout = Wrapped_vkGetDeviceImageSubresourceLayout;
if (original.vkGetImageSubresourceLayout2) dispatcher.vkGetImageSubresourceLayout2 = Wrapped_vkGetImageSubresourceLayout2;
if (original.vkCopyMemoryToImage) dispatcher.vkCopyMemoryToImage = Wrapped_vkCopyMemoryToImage;
if (original.vkCopyImageToMemory) dispatcher.vkCopyImageToMemory = Wrapped_vkCopyImageToMemory;
if (original.vkCopyImageToImage) dispatcher.vkCopyImageToImage = Wrapped_vkCopyImageToImage;
if (original.vkTransitionImageLayout) dispatcher.vkTransitionImageLayout = Wrapped_vkTransitionImageLayout;
if (original.vkCmdPushDescriptorSet) dispatcher.vkCmdPushDescriptorSet = Wrapped_vkCmdPushDescriptorSet;
if (original.vkCmdPushDescriptorSetWithTemplate) dispatcher.vkCmdPushDescriptorSetWithTemplate = Wrapped_vkCmdPushDescriptorSetWithTemplate;
if (original.vkCmdBindDescriptorSets2) dispatcher.vkCmdBindDescriptorSets2 = Wrapped_vkCmdBindDescriptorSets2;
if (original.vkCmdPushConstants2) dispatcher.vkCmdPushConstants2 = Wrapped_vkCmdPushConstants2;
if (original.vkCmdPushDescriptorSet2) dispatcher.vkCmdPushDescriptorSet2 = Wrapped_vkCmdPushDescriptorSet2;
if (original.vkCmdPushDescriptorSetWithTemplate2) dispatcher.vkCmdPushDescriptorSetWithTemplate2 = Wrapped_vkCmdPushDescriptorSetWithTemplate2;
if (original.vkCmdSetLineStipple) dispatcher.vkCmdSetLineStipple = Wrapped_vkCmdSetLineStipple;
if (original.vkCmdBindIndexBuffer2) dispatcher.vkCmdBindIndexBuffer2 = Wrapped_vkCmdBindIndexBuffer2;
if (original.vkGetRenderingAreaGranularity) dispatcher.vkGetRenderingAreaGranularity = Wrapped_vkGetRenderingAreaGranularity;
if (original.vkCmdSetRenderingAttachmentLocations) dispatcher.vkCmdSetRenderingAttachmentLocations = Wrapped_vkCmdSetRenderingAttachmentLocations;
if (original.vkCmdSetRenderingInputAttachmentIndices) dispatcher.vkCmdSetRenderingInputAttachmentIndices = Wrapped_vkCmdSetRenderingInputAttachmentIndices;
if (original.vkDestroySurfaceKHR) dispatcher.vkDestroySurfaceKHR = Wrapped_vkDestroySurfaceKHR;
if (original.vkGetPhysicalDeviceSurfaceSupportKHR) dispatcher.vkGetPhysicalDeviceSurfaceSupportKHR = Wrapped_vkGetPhysicalDeviceSurfaceSupportKHR;
if (original.vkGetPhysicalDeviceSurfaceCapabilitiesKHR) dispatcher.vkGetPhysicalDeviceSurfaceCapabilitiesKHR = Wrapped_vkGetPhysicalDeviceSurfaceCapabilitiesKHR;
if (original.vkGetPhysicalDeviceSurfaceFormatsKHR) dispatcher.vkGetPhysicalDeviceSurfaceFormatsKHR = Wrapped_vkGetPhysicalDeviceSurfaceFormatsKHR;
if (original.vkGetPhysicalDeviceSurfacePresentModesKHR) dispatcher.vkGetPhysicalDeviceSurfacePresentModesKHR = Wrapped_vkGetPhysicalDeviceSurfacePresentModesKHR;
if (original.vkCreateSwapchainKHR) dispatcher.vkCreateSwapchainKHR = Wrapped_vkCreateSwapchainKHR;
if (original.vkDestroySwapchainKHR) dispatcher.vkDestroySwapchainKHR = Wrapped_vkDestroySwapchainKHR;
if (original.vkGetSwapchainImagesKHR) dispatcher.vkGetSwapchainImagesKHR = Wrapped_vkGetSwapchainImagesKHR;
if (original.vkAcquireNextImageKHR) dispatcher.vkAcquireNextImageKHR = Wrapped_vkAcquireNextImageKHR;
if (original.vkQueuePresentKHR) dispatcher.vkQueuePresentKHR = Wrapped_vkQueuePresentKHR;
if (original.vkGetDeviceGroupPresentCapabilitiesKHR) dispatcher.vkGetDeviceGroupPresentCapabilitiesKHR = Wrapped_vkGetDeviceGroupPresentCapabilitiesKHR;
if (original.vkGetDeviceGroupSurfacePresentModesKHR) dispatcher.vkGetDeviceGroupSurfacePresentModesKHR = Wrapped_vkGetDeviceGroupSurfacePresentModesKHR;
if (original.vkGetPhysicalDevicePresentRectanglesKHR) dispatcher.vkGetPhysicalDevicePresentRectanglesKHR = Wrapped_vkGetPhysicalDevicePresentRectanglesKHR;
if (original.vkAcquireNextImage2KHR) dispatcher.vkAcquireNextImage2KHR = Wrapped_vkAcquireNextImage2KHR;
if (original.vkGetPhysicalDeviceDisplayPropertiesKHR) dispatcher.vkGetPhysicalDeviceDisplayPropertiesKHR = Wrapped_vkGetPhysicalDeviceDisplayPropertiesKHR;
if (original.vkGetPhysicalDeviceDisplayPlanePropertiesKHR) dispatcher.vkGetPhysicalDeviceDisplayPlanePropertiesKHR = Wrapped_vkGetPhysicalDeviceDisplayPlanePropertiesKHR;
if (original.vkGetDisplayPlaneSupportedDisplaysKHR) dispatcher.vkGetDisplayPlaneSupportedDisplaysKHR = Wrapped_vkGetDisplayPlaneSupportedDisplaysKHR;
if (original.vkGetDisplayModePropertiesKHR) dispatcher.vkGetDisplayModePropertiesKHR = Wrapped_vkGetDisplayModePropertiesKHR;
if (original.vkCreateDisplayModeKHR) dispatcher.vkCreateDisplayModeKHR = Wrapped_vkCreateDisplayModeKHR;
if (original.vkGetDisplayPlaneCapabilitiesKHR) dispatcher.vkGetDisplayPlaneCapabilitiesKHR = Wrapped_vkGetDisplayPlaneCapabilitiesKHR;
if (original.vkCreateDisplayPlaneSurfaceKHR) dispatcher.vkCreateDisplayPlaneSurfaceKHR = Wrapped_vkCreateDisplayPlaneSurfaceKHR;
if (original.vkCreateSharedSwapchainsKHR) dispatcher.vkCreateSharedSwapchainsKHR = Wrapped_vkCreateSharedSwapchainsKHR;
#if defined( VK_USE_PLATFORM_XLIB_KHR )
if (original.vkCreateXlibSurfaceKHR) dispatcher.vkCreateXlibSurfaceKHR = Wrapped_vkCreateXlibSurfaceKHR;
if (original.vkGetPhysicalDeviceXlibPresentationSupportKHR) dispatcher.vkGetPhysicalDeviceXlibPresentationSupportKHR = Wrapped_vkGetPhysicalDeviceXlibPresentationSupportKHR;
#else
#endif /*VK_USE_PLATFORM_XLIB_KHR*/
#if defined( VK_USE_PLATFORM_XCB_KHR )
if (original.vkCreateXcbSurfaceKHR) dispatcher.vkCreateXcbSurfaceKHR = Wrapped_vkCreateXcbSurfaceKHR;
if (original.vkGetPhysicalDeviceXcbPresentationSupportKHR) dispatcher.vkGetPhysicalDeviceXcbPresentationSupportKHR = Wrapped_vkGetPhysicalDeviceXcbPresentationSupportKHR;
#else
#endif /*VK_USE_PLATFORM_XCB_KHR*/
#if defined( VK_USE_PLATFORM_WAYLAND_KHR )
if (original.vkCreateWaylandSurfaceKHR) dispatcher.vkCreateWaylandSurfaceKHR = Wrapped_vkCreateWaylandSurfaceKHR;
if (original.vkGetPhysicalDeviceWaylandPresentationSupportKHR) dispatcher.vkGetPhysicalDeviceWaylandPresentationSupportKHR = Wrapped_vkGetPhysicalDeviceWaylandPresentationSupportKHR;
#else
#endif /*VK_USE_PLATFORM_WAYLAND_KHR*/
#if defined( VK_USE_PLATFORM_ANDROID_KHR )
if (original.vkCreateAndroidSurfaceKHR) dispatcher.vkCreateAndroidSurfaceKHR = Wrapped_vkCreateAndroidSurfaceKHR;
#else
#endif /*VK_USE_PLATFORM_ANDROID_KHR*/
#if defined( VK_USE_PLATFORM_WIN32_KHR )
if (original.vkCreateWin32SurfaceKHR) dispatcher.vkCreateWin32SurfaceKHR = Wrapped_vkCreateWin32SurfaceKHR;
if (original.vkGetPhysicalDeviceWin32PresentationSupportKHR) dispatcher.vkGetPhysicalDeviceWin32PresentationSupportKHR = Wrapped_vkGetPhysicalDeviceWin32PresentationSupportKHR;
#else
#endif /*VK_USE_PLATFORM_WIN32_KHR*/
if (original.vkCreateDebugReportCallbackEXT) dispatcher.vkCreateDebugReportCallbackEXT = Wrapped_vkCreateDebugReportCallbackEXT;
if (original.vkDestroyDebugReportCallbackEXT) dispatcher.vkDestroyDebugReportCallbackEXT = Wrapped_vkDestroyDebugReportCallbackEXT;
if (original.vkDebugReportMessageEXT) dispatcher.vkDebugReportMessageEXT = Wrapped_vkDebugReportMessageEXT;
if (original.vkDebugMarkerSetObjectTagEXT) dispatcher.vkDebugMarkerSetObjectTagEXT = Wrapped_vkDebugMarkerSetObjectTagEXT;
if (original.vkDebugMarkerSetObjectNameEXT) dispatcher.vkDebugMarkerSetObjectNameEXT = Wrapped_vkDebugMarkerSetObjectNameEXT;
if (original.vkCmdDebugMarkerBeginEXT) dispatcher.vkCmdDebugMarkerBeginEXT = Wrapped_vkCmdDebugMarkerBeginEXT;
if (original.vkCmdDebugMarkerEndEXT) dispatcher.vkCmdDebugMarkerEndEXT = Wrapped_vkCmdDebugMarkerEndEXT;
if (original.vkCmdDebugMarkerInsertEXT) dispatcher.vkCmdDebugMarkerInsertEXT = Wrapped_vkCmdDebugMarkerInsertEXT;
if (original.vkGetPhysicalDeviceVideoCapabilitiesKHR) dispatcher.vkGetPhysicalDeviceVideoCapabilitiesKHR = Wrapped_vkGetPhysicalDeviceVideoCapabilitiesKHR;
if (original.vkGetPhysicalDeviceVideoFormatPropertiesKHR) dispatcher.vkGetPhysicalDeviceVideoFormatPropertiesKHR = Wrapped_vkGetPhysicalDeviceVideoFormatPropertiesKHR;
if (original.vkCreateVideoSessionKHR) dispatcher.vkCreateVideoSessionKHR = Wrapped_vkCreateVideoSessionKHR;
if (original.vkDestroyVideoSessionKHR) dispatcher.vkDestroyVideoSessionKHR = Wrapped_vkDestroyVideoSessionKHR;
if (original.vkGetVideoSessionMemoryRequirementsKHR) dispatcher.vkGetVideoSessionMemoryRequirementsKHR = Wrapped_vkGetVideoSessionMemoryRequirementsKHR;
if (original.vkBindVideoSessionMemoryKHR) dispatcher.vkBindVideoSessionMemoryKHR = Wrapped_vkBindVideoSessionMemoryKHR;
if (original.vkCreateVideoSessionParametersKHR) dispatcher.vkCreateVideoSessionParametersKHR = Wrapped_vkCreateVideoSessionParametersKHR;
if (original.vkUpdateVideoSessionParametersKHR) dispatcher.vkUpdateVideoSessionParametersKHR = Wrapped_vkUpdateVideoSessionParametersKHR;
if (original.vkDestroyVideoSessionParametersKHR) dispatcher.vkDestroyVideoSessionParametersKHR = Wrapped_vkDestroyVideoSessionParametersKHR;
if (original.vkCmdBeginVideoCodingKHR) dispatcher.vkCmdBeginVideoCodingKHR = Wrapped_vkCmdBeginVideoCodingKHR;
if (original.vkCmdEndVideoCodingKHR) dispatcher.vkCmdEndVideoCodingKHR = Wrapped_vkCmdEndVideoCodingKHR;
if (original.vkCmdControlVideoCodingKHR) dispatcher.vkCmdControlVideoCodingKHR = Wrapped_vkCmdControlVideoCodingKHR;
if (original.vkCmdDecodeVideoKHR) dispatcher.vkCmdDecodeVideoKHR = Wrapped_vkCmdDecodeVideoKHR;
if (original.vkCmdBindTransformFeedbackBuffersEXT) dispatcher.vkCmdBindTransformFeedbackBuffersEXT = Wrapped_vkCmdBindTransformFeedbackBuffersEXT;
if (original.vkCmdBeginTransformFeedbackEXT) dispatcher.vkCmdBeginTransformFeedbackEXT = Wrapped_vkCmdBeginTransformFeedbackEXT;
if (original.vkCmdEndTransformFeedbackEXT) dispatcher.vkCmdEndTransformFeedbackEXT = Wrapped_vkCmdEndTransformFeedbackEXT;
if (original.vkCmdBeginQueryIndexedEXT) dispatcher.vkCmdBeginQueryIndexedEXT = Wrapped_vkCmdBeginQueryIndexedEXT;
if (original.vkCmdEndQueryIndexedEXT) dispatcher.vkCmdEndQueryIndexedEXT = Wrapped_vkCmdEndQueryIndexedEXT;
if (original.vkCmdDrawIndirectByteCountEXT) dispatcher.vkCmdDrawIndirectByteCountEXT = Wrapped_vkCmdDrawIndirectByteCountEXT;
if (original.vkCreateCuModuleNVX) dispatcher.vkCreateCuModuleNVX = Wrapped_vkCreateCuModuleNVX;
if (original.vkCreateCuFunctionNVX) dispatcher.vkCreateCuFunctionNVX = Wrapped_vkCreateCuFunctionNVX;
if (original.vkDestroyCuModuleNVX) dispatcher.vkDestroyCuModuleNVX = Wrapped_vkDestroyCuModuleNVX;
if (original.vkDestroyCuFunctionNVX) dispatcher.vkDestroyCuFunctionNVX = Wrapped_vkDestroyCuFunctionNVX;
if (original.vkCmdCuLaunchKernelNVX) dispatcher.vkCmdCuLaunchKernelNVX = Wrapped_vkCmdCuLaunchKernelNVX;
if (original.vkGetImageViewHandleNVX) dispatcher.vkGetImageViewHandleNVX = Wrapped_vkGetImageViewHandleNVX;
if (original.vkGetImageViewHandle64NVX) dispatcher.vkGetImageViewHandle64NVX = Wrapped_vkGetImageViewHandle64NVX;
if (original.vkGetImageViewAddressNVX) dispatcher.vkGetImageViewAddressNVX = Wrapped_vkGetImageViewAddressNVX;
if (original.vkCmdDrawIndirectCountAMD) dispatcher.vkCmdDrawIndirectCountAMD = Wrapped_vkCmdDrawIndirectCountAMD;
if (original.vkCmdDrawIndexedIndirectCountAMD) dispatcher.vkCmdDrawIndexedIndirectCountAMD = Wrapped_vkCmdDrawIndexedIndirectCountAMD;
if (original.vkGetShaderInfoAMD) dispatcher.vkGetShaderInfoAMD = Wrapped_vkGetShaderInfoAMD;
if (original.vkCmdBeginRenderingKHR) dispatcher.vkCmdBeginRenderingKHR = Wrapped_vkCmdBeginRenderingKHR;
if (original.vkCmdEndRenderingKHR) dispatcher.vkCmdEndRenderingKHR = Wrapped_vkCmdEndRenderingKHR;
#if defined( VK_USE_PLATFORM_GGP )
if (original.vkCreateStreamDescriptorSurfaceGGP) dispatcher.vkCreateStreamDescriptorSurfaceGGP = Wrapped_vkCreateStreamDescriptorSurfaceGGP;
#else
#endif /*VK_USE_PLATFORM_GGP*/
if (original.vkGetPhysicalDeviceExternalImageFormatPropertiesNV) dispatcher.vkGetPhysicalDeviceExternalImageFormatPropertiesNV = Wrapped_vkGetPhysicalDeviceExternalImageFormatPropertiesNV;
#if defined( VK_USE_PLATFORM_WIN32_KHR )
if (original.vkGetMemoryWin32HandleNV) dispatcher.vkGetMemoryWin32HandleNV = Wrapped_vkGetMemoryWin32HandleNV;
#else
#endif /*VK_USE_PLATFORM_WIN32_KHR*/
if (original.vkGetPhysicalDeviceFeatures2KHR) dispatcher.vkGetPhysicalDeviceFeatures2KHR = Wrapped_vkGetPhysicalDeviceFeatures2KHR;
if (original.vkGetPhysicalDeviceProperties2KHR) dispatcher.vkGetPhysicalDeviceProperties2KHR = Wrapped_vkGetPhysicalDeviceProperties2KHR;
if (original.vkGetPhysicalDeviceFormatProperties2KHR) dispatcher.vkGetPhysicalDeviceFormatProperties2KHR = Wrapped_vkGetPhysicalDeviceFormatProperties2KHR;
if (original.vkGetPhysicalDeviceImageFormatProperties2KHR) dispatcher.vkGetPhysicalDeviceImageFormatProperties2KHR = Wrapped_vkGetPhysicalDeviceImageFormatProperties2KHR;
if (original.vkGetPhysicalDeviceQueueFamilyProperties2KHR) dispatcher.vkGetPhysicalDeviceQueueFamilyProperties2KHR = Wrapped_vkGetPhysicalDeviceQueueFamilyProperties2KHR;
if (original.vkGetPhysicalDeviceMemoryProperties2KHR) dispatcher.vkGetPhysicalDeviceMemoryProperties2KHR = Wrapped_vkGetPhysicalDeviceMemoryProperties2KHR;
if (original.vkGetPhysicalDeviceSparseImageFormatProperties2KHR) dispatcher.vkGetPhysicalDeviceSparseImageFormatProperties2KHR = Wrapped_vkGetPhysicalDeviceSparseImageFormatProperties2KHR;
if (original.vkGetDeviceGroupPeerMemoryFeaturesKHR) dispatcher.vkGetDeviceGroupPeerMemoryFeaturesKHR = Wrapped_vkGetDeviceGroupPeerMemoryFeaturesKHR;
if (original.vkCmdSetDeviceMaskKHR) dispatcher.vkCmdSetDeviceMaskKHR = Wrapped_vkCmdSetDeviceMaskKHR;
if (original.vkCmdDispatchBaseKHR) dispatcher.vkCmdDispatchBaseKHR = Wrapped_vkCmdDispatchBaseKHR;
#if defined( VK_USE_PLATFORM_VI_NN )
if (original.vkCreateViSurfaceNN) dispatcher.vkCreateViSurfaceNN = Wrapped_vkCreateViSurfaceNN;
#else
#endif /*VK_USE_PLATFORM_VI_NN*/
if (original.vkTrimCommandPoolKHR) dispatcher.vkTrimCommandPoolKHR = Wrapped_vkTrimCommandPoolKHR;
if (original.vkEnumeratePhysicalDeviceGroupsKHR) dispatcher.vkEnumeratePhysicalDeviceGroupsKHR = Wrapped_vkEnumeratePhysicalDeviceGroupsKHR;
if (original.vkGetPhysicalDeviceExternalBufferPropertiesKHR) dispatcher.vkGetPhysicalDeviceExternalBufferPropertiesKHR = Wrapped_vkGetPhysicalDeviceExternalBufferPropertiesKHR;
#if defined( VK_USE_PLATFORM_WIN32_KHR )
if (original.vkGetMemoryWin32HandleKHR) dispatcher.vkGetMemoryWin32HandleKHR = Wrapped_vkGetMemoryWin32HandleKHR;
if (original.vkGetMemoryWin32HandlePropertiesKHR) dispatcher.vkGetMemoryWin32HandlePropertiesKHR = Wrapped_vkGetMemoryWin32HandlePropertiesKHR;
#else
#endif /*VK_USE_PLATFORM_WIN32_KHR*/
if (original.vkGetMemoryFdKHR) dispatcher.vkGetMemoryFdKHR = Wrapped_vkGetMemoryFdKHR;
if (original.vkGetMemoryFdPropertiesKHR) dispatcher.vkGetMemoryFdPropertiesKHR = Wrapped_vkGetMemoryFdPropertiesKHR;
if (original.vkGetPhysicalDeviceExternalSemaphorePropertiesKHR) dispatcher.vkGetPhysicalDeviceExternalSemaphorePropertiesKHR = Wrapped_vkGetPhysicalDeviceExternalSemaphorePropertiesKHR;
#if defined( VK_USE_PLATFORM_WIN32_KHR )
if (original.vkImportSemaphoreWin32HandleKHR) dispatcher.vkImportSemaphoreWin32HandleKHR = Wrapped_vkImportSemaphoreWin32HandleKHR;
if (original.vkGetSemaphoreWin32HandleKHR) dispatcher.vkGetSemaphoreWin32HandleKHR = Wrapped_vkGetSemaphoreWin32HandleKHR;
#else
#endif /*VK_USE_PLATFORM_WIN32_KHR*/
if (original.vkImportSemaphoreFdKHR) dispatcher.vkImportSemaphoreFdKHR = Wrapped_vkImportSemaphoreFdKHR;
if (original.vkGetSemaphoreFdKHR) dispatcher.vkGetSemaphoreFdKHR = Wrapped_vkGetSemaphoreFdKHR;
if (original.vkCmdPushDescriptorSetKHR) dispatcher.vkCmdPushDescriptorSetKHR = Wrapped_vkCmdPushDescriptorSetKHR;
if (original.vkCmdPushDescriptorSetWithTemplateKHR) dispatcher.vkCmdPushDescriptorSetWithTemplateKHR = Wrapped_vkCmdPushDescriptorSetWithTemplateKHR;
if (original.vkCmdBeginConditionalRenderingEXT) dispatcher.vkCmdBeginConditionalRenderingEXT = Wrapped_vkCmdBeginConditionalRenderingEXT;
if (original.vkCmdEndConditionalRenderingEXT) dispatcher.vkCmdEndConditionalRenderingEXT = Wrapped_vkCmdEndConditionalRenderingEXT;
if (original.vkCreateDescriptorUpdateTemplateKHR) dispatcher.vkCreateDescriptorUpdateTemplateKHR = Wrapped_vkCreateDescriptorUpdateTemplateKHR;
if (original.vkDestroyDescriptorUpdateTemplateKHR) dispatcher.vkDestroyDescriptorUpdateTemplateKHR = Wrapped_vkDestroyDescriptorUpdateTemplateKHR;
if (original.vkUpdateDescriptorSetWithTemplateKHR) dispatcher.vkUpdateDescriptorSetWithTemplateKHR = Wrapped_vkUpdateDescriptorSetWithTemplateKHR;
if (original.vkCmdSetViewportWScalingNV) dispatcher.vkCmdSetViewportWScalingNV = Wrapped_vkCmdSetViewportWScalingNV;
if (original.vkReleaseDisplayEXT) dispatcher.vkReleaseDisplayEXT = Wrapped_vkReleaseDisplayEXT;
#if defined( VK_USE_PLATFORM_XLIB_XRANDR_EXT )
if (original.vkAcquireXlibDisplayEXT) dispatcher.vkAcquireXlibDisplayEXT = Wrapped_vkAcquireXlibDisplayEXT;
if (original.vkGetRandROutputDisplayEXT) dispatcher.vkGetRandROutputDisplayEXT = Wrapped_vkGetRandROutputDisplayEXT;
#else
#endif /*VK_USE_PLATFORM_XLIB_XRANDR_EXT*/
if (original.vkGetPhysicalDeviceSurfaceCapabilities2EXT) dispatcher.vkGetPhysicalDeviceSurfaceCapabilities2EXT = Wrapped_vkGetPhysicalDeviceSurfaceCapabilities2EXT;
if (original.vkDisplayPowerControlEXT) dispatcher.vkDisplayPowerControlEXT = Wrapped_vkDisplayPowerControlEXT;
if (original.vkRegisterDeviceEventEXT) dispatcher.vkRegisterDeviceEventEXT = Wrapped_vkRegisterDeviceEventEXT;
if (original.vkRegisterDisplayEventEXT) dispatcher.vkRegisterDisplayEventEXT = Wrapped_vkRegisterDisplayEventEXT;
if (original.vkGetSwapchainCounterEXT) dispatcher.vkGetSwapchainCounterEXT = Wrapped_vkGetSwapchainCounterEXT;
if (original.vkGetRefreshCycleDurationGOOGLE) dispatcher.vkGetRefreshCycleDurationGOOGLE = Wrapped_vkGetRefreshCycleDurationGOOGLE;
if (original.vkGetPastPresentationTimingGOOGLE) dispatcher.vkGetPastPresentationTimingGOOGLE = Wrapped_vkGetPastPresentationTimingGOOGLE;
if (original.vkCmdSetDiscardRectangleEXT) dispatcher.vkCmdSetDiscardRectangleEXT = Wrapped_vkCmdSetDiscardRectangleEXT;
if (original.vkCmdSetDiscardRectangleEnableEXT) dispatcher.vkCmdSetDiscardRectangleEnableEXT = Wrapped_vkCmdSetDiscardRectangleEnableEXT;
if (original.vkCmdSetDiscardRectangleModeEXT) dispatcher.vkCmdSetDiscardRectangleModeEXT = Wrapped_vkCmdSetDiscardRectangleModeEXT;
if (original.vkSetHdrMetadataEXT) dispatcher.vkSetHdrMetadataEXT = Wrapped_vkSetHdrMetadataEXT;
if (original.vkCreateRenderPass2KHR) dispatcher.vkCreateRenderPass2KHR = Wrapped_vkCreateRenderPass2KHR;
if (original.vkCmdBeginRenderPass2KHR) dispatcher.vkCmdBeginRenderPass2KHR = Wrapped_vkCmdBeginRenderPass2KHR;
if (original.vkCmdNextSubpass2KHR) dispatcher.vkCmdNextSubpass2KHR = Wrapped_vkCmdNextSubpass2KHR;
if (original.vkCmdEndRenderPass2KHR) dispatcher.vkCmdEndRenderPass2KHR = Wrapped_vkCmdEndRenderPass2KHR;
if (original.vkGetSwapchainStatusKHR) dispatcher.vkGetSwapchainStatusKHR = Wrapped_vkGetSwapchainStatusKHR;
if (original.vkGetPhysicalDeviceExternalFencePropertiesKHR) dispatcher.vkGetPhysicalDeviceExternalFencePropertiesKHR = Wrapped_vkGetPhysicalDeviceExternalFencePropertiesKHR;
#if defined( VK_USE_PLATFORM_WIN32_KHR )
if (original.vkImportFenceWin32HandleKHR) dispatcher.vkImportFenceWin32HandleKHR = Wrapped_vkImportFenceWin32HandleKHR;
if (original.vkGetFenceWin32HandleKHR) dispatcher.vkGetFenceWin32HandleKHR = Wrapped_vkGetFenceWin32HandleKHR;
#else
#endif /*VK_USE_PLATFORM_WIN32_KHR*/
if (original.vkImportFenceFdKHR) dispatcher.vkImportFenceFdKHR = Wrapped_vkImportFenceFdKHR;
if (original.vkGetFenceFdKHR) dispatcher.vkGetFenceFdKHR = Wrapped_vkGetFenceFdKHR;
if (original.vkEnumeratePhysicalDeviceQueueFamilyPerformanceQueryCountersKHR) dispatcher.vkEnumeratePhysicalDeviceQueueFamilyPerformanceQueryCountersKHR = Wrapped_vkEnumeratePhysicalDeviceQueueFamilyPerformanceQueryCountersKHR;
if (original.vkGetPhysicalDeviceQueueFamilyPerformanceQueryPassesKHR) dispatcher.vkGetPhysicalDeviceQueueFamilyPerformanceQueryPassesKHR = Wrapped_vkGetPhysicalDeviceQueueFamilyPerformanceQueryPassesKHR;
if (original.vkAcquireProfilingLockKHR) dispatcher.vkAcquireProfilingLockKHR = Wrapped_vkAcquireProfilingLockKHR;
if (original.vkReleaseProfilingLockKHR) dispatcher.vkReleaseProfilingLockKHR = Wrapped_vkReleaseProfilingLockKHR;
if (original.vkGetPhysicalDeviceSurfaceCapabilities2KHR) dispatcher.vkGetPhysicalDeviceSurfaceCapabilities2KHR = Wrapped_vkGetPhysicalDeviceSurfaceCapabilities2KHR;
if (original.vkGetPhysicalDeviceSurfaceFormats2KHR) dispatcher.vkGetPhysicalDeviceSurfaceFormats2KHR = Wrapped_vkGetPhysicalDeviceSurfaceFormats2KHR;
if (original.vkGetPhysicalDeviceDisplayProperties2KHR) dispatcher.vkGetPhysicalDeviceDisplayProperties2KHR = Wrapped_vkGetPhysicalDeviceDisplayProperties2KHR;
if (original.vkGetPhysicalDeviceDisplayPlaneProperties2KHR) dispatcher.vkGetPhysicalDeviceDisplayPlaneProperties2KHR = Wrapped_vkGetPhysicalDeviceDisplayPlaneProperties2KHR;
if (original.vkGetDisplayModeProperties2KHR) dispatcher.vkGetDisplayModeProperties2KHR = Wrapped_vkGetDisplayModeProperties2KHR;
if (original.vkGetDisplayPlaneCapabilities2KHR) dispatcher.vkGetDisplayPlaneCapabilities2KHR = Wrapped_vkGetDisplayPlaneCapabilities2KHR;
#if defined( VK_USE_PLATFORM_IOS_MVK )
if (original.vkCreateIOSSurfaceMVK) dispatcher.vkCreateIOSSurfaceMVK = Wrapped_vkCreateIOSSurfaceMVK;
#else
#endif /*VK_USE_PLATFORM_IOS_MVK*/
#if defined( VK_USE_PLATFORM_MACOS_MVK )
if (original.vkCreateMacOSSurfaceMVK) dispatcher.vkCreateMacOSSurfaceMVK = Wrapped_vkCreateMacOSSurfaceMVK;
#else
#endif /*VK_USE_PLATFORM_MACOS_MVK*/
if (original.vkSetDebugUtilsObjectNameEXT) dispatcher.vkSetDebugUtilsObjectNameEXT = Wrapped_vkSetDebugUtilsObjectNameEXT;
if (original.vkSetDebugUtilsObjectTagEXT) dispatcher.vkSetDebugUtilsObjectTagEXT = Wrapped_vkSetDebugUtilsObjectTagEXT;
if (original.vkQueueBeginDebugUtilsLabelEXT) dispatcher.vkQueueBeginDebugUtilsLabelEXT = Wrapped_vkQueueBeginDebugUtilsLabelEXT;
if (original.vkQueueEndDebugUtilsLabelEXT) dispatcher.vkQueueEndDebugUtilsLabelEXT = Wrapped_vkQueueEndDebugUtilsLabelEXT;
if (original.vkQueueInsertDebugUtilsLabelEXT) dispatcher.vkQueueInsertDebugUtilsLabelEXT = Wrapped_vkQueueInsertDebugUtilsLabelEXT;
if (original.vkCmdBeginDebugUtilsLabelEXT) dispatcher.vkCmdBeginDebugUtilsLabelEXT = Wrapped_vkCmdBeginDebugUtilsLabelEXT;
if (original.vkCmdEndDebugUtilsLabelEXT) dispatcher.vkCmdEndDebugUtilsLabelEXT = Wrapped_vkCmdEndDebugUtilsLabelEXT;
if (original.vkCmdInsertDebugUtilsLabelEXT) dispatcher.vkCmdInsertDebugUtilsLabelEXT = Wrapped_vkCmdInsertDebugUtilsLabelEXT;
if (original.vkCreateDebugUtilsMessengerEXT) dispatcher.vkCreateDebugUtilsMessengerEXT = Wrapped_vkCreateDebugUtilsMessengerEXT;
if (original.vkDestroyDebugUtilsMessengerEXT) dispatcher.vkDestroyDebugUtilsMessengerEXT = Wrapped_vkDestroyDebugUtilsMessengerEXT;
if (original.vkSubmitDebugUtilsMessageEXT) dispatcher.vkSubmitDebugUtilsMessageEXT = Wrapped_vkSubmitDebugUtilsMessageEXT;
#if defined( VK_USE_PLATFORM_ANDROID_KHR )
if (original.vkGetAndroidHardwareBufferPropertiesANDROID) dispatcher.vkGetAndroidHardwareBufferPropertiesANDROID = Wrapped_vkGetAndroidHardwareBufferPropertiesANDROID;
if (original.vkGetMemoryAndroidHardwareBufferANDROID) dispatcher.vkGetMemoryAndroidHardwareBufferANDROID = Wrapped_vkGetMemoryAndroidHardwareBufferANDROID;
#else
#endif /*VK_USE_PLATFORM_ANDROID_KHR*/
#if defined( VK_ENABLE_BETA_EXTENSIONS )
if (original.vkCreateExecutionGraphPipelinesAMDX) dispatcher.vkCreateExecutionGraphPipelinesAMDX = Wrapped_vkCreateExecutionGraphPipelinesAMDX;
if (original.vkGetExecutionGraphPipelineScratchSizeAMDX) dispatcher.vkGetExecutionGraphPipelineScratchSizeAMDX = Wrapped_vkGetExecutionGraphPipelineScratchSizeAMDX;
if (original.vkGetExecutionGraphPipelineNodeIndexAMDX) dispatcher.vkGetExecutionGraphPipelineNodeIndexAMDX = Wrapped_vkGetExecutionGraphPipelineNodeIndexAMDX;
if (original.vkCmdInitializeGraphScratchMemoryAMDX) dispatcher.vkCmdInitializeGraphScratchMemoryAMDX = Wrapped_vkCmdInitializeGraphScratchMemoryAMDX;
if (original.vkCmdDispatchGraphAMDX) dispatcher.vkCmdDispatchGraphAMDX = Wrapped_vkCmdDispatchGraphAMDX;
if (original.vkCmdDispatchGraphIndirectAMDX) dispatcher.vkCmdDispatchGraphIndirectAMDX = Wrapped_vkCmdDispatchGraphIndirectAMDX;
if (original.vkCmdDispatchGraphIndirectCountAMDX) dispatcher.vkCmdDispatchGraphIndirectCountAMDX = Wrapped_vkCmdDispatchGraphIndirectCountAMDX;
#else
#endif /*VK_ENABLE_BETA_EXTENSIONS*/
if (original.vkCmdSetSampleLocationsEXT) dispatcher.vkCmdSetSampleLocationsEXT = Wrapped_vkCmdSetSampleLocationsEXT;
if (original.vkGetPhysicalDeviceMultisamplePropertiesEXT) dispatcher.vkGetPhysicalDeviceMultisamplePropertiesEXT = Wrapped_vkGetPhysicalDeviceMultisamplePropertiesEXT;
if (original.vkGetImageMemoryRequirements2KHR) dispatcher.vkGetImageMemoryRequirements2KHR = Wrapped_vkGetImageMemoryRequirements2KHR;
if (original.vkGetBufferMemoryRequirements2KHR) dispatcher.vkGetBufferMemoryRequirements2KHR = Wrapped_vkGetBufferMemoryRequirements2KHR;
if (original.vkGetImageSparseMemoryRequirements2KHR) dispatcher.vkGetImageSparseMemoryRequirements2KHR = Wrapped_vkGetImageSparseMemoryRequirements2KHR;
if (original.vkCreateAccelerationStructureKHR) dispatcher.vkCreateAccelerationStructureKHR = Wrapped_vkCreateAccelerationStructureKHR;
if (original.vkDestroyAccelerationStructureKHR) dispatcher.vkDestroyAccelerationStructureKHR = Wrapped_vkDestroyAccelerationStructureKHR;
if (original.vkCmdBuildAccelerationStructuresKHR) dispatcher.vkCmdBuildAccelerationStructuresKHR = Wrapped_vkCmdBuildAccelerationStructuresKHR;
if (original.vkCmdBuildAccelerationStructuresIndirectKHR) dispatcher.vkCmdBuildAccelerationStructuresIndirectKHR = Wrapped_vkCmdBuildAccelerationStructuresIndirectKHR;
if (original.vkBuildAccelerationStructuresKHR) dispatcher.vkBuildAccelerationStructuresKHR = Wrapped_vkBuildAccelerationStructuresKHR;
if (original.vkCopyAccelerationStructureKHR) dispatcher.vkCopyAccelerationStructureKHR = Wrapped_vkCopyAccelerationStructureKHR;
if (original.vkCopyAccelerationStructureToMemoryKHR) dispatcher.vkCopyAccelerationStructureToMemoryKHR = Wrapped_vkCopyAccelerationStructureToMemoryKHR;
if (original.vkCopyMemoryToAccelerationStructureKHR) dispatcher.vkCopyMemoryToAccelerationStructureKHR = Wrapped_vkCopyMemoryToAccelerationStructureKHR;
if (original.vkWriteAccelerationStructuresPropertiesKHR) dispatcher.vkWriteAccelerationStructuresPropertiesKHR = Wrapped_vkWriteAccelerationStructuresPropertiesKHR;
if (original.vkCmdCopyAccelerationStructureKHR) dispatcher.vkCmdCopyAccelerationStructureKHR = Wrapped_vkCmdCopyAccelerationStructureKHR;
if (original.vkCmdCopyAccelerationStructureToMemoryKHR) dispatcher.vkCmdCopyAccelerationStructureToMemoryKHR = Wrapped_vkCmdCopyAccelerationStructureToMemoryKHR;
if (original.vkCmdCopyMemoryToAccelerationStructureKHR) dispatcher.vkCmdCopyMemoryToAccelerationStructureKHR = Wrapped_vkCmdCopyMemoryToAccelerationStructureKHR;
if (original.vkGetAccelerationStructureDeviceAddressKHR) dispatcher.vkGetAccelerationStructureDeviceAddressKHR = Wrapped_vkGetAccelerationStructureDeviceAddressKHR;
if (original.vkCmdWriteAccelerationStructuresPropertiesKHR) dispatcher.vkCmdWriteAccelerationStructuresPropertiesKHR = Wrapped_vkCmdWriteAccelerationStructuresPropertiesKHR;
if (original.vkGetDeviceAccelerationStructureCompatibilityKHR) dispatcher.vkGetDeviceAccelerationStructureCompatibilityKHR = Wrapped_vkGetDeviceAccelerationStructureCompatibilityKHR;
if (original.vkGetAccelerationStructureBuildSizesKHR) dispatcher.vkGetAccelerationStructureBuildSizesKHR = Wrapped_vkGetAccelerationStructureBuildSizesKHR;
if (original.vkCmdTraceRaysKHR) dispatcher.vkCmdTraceRaysKHR = Wrapped_vkCmdTraceRaysKHR;
if (original.vkCreateRayTracingPipelinesKHR) dispatcher.vkCreateRayTracingPipelinesKHR = Wrapped_vkCreateRayTracingPipelinesKHR;
if (original.vkGetRayTracingShaderGroupHandlesKHR) dispatcher.vkGetRayTracingShaderGroupHandlesKHR = Wrapped_vkGetRayTracingShaderGroupHandlesKHR;
if (original.vkGetRayTracingCaptureReplayShaderGroupHandlesKHR) dispatcher.vkGetRayTracingCaptureReplayShaderGroupHandlesKHR = Wrapped_vkGetRayTracingCaptureReplayShaderGroupHandlesKHR;
if (original.vkCmdTraceRaysIndirectKHR) dispatcher.vkCmdTraceRaysIndirectKHR = Wrapped_vkCmdTraceRaysIndirectKHR;
if (original.vkGetRayTracingShaderGroupStackSizeKHR) dispatcher.vkGetRayTracingShaderGroupStackSizeKHR = Wrapped_vkGetRayTracingShaderGroupStackSizeKHR;
if (original.vkCmdSetRayTracingPipelineStackSizeKHR) dispatcher.vkCmdSetRayTracingPipelineStackSizeKHR = Wrapped_vkCmdSetRayTracingPipelineStackSizeKHR;
if (original.vkCreateSamplerYcbcrConversionKHR) dispatcher.vkCreateSamplerYcbcrConversionKHR = Wrapped_vkCreateSamplerYcbcrConversionKHR;
if (original.vkDestroySamplerYcbcrConversionKHR) dispatcher.vkDestroySamplerYcbcrConversionKHR = Wrapped_vkDestroySamplerYcbcrConversionKHR;
if (original.vkBindBufferMemory2KHR) dispatcher.vkBindBufferMemory2KHR = Wrapped_vkBindBufferMemory2KHR;
if (original.vkBindImageMemory2KHR) dispatcher.vkBindImageMemory2KHR = Wrapped_vkBindImageMemory2KHR;
if (original.vkGetImageDrmFormatModifierPropertiesEXT) dispatcher.vkGetImageDrmFormatModifierPropertiesEXT = Wrapped_vkGetImageDrmFormatModifierPropertiesEXT;
if (original.vkCreateValidationCacheEXT) dispatcher.vkCreateValidationCacheEXT = Wrapped_vkCreateValidationCacheEXT;
if (original.vkDestroyValidationCacheEXT) dispatcher.vkDestroyValidationCacheEXT = Wrapped_vkDestroyValidationCacheEXT;
if (original.vkMergeValidationCachesEXT) dispatcher.vkMergeValidationCachesEXT = Wrapped_vkMergeValidationCachesEXT;
if (original.vkGetValidationCacheDataEXT) dispatcher.vkGetValidationCacheDataEXT = Wrapped_vkGetValidationCacheDataEXT;
if (original.vkCmdBindShadingRateImageNV) dispatcher.vkCmdBindShadingRateImageNV = Wrapped_vkCmdBindShadingRateImageNV;
if (original.vkCmdSetViewportShadingRatePaletteNV) dispatcher.vkCmdSetViewportShadingRatePaletteNV = Wrapped_vkCmdSetViewportShadingRatePaletteNV;
if (original.vkCmdSetCoarseSampleOrderNV) dispatcher.vkCmdSetCoarseSampleOrderNV = Wrapped_vkCmdSetCoarseSampleOrderNV;
if (original.vkCreateAccelerationStructureNV) dispatcher.vkCreateAccelerationStructureNV = Wrapped_vkCreateAccelerationStructureNV;
if (original.vkDestroyAccelerationStructureNV) dispatcher.vkDestroyAccelerationStructureNV = Wrapped_vkDestroyAccelerationStructureNV;
if (original.vkGetAccelerationStructureMemoryRequirementsNV) dispatcher.vkGetAccelerationStructureMemoryRequirementsNV = Wrapped_vkGetAccelerationStructureMemoryRequirementsNV;
if (original.vkBindAccelerationStructureMemoryNV) dispatcher.vkBindAccelerationStructureMemoryNV = Wrapped_vkBindAccelerationStructureMemoryNV;
if (original.vkCmdBuildAccelerationStructureNV) dispatcher.vkCmdBuildAccelerationStructureNV = Wrapped_vkCmdBuildAccelerationStructureNV;
if (original.vkCmdCopyAccelerationStructureNV) dispatcher.vkCmdCopyAccelerationStructureNV = Wrapped_vkCmdCopyAccelerationStructureNV;
if (original.vkCmdTraceRaysNV) dispatcher.vkCmdTraceRaysNV = Wrapped_vkCmdTraceRaysNV;
if (original.vkCreateRayTracingPipelinesNV) dispatcher.vkCreateRayTracingPipelinesNV = Wrapped_vkCreateRayTracingPipelinesNV;
if (original.vkGetRayTracingShaderGroupHandlesNV) dispatcher.vkGetRayTracingShaderGroupHandlesNV = Wrapped_vkGetRayTracingShaderGroupHandlesNV;
if (original.vkGetAccelerationStructureHandleNV) dispatcher.vkGetAccelerationStructureHandleNV = Wrapped_vkGetAccelerationStructureHandleNV;
if (original.vkCmdWriteAccelerationStructuresPropertiesNV) dispatcher.vkCmdWriteAccelerationStructuresPropertiesNV = Wrapped_vkCmdWriteAccelerationStructuresPropertiesNV;
if (original.vkCompileDeferredNV) dispatcher.vkCompileDeferredNV = Wrapped_vkCompileDeferredNV;
if (original.vkGetDescriptorSetLayoutSupportKHR) dispatcher.vkGetDescriptorSetLayoutSupportKHR = Wrapped_vkGetDescriptorSetLayoutSupportKHR;
if (original.vkCmdDrawIndirectCountKHR) dispatcher.vkCmdDrawIndirectCountKHR = Wrapped_vkCmdDrawIndirectCountKHR;
if (original.vkCmdDrawIndexedIndirectCountKHR) dispatcher.vkCmdDrawIndexedIndirectCountKHR = Wrapped_vkCmdDrawIndexedIndirectCountKHR;
if (original.vkGetMemoryHostPointerPropertiesEXT) dispatcher.vkGetMemoryHostPointerPropertiesEXT = Wrapped_vkGetMemoryHostPointerPropertiesEXT;
if (original.vkCmdWriteBufferMarkerAMD) dispatcher.vkCmdWriteBufferMarkerAMD = Wrapped_vkCmdWriteBufferMarkerAMD;
if (original.vkCmdWriteBufferMarker2AMD) dispatcher.vkCmdWriteBufferMarker2AMD = Wrapped_vkCmdWriteBufferMarker2AMD;
if (original.vkGetPhysicalDeviceCalibrateableTimeDomainsEXT) dispatcher.vkGetPhysicalDeviceCalibrateableTimeDomainsEXT = Wrapped_vkGetPhysicalDeviceCalibrateableTimeDomainsEXT;
if (original.vkGetCalibratedTimestampsEXT) dispatcher.vkGetCalibratedTimestampsEXT = Wrapped_vkGetCalibratedTimestampsEXT;
if (original.vkCmdDrawMeshTasksNV) dispatcher.vkCmdDrawMeshTasksNV = Wrapped_vkCmdDrawMeshTasksNV;
if (original.vkCmdDrawMeshTasksIndirectNV) dispatcher.vkCmdDrawMeshTasksIndirectNV = Wrapped_vkCmdDrawMeshTasksIndirectNV;
if (original.vkCmdDrawMeshTasksIndirectCountNV) dispatcher.vkCmdDrawMeshTasksIndirectCountNV = Wrapped_vkCmdDrawMeshTasksIndirectCountNV;
if (original.vkCmdSetExclusiveScissorEnableNV) dispatcher.vkCmdSetExclusiveScissorEnableNV = Wrapped_vkCmdSetExclusiveScissorEnableNV;
if (original.vkCmdSetExclusiveScissorNV) dispatcher.vkCmdSetExclusiveScissorNV = Wrapped_vkCmdSetExclusiveScissorNV;
if (original.vkCmdSetCheckpointNV) dispatcher.vkCmdSetCheckpointNV = Wrapped_vkCmdSetCheckpointNV;
if (original.vkGetQueueCheckpointDataNV) dispatcher.vkGetQueueCheckpointDataNV = Wrapped_vkGetQueueCheckpointDataNV;
if (original.vkGetQueueCheckpointData2NV) dispatcher.vkGetQueueCheckpointData2NV = Wrapped_vkGetQueueCheckpointData2NV;
if (original.vkGetSemaphoreCounterValueKHR) dispatcher.vkGetSemaphoreCounterValueKHR = Wrapped_vkGetSemaphoreCounterValueKHR;
if (original.vkWaitSemaphoresKHR) dispatcher.vkWaitSemaphoresKHR = Wrapped_vkWaitSemaphoresKHR;
if (original.vkSignalSemaphoreKHR) dispatcher.vkSignalSemaphoreKHR = Wrapped_vkSignalSemaphoreKHR;
if (original.vkSetSwapchainPresentTimingQueueSizeEXT) dispatcher.vkSetSwapchainPresentTimingQueueSizeEXT = Wrapped_vkSetSwapchainPresentTimingQueueSizeEXT;
if (original.vkGetSwapchainTimingPropertiesEXT) dispatcher.vkGetSwapchainTimingPropertiesEXT = Wrapped_vkGetSwapchainTimingPropertiesEXT;
if (original.vkGetSwapchainTimeDomainPropertiesEXT) dispatcher.vkGetSwapchainTimeDomainPropertiesEXT = Wrapped_vkGetSwapchainTimeDomainPropertiesEXT;
if (original.vkGetPastPresentationTimingEXT) dispatcher.vkGetPastPresentationTimingEXT = Wrapped_vkGetPastPresentationTimingEXT;
if (original.vkInitializePerformanceApiINTEL) dispatcher.vkInitializePerformanceApiINTEL = Wrapped_vkInitializePerformanceApiINTEL;
if (original.vkUninitializePerformanceApiINTEL) dispatcher.vkUninitializePerformanceApiINTEL = Wrapped_vkUninitializePerformanceApiINTEL;
if (original.vkCmdSetPerformanceMarkerINTEL) dispatcher.vkCmdSetPerformanceMarkerINTEL = Wrapped_vkCmdSetPerformanceMarkerINTEL;
if (original.vkCmdSetPerformanceStreamMarkerINTEL) dispatcher.vkCmdSetPerformanceStreamMarkerINTEL = Wrapped_vkCmdSetPerformanceStreamMarkerINTEL;
if (original.vkCmdSetPerformanceOverrideINTEL) dispatcher.vkCmdSetPerformanceOverrideINTEL = Wrapped_vkCmdSetPerformanceOverrideINTEL;
if (original.vkAcquirePerformanceConfigurationINTEL) dispatcher.vkAcquirePerformanceConfigurationINTEL = Wrapped_vkAcquirePerformanceConfigurationINTEL;
if (original.vkReleasePerformanceConfigurationINTEL) dispatcher.vkReleasePerformanceConfigurationINTEL = Wrapped_vkReleasePerformanceConfigurationINTEL;
if (original.vkQueueSetPerformanceConfigurationINTEL) dispatcher.vkQueueSetPerformanceConfigurationINTEL = Wrapped_vkQueueSetPerformanceConfigurationINTEL;
if (original.vkGetPerformanceParameterINTEL) dispatcher.vkGetPerformanceParameterINTEL = Wrapped_vkGetPerformanceParameterINTEL;
if (original.vkSetLocalDimmingAMD) dispatcher.vkSetLocalDimmingAMD = Wrapped_vkSetLocalDimmingAMD;
#if defined( VK_USE_PLATFORM_FUCHSIA )
if (original.vkCreateImagePipeSurfaceFUCHSIA) dispatcher.vkCreateImagePipeSurfaceFUCHSIA = Wrapped_vkCreateImagePipeSurfaceFUCHSIA;
#else
#endif /*VK_USE_PLATFORM_FUCHSIA*/
#if defined( VK_USE_PLATFORM_METAL_EXT )
if (original.vkCreateMetalSurfaceEXT) dispatcher.vkCreateMetalSurfaceEXT = Wrapped_vkCreateMetalSurfaceEXT;
#else
#endif /*VK_USE_PLATFORM_METAL_EXT*/
if (original.vkGetPhysicalDeviceFragmentShadingRatesKHR) dispatcher.vkGetPhysicalDeviceFragmentShadingRatesKHR = Wrapped_vkGetPhysicalDeviceFragmentShadingRatesKHR;
if (original.vkCmdSetFragmentShadingRateKHR) dispatcher.vkCmdSetFragmentShadingRateKHR = Wrapped_vkCmdSetFragmentShadingRateKHR;
if (original.vkCmdSetRenderingAttachmentLocationsKHR) dispatcher.vkCmdSetRenderingAttachmentLocationsKHR = Wrapped_vkCmdSetRenderingAttachmentLocationsKHR;
if (original.vkCmdSetRenderingInputAttachmentIndicesKHR) dispatcher.vkCmdSetRenderingInputAttachmentIndicesKHR = Wrapped_vkCmdSetRenderingInputAttachmentIndicesKHR;
if (original.vkGetBufferDeviceAddressEXT) dispatcher.vkGetBufferDeviceAddressEXT = Wrapped_vkGetBufferDeviceAddressEXT;
if (original.vkGetPhysicalDeviceToolPropertiesEXT) dispatcher.vkGetPhysicalDeviceToolPropertiesEXT = Wrapped_vkGetPhysicalDeviceToolPropertiesEXT;
if (original.vkWaitForPresentKHR) dispatcher.vkWaitForPresentKHR = Wrapped_vkWaitForPresentKHR;
if (original.vkGetPhysicalDeviceCooperativeMatrixPropertiesNV) dispatcher.vkGetPhysicalDeviceCooperativeMatrixPropertiesNV = Wrapped_vkGetPhysicalDeviceCooperativeMatrixPropertiesNV;
if (original.vkGetPhysicalDeviceSupportedFramebufferMixedSamplesCombinationsNV) dispatcher.vkGetPhysicalDeviceSupportedFramebufferMixedSamplesCombinationsNV = Wrapped_vkGetPhysicalDeviceSupportedFramebufferMixedSamplesCombinationsNV;
#if defined( VK_USE_PLATFORM_WIN32_KHR )
if (original.vkGetPhysicalDeviceSurfacePresentModes2EXT) dispatcher.vkGetPhysicalDeviceSurfacePresentModes2EXT = Wrapped_vkGetPhysicalDeviceSurfacePresentModes2EXT;
if (original.vkAcquireFullScreenExclusiveModeEXT) dispatcher.vkAcquireFullScreenExclusiveModeEXT = Wrapped_vkAcquireFullScreenExclusiveModeEXT;
if (original.vkReleaseFullScreenExclusiveModeEXT) dispatcher.vkReleaseFullScreenExclusiveModeEXT = Wrapped_vkReleaseFullScreenExclusiveModeEXT;
if (original.vkGetDeviceGroupSurfacePresentModes2EXT) dispatcher.vkGetDeviceGroupSurfacePresentModes2EXT = Wrapped_vkGetDeviceGroupSurfacePresentModes2EXT;
#else
#endif /*VK_USE_PLATFORM_WIN32_KHR*/
if (original.vkCreateHeadlessSurfaceEXT) dispatcher.vkCreateHeadlessSurfaceEXT = Wrapped_vkCreateHeadlessSurfaceEXT;
if (original.vkGetBufferDeviceAddressKHR) dispatcher.vkGetBufferDeviceAddressKHR = Wrapped_vkGetBufferDeviceAddressKHR;
if (original.vkGetBufferOpaqueCaptureAddressKHR) dispatcher.vkGetBufferOpaqueCaptureAddressKHR = Wrapped_vkGetBufferOpaqueCaptureAddressKHR;
if (original.vkGetDeviceMemoryOpaqueCaptureAddressKHR) dispatcher.vkGetDeviceMemoryOpaqueCaptureAddressKHR = Wrapped_vkGetDeviceMemoryOpaqueCaptureAddressKHR;
if (original.vkCmdSetLineStippleEXT) dispatcher.vkCmdSetLineStippleEXT = Wrapped_vkCmdSetLineStippleEXT;
if (original.vkResetQueryPoolEXT) dispatcher.vkResetQueryPoolEXT = Wrapped_vkResetQueryPoolEXT;
if (original.vkCmdSetCullModeEXT) dispatcher.vkCmdSetCullModeEXT = Wrapped_vkCmdSetCullModeEXT;
if (original.vkCmdSetFrontFaceEXT) dispatcher.vkCmdSetFrontFaceEXT = Wrapped_vkCmdSetFrontFaceEXT;
if (original.vkCmdSetPrimitiveTopologyEXT) dispatcher.vkCmdSetPrimitiveTopologyEXT = Wrapped_vkCmdSetPrimitiveTopologyEXT;
if (original.vkCmdSetViewportWithCountEXT) dispatcher.vkCmdSetViewportWithCountEXT = Wrapped_vkCmdSetViewportWithCountEXT;
if (original.vkCmdSetScissorWithCountEXT) dispatcher.vkCmdSetScissorWithCountEXT = Wrapped_vkCmdSetScissorWithCountEXT;
if (original.vkCmdBindVertexBuffers2EXT) dispatcher.vkCmdBindVertexBuffers2EXT = Wrapped_vkCmdBindVertexBuffers2EXT;
if (original.vkCmdSetDepthTestEnableEXT) dispatcher.vkCmdSetDepthTestEnableEXT = Wrapped_vkCmdSetDepthTestEnableEXT;
if (original.vkCmdSetDepthWriteEnableEXT) dispatcher.vkCmdSetDepthWriteEnableEXT = Wrapped_vkCmdSetDepthWriteEnableEXT;
if (original.vkCmdSetDepthCompareOpEXT) dispatcher.vkCmdSetDepthCompareOpEXT = Wrapped_vkCmdSetDepthCompareOpEXT;
if (original.vkCmdSetDepthBoundsTestEnableEXT) dispatcher.vkCmdSetDepthBoundsTestEnableEXT = Wrapped_vkCmdSetDepthBoundsTestEnableEXT;
if (original.vkCmdSetStencilTestEnableEXT) dispatcher.vkCmdSetStencilTestEnableEXT = Wrapped_vkCmdSetStencilTestEnableEXT;
if (original.vkCmdSetStencilOpEXT) dispatcher.vkCmdSetStencilOpEXT = Wrapped_vkCmdSetStencilOpEXT;
if (original.vkCreateDeferredOperationKHR) dispatcher.vkCreateDeferredOperationKHR = Wrapped_vkCreateDeferredOperationKHR;
if (original.vkDestroyDeferredOperationKHR) dispatcher.vkDestroyDeferredOperationKHR = Wrapped_vkDestroyDeferredOperationKHR;
if (original.vkGetDeferredOperationMaxConcurrencyKHR) dispatcher.vkGetDeferredOperationMaxConcurrencyKHR = Wrapped_vkGetDeferredOperationMaxConcurrencyKHR;
if (original.vkGetDeferredOperationResultKHR) dispatcher.vkGetDeferredOperationResultKHR = Wrapped_vkGetDeferredOperationResultKHR;
if (original.vkDeferredOperationJoinKHR) dispatcher.vkDeferredOperationJoinKHR = Wrapped_vkDeferredOperationJoinKHR;
if (original.vkGetPipelineExecutablePropertiesKHR) dispatcher.vkGetPipelineExecutablePropertiesKHR = Wrapped_vkGetPipelineExecutablePropertiesKHR;
if (original.vkGetPipelineExecutableStatisticsKHR) dispatcher.vkGetPipelineExecutableStatisticsKHR = Wrapped_vkGetPipelineExecutableStatisticsKHR;
if (original.vkGetPipelineExecutableInternalRepresentationsKHR) dispatcher.vkGetPipelineExecutableInternalRepresentationsKHR = Wrapped_vkGetPipelineExecutableInternalRepresentationsKHR;
if (original.vkCopyMemoryToImageEXT) dispatcher.vkCopyMemoryToImageEXT = Wrapped_vkCopyMemoryToImageEXT;
if (original.vkCopyImageToMemoryEXT) dispatcher.vkCopyImageToMemoryEXT = Wrapped_vkCopyImageToMemoryEXT;
if (original.vkCopyImageToImageEXT) dispatcher.vkCopyImageToImageEXT = Wrapped_vkCopyImageToImageEXT;
if (original.vkTransitionImageLayoutEXT) dispatcher.vkTransitionImageLayoutEXT = Wrapped_vkTransitionImageLayoutEXT;
if (original.vkGetImageSubresourceLayout2EXT) dispatcher.vkGetImageSubresourceLayout2EXT = Wrapped_vkGetImageSubresourceLayout2EXT;
if (original.vkMapMemory2KHR) dispatcher.vkMapMemory2KHR = Wrapped_vkMapMemory2KHR;
if (original.vkUnmapMemory2KHR) dispatcher.vkUnmapMemory2KHR = Wrapped_vkUnmapMemory2KHR;
if (original.vkReleaseSwapchainImagesEXT) dispatcher.vkReleaseSwapchainImagesEXT = Wrapped_vkReleaseSwapchainImagesEXT;
if (original.vkGetGeneratedCommandsMemoryRequirementsNV) dispatcher.vkGetGeneratedCommandsMemoryRequirementsNV = Wrapped_vkGetGeneratedCommandsMemoryRequirementsNV;
if (original.vkCmdPreprocessGeneratedCommandsNV) dispatcher.vkCmdPreprocessGeneratedCommandsNV = Wrapped_vkCmdPreprocessGeneratedCommandsNV;
if (original.vkCmdExecuteGeneratedCommandsNV) dispatcher.vkCmdExecuteGeneratedCommandsNV = Wrapped_vkCmdExecuteGeneratedCommandsNV;
if (original.vkCmdBindPipelineShaderGroupNV) dispatcher.vkCmdBindPipelineShaderGroupNV = Wrapped_vkCmdBindPipelineShaderGroupNV;
if (original.vkCreateIndirectCommandsLayoutNV) dispatcher.vkCreateIndirectCommandsLayoutNV = Wrapped_vkCreateIndirectCommandsLayoutNV;
if (original.vkDestroyIndirectCommandsLayoutNV) dispatcher.vkDestroyIndirectCommandsLayoutNV = Wrapped_vkDestroyIndirectCommandsLayoutNV;
if (original.vkCmdSetDepthBias2EXT) dispatcher.vkCmdSetDepthBias2EXT = Wrapped_vkCmdSetDepthBias2EXT;
if (original.vkAcquireDrmDisplayEXT) dispatcher.vkAcquireDrmDisplayEXT = Wrapped_vkAcquireDrmDisplayEXT;
if (original.vkGetDrmDisplayEXT) dispatcher.vkGetDrmDisplayEXT = Wrapped_vkGetDrmDisplayEXT;
if (original.vkCreatePrivateDataSlotEXT) dispatcher.vkCreatePrivateDataSlotEXT = Wrapped_vkCreatePrivateDataSlotEXT;
if (original.vkDestroyPrivateDataSlotEXT) dispatcher.vkDestroyPrivateDataSlotEXT = Wrapped_vkDestroyPrivateDataSlotEXT;
if (original.vkSetPrivateDataEXT) dispatcher.vkSetPrivateDataEXT = Wrapped_vkSetPrivateDataEXT;
if (original.vkGetPrivateDataEXT) dispatcher.vkGetPrivateDataEXT = Wrapped_vkGetPrivateDataEXT;
if (original.vkGetPhysicalDeviceVideoEncodeQualityLevelPropertiesKHR) dispatcher.vkGetPhysicalDeviceVideoEncodeQualityLevelPropertiesKHR = Wrapped_vkGetPhysicalDeviceVideoEncodeQualityLevelPropertiesKHR;
if (original.vkGetEncodedVideoSessionParametersKHR) dispatcher.vkGetEncodedVideoSessionParametersKHR = Wrapped_vkGetEncodedVideoSessionParametersKHR;
if (original.vkCmdEncodeVideoKHR) dispatcher.vkCmdEncodeVideoKHR = Wrapped_vkCmdEncodeVideoKHR;
#if defined( VK_ENABLE_BETA_EXTENSIONS )
if (original.vkCreateCudaModuleNV) dispatcher.vkCreateCudaModuleNV = Wrapped_vkCreateCudaModuleNV;
if (original.vkGetCudaModuleCacheNV) dispatcher.vkGetCudaModuleCacheNV = Wrapped_vkGetCudaModuleCacheNV;
if (original.vkCreateCudaFunctionNV) dispatcher.vkCreateCudaFunctionNV = Wrapped_vkCreateCudaFunctionNV;
if (original.vkDestroyCudaModuleNV) dispatcher.vkDestroyCudaModuleNV = Wrapped_vkDestroyCudaModuleNV;
if (original.vkDestroyCudaFunctionNV) dispatcher.vkDestroyCudaFunctionNV = Wrapped_vkDestroyCudaFunctionNV;
if (original.vkCmdCudaLaunchKernelNV) dispatcher.vkCmdCudaLaunchKernelNV = Wrapped_vkCmdCudaLaunchKernelNV;
#else
#endif /*VK_ENABLE_BETA_EXTENSIONS*/
if (original.vkCmdDispatchTileQCOM) dispatcher.vkCmdDispatchTileQCOM = Wrapped_vkCmdDispatchTileQCOM;
if (original.vkCmdBeginPerTileExecutionQCOM) dispatcher.vkCmdBeginPerTileExecutionQCOM = Wrapped_vkCmdBeginPerTileExecutionQCOM;
if (original.vkCmdEndPerTileExecutionQCOM) dispatcher.vkCmdEndPerTileExecutionQCOM = Wrapped_vkCmdEndPerTileExecutionQCOM;
#if defined( VK_USE_PLATFORM_METAL_EXT )
if (original.vkExportMetalObjectsEXT) dispatcher.vkExportMetalObjectsEXT = Wrapped_vkExportMetalObjectsEXT;
#else
#endif /*VK_USE_PLATFORM_METAL_EXT*/
if (original.vkCmdSetEvent2KHR) dispatcher.vkCmdSetEvent2KHR = Wrapped_vkCmdSetEvent2KHR;
if (original.vkCmdResetEvent2KHR) dispatcher.vkCmdResetEvent2KHR = Wrapped_vkCmdResetEvent2KHR;
if (original.vkCmdWaitEvents2KHR) dispatcher.vkCmdWaitEvents2KHR = Wrapped_vkCmdWaitEvents2KHR;
if (original.vkCmdPipelineBarrier2KHR) dispatcher.vkCmdPipelineBarrier2KHR = Wrapped_vkCmdPipelineBarrier2KHR;
if (original.vkCmdWriteTimestamp2KHR) dispatcher.vkCmdWriteTimestamp2KHR = Wrapped_vkCmdWriteTimestamp2KHR;
if (original.vkQueueSubmit2KHR) dispatcher.vkQueueSubmit2KHR = Wrapped_vkQueueSubmit2KHR;
if (original.vkGetDescriptorSetLayoutSizeEXT) dispatcher.vkGetDescriptorSetLayoutSizeEXT = Wrapped_vkGetDescriptorSetLayoutSizeEXT;
if (original.vkGetDescriptorSetLayoutBindingOffsetEXT) dispatcher.vkGetDescriptorSetLayoutBindingOffsetEXT = Wrapped_vkGetDescriptorSetLayoutBindingOffsetEXT;
if (original.vkGetDescriptorEXT) dispatcher.vkGetDescriptorEXT = Wrapped_vkGetDescriptorEXT;
if (original.vkCmdBindDescriptorBuffersEXT) dispatcher.vkCmdBindDescriptorBuffersEXT = Wrapped_vkCmdBindDescriptorBuffersEXT;
if (original.vkCmdSetDescriptorBufferOffsetsEXT) dispatcher.vkCmdSetDescriptorBufferOffsetsEXT = Wrapped_vkCmdSetDescriptorBufferOffsetsEXT;
if (original.vkCmdBindDescriptorBufferEmbeddedSamplersEXT) dispatcher.vkCmdBindDescriptorBufferEmbeddedSamplersEXT = Wrapped_vkCmdBindDescriptorBufferEmbeddedSamplersEXT;
if (original.vkGetBufferOpaqueCaptureDescriptorDataEXT) dispatcher.vkGetBufferOpaqueCaptureDescriptorDataEXT = Wrapped_vkGetBufferOpaqueCaptureDescriptorDataEXT;
if (original.vkGetImageOpaqueCaptureDescriptorDataEXT) dispatcher.vkGetImageOpaqueCaptureDescriptorDataEXT = Wrapped_vkGetImageOpaqueCaptureDescriptorDataEXT;
if (original.vkGetImageViewOpaqueCaptureDescriptorDataEXT) dispatcher.vkGetImageViewOpaqueCaptureDescriptorDataEXT = Wrapped_vkGetImageViewOpaqueCaptureDescriptorDataEXT;
if (original.vkGetSamplerOpaqueCaptureDescriptorDataEXT) dispatcher.vkGetSamplerOpaqueCaptureDescriptorDataEXT = Wrapped_vkGetSamplerOpaqueCaptureDescriptorDataEXT;
if (original.vkGetAccelerationStructureOpaqueCaptureDescriptorDataEXT) dispatcher.vkGetAccelerationStructureOpaqueCaptureDescriptorDataEXT = Wrapped_vkGetAccelerationStructureOpaqueCaptureDescriptorDataEXT;
if (original.vkCmdSetFragmentShadingRateEnumNV) dispatcher.vkCmdSetFragmentShadingRateEnumNV = Wrapped_vkCmdSetFragmentShadingRateEnumNV;
if (original.vkCmdDrawMeshTasksEXT) dispatcher.vkCmdDrawMeshTasksEXT = Wrapped_vkCmdDrawMeshTasksEXT;
if (original.vkCmdDrawMeshTasksIndirectEXT) dispatcher.vkCmdDrawMeshTasksIndirectEXT = Wrapped_vkCmdDrawMeshTasksIndirectEXT;
if (original.vkCmdDrawMeshTasksIndirectCountEXT) dispatcher.vkCmdDrawMeshTasksIndirectCountEXT = Wrapped_vkCmdDrawMeshTasksIndirectCountEXT;
if (original.vkCmdCopyBuffer2KHR) dispatcher.vkCmdCopyBuffer2KHR = Wrapped_vkCmdCopyBuffer2KHR;
if (original.vkCmdCopyImage2KHR) dispatcher.vkCmdCopyImage2KHR = Wrapped_vkCmdCopyImage2KHR;
if (original.vkCmdCopyBufferToImage2KHR) dispatcher.vkCmdCopyBufferToImage2KHR = Wrapped_vkCmdCopyBufferToImage2KHR;
if (original.vkCmdCopyImageToBuffer2KHR) dispatcher.vkCmdCopyImageToBuffer2KHR = Wrapped_vkCmdCopyImageToBuffer2KHR;
if (original.vkCmdBlitImage2KHR) dispatcher.vkCmdBlitImage2KHR = Wrapped_vkCmdBlitImage2KHR;
if (original.vkCmdResolveImage2KHR) dispatcher.vkCmdResolveImage2KHR = Wrapped_vkCmdResolveImage2KHR;
if (original.vkGetDeviceFaultInfoEXT) dispatcher.vkGetDeviceFaultInfoEXT = Wrapped_vkGetDeviceFaultInfoEXT;
#if defined( VK_USE_PLATFORM_WIN32_KHR )
if (original.vkAcquireWinrtDisplayNV) dispatcher.vkAcquireWinrtDisplayNV = Wrapped_vkAcquireWinrtDisplayNV;
if (original.vkGetWinrtDisplayNV) dispatcher.vkGetWinrtDisplayNV = Wrapped_vkGetWinrtDisplayNV;
#else
#endif /*VK_USE_PLATFORM_WIN32_KHR*/
#if defined( VK_USE_PLATFORM_DIRECTFB_EXT )
if (original.vkCreateDirectFBSurfaceEXT) dispatcher.vkCreateDirectFBSurfaceEXT = Wrapped_vkCreateDirectFBSurfaceEXT;
if (original.vkGetPhysicalDeviceDirectFBPresentationSupportEXT) dispatcher.vkGetPhysicalDeviceDirectFBPresentationSupportEXT = Wrapped_vkGetPhysicalDeviceDirectFBPresentationSupportEXT;
#else
#endif /*VK_USE_PLATFORM_DIRECTFB_EXT*/
if (original.vkCmdSetVertexInputEXT) dispatcher.vkCmdSetVertexInputEXT = Wrapped_vkCmdSetVertexInputEXT;
#if defined( VK_USE_PLATFORM_FUCHSIA )
if (original.vkGetMemoryZirconHandleFUCHSIA) dispatcher.vkGetMemoryZirconHandleFUCHSIA = Wrapped_vkGetMemoryZirconHandleFUCHSIA;
if (original.vkGetMemoryZirconHandlePropertiesFUCHSIA) dispatcher.vkGetMemoryZirconHandlePropertiesFUCHSIA = Wrapped_vkGetMemoryZirconHandlePropertiesFUCHSIA;
#else
#endif /*VK_USE_PLATFORM_FUCHSIA*/
#if defined( VK_USE_PLATFORM_FUCHSIA )
if (original.vkImportSemaphoreZirconHandleFUCHSIA) dispatcher.vkImportSemaphoreZirconHandleFUCHSIA = Wrapped_vkImportSemaphoreZirconHandleFUCHSIA;
if (original.vkGetSemaphoreZirconHandleFUCHSIA) dispatcher.vkGetSemaphoreZirconHandleFUCHSIA = Wrapped_vkGetSemaphoreZirconHandleFUCHSIA;
#else
#endif /*VK_USE_PLATFORM_FUCHSIA*/
#if defined( VK_USE_PLATFORM_FUCHSIA )
if (original.vkCreateBufferCollectionFUCHSIA) dispatcher.vkCreateBufferCollectionFUCHSIA = Wrapped_vkCreateBufferCollectionFUCHSIA;
if (original.vkSetBufferCollectionImageConstraintsFUCHSIA) dispatcher.vkSetBufferCollectionImageConstraintsFUCHSIA = Wrapped_vkSetBufferCollectionImageConstraintsFUCHSIA;
if (original.vkSetBufferCollectionBufferConstraintsFUCHSIA) dispatcher.vkSetBufferCollectionBufferConstraintsFUCHSIA = Wrapped_vkSetBufferCollectionBufferConstraintsFUCHSIA;
if (original.vkDestroyBufferCollectionFUCHSIA) dispatcher.vkDestroyBufferCollectionFUCHSIA = Wrapped_vkDestroyBufferCollectionFUCHSIA;
if (original.vkGetBufferCollectionPropertiesFUCHSIA) dispatcher.vkGetBufferCollectionPropertiesFUCHSIA = Wrapped_vkGetBufferCollectionPropertiesFUCHSIA;
#else
#endif /*VK_USE_PLATFORM_FUCHSIA*/
if (original.vkGetDeviceSubpassShadingMaxWorkgroupSizeHUAWEI) dispatcher.vkGetDeviceSubpassShadingMaxWorkgroupSizeHUAWEI = Wrapped_vkGetDeviceSubpassShadingMaxWorkgroupSizeHUAWEI;
if (original.vkCmdSubpassShadingHUAWEI) dispatcher.vkCmdSubpassShadingHUAWEI = Wrapped_vkCmdSubpassShadingHUAWEI;
if (original.vkCmdBindInvocationMaskHUAWEI) dispatcher.vkCmdBindInvocationMaskHUAWEI = Wrapped_vkCmdBindInvocationMaskHUAWEI;
if (original.vkGetMemoryRemoteAddressNV) dispatcher.vkGetMemoryRemoteAddressNV = Wrapped_vkGetMemoryRemoteAddressNV;
if (original.vkGetPipelinePropertiesEXT) dispatcher.vkGetPipelinePropertiesEXT = Wrapped_vkGetPipelinePropertiesEXT;
if (original.vkCmdSetPatchControlPointsEXT) dispatcher.vkCmdSetPatchControlPointsEXT = Wrapped_vkCmdSetPatchControlPointsEXT;
if (original.vkCmdSetRasterizerDiscardEnableEXT) dispatcher.vkCmdSetRasterizerDiscardEnableEXT = Wrapped_vkCmdSetRasterizerDiscardEnableEXT;
if (original.vkCmdSetDepthBiasEnableEXT) dispatcher.vkCmdSetDepthBiasEnableEXT = Wrapped_vkCmdSetDepthBiasEnableEXT;
if (original.vkCmdSetLogicOpEXT) dispatcher.vkCmdSetLogicOpEXT = Wrapped_vkCmdSetLogicOpEXT;
if (original.vkCmdSetPrimitiveRestartEnableEXT) dispatcher.vkCmdSetPrimitiveRestartEnableEXT = Wrapped_vkCmdSetPrimitiveRestartEnableEXT;
#if defined( VK_USE_PLATFORM_SCREEN_QNX )
if (original.vkCreateScreenSurfaceQNX) dispatcher.vkCreateScreenSurfaceQNX = Wrapped_vkCreateScreenSurfaceQNX;
if (original.vkGetPhysicalDeviceScreenPresentationSupportQNX) dispatcher.vkGetPhysicalDeviceScreenPresentationSupportQNX = Wrapped_vkGetPhysicalDeviceScreenPresentationSupportQNX;
#else
#endif /*VK_USE_PLATFORM_SCREEN_QNX*/
if (original.vkCmdSetColorWriteEnableEXT) dispatcher.vkCmdSetColorWriteEnableEXT = Wrapped_vkCmdSetColorWriteEnableEXT;
if (original.vkCmdTraceRaysIndirect2KHR) dispatcher.vkCmdTraceRaysIndirect2KHR = Wrapped_vkCmdTraceRaysIndirect2KHR;
if (original.vkCmdDrawMultiEXT) dispatcher.vkCmdDrawMultiEXT = Wrapped_vkCmdDrawMultiEXT;
if (original.vkCmdDrawMultiIndexedEXT) dispatcher.vkCmdDrawMultiIndexedEXT = Wrapped_vkCmdDrawMultiIndexedEXT;
if (original.vkCreateMicromapEXT) dispatcher.vkCreateMicromapEXT = Wrapped_vkCreateMicromapEXT;
if (original.vkDestroyMicromapEXT) dispatcher.vkDestroyMicromapEXT = Wrapped_vkDestroyMicromapEXT;
if (original.vkCmdBuildMicromapsEXT) dispatcher.vkCmdBuildMicromapsEXT = Wrapped_vkCmdBuildMicromapsEXT;
if (original.vkBuildMicromapsEXT) dispatcher.vkBuildMicromapsEXT = Wrapped_vkBuildMicromapsEXT;
if (original.vkCopyMicromapEXT) dispatcher.vkCopyMicromapEXT = Wrapped_vkCopyMicromapEXT;
if (original.vkCopyMicromapToMemoryEXT) dispatcher.vkCopyMicromapToMemoryEXT = Wrapped_vkCopyMicromapToMemoryEXT;
if (original.vkCopyMemoryToMicromapEXT) dispatcher.vkCopyMemoryToMicromapEXT = Wrapped_vkCopyMemoryToMicromapEXT;
if (original.vkWriteMicromapsPropertiesEXT) dispatcher.vkWriteMicromapsPropertiesEXT = Wrapped_vkWriteMicromapsPropertiesEXT;
if (original.vkCmdCopyMicromapEXT) dispatcher.vkCmdCopyMicromapEXT = Wrapped_vkCmdCopyMicromapEXT;
if (original.vkCmdCopyMicromapToMemoryEXT) dispatcher.vkCmdCopyMicromapToMemoryEXT = Wrapped_vkCmdCopyMicromapToMemoryEXT;
if (original.vkCmdCopyMemoryToMicromapEXT) dispatcher.vkCmdCopyMemoryToMicromapEXT = Wrapped_vkCmdCopyMemoryToMicromapEXT;
if (original.vkCmdWriteMicromapsPropertiesEXT) dispatcher.vkCmdWriteMicromapsPropertiesEXT = Wrapped_vkCmdWriteMicromapsPropertiesEXT;
if (original.vkGetDeviceMicromapCompatibilityEXT) dispatcher.vkGetDeviceMicromapCompatibilityEXT = Wrapped_vkGetDeviceMicromapCompatibilityEXT;
if (original.vkGetMicromapBuildSizesEXT) dispatcher.vkGetMicromapBuildSizesEXT = Wrapped_vkGetMicromapBuildSizesEXT;
if (original.vkCmdDrawClusterHUAWEI) dispatcher.vkCmdDrawClusterHUAWEI = Wrapped_vkCmdDrawClusterHUAWEI;
if (original.vkCmdDrawClusterIndirectHUAWEI) dispatcher.vkCmdDrawClusterIndirectHUAWEI = Wrapped_vkCmdDrawClusterIndirectHUAWEI;
if (original.vkSetDeviceMemoryPriorityEXT) dispatcher.vkSetDeviceMemoryPriorityEXT = Wrapped_vkSetDeviceMemoryPriorityEXT;
if (original.vkGetDeviceBufferMemoryRequirementsKHR) dispatcher.vkGetDeviceBufferMemoryRequirementsKHR = Wrapped_vkGetDeviceBufferMemoryRequirementsKHR;
if (original.vkGetDeviceImageMemoryRequirementsKHR) dispatcher.vkGetDeviceImageMemoryRequirementsKHR = Wrapped_vkGetDeviceImageMemoryRequirementsKHR;
if (original.vkGetDeviceImageSparseMemoryRequirementsKHR) dispatcher.vkGetDeviceImageSparseMemoryRequirementsKHR = Wrapped_vkGetDeviceImageSparseMemoryRequirementsKHR;
if (original.vkGetDescriptorSetLayoutHostMappingInfoVALVE) dispatcher.vkGetDescriptorSetLayoutHostMappingInfoVALVE = Wrapped_vkGetDescriptorSetLayoutHostMappingInfoVALVE;
if (original.vkGetDescriptorSetHostMappingVALVE) dispatcher.vkGetDescriptorSetHostMappingVALVE = Wrapped_vkGetDescriptorSetHostMappingVALVE;
if (original.vkCmdCopyMemoryIndirectNV) dispatcher.vkCmdCopyMemoryIndirectNV = Wrapped_vkCmdCopyMemoryIndirectNV;
if (original.vkCmdCopyMemoryToImageIndirectNV) dispatcher.vkCmdCopyMemoryToImageIndirectNV = Wrapped_vkCmdCopyMemoryToImageIndirectNV;
if (original.vkCmdDecompressMemoryNV) dispatcher.vkCmdDecompressMemoryNV = Wrapped_vkCmdDecompressMemoryNV;
if (original.vkCmdDecompressMemoryIndirectCountNV) dispatcher.vkCmdDecompressMemoryIndirectCountNV = Wrapped_vkCmdDecompressMemoryIndirectCountNV;
if (original.vkGetPipelineIndirectMemoryRequirementsNV) dispatcher.vkGetPipelineIndirectMemoryRequirementsNV = Wrapped_vkGetPipelineIndirectMemoryRequirementsNV;
if (original.vkCmdUpdatePipelineIndirectBufferNV) dispatcher.vkCmdUpdatePipelineIndirectBufferNV = Wrapped_vkCmdUpdatePipelineIndirectBufferNV;
if (original.vkGetPipelineIndirectDeviceAddressNV) dispatcher.vkGetPipelineIndirectDeviceAddressNV = Wrapped_vkGetPipelineIndirectDeviceAddressNV;
#if defined( VK_USE_PLATFORM_OHOS )
if (original.vkGetNativeBufferPropertiesOHOS) dispatcher.vkGetNativeBufferPropertiesOHOS = Wrapped_vkGetNativeBufferPropertiesOHOS;
if (original.vkGetMemoryNativeBufferOHOS) dispatcher.vkGetMemoryNativeBufferOHOS = Wrapped_vkGetMemoryNativeBufferOHOS;
#else
#endif /*VK_USE_PLATFORM_OHOS*/
if (original.vkCmdSetDepthClampEnableEXT) dispatcher.vkCmdSetDepthClampEnableEXT = Wrapped_vkCmdSetDepthClampEnableEXT;
if (original.vkCmdSetPolygonModeEXT) dispatcher.vkCmdSetPolygonModeEXT = Wrapped_vkCmdSetPolygonModeEXT;
if (original.vkCmdSetRasterizationSamplesEXT) dispatcher.vkCmdSetRasterizationSamplesEXT = Wrapped_vkCmdSetRasterizationSamplesEXT;
if (original.vkCmdSetSampleMaskEXT) dispatcher.vkCmdSetSampleMaskEXT = Wrapped_vkCmdSetSampleMaskEXT;
if (original.vkCmdSetAlphaToCoverageEnableEXT) dispatcher.vkCmdSetAlphaToCoverageEnableEXT = Wrapped_vkCmdSetAlphaToCoverageEnableEXT;
if (original.vkCmdSetAlphaToOneEnableEXT) dispatcher.vkCmdSetAlphaToOneEnableEXT = Wrapped_vkCmdSetAlphaToOneEnableEXT;
if (original.vkCmdSetLogicOpEnableEXT) dispatcher.vkCmdSetLogicOpEnableEXT = Wrapped_vkCmdSetLogicOpEnableEXT;
if (original.vkCmdSetColorBlendEnableEXT) dispatcher.vkCmdSetColorBlendEnableEXT = Wrapped_vkCmdSetColorBlendEnableEXT;
if (original.vkCmdSetColorBlendEquationEXT) dispatcher.vkCmdSetColorBlendEquationEXT = Wrapped_vkCmdSetColorBlendEquationEXT;
if (original.vkCmdSetColorWriteMaskEXT) dispatcher.vkCmdSetColorWriteMaskEXT = Wrapped_vkCmdSetColorWriteMaskEXT;
if (original.vkCmdSetTessellationDomainOriginEXT) dispatcher.vkCmdSetTessellationDomainOriginEXT = Wrapped_vkCmdSetTessellationDomainOriginEXT;
if (original.vkCmdSetRasterizationStreamEXT) dispatcher.vkCmdSetRasterizationStreamEXT = Wrapped_vkCmdSetRasterizationStreamEXT;
if (original.vkCmdSetConservativeRasterizationModeEXT) dispatcher.vkCmdSetConservativeRasterizationModeEXT = Wrapped_vkCmdSetConservativeRasterizationModeEXT;
if (original.vkCmdSetExtraPrimitiveOverestimationSizeEXT) dispatcher.vkCmdSetExtraPrimitiveOverestimationSizeEXT = Wrapped_vkCmdSetExtraPrimitiveOverestimationSizeEXT;
if (original.vkCmdSetDepthClipEnableEXT) dispatcher.vkCmdSetDepthClipEnableEXT = Wrapped_vkCmdSetDepthClipEnableEXT;
if (original.vkCmdSetSampleLocationsEnableEXT) dispatcher.vkCmdSetSampleLocationsEnableEXT = Wrapped_vkCmdSetSampleLocationsEnableEXT;
if (original.vkCmdSetColorBlendAdvancedEXT) dispatcher.vkCmdSetColorBlendAdvancedEXT = Wrapped_vkCmdSetColorBlendAdvancedEXT;
if (original.vkCmdSetProvokingVertexModeEXT) dispatcher.vkCmdSetProvokingVertexModeEXT = Wrapped_vkCmdSetProvokingVertexModeEXT;
if (original.vkCmdSetLineRasterizationModeEXT) dispatcher.vkCmdSetLineRasterizationModeEXT = Wrapped_vkCmdSetLineRasterizationModeEXT;
if (original.vkCmdSetLineStippleEnableEXT) dispatcher.vkCmdSetLineStippleEnableEXT = Wrapped_vkCmdSetLineStippleEnableEXT;
if (original.vkCmdSetDepthClipNegativeOneToOneEXT) dispatcher.vkCmdSetDepthClipNegativeOneToOneEXT = Wrapped_vkCmdSetDepthClipNegativeOneToOneEXT;
if (original.vkCmdSetViewportWScalingEnableNV) dispatcher.vkCmdSetViewportWScalingEnableNV = Wrapped_vkCmdSetViewportWScalingEnableNV;
if (original.vkCmdSetViewportSwizzleNV) dispatcher.vkCmdSetViewportSwizzleNV = Wrapped_vkCmdSetViewportSwizzleNV;
if (original.vkCmdSetCoverageToColorEnableNV) dispatcher.vkCmdSetCoverageToColorEnableNV = Wrapped_vkCmdSetCoverageToColorEnableNV;
if (original.vkCmdSetCoverageToColorLocationNV) dispatcher.vkCmdSetCoverageToColorLocationNV = Wrapped_vkCmdSetCoverageToColorLocationNV;
if (original.vkCmdSetCoverageModulationModeNV) dispatcher.vkCmdSetCoverageModulationModeNV = Wrapped_vkCmdSetCoverageModulationModeNV;
if (original.vkCmdSetCoverageModulationTableEnableNV) dispatcher.vkCmdSetCoverageModulationTableEnableNV = Wrapped_vkCmdSetCoverageModulationTableEnableNV;
if (original.vkCmdSetCoverageModulationTableNV) dispatcher.vkCmdSetCoverageModulationTableNV = Wrapped_vkCmdSetCoverageModulationTableNV;
if (original.vkCmdSetShadingRateImageEnableNV) dispatcher.vkCmdSetShadingRateImageEnableNV = Wrapped_vkCmdSetShadingRateImageEnableNV;
if (original.vkCmdSetRepresentativeFragmentTestEnableNV) dispatcher.vkCmdSetRepresentativeFragmentTestEnableNV = Wrapped_vkCmdSetRepresentativeFragmentTestEnableNV;
if (original.vkCmdSetCoverageReductionModeNV) dispatcher.vkCmdSetCoverageReductionModeNV = Wrapped_vkCmdSetCoverageReductionModeNV;
if (original.vkCreateTensorARM) dispatcher.vkCreateTensorARM = Wrapped_vkCreateTensorARM;
if (original.vkDestroyTensorARM) dispatcher.vkDestroyTensorARM = Wrapped_vkDestroyTensorARM;
if (original.vkCreateTensorViewARM) dispatcher.vkCreateTensorViewARM = Wrapped_vkCreateTensorViewARM;
if (original.vkDestroyTensorViewARM) dispatcher.vkDestroyTensorViewARM = Wrapped_vkDestroyTensorViewARM;
if (original.vkGetTensorMemoryRequirementsARM) dispatcher.vkGetTensorMemoryRequirementsARM = Wrapped_vkGetTensorMemoryRequirementsARM;
if (original.vkBindTensorMemoryARM) dispatcher.vkBindTensorMemoryARM = Wrapped_vkBindTensorMemoryARM;
if (original.vkGetDeviceTensorMemoryRequirementsARM) dispatcher.vkGetDeviceTensorMemoryRequirementsARM = Wrapped_vkGetDeviceTensorMemoryRequirementsARM;
if (original.vkCmdCopyTensorARM) dispatcher.vkCmdCopyTensorARM = Wrapped_vkCmdCopyTensorARM;
if (original.vkGetPhysicalDeviceExternalTensorPropertiesARM) dispatcher.vkGetPhysicalDeviceExternalTensorPropertiesARM = Wrapped_vkGetPhysicalDeviceExternalTensorPropertiesARM;
if (original.vkGetTensorOpaqueCaptureDescriptorDataARM) dispatcher.vkGetTensorOpaqueCaptureDescriptorDataARM = Wrapped_vkGetTensorOpaqueCaptureDescriptorDataARM;
if (original.vkGetTensorViewOpaqueCaptureDescriptorDataARM) dispatcher.vkGetTensorViewOpaqueCaptureDescriptorDataARM = Wrapped_vkGetTensorViewOpaqueCaptureDescriptorDataARM;
if (original.vkGetShaderModuleIdentifierEXT) dispatcher.vkGetShaderModuleIdentifierEXT = Wrapped_vkGetShaderModuleIdentifierEXT;
if (original.vkGetShaderModuleCreateInfoIdentifierEXT) dispatcher.vkGetShaderModuleCreateInfoIdentifierEXT = Wrapped_vkGetShaderModuleCreateInfoIdentifierEXT;
if (original.vkGetPhysicalDeviceOpticalFlowImageFormatsNV) dispatcher.vkGetPhysicalDeviceOpticalFlowImageFormatsNV = Wrapped_vkGetPhysicalDeviceOpticalFlowImageFormatsNV;
if (original.vkCreateOpticalFlowSessionNV) dispatcher.vkCreateOpticalFlowSessionNV = Wrapped_vkCreateOpticalFlowSessionNV;
if (original.vkDestroyOpticalFlowSessionNV) dispatcher.vkDestroyOpticalFlowSessionNV = Wrapped_vkDestroyOpticalFlowSessionNV;
if (original.vkBindOpticalFlowSessionImageNV) dispatcher.vkBindOpticalFlowSessionImageNV = Wrapped_vkBindOpticalFlowSessionImageNV;
if (original.vkCmdOpticalFlowExecuteNV) dispatcher.vkCmdOpticalFlowExecuteNV = Wrapped_vkCmdOpticalFlowExecuteNV;
if (original.vkCmdBindIndexBuffer2KHR) dispatcher.vkCmdBindIndexBuffer2KHR = Wrapped_vkCmdBindIndexBuffer2KHR;
if (original.vkGetRenderingAreaGranularityKHR) dispatcher.vkGetRenderingAreaGranularityKHR = Wrapped_vkGetRenderingAreaGranularityKHR;
if (original.vkGetDeviceImageSubresourceLayoutKHR) dispatcher.vkGetDeviceImageSubresourceLayoutKHR = Wrapped_vkGetDeviceImageSubresourceLayoutKHR;
if (original.vkGetImageSubresourceLayout2KHR) dispatcher.vkGetImageSubresourceLayout2KHR = Wrapped_vkGetImageSubresourceLayout2KHR;
if (original.vkAntiLagUpdateAMD) dispatcher.vkAntiLagUpdateAMD = Wrapped_vkAntiLagUpdateAMD;
if (original.vkWaitForPresent2KHR) dispatcher.vkWaitForPresent2KHR = Wrapped_vkWaitForPresent2KHR;
if (original.vkCreateShadersEXT) dispatcher.vkCreateShadersEXT = Wrapped_vkCreateShadersEXT;
if (original.vkDestroyShaderEXT) dispatcher.vkDestroyShaderEXT = Wrapped_vkDestroyShaderEXT;
if (original.vkGetShaderBinaryDataEXT) dispatcher.vkGetShaderBinaryDataEXT = Wrapped_vkGetShaderBinaryDataEXT;
if (original.vkCmdBindShadersEXT) dispatcher.vkCmdBindShadersEXT = Wrapped_vkCmdBindShadersEXT;
if (original.vkCmdSetDepthClampRangeEXT) dispatcher.vkCmdSetDepthClampRangeEXT = Wrapped_vkCmdSetDepthClampRangeEXT;
if (original.vkCreatePipelineBinariesKHR) dispatcher.vkCreatePipelineBinariesKHR = Wrapped_vkCreatePipelineBinariesKHR;
if (original.vkDestroyPipelineBinaryKHR) dispatcher.vkDestroyPipelineBinaryKHR = Wrapped_vkDestroyPipelineBinaryKHR;
if (original.vkGetPipelineKeyKHR) dispatcher.vkGetPipelineKeyKHR = Wrapped_vkGetPipelineKeyKHR;
if (original.vkGetPipelineBinaryDataKHR) dispatcher.vkGetPipelineBinaryDataKHR = Wrapped_vkGetPipelineBinaryDataKHR;
if (original.vkReleaseCapturedPipelineDataKHR) dispatcher.vkReleaseCapturedPipelineDataKHR = Wrapped_vkReleaseCapturedPipelineDataKHR;
if (original.vkGetFramebufferTilePropertiesQCOM) dispatcher.vkGetFramebufferTilePropertiesQCOM = Wrapped_vkGetFramebufferTilePropertiesQCOM;
if (original.vkGetDynamicRenderingTilePropertiesQCOM) dispatcher.vkGetDynamicRenderingTilePropertiesQCOM = Wrapped_vkGetDynamicRenderingTilePropertiesQCOM;
if (original.vkReleaseSwapchainImagesKHR) dispatcher.vkReleaseSwapchainImagesKHR = Wrapped_vkReleaseSwapchainImagesKHR;
if (original.vkGetPhysicalDeviceCooperativeVectorPropertiesNV) dispatcher.vkGetPhysicalDeviceCooperativeVectorPropertiesNV = Wrapped_vkGetPhysicalDeviceCooperativeVectorPropertiesNV;
if (original.vkConvertCooperativeVectorMatrixNV) dispatcher.vkConvertCooperativeVectorMatrixNV = Wrapped_vkConvertCooperativeVectorMatrixNV;
if (original.vkCmdConvertCooperativeVectorMatrixNV) dispatcher.vkCmdConvertCooperativeVectorMatrixNV = Wrapped_vkCmdConvertCooperativeVectorMatrixNV;
if (original.vkSetLatencySleepModeNV) dispatcher.vkSetLatencySleepModeNV = Wrapped_vkSetLatencySleepModeNV;
if (original.vkLatencySleepNV) dispatcher.vkLatencySleepNV = Wrapped_vkLatencySleepNV;
if (original.vkSetLatencyMarkerNV) dispatcher.vkSetLatencyMarkerNV = Wrapped_vkSetLatencyMarkerNV;
if (original.vkGetLatencyTimingsNV) dispatcher.vkGetLatencyTimingsNV = Wrapped_vkGetLatencyTimingsNV;
if (original.vkQueueNotifyOutOfBandNV) dispatcher.vkQueueNotifyOutOfBandNV = Wrapped_vkQueueNotifyOutOfBandNV;
if (original.vkGetPhysicalDeviceCooperativeMatrixPropertiesKHR) dispatcher.vkGetPhysicalDeviceCooperativeMatrixPropertiesKHR = Wrapped_vkGetPhysicalDeviceCooperativeMatrixPropertiesKHR;
if (original.vkCreateDataGraphPipelinesARM) dispatcher.vkCreateDataGraphPipelinesARM = Wrapped_vkCreateDataGraphPipelinesARM;
if (original.vkCreateDataGraphPipelineSessionARM) dispatcher.vkCreateDataGraphPipelineSessionARM = Wrapped_vkCreateDataGraphPipelineSessionARM;
if (original.vkGetDataGraphPipelineSessionBindPointRequirementsARM) dispatcher.vkGetDataGraphPipelineSessionBindPointRequirementsARM = Wrapped_vkGetDataGraphPipelineSessionBindPointRequirementsARM;
if (original.vkGetDataGraphPipelineSessionMemoryRequirementsARM) dispatcher.vkGetDataGraphPipelineSessionMemoryRequirementsARM = Wrapped_vkGetDataGraphPipelineSessionMemoryRequirementsARM;
if (original.vkBindDataGraphPipelineSessionMemoryARM) dispatcher.vkBindDataGraphPipelineSessionMemoryARM = Wrapped_vkBindDataGraphPipelineSessionMemoryARM;
if (original.vkDestroyDataGraphPipelineSessionARM) dispatcher.vkDestroyDataGraphPipelineSessionARM = Wrapped_vkDestroyDataGraphPipelineSessionARM;
if (original.vkCmdDispatchDataGraphARM) dispatcher.vkCmdDispatchDataGraphARM = Wrapped_vkCmdDispatchDataGraphARM;
if (original.vkGetDataGraphPipelineAvailablePropertiesARM) dispatcher.vkGetDataGraphPipelineAvailablePropertiesARM = Wrapped_vkGetDataGraphPipelineAvailablePropertiesARM;
if (original.vkGetDataGraphPipelinePropertiesARM) dispatcher.vkGetDataGraphPipelinePropertiesARM = Wrapped_vkGetDataGraphPipelinePropertiesARM;
if (original.vkGetPhysicalDeviceQueueFamilyDataGraphPropertiesARM) dispatcher.vkGetPhysicalDeviceQueueFamilyDataGraphPropertiesARM = Wrapped_vkGetPhysicalDeviceQueueFamilyDataGraphPropertiesARM;
if (original.vkGetPhysicalDeviceQueueFamilyDataGraphProcessingEnginePropertiesARM) dispatcher.vkGetPhysicalDeviceQueueFamilyDataGraphProcessingEnginePropertiesARM = Wrapped_vkGetPhysicalDeviceQueueFamilyDataGraphProcessingEnginePropertiesARM;
if (original.vkCmdSetAttachmentFeedbackLoopEnableEXT) dispatcher.vkCmdSetAttachmentFeedbackLoopEnableEXT = Wrapped_vkCmdSetAttachmentFeedbackLoopEnableEXT;
#if defined( VK_USE_PLATFORM_SCREEN_QNX )
if (original.vkGetScreenBufferPropertiesQNX) dispatcher.vkGetScreenBufferPropertiesQNX = Wrapped_vkGetScreenBufferPropertiesQNX;
#else
#endif /*VK_USE_PLATFORM_SCREEN_QNX*/
if (original.vkCmdSetLineStippleKHR) dispatcher.vkCmdSetLineStippleKHR = Wrapped_vkCmdSetLineStippleKHR;
if (original.vkGetPhysicalDeviceCalibrateableTimeDomainsKHR) dispatcher.vkGetPhysicalDeviceCalibrateableTimeDomainsKHR = Wrapped_vkGetPhysicalDeviceCalibrateableTimeDomainsKHR;
if (original.vkGetCalibratedTimestampsKHR) dispatcher.vkGetCalibratedTimestampsKHR = Wrapped_vkGetCalibratedTimestampsKHR;
if (original.vkCmdBindDescriptorSets2KHR) dispatcher.vkCmdBindDescriptorSets2KHR = Wrapped_vkCmdBindDescriptorSets2KHR;
if (original.vkCmdPushConstants2KHR) dispatcher.vkCmdPushConstants2KHR = Wrapped_vkCmdPushConstants2KHR;
if (original.vkCmdPushDescriptorSet2KHR) dispatcher.vkCmdPushDescriptorSet2KHR = Wrapped_vkCmdPushDescriptorSet2KHR;
if (original.vkCmdPushDescriptorSetWithTemplate2KHR) dispatcher.vkCmdPushDescriptorSetWithTemplate2KHR = Wrapped_vkCmdPushDescriptorSetWithTemplate2KHR;
if (original.vkCmdSetDescriptorBufferOffsets2EXT) dispatcher.vkCmdSetDescriptorBufferOffsets2EXT = Wrapped_vkCmdSetDescriptorBufferOffsets2EXT;
if (original.vkCmdBindDescriptorBufferEmbeddedSamplers2EXT) dispatcher.vkCmdBindDescriptorBufferEmbeddedSamplers2EXT = Wrapped_vkCmdBindDescriptorBufferEmbeddedSamplers2EXT;
if (original.vkCmdBindTileMemoryQCOM) dispatcher.vkCmdBindTileMemoryQCOM = Wrapped_vkCmdBindTileMemoryQCOM;
if (original.vkCmdCopyMemoryIndirectKHR) dispatcher.vkCmdCopyMemoryIndirectKHR = Wrapped_vkCmdCopyMemoryIndirectKHR;
if (original.vkCmdCopyMemoryToImageIndirectKHR) dispatcher.vkCmdCopyMemoryToImageIndirectKHR = Wrapped_vkCmdCopyMemoryToImageIndirectKHR;
if (original.vkCmdDecompressMemoryEXT) dispatcher.vkCmdDecompressMemoryEXT = Wrapped_vkCmdDecompressMemoryEXT;
if (original.vkCmdDecompressMemoryIndirectCountEXT) dispatcher.vkCmdDecompressMemoryIndirectCountEXT = Wrapped_vkCmdDecompressMemoryIndirectCountEXT;
if (original.vkCreateExternalComputeQueueNV) dispatcher.vkCreateExternalComputeQueueNV = Wrapped_vkCreateExternalComputeQueueNV;
if (original.vkDestroyExternalComputeQueueNV) dispatcher.vkDestroyExternalComputeQueueNV = Wrapped_vkDestroyExternalComputeQueueNV;
if (original.vkGetExternalComputeQueueDataNV) dispatcher.vkGetExternalComputeQueueDataNV = Wrapped_vkGetExternalComputeQueueDataNV;
if (original.vkGetClusterAccelerationStructureBuildSizesNV) dispatcher.vkGetClusterAccelerationStructureBuildSizesNV = Wrapped_vkGetClusterAccelerationStructureBuildSizesNV;
if (original.vkCmdBuildClusterAccelerationStructureIndirectNV) dispatcher.vkCmdBuildClusterAccelerationStructureIndirectNV = Wrapped_vkCmdBuildClusterAccelerationStructureIndirectNV;
if (original.vkGetPartitionedAccelerationStructuresBuildSizesNV) dispatcher.vkGetPartitionedAccelerationStructuresBuildSizesNV = Wrapped_vkGetPartitionedAccelerationStructuresBuildSizesNV;
if (original.vkCmdBuildPartitionedAccelerationStructuresNV) dispatcher.vkCmdBuildPartitionedAccelerationStructuresNV = Wrapped_vkCmdBuildPartitionedAccelerationStructuresNV;
if (original.vkGetGeneratedCommandsMemoryRequirementsEXT) dispatcher.vkGetGeneratedCommandsMemoryRequirementsEXT = Wrapped_vkGetGeneratedCommandsMemoryRequirementsEXT;
if (original.vkCmdPreprocessGeneratedCommandsEXT) dispatcher.vkCmdPreprocessGeneratedCommandsEXT = Wrapped_vkCmdPreprocessGeneratedCommandsEXT;
if (original.vkCmdExecuteGeneratedCommandsEXT) dispatcher.vkCmdExecuteGeneratedCommandsEXT = Wrapped_vkCmdExecuteGeneratedCommandsEXT;
if (original.vkCreateIndirectCommandsLayoutEXT) dispatcher.vkCreateIndirectCommandsLayoutEXT = Wrapped_vkCreateIndirectCommandsLayoutEXT;
if (original.vkDestroyIndirectCommandsLayoutEXT) dispatcher.vkDestroyIndirectCommandsLayoutEXT = Wrapped_vkDestroyIndirectCommandsLayoutEXT;
if (original.vkCreateIndirectExecutionSetEXT) dispatcher.vkCreateIndirectExecutionSetEXT = Wrapped_vkCreateIndirectExecutionSetEXT;
if (original.vkDestroyIndirectExecutionSetEXT) dispatcher.vkDestroyIndirectExecutionSetEXT = Wrapped_vkDestroyIndirectExecutionSetEXT;
if (original.vkUpdateIndirectExecutionSetPipelineEXT) dispatcher.vkUpdateIndirectExecutionSetPipelineEXT = Wrapped_vkUpdateIndirectExecutionSetPipelineEXT;
if (original.vkUpdateIndirectExecutionSetShaderEXT) dispatcher.vkUpdateIndirectExecutionSetShaderEXT = Wrapped_vkUpdateIndirectExecutionSetShaderEXT;
#if defined( VK_USE_PLATFORM_OHOS )
if (original.vkCreateSurfaceOHOS) dispatcher.vkCreateSurfaceOHOS = Wrapped_vkCreateSurfaceOHOS;
#else
#endif /*VK_USE_PLATFORM_OHOS*/
#if defined( VK_USE_PLATFORM_OHOS )
if (original.vkGetSwapchainGrallocUsageOHOS) dispatcher.vkGetSwapchainGrallocUsageOHOS = Wrapped_vkGetSwapchainGrallocUsageOHOS;
if (original.vkAcquireImageOHOS) dispatcher.vkAcquireImageOHOS = Wrapped_vkAcquireImageOHOS;
if (original.vkQueueSignalReleaseImageOHOS) dispatcher.vkQueueSignalReleaseImageOHOS = Wrapped_vkQueueSignalReleaseImageOHOS;
#else
#endif /*VK_USE_PLATFORM_OHOS*/
if (original.vkGetPhysicalDeviceCooperativeMatrixFlexibleDimensionsPropertiesNV) dispatcher.vkGetPhysicalDeviceCooperativeMatrixFlexibleDimensionsPropertiesNV = Wrapped_vkGetPhysicalDeviceCooperativeMatrixFlexibleDimensionsPropertiesNV;
#if defined( VK_USE_PLATFORM_METAL_EXT )
if (original.vkGetMemoryMetalHandleEXT) dispatcher.vkGetMemoryMetalHandleEXT = Wrapped_vkGetMemoryMetalHandleEXT;
if (original.vkGetMemoryMetalHandlePropertiesEXT) dispatcher.vkGetMemoryMetalHandlePropertiesEXT = Wrapped_vkGetMemoryMetalHandlePropertiesEXT;
#else
#endif /*VK_USE_PLATFORM_METAL_EXT*/
if (original.vkEnumeratePhysicalDeviceQueueFamilyPerformanceCountersByRegionARM) dispatcher.vkEnumeratePhysicalDeviceQueueFamilyPerformanceCountersByRegionARM = Wrapped_vkEnumeratePhysicalDeviceQueueFamilyPerformanceCountersByRegionARM;
if (original.vkCmdEndRendering2EXT) dispatcher.vkCmdEndRendering2EXT = Wrapped_vkCmdEndRendering2EXT;
if (original.vkCmdBeginCustomResolveEXT) dispatcher.vkCmdBeginCustomResolveEXT = Wrapped_vkCmdBeginCustomResolveEXT;
if (original.vkCmdEndRendering2KHR) dispatcher.vkCmdEndRendering2KHR = Wrapped_vkCmdEndRendering2KHR;
}
