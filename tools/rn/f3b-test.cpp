// Compilar (Linux, sin Vulkan real; K = 3rdparty con submodulos, cmake_config.h de mentira en -I):
//   clang++ -std=c++20 -DVK_NO_PROTOTYPES -I<cfg> -Isrc -Isrc/local -I$K/Vulkan-Headers/include -I$K/VulkanMemoryAllocator/include
//           -I$K/xxHash -I$K/fmt/include tools/rn/f3b-test.cpp src/native/rn-prepaso.cpp src/native/rn-sombras.cpp -lpthread
// Uso: f3b-test (sin argumentos). Sale 0 y escribe "RESULTADO OK" si todo cuadra.
// Prueba local del camino F3a -> F3b de DepthPrePass en el hilo del juego, con un Vulkan FALSO (las llamadas se cuentan) y la
// memoria del juego sintetica en el estado real del log 20261203-194612-894: la lectura limpia falla siempre (region marcada
// GPU), MALLA-NATIVA vacia, la camara NO se copia en la DCB del pase (la copia 0x912e60 va en la DCB de la vista: registro
// global). Comprueba: (1) sin estado dinamico publicado -> lista descartada pero puntos de inicio y fin registrados (el hilo
// de render aprende); (2) con estado dinamico -> lista grabada con sus draws, vertexOffset de la subida, stencil adjunto, y
// los dos puntos; (3) motivos: stencil TEST, poly offset, estado heredado, XPR (no indexado).
#include "native/rn/render-nativo.h"
#include "native/rn/rn-envio.h"
#include "native/rn/rn-sombras.h"
#include "native/rn/rn-prepaso.h"
#include <cstdio>
#include <cstring>
#include <vector>
namespace Libs::Graphics { bool HostMemoryRangeIsReadable(uint64_t, uint64_t) { return false; } }
namespace Libs::LibKernel::Memory {
bool TryReadGpuCleanBackingToHost(uint64_t, void*, uint64_t) { return false; }
bool TryReadBackingToHost(uint64_t a, void* o, uint64_t n) { std::memcpy(o, reinterpret_cast<const void*>(a), n); return true; }
}
uint64_t RnSombras::BufferHandle(void*) { return 0; }
// ---- Vulkan falso ----
static int n_draw = 0, n_begin_rendering = 0, n_bind = 0, n_stencil_att = 0;
static int32_t ult_voff = 0;
static uint32_t ult_count = 0;
static VkResult VKAPI_CALL fCreatePool(VkDevice, const VkCommandPoolCreateInfo*, const VkAllocationCallbacks*, VkCommandPool* p) { static uint64_t n = 1; *p = reinterpret_cast<VkCommandPool>(n++); return VK_SUCCESS; }
static VkResult VKAPI_CALL fAlloc(VkDevice, const VkCommandBufferAllocateInfo*, VkCommandBuffer* c) { static uint64_t n = 0x1000; *c = reinterpret_cast<VkCommandBuffer>(n++); return VK_SUCCESS; }
static VkResult VKAPI_CALL fBegin(VkCommandBuffer, const VkCommandBufferBeginInfo*) { return VK_SUCCESS; }
static VkResult VKAPI_CALL fEnd(VkCommandBuffer) { return VK_SUCCESS; }
static VkResult VKAPI_CALL fReset(VkDevice, VkCommandPool, VkCommandPoolResetFlags) { return VK_SUCCESS; }
static VkDeviceAddress VKAPI_CALL fBda(VkDevice, const VkBufferDeviceAddressInfo*) { return 0x10000; }
static void VKAPI_CALL fBeginR(VkCommandBuffer, const VkRenderingInfo* r) { ++n_begin_rendering; if (r->pStencilAttachment) ++n_stencil_att; }
static void VKAPI_CALL fEndR(VkCommandBuffer) {}
static void VKAPI_CALL fBindP(VkCommandBuffer, VkPipelineBindPoint, VkPipeline) { ++n_bind; }
static void VKAPI_CALL fPush(VkCommandBuffer, VkPipelineBindPoint, VkPipelineLayout, uint32_t, uint32_t, const VkWriteDescriptorSet*) {}
static void VKAPI_CALL fVp(VkCommandBuffer, uint32_t, uint32_t, const VkViewport*) {}
static void VKAPI_CALL fSc(VkCommandBuffer, uint32_t, uint32_t, const VkRect2D*) {}
static void VKAPI_CALL fB32(VkCommandBuffer, VkBool32) {}
static void VKAPI_CALL fCmp(VkCommandBuffer, VkCompareOp) {}
static void VKAPI_CALL fBias(VkCommandBuffer, float, float, float) {}
static void VKAPI_CALL fCull(VkCommandBuffer, VkCullModeFlags) {}
static void VKAPI_CALL fFace(VkCommandBuffer, VkFrontFace) {}
static void VKAPI_CALL fVb(VkCommandBuffer, uint32_t, uint32_t, const VkBuffer*, const VkDeviceSize*) {}
static void VKAPI_CALL fIb(VkCommandBuffer, VkBuffer, VkDeviceSize, VkIndexType) {}
static void VKAPI_CALL fPc(VkCommandBuffer, VkPipelineLayout, VkShaderStageFlags, uint32_t, uint32_t, const void*) {}
static void VKAPI_CALL fDraw(VkCommandBuffer, uint32_t c, uint32_t, uint32_t, int32_t vo, uint32_t) { ++n_draw; ult_voff = vo; ult_count = c; }
const vk::detail::DispatchLoaderDynamic& LocalVulkanRecording::DirectDispatch() {
	static vk::detail::DispatchLoaderDynamic d = [] {
		vk::detail::DispatchLoaderDynamic x;
		x.vkCreateCommandPool = fCreatePool; x.vkAllocateCommandBuffers = fAlloc; x.vkBeginCommandBuffer = fBegin;
		x.vkEndCommandBuffer = fEnd; x.vkResetCommandPool = fReset; x.vkGetBufferDeviceAddress = fBda;
		x.vkCmdBeginRendering = fBeginR; x.vkCmdEndRendering = fEndR; x.vkCmdBindPipeline = fBindP;
		x.vkCmdPushDescriptorSetKHR = fPush; x.vkCmdSetViewport = fVp; x.vkCmdSetScissor = fSc;
		x.vkCmdSetDepthTestEnable = fB32; x.vkCmdSetDepthWriteEnable = fB32; x.vkCmdSetDepthBiasEnable = fB32;
		x.vkCmdSetDepthCompareOp = fCmp; x.vkCmdSetDepthBias = fBias; x.vkCmdSetCullMode = fCull; x.vkCmdSetFrontFace = fFace;
		x.vkCmdBindVertexBuffers = fVb; x.vkCmdBindIndexBuffer = fIb; x.vkCmdPushConstants = fPc; x.vkCmdDrawIndexed = fDraw;
		return x;
	}();
	return d;
}
VkResult vmaCreateBuffer(VmaAllocator, const VkBufferCreateInfo* b, const VmaAllocationCreateInfo*, VkBuffer* buf, VmaAllocation* a,
                         VmaAllocationInfo* info) {
	void* p = std::calloc(1, b->size);
	*buf = reinterpret_cast<VkBuffer>(0xB0F);
	*a = nullptr;
	if (info) info->pMappedData = p;
	return VK_SUCCESS;
}
static void ejecutar(void*, const VkCommandBuffer*, uint32_t) {}
static uint64_t marca(void*) { return 1; }
static bool completada(void*, uint64_t) { return true; }
namespace P = Libs::Graphics::Pm4;
alignas(256) static uint32_t vs_code[64];
alignas(16) static uint64_t lista[8];
alignas(16) static uint32_t vsharp_pos[8], vsharp_obj[8];
alignas(16) static float obj[12], t3blk[16];
alignas(16) static float camara_vista[0x720 / 4], camara_fija[0x720 / 4];
alignas(16) static uint16_t idx[64];
alignas(16) static float pos[64 * 3];
alignas(256) static uint8_t zbuf[256];
static void vsharp(uint32_t* v, const void* base, uint32_t stride, uint32_t n) {
	const auto a = reinterpret_cast<uint64_t>(base);
	v[0] = static_cast<uint32_t>(a), v[1] = static_cast<uint32_t>((a >> 32) & 0xffff) | (stride << 16), v[2] = n, v[3] = 0;
}
static const auto A = [](const void* p) { return reinterpret_cast<uint64_t>(p); };
// Una DCB de DepthPrePass: RELEASE_MEM (8) | regs | indices | draws | RELEASE_MEM (8). `extra` = dwords de draws raros.
static std::vector<uint32_t> Dcb(uint32_t depth_control, uint32_t mode_cntl, bool con_xpr, size_t* fin) {
	std::vector<uint32_t> d(8, 0x80000000u);
	const auto sh = [&](uint32_t reg, std::initializer_list<uint32_t> v) {
		d.push_back(0xC0000000u | (uint32_t(v.size()) << 16) | (P::IT_SET_SH_REG << 8));
		d.push_back(reg);
		for (auto x: v) d.push_back(x);
	};
	const auto cx = [&](uint32_t reg, std::initializer_list<uint32_t> v) {
		d.push_back(0xC0000000u | (uint32_t(v.size()) << 16) | (P::IT_SET_CONTEXT_REG << 8));
		d.push_back(reg);
		for (auto x: v) d.push_back(x);
	};
	const uint64_t z = A(zbuf);
	cx(P::DB_Z_WRITE_BASE, {uint32_t(z >> 8)});
	cx(P::DB_Z_WRITE_BASE_HI, {uint32_t(z >> 40)});
	cx(P::DB_DEPTH_CONTROL, {depth_control});
	cx(P::PA_SU_SC_MODE_CNTL, {mode_cntl});
	sh(P::SPI_SHADER_PGM_LO_ES, {uint32_t(A(vs_code) >> 8), uint32_t(A(vs_code) >> 40)});
	sh(P::SPI_SHADER_USER_DATA_GS_0, {uint32_t(A(lista)), uint32_t(A(lista) >> 32)});
	d.push_back(0xC0012600u); d.push_back(uint32_t(A(idx))); d.push_back(uint32_t(A(idx) >> 32));
	d.push_back(0xC0017A00u); d.push_back(0x20000243u); d.push_back(0x400u); // (VGT_INDEX_TYPE 16 bits)
	for (int k = 0; k < 3; ++k) { d.push_back(0xC0033500u); d.push_back(36); d.push_back(0); d.push_back(36); d.push_back(0); }
	if (con_xpr) { // (un DRAW_INDEX_INDIRECT del XPR: no descriptible)
		d.push_back(0xC0030000u | (P::IT_DRAW_INDEX_INDIRECT << 8)); d.push_back(0); d.push_back(0); d.push_back(0); d.push_back(0);
	}
	*fin = d.size();
	d.resize(*fin + 8, 0x80000000u);
	return d;
}
static void Pase(std::vector<uint32_t>& d, size_t fin) {
	RenderNativo::Cap* c = RenderNativo::Open(d.data());
	c->pass = 0;
	c->s.Reset();
	const uint32_t cap = static_cast<uint32_t>(c - RenderNativo::g_caps);
	RenderNativo::g_cap_f3[cap] = RnPrepaso::Activo();
	RnPrepaso::OnOpen(cap, false, d.data());
	RenderNativo::ScanRange(*c, d.data() + 8, d.data() + fin);
	RnPrepaso::OnClose(cap, d.data() + fin);
	RenderNativo::Close(c);
}
int main() {
	setenv("KYTY_RN_PREPASO", "1", 1);
	setenv("KYTY_RN_ENVIO", "1", 1);
	setenv("KYTY_RENDER_NATIVO", "1", 1);
	for (int i = 0; i < 8; ++i) vs_code[i] = 0xBE800080u + i; // (un programa cualquiera con su s_endpgm)
	vs_code[8] = 0xbf810000u;
	uint32_t dw = 0;
	if (!RenderNativo::ProgramHash(A(vs_code), RnPrepaso::g_vs_prueba_fnv, dw)) return 2;
	RnPrepaso::g_vs_prueba_dw = dw;
	for (int i = 0; i < 36; ++i) idx[i] = static_cast<uint16_t>(10 + i % 20); // (indices 10..29: vertexOffset -10)
	vsharp(vsharp_pos + 4, pos, 12, 64);
	vsharp(vsharp_obj + 4, obj, 48, 1);
	lista[0] = A(vsharp_pos), lista[1] = A(camara_fija), lista[2] = A(vsharp_obj), lista[3] = A(t3blk);
	camara_vista[0] = 1.5f;
	RnEnvio::Dispositivo dev {reinterpret_cast<VkDevice>(0xDE), reinterpret_cast<VmaAllocator>(0xA1), 0, nullptr};
	RnEnvio::Ganchos g {};
	g.ejecutar = ejecutar, g.marca = marca, g.completada = completada;
	RnEnvio::Iniciar(dev, g);
	RenderNativo::g_mode.store(1);
	if (!RnPrepaso::Activo()) return 3;
	// La copia de la camara, en la DCB de la vista (el gancho de 0x912e60): registro global.
	RnPrepaso::NotaCopia(A(camara_fija), A(camara_vista), 0x720);
	const uint32_t dc = 0x2u | 0x4u | (6u << 4u); // (z on, write, GEQUAL)
	const uint32_t mc = 0x2u;                     // (cull back)
	// (1) el hilo de render aun no publico nada (ni pipelines ni estado): sin lista, pero puntos para aprender
	size_t fin = 0;
	auto d1 = Dcb(dc, mc, true, &fin);
	Pase(d1, fin);
	const auto v = [](RnPrepaso::Cuenta k) { return (unsigned long long)RnPrepaso::g_c[k].load(); };
	const uint32_t puntos1 = RnPrepaso::g_puntos_n.load(), tramos1 = RnEnvio::g_tramos_n.load();
	std::printf("(1) sin Vulkan publicado: descritos %llu, grabadas %llu, descartadas %llu (sin_vulkan %llu) | puntos %u, tramos %u\n",
	            v(RnPrepaso::CDescritos), v(RnPrepaso::CGrabadas), v(RnPrepaso::CDescartadas), v(RnPrepaso::CSinVk), puntos1, tramos1);
	// (2) el hilo de render publica la ranura (pipelines, A con stencil) y el estado de la variante
	const uint32_t s = RnPrepaso::SlotDeZ(RenderNativo::Shadow::Addr(uint32_t(A(zbuf) >> 8), uint32_t(A(zbuf) >> 40)));
	auto& V = RnPrepaso::g_vk[s];
	V.pipeline.store(0x11); V.pipeline_inst.store(0x12); V.layout.store(0x13); V.a_view.store(0x14);
	V.ancho.store(1920); V.alto.store(1080); V.stencil.store(1);
	RnPrepaso::Dyn dy {};
	dy.vp[2] = 1920, dy.vp[3] = 1080, dy.vp[5] = 1, dy.sc[2] = 1920, dy.sc[3] = 1080, dy.depth_test = 1, dy.depth_write = 1, dy.depth_compare = 6;
	RnPrepaso::PublicarDyn(s, RnPrepaso::ClaveRegs(dc, mc), dy);
	const int draws0 = n_draw;
	auto d2 = Dcb(dc, mc, true, &fin);
	Pase(d2, fin);
	std::printf("(2) con Vulkan y estado: ranura %u, grabadas %llu, draws grabados %llu, omitidos %llu, subidas %llu (%llu B) | "
	            "Vulkan: BeginRendering %d (stencil adjunto %d) DrawIndexed %d (cuenta %u, vertexOffset %d) | puntos %u, tramos %u\n",
	            s, v(RnPrepaso::CGrabadas), v(RnPrepaso::CDraws), v(RnPrepaso::COmitidos), v(RnPrepaso::CSubidas),
	            v(RnPrepaso::CSubidaBytes), n_begin_rendering, n_stencil_att, n_draw - draws0, ult_count, ult_voff,
	            RnPrepaso::g_puntos_n.load(), RnEnvio::g_tramos_n.load());
	uint32_t ps = 0, pt = 0, pd = 0, pc = 0;
	const bool fin_ok = RnPrepaso::Mirar(d2.data() + fin, false, &ps, &pt, &pd, &pc) && pt == RnPrepaso::TFin && pd == 3;
	// (3) motivos: stencil TEST (func LESS), poly offset, estado heredado
	auto d3 = Dcb(dc | 1u | (1u << 8u), mc, false, &fin);
	Pase(d3, fin);
	auto d4 = Dcb(dc, mc | (1u << 11u), false, &fin);
	Pase(d4, fin);
	RnPrepaso::Informe();
	const auto m = [](RnPrepaso::Motivo k) { return RnPrepaso::g_motivo[k].load(); };
	const bool ok = puntos1 == 2 && tramos1 == 2 && v(RnPrepaso::CGrabadas) == 1 && n_draw - draws0 == 3 && ult_voff == -10 &&
	                ult_count == 36 && n_stencil_att >= 1 && fin_ok && m(RnPrepaso::MOk) == 6 && m(RnPrepaso::MNoIndexado) == 2 &&
	                m(RnPrepaso::MStencilTest) == 3 && m(RnPrepaso::MPolyOffset) == 3;
	std::printf("RESULTADO %s\n", ok ? "OK" : "FALLO");
	return ok ? 0 : 1;
}
