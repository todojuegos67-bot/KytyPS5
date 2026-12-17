#include "graphics/host_gpu/renderer/cache/faultManager.h"

#include "common/assert.h"
#include "local/weave.h" // wolv-weave-b (2f)
#include "common/logging/log.h"
#include "common/profiler.h"
#include "gpu_tiler_shaders/fault_buffer_process_spv.h"
#include "graphics/host_gpu/graphicContext.h"
#include "graphics/host_gpu/renderer/cache/bufferCache.h"
#include "graphics/host_gpu/renderer/commandScheduler.h"

#include <atomic>
#include <cinttypes>
#include <cstdio>
#include "graphics/host_gpu/vulkanCommon.h"
#include "graphics/host_gpu/renderer/commandRecorder.h"

#include <algorithm>
#include <bit>
#include <cinttypes>
#include <cstring>
#include <cstdlib>
#include <limits>

namespace Libs::Graphics {

namespace {

constexpr size_t MaxPageFaults       = 1024;
constexpr size_t PageFaultAreaSize   = MaxPageFaults * sizeof(uint64_t);
constexpr size_t PageFaultBitsetSize = BufferCache::CACHING_NUMPAGES / 8;

size_t DownloadAreaSize(const GraphicContext& graphics) {
	const auto& limits = graphics.physical_device_properties.limits;
	const auto  alignment =
	    std::max(limits.nonCoherentAtomSize, limits.minStorageBufferOffsetAlignment);
	return (PageFaultAreaSize + sizeof(ShaderTrapRecord) + alignment - 1) & ~(alignment - 1);
}

} // namespace

FaultManager::FaultManager(GraphicContext& graphics, CommandScheduler& scheduler,
                           BufferCache& buffer_cache)
    : m_graphics(graphics), m_scheduler(scheduler), m_buffer_cache(buffer_cache),
      m_download_area_size(DownloadAreaSize(graphics)),
      m_fault_buffer(graphics, scheduler, MemoryUsage::DeviceLocal, 0, AllFlags,
                     PageFaultBitsetSize + sizeof(ShaderTrapRecord)),
      m_download_buffer(graphics, scheduler, MemoryUsage::Download, 0, AllFlags,
                        MaxPendingFaults * m_download_area_size) {
	SetVulkanObjectNameF(m_graphics.device, m_fault_buffer.Handle(), "Fault Buffer");

	const vk::DescriptorSetLayoutBinding bindings[] {
	    {0, vk::DescriptorType::eStorageBuffer, 1, vk::ShaderStageFlagBits::eCompute, nullptr},
	    {1, vk::DescriptorType::eStorageBuffer, 1, vk::ShaderStageFlagBits::eCompute, nullptr},
	};
	vk::DescriptorSetLayoutCreateInfo layout_info {};
	layout_info.flags        = vk::DescriptorSetLayoutCreateFlagBits::ePushDescriptorKHR;
	layout_info.bindingCount = std::size(bindings);
	layout_info.pBindings    = bindings;
	RequireVulkanSuccess(m_graphics.device.createDescriptorSetLayout(&layout_info, nullptr,
	                                                                 &m_fault_process_desc_layout),
	                     "create fault-buffer descriptor layout");

	const auto module = CompileSPV(FAULT_BUFFER_PROCESS_SPV, m_graphics.device);

	vk::PipelineLayoutCreateInfo pipeline_layout_info {};
	pipeline_layout_info.setLayoutCount = 1;
	pipeline_layout_info.pSetLayouts    = &m_fault_process_desc_layout;
	RequireVulkanSuccess(m_graphics.device.createPipelineLayout(&pipeline_layout_info, nullptr,
	                                                            &m_fault_process_pipeline_layout),
	                     "create fault-buffer pipeline layout");

	vk::PipelineShaderStageCreateInfo stage {};
	stage.stage  = vk::ShaderStageFlagBits::eCompute;
	stage.module = module;
	stage.pName  = "main";
	vk::ComputePipelineCreateInfo pipeline_info {};
	pipeline_info.stage  = stage;
	pipeline_info.layout = m_fault_process_pipeline_layout;
	const auto result    = m_graphics.device.createComputePipelines(
	    nullptr, 1, &pipeline_info, nullptr, &m_fault_process_pipeline);
	m_graphics.device.destroyShaderModule(module, nullptr);
	RequireVulkanSuccess(result, "create fault-buffer pipeline");
	SetVulkanObjectNameF(m_graphics.device, m_fault_process_pipeline, "Fault Buffer Parser");
}

FaultManager::~FaultManager() {
	m_graphics.device.destroyPipeline(m_fault_process_pipeline, nullptr);
	m_graphics.device.destroyPipelineLayout(m_fault_process_pipeline_layout, nullptr);
	m_graphics.device.destroyDescriptorSetLayout(m_fault_process_desc_layout, nullptr);
}

Buffer* FaultManager::GetFaultBuffer() noexcept {
	// Construction happens before the scheduler is active. Initialize on the GPU
	// thread at first binding, before any shader can read or claim the record.
	if (!m_initialized.load(std::memory_order_acquire)) {
		// wolv-weave-b (2f): la primera vez graba el relleno y marca: del hilo GPU. Un worker del weave desconfia (y no
		// graba nada: un rechazo del Recorder aqui dentro, noexcept, seria std::terminate).
		if (Weave::KeepsOut("bufer-de-fallos")) return &m_fault_buffer;
		m_fault_buffer.Fill(0, m_fault_buffer.Size(), 0);
		m_initialized.store(true, std::memory_order_release);
	}
	return &m_fault_buffer;
}

void FaultManager::ProcessFaultBuffer() {
	ProcessFaultBufferImpl(nullptr);
}

ShaderFaultReport FaultManager::CollectFaults() {
	ShaderFaultReport report;
	ProcessFaultBufferImpl(&report);
	// The report is owned by this stack frame; its deferred callback must finish
	// before returning. Newly populated pages are uploaded in the next recording.
	(KYTY_SUBMIT_REASON(), m_scheduler.Finish());
	return report;
}

void FaultManager::ProcessFaultBufferImpl(ShaderFaultReport* report) {
	KYTY_PROFILER_FUNCTION();
	(void)GetFaultBuffer();
	if (const auto wait_tick = m_fault_areas[m_current_area]; wait_tick != 0) {
		m_scheduler.Wait(wait_tick);
		m_scheduler.PopPendingOperations();
	}

	const auto offset = m_current_area * m_download_area_size;
	auto*      mapped = m_download_buffer.Mapped().data() + offset;
	std::memset(mapped, 0, m_download_area_size);
	m_download_buffer.Flush(offset, m_download_area_size);

	vk::BufferMemoryBarrier2 pre_barrier {};
	pre_barrier.srcStageMask  = vk::PipelineStageFlagBits2::eAllCommands;
	pre_barrier.srcAccessMask = vk::AccessFlagBits2::eShaderWrite;
	pre_barrier.dstStageMask =
	    vk::PipelineStageFlagBits2::eComputeShader | vk::PipelineStageFlagBits2::eTransfer;
	pre_barrier.dstAccessMask = vk::AccessFlagBits2::eShaderRead |
	                            vk::AccessFlagBits2::eShaderWrite |
	                            vk::AccessFlagBits2::eTransferRead;
	pre_barrier.buffer        = m_fault_buffer.Handle();
	pre_barrier.offset        = 0;
	pre_barrier.size          = m_fault_buffer.Size();
	auto post_barrier         = pre_barrier;
	post_barrier.srcStageMask =
	    vk::PipelineStageFlagBits2::eComputeShader | vk::PipelineStageFlagBits2::eTransfer;
	post_barrier.srcAccessMask =
	    vk::AccessFlagBits2::eShaderWrite | vk::AccessFlagBits2::eTransferRead;
	post_barrier.dstStageMask = vk::PipelineStageFlagBits2::eAllCommands;
	post_barrier.dstAccessMask =
	    vk::AccessFlagBits2::eShaderRead | vk::AccessFlagBits2::eShaderWrite;

	const vk::DescriptorBufferInfo infos[] {
	    {m_fault_buffer.Handle(), 0, PageFaultBitsetSize},
	    {m_download_buffer.Handle(), offset, PageFaultAreaSize},
	};
	std::array<vk::WriteDescriptorSet, 2> writes {};
	for (uint32_t index = 0; index < writes.size(); ++index) {
		writes[index].dstBinding      = index;
		writes[index].descriptorCount = 1;
		writes[index].descriptorType  = vk::DescriptorType::eStorageBuffer;
		writes[index].pBufferInfo     = &infos[index];
	}

	m_scheduler.EndRendering();
	auto               command = m_scheduler.Current().Recorder();
	vk::DependencyInfo dependency {};
	dependency.dependencyFlags          = vk::DependencyFlagBits::eByRegion;
	dependency.bufferMemoryBarrierCount = 1;
	dependency.pBufferMemoryBarriers    = &pre_barrier;
	command.pipelineBarrier2(dependency);
	command.bindPipeline(vk::PipelineBindPoint::eCompute, m_fault_process_pipeline);
	command.pushDescriptorSetKHR(vk::PipelineBindPoint::eCompute, m_fault_process_pipeline_layout,
	                             0, writes);
	const auto num_threads    = BufferCache::CACHING_NUMPAGES / 32;
	const auto num_workgroups = (num_threads + 63) / 64;
	command.dispatch(static_cast<uint32_t>(num_workgroups), 1, 1);
	const vk::BufferCopy trap_copy {PageFaultBitsetSize, offset + PageFaultAreaSize,
	                                sizeof(ShaderTrapRecord)};
	command.copyBuffer(m_fault_buffer.Handle(), m_download_buffer.Handle(), trap_copy);
	dependency.pBufferMemoryBarriers = &post_barrier;
	command.pipelineBarrier2(dependency);
	vk::BufferMemoryBarrier2 download_barrier {};
	download_barrier.srcStageMask =
	    vk::PipelineStageFlagBits2::eComputeShader | vk::PipelineStageFlagBits2::eTransfer;
	download_barrier.srcAccessMask =
	    vk::AccessFlagBits2::eShaderWrite | vk::AccessFlagBits2::eTransferWrite;
	download_barrier.dstStageMask    = vk::PipelineStageFlagBits2::eHost;
	download_barrier.dstAccessMask   = vk::AccessFlagBits2::eHostRead;
	download_barrier.buffer          = m_download_buffer.Handle();
	download_barrier.offset          = offset;
	download_barrier.size            = m_download_area_size;
	dependency.pBufferMemoryBarriers = &download_barrier;
	command.pipelineBarrier2(dependency);

	// Preserve the record in readback, then release it for the next attempt. Fill
	// supplies the transfer-read -> transfer-write -> shader-access dependencies.
	m_fault_buffer.Fill(PageFaultBitsetSize, sizeof(ShaderTrapRecord), 0);
	const auto area = m_current_area;
	m_scheduler.DeferOperation([this, mapped, offset, area, report] {
		m_download_buffer.Invalidate(offset, m_download_area_size);
		ShaderTrapRecord trap;
		std::memcpy(&trap, mapped + PageFaultAreaSize, sizeof(trap));
		if (trap.claimed != 0 && report == nullptr) {
			const auto  hash    = (uint64_t {trap.shader_hash_high} << 32) | trap.shader_hash_low;
			const auto* pending = std::bit_cast<const uint64_t*>(mapped);
			EXIT("GPU shader trap: hash=0x%016" PRIx64
			     " pc=0x%08x code=0x%02x pending_pages=%" PRIu64 " first_page=%016" PRIx64
			     " values=%08x %08x %08x\n",
			     hash, trap.pc, trap.code, pending[0], pending[1], trap.reserved[0], trap.reserved[1],
			     trap.reserved[2]);
		}
		RangeSet    fault_ranges;
		const auto* faults = std::bit_cast<const uint64_t*>(mapped);
		// The parser's counter can exceed its bounded output array. Never consume
		// unrecorded addresses as pages (or read beyond the mapped readback area).
		const auto count = std::min<uint64_t>(faults[0], MaxPageFaults - 1);
		if (faults[0] > count) {
			LOGF("GPU page-fault report truncated: %" PRIu64 " entries, %" PRIu64 " recorded\n",
			     faults[0], count);
		}
		// KYTY_FAULT_SKIP_UNBACKABLE (1 by default): a page outside guest memory (the null
		// page of a BDA pointer the game leaves 0, e.g. shader 0x44a465c51b09ad6f with RT on)
		// can never be made resident. Counting it made DispatchBufferRecovery re-run the
		// dispatch 16 times, each with a full GPU drain (Finish), on every frame. Such a
		// page reads zero, as on the first attempt; it is no longer a missing page.
		static const bool skip_unbackable = [] {
			const char* value = std::getenv("KYTY_FAULT_SKIP_UNBACKABLE");
			return value == nullptr || value[0] != '0';
		}();
		uint64_t unbackable = 0;
		for (uint32_t index = 1; index <= count; ++index) {
			const auto address = BufferCache::GuestAddress(faults[index]);
			if (skip_unbackable && !GuestRange {address, BufferCache::CACHING_PAGESIZE}.Valid()) {
				unbackable++;
				continue;
			}
			fault_ranges.Add(address, BufferCache::CACHING_PAGESIZE);
			LOGF("Accessed non-GPU cached memory at 0x%016" PRIx64 "\n", address);
		}
		if (unbackable != 0) {
			m_unbackable_faults.fetch_add(unbackable, std::memory_order_relaxed);
		}
		// Only a fully recorded report can drop its unbackable pages from the count.
		const uint64_t resolvable = faults[0] > count ? faults[0] : faults[0] - unbackable;
		if (report != nullptr) {
			report->page_count = resolvable;
			report->trap       = trap;
		} else if (resolvable != 0) {
			m_unattributed_faults.fetch_add(1, std::memory_order_release);
		}
		fault_ranges.ForEach([this, report](uint64_t start, uint64_t end) {
			EXIT_IF(end - start > std::numeric_limits<uint32_t>::max());
			const auto id = m_buffer_cache.FindBuffer(start, end - start);
			// Window buffers: the faulting pages become resident (page-table entries) now.
			m_buffer_cache.MakeRangeResident(start, end - start);
			// [bda-fault]: the first 256 faulting ranges and the buffer that now backs them (the
			// "Accessed non-GPU cached memory" log line is silent in normal runs).
			static std::atomic<uint32_t> reported {0};
			if (reported.fetch_add(1, std::memory_order_relaxed) < 256 && !id) {
				std::fprintf(stderr, "[bda-fault] 0x%016" PRIx64 "+0x%" PRIx64 " %s -> no buffer\n",
				             start, end - start, report != nullptr ? "dispatch" : "other");
			} else if (reported.load(std::memory_order_relaxed) <= 256) {
				const auto& buffer = m_buffer_cache.GetBuffer(id);
				int resident = -1;
				if (buffer.lazy_resident && start >= buffer.CpuAddress() &&
				    start < buffer.CpuAddress() + buffer.Size()) {
					const auto block = (start - buffer.CpuAddress()) >> BufferCache::ResidentBlockBits;
					resident = ((buffer.resident_blocks[block >> 6u] >> (block & 63u)) & 1u) != 0 ? 1 : 0;
				}
				std::fprintf(stderr,
				             "[bda-fault] 0x%016" PRIx64 "+0x%" PRIx64 " %s -> buffer 0x%016" PRIx64
				             "+0x%" PRIx64 " id=%u shared=%d lazy=%d resident=%d\n",
				             start, end - start, report != nullptr ? "dispatch" : "other",
				             buffer.CpuAddress(), buffer.Size(), static_cast<uint32_t>(id.index),
				             buffer.IsShared() ? 1 : 0, buffer.lazy_resident ? 1 : 0, resident);
			}
		});
		if (report != nullptr) {
			fault_ranges.ForEach([this](uint64_t start, uint64_t end) {
				m_buffer_cache.SynchronizeBuffersInRange(start, end - start);
			});
		}
		m_fault_areas[area] = 0;
	});

	m_fault_areas[m_current_area++] = m_scheduler.CurrentTick();
	m_current_area %= MaxPendingFaults;
}

} // namespace Libs::Graphics
