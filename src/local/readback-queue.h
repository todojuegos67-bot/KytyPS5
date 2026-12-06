#pragma once
// KYTY_READBACK_QUEUE: guest readback copies of GPU data that is already written run on a
// transfer-only queue (the copy engine). A copy waits on the graphics timeline only for the
// last GPU write of the bytes it reads, instead of queueing behind everything submitted to the
// single graphics queue (a guest reading data written frames ago otherwise waits for the whole
// in-flight frame). Buffers are then shared by both queue families (VK_SHARING_MODE_CONCURRENT).
//
// This queue is not ordered with the graphics command stream, only with the graphics timeline.
// With deferred submits (KYTY_DEFERRED_SUBMIT) the recording worker records the copy and submits
// it, after the graphics submissions queued before it: a copy never waits on a tick the driver has
// not been given yet. Windows drivers stall presents, and every submission behind their device lock,
// on such a wait-before-signal, and the worker's own submission of that tick is one of them.
// Without them the GPU thread records and submits.

#include "common/assert.h"
#include "device-fault.h"
#include "live-census.h"
#include "live-counters.h"
#include "graphics/host_gpu/graphicContext.h"
#ifdef KYTY_LOCAL_VULKAN_RECORDING
#include "vulkan-recording.h"
#endif

#include <array>
#include <atomic>
#include <cstdint>
#include <cstdio>
#include <mutex>
#include <span>
#include <utility>

namespace ReadbackQueue {

// (rb-libre) KYTY_RB_LIBRE (encendido por defecto; =0 lo apaga al crear el dispositivo): una copia cuyo escritor la GPU
// ya acabo se envia al momento, desde el hilo de la GPU, a una SEGUNDA cola de la familia de transferencia (con su
// propia linea de tiempo): no espera al hilo grabador detras de los envios graficos ni, en la cola, a copias que esperan
// un cull aun en curso. Sus valores llevan el bit FreeBit; Wait/Done los llevan a esa linea.

class Queue {
public:
	static constexpr size_t   Buffers = 64;
	static constexpr uint64_t FreeBit = uint64_t {1} << 63u;
	[[nodiscard]] static bool IsFree(uint64_t value) { return (value & FreeBit) != 0; }
	struct Region {
		VkBuffer     source;
		VkBufferCopy copy;
	};
	// One copy's queue submission (plain data: it is copied into the recording stream).
	struct SubmitPacket {
		VkQueue         queue;
		VkCommandBuffer command;
		VkSemaphore     wait;
		uint64_t        wait_value;
		VkSemaphore     signal;
		uint64_t        signal_value;
	};
	template <typename Dispatch>
	static void Submit(const SubmitPacket& packet, const Dispatch& dispatch) {
		VkTimelineSemaphoreSubmitInfo values {};
		values.sType                     = VK_STRUCTURE_TYPE_TIMELINE_SEMAPHORE_SUBMIT_INFO;
		values.waitSemaphoreValueCount   = 1;
		values.pWaitSemaphoreValues      = &packet.wait_value;
		values.signalSemaphoreValueCount = 1;
		values.pSignalSemaphoreValues    = &packet.signal_value;
		const VkPipelineStageFlags stage = VK_PIPELINE_STAGE_TRANSFER_BIT;
		VkSubmitInfo submit {};
		submit.sType                = VK_STRUCTURE_TYPE_SUBMIT_INFO;
		submit.pNext                = &values;
		submit.waitSemaphoreCount   = 1;
		submit.pWaitSemaphores      = &packet.wait;
		submit.pWaitDstStageMask    = &stage;
		submit.commandBufferCount   = 1;
		submit.pCommandBuffers      = &packet.command;
		submit.signalSemaphoreCount = 1;
		submit.pSignalSemaphores    = &packet.signal;
		Check(dispatch.vkQueueSubmit(packet.queue, 1, &submit, VK_NULL_HANDLE), "submit readback copy");
	}
	// The copy's commands: an earlier copy on this queue may target the same download slot (a detached request).
	template <typename Dispatch>
	static void Record(const Dispatch& dispatch, VkCommandBuffer command, std::span<const Region> regions,
	                   VkBuffer destination) {
		Check(dispatch.vkResetCommandBuffer(command, 0), "reset readback commands");
		VkCommandBufferBeginInfo begin {};
		begin.sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO;
		begin.flags = VK_COMMAND_BUFFER_USAGE_ONE_TIME_SUBMIT_BIT;
		Check(dispatch.vkBeginCommandBuffer(command, &begin), "begin readback commands");
		VkMemoryBarrier barrier {};
		barrier.sType         = VK_STRUCTURE_TYPE_MEMORY_BARRIER;
		barrier.srcAccessMask = VK_ACCESS_TRANSFER_WRITE_BIT;
		barrier.dstAccessMask = VK_ACCESS_TRANSFER_WRITE_BIT;
		dispatch.vkCmdPipelineBarrier(command, VK_PIPELINE_STAGE_TRANSFER_BIT, VK_PIPELINE_STAGE_TRANSFER_BIT, 0, 1,
		                              &barrier, 0, nullptr, 0, nullptr);
		for (const auto& region: regions) dispatch.vkCmdCopyBuffer(command, region.source, destination, 1, &region.copy);
		barrier.srcAccessMask = VK_ACCESS_TRANSFER_WRITE_BIT;
		barrier.dstAccessMask = VK_ACCESS_HOST_READ_BIT;
		dispatch.vkCmdPipelineBarrier(command, VK_PIPELINE_STAGE_TRANSFER_BIT, VK_PIPELINE_STAGE_HOST_BIT, 0, 1,
		                              &barrier, 0, nullptr, 0, nullptr);
		Check(dispatch.vkEndCommandBuffer(command), "end readback commands");
	}
#ifdef KYTY_LOCAL_VULKAN_RECORDING
	static void ReplaySubmit(std::span<const LocalVulkanRecording::Segment> segments,
	                         const vk::detail::DispatchLoaderDynamic&      dispatch) {
		Submit(*static_cast<const SubmitPacket*>(segments[0].data), dispatch);
	}
	// A copy the worker records and submits: its submission and its regions.
	static constexpr size_t MaxDeferredRegions = 1024;
	struct CopyPacket {
		SubmitPacket submit;
		VkBuffer     destination;
		uint32_t     count;
	};
	static void ReplayCopy(std::span<const LocalVulkanRecording::Segment> segments,
	                       const vk::detail::DispatchLoaderDynamic&      dispatch) {
		const auto& copy = *static_cast<const CopyPacket*>(segments[0].data);
		Record(dispatch, copy.submit.command, {static_cast<const Region*>(segments[1].data), copy.count}, copy.destination);
		Submit(copy.submit, dispatch);
	}
#endif

	explicit Queue(Libs::Graphics::GraphicContext& graphics)
	    :
#ifdef KYTY_LOCAL_VULKAN_RECORDING
	      d(LocalVulkanRecording::DirectDispatch()),
#else
	      d(VULKAN_HPP_DEFAULT_DISPATCHER),
#endif
	      m_device(graphics.device), m_queue(graphics.readback_queue) {
		VkCommandPoolCreateInfo pool {};
		pool.sType            = VK_STRUCTURE_TYPE_COMMAND_POOL_CREATE_INFO;
		pool.flags            = VK_COMMAND_POOL_CREATE_RESET_COMMAND_BUFFER_BIT | VK_COMMAND_POOL_CREATE_TRANSIENT_BIT;
		pool.queueFamilyIndex = graphics.readback_family;
		Check(d.vkCreateCommandPool(m_device, &pool, nullptr, &m_pool), "create readback command pool");
		VkCommandBufferAllocateInfo allocate {};
		allocate.sType              = VK_STRUCTURE_TYPE_COMMAND_BUFFER_ALLOCATE_INFO;
		allocate.commandPool        = m_pool;
		allocate.level              = VK_COMMAND_BUFFER_LEVEL_PRIMARY;
		allocate.commandBufferCount = Buffers;
		Check(d.vkAllocateCommandBuffers(m_device, &allocate, m_commands.data()), "allocate readback commands");
		VkSemaphoreTypeCreateInfo type {};
		type.sType         = VK_STRUCTURE_TYPE_SEMAPHORE_TYPE_CREATE_INFO;
		type.semaphoreType = VK_SEMAPHORE_TYPE_TIMELINE;
		VkSemaphoreCreateInfo semaphore {};
		semaphore.sType = VK_STRUCTURE_TYPE_SEMAPHORE_CREATE_INFO;
		semaphore.pNext = &type;
		Check(d.vkCreateSemaphore(m_device, &semaphore, nullptr, &m_semaphore), "create readback timeline");
		if (graphics.readback_queue_free != nullptr) {
			m_free_queue = graphics.readback_queue_free;
			Check(d.vkCreateCommandPool(m_device, &pool, nullptr, &m_free_pool), "create free readback command pool");
			allocate.commandPool = m_free_pool;
			Check(d.vkAllocateCommandBuffers(m_device, &allocate, m_free_commands.data()), "allocate free readback commands");
			Check(d.vkCreateSemaphore(m_device, &semaphore, nullptr, &m_free_semaphore), "create free readback timeline");
		}
	}
	~Queue() {
		if (m_free_queue != VK_NULL_HANDLE) {
			(void)d.vkQueueWaitIdle(m_free_queue);
			d.vkDestroySemaphore(m_device, m_free_semaphore, nullptr);
			d.vkDestroyCommandPool(m_device, m_free_pool, nullptr);
		}
		(void)d.vkQueueWaitIdle(m_queue);
		d.vkDestroySemaphore(m_device, m_semaphore, nullptr);
		d.vkDestroyCommandPool(m_device, m_pool, nullptr);
	}
	Queue(const Queue&)            = delete;
	Queue& operator=(const Queue&) = delete;

	// GPU thread: copies `regions` to `destination` once `timeline` reaches `wait_value`.
	// Returns the value this queue's timeline reaches when the bytes are available to the host.
	uint64_t Copy(std::span<const Region> regions, VkBuffer destination, VkSemaphore timeline,
	              uint64_t wait_value) {
		// (rb-libre) Escritor ya acabado: la segunda cola, enviada ahora (sin espera-antes-de-senal posible).
		if (m_free_queue != VK_NULL_HANDLE && timeline != VK_NULL_HANDLE) {
			uint64_t reached = 0;
			if (d.vkGetSemaphoreCounterValue(m_device, timeline, &reached) == VK_SUCCESS && reached >= wait_value)
				return CopyFree(regions, destination, timeline, wait_value);
		}
		const uint64_t value   = ++m_submitted;
		const size_t   index   = value % Buffers;
		const auto     command = m_commands[index];
		if (m_used[index] != 0) Wait(m_used[index]);
		m_used[index]  = value;
		m_waits[index] = {timeline, wait_value};
		const SubmitPacket packet {m_queue, command, timeline, wait_value, m_semaphore, value};
#ifdef KYTY_LOCAL_VULKAN_RECORDING
		// With deferred submits the worker records the command buffer too: the driver calls leave the GPU thread
		// (~1.3% of it at 1-1, ~50 readbacks a frame).
		if (LocalVulkanRecording::DeferredSubmitEnabled() && regions.size() <= MaxDeferredRegions) {
			const CopyPacket copy {packet, destination, static_cast<uint32_t>(regions.size())};
			const LocalVulkanRecording::Segment segments[] {{&copy, sizeof(copy)},
			                                                {regions.data(), regions.size_bytes()}};
			if (LocalVulkanRecording::EnqueueDeferred(ReplayCopy, segments, true)) {
				m_worker_records = true;
				return value;
			}
		}
		// (The pool's command buffers are recorded by one thread at a time: the worker's queued ones first.)
		if (std::exchange(m_worker_records, false)) LocalVulkanRecording::Drain();
#endif
		Record(d, command, regions, destination);
#ifdef KYTY_LOCAL_VULKAN_RECORDING
		const LocalVulkanRecording::Segment segments[] {{&packet, sizeof(packet)}};
		if (LocalVulkanRecording::EnqueueDeferred(ReplaySubmit, segments, true)) return value;
#endif
		Submit(packet, d);
		return value;
	}

	// The copy engine timeline's value now (diagnostics).
	[[nodiscard]] uint64_t Counter() const {
		uint64_t counter = 0;
		(void)d.vkGetSemaphoreCounterValue(m_device, m_semaphore, &counter);
		return counter;
	}
	// GPU thread: the value of the last copy handed to this queue.
	[[nodiscard]] uint64_t Submitted() const { return m_submitted; }
	// GPU thread: the same for the free lane (a value for Wait; 0 if none).
	[[nodiscard]] uint64_t SubmittedFree() {
		std::lock_guard lock(m_free_mutex);
		return m_free_submitted != 0 ? (m_free_submitted | FreeBit) : 0;
	}
	// Any thread.
	[[nodiscard]] bool Done(uint64_t value) {
		if (IsFree(value)) {
			const uint64_t v = value & ~FreeBit;
			if (m_free_known.load(std::memory_order_acquire) >= v) return true;
			uint64_t counter = 0;
			Check(d.vkGetSemaphoreCounterValue(m_device, m_free_semaphore, &counter), "read free readback timeline");
			AdvanceFree(counter);
			return counter >= v;
		}
		if (m_known.load(std::memory_order_acquire) >= value) return true;
		LiveCounters::Add(LiveCounters::TimelineQueries);
		if (LiveCensus::g_render) LiveCounters::Add(LiveCounters::TimelineQueriesRender);
		uint64_t counter = 0;
		Check(d.vkGetSemaphoreCounterValue(m_device, m_semaphore, &counter), "read readback timeline");
		Advance(counter);
		return counter >= value;
	}
	void Wait(uint64_t value) {
		if (Done(value)) return;
		if (IsFree(value)) {
			const uint64_t      v = value & ~FreeBit;
			VkSemaphoreWaitInfo wait {};
			wait.sType          = VK_STRUCTURE_TYPE_SEMAPHORE_WAIT_INFO;
			wait.semaphoreCount = 1;
			wait.pSemaphores    = &m_free_semaphore;
			wait.pValues        = &v;
			for (uint32_t round = 1;; ++round) {
				const VkResult result = d.vkWaitSemaphores(m_device, &wait, StallSeconds * 1000000000ull);
				if (result == VK_SUCCESS) break;
				if (result != VK_TIMEOUT) Check(result, "wait for free readback copy");
				std::printf("STALL [rb-libre] copia %llu sin acabar tras %llu s\n", static_cast<unsigned long long>(v),
				            static_cast<unsigned long long>(round * StallSeconds));
				std::fflush(stdout);
			}
			AdvanceFree(v);
			return;
		}
		VkSemaphoreWaitInfo wait {};
		wait.sType          = VK_STRUCTURE_TYPE_SEMAPHORE_WAIT_INFO;
		wait.semaphoreCount = 1;
		wait.pSemaphores    = &m_semaphore;
		wait.pValues        = &value;
		// (A copy that does not finish says every 5 s what it waits for: is the graphics queue or this one stuck?)
		for (uint32_t round = 1;; ++round) {
			const VkResult result = d.vkWaitSemaphores(m_device, &wait, StallSeconds * 1000000000ull);
			if (result == VK_SUCCESS) break;
			if (result != VK_TIMEOUT) Check(result, "wait for readback copy");
			ReportStall(value, round);
		}
		Advance(value);
	}

private:
	static constexpr uint64_t StallSeconds = 5;
	uint64_t CopyFree(std::span<const Region> regions, VkBuffer destination, VkSemaphore timeline, uint64_t wait_value) {
		std::lock_guard lock(m_free_mutex);
		const uint64_t value   = ++m_free_submitted;
		const size_t   index   = value % Buffers;
		const auto     command = m_free_commands[index];
		if (m_free_used[index] != 0) {
			const uint64_t previous = m_free_used[index];
			if (m_free_known.load(std::memory_order_acquire) < previous) {
				VkSemaphoreWaitInfo wait {};
				wait.sType          = VK_STRUCTURE_TYPE_SEMAPHORE_WAIT_INFO;
				wait.semaphoreCount = 1;
				wait.pSemaphores    = &m_free_semaphore;
				wait.pValues        = &previous;
				Check(d.vkWaitSemaphores(m_device, &wait, UINT64_MAX), "wait free readback command buffer");
				AdvanceFree(previous);
			}
		}
		m_free_used[index] = value;
		Record(d, command, regions, destination);
		// (The graphics timeline wait is already satisfied: it orders the writer's memory before the copy.)
		const SubmitPacket packet {m_free_queue, command, timeline, wait_value, m_free_semaphore, value};
		Submit(packet, d);
		return value | FreeBit;
	}
	void AdvanceFree(uint64_t value) {
		uint64_t known = m_free_known.load(std::memory_order_relaxed);
		while (known < value && !m_free_known.compare_exchange_weak(known, value, std::memory_order_release)) {}
	}
	void ReportStall(uint64_t value, uint32_t round) const {
		const auto [graphics, graphics_value] = m_waits[value % Buffers];
		uint64_t graphics_now = 0, copies_now = 0;
		if (graphics != VK_NULL_HANDLE) (void)d.vkGetSemaphoreCounterValue(m_device, graphics, &graphics_now);
		(void)d.vkGetSemaphoreCounterValue(m_device, m_semaphore, &copies_now);
		std::printf("STALL readback copy %llu not done after %llu s: copy timeline %llu (%llu submitted); it waits for the "
		            "graphics timeline at %llu, which is at %llu\n",
		            static_cast<unsigned long long>(value), static_cast<unsigned long long>(round * StallSeconds),
		            static_cast<unsigned long long>(copies_now), static_cast<unsigned long long>(m_submitted),
		            static_cast<unsigned long long>(graphics_value), static_cast<unsigned long long>(graphics_now));
		std::fflush(stdout);
	}
	static void Check(VkResult result, const char* what) {
		if (result == VK_ERROR_DEVICE_LOST) DeviceFault::Report();
		if (result != VK_SUCCESS) EXIT("%s failed: %d\n", what, static_cast<int>(result));
	}
	void Advance(uint64_t value) {
		uint64_t known = m_known.load(std::memory_order_relaxed);
		while (known < value && !m_known.compare_exchange_weak(known, value, std::memory_order_release)) {}
	}

	const vk::detail::DispatchLoaderDynamic& d;
	VkDevice                                 m_device;
	VkQueue                                  m_queue;
	VkCommandPool                            m_pool      = VK_NULL_HANDLE;
	VkSemaphore                              m_semaphore = VK_NULL_HANDLE;
	std::array<VkCommandBuffer, Buffers>     m_commands {};
	std::array<uint64_t, Buffers>            m_used {};
	std::array<std::pair<VkSemaphore, uint64_t>, Buffers> m_waits {}; // each copy's graphics timeline wait (stall reports)
	uint64_t                                 m_submitted = 0;
	bool                                     m_worker_records = false; // the worker may record into the pool
	std::atomic<uint64_t>                    m_known {0};
	// (rb-libre) The free lane.
	VkQueue                                  m_free_queue     = VK_NULL_HANDLE;
	VkCommandPool                            m_free_pool      = VK_NULL_HANDLE;
	VkSemaphore                              m_free_semaphore = VK_NULL_HANDLE;
	std::array<VkCommandBuffer, Buffers>     m_free_commands {};
	std::array<uint64_t, Buffers>            m_free_used {};
	uint64_t                                 m_free_submitted = 0;
	std::mutex                               m_free_mutex;
	std::atomic<uint64_t>                    m_free_known {0};
};

} // namespace ReadbackQueue
