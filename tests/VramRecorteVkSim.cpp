// Traído de todojuegos67-bot/kytyps5 (GPL-2). (vram-recorte) Vulkan REAL (lavapipe): una imagen recortada (niveles
// [T, N) como la crea Image::Image) frente a la entera (N niveles), con las MISMAS copias por nivel que hace el emulador,
// traducidas por VramRecorte::MapCopies (la que usa Image::Upload). Para cada formato (RGBA8, BC1, BC7 si los hay),
// tamanos raros y cada recorte: se sube lo mismo a las dos, se lee cada nivel l >= T de la entera y el nivel l - T de la
// recortada y tienen que ser iguales byte a byte; las barreras por nivel van por VkLevel y las vistas empiezan en
// base - T. Ademas la memoria: lo que pide el driver para la recortada frente a la entera.
//   g++ -O2 -std=c++20 -I src -I 3rdparty/Vulkan-Headers/include tests/VramRecorteVkSim.cpp -o /tmp/vrvk -lvulkan
//   VK_ICD_FILENAMES=/opt/lavapipe/lvp_icd.json /tmp/vrvk
#include "local/vram-recorte.h"

#include <vulkan/vulkan.h>

#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <random>
#include <vector>

static VkInstance       inst;
static VkPhysicalDevice pd;
static VkDevice         dev;
static VkQueue          queue;
static uint32_t         qfam = 0;
static VkCommandPool    pool;
static int              g_fail = 0;

#define VK(x)                                                                                                               \
	do {                                                                                                                    \
		VkResult r_ = (x);                                                                                                  \
		if (r_ != VK_SUCCESS) {                                                                                             \
			std::printf("VK fallo %d en %s:%d\n", r_, __FILE__, __LINE__);                                                \
			std::exit(2);                                                                                                   \
		}                                                                                                                   \
	} while (0)

static uint32_t MemType(uint32_t bits, VkMemoryPropertyFlags want) {
	VkPhysicalDeviceMemoryProperties mp;
	vkGetPhysicalDeviceMemoryProperties(pd, &mp);
	for (uint32_t i = 0; i < mp.memoryTypeCount; ++i)
		if ((bits & (1u << i)) && (mp.memoryTypes[i].propertyFlags & want) == want) return i;
	std::exit(3);
}

struct Buf {
	VkBuffer       b;
	VkDeviceMemory m;
	void*          p;
};
static Buf MakeBuf(VkDeviceSize size) {
	Buf                x {};
	VkBufferCreateInfo bi {VK_STRUCTURE_TYPE_BUFFER_CREATE_INFO};
	bi.size  = size;
	bi.usage = VK_BUFFER_USAGE_TRANSFER_SRC_BIT | VK_BUFFER_USAGE_TRANSFER_DST_BIT;
	VK(vkCreateBuffer(dev, &bi, nullptr, &x.b));
	VkMemoryRequirements mr;
	vkGetBufferMemoryRequirements(dev, x.b, &mr);
	VkMemoryAllocateInfo ai {VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO};
	ai.allocationSize  = mr.size;
	ai.memoryTypeIndex = MemType(mr.memoryTypeBits, VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT | VK_MEMORY_PROPERTY_HOST_COHERENT_BIT);
	VK(vkAllocateMemory(dev, &ai, nullptr, &x.m));
	VK(vkBindBufferMemory(dev, x.b, x.m, 0));
	VK(vkMapMemory(dev, x.m, 0, VK_WHOLE_SIZE, 0, &x.p));
	return x;
}
static void FreeBuf(Buf& x) {
	vkUnmapMemory(dev, x.m);
	vkDestroyBuffer(dev, x.b, nullptr);
	vkFreeMemory(dev, x.m, nullptr);
}

struct Img {
	VkImage        i;
	VkDeviceMemory m;
	VkDeviceSize   size;
	uint32_t       levels;
};
static Img MakeImg(VkFormat f, uint32_t w, uint32_t h, uint32_t levels) {
	Img               x {};
	VkImageCreateInfo ci {VK_STRUCTURE_TYPE_IMAGE_CREATE_INFO};
	ci.imageType     = VK_IMAGE_TYPE_2D;
	ci.format        = f;
	ci.extent        = {w, h, 1};
	ci.mipLevels     = levels;
	ci.arrayLayers   = 1;
	ci.samples       = VK_SAMPLE_COUNT_1_BIT;
	ci.tiling        = VK_IMAGE_TILING_OPTIMAL;
	ci.usage         = VK_IMAGE_USAGE_SAMPLED_BIT | VK_IMAGE_USAGE_TRANSFER_DST_BIT | VK_IMAGE_USAGE_TRANSFER_SRC_BIT;
	ci.initialLayout = VK_IMAGE_LAYOUT_UNDEFINED;
	VK(vkCreateImage(dev, &ci, nullptr, &x.i));
	VkMemoryRequirements mr;
	vkGetImageMemoryRequirements(dev, x.i, &mr);
	VkMemoryAllocateInfo ai {VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO};
	ai.allocationSize  = mr.size;
	ai.memoryTypeIndex = MemType(mr.memoryTypeBits, 0);
	VK(vkAllocateMemory(dev, &ai, nullptr, &x.m));
	VK(vkBindImageMemory(dev, x.i, x.m, 0));
	x.size   = mr.size;
	x.levels = levels;
	return x;
}
static void FreeImg(Img& x) {
	vkDestroyImage(dev, x.i, nullptr);
	vkFreeMemory(dev, x.m, nullptr);
}

static VkCommandBuffer Begin() {
	VkCommandBufferAllocateInfo ai {VK_STRUCTURE_TYPE_COMMAND_BUFFER_ALLOCATE_INFO};
	ai.commandPool        = pool;
	ai.level              = VK_COMMAND_BUFFER_LEVEL_PRIMARY;
	ai.commandBufferCount = 1;
	VkCommandBuffer cb;
	VK(vkAllocateCommandBuffers(dev, &ai, &cb));
	VkCommandBufferBeginInfo bi {VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO};
	VK(vkBeginCommandBuffer(cb, &bi));
	return cb;
}
static void End(VkCommandBuffer cb) {
	VK(vkEndCommandBuffer(cb));
	VkSubmitInfo si {VK_STRUCTURE_TYPE_SUBMIT_INFO};
	si.commandBufferCount = 1;
	si.pCommandBuffers    = &cb;
	VK(vkQueueSubmit(queue, 1, &si, VK_NULL_HANDLE));
	VK(vkQueueWaitIdle(queue));
	vkFreeCommandBuffers(dev, pool, 1, &cb);
}

// Barrera de un nivel del juego `level` (de una imagen con recorte `trim`), como Image::GetBarriers: por VkLevel.
static void LevelBarrier(VkCommandBuffer cb, const Img& im, uint32_t trim, uint32_t level, VkImageLayout from, VkImageLayout to) {
	uint32_t vk = 0;
	if (!VramRecorte::VkLevel(level, trim, im.levels, vk)) return;
	VkImageMemoryBarrier b {VK_STRUCTURE_TYPE_IMAGE_MEMORY_BARRIER};
	b.srcAccessMask       = VK_ACCESS_MEMORY_WRITE_BIT;
	b.dstAccessMask       = VK_ACCESS_MEMORY_READ_BIT | VK_ACCESS_MEMORY_WRITE_BIT;
	b.oldLayout           = from;
	b.newLayout           = to;
	b.srcQueueFamilyIndex = b.dstQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED;
	b.image               = im.i;
	b.subresourceRange    = {VK_IMAGE_ASPECT_COLOR_BIT, vk, 1, 0, 1};
	vkCmdPipelineBarrier(cb, VK_PIPELINE_STAGE_ALL_COMMANDS_BIT, VK_PIPELINE_STAGE_ALL_COMMANDS_BIT, 0, 0, nullptr, 0, nullptr,
	                     1, &b);
}

struct Fmt {
	VkFormat    f;
	const char* name;
	uint32_t    block; // texels por lado de bloque
	uint32_t    bytes; // bytes por bloque (o texel)
};

int main() {
	VkApplicationInfo app {VK_STRUCTURE_TYPE_APPLICATION_INFO};
	app.apiVersion = VK_API_VERSION_1_2;
	VkInstanceCreateInfo ic {VK_STRUCTURE_TYPE_INSTANCE_CREATE_INFO};
	ic.pApplicationInfo = &app;
	VK(vkCreateInstance(&ic, nullptr, &inst));
	uint32_t n = 1;
	VkResult er = vkEnumeratePhysicalDevices(inst, &n, &pd);
	if (n == 0 || (er != VK_SUCCESS && er != VK_INCOMPLETE)) return std::printf("sin dispositivo Vulkan\n"), 2;
	VkPhysicalDeviceProperties props;
	vkGetPhysicalDeviceProperties(pd, &props);
	float                   prio = 1;
	VkDeviceQueueCreateInfo qi {VK_STRUCTURE_TYPE_DEVICE_QUEUE_CREATE_INFO};
	qi.queueFamilyIndex = qfam;
	qi.queueCount       = 1;
	qi.pQueuePriorities = &prio;
	VkPhysicalDeviceFeatures feats {};
	vkGetPhysicalDeviceFeatures(pd, &feats);
	VkPhysicalDeviceFeatures want {};
	want.textureCompressionBC = feats.textureCompressionBC;
	VkDeviceCreateInfo dc {VK_STRUCTURE_TYPE_DEVICE_CREATE_INFO};
	dc.queueCreateInfoCount = 1;
	dc.pQueueCreateInfos    = &qi;
	dc.pEnabledFeatures     = &want;
	VK(vkCreateDevice(pd, &dc, nullptr, &dev));
	vkGetDeviceQueue(dev, qfam, 0, &queue);
	VkCommandPoolCreateInfo pc {VK_STRUCTURE_TYPE_COMMAND_POOL_CREATE_INFO};
	pc.queueFamilyIndex = qfam;
	VK(vkCreateCommandPool(dev, &pc, nullptr, &pool));
	std::printf("dispositivo: %s (BC %s)\n", props.deviceName, feats.textureCompressionBC ? "si" : "no");

	std::vector<Fmt> fmts {{VK_FORMAT_R8G8B8A8_UNORM, "RGBA8", 1, 4}};
	if (feats.textureCompressionBC) {
		fmts.push_back({VK_FORMAT_BC1_RGBA_UNORM_BLOCK, "BC1", 4, 8});
		fmts.push_back({VK_FORMAT_BC7_UNORM_BLOCK, "BC7", 4, 16});
	}
	std::mt19937_64 rng(7);
	const uint32_t  sizes[][2] = {{1024, 1024}, {1000, 700}, {512, 64}, {37, 300}, {256, 256}, {2048, 8}};
	uint64_t        cases = 0, levels_cmp = 0, views = 0;
	for (const auto& fm: fmts) {
		VkDeviceSize full_mem = 0, trim_mem = 0;
		for (const auto& sz: sizes) {
			const uint32_t w = sz[0], h = sz[1];
			uint32_t       levels = 1;
			while ((std::max(w, h) >> levels) != 0) ++levels;
			// Las copias por nivel del emulador (TextureBuildImageCopies: una por nivel, extension del nivel).
			std::vector<VkBufferImageCopy> copies;
			VkDeviceSize                    off = 0;
			for (uint32_t l = 0; l < levels; ++l) {
				const uint32_t lw = std::max(w >> l, 1u), lh = std::max(h >> l, 1u);
				const uint32_t bw = (lw + fm.block - 1) / fm.block, bh = (lh + fm.block - 1) / fm.block;
				VkBufferImageCopy c {};
				c.bufferOffset      = off;
				c.imageSubresource  = {VK_IMAGE_ASPECT_COLOR_BIT, l, 0, 1};
				c.imageExtent       = {lw, lh, 1};
				copies.push_back(c);
				off += VkDeviceSize {bw} * bh * fm.bytes;
				off = (off + 15) & ~VkDeviceSize {15};
			}
			Buf src = MakeBuf(off), dst_a = MakeBuf(off), dst_b = MakeBuf(off);
			for (VkDeviceSize i = 0; i < off; i += 8) {
				const uint64_t v = rng();
				std::memcpy(static_cast<uint8_t*>(src.p) + i, &v, std::min<VkDeviceSize>(8, off - i));
			}
			for (uint32_t trim = 1; trim < levels; ++trim, ++cases) {
				// Como Image::Image con recorte: extension del nivel `trim`, niveles [trim, levels).
				Img full = MakeImg(fm.f, w, h, levels);
				Img cut  = MakeImg(fm.f, std::max(w >> trim, 1u), std::max(h >> trim, 1u), levels - trim);
				full_mem += full.size, trim_mem += cut.size;
				std::vector<VkBufferImageCopy> mapped(copies.size());
				mapped.resize(VramRecorte::MapCopies(copies.data(), copies.size(), trim, cut.levels, mapped.data()));
				if (mapped.size() != levels - trim) g_fail++, std::printf("FALLO: %zu copias tras recortar\n", mapped.size());
				// (VRVK_FALLO=1: error metido, el nivel mas pequeno no se sube a la recortada; tiene que salir distinto)
				static const bool fallo = std::getenv("VRVK_FALLO") != nullptr;
				if (fallo && mapped.size() >= 2) mapped.pop_back();
				VkCommandBuffer cb = Begin();
				for (uint32_t l = 0; l < levels; ++l) {
					LevelBarrier(cb, full, 0, l, VK_IMAGE_LAYOUT_UNDEFINED, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL);
					LevelBarrier(cb, cut, trim, l, VK_IMAGE_LAYOUT_UNDEFINED, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL);
				}
				vkCmdCopyBufferToImage(cb, src.b, full.i, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, static_cast<uint32_t>(copies.size()),
				                       copies.data());
				vkCmdCopyBufferToImage(cb, src.b, cut.i, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, static_cast<uint32_t>(mapped.size()),
				                       mapped.data());
				for (uint32_t l = 0; l < levels; ++l) {
					LevelBarrier(cb, full, 0, l, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL);
					LevelBarrier(cb, cut, trim, l, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL);
				}
				std::memset(dst_a.p, 0xAA, off);
				std::memset(dst_b.p, 0x55, off);
				// Lectura de cada nivel l >= trim: de la entera tal cual, de la recortada traducida (Image::Download).
				std::vector<VkBufferImageCopy> back_full(copies.begin() + trim, copies.end());
				std::vector<VkBufferImageCopy> back_cut(back_full.size());
				back_cut.resize(VramRecorte::MapCopies(back_full.data(), back_full.size(), trim, cut.levels, back_cut.data()));
				vkCmdCopyImageToBuffer(cb, full.i, VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL, dst_a.b, static_cast<uint32_t>(back_full.size()),
				                       back_full.data());
				vkCmdCopyImageToBuffer(cb, cut.i, VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL, dst_b.b, static_cast<uint32_t>(back_cut.size()),
				                       back_cut.data());
				End(cb);
				for (uint32_t l = trim; l < levels; ++l, ++levels_cmp) {
					const VkDeviceSize b = copies[l].bufferOffset;
					const VkDeviceSize e = l + 1 < levels ? copies[l + 1].bufferOffset : off;
					// (los bytes del nivel, sin el relleno de alineacion)
					const uint32_t     lw = std::max(w >> l, 1u), lh = std::max(h >> l, 1u);
					const VkDeviceSize len = VkDeviceSize {(lw + fm.block - 1) / fm.block} * ((lh + fm.block - 1) / fm.block) * fm.bytes;
					(void)e;
					if (std::memcmp(static_cast<uint8_t*>(dst_a.p) + b, static_cast<uint8_t*>(dst_b.p) + b, len) != 0 ||
					    std::memcmp(static_cast<uint8_t*>(dst_a.p) + b, static_cast<uint8_t*>(src.p) + b, len) != 0) {
						if (++g_fail <= 10) std::printf("FALLO %s %ux%u recorte %u nivel %u: distinto\n", fm.name, w, h, trim, l);
					}
				}
				// Vistas desde cada base >= trim, en base - trim (FindView).
				for (uint32_t base = trim; base < levels; ++base, ++views) {
					VkImageViewCreateInfo vi {VK_STRUCTURE_TYPE_IMAGE_VIEW_CREATE_INFO};
					vi.image            = cut.i;
					vi.viewType         = VK_IMAGE_VIEW_TYPE_2D;
					vi.format           = fm.f;
					vi.subresourceRange = {VK_IMAGE_ASPECT_COLOR_BIT, base - trim, levels - base, 0, 1};
					VkImageView v;
					VK(vkCreateImageView(dev, &vi, nullptr, &v));
					vkDestroyImageView(dev, v, nullptr);
				}
				FreeImg(full);
				FreeImg(cut);
			}
			FreeBuf(src), FreeBuf(dst_a), FreeBuf(dst_b);
		}
		std::printf("%s: memoria del driver, todas las enteras %.1f MiB, las recortadas %.1f MiB (%.1f %%)\n", fm.name,
		            full_mem / 1048576.0, trim_mem / 1048576.0, 100.0 * static_cast<double>(trim_mem) / static_cast<double>(full_mem));
	}
	std::printf("%llu imagenes recortadas, %llu niveles comparados byte a byte, %llu vistas: %s\n", (unsigned long long)cases,
	            (unsigned long long)levels_cmp, (unsigned long long)views, g_fail == 0 ? "0 fallos" : "FALLOS");
	vkDestroyCommandPool(dev, pool, nullptr);
	vkDestroyDevice(dev, nullptr);
	vkDestroyInstance(inst, nullptr);
	return g_fail == 0 ? 0 : 1;
}
