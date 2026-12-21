// (fork-weave-rt3) Traído de kyty-base-multihilo (frame-gen.cpp: RtReflGetGbuffer, RtReflCopies, RtReflGetCamera,
// RtReflGuideAfterDispatch, RtReflGetGuide, RtReflGuideStatus), lo que los Reflejos RT (rt-reflections.cpp) leen:
//  - el G-buffer y su depth: la copia de gbuf-captura.cpp (hilo de GPU, antes del consumidor);
//  - la cámara: la view-projection del G-buffer de EfectosViewProj (frame-gen.cpp) y la del fotograma anterior (camino
//    sin KYTY_RTREFL1 del fork viejo: la más nueva y su anterior);
//  - la guía (refl8): el resultado del SSR del propio juego, una entrada RGBA16F a media resolución de la iluminación
//    diferida (CS 9fb5cc274b5e4f82), copiada tras ese dispatch en renderCompute.cpp, en el hilo de GPU (Role 0, fuera de
//    la especulación). La copia es solo trabajo de GPU sobre una imagen ya empalmada: no toca memoria del juego, registros
//    ni nada que el weave compruebe. Los workers del weave no corren dispatches.
// Con KYTY_RT_REFLECTIONS apagado nada de esto se llama (RtReflGuideWanted() es false; Apply sale antes).
#include "graphics/host_gpu/vulkanCommon.h" // (antes de vulkan.hpp)
#include "local/rt-reflections.h"

#include "graphics/host_gpu/renderer/cache/textureCache.h"
#include "graphics/host_gpu/renderer/image/image.h"
#include "graphics/host_gpu/renderer/pipeline/descriptors.h"
#include "local/gbuf-captura.h"

#ifdef KYTY_LOCAL_VULKAN_RECORDING
#include "local/vulkan-recording.h"
#endif

#include <algorithm>
#include <atomic>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <mutex>
#include <string>
#include <utility>
#include <vector>

namespace Libs::Graphics::FrameGen {
namespace {

// A 4x4 inverse (row-major, Gauss-Jordan with partial pivoting). False: singular or not finite.
bool Inverse4(const std::array<float, 16>& m, std::array<double, 16>& out) {
	double a[4][8] {};
	for (int i = 0; i < 4; ++i) {
		for (int j = 0; j < 4; ++j) a[i][j] = m[i * 4 + j];
		a[i][4 + i] = 1.0;
	}
	for (int c = 0; c < 4; ++c) {
		int p = c;
		for (int r = c + 1; r < 4; ++r)
			if (std::abs(a[r][c]) > std::abs(a[p][c])) p = r;
		if (!(std::abs(a[p][c]) > 1e-30)) return false;
		if (p != c)
			for (int j = 0; j < 8; ++j) std::swap(a[p][j], a[c][j]);
		const double d = a[c][c];
		for (int j = 0; j < 8; ++j) a[c][j] /= d;
		for (int r = 0; r < 4; ++r) {
			if (r == c) continue;
			const double f = a[r][c];
			if (f == 0.0) continue;
			for (int j = 0; j < 8; ++j) a[r][j] -= f * a[c][j];
		}
	}
	for (int i = 0; i < 4; ++i)
		for (int j = 0; j < 4; ++j) {
			out[i * 4 + j] = a[i][4 + j];
			if (!std::isfinite(out[i * 4 + j])) return false;
		}
	return true;
}

// P^-1 (P: the upscaler's view_to_clip, transposed to the VP's convention), as SsrViewRotation / SsrUpInView.
bool ProjInverse(const std::array<float, 16>& m, std::array<double, 16>& pinv) {
	std::array<float, 16> pc {};
	for (int i = 0; i < 4; ++i)
		for (int j = 0; j < 4; ++j) pc[i * 4 + j] = m[j * 4 + i];
	return Inverse4(pc, pinv);
}
// The world -> view rotation rows: the 3x3 of P^-1 * VP.
bool ViewRotation(const std::array<float, 16>& m, const std::array<float, 16>& vp, std::array<float, 12>& rows) {
	std::array<double, 16> pinv {};
	if (!ProjInverse(m, pinv)) return false;
	for (int i = 0; i < 3; ++i) {
		for (int j = 0; j < 3; ++j) {
			double d = 0.0;
			for (int k = 0; k < 4; ++k) d += pinv[i * 4 + k] * vp[k * 4 + j];
			if (!std::isfinite(d)) return false;
			rows[i * 4 + j] = static_cast<float>(d);
		}
		rows[i * 4 + 3] = 0.0f;
	}
	return true;
}
// World up (KYTY_SSR_UP, default +y) in view space.
bool UpInView(const std::array<float, 16>& m, const std::array<float, 16>& vp, std::array<float, 3>& up) {
	static const std::pair<int, float> axis = [] {
		const char* value = std::getenv("KYTY_SSR_UP");
		std::string v     = value != nullptr ? value : "y";
		float       sign  = 1.0f;
		if (!v.empty() && v[0] == '-') sign = -1.0f, v.erase(0, 1);
		const int a = v == "x" ? 0 : v == "z" ? 2 : 1;
		return std::pair<int, float> {a, sign};
	}();
	std::array<double, 16> pinv {};
	if (!ProjInverse(m, pinv)) return false;
	double d[3] {};
	for (int i = 0; i < 3; ++i)
		for (int k = 0; k < 4; ++k) d[i] += pinv[i * 4 + k] * vp[k * 4 + axis.first];
	const double n = std::sqrt(d[0] * d[0] + d[1] * d[1] + d[2] * d[2]);
	if (!(n > 1e-9) || !std::isfinite(n)) return false;
	for (int i = 0; i < 3; ++i) up[i] = static_cast<float>(axis.second * d[i] / n);
	return true;
}

// The camera of the last call (once a frame, from RtReflectionsApply): the previous frame's view-projection.
struct CameraState {
	std::array<float, 16> last {};
	bool                  have_last = false;
} g_cam;

// ---- The guide (refl8) ----
struct Retired {
	VkImage       image = VK_NULL_HANDLE;
	VmaAllocation mem   = nullptr;
	vk::ImageView view  = nullptr;
	uint64_t      frame = 0;
};
struct GuideState {
	std::mutex               mutex; // (escrita en el hilo de GPU, leída en el del reescalado)
	bool                     parsed = false, failed = false, logged = false, producer_logged = false;
	uint64_t                 hash = 0x9fb5cc274b5e4f82ull;
	int                      slot = -1, used_slot = -1;
	uint64_t                 address = 0, producer = 0;
	VkImage                  image = VK_NULL_HANDLE;
	VmaAllocation            mem   = nullptr;
	vk::ImageView            view  = nullptr;
	vk::Extent2D             extent {};
	vk::Format               format = vk::Format::eUndefined;
	vk::ImageLayout          layout = vk::ImageLayout::eUndefined;
	std::atomic<uint64_t>    frame {~0ull};
	uint32_t                 misses = 0;
	bool                     miss_logged = false, first_copy_logged = false;
	std::atomic<const char*> status {"the lighting (guide CS) not seen yet"};
	std::vector<Retired>     retired;
} g_guide;

void ParseGuide() {
	if (g_guide.parsed) return;
	g_guide.parsed = true;
	if (const char* v = std::getenv("KYTY_RT_REFLECTIONS_GUIDE_CS"); v != nullptr && *v != '\0') {
		unsigned long long h = 0;
		if (std::sscanf(v, "%llx", &h) == 1 && h != 0) g_guide.hash = h;
	}
	if (const char* v = std::getenv("KYTY_RT_REFLECTIONS_GUIDE_SLOT"); v != nullptr && *v != '\0') g_guide.slot = std::atoi(v);
}

const char* FormatName(vk::Format f) {
	switch (f) {
		case vk::Format::eR16G16B16A16Sfloat: return "RGBA16F";
		case vk::Format::eR32G32B32A32Sfloat: return "RGBA32F";
		case vk::Format::eR32Uint: return "R32_UINT";
		case vk::Format::eD32Sfloat: return "D32F";
		case vk::Format::eD32SfloatS8Uint: return "D32F_S8";
		case vk::Format::eR16G16Sfloat: return "RG16F";
		case vk::Format::eB10G11R11UfloatPack32: return "R11G11B10F";
		case vk::Format::eR8G8B8A8Unorm: return "RGBA8";
		default: return "other";
	}
}
bool IsDepthFormat(vk::Format f) {
	return f == vk::Format::eD32Sfloat || f == vk::Format::eD32SfloatS8Uint || f == vk::Format::eD24UnormS8Uint ||
	       f == vk::Format::eX8D24UnormPack32 || f == vk::Format::eD16Unorm || f == vk::Format::eD16UnormS8Uint;
}
Image* BindingImage(TextureCache& cache, const TextureBinding& b) {
	if (!b.image_id || b.pending) return nullptr;
	Image* im = cache.TryGetImage(b.image_id);
	// (vram-recorte: a trimmed texture's Vulkan levels are not the guest's: not captured)
	return im != nullptr && im->backing.image != nullptr && im->recorte == 0 ? im : nullptr;
}
vk::Extent2D BindingExtent(const Image& im, const TextureBinding& b) {
	const uint32_t level = b.desc.view_info.base_level;
	return {std::max(1u, im.backing.extent.width >> level), std::max(1u, im.backing.extent.height >> level)};
}

} // namespace

// ---- The G-buffer copy and the camera ----

bool RtReflGetGbuffer(RtReflGbuffer& out) {
	GbufCopy copy;
	if (!GbufGet(copy)) return false;
	for (uint32_t i = 0; i < 4; ++i) {
		if (copy.views[i] == nullptr) return false;
		out.views[i] = copy.views[i];
	}
	out.extent = copy.extent;
	if (copy.depth != nullptr) {
		out.depth        = copy.depth;
		out.depth_layout = copy.depth_layout;
	}
	return true;
}

uint64_t RtReflCopies() { return GbufCopies(); }

void RtReflGetCamera(const std::array<float, 16>& view_to_clip, RtReflCamera& out) {
	out.prev = false;
	std::array<float, 16> vp {};
	if (!EfectosViewProj(vp)) {
		g_cam.have_last = false;
		out.rows = out.up_valid = false;
		return;
	}
	// (rtrefl1, traído de todojuegos67-bot/kytyps5, GPL-2: RtReflGetCamera del fork viejo) KYTY_RTREFL1=1: the camera of the
	// same guest frame as the G-buffer copy (depth / normals) the pass reads, and the game's own previous matrix of that
	// frame. Before, the newest camera was taken while the copy may be another frame's: in motion the depth was
	// reprojected with a camera one frame off, a shift that changes with the speed (the "ondas"). Counted (same frame /
	// the frame before / neither) and logged every 600 calls; with none matching: motion vectors only. Off: as before.
	std::array<float, 16> pv {};
	bool                  had = false;
	if (Rtrefl1Wanted()) {
		static uint32_t       calls = 0, same = 0, older = 0, none = 0;
		std::array<float, 16> fvp {};
		const int             which = EfectosCameraOfFrame(GbufCopiedFrame(), fvp, pv, had);
		++calls;
		if (which == 1) ++same;
		else if (which == 2) ++older;
		else ++none;
		if (calls == 600) {
			std::printf("RT reflections: camera vs G-buffer frame (rtrefl1, fix on): same frame %u, frame before %u, "
			            "neither %u of 600\n", same, older, none);
			std::fflush(stdout);
			calls = same = older = none = 0;
		}
		if (which != 0) vp = fvp;
		out.rows     = ViewRotation(view_to_clip, vp, out.view_rows);
		out.up_valid = UpInView(view_to_clip, vp, out.up);
		if (which == 0 || !had) return;
	} else {
		out.rows     = ViewRotation(view_to_clip, vp, out.view_rows);
		out.up_valid = UpInView(view_to_clip, vp, out.up);
		pv  = g_cam.last;
		had = g_cam.have_last;
		g_cam.last = vp, g_cam.have_last = true;
		if (!had) return;
	}
	// Current clip -> previous clip = VP_prev * VP^-1 (row-major, column vectors: clip = M * world).
	std::array<double, 16> inv {};
	if (!Inverse4(vp, inv)) return;
	std::array<float, 16> c {};
	for (int i = 0; i < 4; ++i)
		for (int j = 0; j < 4; ++j) {
			double d = 0.0;
			for (int k = 0; k < 4; ++k) d += static_cast<double>(pv[i * 4 + k]) * inv[k * 4 + j];
			if (!std::isfinite(d)) return;
			c[i * 4 + j] = static_cast<float>(d);
		}
	out.clip_to_prev = c;
	out.prev         = true;
}

// ---- The guide ----

bool RtReflGuideIsCs(uint64_t cs_hash) {
	std::lock_guard lock(g_guide.mutex);
	ParseGuide();
	return cs_hash == g_guide.hash;
}

void RtReflGuideAfterDispatch(GraphicContext& graphics, TextureCache& cache, vk::CommandBuffer command, uint64_t cs_hash,
                              std::span<const TextureBinding> images, uint64_t written_mask) {
	if (!RtReflGuideWanted()) return;
	std::lock_guard lock(g_guide.mutex);
	ParseGuide();
	// (the game's SSR pass: the dispatch that writes the guide's image; once its address is known; only a log line)
	if (g_guide.address != 0 && !g_guide.producer_logged && cs_hash != g_guide.hash) {
		for (size_t i = 0; i < images.size() && i < 64; ++i) {
			if (((written_mask >> i) & 1u) == 0 || !images[i].image_id || images[i].desc.info.data.address != g_guide.address) continue;
			g_guide.producer_logged = true;
			g_guide.producer        = cs_hash;
			std::printf("RT reflections: guide image @0x%llx written by CS %016llx (the game's SSR pass) slot %zu\n",
			            static_cast<unsigned long long>(g_guide.address), static_cast<unsigned long long>(cs_hash), i);
			std::fflush(stdout);
			break;
		}
	}
	if (g_guide.failed || cs_hash != g_guide.hash || command == nullptr) return;
	// The slot, in order: KYTY_RT_REFLECTIONS_GUIDE_SLOT; the slot found before when it is still an RGBA float input no
	// larger than the render size; the first RGBA16F input at half the render size (the largest depth binding: the
	// G-buffer's size); half the written image (combo19).
	vk::Extent2D out_extent {}, ref_extent {};
	for (size_t i = 0; i < images.size() && i < 64; ++i) {
		const Image* im = BindingImage(cache, images[i]);
		if (im == nullptr) continue;
		const vk::Extent2D e = BindingExtent(*im, images[i]);
		if (((written_mask >> i) & 1u) != 0 && out_extent.width == 0) out_extent = e;
		if (IsDepthFormat(im->backing.format) && uint64_t {e.width} * e.height > uint64_t {ref_extent.width} * ref_extent.height) ref_extent = e;
	}
	if (ref_extent.width == 0) ref_extent = out_extent;
	const auto is_rgba_float = [&](size_t i) {
		if (i >= images.size() || ((written_mask >> i) & 1u) != 0) return false;
		const Image* im = BindingImage(cache, images[i]);
		if (im == nullptr) return false;
		const vk::Format f = im->backing.format;
		return f == vk::Format::eR16G16B16A16Sfloat || f == vk::Format::eR32G32B32A32Sfloat;
	};
	const auto near_half = [](uint32_t v, uint32_t full) { return v + 1 >= (full + 1) / 2 && v <= (full + 1) / 2 + 1; };
	const auto half_of   = [&](size_t i, vk::Extent2D full) {
		if (full.width == 0 || !is_rgba_float(i)) return false;
		const vk::Extent2D e = BindingExtent(*BindingImage(cache, images[i]), images[i]);
		return near_half(e.width, full.width) && near_half(e.height, full.height);
	};
	int         slot = g_guide.slot;
	const char* rule = "KYTY_RT_REFLECTIONS_GUIDE_SLOT";
	if (slot < 0 && g_guide.used_slot >= 0 && is_rgba_float(static_cast<size_t>(g_guide.used_slot))) {
		const auto         u = static_cast<size_t>(g_guide.used_slot);
		const vk::Extent2D e = BindingExtent(*BindingImage(cache, images[u]), images[u]);
		if (ref_extent.width == 0 || (e.width <= ref_extent.width && e.height <= ref_extent.height && e.width * 4 >= ref_extent.width &&
		                              e.height * 4 >= ref_extent.height))
			slot = g_guide.used_slot, rule = "the slot found before";
	}
	for (size_t i = 0; slot < 0 && i < images.size() && i < 64; ++i)
		if (half_of(i, ref_extent)) slot = static_cast<int>(i), rule = "half the render (depth) size";
	for (size_t i = 0; slot < 0 && i < images.size() && i < 64; ++i)
		if (half_of(i, out_extent)) slot = static_cast<int>(i), rule = "half the written image's size";
	const auto bindings_line = [&] {
		std::string line;
		char        buf[200];
		for (size_t i = 0; i < images.size() && i < 32; ++i) {
			const Image* im = BindingImage(cache, images[i]);
			if (im == nullptr) continue;
			const vk::Extent2D e = BindingExtent(*im, images[i]);
			std::snprintf(buf, sizeof(buf), " %zu%s %s %ux%u @0x%llx;", i, (written_mask >> i) & 1u ? " WRITES" : "", FormatName(im->backing.format),
			              e.width, e.height, static_cast<unsigned long long>(images[i].desc.info.data.address));
			line += buf;
		}
		return line;
	};
	if (!g_guide.logged) {
		g_guide.logged = true;
		std::printf("RT reflections: guide CS %016llx images:%s (render size %ux%u, writes %ux%u) -> guide slot %s (%s)\n",
		            static_cast<unsigned long long>(g_guide.hash), bindings_line().c_str(), ref_extent.width, ref_extent.height,
		            out_extent.width, out_extent.height, slot >= 0 ? std::to_string(slot).c_str() : "none",
		            slot >= 0 ? rule : "no RGBA float input at half the render size: the material mask until one is found");
		std::fflush(stdout);
	}
	if (slot < 0 || static_cast<size_t>(slot) >= images.size() || BindingImage(cache, images[slot]) == nullptr) {
		++g_guide.misses;
		if (!g_guide.miss_logged) {
			g_guide.miss_logged = true;
			std::printf("RT reflections: guide CS %016llx run without a usable slot (first time; %s): render size %ux%u, writes %ux%u, "
			            "slot found before %d; images:%s\n",
			            static_cast<unsigned long long>(g_guide.hash),
			            slot >= 0 ? "the given slot is not bound" : "no RGBA float input at half the render or written size", ref_extent.width,
			            ref_extent.height, out_extent.width, out_extent.height, g_guide.used_slot, bindings_line().c_str());
			std::fflush(stdout);
		}
		g_guide.status.store("the lighting ran without a usable slot", std::memory_order_relaxed);
		return;
	}
	if (slot != g_guide.used_slot && g_guide.used_slot >= 0) {
		std::printf("RT reflections: guide slot %d -> %d (%s)\n", g_guide.used_slot, slot, rule);
		std::fflush(stdout);
	}
	const auto&      binding = images[slot];
	Image&           image   = *BindingImage(cache, binding);
	const vk::Format fmt     = image.backing.format;
	if (fmt != vk::Format::eR16G16B16A16Sfloat && fmt != vk::Format::eR32G32B32A32Sfloat) {
		g_guide.failed = true;
		g_guide.status.store("the given guide slot is not RGBA float", std::memory_order_relaxed);
		std::printf("RT reflections: guide slot %d is %s, not RGBA float: the material mask instead\n", slot, FormatName(fmt));
		std::fflush(stdout);
		return;
	}
	const uint64_t     frame  = GbufFrame();
	const uint32_t     level  = binding.desc.view_info.base_level, layer = binding.desc.view_info.base_layer;
	const vk::Extent2D extent = BindingExtent(image, binding);
	for (size_t i = 0; i < g_guide.retired.size();) {
		auto& r = g_guide.retired[i];
		if (frame < r.frame + 8) {
			++i;
			continue;
		}
		if (r.view != nullptr) graphics.device.destroyImageView(r.view, nullptr);
		if (r.image != VK_NULL_HANDLE) vmaDestroyImage(graphics.allocator, r.image, r.mem);
		r = g_guide.retired.back();
		g_guide.retired.pop_back();
	}
	if (g_guide.image != VK_NULL_HANDLE && (g_guide.extent != extent || g_guide.format != fmt)) {
		g_guide.retired.push_back(Retired {g_guide.image, g_guide.mem, g_guide.view, frame});
		g_guide.image = VK_NULL_HANDLE, g_guide.mem = nullptr, g_guide.view = nullptr, g_guide.layout = vk::ImageLayout::eUndefined;
		g_guide.frame.store(~0ull, std::memory_order_release);
	}
	if (g_guide.image == VK_NULL_HANDLE) {
		VkImageCreateInfo create {VK_STRUCTURE_TYPE_IMAGE_CREATE_INFO};
		create.imageType   = VK_IMAGE_TYPE_2D;
		create.format      = static_cast<VkFormat>(fmt);
		create.extent      = {extent.width, extent.height, 1};
		create.mipLevels   = 1;
		create.arrayLayers = 1;
		create.samples     = VK_SAMPLE_COUNT_1_BIT;
		create.tiling      = VK_IMAGE_TILING_OPTIMAL;
		create.usage       = VK_IMAGE_USAGE_SAMPLED_BIT | VK_IMAGE_USAGE_TRANSFER_DST_BIT;
		VmaAllocationCreateInfo allocate {};
		allocate.usage = VMA_MEMORY_USAGE_AUTO;
		if (vmaCreateImage(graphics.allocator, &create, &allocate, &g_guide.image, &g_guide.mem, nullptr) != VK_SUCCESS) {
			g_guide.image  = VK_NULL_HANDLE;
			g_guide.failed = true;
			g_guide.status.store("the guide copy image could not be created", std::memory_order_relaxed);
			return;
		}
		vk::ImageViewCreateInfo view_info {};
		view_info.image            = vk::Image(g_guide.image);
		view_info.viewType         = vk::ImageViewType::e2D;
		view_info.format           = fmt;
		view_info.subresourceRange = vk::ImageSubresourceRange {vk::ImageAspectFlagBits::eColor, 0, 1, 0, 1};
		if (graphics.device.createImageView(&view_info, nullptr, &g_guide.view) != vk::Result::eSuccess) {
			g_guide.view   = nullptr;
			g_guide.failed = true;
			g_guide.status.store("the guide copy view could not be created", std::memory_order_relaxed);
			return;
		}
		g_guide.extent = extent, g_guide.format = fmt, g_guide.used_slot = slot;
		g_guide.address = binding.desc.info.data.address, g_guide.producer_logged = false;
		static uint32_t created = 0;
		if (++created <= 8)
			std::printf("RT reflections: guide image %ux%u %s from CS %016llx slot %d (mip %u layer %u @0x%llx; the lighting writes %ux%u)\n",
			            extent.width, extent.height, FormatName(fmt), static_cast<unsigned long long>(cs_hash), slot, level, layer,
			            static_cast<unsigned long long>(g_guide.address), out_extent.width, out_extent.height);
		std::fflush(stdout);
	}
#ifdef KYTY_LOCAL_VULKAN_RECORDING
	LocalVulkanRecording::Drain(); // (como gbuf-captura: lo grabado antes, antes de las barreras de la caché)
#endif
	const ImageSubresourceRange range {level, 1, layer, 1};
	{
		// (whatever wrote the image, and this dispatch, before the copy)
		vk::MemoryBarrier2 mb {};
		mb.srcStageMask  = vk::PipelineStageFlagBits2::eAllCommands;
		mb.srcAccessMask = vk::AccessFlagBits2::eMemoryWrite;
		mb.dstStageMask  = vk::PipelineStageFlagBits2::eTransfer;
		mb.dstAccessMask = vk::AccessFlagBits2::eTransferRead;
		vk::DependencyInfo dependency {};
		dependency.memoryBarrierCount = 1;
		dependency.pMemoryBarriers    = &mb;
		command.pipelineBarrier2(dependency);
	}
	image.Transit(vk::ImageLayout::eTransferSrcOptimal, vk::AccessFlagBits2::eTransferRead, range, command);
	const auto barrier = [&](vk::ImageLayout from, vk::ImageLayout to, vk::PipelineStageFlags2 src_stage, vk::AccessFlags2 src_access,
	                         vk::PipelineStageFlags2 dst_stage, vk::AccessFlags2 dst_access) {
		vk::ImageMemoryBarrier2 b {};
		b.srcStageMask        = src_stage;
		b.srcAccessMask       = src_access;
		b.dstStageMask        = dst_stage;
		b.dstAccessMask       = dst_access;
		b.oldLayout           = from;
		b.newLayout           = to;
		b.srcQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED;
		b.dstQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED;
		b.image               = vk::Image(g_guide.image);
		b.subresourceRange    = vk::ImageSubresourceRange {vk::ImageAspectFlagBits::eColor, 0, 1, 0, 1};
		vk::DependencyInfo dependency {};
		dependency.imageMemoryBarrierCount = 1;
		dependency.pImageMemoryBarriers    = &b;
		command.pipelineBarrier2(dependency);
	};
	barrier(g_guide.layout, vk::ImageLayout::eTransferDstOptimal, vk::PipelineStageFlagBits2::eAllCommands, vk::AccessFlagBits2::eShaderRead,
	        vk::PipelineStageFlagBits2::eTransfer, vk::AccessFlagBits2::eTransferWrite);
	vk::ImageCopy copy {};
	copy.srcSubresource = vk::ImageSubresourceLayers {vk::ImageAspectFlagBits::eColor, level, layer, 1};
	copy.dstSubresource = vk::ImageSubresourceLayers {vk::ImageAspectFlagBits::eColor, 0, 0, 1};
	copy.extent         = vk::Extent3D {extent.width, extent.height, 1};
	command.copyImage(image.backing.image, vk::ImageLayout::eTransferSrcOptimal, vk::Image(g_guide.image), vk::ImageLayout::eTransferDstOptimal, 1,
	                  &copy);
	barrier(vk::ImageLayout::eTransferDstOptimal, vk::ImageLayout::eShaderReadOnlyOptimal, vk::PipelineStageFlagBits2::eTransfer,
	        vk::AccessFlagBits2::eTransferWrite, vk::PipelineStageFlagBits2::eAllCommands, vk::AccessFlagBits2::eShaderRead);
	g_guide.layout = vk::ImageLayout::eShaderReadOnlyOptimal;
	const vk::ImageLayout back = binding.layout == vk::ImageLayout::eUndefined ? vk::ImageLayout::eGeneral : binding.layout;
	image.Transit(back, vk::AccessFlagBits2::eShaderRead | vk::AccessFlagBits2::eShaderWrite, range, command);
	g_guide.used_slot = slot;
	g_guide.status.store("copied", std::memory_order_relaxed);
	g_guide.frame.store(frame, std::memory_order_release);
	if (!g_guide.first_copy_logged) {
		g_guide.first_copy_logged = true;
		std::printf("RT reflections: guide copied (first time, frame %llu): %ux%u from CS %016llx slot %d @0x%llx, after %u runs without a slot\n",
		            static_cast<unsigned long long>(frame), extent.width, extent.height, static_cast<unsigned long long>(cs_hash), slot,
		            static_cast<unsigned long long>(binding.desc.info.data.address), g_guide.misses);
		std::fflush(stdout);
	}
}

const char* RtReflGuideStatus() { return g_guide.status.load(std::memory_order_relaxed); }

bool RtReflGetGuide(RtReflGuide& out) {
	std::lock_guard lock(g_guide.mutex);
	const uint64_t  taken = g_guide.frame.load(std::memory_order_acquire);
	const uint64_t  now   = GbufFrame();
	if (taken == ~0ull || now > taken + 1 || g_guide.view == nullptr) {
		const char* st = g_guide.status.load(std::memory_order_relaxed);
		if (taken != ~0ull && now > taken + 1 && st != nullptr && std::strcmp(st, "copied") == 0)
			g_guide.status.store("the last copy is older than one flip (the lighting did not run)", std::memory_order_relaxed);
		return false;
	}
	out.view     = g_guide.view;
	out.extent   = g_guide.extent;
	out.cs       = g_guide.hash;
	out.producer = g_guide.producer;
	out.slot     = g_guide.used_slot;
	return true;
}

} // namespace Libs::Graphics::FrameGen
