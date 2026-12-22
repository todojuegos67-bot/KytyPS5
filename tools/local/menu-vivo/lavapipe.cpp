// (menu-22) FgVivo::Cambiador con Vulkan de verdad (lavapipe, VK_EXT_headless_surface): cada cambio rehace el swapchain, sus
// vistas y semaforos, las copias "sin interfaz" de la FG y los blancos de la 3D al tamano nuevo, presentando entre medias.
// Cuenta cada objeto y mide la memoria del proceso y la pedida a Vulkan: tras N cambios, la de recien arrancado.
//   VK_ICD_FILENAMES=/usr/share/vulkan/icd.d/lvp_icd.json lavapipe [cambios]
#include "local/fg-vivo.h"

#include <vulkan/vulkan.h>

#include <algorithm>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <map>
#include <random>
#include <vector>

#define VK(x) Bien((x), __LINE__, #x)
static void Bien(VkResult r, int linea, const char* que) {
	if (r == VK_SUCCESS || r == VK_SUBOPTIMAL_KHR) return;
	std::printf("FALLO linea %d: VkResult %d en %s\n", linea, r, que);
	std::exit(1);
}

namespace {
using namespace FgVivo;
std::mt19937_64 g_azar {22};
VkInstance       g_i;
VkPhysicalDevice g_p;
VkDevice         g_d;
VkQueue          g_q;
VkSurfaceKHR     g_s;
VkCommandPool    g_pool;
std::map<const char*, int64_t> g_vivos; // por tipo
uint64_t                       g_bytes = 0;

struct Img { VkImage i {}; VkDeviceMemory m {}; VkDeviceSize n = 0; };
Img CrearImagen(uint32_t w, uint32_t h, VkFormat f) {
	Img               r;
	VkImageCreateInfo c {VK_STRUCTURE_TYPE_IMAGE_CREATE_INFO};
	c.imageType = VK_IMAGE_TYPE_2D, c.format = f, c.extent = {w, h, 1}, c.mipLevels = c.arrayLayers = 1, c.samples = VK_SAMPLE_COUNT_1_BIT;
	c.usage = VK_IMAGE_USAGE_TRANSFER_SRC_BIT | VK_IMAGE_USAGE_TRANSFER_DST_BIT;
	VK(vkCreateImage(g_d, &c, nullptr, &r.i));
	VkMemoryRequirements q;
	vkGetImageMemoryRequirements(g_d, r.i, &q);
	VkMemoryAllocateInfo a {VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO, nullptr, q.size, static_cast<uint32_t>(__builtin_ctz(q.memoryTypeBits))};
	VK(vkAllocateMemory(g_d, &a, nullptr, &r.m));
	VK(vkBindImageMemory(g_d, r.i, r.m, 0));
	r.n = q.size, g_bytes += q.size, ++g_vivos["imagenes"];
	return r;
}
void Soltar(Img& r) {
	vkDestroyImage(g_d, r.i, nullptr), vkFreeMemory(g_d, r.m, nullptr);
	g_bytes -= r.n, --g_vivos["imagenes"], r = {};
}

struct Ops {
	VkSwapchainKHR           sc {};
	std::vector<VkImage>     imagenes;
	std::vector<VkImageView> vistas;
	std::vector<VkSemaphore> tomar, hecho;
	std::vector<VkCommandBuffer> cmds;
	std::vector<VkFence>     vallas;
	std::vector<Img>         fg; // (contexto y copias de la FG: perezosas)
	Img                      blancos[3];
	uint32_t                 alto = 0, turno = 0;
	Modo                     modo;
	bool                     falla = false;

	void Blancos(uint32_t h) { // (la 3D: como la cache, los de antes tras la GPU)
		if (h == alto) return;
		VK(vkDeviceWaitIdle(g_d));
		for (auto& b: blancos)
			if (b.i != VK_NULL_HANDLE) ::Soltar(b);
		for (auto& b: blancos) b = CrearImagen(h * 16 / 9, h, VK_FORMAT_R8G8B8A8_UNORM);
		alto = h;
	}
	bool VentanaLista() const { return true; }
	void Parar(const Modo&) { VK(vkQueueWaitIdle(g_q)); for (auto& i: fg) ::Soltar(i); fg.clear(); }
	void DestruirSwapchain() {
		VK(vkDeviceWaitIdle(g_d));
		for (auto v: vistas) vkDestroyImageView(g_d, v, nullptr), --g_vivos["vistas"];
		for (auto* l: {&tomar, &hecho}) { for (auto s: *l) vkDestroySemaphore(g_d, s, nullptr), --g_vivos["semaforos"]; l->clear(); }
		for (auto f: vallas) vkDestroyFence(g_d, f, nullptr), --g_vivos["vallas"];
		if (!cmds.empty()) vkFreeCommandBuffers(g_d, g_pool, static_cast<uint32_t>(cmds.size()), cmds.data()), g_vivos["ordenes"] -= static_cast<int64_t>(cmds.size());
		if (sc != VK_NULL_HANDLE) vkDestroySwapchainKHR(g_d, sc, nullptr), --g_vivos["swapchains"];
		vistas.clear(), vallas.clear(), cmds.clear(), imagenes.clear(), sc = VK_NULL_HANDLE;
	}
	void Soltar(Motor) {}
	bool Preparar(const Modo& m) { return !(falla && m != Modo {} && g_azar() % 4 == 0); }
	Creado CrearSwapchain(const Modo& m) {
		VkSurfaceCapabilitiesKHR k;
		VK(vkGetPhysicalDeviceSurfaceCapabilitiesKHR(g_p, g_s, &k));
		VkSwapchainCreateInfoKHR c {VK_STRUCTURE_TYPE_SWAPCHAIN_CREATE_INFO_KHR};
		c.surface = g_s, c.minImageCount = std::max(k.minImageCount, m.cola_corta ? 2u : 3u), c.imageFormat = VK_FORMAT_B8G8R8A8_UNORM;
		c.imageExtent = {1280, 720}, c.imageArrayLayers = 1, c.imageUsage = VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT | VK_IMAGE_USAGE_TRANSFER_DST_BIT;
		c.preTransform = k.currentTransform, c.compositeAlpha = VK_COMPOSITE_ALPHA_OPAQUE_BIT_KHR, c.presentMode = VK_PRESENT_MODE_FIFO_KHR;
		if (m.presentar == 2) { // (si la superficie lo da)
			uint32_t n = 8; VkPresentModeKHR pm[8];
			(void)vkGetPhysicalDeviceSurfacePresentModesKHR(g_p, g_s, &n, pm);
			for (uint32_t i = 0; i < n; ++i) if (pm[i] == VK_PRESENT_MODE_IMMEDIATE_KHR) c.presentMode = pm[i];
		}
		VK(vkCreateSwapchainKHR(g_d, &c, nullptr, &sc)), ++g_vivos["swapchains"];
		if (falla && m != Modo {} && g_azar() % 4 == 0) return Creado::No; // (a medio crear)
		uint32_t n = 0;
		VK(vkGetSwapchainImagesKHR(g_d, sc, &n, nullptr));
		imagenes.resize(n);
		VK(vkGetSwapchainImagesKHR(g_d, sc, &n, imagenes.data()));
		for (auto i: imagenes) {
			VkImageViewCreateInfo v {VK_STRUCTURE_TYPE_IMAGE_VIEW_CREATE_INFO};
			v.image = i, v.viewType = VK_IMAGE_VIEW_TYPE_2D, v.format = VK_FORMAT_B8G8R8A8_UNORM, v.subresourceRange = {VK_IMAGE_ASPECT_COLOR_BIT, 0, 1, 0, 1};
			vistas.emplace_back(), VK(vkCreateImageView(g_d, &v, nullptr, &vistas.back())), ++g_vivos["vistas"];
			const VkSemaphoreCreateInfo s {VK_STRUCTURE_TYPE_SEMAPHORE_CREATE_INFO};
			for (auto* l: {&tomar, &hecho}) l->emplace_back(), VK(vkCreateSemaphore(g_d, &s, nullptr, &l->back())), ++g_vivos["semaforos"];
			const VkFenceCreateInfo f {VK_STRUCTURE_TYPE_FENCE_CREATE_INFO, nullptr, VK_FENCE_CREATE_SIGNALED_BIT};
			vallas.emplace_back(), VK(vkCreateFence(g_d, &f, nullptr, &vallas.back())), ++g_vivos["vallas"];
		}
		cmds.resize(n);
		const VkCommandBufferAllocateInfo a {VK_STRUCTURE_TYPE_COMMAND_BUFFER_ALLOCATE_INFO, nullptr, g_pool, VK_COMMAND_BUFFER_LEVEL_PRIMARY, n};
		VK(vkAllocateCommandBuffers(g_d, &a, cmds.data())), g_vivos["ordenes"] += n;
		modo = m, turno = 0;
		return Creado::Si;
	}
	bool Ajustar(const Modo& m) { return modo = m, true; }
	void Presentar() {
		if (modo.motor != Motor::Ninguno && fg.empty())
			for (int i = 0; i < modo.generados + 1; ++i) fg.push_back(CrearImagen(1280, 720, VK_FORMAT_B8G8R8A8_UNORM));
		const uint32_t t = turno++ % static_cast<uint32_t>(imagenes.size());
		VK(vkWaitForFences(g_d, 1, &vallas[t], VK_TRUE, UINT64_MAX)), VK(vkResetFences(g_d, 1, &vallas[t]));
		uint32_t i = 0;
		VK(vkAcquireNextImageKHR(g_d, sc, UINT64_MAX, tomar[t], VK_NULL_HANDLE, &i));
		const VkCommandBufferBeginInfo b {VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO};
		VK(vkBeginCommandBuffer(cmds[t], &b));
		const auto pasar = [&](VkImage img, VkImageLayout de, VkImageLayout a) {
			VkImageMemoryBarrier m {VK_STRUCTURE_TYPE_IMAGE_MEMORY_BARRIER};
			m.oldLayout = de, m.newLayout = a, m.srcAccessMask = m.dstAccessMask = VK_ACCESS_TRANSFER_WRITE_BIT | VK_ACCESS_TRANSFER_READ_BIT;
			m.srcQueueFamilyIndex = m.dstQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED, m.image = img, m.subresourceRange = {VK_IMAGE_ASPECT_COLOR_BIT, 0, 1, 0, 1};
			vkCmdPipelineBarrier(cmds[t], VK_PIPELINE_STAGE_ALL_COMMANDS_BIT, VK_PIPELINE_STAGE_ALL_COMMANDS_BIT, 0, 0, nullptr, 0, nullptr, 1, &m);
		};
		const VkClearColorValue       color {{0.2f, 0.3f, 0.4f, 1.0f}};
		const VkImageSubresourceRange todo {VK_IMAGE_ASPECT_COLOR_BIT, 0, 1, 0, 1};
		VkImageBlit                   copia {};
		copia.srcSubresource = copia.dstSubresource = {VK_IMAGE_ASPECT_COLOR_BIT, 0, 0, 1};
		copia.srcOffsets[1] = {static_cast<int32_t>(alto * 16 / 9), static_cast<int32_t>(alto), 1}, copia.dstOffsets[1] = {1280, 720, 1};
		pasar(blancos[0].i, VK_IMAGE_LAYOUT_UNDEFINED, VK_IMAGE_LAYOUT_GENERAL);
		vkCmdClearColorImage(cmds[t], blancos[0].i, VK_IMAGE_LAYOUT_GENERAL, &color, 1, &todo);
		pasar(blancos[0].i, VK_IMAGE_LAYOUT_GENERAL, VK_IMAGE_LAYOUT_GENERAL);
		for (auto& x: fg) pasar(x.i, VK_IMAGE_LAYOUT_UNDEFINED, VK_IMAGE_LAYOUT_GENERAL), vkCmdBlitImage(cmds[t], blancos[0].i, VK_IMAGE_LAYOUT_GENERAL, x.i, VK_IMAGE_LAYOUT_GENERAL, 1, &copia, VK_FILTER_NEAREST);
		pasar(imagenes[i], VK_IMAGE_LAYOUT_UNDEFINED, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL);
		vkCmdBlitImage(cmds[t], blancos[0].i, VK_IMAGE_LAYOUT_GENERAL, imagenes[i], VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, 1, &copia, VK_FILTER_NEAREST);
		pasar(imagenes[i], VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, VK_IMAGE_LAYOUT_PRESENT_SRC_KHR);
		VK(vkEndCommandBuffer(cmds[t]));
		const VkPipelineStageFlags donde = VK_PIPELINE_STAGE_ALL_COMMANDS_BIT;
		VkSubmitInfo s {VK_STRUCTURE_TYPE_SUBMIT_INFO, nullptr, 1, &tomar[t], &donde, 1, &cmds[t], 1, &hecho[i]};
		VK(vkQueueSubmit(g_q, 1, &s, vallas[t]));
		VkPresentInfoKHR p {VK_STRUCTURE_TYPE_PRESENT_INFO_KHR, nullptr, 1, &hecho[i], 1, &sc, &i, nullptr};
		VK(vkQueuePresentKHR(g_q, &p));
	}
};

long Residente() { // KiB
	long  kb = 0;
	FILE* f  = std::fopen("/proc/self/status", "r");
	char  l[256];
	while (f != nullptr && std::fgets(l, sizeof(l), f) != nullptr)
		if (std::sscanf(l, "VmRSS: %ld", &kb) == 1) break;
	if (f != nullptr) std::fclose(f);
	return kb;
}
} // namespace

int main(int argc, char** argv) {
	const int               cambios = argc > 1 ? std::atoi(argv[1]) : 2000;
	const VkApplicationInfo app {VK_STRUCTURE_TYPE_APPLICATION_INFO, nullptr, "menu-vivo", 1, nullptr, 0, VK_API_VERSION_1_1};
	const char*             ei[] = {VK_KHR_SURFACE_EXTENSION_NAME, VK_EXT_HEADLESS_SURFACE_EXTENSION_NAME};
	VkInstanceCreateInfo    ic {VK_STRUCTURE_TYPE_INSTANCE_CREATE_INFO};
	ic.pApplicationInfo = &app, ic.enabledExtensionCount = 2, ic.ppEnabledExtensionNames = ei;
	VK(vkCreateInstance(&ic, nullptr, &g_i));
	uint32_t n = 1;
	(void)vkEnumeratePhysicalDevices(g_i, &n, &g_p);
	const float                   prioridad = 1.0f;
	const VkDeviceQueueCreateInfo qc {VK_STRUCTURE_TYPE_DEVICE_QUEUE_CREATE_INFO, nullptr, 0, 0, 1, &prioridad};
	const char*                   ed[] = {VK_KHR_SWAPCHAIN_EXTENSION_NAME};
	VkDeviceCreateInfo            dc {VK_STRUCTURE_TYPE_DEVICE_CREATE_INFO};
	dc.queueCreateInfoCount = 1, dc.pQueueCreateInfos = &qc, dc.enabledExtensionCount = 1, dc.ppEnabledExtensionNames = ed;
	VK(vkCreateDevice(g_p, &dc, nullptr, &g_d));
	vkGetDeviceQueue(g_d, 0, 0, &g_q);
	const VkCommandPoolCreateInfo pc {VK_STRUCTURE_TYPE_COMMAND_POOL_CREATE_INFO, nullptr, VK_COMMAND_POOL_CREATE_RESET_COMMAND_BUFFER_BIT, 0};
	VK(vkCreateCommandPool(g_d, &pc, nullptr, &g_pool));
	const auto crear = reinterpret_cast<PFN_vkCreateHeadlessSurfaceEXT>(vkGetInstanceProcAddr(g_i, "vkCreateHeadlessSurfaceEXT"));
	const VkHeadlessSurfaceCreateInfoEXT hc {VK_STRUCTURE_TYPE_HEADLESS_SURFACE_CREATE_INFO_EXT};
	VK(crear(g_i, &hc, nullptr, &g_s));

	const Modo arranque; // (sin FG, 720p)
	Ops        ops;
	if (ops.CrearSwapchain(arranque) != Creado::Si) return 1;
	ops.Blancos(360);
	Cambiador<Ops> maquina(arranque);
	const auto     base = [&] {
		if (const auto r = maquina.Paso(ops, arranque); r != Resultado::Hecho && r != Resultado::Igual) std::printf("FALLO: no vuelve al arranque\n"), std::exit(1);
		ops.Blancos(360);
		for (int i = 0; i < 12; ++i) ops.Presentar();
	};
	base();
	const auto     vivos0 = g_vivos;
	const uint64_t bytes0 = g_bytes;
	long           calentado = 0;
	uint32_t       hechos = 0, vueltos = 0;
	for (int c = 0; c < cambios; ++c) {
		ops.falla = c % 3 == 0;
		Modo m;
		m.motor = static_cast<Motor>(g_azar() % 3), m.generados = m.motor == Motor::Ninguno ? 0 : 1 + static_cast<int>(g_azar() % 3);
		m.presentar = g_azar() % 2 != 0 ? 2 : 0, m.cola_corta = g_azar() % 3 == 0;
		const auto r = maquina.Paso(ops, m);
		r == Resultado::Hecho ? ++hechos : ++vueltos;
		static const uint32_t altos[] = {240, 360, 480, 540, 720};
		if (g_azar() % 2 != 0) ops.Blancos(altos[g_azar() % 5]);
		for (int i = static_cast<int>(g_azar() % 3); i >= 0; --i) ops.Presentar();
		if (c == cambios / 4) base(), calentado = Residente();
	}
	ops.falla = false;
	base();
	const long fin = Residente();
	if (g_vivos != vivos0 || g_bytes != bytes0) {
		for (const auto& [k, v]: g_vivos) std::printf("  %s: %lld\n", k, static_cast<long long>(v));
		return std::printf("FALLO: no quedan los objetos del arranque (%llu -> %llu bytes)\n", static_cast<unsigned long long>(bytes0), static_cast<unsigned long long>(g_bytes)), 1;
	}
	std::printf("lavapipe: %d cambios (%u hechos, %u vueltos o sin cambio); objetos y memoria de Vulkan, los del arranque; proceso %ld KiB en el cambio %d y %ld KiB al final\n",
	            cambios, hechos, vueltos, calentado, cambios / 4, fin);
	if (fin > calentado + 8192) return std::printf("FALLO: el proceso crece\n"), 1;
	ops.DestruirSwapchain();
	for (auto& b: ops.blancos) ::Soltar(b);
	for (const auto& [k, v]: g_vivos) if (v != 0) return std::printf("FALLO: quedan %lld %s\n", static_cast<long long>(v), k), 1;
	vkDestroyCommandPool(g_d, g_pool, nullptr), vkDestroySurfaceKHR(g_i, g_s, nullptr), vkDestroyDevice(g_d, nullptr), vkDestroyInstance(g_i, nullptr);
	return 0;
}
