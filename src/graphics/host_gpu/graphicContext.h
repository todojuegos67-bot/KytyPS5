#ifndef EMULATOR_INCLUDE_EMULATOR_GRAPHICS_GRAPHICCONTEXT_H_
#define EMULATOR_INCLUDE_EMULATOR_GRAPHICS_GRAPHICCONTEXT_H_

#include "common/abi.h"
#include "common/common.h"
#include "common/threads.h"
#include "graphics/host_gpu/vulkanCommon.h" // IWYU pragma: export

#include <array>
#include <atomic>
#include <map>
#include <mutex>
#include <tuple>
#include <vector>
#include <vk_mem_alloc.h>

namespace Libs::Graphics {

struct VulkanImage;
struct SparseImageMemory; // (ram1b: renderer/image/sparseImage.cpp)
class PipelineBinaries;
class PipelineBinaryWriter;
class PlayedPipelines;
class PipelineCacheBlobs;
class PipelineCacheBlobWriter;

inline constexpr uint32_t VULKAN_TARGET_API_VERSION = VK_API_VERSION_1_3;

struct GraphicContext {
	vk::Instance                       instance                              = nullptr;
	vk::DebugUtilsMessengerEXT         debug_messenger                       = nullptr;
	vk::PhysicalDevice                 physical_device                       = nullptr;
	vk::PhysicalDeviceProperties       physical_device_properties            = {};
	vk::PhysicalDeviceMemoryProperties physical_device_memory_properties     = {};
	vk::Device                         device                                = nullptr;
	VmaAllocator                       allocator                             = nullptr;
	bool                               memory_budget_ext_enabled             = false;
	// VK_EXT_memory_priority, enabled only for KYTY_SIMULATE_VRAM_MB (vma.cpp).
	bool                               memory_priority_enabled               = false;
	// VK_KHR_pipeline_executable_properties, enabled only for KYTY_PIPELINE_STATS=1 (shaders.cpp: a survey).
	bool                               pipeline_statistics_enabled           = false;
	bool                               rt_extensions_enabled                 = false;
	bool                               compute_subgroup_size_control_enabled = false;
	// A pipeline may require 64-lane subgroups of its pixel shader (KYTY_PS_WAVE64).
	bool                               fragment_wave64_requirable            = false;
	// With subgroup size control: wave64 compute programs run on 64-lane subgroups (else emulated on 32-lane ones, two
	// guest lanes an invocation). VulkanInitSubgroupSizeControl decides it (KYTY_COMPUTE_WAVE64).
	bool                               compute_wave64_native                 = false;
	bool                               sample_rate_shading_enabled           = false;
	// (up1118) VK_EXT_fragment_shader_interlock's pixel interlock and storage image reads without a format enabled
	// (PixelInterlockExtension in vulkanWindow.cpp, ShaderRecompiler::Frontend::TranslatorFeaturePixelInterlock).
	bool                               fragment_shader_pixel_interlock       = false;
	bool                               attachment_feedback_loop_enabled      = false;
	bool                               provoking_vertex_last_enabled         = false;
	bool                               supports_block_texel_view              = false;
	// VK_PIPELINE_CREATE_FAIL_ON_PIPELINE_COMPILE_REQUIRED_BIT is usable.
	bool                               pipeline_cache_control_enabled        = false;
	// The static precompile's pipelines (PipelineCache): looked up first when a pipeline is
	// created, never compiled into outside the precompile.
	vk::PipelineCache                  static_pipeline_cache                 = nullptr;
	// VK_KHR_pipeline_binary (and maintenance5's create flags) is enabled: the static precompile's
	// pipelines are its binaries instead (pipelineBinaries.h); in the precompile, its output.
	bool                               pipeline_binaries_enabled             = false;
	// VK_KHR_maintenance5 is enabled (with the binaries, or alone): pipelines can take SPIR-V inline,
	// so shader modules are kept as SPIR-V instead of driver objects (ModuleStore).
	bool                               maintenance5_enabled                  = false;
	// VK_NV_copy_memory_indirect: an upload prologue's copies are one command (BufferCache::UploadDirtyRanges).
	bool                               copy_memory_indirect_enabled          = false;
	// False (the emulator): the driver keeps no copy of its own of the pipelines it makes (the
	// precompile's captures of static cache hits come from that copy).
	bool                               pipeline_binary_internal_cache        = true;
	const PipelineBinaries*            pipeline_binaries                     = nullptr;
	PipelineBinaryWriter*              pipeline_binary_writer                = nullptr;
	// Pipelines compiled in earlier sessions' play, and this one's kept (pipelineBinaries.h).
	PlayedPipelines*                   played_pipelines                      = nullptr;
	// Without pipeline binaries: the static precompile's pipelines as each one's own pipeline cache data, keyed by
	// its identity (pipelineCacheBlobs.h); in the precompile, its output.
	const PipelineCacheBlobs*          pipeline_blobs                        = nullptr;
	PipelineCacheBlobWriter*           pipeline_blob_writer                  = nullptr;
	// A precompile is making pipelines: one the driver refuses is left out (shaders.cpp PipelineRefused).
	bool                               precompiling                          = false;
	bool                                      mesh_shader_enabled                   = false;
	vk::PhysicalDeviceMeshShaderPropertiesEXT mesh_shader_properties                = {};
	uint32_t                           subgroup_size                         = 0;
	uint32_t                           min_subgroup_size                     = 0;
	uint32_t                           max_subgroup_size                     = 0;
	uint32_t                           max_push_descriptors                  = 0;
	// Fragment shaders support subgroup vote/arithmetic (LOD statistics reduction).
	bool                               fragment_subgroup_reduction           = false;
	vk::ShaderStageFlags               required_subgroup_size_stages         = {};
	Common::Mutex                      queue_mutex;
	uint32_t                           queue_family = static_cast<uint32_t>(-1);
	vk::Queue                          queue        = nullptr;
	// KYTY_READBACK_QUEUE (set at device creation): a transfer-only queue for guest readback
	// copies (src/local/readback-queue.h); buffers are then shared with its family.
	uint32_t                           readback_family = static_cast<uint32_t>(-1);
	vk::Queue                          readback_queue  = nullptr;
	// (rb-libre) KYTY_RB_LIBRE (on unless =0): a second queue of the readback family, for copies whose writer finished.
	bool                               readback_free_created = false;
	vk::Queue                          readback_queue_free   = nullptr;
	// Windows: a second queue of the graphics family used only for vkQueuePresentKHR. The
	// driver can block a present in the kernel until earlier GPU work on its queue is done;
	// on the graphics queue that held queue_mutex against the very submissions that work
	// waited for. Null: presents use `queue` under queue_mutex.
	Common::Mutex                      present_queue_mutex;
	vk::Queue                          present_queue = nullptr;
	bool                               present_queue_created = false; // queue index 1 of queue_family
	// KYTY_ASYNC_COMPUTE: a third queue of the graphics family for the game's compute queues (lane-sync.h).
	vk::Queue                          compute_queue         = nullptr;
	bool                               compute_queue_created = false; // queue index 2 of queue_family

	[[nodiscard]] const vk::PhysicalDeviceProperties& GetPhysicalDeviceProperties() const {
		return physical_device_properties;
	}

	[[nodiscard]] const vk::PhysicalDeviceMemoryProperties&
	GetPhysicalDeviceMemoryProperties() const {
		return physical_device_memory_properties;
	}

	[[nodiscard]] vk::FormatProperties GetFormatProperties(vk::Format format) const {
		std::scoped_lock lock(m_format_properties_mutex);
		auto [it, inserted] = m_format_properties.try_emplace(format);
		if (inserted) {
			physical_device.getFormatProperties(format, &it->second);
		}
		return it->second;
	}

	// (mt paso 5b.2b, T) Lo mismo que GetImageFormatProperties, sin cerrojo y sin llamar a Vulkan: solo lo que ya se
	// pregunto alguna vez (tabla de solo insercion, publicada con release). False: no esta (el traductor corta).
	[[nodiscard]] bool TryGetImageFormatPropertiesMt(vk::Format format, vk::ImageType type, vk::ImageTiling tiling,
	                                                 vk::ImageUsageFlags usage, vk::ImageCreateFlags flags,
	                                                 vk::Result& result, vk::ImageFormatProperties* properties) const {
		const uint32_t n = m_formatos_mt_n.load(std::memory_order_acquire);
		for (uint32_t i = 0; i < n; i++) {
			const auto& e = m_formatos_mt[i];
			if (e.format == format && e.type == type && e.tiling == tiling && e.usage == usage && e.flags == flags) {
				result = e.result;
				if (properties != nullptr) *properties = e.properties;
				return true;
			}
		}
		return false;
	}

	[[nodiscard]] vk::Result GetImageFormatProperties(vk::Format format, vk::ImageType type,
	                                                  vk::ImageTiling            tiling,
	                                                  vk::ImageUsageFlags        usage,
	                                                  vk::ImageCreateFlags       flags,
	                                                  vk::ImageFormatProperties* properties) const {
		using Key = std::tuple<vk::Format, vk::ImageType, vk::ImageTiling, vk::ImageUsageFlags,
		                       vk::ImageCreateFlags>;
		std::scoped_lock lock(m_image_format_properties_mutex);
		auto [it, inserted] =
		    m_image_format_properties.try_emplace(Key {format, type, tiling, usage, flags});
		if (inserted) {
			it->second.first = physical_device.getImageFormatProperties(format, type, tiling, usage,
			                                                            flags, &it->second.second);
			// (mt paso 5b.2b) Tambien en la tabla sin cerrojo de los traductores (solo insercion; llena: no se publica).
			const uint32_t n = m_formatos_mt_n.load(std::memory_order_relaxed);
			if (n < kFormatosMt) {
				m_formatos_mt[n] = {format, type, tiling, usage, flags, it->second.first, it->second.second};
				m_formatos_mt_n.store(n + 1, std::memory_order_release);
			}
		}
		if (properties != nullptr) {
			*properties = it->second.second;
		}
		return it->second.first;
	}

	// Wave64 compute programs run natively: chosen with subgroup size control, else when every subgroup has 64 lanes.
	[[nodiscard]] bool SupportsComputeWave64() const noexcept {
		return compute_subgroup_size_control_enabled ? compute_wave64_native : subgroup_size == 64u;
	}

	// The subgroup size the emulator's own compute pipelines require: 32 where compute pipelines choose one (AMD), as the
	// game's compute pipelines there do; 0 elsewhere (the driver's). An RDNA2 driver crashed compiling the first tiler
	// pipeline, which required none (issue #43).
	[[nodiscard]] uint32_t InternalComputeSubgroupSize() const noexcept {
		return compute_subgroup_size_control_enabled && min_subgroup_size <= 32u && max_subgroup_size >= 32u ? 32u : 0u;
	}

	[[nodiscard]] vk::DeviceSize StorageMinAlignment() const {
		const auto alignment = physical_device_properties.limits.minStorageBufferOffsetAlignment;
		return alignment != 0 ? alignment : 1;
	}

	[[nodiscard]] bool CreateAllocator();
	void               DestroyAllocator();
	void               LogMemoryBudget() const;
	[[nodiscard]] bool CanReportMemoryUsage() const noexcept { return memory_budget_ext_enabled; }
	[[nodiscard]] uint64_t GetDeviceMemoryUsage() const;
	[[nodiscard]] uint64_t GetHostMemoryUsage() const;
	// The video memory heap's budget less its usage (VMA's figures, the largest device-local heap): what a new
	// device-local allocation can take without going over the budget; 0 without the driver's figures.
	[[nodiscard]] uint64_t GetVideoMemoryRoom() const;
	// (vram8 gc, 11-23) The free bytes inside VMA's device-local blocks outside the game buffers' pool: room a new image
	// takes without the driver's usage growing (the driver counts whole blocks).
	[[nodiscard]] uint64_t GetVideoBlockSlack() const;
	// The driver's usage figures read again (VMA otherwise refreshes them every 30 of its own allocations: memory
	// the driver takes itself, such as pipelines, shows late).
	void                   RefreshMemoryBudget();
	// Windows' figures for the process's video memory (LocalPlatform::QueryVideoMemory) without the simulation's
	// ballast; false where there are none.
	[[nodiscard]] bool     QueryLocalVideoMemory(uint64_t* usage, uint64_t* budget) const;
	// A log line on where the video memory goes (Windows' and VMA's figures): diagnostics.
	void                   LogVideoMemory(const char* label) const;
	// capped: the caches' budget (KYTY_VRAM_BUDGET_MB, room kept for Windows); false: what the driver allows.
	[[nodiscard]] uint64_t GetTotalMemoryBudget(bool capped = true) const;
	[[nodiscard]] bool     CreateImage(const vk::ImageCreateInfo& info, VulkanImage& image);
	void                   DeleteImage(VulkanImage& image);
	// Frees the images kept for reuse (KYTY_IMAGE_POOL): video memory ran out.
	void                   TrimImagePool();
	void                   ReportMemoryFallback(const char* what, uint64_t bytes) const;
	// KYTY_SIMULATE_VRAM_MB: the video memory taken at start-up (left out of the budget and usage above).
	// A budget under 12 GiB (CreateAllocator): less than the game's working set (Boletaria ~11 GB). Textures yield video
	// memory to render targets and buffers (CreateImage); the pipeline warmup leaves its pipelines to first use.
	bool                          small_video_memory = false;
	bool                          vram_mas_de_8gb    = false; // (12-12) graficas de 16 GB o mas (presupuesto >= 14 GiB) y sin KYTY_SMALL_VRAM: anillo ReBAR por defecto
	// (vram-budget) A small video memory heap (CreateAllocator, before the allocator): the largest device-local heap of
	// 10 GiB or less, or KYTY_SIMULATE_VRAM_MB of 10 GiB or less. VMA blocks of 32 MiB, an image reuse pool of 64 MiB at
	// most, the driver's figures read again every 30 flips and a floor under the collector's live trigger (textureCache.cpp).
	bool                          small_vram_heap = false;
	// The game buffers' own VMA pool (BufferCache), whose blocks BufferCache::Defragment compacts. KYTY_BUFFER_DEFRAG:
	// on with a small video memory, 0 off, 1 on any GPU. Null: off, game buffers in VMA's default pools.
	VmaPool                       game_buffer_pool = nullptr;
	// Sparse residency buffers whose pages without memory read zero, bound on the graphics queue
	// (MemoryUsage::SparseDeviceLocal).
	bool                          sparse_residency_buffers = false;
	// (ram1b, KYTY_RAM_NATIVE_TEX=1|2 only) Sparse residency 2D images bound on the graphics queue (the game's texture
	// arrays: video memory for their committed layers only, renderer/image/sparseImage.cpp).
	bool                          sparse_residency_images = false;
	// An image only sampled and copied (CreateImage places these apart on such a GPU).
	[[nodiscard]] static bool     IsTextureUsage(vk::ImageUsageFlags usage) {
		return !(usage & (vk::ImageUsageFlagBits::eColorAttachment | vk::ImageUsageFlagBits::eDepthStencilAttachment |
		                  vk::ImageUsageFlagBits::eStorage));
	}
	std::vector<vk::DeviceMemory> simulation_ballast;
	uint64_t                      simulation_ballast_bytes = 0;
	// KYTY_VRAM_SAVER (on unless "0"): only on a GPU short of video memory (small_video_memory), textures the GPU could
	// not make get room made and one more try instead of a null (black) texture; "[vram]" log line every 2 s.
	[[nodiscard]] bool            VramSaver() const;
	void                   AppendHardwareRayTracingDeviceExtensions(
	    const std::vector<vk::ExtensionProperties>& available_extensions,
	    std::vector<const char*>&                   device_extensions);
	void LoadHardwareRayTracingFunctions() const;

	uint32_t screen_width  = 0;
	uint32_t screen_height = 0;

private:
	mutable std::mutex                                 m_format_properties_mutex;
	mutable std::map<vk::Format, vk::FormatProperties> m_format_properties;
	mutable std::mutex                                 m_image_format_properties_mutex;
	mutable std::map<std::tuple<vk::Format, vk::ImageType, vk::ImageTiling, vk::ImageUsageFlags,
	                            vk::ImageCreateFlags>,
	                 std::pair<vk::Result, vk::ImageFormatProperties>>
	    m_image_format_properties;
	// (mt paso 5b.2b) Copia sin cerrojo de m_image_format_properties (las entradas no cambian una vez publicadas).
	struct FormatoMt {
		vk::Format                format = vk::Format::eUndefined;
		vk::ImageType             type   = vk::ImageType::e2D;
		vk::ImageTiling           tiling = vk::ImageTiling::eOptimal;
		vk::ImageUsageFlags       usage {};
		vk::ImageCreateFlags      flags {};
		vk::Result                result = vk::Result::eSuccess;
		vk::ImageFormatProperties properties {};
	};
	static constexpr uint32_t        kFormatosMt = 256;
	mutable std::array<FormatoMt, kFormatosMt> m_formatos_mt {};
	mutable std::atomic<uint32_t>    m_formatos_mt_n {0};
};

struct VulkanImageState {
	vk::PipelineStageFlags2 pl_stage    = vk::PipelineStageFlagBits2::eAllCommands;
	vk::AccessFlags2        access_mask = vk::AccessFlagBits2::eNone;
	vk::ImageLayout         layout      = vk::ImageLayout::eUndefined;
	bool                    guest       = false; // set by a guest draw's or dispatch's bindings (a transit group)
};

struct VulkanImage {
	VulkanImage() = default;
	KYTY_CLASS_NO_COPY(VulkanImage);

	vk::Format                    format      = vk::Format::eUndefined;
	vk::ImageType                 image_type  = vk::ImageType::e2D;
	vk::Extent3D                  extent      = {1, 1, 1};
	uint32_t                      layers      = 1;
	uint32_t                      mip_levels  = 1;
	uint32_t                      samples     = 1;
	vk::ImageUsageFlags           usage       = {};
	vk::ImageCreateFlags          flags       = {};
	vk::Image                     image       = nullptr;
	VulkanImageState              state;
	std::vector<VulkanImageState> subresource_states;
	VmaAllocation                allocation = nullptr;
	// (ram1b) A sparse image's layers' memory (renderer/image/sparseImage.cpp; null: a VMA image, `allocation`).
	SparseImageMemory*           sparse     = nullptr;
};



// KYTY_VRAM_SAVER counters (vma.cpp), for its "[vram]" log line.
enum VramSaverCounter { VramEvicted = 0, VramEvictedBytes, VramFallbackHost, VramFailed, VramRescued, VramCounterCount };
void     VramSaverAdd(int counter, uint64_t value);
uint64_t VramSaverGet(int counter);
// (vram-reescalador) The image reuse pool: frees what has sat there min_age_ms or more, at most max_bytes a call
// (vma.cpp); returns the bytes freed. ImagePoolBytes: what it holds now.
uint64_t ImagePoolTrim(uint64_t max_bytes, uint32_t min_age_ms);
uint64_t ImagePoolBytes();

// Offline tools: the emulator's device without a window (vulkanWindow.cpp).
bool CreateHeadlessGraphicContext(GraphicContext& graphic_ctx);

} // namespace Libs::Graphics

#endif /* EMULATOR_INCLUDE_EMULATOR_GRAPHICS_GRAPHICCONTEXT_H_ */
