#include "graphics/host_gpu/renderer/image/image.h"
#include "graphics/host_gpu/renderer/image/barrierDecision.h" // (mt PROHIBIDO GRABAR)
#include "graphics/guest_gpu/mt/prohibidoGrabar.h"         // (mt PROHIBIDO GRABAR)
#include "local/cache-mt.h" // (cache-mt: g_image_extra_epoch)
#include "local/envio1.h"
#include "local/fmt-amd.h"

#include "common/assert.h"
#include "common/profiler.h"
#include "graphics/host_gpu/renderer/cache/streamBuffer.h"
#include "graphics/host_gpu/renderer/commandScheduler.h"
#include "graphics/host_gpu/renderer/image/imageView.h"
#include "graphics/host_gpu/renderer/image/sparseImage.h" // (ram1b)
#include "graphics/guest_gpu/graphicsRun.h" // (NEGRAS-LOG d: GuestGpu::IsGpuThread)
#include "tex-nativa.h" // (N1, KYTY_TEX_NATIVA)
#include "graphics/host_gpu/renderer/renderTarget.h"
#include "kernel/memory.h"
#include "native/rn/rn-sombras.h" // (12-10j) VistasMuertas
#include "live-trace.h"
#include "speculation-state.h"
#include "tej-pre.h" // (tej-cose B2: estado de antes del draw del trabajador)
#include "p7-compat.h" // (p7, KYTY_P7: C2, C7)
#ifdef KYTY_LOCAL_VULKAN_RECORDING
#include "vulkan-recording.h" // (p7b, C2: RecordedWrites)
#endif

#include <algorithm>
#include <array>
#include <atomic>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <mutex> // (RT-ALIAS-MEM)
#include <set>   // (RT-ALIAS-MEM)
#include <utility>
#include <xxhash.h>

extern "C" {
// 1: drop a repeated-write barrier that repeats an identical transition of the
// same image inside one transit group.
volatile std::atomic<uint32_t> kyty_local_image_barrier_dedupe {0};
// (velas-amd) KYTY_DRAW_READ_AFTER_WRITE (upstream chenxiao07 image.cpp, issue #315): a draw that reads the image it writes
// (the deferred decals' G-buffer: sampled and storage of one image, the general layout) waits for the last draw's write.
// Set with the device (vulkanWindow.cpp PixelInterlockExtension): on by default only where the pixel interlock is off on
// AMD's Windows driver (issue #355, the faces); =1 on any GPU without the interlock; =0 never.
volatile std::atomic<uint32_t> kyty_local_draw_read_after_write {0};
}

namespace Libs::Graphics {

namespace {

// A group is opened and read by the thread that records the commands (each translating thread its own; ids are
// unique across them). Zero means no group is open, so nothing can match it and nothing is skipped.
thread_local uint64_t g_transit_group = 0;
// (velas-amd) The transition being made is a graphics draw's binding of an image it reads and writes (DrawReadAfterWrite).
thread_local bool     g_draw_read_after_write = false;
std::atomic<uint64_t> g_read_after_write_barriers {0};
std::atomic<uint64_t> g_transit_group_next {1};

std::atomic<uint64_t> g_image_serial_next {1};

std::atomic<uint64_t> g_image_state_epoch {1};

// (M7, TEX-DEDUP) La imagen de la que el siguiente constructor de este hilo se hace alias, y los contadores.
thread_local Image*   t_share_source = nullptr;
std::atomic<uint64_t> g_dedup_ahora_n {0}, g_dedup_ahora_bytes {0}, g_dedup_unidas {0}, g_dedup_unidas_bytes {0},
    g_dedup_separadas {0}, g_dedup_tarde {0};

[[nodiscard]] inline bool DedupeTransitGroups() {
	return kyty_local_image_barrier_dedupe.load(std::memory_order_relaxed) != 0;
}

// (p7b, C2) This thread's writing commands recorded so far (draws, dispatches, copies, fills, clears, blits, resolves,
// updates; not barriers); UINT64_MAX - never equal to a stored count - where it is not known.
[[nodiscard]] inline uint64_t RecordedWritesNow() noexcept {
#ifdef KYTY_LOCAL_VULKAN_RECORDING
	return LocalVulkanRecording::RecordedWrites();
#else
	return UINT64_MAX;
#endif
}

// (p7b, C2) The stages a barrier made `previous` (its destination stages) cover `wanted`: all commands, or every
// stage of `wanted` among them (all graphics standing for each graphics stage).
[[nodiscard]] inline bool StagesCover(vk::PipelineStageFlags2 previous, vk::PipelineStageFlags2 wanted) noexcept {
	using S                  = vk::PipelineStageFlagBits2;
	constexpr auto graphics  = S::eDrawIndirect | S::eIndexInput | S::eVertexAttributeInput | S::eVertexInput |
	                          S::eVertexShader | S::eTessellationControlShader | S::eTessellationEvaluationShader |
	                          S::eGeometryShader | S::ePreRasterizationShaders | S::eFragmentShader |
	                          S::eEarlyFragmentTests | S::eLateFragmentTests | S::eColorAttachmentOutput |
	                          S::eAllGraphics;
	if (static_cast<bool>(previous & S::eAllCommands)) return true;
	if (static_cast<bool>(previous & S::eAllGraphics)) previous |= graphics;
	if (static_cast<bool>(wanted & S::eAllGraphics)) wanted |= graphics;
	return !static_cast<bool>(wanted & ~previous);
}

[[nodiscard]] vk::ImageType HostImageType(Prospero::ImageType type) {
	switch (type) {
		case Prospero::ImageType::kColor1D: return vk::ImageType::e1D;
		case Prospero::ImageType::kColor3D: return vk::ImageType::e3D;
		case Prospero::ImageType::kColor2D: return vk::ImageType::e2D;
		default: EXIT("non-base image type: %u\n", static_cast<uint32_t>(type));
	}
}

[[nodiscard]] vk::ImageCreateFlags ImageCreateFlags(const GraphicContext& graphics,
                                                   const ImageInfo& info) {
	vk::ImageCreateFlags flags {};
	if (DepthAspectTransferFormat(info.pixel_format) == vk::Format::eUndefined) {
		flags |= vk::ImageCreateFlagBits::eMutableFormat;
		flags |= vk::ImageCreateFlagBits::eExtendedUsage;
		if (info.IsBlock() && graphics.supports_block_texel_view) {
			flags |= vk::ImageCreateFlagBits::eBlockTexelViewCompatible;
		}
	}
	if (info.IsVolume()) {
		flags |= vk::ImageCreateFlagBits::e2DArrayCompatible;
	}
	return flags;
}

[[nodiscard]] bool HasFormatFeature(vk::FormatProperties      properties,
                                    vk::FormatFeatureFlagBits feature) {
	return static_cast<bool>(properties.optimalTilingFeatures & feature);
}

[[nodiscard]] vk::ImageUsageFlags ImageUsageFlags(GraphicContext& graphics, const ImageInfo& info) {
	if (info.IsBlock()) {
		return vk::ImageUsageFlagBits::eTransferSrc | vk::ImageUsageFlagBits::eTransferDst |
		       vk::ImageUsageFlagBits::eSampled;
	}
	const auto properties = graphics.GetFormatProperties(info.pixel_format);
	auto       usage = vk::ImageUsageFlagBits::eTransferSrc | vk::ImageUsageFlagBits::eTransferDst;
	if (HasFormatFeature(properties, vk::FormatFeatureFlagBits::eSampledImage)) {
		usage |= vk::ImageUsageFlagBits::eSampled;
	}
	if (DepthAspectTransferFormat(info.pixel_format) != vk::Format::eUndefined) {
		usage |= vk::ImageUsageFlagBits::eDepthStencilAttachment;
		if (graphics.attachment_feedback_loop_enabled && (usage & vk::ImageUsageFlagBits::eSampled)) {
			usage |= vk::ImageUsageFlagBits::eAttachmentFeedbackLoopEXT;
		}
		return usage;
	}
	if (HasFormatFeature(properties, vk::FormatFeatureFlagBits::eColorAttachment)) {
		usage |= vk::ImageUsageFlagBits::eColorAttachment;
	}
	if (info.samples == 1) {
		usage |= vk::ImageUsageFlagBits::eStorage;
	}
	return usage;
}

void ValidateOptionalRange(GuestRange range, const char* name) {
	if (!range.ValidOrEmpty()) {
		EXIT("invalid %s image range: address=0x%016llx size=0x%016llx\n", name,
		     static_cast<unsigned long long>(range.address),
		     static_cast<unsigned long long>(range.size));
	}
}

} // namespace

vk::ImageAspectFlags Image::FullAspectMask(vk::Format format) noexcept {
	switch (format) {
		case vk::Format::eD16Unorm:
		case vk::Format::eX8D24UnormPack32:
		case vk::Format::eD32Sfloat: return vk::ImageAspectFlagBits::eDepth;
		case vk::Format::eS8Uint: return vk::ImageAspectFlagBits::eStencil;
		case vk::Format::eD16UnormS8Uint:
		case vk::Format::eD24UnormS8Uint:
		case vk::Format::eD32SfloatS8Uint:
			return vk::ImageAspectFlagBits::eDepth | vk::ImageAspectFlagBits::eStencil;
		default: return vk::ImageAspectFlagBits::eColor;
	}
}

// (M7, TEX-DEDUP) Grupo de imagenes que comparten una VkImage. Orden de cerrojos: el del grupo y despues el StateLock de
// un miembro; nunca al reves (PushSharedState se llama sin StateLock propio tomado).
struct Image::Share {
	std::atomic<bool>   busy {false};
	std::atomic<int>    refs {0};
	std::vector<Image*> members; // bajo busy
	uint64_t            bytes = 0;
	void Lock() noexcept {
		for (uint32_t v = 0; busy.exchange(true, std::memory_order_acquire);) // (espera-giro)
			if (EsperaGiro::On()) EsperaGiro::Paso(v); else _mm_pause();
	}
	void Unlock() noexcept { busy.store(false, std::memory_order_release); }
};

// (RT-ALIAS-MEM) Grupo de imagenes (VkImage distintas) ligadas a la misma VkDeviceMemory: la asignacion es la de `host`
// (creada por VMA con su VkImage). Si `host` se destruye antes que los demas, su VkImage se destruye y la asignacion la
// libera el ultimo miembro (vmaFreeMemory). Orden de cerrojos: el del grupo y despues el StateLock; nunca al reves.
struct Image::MemAlias {
	std::atomic<bool>   busy {false};
	std::vector<Image*> members; // bajo busy
	Image*              host       = nullptr; // bajo busy; nullptr: destruido, la memoria es del grupo
	VmaAllocation       allocation = nullptr;
	VmaAllocator        allocator  = nullptr;
	void Lock() noexcept {
		for (uint32_t v = 0; busy.exchange(true, std::memory_order_acquire);) // (espera-giro)
			if (EsperaGiro::On()) EsperaGiro::Paso(v); else _mm_pause();
	}
	void Unlock() noexcept { busy.store(false, std::memory_order_release); }
};

namespace {
thread_local Image*   t_alias_host   = nullptr;
thread_local uint64_t t_alias_offset = 0;
thread_local bool     t_alias_capable = false;
thread_local uint64_t t_alias_for     = 0;
std::atomic<uint64_t> g_ma_ahora_n {0}, g_ma_ahora_bytes {0}, g_ma_unidas {0}, g_ma_rechazadas {0}, g_ma_reinicios {0},
    g_ma_malas {0};
std::mutex                                 g_ma_block_mutex;
std::set<std::pair<uint64_t, uint64_t>>    g_ma_block; // (direccion, tamano) del juego que no vuelven a compartir
} // namespace

void Image::SetMemAliasHost(Image* host, uint64_t offset, bool capable, uint64_t for_address) noexcept {
	t_alias_for     = for_address;
	t_alias_host    = host;
	t_alias_offset  = offset;
	t_alias_capable = capable;
}

void Image::FillMemAliasBacking(const vk::ImageCreateInfo& create, vk::Image image, VmaAllocation allocation) {
	backing.format     = create.format;
	backing.image_type = create.imageType;
	backing.extent     = create.extent;
	backing.layers     = create.arrayLayers;
	backing.mip_levels = create.mipLevels;
	backing.samples    = static_cast<uint32_t>(create.samples);
	backing.usage      = create.usage;
	backing.flags      = create.flags;
	backing.image      = image;
	backing.allocation = allocation;
	backing.sparse     = nullptr;
	backing.state      = {.layout = vk::ImageLayout::eUndefined};
	backing.subresource_states.clear();
}

// Un RT de las arenas con memoria propia que admite alias: VkImage + vmaAllocateMemory(CAN_ALIAS) + vmaBindImageMemory.
// Se libera como cualquier otra (GraphicContext::DeleteImage: vmaDestroyImage). Falla: false, y se crea como siempre.
bool Image::CreateAliasCapable(const vk::ImageCreateInfo& create) {
	if (m_graphics.allocator == nullptr) return false;
	vk::Image img = nullptr;
	if (m_graphics.device.createImage(&create, nullptr, &img) != vk::Result::eSuccess || img == nullptr) return false;
	const VkMemoryRequirements req = static_cast<VkMemoryRequirements>(m_graphics.device.getImageMemoryRequirements(img));
	VmaAllocationCreateInfo    ci {};
	ci.flags                 = VMA_ALLOCATION_CREATE_CAN_ALIAS_BIT;
	ci.requiredFlags         = VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT;
	VmaAllocation allocation = nullptr;
	if (vmaAllocateMemory(m_graphics.allocator, &req, &ci, &allocation, nullptr) != VK_SUCCESS || allocation == nullptr) {
		m_graphics.device.destroyImage(img, nullptr);
		return false;
	}
	if (vmaBindImageMemory(m_graphics.allocator, allocation, static_cast<VkImage>(img)) != VK_SUCCESS) {
		vmaFreeMemory(m_graphics.allocator, allocation);
		m_graphics.device.destroyImage(img, nullptr);
		return false;
	}
	FillMemAliasBacking(create, img, allocation);
	mem_alias_capable = true;
	return true;
}

bool Image::MemAliasGuest() const noexcept {
	return mem_alias.load(std::memory_order_acquire) != nullptr && backing.allocation == nullptr && backing.image != nullptr;
}

bool Image::MemAliasBlocked(uint64_t address, uint64_t size) {
	std::lock_guard lock(g_ma_block_mutex);
	return g_ma_block.contains({address, size});
}

Image::MemAliasStats Image::MemAliasCounters() noexcept {
	MemAliasStats s;
	s.ahora_n     = g_ma_ahora_n.load(std::memory_order_relaxed);
	s.ahora_bytes = g_ma_ahora_bytes.load(std::memory_order_relaxed);
	s.unidas      = g_ma_unidas.load(std::memory_order_relaxed);
	s.rechazadas  = g_ma_rechazadas.load(std::memory_order_relaxed);
	s.reinicios   = g_ma_reinicios.load(std::memory_order_relaxed);
	s.malas       = g_ma_malas.load(std::memory_order_relaxed);
	return s;
}

bool Image::TryJoinMemAlias(Image& host, uint64_t offset, const vk::ImageCreateInfo& create) {
	const auto& hb = host.backing;
	if (&host == this || !host.mem_alias_capable || hb.image == nullptr || hb.allocation == nullptr || hb.sparse != nullptr ||
	    host.share != nullptr || m_graphics.allocator == nullptr) {
		g_ma_rechazadas.fetch_add(1, std::memory_order_relaxed);
		return false;
	}
	VmaAllocationInfo ai {};
	vmaGetAllocationInfo(m_graphics.allocator, hb.allocation, &ai);
	vk::Image img = nullptr;
	if (m_graphics.device.createImage(&create, nullptr, &img) != vk::Result::eSuccess || img == nullptr) {
		g_ma_rechazadas.fetch_add(1, std::memory_order_relaxed);
		return false;
	}
	const vk::MemoryRequirements req   = m_graphics.device.getImageMemoryRequirements(img);
	const uint64_t               align = req.alignment == 0 ? 1 : req.alignment;
	const uint64_t               off   = offset - offset % align;
	if ((req.memoryTypeBits & (1u << ai.memoryType)) == 0 || off + req.size > ai.size ||
	    vmaBindImageMemory2(m_graphics.allocator, hb.allocation, off, static_cast<VkImage>(img), nullptr) != VK_SUCCESS) {
		m_graphics.device.destroyImage(img, nullptr);
		g_ma_rechazadas.fetch_add(1, std::memory_order_relaxed);
		return false;
	}
	MemAlias* g = host.mem_alias.load(std::memory_order_acquire);
	if (g == nullptr) {
		g                  = new MemAlias;
		g->host            = &host;
		g->allocation      = hb.allocation;
		g->allocator       = m_graphics.allocator;
		g->members.push_back(&host);
		host.mem_alias_off  = 0;
		host.mem_alias_size = ai.size;
		host.mem_alias.store(g, std::memory_order_release);
	}
	mem_alias_off  = off;
	mem_alias_size = req.size;
	g->Lock();
	g->members.push_back(this);
	g->Unlock();
	mem_alias.store(g, std::memory_order_release);
	FillMemAliasBacking(create, img, nullptr); // (la memoria es del grupo: ~Image no llama a DeleteImage con ella)
	g_ma_ahora_n.fetch_add(1, std::memory_order_relaxed);
	g_ma_ahora_bytes.fetch_add(req.size, std::memory_order_relaxed);
	g_ma_unidas.fetch_add(1, std::memory_order_relaxed);
	return true;
}

// Antes de cada transicion de un miembro: si otro miembro escribio en memoria que solapa la suya desde su ultimo uso, su
// contenido y su layout ya no valen (Vulkan, aliasing de memoria): se parte de UNDEFINED con dependencia completa
// (todas las etapas, escritura de memoria). Si ademas este uso solo lee, el juego necesitaba ese contenido: se marca mala.
// Una escritura propia deja pisados a los demas miembros que solapan.
void Image::MemAliasBeforeUse(vk::AccessFlags2 destination_access, VulkanImageState* spec_state,
                              std::vector<VulkanImageState>* spec_subresources) {
	MemAlias* g = mem_alias.load(std::memory_order_acquire);
	if (g == nullptr) return;
	constexpr auto writes = vk::AccessFlagBits2::eShaderWrite | vk::AccessFlagBits2::eShaderStorageWrite |
	                        vk::AccessFlagBits2::eColorAttachmentWrite | vk::AccessFlagBits2::eDepthStencilAttachmentWrite |
	                        vk::AccessFlagBits2::eTransferWrite | vk::AccessFlagBits2::eMemoryWrite;
	const bool write  = static_cast<bool>(destination_access & writes);
	const bool pisada = mem_alias_pisada.exchange(false, std::memory_order_acq_rel);
	if (write) {
		const uint64_t lo = mem_alias_off, hi = mem_alias_off + mem_alias_size;
		g->Lock();
		for (Image* m: g->members)
			if (m != this && m->mem_alias_off < hi && lo < m->mem_alias_off + m->mem_alias_size)
				m->mem_alias_pisada.store(true, std::memory_order_release);
		g->Unlock();
	}
	if (!pisada) return;
	g_ma_reinicios.fetch_add(1, std::memory_order_relaxed);
	if (!write && !mem_alias_mala.exchange(true, std::memory_order_acq_rel)) {
		CacheMt::g_image_extra_epoch.fetch_add(1, std::memory_order_release); // (cache-mt: FindImage la libera ahora)
		g_ma_malas.fetch_add(1, std::memory_order_relaxed);
		{
			std::lock_guard lock(g_ma_block_mutex);
			g_ma_block.insert({info.data.address, info.data.size});
		}
		static std::atomic<uint32_t> logged {0};
		if (logged.fetch_add(1, std::memory_order_relaxed) < 32) {
			std::printf("[rt-alias-mem] leida tras pisarla otra imagen del grupo: 0x%llx+0x%llx %ux%u fmt=%d -> se recrea "
			            "con memoria propia y ese rango ya no comparte\n",
			            static_cast<unsigned long long>(info.data.address), static_cast<unsigned long long>(info.data.size),
			            info.extent.width, info.extent.height, static_cast<int>(info.pixel_format));
			std::fflush(stdout);
		}
	}
	const VulkanImageState reset {vk::PipelineStageFlagBits2::eAllCommands, vk::AccessFlagBits2::eMemoryWrite,
	                              vk::ImageLayout::eUndefined, false};
	if (spec_state != nullptr) {
		*spec_state = reset;
		if (spec_subresources != nullptr) spec_subresources->clear();
	} else {
		const StateLock lock(*this);
		backing.state = reset;
		backing.subresource_states.clear();
		MoveImageStateEpoch();
	}
}

bool Image::SharedWithOthers() const noexcept {
	return share != nullptr && share->refs.load(std::memory_order_acquire) > 1;
}

void Image::SetShareSource(Image* source) noexcept {
	t_share_source = source;
}

Image::DedupStats Image::Dedup() noexcept {
	DedupStats d;
	d.ahora_n          = g_dedup_ahora_n.load(std::memory_order_relaxed);
	d.ahora_bytes      = g_dedup_ahora_bytes.load(std::memory_order_relaxed);
	d.unidas           = g_dedup_unidas.load(std::memory_order_relaxed);
	d.unidas_bytes     = g_dedup_unidas_bytes.load(std::memory_order_relaxed);
	d.separadas        = g_dedup_separadas.load(std::memory_order_relaxed);
	d.escrituras_tarde = g_dedup_tarde.load(std::memory_order_relaxed);
	return d;
}

void Image::NoteDedupSeparated() noexcept {
	g_dedup_separadas.fetch_add(1, std::memory_order_relaxed);
}

void Image::NoteLateWrite() noexcept {
	// Escritura en una VkImage compartida que FindImage no separo antes (p. ej. la CPU escribio entre FindImage y la
	// subida): se cuenta, y los demas miembros quedan sucios, asi su siguiente FindImage los separa (copy-on-write) y
	// se vuelven a crear desde su propia RAM. (Bajo m_lock de la cache, como toda subida o copia.)
	Share* g = share;
	if (g == nullptr || g->refs.load(std::memory_order_acquire) < 2) return;
	g_dedup_tarde.fetch_add(1, std::memory_order_relaxed);
	g->Lock();
	for (Image* m: g->members)
		if (m != this) m->InvalidateCpuWrite(m->info.data.address, m->info.data.size);
	g->Unlock();
}

bool Image::TryJoinShare(Image& source, const vk::ImageCreateInfo& create) {
	const auto& b = source.backing;
	if (&source == this || b.image == nullptr || b.allocation == nullptr || b.sparse != nullptr ||
	    b.format != create.format || b.image_type != create.imageType || b.extent != create.extent ||
	    b.layers != create.arrayLayers || b.mip_levels != create.mipLevels ||
	    b.samples != static_cast<uint32_t>(create.samples) || b.usage != create.usage || b.flags != create.flags)
		return false;
	if (source.share == nullptr) {
		auto* g = new Share;
		g->members.push_back(&source);
		g->refs.store(1, std::memory_order_release);
		g->bytes     = info.data.size;
		source.share = g;
	}
	Share* g = source.share;
	g->Lock();
	{
		const StateLock lock(source);
		backing.state              = b.state;
		backing.subresource_states = b.subresource_states;
		transit_group              = source.transit_group;
	}
	backing.format     = b.format;
	backing.image_type = b.image_type;
	backing.extent     = b.extent;
	backing.layers     = b.layers;
	backing.mip_levels = b.mip_levels;
	backing.samples    = b.samples;
	backing.usage      = b.usage;
	backing.flags      = b.flags;
	backing.image      = b.image;
	backing.allocation = b.allocation;
	backing.sparse     = nullptr;
	g->members.push_back(this);
	g->refs.fetch_add(1, std::memory_order_acq_rel);
	g->Unlock();
	share       = g;
	share_fresh = true;
	g_dedup_ahora_n.fetch_add(1, std::memory_order_relaxed);
	g_dedup_ahora_bytes.fetch_add(g->bytes, std::memory_order_relaxed);
	g_dedup_unidas.fetch_add(1, std::memory_order_relaxed);
	g_dedup_unidas_bytes.fetch_add(g->bytes, std::memory_order_relaxed);
	return true;
}

void Image::PushSharedState() {
	Share* g = share;
	if (g == nullptr || g->refs.load(std::memory_order_acquire) < 2) return;
	g->Lock();
	bool moved = false;
	for (Image* m: g->members) {
		if (m == this) continue;
		const StateLock lock(*m);
		m->backing.state              = backing.state;
		m->backing.subresource_states = backing.subresource_states;
		m->transit_group              = transit_group;
		moved                         = true;
	}
	g->Unlock();
	if (moved) MoveImageStateEpoch();
}

namespace {
// (M7) Al salir de una transicion (por cualquier return, ya soltado el StateLock propio): el estado al resto del grupo.
struct SharePush {
	explicit SharePush(Image& i, bool on) noexcept: image(i), active(on && i.share != nullptr) {}
	~SharePush() {
		if (active) image.PushSharedState();
	}
	Image& image;
	bool   active;
	SharePush(const SharePush&)            = delete;
	SharePush& operator=(const SharePush&) = delete;
};
} // namespace

// A speculative translation's image state (speculation-state.h): its own, from the image's when it first used it;
// the open segment notes how it found it.
Spec::ImageEntry* Image::SpeculativeEntry() {
	auto* spec = Spec::Current();
	if (spec == nullptr) return nullptr;
	const auto [found, inserted] = spec->overlay_index.try_emplace(this, spec->overlay.size());
	Spec::ImageEntry* entry      = nullptr;
	if (inserted) {
		// (As a speculation before it not committed yet leaves it: the commit then finds it there.)
		const auto* chain = spec->ChainImage(this, serial);
		entry             = &spec->overlay.emplace_back();
		entry->image      = this;
		entry->serial     = serial;
		if (chain != nullptr) {
			entry->state        = chain->state;
			entry->subresources = chain->subresources;
			entry->group        = chain->group;
		} else {
			const StateLock lock(*this);
			entry->state        = backing.state;
			entry->subresources = backing.subresource_states;
			entry->group        = transit_group;
		}
	} else {
		entry = &spec->overlay[found->second];
	}
	if (TejPre::t_log != nullptr) TejPre::Note(this, entry->state, entry->subresources, entry->group, inserted); // (tej-cose B2)
	if (!entry->used) {
		entry->used               = true;
		entry->found              = entry->state;
		entry->found_subresources = entry->subresources;
		entry->found_group        = entry->group;
		spec->used.push_back(found->second);
	}
	return entry;
}

const Image::Barriers& Image::GetBarriers(vk::ImageLayout                      destination_layout,
                                   vk::AccessFlags2                     destination_access,
                                   vk::PipelineStageFlags2              destination_stage,
                                   std::optional<ImageSubresourceRange> range) {
	auto* const entry = SpeculativeEntry();
	const SharePush share_push(*this, entry == nullptr); // (M7) declarado antes del StateLock: corre despues de soltarlo
	if (mem_alias.load(std::memory_order_relaxed) != nullptr) // (RT-ALIAS-MEM)
		MemAliasBeforeUse(destination_access, entry != nullptr ? &entry->state : nullptr,
		                  entry != nullptr ? &entry->subresources : nullptr);
	if (range && info.IsVolume()) {
		range->base_layer  = 0;
		range->layer_count = 1;
	}
	const bool partial =
	    range && (range->base_level != 0 || range->level_count != info.resources.levels ||
	              range->base_layer != 0 || range->layer_count != info.resources.layers);

	// Reused per thread (each caller records the barriers before the next transition): a vector
	// per transition was one of the render thread's most frequent allocations.
	thread_local Barriers barriers;
	barriers.clear();
	// Guest draws and dispatches repeating a shader write in the same layout and access are ordered by the
	// guest's own barriers (partial flushes and cache events record full barriers, EmitGlobalBarrier), as on
	// the console, where nothing else orders the storage writes of consecutive draws: no barrier between them
	// (each was also a render pass break: ~800 per frame in the deferred decal pass). A repeated write after
	// any other access (an upload, a copy, the emulator's own compute) keeps its barrier.
	const bool     guest        = g_transit_group != 0;
	constexpr auto write_access = vk::AccessFlagBits2::eTransferWrite | vk::AccessFlagBits2::eShaderWrite |
	                              vk::AccessFlagBits2::eMemoryWrite;
	// (velas-amd) KYTY_DRAW_READ_AFTER_WRITE: a draw that reads the image it writes keeps the barrier after the last
	// draw's write. The game puts no barrier between its decals: on the console the pixels of consecutive draws run
	// nearly in order, on a PC GPU together, and without the pixel interlock a decal reads the G-buffer from before the
	// last one's write and writes it back over it (its pixels lost in 2x2 blocks: the candles' wax flickers).
	const bool     raw          = g_draw_read_after_write &&
	                              kyty_local_draw_read_after_write.load(std::memory_order_relaxed) != 0;
	// (p7b, C2: local/p7-compat.h) A transition is dropped only where it is redundant: the same layout and access, the
	// destination stages covered by the last barrier's (StageUncovered otherwise), and a repeated write in one transit
	// group (the dedupe) only while no writing command was recorded on this thread since this image's last transition,
	// for a whole-image state that is not a speculation's (DedupeUnproven otherwise). Counted in any mode but
	// KYTY_P7=0; with KYTY_P7_C2 the barrier is recorded. `is_final`: the caller takes a false as the answer (the fast path
	// asks again under the lock: counted there).
	const bool     precise      = P7::PreciseBarriers();
	// (mt PROHIBIDO GRABAR) La decision, pura (barrierDecision.h); aqui solo se cuenta con lo que devuelve. El contexto se
	// lee en cada llamada (transit_writes bajo el cerrojo en la final, como antes).
	const auto     in_place     = [&](const VulkanImageState& state, uint64_t group, bool is_final) {
		const BarrierDecision::Ctx ctx {guest, g_transit_group, raw, DedupeTransitGroups(), precise, entry != nullptr,
		                                partial, transit_writes};
		const auto r = BarrierDecision::EvalInPlace(state, group, destination_layout, destination_access, destination_stage,
		                                            write_access, ctx, StagesCover, RecordedWritesNow);
		// (Counted once: where the answer is true, or final.)
		if (r.evaluated && (r.in || is_final) && P7::Tracking()) {
			if (r.by_dedupe) P7::Add(P7::DedupeDrops);
			if (r.uncovered) P7::Add(P7::StageUncovered);
			if (r.unproven) P7::Add(P7::DedupeUnproven);
			if (!r.in) P7::Add(P7::PreciseAdded);
		}
		return r.in;
	};
	// An image already in the layout and access as a whole (a table draw's textures, every draw): nothing changes, so
	// neither the state lock nor the state epoch, which moving made every table draw after it check and transit its
	// images again. The barrier state's writer is this thread (the presentation's own transitions run under the
	// renderer's lock); a speculation's thread only reads it, under the lock.
	if (entry == nullptr && !partial && backing.subresource_states.empty() && in_place(backing.state, transit_group, false))
		return barriers;
	// The same for a part of it (a view's levels or layers: textures streamed in from their small levels, sampled from
	// a base level above 0), read only: the image, as a whole or in each subresource of the part, already in the layout
	// with that access, as is its whole-image state. Before, such a transition took the lock, moved the state epoch
	// (every table draw after it checked and transited its images again) and split a uniform image into subresource
	// states for good, which every later transition of it walked.
	if (entry == nullptr && partial && !static_cast<bool>(destination_access & write_access) &&
	    BarrierDecision::PartialReadInPlace(backing.state, backing.subresource_states, info.resources.layers,
	                                        range->base_level, range->level_count, range->base_layer, range->layer_count,
	                                        destination_layout, destination_access, destination_stage, precise, StagesCover))
		return barriers;
	std::optional<StateLock> lock;
	if (entry == nullptr) {
		lock.emplace(*this);
		MoveImageStateEpoch();
	}
	auto&      state                  = entry != nullptr ? entry->state : backing.state;
	auto&      subresource_states     = entry != nullptr ? entry->subresources : backing.subresource_states;
	auto&      group                  = entry != nullptr ? entry->group : transit_group;
	const bool has_subresource_states = !subresource_states.empty();
	if (partial || has_subresource_states) {
		if (!has_subresource_states) {
			subresource_states.resize(info.resources.levels * info.resources.layers, state);
		}

		const uint32_t base_level  = partial ? range->base_level : 0;
		const uint32_t level_count = partial ? range->level_count : info.resources.levels;
		const uint32_t base_layer  = partial ? range->base_layer : 0;
		const uint32_t layer_count = partial ? range->layer_count : info.resources.layers;
		for (uint32_t level = base_level; level < base_level + level_count; level++) {
			for (uint32_t layer = base_layer; layer < base_layer + layer_count; layer++) {
				const auto index = level * info.resources.layers + layer;
				EXIT_IF(index >= subresource_states.size());
				auto& subresource_state = subresource_states[index];

				const bool repeated_write =
				    static_cast<bool>(subresource_state.access_mask & write_access) &&
				    !(guest && subresource_state.guest && !raw);
				// (p7b, C2: the destination stages covered, as in_place's.)
				bool uncovered = false;
				if (subresource_state.layout == destination_layout && subresource_state.access_mask == destination_access &&
				    !repeated_write && !StagesCover(subresource_state.pl_stage, destination_stage)) {
					if (P7::Tracking()) P7::Add(P7::StageUncovered);
					if (precise) {
						uncovered = true;
						P7::Add(P7::PreciseAdded);
					}
				}
				if (subresource_state.layout != destination_layout ||
				    subresource_state.access_mask != destination_access || repeated_write || uncovered) {
					vk::ImageMemoryBarrier2 barrier {};
					barrier.srcStageMask                    = subresource_state.pl_stage;
					barrier.srcAccessMask                   = subresource_state.access_mask;
					barrier.dstStageMask                    = destination_stage;
					barrier.dstAccessMask                   = destination_access;
					barrier.oldLayout                       = subresource_state.layout;
					barrier.newLayout                       = destination_layout;
					barrier.srcQueueFamilyIndex             = VK_QUEUE_FAMILY_IGNORED;
					barrier.dstQueueFamilyIndex             = VK_QUEUE_FAMILY_IGNORED;
					barrier.image                           = backing.image;
					barrier.subresourceRange.aspectMask     = FullAspectMask(backing.format);
					barrier.subresourceRange.baseMipLevel   = level;
					barrier.subresourceRange.levelCount     = 1;
					barrier.subresourceRange.baseArrayLayer = layer;
					barrier.subresourceRange.layerCount     = 1;
					barriers.push_back(barrier);
					subresource_state = {destination_stage, destination_access, destination_layout, guest};
				}
			}
		}

		if (!partial) {
			subresource_states.clear();
		}
	} else {
		if (in_place(state, group, true)) return barriers;

		vk::ImageMemoryBarrier2 barrier {};
		barrier.srcStageMask                    = state.pl_stage;
		barrier.srcAccessMask                   = state.access_mask;
		barrier.dstStageMask                    = destination_stage;
		barrier.dstAccessMask                   = destination_access;
		barrier.oldLayout                       = state.layout;
		barrier.newLayout                       = destination_layout;
		barrier.srcQueueFamilyIndex             = VK_QUEUE_FAMILY_IGNORED;
		barrier.dstQueueFamilyIndex             = VK_QUEUE_FAMILY_IGNORED;
		barrier.image                           = backing.image;
		barrier.subresourceRange.aspectMask     = FullAspectMask(backing.format);
		barrier.subresourceRange.baseMipLevel   = 0;
		barrier.subresourceRange.levelCount     = VK_REMAINING_MIP_LEVELS;
		barrier.subresourceRange.baseArrayLayer = 0;
		barrier.subresourceRange.layerCount     = VK_REMAINING_ARRAY_LAYERS;
		barriers.push_back(barrier);
	}

	state = {destination_stage, destination_access, destination_layout, guest};
	group = g_transit_group;
	if (entry == nullptr) transit_writes = RecordedWritesNow(); // (p7b, C2)
	// (velas-amd) Counted; the first ones and then every power of two printed.
	if (raw && !barriers.empty()) {
		const auto n = g_read_after_write_barriers.fetch_add(1, std::memory_order_relaxed) + 1;
		if ((n & (n - 1)) == 0) {
			std::printf("[velas-amd] decal read-after-write barriers: %llu (KYTY_DRAW_READ_AFTER_WRITE: a draw that "
			            "reads the image it writes waits for the last draw's write; =0 as before)\n",
			            static_cast<unsigned long long>(n));
			std::fflush(stdout);
		}
	}
	return barriers;
}

void Image::SetDrawReadAfterWrite(bool on) {
	g_draw_read_after_write = on;
}

const VulkanImageState& Image::CurrentState() const {
	if (const auto* spec = Spec::Current()) {
		if (const auto found = spec->overlay_index.find(this); found != spec->overlay_index.end())
			return spec->overlay[found->second].state;
		if (const auto* chain = spec->ChainImage(this, serial)) return chain->state;
	}
	return backing.state;
}

void Image::RestoreState(const VulkanImageState& state, const std::vector<VulkanImageState>& subresources,
                         vk::CommandBuffer command_buffer) {
	if (Mt::Prohibido::Necesita(Mt::Prohibido::Punto::Barrera)) return; // (mt PROHIBIDO GRABAR, §24)
	const SharePush       share_push(*this, true); // (M7) tras soltar el StateLock
	const StateLock       lock(*this);
	MoveImageStateEpoch();
	thread_local Barriers barriers;
	barriers.clear();
	const auto add = [&](const VulkanImageState& from, const VulkanImageState& to, uint32_t level, uint32_t levels,
	                     uint32_t layer, uint32_t layers) {
		if (from.layout == to.layout && from.access_mask == to.access_mask && from.pl_stage == to.pl_stage) return;
		vk::ImageMemoryBarrier2 barrier {};
		barrier.srcStageMask        = from.pl_stage;
		barrier.srcAccessMask       = from.access_mask;
		barrier.dstStageMask        = to.pl_stage;
		barrier.dstAccessMask       = to.access_mask;
		barrier.oldLayout           = from.layout;
		barrier.newLayout           = to.layout;
		barrier.srcQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED;
		barrier.dstQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED;
		barrier.image               = backing.image;
		barrier.subresourceRange    = {FullAspectMask(backing.format), level, levels, layer, layers};
		barriers.push_back(barrier);
	};
	if (backing.subresource_states.empty() && subresources.empty()) {
		add(backing.state, state, 0, VK_REMAINING_MIP_LEVELS, 0, VK_REMAINING_ARRAY_LAYERS);
	} else {
		const uint32_t layers = info.resources.layers;
		const uint32_t count  = info.resources.levels * layers;
		EXIT_IF((!backing.subresource_states.empty() && backing.subresource_states.size() != count) ||
		        (!subresources.empty() && subresources.size() != count));
		for (uint32_t index = 0; index < count; ++index)
			add(backing.subresource_states.empty() ? backing.state : backing.subresource_states[index],
			    subresources.empty() ? state : subresources[index], index / layers, 1, index % layers, 1);
	}
	backing.state              = state;
	backing.subresource_states = subresources;
	if (barriers.empty()) return;
	m_scheduler.EndRendering();
	vk::DependencyInfo dependency {};
	dependency.imageMemoryBarrierCount = static_cast<uint32_t>(barriers.size());
	dependency.pImageMemoryBarriers    = barriers.data();
	command_buffer.pipelineBarrier2(dependency);
}

uint64_t ImageStateEpoch() noexcept {
	return g_image_state_epoch.load(std::memory_order_acquire);
}

void MoveImageStateEpoch() noexcept {
	++t_images_moves; // [MT-WEAVE] (ThreadImagesMoves)
	g_image_state_epoch.fetch_add(1, std::memory_order_acq_rel);
}

void BeginTransitGroup() noexcept {
	// Groups are only compared for equality: each thread takes a block of numbers at a time (an atomic add per group
	// was 0.6% of the render thread).
	constexpr uint64_t    Block = uint64_t {1} << 20u;
	thread_local uint64_t next = 0, end = 0;
	if (next == end) {
		next = g_transit_group_next.fetch_add(Block, std::memory_order_relaxed);
		end  = next + Block;
	}
	g_transit_group = next++;
}

void EndTransitGroup() noexcept {
	g_transit_group = 0;
}

namespace {
// (mt PROHIBIDO GRABAR) Las etapas destino y los accesos de lectura de Transit, compartidos con TransitProhibida.
[[nodiscard]] vk::PipelineStageFlags2 TransitStage(vk::AccessFlags2 destination_access) noexcept {
	const auto transfer_access =
	    vk::AccessFlagBits2::eTransferRead | vk::AccessFlagBits2::eTransferWrite;
	vk::PipelineStageFlags2 destination_stage {};
	if (static_cast<bool>(destination_access & transfer_access)) {
		destination_stage |= vk::PipelineStageFlagBits2::eTransfer;
	}
	if (!destination_access ||
	    static_cast<bool>(destination_access & ~vk::AccessFlags2 {transfer_access})) {
		destination_stage |=
		    vk::PipelineStageFlagBits2::eAllGraphics | vk::PipelineStageFlagBits2::eComputeShader;
	}
	return destination_stage;
}
constexpr vk::AccessFlags2 kTransitReads = vk::AccessFlagBits2::eShaderRead | vk::AccessFlagBits2::eShaderSampledRead |
                                         vk::AccessFlagBits2::eShaderStorageRead | vk::AccessFlagBits2::eColorAttachmentRead |
                                         vk::AccessFlagBits2::eDepthStencilAttachmentRead | vk::AccessFlagBits2::eTransferRead |
                                         vk::AccessFlagBits2::eMemoryRead | vk::AccessFlagBits2::eInputAttachmentRead;
} // namespace

bool Image::ConsultaBarrera(vk::ImageLayout destination_layout, vk::AccessFlags2 destination_access,
                            vk::PipelineStageFlags2 destination_stage, std::optional<ImageSubresourceRange> range) const {
	if (Spec::Current() != nullptr) return true;                                // GetBarriers: SpeculativeEntry (efectos)
	if (mem_alias.load(std::memory_order_relaxed) != nullptr) return true;     // GetBarriers: MemAliasBeforeUse (graba)
	// Lo mismo que GetBarriers lee, con las mismas expresiones (tests/BarreraPuraCheck.py las compara).
	if (range && info.IsVolume()) {
		range->base_layer  = 0;
		range->layer_count = 1;
	}
	const bool partial =
	    range && (range->base_level != 0 || range->level_count != info.resources.levels ||
	              range->base_layer != 0 || range->layer_count != info.resources.layers);
	const bool     guest        = g_transit_group != 0;
	constexpr auto write_access = vk::AccessFlagBits2::eTransferWrite | vk::AccessFlagBits2::eShaderWrite |
	                              vk::AccessFlagBits2::eMemoryWrite;
	const bool     raw          = g_draw_read_after_write &&
	                              kyty_local_draw_read_after_write.load(std::memory_order_relaxed) != 0;
	const bool     precise      = P7::PreciseBarriers();
	const BarrierDecision::Ctx ctx {guest, g_transit_group, raw, DedupeTransitGroups(), precise, false, partial,
	                                transit_writes};
	return BarrierDecision::NeedsBarrier(backing.state, backing.subresource_states, transit_group, info.resources.layers,
	                                     partial ? range->base_level : 0, partial ? range->level_count : 0,
	                                     partial ? range->base_layer : 0, partial ? range->layer_count : 0,
	                                     destination_layout, destination_access, destination_stage, write_access, ctx,
	                                     StagesCover, RecordedWritesNow);
}

bool Image::ConsultaLimpieza(vk::AccessFlags2 destination_access) const {
	// La condicion de Transit (P7 C7) con SpeculativeEntry() == nullptr leido sin efectos.
	return backing.state.layout == vk::ImageLayout::eUndefined && backing.subresource_states.empty() &&
	       backing.image != nullptr && static_cast<bool>(destination_access & kTransitReads) && Spec::Current() == nullptr &&
	       P7::ClearNewImages();
}

bool Image::TransitProhibida(vk::ImageLayout destination_layout, vk::AccessFlags2 destination_access,
                             const std::optional<ImageSubresourceRange>& range) const {
	if (ConsultaLimpieza(destination_access)) return Mt::Prohibido::Necesita(Mt::Prohibido::Punto::Limpieza);
	if (ConsultaBarrera(destination_layout, destination_access, TransitStage(destination_access), range))
		return Mt::Prohibido::Necesita(Mt::Prohibido::Punto::Barrera);
	return false;
}

void Image::Transit(vk::ImageLayout destination_layout, vk::AccessFlags2 destination_access,
                    std::optional<ImageSubresourceRange> range, vk::CommandBuffer command_buffer) {
	// (mt §24) Con el modo activo (prevalidacion) Transit solo PREGUNTA y sale sin efectos, haga falta barrera o no: los
	// efectos sin comando (P7, LaneSync::Note, LiveTrace, Envio1, PushSharedState/M7 de GetBarriers) los hace la
	// materializacion real, con el modo apagado.
	if (Mt::Prohibido::Activo()) {
		(void)TransitProhibida(destination_layout, destination_access, range);
		return;
	}
	Envio1::Scope  envio1_layout(Envio1::TexLayout); // (envio1: a transition that records a barrier)
	constexpr auto writes = vk::AccessFlagBits2::eShaderWrite | vk::AccessFlagBits2::eShaderStorageWrite |
	                        vk::AccessFlagBits2::eColorAttachmentWrite |
	                        vk::AccessFlagBits2::eDepthStencilAttachmentWrite |
	                        vk::AccessFlagBits2::eTransferWrite | vk::AccessFlagBits2::eMemoryWrite;
	if (LiveTrace::WriteTicks()) {
		LiveTrace::Event(LiveTrace::ImageUse, info.data.address,
		                 (info.data.size & 0xffffffffu) |
		                     (static_cast<bool>(destination_access & writes) ? uint64_t {1} << 63u : 0) |
		                     static_cast<uint64_t>(destination_layout) << 32u);
	}
	const vk::PipelineStageFlags2 destination_stage = TransitStage(destination_access);
	// (p7, C7: local/p7-compat.h) The first use of a new image (fresh or from the pool: undefined contents) that may read
	// it: counted in any mode; with KYTY_P7_C7 the image is cleared to 0 first (AMD's DCC metadata undefined otherwise).
	constexpr auto reads = kTransitReads;
	if (backing.state.layout == vk::ImageLayout::eUndefined && backing.subresource_states.empty() &&
	    backing.image != nullptr && static_cast<bool>(destination_access & reads) && SpeculativeEntry() == nullptr) {
		P7::Add(P7::UndefinedReads);
		if (P7::ClearNewImages()) P7::Add(ClearUndefined(command_buffer) ? P7::ImagesCleared : P7::UndefinedSkipped);
	}
	const auto& barriers =
	    GetBarriers(destination_layout, destination_access, destination_stage, range);
	// KYTY_ASYNC_COMPUTE: a layout transition is a write of the image too (the other lane must be done with it).
	LaneSync::Note(lane_marks, static_cast<bool>(destination_access & writes) || !barriers.empty());
	if (barriers.empty()) {
		envio1_layout.Drop();
		return;
	}
	m_scheduler.EndRendering();
	vk::DependencyInfo dependency {};
	dependency.imageMemoryBarrierCount = static_cast<uint32_t>(barriers.size());
	dependency.pImageMemoryBarriers    = barriers.data();
	command_buffer.pipelineBarrier2(dependency);
}

// (p7, C7) The whole image cleared to 0 (color) or depth 0 / stencil 0, leaving it in TRANSFER_DST_OPTIMAL (its state
// says so: the caller's transition goes on from there). False when it cannot be cleared that way (no transfer
// destination use, a block-compatible view format).
bool Image::ClearUndefined(vk::CommandBuffer command_buffer) {
	if (Mt::Prohibido::Necesita(Mt::Prohibido::Punto::Limpieza)) return false; // (mt PROHIBIDO GRABAR, §24)
	if (!(backing.usage & vk::ImageUsageFlagBits::eTransferDst) ||
	    static_cast<bool>(backing.flags & vk::ImageCreateFlagBits::eBlockTexelViewCompatible) || info.IsBlock())
		return false;
	const auto aspect = FullAspectMask(backing.format);
	const bool color  = aspect == vk::ImageAspectFlagBits::eColor;
	if (!color && !(backing.usage & vk::ImageUsageFlagBits::eDepthStencilAttachment)) return false;
	const auto& to_transfer = GetBarriers(vk::ImageLayout::eTransferDstOptimal, vk::AccessFlagBits2::eTransferWrite,
	                                      vk::PipelineStageFlagBits2::eTransfer, {});
	m_scheduler.EndRendering();
	if (!to_transfer.empty()) {
		vk::DependencyInfo dependency {};
		dependency.imageMemoryBarrierCount = static_cast<uint32_t>(to_transfer.size());
		dependency.pImageMemoryBarriers    = to_transfer.data();
		command_buffer.pipelineBarrier2(dependency);
	}
	const vk::ImageSubresourceRange whole {aspect, 0, VK_REMAINING_MIP_LEVELS, 0, VK_REMAINING_ARRAY_LAYERS};
	if (color) {
		const vk::ClearColorValue zero {};
		command_buffer.clearColorImage(backing.image, vk::ImageLayout::eTransferDstOptimal, &zero, 1, &whole);
	} else {
		const vk::ClearDepthStencilValue zero {0.0f, 0};
		command_buffer.clearDepthStencilImage(backing.image, vk::ImageLayout::eTransferDstOptimal, &zero, 1, &whole);
	}
	return true;
}

void Image::Upload(std::span<const vk::BufferImageCopy> copies, vk::Buffer buffer, uint64_t offset,
                   uint64_t size) {
	if (Mt::Prohibido::Necesita(Mt::Prohibido::Punto::Subida)) return; // (mt PROHIBIDO GRABAR, §24)
	NoteLateWrite(); // (M7, TEX-DEDUP)
	const Envio1::Scope envio1_dirty(Envio1::Dirty); // (envio1: a texture's dirty data)
	EXIT_IF(copies.empty() || buffer == nullptr || size == 0);
	m_scheduler.EndRendering();
	vk::BufferMemoryBarrier2 buffer_barrier {};
	buffer_barrier.srcStageMask        = vk::PipelineStageFlagBits2::eAllCommands;
	buffer_barrier.srcAccessMask       = vk::AccessFlagBits2::eMemoryWrite;
	buffer_barrier.dstStageMask        = vk::PipelineStageFlagBits2::eTransfer;
	buffer_barrier.dstAccessMask       = vk::AccessFlagBits2::eTransferRead;
	buffer_barrier.srcQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED;
	buffer_barrier.dstQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED;
	buffer_barrier.buffer              = buffer;
	buffer_barrier.offset              = offset;
	buffer_barrier.size                = size;
	const auto& image_barriers =
	    GetBarriers(vk::ImageLayout::eTransferDstOptimal, vk::AccessFlagBits2::eTransferWrite,
	                vk::PipelineStageFlagBits2::eCopy, {});
	vk::DependencyInfo dependency {};
	dependency.dependencyFlags          = vk::DependencyFlagBits::eByRegion;
	dependency.bufferMemoryBarrierCount = 1;
	dependency.pBufferMemoryBarriers    = &buffer_barrier;
	dependency.imageMemoryBarrierCount  = static_cast<uint32_t>(image_barriers.size());
	dependency.pImageMemoryBarriers     = image_barriers.data();
	auto command                        = m_scheduler.Current().Handle();
	command.pipelineBarrier2(dependency);
	command.copyBufferToImage(buffer, backing.image, vk::ImageLayout::eTransferDstOptimal,
	                          static_cast<uint32_t>(copies.size()), copies.data());
	buffer_barrier.srcStageMask  = vk::PipelineStageFlagBits2::eTransfer;
	buffer_barrier.srcAccessMask = vk::AccessFlagBits2::eTransferRead;
	buffer_barrier.dstStageMask  = vk::PipelineStageFlagBits2::eAllCommands;
	buffer_barrier.dstAccessMask =
	    vk::AccessFlagBits2::eMemoryRead | vk::AccessFlagBits2::eMemoryWrite;
	dependency.imageMemoryBarrierCount = 0;
	dependency.pImageMemoryBarriers    = nullptr;
	command.pipelineBarrier2(dependency);
	Transit(vk::ImageLayout::eGeneral,
	        vk::AccessFlagBits2::eShaderRead | vk::AccessFlagBits2::eTransferRead, {}, command);
}

void Image::Download(std::span<const vk::BufferImageCopy> copies, vk::Buffer buffer,
                     uint64_t offset, uint64_t size) {
	if (Mt::Prohibido::Necesita(Mt::Prohibido::Punto::Copia)) return; // (mt PROHIBIDO GRABAR, §24)
	EXIT_IF(copies.empty() || buffer == nullptr || size == 0);
	m_scheduler.EndRendering();
	vk::BufferMemoryBarrier2 buffer_barrier {};
	buffer_barrier.srcStageMask = vk::PipelineStageFlagBits2::eAllCommands;
	buffer_barrier.srcAccessMask =
	    vk::AccessFlagBits2::eMemoryRead | vk::AccessFlagBits2::eMemoryWrite;
	buffer_barrier.dstStageMask        = vk::PipelineStageFlagBits2::eCopy;
	buffer_barrier.dstAccessMask       = vk::AccessFlagBits2::eTransferWrite;
	buffer_barrier.srcQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED;
	buffer_barrier.dstQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED;
	buffer_barrier.buffer              = buffer;
	buffer_barrier.offset              = offset;
	buffer_barrier.size                = size;
	const auto& image_barriers =
	    GetBarriers(vk::ImageLayout::eTransferSrcOptimal, vk::AccessFlagBits2::eTransferRead,
	                vk::PipelineStageFlagBits2::eCopy, {});
	vk::DependencyInfo dependency {};
	dependency.dependencyFlags          = vk::DependencyFlagBits::eByRegion;
	dependency.bufferMemoryBarrierCount = 1;
	dependency.pBufferMemoryBarriers    = &buffer_barrier;
	dependency.imageMemoryBarrierCount  = static_cast<uint32_t>(image_barriers.size());
	dependency.pImageMemoryBarriers     = image_barriers.data();
	auto command                        = m_scheduler.Current().Handle();
	command.pipelineBarrier2(dependency);
	command.copyImageToBuffer(backing.image, vk::ImageLayout::eTransferSrcOptimal, buffer,
	                          static_cast<uint32_t>(copies.size()), copies.data());
	buffer_barrier.srcStageMask  = vk::PipelineStageFlagBits2::eCopy;
	buffer_barrier.srcAccessMask = vk::AccessFlagBits2::eTransferWrite;
	buffer_barrier.dstStageMask  = vk::PipelineStageFlagBits2::eAllCommands;
	buffer_barrier.dstAccessMask =
	    vk::AccessFlagBits2::eMemoryRead | vk::AccessFlagBits2::eMemoryWrite;
	dependency.imageMemoryBarrierCount = 0;
	dependency.pImageMemoryBarriers    = nullptr;
	command.pipelineBarrier2(dependency);
}

std::pair<uint32_t, uint32_t> Image::SanitizeCopyLayers(const Image& source,
                                                        const Image& destination, uint32_t depth) {
	const auto source_type        = source.backing.image_type;
	const auto destination_type   = destination.backing.image_type;
	uint32_t   source_layers      = source.backing.layers;
	uint32_t   destination_layers = destination.backing.layers;
	if (source_type == vk::ImageType::e3D) {
		source_layers = 1;
	}
	if (destination_type == vk::ImageType::e3D) {
		destination_layers = 1;
	}
	if (source_type == destination_type) {
		source_layers = destination_layers = std::min(source_layers, destination_layers);
	} else if (source_type == vk::ImageType::e2D && destination_type == vk::ImageType::e3D) {
		source_layers = depth;
	} else if (source_type == vk::ImageType::e3D && destination_type == vk::ImageType::e2D) {
		destination_layers = depth;
	}
	return {source_layers, destination_layers};
}

void Image::CopyImage(Image& source) {
	if (Mt::Prohibido::Necesita(Mt::Prohibido::Punto::Copia)) return; // (mt PROHIBIDO GRABAR, §24)
	NoteLateWrite(); // (M7, TEX-DEDUP)
	EXIT_IF(source.backing.samples != backing.samples);
	m_scheduler.EndRendering();
	const uint32_t levels     = std::min(source.backing.mip_levels, backing.mip_levels);
	const uint32_t base_depth = backing.image_type == vk::ImageType::e3D
	                                ? backing.extent.depth
	                                : source.backing.extent.depth;
	const auto     source_aspect =
	    FullAspectMask(source.backing.format) & ~vk::ImageAspectFlagBits::eStencil;
	const auto destination_aspect =
	    FullAspectMask(backing.format) & ~vk::ImageAspectFlagBits::eStencil;
	std::vector<vk::ImageCopy> copies;
	copies.reserve(levels);
	for (uint32_t level = 0; level < levels; level++) {
		const auto width  = std::max(source.backing.extent.width >> level, 1u);
		const auto height = std::max(source.backing.extent.height >> level, 1u);
		const auto depth  = std::max(base_depth >> level, 1u);
		const auto [source_layers, destination_layers] = SanitizeCopyLayers(source, *this, depth);
		vk::ImageCopy copy {};
		copy.srcSubresource = {source_aspect, level, 0, 1};
		copy.dstSubresource = {destination_aspect, level, 0, 1};
		if (source.backing.image_type == backing.image_type) {
			if (source.backing.image_type == vk::ImageType::e3D) {
				copy.extent = {width, height, depth};
			} else {
				copy.srcSubresource.layerCount = std::min(source_layers, destination_layers);
				copy.dstSubresource.layerCount = copy.srcSubresource.layerCount;
				copy.extent                    = {width, height, 1};
			}
		} else if (source.backing.image_type == vk::ImageType::e2D) {
			copy.srcSubresource.layerCount = source_layers;
			copy.extent                    = {width, height, source_layers};
		} else {
			copy.dstSubresource.layerCount = destination_layers;
			copy.extent                    = {width, height, destination_layers};
		}
		copies.push_back(copy);
	}
	if (copies.empty()) {
		return;
	}
	auto command = m_scheduler.Current().Handle();
	source.Transit(vk::ImageLayout::eTransferSrcOptimal, vk::AccessFlagBits2::eTransferRead, {},
	               command);
	Transit(vk::ImageLayout::eTransferDstOptimal, vk::AccessFlagBits2::eTransferWrite, {}, command);
	command.copyImage(source.backing.image, vk::ImageLayout::eTransferSrcOptimal, backing.image,
	                  vk::ImageLayout::eTransferDstOptimal, static_cast<uint32_t>(copies.size()),
	                  copies.data());
	Transit(vk::ImageLayout::eGeneral,
	        vk::AccessFlagBits2::eShaderRead | vk::AccessFlagBits2::eTransferRead, {}, command);
}

void Image::Resolve(Image& source, const ImageSubresourceRange& source_range,
                    const ImageSubresourceRange& destination_range) {
	if (Mt::Prohibido::Necesita(Mt::Prohibido::Punto::Copia)) return; // (mt PROHIBIDO GRABAR, §24)
	NoteLateWrite(); // (M7, TEX-DEDUP)
	EXIT_IF(backing.samples != 1 || source.backing.image_type != vk::ImageType::e2D ||
	        backing.image_type != vk::ImageType::e2D || source_range.level_count != 1 ||
	        destination_range.level_count != 1 ||
	        source_range.base_level >= source.backing.mip_levels ||
	        destination_range.base_level >= backing.mip_levels ||
	        source_range.base_layer >= source.backing.layers ||
	        destination_range.base_layer >= backing.layers);
	const auto layers       = std::min({source_range.layer_count, destination_range.layer_count,
	                                    source.backing.layers - source_range.base_layer,
	                                    backing.layers - destination_range.base_layer});
	const auto source_width = std::max(source.backing.extent.width >> source_range.base_level, 1u);
	const auto source_height =
	    std::max(source.backing.extent.height >> source_range.base_level, 1u);
	const auto destination_width =
	    std::max(backing.extent.width >> destination_range.base_level, 1u);
	const auto destination_height =
	    std::max(backing.extent.height >> destination_range.base_level, 1u);
	const bool copy = source.backing.samples == 1;
	EXIT_IF(layers == 0 || info.extent.width > source_width || info.extent.height > source_height ||
	        info.extent.width > destination_width || info.extent.height > destination_height ||
	        (copy ? !ImageViewOps::FormatsCompatible(source.backing.format, backing.format)
	              : source.backing.format != backing.format));
	auto resolved_source_range             = source_range;
	auto resolved_destination_range        = destination_range;
	resolved_source_range.layer_count      = layers;
	resolved_destination_range.layer_count = layers;
	const vk::Extent3D resolve_extent {info.extent.width, info.extent.height, 1};

	m_scheduler.EndRendering();
	auto command = m_scheduler.Current().Handle();
	source.Transit(vk::ImageLayout::eTransferSrcOptimal, vk::AccessFlagBits2::eTransferRead,
	               resolved_source_range, command);
	Transit(vk::ImageLayout::eTransferDstOptimal, vk::AccessFlagBits2::eTransferWrite,
	        resolved_destination_range, command);
	if (copy) {
		vk::ImageCopy region {};
		region.srcSubresource = {vk::ImageAspectFlagBits::eColor, resolved_source_range.base_level,
		                         resolved_source_range.base_layer, layers};
		region.dstSubresource = {vk::ImageAspectFlagBits::eColor,
		                         resolved_destination_range.base_level,
		                         resolved_destination_range.base_layer, layers};
		region.extent         = resolve_extent;
		command.copyImage(source.backing.image, vk::ImageLayout::eTransferSrcOptimal, backing.image,
		                  vk::ImageLayout::eTransferDstOptimal, region);
	} else {
		vk::ImageResolve region {};
		region.srcSubresource = {vk::ImageAspectFlagBits::eColor, resolved_source_range.base_level,
		                         resolved_source_range.base_layer, layers};
		region.dstSubresource = {vk::ImageAspectFlagBits::eColor,
		                         resolved_destination_range.base_level,
		                         resolved_destination_range.base_layer, layers};
		region.extent         = resolve_extent;
		command.resolveImage(source.backing.image, vk::ImageLayout::eTransferSrcOptimal,
		                     backing.image, vk::ImageLayout::eTransferDstOptimal, region);
	}
}

uint32_t Image::CopyRows(uint64_t row_size, uint32_t rows, uint64_t capacity) noexcept {
	if (row_size == 0 || rows == 0 || row_size > capacity) {
		return 0;
	}
	return static_cast<uint32_t>(std::min<uint64_t>(rows, capacity / row_size));
}

void Image::CopyImageWithBuffer(Image& source, Buffer& buffer) {
	if (Mt::Prohibido::Necesita(Mt::Prohibido::Punto::Copia)) return; // (mt PROHIBIDO GRABAR, §24)
	NoteLateWrite(); // (M7, TEX-DEDUP)
	EXIT_IF(buffer.Handle() == nullptr || source.backing.samples != 1 || backing.samples != 1);
	m_scheduler.EndRendering();
	const uint32_t levels = std::min(source.backing.mip_levels, backing.mip_levels);
	const auto     source_aspect =
	    FullAspectMask(source.backing.format) & ~vk::ImageAspectFlagBits::eStencil;
	const auto destination_aspect =
	    FullAspectMask(backing.format) & ~vk::ImageAspectFlagBits::eStencil;
	const auto     source_bytes      = DepthAspectTransferBytes(source.backing.format) != 0
	                                       ? DepthAspectTransferBytes(source.backing.format)
	                                       : source.info.bytes_per_block;
	const auto     destination_bytes = DepthAspectTransferBytes(backing.format) != 0
	                                       ? DepthAspectTransferBytes(backing.format)
	                                       : info.bytes_per_block;
	const uint32_t source_block      = source.info.IsBlock() ? 4u : 1u;
	const uint32_t destination_block = info.IsBlock() ? 4u : 1u;
	EXIT_IF(levels == 0 || source_bytes == 0 || source_bytes != destination_bytes ||
	        source_block != destination_block);

	vk::BufferMemoryBarrier2 barrier {};
	barrier.srcStageMask        = vk::PipelineStageFlagBits2::eTransfer;
	barrier.srcAccessMask       = vk::AccessFlagBits2::eTransferRead;
	barrier.dstStageMask        = vk::PipelineStageFlagBits2::eTransfer;
	barrier.dstAccessMask       = vk::AccessFlagBits2::eTransferWrite;
	barrier.srcQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED;
	barrier.dstQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED;
	barrier.buffer              = buffer.Handle();
	barrier.offset              = 0;
	vk::DependencyInfo dependency {};
	dependency.dependencyFlags          = vk::DependencyFlagBits::eByRegion;
	dependency.bufferMemoryBarrierCount = 1;
	dependency.pBufferMemoryBarriers    = &barrier;
	auto command                        = m_scheduler.Current().Handle();
	source.Transit(vk::ImageLayout::eTransferSrcOptimal, vk::AccessFlagBits2::eTransferRead, {},
	               command);
	Transit(vk::ImageLayout::eTransferDstOptimal, vk::AccessFlagBits2::eTransferWrite, {}, command);
	for (uint32_t level = 0; level < levels; level++) {
		const auto width             = std::max(source.backing.extent.width >> level, 1u);
		const auto height            = std::max(source.backing.extent.height >> level, 1u);
		const auto source_depth      = source.backing.image_type == vk::ImageType::e3D
		                                   ? std::max(source.backing.extent.depth >> level, 1u)
		                                   : source.backing.layers;
		const auto destination_depth = backing.image_type == vk::ImageType::e3D
		                                   ? std::max(backing.extent.depth >> level, 1u)
		                                   : backing.layers;
		const auto slices            = std::min(source_depth, destination_depth);
		const auto block_rows        = (height + source_block - 1) / source_block;
		const auto row_size =
		    static_cast<uint64_t>((width + source_block - 1) / source_block) * source_bytes;
		const auto rows_per_copy = CopyRows(row_size, block_rows, buffer.Size());
		EXIT_IF(slices == 0 || rows_per_copy == 0);
		for (uint32_t slice = 0; slice < slices; slice++) {
			for (uint32_t block_row = 0; block_row < block_rows; block_row += rows_per_copy) {
				const auto          copy_rows   = std::min(rows_per_copy, block_rows - block_row);
				const auto          y           = block_row * source_block;
				const auto          copy_height = std::min(copy_rows * source_block, height - y);
				const auto          copy_size   = row_size * copy_rows;
				vk::BufferImageCopy source_copy {};
				source_copy.imageSubresource = {
				    source_aspect, level,
				    source.backing.image_type == vk::ImageType::e3D ? 0u : slice, 1};
				source_copy.imageOffset           = {0, static_cast<int32_t>(y),
				                                     source.backing.image_type == vk::ImageType::e3D
				                                         ? static_cast<int32_t>(slice)
				                                         : 0};
				source_copy.imageExtent           = {width, copy_height, 1};
				auto destination_copy             = source_copy;
				destination_copy.imageSubresource = {
				    destination_aspect, level,
				    backing.image_type == vk::ImageType::e3D ? 0u : slice, 1};
				destination_copy.imageOffset.z =
				    backing.image_type == vk::ImageType::e3D ? static_cast<int32_t>(slice) : 0;
				barrier.size          = copy_size;
				barrier.srcAccessMask = vk::AccessFlagBits2::eTransferRead;
				barrier.dstAccessMask = vk::AccessFlagBits2::eTransferWrite;
				command.pipelineBarrier2(dependency);
				command.copyImageToBuffer(source.backing.image,
				                          vk::ImageLayout::eTransferSrcOptimal, buffer.Handle(),
				                          source_copy);
				barrier.srcAccessMask = vk::AccessFlagBits2::eTransferWrite;
				barrier.dstAccessMask = vk::AccessFlagBits2::eTransferRead;
				command.pipelineBarrier2(dependency);
				command.copyBufferToImage(buffer.Handle(), backing.image,
				                          vk::ImageLayout::eTransferDstOptimal, destination_copy);
			}
		}
	}
	Transit(vk::ImageLayout::eGeneral,
	        vk::AccessFlagBits2::eShaderRead | vk::AccessFlagBits2::eTransferRead, {}, command);
}

void Image::CopyMip(Image& source, uint32_t mip, uint32_t layer) {
	if (Mt::Prohibido::Necesita(Mt::Prohibido::Punto::Copia)) return; // (mt PROHIBIDO GRABAR, §24)
	NoteLateWrite(); // (M7, TEX-DEDUP)
	EXIT_IF(source.backing.samples != backing.samples || mip >= backing.mip_levels ||
	        layer >= backing.layers);
	m_scheduler.EndRendering();
	const auto width  = std::max(backing.extent.width >> mip, 1u);
	const auto height = std::max(backing.extent.height >> mip, 1u);
	const auto depth  = std::max(backing.extent.depth >> mip, 1u);
	EXIT_IF(width != source.backing.extent.width || height != source.backing.extent.height);
	const auto [source_layers, destination_layers] = SanitizeCopyLayers(source, *this, depth);
	const auto aspects                             = FullAspectMask(source.backing.format);
	EXIT_IF(aspects != FullAspectMask(backing.format));
	std::array<vk::ImageCopy, 2> copies {};
	uint32_t                     copy_count = 0;
	for (const auto aspect: {vk::ImageAspectFlagBits::eColor, vk::ImageAspectFlagBits::eDepth,
	                         vk::ImageAspectFlagBits::eStencil}) {
		if (!static_cast<bool>(aspects & aspect)) {
			continue;
		}
		auto& copy          = copies[copy_count++];
		copy.srcSubresource = {aspect, 0, 0, source_layers};
		copy.dstSubresource = {aspect, mip, layer, destination_layers};
		copy.extent         = {width, height, depth};
	}
	auto command = m_scheduler.Current().Handle();
	Transit(vk::ImageLayout::eTransferDstOptimal, vk::AccessFlagBits2::eTransferWrite, {}, command);
	source.Transit(vk::ImageLayout::eTransferSrcOptimal, vk::AccessFlagBits2::eTransferRead, {},
	               command);
	command.copyImage(source.backing.image, vk::ImageLayout::eTransferSrcOptimal, backing.image,
	                  vk::ImageLayout::eTransferDstOptimal, copy_count, copies.data());
	Transit(vk::ImageLayout::eGeneral,
	        vk::AccessFlagBits2::eShaderRead | vk::AccessFlagBits2::eTransferRead, {}, command);
}

namespace ImageOps {

void Validate(const ImageInfo& info) {
	ValidateOptionalRange(info.data, "data");
	ValidateOptionalRange(info.stencil, "stencil");

	if (info.pixel_format == vk::Format::eUndefined) {
		const bool metadata_empty =
		    info.metadata.range.Empty() && info.metadata.kind == ImageMetadataKind::None &&
		    info.metadata.control == 0 &&
		    info.metadata.compression == VideoOutCompression::Uncompressed &&
		    !info.metadata.stencil_compressed;
		if (info.data.Empty() || info.HasStencil() || !metadata_empty || info.extent.width == 0 ||
		    info.extent.height == 0 || info.extent.depth == 0 || info.resources.levels != 1 ||
		    info.resources.layers != 1 || info.samples != 1 || info.pitch != 0 ||
		    info.bytes_per_block != 0) {
			EXIT("invalid stencil association image\n");
		}
		return;
	}

	if (info.extent.width == 0 || info.extent.height == 0 || info.extent.depth == 0 ||
	    info.resources.levels == 0 || info.resources.levels > info.mip_layout.size() ||
	    info.resources.layers == 0 || info.samples == 0 ||
	    vulkan_sample_count(info.samples) == vk::SampleCountFlagBits {} ||
	    info.bytes_per_block == 0 || (info.data.address != 0 && info.pitch == 0)) {
		EXIT("invalid image geometry or format\n");
	}

	switch (info.type) {
		case Prospero::ImageType::kColor1D:
			if (info.extent.height != 1 || info.extent.depth != 1) {
				EXIT("invalid 1D image shape\n");
			}
			break;
		case Prospero::ImageType::kColor3D:
			if (info.resources.layers != 1) {
				EXIT("3D images cannot have array layers\n");
			}
			break;
		case Prospero::ImageType::kColor2D:
			if (info.extent.depth != 1) {
				EXIT("invalid 2D image shape\n");
			}
			break;
		default: EXIT("non-base image type: %u\n", static_cast<uint32_t>(info.type));
	}
	if (info.samples > 1 && info.resources.levels != 1) {
		EXIT("multisampled images cannot have mip levels\n");
	}

	if (info.metadata.stencil_compressed && !info.HasStencil()) {
		EXIT("compressed stencil metadata requires a stencil plane\n");
	}
	switch (info.metadata.kind) {
		case ImageMetadataKind::None:
			if (!info.metadata.range.Empty() || info.metadata.control != 0 ||
			    info.metadata.compression != VideoOutCompression::Uncompressed ||
			    info.metadata.stencil_compressed) {
				EXIT("metadata-free image has metadata state\n");
			}
			break;
		case ImageMetadataKind::Htile:
			if (!info.metadata.range.Valid() ||
			    info.metadata.compression != VideoOutCompression::Uncompressed) {
				EXIT("invalid HTILE metadata\n");
			}
			break;
		case ImageMetadataKind::Dcc:
			if (info.metadata.range.address == 0 ||
			    info.metadata.range.address >= TRACKER_ADDRESS_SIZE ||
			    (info.metadata.range.size != 0 &&
			     info.metadata.range.size > TRACKER_ADDRESS_SIZE - info.metadata.range.address) ||
			    info.metadata.compression == VideoOutCompression::Unsupported) {
				EXIT("invalid DCC metadata\n");
			}
			break;
	}
}

Prospero::BufferFormat RenderTargetTransferFormat(uint32_t bytes_per_element) {
	switch (bytes_per_element) {
		case 1: return Prospero::BufferFormat::k8UNorm;
		case 2: return Prospero::BufferFormat::k16UNorm;
		case 4: return Prospero::BufferFormat::k32Float;
		case 8: return Prospero::BufferFormat::k16_16_16_16Float;
		case 16: return Prospero::BufferFormat::k32_32_32_32Float;
		default: EXIT("unsupported render-target element size: %u\n", bytes_per_element);
	}
}

} // namespace ImageOps

Image::Image(GraphicContext& graphics, CommandScheduler& scheduler, const ImageInfo& image_info, bool may_fail)
    : serial(g_image_serial_next.fetch_add(1, std::memory_order_relaxed)), info(image_info),
      m_graphics(graphics), m_scheduler(scheduler) {
	KYTY_PROFILER_FUNCTION();
	ImageOps::Validate(info);
	m_cpu_dirty =
	    !info.data.Empty() && info.metadata.compression == VideoOutCompression::Uncompressed;
	if (info.pixel_format == vk::Format::eUndefined) {
		return;
	}

	vk::ImageCreateInfo create {};
	create.flags         = ImageCreateFlags(graphics, info);
	create.imageType     = HostImageType(info.type);
	create.extent        = info.extent;
	create.mipLevels     = info.resources.levels;
	create.arrayLayers   = info.IsVolume() ? 1u : info.resources.layers;
	create.format        = info.pixel_format;
	create.tiling        = vk::ImageTiling::eOptimal;
	create.initialLayout = vk::ImageLayout::eUndefined;
	create.usage         = ImageUsageFlags(graphics, info);
	create.samples       = vulkan_sample_count(info.samples);

	if (FmtAmd::On()) {
		FmtAmd::NoteImage(graphics.GetFormatProperties(create.format), create.format, create.usage, create.extent,
		                  create.mipLevels, info.data.address, static_cast<uint32_t>(info.guest_format));
	}

	vk::ImageFormatProperties properties {};
	if (graphics.GetImageFormatProperties(create.format, create.imageType, create.tiling,
	                                      create.usage, create.flags,
	                                      &properties) != vk::Result::eSuccess ||
	    !static_cast<bool>(properties.sampleCounts & create.samples)) {
		EXIT("image format does not support required usage: format=%d type=%d usage=0x%x "
		     "flags=0x%x samples=%u\n",
		     static_cast<int>(create.format), static_cast<int>(create.imageType),
		     static_cast<vk::ImageUsageFlags::MaskType>(create.usage),
		     static_cast<vk::ImageCreateFlags::MaskType>(create.flags), info.samples);
	}

	// (More layers, texels or bytes than the format allows is no image at all: the driver may not even refuse it. Images
	// that must exist try anyway, as before.)
	const bool within_limits = create.arrayLayers <= properties.maxArrayLayers &&
	                           create.extent.width <= properties.maxExtent.width &&
	                           create.extent.height <= properties.maxExtent.height &&
	                           create.extent.depth <= properties.maxExtent.depth &&
	                           info.data.size <= properties.maxResourceSize;
	// KYTY_TEST_IMAGE_FAIL_MB=<n>: those that may fail fail past n MiB (a GPU out of memory: null textures, no exit).
	static const uint64_t test_fail_above = [] {
		const char* value = std::getenv("KYTY_TEST_IMAGE_FAIL_MB");
		return value != nullptr ? std::strtoull(value, nullptr, 10) << 20u : 0;
	}();
	const bool test_fail = test_fail_above != 0 && info.data.size > test_fail_above;
	// (M7, TEX-DEDUP) Alias de la VkImage de otra imagen con el mismo contenido (TextureCache::FindImage lo pide).
	if (Image* source = t_share_source; source != nullptr) {
		t_share_source = nullptr;
		if (within_limits && !test_fail && TryJoinShare(*source, create)) return;
	}
	// (RT-ALIAS-MEM) Ligada a la memoria de otra imagen de la arena RT del juego que contiene su rango; si no, un RT de
	// las arenas con memoria que admite alias (para que otros puedan ligarse a ella).
	if (t_alias_for != 0 && t_alias_for == info.data.address) {
		Image* const   host    = t_alias_host;
		const uint64_t offset  = t_alias_offset;
		const bool     capable = t_alias_capable;
		t_alias_host           = nullptr;
		t_alias_capable        = false;
		t_alias_for            = 0;
		if (host != nullptr && within_limits && !test_fail && TryJoinMemAlias(*host, offset, create)) return;
		if (capable && within_limits && !test_fail && create.pNext == nullptr && CreateAliasCapable(create)) return;
	}
	// (ram1b, KYTY_RAM_NATIVE_TEX=1|2) A texture array of the game's VirtualMemoryGPU zone: sparse, video memory for the
	// layers the game has committed (sparseImage.cpp); refused there, dense as before.
	if (within_limits && !test_fail && SparseImageWanted(graphics, info, create) && CreateSparseImage(graphics, create, backing)) {
		SparseUpdate(info.data.address, info.data.End());
		return;
	}
	if ((may_fail && (!within_limits || test_fail)) || !graphics.CreateImage(create, backing)) {
		m_create_failed = true;
		static std::atomic<uint32_t> reports {0};
		if (reports.fetch_add(1, std::memory_order_relaxed) < 16) {
			std::printf("Image: could not create %ux%ux%u format=%d layers=%u levels=%u (%llu MiB)%s\n",
			            create.extent.width, create.extent.height, create.extent.depth,
			            static_cast<int>(create.format), create.arrayLayers, create.mipLevels,
			            static_cast<unsigned long long>(info.data.size >> 20u),
			            within_limits ? "" : ": past the format's limits");
			std::fflush(stdout);
		}
		return;
	}
}

void Image::PrepareReuse(const ImageInfo& image_info) {
	info               = image_info;
	m_cpu_dirty        = !info.data.Empty() && info.metadata.compression == VideoOutCompression::Uncompressed;
	m_maybe_cpu_dirty  = false;
	m_maybe_hash_valid = false;
	m_maybe_cpu_hash   = 0;
	m_gpu_modified     = false;
	m_buffer_modified  = false;
	m_stencil_modified = false;
	m_partial_dirty    = false;
	m_dirty_ranges.clear();
	usage               = {};
	binding             = {};
	guest_alias         = false;
	query_epoch         = 0;
	track_addr          = 0;
	track_addr_end      = 0;
	untracked_holes.clear();
	partial_hashes.clear();
	depth_id            = {};
	frame_accessed_last = 0;
	staged_ring         = nullptr;
	staged_offset       = 0;
	staged_serial       = 0;
	level_view          = UINT32_MAX;
	level_begin         = 0;
	level_end           = 0;
	neg_magenta_levels  = 0; // (NEGRAS-LOG d)
	++validity;
	// (ram1b) A sparse image reused for another description (TakeParkedImage, the GPU thread): its layers bound as its
	// new memory is committed.
	if (IsSparse()) SparseUpdate(0, UINT64_MAX);
}

// (NEGRAS-LOG d, KYTY_TEX_NEGRAS_MAGENTA=1) Cada mip nativo que acaba de ligarse se rellena con un patron (magenta en
// BC2/BC3, magenta y blanco en BC1; visible, no negro, en los demas BC). El ligado esta pendiente y la entrega que lleva esta copia lo espera
// (SparseFlushPendingBinds). Lo que siga negro en pantalla no es "ligado sin datos": son ceros subidos o un mip sin ligar.
void Image::NegrasMagentaFill(uint32_t levels) {
	if (Mt::Prohibido::Necesita(Mt::Prohibido::Punto::Limpieza)) return; // (mt PROHIBIDO GRABAR, §24)
	const uint32_t bpb = Prospero::BlockCompressedBytesPerBlock(info.guest_format);
	if (bpb != 8 && bpb != 16) return;
	if (!GuestGpu::IsGpuThread() || CommandScheduler::ThreadRecorder() != nullptr || CommandScheduler::InDeferredOperation())
		return;
	constexpr uint64_t kBytes = uint64_t {32} << 20u;
	static Buffer*     pattern = nullptr; // (sin destruir: diagnostico)
	if (pattern == nullptr) {
		pattern = new Buffer(m_graphics, m_scheduler, MemoryUsage::Upload, 0, AllFlags, kBytes);
		const auto map = pattern->Mapped();
		if (map.size() < kBytes) return;
		static const uint8_t b16[16] = {0xff, 0xff, 0, 0, 0, 0, 0, 0, 0x1f, 0xf8, 0x1f, 0xf8, 0, 0, 0, 0};
		for (uint64_t at = 0; at < kBytes; at += 16) std::memcpy(map.data() + at, b16, 16);
		pattern->Flush(0, kBytes);
	}
	if (pattern->Mapped().size() < kBytes) return;
	std::vector<vk::BufferImageCopy> copies;
	for (uint32_t level = 0; level < levels && level < 32; level++) {
		const uint32_t bit   = 1u << level;
		const bool     bound = SparseLevelBound(backing, level);
		if (!bound) {
			neg_magenta_levels &= ~bit;
			continue;
		}
		if ((neg_magenta_levels & bit) != 0) continue;
		const uint32_t w = std::max(info.extent.width >> level, 1u), h = std::max(info.extent.height >> level, 1u);
		const uint64_t bytes = uint64_t {(w + 3u) / 4u} * ((h + 3u) / 4u) * bpb;
		neg_magenta_levels |= bit;
		if (bytes > kBytes) continue;
		// (BC1, bloques de 8: el patron de 16 alterna bloques blancos y magenta; igual de visible.)
		vk::BufferImageCopy c {};
		c.bufferOffset      = 0;
		c.bufferRowLength   = 0;
		c.bufferImageHeight = 0;
		c.imageSubresource  = vk::ImageSubresourceLayers {vk::ImageAspectFlagBits::eColor, level, 0, info.resources.layers};
		c.imageExtent       = vk::Extent3D {w, h, 1};
		copies.push_back(c);
	}
	if (!copies.empty()) Upload(copies, pattern->Handle(), 0, kBytes);
}

uint32_t Image::SparseRellenar(uint32_t first, uint32_t last) {
	if (Mt::Prohibido::Necesita(Mt::Prohibido::Punto::Otro)) return 0; // (mt §24, pg4: ligados de memoria / cola)
	if (!SparseIsPerLevel(backing) || info.data.Empty()) return 0;
	const uint32_t levels = std::min<uint32_t>(info.resources.levels, static_cast<uint32_t>(info.mip_layout.size()));
	uint64_t       offsets[16] {}, sizes[16] {};
	for (uint32_t level = 0; level < levels && level < 16; level++) {
		offsets[level] = info.mip_layout[level].offset;
		sizes[level]   = info.mip_layout[level].size;
	}
	return SparseRellenarHuecos(m_graphics, m_scheduler, backing, info.data.address, offsets, sizes, std::min(levels, 16u),
	                            TexNativa::MinLevel(info.data.address), first, last);
}

void Image::SparseUpdate(uint64_t begin, uint64_t end, uint64_t gone_begin, uint64_t gone_end) {
	if (Mt::Prohibido::Necesita(Mt::Prohibido::Punto::Otro)) return; // (mt §24, pg4: ligados de memoria / cola)
	if (backing.sparse == nullptr || info.data.Empty() || info.resources.layers == 0) return;
	// (N1, KYTY_TEX_NATIVA) Textura nativa: memoria de video por mip, la de los mips que el juego tiene comprometidos.
	if (SparseIsPerLevel(backing)) {
		const uint32_t levels = std::min<uint32_t>(info.resources.levels, static_cast<uint32_t>(info.mip_layout.size()));
		uint64_t       offsets[16] {}, sizes[16] {};
		for (uint32_t level = 0; level < levels && level < 16; level++) {
			offsets[level] = info.mip_layout[level].offset;
			sizes[level]   = info.mip_layout[level].size;
		}
		SparseUpdateLevels(m_graphics, m_scheduler, backing, info.data.address, offsets, sizes, levels,
		                   TexNativa::MinLevel(info.data.address), begin, end, gone_begin, gone_end);
		if (TexNativa::NegrasMagenta()) NegrasMagentaFill(levels); // (NEGRAS-LOG d)
		return;
	}
	const uint64_t stride = info.data.size / info.resources.layers;
	SparseUpdateLayers(m_graphics, m_scheduler, backing, info.data.address, stride, begin, end, gone_begin, gone_end);
}

uint64_t Image::HashGuestEdges() const {
	constexpr uint64_t                         page_mask = TRACKER_PAGE_SIZE - 1;
	std::array<uint8_t, TRACKER_PAGE_SIZE * 2> bytes {};
	const auto                                 range = info.data;
	const uint64_t head_end     = std::min(range.End(), (range.address + page_mask) & ~page_mask);
	const uint64_t tail_begin   = std::max(range.address, range.End() & ~page_mask);
	const uint64_t head_size    = head_end - range.address;
	const uint64_t tail_address = tail_begin < head_end ? head_end : tail_begin;
	const uint64_t tail_size    = range.End() - tail_address;
	if ((head_size != 0 &&
	     !LibKernel::Memory::TryReadBacking(range.address, bytes.data(), head_size)) ||
	    (tail_size != 0 &&
	     !LibKernel::Memory::TryReadBacking(tail_address, bytes.data() + head_size, tail_size))) {
		EXIT("Image: failed to hash guest backing\n");
	}
	return XXH3_64bits(bytes.data(), static_cast<size_t>(head_size + tail_size));
}

Image::~Image() {
	KYTY_PROFILER_FUNCTION();
	{ // (12-10j) las vistas que el G-buffer / sombras nativos tengan en g_tex dejan de usarse antes de destruirlas
		uint64_t muertas[64];
		size_t   nm = 0;
		for (const auto& cached: views) {
			if (cached.view == nullptr) continue;
			muertas[nm++] = reinterpret_cast<uint64_t>(static_cast<VkImageView>(cached.view));
			if (nm == 64) RnSombras::VistasMuertas(muertas, nm), nm = 0;
		}
		RnSombras::VistasMuertas(muertas, nm);
	}
	for (const auto& cached: views) {
		if (cached.view != nullptr) {
			m_graphics.device.destroyImageView(cached.view, nullptr);
		}
	}
	if (MemAlias* g = mem_alias.exchange(nullptr, std::memory_order_acq_rel); g != nullptr) { // (RT-ALIAS-MEM)
		g->Lock();
		std::erase(g->members, this);
		const bool was_host = g->host == this;
		if (was_host) g->host = nullptr;
		const bool last = g->members.empty();
		g->Unlock();
		if (!was_host) {
			// Sin asignacion propia: solo su VkImage (la cache la retira cuando la GPU ya no la usa).
			if (backing.image != nullptr) m_graphics.device.destroyImage(backing.image, nullptr);
			backing.image = nullptr;
			g_ma_ahora_n.fetch_sub(1, std::memory_order_relaxed);
			g_ma_ahora_bytes.fetch_sub(std::min(mem_alias_size, g_ma_ahora_bytes.load(std::memory_order_relaxed)),
			                           std::memory_order_relaxed);
			if (last) {
				// El dueno ya se fue: la memoria es del grupo.
				vmaFreeMemory(g->allocator, g->allocation);
				delete g;
			}
		} else if (!last) {
			// Quedan miembros ligados a esta memoria: se destruye la VkImage y la asignacion la suelta el ultimo.
			if (backing.image != nullptr) m_graphics.device.destroyImage(backing.image, nullptr);
			backing.image      = nullptr;
			backing.allocation = nullptr;
		} else {
			delete g; // solo quedaba el dueno: DeleteImage normal abajo
		}
	}
	if (Share* g = share; g != nullptr) { // (M7, TEX-DEDUP) la VkImage se libera con el ultimo miembro
		share = nullptr;
		g->Lock();
		std::erase(g->members, this);
		const int  left = g->refs.fetch_sub(1, std::memory_order_acq_rel) - 1;
		const bool last = g->members.empty();
		g->Unlock();
		if (left >= 1) { // el grupo tenia >= 2: una copia menos ahorrada
			g_dedup_ahora_n.fetch_sub(1, std::memory_order_relaxed);
			g_dedup_ahora_bytes.fetch_sub(std::min(g->bytes, g_dedup_ahora_bytes.load(std::memory_order_relaxed)),
			                              std::memory_order_relaxed);
		}
		if (last) {
			delete g;
		} else {
			backing.image      = nullptr; // de los demas
			backing.allocation = nullptr;
		}
	}
	if (backing.image != nullptr) {
		m_graphics.DeleteImage(backing);
	}
}

} // namespace Libs::Graphics
