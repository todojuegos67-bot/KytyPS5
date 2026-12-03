// Compilar (Linux, sin Vulkan real): clang++ -std=c++20 <includes de src y externos> tools/rn/f2c-test.cpp src/native/rn-sombras.cpp
// Uso: f2c-test <vs.bin> <ps.bin> (VS e4c165/616745 y PS bb2e200a, 5595b3bc, b8807462, 8b353840, f792fc4f, c490792e). Sale 0 si graba con el PS.
// (F2c) + los PS que descartan (fundido / LOD / alfa) por gpu_rn_sombras_ps.frag.
// Prueba local del camino F2a -> F2b en el hilo del juego, con un Vulkan FALSO (las llamadas se cuentan) y la memoria del
// juego en el estado real: lectura limpia que siempre falla (region marcada GPU), MALLA-NATIVA vacia (sin_malla del log
// 20261203-193606-127). Debe salir: listas grabadas > 0, draws grabados con vertexOffset de la subida.
#include "native/rn/render-nativo.h"
#include "native/rn/rn-envio.h"
#include "native/rn/rn-sombras.h"
#include <cstdio>
#include <cstring>
#include <fstream>
#include <vector>
#include <thread>
#include <chrono>
namespace Libs::Graphics { bool HostMemoryRangeIsReadable(uint64_t, uint64_t) { return false; } }
namespace Libs::LibKernel::Memory {
bool TryReadGpuCleanBackingToHost(uint64_t, void*, uint64_t) { return false; }
bool TryReadBackingToHost(uint64_t a, void* o, uint64_t n) { std::memcpy(o, reinterpret_cast<const void*>(a), n); return true; }
}
uint64_t RnSombras::BufferHandle(void*) { return 0; }
// ---- Vulkan falso ----
static int n_draw = 0, n_begin_rendering = 0, n_bind = 0, n_push3 = 0, n_vb2 = 0;
static uint32_t ult_pc = 0;
static float pc_ult[28];
static float uv_vistos[4];
static int32_t ult_voff = 0;
static uint32_t ult_count = 0;
static VkResult VKAPI_CALL fCreatePool(VkDevice, const VkCommandPoolCreateInfo*, const VkAllocationCallbacks*, VkCommandPool* p) { static uint64_t n = 1; *p = reinterpret_cast<VkCommandPool>(n++); return VK_SUCCESS; }
static VkResult VKAPI_CALL fAlloc(VkDevice, const VkCommandBufferAllocateInfo*, VkCommandBuffer* c) { static uint64_t n = 0x1000; *c = reinterpret_cast<VkCommandBuffer>(n++); return VK_SUCCESS; }
static VkResult VKAPI_CALL fBegin(VkCommandBuffer, const VkCommandBufferBeginInfo*) { return VK_SUCCESS; }
static VkResult VKAPI_CALL fEnd(VkCommandBuffer) { return VK_SUCCESS; }
static VkResult VKAPI_CALL fReset(VkDevice, VkCommandPool, VkCommandPoolResetFlags) { return VK_SUCCESS; }
static VkDeviceAddress VKAPI_CALL fBda(VkDevice, const VkBufferDeviceAddressInfo*) { return 0x10000; }
static void VKAPI_CALL fBeginR(VkCommandBuffer, const VkRenderingInfo*) { ++n_begin_rendering; }
static void VKAPI_CALL fEndR(VkCommandBuffer) {}
static void VKAPI_CALL fBindP(VkCommandBuffer, VkPipelineBindPoint, VkPipeline) { ++n_bind; }
static void VKAPI_CALL fPush(VkCommandBuffer, VkPipelineBindPoint, VkPipelineLayout l, uint32_t, uint32_t n, const VkWriteDescriptorSet* w) {
	if (n == 3 && reinterpret_cast<uint64_t>(l) == 0x23 && w[1].pImageInfo->imageView == reinterpret_cast<VkImageView>(0x500) &&
	    w[2].pImageInfo->imageView != nullptr)
		++n_push3;
}
static void VKAPI_CALL fVp(VkCommandBuffer, uint32_t, uint32_t, const VkViewport*) {}
static void VKAPI_CALL fSc(VkCommandBuffer, uint32_t, uint32_t, const VkRect2D*) {}
static void VKAPI_CALL fB32(VkCommandBuffer, VkBool32) {}
static void VKAPI_CALL fCmp(VkCommandBuffer, VkCompareOp) {}
static void VKAPI_CALL fBias(VkCommandBuffer, float, float, float) {}
static void VKAPI_CALL fCull(VkCommandBuffer, VkCullModeFlags) {}
static void VKAPI_CALL fFace(VkCommandBuffer, VkFrontFace) {}
static uint8_t* g_anillo = nullptr;
static void VKAPI_CALL fVb(VkCommandBuffer, uint32_t, uint32_t n, const VkBuffer*, const VkDeviceSize* o) {
	if (n == 2) {
		++n_vb2;
		if (g_anillo) std::memcpy(uv_vistos, g_anillo + o[1], sizeof(uv_vistos));
	}
}
static void VKAPI_CALL fIb(VkCommandBuffer, VkBuffer, VkDeviceSize, VkIndexType) {}
static void VKAPI_CALL fPc(VkCommandBuffer, VkPipelineLayout, VkShaderStageFlags, uint32_t, uint32_t n, const void* p) {
	ult_pc = n;
	if (n == 112) std::memcpy(pc_ult, p, 112);
}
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
	if (g_anillo == nullptr) g_anillo = static_cast<uint8_t*>(p);
	*buf = reinterpret_cast<VkBuffer>(0xB0F);
	*a = nullptr;
	if (info) info->pMappedData = p;
	return VK_SUCCESS;
}
static void ejecutar(void*, const VkCommandBuffer*, uint32_t) {}
static uint64_t marca(void*) { return 1; }
static bool completada(void*, uint64_t) { return true; }
// ---- memoria del juego sintetica (como describe-test.cpp) ----
namespace P = Libs::Graphics::Pm4;
static std::vector<uint8_t> leer(const char* f) { std::ifstream i(f, std::ios::binary); return {std::istreambuf_iterator<char>(i), {}}; }
alignas(256) static uint8_t vs_code[4096], ps_code[4096];
alignas(16) static uint64_t lista[8], ps_lista[8];
alignas(16) static uint32_t vsharp_pos[32], vsharp_inst[8], ps_l2[16], ps_l3[0x300 / 4], ps_l5[0x200 / 4];
alignas(16) static uint16_t uvh[64 * 2];
alignas(16) static float inst[4][64];
alignas(16) static float lod[4][4] = {{2.0f, 0.5f, 2.0f, 2.0f}};
alignas(16) static float camara_vista[0x720 / 4], camara_fija[0xb00 / 4];
alignas(16) static uint32_t params[4] = {0x720 / 4, 0x720 / 4, 0, 0};
alignas(16) static uint16_t idx[64];
alignas(16) static float pos[64 * 3];
static void vsharp(uint32_t* v, const void* base, uint32_t stride, uint32_t n) {
	const auto a = reinterpret_cast<uint64_t>(base);
	v[0] = static_cast<uint32_t>(a), v[1] = static_cast<uint32_t>((a >> 32) & 0xffff) | (stride << 16), v[2] = n, v[3] = 0;
}
int main(int argc, char** argv) {
	setenv("KYTY_RN_SOMBRAS", "1", 1);
	setenv("KYTY_RN_ENVIO", "1", 1);
	setenv("KYTY_RENDER_NATIVO", "1", 1);
	auto vs = leer(argv[1]), ps = leer(argv[2]);
	std::memcpy(vs_code, vs.data(), vs.size());
	std::memcpy(ps_code, ps.data(), ps.size());
	for (int i = 0; i < 36; ++i) idx[i] = static_cast<uint16_t>(10 + i % 20); // (indices 10..29: vertexOffset -10)
	vsharp(vsharp_pos + 4, pos, 12, 64);
	vsharp(vsharp_inst + 4, inst, 256, 4);
	// (F2c) UV 16_16 float (formato 29, DST_SEL x=4 y=5) en lista[0]+0x40; fila 0 de la instancia con escala 3 en la columna 0;
	// fundido activo (+152 = 1, lo 10, hi 20, centro 1 2 3); camara[0x6ac] = 1 (umbral LOD = lod[0][1] = 0.5);
	// lista PS[3]: UV del fundido s=0.25 o=4 (+0x28), objeto: interruptor +0x28.., T# alfa +0x280 / +0x140, umbral +0x54 / +0x34;
	// lista PS[5]: S# del ruido +0xb0, del alfa +0x170; T# del ruido en camara+0xa00.
	for (int i = 0; i < 64; ++i) uvh[2 * i] = 0x3c00, uvh[2 * i + 1] = static_cast<uint16_t>(0x3800 + i); // (1.0, 0.5..)
	vsharp(vsharp_pos + 16, uvh, 4, 64);
	vsharp_pos[19] = (29u << 12u) | 4u | (5u << 3u);
	pos[30] = 1.0f; inst[0][0] = 3.0f, inst[0][4] = 0.0f, inst[0][8] = 4.0f; // (|columna 0| = 5)
	inst[0][32] = 10.0f, inst[0][33] = 20.0f, inst[0][34] = 1.0f, inst[0][35] = 2.0f, inst[0][36] = 3.0f;
	{ uint32_t g = 1; std::memcpy(&inst[0][38], &g, 4); }
	{ uint32_t sel = 1; std::memcpy(reinterpret_cast<uint8_t*>(camara_vista) + 0x6ac, &sel, 4); }
	{ const float uvp[2] {0.25f, 4.0f}; std::memcpy(reinterpret_cast<uint8_t*>(ps_l3) + 0x28, uvp, 8); }
	for (int i = 0; i < 8; ++i) reinterpret_cast<uint32_t*>(reinterpret_cast<uint8_t*>(camara_fija) + 0xa00)[i] = 0x1000u + i;
	for (int i = 0; i < 4; ++i) ps_l5[0xb0 / 4 + i] = 0x2000u + i, ps_l5[0x170 / 4 + i] = 0x3000u + i;
	for (int i = 0; i < 8; ++i) ps_l3[0x280 / 4 + i] = 0x4000u + i, ps_l3[0x140 / 4 + i] = 0x5000u + i;
	{ const float th = 0.3f; std::memcpy(reinterpret_cast<uint8_t*>(ps_l3) + 0x54, &th, 4); std::memcpy(reinterpret_cast<uint8_t*>(ps_l3) + 0x34, &th, 4); }
	lista[0] = reinterpret_cast<uint64_t>(vsharp_pos);
	lista[1] = reinterpret_cast<uint64_t>(camara_fija);
	lista[2] = reinterpret_cast<uint64_t>(vsharp_inst);
	std::vector<uint32_t> d(8, 0x80000000u); // (el RELEASE_MEM del inicio del ambito: cmd .. cmd+8)
	const auto sh = [&](uint32_t reg, std::initializer_list<uint32_t> v) {
		d.push_back(0xC0000000u | (uint32_t(v.size()) << 16) | (P::IT_SET_SH_REG << 8));
		d.push_back(reg);
		for (auto x: v) d.push_back(x);
	};
	const auto a = [](const void* p) { return reinterpret_cast<uint64_t>(p); };
	const uint64_t src = a(camara_vista), dst = a(camara_fija), par = a(params);
	sh(P::COMPUTE_USER_DATA_0, {uint32_t(src), uint32_t(src >> 32) | 0x00040000u, 0x720 / 4, 0x00014004u, uint32_t(dst),
	                            uint32_t(dst >> 32) | 0x00040000u, 0x720 / 4, 0x00014004u, uint32_t(par),
	                            uint32_t(par >> 32) | 0x00100000u, 1, 0x0004dfacu});
	d.push_back(0xC0030000u | (P::IT_DISPATCH_DIRECT << 8)); d.push_back(29); d.push_back(1); d.push_back(1); d.push_back(0x41);
	sh(P::SPI_SHADER_PGM_LO_ES, {uint32_t(a(vs_code) >> 8), uint32_t(a(vs_code) >> 40)});
	sh(P::SPI_SHADER_PGM_LO_PS, {uint32_t(a(ps_code) >> 8), uint32_t(a(ps_code) >> 40)});
	sh(P::SPI_SHADER_USER_DATA_GS_0, {uint32_t(a(lista)), uint32_t(a(lista) >> 32)});
	ps_lista[1] = a(camara_fija), ps_lista[2] = a(ps_l2), ps_lista[3] = a(ps_l3), ps_lista[5] = a(ps_l5);
	vsharp(ps_l2 + 4, inst, 256, 4);
	vsharp(ps_l2 + 8, lod, 16, 4);
	sh(P::SPI_SHADER_USER_DATA_PS_0, {uint32_t(a(ps_lista)), uint32_t(a(ps_lista) >> 32)});
	d.push_back(0xC0012600u); d.push_back(uint32_t(a(idx))); d.push_back(uint32_t(a(idx) >> 32));
	d.push_back(0xC0017A00u); d.push_back(0x20000243u); d.push_back(0x400u);
	d.push_back(0xC0033500u); d.push_back(36); d.push_back(0); d.push_back(36); d.push_back(0);
	const size_t xpr = d.size(); // (un XPR DrawIndexIndirect: no descrito -> corte)
	d.push_back(0xC0032500u); d.push_back(0); d.push_back(0); d.push_back(0); d.push_back(0);
	const size_t fin = d.size();
	d.resize(fin + 8, 0x80000000u); // (el RELEASE_MEM del fin del ambito)
	// rn-envio en HIBRIDO con el Vulkan falso
	RnEnvio::Dispositivo dev {reinterpret_cast<VkDevice>(0xDE), reinterpret_cast<VmaAllocator>(0xA1), 0, nullptr};
	RnEnvio::Ganchos g {};
	g.ejecutar = ejecutar, g.marca = marca, g.completada = completada;
	RnEnvio::Iniciar(dev, g);
	// lo que publica el hilo de render (pipeline, vista A, estado dinamico, caras)
	RnSombras::g_vk.pipeline.store(0x11); RnSombras::g_vk.pipeline_inst.store(0x12); RnSombras::g_vk.layout.store(0x13);
	RnSombras::g_vk.a_view[0].store(0x14);
	RnSombras::g_vk.pipeline_frag.store(0x22); RnSombras::g_vk.layout_frag.store(0x23);
	RnSombras::g_vk.mallas_buf.store(0x31); RnSombras::g_vk.mallas_cpu.store(static_cast<uint8_t*>(std::calloc(1, 64u << 20u))); RnSombras::g_vk.ancho.store(1024); RnSombras::g_vk.alto.store(1024);
	const float vp[6] {0, 0, 1024, 1024, 0, 1};
	const int32_t sc[4] {0, 0, 1024, 1024};
	RnSombras::PublicarDyn(0, vp, sc, 1, 1, 3, 1, -1.1f, 0, -120);
	RnSombras::g_cara[0].store(0 | 0 << 8u | 1u << 16u);
	RenderNativo::Cap* c = nullptr;
	const auto fotograma = [&] {
	// la captura de la DCB (como OnReleaseMem al abrir el ambito "RenderShadowCascade 0")
	RenderNativo::g_mode.store(1);
	c = RenderNativo::Open(d.data());
	c->pass = 0;
	RenderNativo::g_pass_shadow[0] = true;
	std::strcpy(RenderNativo::g_pass_name[0], "RenderShadowCascade 0");
	c->s.Reset();
	c->sombras = RnSombras::Activo();
	RnSombras::OnOpen(0, RenderNativo::g_pass_name[0], d.data());
	RenderNativo::ScanRange(*c, d.data() + 8, d.data() + fin);
	RnSombras::OnClose(0, d.data() + fin, c->raros, c->tras_raro);
		RenderNativo::Close(c);
	};
	fotograma(); // (1: las texturas quedan PEDIDAS: draw omitido)
	const unsigned long long sin_tex_1 = RnSombras::g_c[0][RnSombras::CSinTextura].load();
	// el hilo de render (RnSombrasTexturas): resuelve las pedidas
	int resueltas = 0;
	for (auto& e: RnSombras::g_tex)
		if (e.clave.load() >= 2 && e.estado.load() == 1) {
			e.vista.store(e.t[0] == 0x1000u ? 0x500 : 0x600 + resueltas), e.muestreador.store(0x700 + resueltas), e.estado.store(2);
			++resueltas;
		}
	RnSombras::g_tex_pedidas.store(0);
	fotograma(); // (2: la malla ya esta en la cache del hilo rn-mallas)
	std::this_thread::sleep_for(std::chrono::milliseconds(50));
	fotograma(); // (3: grabado con el PS)
	uint64_t mask[4] {};
	uint32_t cc = 0, tt = 0, dd = 0;
	bool punto = false;
	for (uint64_t m[4] {}; RnSombras::Mirar(d.data() + xpr, true, &cc, &tt, &dd, m);) // (el punto de fin va en el corte) // (los dos fotogramas: el render no los consumio)
		for (int k = 0; k < 4; ++k) mask[k] |= m[k], punto = true;
	uint32_t flags = 0;
	std::memcpy(&flags, &pc_ult[26], 4);
	std::printf("F2c: frag bits %u | 1er fotograma sin textura %llu, texturas resueltas %d | 2o: PS %llu, empujes de 3 descriptores %d, "
	            "VB x2 %d, empuje %u B: lo %g hi %g centro %g %g %g s %g o %g umbral LOD %g escala %g umbral alfa %g | UV subida "
	            "(%g, %g) (%g, %g) | punto de fin %d con %d texturas\n",
	            flags, sin_tex_1, resueltas, (unsigned long long)RnSombras::g_c[0][RnSombras::CFrag].load(), n_push3, n_vb2, ult_pc,
	            pc_ult[16], pc_ult[17], pc_ult[18], pc_ult[19], pc_ult[20], pc_ult[21], pc_ult[22], pc_ult[23], pc_ult[24],
	            pc_ult[25], uv_vistos[0], uv_vistos[1], uv_vistos[2], uv_vistos[3], punto,
	            __builtin_popcountll(mask[0]) + __builtin_popcountll(mask[1]) + __builtin_popcountll(mask[2]) + __builtin_popcountll(mask[3]));
	const auto v = [](RnSombras::Cuenta k) { return (unsigned long long)RnSombras::g_c[0][k].load(); };
	std::printf("activo %d | instancias %llu grabadas %llu draws %llu omitidos %llu subidas %llu (%llu B) | descartadas %llu: "
	            "sin_malla %llu sin_dyn %llu sin_vk %llu sin_camara %llu sin_lista %llu | Vulkan: BeginRendering %d binds %d "
	            "DrawIndexed %d (cuenta %u, vertexOffset %d) | tramos asociados %u\n",
	            c->sombras, v(RnSombras::CInstancias), v(RnSombras::CGrabadas), v(RnSombras::CDraws), v(RnSombras::COmitidos),
	            v(RnSombras::CSubidas), v(RnSombras::CSubidaBytes), v(RnSombras::CDescartadas), v(RnSombras::CSinMalla),
	            v(RnSombras::CSinDyn), v(RnSombras::CSinVk), v(RnSombras::CSinCamara), v(RnSombras::CSinLista),
	            n_begin_rendering, n_bind, n_draw, ult_count, ult_voff, RnEnvio::g_tramos_n.load());
	// VERIFICAR: el registro del draw guarda la palabra de USER_DATA_GS_0; la DCB reescrita por otro fotograma -> viejo
	const uint32_t* draw = d.data() + fin - 5;
	RenderNativo::Rec rr;
	const int got = RenderNativo::Lookup(draw, 5, rr);
	uint32_t w0 = 0;
	const bool mismo = rr.ud_gs0_src != nullptr && RenderNativo::Lee(reinterpret_cast<uint64_t>(rr.ud_gs0_src), &w0, 4) && w0 == rr.ud_gs[0];
	const_cast<uint32_t*>(rr.ud_gs0_src)[0] += 0x40; // (otro fotograma: otra tabla en la arena)
	RenderNativo::Lee(reinterpret_cast<uint64_t>(rr.ud_gs0_src), &w0, 4);
	const bool viejo = w0 != rr.ud_gs[0];
	std::printf("Lookup %d, ud_gs0 en la DCB = registro: %d, tras reescribir la DCB detectado como otro fotograma: %d\n", got, mismo, viejo);
	return v(RnSombras::CGrabadas) > 0 && n_draw > 0 && got == 1 && mismo && viejo && v(RnSombras::CFrag) > 0 && n_push3 > 0 &&
	               ult_pc == 112 && punto ? 0 : 1;
}
