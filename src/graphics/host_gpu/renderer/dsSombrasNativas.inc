// (F5 pase 2, KYTY_NATIVO_PASE_SOMBRAS=3 / =1; local/ds-nativo-sombras.h, notas-sombras-nativas.md) Sombras en cascada
// NATIVAS de Demon's Souls. Incluido al final de renderCompute.cpp (fuera de su espacio de nombres).
//
// Por cada cubo (0xab57d0) de cada cascada que el gancho dejo en una ranura (g_nat_slots), en el hilo de la GPU:
//  - marca de INICIO: toma la ranura; en el primer draw del cubo (DsNatBeforeDraw) copia la capa emulada (antes de sus
//    draws) a la imagen propia A y obtiene de MALLA-NATIVA (Lookup) el VkBuffer de los vertices e indices de cada draw;
//  - marca de FIN (DsNatMark): =3: copia la capa emulada (despues) a B, dibuja los draws en A con el VS del juego en GLSL
//    (gpu_ds_sombras.vert) y el estado dinamico que el emulador resolvio para esos draws, y compara A y B con un compute
//    (gpu_ds_sombras_cmp.comp) hacia un bufer visible por la CPU, leido cuando la GPU termino ese tick (un fotograma
//    despues). =1, en una cascada que ya dio >= 99,9 %: los draws del juego no se hacen (DsNatBeforeDraw devuelve
//    true) y A se copia a la capa del juego.
// Nunca lee memoria del juego (solo la ranura) ni toma el candado de MALLA fuera de Lookup. Cualquier fallo: ese cubo se
// queda emulado (nada cambia) y se cuenta el motivo. Linea cada 10 s por cascada.

#include "local/ds-nativo-sombras.h"
#include "local/ds-sombras-ab.h" // (sombras-ab, KYTY_NATIVO_SOMBRAS_AB)
#include "graphics/host_gpu/renderer/depthRenderTarget.h" // (htile_fill_*: el valor del clear HTILE, como renderDraw.cpp)
#include "gpu_blit_shaders/gpu_ds_sombras_spv.h"
#include "gpu_blit_shaders/gpu_ds_sombras_skin_spv.h"
#include "gpu_blit_shaders/gpu_ds_sombras_cmp_spv.h"
#include "gpu_blit_shaders/gpu_rn_sombras_spv.h" // (RENDER-NATIVO: los VS instanciados reales de las sombras)
#include "gpu_blit_shaders/gpu_rn_sombras_uv_spv.h" // (RENDER-NATIVO F2c: el VS con mundo - camara y UV para el PS)
#include "gpu_blit_shaders/gpu_rn_sombras_ps_spv.h" // (RENDER-NATIVO F2c: los PS que descartan: fundido, LOD, alfa)
#include "gpu_blit_shaders/gpu_rn_vs2_62823ff6_spv.h" // (sombras16: VS2 traducidos -tools/rn/vs2-: vegetacion con viento)
#include "gpu_blit_shaders/gpu_rn_vs2_7e272ed2_spv.h"
#include "gpu_blit_shaders/gpu_rn_vs2_fd43f583_spv.h" // (descompresion de geometria)

// (cmp-grupo, 12-09) La comparacion A/B reduce por grupo en memoria compartida (gpu_ds_sombras_cmp.comp): una cascada mala
// entera ya no son ~4 M atomicas globales en la misma direccion (log 20261209-051605-293: 8 fotogramas a 89-94 ms de GPU).
// KYTY_RN_CMP_GRUPO=0: atomicas por pixel, como antes (bit 1 de pc.less).
[[nodiscard]] inline uint32_t DsNatCmpViejo() {
	static const uint32_t v = [] {
		const char* t = std::getenv("KYTY_RN_CMP_GRUPO");
		return t != nullptr && t[0] == '0' ? 2u : 0u;
	}();
	return v;
}

// (clear-valido, 12-09, log 20261209-051605-293) DB_DEPTH_CLEAR leido fuera del draw que limpia puede no ser de esta
// cascada: tras la recarga de Boletaria la capa A se limpio con 9.46e19 / 1.02e17 / 2.79e20 (0x60a41341, 0x5bb5cc19,
// 0x617218f3: no son profundidades) y la emulada era 0: las 1048576 px "nativo mas cerca" y la cascada apagada. Una
// profundidad D32 de las sombras esta en [0,1]: fuera de ahi (o NaN) se usa el ultimo valor valido de esa capa (al
// empezar, 0: el mapa de sombras es Z invertida, op 6 = GREATER_OR_EQUAL, y su clear es 0). KYTY_RN_CLEAR_VALIDO=0: como antes.
inline std::atomic<uint64_t> g_clear_invalidos {0};
[[nodiscard]] inline float DsNatClearValido(float v, uint32_t layer) {
	static const bool on = [] { const char* t = std::getenv("KYTY_RN_CLEAR_VALIDO"); return !(t != nullptr && t[0] == '0'); }();
	static std::atomic<uint32_t> ultimo[8] {};
	auto& u = ultimo[layer & 7u];
	if (!on) return v;
	if (v >= 0.0f && v <= 1.0f) {
		uint32_t b = 0;
		std::memcpy(&b, &v, 4);
		u.store(b, std::memory_order_relaxed);
		return v;
	}
	if (g_clear_invalidos.fetch_add(1, std::memory_order_relaxed) < 4) {
		uint32_t b = 0;
		std::memcpy(&b, &v, 4);
		std::printf("[rn-sombras] clear de la capa %u con DB_DEPTH_CLEAR %g (0x%08x) fuera de [0,1]: se usa el ultimo valido\n", layer,
		            double(v), b);
		std::fflush(stdout);
	}
	const uint32_t b = u.load(std::memory_order_relaxed);
	float          r = 0;
	std::memcpy(&r, &b, 4);
	return r;
}

namespace Libs::Graphics {
namespace {

constexpr uint32_t DsNatRing = 32, DsNatCamRing = 256, DsNatCamStride = 0x800, DsNatResultStride = 32;

struct DsNatImage {
	VkImage         image  = VK_NULL_HANDLE;
	VmaAllocation   memory = nullptr;
	vk::ImageView   view   = nullptr;
	vk::ImageLayout layout = vk::ImageLayout::eUndefined;
};

struct DsNatPending {
	uint64_t tick = 0;
	uint32_t pass = 0, drawn = 0;
	uint64_t pixels = 0;
	bool     busy = false, full = false; // (full: el cubo entero en nativo, sin entradas omitidas)
	bool     cleared = false; // (la capa tenia un clear HTILE pendiente al empezar: A = valor de clear)
	bool     skin = false;    // (con entradas de skinning dibujadas en nativo)
	// (DIAG cascada 0, 11-27) De que esta hecho el cubo: cubo del juego (0 Occluders, 1 Normal, 3 Fadeout), mezcla de VS
	// (bit0 estatico, bit1 VS de skinning con skinning, bit2 VS de skinning sin skinning), entradas por tipo, las de s10
	// heredado y hasta 4 ES distintos.
	uint32_t bucket = 0, mix = 0, n_static = 0, n_skin = 0, n_skinvs_static = 0, n_s10 = 0;
	uint64_t es[4] {};
};

struct DsNatState {
	bool                    ready = false, broken = false;
	vk::Format              format = vk::Format::eUndefined;
	vk::Extent2D            extent {};
	DsNatImage              a, b;
	vk::DescriptorSetLayout draw_set = nullptr, cmp_set = nullptr;
	vk::PipelineLayout      draw_layout = nullptr, cmp_layout = nullptr;
	vk::Pipeline            draw_pipeline = nullptr, cmp_pipeline = nullptr;
	vk::Pipeline            draw_pipeline_skin = nullptr; // (gpu_ds_sombras_skin.vert: draws con NatDraw::vs == 1)
	vk::Pipeline            draw_pipeline_nc = nullptr, draw_pipeline_inst_nc = nullptr; // (12-07m: sin recorte en Z, como el emulador con ZCLIP desactivado)
	vk::Pipeline            draw_pipeline_inst = nullptr; // (RENDER-NATIVO, gpu_rn_sombras.vert: VS instanciados e4c165.., 616745.., 9c5f1f..)
	vk::Sampler             sampler = nullptr;
	VkBuffer                cam = VK_NULL_HANDLE, res = VK_NULL_HANDLE;
	VmaAllocation           cam_mem = nullptr, res_mem = nullptr;
	uint8_t*                cam_map = nullptr;
	uint8_t*                res_map = nullptr;
	DsNatPending            pending[DsNatRing];
	uint32_t                next = 0;
	// El cubo en curso.
	enum Phase { Idle, WaitFirst, Active } phase = Idle;
	DsNativoSombras::NatSlot* slot = nullptr;
	uint32_t                  pass = 0, layer = 0;
	uint64_t                  addr = 0;
	bool                      replace = false, partial = false, cleared = false;
	uint64_t                  depth_seq = 0; // (m_ds_last_depth_seq al empezar el cubo)
	bool                      native_done = false; // (=1: el nativo ya dibujo este cubo; desde ahi se saltan draws)
	uint32_t                  native_drawn = 0;
	uint64_t                  replace_undone[4] {}; // (=1: cubos sin dibujo nativo: un solo draw del juego o fallo)
	uint32_t                  next_entry = 0, skipped_dcb = 0; // (=1 parcial: emparejado de draws)
	bool                      keep_first = false, first_seen = false; // (=1 con clear HTILE: el 1er draw del juego se hace)
	DsNativoSombras::NatDcbScan scan {};
	uint32_t                  cube_seen = 0;
	uint64_t                  part_ok_run[4] {};
	uint64_t                  skin_ok_run[4] {};
	uint64_t                  diag_es_static[4] {}, diag_es_skin[4] {}; // (diagnostico: VS vistos, estaticas / skinning)
	VkBuffer                  diag_buf = VK_NULL_HANDLE;
	VmaAllocation             diag_mem = nullptr;
	uint8_t*                  diag_map = nullptr;
	uint32_t                  diag_used = 0;
	uint64_t                  diag_tick[8] {};
	uint64_t                  diag_vbase[8] {};
	uint32_t                  diag_info[8][3] {};
	uint64_t                  inpass_yes[4] {}, inpass_no[4] {}; // (b: dibujos dentro del render pass del emulador / no) // (parciales seguidos con nativo_mas_cerca = 0, entre ventanas)
	uint64_t                  dcb_direct[4] {}, dcb_ib[4] {}, dcb_noend[4] {}, seen_all[4] {};
	uint64_t                  entries_seen[4] {}, game_draws[4] {}, game_skipped[4] {}, doubled[4] {}, quiet_clear[4] {}, quiet_order[4] {}, quiet_min[4] {};
	uint32_t                  sample[4] {}; // (=3: se compara 1 de cada N cubos)
	uint32_t                  cam_next = 0;
	uint64_t                  cam_tick[DsNatCamRing] {};
	std::vector<std::pair<vk::Buffer, uint64_t>> vb, ib;
	std::vector<uint8_t> native; // (1: la dibuja el nativo; sus vertices de skinning se obtienen en la marca de fin)
	// (=1 + KYTY_NATIVO_SOMBRAS_CASCADA) Los cubos de la cascada en curso: [0] es el primero (s.slot al empezar). Sus
	// entradas nativas se dibujan todas de una vez, en el segundo draw del juego del primero; los demas solo saltan.
	struct GCube {
		DsNativoSombras::NatSlot*                    slot = nullptr;
		uint32_t                                     seq  = 0;
		std::vector<std::pair<vk::Buffer, uint64_t>> vb, ib;
		std::vector<uint8_t>                         native;
		bool                                         has_skin = false, released = false;
		uint32_t                                     drawn    = 0;
	};
	std::vector<GCube> group;
	uint32_t           group_cur = 0;
	bool               group_on = false, group_drawn = false, group_noskip = false;
	uint64_t           groups[4] {}, group_cubes[4] {}, group_abort[4] {}, group_clear[4] {};
	bool                 has_skin = false;
	// (SALTO) El cubo en curso se salto entero en ProcessPm4 (NOP sobre sus paquetes): ni un draw del juego traducido.
	bool     whole_skip = false;
	ImageId  last_native_id {}; // (la imagen en la que dibujo el ultimo nativo: si el emulador resuelve otra, se cuenta)
	uint64_t whole_cubes[4] {}, whole_no[4] {}, img_changed[4] {}, native_clears[4] {};
	const char* whole_why[4] {};
	// La imagen de profundidad de las cascadas (la misma para las 4; capa = cascada).
	ImageId  shadow_id {};
	uint64_t shadow_addr = 0;
	// El estado dinamico del emulador por cascada (el ultimo valido: =1 lo usa sin draws del juego).
	DsNativoSombras::NatDyn dyn[4] {};
	bool                    dyn_ok[4] {};
	bool                    logged_regs[4] {};
	// Ventana de 10 s.
	// (completos: cubos sin ninguna entrada omitida, comparacion exacta; parciales: las omitidas, p. ej. con skinning, las
	// dibuja solo el juego: un pixel donde el emulado queda MAS CERCA puede ser suyo; donde el nativo queda mas cerca, no.)
	uint64_t    eq[4] {}, total[4] {}, drawn[4] {}, events[4] {}, compared[4] {}, fails[4] {}, replaced[4] {};
	uint64_t    full_cubes[4] {}, full_eq[4] {}, full_total[4] {};
	uint64_t    nat_small[4] {}; uint32_t nat_max[4] {}; // (T36: nativo mas cerca por <= KYTY_NATIVO_SOMBRAS_TOL / mayor error de esos)
	uint64_t    clr_cubes[4] {}, clr_eq[4] {}, clr_total[4] {}, clr_native_near[4] {}; // (empezaron con clear HTILE)
	uint64_t    skin_cubes[4] {}, skin_eq[4] {}, skin_total[4] {}, skin_native_near[4] {}, skin_drawn[4] {}, skin_missing[4] {};
	uint64_t    sampled_out[4] {};
	uint64_t    part_cubes[4] {}, part_eq[4] {}, part_total[4] {}, part_native_near[4] {}, part_emu_near[4] {};
	uint32_t    max_err[4] {}, full_max_err[4] {}, part_native_max[4] {};
	const char* why[4] {};
	std::chrono::steady_clock::time_point last_report = std::chrono::steady_clock::now();
};
DsNatState g_ds_nat;

// (CASCADA) Suelta las ranuras de los cubos de la cascada aun no terminados (menos la del cubo en curso, s.slot, que la
// suelta quien llama) y deja de agrupar. Nunca deja draws saltados sin dibujo: solo se salta despues de dibujar todos.
void DsNatGroupRelease() {
	auto& s = g_ds_nat;
	for (auto& c: s.group)
		if (!c.released && c.slot != s.slot) {
			DsNativoSombras::NatRelease(c.slot);
			c.released = true;
		}
	s.group.clear();
	s.group_on    = false;
	s.group_drawn = false;
	s.group_cur   = 0;
}

void DsNatFail(const char* why) {
	auto& s = g_ds_nat;
	if (s.group_on) {
		if (s.pass < 4 && !s.group_drawn) ++s.group_abort[s.pass];
		DsNatGroupRelease();
	}
	if (s.pass < 4) {
		++s.fails[s.pass];
		s.why[s.pass] = why;
	}
	DsNativoSombras::NatRelease(s.slot);
	s.slot    = nullptr;
	s.phase   = DsNatState::Idle;
	s.replace = false;
	DsNativoSombras::g_nat_dyn_target.store(0xFFu, std::memory_order_relaxed);
}

bool DsNatCreateImage(GraphicContext& g, DsNatImage& out, vk::Format format, vk::Extent2D extent) {
	VkImageCreateInfo create {VK_STRUCTURE_TYPE_IMAGE_CREATE_INFO};
	create.imageType     = VK_IMAGE_TYPE_2D;
	create.format        = static_cast<VkFormat>(format);
	create.extent        = {extent.width, extent.height, 1};
	create.mipLevels     = 1;
	create.arrayLayers   = 1;
	create.samples       = VK_SAMPLE_COUNT_1_BIT;
	create.tiling        = VK_IMAGE_TILING_OPTIMAL;
	create.usage         = VK_IMAGE_USAGE_TRANSFER_DST_BIT | VK_IMAGE_USAGE_TRANSFER_SRC_BIT | VK_IMAGE_USAGE_SAMPLED_BIT |
	                       VK_IMAGE_USAGE_DEPTH_STENCIL_ATTACHMENT_BIT;
	create.sharingMode   = VK_SHARING_MODE_EXCLUSIVE;
	create.initialLayout = VK_IMAGE_LAYOUT_UNDEFINED;
	VmaAllocationCreateInfo allocate {};
	allocate.usage = VMA_MEMORY_USAGE_AUTO;
	if (vmaCreateImage(g.allocator, &create, &allocate, &out.image, &out.memory, nullptr) != VK_SUCCESS) {
		out.image = VK_NULL_HANDLE;
		return false;
	}
	vk::ImageViewCreateInfo view {};
	view.image            = vk::Image(out.image);
	view.viewType         = vk::ImageViewType::e2D;
	view.format           = format;
	view.subresourceRange = vk::ImageSubresourceRange {vk::ImageAspectFlagBits::eDepth, 0, 1, 0, 1};
	return g.device.createImageView(&view, nullptr, &out.view) == vk::Result::eSuccess;
}

bool DsNatCreateBuffer(GraphicContext& g, VkDeviceSize bytes, VkBufferUsageFlags usage, bool readback, VkBuffer& buffer,
                       VmaAllocation& memory, uint8_t*& mapped) {
	VkBufferCreateInfo create {VK_STRUCTURE_TYPE_BUFFER_CREATE_INFO};
	create.size        = bytes;
	create.usage       = usage;
	create.sharingMode = VK_SHARING_MODE_EXCLUSIVE;
	VmaAllocationCreateInfo allocate {};
	allocate.usage = VMA_MEMORY_USAGE_AUTO;
	allocate.flags = VMA_ALLOCATION_CREATE_MAPPED_BIT | (readback ? VMA_ALLOCATION_CREATE_HOST_ACCESS_RANDOM_BIT
	                                                              : VMA_ALLOCATION_CREATE_HOST_ACCESS_SEQUENTIAL_WRITE_BIT);
	VmaAllocationInfo info {};
	if (vmaCreateBuffer(g.allocator, &create, &allocate, &buffer, &memory, &info) != VK_SUCCESS || info.pMappedData == nullptr)
		return false;
	mapped = static_cast<uint8_t*>(info.pMappedData);
	return true;
}

vk::ShaderModule DsNatModule(GraphicContext& g, const uint32_t* code, size_t words) {
	vk::ShaderModuleCreateInfo create {};
	create.codeSize         = words * sizeof(uint32_t);
	create.pCode            = code;
	vk::ShaderModule module = nullptr;
	return g.device.createShaderModule(&create, nullptr, &module) == vk::Result::eSuccess ? module : vk::ShaderModule {};
}

// Una vez: imagenes A y B (formato y tamano de la de la cache), anillos de camara y resultados, y los dos pipelines.
bool DsNatInit(GraphicContext& g, vk::Format format, vk::Extent2D extent) {
	auto& s = g_ds_nat;
	if (s.ready) return s.format == format && s.extent == extent;
	if (s.broken) return false;
	s.broken = true; // (si algo falla aqui, no se reintenta)
	s.format = format;
	s.extent = extent;
	if (!DsNatCreateImage(g, s.a, format, extent) || !DsNatCreateImage(g, s.b, format, extent)) return false;
	if (!DsNatCreateBuffer(g, VkDeviceSize {DsNatCamRing} * DsNatCamStride, VK_BUFFER_USAGE_UNIFORM_BUFFER_BIT, false, s.cam,
	                       s.cam_mem, s.cam_map) ||
	    !DsNatCreateBuffer(g, VkDeviceSize {DsNatRing} * DsNatResultStride,
	                       VK_BUFFER_USAGE_STORAGE_BUFFER_BIT | VK_BUFFER_USAGE_TRANSFER_DST_BIT, true, s.res, s.res_mem, s.res_map))
		return false;
	vk::SamplerCreateInfo sampler {};
	sampler.magFilter    = vk::Filter::eNearest;
	sampler.minFilter    = vk::Filter::eNearest;
	sampler.addressModeU = vk::SamplerAddressMode::eClampToEdge;
	sampler.addressModeV = vk::SamplerAddressMode::eClampToEdge;
	sampler.addressModeW = vk::SamplerAddressMode::eClampToEdge;
	if (g.device.createSampler(&sampler, nullptr, &s.sampler) != vk::Result::eSuccess) return false;
	// Dibujo: UBO de camara (empuje de descriptores) + 64 bytes por draw.
	{
		vk::DescriptorSetLayoutBinding binding {0, vk::DescriptorType::eUniformBuffer, 1, vk::ShaderStageFlagBits::eVertex, nullptr};
		vk::DescriptorSetLayoutCreateInfo set {};
		set.flags        = vk::DescriptorSetLayoutCreateFlagBits::ePushDescriptorKHR;
		set.bindingCount = 1;
		set.pBindings    = &binding;
		if (g.device.createDescriptorSetLayout(&set, nullptr, &s.draw_set) != vk::Result::eSuccess) return false;
		const vk::PushConstantRange  push {vk::ShaderStageFlagBits::eVertex, 0, 64};
		vk::PipelineLayoutCreateInfo layout {};
		layout.setLayoutCount         = 1;
		layout.pSetLayouts            = &s.draw_set;
		layout.pushConstantRangeCount = 1;
		layout.pPushConstantRanges    = &push;
		if (g.device.createPipelineLayout(&layout, nullptr, &s.draw_layout) != vk::Result::eSuccess) return false;
		const vk::ShaderModule vs      = DsNatModule(g, GPU_DS_SOMBRAS_SPV, std::size(GPU_DS_SOMBRAS_SPV));
		const vk::ShaderModule vs_skin = DsNatModule(g, GPU_DS_SOMBRAS_SKIN_SPV, std::size(GPU_DS_SOMBRAS_SKIN_SPV));
		if (!vs || !vs_skin) {
			if (vs) g.device.destroyShaderModule(vs, nullptr);
			if (vs_skin) g.device.destroyShaderModule(vs_skin, nullptr);
			return false;
		}
		vk::PipelineShaderStageCreateInfo stage {};
		stage.stage  = vk::ShaderStageFlagBits::eVertex;
		stage.module = vs;
		stage.pName  = "main";
		const vk::VertexInputBindingDescription   vbind {0, 12, vk::VertexInputRate::eVertex};
		const vk::VertexInputAttributeDescription vattr {0, 0, vk::Format::eR32G32B32Sfloat, 0};
		vk::PipelineVertexInputStateCreateInfo    vertex_input {};
		vertex_input.vertexBindingDescriptionCount   = 1;
		vertex_input.pVertexBindingDescriptions      = &vbind;
		vertex_input.vertexAttributeDescriptionCount = 1;
		vertex_input.pVertexAttributeDescriptions    = &vattr;
		vk::PipelineInputAssemblyStateCreateInfo input_assembly {};
		input_assembly.topology = vk::PrimitiveTopology::eTriangleList;
		vk::PipelineViewportStateCreateInfo viewport {};
		viewport.viewportCount = 1;
		viewport.scissorCount  = 1;
		vk::PipelineRasterizationStateCreateInfo rasterization {};
		rasterization.polygonMode = vk::PolygonMode::eFill;
		rasterization.lineWidth   = 1.0f;
		vk::PipelineMultisampleStateCreateInfo multisample {};
		multisample.rasterizationSamples = vk::SampleCountFlagBits::e1;
		vk::PipelineDepthStencilStateCreateInfo depth {};
		vk::PipelineColorBlendStateCreateInfo   color_blend {};
		const std::array dynamic_states {vk::DynamicState::eViewport,         vk::DynamicState::eScissor,
		                                 vk::DynamicState::eDepthBias,        vk::DynamicState::eDepthBiasEnable,
		                                 vk::DynamicState::eDepthTestEnable,  vk::DynamicState::eDepthWriteEnable,
		                                 vk::DynamicState::eDepthCompareOp,   vk::DynamicState::eCullMode,
		                                 vk::DynamicState::eFrontFace};
		vk::PipelineDynamicStateCreateInfo dynamic {};
		dynamic.dynamicStateCount = static_cast<uint32_t>(dynamic_states.size());
		dynamic.pDynamicStates    = dynamic_states.data();
		vk::PipelineRenderingCreateInfo rendering {};
		rendering.depthAttachmentFormat = format;
		vk::GraphicsPipelineCreateInfo create {};
		create.pNext               = &rendering;
		create.stageCount          = 1;
		create.pStages             = &stage;
		create.pVertexInputState   = &vertex_input;
		create.pInputAssemblyState = &input_assembly;
		create.pViewportState      = &viewport;
		create.pRasterizationState = &rasterization;
		create.pMultisampleState   = &multisample;
		create.pDepthStencilState  = &depth;
		create.pColorBlendState    = &color_blend;
		create.pDynamicState       = &dynamic;
		create.layout              = s.draw_layout;
		const vk::Result made = g.device.createGraphicsPipelines(nullptr, 1, &create, nullptr, &s.draw_pipeline);
		// (SKIN) El mismo estado con el VS de skinning (mismo layout: UBO de camara + 64 bytes).
		stage.module               = vs_skin;
		const vk::Result made_skin = made == vk::Result::eSuccess
		                                 ? g.device.createGraphicsPipelines(nullptr, 1, &create, nullptr, &s.draw_pipeline_skin)
		                                 : made;
		// (RENDER-NATIVO) El mismo estado con gpu_rn_sombras.vert (mismo layout: UBO de camara + 64 bytes = 3 filas).
		const vk::ShaderModule vs_inst = DsNatModule(g, GPU_RN_SOMBRAS_SPV, std::size(GPU_RN_SOMBRAS_SPV));
		vk::Result made_inst = vk::Result::eErrorInitializationFailed;
		if (vs_inst && made_skin == vk::Result::eSuccess) {
			stage.module = vs_inst;
			made_inst    = g.device.createGraphicsPipelines(nullptr, 1, &create, nullptr, &s.draw_pipeline_inst);
		}
		if (vs_inst) g.device.destroyShaderModule(vs_inst, nullptr);
		if (made_inst != vk::Result::eSuccess) s.draw_pipeline_inst = nullptr; // (sin el: solo el VS de 121 dwords)
		// (12-07m, KYTY_RN_SOMBRAS_ZCLIP) Variantes SIN recorte en Z: lo mismo que el emulador (shaders.cpp:1403,
		// depthClipEnable = PA_CL_CLIP_CNTL IsZClipEnabled, pipelineCache.cpp:6105) cuando la cascada lo desactiva.
		{
			vk::PipelineRasterizationDepthClipStateCreateInfoEXT sin_clip {};
			sin_clip.depthClipEnable = VK_FALSE;
			rasterization.pNext      = &sin_clip;
			stage.module             = vs;
			if (made == vk::Result::eSuccess && g.device.createGraphicsPipelines(nullptr, 1, &create, nullptr, &s.draw_pipeline_nc) != vk::Result::eSuccess)
				s.draw_pipeline_nc = nullptr;
			if (s.draw_pipeline_inst) {
				const vk::ShaderModule vs_inst2 = DsNatModule(g, GPU_RN_SOMBRAS_SPV, std::size(GPU_RN_SOMBRAS_SPV));
				if (vs_inst2) {
					stage.module = vs_inst2;
					if (g.device.createGraphicsPipelines(nullptr, 1, &create, nullptr, &s.draw_pipeline_inst_nc) != vk::Result::eSuccess)
						s.draw_pipeline_inst_nc = nullptr;
					g.device.destroyShaderModule(vs_inst2, nullptr);
				}
			}
			rasterization.pNext = nullptr;
		}
		g.device.destroyShaderModule(vs, nullptr);
		g.device.destroyShaderModule(vs_skin, nullptr);
		if (made != vk::Result::eSuccess || made_skin != vk::Result::eSuccess) return false;
	}
	// Comparacion: A, B (muestreadas) y el resultado.
	{
		std::array<vk::DescriptorSetLayoutBinding, 3> bindings {};
		bindings[0] = {0, vk::DescriptorType::eCombinedImageSampler, 1, vk::ShaderStageFlagBits::eCompute, nullptr};
		bindings[1] = {1, vk::DescriptorType::eCombinedImageSampler, 1, vk::ShaderStageFlagBits::eCompute, nullptr};
		bindings[2] = {2, vk::DescriptorType::eStorageBuffer, 1, vk::ShaderStageFlagBits::eCompute, nullptr};
		vk::DescriptorSetLayoutCreateInfo set {};
		set.flags        = vk::DescriptorSetLayoutCreateFlagBits::ePushDescriptorKHR;
		set.bindingCount = static_cast<uint32_t>(bindings.size());
		set.pBindings    = bindings.data();
		if (g.device.createDescriptorSetLayout(&set, nullptr, &s.cmp_set) != vk::Result::eSuccess) return false;
		const vk::PushConstantRange  push {vk::ShaderStageFlagBits::eCompute, 0, 16};
		vk::PipelineLayoutCreateInfo layout {};
		layout.setLayoutCount         = 1;
		layout.pSetLayouts            = &s.cmp_set;
		layout.pushConstantRangeCount = 1;
		layout.pPushConstantRanges    = &push;
		if (g.device.createPipelineLayout(&layout, nullptr, &s.cmp_layout) != vk::Result::eSuccess) return false;
		const vk::ShaderModule cs = DsNatModule(g, GPU_DS_SOMBRAS_CMP_SPV, std::size(GPU_DS_SOMBRAS_CMP_SPV));
		if (!cs) return false;
		vk::ComputePipelineCreateInfo pipeline {};
		pipeline.stage.stage  = vk::ShaderStageFlagBits::eCompute;
		pipeline.stage.module = cs;
		pipeline.stage.pName  = "main";
		pipeline.layout       = s.cmp_layout;
		const vk::Result made = g.device.createComputePipelines(nullptr, 1, &pipeline, nullptr, &s.cmp_pipeline);
		g.device.destroyShaderModule(cs, nullptr);
		if (made != vk::Result::eSuccess) return false;
	}
	// (diagnostico, KYTY_NATIVO_SOMBRAS_DIAG=1) 8 muestras de 64 bytes de vertices de skinning, leidas por la CPU.
	if (!DsNatCreateBuffer(g, 8 * 64, VK_BUFFER_USAGE_TRANSFER_DST_BIT, true, s.diag_buf, s.diag_mem, s.diag_map)) s.diag_buf = VK_NULL_HANDLE;
	s.broken = false;
	s.ready  = true;
	return true;
}

void DsNatBarrier(vk::CommandBuffer command, DsNatImage& image, vk::ImageLayout to, vk::PipelineStageFlags2 src_stage,
                  vk::AccessFlags2 src_access, vk::PipelineStageFlags2 dst_stage, vk::AccessFlags2 dst_access) {
	vk::ImageMemoryBarrier2 b {};
	b.srcStageMask        = src_stage;
	b.srcAccessMask       = src_access;
	b.dstStageMask        = dst_stage;
	b.dstAccessMask       = dst_access;
	b.oldLayout           = image.layout;
	b.newLayout           = to;
	b.srcQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED;
	b.dstQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED;
	b.image               = vk::Image(image.image);
	b.subresourceRange    = vk::ImageSubresourceRange {vk::ImageAspectFlagBits::eDepth, 0, 1, 0, 1};
	vk::DependencyInfo dependency {};
	dependency.imageMemoryBarrierCount = 1;
	dependency.pImageMemoryBarriers    = &b;
	command.pipelineBarrier2(dependency);
	image.layout = to;
}

// La capa `layer` de la imagen de la cache <-> la imagen propia (to_game: propia -> juego). La de la cache vuelve a su
// estado previo con su propio Transit.
void DsNatCopyLayer(vk::CommandBuffer command, Image* image, uint32_t layer, DsNatImage& own, bool to_game) {
	constexpr auto  all     = vk::PipelineStageFlagBits2::eAllCommands;
	const auto      aspect  = vk::ImageAspectFlagBits::eDepth;
	const VulkanImageState previous = image->CurrentState();
	ImageSubresourceRange  range {};
	range.base_level  = 0;
	range.level_count = 1;
	range.base_layer  = layer;
	range.layer_count = 1;
	if (to_game) {
		image->Transit(vk::ImageLayout::eTransferDstOptimal, vk::AccessFlagBits2::eTransferWrite, range, command);
		DsNatBarrier(command, own, vk::ImageLayout::eTransferSrcOptimal, all, vk::AccessFlagBits2::eMemoryWrite,
		             vk::PipelineStageFlagBits2::eTransfer, vk::AccessFlagBits2::eTransferRead);
	} else {
		image->Transit(vk::ImageLayout::eTransferSrcOptimal, vk::AccessFlagBits2::eTransferRead, range, command);
		DsNatBarrier(command, own, vk::ImageLayout::eTransferDstOptimal, all, vk::AccessFlagBits2::eMemoryRead,
		             vk::PipelineStageFlagBits2::eTransfer, vk::AccessFlagBits2::eTransferWrite);
	}
	vk::ImageCopy region {};
	region.srcSubresource = vk::ImageSubresourceLayers {aspect, 0, to_game ? 0u : layer, 1};
	region.dstSubresource = vk::ImageSubresourceLayers {aspect, 0, to_game ? layer : 0u, 1};
	region.extent         = vk::Extent3D {g_ds_nat.extent.width, g_ds_nat.extent.height, 1};
	if (to_game)
		command.copyImage(vk::Image(own.image), vk::ImageLayout::eTransferSrcOptimal, image->backing.image,
		                  vk::ImageLayout::eTransferDstOptimal, 1, &region);
	else
		command.copyImage(image->backing.image, vk::ImageLayout::eTransferSrcOptimal, vk::Image(own.image),
		                  vk::ImageLayout::eTransferDstOptimal, 1, &region);
	if (previous.layout != vk::ImageLayout::eUndefined) image->Transit(previous.layout, previous.access_mask, range, command);
}

// (DIAG) [cascada][cubo][mezcla de VS] = {pixeles nativo mas cerca, cubos con error, cubos sin error}.
uint64_t g_ds_nat_err[4][4][8][3] {};
void DsNatErrReport() {
	struct Row { uint64_t px, bad, good; uint32_t c, b, m; };
	Row rows[128];
	uint32_t n = 0;
	for (uint32_t c = 0; c < 4; ++c)
		for (uint32_t b = 0; b < 4; ++b)
			for (uint32_t m = 0; m < 8; ++m)
				if (g_ds_nat_err[c][b][m][1] + g_ds_nat_err[c][b][m][2] != 0)
					rows[n++] = {g_ds_nat_err[c][b][m][0], g_ds_nat_err[c][b][m][1], g_ds_nat_err[c][b][m][2], c, b, m};
	std::sort(rows, rows + n, [](const Row& x, const Row& y) { return x.px > y.px; });
	for (uint32_t i = 0; i < n && i < 10; ++i)
		std::printf("[nativo-sombras] DIAG error top%u: cascada %u cubo %u mezcla %s%s%s: nativo_mas_cerca=%llu px en %llu cubos (sin error %llu)\n",
		            i + 1, rows[i].c, rows[i].b, (rows[i].m & 1u) ? "estatico " : "", (rows[i].m & 2u) ? "skin " : "",
		            (rows[i].m & 4u) ? "vs_skin_sin_skin" : "", static_cast<unsigned long long>(rows[i].px),
		            static_cast<unsigned long long>(rows[i].bad), static_cast<unsigned long long>(rows[i].good));
}
// Los resultados de las comparaciones cuyo tick ya termino la GPU; cada 10 s, la linea por cascada.
void DsNatPoll(CommandScheduler& scheduler, GraphicContext& g) {
	namespace H = DsNativoSombras;
	auto& s = g_ds_nat;
	if (s.ready) {
		for (uint32_t i = 0; i < DsNatRing; ++i) {
			auto& p = s.pending[i];
			if (!p.busy || !scheduler.IsFree(p.tick)) continue;
			vmaInvalidateAllocation(g.allocator, s.res_mem, VkDeviceSize {i} * DsNatResultStride, DsNatResultStride);
			uint32_t r[6];
			std::memcpy(r, s.res_map + uint64_t {i} * DsNatResultStride, sizeof(r));
			// r: iguales, error maximo (bits), pixeles con el nativo mas cerca, con el emulado mas cerca.
			const uint32_t c = p.pass;
			s.eq[c] += r[0];
			s.total[c] += p.pixels;
			s.drawn[c] += p.drawn;
			++s.compared[c];
			if (r[1] > s.max_err[c]) s.max_err[c] = r[1];
			s.nat_small[c] += r[4];
			if (r[5] > s.nat_max[c]) s.nat_max[c] = r[5];
			if (r[2] != 0 && H::NatDiag()) {
				// (DIAG) Cubos con pixeles donde el nativo queda MAS CERCA que el juego (= error del nativo): agregado por
				// cascada x cubo x mezcla de VS (linea cada 10 s, 10 mas grandes) y los 30 primeros cubos con su detalle.
				g_ds_nat_err[c & 3u][p.bucket & 3u][p.mix & 7u][0] += r[2];
				g_ds_nat_err[c & 3u][p.bucket & 3u][p.mix & 7u][1] += 1;
				static uint32_t shown = 0;
				if (shown < 30) {
					++shown;
					std::printf("[nativo-sombras] DIAG error cascada %u cubo %u: nativo_mas_cerca=%u px err_max=%g | entradas: estaticas=%u "
					            "skinning=%u vs_skin_sin_skin=%u s10_heredado=%u completo=%u | ES %llx %llx %llx %llx\n",
					            c, p.bucket, r[2], [&] { float f = 0; std::memcpy(&f, &r[1], 4); return double(f); }(), p.n_static, p.n_skin, p.n_skinvs_static, p.n_s10,
					            p.full ? 1u : 0u, static_cast<unsigned long long>(p.es[0]), static_cast<unsigned long long>(p.es[1]),
					            static_cast<unsigned long long>(p.es[2]), static_cast<unsigned long long>(p.es[3]));
				}
			}
			if (r[2] == 0 && H::NatDiag()) g_ds_nat_err[c & 3u][p.bucket & 3u][p.mix & 7u][2] += 1;
			if (p.skin) {
				++s.skin_cubes[c];
				s.skin_eq[c] += r[0];
				s.skin_total[c] += p.pixels;
				s.skin_native_near[c] += r[2];
			}
			if (p.cleared) {
				++s.clr_cubes[c];
				s.clr_eq[c] += r[0];
				s.clr_total[c] += p.pixels;
				s.clr_native_near[c] += r[2];
			}
			if (p.full) {
				++s.full_cubes[c];
				s.full_eq[c] += r[0];
				s.full_total[c] += p.pixels;
				if (r[1] > s.full_max_err[c]) s.full_max_err[c] = r[1];
			} else {
				++s.part_cubes[c];
				s.part_eq[c] += r[0];
				s.part_total[c] += p.pixels;
				s.part_native_near[c] += r[2];
				s.part_emu_near[c] += r[3];
			}
			p.busy = false;
		}
	}
	const auto now = std::chrono::steady_clock::now();
	if (now - s.last_report < std::chrono::seconds(10)) return;
	s.last_report = now;
	if (H::NatDiag()) DsNatErrReport();
	const auto pc = [](uint64_t a, uint64_t b) { return b != 0 ? 100.0 * double(a) / double(b) : 0.0; };
	const auto fl = [](uint32_t bits) {
		float f = 0;
		std::memcpy(&f, &bits, sizeof(f));
		return double(f);
	};
	bool any = false;
	if (H::NatDiag() && s.ready) {
		static uint32_t printed = 0;
		for (; printed < s.diag_used && scheduler.IsFree(s.diag_tick[printed]); ++printed) {
			vmaInvalidateAllocation(g.allocator, s.diag_mem, VkDeviceSize {printed} * 64, 64);
			float f[16];
			std::memcpy(f, s.diag_map + uint64_t {printed} * 64, sizeof(f));
			std::printf("[nativo-sombras] DIAG skinning cascada %u V# base=%llx stride=%u registros=%u: primeros vertices %g %g %g | %g %g %g "
			            "| %g %g %g | %g %g %g\n",
			            s.diag_info[printed][2], static_cast<unsigned long long>(s.diag_vbase[printed]), s.diag_info[printed][0],
			            s.diag_info[printed][1], double(f[0]), double(f[1]), double(f[2]), double(f[3]), double(f[4]), double(f[5]),
			            double(f[6]), double(f[7]), double(f[8]), double(f[9]), double(f[10]), double(f[11]));
		}
		std::printf("[nativo-sombras] DIAG VS (ES) de las entradas estaticas: %llx %llx %llx %llx | con skinning: %llx %llx %llx %llx\n",
		            static_cast<unsigned long long>(s.diag_es_static[0]), static_cast<unsigned long long>(s.diag_es_static[1]),
		            static_cast<unsigned long long>(s.diag_es_static[2]), static_cast<unsigned long long>(s.diag_es_static[3]),
		            static_cast<unsigned long long>(s.diag_es_skin[0]), static_cast<unsigned long long>(s.diag_es_skin[1]),
		            static_cast<unsigned long long>(s.diag_es_skin[2]), static_cast<unsigned long long>(s.diag_es_skin[3]));
	}
	for (uint32_t c = 0; c < 4; ++c) {
		if (s.events[c] == 0 && s.fails[c] == 0) continue;
		any = true;
		// (=1 solo con cubos completos: >= 99,9 % de pixeles iguales en ellos)
		// (Validada: >= 99,9 % iguales en sus cubos completos, o, sin completos, >= 50 cubos parciales comparados con
		// "nativo mas cerca" = 0 (el nativo nunca pinta donde el juego no) y ninguno completo por debajo.)
		const bool full_ok = s.full_total[c] != 0 && pc(s.full_eq[c], s.full_total[c]) >= 99.9;
		// (Log 20261125-030831-604: la cascada 0 no tiene cubos completos y con =3 muestreado (1 de cada 16) solo compara
		// ~43 parciales por ventana: nunca llegaba a 50. Ahora se acumulan entre ventanas: >= 50 parciales seguidos con
		// "nativo mas cerca" = 0; un solo pixel nativo mas cerca reinicia la cuenta.)
		if (s.part_native_near[c] != 0) s.part_ok_run[c] = 0;
		else s.part_ok_run[c] += s.part_cubes[c];
		const bool part_ok = s.full_total[c] == 0 && s.part_ok_run[c] >= 50;
		if (full_ok || part_ok) H::g_nat_proven[c].store(true, std::memory_order_relaxed);
		// (SKIN, log 20261125-045715-006: la cascada 2 se valido sin comparar ningun cubo con skinning y reemplazaba esas
		// entradas.) Validacion propia: >= 20 cubos con skinning comparados seguidos, cada ventana >= 99,9 % iguales y
		// "nativo mas cerca" = 0; una ventana peor la retira. Sin ella no se reemplaza nada en la cascada (sigue comparando).
		if (s.skin_cubes[c] != 0) {
			// (T39 11-27: tras d6591e84 el "nativo mas cerca" del skinning es 0,004-0,006 % de los pixeles con err_max
			// 0,0006-0,0019 en cubos completos (T38, con el error de los vertices: 0,3-0,66). Con "= 0" no se validaba nunca y
			// las cascadas 1 y 2 (todos sus cubos con skinning) dejaron de reemplazar. Ahora tambien vale: <= 0,01 % de pixeles
			// con el nativo mas cerca y el mayor |nativo-juego| de esos <= 0,004 (KYTY_NATIVO_SOMBRAS_SKIN_ERR; 0 = como antes).)
			static const float skin_err = [] {
				const char* text = std::getenv("KYTY_NATIVO_SOMBRAS_SKIN_ERR");
				const float v    = text != nullptr ? std::strtof(text, nullptr) : 0.004f;
				return v >= 0.0f && v < 0.05f ? v : 0.004f;
			}();
			float nat_max = 0;
			std::memcpy(&nat_max, &s.nat_max[c], 4);
			const bool near_small = skin_err > 0.0f && pc(s.skin_native_near[c], s.skin_total[c]) <= 0.01 && nat_max <= skin_err;
			const bool skin_ok    = pc(s.skin_eq[c], s.skin_total[c]) >= 99.9 && (s.skin_native_near[c] == 0 || near_small);
			if (skin_ok) s.skin_ok_run[c] += s.skin_cubes[c];
			else {
				s.skin_ok_run[c] = 0;
				H::g_nat_skin_proven[c].store(false, std::memory_order_relaxed);
			}
			if (s.skin_ok_run[c] >= 20) H::g_nat_skin_proven[c].store(true, std::memory_order_relaxed);
		}
		std::printf("[nativo-sombras] =%u cascada %u: iguales %.3f%% err_max %g dibujados %llu | completos: cubos=%llu iguales=%.3f%% "
		            "err_max=%g | parciales: cubos=%llu iguales=%.3f%% nativo_mas_cerca=%.3f%% (error) emulado_mas_cerca=%.3f%% "
		            "(omitidas) | con clear HTILE al empezar: cubos=%llu iguales=%.3f%% nativo_mas_cerca=%.3f%% | cubos=%llu "
		            "comparados=%llu sin_comparar(1 de cada N)=%llu reemplazados=%llu fallos_gpu=%llu (ultimo: %s)%s\n",
		            H::Mode(), c, pc(s.eq[c], s.total[c]), fl(s.max_err[c]), static_cast<unsigned long long>(s.drawn[c]),
		            static_cast<unsigned long long>(s.full_cubes[c]), pc(s.full_eq[c], s.full_total[c]), fl(s.full_max_err[c]),
		            static_cast<unsigned long long>(s.part_cubes[c]), pc(s.part_eq[c], s.part_total[c]),
		            pc(s.part_native_near[c], s.part_total[c]), pc(s.part_emu_near[c], s.part_total[c]),
		            static_cast<unsigned long long>(s.clr_cubes[c]), pc(s.clr_eq[c], s.clr_total[c]),
		            pc(s.clr_native_near[c], s.clr_total[c]),
		            static_cast<unsigned long long>(s.events[c]), static_cast<unsigned long long>(s.compared[c]),
		            static_cast<unsigned long long>(s.sampled_out[c]),
		            static_cast<unsigned long long>(s.replaced[c]), static_cast<unsigned long long>(s.fails[c]),
		            s.why[c] != nullptr ? s.why[c] : "-",
		            H::g_nat_proven[c].load(std::memory_order_relaxed) ? " [validada: apta para =1]" : "");
		// (Rendimiento: de las entradas de sombra de esta cascada que llegaron a la GPU con datos, cuantos draws del juego
		// se saltaron (los hace el nativo), y cuantas entradas nativas se dibujaron dos veces.)
		std::printf("[nativo-sombras] =%u cascada %u: draws del juego saltados %.1f%% (%llu de %llu entradas con datos; en cubos "
		            "reemplazados %llu de %llu draws) | dibujados dos veces=%llu | cubos reemplazados con clear HTILE (1er draw "
		            "del juego conservado)=%llu | no reemplazados por test no min/max=%llu por MINPARCIAL=%llu | DCB entre marcas: draws directos=%llu "
		            "INDIRECT_BUFFER=%llu sin marca de fin en el bufer=%llu; vistos por DsNatBeforeDraw=%llu | cubos =1 sin dibujo "
		            "nativo (un solo draw del juego o fallo antes de saltar)=%llu | dentro del render pass del emulador=%llu, "
		            "no posible=%llu | CASCADA: pases=%llu cubos=%llu no agrupados (ranura/camara/fallo)=%llu con clear a mitad=%llu\n",
		            H::Mode(), c, pc(s.game_skipped[c], s.entries_seen[c]), static_cast<unsigned long long>(s.game_skipped[c]),
		            static_cast<unsigned long long>(s.entries_seen[c]), static_cast<unsigned long long>(s.game_skipped[c]),
		            static_cast<unsigned long long>(s.game_draws[c]), static_cast<unsigned long long>(s.doubled[c]),
		            static_cast<unsigned long long>(s.quiet_clear[c]), static_cast<unsigned long long>(s.quiet_order[c]), static_cast<unsigned long long>(s.quiet_min[c]),
		            static_cast<unsigned long long>(s.dcb_direct[c]), static_cast<unsigned long long>(s.dcb_ib[c]),
		            static_cast<unsigned long long>(s.dcb_noend[c]), static_cast<unsigned long long>(s.seen_all[c]),
		            static_cast<unsigned long long>(s.replace_undone[c]), static_cast<unsigned long long>(s.inpass_yes[c]),
		            static_cast<unsigned long long>(s.inpass_no[c]), static_cast<unsigned long long>(s.groups[c]),
		            static_cast<unsigned long long>(s.group_cubes[c]), static_cast<unsigned long long>(s.group_abort[c]),
		            static_cast<unsigned long long>(s.group_clear[c]));
		std::printf("[nativo-sombras] =%u cascada %u: SALTO cubos saltados enteros en ProcessPm4=%llu no saltados=%llu (ultimo: %s) | "
			            "clears HTILE hechos en nativo=%llu | imagen resuelta distinta tras el nativo=%llu\n",
			            H::Mode(), c, static_cast<unsigned long long>(s.whole_cubes[c]), static_cast<unsigned long long>(s.whole_no[c]),
			            s.whole_why[c] != nullptr ? s.whole_why[c] : "-", static_cast<unsigned long long>(s.native_clears[c]),
			            static_cast<unsigned long long>(s.img_changed[c]));
		s.whole_cubes[c] = s.whole_no[c] = s.native_clears[c] = s.img_changed[c] = 0;
		s.whole_why[c]   = nullptr;
		s.replace_undone[c] = s.inpass_yes[c] = s.inpass_no[c] = 0;
		s.groups[c] = s.group_cubes[c] = s.group_abort[c] = s.group_clear[c] = 0;
		s.dcb_direct[c] = s.dcb_ib[c] = s.dcb_noend[c] = s.seen_all[c] = 0;
		s.game_draws[c] = s.game_skipped[c] = s.doubled[c] = s.quiet_clear[c] = s.quiet_order[c] = s.quiet_min[c] = s.entries_seen[c] = 0;
		s.eq[c] = s.total[c] = s.drawn[c] = s.events[c] = s.compared[c] = s.fails[c] = s.replaced[c] = 0;
		s.full_cubes[c] = s.full_eq[c] = s.full_total[c] = 0;
		if (H::NatSkinOn())
			std::printf("[nativo-sombras] =%u cascada %u: SKIN cubos con skinning nativo comparados=%llu iguales=%.3f%% "
			            "nativo_mas_cerca=%.3f%% | entradas con skinning dibujadas=%llu sin bufer en la cache=%llu | validada con "
			            "skinning=%s (seguidos %llu)\n",
			            H::Mode(), c, static_cast<unsigned long long>(s.skin_cubes[c]), pc(s.skin_eq[c], s.skin_total[c]),
			            pc(s.skin_native_near[c], s.skin_total[c]), static_cast<unsigned long long>(s.skin_drawn[c]),
			            static_cast<unsigned long long>(s.skin_missing[c]), H::g_nat_skin_proven[c].load() ? "si" : "no",
			            static_cast<unsigned long long>(s.skin_ok_run[c]));
		{
			float f = 0;
			std::memcpy(&f, &s.nat_max[c], 4);
			std::printf("[nativo-sombras] =%u cascada %u: TOL nativo mas cerca dentro de tolerancia=%llu px (no cuentan como error), "
			            "mayor |nativo-juego| con el nativo mas cerca=%g (KYTY_NATIVO_SOMBRAS_TOL)\n",
			            H::Mode(), c, static_cast<unsigned long long>(s.nat_small[c]), double(f));
			s.nat_small[c] = 0;
			s.nat_max[c]   = 0;
		}
		s.skin_cubes[c] = s.skin_eq[c] = s.skin_total[c] = s.skin_native_near[c] = s.skin_drawn[c] = s.skin_missing[c] = 0;
		s.clr_cubes[c] = s.clr_eq[c] = s.clr_total[c] = s.clr_native_near[c] = s.sampled_out[c] = 0;
		s.part_cubes[c] = s.part_eq[c] = s.part_total[c] = s.part_native_near[c] = s.part_emu_near[c] = 0;
		s.max_err[c] = s.full_max_err[c] = 0;
		s.why[c]     = nullptr;
	}
	if (any) {
		char cubes[1024], entries[1024], info[512];
		H::NatFormatWhy(H::g_nat_cube_why, cubes, sizeof(cubes));
		H::NatFormatWhy(H::g_nat_entry_why, entries, sizeof(entries));
		H::NatFormatWhy(H::g_nat_info_why, info, sizeof(info));
		std::printf("[nativo-sombras] captura (acumulado): cubos capturados=%llu sin ninguna entrada omitida=%llu | cubos sin "
		            "captura por motivo: %s | entradas omitidas por motivo: %s | info: %s | draws directos del recorrido fuera del "
		            "hilo de la GPU normal (acumulado): pasada de estado=%llu especulacion=%llu otro hilo=%llu\n",
		            static_cast<unsigned long long>(H::g_nat_cubes.load()), static_cast<unsigned long long>(H::g_nat_cubes_full.load()),
		            cubes[0] != '\0' ? cubes : "-", entries[0] != '\0' ? entries : "-", info[0] != '\0' ? info : "-",
		            static_cast<unsigned long long>(H::g_nat_draws_elsewhere[0].load()),
		            static_cast<unsigned long long>(H::g_nat_draws_elsewhere[1].load()),
		            static_cast<unsigned long long>(H::g_nat_draws_elsewhere[2].load()));
	}
	std::fflush(stdout);
}

bool DsNatStart(RenderContext& context, CommandBuffer& buffer, int role, uint64_t addr, uint32_t layer);
void DsNatQuiet();

} // namespace

namespace {
// La capa `layer` de la imagen de las cascadas tiene un clear HTILE pendiente (IsMetaCleared toma el candado de la cache:
// la direccion del HTILE con el candado, la consulta sin el).
bool DsNatClearPending(RenderContext& context, uint32_t layer) {
	auto&    cache        = context.GetTextureCache();
	uint64_t meta_address = 0;
	bool     meta_htile   = false;
	{
		std::scoped_lock meta_lock {cache.DsNatLock()};
		if (const auto* im = cache.TryGetImage(g_ds_nat.shadow_id); im != nullptr) {
			meta_htile   = im->info.metadata.kind == ImageMetadataKind::Htile;
			meta_address = im->info.metadata.range.address;
		}
	}
	return meta_htile && cache.IsMetaCleared(meta_address, layer);
}

// (Clear nativo) Si la capa tiene un clear HTILE pendiente, lo que haria el emulador en su render pass (renderDraw.cpp:
// IsMetaCleared -> loadOp clear con DB_DEPTH_CLEAR o el valor uniforme del relleno; TouchMeta(.., false) lo consume).
struct DsNatClearInfo {
	bool     pending = false, load_clear = false;
	float    value = 0.0f;
	uint64_t meta  = 0;
};
DsNatClearInfo DsNatClearQuery(RenderContext& context, CommandBuffer& buffer, uint32_t layer) {
	auto&          cache = context.GetTextureCache();
	DsNatClearInfo r {};
	bool           htile = false, stencil_compressed = false;
	{
		std::scoped_lock meta_lock {cache.DsNatLock()};
		if (const auto* im = cache.TryGetImage(g_ds_nat.shadow_id); im != nullptr) {
			htile              = im->info.metadata.kind == ImageMetadataKind::Htile;
			r.meta             = im->info.metadata.range.address;
			stencil_compressed = im->info.metadata.stencil_compressed;
		}
	}
	uint32_t fill  = 0;
	bool     known = false;
	r.pending      = htile && cache.IsMetaCleared(r.meta, layer, &fill, &known);
	if (!r.pending) return r;
	const bool uniform = known && !htile_fill_clears_depth(fill) && htile_fill_depth_uniform(fill, stencil_compressed);
	r.load_clear       = !known || htile_fill_clears_depth(fill) || uniform;
	r.value            = uniform ? htile_fill_depth_value(fill, stencil_compressed) : DsNatClearValido(buffer.GetRegisters().GetDepthClearValue(), layer);
	return r;
}

// Vertices e indices de cada draw de una ranura: MALLA-NATIVA (Lookup; su candado, tal como esta disenado). Devuelve
// las entradas dibujables; `empty`: las vacias. Una entrada sin VkBuffer o sin alinear se omite (el cubo pasa a parcial).
uint32_t DsNatLookups(BufferCache& buffers, const DsNativoSombras::NatSlot* slot, std::vector<std::pair<vk::Buffer, uint64_t>>& vb,
                      std::vector<std::pair<vk::Buffer, uint64_t>>& ib, std::vector<uint8_t>& native, bool& has_skin,
                      uint32_t& empty) {
	namespace H         = DsNativoSombras;
	const uint32_t count = slot->count;
	vb.resize(count);
	ib.resize(count);
	native.assign(count, 0);
	has_skin          = false;
	uint32_t drawable = 0;
	empty             = 0;
	using Got = decltype(buffers.ObtainMallaNativa(0, 0));
	struct Hit {
		uint64_t addr = 0, size = 0;
		Got      got {};
	};
	std::array<Hit, 16> hits {};
	uint32_t            hit_next = 0;
	const auto cached = [&](uint64_t addr, uint64_t size) {
		for (const auto& h: hits)
			if (h.addr == addr && h.size == size && h.addr != 0) return h.got;
		auto& h = hits[hit_next++ % hits.size()];
		h.addr  = addr;
		h.size  = size;
		h.got   = buffers.ObtainMallaNativa(addr, size);
		return h.got;
	};
	for (uint32_t k = 0; k < count; ++k) {
		const auto& dr = slot->draws[k];
		vb[k]        = {vk::Buffer {}, 0};
		ib[k]        = {vk::Buffer {}, 0};
		if (dr.skip == 2u) {
			++empty; // (vacia: tampoco la dibuja el juego)
			continue;
		}
		if (dr.skip != 0) continue;
		const uint64_t ibyte = (uint64_t {dr.istart} + dr.icount) * (dr.index32 != 0 ? 4u : 2u);
		if (dr.skin != 0) {
			// (Skinning: los indices son del CMesh (MALLA-NATIVA); los vertices, de la cache en la marca de fin.)
			const auto [ibuf, ioff] = cached(dr.ibase, ibyte);
			if (ibuf != nullptr && ioff % (dr.index32 != 0 ? 4u : 2u) != 0) {
				H::NatCount(H::g_nat_entry_why, "skinning: indices sin alinear");
				continue;
			}
			// (11-27) Sin VkBuffer de MALLA-NATIVA (KYTY_MALLA_NATIVA=0 o aun sin preparar): el indice se toma con el candado
			// de render de la cache de buferes del emulador (DsNatResolveCache), el mismo VkBuffer que usa el draw emulado.
			ib[k]     = {ibuf != nullptr ? ibuf->Handle() : vk::Buffer {}, ibuf != nullptr ? ioff : 0};
			native[k] = 1;
			has_skin  = true;
			++drawable;
			continue;
		}
		// (Cache por llamada: la misma malla se repite en el cubo; un Lookup (candado de MALLA) por bloque distinto.)
		const auto [vbuf, voff] = cached(dr.vbase, uint64_t {dr.vrecords} * dr.vstride);
		const auto [ibuf, ioff] = cached(dr.ibase, ibyte);
		if ((ibuf != nullptr && ioff % (dr.index32 != 0 ? 4u : 2u) != 0) || (vbuf != nullptr && voff % 4u != 0)) {
			H::NatCount(H::g_nat_entry_why, "indice o vertices sin alinear");
			continue;
		}
		// (11-27, log 20261127-033027-959: con KYTY_MALLA_NATIVA=0 ninguna entrada tenia VkBuffer -> 0 dibujados) Lo que
		// MALLA-NATIVA no tenga se resuelve luego, con el candado de render, en la cache de buferes (DsNatResolveCache).
		vb[k]     = {vbuf != nullptr ? vbuf->Handle() : vk::Buffer {}, vbuf != nullptr ? voff : 0};
		ib[k]     = {ibuf != nullptr ? ibuf->Handle() : vk::Buffer {}, ibuf != nullptr ? ioff : 0};
		native[k] = 1;
		++drawable;
	}
	return drawable;
}

// (=1, cascada validada sin skinning validado) Las entradas con skinning no las dibuja el nativo: native[k] = 0, su draw
// del juego se hace (DsNatBeforeDraw las empareja igual, en su orden). El resto del cubo sigue en nativo. Devuelve
// cuantas se quitaron.
uint32_t DsNatDropSkin(const DsNativoSombras::NatSlot* slot, std::vector<uint8_t>& native, bool& has_skin) {
	uint32_t n = 0;
	for (uint32_t k = 0; k < slot->count && k < native.size(); ++k)
		if (native[k] != 0 && slot->draws[k].skin != 0) {
			native[k] = 0;
			++n;
		}
	has_skin = false;
	return n;
}
// (s10 heredado, 11-25; ver NatDraw::s10_reg) Las entradas cuyo s10 no estaba en el bloque de la DCB: la GPU del
// emulador usa el valor que ya tiene el registro USER_DATA_GS (gs_user_sgpr), el mismo en todo el bloque (el gancho
// comprobo que nada lo escribe desde el inicio del bloque hasta esos draws). Se lee aqui (hilo de la GPU, estado del
// emulador, sin memoria del juego) y solo se dibuja en nativo si (s10 & 0xffff) == 0 (el gancho copio la fila 0).
// `first`: el cubo en cuyo primer draw se lee el registro (otro bloque -> no se sabe: al juego). Devuelve las quitadas.
uint32_t DsNatS10Gate(CommandBuffer& buffer, const DsNativoSombras::NatSlot* slot, const DsNativoSombras::NatSlot* first,
                      std::vector<uint8_t>& native, bool& has_skin) {
	namespace H = DsNativoSombras;
	const auto& user = buffer.GetShaders().GetVs().gs_user_sgpr;
	uint32_t    dropped = 0, used = 0, other_block = 0, nonzero = 0, bad_reg = 0;
	has_skin = false;
	for (uint32_t k = 0; k < slot->count && k < native.size(); ++k) {
		const auto& dr = slot->draws[k];
		if (native[k] == 0) continue;
		if (dr.s10_reg != 0) {
			const uint32_t id = dr.s10_reg - 0x8Cu;
			const char*    why = nullptr;
			if (id >= 32u) why = "x", ++bad_reg;
			else if (first != nullptr && (first->block != slot->block || slot->sh_full == 0)) why = "x", ++other_block;
			else if ((user.value[id] & 0xFFFFu) != 0) {
				why = "x";
				++nonzero;
				static std::atomic<uint32_t> shown {0};
				if (shown.fetch_add(1, std::memory_order_relaxed) < 8)
					std::printf("[nativo-sombras] s10 heredado != 0: s%u=%08x (reg 0x%x) cascada %u: entrada al juego\n", id + 8u,
					            user.value[id], dr.s10_reg, slot->pass);
			}
			if (why != nullptr) {
				native[k] = 0;
				++dropped;
				continue;
			}
			++used;
		}
		if (dr.skin != 0) has_skin = true;
	}
	if (used != 0) H::NatCountN(H::g_nat_info_why, "s10 heredado = 0 en el registro del emulador: dibujada en nativo (fila 0)", used);
	if (nonzero != 0) H::NatCountN(H::g_nat_entry_why, "skinning: s10 heredado != 0 (la dibuja el juego)", nonzero);
	if (other_block != 0) H::NatCountN(H::g_nat_entry_why, "skinning: s10 heredado de otro bloque de la DCB o bloque no entendido (la dibuja el juego)", other_block);
	if (bad_reg != 0) H::NatCountN(H::g_nat_entry_why, "skinning: s10 heredado fuera de USER_DATA_GS", bad_reg);
	return dropped;
}
bool DsNatSkinProven(uint32_t pass) {
	namespace H = DsNativoSombras;
	return !H::NatSkinOn() || pass > 3u || H::g_nat_skin_proven[pass].load(std::memory_order_relaxed);
}

// (El dibujo nativo de un cubo: =3, en A con la comparacion; =1, en la capa del juego.) Falso: fallo contado, nada
// dibujado. =1 lo llama ANTES de saltar ningun draw del juego (DsNatBeforeDraw, en el segundo draw del cubo): un fallo
// deja el cubo entero al juego (log 20261125-030831-604: zonas sin sombra; antes se dibujaba en la marca de fin, despues
// de haber saltado draws, y un fallo ahi los perdia).
bool DsNatWork(RenderContext& context, CommandBuffer& buffer, int role, uint32_t pass) {
	namespace H = DsNativoSombras;
	const DsSombrasAb::Timer cost(DsSombrasAb::CWork);
	auto& s = g_ds_nat;
	// (=1, clear nativo) Un clear HTILE pendiente en la capa: lo hace el propio render pass nativo (loadOp clear con el
	// valor que usaria el emulador) y se consume en la cache al terminar (TouchMeta), como renderDraw.cpp. Ya no se
	// conserva ningun draw del juego para aplicarlo.
	const DsNatClearInfo clr = s.replace ? DsNatClearQuery(context, buffer, s.layer) : DsNatClearInfo {};
	if ((H::g_nat_dyn_mask.load(std::memory_order_acquire) & (1u << pass)) != 0) {
		s.dyn[pass]    = H::g_nat_dyn_pass[pass]; // (el ultimo resuelto para esta cascada: este cubo o uno anterior)
		s.dyn_ok[pass] = true;
	}
	if (!s.dyn_ok[pass]) return DsNatFail("sin estado dinamico de la cascada aun"), false;
	{
		const auto& regs = buffer.GetRegisters();
		if (regs.GetDepthRenderTarget().z_write_base_addr != s.addr || regs.GetDepthDepthView().slice_start != s.layer)
			return DsNatFail("la imagen o la capa del cubo no son las de la marca"), false;
	}
	if (buffer.IsInvalid() || role != 0 || Spec::Current() != nullptr || FrameCapture::Active() ||
	    SkipShader::g_any.load(std::memory_order_relaxed))
		return DsNatFail("no se puede ahora (especulacion, captura o buffer)"), false;
	// (CASCADA) Los demas cubos de la cascada se dibujan en este mismo pase: sus VkBuffer de malla, ahora (antes de los
	// candados, como al empezar un cubo).
	const bool group_draw = s.replace && s.group_on && !s.group_drawn;
	if (group_draw) {
		auto& buffers = context.GetBufferCache();
		for (size_t c = 1; c < s.group.size(); ++c) {
			auto&    g = s.group[c];
			uint32_t e = 0;
			(void)DsNatLookups(buffers, g.slot, g.vb, g.ib, g.native, g.has_skin, e);
			(void)DsNatS10Gate(buffer, g.slot, s.slot, g.native, g.has_skin);
			if (g.has_skin && !DsNatSkinProven(pass)) (void)DsNatDropSkin(g.slot, g.native, g.has_skin); // (las dibuja el juego)
			if (g.has_skin) s.has_skin = true;
		}
	}
	auto&          scheduler = context.GetCommandScheduler();
	auto&          graphics  = context.GetGraphics();
	// Los anillos: resultados (solo al comparar) y camara (cada cubo; libre cuando la GPU termino su tick).
	const uint32_t ring = s.next % DsNatRing;
	if (!s.replace && s.pending[ring].busy) return DsNatFail("anillo de resultados lleno"), false;
	const uint32_t cam_slot = s.cam_next % DsNatCamRing;
	if (s.cam_tick[cam_slot] != 0 && !scheduler.IsFree(s.cam_tick[cam_slot])) return DsNatFail("anillo de camaras lleno"), false;
	scheduler.PopPendingOperations();
	Envio1::NoteDispatch();
	std::optional<Envio1::Scope> envio1_lock(std::in_place, Envio1::Lock);
	RenderLockGuard              lock(context.GetMutex());
	envio1_lock.reset();
	// (Cache por llamada (la cascada entera con CASCADA): un ObtainBuffer por bufer de skinning distinto, no por entrada.)
	struct SkinHit {
		uint64_t   addr = 0, size = 0;
		vk::Buffer buf {};
		uint64_t   off = 0;
		bool       ok  = false;
	};
	std::vector<SkinHit> skin_hits;
	const auto obtain_skin = [&](BufferCache& buffers, uint64_t addr, uint64_t size, vk::Buffer& out, uint64_t& off) {
		for (const auto& h: skin_hits)
			if (h.addr == addr && h.size == size) return out = h.buf, off = h.off, h.ok;
		const auto [vbuf, voff] = buffers.ObtainBuffer(addr, size, false);
		SkinHit h {addr, size, vbuf != nullptr ? vbuf->Handle() : vk::Buffer {}, voff, vbuf != nullptr && voff % 4u == 0};
		skin_hits.push_back(h);
		return out = h.buf, off = h.off, h.ok;
	};
	// (SKIN) Los vertices de skinning, ahora (con el candado de render, antes del de la cache): la cache de buferes
	// del emulador, como el draw emulado de esa entrada (ObtainBuffer: su VkBuffer y sus esperas entre colas). Aqui
	// y no al empezar el cubo: los draws emulados del cubo pueden rehacer ese bufer entre medias.
	// (11-27) Vertices (sin skinning) e indices que MALLA-NATIVA no dio: la cache de buferes del emulador (ObtainBuffer,
	// como el draw emulado de la entrada), aqui con el candado de render. Lo que no se obtenga lo dibuja el juego.
	{
		auto&      buffers  = context.GetBufferCache();
		const auto resolve  = [&](const DsNativoSombras::NatSlot* sl, std::vector<std::pair<vk::Buffer, uint64_t>>& vbs,
                                 std::vector<std::pair<vk::Buffer, uint64_t>>& ibs, std::vector<uint8_t>& nat) {
			for (uint32_t k = 0; k < sl->count && k < nat.size(); ++k) {
				if (nat[k] == 0) continue;
				const auto& dr = sl->draws[k];
				const uint32_t isz = dr.index32 != 0 ? 4u : 2u;
				if (!ibs[k].first) {
					vk::Buffer b {};
					uint64_t   o = 0;
					if (!obtain_skin(buffers, dr.ibase, (uint64_t {dr.istart} + dr.icount) * isz, b, o) || o % isz != 0) {
						nat[k] = 0;
						vbs[k] = {vk::Buffer {}, 0};
						H::NatCount(H::g_nat_entry_why, "sin VkBuffer de indices en la cache (la dibuja el juego)");
						continue;
					}
					ibs[k] = {b, o};
					H::NatCount(H::g_nat_info_why, "indices de la cache de buferes (sin MALLA-NATIVA)");
				}
				if (dr.skin == 0 && !vbs[k].first) {
					vk::Buffer b {};
					uint64_t   o = 0;
					if (!obtain_skin(buffers, dr.vbase, uint64_t {dr.vrecords} * dr.vstride, b, o)) {
						nat[k] = 0;
						vbs[k] = {vk::Buffer {}, 0};
						H::NatCount(H::g_nat_entry_why, "sin VkBuffer de vertices en la cache (la dibuja el juego)");
						continue;
					}
					vbs[k] = {b, o};
					H::NatCount(H::g_nat_info_why, "vertices de la cache de buferes (sin MALLA-NATIVA)");
				}
			}
		};
		resolve(s.slot, s.vb, s.ib, s.native);
		for (size_t c = 1; group_draw && c < s.group.size(); ++c) resolve(s.group[c].slot, s.group[c].vb, s.group[c].ib, s.group[c].native);
	}
	if (s.has_skin) {
		auto& buffers = context.GetBufferCache();
		for (uint32_t k = 0; k < s.slot->count; ++k) {
			const auto& dr = s.slot->draws[k];
			if (s.native[k] == 0 || dr.skin == 0) continue;
			vk::Buffer vbuf {};
			uint64_t   voff = 0;
			if (!obtain_skin(buffers, dr.vbase, uint64_t {dr.vrecords} * dr.vstride, vbuf, voff)) {
				++s.skin_missing[pass];
				s.native[k] = 0; // (sin dibujo nativo: su draw del juego no se saltara; =1 dibuja antes de saltar)
				continue;
			}
			s.vb[k] = {vbuf, voff};
			++s.skin_drawn[pass];
		}
		for (size_t c = 1; group_draw && c < s.group.size(); ++c) {
			auto& g = s.group[c];
			for (uint32_t k = 0; k < g.slot->count; ++k) {
				const auto& dr = g.slot->draws[k];
				if (g.native[k] == 0 || dr.skin == 0) continue;
				vk::Buffer vbuf {};
				uint64_t   voff = 0;
				if (!obtain_skin(buffers, dr.vbase, uint64_t {dr.vrecords} * dr.vstride, vbuf, voff)) {
					++s.skin_missing[pass];
					g.native[k] = 0; // (sin dibujo nativo: su draw del juego no se saltara)
					continue;
				}
				g.vb[k] = {vbuf, voff};
				++s.skin_drawn[pass];
			}
		}
	}
	auto&                                 cache = context.GetTextureCache();
	std::unique_lock<TrackingSpinLock>    cache_lock {cache.DsNatLock()};
	auto*                                 image = cache.TryGetImage(s.shadow_id);
	if (image == nullptr || image->backing.image == nullptr || image->backing.sparse != nullptr || !image->Overlaps(s.addr, 1) ||
	    s.layer >= image->backing.layers)
		return DsNatFail("la imagen de la cascada ya no esta"), false;
	const auto& d = s.dyn[pass];
	// (b, KYTY_NATIVO_SOMBRAS_INPASS=1, apagado por defecto) =1: si el render pass abierto del emulador es exactamente esta
	// capa (sin color, sin stencil, una capa, misma vista que la de la cache para esa capa), el nativo se dibuja dentro, sin
	// cerrarlo ni reabrirlo ni transiciones. Con skinning no (su barrera no puede ir dentro de un render pass).
	bool          inpass      = false;
	vk::ImageView inpass_view = nullptr;
	if (s.replace && H::NatInPass() && !s.has_skin && !clr.pending && buffer.IsRendering()) {
		ImageViewInfo view_info {};
		view_info.format      = image->backing.format;
		view_info.type        = vk::ImageViewType::e2D;
		view_info.aspect      = vk::ImageAspectFlagBits::eDepth;
		view_info.base_layer  = s.layer;
		view_info.layer_count = 1;
		view_info.usage       = vk::ImageUsageFlagBits::eDepthStencilAttachment;
		inpass_view           = image->FindView(view_info);
		const auto& rs        = buffer.CurrentRenderState();
		inpass = inpass_view && rs.num_color_attachments == 0 && rs.num_layers == 1 && rs.depth_stencil_attachment.has_depth &&
		         !rs.depth_stencil_attachment.has_stencil && rs.depth_stencil_attachment.image_view == inpass_view;
		++(inpass ? s.inpass_yes[pass] : s.inpass_no[pass]);
	}
	if (!inpass) buffer.EndRendering();
	const vk::CommandBuffer command = buffer.Handle();
	buffer.InvalidateGraphicsState();
	if (!s.replace) {
		DsNatCopyLayer(command, image, s.layer, s.b, false); // (la capa emulada, despues de los draws del juego)
		DsNatBarrier(command, s.b, vk::ImageLayout::eShaderReadOnlyOptimal, vk::PipelineStageFlagBits2::eTransfer,
		             vk::AccessFlagBits2::eTransferWrite, vk::PipelineStageFlagBits2::eComputeShader,
		             vk::AccessFlagBits2::eShaderRead);
	}
	// La camara de la cascada al anillo (memoria propia, visible por la CPU).
	std::memcpy(s.cam_map + uint64_t {cam_slot} * DsNatCamStride, s.slot->view, H::NatViewBytes);
	vmaFlushAllocation(graphics.allocator, s.cam_mem, VkDeviceSize {cam_slot} * DsNatCamStride, H::NatViewBytes);
	++s.cam_next;
	s.cam_tick[cam_slot] = scheduler.CurrentTick();
	// El destino: A (=3, con la capa de antes de los draws) o, =1, la capa del juego misma (sin copias).
	vk::ImageView         target = s.a.view;
	VulkanImageState      game_previous {};
	ImageSubresourceRange game_range {};
	if (s.replace && inpass) {
		target = inpass_view;
	} else if (s.replace) {
		ImageViewInfo view_info {};
		view_info.format      = image->backing.format;
		view_info.type        = vk::ImageViewType::e2D;
		view_info.aspect      = vk::ImageAspectFlagBits::eDepth;
		view_info.base_layer  = s.layer;
		view_info.layer_count = 1;
		view_info.usage       = vk::ImageUsageFlagBits::eDepthStencilAttachment;
		target                = image->FindView(view_info);
		if (!target) return DsNatFail("sin vista de la capa del juego"), false;
		game_previous          = image->CurrentState();
		game_range.base_level  = 0;
		game_range.level_count = 1;
		game_range.base_layer  = s.layer;
		game_range.layer_count = 1;
		image->Transit(vk::ImageLayout::eDepthAttachmentOptimal,
		               vk::AccessFlagBits2::eDepthStencilAttachmentRead | vk::AccessFlagBits2::eDepthStencilAttachmentWrite,
		               game_range, command);
	}
	if (s.has_skin) {
		// (La salida del compute de skinning (o su subida) antes de leerla como vertices.)
		vk::MemoryBarrier2 skin {};
		skin.srcStageMask  = vk::PipelineStageFlagBits2::eAllCommands;
		skin.srcAccessMask = vk::AccessFlagBits2::eShaderWrite | vk::AccessFlagBits2::eTransferWrite | vk::AccessFlagBits2::eMemoryWrite;
		skin.dstStageMask  = vk::PipelineStageFlagBits2::eVertexAttributeInput;
		skin.dstAccessMask = vk::AccessFlagBits2::eVertexAttributeRead;
		vk::DependencyInfo skin_dependency {};
		skin_dependency.memoryBarrierCount = 1;
		skin_dependency.pMemoryBarriers    = &skin;
		command.pipelineBarrier2(skin_dependency);
		// (diagnostico) Los primeros 64 bytes de los vertices de una entrada con skinning, tal como los va a leer el nativo.
		if (H::NatDiag() && s.diag_buf != VK_NULL_HANDLE && s.diag_used < 8) {
			for (uint32_t k = 0; k < s.slot->count; ++k) {
				const auto& dr = s.slot->draws[k];
				if (dr.skin == 0 || s.native[k] == 0 || !s.vb[k].first) continue;
				vk::MemoryBarrier2 to_copy {};
				to_copy.srcStageMask  = vk::PipelineStageFlagBits2::eAllCommands;
				to_copy.srcAccessMask = vk::AccessFlagBits2::eMemoryWrite;
				to_copy.dstStageMask  = vk::PipelineStageFlagBits2::eTransfer;
				to_copy.dstAccessMask = vk::AccessFlagBits2::eTransferRead;
				vk::DependencyInfo dep {};
				dep.memoryBarrierCount = 1;
				dep.pMemoryBarriers    = &to_copy;
				command.pipelineBarrier2(dep);
				const vk::BufferCopy region {s.vb[k].second, VkDeviceSize {s.diag_used} * 64, 64};
				command.copyBuffer(s.vb[k].first, vk::Buffer(s.diag_buf), 1, &region);
				vk::MemoryBarrier2 to_host {};
				to_host.srcStageMask  = vk::PipelineStageFlagBits2::eTransfer;
				to_host.srcAccessMask = vk::AccessFlagBits2::eTransferWrite;
				to_host.dstStageMask  = vk::PipelineStageFlagBits2::eHost;
				to_host.dstAccessMask = vk::AccessFlagBits2::eHostRead;
				dep.pMemoryBarriers   = &to_host;
				command.pipelineBarrier2(dep);
				s.diag_tick[s.diag_used]    = scheduler.CurrentTick();
				s.diag_vbase[s.diag_used]   = dr.vbase;
				s.diag_info[s.diag_used][0] = dr.vstride;
				s.diag_info[s.diag_used][1] = dr.vrecords;
				s.diag_info[s.diag_used][2] = pass;
				++s.diag_used;
				break;
			}
		}
	}
	vk::RenderingAttachmentInfo depth_attachment {};
	depth_attachment.imageView   = target;
	depth_attachment.imageLayout = vk::ImageLayout::eDepthAttachmentOptimal;
	depth_attachment.loadOp      = clr.pending && clr.load_clear ? vk::AttachmentLoadOp::eClear : vk::AttachmentLoadOp::eLoad;
	depth_attachment.clearValue.depthStencil = vk::ClearDepthStencilValue {clr.value, 0};
	depth_attachment.storeOp     = vk::AttachmentStoreOp::eStore;
	vk::RenderingInfo rendering {};
	rendering.renderArea.extent = s.extent;
	rendering.layerCount        = 1;
	rendering.pDepthAttachment  = &depth_attachment;
	if (!inpass) command.beginRendering(&rendering);
	command.bindPipeline(vk::PipelineBindPoint::eGraphics, s.draw_pipeline);
	const vk::DescriptorBufferInfo camera {vk::Buffer(s.cam), VkDeviceSize {cam_slot} * DsNatCamStride, H::NatViewBytes};
	vk::WriteDescriptorSet         write {};
	write.dstBinding      = 0;
	write.descriptorCount = 1;
	write.descriptorType  = vk::DescriptorType::eUniformBuffer;
	write.pBufferInfo     = &camera;
	command.pushDescriptorSetKHR(vk::PipelineBindPoint::eGraphics, s.draw_layout, 0, 1, &write);
	const vk::Viewport viewport {d.vp[0], d.vp[1], d.vp[2], d.vp[3], d.vp[4], d.vp[5]};
	const vk::Rect2D   scissor {{d.sc[0], d.sc[1]}, {static_cast<uint32_t>(d.sc[2]), static_cast<uint32_t>(d.sc[3])}};
	command.setViewport(0, 1, &viewport);
	command.setScissor(0, 1, &scissor);
	command.setDepthTestEnable(d.depth_test);
	command.setDepthWriteEnable(d.depth_write);
	command.setDepthCompareOp(static_cast<vk::CompareOp>(d.depth_compare));
	command.setDepthBiasEnable(d.bias_enable);
	command.setDepthBias(d.bias_constant, d.bias_clamp, d.bias_slope);
	// Cara y recorte de caras: de los registros, como el emulador (face 1 = horario).
	const auto& mc = buffer.GetRegisters().GetModeControl();
	vk::CullModeFlags cull {};
	if (mc.cull_front) cull |= vk::CullModeFlagBits::eFront;
	if (mc.cull_back) cull |= vk::CullModeFlagBits::eBack;
	command.setCullMode(cull);
	command.setFrontFace(mc.face ? vk::FrontFace::eClockwise : vk::FrontFace::eCounterClockwise);
	const uint32_t count = s.slot->count;
	uint32_t drawn = 0;
	uint32_t bound_vs = 0; // (0: draw_pipeline, ya enlazado; 1: draw_pipeline_skin. El descriptor empujado sigue valido:
	                       // mismo layout)
	const auto bind_vs = [&](uint32_t vs) {
		if (vs == bound_vs) return;
		bound_vs = vs;
		command.bindPipeline(vk::PipelineBindPoint::eGraphics, vs == 1 ? s.draw_pipeline_skin : s.draw_pipeline);
	};
	for (uint32_t k = 0; k < count; ++k) {
		const auto& dr = s.slot->draws[k];
		if (!s.vb[k].first || !s.ib[k].first || s.native[k] == 0) continue; // (omitida: la dibuja solo el juego)
		++drawn;
		bind_vs(dr.vs);
		command.bindVertexBuffers(0, 1, &s.vb[k].first, &s.vb[k].second);
		command.bindIndexBuffer(s.ib[k].first, s.ib[k].second, dr.index32 != 0 ? vk::IndexType::eUint32 : vk::IndexType::eUint16);
		float push[16];
		std::memcpy(push, dr.obj, sizeof(dr.obj));
		std::memcpy(push + 12, dr.t3, sizeof(dr.t3));
		command.pushConstants(s.draw_layout, vk::ShaderStageFlagBits::eVertex, 0, sizeof(push), push);
		command.drawIndexed(dr.icount, 1, dr.istart, 0, 0);
	}
	// (CASCADA) Los demas cubos de la cascada, en el mismo pase (misma camara: la de la cascada; se comprobo al agrupar).
	uint32_t group_extra = 0;
	for (size_t c = 1; group_draw && c < s.group.size(); ++c) {
		auto& g = s.group[c];
		for (uint32_t k = 0; k < g.slot->count; ++k) {
			const auto& dr = g.slot->draws[k];
			if (g.native[k] == 0 || !g.vb[k].first || !g.ib[k].first) {
				if (k < g.native.size()) g.native[k] = 0; // (no dibujada: su draw del juego se hace)
				continue;
			}
			++g.drawn;
			bind_vs(dr.vs);
			command.bindVertexBuffers(0, 1, &g.vb[k].first, &g.vb[k].second);
			command.bindIndexBuffer(g.ib[k].first, g.ib[k].second, dr.index32 != 0 ? vk::IndexType::eUint32 : vk::IndexType::eUint16);
			float push[16];
			std::memcpy(push, dr.obj, sizeof(dr.obj));
			std::memcpy(push + 12, dr.t3, sizeof(dr.t3));
			command.pushConstants(s.draw_layout, vk::ShaderStageFlagBits::eVertex, 0, sizeof(push), push);
			command.drawIndexed(dr.icount, 1, dr.istart, 0, 0);
		}
		group_extra += g.drawn;
	}
	if (!inpass) command.endRendering();
	if (!s.logged_regs[pass]) {
		s.logged_regs[pass] = true;
		std::printf("[nativo-sombras] =%u cascada %u: primer dibujo nativo: %u draws, capa %u de %llx, viewport (%g,%g %gx%g z %g..%g) "
		            "prof test=%u escritura=%u comparacion=%u sesgo=%u (%g, clamp %g, pendiente %g) recorte caras=%u/%u cara=%u "
		            "ps=%llx\n",
		            H::Mode(), pass, count, s.layer, static_cast<unsigned long long>(s.addr), double(d.vp[0]), double(d.vp[1]),
		            double(d.vp[2]), double(d.vp[3]), double(d.vp[4]), double(d.vp[5]), d.depth_test, d.depth_write,
		            d.depth_compare, d.bias_enable, double(d.bias_constant), double(d.bias_clamp), double(d.bias_slope),
		            mc.cull_front ? 1u : 0u, mc.cull_back ? 1u : 0u, mc.face ? 1u : 0u,
		            static_cast<unsigned long long>(buffer.GetShaders().GetPs().ps_regs.data_addr));
		std::fflush(stdout);
	}
	if (s.replace) {
		// =1: ya esta en la capa del juego; vuelve a su estado previo.
		if (!inpass && game_previous.layout != vk::ImageLayout::eUndefined)
			image->Transit(game_previous.layout, game_previous.access_mask, game_range, command);
		++s.replaced[pass];
		s.drawn[pass] += drawn + group_extra;
		s.native_drawn   = drawn; // (los dibujados dos veces se cuentan en la marca de fin, con los saltados ya sabidos)
		s.last_native_id = s.shadow_id;
		if (clr.pending) {
			// (El clear ya esta en el render pass nativo: la cache deja de tenerlo pendiente, como tras el del emulador.)
			cache_lock.unlock();
			if (!cache.TouchMeta(clr.meta, s.layer, false)) H::NatCount(H::g_nat_info_why, "clear nativo: TouchMeta fallo");
			++s.native_clears[pass];
		}
	} else {
		// =3: comparar A (nativa) con B (emulada).
		DsNatBarrier(command, s.a, vk::ImageLayout::eShaderReadOnlyOptimal, vk::PipelineStageFlagBits2::eLateFragmentTests,
		             vk::AccessFlagBits2::eDepthStencilAttachmentWrite, vk::PipelineStageFlagBits2::eComputeShader,
		             vk::AccessFlagBits2::eShaderRead);
		const VkDeviceSize at = VkDeviceSize {ring} * DsNatResultStride;
		command.fillBuffer(vk::Buffer(s.res), at, DsNatResultStride, 0);
		vk::MemoryBarrier2 fill {};
		fill.srcStageMask  = vk::PipelineStageFlagBits2::eTransfer;
		fill.srcAccessMask = vk::AccessFlagBits2::eTransferWrite;
		fill.dstStageMask  = vk::PipelineStageFlagBits2::eComputeShader;
		fill.dstAccessMask = vk::AccessFlagBits2::eShaderRead | vk::AccessFlagBits2::eShaderWrite;
		vk::DependencyInfo dependency {};
		dependency.memoryBarrierCount = 1;
		dependency.pMemoryBarriers    = &fill;
		command.pipelineBarrier2(dependency);
		const vk::DescriptorImageInfo  native {s.sampler, s.a.view, vk::ImageLayout::eShaderReadOnlyOptimal};
		const vk::DescriptorImageInfo  emulated {s.sampler, s.b.view, vk::ImageLayout::eShaderReadOnlyOptimal};
		const vk::DescriptorBufferInfo result {vk::Buffer(s.res), at, DsNatResultStride};
		std::array<vk::WriteDescriptorSet, 3> writes {};
		writes[0].dstBinding      = 0;
		writes[0].descriptorCount = 1;
		writes[0].descriptorType  = vk::DescriptorType::eCombinedImageSampler;
		writes[0].pImageInfo      = &native;
		writes[1].dstBinding      = 1;
		writes[1].descriptorCount = 1;
		writes[1].descriptorType  = vk::DescriptorType::eCombinedImageSampler;
		writes[1].pImageInfo      = &emulated;
		writes[2].dstBinding      = 2;
		writes[2].descriptorCount = 1;
		writes[2].descriptorType  = vk::DescriptorType::eStorageBuffer;
		writes[2].pBufferInfo     = &result;
		// (less: el test de profundidad del juego guarda el menor; "mas cerca" = menor. Si no, el mayor.)
		const vk::CompareOp op = static_cast<vk::CompareOp>(d.depth_compare);
		static const float tol = [] {
			const char* text = std::getenv("KYTY_NATIVO_SOMBRAS_TOL");
			const float v    = text != nullptr ? std::strtof(text, nullptr) : 0.0f;
			return v > 0.0f && v < 0.01f ? v : 0.0f;
		}();
		uint32_t tol_bits = 0;
		std::memcpy(&tol_bits, &tol, 4);
		const uint32_t size[4] {s.extent.width, s.extent.height,
		                        (op == vk::CompareOp::eLess || op == vk::CompareOp::eLessOrEqual ? 1u : 0u) | DsNatCmpViejo(), tol_bits};
		command.bindPipeline(vk::PipelineBindPoint::eCompute, s.cmp_pipeline);
		command.pushDescriptorSetKHR(vk::PipelineBindPoint::eCompute, s.cmp_layout, 0, static_cast<uint32_t>(writes.size()),
		                             writes.data());
		command.pushConstants(s.cmp_layout, vk::ShaderStageFlagBits::eCompute, 0, sizeof(size), size);
		command.dispatch((s.extent.width + 15u) / 16u, (s.extent.height + 15u) / 16u, 1);
		vk::MemoryBarrier2 host {};
		host.srcStageMask               = vk::PipelineStageFlagBits2::eComputeShader;
		host.srcAccessMask              = vk::AccessFlagBits2::eShaderWrite;
		host.dstStageMask               = vk::PipelineStageFlagBits2::eHost;
		host.dstAccessMask              = vk::AccessFlagBits2::eHostRead;
		dependency.pMemoryBarriers      = &host;
		command.pipelineBarrier2(dependency);
		auto& p  = s.pending[ring];
		p.tick   = scheduler.CurrentTick();
		p.pass   = pass;
		p.drawn  = drawn;
		p.full   = !s.partial;
		p.cleared = s.cleared;
		p.skin    = s.has_skin;
		p.bucket  = s.slot->bucket;
		p.mix = p.n_static = p.n_skin = p.n_skinvs_static = p.n_s10 = 0;
		for (auto& e: p.es) e = 0;
		for (uint32_t k = 0; k < s.slot->count && k < s.native.size(); ++k) {
			const auto& dr = s.slot->draws[k];
			if (s.native[k] == 0) continue;
			if (dr.vs == 0) ++p.n_static, p.mix |= 1u;
			else if (dr.skin != 0) ++p.n_skin, p.mix |= 2u;
			else ++p.n_skinvs_static, p.mix |= 4u;
			if (dr.s10_reg != 0) ++p.n_s10;
			for (auto& e: p.es) {
				if (e == dr.es) break;
				if (e == 0) { e = dr.es; break; }
			}
		}
		p.pixels = uint64_t {s.extent.width} * s.extent.height;
		p.busy   = true;
		++s.next;
	}
	return true;
}
} // namespace

namespace {
// (Log 20261125-092605-970: SALTO 0/0 y reemplazados=0 en las 4 cascadas, todas "validada: apta para =1". Con
// KYTY_NATIVO_SOMBRAS_SKIN=1 el reemplazo exigia ademas la validacion con skinning, que nunca llega: ninguna entrada con
// skinning se captura ("USER_DATA s10 no esta en la DCB" 1,4 M, "otro VS" 0,6 M; SKIN comparados=0). Esas entradas ya
// van omitidas (las dibuja el juego); la validacion con skinning solo hace falta si el cubo lleva alguna entrada con
// skinning que dibujaria el nativo.)
bool DsNatSlotSkin(const DsNativoSombras::NatSlot* slot) {
	if (slot == nullptr) return false;
	for (uint32_t k = 0; k < slot->count; ++k)
		if (slot->draws[k].skip == 0 && slot->draws[k].skin != 0) return true;
	return false;
}
bool DsNatSkinReady(const DsNativoSombras::NatSlot* slot, uint32_t pass) {
	namespace H = DsNativoSombras;
	return !H::NatSkinOn() || pass > 3u || H::g_nat_skin_proven[pass].load(std::memory_order_relaxed) || !DsNatSlotSkin(slot);
}
// (SALTO, =1) Todas las entradas no vacias del cubo las dibujo el nativo: se escribe la NOP sobre sus paquetes (el dword
// que reservo el gancho, aun relleno) y ProcessPm4, al volver de la marca, salta el cubo entero. Falso: se queda draw a
// draw (las entradas nativas se saltan una a una en DsNatBeforeDraw, las demas las dibuja el juego).
bool DsNatFlip(const DsNativoSombras::NatSlot* slot, const std::vector<uint8_t>& native, const char** why) {
	namespace H = DsNativoSombras;
	if (slot->skip_word == 0 || slot->skip_dw == 0 || slot->skip_dw > H::NatSkipMaxDw) return *why = "sin estado final del gancho", false;
	for (uint32_t k = 0; k < slot->count; ++k)
		if (slot->draws[k].skip != 2u && (k >= native.size() || native[k] == 0)) return *why = "entradas sin dibujo nativo", false;
	auto* word = reinterpret_cast<volatile uint32_t*>(slot->skip_word);
	if (*word != H::NatSkipFiller) return *why = "el dword reservado no es el relleno", false;
	*word = H::NatSkipNop(slot->skip_dw + 1u);
	return true;
}
} // namespace

void RenderExecutor::DsNatMark(CommandBuffer& buffer, uint32_t kind_pass, uint32_t seq) {
	namespace H = DsNativoSombras;
	const DsSombrasAb::Timer cost(DsSombrasAb::CMarca);
	auto&          s    = g_ds_nat;
	const uint32_t kind = kind_pass & 0xFFu, pass = (kind_pass >> 8u) & 0xFFu;
	DsNatPoll(m_context.GetCommandScheduler(), m_context.GetGraphics());
	// (El emulador resolvio otra imagen en la direccion de la cascada que la del ultimo dibujo nativo: se cuenta.)
	if (kind == H::NatBegin && pass < 4 && s.last_native_id && m_ds_last_depth_addr == s.shadow_addr &&
	    m_ds_last_depth_id != s.last_native_id) {
		++s.img_changed[pass];
		s.last_native_id = {};
	}
	const auto count_whole = [&](uint32_t drawn, bool ok, const char* why) {
		if (ok) {
			++s.whole_cubes[pass];
			s.whole_skip  = true;
			s.skipped_dcb = drawn;
			s.game_skipped[pass] += drawn;
		} else {
			++s.whole_no[pass];
			s.whole_why[pass] = why;
		}
	};
	if (kind == H::NatBegin) {
		if (s.phase != DsNatState::Idle) DsNatFail("cubo anterior sin marca de fin");
		if (pass > 3u) return;
		s.pass = pass;
		++s.events[pass];
		s.scan      = H::g_nat_scan; // (diagnostico: lo que hay en la DCB hasta la marca de fin)
		s.cube_seen = 0;
		s.dcb_direct[pass] += s.scan.direct;
		s.dcb_ib[pass] += s.scan.ib;
		if (H::NatDiag() && !s.scan.end_found) ++s.dcb_noend[pass]; // (el recuento de la DCB, solo con KYTY_NATIVO_SOMBRAS_DIAG=1)
		// (CASCADA) El cubo siguiente de la cascada en curso: su ranura ya es nuestra.
		DsNativoSombras::NatSlot* grouped = nullptr;
		if (s.group_on) {
			const uint32_t next = s.group_cur + 1;
			if (next < s.group.size() && s.group[next].seq == seq && s.group[next].slot->pass == pass) {
				grouped     = s.group[next].slot;
				s.group_cur = next;
			} else {
				DsNatGroupRelease(); // (otro orden: se deja de agrupar; lo ya dibujado solo se repite, no falta)
			}
		}
		if (grouped != nullptr && s.group_drawn) {
			// Continuacion: su dibujo nativo ya esta hecho (con el del primer cubo). Desde su primer draw se saltan los de
			// sus entradas nativas, salvo que la capa tenga un clear HTILE pendiente (entonces, y para el resto de la
			// cascada, nada se salta: el clear borra igual lo nativo y lo emulado anterior).
			auto& g       = s.group[s.group_cur];
			s.slot        = grouped;
			s.entries_seen[pass] += s.slot->count;
			if (!s.group_noskip && DsNatClearPending(m_context, s.layer)) {
				s.group_noskip = true;
				++s.group_clear[pass];
			}
			s.native        = g.native;
			if (s.group_noskip) s.native.assign(s.native.size(), 0); // (nada se salta en este cubo)
			s.phase         = DsNatState::Active;
			s.replace       = true; // (su dibujo ya esta hecho: la marca de fin no dibuja ni compara)
			s.native_done   = true;
			s.native_drawn  = g.drawn;
			s.first_seen    = true; // (sin conservar el primero: el clear, si lo habia, era del primer cubo)
			s.next_entry    = 0;
			s.skipped_dcb   = 0;
			s.whole_skip    = false;
			if (H::Mode() == 1 && !s.group_noskip) {
				const char* why = nullptr;
				const bool  ok  = DsNatFlip(s.slot, s.native, &why);
				count_whole(g.drawn, ok, why);
			}
			H::g_nat_dyn_target.store(pass, std::memory_order_relaxed);
			return;
		}
		if (grouped != nullptr) {
			// Agrupados pero sin dibujo hecho (el primer cubo no llego a dibujar): se deja de agrupar y este cubo va solo.
			for (auto& c: s.group)
				if (c.slot == grouped) c.released = true; // (su ranura la usa este cubo)
			DsNatGroupRelease();
			s.slot = grouped;
		} else {
			s.slot = H::NatTake(seq);
		}
		if (s.slot != nullptr && s.slot->pass == pass) s.entries_seen[pass] += s.slot->count;
		if (s.slot == nullptr) return DsNatFail("sin datos del gancho (captura fallida: ver motivos)");
		if (s.slot->pass != pass || s.slot->count == 0) return DsNatFail("ranura de otro cubo");
		if (H::NatAlfaOn() && s.slot->alfa_n != 0) DsNatAlfaProbe(buffer, *s.slot); // (ALFA-a: solo cuenta)
		// (11-27, log 20261127-045004-895: solo la cascada 0 (la cercana) da nativo_mas_cerca 0,048 %, err_max 0,14.) El cubo 3
		// es kRS_Depth_Fadeout (0x25b3a10; 0xa13e60/0xa12de0 ponen ctx[0x27] = 0xc solo para el): objetos que se desvanecen
		// con descarte en el PS, que el nativo (sin PS) dibuja enteros. Ese cubo lo dibuja el juego.
		// KYTY_NATIVO_SOMBRAS_FADEOUT=1: dibujarlo tambien en nativo (como antes).
		static const bool fade_on = [] {
			const char* t = std::getenv("KYTY_NATIVO_SOMBRAS_FADEOUT");
			return t != nullptr && t[0] == '1' && t[1] == '\0';
		}();
		if (s.slot->bucket == 3u && !fade_on) return DsNatFail("cubo Fadeout (descarte en el PS: lo dibuja el juego)");
		s.depth_seq = m_ds_last_depth_seq; // (=1: el dibujo exige una resolucion de profundidad posterior, de este cubo)
		// (CASCADA) Primer cubo de una cascada validada: se toman ya las ranuras de los demas cubos de la cascada (las marcas
		// que siguen en este bufer). Si alguna no esta lista, es de otra cascada o tiene otra camara, no se agrupa (este cubo
		// sigue solo, como sin CASCADA).
		if (H::Mode() == 1 && H::NatCascada() && !s.group_on && H::g_nat_proven[pass].load(std::memory_order_relaxed) &&
		    s.dyn_ok[pass] && H::g_nat_group.count >= 2 && H::g_nat_group.seq[0] == seq && H::g_nat_group.pass == pass) {
			s.group.clear();
			s.group.push_back({});
			s.group[0].slot = s.slot;
			s.group[0].seq  = seq;
			bool ok         = true;
			for (uint32_t i = 1; i < H::g_nat_group.count && ok; ++i) {
				auto* t = H::NatTake(H::g_nat_group.seq[i]);
				if (t == nullptr) { ok = false; break; }
				s.group.push_back({});
				s.group.back().slot = t;
				s.group.back().seq  = H::g_nat_group.seq[i];
				// (Sin skinning validado, sus entradas con skinning las dibuja el juego: DsNatDropSkin.)
				ok = t->pass == pass && t->count != 0 && std::memcmp(t->view, s.slot->view, H::NatViewBytes) == 0;
			}
			if (ok) {
				s.group_on     = true;
				s.group_cur    = 0;
				s.group_drawn  = false;
				s.group_noskip = false;
			} else {
				++s.group_abort[pass];
				for (size_t i = 1; i < s.group.size(); ++i) H::NatRelease(s.group[i].slot);
				s.group.clear();
			}
		}
		s.phase = DsNatState::WaitFirst;
		H::g_nat_dyn_target.store(pass, std::memory_order_relaxed);
		// (Imagen ya conocida: la capa = el pase (DB_DEPTH_VIEW medido: slice = pase). Se copia aqui, antes de cualquier
		// draw del cubo; asi no depende de que el primer draw pase por CommandProcessor::DrawIndex.)
		s.whole_skip = false;
		if (s.shadow_id && s.shadow_addr != 0 && !buffer.IsInvalid()) (void)DsNatStart(m_context, buffer, Role(), s.shadow_addr, pass);
		// (SALTO, =1) Cubo de una cascada validada: el dibujo nativo aqui mismo, en la marca de inicio, y si cubre todas sus
		// entradas, el cubo entero fuera de ProcessPm4. Solo si los registros ya son los de esta cascada (imagen y capa: si
		// el cubo los trae dentro, como el primero de cada cascada, va por su primer draw) y la ultima profundidad resuelta
		// es la de la cascada.
		if (H::Mode() == 1 && s.phase == DsNatState::Active && s.replace && !s.native_done) {
			const auto& regs = buffer.GetRegisters();
			const char* why  = nullptr;
			if (regs.GetDepthRenderTarget().z_write_base_addr != s.addr || regs.GetDepthDepthView().slice_start != s.layer)
				why = "registros de otra cascada en la marca (1er cubo: va por su 1er draw)";
			else {
				// (11-27, log 20261127-060057-463: cascada 3, 453 cubos sin salto por esto.) Los registros ya son los de la
				// cascada (imagen y capa) pero aun no los resolvio ningun draw: se resuelve aqui, como el primer draw del cubo
				// (ResolveRenderDepthTarget, con el candado de render, igual que renderDraw.cpp).
				if (m_ds_last_depth_addr != s.addr || !m_ds_last_depth_id) {
					RenderLockGuard resolve_lock(m_context.GetMutex());
					RenderDepthInfo tmp {};
					ResolveRenderDepthTarget(buffer, tmp);
					H::NatCount(H::g_nat_info_why, "=1: profundidad de la cascada resuelta en la marca");
				}
				if (m_ds_last_depth_addr != s.addr || !m_ds_last_depth_id)
					why = "la ultima profundidad resuelta no es la de la cascada";
				else if (s.partial)
					why = "cubo parcial";
			}
			if (why != nullptr) {
				count_whole(0, false, why);
				return;
			}
			s.shadow_id = m_ds_last_depth_id;
			if (!DsNatWork(m_context, buffer, Role(), pass)) return; // (DsNatFail: el cubo entero al juego)
			s.native_done = true;
			s.first_seen  = true;
			if (s.group_on) {
				s.group_drawn = true;
				++s.groups[pass];
				s.group_cubes[pass] += s.group.size();
			}
			const bool ok = DsNatFlip(s.slot, s.native, &why);
			count_whole(s.native_drawn, ok, why);
		}
		return;
	}
	// Fin.
	if (s.phase == DsNatState::Idle) return;
	{
		// (diagnostico) Los 10 primeros cubos: draws directos de la DCB entre las marcas frente a los que vio
		// DsNatBeforeDraw (todos, no solo los saltados) y las entradas del gancho.
		static std::atomic<uint32_t> logged {0};
		if (H::NatDiag() && s.slot != nullptr && logged.fetch_add(1, std::memory_order_relaxed) < 10) {
			std::printf("[nativo-sombras] cubo cascada %u: entradas %u | DCB entre marcas: draws directos %u, otros draws %u, "
			            "INDIRECT_BUFFER %u, paquetes %u, marca de fin %s | vistos por DsNatBeforeDraw %u | saltados %u | %s\n",
			            pass, s.slot->count, s.scan.direct, s.scan.other_draws, s.scan.ib, s.scan.packets,
			            s.scan.end_found ? "en el mismo bufer" : "NO en el mismo bufer", s.cube_seen, s.skipped_dcb,
			            s.replace ? "reemplazado" : "comparado");
			std::fflush(stdout);
		}
	}
	if (s.slot == nullptr || s.slot->seq != seq || s.pass != pass) return DsNatFail("marca de fin de otro cubo");
	if (s.phase != DsNatState::Active) return DsNatFail("cubo sin draws");
	H::g_nat_dyn_target.store(0xFFu, std::memory_order_relaxed);
	if (s.replace) {
		// =1: el dibujo nativo ya se hizo antes de saltar nada (DsNatBeforeDraw). Si no llego a hacerse (cubo de un solo
		// draw del juego, o fallo), no se salto ningun draw: el juego lo dibujo entero.
		if (!s.native_done) ++s.replace_undone[pass];
		else if (s.skipped_dcb < s.native_drawn) {
			s.doubled[pass] += s.native_drawn - s.skipped_dcb; // (el primero, conservado, cuenta aqui: 1 por cubo)
			if (s.skipped_dcb + 1 < s.native_drawn)
				H::NatCount(H::g_nat_info_why, "=1: cubos con entradas nativas cuyo draw del juego tambien se hizo (sin contar el primero)");
		}
	} else if (!DsNatWork(m_context, buffer, Role(), pass)) {
		return;
	}
	// (Lo que este cubo uso de la cache queda como estaba: los Transit de DsNatCopyLayer.)
	if (s.group_on) {
		for (auto& c: s.group)
			if (c.slot == s.slot) c.released = true;
		if (s.group_cur + 1 >= s.group.size()) {
			s.group.clear();
			s.group_on = false, s.group_drawn = false, s.group_cur = 0;
		}
	}
	H::NatRelease(s.slot);
	s.slot    = nullptr;
	s.phase   = DsNatState::Idle;
	s.replace = false;
}

namespace {
// (Comienzo de un cubo) La capa emulada `layer` de la imagen de las cascadas (antes de los draws del cubo) a A, y el
// VkBuffer de MALLA-NATIVA de cada entrada dibujable. Falso: fallo contado, el cubo se queda emulado.
// (Sin fallo: este cubo no se hace en nativo (=3 fuera de la muestra; =1 cubo no completo en cascada ya validada).)
void DsNatQuiet() {
	auto& s = g_ds_nat;
	if (s.group_on) DsNatGroupRelease();
	DsNativoSombras::NatRelease(s.slot);
	s.slot    = nullptr;
	s.phase   = DsNatState::Idle;
	s.replace = false;
	DsNativoSombras::g_nat_dyn_target.store(0xFFu, std::memory_order_relaxed);
}

bool DsNatStart(RenderContext& context, CommandBuffer& buffer, int role, uint64_t addr, uint32_t layer) {
	namespace H = DsNativoSombras;
	const DsSombrasAb::Timer cost(DsSombrasAb::CStart);
	auto& s = g_ds_nat;
	if (buffer.IsInvalid() || role != 0 || Spec::Current() != nullptr || FrameCapture::Active() ||
	    SkipShader::g_any.load(std::memory_order_relaxed))
		return DsNatFail("no se puede ahora (especulacion, captura o buffer)"), false;
	// (sombras-ab, KYTY_NATIVO_SOMBRAS_AB) Tramo "juego": no se toma el cubo, el juego lo dibuja todo (el modo cambia solo
	// en el flip; un cubo ya empezado sigue con lo que eligio aqui).
	if (DsSombrasAb::Seconds() != 0 && DsSombrasAb::Juego()) return DsNatQuiet(), false;
	// Que se hace con este cubo: =1 en una cascada ya validada: reemplazar si es completo (si no, nada: el juego);
	// si no: comparar 1 de cada N (KYTY_NATIVO_SOMBRAS_CADA, 16 por defecto; 1 = todos).
	static const uint32_t every = [] {
		const char* text = std::getenv("KYTY_NATIVO_SOMBRAS_CADA");
		const long  n    = text != nullptr ? std::strtol(text, nullptr, 10) : 16;
		return n >= 1 && n <= 100000 ? static_cast<uint32_t>(n) : 16u;
	}();
	// (Log 20261125-094604-438: un cubo con alguna entrada con skinning sin validar se quedaba entero al juego salvo 1 de
	// cada N. Ahora, en una cascada validada: 1 de cada N se compara (asi se valida el skinning); los demas se reemplazan
	// con las entradas con skinning al juego y el resto en nativo.)
	const bool static_ok  = H::Mode() == 1 && H::g_nat_proven[s.pass].load(std::memory_order_relaxed) && s.dyn_ok[s.pass];
	const bool skin_ready = DsNatSkinReady(s.slot, s.pass);
	bool       proven     = static_ok && skin_ready;
	bool       drop_skin  = false;
	if (static_ok && !skin_ready && (s.sample[s.pass]++ % every) != 0) {
		proven    = true;
		drop_skin = true;
	} else if (!proven && !static_ok && (s.sample[s.pass]++ % every) != 0) {
		// (T34 11-27: comparar cada cubo sin validar (bc3999ba) costaba copias y lecturas en cada cubo de las cascadas 0 y 3,
		// que no se validan nunca (c0 skinning nativo_mas_cerca 4,49 %): nativo 56,3 fps vs juego 65,6. Vuelve 1 de cada N.)
		++s.sampled_out[s.pass];
		return DsNatQuiet(), false;
	}
	// Vertices e indices de cada draw: MALLA-NATIVA (Lookup; su candado, tal como esta disenado). Antes de nada.
	uint32_t       empty    = 0;
	const uint32_t count    = s.slot->count;
	uint32_t       drawable = DsNatLookups(context.GetBufferCache(), s.slot, s.vb, s.ib, s.native, s.has_skin, empty);
	drawable -= DsNatS10Gate(buffer, s.slot, nullptr, s.native, s.has_skin);
	if (drop_skin) {
		drawable -= DsNatDropSkin(s.slot, s.native, s.has_skin);
		if (drawable == 0) return DsNatQuiet(), false; // (solo entradas con skinning: el cubo entero al juego)
	}
	if (drawable == 0) return DsNatFail("ninguna entrada con VkBuffer"), false;
	s.partial = drawable + empty != count;
	context.GetCommandScheduler().PopPendingOperations();
	Envio1::NoteDispatch();
	std::optional<Envio1::Scope> envio1_lock(std::in_place, Envio1::Lock);
	RenderLockGuard              lock(context.GetMutex());
	envio1_lock.reset();
	auto& cache = context.GetTextureCache();
	// (IsMetaCleared toma el candado de la cache: antes de tomarlo aqui. La direccion del HTILE, con el candado.)
	uint64_t meta_address = 0;
	bool     meta_htile   = false;
	{
		std::scoped_lock meta_lock {cache.DsNatLock()};
		if (const auto* im = cache.TryGetImage(s.shadow_id); im != nullptr) {
			meta_htile   = im->info.metadata.kind == ImageMetadataKind::Htile;
			meta_address = im->info.metadata.range.address;
		}
	}
	uint32_t         fill    = 0;
	bool             known   = false;
	const bool       cleared = meta_htile && cache.IsMetaCleared(meta_address, layer, &fill, &known);
	std::scoped_lock cache_lock {cache.DsNatLock()};
	auto*            image = cache.TryGetImage(s.shadow_id);
	if (image == nullptr || image->backing.image == nullptr || image->backing.sparse != nullptr || !image->Overlaps(addr, 1))
		return DsNatFail("imagen sin vk::Image, dispersa u otra"), false;
	if (!image->info.IsDepth() || image->info.samples != 1 || layer >= image->backing.layers || image->backing.mip_levels < 1)
		return DsNatFail("no es una imagen de profundidad con esa capa"), false;
	if (image->backing.format != vk::Format::eD32Sfloat) return DsNatFail("la imagen no es D32"), false;
	const vk::Extent2D extent {image->backing.extent.width, image->backing.extent.height};
	if (!DsNatInit(context.GetGraphics(), image->backing.format, extent)) return DsNatFail("no se pudieron crear los recursos"), false;
	// (Log 20261125-020819-021: en los parciales "nativo mas cerca" 38-88 %.) Un clear HTILE pendiente en esta capa
	// (renderDraw.cpp: IsMetaCleared -> loadOp clear en el primer draw del pase) no esta aun en la imagen: copiarla daba
	// la capa del fotograma ANTERIOR. Entonces A empieza con el valor de clear (DB_DEPTH_CLEAR, como el emulador).
	s.addr    = addr;
	s.layer   = layer;
	s.cleared = cleared;
	s.phase   = DsNatState::Active;
	if (proven) {
		// =1: se dibuja directamente en la capa del juego al final, sin copias. En un cubo parcial, solo se saltan los
		// draws del juego de las entradas nativas (DsNatBeforeDraw los empareja por indice); las omitidas las sigue
		// dibujando el juego en su orden. Con un test de profundidad min/max (LESS/LEQUAL/GREATER/GEQUAL) y solo
		// profundidad, el resultado no depende del orden. Con clear HTILE pendiente no: el primer draw del juego que
		// quede aplicaria el clear despues (o nunca, si se saltan todos) -> ese cubo, emulado.
		const auto op = static_cast<vk::CompareOp>(s.dyn[s.pass].depth_compare);
		const bool order_free = op == vk::CompareOp::eLess || op == vk::CompareOp::eLessOrEqual ||
		                        op == vk::CompareOp::eGreater || op == vk::CompareOp::eGreaterOrEqual;
		// (Log 20261125-023042-999: las cascadas 0, 1 y 3 tenian clear HTILE pendiente en todos sus cubos y se quedaban
		// emuladas. Con clear pendiente se deja hacer el PRIMER draw del juego del cubo: aplica el clear (loadOp clear) antes
		// que todo lo demas; el resto se salta como siempre y el nativo dibuja al final, despues de ese clear.)
		// (T40 11-27: con el skinning validado la cascada 0 reemplaza ~950 cubos parciales saltando solo el 15,8 % de sus
		// draws; cada uno paga un pase nativo propio y el juego sigue con el resto.) KYTY_NATIVO_SOMBRAS_MINPARCIAL=n (0-100,
		// 0 = como antes): un cubo parcial con menos del n % de entradas en nativo se queda entero al juego.
		static const uint32_t min_partial = [] {
			const char* text = std::getenv("KYTY_NATIVO_SOMBRAS_MINPARCIAL");
			const long  n    = text != nullptr ? std::strtol(text, nullptr, 10) : 0;
			return n >= 0 && n <= 100 ? static_cast<uint32_t>(n) : 0u;
		}();
		if (s.partial && min_partial != 0 && uint64_t {drawable} * 100u < uint64_t {min_partial} * (count - empty)) {
			++s.quiet_min[s.pass];
			return DsNatQuiet(), false;
		}
		if (s.partial && !order_free) {
			++s.quiet_order[s.pass];
			return DsNatQuiet(), false;
		}
		s.replace     = true;
		s.keep_first  = false; // (el clear HTILE lo hace el nativo: DsNatWork)
		s.whole_skip  = false;
		s.native_done  = false;
		s.native_drawn = 0;
		s.first_seen  = false;
		s.next_entry  = 0;
		s.skipped_dcb = 0;
		return true;
	}
	s.replace = false;
	buffer.EndRendering();
	const vk::CommandBuffer command = buffer.Handle();
	buffer.InvalidateGraphicsState();
	if (cleared && (!known || htile_fill_clears_depth(fill) ||
	                htile_fill_depth_uniform(fill, image->info.metadata.stencil_compressed))) {
		if (known) H::NatCount(H::g_nat_info_why, "clear HTILE con relleno conocido (A = DB_DEPTH_CLEAR)");
		DsNatBarrier(command, s.a, vk::ImageLayout::eTransferDstOptimal, vk::PipelineStageFlagBits2::eAllCommands,
		             vk::AccessFlagBits2::eMemoryRead, vk::PipelineStageFlagBits2::eTransfer, vk::AccessFlagBits2::eTransferWrite);
		// (Como renderDraw.cpp: con relleno conocido y uniforme, su valor; si no, DB_DEPTH_CLEAR. Log 20261125-061906-403:
		// cascadas 0/1 solo 37 % / 17 % iguales, todos sus cubos con clear HTILE y "A = DB_DEPTH_CLEAR".)
		const bool  sc      = image->info.metadata.stencil_compressed;
		const bool  uniform = known && !htile_fill_clears_depth(fill) && htile_fill_depth_uniform(fill, sc);
		const vk::ClearDepthStencilValue value {uniform ? htile_fill_depth_value(fill, sc) : DsNatClearValido(buffer.GetRegisters().GetDepthClearValue(), layer), 0};
		const vk::ImageSubresourceRange  range {vk::ImageAspectFlagBits::eDepth, 0, 1, 0, 1};
		command.clearDepthStencilImage(vk::Image(s.a.image), vk::ImageLayout::eTransferDstOptimal, &value, 1, &range);
	} else {
		DsNatCopyLayer(command, image, layer, s.a, false); // (la capa emulada, antes de los draws de este cubo)
	}
	DsNatBarrier(command, s.a, vk::ImageLayout::eDepthAttachmentOptimal, vk::PipelineStageFlagBits2::eTransfer,
	             vk::AccessFlagBits2::eTransferWrite, vk::PipelineStageFlagBits2::eEarlyFragmentTests | vk::PipelineStageFlagBits2::eLateFragmentTests,
	             vk::AccessFlagBits2::eDepthStencilAttachmentRead | vk::AccessFlagBits2::eDepthStencilAttachmentWrite);
	return true;
}

} // namespace

bool RenderExecutor::DsNatBeforeDraw(CommandBuffer& buffer, uint64_t index_addr, uint32_t index_count) {
	namespace H = DsNativoSombras;
	const DsSombrasAb::Timer cost(DsSombrasAb::CAntesDraw);
	auto&          s     = g_ds_nat;
	const auto&    regs  = buffer.GetRegisters();
	const uint64_t addr  = regs.GetDepthRenderTarget().z_write_base_addr;
	const uint32_t layer = regs.GetDepthDepthView().slice_start;
	// La imagen de las cascadas: la que resolvio el ultimo draw de un cubo marcado (la misma para las 4; capa = pase).
	// Recordada, la marca de inicio de los cubos siguientes ya copia la capa sin esperar a un draw.
	if (s.phase != DsNatState::Idle && m_ds_last_depth_id && m_ds_last_depth_addr == addr) {
		s.shadow_id   = m_ds_last_depth_id;
		s.shadow_addr = addr;
	}
	if (s.phase != DsNatState::Idle) {
		++s.cube_seen;
		++s.seen_all[s.pass];
	}
	if (s.phase == DsNatState::WaitFirst) {
		if (addr == 0 || s.shadow_addr != addr || !s.shadow_id) return DsNatFail("imagen de la cascada aun no resuelta"), false;
		if (!DsNatStart(m_context, buffer, Role(), addr, layer)) return false;
	}
	if (s.phase != DsNatState::Active || !s.replace) return false;
	++s.game_draws[s.pass];
	s.first_seen = true;
	// (=1) El dibujo nativo, en el PRIMER draw del juego del cubo (el clear HTILE pendiente lo hace el nativo: ya no se
	// conserva ningun draw del juego). Si falla, no se salta nada: el cubo entero lo dibuja el juego. (Solo llegan aqui
	// los cubos que no se pudieron saltar enteros en la marca de inicio.)
	if (!s.native_done) {
		// (Prueba larga 20261125-033425-864: con la VRAM en sobrepresupuesto la cache expulsa y rehace imagenes, y en la
		// misma direccion pueden quedar dos (log: "duplicadas"); la imagen recordada de cubos anteriores podia no ser ya
		// la que dibuja el emulador, y el nativo escribia en otra: sombras que faltan, cada vez mas. Ahora solo se dibuja
		// si el primer draw del juego de ESTE cubo resolvio su profundidad (ResolveRenderDepthTarget) en esta direccion,
		// y con esa imagen.)
		// (Log 20261125-061906-403: 297/312 fallos "no se confirmo": el 1er draw del cubo no vuelve a resolver la
		// profundidad si el destino no cambio (m_ds_last_depth_seq igual). La imagen que el emulador usa ahora es la del
		// ULTIMO ResolveRenderDepthTarget: si se expulsa o se rehace, ese draw vuelve a resolver (sube el seq y cambia el
		// id). Basta con que el ultimo resuelto sea esta direccion y siga en la cache (DsNatWork: TryGetImage).)
		// (Log 20261125-094604-438: cascada 3 con 0 % saltado, todos sus cubos "la ultima profundidad resuelta no es la
		// de la cascada": su primer draw es el primero en esa capa tras otro destino, y este gancho va ANTES de que ese
		// draw resuelva su profundidad. Antes se abandonaba el cubo entero. Ahora este draw lo hace el juego (resuelve la
		// profundidad de la cascada) y el nativo dibuja en el siguiente; con test min/max (GEQUAL medido) dibujar dos veces
		// esa entrada da lo mismo.)
		const auto op1 = static_cast<vk::CompareOp>(s.dyn[s.pass].depth_compare);
		const bool twice_ok = op1 == vk::CompareOp::eLess || op1 == vk::CompareOp::eLessOrEqual ||
		                      op1 == vk::CompareOp::eGreater || op1 == vk::CompareOp::eGreaterOrEqual;
		if ((m_ds_last_depth_addr != s.addr || !m_ds_last_depth_id) && !twice_ok)
			return DsNatFail("=1: la ultima profundidad resuelta no es la de la cascada"), false;
		if (m_ds_last_depth_addr != s.addr || !m_ds_last_depth_id) {
			H::NatCount(H::g_nat_info_why, "=1: 1er draw del cubo al juego (resuelve la profundidad de la cascada), nativo en el siguiente");
		} else {
			s.shadow_id = m_ds_last_depth_id;
			if (!DsNatWork(m_context, buffer, Role(), s.pass)) return false; // (DsNatFail ya dejo el cubo al juego)
			s.native_done = true;
			if (s.group_on) {
				s.group_drawn = true;
				++s.groups[s.pass];
				s.group_cubes[s.pass] += s.group.size();
			}
		}
	}
	// =1: este draw del juego es el de una entrada que dibuja el nativo? Se empareja por (direccion de indices, n) con
	// la siguiente entrada en orden (la lista y la DCB van en el mismo orden; un draw que no pase por aqui, p. ej. uno
	// indirecto, solo hace saltar entradas). Sin pareja: el draw del juego se hace.
	const uint32_t count = s.slot->count;
	for (uint32_t k = s.next_entry; k < count; ++k) {
		const auto&    dr   = s.slot->draws[k];
		const uint64_t addr_k = dr.ibase + uint64_t {dr.istart} * (dr.index32 != 0 ? 4u : 2u);
		// (Tambien las omitidas, en su orden: la misma malla puede salir varias veces en el cubo, unas omitidas y otras
		// no; emparejar solo con las nativas saltaria el draw del juego equivocado.)
		if (addr_k != index_addr || dr.icount != index_count) continue;
		s.next_entry = k + 1;
		// (verificacion del arreglo del ES: el que el gancho arrastro de la DCB frente al real de este draw)
		if (DsSombrasAb::Seconds() != 0 && dr.skip == 0)
			(dr.es == 0 ? DsSombrasAb::g_es_sin : dr.es == H::g_nat_cur_es ? DsSombrasAb::g_es_igual : DsSombrasAb::g_es_distinto)
			    .fetch_add(1, std::memory_order_relaxed);
		if (H::NatDiag()) { // (diagnostico: el VS de las entradas estaticas y de las de skinning)
			auto* seen = dr.skin != 0 ? s.diag_es_skin : s.diag_es_static;
			for (uint32_t i = 0; i < 4; ++i) {
				if (seen[i] == H::g_nat_cur_es) break;
				if (seen[i] == 0) {
					seen[i] = H::g_nat_cur_es;
					// (SKIN, prueba 26: el VS de skinning (hash 0x3866090d8246e47e, 33 slots, 3 buferes) no es el estatico
					// (0x7833ddbaf675c1c3) que reproduce gpu_ds_sombras.vert: su codigo al log, lo lee el gancho.)
					if (dr.skin != 0 && H::g_nat_cur_es != 0 && H::g_req_ready.load(std::memory_order_acquire) == 0) {
						for (auto& p: H::g_req_ptr) p.store(0, std::memory_order_relaxed);
						H::g_req_code[0].store(H::g_nat_cur_es, std::memory_order_relaxed);
						for (uint32_t j = 1; j < 4; ++j) H::g_req_code[j].store(0, std::memory_order_relaxed);
						H::g_req_ready.store(s.pass + 1u, std::memory_order_release);
					}
					break;
				}
			}
		}
		if (s.native[k] != 0 && s.native_done) {
			++s.skipped_dcb;
			++s.game_skipped[s.pass];
			return true;
		}
		return false;
	}
	// (Sin pareja.) Las 5 primeras, al log: lo que llega del paquete y la siguiente entrada nativa que se esperaba.
	// (Un draw de una entrada omitida, p. ej. con skinning, no es discrepancia: tampoco se vuelca.)
	bool known = false;
	for (uint32_t k = s.next_entry; k < count && !known; ++k) {
		const auto& dk = s.slot->draws[k];
		known = dk.icount == index_count && dk.ibase + uint64_t {dk.istart} * (dk.index32 != 0 ? 4u : 2u) == index_addr;
	}
	static std::atomic<uint32_t> dumped {0};
	if (H::NatDiag() && !known && dumped.load(std::memory_order_relaxed) < 5) {
		uint32_t want = s.next_entry;
		while (want < count && (s.slot->draws[want].skip != 0 || s.native[want] == 0)) ++want;
		if (dumped.fetch_add(1, std::memory_order_relaxed) < 5) {
			if (want < count) {
				const auto& dw = s.slot->draws[want];
				std::printf("[nativo-sombras] =1 sin pareja: cascada %u draw del juego indices=%llx n=%u | siguiente entrada nativa k=%u "
				            "(de %u): base=%llx inicio=%u n=%u %s -> indices=%llx%s\n",
				            s.pass, static_cast<unsigned long long>(index_addr), index_count, want, count,
				            static_cast<unsigned long long>(dw.ibase), dw.istart, dw.icount, dw.index32 != 0 ? "32 bits" : "16 bits",
				            static_cast<unsigned long long>(dw.ibase + uint64_t {dw.istart} * (dw.index32 != 0 ? 4u : 2u)),
				            dw.skin != 0 ? " (skinning)" : "");
			} else {
				std::printf("[nativo-sombras] =1 sin pareja: cascada %u draw del juego indices=%llx n=%u | no quedan entradas nativas "
				            "(siguiente=%u de %u)\n",
				            s.pass, static_cast<unsigned long long>(index_addr), index_count, s.next_entry, count);
			}
			std::fflush(stdout);
		}
	}
	return false;
}

bool RenderExecutor::DsNatWants() const noexcept {
	return g_ds_nat.phase != DsNatState::Idle;
}

// (ALFA-a, KYTY_NATIVO_SOMBRAS_ALFA=1) Las entradas F1 de recorte alfa que el gancho capturo en este cubo: su T# con
// ResolveTexture (el mismo que usa RebindImages en los draws del emulador) y FindTexture (el de AcquireImages), y su S#
// con la cache de samplers. Mismo marco que DsShadowCopyLayer: candado de render y fuera de cualquier pase de render
// (FindTexture puede subir la imagen). Solo cuenta; nada se dibuja. 1 de cada 16 cubos con F1, para no pesar en el A/B.
void RenderExecutor::DsNatAlfaProbe(CommandBuffer& buffer, const DsNativoSombras::NatSlot& slot) {
	static uint32_t calls = 0;
	static uint64_t c_try = 0, c_null = 0, c_noimg = 0, c_view = 0, c_noview = 0, c_sampler = 0, c_nosampler = 0;
	static std::chrono::steady_clock::time_point next = std::chrono::steady_clock::now();
	static bool logged = false;
	if ((calls++ & 15u) != 0 || slot.alfa_n == 0) return;
	if (buffer.IsInvalid() || Role() != 0 || Spec::Current() != nullptr || FrameCapture::Active() ||
	    SkipShader::g_any.load(std::memory_order_relaxed))
		return;
	m_context.GetCommandScheduler().PopPendingOperations();
	Envio1::NoteDispatch();
	std::optional<Envio1::Scope> envio1_lock(std::in_place, Envio1::Lock);
	RenderLockGuard              lock(m_context.GetMutex());
	envio1_lock.reset();
	buffer.EndRendering(); // (como DsShadowCopyLayer: el siguiente draw lo reabre)
	buffer.InvalidateGraphicsState();
	auto&                              cache = m_context.GetTextureCache();
	ShaderRecompiler::IR::ImageResource res {};
	res.resource_class = ShaderRecompiler::IR::ImageResourceClass::Sampled;
	res.numeric_class  = Prospero::TextureNumericClass::Float;
	res.dimension      = ShaderRecompiler::Decoder::ImageDimension::Dim2D;
	res.read           = true;
	res.source         = 0xA1FA0000u; // (clave propia en la cache de ResolveTexture)
	for (uint32_t i = 0; i < slot.alfa_n && i < DsNativoSombras::NatAlfaMax; ++i) {
		const auto& a = slot.alfa[i];
		++c_try;
		ShaderTextureResource t {};
		std::memcpy(t.fields, a.tsharp, sizeof(t.fields));
		if (t.IsNull()) { ++c_null; continue; }
		ShaderRecompiler::IR::DescriptorValue v {};
		for (uint32_t j = 0; j < 8; ++j) v.dwords[j] = a.tsharp[j];
		v.dword_count = 8;
		TextureBinding b = ResolveTexture(res, v);
		if (!b.image_id || b.desc.info.data.address != t.Base40()) { ++c_noimg; continue; }
		const vk::ImageView view = cache.FindTexture(b.image_id, b.desc);
		if (view) ++c_view;
		else ++c_noview;
		ShaderSamplerResource smp {};
		std::memcpy(smp.fields, a.ssharp, sizeof(smp.fields));
		smp.fields[0] &= ~(0x7u << 12u); // (sin comparacion de profundidad, como NativeSampler)
		const vk::Sampler sampler = m_context.GetSamplerCache().GetSampler(smp);
		if (sampler) ++c_sampler;
		else ++c_nosampler;
		if (!logged && view) {
			logged         = true;
			const auto& im = cache.GetImage(b.image_id).info;
			std::printf("[nativo-sombras-alfa] ALFA-a primera textura: T# %08x %08x %08x %08x %08x %08x %08x %08x -> %ux%u "
			            "formato vk %d, niveles %u, capas %u | S# %08x %08x %08x %08x | umbral %g (entrada %u)\n",
			            a.tsharp[0], a.tsharp[1], a.tsharp[2], a.tsharp[3], a.tsharp[4], a.tsharp[5], a.tsharp[6], a.tsharp[7],
			            im.extent.width, im.extent.height, static_cast<int>(im.pixel_format), im.resources.levels,
			            im.resources.layers, a.ssharp[0], a.ssharp[1], a.ssharp[2], a.ssharp[3], double(a.threshold), a.entry);
			std::fflush(stdout);
		}
	}
	if (const auto now = std::chrono::steady_clock::now(); now >= next) {
		next = now + std::chrono::seconds(10);
		std::printf("[nativo-sombras-alfa] ALFA-a (acumulado, 1 de cada 16 cubos con F1): entradas=%llu T# nulo=%llu sin imagen=%llu "
		            "con vista=%llu sin vista=%llu sampler=%llu sin sampler=%llu\n",
		            static_cast<unsigned long long>(c_try), static_cast<unsigned long long>(c_null),
		            static_cast<unsigned long long>(c_noimg), static_cast<unsigned long long>(c_view),
		            static_cast<unsigned long long>(c_noview), static_cast<unsigned long long>(c_sampler),
		            static_cast<unsigned long long>(c_nosampler));
		std::fflush(stdout);
	}
}

} // namespace Libs::Graphics

// =====================================================================================================================
// (RENDER-NATIVO F2b, KYTY_RN_SOMBRAS=1|2; native/rn/rn-sombras.h) La parte del HILO DE RENDER de las cascadas de sombras
// grabadas en el hilo del juego: reutiliza DsNatInit (pipeline de gpu_ds_sombras.vert, compute gpu_ds_sombras_cmp.comp,
// muestreador) y tiene sus propias imagenes por cascada (A = la nativa, B = copia de la capa del emulador), su anillo de
// resultados y su linea "[rn-sombras]". graphicsRun.cpp llama a RnSombrasAntes / RnSombrasDespues alrededor de
// RnEnvio::Enviar del punto o tramo que la cascada asocio.
// =====================================================================================================================
#include "native/rn/rn-sombras.h"
#include "native/rn/rn-escena-pura.h" // (escena-pura =2: el registro de sus listas)
#include "native/rn/rn-vs2.h" // (sombras16: los programas VS2 y su tabla)

namespace Libs::Graphics {
namespace {
constexpr uint32_t RnsRing = 32;
struct RnsState {
	bool         ready = false, broken = false;
	vk::Format   format = vk::Format::eUndefined;
	vk::Extent2D extent {};
	DsNatImage   a[4], b[4];
	VkBuffer     res = VK_NULL_HANDLE;
	VmaAllocation res_mem = nullptr;
	uint8_t*     res_map = nullptr;
	struct Pend {
		uint64_t tick = 0;
		uint32_t c = 0, draws = 0;
		uint64_t pixels = 0;
		bool     busy = false;
		uint32_t vs2 = 0; // (sombras16: draws VS2 de la lista comparada)
		uint32_t ep  = 0; // (sombras-ajustes: epoca de eventos de la lista comparada; otra al leer el resultado: se tira)
		uint64_t paquete = 0; // (sombras25: el punto de fin de la lista comparada: CULPABLE busca en ESA lista)
	} pend[RnsRing];
	uint32_t next = 0;
	// por cascada: la imagen del juego (aprendida en el punto de fin) y lo de esta instancia
	ImageId  img[4] {};
	uint64_t addr[4] {};
	uint32_t layer[4] {};
	bool     begun[4] {};
	// medida
	uint64_t compared[4] {}, eq[4] {}, total[4] {}, nat_near[4] {}, emu_near[4] {}, draws[4] {};
	uint32_t max_err[4] {};
	uint64_t ok_run[4] {}, sustituidas[4] {}, rech[4] {};
	const char* why[4] {};
	std::chrono::steady_clock::time_point next_report {};
	// (F2c) gpu_rn_sombras_uv.vert + gpu_rn_sombras_ps.frag
	vk::DescriptorSetLayout frag_set = nullptr;
	vk::PipelineLayout      frag_layout = nullptr;
	vk::Pipeline            frag_pipeline = nullptr, frag_pipeline_nc = nullptr;
	// (sombras16) VS2
	vk::DescriptorSetLayout vs2_set = nullptr;
	vk::PipelineLayout      vs2_layout = nullptr;
	uint64_t tex_ok = 0, tex_mal = 0, tex_cambiada = 0, tex_transit = 0;
	uint64_t destino_otro[4] {}; // (sombras19) tramos rechazados: el destino del juego no era la capa aprendida
	// (12-03) muestra del pixel central (A nativa, B emulada) de la ultima comparacion y racha de comparaciones malas
	float    muestra_a[4] {}, muestra_b[4] {};
	uint32_t mal_run[4] {};
	uint32_t reintento_visto[4] {}; // (12-08e) RnSombras::g_reintento visto
	// (12-07b) comparaciones con "nativo mas cerca" separadas por el mayor |A-B| de esos pixeles (resultado [5]):
	// <= cota de sesgo (pendiente * 2^-16 + 2^-20: lo que mueve un sesgo de pendiente distinto en un triangulo normal)
	// = sesgo/estado de rasterizado; mas = geometria (otra malla/LOD/fundido/cara). Solo informe: no toca la validacion.
	uint64_t cmp_sesgo[4] {}, cmp_geom[4] {}, px_sesgo[4] {}, px_geom[4] {};
	// (12-07c) copias GPU->GPU de mallas en vuelo: entrada de la cache de mallas y el tick que las lleva
	std::vector<std::pair<uint32_t, uint64_t>> mg_pend;
	// (12-07h, KYTY_RN_SOMBRAS_CLEAR) clear HTILE hecho en nativo antes del tramo, pendiente de consumir en la cache
	bool     clear_pend[4] {};
	uint64_t t_ini[4] {}, t_sus[4] {}; // (12-07i: steady_clock en ns)
	uint32_t her_ini[4][7] {};         // (sombras28) rasterizado del contexto en el punto de inicio de esta instancia
	bool     her_ini_ok[4] {};
	uint64_t clear_meta[4] {}, clears[4] {}, clear_fallos[4] {};
	uint32_t ev_visto = 0;      // (sombras-ajustes) RnSombras::g_ev_epoca ya aplicada aqui
	bool     tamano_dicho = false;
};
RnsState g_rns;

// (sombras-ajustes, hilo de render) Un evento (rn-sombras.h EvTipo): lo que este hilo aprendio de las cascadas se olvida
// (imagen, direccion y capa: el juego puede haber rehecho kRTT_CascadedShadow; punto de inicio preparado; rachas; clear
// pendiente) y el estado dinamico publicado para el hilo del juego se vuelve a aprender de los draws del emulador. Nada se
// destruye ni se espera: las imagenes A/B y el bufer de mallas son fijos; lo que queda en vuelo lo tira su epoca.
void RnsEvento() {
	auto&          R  = g_rns;
	const uint32_t ep = RnSombras::EvEpoca();
	if (ep == R.ev_visto) return;
	R.ev_visto = ep;
	for (uint32_t c = 0; c < 4; ++c) {
		R.her_ini_ok[c] = false; // (sombras28: el contexto se vuelve a tomar en el proximo punto)
		R.img[c] = {}, R.addr[c] = 0, R.layer[c] = 0, R.begun[c] = false;
		R.ok_run[c] = 0, R.mal_run[c] = 0, R.clear_pend[c] = false, R.t_ini[c] = 0, R.t_sus[c] = 0;
		RnSombras::g_ok_seguidas[c].store(0, std::memory_order_relaxed);
		RnSombras::g_dyn_seq[c].store(0, std::memory_order_release);
		RnSombras::g_cara[c].store(0, std::memory_order_relaxed);
		RnSombras::g_dyn_primero[c].seq.store(0, std::memory_order_release);
		RnSombras::g_dyn_ord[c].store(0, std::memory_order_relaxed);
	}
	RnSombras::g_dyn_target.store(0xFFu, std::memory_order_relaxed);
}

// (12-07c, KYTY_RN_SOMBRAS_MALLAS_GPU=1; hilo de render con el candado de render, antes del de la cache de texturas,
// fuera de un render pass) Copia GPU->GPU de los vertices de las mallas escritas por la GPU: de su VkBuffer en la cache
// de buferes del emulador (ObtainBuffer, como el draw emulado; el mismo camino que las entradas con skinning de DsNat)
// al bufer de mallas de rn-sombras. Se da por lista cuando el tick acaba (RnsPoll).
void RnsMallasGpu(BufferCache& buffers, vk::CommandBuffer command, uint64_t tick) {
	if (!RnSombras::MallasGpuOn()) return;
	const auto dst = reinterpret_cast<VkBuffer>(RnSombras::g_vk.mallas_buf.load(std::memory_order_acquire));
	if (dst == VK_NULL_HANDLE) return;
	std::vector<RnSombras::MallaGpu> v;
	{
		std::lock_guard lk(RnSombras::g_mg_mx);
		const size_t n = std::min<size_t>(RnSombras::g_mg_cola.size(), 64);
		v.assign(RnSombras::g_mg_cola.end() - static_cast<std::ptrdiff_t>(n), RnSombras::g_mg_cola.end());
		RnSombras::g_mg_cola.resize(RnSombras::g_mg_cola.size() - n);
	}
	if (v.empty()) return;
	vk::MemoryBarrier2 antes {};
	antes.srcStageMask  = vk::PipelineStageFlagBits2::eAllCommands;
	antes.srcAccessMask = vk::AccessFlagBits2::eMemoryWrite;
	antes.dstStageMask  = vk::PipelineStageFlagBits2::eTransfer;
	antes.dstAccessMask = vk::AccessFlagBits2::eTransferRead | vk::AccessFlagBits2::eTransferWrite;
	vk::DependencyInfo dep {};
	dep.memoryBarrierCount = 1;
	dep.pMemoryBarriers    = &antes;
	command.pipelineBarrier2(dep);
	for (const auto& m: v) {
		if ((m.va >> 63u) != 0) { // (sombras18: MUDANZA dentro del propio bufer de mallas -otro segmento, sin solaparse-)
			const vk::BufferCopy region {m.va & ~(1ull << 63u), m.dst, m.bytes};
			command.copyBuffer(vk::Buffer(dst), vk::Buffer(dst), 1, &region);
			g_rns.mg_pend.emplace_back(m.entrada, tick);
			continue;
		}
		const auto [b, o] = buffers.ObtainBuffer(m.va, m.bytes, false);
		if (b == nullptr || !b->Handle()) {
			RnSombras::MallaGpuLista(m.entrada, false);
			continue;
		}
		const vk::BufferCopy region {o, m.dst, m.bytes};
		command.copyBuffer(b->Handle(), vk::Buffer(dst), 1, &region);
		g_rns.mg_pend.emplace_back(m.entrada, tick);
	}
	vk::MemoryBarrier2 despues {};
	despues.srcStageMask  = vk::PipelineStageFlagBits2::eTransfer;
	despues.srcAccessMask = vk::AccessFlagBits2::eTransferWrite;
	despues.dstStageMask  = vk::PipelineStageFlagBits2::eAllCommands;
	despues.dstAccessMask = vk::AccessFlagBits2::eMemoryRead | vk::AccessFlagBits2::eVertexAttributeRead;
	dep.pMemoryBarriers   = &despues;
	command.pipelineBarrier2(dep);
}

// (F2c) El pipeline de los PS que descartan: el mismo estado que el de DsNat (profundidad dinamica, sin color) con el VS
// de la UV y el PS; su layout: UBO de camara (VS+FS) + ruido + alfa (combined image sampler, empujados), 112 bytes de
// empuje (VS+FS: filas 64 + parametros del PS 48); posicion en el enlace 0 (12 B) y UV en el 1 (vec2 float, 8 B). Si
// falla, sin el (esos draws se omiten).
void RnsInitFrag(GraphicContext& g, vk::Format format) {
	auto& R = g_rns;
	const std::array<vk::DescriptorSetLayoutBinding, 3> bindings {
	    vk::DescriptorSetLayoutBinding {0, vk::DescriptorType::eUniformBuffer, 1,
	                                    vk::ShaderStageFlagBits::eVertex | vk::ShaderStageFlagBits::eFragment, nullptr},
	    vk::DescriptorSetLayoutBinding {1, vk::DescriptorType::eCombinedImageSampler, 1, vk::ShaderStageFlagBits::eFragment, nullptr},
	    vk::DescriptorSetLayoutBinding {2, vk::DescriptorType::eCombinedImageSampler, 1, vk::ShaderStageFlagBits::eFragment, nullptr}};
	vk::DescriptorSetLayoutCreateInfo set {};
	set.flags        = vk::DescriptorSetLayoutCreateFlagBits::ePushDescriptorKHR;
	set.bindingCount = static_cast<uint32_t>(bindings.size());
	set.pBindings    = bindings.data();
	if (g.device.createDescriptorSetLayout(&set, nullptr, &R.frag_set) != vk::Result::eSuccess) return;
	const vk::PushConstantRange  push {vk::ShaderStageFlagBits::eVertex | vk::ShaderStageFlagBits::eFragment, 0, 112};
	vk::PipelineLayoutCreateInfo layout {};
	layout.setLayoutCount         = 1;
	layout.pSetLayouts            = &R.frag_set;
	layout.pushConstantRangeCount = 1;
	layout.pPushConstantRanges    = &push;
	if (g.device.createPipelineLayout(&layout, nullptr, &R.frag_layout) != vk::Result::eSuccess) return;
	const vk::ShaderModule vs = DsNatModule(g, GPU_RN_SOMBRAS_UV_SPV, std::size(GPU_RN_SOMBRAS_UV_SPV));
	const vk::ShaderModule fs = DsNatModule(g, GPU_RN_SOMBRAS_PS_SPV, std::size(GPU_RN_SOMBRAS_PS_SPV));
	if (vs && fs) {
		std::array<vk::PipelineShaderStageCreateInfo, 2> stages {};
		stages[0].stage  = vk::ShaderStageFlagBits::eVertex;
		stages[0].module = vs;
		stages[0].pName  = "main";
		stages[1].stage  = vk::ShaderStageFlagBits::eFragment;
		stages[1].module = fs;
		stages[1].pName  = "main";
		const std::array vbind {vk::VertexInputBindingDescription {0, 12, vk::VertexInputRate::eVertex},
		                        vk::VertexInputBindingDescription {1, 8, vk::VertexInputRate::eVertex}};
		const std::array vattr {vk::VertexInputAttributeDescription {0, 0, vk::Format::eR32G32B32Sfloat, 0},
		                        vk::VertexInputAttributeDescription {1, 1, vk::Format::eR32G32Sfloat, 0}};
		vk::PipelineVertexInputStateCreateInfo vertex_input {};
		vertex_input.vertexBindingDescriptionCount   = static_cast<uint32_t>(vbind.size());
		vertex_input.pVertexBindingDescriptions      = vbind.data();
		vertex_input.vertexAttributeDescriptionCount = static_cast<uint32_t>(vattr.size());
		vertex_input.pVertexAttributeDescriptions    = vattr.data();
		vk::PipelineInputAssemblyStateCreateInfo input_assembly {};
		input_assembly.topology = vk::PrimitiveTopology::eTriangleList;
		vk::PipelineViewportStateCreateInfo viewport {};
		viewport.viewportCount = 1;
		viewport.scissorCount  = 1;
		vk::PipelineRasterizationStateCreateInfo rasterization {};
		rasterization.polygonMode = vk::PolygonMode::eFill;
		rasterization.lineWidth   = 1.0f;
		vk::PipelineMultisampleStateCreateInfo multisample {};
		multisample.rasterizationSamples = vk::SampleCountFlagBits::e1;
		vk::PipelineDepthStencilStateCreateInfo depth {};
		vk::PipelineColorBlendStateCreateInfo   color_blend {};
		const std::array dynamic_states {vk::DynamicState::eViewport,         vk::DynamicState::eScissor,
		                                 vk::DynamicState::eDepthBias,        vk::DynamicState::eDepthBiasEnable,
		                                 vk::DynamicState::eDepthTestEnable,  vk::DynamicState::eDepthWriteEnable,
		                                 vk::DynamicState::eDepthCompareOp,   vk::DynamicState::eCullMode,
		                                 vk::DynamicState::eFrontFace};
		vk::PipelineDynamicStateCreateInfo dynamic {};
		dynamic.dynamicStateCount = static_cast<uint32_t>(dynamic_states.size());
		dynamic.pDynamicStates    = dynamic_states.data();
		vk::PipelineRenderingCreateInfo rendering {};
		rendering.depthAttachmentFormat = format;
		vk::GraphicsPipelineCreateInfo create {};
		create.pNext               = &rendering;
		create.stageCount          = static_cast<uint32_t>(stages.size());
		create.pStages             = stages.data();
		create.pVertexInputState   = &vertex_input;
		create.pInputAssemblyState = &input_assembly;
		create.pViewportState      = &viewport;
		create.pRasterizationState = &rasterization;
		create.pMultisampleState   = &multisample;
		create.pDepthStencilState  = &depth;
		create.pColorBlendState    = &color_blend;
		create.pDynamicState       = &dynamic;
		create.layout              = R.frag_layout;
		if (g.device.createGraphicsPipelines(nullptr, 1, &create, nullptr, &R.frag_pipeline) != vk::Result::eSuccess)
			R.frag_pipeline = nullptr;
		if (R.frag_pipeline) { // (12-07m) sin recorte en Z
			vk::PipelineRasterizationDepthClipStateCreateInfoEXT sin_clip {};
			sin_clip.depthClipEnable = VK_FALSE;
			rasterization.pNext      = &sin_clip;
			if (g.device.createGraphicsPipelines(nullptr, 1, &create, nullptr, &R.frag_pipeline_nc) != vk::Result::eSuccess) R.frag_pipeline_nc = nullptr;
			rasterization.pNext = nullptr;
		}
	}
	if (vs) g.device.destroyShaderModule(vs, nullptr);
	if (fs) g.device.destroyShaderModule(fs, nullptr);
	if (!R.frag_pipeline) return;
	auto& V = RnSombras::g_vk;
	V.layout_frag.store(reinterpret_cast<uint64_t>(static_cast<VkPipelineLayout>(R.frag_layout)), std::memory_order_relaxed);
	V.pipeline_frag_nc.store(reinterpret_cast<uint64_t>(static_cast<VkPipeline>(R.frag_pipeline_nc)), std::memory_order_relaxed);
	V.pipeline_frag.store(reinterpret_cast<uint64_t>(static_cast<VkPipeline>(R.frag_pipeline)), std::memory_order_release);
}

// (sombras16) Los pipelines VS2 (native/rn/rn-vs2.h): por programa, solo profundidad y con gpu_rn_sombras_ps.frag, con y sin
// recorte en Z; el mismo estado que el de los PS que descartan (RnsInitFrag), SIN atributos de vertice (el VS lee sus flujos
// del bufer de mallas con gl_VertexIndex). Layout (descriptores empujados): 0 camara (UBO, VS+FS), 1/2 ruido y alfa (FS), 3 UBO
// por draw (VS), 4 bufer de mallas (almacenamiento, VS), 5..8 texturas del VS; empuje 112 bytes (VS+FS, el del PS). Lo que
// falle se queda sin pipeline (esos draws los dibuja el emulador).
void RnsInitVs2(GraphicContext& g, vk::Format format) {
	auto& R = g_rns;
	if (!RnVs2::On()) return;
	std::array<vk::DescriptorSetLayoutBinding, 5 + RnVs2::MaxT> bindings {};
	bindings[0] = {0, vk::DescriptorType::eUniformBuffer, 1, vk::ShaderStageFlagBits::eVertex | vk::ShaderStageFlagBits::eFragment, nullptr};
	bindings[1] = {1, vk::DescriptorType::eCombinedImageSampler, 1, vk::ShaderStageFlagBits::eFragment, nullptr};
	bindings[2] = {2, vk::DescriptorType::eCombinedImageSampler, 1, vk::ShaderStageFlagBits::eFragment, nullptr};
	bindings[3] = {3, vk::DescriptorType::eUniformBuffer, 1, vk::ShaderStageFlagBits::eVertex, nullptr};
	bindings[4] = {4, vk::DescriptorType::eStorageBuffer, 1, vk::ShaderStageFlagBits::eVertex, nullptr};
	for (uint32_t t = 0; t < RnVs2::MaxT; ++t)
		bindings[5 + t] = {5 + t, vk::DescriptorType::eCombinedImageSampler, 1, vk::ShaderStageFlagBits::eVertex, nullptr};
	vk::DescriptorSetLayoutCreateInfo set {};
	set.flags        = vk::DescriptorSetLayoutCreateFlagBits::ePushDescriptorKHR;
	set.bindingCount = static_cast<uint32_t>(bindings.size());
	set.pBindings    = bindings.data();
	if (g.device.createDescriptorSetLayout(&set, nullptr, &R.vs2_set) != vk::Result::eSuccess) return;
	const vk::PushConstantRange  push {vk::ShaderStageFlagBits::eVertex | vk::ShaderStageFlagBits::eFragment, 0, 112};
	vk::PipelineLayoutCreateInfo layout {};
	layout.setLayoutCount         = 1;
	layout.pSetLayouts            = &R.vs2_set;
	layout.pushConstantRangeCount = 1;
	layout.pPushConstantRanges    = &push;
	if (g.device.createPipelineLayout(&layout, nullptr, &R.vs2_layout) != vk::Result::eSuccess) return;
	auto& V0 = RnSombras::g_vk;
	struct Spv {
		uint64_t        fnv;
		const uint32_t* code;
		size_t          words;
	};
	// (los pipelines -VS de cientos de instrucciones- se compilan en un hilo aparte: sin tiron en el hilo de render; hasta que
	// esten, los VS2 no tienen pipeline y los dibuja el emulador)
	const vk::PipelineLayout lay = R.vs2_layout;
	std::thread([&g, format, lay] {
	const auto t0 = std::chrono::steady_clock::now();
	static const Spv spvs[] = {{0x62823ff67d74aee2ull, GPU_RN_VS2_62823FF6_SPV, std::size(GPU_RN_VS2_62823FF6_SPV)},
	                           {0x7e272ed27b8eb7f0ull, GPU_RN_VS2_7E272ED2_SPV, std::size(GPU_RN_VS2_7E272ED2_SPV)},
	                           {0xfd43f5833e2ec699ull, GPU_RN_VS2_FD43F583_SPV, std::size(GPU_RN_VS2_FD43F583_SPV)}};
	const vk::ShaderModule fs = DsNatModule(g, GPU_RN_SOMBRAS_PS_SPV, std::size(GPU_RN_SOMBRAS_PS_SPV));
	auto&                  V  = RnSombras::g_vk;
	uint32_t               hechos = 0;
	for (uint32_t pi = 0; pi < RnVs2::ProgsN && pi < RnSombras::Vk::Vs2Max; ++pi) {
		const Spv* sp = nullptr;
		for (const auto& x: spvs)
			if (x.fnv == RnVs2::kProgs[pi].fnv) sp = &x;
		if (sp == nullptr) continue;
		const vk::ShaderModule vs = DsNatModule(g, sp->code, sp->words);
		if (!vs) continue;
		for (uint32_t var = 0; var < 4; ++var) {
			const bool frag = (var & 1u) != 0, nc = (var & 2u) != 0;
			if (frag && (!fs || RnVs2::kProgs[pi].uv == 0)) continue; // (sin UV no hay PS que descarte con este VS)
			std::array<vk::PipelineShaderStageCreateInfo, 2> stages {};
			stages[0].stage  = vk::ShaderStageFlagBits::eVertex;
			stages[0].module = vs;
			stages[0].pName  = "main";
			stages[1].stage  = vk::ShaderStageFlagBits::eFragment;
			stages[1].module = fs;
			stages[1].pName  = "main";
			vk::PipelineVertexInputStateCreateInfo   vertex_input {};
			vk::PipelineInputAssemblyStateCreateInfo input_assembly {};
			input_assembly.topology = vk::PrimitiveTopology::eTriangleList;
			vk::PipelineViewportStateCreateInfo viewport {};
			viewport.viewportCount = 1;
			viewport.scissorCount  = 1;
			vk::PipelineRasterizationStateCreateInfo rasterization {};
			rasterization.polygonMode = vk::PolygonMode::eFill;
			rasterization.lineWidth   = 1.0f;
			vk::PipelineRasterizationDepthClipStateCreateInfoEXT sin_clip {};
			sin_clip.depthClipEnable = VK_FALSE;
			if (nc) rasterization.pNext = &sin_clip;
			vk::PipelineMultisampleStateCreateInfo multisample {};
			multisample.rasterizationSamples = vk::SampleCountFlagBits::e1;
			vk::PipelineDepthStencilStateCreateInfo depth {};
			vk::PipelineColorBlendStateCreateInfo   color_blend {};
			const std::array dynamic_states {vk::DynamicState::eViewport,        vk::DynamicState::eScissor,
			                                 vk::DynamicState::eDepthBias,       vk::DynamicState::eDepthBiasEnable,
			                                 vk::DynamicState::eDepthTestEnable, vk::DynamicState::eDepthWriteEnable,
			                                 vk::DynamicState::eDepthCompareOp,  vk::DynamicState::eCullMode,
			                                 vk::DynamicState::eFrontFace};
			vk::PipelineDynamicStateCreateInfo dynamic {};
			dynamic.dynamicStateCount = static_cast<uint32_t>(dynamic_states.size());
			dynamic.pDynamicStates    = dynamic_states.data();
			vk::PipelineRenderingCreateInfo rendering {};
			rendering.depthAttachmentFormat = format;
			vk::GraphicsPipelineCreateInfo create {};
			create.pNext               = &rendering;
			create.stageCount          = frag ? 2u : 1u;
			create.pStages             = stages.data();
			create.pVertexInputState   = &vertex_input;
			create.pInputAssemblyState = &input_assembly;
			create.pViewportState      = &viewport;
			create.pRasterizationState = &rasterization;
			create.pMultisampleState   = &multisample;
			create.pDepthStencilState  = &depth;
			create.pColorBlendState    = &color_blend;
			create.pDynamicState       = &dynamic;
			create.layout              = lay;
			vk::Pipeline pl            = nullptr;
			if (g.device.createGraphicsPipelines(nullptr, 1, &create, nullptr, &pl) != vk::Result::eSuccess || !pl) continue;
			V.vs2_pipe[pi][var].store(reinterpret_cast<uint64_t>(static_cast<VkPipeline>(pl)), std::memory_order_release);
			++hechos;
		}
		g.device.destroyShaderModule(vs, nullptr);
	}
	if (fs) g.device.destroyShaderModule(fs, nullptr);
	uint32_t total = 0;
	for (uint32_t pi = 0; pi < RnVs2::ProgsN; ++pi) total += RnVs2::kProgs[pi].uv != 0 ? 4u : 2u;
	std::printf("[rn-sombras-vs2] pipelines VS2 listos (hilo aparte): %u de %u, %.0f ms\n", hechos, total,
	            std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - t0).count());
	std::fflush(stdout);
	}).detach();
	V0.vs2_layout.store(reinterpret_cast<uint64_t>(static_cast<VkPipelineLayout>(R.vs2_layout)), std::memory_order_release);
}

bool RnsInit(GraphicContext& g, vk::Format format, vk::Extent2D extent) {
	auto& R = g_rns;
	if (R.ready) return R.format == format && R.extent == extent;
	if (R.broken) return false;
	R.broken = true;
	if (!DsNatInit(g, format, extent)) return false; // (pipelines de DsNat; sus A/B propias no se usan aqui)
	for (uint32_t c = 0; c < 4; ++c)
		if (!DsNatCreateImage(g, R.a[c], format, extent) || !DsNatCreateImage(g, R.b[c], format, extent)) return false;
	if (!DsNatCreateBuffer(g, VkDeviceSize {RnsRing} * DsNatResultStride,
	                       VK_BUFFER_USAGE_STORAGE_BUFFER_BIT | VK_BUFFER_USAGE_TRANSFER_DST_BIT, true, R.res, R.res_mem,
	                       R.res_map))
		return false;
	R.format = format;
	R.extent = extent;
	R.ready  = true;
	R.broken = false;
	RnsInitFrag(g, format); // (F2c; sin el, los draws con PS que descarta se omiten)
	RnsInitVs2(g, format);  // (sombras16; sin el, los VS2 los dibuja el emulador)
	// (12-03) El bufer de la cache de mallas de rn-sombras (rn-mallas): aqui, en el hilo de render, con DsNatCreateBuffer
	// (antes lo creaba un hilo del juego con vmaCreateBuffer: crash a1ebabbe1 en ReplaySubmit con un handle nulo).
	{
		VkBuffer      mb = VK_NULL_HANDLE;
		VmaAllocation mm = nullptr;
		uint8_t*      mc = nullptr;
		if (DsNatCreateBuffer(g, VkDeviceSize {64} << 20u, VK_BUFFER_USAGE_VERTEX_BUFFER_BIT | VK_BUFFER_USAGE_INDEX_BUFFER_BIT | VK_BUFFER_USAGE_TRANSFER_DST_BIT |
		                                                     VK_BUFFER_USAGE_INDIRECT_BUFFER_BIT /* (12-08 sombras-ind: anillo de args) */ |
		                                                     VK_BUFFER_USAGE_STORAGE_BUFFER_BIT /* (sombras16: el VS2 lee sus flujos de aqui) */, false,
		                      mb, mm, mc)) {
			RnSombras::g_vk.mallas_buf.store(reinterpret_cast<uint64_t>(mb), std::memory_order_relaxed);
			RnSombras::g_vk.mallas_cpu.store(mc, std::memory_order_release);
		}
	}
	auto& V  = RnSombras::g_vk;
	V.pipeline.store(reinterpret_cast<uint64_t>(static_cast<VkPipeline>(g_ds_nat.draw_pipeline)), std::memory_order_relaxed);
	V.layout.store(reinterpret_cast<uint64_t>(static_cast<VkPipelineLayout>(g_ds_nat.draw_layout)), std::memory_order_relaxed);
	V.pipeline_inst.store(reinterpret_cast<uint64_t>(static_cast<VkPipeline>(g_ds_nat.draw_pipeline_inst)), std::memory_order_relaxed);
	V.pipeline_nc.store(reinterpret_cast<uint64_t>(static_cast<VkPipeline>(g_ds_nat.draw_pipeline_nc)), std::memory_order_relaxed);
	V.pipeline_inst_nc.store(reinterpret_cast<uint64_t>(static_cast<VkPipeline>(g_ds_nat.draw_pipeline_inst_nc)), std::memory_order_relaxed);
	for (uint32_t c = 0; c < 4; ++c)
		V.a_view[c].store(reinterpret_cast<uint64_t>(static_cast<VkImageView>(R.a[c].view)), std::memory_order_relaxed);
	V.ancho.store(extent.width, std::memory_order_relaxed);
	V.alto.store(extent.height, std::memory_order_release);
	std::printf("[rn-sombras] listo: %ux%u, formato %d, 4 cascadas (A nativa + B copia del emulador); PS que descartan "
	            "(fundido/LOD/alfa, gpu_rn_sombras_ps.frag): %s; VS2 (sombras16): %s\n",
	            extent.width, extent.height, static_cast<int>(format), R.frag_pipeline ? "SI" : "NO (esos draws se omiten)",
	            R.vs2_layout ? "pipelines compilandose en un hilo aparte" : RnVs2::On() ? "NO (sin layout)" : "apagado (KYTY_RN_SOMBRAS_VS2=0)");
	std::fflush(stdout);
	return true;
}

void RnsPoll(CommandScheduler& scheduler, GraphicContext& g) {
	auto& R = g_rns;
	RnsEvento();
	for (size_t i = 0; i < R.mg_pend.size();) { // (12-07c) copias GPU->GPU de mallas terminadas
		if (scheduler.IsFree(R.mg_pend[i].second)) {
			RnSombras::MallaGpuLista(R.mg_pend[i].first, true);
			R.mg_pend[i] = R.mg_pend.back();
			R.mg_pend.pop_back();
		} else {
			++i;
		}
	}
	for (auto& p: R.pend) {
		if (!R.ready) break; // (la linea sale igual: los motivos de descarte se ven antes de tener imagenes)
		if (!p.busy || !scheduler.IsFree(p.tick)) continue;
		if (p.ep != RnSombras::EvEpoca()) { // (sombras-ajustes) de antes de un evento: no cuenta para validar ni para apagar
			p.busy = false;
			RnSombras::g_ev_cmp_viejas.fetch_add(1, std::memory_order_relaxed);
			continue;
		}
		const auto i = static_cast<uint32_t>(&p - R.pend);
		vmaInvalidateAllocation(g.allocator, R.res_mem, VkDeviceSize {i} * DsNatResultStride, DsNatResultStride);
		uint32_t r[8];
		std::memcpy(r, R.res_map + uint64_t {i} * DsNatResultStride, sizeof(r));
		const uint32_t c = p.c & 3u;
		std::memcpy(&R.muestra_a[c], &r[6], 4);
		std::memcpy(&R.muestra_b[c], &r[7], 4);
		// (12-04) El primer pixel con el nativo mas cerca (r[6] = A, r[7] = B, r[4] = x | y << 16) y el estado publicado de
		// la cascada: para ver si es sesgo (diferencia ~ constante/pendiente), cara o geometria.
		// (12-07n) Solo pixeles con B = 0 (el nativo dibuja donde el emulador no dibujo nada: log 20261207-103201-776, c0) y
		// con la cascada que se compara: el hilo del juego busca el draw que lo cubre en la SIGUIENTE lista de esa cascada.
		// (sombras23, log 20261208-221214-598: los errores de c0/c2 son A-B 4e-5..3e-3 con B != 0 -geometria corrida, no de mas-:
		// con "solo B = 0" CULPABLE no los veia nunca) Con KYTY_RN_SOMBRAS_CULPABLE=1, cualquier primer pixel malo.
		static const bool culp_todo = [] { const char* v = std::getenv("KYTY_RN_SOMBRAS_CULPABLE"); return v != nullptr && v[0] == '1'; }();
		if (r[2] != 0 && r[6] != 0 && (r[7] == 0 || culp_todo)) // (12-07g, CULPABLE) el primer pixel malo para el hilo del juego (r[6] = A con el bit 0 marcado)
		{
			RnSombras::g_px_mal_paq[c].store(p.paquete, std::memory_order_relaxed); // (sombras25: de que lista es)
			RnSombras::g_px_mal[c].store(uint64_t {r[4]} | uint64_t {r[6] & ~1u} << 32u, std::memory_order_release);
		}
		if (r[2] != 0) {
			static std::chrono::steady_clock::time_point prox[4] {};
			if (const auto ahora = std::chrono::steady_clock::now(); ahora >= prox[c]) {
				prox[c] = ahora + std::chrono::seconds(5);
				float a = 0, b = 0;
				std::memcpy(&a, &r[6], 4);
				std::memcpy(&b, &r[7], 4);
				RnSombras::Dyn d {};
				(void)RnSombras::LeerDyn(c, d);
				std::printf("[rn-sombras-px] cascada %u: %u px con el nativo mas cerca; el primero (%u, %u): A %.9g B %.9g (A-B %.3g) | "
				            "estado publicado: op %u, sesgo %u (constante %g, clamp %g, pendiente %g), cull %u cara %u, viewport "
				            "%g %g %g %g [%g, %g]\n",
				            c, r[2], r[4] & 0xffffu, r[4] >> 16u, double(a), double(b), double(a - b), d.depth_compare,
				            d.bias_enable, double(d.bias_constant), double(d.bias_clamp), double(d.bias_slope), d.cull, d.face,
				            double(d.vp[0]), double(d.vp[1]), double(d.vp[2]), double(d.vp[3]), double(d.vp[4]), double(d.vp[5]));
				std::fflush(stdout);
			}
		}
		// (12-03, log 20261203-205912-171: iguales 0 % y la ventana a 51 ms/fot) 8 comparaciones seguidas con menos del 50 %
		// iguales: la cascada se apaga para la partida (el hilo del juego deja de grabarla: ni CPU ni GPU).
		// (12-03, log 20261203-214241-693) "Mal" = el nativo queda mas cerca en mas del 1 % de los pixeles (ERROR de verdad).
		// "Emulado mas cerca" es cobertura que falta (draws que la lista no lleva): no apaga.
		if (r[2] != 0) {
			float nmax = 0;
			std::memcpy(&nmax, &r[5], 4);
			RnSombras::Dyn dd {};
			const float cota = (RnSombras::LeerDyn(c, dd) ? std::fabs(dd.bias_slope) : 0.0f) * 0x1p-16f + 0x1p-20f;
			if (nmax <= cota) ++R.cmp_sesgo[c], R.px_sesgo[c] += r[2];
			else ++R.cmp_geom[c], R.px_geom[c] += r[2];
		}
		if (const uint32_t ri = RnSombras::g_reintento[c].load(std::memory_order_relaxed); ri != R.reintento_visto[c]) {
			R.reintento_visto[c] = ri; // (12-08e: la cascada se vuelve a probar: rachas desde cero)
			R.mal_run[c] = 0, R.ok_run[c] = 0;
		}
		const bool ok = r[2] == 0 && uint64_t {r[0]} * 1000u >= p.pixels * 999u;
		// (sombras23, log 20261208-231332-495: de 10 fallos tras validar, 5 eran 1-6 px de 1 048 576 -A-B 8,9e-8 en c1, redondeo-;
		// cada uno dejaba la cascada en el emulador hasta el proximo evento) MALA = mas del 0,01 % de pixeles con el nativo mas
		// cerca (>= 105 px); por debajo y sin el 99,9 % de iguales: NEUTRA (ni suma racha buena ni quita la validacion).
		const bool mala   = uint64_t {r[2]} * 10000u > p.pixels;
		const bool neutra = !ok && !mala;
		if (p.vs2 != 0) {
			// (sombras16) Comparacion de una lista con draws VS2: valida o veta el VS2 de la cascada, y NO cuenta para apagar
			// la cascada (lo que no es VS2 ya esta validado por las demas). 8 buenas seguidas -> VS2 validado (va tambien en
			// los tramos sustituidos); 3 malas seguidas -> VS2 vetado en esta cascada toda la partida (lo dibuja el emulador).
			// (solo cobertura que falta -emulado mas cerca, nativo nunca-: ni buena ni mala; mala = algun pixel con el
			// nativo mas cerca, un error de verdad)
			if (neutra) { // (sombras23: solo cobertura que falta o <= 0,01 % de pixeles: ni buena ni mala)
				++R.compared[c];
				p.busy = false;
				continue;
			}
			if (ok) {
				RnSombras::g_vs2_cmp_ok[c].fetch_add(1, std::memory_order_relaxed);
				RnSombras::g_vs2_mal_run[c].store(0, std::memory_order_relaxed);
				const uint32_t run = RnSombras::g_vs2_ok_run[c].fetch_add(1, std::memory_order_relaxed) + 1u;
				if (run >= 8u && !RnSombras::g_vs2_proven[c].exchange(true)) {
					std::printf("[rn-sombras-vs2] cascada %u: VS2 VALIDADO (8 comparaciones de control seguidas con draws VS2 iguales al "
					            "emulador; ultima: %u draws VS2 de %u): va tambien en los tramos sustituidos\n",
					            c, p.vs2, p.draws);
					std::fflush(stdout);
				}
			} else {
				RnSombras::g_vs2_cmp_mal[c].fetch_add(1, std::memory_order_relaxed);
				RnSombras::g_vs2_ok_run[c].store(0, std::memory_order_relaxed);
				const bool     era_valido = RnSombras::g_vs2_proven[c].exchange(false); // (sombras22: validado y mal -> vetado ya: sin ida y vuelta)
				const uint32_t mal = era_valido ? 3u : RnSombras::g_vs2_mal_run[c].fetch_add(1, std::memory_order_relaxed) + 1u;
				if (mal >= 3u && !RnSombras::g_vs2_veto[c].exchange(true)) {
					RnSombras::g_vs2_veto_por[c].store(1, std::memory_order_relaxed); // (sombras17: por comparaciones malas, para siempre)
					std::printf("[rn-sombras-vs2] cascada %u: VS2 VETADO (3 comparaciones de control seguidas con draws VS2 distintas del "
					            "emulador; ultima: iguales %u de %llu, nativo mas cerca %u px, emulado mas cerca %u px, %u draws VS2 de %u): "
					            "los dibuja el emulador; el resto de la cascada sigue nativo\n",
					            c, r[0], static_cast<unsigned long long>(p.pixels), r[2], r[3], p.vs2, p.draws);
					std::fflush(stdout);
				}
			}
			++R.compared[c];
			R.eq[c] += r[0];
			R.total[c] += p.pixels;
			R.nat_near[c] += r[2];
			R.emu_near[c] += r[3];
			R.draws[c] += p.draws;
			p.busy = false;
			continue;
		}
		R.mal_run[c] = uint64_t {r[2]} * 100u > p.pixels ? R.mal_run[c] + 1u : 0u;
		// (entera-mal, 12-09, log 20261209-051605-293) Una comparacion ENTERA mal (>= 99 % de pixeles con el nativo mas cerca, o
		// |A-B| > 1: A fuera de [0,1], p. ej. A 2.79e20 B 0) no es un detalle de sesgo: se apaga ya, sin esperar 8 (cada una
		// eran ~90 ms de GPU: la racha de 8 fotogramas a 83-97 ms). KYTY_RN_ENTERA_MAL=0: como antes.
		static const bool entera_on = [] { const char* v = std::getenv("KYTY_RN_ENTERA_MAL"); return !(v != nullptr && v[0] == '0'); }();
		{
			float nmax_e = 0;
			std::memcpy(&nmax_e, &r[5], 4);
			const bool entera = r[2] != 0 && (uint64_t {r[2]} * 100u >= p.pixels * 99u || !(nmax_e <= 1.0f));
			if (entera_on && entera && R.mal_run[c] < 8) {
				std::printf("[rn-sombras] cascada %u: comparacion ENTERA mal (nativo mas cerca %u de %llu px, mayor |A-B| %g): se apaga a la primera\n",
				            c, r[2], static_cast<unsigned long long>(p.pixels), double(nmax_e));
				R.mal_run[c] = 8;
			}
		}
		if (R.mal_run[c] >= 8 && !RnSombras::g_apagada[c].exchange(true)) {
			RnSombras::Apagar(c, 1);
			std::printf("[rn-sombras] cascada %u APAGADA: 8 comparaciones seguidas con el nativo mas cerca en mas del 1 %% de los pixeles (ultima: iguales %u de "
			            "%llu, nativo mas cerca %u, emulado mas cerca %u; pixel central A %g B %g). Ver [rn-sombras-diag].\n",
			            c, r[0], static_cast<unsigned long long>(p.pixels), r[2], r[3], double(R.muestra_a[c]), double(R.muestra_b[c]));
		}
		++R.compared[c];
		R.eq[c] += r[0];
		R.total[c] += p.pixels;
		R.nat_near[c] += r[2];
		R.emu_near[c] += r[3];
		R.draws[c] += p.draws;
		if (r[1] > R.max_err[c]) R.max_err[c] = r[1];
		// Validada para SUSTITUIR: 30 comparaciones seguidas sin "nativo mas cerca" (error) y >= 99,9 % iguales.
		R.ok_run[c]   = ok ? R.ok_run[c] + 1 : neutra ? R.ok_run[c] : 0;
		RnSombras::g_ok_seguidas[c].store(static_cast<uint32_t>(std::min<uint64_t>(R.ok_run[c], 1u << 20u)), std::memory_order_relaxed);
		if (mala && RnSombras::g_proven[c].exchange(false)) RnSombras::FalloValidada(c); // (sombras22: bloqueada hasta un evento)
		// (12-03) 8 comparaciones seguidas (antes 30); un error en una comparacion de control la devuelve a la emulada.
		// (sombras22) no se vuelve a validar si fallo despues de validada (hasta el proximo evento o, con 3 fallos, nunca)
		if (R.ok_run[c] >= 8 && !RnSombras::g_proven[c].load(std::memory_order_relaxed) && p.ep == RnSombras::EvEpoca() &&
		    !RnSombras::g_bloqueo[c].load(std::memory_order_acquire) && !RnSombras::g_bloqueo_sesion[c].load(std::memory_order_acquire))
			RnSombras::g_proven[c].store(true);
		// (sombras23) Bloqueada por un fallo (no en la partida): vuelve a nativo con 32 buenas seguidas, una sola vez por evento
		// (comparadas sin mostrar: el juego ve el emulador hasta entonces; un solo cambio, no ida y vuelta)
		if (R.ok_run[c] >= 32 && p.ep == RnSombras::EvEpoca() && RnSombras::g_bloqueo[c].load(std::memory_order_acquire) &&
		    !RnSombras::g_bloqueo_sesion[c].load(std::memory_order_acquire) && !RnSombras::g_rev_bloqueo[c].exchange(true)) {
			RnSombras::g_bloqueo[c].store(false, std::memory_order_release);
			RnSombras::g_proven[c].store(true);
			std::printf("[rn-sombras] cascada %u: 32 comparaciones buenas seguidas tras su fallo: vuelve a nativo (una vez por evento; otro "
			            "fallo la deja en el emulador hasta el proximo)\n", c);
			std::fflush(stdout);
		}
		p.busy = false;
	}
	const auto now = std::chrono::steady_clock::now();
	if (now < R.next_report) return;
	R.next_report = now + std::chrono::seconds(10);
	for (uint32_t c = 0; c < 4; ++c) {
		using RnSombras::g_c;
		const auto v = [&](RnSombras::Cuenta k) { return static_cast<unsigned long long>(g_c[c][k].load(std::memory_order_relaxed)); };
		if (v(RnSombras::CInstancias) == 0 && R.compared[c] == 0) continue;
		float err = 0;
		std::memcpy(&err, &R.max_err[c], 4);
		std::printf("[rn-sombras] cascada %u (acumulado): instancias %llu, listas grabadas en el hilo del juego %llu (grabar al "
		            "cerrar %.3f ms de media; el ambito del juego abierto %.3f ms de media; abandonadas por el tope %llu; por partes en ms/instancia: antes de los draws %.3f, mallas %.3f, comandos %.3f)%s, pixel "
		            "central ultima comparacion A %g B %g, draws nativos %llu, omitidos %llu | VERIFICAR comparadas %llu: iguales %.3f %%, nativo mas cerca "
		            "(ERROR) %llu px, emulado mas cerca (cobertura que falta) %llu px, error max %g | validada %s | "
		            "SUSTITUIDAS %llu (tramos asociados %llu, rechazadas aqui %llu -por destino distinto de la capa aprendida %llu-%s%s) | descartadas %llu: sin_malla %llu "
		            "sin_estado_dinamico %llu sin_vulkan %llu sin_camara %llu sin_lista %llu | mallas subidas al anillo %llu "
		            "(%.1f MB) | F2c draws con PS que descarta %llu, omitidos sin textura %llu, sin UV legible %llu, mallas con vertices a cero o invalidos %llu, cerradas en otro hilo %llu, cambios de rasterizado por draw %llu; texturas "
		            "resueltas %llu, no resolubles %llu, cambiadas al ejecutar %llu, pasadas a lectura %llu\n",
		            c, v(RnSombras::CInstancias), v(RnSombras::CGrabadas),
		            v(RnSombras::CInstancias) ? double(v(RnSombras::CGrabNs)) / 1e6 / double(v(RnSombras::CInstancias)) : 0.0,
		            v(RnSombras::CInstancias) ? double(v(RnSombras::CAmbitoNs)) / 1e6 / double(v(RnSombras::CInstancias)) : 0.0,
		            v(RnSombras::CTarde),
		            v(RnSombras::CInstancias) ? double(v(RnSombras::CNsAntes)) / 1e6 / double(v(RnSombras::CInstancias)) : 0.0,
		            v(RnSombras::CInstancias) ? double(v(RnSombras::CNsMallas)) / 1e6 / double(v(RnSombras::CInstancias)) : 0.0,
		            v(RnSombras::CInstancias) ? double(v(RnSombras::CNsGrabar)) / 1e6 / double(v(RnSombras::CInstancias)) : 0.0,
		            RnSombras::g_apagada[c].load(std::memory_order_relaxed) ? " APAGADA (imagen distinta)" : "",
		            double(R.muestra_a[c]), double(R.muestra_b[c]),
		            v(RnSombras::CDraws), v(RnSombras::COmitidos), static_cast<unsigned long long>(R.compared[c]),
		            R.total[c] ? 100.0 * double(R.eq[c]) / double(R.total[c]) : 0.0,
		            static_cast<unsigned long long>(R.nat_near[c]), static_cast<unsigned long long>(R.emu_near[c]), double(err),
		            RnSombras::g_proven[c].load(std::memory_order_relaxed) ? "SI" : "no",
		            static_cast<unsigned long long>(R.sustituidas[c]), v(RnSombras::CTramos),
		            static_cast<unsigned long long>(R.rech[c]), static_cast<unsigned long long>(R.destino_otro[c]),
		            R.why[c] != nullptr ? ", ultimo motivo: " : "",
		            R.why[c] != nullptr ? R.why[c] : "", v(RnSombras::CDescartadas), v(RnSombras::CSinMalla),
		            v(RnSombras::CSinDyn), v(RnSombras::CSinVk), v(RnSombras::CSinCamara), v(RnSombras::CSinLista),
		            v(RnSombras::CSubidas), double(v(RnSombras::CSubidaBytes)) / 1e6, v(RnSombras::CFrag),
		            v(RnSombras::CSinTextura), v(RnSombras::CSinUv), v(RnSombras::CVertCero), v(RnSombras::COtroHilo), v(RnSombras::CRasPorDraw), static_cast<unsigned long long>(R.tex_ok),
		            static_cast<unsigned long long>(R.tex_mal), static_cast<unsigned long long>(R.tex_cambiada),
		            static_cast<unsigned long long>(R.tex_transit));
		{ // (12-07b) una linea corta por cascada: validada si/no y el motivo dominante
			const unsigned long long sm = v(RnSombras::CSinMalla), cob = R.emu_near[c];
			const unsigned long long ne = RnSombras::g_n_emu[c].load(), ns_ = RnSombras::g_n_sus[c].load();
			const double me = ne ? double(RnSombras::g_ns_emu[c].load()) / 1e6 / double(ne) : 0.0;
			const double ms = ns_ ? double(RnSombras::g_ns_sus[c].load()) / 1e6 / double(ns_) : 0.0;
			const char* motivo = "ninguno";
			unsigned long long mx = 0;
			const auto cand = [&](unsigned long long n, const char* m) { if (n > mx) mx = n, motivo = m; };
			cand(R.px_geom[c], "geometria (nativo mas cerca por mas que el sesgo: otra malla/LOD/fundido/cara)");
			cand(R.px_sesgo[c], "sesgo/rasterizado (nativo mas cerca por <= cota de sesgo)");
			cand(cob, "cobertura que falta (draws que la lista no lleva)");
			{ // (sombras26) registros de rasterizado: releidos al cerrar; y con CULPABLE, frente al emulador draw a draw
				const auto u = [](const std::atomic<uint64_t>& a) { return static_cast<unsigned long long>(a.load(std::memory_order_relaxed)); };
				const auto& mp = RnSombras::g_ras_mal_propio[c];
				const auto& mb = RnSombras::g_ras_mal_base[c];
				std::printf("[rn-sombras-ras] cascada %u: cambiados al cerrar (DCB %llu, indirecto %llu) | CULPABLE: draws mirados %llu, pendiente distinta %llu "
				            "(la palabra propia ya vale lo del emulador en %llu) | distintos propios fmt/clamp/escD/offD/escT/offT/modo %llu/%llu/%llu/%llu/%llu/%llu/%llu | "
				            "heredados (base) %llu/%llu/%llu/%llu/%llu/%llu/%llu | POLY_OFFSET en paquetes de DB_ALPHA_TO_MASK (emulador, todas) %llu | "
				            "BASE DE LA DCB (=PRE_DCB): listas %llu, distinta de la publicada fmt/clamp/escD/offD/escT/offT/modo %llu/%llu/%llu/%llu/%llu/%llu/%llu; "
				            "todas: DCB leidas %llu (rotas %llu, %.1f us de media), conocidos %llu/%llu/%llu/%llu/%llu/%llu/%llu | HEREDADO DEL CONTEXTO (=HEREDADO): "
				            "listas %llu, tramos dejados al emulador por base distinta %llu, controles sin comparar %llu, por registro %llu/%llu/%llu/%llu/%llu/%llu/%llu | "
				            "OPCION A: instancias %llu, con otra base que la anterior %llu (por registro %llu/%llu/%llu/%llu/%llu/%llu/%llu) | "
				            "SIN_HUECOS: instancias enteras al emulador por un hueco %llu | ESPERA_MALLA: esperas %llu (%.3f ms en total), huecos evitados %llu, "
				            "siguen hueco %llu, sin presupuesto del fotograma %llu, mayor coste por fotograma %.3f ms | MALLA_SITIO: copiadas en el sitio %llu "
				            "(%.1f KiB, %.3f ms), huecos evitados asi %llu, usadas con su copia GPU en vuelo (recopia en el punto) %llu\n",
				            c, u(RnSombras::g_ras_cerrar[c][0]), u(RnSombras::g_ras_cerrar[c][1]), u(RnSombras::g_ras_vist[c]), u(RnSombras::g_ras_mal_pend[c]),
				            u(RnSombras::g_ras_ahora_emu[c]), u(mp[0]), u(mp[1]), u(mp[2]), u(mp[3]), u(mp[4]), u(mp[5]), u(mp[6]), u(mb[0]), u(mb[1]), u(mb[2]),
				            u(mb[3]), u(mb[4]), u(mb[5]), u(mb[6]), u(g_kyty_pof_tras_alpha), u(RnSombras::g_pre_usadas[c]),
				            u(RnSombras::g_pre_difiere[c][0]), u(RnSombras::g_pre_difiere[c][1]), u(RnSombras::g_pre_difiere[c][2]), u(RnSombras::g_pre_difiere[c][3]),
				            u(RnSombras::g_pre_difiere[c][4]), u(RnSombras::g_pre_difiere[c][5]), u(RnSombras::g_pre_difiere[c][6]), u(RnPreDcb::g_listas),
				            u(RnPreDcb::g_rotas),
				            RnPreDcb::g_listas.load() != 0 ? static_cast<double>(RnPreDcb::g_ciclos.load()) / static_cast<double>(RnPreDcb::g_listas.load()) / 3000.0 : 0.0,
				            u(RnPreDcb::g_conocidos[0]), u(RnPreDcb::g_conocidos[1]), u(RnPreDcb::g_conocidos[2]), u(RnPreDcb::g_conocidos[3]),
				            u(RnPreDcb::g_conocidos[4]), u(RnPreDcb::g_conocidos[5]), u(RnPreDcb::g_conocidos[6]), u(RnSombras::g_her_usadas[c]),
				            u(RnSombras::g_her_rech[c]), u(RnSombras::g_her_neutras[c]), u(RnSombras::g_her_reg_mal[c][0]), u(RnSombras::g_her_reg_mal[c][1]),
				            u(RnSombras::g_her_reg_mal[c][2]), u(RnSombras::g_her_reg_mal[c][3]), u(RnSombras::g_her_reg_mal[c][4]), u(RnSombras::g_her_reg_mal[c][5]),
				            u(RnSombras::g_her_reg_mal[c][6]), u(RnSombras::g_her_inst[c]), u(RnSombras::g_her_cambios[c]),
				            u(RnSombras::g_her_cambios_reg[c][0]), u(RnSombras::g_her_cambios_reg[c][1]), u(RnSombras::g_her_cambios_reg[c][2]),
				            u(RnSombras::g_her_cambios_reg[c][3]), u(RnSombras::g_her_cambios_reg[c][4]), u(RnSombras::g_her_cambios_reg[c][5]),
				            u(RnSombras::g_her_cambios_reg[c][6]), u(RnSombras::g_inst_con_huecos[c]), u(RnSombras::g_esp_n[c]), static_cast<double>(RnSombras::g_esp_ns[c].load()) / 1e6,
				            u(RnSombras::g_esp_ok[c]), u(RnSombras::g_esp_no[c]), u(RnSombras::g_esp_tope[c]), static_cast<double>(RnSombras::g_esp_max_ns[c].load()) / 1e6,
				            u(RnSombras::g_sit_n[c]), static_cast<double>(RnSombras::g_sit_bytes[c].load()) / 1024.0,
				            static_cast<double>(RnSombras::g_sit_ns[c].load()) / 1e6, u(RnSombras::g_sit_ok[c]), u(RnSombras::g_sit4[c]));
			}
			std::printf("[rn-sombras-clip] cascada %u: draws emulados %llu, sin recorte Z %llu, sin recorte %llu, cambios de sesgo entre draws %llu, listas nativas sin recorte Z (=ZCLIP) %llu, draws con el sesgo activado/quitado por su modo (=SESGO_DRAW) %llu, sin valores heredados %llu, POLY_OFFSET propio parcial mezclado (=POF_DRAW) %llu, T# basura rechazados %llu\n", c,
			            static_cast<unsigned long long>(RnSombras::g_diag_draws[c].load()), static_cast<unsigned long long>(RnSombras::g_diag_sin_zclip[c].load()),
			            static_cast<unsigned long long>(RnSombras::g_diag_sin_clip[c].load()), static_cast<unsigned long long>(RnSombras::g_diag_bias_cambios[c].load()), static_cast<unsigned long long>(RnSombras::g_listas_sin_zclip[c].load()),
			            static_cast<unsigned long long>(RnSombras::g_sesgo_modo[c].load()), static_cast<unsigned long long>(RnSombras::g_sesgo_sin_valores[c].load()), static_cast<unsigned long long>(RnSombras::g_pof_parcial[c].load()), static_cast<unsigned long long>(RnSombras::g_tex_rechazadas.load()));
			std::printf("[rn-sombras-estado] cascada %u: validada %s%s | ERROR px: sesgo %llu (en %llu comparaciones), geometria %llu (en %llu) | "
			            "cobertura que falta %llu px | sin_malla %llu | draws sin modo propio %llu, sin sesgo propio %llu (=RAS_DRAW: listas con la base "
			            "heredada %llu, sin ella %llu; base distinta de la del ultimo draw en %llu listas, en el sesgo %llu) | filas de objetos: al cerrar (=RELEER) iguales %llu cambiadas %llu ilegibles/redescrito distinto %llu, con el PS cambiado %llu, t3 cambiado %llu; al ejecutar el "
			            "emulador iguales %llu cambiadas %llu ilegibles %llu | clears HTILE hechos en nativo (=CLEAR) %llu (TouchMeta fallido %llu) | HILO DE RENDER por tramo: emulado %.3f ms (%llu), "
			            "sustituido %.3f ms (%llu), ahorro %.3f ms/tramo | control 1 de cada %u | motivo dominante: %s\n",
			            c, RnSombras::g_proven[c].load(std::memory_order_relaxed) ? "SI" : "no",
			            RnSombras::g_apagada[c].load(std::memory_order_relaxed) ? " (APAGADA)" : "",
			            static_cast<unsigned long long>(R.px_sesgo[c]), static_cast<unsigned long long>(R.cmp_sesgo[c]),
			            static_cast<unsigned long long>(R.px_geom[c]), static_cast<unsigned long long>(R.cmp_geom[c]), cob, sm,
			            v(RnSombras::CRasSinModo), v(RnSombras::CRasSinSesgo),
			            static_cast<unsigned long long>(RnSombras::g_ras_heredado.load()), static_cast<unsigned long long>(RnSombras::g_ras_heredado_no.load()),
			            static_cast<unsigned long long>(RnSombras::g_base_distinta[c].load()), static_cast<unsigned long long>(RnSombras::g_base_sesgo_distinto[c].load()),
			            static_cast<unsigned long long>(RnSombras::g_releer[c][0].load()), static_cast<unsigned long long>(RnSombras::g_releer[c][1].load()),
			            static_cast<unsigned long long>(RnSombras::g_releer[c][2].load()), static_cast<unsigned long long>(RnSombras::g_releer_frag[c].load()), static_cast<unsigned long long>(RnSombras::g_releer_t3[c].load()),
			            static_cast<unsigned long long>(RnSombras::g_filas_cmp[c][0].load()),
			            static_cast<unsigned long long>(RnSombras::g_filas_cmp[c][1].load()), static_cast<unsigned long long>(RnSombras::g_filas_cmp[c][2].load()),
			            static_cast<unsigned long long>(R.clears[c]), static_cast<unsigned long long>(R.clear_fallos[c]), me, ne, ms, ns_, me - ms,
			            RnSombras::g_ok_seguidas[c].load() >= 64u ? 128u : 16u, motivo);
		}
	}
	std::fflush(stdout);
}
} // namespace

// (F2c) Resuelve las texturas pedidas (RnSombras::g_tex, estado 1) y, con `usadas`, comprueba que las de esa lista dan la
// misma vista y muestreador que se grabaron y las pasa a lectura (Transit) en el primario, antes del secundario. Como
// DsNatAlfaProbe (ALFA-a): ResolveTexture + FindTexture + SamplerCache, con los cerrojos de un draw.
bool RenderExecutor::RnSombrasTexturas(CommandBuffer& buffer, const uint64_t* usadas) {
	auto& R = g_rns;
	m_context.GetCommandScheduler().PopPendingOperations();
	Envio1::NoteDispatch();
	std::optional<Envio1::Scope> envio1_lock(std::in_place, Envio1::Lock);
	RenderLockGuard              lock(m_context.GetMutex());
	envio1_lock.reset();
	buffer.EndRendering();
	buffer.InvalidateGraphicsState();
	auto&                               cache = m_context.GetTextureCache();
	ShaderRecompiler::IR::ImageResource res {};
	res.resource_class = ShaderRecompiler::IR::ImageResourceClass::Sampled;
	res.numeric_class  = Prospero::TextureNumericClass::Float;
	res.dimension      = ShaderRecompiler::Decoder::ImageDimension::Dim2D;
	res.read           = true;
	res.source         = 0xA1FA0001u; // (clave propia en la cache de ResolveTexture)
	const auto resolver = [&](const RnSombras::Tex& e, uint64_t& vista, uint64_t& mu, ImageSubresourceRange* range,
	                          ImageId* id) -> bool {
		ShaderTextureResource t {};
		std::memcpy(t.fields, e.t, sizeof(t.fields));
		if (t.IsNull()) return false;
		const bool d3 = e.dim == 3; // (sombras16: las texturas 3D de los VS2, como las resuelve el emulador para su draw)
		res.dimension = d3 ? ShaderRecompiler::Decoder::ImageDimension::Dim3D : ShaderRecompiler::Decoder::ImageDimension::Dim2D;
		// (12-07 cuelgue Boss Rush, build bb7dfec: 'unknown format: fmt = 0' en TextureGetSurfaceFormatInfo desde aqui)
		// El T# de la tabla lo copio un hilo del juego y puede ser de un objeto ya liberado o leido a medias: si su
		// formato no existe, no se resuelve (la lista vuelve al emulador) en vez de cerrar el juego.
		if (!RnSombras::TexSana(e.t, e.dim) || ((e.s[0] >> 9u) & 7u) > 4u || !TextureFormatSupported(t.Format())) return false; // (TexSana: tipo, canales, niveles, tamano)
		{ // (12-07) lo mismo que TextureCalcUploadLayout exige para no hacer EXIT (formato y teselado del T#)
			const auto tm = t.TileMode();
			if (tm == Prospero::TileMode::kDepth) return false;
			if (tm == Prospero::TileMode::kLinear) {
				TileTextureElementLayout el {};
				if (!TileGetTextureElementLayout(t.Format(), el)) return false;
			} else {
				TileSurfaceDescription dsc {};
				dsc.format = t.Format(), dsc.tile_mode = tm, dsc.dimension = d3 ? TileSurfaceDimension::Dim3D : TileSurfaceDimension::Dim2D;
				dsc.width = t.Width5() + 1u, dsc.height = t.Height5() + 1u, dsc.levels = t.LastLevel() + 1u, dsc.layers = 1;
				if (d3) dsc.depth = t.Depth() + 1u;
				TileSurfaceLayout lay {};
				if (!TileGetTiledTextureLayout(dsc, lay)) return false;
			}
		}
		ShaderRecompiler::IR::DescriptorValue v {};
		for (uint32_t j = 0; j < 8; ++j) v.dwords[j] = e.t[j];
		v.dword_count = 8;
		TextureBinding b = ResolveTexture(res, v);
		if (!b.image_id || b.desc.info.data.Empty() || b.desc.info.data.address != t.Base40()) return false;
		if (cache.GetImage(b.image_id).info.IsDepth()) return false; // (una de profundidad necesitaria otro layout)
		const vk::ImageView view = cache.FindTexture(b.image_id, b.desc);
		if (!view) return false;
		ShaderSamplerResource smp {};
		std::memcpy(smp.fields, e.s, sizeof(smp.fields));
		smp.fields[0] &= ~(0x7u << 12u); // (sin comparacion de profundidad, como NativeSampler)
		const vk::Sampler sampler = m_context.GetSamplerCache().GetSampler(smp);
		if (!sampler) return false;
		vista = reinterpret_cast<uint64_t>(static_cast<VkImageView>(view));
		mu    = reinterpret_cast<uint64_t>(static_cast<VkSampler>(sampler));
		if (range != nullptr) {
			const auto& vi = b.desc.view_info;
			*range         = ImageSubresourceRange {vi.base_level, vi.level_count, vi.base_layer, vi.layer_count};
		}
		if (id != nullptr) *id = b.image_id;
		return true;
	};
	if (RnSombras::g_tex_pedidas.exchange(0, std::memory_order_acq_rel) != 0) {
		for (auto& e: RnSombras::g_tex) {
			if (e.clave.load(std::memory_order_acquire) < 2 || e.estado.load(std::memory_order_acquire) != 1) continue;
			uint64_t vista = 0, mu = 0;
			const bool ok = resolver(e, vista, mu, nullptr, nullptr);
			e.vista.store(vista, std::memory_order_relaxed);
			e.muestreador.store(mu, std::memory_order_relaxed);
			e.estado.store(ok ? 2u : 3u, std::memory_order_release);
			++(ok ? R.tex_ok : R.tex_mal);
		}
	}
	if (usadas == nullptr) return true;
	for (uint32_t i = 0; i < RnSombras::TexN; ++i) {
		if ((i & 63u) == 0 && usadas[i >> 6u] == 0) {
			i += 63u;
			continue;
		}
		if ((usadas[i >> 6u] >> (i & 63u) & 1u) == 0) continue;
		auto& e = RnSombras::g_tex[i];
		if (e.estado.load(std::memory_order_acquire) != 2) return false;
		uint64_t              vista = 0, mu = 0;
		ImageSubresourceRange range {};
		ImageId               id {};
		if (!resolver(e, vista, mu, &range, &id)) {
			e.estado.store(3, std::memory_order_release);
			++R.tex_mal;
			return false;
		}
		if (vista != e.vista.load(std::memory_order_relaxed) || mu != e.muestreador.load(std::memory_order_relaxed)) {
			// (la imagen se rehizo o la cache eligio otra vista: la lista grabada ya no vale; la nueva queda para las siguientes)
			e.vista.store(vista, std::memory_order_relaxed);
			e.muestreador.store(mu, std::memory_order_release);
			++R.tex_cambiada;
			return false;
		}
		cache.GetImage(id).Transit(vk::ImageLayout::eShaderReadOnlyOptimal, vk::AccessFlagBits2::eShaderRead, range,
		                           buffer.Handle());
		++R.tex_transit;
	}
	return true;
}

// Antes de ejecutar la lista del punto / tramo de `packet`. false: no se puede ahora (la lista se descarta y el PM4 se
// traduce como siempre).
bool RenderExecutor::RnSombrasAntes(CommandBuffer& buffer, const uint32_t* packet) {
	uint32_t c = 0, tipo = 0, draws = 0, ep = 0;
	uint64_t tex[RnSombras::TexW] {};
	uint64_t cam_src = 0;
	uint8_t* cam_cpu = nullptr;
	if (!RnSombras::Mirar(packet, false, &c, &tipo, &draws, tex, nullptr, &ep, &cam_src, &cam_cpu)) return true; // (no es nuestro: otro pase)
	auto& R = g_rns;
	c &= 3u;
	RnsEvento();
	{ // (12-07i) medida del ahorro: el tramo emulado va de despues del inicio a antes del fin; el sustituido, de antes a despues
		const uint64_t ahora = static_cast<uint64_t>(std::chrono::steady_clock::now().time_since_epoch().count());
		if (tipo == RnSombras::TFin && R.t_ini[c] != 0) {
			RnSombras::g_ns_emu[c].fetch_add(ahora - R.t_ini[c], std::memory_order_relaxed);
			RnSombras::g_n_emu[c].fetch_add(1, std::memory_order_relaxed);
			RnSombras::g_draws_emu[c].fetch_add(draws, std::memory_order_relaxed);
			R.t_ini[c] = 0;
		}
		if (tipo == RnSombras::TSustituir) R.t_sus[c] = ahora;
	}
	const auto no = [&](const char* why) {
		uint32_t cc = 0, tt = 0, dd = 0;
		(void)RnSombras::Mirar(packet, true, &cc, &tt, &dd);
		++R.rech[c];
		R.why[c] = why;
		return false;
	};
	// (sombras-ajustes) RED DE SEGURIDAD: una lista grabada antes de un evento (mundo, resolucion/reescalado, ajustes, mapa
	// rehecho) no se usa: su destino, sus mallas, texturas o estado pueden ser los de antes. Este tramo lo dibuja el emulador.
	if (ep != RnSombras::EvEpoca()) {
		RnSombras::g_ev_viejas.fetch_add(1, std::memory_order_relaxed);
		if (tipo == RnSombras::TFin) R.t_ini[c] = 0;
		return no("lista de antes de un evento (mundo / resolucion / ajustes)");
	}
	// (sombras28) El rasterizado que la cascada HEREDA es el contexto del CP en su punto (lo que la GPU usaria para los draws
	// que no ponen su sesgo / modo): se publica como base de las listas siguientes, y una lista solo se ejecuta si la base
	// con que se grabo es la del contexto de ahora en los registros que sus draws heredan. Si no (el jugador cambio algo, otra
	// zona...), esa instancia la dibuja el emulador -mismo resultado, sin fallo ni bloqueo- y la siguiente ya lleva la base
	// nueva. Ni una lista dibuja con otro sesgo que el de la GPU, ni la cascada cae al emulador por ello.
	if (RnSombras::HeredadoOn()) {
		const auto& rg = buffer.GetRegisters();
		const auto& mc = rg.GetModeControl();
		const auto& po = rg.GetPolyOffset();
		const uint32_t cur[7] {static_cast<uint32_t>(static_cast<uint8_t>(po.neg_num_db_bits)) | (po.db_is_float_fmt ? 1u << 8u : 0u),
		                       std::bit_cast<uint32_t>(po.clamp), std::bit_cast<uint32_t>(po.front_scale), std::bit_cast<uint32_t>(po.front_offset),
		                       std::bit_cast<uint32_t>(po.back_scale), std::bit_cast<uint32_t>(po.back_offset),
		                       (mc.cull_front ? 1u : 0u) | (mc.cull_back ? 2u : 0u) | (mc.face ? 4u : 0u) | (mc.poly_offset_front_enable ? 1u << 11u : 0u) |
		                           (mc.poly_offset_back_enable ? 1u << 12u : 0u)};
		const auto publica = [&] { // (solo en el PRIMER punto de la instancia: en un tramo posterior el contexto ya lleva lo del ambito)
			for (uint32_t i = 0; i < 7; ++i) RnSombras::g_her[c][i].store(cur[i], std::memory_order_relaxed);
			RnSombras::g_her_ok[c].store(1u, std::memory_order_release);
			for (uint32_t i = 0; i < 7; ++i) R.her_ini[c][i] = cur[i];
			R.her_ini_ok[c] = true;
		};
		if (tipo == RnSombras::TInicio) {
			// (sombras29, opcion A) cuantas instancias traen otra base que la anterior, por registro
			RnSombras::g_her_inst[c].fetch_add(1, std::memory_order_relaxed);
			if (RnSombras::g_her_ok[c].load(std::memory_order_relaxed) != 0) {
				bool cambio = false;
				for (uint32_t i = 0; i < 7; ++i)
					if (((RnSombras::g_her[c][i].load(std::memory_order_relaxed) ^ cur[i]) & RnSombras::RasMascara(i)) != 0) {
						RnSombras::g_her_cambios_reg[c][i].fetch_add(1, std::memory_order_relaxed);
						cambio = true;
					}
				if (cambio) RnSombras::g_her_cambios[c].fetch_add(1, std::memory_order_relaxed);
			}
			// (sombras29, opcion B, KYTY_RN_SOMBRAS_CULPABLE=1) quien puso cada registro heredado: primeras 4 instancias por
			// cascada y luego 1 de cada 500, y siempre que la base cambia
			static const bool culp = [] { const char* v = std::getenv("KYTY_RN_SOMBRAS_CULPABLE"); return v != nullptr && v[0] == '1'; }();
			static uint64_t   vistas[4] {};
			bool cambia = RnSombras::g_her_ok[c].load(std::memory_order_relaxed) == 0;
			for (uint32_t i = 0; i < 7 && !cambia; ++i)
				cambia = ((RnSombras::g_her[c][i].load(std::memory_order_relaxed) ^ cur[i]) & RnSombras::RasMascara(i)) != 0;
			const uint64_t n = vistas[c]++;
			static uint32_t por_cambio[4] {};
			if (culp && (n < 4 || n % 500 == 0 || (cambia && por_cambio[c]++ < 40))) {
				static const char* nombre[7] {"fmt", "clamp", "escD", "offD", "escT", "offT", "modo"};
				std::string t;
				char        b[160];
				for (uint32_t i = 0; i < 7; ++i) {
					const uint64_t k = g_kyty_ras_quien[i][1].load(std::memory_order_relaxed);
					std::snprintf(b, sizeof(b), " | %s %08x <- %s 0x%llx (valor %08llx)", nombre[i], cur[i],
					              (k & 0xff) == 1 ? "SET_CONTEXT_REG en" : (k & 0xff) == 2 ? "bloque INDIRECT" : (k & 0xff) == 3 ? "R_CONTEXT_STATE (Clear 0 / Pop 2 / PushClear 3) op" : "nadie (defecto/otro camino)",
					              static_cast<unsigned long long>(g_kyty_ras_quien[i][0].load(std::memory_order_relaxed)),
					              static_cast<unsigned long long>(g_kyty_ras_quien[i][2].load(std::memory_order_relaxed)));
					t += b;
				}
				std::printf("[rn-sombras-quien] cascada %u instancia %llu%s punto %p%s\n", c, static_cast<unsigned long long>(n),
				            cambia ? " (BASE CAMBIA)" : "", static_cast<const void*>(packet), t.c_str());
				std::fflush(stdout);
			}
			publica();
		}
		if ((tipo == RnSombras::TSustituir || tipo == RnSombras::TFin) && draws != 0) {
			uint32_t   v[7] {}, usa = 0;
			bool       primero = false;
			const bool hay     = RnSombras::TomarBase(c, packet, v, usa, primero);
			if (tipo == RnSombras::TSustituir && primero) publica();
			const uint32_t* ref = tipo == RnSombras::TSustituir ? cur : R.her_ini_ok[c] ? R.her_ini[c] : nullptr;
			if (tipo == RnSombras::TFin) R.her_ini_ok[c] = false;
			if (hay && ref != nullptr) {
				uint32_t mal = 0;
				for (uint32_t i = 0; i < 7; ++i)
					if ((usa >> i & 1u) != 0 && ((v[i] ^ ref[i]) & RnSombras::RasMascara(i)) != 0) mal |= 1u << i;
				if (mal != 0) {
					for (uint32_t i = 0; i < 7; ++i)
						if ((mal >> i & 1u) != 0) RnSombras::g_her_reg_mal[c][i].fetch_add(1, std::memory_order_relaxed);
					if (tipo == RnSombras::TSustituir) {
						RnSombras::g_her_rech[c].fetch_add(1, std::memory_order_relaxed);
						return no("rasterizado heredado distinto del de la lista (esta instancia la dibuja el emulador)");
					}
					RnSombras::g_her_neutras[c].fetch_add(1, std::memory_order_relaxed);
					R.t_ini[c] = 0;
					return no("rasterizado heredado distinto del de la lista (control sin comparar)");
				}
			}
		}
	}
	// (sombras25, log 20261209-020304-526: "camara al ejecutar: distinta de la de cerrar 0 de 46287") La relectura de la camara
	// de sombras24 no cambio nada nunca: descartada (la camara de cerrar es la que ve el emulador) y quitado su coste.
	(void)cam_src, (void)cam_cpu;
	// (F2c) Texturas: las pedidas por el hilo del juego se resuelven aqui (en cualquier punto); las que usa ESTA lista se
	// vuelven a resolver (la vista tiene que ser la grabada) y pasan a lectura antes de ejecutarla.
	const bool usa_tex = draws != 0 && tipo != RnSombras::TInicio && std::any_of(tex, tex + RnSombras::TexW, [](uint64_t w) { return w != 0; });
	if (usa_tex || RnSombras::g_tex_pedidas.load(std::memory_order_acquire) != 0) {
		if (buffer.IsInvalid() || Role() != 0 || Spec::Current() != nullptr || FrameCapture::Active() ||
		    SkipShader::g_any.load(std::memory_order_relaxed)) {
			if (usa_tex) return no("texturas: no se pueden resolver ahora (especulacion, captura o buffer)");
		} else if (!RnSombrasTexturas(buffer, usa_tex ? tex : nullptr)) {
			return no("una textura de la lista cambio o ya no se puede resolver");
		}
	}
	// (sombras33) Una lista con mallas cuya copia GPU->GPU aun no se hizo (aceptadas en estado 4) SOLO va si se recopian
	// aqui; si este punto no puede copiar (especulacion, captura, buffer), la dibuja el emulador (nunca vertices sin escribir).
	if (draws != 0 && (tipo == RnSombras::TFin || tipo == RnSombras::TSustituir) &&
	    (buffer.IsInvalid() || Role() != 0 || Spec::Current() != nullptr || FrameCapture::Active())) {
		for (const auto& m: RnSombras::RfTomar(packet))
			if (m.entrada != RnSombras::ArgsEntrada && RnSombras::MallaEnVuelo(m.entrada)) return no("malla con su copia GPU aun en vuelo y este punto no puede copiar");
	}
	// (12-07h, MALLAS_GPU=2) Antes de la lista que dibuja (fin en VERIFICAR, tramo en SUSTITUIR): las mallas que la GPU
	// reescribe cada fotograma, copiadas otra vez desde la cache de buferes (los datos de ESTE fotograma).
	// (12-08 sombras-ind) y los args de los DRAW_INDEX_INDIRECT de la lista (entrada ArgsEntrada), al anillo de args.
	if ((RnSombras::MallasGpuRefresco() || RnSombras::IndOn()) && draws != 0 && (tipo == RnSombras::TFin || tipo == RnSombras::TSustituir) && !buffer.IsInvalid() &&
	    Role() == 0 && Spec::Current() == nullptr && !FrameCapture::Active()) {
		const std::vector<RnSombras::MallaGpu> v = RnSombras::RfTomar(packet); // (12-07k: el de ESTA lista)
		const auto dst = reinterpret_cast<VkBuffer>(RnSombras::g_vk.mallas_buf.load(std::memory_order_acquire));
		if (!v.empty() && dst != VK_NULL_HANDLE) {
			m_context.GetCommandScheduler().PopPendingOperations();
			Envio1::NoteDispatch();
			std::optional<Envio1::Scope> envio1_lock(std::in_place, Envio1::Lock);
			RenderLockGuard              lock(m_context.GetMutex());
			envio1_lock.reset();
			buffer.EndRendering();
			const vk::CommandBuffer command = buffer.Handle();
			vk::MemoryBarrier2 antes {};
			antes.srcStageMask  = vk::PipelineStageFlagBits2::eAllCommands;
			antes.srcAccessMask = vk::AccessFlagBits2::eMemoryWrite | vk::AccessFlagBits2::eMemoryRead;
			antes.dstStageMask  = vk::PipelineStageFlagBits2::eTransfer;
			antes.dstAccessMask = vk::AccessFlagBits2::eTransferRead | vk::AccessFlagBits2::eTransferWrite;
			vk::DependencyInfo dep {};
			dep.memoryBarrierCount = 1;
			dep.pMemoryBarriers    = &antes;
			command.pipelineBarrier2(dep);
			auto& buffers = m_context.GetBufferCache();
			for (const auto& m: v) {
				const auto [b, o] = buffers.ObtainBuffer(m.va, m.bytes, false);
				if (b == nullptr || !b->Handle()) continue;
				const vk::BufferCopy region {o, m.dst, m.bytes};
				command.copyBuffer(b->Handle(), vk::Buffer(dst), 1, &region);
				if (m.entrada == RnSombras::ArgsEntrada) RnSombras::g_args_copias.fetch_add(1, std::memory_order_relaxed);
				else RnSombras::g_rf_copias.fetch_add(1, std::memory_order_relaxed);
			}
			vk::MemoryBarrier2 despues {};
			despues.srcStageMask  = vk::PipelineStageFlagBits2::eTransfer;
			despues.srcAccessMask = vk::AccessFlagBits2::eTransferWrite;
			despues.dstStageMask  = vk::PipelineStageFlagBits2::eAllCommands;
			despues.dstAccessMask = vk::AccessFlagBits2::eMemoryRead | vk::AccessFlagBits2::eVertexAttributeRead | vk::AccessFlagBits2::eIndirectCommandRead;
			dep.pMemoryBarriers   = &despues;
			command.pipelineBarrier2(dep);
		}
	}
	const auto& regs = buffer.GetRegisters();
	if (tipo == RnSombras::TFin) {
		// (la imagen de la cascada: la del ultimo draw de profundidad, si es la de los registros)
		const uint64_t z = regs.GetDepthRenderTarget().z_write_base_addr;
		if (m_ds_last_depth_id && m_ds_last_depth_addr == z) {
			if (R.addr[c] != 0 && z != 0 && z != R.addr[c]) { // (sombras-ajustes) el juego rehizo su mapa (otra memoria)
				const uint32_t e0 = RnSombras::EvEpoca();
				RnSombras::Evento(RnSombras::EvImagen, "otra direccion del mapa de sombras en el punto de fin");
				if (RnSombras::EvEpoca() != e0) {
					RnsEvento();
					return no("el mapa de sombras del juego cambio de sitio (evento)");
				}
			}
			R.img[c]   = m_ds_last_depth_id;
			R.addr[c]  = z;
			R.layer[c] = regs.GetDepthDepthView().slice_start;
		}
		const auto& mc = regs.GetModeControl();
		const uint32_t cull = (mc.cull_front ? uint32_t {VK_CULL_MODE_FRONT_BIT} : 0u) | (mc.cull_back ? uint32_t {VK_CULL_MODE_BACK_BIT} : 0u);
		const uint32_t face = mc.face ? uint32_t {VK_FRONT_FACE_CLOCKWISE} : uint32_t {VK_FRONT_FACE_COUNTER_CLOCKWISE};
		RnSombras::g_cara[c].store(cull | face << 8u | 1u << 16u, std::memory_order_relaxed);
		RnSombras::g_dyn_target.store(0xFFu, std::memory_order_relaxed);
		if (draws == 0) { // (lista vacia: solo aprender; A[c] queda como esta)
			R.begun[c] = false;
			return true;
		}
		if (!R.begun[c]) return no("sin punto de inicio en esta instancia");
		return true;
	}
	if (tipo == RnSombras::TSustituir) {
		if (buffer.IsInvalid() || Role() != 0 || Spec::Current() != nullptr || FrameCapture::Active() ||
		    SkipShader::g_any.load(std::memory_order_relaxed))
			return no("no se puede ahora (especulacion, captura o buffer)");
		// (sombras19, log 20261208-211203-913: errores en las sombras tras "resolucion 3D: 1920x1080 -> 1280x720 (el juego
		// rehace sus render targets)") El tramo se dibujaba en la imagen APRENDIDA (R.img / R.addr / R.layer, del ultimo punto
		// de fin) sin mirar si el draw del juego escribe ahi: con los render targets rehechos la capa de la cascada puede estar
		// en otro sitio; la lista dibujaba en la vieja y el emulador se saltaba el tramo -> la capa de verdad sin esos draws.
		// Ahora el destino del juego en este punto (DB_Z_WRITE_BASE + capa) tiene que ser el aprendido; si no, la cascada
		// vuelve a aprender su imagen (punto de fin con comparacion) y este tramo lo dibuja el emulador.
		// (sombras-ajustes) [Ghidra FUN_00917c30: el cambio de 3D/reescalado rehace kRTT_CascadedShadow] y si la DIRECCION
		// cambio, evento EvImagen: todo a "sin validar", epoca nueva (rn-sombras.cpp Evento). Con KYTY_RN_SOMBRAS_TRAMOS=0 el
		// tramo empieza en la apertura del ambito, antes de que el juego ponga su destino: ahi no se puede mirar.
		{
			static const bool tramos = [] { const char* v = std::getenv("KYTY_RN_SOMBRAS_TRAMOS"); return v == nullptr || v[0] != '0'; }();
			const uint64_t z  = regs.GetDepthRenderTarget().z_write_base_addr;
			const uint32_t sl = regs.GetDepthDepthView().slice_start;
			if (tramos && (z != R.addr[c] || sl != R.layer[c])) {
				RnSombras::g_ev_destino_mal.fetch_add(1, std::memory_order_relaxed);
				RnSombras::g_emu_view[c].store(0, std::memory_order_release);
				++R.destino_otro[c];
				if (z != 0 && R.addr[c] != 0 && z != R.addr[c]) {
					RnSombras::Evento(RnSombras::EvImagen, "otra direccion del mapa de sombras en el DCB del tramo");
					RnsEvento();
				}
				R.img[c] = {};
				return no("el destino del juego no es la capa aprendida (render targets rehechos): se vuelve a aprender");
			}
		}
		auto&    cache = m_context.GetTextureCache();
		uint64_t meta_address = 0;
		bool     meta_htile   = false, stencil_c = false;
		{
			std::scoped_lock meta_lock {cache.DsNatLock()};
			if (const auto* im = cache.TryGetImage(R.img[c]); im != nullptr) {
				meta_htile   = im->info.metadata.kind == ImageMetadataKind::Htile;
				meta_address = im->info.metadata.range.address;
				stencil_c    = im->info.metadata.stencil_compressed;
			}
		}
		uint32_t fill = 0;
		bool     known = false;
		// (12-07h, KYTY_RN_SOMBRAS_CLEAR=1, APAGADO) Log 20261207-070348-399: muchos tramos rechazados por un clear HTILE
		// pendiente. Con =1 el clear se hace aqui, como el render pass del emulador (renderDraw.cpp / DsNatClearQuery:
		// valor uniforme del relleno o DB_DEPTH_CLEAR), con vkCmdClearDepthStencilImage sobre la capa antes de la lista, y
		// en RnSombrasDespues la cache lo da por consumido (TouchMeta(.., false), como tras el del emulador).
		static const bool clear_on = [] { const char* v = std::getenv("KYTY_RN_SOMBRAS_CLEAR"); return v != nullptr && v[0] == '1'; }();
		bool  clear_nat = false;
		float clear_val = 0.0f;
		R.clear_pend[c] = false;
		if (meta_htile && cache.IsMetaCleared(meta_address, R.layer[c], &fill, &known)) {
			if (!clear_on) return no("clear HTILE pendiente en la capa (lo aplica el draw del juego)");
			const bool uniforme = known && !htile_fill_clears_depth(fill) && htile_fill_depth_uniform(fill, stencil_c);
			if (!(!known || htile_fill_clears_depth(fill) || uniforme)) return no("clear HTILE pendiente no uniforme");
			clear_nat = true;
			clear_val = uniforme ? htile_fill_depth_value(fill, stencil_c) : buffer.GetRegisters().GetDepthClearValue();
		}
		m_context.GetCommandScheduler().PopPendingOperations();
		Envio1::NoteDispatch();
		std::optional<Envio1::Scope> envio1_lock(std::in_place, Envio1::Lock);
		RenderLockGuard              lock(m_context.GetMutex());
		envio1_lock.reset();
		std::scoped_lock cache_lock {cache.DsNatLock()};
		auto*            image = cache.TryGetImage(R.img[c]);
		if (image == nullptr || image->backing.image == nullptr || image->backing.sparse != nullptr ||
		    !image->Overlaps(R.addr[c], 1) || R.layer[c] >= image->backing.layers)
		{
			RnSombras::g_emu_view[c].store(0, std::memory_order_release); // (12-08b: que la proxima instancia la aprenda)
			return no("la imagen de la cascada ya no esta");
		}
		if (image->backing.extent.width != R.extent.width || image->backing.extent.height != R.extent.height) {
			// (sombras-ajustes) las listas dibujan con renderArea / viewport del tamano de RnsInit: otro tamano no se toca
			RnSombras::g_ev_tamano_mal.fetch_add(1, std::memory_order_relaxed);
			RnSombras::g_emu_view[c].store(0, std::memory_order_release);
			return no("el mapa de sombras tiene otro tamano que el de las listas");
		}
		ImageViewInfo vi {};
		vi.format      = image->backing.format;
		vi.type        = vk::ImageViewType::e2D;
		vi.aspect      = vk::ImageAspectFlagBits::eDepth;
		vi.base_layer  = R.layer[c];
		vi.layer_count = 1;
		vi.usage       = vk::ImageUsageFlagBits::eDepthStencilAttachment;
		const vk::ImageView view = image->FindView(vi);
		if (!view || reinterpret_cast<uint64_t>(static_cast<VkImageView>(view)) != RnSombras::g_emu_view[c].load(std::memory_order_relaxed))
		{
			RnSombras::g_emu_view[c].store(0, std::memory_order_release); // (12-08b: que la proxima instancia la aprenda)
			return no("la vista de la capa no es la grabada");
		}
		buffer.EndRendering();
		buffer.InvalidateGraphicsState();
		ImageSubresourceRange range {};
		range.base_level  = 0;
		range.level_count = 1;
		range.base_layer  = R.layer[c];
		range.layer_count = 1;
		if (clear_nat) {
			if (image->backing.format != vk::Format::eD32Sfloat) return no("clear HTILE pendiente (formato no D32)");
			image->Transit(vk::ImageLayout::eTransferDstOptimal, vk::AccessFlagBits2::eTransferWrite, range, buffer.Handle());
			vk::ImageSubresourceRange vr {vk::ImageAspectFlagBits::eDepth, 0, 1, R.layer[c], 1};
			const vk::ClearDepthStencilValue cv {clear_val, 0};
			buffer.Handle().clearDepthStencilImage(image->backing.image, vk::ImageLayout::eTransferDstOptimal, &cv, 1, &vr);
			R.clear_pend[c] = true;
			R.clear_meta[c] = meta_address;
			++R.clears[c];
		}
		image->Transit(vk::ImageLayout::eDepthAttachmentOptimal,
		               vk::AccessFlagBits2::eDepthStencilAttachmentRead | vk::AccessFlagBits2::eDepthStencilAttachmentWrite, range,
		               buffer.Handle());
		return true;
	}
	return true; // (inicio: la lista es vacia; el trabajo va en RnSombrasDespues)
}

// Despues de ejecutar la lista del punto / tramo de `packet` (en su sitio del DCB).
void RenderExecutor::RnSombrasDespues(CommandBuffer& buffer, const uint32_t* packet) {
	uint32_t c = 0, tipo = 0, draws = 0, vs2 = 0, ep = 0;
	if (!RnSombras::Mirar(packet, true, &c, &tipo, &draws, nullptr, &vs2, &ep)) return;
	auto& R = g_rns;
	c &= 3u;
	RnsPoll(m_context.GetCommandScheduler(), m_context.GetGraphics()); // (y RnsEvento)
	if (tipo == RnSombras::TSustituir && R.t_sus[c] != 0) {
		const uint64_t ahora = static_cast<uint64_t>(std::chrono::steady_clock::now().time_since_epoch().count());
		RnSombras::g_ns_sus[c].fetch_add(ahora - R.t_sus[c], std::memory_order_relaxed);
		RnSombras::g_n_sus[c].fetch_add(1, std::memory_order_relaxed);
		R.t_sus[c] = 0;
	}
	if (tipo == RnSombras::TInicio) R.t_ini[c] = static_cast<uint64_t>(std::chrono::steady_clock::now().time_since_epoch().count());
	// (12-08c) Tambien tras un tramo SUSTITUIDO: antes solo en los puntos de control/aprender, y en =2 sin control no habia
	// ninguno -> la cola de copias de mallas no se vaciaba nunca (log 20261208-062049-166: pedidas 287, copiadas 3).
	if (RnSombras::MallasGpuOn() && !buffer.IsInvalid()) { // (12-07c) copias GPU->GPU de mallas pedidas por rn-mallas (con el candado de render)
		bool hay = false;
		{
			std::lock_guard lk(RnSombras::g_mg_mx);
			hay = !RnSombras::g_mg_cola.empty();
		}
		if (hay) {
			m_context.GetCommandScheduler().PopPendingOperations();
			Envio1::NoteDispatch();
			std::optional<Envio1::Scope> envio1_lock(std::in_place, Envio1::Lock);
			RenderLockGuard              lock(m_context.GetMutex());
			envio1_lock.reset();
			buffer.EndRendering();
			RnsMallasGpu(m_context.GetBufferCache(), buffer.Handle(), m_context.GetCommandScheduler().CurrentTick());
		}
	}
	// (sombras27) En una instancia SUSTITUIDA el emulador no hace los draws del tramo: el "primer draw" que publicaria la base
	// heredada (renderDraw, PublicarDynPrimero) seria uno de DESPUES del tramo -la cola del ambito u otro pase, con
	// g_dyn_target aun en esta cascada- y ensuciaba la base de las siguientes listas (una cascada validada empezaba a fallar
	// sus controles: c1 en el log 20261209-030929-226). Se queda la base de la ultima instancia que el emulador si dibujo.
	if (tipo == RnSombras::TSustituir) RnSombras::g_dyn_ord[c].store(1, std::memory_order_relaxed);
	// (sombras-ajustes) Un evento entre el antes y el despues de este punto: ni preparar A, ni comparar, ni aprender la vista
	// (lo de un tramo ya ejecutado si se cuenta: se dibujo con lo validado en su momento y comprobado en el antes).
	if (tipo != RnSombras::TSustituir && ep != RnSombras::EvEpoca()) {
		R.begun[c] = false;
		return;
	}
	if (tipo == RnSombras::TSustituir) {
		if (R.clear_pend[c]) { // (12-07h) el clear ya esta hecho en la capa: la cache deja de tenerlo pendiente
			R.clear_pend[c] = false;
			if (!m_context.GetTextureCache().TouchMeta(R.clear_meta[c], R.layer[c], false)) ++R.clear_fallos[c];
		}
		++R.sustituidas[c];
		R.draws[c] += draws;
		SombrasCascadas::NotaNativo(c, draws); // (12-08b: [sombras-cascadas] draws nativos por cascada)
		return; // (la imagen queda en DepthAttachment con su seguimiento del emulador: el siguiente uso hace su Transit)
	}
	if (buffer.IsInvalid() || Role() != 0 || Spec::Current() != nullptr || FrameCapture::Active() ||
	    SkipShader::g_any.load(std::memory_order_relaxed)) {
		R.begun[c] = false;
		return;
	}
	if (tipo == RnSombras::TInicio) {
		R.begun[c] = false;
		// (12-03) El estado dinamico de los draws de la cascada se publica SIEMPRE desde el inicio (renderDraw), aunque aun no
		// se conozca la imagen: sin el, el hilo del juego descarta todas las listas (sin_estado_dinamico).
		RnSombras::g_dyn_ord[c].store(0, std::memory_order_relaxed); // (12-07c: el siguiente draw es el primero de la cascada)
		RnSombras::g_dyn_target.store(c, std::memory_order_relaxed);
		if (!R.img[c]) return; // (la imagen se aprende en el primer punto de fin)
		auto&    cache = m_context.GetTextureCache();
		uint64_t meta_address = 0;
		bool     meta_htile   = false;
		{
			std::scoped_lock meta_lock {cache.DsNatLock()};
			if (const auto* im = cache.TryGetImage(R.img[c]); im != nullptr) {
				meta_htile   = im->info.metadata.kind == ImageMetadataKind::Htile;
				meta_address = im->info.metadata.range.address;
			}
		}
		uint32_t         fill    = 0;
		bool             known   = false;
		const bool       cleared = meta_htile && cache.IsMetaCleared(meta_address, R.layer[c], &fill, &known);
		m_context.GetCommandScheduler().PopPendingOperations();
		Envio1::NoteDispatch();
		std::optional<Envio1::Scope> envio1_lock(std::in_place, Envio1::Lock);
		RenderLockGuard              lock(m_context.GetMutex());
		envio1_lock.reset();
		std::scoped_lock cache_lock {cache.DsNatLock()};
		auto*            image = cache.TryGetImage(R.img[c]);
		if (image == nullptr || image->backing.image == nullptr || image->backing.sparse != nullptr ||
		    !image->Overlaps(R.addr[c], 1) || !image->info.IsDepth() || image->info.samples != 1 ||
		    R.layer[c] >= image->backing.layers || image->backing.format != vk::Format::eD32Sfloat) {
			R.img[c] = {};
			return;
		}
		const vk::Extent2D extent {image->backing.extent.width, image->backing.extent.height};
		if (!RnsInit(m_context.GetGraphics(), image->backing.format, extent)) {
			// (sombras-ajustes) [Ghidra FUN_00917c30: kRTT_CascadedShadow es siempre 1024x1024x4] Si algun dia el mapa tiene
			// otro tamano que las imagenes A/B, esta cascada no se compara (no se valida: la dibuja el emulador).
			if (R.ready && !R.tamano_dicho) {
				R.tamano_dicho = true;
				std::printf("[rn-sombras-evento] mapa de sombras de %ux%u y las listas son de %ux%u: esa cascada la dibuja el emulador\n",
				            extent.width, extent.height, R.extent.width, R.extent.height);
				std::fflush(stdout);
			}
			return;
		}
		buffer.EndRendering();
		buffer.InvalidateGraphicsState();
		const vk::CommandBuffer command = buffer.Handle();
		if (cleared && (!known || htile_fill_clears_depth(fill) ||
		                htile_fill_depth_uniform(fill, image->info.metadata.stencil_compressed))) {
			DsNatBarrier(command, R.a[c], vk::ImageLayout::eTransferDstOptimal, vk::PipelineStageFlagBits2::eAllCommands,
			             vk::AccessFlagBits2::eMemoryRead, vk::PipelineStageFlagBits2::eTransfer, vk::AccessFlagBits2::eTransferWrite);
			const bool sc      = image->info.metadata.stencil_compressed;
			const bool uniform = known && !htile_fill_clears_depth(fill) && htile_fill_depth_uniform(fill, sc);
			const vk::ClearDepthStencilValue value {uniform ? htile_fill_depth_value(fill, sc) : DsNatClearValido(buffer.GetRegisters().GetDepthClearValue(), R.layer[c]), 0};
			const vk::ImageSubresourceRange  range {vk::ImageAspectFlagBits::eDepth, 0, 1, 0, 1};
			command.clearDepthStencilImage(vk::Image(R.a[c].image), vk::ImageLayout::eTransferDstOptimal, &value, 1, &range);
		} else {
			DsNatCopyLayer(command, image, R.layer[c], R.a[c], false); // (la capa del emulador, antes de la cascada)
		}
		DsNatBarrier(command, R.a[c], vk::ImageLayout::eDepthAttachmentOptimal, vk::PipelineStageFlagBits2::eTransfer,
		             vk::AccessFlagBits2::eTransferWrite,
		             vk::PipelineStageFlagBits2::eEarlyFragmentTests | vk::PipelineStageFlagBits2::eLateFragmentTests,
		             vk::AccessFlagBits2::eDepthStencilAttachmentRead | vk::AccessFlagBits2::eDepthStencilAttachmentWrite);
		R.begun[c] = true;
		RnSombras::g_dyn_target.store(c, std::memory_order_relaxed); // (renderDraw publica el estado de sus draws)
		return;
	}
	// TFin: la lista ya dibujo en A[c]; B[c] = la capa del emulador ahora; comparar.
	R.begun[c] = false;
	{ // (12-07d) las filas de los objetos de la ultima lista grabada, ahora (cuando el emulador ejecuta): ¿cambiaron?
		auto&    m  = RnSombras::g_filas[c];
		uint32_t s0 = m.seq.load(std::memory_order_acquire);
		if (s0 != 0 && (s0 & 1u) == 0 && m.seq.compare_exchange_strong(s0, s0 | 1u, std::memory_order_acquire)) {
			for (uint32_t i = 0; i < m.n; ++i) {
				float ahora[12];
				if (!Libs::LibKernel::Memory::TryReadGpuCleanBackingToHost(m.addr[i], ahora, sizeof(ahora)) &&
				    !Libs::LibKernel::Memory::TryReadBackingToHost(m.addr[i], ahora, sizeof(ahora))) RnSombras::g_filas_cmp[c][2].fetch_add(1, std::memory_order_relaxed);
				else if (std::memcmp(ahora, m.filas[i], sizeof(ahora)) != 0) RnSombras::g_filas_cmp[c][1].fetch_add(1, std::memory_order_relaxed);
				else RnSombras::g_filas_cmp[c][0].fetch_add(1, std::memory_order_relaxed);
			}
			m.seq.store(s0 + 2u, std::memory_order_release); // (par otra vez; el hilo del juego vuelve a escribir la muestra)
		}
	}
	if (draws == 0) return; // (punto de fin solo para aprender la imagen: lista vacia)
	if (!R.ready || !R.img[c]) return;
	const uint32_t slot = R.next % RnsRing;
	if (R.pend[slot].busy) {
		++R.rech[c];
		R.why[c] = "anillo de resultados lleno";
		return;
	}
	auto& cache = m_context.GetTextureCache();
	m_context.GetCommandScheduler().PopPendingOperations();
	Envio1::NoteDispatch();
	std::optional<Envio1::Scope> envio1_lock(std::in_place, Envio1::Lock);
	RenderLockGuard              lock(m_context.GetMutex());
	envio1_lock.reset();
	std::scoped_lock cache_lock {cache.DsNatLock()};
	auto*            image = cache.TryGetImage(R.img[c]);
	if (image == nullptr || image->backing.image == nullptr || image->backing.sparse != nullptr ||
	    !image->Overlaps(R.addr[c], 1) || R.layer[c] >= image->backing.layers)
		return;
	if (RnSombras::Modo() == 2) { // (SUSTITUIR: la vista de la capa para las listas de los proximos fotogramas)
		ImageViewInfo vi {};
		vi.format      = image->backing.format;
		vi.type        = vk::ImageViewType::e2D;
		vi.aspect      = vk::ImageAspectFlagBits::eDepth;
		vi.base_layer  = R.layer[c];
		vi.layer_count = 1;
		vi.usage       = vk::ImageUsageFlagBits::eDepthStencilAttachment;
		const vk::ImageView view = image->FindView(vi);
		RnSombras::g_emu_view[c].store(view ? reinterpret_cast<uint64_t>(static_cast<VkImageView>(view)) : 0,
		                               std::memory_order_release);
	}
	buffer.EndRendering();
	buffer.InvalidateGraphicsState();
	const vk::CommandBuffer command = buffer.Handle();
	DsNatBarrier(command, R.a[c], vk::ImageLayout::eShaderReadOnlyOptimal, vk::PipelineStageFlagBits2::eLateFragmentTests,
	             vk::AccessFlagBits2::eDepthStencilAttachmentWrite, vk::PipelineStageFlagBits2::eComputeShader,
	             vk::AccessFlagBits2::eShaderRead);
	DsNatCopyLayer(command, image, R.layer[c], R.b[c], false);
	DsNatBarrier(command, R.b[c], vk::ImageLayout::eShaderReadOnlyOptimal, vk::PipelineStageFlagBits2::eTransfer,
	             vk::AccessFlagBits2::eTransferWrite, vk::PipelineStageFlagBits2::eComputeShader, vk::AccessFlagBits2::eShaderRead);
	const VkDeviceSize at = VkDeviceSize {slot} * DsNatResultStride;
	command.fillBuffer(vk::Buffer(R.res), at, DsNatResultStride, 0);
	vk::MemoryBarrier2 fill {};
	fill.srcStageMask  = vk::PipelineStageFlagBits2::eTransfer;
	fill.srcAccessMask = vk::AccessFlagBits2::eTransferWrite;
	fill.dstStageMask  = vk::PipelineStageFlagBits2::eComputeShader;
	fill.dstAccessMask = vk::AccessFlagBits2::eShaderRead | vk::AccessFlagBits2::eShaderWrite;
	vk::DependencyInfo dependency {};
	dependency.memoryBarrierCount = 1;
	dependency.pMemoryBarriers    = &fill;
	command.pipelineBarrier2(dependency);
	auto&                          s = g_ds_nat;
	const vk::DescriptorImageInfo  native {s.sampler, R.a[c].view, vk::ImageLayout::eShaderReadOnlyOptimal};
	const vk::DescriptorImageInfo  emulated {s.sampler, R.b[c].view, vk::ImageLayout::eShaderReadOnlyOptimal};
	const vk::DescriptorBufferInfo result {vk::Buffer(R.res), at, DsNatResultStride};
	std::array<vk::WriteDescriptorSet, 3> writes {};
	writes[0].dstBinding      = 0;
	writes[0].descriptorCount = 1;
	writes[0].descriptorType  = vk::DescriptorType::eCombinedImageSampler;
	writes[0].pImageInfo      = &native;
	writes[1].dstBinding      = 1;
	writes[1].descriptorCount = 1;
	writes[1].descriptorType  = vk::DescriptorType::eCombinedImageSampler;
	writes[1].pImageInfo      = &emulated;
	writes[2].dstBinding      = 2;
	writes[2].descriptorCount = 1;
	writes[2].descriptorType  = vk::DescriptorType::eStorageBuffer;
	writes[2].pBufferInfo     = &result;
	RnSombras::Dyn d {};
	const bool     less = RnSombras::LeerDyn(c, d) && (d.depth_compare == VK_COMPARE_OP_LESS || d.depth_compare == VK_COMPARE_OP_LESS_OR_EQUAL);
	const float    tol_diag = -1.0f; // (tol < 0: el compute guarda el primer pixel con "nativo mas cerca")
	uint32_t       tol_bits = 0;
	std::memcpy(&tol_bits, &tol_diag, 4);
	const uint32_t size[4] {R.extent.width, R.extent.height, (less ? 1u : 0u) | DsNatCmpViejo(), tol_bits};
	command.bindPipeline(vk::PipelineBindPoint::eCompute, s.cmp_pipeline);
	command.pushDescriptorSetKHR(vk::PipelineBindPoint::eCompute, s.cmp_layout, 0, static_cast<uint32_t>(writes.size()),
	                             writes.data());
	command.pushConstants(s.cmp_layout, vk::ShaderStageFlagBits::eCompute, 0, sizeof(size), size);
	command.dispatch((R.extent.width + 15u) / 16u, (R.extent.height + 15u) / 16u, 1);
	vk::MemoryBarrier2 host {};
	host.srcStageMask          = vk::PipelineStageFlagBits2::eComputeShader;
	host.srcAccessMask         = vk::AccessFlagBits2::eShaderWrite;
	host.dstStageMask          = vk::PipelineStageFlagBits2::eHost;
	host.dstAccessMask         = vk::AccessFlagBits2::eHostRead;
	dependency.pMemoryBarriers = &host;
	command.pipelineBarrier2(dependency);
	auto& p  = R.pend[slot];
	p.tick   = m_context.GetCommandScheduler().CurrentTick();
	p.c      = c;
	p.draws  = draws;
	p.vs2    = vs2;
	p.ep     = ep;
	p.paquete = reinterpret_cast<uint64_t>(packet);
	p.pixels = uint64_t {R.extent.width} * R.extent.height;
	p.busy   = true;
	++R.next;
}

// (escena-pura =2, native/rn-escena-pura.cpp) Antes de ejecutar una lista del G-buffer nativo en su tramo: 1 = no es suya;
// 2 = lista; 0 = no se puede ahora (se descarta y el emulador traduce el PM4 del tramo: el juego lo emitio). Las texturas
// tienen que seguir siendo la vista y el muestreador grabados (RnSombrasTexturas: las vuelve a resolver y las pasa a
// lectura); los destinos pasan a adjunto con la maquina de estados del emulador (TextureCache::NatLimpiezaTransitar).
int RenderExecutor::EscenaPuraAntes(CommandBuffer& buffer, const uint32_t* packet) {
	auto in = EscenaPuraReg::Tomar(packet);
	if (!in) return 1;
	if (buffer.IsInvalid() || Role() != 0 || Spec::Current() != nullptr || FrameCapture::Active() ||
	    SkipShader::g_any.load(std::memory_order_relaxed)) {
		EscenaPuraReg::g_antes_ahora.fetch_add(1, std::memory_order_relaxed);
		return 0;
	}
	const bool usa_tex = std::any_of(in->tex.begin(), in->tex.end(), [](uint64_t w) { return w != 0; });
	if (!RnSombrasTexturas(buffer, usa_tex ? in->tex.data() : nullptr)) {
		EscenaPuraReg::g_antes_tex.fetch_add(1, std::memory_order_relaxed);
		return 0;
	}
	auto& cache = m_context.GetTextureCache();
	for (uint32_t k = 0; k < in->ndst; ++k) {
		const auto& d = in->dst[k];
		if (!cache.NatLimpiezaTransitar(d.dir, d.imagen, d.layout, d.acceso, static_cast<void*>(static_cast<VkCommandBuffer>(buffer.Handle())))) {
			EscenaPuraReg::g_antes_dst.fetch_add(1, std::memory_order_relaxed);
			return 0;
		}
	}
	if (in->prep != nullptr && !in->prep(in->prep_arg)) { // (12-11j, LIMPIO) relectura en el ancla: si algo no vale, el PM4
		EscenaPuraReg::g_antes_prep.fetch_add(1, std::memory_order_relaxed);
		return 0;
	}
	EscenaPuraReg::g_antes_ok.fetch_add(1, std::memory_order_relaxed);
	return 2;
}
// (escena-pura =2) Texturas pedidas por el hilo del juego (RnSombras::BuscarTex) sin lista que las resuelva: aqui.
void RenderExecutor::EscenaPuraServir(CommandBuffer& buffer) {
	if (buffer.IsInvalid() || Role() != 0 || Spec::Current() != nullptr || FrameCapture::Active() ||
	    SkipShader::g_any.load(std::memory_order_relaxed))
		return;
	if (RnSombras::g_tex_pedidas.load(std::memory_order_acquire) != 0) (void)RnSombrasTexturas(buffer, nullptr);
}

} // namespace Libs::Graphics

// (rn-sombras.cpp, hilo del juego) El VkBuffer de un bloque de MALLA-NATIVA ya hecho (Libs::Graphics::Buffer).
uint64_t RnSombras::BufferHandle(void* gpu) {
	return gpu == nullptr ? 0
	                      : reinterpret_cast<uint64_t>(static_cast<VkBuffer>(static_cast<Libs::Graphics::Buffer*>(gpu)->Handle()));
}
