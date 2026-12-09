// =====================================================================================================================
// (RENDER-NATIVO F3b, KYTY_RN_PREPASO=1; native/rn/rn-prepaso.h) La parte del HILO DE RENDER de la profundidad previa
// grabada en el hilo del juego: por ranura (= imagen de profundidad del pase, DB_Z_WRITE_BASE) una imagen propia A (la
// nativa) y B (copia de la del emulador) con EL MISMO formato que la del juego (D32 o D32S8), los pipelines de los VS de
// profundidad ya recompilados (gpu_ds_sombras.vert / gpu_rn_sombras.vert) con ese formato, y la comparacion pixel a pixel
// (gpu_ds_sombras_cmp.comp). Solo VERIFICAR: la imagen del juego no se toca. graphicsRun.cpp llama a RnPrepasoAntes /
// RnPrepasoDespues alrededor de RnEnvio::Enviar del punto que el pase asocio; renderDraw.cpp publica el estado dinamico de
// los draws de la ranura en curso. Incluido al final de renderCompute.cpp, despues de dsSombrasNativas.inc (usa sus
// DsNatModule / DsNatCreateBuffer / DsNatResultStride y los SPIR-V de los VS).
// =====================================================================================================================
#include "native/rn/rn-prepaso.h"

namespace Libs::Graphics {
namespace {
constexpr uint32_t RppRing = 32;
struct RppImage {
	VkImage         image  = VK_NULL_HANDLE;
	VmaAllocation   memory = nullptr;
	vk::ImageView   att    = nullptr; // (profundidad[+stencil]: adjunto)
	vk::ImageView   smp    = nullptr; // (solo profundidad: muestreo en la comparacion)
	vk::ImageLayout layout = vk::ImageLayout::eUndefined;
};
struct RppSlot {
	bool         ready = false, broken = false, stencil = false;
	vk::Format   format = vk::Format::eUndefined;
	vk::Extent2D extent {};
	RppImage     a, b;
	vk::Pipeline pipe = nullptr, pipe_inst = nullptr;
	// la imagen del juego (aprendida en el punto de fin) y lo de esta instancia
	ImageId  img {};
	uint64_t addr = 0;
	uint32_t layer = 0;
	bool     begun = false;
	// medida
	uint64_t compared = 0, eq = 0, total = 0, nat_near = 0, emu_near = 0, draws = 0, rech = 0, otro_tamano = 0;
	uint32_t max_err = 0;
	const char* why = nullptr;
	// (12-07) Validacion como rn-sombras: 30 comparaciones SEGUIDAS sin "nativo mas cerca" y >= 99,9 % iguales. Una mala lo
	// devuelve a no validado (racha 0) y deja su motivo. Solo informa: SUSTITUIR no existe aun para el prepaso.
	uint32_t    racha = 0, racha_max = 0;
	bool        validado = false;
	uint64_t    malas = 0;
	const char* motivo_malo = nullptr;
};
struct RppState {
	bool                    base_ready = false, base_broken = false;
	vk::DescriptorSetLayout draw_set = nullptr, cmp_set = nullptr;
	vk::PipelineLayout      draw_layout = nullptr, cmp_layout = nullptr;
	vk::Pipeline            cmp_pipeline = nullptr;
	vk::Sampler             sampler = nullptr;
	VkBuffer                res = VK_NULL_HANDLE;
	VmaAllocation           res_mem = nullptr;
	uint8_t*                res_map = nullptr;
	struct Pend {
		uint64_t tick = 0, pixels = 0;
		uint32_t s = 0, draws = 0;
		bool     busy = false;
	} pend[RppRing];
	uint32_t next = 0;
	RppSlot  slot[RnPrepaso::Slots];
	std::chrono::steady_clock::time_point next_report {};
};
RppState g_rpp;

[[nodiscard]] vk::ImageAspectFlags RppAspects(bool stencil) {
	return stencil ? (vk::ImageAspectFlagBits::eDepth | vk::ImageAspectFlagBits::eStencil) : vk::ImageAspectFlags(vk::ImageAspectFlagBits::eDepth);
}

void RppBarrier(vk::CommandBuffer command, RppImage& image, bool stencil, vk::ImageLayout to, vk::PipelineStageFlags2 src_stage,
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
	b.subresourceRange    = vk::ImageSubresourceRange {RppAspects(stencil), 0, 1, 0, 1};
	vk::DependencyInfo dependency {};
	dependency.imageMemoryBarrierCount = 1;
	dependency.pImageMemoryBarriers    = &b;
	command.pipelineBarrier2(dependency);
	image.layout = to;
}

bool RppCreateImage(GraphicContext& g, RppImage& out, vk::Format format, vk::Extent2D extent, bool stencil) {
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
	view.subresourceRange = vk::ImageSubresourceRange {RppAspects(stencil), 0, 1, 0, 1};
	if (g.device.createImageView(&view, nullptr, &out.att) != vk::Result::eSuccess) return false;
	view.subresourceRange = vk::ImageSubresourceRange {vk::ImageAspectFlagBits::eDepth, 0, 1, 0, 1};
	return g.device.createImageView(&view, nullptr, &out.smp) == vk::Result::eSuccess;
}

// Una vez: layouts (camara por empuje de descriptores + 64 bytes; comparacion), muestreador, anillo de resultados.
bool RppBase(GraphicContext& g) {
	auto& R = g_rpp;
	if (R.base_ready) return true;
	if (R.base_broken) return false;
	R.base_broken = true;
	vk::SamplerCreateInfo sampler {};
	sampler.magFilter    = vk::Filter::eNearest;
	sampler.minFilter    = vk::Filter::eNearest;
	sampler.addressModeU = vk::SamplerAddressMode::eClampToEdge;
	sampler.addressModeV = vk::SamplerAddressMode::eClampToEdge;
	sampler.addressModeW = vk::SamplerAddressMode::eClampToEdge;
	if (g.device.createSampler(&sampler, nullptr, &R.sampler) != vk::Result::eSuccess) return false;
	{
		vk::DescriptorSetLayoutBinding    binding {0, vk::DescriptorType::eUniformBuffer, 1, vk::ShaderStageFlagBits::eVertex, nullptr};
		vk::DescriptorSetLayoutCreateInfo set {};
		set.flags        = vk::DescriptorSetLayoutCreateFlagBits::ePushDescriptorKHR;
		set.bindingCount = 1;
		set.pBindings    = &binding;
		if (g.device.createDescriptorSetLayout(&set, nullptr, &R.draw_set) != vk::Result::eSuccess) return false;
		const vk::PushConstantRange  push {vk::ShaderStageFlagBits::eVertex, 0, 64};
		vk::PipelineLayoutCreateInfo layout {};
		layout.setLayoutCount         = 1;
		layout.pSetLayouts            = &R.draw_set;
		layout.pushConstantRangeCount = 1;
		layout.pPushConstantRanges    = &push;
		if (g.device.createPipelineLayout(&layout, nullptr, &R.draw_layout) != vk::Result::eSuccess) return false;
	}
	{
		std::array<vk::DescriptorSetLayoutBinding, 3> bindings {};
		bindings[0] = {0, vk::DescriptorType::eCombinedImageSampler, 1, vk::ShaderStageFlagBits::eCompute, nullptr};
		bindings[1] = {1, vk::DescriptorType::eCombinedImageSampler, 1, vk::ShaderStageFlagBits::eCompute, nullptr};
		bindings[2] = {2, vk::DescriptorType::eStorageBuffer, 1, vk::ShaderStageFlagBits::eCompute, nullptr};
		vk::DescriptorSetLayoutCreateInfo set {};
		set.flags        = vk::DescriptorSetLayoutCreateFlagBits::ePushDescriptorKHR;
		set.bindingCount = static_cast<uint32_t>(bindings.size());
		set.pBindings    = bindings.data();
		if (g.device.createDescriptorSetLayout(&set, nullptr, &R.cmp_set) != vk::Result::eSuccess) return false;
		const vk::PushConstantRange  push {vk::ShaderStageFlagBits::eCompute, 0, 16};
		vk::PipelineLayoutCreateInfo layout {};
		layout.setLayoutCount         = 1;
		layout.pSetLayouts            = &R.cmp_set;
		layout.pushConstantRangeCount = 1;
		layout.pPushConstantRanges    = &push;
		if (g.device.createPipelineLayout(&layout, nullptr, &R.cmp_layout) != vk::Result::eSuccess) return false;
		const vk::ShaderModule cs = DsNatModule(g, GPU_DS_SOMBRAS_CMP_SPV, std::size(GPU_DS_SOMBRAS_CMP_SPV));
		if (!cs) return false;
		vk::ComputePipelineCreateInfo pipeline {};
		pipeline.stage.stage  = vk::ShaderStageFlagBits::eCompute;
		pipeline.stage.module = cs;
		pipeline.stage.pName  = "main";
		pipeline.layout       = R.cmp_layout;
		const vk::Result made = g.device.createComputePipelines(nullptr, 1, &pipeline, nullptr, &R.cmp_pipeline);
		g.device.destroyShaderModule(cs, nullptr);
		if (made != vk::Result::eSuccess) return false;
	}
	if (!DsNatCreateBuffer(g, VkDeviceSize {RppRing} * DsNatResultStride,
	                       VK_BUFFER_USAGE_STORAGE_BUFFER_BIT | VK_BUFFER_USAGE_TRANSFER_DST_BIT, true, R.res, R.res_mem, R.res_map))
		return false;
	auto& V = RnPrepaso::g_vk;
	for (auto& v: V) v.layout.store(reinterpret_cast<uint64_t>(static_cast<VkPipelineLayout>(R.draw_layout)), std::memory_order_relaxed);
	R.base_broken = false;
	R.base_ready  = true;
	return true;
}

// Una vez por ranura: A y B con el formato y tamano de la imagen del juego, y los dos pipelines con ese formato.
bool RppSlotInit(GraphicContext& g, uint32_t s, vk::Format format, vk::Extent2D extent) {
	auto& R = g_rpp;
	auto& S = R.slot[s];
	if (S.ready) return S.format == format && S.extent == extent;
	if (S.broken || !RppBase(g)) return false;
	S.broken      = true;
	const bool st = format == vk::Format::eD32SfloatS8Uint;
	if (!RppCreateImage(g, S.a, format, extent, st) || !RppCreateImage(g, S.b, format, extent, st)) return false;
	const vk::ShaderModule vs      = DsNatModule(g, GPU_DS_SOMBRAS_SPV, std::size(GPU_DS_SOMBRAS_SPV));
	const vk::ShaderModule vs_inst = DsNatModule(g, GPU_RN_SOMBRAS_SPV, std::size(GPU_RN_SOMBRAS_SPV));
	if (!vs || !vs_inst) {
		if (vs) g.device.destroyShaderModule(vs, nullptr);
		if (vs_inst) g.device.destroyShaderModule(vs_inst, nullptr);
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
	vk::PipelineDepthStencilStateCreateInfo depth {}; // (stencil test apagado: el stencil no se compara en esta fase)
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
	rendering.depthAttachmentFormat   = format;
	rendering.stencilAttachmentFormat = st ? format : vk::Format::eUndefined;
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
	create.layout              = R.draw_layout;
	const vk::Result made = g.device.createGraphicsPipelines(nullptr, 1, &create, nullptr, &S.pipe);
	stage.module          = vs_inst;
	const vk::Result made_inst =
	    made == vk::Result::eSuccess ? g.device.createGraphicsPipelines(nullptr, 1, &create, nullptr, &S.pipe_inst) : made;
	g.device.destroyShaderModule(vs, nullptr);
	g.device.destroyShaderModule(vs_inst, nullptr);
	if (made != vk::Result::eSuccess) return false;
	if (made_inst != vk::Result::eSuccess) S.pipe_inst = nullptr;
	S.format  = format;
	S.extent  = extent;
	S.stencil = st;
	S.ready   = true;
	S.broken  = false;
	auto& V   = RnPrepaso::g_vk[s];
	V.pipeline.store(reinterpret_cast<uint64_t>(static_cast<VkPipeline>(S.pipe)), std::memory_order_relaxed);
	V.pipeline_inst.store(reinterpret_cast<uint64_t>(static_cast<VkPipeline>(S.pipe_inst)), std::memory_order_relaxed);
	V.a_view.store(reinterpret_cast<uint64_t>(static_cast<VkImageView>(S.a.att)), std::memory_order_relaxed);
	V.stencil.store(st ? 1u : 0u, std::memory_order_relaxed);
	V.ancho.store(extent.width, std::memory_order_relaxed);
	V.alto.store(extent.height, std::memory_order_release);
	std::printf("[rn-prepaso] ranura %u lista: %ux%u, formato %d%s (A nativa + B copia del emulador)\n", s, extent.width, extent.height,
	            static_cast<int>(format), st ? " con stencil" : "");
	std::fflush(stdout);
	return true;
}

// Copia profundidad[+stencil] de la capa `layer` de la imagen de la cache a la propia (la de la cache vuelve a su estado).
void RppCopyFromGame(vk::CommandBuffer command, Image* image, uint32_t layer, RppSlot& S, RppImage& own) {
	const VulkanImageState previous = image->CurrentState();
	ImageSubresourceRange  range {};
	range.base_level  = 0;
	range.level_count = 1;
	range.base_layer  = layer;
	range.layer_count = 1;
	image->Transit(vk::ImageLayout::eTransferSrcOptimal, vk::AccessFlagBits2::eTransferRead, range, command);
	RppBarrier(command, own, S.stencil, vk::ImageLayout::eTransferDstOptimal, vk::PipelineStageFlagBits2::eAllCommands,
	           vk::AccessFlagBits2::eMemoryRead, vk::PipelineStageFlagBits2::eTransfer, vk::AccessFlagBits2::eTransferWrite);
	vk::ImageCopy region {};
	region.srcSubresource = vk::ImageSubresourceLayers {RppAspects(S.stencil), 0, layer, 1};
	region.dstSubresource = vk::ImageSubresourceLayers {RppAspects(S.stencil), 0, 0, 1};
	region.extent         = vk::Extent3D {S.extent.width, S.extent.height, 1};
	command.copyImage(image->backing.image, vk::ImageLayout::eTransferSrcOptimal, vk::Image(own.image),
	                  vk::ImageLayout::eTransferDstOptimal, 1, &region);
	if (previous.layout != vk::ImageLayout::eUndefined) image->Transit(previous.layout, previous.access_mask, range, command);
}

void RppPoll(CommandScheduler& scheduler, GraphicContext& g) {
	auto& R = g_rpp;
	if (R.base_ready)
		for (auto& p: R.pend) {
			if (!p.busy || !scheduler.IsFree(p.tick)) continue;
			const auto i = static_cast<uint32_t>(&p - R.pend);
			vmaInvalidateAllocation(g.allocator, R.res_mem, VkDeviceSize {i} * DsNatResultStride, DsNatResultStride);
			uint32_t r[4];
			std::memcpy(r, R.res_map + uint64_t {i} * DsNatResultStride, sizeof(r));
			auto& S = R.slot[p.s % RnPrepaso::Slots];
			++S.compared;
			S.eq += r[0];
			S.total += p.pixels;
			S.nat_near += r[2];
			S.emu_near += r[3];
			S.draws += p.draws;
			if (r[1] > S.max_err) S.max_err = r[1];
			const bool buena = r[2] == 0 && p.pixels != 0 && uint64_t {r[0]} * 1000u >= p.pixels * 999u;
			if (buena) {
				if (++S.racha > S.racha_max) S.racha_max = S.racha;
				if (S.racha >= 30) S.validado = true;
			} else {
				++S.malas;
				S.racha       = 0;
				S.validado    = false;
				S.motivo_malo = r[2] != 0 ? "nativo mas cerca (pixeles que el nativo pinta y el juego no)" : "menos de 99,9 % iguales (cobertura que falta)";
			}
			p.busy = false;
		}
	const auto now = std::chrono::steady_clock::now();
	if (now < R.next_report) return;
	R.next_report = now + std::chrono::seconds(10);
	for (uint32_t s = 0; s < RnPrepaso::Slots; ++s) {
		const auto& S = R.slot[s];
		const uint64_t z = RnPrepaso::g_slot_z[s].load(std::memory_order_relaxed);
		if (z == 0) continue;
		float err = 0;
		std::memcpy(&err, &S.max_err, 4);
		std::printf("[rn-prepaso] ranura %u (profundidad 0x%llx, %ux%u%s, acumulado): VERIFICAR comparadas %llu, draws nativos %llu: "
		            "iguales %.3f %%, nativo mas cerca (ERROR) %llu px, emulado mas cerca (cobertura que falta) %llu px, error max %g | "
		            "rechazadas %llu%s%s, otro tamano %llu\n",
		            s, static_cast<unsigned long long>(z), S.extent.width, S.extent.height, S.stencil ? " D32S8" : "",
		            static_cast<unsigned long long>(S.compared), static_cast<unsigned long long>(S.draws),
		            S.total ? 100.0 * double(S.eq) / double(S.total) : 0.0, static_cast<unsigned long long>(S.nat_near),
		            static_cast<unsigned long long>(S.emu_near), double(err), static_cast<unsigned long long>(S.rech),
		            S.why != nullptr ? ", ultimo motivo: " : "", S.why != nullptr ? S.why : "",
		            static_cast<unsigned long long>(S.otro_tamano));
		const uint64_t grab = RnPrepaso::g_c[RnPrepaso::CGrabadas].load(std::memory_order_relaxed);
		std::printf("[rn-prepaso] PASE ranura %u: validado %s (racha %u, mejor %u, malas %llu%s%s), sustituidos 0 (SUSTITUIR aun no existe), "
		            "grabar en el hilo del juego %.3f ms/lista, RELEER filas cambiadas %llu de %llu\n",
		            s, S.validado ? "SI" : "NO", S.racha, S.racha_max, static_cast<unsigned long long>(S.malas),
		            S.motivo_malo != nullptr ? ", ultimo motivo: " : "", S.motivo_malo != nullptr ? S.motivo_malo : "",
		            grab ? double(RnPrepaso::g_c[RnPrepaso::CGrabNs].load(std::memory_order_relaxed)) / 1e6 / double(grab) : 0.0,
		            static_cast<unsigned long long>(RnPrepaso::g_releer[1].load(std::memory_order_relaxed)),
		            static_cast<unsigned long long>(RnPrepaso::g_releer[0].load(std::memory_order_relaxed) +
		                                            RnPrepaso::g_releer[1].load(std::memory_order_relaxed)));
	}
	std::fflush(stdout);
}
} // namespace

// Antes de ejecutar la lista del punto de `packet`. false: no se puede ahora (la lista se descarta).
bool RenderExecutor::RnPrepasoAntes(CommandBuffer& buffer, const uint32_t* packet) {
	uint32_t s = 0, tipo = 0, draws = 0, clave = 0;
	if (!RnPrepaso::Mirar(packet, false, &s, &tipo, &draws, &clave)) return true; // (no es nuestro)
	auto& S = g_rpp.slot[s % RnPrepaso::Slots];
	if (tipo != RnPrepaso::TFin) return true; // (inicio: lista vacia; el trabajo va en RnPrepasoDespues)
	// La imagen de la ranura: la del ultimo draw de profundidad, si es la de los registros y la de la ranura.
	const auto&    regs = buffer.GetRegisters();
	const uint64_t z    = regs.GetDepthRenderTarget().z_write_base_addr;
	if (m_ds_last_depth_id && m_ds_last_depth_addr == z && z == RnPrepaso::g_slot_z[s % RnPrepaso::Slots].load(std::memory_order_relaxed)) {
		S.img   = m_ds_last_depth_id;
		S.addr  = z;
		S.layer = regs.GetDepthDepthView().slice_start;
	}
	RnPrepaso::g_dyn_target.store(0xFFu, std::memory_order_relaxed);
	if (draws == 0) {
		S.begun = false;
		return true;
	}
	if (!S.begun) {
		uint32_t a = 0, b = 0, c = 0, d = 0;
		(void)RnPrepaso::Mirar(packet, true, &a, &b, &c, &d);
		++S.rech;
		S.why = "sin punto de inicio en esta instancia";
		return false;
	}
	return true;
}

// Despues de ejecutar la lista del punto de `packet` (en su sitio del DCB).
void RenderExecutor::RnPrepasoDespues(CommandBuffer& buffer, const uint32_t* packet) {
	uint32_t s = 0, tipo = 0, draws = 0, clave = 0;
	if (!RnPrepaso::Mirar(packet, true, &s, &tipo, &draws, &clave)) return;
	auto& R = g_rpp;
	s %= RnPrepaso::Slots;
	auto& S = R.slot[s];
	RppPoll(m_context.GetCommandScheduler(), m_context.GetGraphics());
	if (buffer.IsInvalid() || Role() != 0 || Spec::Current() != nullptr || FrameCapture::Active() ||
	    SkipShader::g_any.load(std::memory_order_relaxed)) {
		S.begun = false;
		return;
	}
	auto& cache = m_context.GetTextureCache();
	if (tipo == RnPrepaso::TInicio) {
		S.begun = false;
		RnPrepaso::g_dyn_target.store(s, std::memory_order_relaxed); // (renderDraw publica el estado de sus draws)
		if (!S.img) return; // (la imagen se aprende en el primer punto de fin)
		uint64_t meta_address = 0;
		bool     meta_htile   = false;
		{
			std::scoped_lock meta_lock {cache.DsNatLock()};
			if (const auto* im = cache.TryGetImage(S.img); im != nullptr) {
				meta_htile   = im->info.metadata.kind == ImageMetadataKind::Htile;
				meta_address = im->info.metadata.range.address;
			}
		}
		uint32_t   fill    = 0;
		bool       known   = false;
		const bool cleared = meta_htile && cache.IsMetaCleared(meta_address, S.layer, &fill, &known);
		m_context.GetCommandScheduler().PopPendingOperations();
		Envio1::NoteDispatch();
		std::optional<Envio1::Scope> envio1_lock(std::in_place, Envio1::Lock);
		RenderLockGuard              lock(m_context.GetMutex());
		envio1_lock.reset();
		std::scoped_lock cache_lock {cache.DsNatLock()};
		auto*            image = cache.TryGetImage(S.img);
		if (image == nullptr || image->backing.image == nullptr || image->backing.sparse != nullptr || !image->Overlaps(S.addr, 1) ||
		    !image->info.IsDepth() || image->info.samples != 1 || S.layer >= image->backing.layers ||
		    (image->backing.format != vk::Format::eD32Sfloat && image->backing.format != vk::Format::eD32SfloatS8Uint)) {
			S.img = {};
			return;
		}
		const vk::Extent2D extent {image->backing.extent.width, image->backing.extent.height};
		if (!RppSlotInit(m_context.GetGraphics(), s, image->backing.format, extent)) {
			++S.otro_tamano; // (otro formato / tamano que el de la ranura ya creada, o fallo al crear)
			return;
		}
		buffer.EndRendering();
		buffer.InvalidateGraphicsState();
		const vk::CommandBuffer command = buffer.Handle();
		if (cleared && (!known || htile_fill_clears_depth(fill) || htile_fill_depth_uniform(fill, image->info.metadata.stencil_compressed))) {
			RppBarrier(command, S.a, S.stencil, vk::ImageLayout::eTransferDstOptimal, vk::PipelineStageFlagBits2::eAllCommands,
			           vk::AccessFlagBits2::eMemoryRead, vk::PipelineStageFlagBits2::eTransfer, vk::AccessFlagBits2::eTransferWrite);
			const bool sc      = image->info.metadata.stencil_compressed;
			const bool uniform = known && !htile_fill_clears_depth(fill) && htile_fill_depth_uniform(fill, sc);
			const vk::ClearDepthStencilValue value {uniform ? htile_fill_depth_value(fill, sc) : DsNatClearValido(buffer.GetRegisters().GetDepthClearValue(), S.layer), 0};
			const vk::ImageSubresourceRange  range {RppAspects(S.stencil), 0, 1, 0, 1};
			command.clearDepthStencilImage(vk::Image(S.a.image), vk::ImageLayout::eTransferDstOptimal, &value, 1, &range);
		} else {
			RppCopyFromGame(command, image, S.layer, S, S.a); // (la profundidad del emulador, antes del primer draw descrito)
		}
		RppBarrier(command, S.a, S.stencil, vk::ImageLayout::eDepthStencilAttachmentOptimal, vk::PipelineStageFlagBits2::eTransfer,
		           vk::AccessFlagBits2::eTransferWrite,
		           vk::PipelineStageFlagBits2::eEarlyFragmentTests | vk::PipelineStageFlagBits2::eLateFragmentTests,
		           vk::AccessFlagBits2::eDepthStencilAttachmentRead | vk::AccessFlagBits2::eDepthStencilAttachmentWrite);
		S.begun = true;
		return;
	}
	// TFin: la lista ya dibujo en A; B = la profundidad del emulador ahora; comparar.
	const bool begun = S.begun;
	S.begun          = false;
	if (draws == 0 || !begun || !S.ready || !S.img) return;
	const uint32_t at_slot = R.next % RppRing;
	if (R.pend[at_slot].busy) {
		++S.rech;
		S.why = "anillo de resultados lleno";
		return;
	}
	m_context.GetCommandScheduler().PopPendingOperations();
	Envio1::NoteDispatch();
	std::optional<Envio1::Scope> envio1_lock(std::in_place, Envio1::Lock);
	RenderLockGuard              lock(m_context.GetMutex());
	envio1_lock.reset();
	std::scoped_lock cache_lock {cache.DsNatLock()};
	auto*            image = cache.TryGetImage(S.img);
	if (image == nullptr || image->backing.image == nullptr || image->backing.sparse != nullptr || !image->Overlaps(S.addr, 1) ||
	    S.layer >= image->backing.layers || image->backing.format != S.format || image->backing.extent.width != S.extent.width ||
	    image->backing.extent.height != S.extent.height)
		return;
	buffer.EndRendering();
	buffer.InvalidateGraphicsState();
	const vk::CommandBuffer command = buffer.Handle();
	RppBarrier(command, S.a, S.stencil, vk::ImageLayout::eShaderReadOnlyOptimal, vk::PipelineStageFlagBits2::eLateFragmentTests,
	           vk::AccessFlagBits2::eDepthStencilAttachmentWrite, vk::PipelineStageFlagBits2::eComputeShader, vk::AccessFlagBits2::eShaderRead);
	RppCopyFromGame(command, image, S.layer, S, S.b);
	RppBarrier(command, S.b, S.stencil, vk::ImageLayout::eShaderReadOnlyOptimal, vk::PipelineStageFlagBits2::eTransfer,
	           vk::AccessFlagBits2::eTransferWrite, vk::PipelineStageFlagBits2::eComputeShader, vk::AccessFlagBits2::eShaderRead);
	const VkDeviceSize at = VkDeviceSize {at_slot} * DsNatResultStride;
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
	const vk::DescriptorImageInfo  native {R.sampler, S.a.smp, vk::ImageLayout::eShaderReadOnlyOptimal};
	const vk::DescriptorImageInfo  emulated {R.sampler, S.b.smp, vk::ImageLayout::eShaderReadOnlyOptimal};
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
	RnPrepaso::Dyn d {};
	const bool     less = RnPrepaso::LeerDyn(s, clave, d) &&
	                  (d.depth_compare == VK_COMPARE_OP_LESS || d.depth_compare == VK_COMPARE_OP_LESS_OR_EQUAL);
	const uint32_t size[4] {S.extent.width, S.extent.height, (less ? 1u : 0u) | DsNatCmpViejo(), 0u};
	command.bindPipeline(vk::PipelineBindPoint::eCompute, R.cmp_pipeline);
	command.pushDescriptorSetKHR(vk::PipelineBindPoint::eCompute, R.cmp_layout, 0, static_cast<uint32_t>(writes.size()), writes.data());
	command.pushConstants(R.cmp_layout, vk::ShaderStageFlagBits::eCompute, 0, sizeof(size), size);
	command.dispatch((S.extent.width + 15u) / 16u, (S.extent.height + 15u) / 16u, 1);
	vk::MemoryBarrier2 host {};
	host.srcStageMask          = vk::PipelineStageFlagBits2::eComputeShader;
	host.srcAccessMask         = vk::AccessFlagBits2::eShaderWrite;
	host.dstStageMask          = vk::PipelineStageFlagBits2::eHost;
	host.dstAccessMask         = vk::AccessFlagBits2::eHostRead;
	dependency.pMemoryBarriers = &host;
	command.pipelineBarrier2(dependency);
	auto& p  = R.pend[at_slot];
	p.tick   = m_context.GetCommandScheduler().CurrentTick();
	p.s      = s;
	p.draws  = draws;
	p.pixels = uint64_t {S.extent.width} * S.extent.height;
	p.busy   = true;
	++R.next;
}

} // namespace Libs::Graphics
