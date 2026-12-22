#include "graphics/host_gpu/vulkanCommon.h"

#include <array>
#include "local/ajuste-vivo.h" // (menu-22)

#include <atomic>
#include <chrono>
#include <condition_variable>
#include <cstdlib>
#include <cstring>
#include <mutex>
#include <string>
#include <thread>
#include <vector>

#if defined(__clang__)
#pragma clang diagnostic push
#pragma clang diagnostic ignored "-Wnullability-completeness"
#pragma clang diagnostic ignored "-Wunused-private-field"
#pragma clang diagnostic ignored "-Wunused-variable"
#endif

#define VMA_IMPLEMENTATION
#include <vk_mem_alloc.h>
#include <vulkan/vulkan_format_traits.hpp> // (vram-total: vk::blockExtent)

#if defined(__clang__)
#pragma clang diagnostic pop
#endif

#include "common/assert.h"
#include "common/logging/log.h"
#include "common/profiler.h"
#include "graphics/host_gpu/graphicContext.h"
#include "graphics/host_gpu/renderer/cache/streamBuffer.h"
#include "frame-gen.h"
#include "live-counters.h"
#include "local-platform.h"
#include "vram-total.h"
#include "local/memoria-ahorro.h" // (mem-22)

#include <cstdio>

#include <algorithm>
#include <cinttypes>

namespace Libs::Graphics {

void FlushBufferReclaimer(); // streamBuffer.cpp (KYTY_BUFFER_RECLAIM)

// Local diagnostic (live `vma <path>`): VMA is thread-safe, so the live thread writes it.
static VmaAllocator          g_report_allocator = nullptr;
static const GraphicContext* g_report_context   = nullptr;
// Freed images kept for reuse (KYTY_IMAGE_POOL): at most 1 GiB, and a 16th of the GPU's memory budget.
static uint64_t g_image_pool_limit = 1024ull << 20;
// (ramsim, traido del port viejo: vram-budget) KYTY_SIMULATE_VRAM_MB en bytes (0: sin simulacion). El presupuesto es el
// del driver de esa tarjeta (~90 %: una RX 6650 XT de 8 GB da 7373 MiB) aunque el lastre haya cogido menos.
static uint64_t g_simulated_vram = 0;
static uint64_t SimulatedDriverBudget(uint64_t bytes) { return bytes - bytes / 10; }
// (vram-total) Tope de la VRAM total de la tarjeta (KYTY_VRAM_TOTAL_MIB, en bytes; 0 = apagado) y la memoria de la
// tarjeta (el mayor heap de video, o la simulada) para el calculo sin contador de Windows.
static std::atomic<uint64_t> g_total_cap_bytes {0}; // (menu-22: la resolucion y la FG cambian en vivo: SizesChanged)
static uint64_t g_card_bytes      = 0;
// (vram-total) Pool propio de las texturas comprimidas del juego (BCn: solo se muestrean y se copian, sus bytes estan en la
// memoria del juego), bloques de 64 MiB fijos, cada asignacion marcada con g_texture_pool_tag: la cache de texturas sabe
// cuanto vive en cada bloque y lo compacta (TextureCache::CompactTexturePool). KYTY_TEXTURE_POOL=0 lo apaga.
static VmaPool        g_texture_pool       = nullptr;
static constexpr auto TexturePoolBlock     = uint64_t {64} << 20u;
// (mem-22, memoria-ahorro.h, KYTY_TEXTURA_BLOQUE_MB) En una tarjeta corta de video las texturas comprimidas del juego pasada
// la mitad del presupuesto van al tipo "simple" (CreateImage): su pool, de bloques pequenos fijos (0 bloque: sin el pool).
// g_texture_block: el bloque del pool de texturas de video (64 MiB, el pequeno en esas tarjetas).
static VmaPool               g_plain_pool       = nullptr;
static uint64_t              g_plain_block      = 0;
static uint64_t              g_texture_block    = TexturePoolBlock;
static std::atomic<uint64_t> g_pool_slowest_us {0};
static char           g_texture_pool_tag_c = 0;
static void* const    g_texture_pool_tag   = &g_texture_pool_tag_c;
static void WriteVmaReport(const char* path) {
	if (g_report_allocator == nullptr) return;
	if (g_report_context != nullptr) g_report_context->LogVideoMemory("live");
	char* json = nullptr;
	vmaBuildStatsString(g_report_allocator, &json, VK_TRUE);
	if (FILE* file = std::fopen(path, "wb"); file != nullptr) {
		std::fputs(json, file);
		std::fclose(file);
	}
	vmaFreeStatsString(g_report_allocator, json);
}

bool GraphicContext::CreateAllocator() {
	KYTY_PROFILER_FUNCTION();
	EXIT_IF(instance == nullptr || physical_device == nullptr || device == nullptr ||
	        allocator != nullptr);

	VmaVulkanFunctions functions {};
	functions.vkGetInstanceProcAddr = VULKAN_HPP_DEFAULT_DISPATCHER.vkGetInstanceProcAddr;
	functions.vkGetDeviceProcAddr   = VULKAN_HPP_DEFAULT_DISPATCHER.vkGetDeviceProcAddr;

	VmaAllocatorCreateInfo info {};
	info.instance         = instance;
	info.physicalDevice   = physical_device;
	info.device           = device;
	info.pVulkanFunctions = &functions;
	info.vulkanApiVersion = VULKAN_TARGET_API_VERSION;
	info.flags = VMA_ALLOCATOR_CREATE_BUFFER_DEVICE_ADDRESS_BIT;
	if (memory_budget_ext_enabled) {
		info.flags |= VMA_ALLOCATOR_CREATE_EXT_MEMORY_BUDGET_BIT;
	}
	// VMA's blocks: 64 MiB on a GPU with less than 13 GiB of video memory (KYTY_SIMULATE_VRAM_MB counts), VMA's 256 MiB
	// on bigger ones. Such a GPU runs past its budget and the driver keeps part of the game's memory in system memory: 1-1
	// tours with 8 GB, each order once: walk 70.0 vs 67.4 and 72.2 vs 69.6 fps, spin 68.3 vs 65.9 and 71.4 vs 69.1, the
	// route's later two thirds 2-6% faster in both (the free space inside the blocks no smaller, 787 vs 545 MiB at the
	// end: it is where the driver puts the smaller blocks). KYTY_VMA_BLOCK_MB=<n>: n MiB.
	{
		uint64_t video = 0;
		for (uint32_t heap = 0; heap < physical_device_memory_properties.memoryHeapCount; heap++)
			if (physical_device_memory_properties.memoryHeaps[heap].flags & vk::MemoryHeapFlagBits::eDeviceLocal)
				video = std::max<uint64_t>(video, physical_device_memory_properties.memoryHeaps[heap].size);
		if (const char* simulate = std::getenv("KYTY_SIMULATE_VRAM_MB"); simulate != nullptr && *simulate != '\0')
			video = std::min<uint64_t>(video, std::strtoull(simulate, nullptr, 10) << 20u);
		const char* text = std::getenv("KYTY_VMA_BLOCK_MB");
		if (text != nullptr && std::strtoull(text, nullptr, 10) > 0) {
			info.preferredLargeHeapBlockSize = std::strtoull(text, nullptr, 10) << 20u;
		} else if (video != 0 && video < (uint64_t {13} << 30u)) {
			info.preferredLargeHeapBlockSize = uint64_t {64} << 20u;
		}
	}

	const auto result = static_cast<vk::Result>(vmaCreateAllocator(&info, &allocator));
	if (result != vk::Result::eSuccess) {
		LOGF("vmaCreateAllocator failed: %s\n", vk::to_string(result).c_str());
		return false;
	}
	// KYTY_SIMULATE_VRAM_MB=<n>: a GPU with n MiB of video memory, for tests on a bigger one. Unlike an allocator limit
	// (what VMA puts in system memory types the driver still places in video memory while there is room), the rest of
	// the largest device-local heap is taken here at the highest priority and kept, so the driver and OS move the game's
	// memory to system memory as on such a GPU. Budget and usage (GetTotalMemoryBudget, GetDeviceMemoryUsage) leave it
	// out.
	if (const char* simulate = std::getenv("KYTY_SIMULATE_VRAM_MB"); simulate != nullptr) {
		const uint64_t simulated = std::strtoull(simulate, nullptr, 10) << 20u;
		uint32_t       heap      = 0;
		for (uint32_t i = 1; i < physical_device_memory_properties.memoryHeapCount; i++) {
			if (physical_device_memory_properties.memoryHeaps[i].size > physical_device_memory_properties.memoryHeaps[heap].size &&
			    (physical_device_memory_properties.memoryHeaps[i].flags & vk::MemoryHeapFlagBits::eDeviceLocal))
				heap = i;
		}
		uint32_t type = UINT32_MAX;
		for (uint32_t i = 0; i < physical_device_memory_properties.memoryTypeCount && type == UINT32_MAX; i++) {
			const auto& candidate = physical_device_memory_properties.memoryTypes[i];
			if (candidate.heapIndex == heap && candidate.propertyFlags == vk::MemoryPropertyFlagBits::eDeviceLocal) type = i;
		}
		const uint64_t size = physical_device_memory_properties.memoryHeaps[heap].size;
		g_simulated_vram    = simulated > 0 && simulated < size ? simulated : 0; // (ramsim: no smaller card to simulate)
		for (uint64_t left = simulated > 0 && simulated < size ? size - simulated : 0; left > 0 && type != UINT32_MAX;) {
			const uint64_t                    chunk = std::min<uint64_t>(left, uint64_t {1} << 30u);
			vk::MemoryPriorityAllocateInfoEXT priority {};
			priority.priority = 1.0f;
			vk::MemoryAllocateInfo info {};
			info.pNext           = memory_priority_enabled ? &priority : nullptr;
			info.allocationSize  = chunk;
			info.memoryTypeIndex = type;
			vk::DeviceMemory memory = nullptr;
			if (device.allocateMemory(&info, nullptr, &memory) != vk::Result::eSuccess) break;
			simulation_ballast.push_back(memory);
			simulation_ballast_bytes += chunk;
			left -= chunk;
		}
		LocalPlatform::g_simulation_ballast.store(simulation_ballast_bytes, std::memory_order_relaxed);
		std::printf("Simulated video memory: %" PRIu64 " MiB of heap %u (%" PRIu64 " MiB) taken, priorities %s\n",
		            simulation_ballast_bytes >> 20u, heap, size >> 20u, memory_priority_enabled ? "on" : "off");
	}
	{
		vk::PhysicalDeviceIDProperties id {};
		vk::PhysicalDeviceProperties2  device_properties {};
		device_properties.pNext = &id;
		physical_device.getProperties2(&device_properties);
		if (id.deviceLUIDValid) (void)LocalPlatform::OpenVideoMemoryAdapter(id.deviceLUID.data());
	}
	// Frame generation's and super resolution's own allocations (FSR's about 1.3 GiB at 2560x1440: interpolation, optical
	// flow, its swapchain; DLSS-G's alike; outside this allocator but in its budget) leave the game that much less, so a
	// budget short of 12 GiB after them counts as small (a 16 GB card whose budget other programs had cut to 12.2 GiB ran
	// out with FSR; issue #215: a 16 GB RTX 5080 with DLSS-G and DLSS ran out with the texture pools kept).
	const uint64_t reserved = Libs::Graphics::FrameGen::VideoMemoryReserve();
	small_video_memory      = GetTotalMemoryBudget() < (uint64_t {12} << 30u) + reserved;
	uint64_t video_memory   = 0; // (the largest device-local heap, less a simulation's ballast)
	for (uint32_t i = 0; i < physical_device_memory_properties.memoryHeapCount; i++)
		if (physical_device_memory_properties.memoryHeaps[i].flags & vk::MemoryHeapFlagBits::eDeviceLocal)
			video_memory = std::max<uint64_t>(video_memory, physical_device_memory_properties.memoryHeaps[i].size);
	reduce_texture_levels = video_memory - std::min(video_memory, simulation_ballast_bytes) <= (uint64_t {12} << 30u);
	// (vram-total) KYTY_VRAM_TOTAL_MIB: la tarjeta entera (el juego y los demas programas) no pasa de ahi; sin la variable,
	// la tarjeta menos max(1 GiB, 1/8) (16 GB -> 14 GB, 8 GB -> 7 GB); =0 apagado (como antes). El lanzador pone el suyo
	// (4K 13 GB, 1440p 12 GB, 1080p 9,5 GB; 8 GB 7 GB). El contador de la tarjeta entera, en su hilo (no con la simulacion de
	// VRAM: ahi la tarjeta simulada es solo del juego).
	{
		g_card_bytes = g_simulated_vram != 0 ? g_simulated_vram : video_memory - std::min(video_memory, simulation_ballast_bytes);
		const char*    text   = std::getenv("KYTY_VRAM_TOTAL_MIB");
		const uint64_t cap_mb = text == nullptr || *text == '\0' ? VramTotal::DefaultTotalCapMb(g_card_bytes >> 20u)
		                                                         : std::strtoull(text, nullptr, 10);
		g_total_cap_bytes = cap_mb << 20u;
		if (g_total_cap_bytes != 0 && g_simulated_vram == 0) LocalPlatform::StartCardMemorySampler();
		std::printf("[vram-total] KYTY_VRAM_TOTAL_MIB=%" PRIu64 "%s: %s (tarjeta %" PRIu64 " MiB)\n", cap_mb,
		            text == nullptr || *text == '\0' ? " (por defecto)" : "",
		            g_total_cap_bytes != 0 ? "la tarjeta entera (juego + Windows + otros programas) no pasa de ahi: si los demas "
		                                     "suben, el juego baja lo lejano y el pool de imagenes muertas, nunca lo cercano"
		                                   : "apagado (como antes)",
		            g_card_bytes >> 20u);
	}
	// (ramsim) KYTY_SIMULATE_RAM_MB (lanzador: RAM simulada 8/16): el lastre del PC simulado, aqui como en el port viejo
	// (RamGuard::Start en vma.cpp), en segundo plano. Sin la variable: nada.
	LocalPlatform::HoldRamBallast();
	if (reserved != 0) {
		std::printf("Video memory: %" PRIu64 " MiB of budget, %" PRIu64 " MiB of it left to frame generation and super "
		            "resolution: %s\n",
		            GetTotalMemoryBudget() >> 20u, reserved >> 20u,
		            small_video_memory ? "the game's use sized as on a card short of video memory (texture pools retire)"
		                               : "room enough for the game's");
	}
	// The game buffers' pool (graphicContext.h): VMA's device-local type for them, VMA's block sizes (dedicated memory
	// for big ones, as in the default pools).
	// (vram-total) Y con el tope total encendido: log 20261221-004450-059 (4K, 16 GB), el colector solto 1488 texturas lejanas
	// y 4347 MiB del pool y el juego siguio en 11,2-11,4 GB: lo liberado queda en huecos dentro de los bloques de VMA, que
	// el driver sigue contando. La compactacion de los buferes del juego (la de 8 GB: "764 de 1616 MiB libres" tras dos
	// viajes) vacia bloques y los devuelve.
	if (const char* defrag = std::getenv("KYTY_BUFFER_DEFRAG");
	    defrag == nullptr ? (small_video_memory || g_total_cap_bytes != 0) : std::strcmp(defrag, "0") != 0) {
		VkBufferCreateInfo buffer {VK_STRUCTURE_TYPE_BUFFER_CREATE_INFO};
		buffer.size  = uint64_t {64} << 10u;
		buffer.usage = static_cast<VkBufferUsageFlags>(AllFlags | vk::BufferUsageFlagBits::eShaderDeviceAddress);
		VmaAllocationCreateInfo allocation {};
		allocation.usage = VMA_MEMORY_USAGE_AUTO_PREFER_DEVICE;
		uint32_t type    = 0;
		VmaPoolCreateInfo pool {};
		// (vram-huecos) Bloques de 64 MiB fijos (los de VMA en una tarjeta de 16 GB son de 256): VMA solo devuelve bloques
		// enteros. Log 20261221-125542-559 (4K, 16 GB): los huecos del pool, 374-462 MiB durante minutos tras compactar ("275
		// MiB of 1667 MiB free" y luego "buferes del juego 1858 MiB en bloques, ocupado 1396-1484"). Con VMA real (lavapipe,
		// 30 min de altas y bajas del juego por semilla, tests/DefragGateTests.cpp): huecos medios 252-420 MiB con bloques de
		// 256 y 91-97 MiB con 64. Es lo que ya usan las tarjetas de menos de 13 GiB (preferredLargeHeapBlockSize 64, arriba);
		// lo de mas de 32 MiB, con su propia memoria fuera del pool (Buffer: VMA hacia eso con lo de mas de 128). =0: como antes.
		const char* huecos = std::getenv("KYTY_VRAM_HUECOS");
		if (!(huecos != nullptr && std::strcmp(huecos, "0") == 0)) pool.blockSize = uint64_t {64} << 20u;
		if (vmaFindMemoryTypeIndexForBufferInfo(allocator, &buffer, &allocation, &type) == VK_SUCCESS) {
			pool.memoryTypeIndex = type;
			if (vmaCreatePool(allocator, &pool, &game_buffer_pool) != VK_SUCCESS) game_buffer_pool = nullptr;
		}
		game_buffer_pool_block = game_buffer_pool != nullptr ? pool.blockSize : 0;
		std::printf("Game buffers: %s\n", game_buffer_pool != nullptr ? "own pool, compacted (KYTY_BUFFER_DEFRAG=0 turns it off)"
		                                                               : "pool failed, default pools");
		if (game_buffer_pool != nullptr)
			std::printf("[vram-huecos] buferes del juego: %s\n",
			            game_buffer_pool_block != 0
			                ? "bloques de 64 MiB (los de mas de 32 MiB con su memoria propia), compactacion FAST de 32 por fotograma "
			                  "cuando los huecos pasan de un bloque (KYTY_VRAM_HUECOS=0: como antes)"
			                : "como antes (KYTY_VRAM_HUECOS=0)");
	}
	// (vram-total) El pool de las texturas comprimidas (arriba). Log 20261221-014852-678 (4K, 16 GB): VMA 10,8 GB en 140
	// bloques con 2,2-4,3 GB de huecos, todas las texturas cercanas y nada lejano que soltar; los huecos solo vuelven al
	// driver si un bloque se vacia entero. Con los bloques de este pool la cache de texturas sabe lo que vive en cada uno.
	if (const char* text = std::getenv("KYTY_TEXTURE_POOL"); g_total_cap_bytes != 0 && !(text != nullptr && std::strcmp(text, "0") == 0)) {
		VkImageCreateInfo image {VK_STRUCTURE_TYPE_IMAGE_CREATE_INFO};
		image.imageType     = VK_IMAGE_TYPE_2D;
		image.format        = VK_FORMAT_BC7_UNORM_BLOCK;
		image.extent        = {256, 256, 1};
		image.mipLevels     = 1;
		image.arrayLayers   = 1;
		image.samples       = VK_SAMPLE_COUNT_1_BIT;
		image.tiling        = VK_IMAGE_TILING_OPTIMAL;
		image.usage         = VK_IMAGE_USAGE_TRANSFER_SRC_BIT | VK_IMAGE_USAGE_TRANSFER_DST_BIT | VK_IMAGE_USAGE_SAMPLED_BIT;
		image.initialLayout = VK_IMAGE_LAYOUT_UNDEFINED;
		VmaAllocationCreateInfo allocation {};
		allocation.requiredFlags = VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT;
		uint32_t          type   = 0;
		VmaPoolCreateInfo pool {};
		if (vmaFindMemoryTypeIndexForImageInfo(allocator, &image, &allocation, &type) == VK_SUCCESS) {
			pool.memoryTypeIndex = type;
			// (mem-22) En una tarjeta corta, 13 MiB de este pool ocupaban 64; en una grande, cientos de MiB de huecos: bloques
			// pequenos (local/memoria-ahorro.h).
			g_texture_block = MemoriaAhorro::BloqueVideo(std::getenv("KYTY_TEXTURA_BLOQUE_MB"), TexturePoolBlock,
			                                             small_video_memory ? std::min(GetTotalMemoryBudget(), MemoriaAhorro::VideoGrande - 1)
			                                                                : MemoriaAhorro::VideoGrande);
			pool.blockSize       = g_texture_block;
			if (vmaCreatePool(allocator, &pool, &g_texture_pool) != VK_SUCCESS) g_texture_pool = nullptr;
		}
		std::printf("[vram-total] texturas comprimidas: %s\n",
		            g_texture_pool != nullptr ? "pool propio, compactado sobre el tope (KYTY_TEXTURE_POOL=0 lo apaga)"
		                                      : "pool no creado, pools de siempre");
	}
	// (mem-22) El pool del tipo "simple", con la misma eleccion de tipo que CreateImage pasada la mitad del presupuesto.
	if (small_video_memory && MemoriaAhorro::TexturaBloque() != 0) {
		VkImageCreateInfo image {VK_STRUCTURE_TYPE_IMAGE_CREATE_INFO};
		image.imageType     = VK_IMAGE_TYPE_2D;
		image.format        = VK_FORMAT_BC7_UNORM_BLOCK;
		image.extent        = {256, 256, 1};
		image.mipLevels     = 1;
		image.arrayLayers   = 1;
		image.samples       = VK_SAMPLE_COUNT_1_BIT;
		image.tiling        = VK_IMAGE_TILING_OPTIMAL;
		image.usage         = VK_IMAGE_USAGE_TRANSFER_SRC_BIT | VK_IMAGE_USAGE_TRANSFER_DST_BIT | VK_IMAGE_USAGE_SAMPLED_BIT;
		image.initialLayout = VK_IMAGE_LAYOUT_UNDEFINED;
		VmaAllocationCreateInfo allocation {};
		allocation.usage        = VMA_MEMORY_USAGE_AUTO_PREFER_HOST;
		uint32_t          type  = 0;
		VmaPoolCreateInfo pool {};
		if (vmaFindMemoryTypeIndexForImageInfo(allocator, &image, &allocation, &type) == VK_SUCCESS) {
			pool.memoryTypeIndex = type;
			pool.blockSize       = MemoriaAhorro::TexturaBloque();
			if (vmaCreatePool(allocator, &pool, &g_plain_pool) != VK_SUCCESS) g_plain_pool = nullptr;
		}
		g_plain_block = g_plain_pool != nullptr ? pool.blockSize : 0;
	}
	std::printf("[mem-22] interruptores (0 = como antes): KYTY_TEXTURA_BLOQUE_MB=%" PRIu64 " (%s; las que van a video, bloques de %" PRIu64 " MiB), KYTY_FLUJO_MB=%" PRIu64
	            ", KYTY_COPIA_MB=%" PRIu64 ", KYTY_CACHE_DRIVER_MB=%" PRIu64 ", KYTY_CUBO_GEMELA=%" PRIu64
	            " fotogramas, KYTY_DESTILE_OCIO_S=%" PRIu64 "\n",
	            MemoriaAhorro::TexturaBloque() >> 20u,
	            g_plain_pool != nullptr ? "texturas comprimidas pasada la mitad del presupuesto en bloques pequenos" : "las de pasada la mitad del presupuesto, como antes",
	            g_texture_block >> 20u,
	            MemoriaAhorro::FlujoBytes() >> 20u, MemoriaAhorro::CopiaBytes() >> 20u, MemoriaAhorro::CacheDriver() >> 20u,
	            MemoriaAhorro::CuboGemela(), MemoriaAhorro::DestileOcioMs() / 1000u);
	LogVideoMemory("start");
	g_report_allocator          = allocator;
	g_report_context            = this;
	LiveCounters::g_vma_report = WriteVmaReport;
	g_image_pool_limit         = std::min<uint64_t>(1024ull << 20, GetTotalMemoryBudget() / 16);
	return true;
}

static void DestroyImagePool(VmaAllocator allocator);
namespace {
struct PooledImage;
void FlushImageDestroys();                                          // (vram-total, abajo)
void QueueImageDestroy(VmaAllocator allocator, const PooledImage& item); // (vram-total, abajo)
} // namespace
static uint64_t PoolNowMs() {
	return static_cast<uint64_t>(
	    std::chrono::duration_cast<std::chrono::milliseconds>(std::chrono::steady_clock::now().time_since_epoch()).count());
}

void GraphicContext::DestroyAllocator() {
	if (allocator == nullptr) {
		return;
	}
	LiveCounters::g_vma_report = nullptr;
	g_report_allocator         = nullptr;
	g_report_context           = nullptr;
	FlushBufferReclaimer();
	FlushImageDestroys(); // (vram-total)
	DestroyImagePool(allocator);
	if (g_texture_pool != nullptr) { // (vram-total; como el de buferes: solo vacio)
		VmaStatistics statistics {};
		vmaGetPoolStatistics(allocator, g_texture_pool, &statistics);
		if (statistics.allocationCount == 0) vmaDestroyPool(allocator, g_texture_pool);
		g_texture_pool = nullptr;
	}
	if (g_plain_pool != nullptr) { // (mem-22; igual)
		VmaStatistics statistics {};
		vmaGetPoolStatistics(allocator, g_plain_pool, &statistics);
		if (statistics.allocationCount == 0) vmaDestroyPool(allocator, g_plain_pool);
		g_plain_pool  = nullptr;
		g_plain_block = 0;
	}
	if (game_buffer_pool != nullptr) {
		// (Only empty: a buffer still alive frees its memory into it later.)
		VmaStatistics statistics {};
		vmaGetPoolStatistics(allocator, game_buffer_pool, &statistics);
		if (statistics.allocationCount == 0) vmaDestroyPool(allocator, game_buffer_pool);
		game_buffer_pool       = nullptr;
		game_buffer_pool_block = 0; // (vram-huecos)
	}
	vmaDestroyAllocator(allocator);
	allocator = nullptr;
	for (const auto memory: simulation_ballast) device.freeMemory(memory);
	simulation_ballast.clear();
	simulation_ballast_bytes = 0;
	LocalPlatform::g_simulation_ballast.store(0, std::memory_order_relaxed);
}

void GraphicContext::LogMemoryBudget() const {
	if (allocator == nullptr || physical_device == nullptr) {
		return;
	}

	const auto& properties = GetPhysicalDeviceMemoryProperties();
	VmaBudget   budgets[VK_MAX_MEMORY_HEAPS] {};
	vmaGetHeapBudgets(allocator, budgets);
	for (uint32_t i = 0; i < properties.memoryHeapCount; i++) {
		LOGF("VMA heap %u: usage=%" PRIu64 ", budget=%" PRIu64 ", allocation=%" PRIu64
		     ", blocks=%" PRIu64 "\n",
		     i, static_cast<uint64_t>(budgets[i].usage), static_cast<uint64_t>(budgets[i].budget),
		     static_cast<uint64_t>(budgets[i].statistics.allocationBytes),
		     static_cast<uint64_t>(budgets[i].statistics.blockBytes));
	}
}

void GraphicContext::RefreshMemoryBudget() {
	static std::atomic<uint32_t> frame {0};
	if (allocator != nullptr) vmaSetCurrentFrameIndex(allocator, frame.fetch_add(1, std::memory_order_relaxed) + 1);
}

bool GraphicContext::QueryLocalVideoMemory(uint64_t* usage, uint64_t* budget) const {
	if (!LocalPlatform::QueryVideoMemory(usage, budget)) return false;
	*usage -= std::min(*usage, simulation_ballast_bytes);
	*budget -= std::min(*budget, simulation_ballast_bytes);
	return true;
}

void GraphicContext::LogVideoMemory(const char* label) const {
	uint64_t video = 0, budget = 0, shared = 0;
	if (allocator == nullptr || !QueryLocalVideoMemory(&video, &budget) || !LocalPlatform::QuerySharedGpuMemory(&shared)) return;
	// VMA's memory by kind of memory type: device-local (video memory), the driver's system memory type without
	// flags (NVIDIA places it in video memory while there is room), host-visible.
	VmaTotalStatistics statistics {};
	vmaCalculateStatistics(allocator, &statistics);
	uint64_t local = 0, plain = 0, host = 0;
	const auto& properties = GetPhysicalDeviceMemoryProperties();
	for (uint32_t type = 0; type < properties.memoryTypeCount; type++) {
		const auto flags = properties.memoryTypes[type].propertyFlags;
		const auto bytes = statistics.memoryType[type].statistics.blockBytes;
		if (flags & vk::MemoryPropertyFlagBits::eDeviceLocal) local += bytes;
		else if (flags & vk::MemoryPropertyFlagBits::eHostVisible) host += bytes;
		else plain += bytes;
	}
	// What of the plain type the GPU's system memory does not hold is in video memory; the rest of the video memory in
	// use is the driver's own (pipelines, shader local memory, descriptors).
	const uint64_t plain_in_system = std::min(plain, shared - std::min(shared, host));
	const uint64_t plain_in_video  = plain - plain_in_system;
	const uint64_t driver          = video - std::min(video, local + plain_in_video);
	std::printf("Video memory (%s): %" PRIu64 " MiB in use of %" PRIu64 " MiB (VMA device-local %" PRIu64 " MiB, plain type %" PRIu64
	            " MiB in video memory, driver %" PRIu64 " MiB); GPU system memory %" PRIu64 " MiB (plain type %" PRIu64
	            " MiB, host-visible %" PRIu64 " MiB)\n",
	            label, video >> 20u, budget >> 20u, local >> 20u, plain_in_video >> 20u, driver >> 20u, shared >> 20u,
	            plain_in_system >> 20u, host >> 20u);
	std::fflush(stdout);
}

uint64_t GraphicContext::GetDeviceMemoryUsage() const {
	if (!CanReportMemoryUsage() || allocator == nullptr) {
		return 0;
	}
	VmaBudget budgets[VK_MAX_MEMORY_HEAPS] {};
	vmaGetHeapBudgets(allocator, budgets);
	const bool discrete =
	    physical_device_properties.deviceType == vk::PhysicalDeviceType::eDiscreteGpu;
	uint64_t usage = 0;
	for (uint32_t heap = 0; heap < physical_device_memory_properties.memoryHeapCount; heap++) {
		const bool device_local =
		    static_cast<bool>(physical_device_memory_properties.memoryHeaps[heap].flags &
		                      vk::MemoryHeapFlagBits::eDeviceLocal);
		if (!discrete || device_local) {
			usage += budgets[heap].usage;
		}
	}
	return usage - std::min(usage, simulation_ballast_bytes);
}

uint64_t GraphicContext::GetVideoMemoryRoom() const {
	// (Without VK_EXT_memory_budget VMA counts only its own blocks against a guessed budget: no figure to go by.)
	if (allocator == nullptr || !CanReportMemoryUsage()) {
		return 0;
	}
	VmaBudget budgets[VK_MAX_MEMORY_HEAPS] {};
	vmaGetHeapBudgets(allocator, budgets);
	const auto& heaps = physical_device_memory_properties.memoryHeaps;
	uint32_t    video = UINT32_MAX;
	for (uint32_t heap = 0; heap < physical_device_memory_properties.memoryHeapCount; heap++) {
		const bool larger = video == UINT32_MAX || heaps[heap].size > heaps[video].size;
		if ((heaps[heap].flags & vk::MemoryHeapFlagBits::eDeviceLocal) && larger) video = heap;
	}
	if (video == UINT32_MAX) {
		return 0;
	}
	// (The driver's usage holds KYTY_SIMULATE_VRAM_MB's ballast: the room left is the same.)
	const auto& budget = budgets[video];
	uint64_t    room   = budget.budget > budget.usage ? budget.budget - budget.usage : 0;
	// (ramsim, port viejo vram-budget) KYTY_SIMULATE_VRAM_MB: no more than that card's driver would leave.
	if (g_simulated_vram != 0) {
		const uint64_t usage = budget.usage - std::min<uint64_t>(budget.usage, simulation_ballast_bytes);
		const uint64_t cap   = SimulatedDriverBudget(g_simulated_vram);
		room                 = std::min(room, cap > usage ? cap - usage : uint64_t {0});
	}
	return room;
}

uint64_t GraphicContext::GetTotalMemoryBudget() const {
	if (allocator == nullptr) {
		return 0;
	}
	VmaBudget budgets[VK_MAX_MEMORY_HEAPS] {};
	vmaGetHeapBudgets(allocator, budgets);
	const bool discrete =
	    physical_device_properties.deviceType == vk::PhysicalDeviceType::eDiscreteGpu;
	uint64_t budget = 0;
	uint64_t local  = 0;
	uint64_t usage  = 0;
	for (uint32_t heap = 0; heap < physical_device_memory_properties.memoryHeapCount; heap++) {
		const auto& properties = physical_device_memory_properties.memoryHeaps[heap];
		const bool  device_local =
		    static_cast<bool>(properties.flags & vk::MemoryHeapFlagBits::eDeviceLocal);
		if (device_local) {
			local += properties.size;
		}
		if (!discrete || device_local) {
			budget += CanReportMemoryUsage() ? budgets[heap].budget : properties.size;
			usage += CanReportMemoryUsage() ? budgets[heap].usage : 0;
		}
	}
	budget -= std::min(budget, simulation_ballast_bytes);
	usage -= std::min(usage, simulation_ballast_bytes);
	local -= std::min(local, simulation_ballast_bytes);
	// (ramsim, port viejo vram-budget) That card's memory and driver budget whatever the ballast got.
	if (g_simulated_vram != 0) {
		local  = std::min(local, g_simulated_vram);
		budget = std::min(budget, SimulatedDriverBudget(g_simulated_vram));
	}
	if (discrete) {
		return budget - std::min<uint64_t>(budget / 8, 1024ull * 1024 * 1024);
	}
	constexpr uint64_t system_reserve = 8ull * 1024 * 1024 * 1024;
	const auto         available      = budget > usage ? budget - usage : uint64_t {0};
	return std::max(local, available > system_reserve ? available - system_reserve : uint64_t {0});
}

uint64_t GraphicContext::GetStartMemoryBudget() const {
	const uint64_t now   = GetTotalMemoryBudget();
	const char*    value = std::getenv("KYTY_GC_REPOSO"); // (0: como antes, lo que Windows da en ese instante)
	if ((value != nullptr && value[0] == '0') || g_card_bytes == 0 || !CanReportMemoryUsage() ||
	    physical_device_properties.deviceType != vk::PhysicalDeviceType::eDiscreteGpu)
		return now;
	const uint64_t rest = std::max(now, VramTotal::PresupuestoReposoMb(now >> 20u, g_card_bytes >> 20u) << 20u);
	if (rest != now) {
		std::printf("[gc-reposo] otro programa ocupa la grafica al arrancar: Windows deja %" PRIu64 " MiB; las caches se miden con "
		            "los %" PRIu64 " MiB de la tarjeta en reposo (KYTY_GC_REPOSO=0: como antes)\n",
		            now >> 20u, rest >> 20u);
		std::fflush(stdout);
	}
	return rest;
}

// Recycling of freed images (KYTY_IMAGE_POOL). The game aliases transient render
// targets in one heap, so the texture cache deletes and re-creates the same few
// images every frame. An image reaches DeleteImage only after the GPU is done
// with it; a new image always starts in eUndefined layout, so reusing the VkImage
// and its memory for identical creation parameters is equivalent to a fresh
// allocation.
extern "C" {
volatile std::atomic<uint32_t> kyty_local_image_pool_mode {1};
}
namespace {
struct PooledImage {
	std::array<uint32_t, 10> key {};
	VkImage                  image      = VK_NULL_HANDLE;
	VmaAllocation            allocation = nullptr;
	uint64_t                 bytes      = 0;
	uint64_t                 pooled_ms  = 0; // (vram-total) cuando entro en el pool
};
std::mutex               g_image_pool_mutex;
std::vector<PooledImage> g_image_pool;
uint64_t                 g_image_pool_bytes = 0;

std::array<uint32_t, 10> ImagePoolKey(const vk::ImageCreateInfo& info) {
	return {static_cast<uint32_t>(static_cast<VkImageCreateFlags>(info.flags)), static_cast<uint32_t>(info.imageType),
	        static_cast<uint32_t>(info.format), info.extent.width, info.extent.height, info.extent.depth,
	        info.mipLevels, info.arrayLayers,
	        static_cast<uint32_t>(info.samples) | (static_cast<uint32_t>(info.tiling) << 16u),
	        static_cast<uint32_t>(static_cast<VkImageUsageFlags>(info.usage))};
}
std::array<uint32_t, 10> ImagePoolKey(const VulkanImage& image) {
	vk::ImageCreateInfo info {};
	info.flags       = image.flags;
	info.imageType   = image.image_type;
	info.format      = image.format;
	info.extent      = image.extent;
	info.mipLevels   = image.mip_levels;
	info.arrayLayers = image.layers;
	info.samples     = static_cast<vk::SampleCountFlagBits>(image.samples);
	info.tiling      = vk::ImageTiling::eOptimal;
	info.usage       = image.usage;
	return ImagePoolKey(info);
}
} // namespace

static void DestroyImagePool(VmaAllocator allocator) {
	std::scoped_lock lock(g_image_pool_mutex);
	for (const auto& pooled: g_image_pool) {
		vmaDestroyImage(allocator, pooled.image, pooled.allocation);
	}
	g_image_pool.clear();
	g_image_pool_bytes = 0;
}

void GraphicContext::TrimImagePool() {
	FlushImageDestroys(); // (vram-total: lo que el hilo aparte aun no habia devuelto, antes de reintentar)
	if (allocator != nullptr) DestroyImagePool(allocator);
}

// (vram-total) Las imagenes muertas que suelta el tope se destruyen en un hilo aparte: si la ultima de un bloque de VMA
// sale, VMA devuelve el bloque al driver (vkFreeMemory, hasta ~18 ms en Windows segun la compactacion de buferes): fuera
// del hilo de la GPU, sin tirones. Son imagenes que ya nadie usa (el pool solo guarda las que la GPU acabo). VMA es
// seguro entre hilos; FlushImageDestroys espera a que acabe (DestroyAllocator).
namespace {
// (En el monton y sin destruir nunca: al salir el hilo sigue esperando, y destruir una condicion con alguien esperando
// cuelga la salida en Linux.)
struct DestroyState {
	std::mutex               mutex;
	std::condition_variable  wake, done;
	std::vector<PooledImage> queue;
	size_t                   busy   = 0;
	bool                     thread = false;
};
DestroyState& Destroys() {
	static auto* state = new DestroyState;
	return *state;
}

void DestroyWorker(VmaAllocator allocator) {
	LocalPlatform::SetThreadName("Kyty.VramFree");
	auto& d = Destroys();
	for (;;) {
		std::vector<PooledImage> work;
		{
			std::unique_lock lock(d.mutex);
			d.wake.wait(lock, [&] { return !d.queue.empty(); });
			work.swap(d.queue);
			d.busy = work.size();
		}
		for (const auto& item: work) vmaDestroyImage(allocator, item.image, item.allocation);
		{
			std::scoped_lock lock(d.mutex);
			d.busy = 0;
		}
		d.done.notify_all();
	}
}

void QueueImageDestroy(VmaAllocator allocator, const PooledImage& item) {
	auto& d = Destroys();
	{
		std::scoped_lock lock(d.mutex);
		if (!d.thread) {
			d.thread = true;
			std::thread(DestroyWorker, allocator).detach();
		}
		d.queue.push_back(item);
	}
	d.wake.notify_one();
}

void FlushImageDestroys() {
	auto&            d = Destroys();
	std::unique_lock lock(d.mutex);
	d.done.wait(lock, [&] { return d.queue.empty() && d.busy == 0; });
}
} // namespace

uint64_t GraphicContext::TrimIdleImagePool(uint64_t bytes, uint64_t idle_ms, uint32_t max_images) {
	if (allocator == nullptr || bytes == 0 || max_images == 0) return 0;
	std::vector<PooledImage> taken;
	{
		std::scoped_lock lock(g_image_pool_mutex);
		const uint64_t   now = PoolNowMs();
		uint64_t         sum = 0;
		size_t           end = 0; // (el pool va del mas viejo al mas nuevo: se quitan los primeros)
		while (end < g_image_pool.size() && end < max_images && sum < bytes && now >= g_image_pool[end].pooled_ms + idle_ms)
			sum += g_image_pool[end++].bytes;
		taken.assign(g_image_pool.begin(), g_image_pool.begin() + static_cast<std::ptrdiff_t>(end));
		g_image_pool.erase(g_image_pool.begin(), g_image_pool.begin() + static_cast<std::ptrdiff_t>(end));
		g_image_pool_bytes -= std::min(g_image_pool_bytes, sum);
	}
	if (taken.empty()) return 0;
	uint64_t freed = 0;
	for (const auto& item: taken) freed += item.bytes;
	for (const auto& item: taken) QueueImageDestroy(allocator, item);
	return freed;
}

void GraphicContext::VideoMemoryBlocks(VideoMemoryBlockStats* out) const {
	*out = {};
	if (allocator == nullptr) return;
	VmaBudget budgets[VK_MAX_MEMORY_HEAPS] {};
	vmaGetHeapBudgets(allocator, budgets);
	for (uint32_t heap = 0; heap < physical_device_memory_properties.memoryHeapCount; heap++) {
		if (!(physical_device_memory_properties.memoryHeaps[heap].flags & vk::MemoryHeapFlagBits::eDeviceLocal)) continue;
		out->block_bytes += budgets[heap].statistics.blockBytes;
		out->allocation_bytes += budgets[heap].statistics.allocationBytes;
		out->blocks += budgets[heap].statistics.blockCount;
		out->allocations += budgets[heap].statistics.allocationCount;
	}
	if (game_buffer_pool != nullptr) {
		VmaStatistics statistics {};
		vmaGetPoolStatistics(allocator, game_buffer_pool, &statistics);
		out->buffer_block_bytes      = statistics.blockBytes;
		out->buffer_allocation_bytes = statistics.allocationBytes;
	}
}

bool GraphicContext::TexturePoolBlockOf(VmaAllocation allocation, VkDeviceMemory* memory, uint64_t* size, uint64_t* block) const {
	if (g_texture_pool == nullptr || allocation == nullptr) return false;
	VmaAllocationInfo2 info {};
	vmaGetAllocationInfo2(allocator, allocation, &info);
	if (info.allocationInfo.pUserData != g_texture_pool_tag || info.dedicatedMemory) return false;
	*memory = info.allocationInfo.deviceMemory;
	*size   = info.allocationInfo.size;
	*block  = info.blockSize;
	return true;
}

void GraphicContext::TexturePoolStats(uint64_t* block_bytes, uint64_t* allocation_bytes, uint32_t* blocks) const {
	*block_bytes = *allocation_bytes = 0;
	*blocks                          = 0;
	if (g_texture_pool == nullptr) return;
	VmaStatistics statistics {};
	vmaGetPoolStatistics(allocator, g_texture_pool, &statistics);
	*block_bytes      = statistics.blockBytes;
	*allocation_bytes = statistics.allocationBytes;
	*blocks           = statistics.blockCount;
}

void GraphicContext::PlainTexturePoolStats(PlainTextureStats* out) const {
	*out = {};
	if (allocator == nullptr) return;
	VmaStatistics statistics {};
	if (g_plain_pool != nullptr) {
		vmaGetPoolStatistics(allocator, g_plain_pool, &statistics);
		out->pool_blocks = statistics.blockBytes;
		out->pool_used   = statistics.allocationBytes;
		out->pool_count  = statistics.blockCount;
	}
	VmaBudget budgets[VK_MAX_MEMORY_HEAPS] {};
	vmaGetHeapBudgets(allocator, budgets);
	for (uint32_t heap = 0; heap < physical_device_memory_properties.memoryHeapCount; heap++) {
		if (physical_device_memory_properties.memoryHeaps[heap].flags & vk::MemoryHeapFlagBits::eDeviceLocal) continue;
		out->other_blocks += budgets[heap].statistics.blockBytes;
		out->other_used += budgets[heap].statistics.allocationBytes;
	}
	out->slowest_ms = static_cast<double>(g_pool_slowest_us.exchange(0, std::memory_order_relaxed)) / 1000.0;
}

uint64_t GraphicContext::ImagePoolBytes() {
	std::scoped_lock lock(g_image_pool_mutex);
	return g_image_pool_bytes;
}

void GraphicContext::SizesChanged() {
	const uint64_t reserved = Libs::Graphics::FrameGen::VideoMemoryReserve();
	const bool     small    = GetTotalMemoryBudget() < (uint64_t {12} << 30u) + reserved;
	const bool     era      = small_video_memory.exchange(small);
	const char*    text     = AjusteVivo::Env("KYTY_VRAM_TOTAL_MIB");
	const uint64_t cap      = (text == nullptr || *text == '\0' ? VramTotal::DefaultTotalCapMb(g_card_bytes >> 20u)
	                                                             : std::strtoull(text, nullptr, 10)) << 20u;
	// (Apagado o encendido al arrancar se queda asi: de ello dependen los pools hechos entonces.)
	const uint64_t tope = g_total_cap_bytes.load(std::memory_order_relaxed);
	if (tope != 0 && cap != 0) g_total_cap_bytes.store(cap, std::memory_order_relaxed);
	// (rev-22) Las guardadas, en el hilo que destruye: aqui (presentacion) y con su cerrojo paraban al de la GPU decenas de ms.
	(void)TrimIdleImagePool(UINT64_MAX, 0, UINT32_MAX);
	std::printf("[ajuste] memoria de video: tope total %" PRIu64 " -> %" PRIu64 " MiB, %" PRIu64 " MiB para FG y reescalado, tarjeta %s%s\n",
	            tope >> 20u, g_total_cap_bytes.load(std::memory_order_relaxed) >> 20u, reserved >> 20u, small ? "justa" : "holgada",
	            small != era ? " (cambia)" : "");
	std::fflush(stdout);
}

uint64_t GraphicContext::TotalCapBytes() {
	return g_total_cap_bytes;
}

uint64_t GraphicContext::GetTotalCapLimit(uint64_t* others_out) const {
	if (others_out != nullptr) *others_out = 0;
	if (g_total_cap_bytes == 0 || allocator == nullptr) return 0;
	uint64_t others_mb = 0; // (simulacion: la tarjeta simulada es solo del juego)
	bool     sample    = false;
	if (g_simulated_vram == 0) {
		const auto card = LocalPlatform::LastCardMemory();
		if (card.age_ms <= 3000 && card.budget != 0) {
			// (vram-fijo) El juego segun el mismo contador y la misma lectura que la tarjeta, si esta; si no, DXGI.
			const uint64_t ours = card.card_used != 0 && card.ours_card != 0 ? card.ours_card : card.ours;
			others_mb = VramTotal::Others(card.card_used >> 20u, ours >> 20u, g_card_bytes >> 20u, card.budget >> 20u);
			sample    = true;
		} else if (CanReportMemoryUsage()) {
			// (Sin el hilo o sin DXGI: el presupuesto de Vulkan del mayor heap de video. Los primeros 5 s, si el hilo aun no
			// leyo nada, esto no fija la reserva: se espera al contador de la tarjeta.)
			static const uint64_t first_ms = PoolNowMs();
			VmaBudget budgets[VK_MAX_MEMORY_HEAPS] {};
			vmaGetHeapBudgets(allocator, budgets);
			const auto& heaps = physical_device_memory_properties.memoryHeaps;
			uint32_t    video = UINT32_MAX;
			for (uint32_t heap = 0; heap < physical_device_memory_properties.memoryHeapCount; heap++)
				if ((heaps[heap].flags & vk::MemoryHeapFlagBits::eDeviceLocal) && (video == UINT32_MAX || heaps[heap].size > heaps[video].size))
					video = heap;
			if (video != UINT32_MAX) {
				others_mb = VramTotal::Others(0, 0, g_card_bytes >> 20u, budgets[video].budget >> 20u);
				sample    = card.age_ms != UINT64_MAX || PoolNowMs() >= first_ms + 5000;
			}
		}
	} else {
		return g_total_cap_bytes; // (simulacion: todo el total es del juego, como antes)
	}
	// (vram-fijo, 21/12) El tope del juego es FIJO: total - una reserva del resto del PC que solo sube si los demas pasan
	// de ella 10 s seguidos y solo baja tras 5 min muy por debajo (VramTotal::StepReserve). Antes contaba con el mayor de
	// 60 s del contador de cada momento y se movia entre 7,7 y 10 GB (log 20261221-125542-559): el juego soltaba y luego
	// recargaba, el sube y baja de la VRAM. Ahora el "sistema" de cada momento solo se ve en las lineas del log.
	uint64_t reserve_mb = 0;
	{
		static std::mutex                mutex;
		static VramTotal::FixedReserve   state;
		std::scoped_lock                 lock(mutex);
		const uint64_t                   before = state.reserve;
		if (sample && VramTotal::StepReserve(state, others_mb, PoolNowMs())) {
			const uint64_t total = g_total_cap_bytes.load(std::memory_order_relaxed) >> 20u;
			std::printf("[vram-fijo] reserva del resto del PC %" PRIu64 " -> %" PRIu64 " MiB (%s; los demas ahora %" PRIu64
			            " MiB): tope del juego %" PRIu64 " MiB fijo (total %" PRIu64 " MiB)\n",
			            before, state.reserve,
			            before == 0 ? "al arrancar" : state.reserve > before ? "los demas por encima 10 s seguidos" : "5 min muy por debajo",
			            others_mb, VramTotal::ProcessLimit(total, state.reserve), total);
			std::fflush(stdout);
		}
		reserve_mb = state.reserve != 0 ? state.reserve : VramTotal::ReserveFor(others_mb);
	}
	if (others_out != nullptr) *others_out = reserve_mb << 20u;
	return VramTotal::ProcessLimit(g_total_cap_bytes.load(std::memory_order_relaxed) >> 20u, reserve_mb) << 20u;
}

// Out of video memory: the first few times say so in the log, with the heaps' budgets.
void GraphicContext::ReportMemoryFallback(const char* what, uint64_t bytes) const {
	static std::atomic<uint32_t> reported {0};
	if (reported.fetch_add(1, std::memory_order_relaxed) >= 8) return;
	std::printf("Vulkan: video memory full, %s (%" PRIu64 " bytes)\n", what, bytes);
	VmaBudget budgets[VK_MAX_MEMORY_HEAPS] {};
	vmaGetHeapBudgets(allocator, budgets);
	for (uint32_t i = 0; i < GetPhysicalDeviceMemoryProperties().memoryHeapCount; i++) {
		std::printf("  heap %u: usage %" PRIu64 " MiB of budget %" PRIu64 " MiB\n", i, budgets[i].usage >> 20u,
		            budgets[i].budget >> 20u);
	}
	std::fflush(stdout);
}

// Issue #228: an RX 9070 with 5.4 GB of its 15.4 GB of video memory free refused a 108 MB buffer at a world load, the
// PC's RAM nearly full (2 GB of 24 GB left), and the emulator exited: which memory refused it was not known.
void GraphicContext::DescribeAllocationFailure(const char* what, uint64_t bytes) const {
	static std::atomic<uint32_t> described {0};
	if (described.fetch_add(1, std::memory_order_relaxed) >= 4) return;
	VmaTotalStatistics statistics {};
	vmaCalculateStatistics(allocator, &statistics);
	const auto commit = LocalPlatform::SystemCommit();
	std::printf("Vulkan: %s of %" PRIu64 " MiB not made: VMA holds %u memory objects (the GPU's limit %u); the PC has %" PRIu64
	            " MiB of RAM left and %" PRIu64 " MiB to commit of %" PRIu64 " MiB\n",
	            what, bytes >> 20u, statistics.total.statistics.blockCount, physical_device_properties.limits.maxMemoryAllocationCount,
	            LocalPlatform::AvailablePhysicalMemory() >> 20u, commit.available >> 20u, commit.limit >> 20u);
	// The driver asked directly for the same size (with a device address, as VMA asks), in the first memory type of each
	// kind: video memory, and system memory the CPU sees.
	const auto& memory = GetPhysicalDeviceMemoryProperties();
	for (const bool video: {true, false}) {
		for (uint32_t type = 0; type < memory.memoryTypeCount; type++) {
			const auto flags = memory.memoryTypes[type].propertyFlags;
			if (static_cast<bool>(flags & vk::MemoryPropertyFlagBits::eDeviceLocal) != video ||
			    (!video && !(flags & vk::MemoryPropertyFlagBits::eHostVisible)))
				continue;
			vk::MemoryAllocateFlagsInfo address {};
			address.flags = vk::MemoryAllocateFlagBits::eDeviceAddress;
			vk::MemoryAllocateInfo info {};
			info.pNext           = &address;
			info.allocationSize  = std::max<uint64_t>(bytes, uint64_t {64} << 10u);
			info.memoryTypeIndex = type;
			vk::DeviceMemory probe  = nullptr;
			const auto       result = device.allocateMemory(&info, nullptr, &probe);
			if (result == vk::Result::eSuccess) device.freeMemory(probe, nullptr);
			std::printf("  the driver for the same size in memory type %u (heap %u, %s): %s\n", type,
			            memory.memoryTypes[type].heapIndex, video ? "video memory" : "system memory", vk::to_string(result).c_str());
			break;
		}
	}
	std::fflush(stdout);
}

bool GraphicContext::RetryAllocation(const char* what, uint64_t bytes, const std::function<bool()>& create) {
	DescribeAllocationFailure(what, bytes);
	const auto start = std::chrono::steady_clock::now();
	for (int attempt = 0; attempt < 100; attempt++) {
		std::this_thread::sleep_for(std::chrono::milliseconds(100));
		TrimImagePool();
		if (create()) {
			const auto waited = std::chrono::duration_cast<std::chrono::milliseconds>(std::chrono::steady_clock::now() - start);
			std::printf("Vulkan: %s of %" PRIu64 " MiB made after waiting %lld ms\n", what, bytes >> 20u,
			            static_cast<long long>(waited.count()));
			std::fflush(stdout);
			return true;
		}
	}
	std::printf("Vulkan: %s of %" PRIu64 " MiB still not made after 10 s\n", what, bytes >> 20u);
	std::fflush(stdout);
	return false;
}

// The textures made in the host-preferred type (CreateImage): the memory type VMA chose and its heap (a heap Vulkan lists as system
// memory: every sample over PCIe, unless the driver keeps the type in video memory, as NVIDIA's Windows driver does while there is
// room: the Video memory lines' plain type), printed at every further 256 MiB of them (the GPU thread's; not freed counts).
void GraphicContext::NoteHostPreferredTexture(VmaAllocation allocation, double host_at) {
	// (The GPU thread makes the textures, the present thread its frame image: both reach here.)
	static std::mutex mutex;
	std::scoped_lock  lock(mutex);
	static uint64_t   images = 0, bytes = 0, system_bytes = 0, next = 0;
	VmaAllocationInfo info {};
	vmaGetAllocationInfo(allocator, allocation, &info);
	const auto& memory = GetPhysicalDeviceMemoryProperties();
	const bool  system = info.memoryType < memory.memoryTypeCount &&
	                    !(memory.memoryHeaps[memory.memoryTypes[info.memoryType].heapIndex].flags & vk::MemoryHeapFlagBits::eDeviceLocal);
	images++;
	bytes += info.size;
	system_bytes += system ? info.size : 0;
	if (bytes < next) return;
	next = bytes + (uint64_t {256} << 20u);
	// (Each heap's usage against its budget, VK_EXT_memory_budget through VMA: where the no-flags images actually live.)
	VmaBudget budgets[VK_MAX_MEMORY_HEAPS] {};
	vmaGetHeapBudgets(allocator, budgets);
	std::string heaps;
	for (uint32_t heap = 0; heap < memory.memoryHeapCount; heap++) {
		char part[96];
		std::snprintf(part, sizeof(part), "%s heap %u (%s) %" PRIu64 " of %" PRIu64 " MiB", heap == 0 ? "" : ",", heap,
		              (memory.memoryHeaps[heap].flags & vk::MemoryHeapFlagBits::eDeviceLocal) ? "video" : "system",
		              static_cast<uint64_t>(budgets[heap].usage) >> 20u, static_cast<uint64_t>(budgets[heap].budget) >> 20u);
		heaps += part;
	}
	std::printf("Textures placed past the threshold (from %.2f of the budget, KYTY_TEXTURE_HOST_AT; mode %s): %" PRIu64 " made, %" PRIu64
	            " MiB, %" PRIu64 " MiB of them in a heap listed as system memory (memory type %u now; where the driver keeps them: the Video memory "
	            "lines' plain type); heaps:%s\n",
	            host_at, std::getenv("KYTY_TEXTURE_HOST_MODE") != nullptr ? std::getenv("KYTY_TEXTURE_HOST_MODE") : "host", images,
	            bytes >> 20u, system_bytes >> 20u, info.memoryType, heaps.c_str());
	std::fflush(stdout);
}

bool GraphicContext::CreateImage(const vk::ImageCreateInfo& image_info, VulkanImage& image, bool guest_texture) {
	KYTY_PROFILER_FUNCTION();
	EXIT_IF(allocator == nullptr || image.image != nullptr || image.allocation != nullptr);

	if (kyty_local_image_pool_mode.load(std::memory_order_relaxed) != 0 && image_info.pNext == nullptr &&
	    image_info.tiling == vk::ImageTiling::eOptimal &&
	    image_info.initialLayout == vk::ImageLayout::eUndefined) {
		const auto key = ImagePoolKey(image_info);
		std::scoped_lock lock(g_image_pool_mutex);
		for (auto it = g_image_pool.begin(); it != g_image_pool.end(); ++it) {
			if (it->key != key) {
				continue;
			}
			image.image      = it->image;
			image.allocation = it->allocation;
			g_image_pool_bytes -= it->bytes;
			g_image_pool.erase(it);
			image.format     = image_info.format;
			image.image_type = image_info.imageType;
			image.extent     = image_info.extent;
			image.layers     = image_info.arrayLayers;
			image.mip_levels = image_info.mipLevels;
			image.samples    = static_cast<uint32_t>(image_info.samples);
			image.usage      = image_info.usage;
			image.flags      = image_info.flags;
			image.state      = {.layout = image_info.initialLayout};
			image.subresource_states.clear();
			return true;
		}
	}

	VmaAllocationCreateInfo alloc_info {};
	alloc_info.requiredFlags = VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT;
	// On a GPU that cannot hold the game's working set (small_video_memory: Boletaria uses ~11 GB), an image only
	// sampled and copied (a block-compressed texture) goes to the driver's memory type without flags once half the
	// budget is in use: NVIDIA places it in video memory while there is room and in system memory after, so render
	// targets, depth, storage images and buffers, which the GPU reads and writes every frame, keep video memory (it
	// fails device-local allocations past its video memory: what came last went to system memory, 8 GB at 1-1:
	// 22 fps, textures yielding: ~45). It counts that type under the video memory heap: on 8 GB, half is reached
	// before the first texture.
	// KYTY_TEXTURE_HOST_AT=<fraction> (boot env, (0, 1], default 0.5: the half above): the budget use from which textures go to that
	// type (PR #284: on Linux, where that type is system memory, the 1-1 pixel-heavy table draws read such textures over PCIe).
	static const double host_at = [] {
		const char*  value    = std::getenv("KYTY_TEXTURE_HOST_AT");
		const double fraction = value != nullptr ? std::strtod(value, nullptr) : 0.0;
		const double used     = fraction > 0.0 && fraction <= 1.0 ? fraction : 0.5;
		// (The bench's engage line: read at the first image, early in the boot.)
		if (value != nullptr) std::printf("Textures: host-preferred from %.2f of the budget (KYTY_TEXTURE_HOST_AT=%s)\n", used, value);
		return used;
	}();
	// KYTY_TEXTURE_HOST_MODE (boot env; default: the above): pd = past the threshold a guest texture may go anywhere but prefers video
	// memory (requiredFlags 0, preferredFlags DEVICE_LOCAL, no AUTO_PREFER_HOST: VMA, given AUTO_PREFER_HOST and no host access, marks
	// DEVICE_LOCAL not preferred, vk_mem_alloc.h ~4347, so those textures asked for a type outside video memory up front, the driver never
	// choosing): system memory only when video memory fails; and the emulator's own images (the presenter's frame, frame generation's
	// inputs, the HUD source) always video memory, as render targets are.
	static const bool prefer_device = [] {
		const char* value = std::getenv("KYTY_TEXTURE_HOST_MODE");
		const bool  pd    = value != nullptr && std::strcmp(value, "pd") == 0;
		if (pd) std::printf("Textures: host mode pd (KYTY_TEXTURE_HOST_MODE=pd: guest textures prefer video memory past the threshold, "
		                    "the emulator's images always video memory)\n");
		return pd;
	}();
	const bool texture = IsTextureUsage(image_info.usage) && (!prefer_device || guest_texture);
	const bool host_preferred =
	    texture && small_video_memory &&
	    static_cast<double>(GetDeviceMemoryUsage()) >= static_cast<double>(GetTotalMemoryBudget()) * host_at;
	if (host_preferred) {
		alloc_info.requiredFlags = 0;
		if (prefer_device) alloc_info.preferredFlags = VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT;
		else alloc_info.usage = VMA_MEMORY_USAGE_AUTO_PREFER_HOST;
	}
	// (vram-total) Una textura comprimida del juego, en su pool (si no cabe en un bloque o el tipo no vale, donde siempre).
	const bool in_texture_pool = g_texture_pool != nullptr && guest_texture && IsTextureUsage(image_info.usage) && !host_preferred &&
	                             image_info.pNext == nullptr && vk::blockExtent(image_info.format)[0] > 1;
	if (in_texture_pool) alloc_info.pool = g_texture_pool;
	// (mem-22) La misma textura pasada la mitad del presupuesto: su pool del tipo "simple". Y en los dos, con bloques pequenos,
	// lo de mas de medio bloque con su propia memoria (del tamaño justo), donde siempre.
	bool       own_memory    = false;
	const bool in_plain_pool = g_plain_pool != nullptr && host_preferred && !prefer_device && guest_texture && image_info.pNext == nullptr &&
	                           vk::blockExtent(image_info.format)[0] > 1;
	if (in_plain_pool || (in_texture_pool && g_texture_block < TexturePoolBlock)) {
		const auto     level = image_info.mipLevels;
		const uint64_t bytes = MemoriaAhorro::BytesComprimida(image_info.extent.width, image_info.extent.height, image_info.extent.depth, level,
		                                                      image_info.arrayLayers, vk::blockSize(image_info.format));
		own_memory           = MemoriaAhorro::MemoriaPropia(bytes, in_plain_pool ? g_plain_block : g_texture_block);
		if (own_memory) {
			alloc_info.pool = nullptr;
			alloc_info.flags |= VMA_ALLOCATION_CREATE_DEDICATED_MEMORY_BIT;
		} else if (in_plain_pool) {
			alloc_info.pool = g_plain_pool;
		}
	}
	vk::Result result = vk::Result::eSuccess;
	const auto create = [&] {
		vk::Image::CType native_image = VK_NULL_HANDLE;
		result                        = static_cast<vk::Result>(
		    vmaCreateImage(allocator, static_cast<const vk::ImageCreateInfo::NativeType*>(image_info),
		                   &alloc_info, &native_image, &image.allocation, nullptr));
		image.image = native_image;
		return result == vk::Result::eSuccess;
	};
	// (vram-total) Fuera del pool de texturas, donde siempre, antes de tratarlo como memoria agotada.
	const auto pool_start = std::chrono::steady_clock::now();
	if ((in_texture_pool || in_plain_pool) && !create()) {
		alloc_info.pool = nullptr;
		alloc_info.flags &= ~static_cast<VmaAllocationCreateFlags>(VMA_ALLOCATION_CREATE_DEDICATED_MEMORY_BIT); // (mem-22)
		own_memory       = false;
		image.image      = nullptr;
		image.allocation = nullptr;
	} else if (in_texture_pool && !own_memory) { // (mem-22: con su propia memoria no es del pool; DeleteImage, como a cualquiera)
		vmaSetAllocationUserData(allocator, image.allocation, g_texture_pool_tag);
	}
	if ((in_texture_pool || in_plain_pool) && image.allocation != nullptr)
		MemoriaAhorro::Maximo(g_pool_slowest_us, static_cast<uint64_t>(std::chrono::duration_cast<std::chrono::microseconds>(
		                                             std::chrono::steady_clock::now() - pool_start)
		                                             .count()));
	// Out of video memory: without the freed images kept for reuse, then in system memory (slower
	// to sample, but the game goes on).
	if (image.allocation == nullptr && !create()) {
		TrimImagePool();
		if (!create()) {
			alloc_info.requiredFlags  = 0;
			alloc_info.preferredFlags = VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT;
			const bool created        = create();
			VmaAllocationInfo allocated {};
			if (created) vmaGetAllocationInfo(allocator, image.allocation, &allocated);
			if (created) {
				ReportMemoryFallback("an image is in system memory", allocated.size);
			} else {
				// (Which memory ran out: OUT_OF_HOST_MEMORY is the system's commit, OUT_OF_DEVICE_MEMORY the GPU's.)
				const auto what = "an image could not be created (" + vk::to_string(result) + ")";
				ReportMemoryFallback(what.c_str(), 0);
				// (No retry here: an image that may fail, a texture pool's view, is drawn without it instead.)
				vk::Image      probe = nullptr;
				vk::DeviceSize size  = 0;
				if (device.createImage(&image_info, nullptr, &probe) == vk::Result::eSuccess) {
					size = device.getImageMemoryRequirements(probe).size;
					device.destroyImage(probe, nullptr);
				}
				DescribeAllocationFailure("an image", size);
				return false;
			}
		}
	}

	if (host_preferred) NoteHostPreferredTexture(image.allocation, host_at);
	image.format     = image_info.format;
	image.image_type = image_info.imageType;
	image.extent     = image_info.extent;
	image.layers     = image_info.arrayLayers;
	image.mip_levels = image_info.mipLevels;
	image.samples    = static_cast<uint32_t>(image_info.samples);
	image.usage      = image_info.usage;
	image.flags      = image_info.flags;
	image.state      = {.layout = image_info.initialLayout};
	image.subresource_states.clear();

	return true;
}

void GraphicContext::DeleteImage(VulkanImage& image) {
	KYTY_PROFILER_FUNCTION();
	EXIT_IF(allocator == nullptr || image.image == nullptr || image.allocation == nullptr);

	// (vram-total) Una textura del pool de texturas no se guarda para reutilizar: su hueco tiene que quedar libre para
	// compactar; se destruye en el hilo aparte (sin tirones si vacia un bloque).
	if (g_texture_pool != nullptr) {
		VmaAllocationInfo allocation_info {};
		vmaGetAllocationInfo(allocator, image.allocation, &allocation_info);
		if (allocation_info.pUserData == g_texture_pool_tag) {
			QueueImageDestroy(allocator, {{}, image.image, image.allocation, allocation_info.size, 0});
			image.image      = nullptr;
			image.allocation = nullptr;
			return;
		}
	}
	if (kyty_local_image_pool_mode.load(std::memory_order_relaxed) != 0) {
		VmaAllocationInfo allocation_info {};
		vmaGetAllocationInfo(allocator, image.allocation, &allocation_info);
		std::scoped_lock lock(g_image_pool_mutex);
		g_image_pool.push_back({ImagePoolKey(image), image.image, image.allocation, allocation_info.size, PoolNowMs()});
		g_image_pool_bytes += allocation_info.size;
		while (g_image_pool_bytes > g_image_pool_limit && !g_image_pool.empty()) {
			auto& oldest = g_image_pool.front();
			// (vram-total) Con el tope total, al hilo aparte (sin tirones si vacia un bloque); sin el, como antes.
			if (g_total_cap_bytes != 0) QueueImageDestroy(allocator, oldest);
			else vmaDestroyImage(allocator, oldest.image, oldest.allocation);
			g_image_pool_bytes -= oldest.bytes;
			g_image_pool.erase(g_image_pool.begin());
		}
		image.image      = nullptr;
		image.allocation = nullptr;
		return;
	}
	vmaDestroyImage(allocator, image.image, image.allocation);
	image.image      = nullptr;
	image.allocation = nullptr;
}

} // namespace Libs::Graphics
