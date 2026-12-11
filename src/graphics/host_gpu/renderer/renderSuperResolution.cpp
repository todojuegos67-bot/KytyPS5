// Sony's PS5 Pro super resolution as Demon's Souls dispatches it (graphics/guest_gpu/superResolution.h), done here:
// DLSS (KYTY_UPSCALER=dlss, frame-gen.h) where Streamline offers it, else a linear stretch of the input.
#include "local/hwrt-scene.h"
#include "local/pathtrace.h" // (pt1, BB_PATHTRACING)
#include "graphics/guest_gpu/gpu_defs.h"
#include "graphics/guest_gpu/gpu_format.h"
#include "graphics/guest_gpu/superResolution.h"
#include "graphics/host_gpu/graphicContext.h"
#include "graphics/host_gpu/renderer/cache/bufferCache.h"
#include "graphics/host_gpu/renderer/cache/textureCache.h"
#include "graphics/host_gpu/renderer/image/image.h"
#include "graphics/host_gpu/renderer/pipeline/descriptors.h"
#include "graphics/host_gpu/renderer/render.h"
#include "graphics/host_gpu/renderer/renderContext.h"
#include "graphics/shader/recompiler/frontend/decode/ShaderDecoder.h"
#include "graphics/shader/recompiler/ir/ResourceSnapshot.h"
#include "graphics/shader/recompiler/ir/ShaderIR.h"
#include "graphics/host_gpu/vulkanCommon.h"
#include "graphics/shader/shaderBindings.h"
#include "common/assert.h"
#include "frame-gen.h"
#include "gpu_tiler_shaders/sr_exposure_spv.h"
#include "local/parpadeo-detector.h"
#include "speculation-state.h"
#ifdef KYTY_LOCAL_VULKAN_RECORDING
#include "vulkan-recording.h"
#endif

#include <cstdlib>
#include <chrono>
#include <ctime>
#include <string>
#include <algorithm>
#include <array>
#include <atomic>
#include <cinttypes>
#include <cstdio>
#include <cstring>
#include <mutex>
#include <span>

namespace Libs::Graphics {

namespace {

// The parameter block's texture slots (01.007.000 SuperResolution::Apply; slot 3 is never set, 5 is a 1x1 exposure
// over the TAA's constants, 6 the game's reactive mask).
constexpr uint32_t SlotOutput = 0, SlotColor = 1, SlotMotion = 2, SlotDepth = 4, SlotExposure = 5;
// Its words: the projection (view to clip, row vectors) at +0x6c, the near and far planes at +0xe8, the jitter in
// render pixels at +0x100, the motion vectors' scale to render pixels towards the previous frame at +0x108 (the
// render size, negated), the reset flag at byte +0x11c (no history: the first frame, a cut).
constexpr uint32_t ViewToClipWord = 0x6c / 4, NearWord = 0xe8 / 4, FarWord = 0xec / 4, JitterWord = 0x100 / 4,
                   MotionScaleWord = 0x108 / 4, ResetByte = 0x11c;

float Word(const SuperResolution::Packet& packet, uint32_t index) {
	float value = 0.0f;
	std::memcpy(&value, &packet.parameters[index], sizeof(value));
	return value;
}

void Report(const char* text) {
	static std::atomic<uint32_t> reports {0};
	if (reports.fetch_add(1, std::memory_order_relaxed) < 16) {
		std::printf("Super resolution: %s\n", text);
		std::fflush(stdout);
	}
}

// (12-11, flasheo blanco) Frames of the upscale whose exposure was not the game's: before, ~2.2x as bright (one-frame
// white flash). Line [sr-exposicion] every 10 s with the shader's counters (sr-exposure.comp State).
namespace SrExposicion {
inline std::atomic<uint64_t> g_sin_bufer {0}, g_sin_ranura {0}, g_fotogramas {0};
inline int64_t               g_ultimo = 0;
} // namespace SrExposicion

// (12-11, parpadeo-detector) local/parpadeo-detector.h: la luminancia que sr-exposure.comp suma por cuadrante en la ranura
// del fotograma, leida 8 fotogramas despues (ya hecho en la GPU); un fotograma que se aparta del anterior y del siguiente
// sale con las causas de su fotograma (diferencia de los contadores entre su grabacion y la del anterior).
namespace Detector {
constexpr uint32_t Slots = 16, Lag = 8, Words = 12, Base = 16; // ranuras desde la palabra 16 (64 bytes)
struct Foto {
	uint64_t n = 0;
	int64_t  ms = 0; // hora local en ms del dia
	uint64_t c[ParpadeoDetector::NCausas] {};
	int      tex = 0;
	bool     atasco = false, valido = false;
	float    lum = 0.0f, q[4] {}, expo = 0.0f;
};
struct Estado {
	Foto     ring[Slots];
	Foto     h[3]; // los 3 ultimos leidos: h[1] es el que se juzga (h[0] anterior, h[2] siguiente)
	uint32_t hn = 0;
	uint64_t medidos = 0, oscuros = 0, claros = 0, con_cull = 0, ult_med = 0, ult_osc = 0, ult_cla = 0;
	double   suma = 0.0;
	int64_t  ult_resumen = 0;
};
inline Estado& E() {
	static Estado e;
	return e;
}
inline int64_t HoraMs() {
	const auto now  = std::chrono::system_clock::now();
	const auto tt   = std::chrono::system_clock::to_time_t(now);
	std::tm    tm_l {};
#if defined(_WIN32)
	localtime_s(&tm_l, &tt);
#else
	localtime_r(&tt, &tm_l);
#endif
	const auto ms = std::chrono::duration_cast<std::chrono::milliseconds>(now.time_since_epoch()).count() % 1000;
	return ((tm_l.tm_hour * 60 + tm_l.tm_min) * 60 + tm_l.tm_sec) * 1000LL + ms;
}
void Juzga(Estado& e) {
	const Foto &a = e.h[0], &m = e.h[1], &b = e.h[2];
	if (!a.valido || !m.valido || !b.valido || m.n != a.n + 1 || b.n != m.n + 1) return;
	// Oscuro: < 45 % de los dos vecinos (imagen o un cuadrante); claro: > 2.2x de los dos. Vecinos con luz (no fundidos a negro).
	const float lo = std::min(a.lum, b.lum), hi = std::max(a.lum, b.lum);
	const char* tipo = nullptr;
	int         cuad = -1;
	if (lo > 0.01f && m.lum < 0.45f * lo && hi < 1.6f * lo) tipo = "oscuro";
	else if (m.lum > 0.01f && m.lum > 2.2f * hi && hi < 1.6f * lo) tipo = "claro";
	else
		for (int q = 0; q < 4 && tipo == nullptr; ++q) {
			const float ql = std::min(a.q[q], b.q[q]), qh = std::max(a.q[q], b.q[q]);
			if (ql > 0.02f && m.q[q] < 0.3f * ql && qh < 1.6f * ql) tipo = "oscuro", cuad = q;
		}
	if (tipo == nullptr) return;
	(tipo[0] == 'o' ? e.oscuros : e.claros)++;
	uint64_t d[ParpadeoDetector::NCausas];
	for (int i = 0; i < ParpadeoDetector::NCausas; ++i) d[i] = m.c[i] - a.c[i];
	if (d[ParpadeoDetector::CullServido] != 0) e.con_cull++;
	const int64_t t = m.ms;
	static const char* const kQ[4] = {"arriba-izq", "arriba-der", "abajo-izq", "abajo-der"};
	std::printf("[parpadeo-detector] fot %llu %02lld:%02lld:%02lld.%03lld %s%s%s lum %.4f (ant %.4f, sig %.4f) cuadrantes %.3f %.3f %.3f %.3f "
	            "| causas activas: cull-anterior servidas %llu (grandes >=64 palabras %llu), exposicion del juego %.4f (ant %.4f, x%.2f), "
	            "sombras cascadas devueltas %llu, atasco-gpu %s, tex-stream nivel %d, compactacion %llu, cambio de mundo %llu, ajuste del "
	            "menu %llu | FG: medido antes de la FG (fotograma real)\n",
	            static_cast<unsigned long long>(m.n), t / 3600000, t / 60000 % 60, t / 1000 % 60, t % 1000, tipo, cuad >= 0 ? " cuadrante " : "",
	            cuad >= 0 ? kQ[cuad] : "", m.lum, a.lum, b.lum, m.q[0], m.q[1], m.q[2], m.q[3],
	            static_cast<unsigned long long>(d[ParpadeoDetector::CullServido]), static_cast<unsigned long long>(d[ParpadeoDetector::CullGrandes]),
	            m.expo, a.expo, a.expo > 0.0f ? m.expo / a.expo : 0.0f, static_cast<unsigned long long>(d[ParpadeoDetector::SombrasCascada]),
	            m.atasco ? "SI" : "no", m.tex, static_cast<unsigned long long>(d[ParpadeoDetector::Compactacion]),
	            static_cast<unsigned long long>(d[ParpadeoDetector::MundoCambio]), static_cast<unsigned long long>(d[ParpadeoDetector::MenuAjuste]));
	std::fflush(stdout);
}
// Cada fotograma con pase de exposicion (hilo de render): pone a 0 la ranura de este, guarda las causas y lee el de hace 8.
uint32_t Fotograma(uint64_t n, VmaAllocator allocator, VmaAllocation mem, const uint32_t* map) {
	if (!ParpadeoDetector::On() || map == nullptr) return 0xffffffffu;
	auto&          e    = E();
	const uint32_t slot = static_cast<uint32_t>(n % Slots);
	auto*          w    = const_cast<uint32_t*>(map) + Base + slot * Words;
	vmaInvalidateAllocation(allocator, mem, 0, VK_WHOLE_SIZE);
	if (n >= Lag) {
		const uint32_t rs = static_cast<uint32_t>((n - Lag) % Slots);
		Foto&          f  = e.ring[rs];
		const uint32_t* r = map + Base + rs * Words;
		uint64_t        sum = 0, cnt = 0;
		for (int q = 0; q < 4; ++q) {
			f.q[q] = r[4 + q] != 0 ? static_cast<float>(r[q]) / 512.0f / static_cast<float>(r[4 + q]) : 0.0f;
			sum += r[q], cnt += r[4 + q];
		}
		std::memcpy(&f.expo, r + 8, 4);
		f.lum    = cnt != 0 ? static_cast<float>(static_cast<double>(sum) / 512.0 / static_cast<double>(cnt)) : 0.0f;
		f.valido = f.valido && f.n == n - Lag && cnt != 0;
		if (f.valido) {
			e.h[0] = e.h[1], e.h[1] = e.h[2], e.h[2] = f;
			e.medidos++, e.suma += f.lum;
			Juzga(e);
		}
	}
	std::memset(w, 0, Words * 4);
	vmaFlushAllocation(allocator, mem, (Base + slot * Words) * 4, Words * 4);
	Foto& f = e.ring[slot];
	f       = Foto {};
	f.n     = n, f.ms = HoraMs(), f.valido = true;
	for (int i = 0; i < ParpadeoDetector::NCausas; ++i) f.c[i] = ParpadeoDetector::g_c[i].load(std::memory_order_relaxed);
	f.tex    = ParpadeoDetector::g_tex_nivel.load(std::memory_order_relaxed);
	f.atasco = ParpadeoDetector::g_atasco.load(std::memory_order_relaxed);
	const int64_t s = f.ms / 1000;
	if (e.ult_resumen == 0) e.ult_resumen = s;
	if (s - e.ult_resumen >= 30 || s < e.ult_resumen) {
		e.ult_resumen = s;
		const uint64_t dm = e.medidos - e.ult_med;
		std::printf("[parpadeo-detector] 30 s: fotogramas reales medidos %llu (total %llu), parpadeos de un fotograma: oscuros %llu, claros "
		            "%llu (total %llu oscuros, %llu claros; con cull-anterior servido en ese fotograma %llu) | luminancia media %.4f, ultima "
		            "%.4f (KYTY_PARPADEO_DETECTOR=0 lo apaga)\n",
		            static_cast<unsigned long long>(dm), static_cast<unsigned long long>(e.medidos),
		            static_cast<unsigned long long>(e.oscuros - e.ult_osc), static_cast<unsigned long long>(e.claros - e.ult_cla),
		            static_cast<unsigned long long>(e.oscuros), static_cast<unsigned long long>(e.claros),
		            static_cast<unsigned long long>(e.con_cull), e.medidos != 0 ? e.suma / static_cast<double>(e.medidos) : 0.0,
		            e.h[2].lum);
		std::fflush(stdout);
		e.ult_med = e.medidos, e.ult_osc = e.oscuros, e.ult_cla = e.claros;
	}
	return slot;
}
} // namespace Detector

// The game's exposure on the output (sr-exposure.comp): its PS5 Pro path takes Sony's upscaled image multiplied by it
// (DLSS's and the stretch's are not: the picture was 2.2x as bright as the PS5 path's, its fog a haze).
struct ExposurePass {
	vk::DescriptorSetLayout set_layout = nullptr;
	vk::PipelineLayout      layout     = nullptr;
	vk::Pipeline            pipeline   = nullptr;
	vk::Sampler             sampler    = nullptr;
	// (12-11, flasheo blanco) sr-exposure.comp's state: last good exposure and counters (host visible, read for the
	// [sr-exposicion] line).
	VkBuffer                state      = VK_NULL_HANDLE;
	VmaAllocation           state_mem  = VK_NULL_HANDLE;
	const uint32_t*         state_map  = nullptr;
};

const ExposurePass& Exposure(GraphicContext& graphics) {
	// (Made once, kept for the process.)
	static const ExposurePass pass = [&] {
		ExposurePass made;
		std::array<vk::DescriptorSetLayoutBinding, 4> bindings {};
		bindings[0] = {0, vk::DescriptorType::eCombinedImageSampler, 1, vk::ShaderStageFlagBits::eCompute, nullptr};
		bindings[1] = {1, vk::DescriptorType::eStorageImage, 1, vk::ShaderStageFlagBits::eCompute, nullptr};
		bindings[2] = {2, vk::DescriptorType::eStorageBuffer, 1, vk::ShaderStageFlagBits::eCompute, nullptr};
		bindings[3] = {3, vk::DescriptorType::eStorageBuffer, 1, vk::ShaderStageFlagBits::eCompute, nullptr};
		vk::DescriptorSetLayoutCreateInfo descriptors {};
		descriptors.flags        = vk::DescriptorSetLayoutCreateFlagBits::ePushDescriptorKHR;
		descriptors.bindingCount = static_cast<uint32_t>(bindings.size());
		descriptors.pBindings    = bindings.data();
		RequireVulkanSuccess(graphics.device.createDescriptorSetLayout(&descriptors, nullptr, &made.set_layout),
		                     "create super resolution exposure descriptors");
		const vk::PushConstantRange push {vk::ShaderStageFlagBits::eCompute, 0, 16};
		vk::PipelineLayoutCreateInfo layout {};
		layout.setLayoutCount         = 1;
		layout.pSetLayouts            = &made.set_layout;
		layout.pushConstantRangeCount = 1;
		layout.pPushConstantRanges    = &push;
		RequireVulkanSuccess(graphics.device.createPipelineLayout(&layout, nullptr, &made.layout),
		                     "create super resolution exposure layout");
		vk::ShaderModuleCreateInfo shader {};
		shader.codeSize = sizeof(SR_EXPOSURE_SPV);
		shader.pCode    = SR_EXPOSURE_SPV;
		vk::ShaderModule module;
		RequireVulkanSuccess(graphics.device.createShaderModule(&shader, nullptr, &module), "create super resolution exposure shader");
		vk::ComputePipelineCreateInfo pipeline {};
		pipeline.stage.stage  = vk::ShaderStageFlagBits::eCompute;
		pipeline.stage.module = module;
		pipeline.stage.pName  = "main";
		// (The subgroup size the game's compute pipelines require here: GraphicContext::InternalComputeSubgroupSize.)
		vk::PipelineShaderStageRequiredSubgroupSizeCreateInfo subgroup {};
		subgroup.requiredSubgroupSize = graphics.InternalComputeSubgroupSize();
		if (subgroup.requiredSubgroupSize != 0) pipeline.stage.pNext = &subgroup;
		pipeline.layout = made.layout;
		RequireVulkanSuccess(graphics.device.createComputePipelines(nullptr, 1, &pipeline, nullptr, &made.pipeline),
		                     "create super resolution exposure pipeline");
		graphics.device.destroyShaderModule(module, nullptr);
		vk::SamplerCreateInfo sampler {};
		sampler.magFilter    = vk::Filter::eNearest;
		sampler.minFilter    = vk::Filter::eNearest;
		sampler.addressModeU = vk::SamplerAddressMode::eClampToEdge;
		sampler.addressModeV = vk::SamplerAddressMode::eClampToEdge;
		sampler.addressModeW = vk::SamplerAddressMode::eClampToEdge;
		RequireVulkanSuccess(graphics.device.createSampler(&sampler, nullptr, &made.sampler),
		                     "create super resolution exposure sampler");
		{
			VkBufferCreateInfo c {VK_STRUCTURE_TYPE_BUFFER_CREATE_INFO};
			c.size        = 1024; // (64: estado de la exposicion; desde 32: las 16 ranuras del parpadeo-detector)
			c.usage       = VK_BUFFER_USAGE_STORAGE_BUFFER_BIT;
			c.sharingMode = VK_SHARING_MODE_EXCLUSIVE;
			VmaAllocationCreateInfo a {};
			a.usage = VMA_MEMORY_USAGE_AUTO;
			a.flags = VMA_ALLOCATION_CREATE_MAPPED_BIT | VMA_ALLOCATION_CREATE_HOST_ACCESS_RANDOM_BIT;
			VmaAllocationInfo info {};
			if (vmaCreateBuffer(graphics.allocator, &c, &a, &made.state, &made.state_mem, &info) == VK_SUCCESS &&
			    info.pMappedData != nullptr) {
				std::memset(info.pMappedData, 0, 1024);
				vmaFlushAllocation(graphics.allocator, made.state_mem, 0, VK_WHOLE_SIZE);
				made.state_map = static_cast<const uint32_t*>(info.pMappedData);
			} else {
				made.state = VK_NULL_HANDLE; // (without it the pass is not made: as before, no exposure)
			}
		}
		if (made.state == VK_NULL_HANDLE) {
			graphics.device.destroyPipeline(made.pipeline, nullptr);
			made.pipeline = nullptr;
		}
		return made;
	}();
	return pass;
}

// DLSS records into the command buffer itself (Streamline, NGX), so it runs where the renderer's own commands are
// recorded, in their order: on the recording worker (KYTY_VULKAN_RECORDING) as a packet, else here.
struct UpscaleRecord {
	vk::CommandBuffer       command;
	FrameGen::UpscaleInputs inputs;
	uint32_t                color_level = 0, color_layer = 0, output_level = 0, output_layer = 0;
	ExposurePass            exposure_pass;                // (no pipeline: none)
	vk::ImageView           output_sampled = nullptr;     // the output read by the exposure pass
	vk::Buffer              exposure_buffer = nullptr;    // the game's exposure: its float at exposure_index
	vk::DeviceSize          exposure_base = 0, exposure_range = 0;
	uint32_t                exposure_index = 0;
	uint32_t                detector_slot  = 0xffffffffu; // (parpadeo-detector) ranura de luminancia; 0xffffffff: sin medir
	struct Timing*          timing         = nullptr;     // (KYTY_SR_TIMING)
	uint32_t                timing_entry   = 0;
};

// The output (general) multiplied by the exposure in place, after the upscale's writes (compute or transfer); left
// general and shader-written, as the renderer believes it.
void ApplyExposure(const UpscaleRecord& record, const vk::detail::DispatchLoaderDynamic& dispatch) {
	const auto& pass = record.exposure_pass;
	if (pass.pipeline == nullptr || record.output_sampled == nullptr || record.exposure_buffer == nullptr) return;
	const auto& output = record.inputs.output;
	// (The upscale's writes, the exposure's upload; the image stays general.)
	vk::MemoryBarrier2 barrier {};
	barrier.srcStageMask  = vk::PipelineStageFlagBits2::eAllCommands;
	barrier.srcAccessMask = vk::AccessFlagBits2::eMemoryWrite;
	barrier.dstStageMask  = vk::PipelineStageFlagBits2::eComputeShader;
	barrier.dstAccessMask = vk::AccessFlagBits2::eShaderRead | vk::AccessFlagBits2::eShaderWrite;
	vk::DependencyInfo dependency {};
	dependency.memoryBarrierCount = 1;
	dependency.pMemoryBarriers    = &barrier;
	record.command.pipelineBarrier2(dependency, dispatch);
	const vk::DescriptorImageInfo  source {pass.sampler, record.output_sampled, vk::ImageLayout::eGeneral};
	const vk::DescriptorImageInfo  target {nullptr, output.view, vk::ImageLayout::eGeneral};
	const vk::DescriptorBufferInfo values {record.exposure_buffer, record.exposure_base, record.exposure_range};
	const vk::DescriptorBufferInfo state {vk::Buffer(pass.state), 0, 1024};
	std::array<vk::WriteDescriptorSet, 4> writes {};
	writes[0].dstBinding      = 0;
	writes[0].descriptorCount = 1;
	writes[0].descriptorType  = vk::DescriptorType::eCombinedImageSampler;
	writes[0].pImageInfo      = &source;
	writes[1].dstBinding      = 1;
	writes[1].descriptorCount = 1;
	writes[1].descriptorType  = vk::DescriptorType::eStorageImage;
	writes[1].pImageInfo      = &target;
	writes[2].dstBinding      = 2;
	writes[2].descriptorCount = 1;
	writes[2].descriptorType  = vk::DescriptorType::eStorageBuffer;
	writes[2].pBufferInfo     = &values;
	writes[3].dstBinding      = 3;
	writes[3].descriptorCount = 1;
	writes[3].descriptorType  = vk::DescriptorType::eStorageBuffer;
	writes[3].pBufferInfo     = &state;
	const uint32_t constants[] {output.extent.width, output.extent.height, record.exposure_index, record.detector_slot};
	record.command.bindPipeline(vk::PipelineBindPoint::eCompute, pass.pipeline, dispatch);
	record.command.pushDescriptorSetKHR(vk::PipelineBindPoint::eCompute, pass.layout, 0, writes, dispatch);
	record.command.pushConstants(pass.layout, vk::ShaderStageFlagBits::eCompute, 0, sizeof(constants), constants, dispatch);
	record.command.dispatch((output.extent.width + 7u) / 8u, (output.extent.height + 7u) / 8u, 1, dispatch);
}

// With no DLSS after all (Streamline refused the evaluation): the input stretched to the output, in the layouts the
// renderer left for DLSS (the color read by shaders, the output general), and left as the renderer believes them.
void Stretch(const UpscaleRecord& record, const vk::detail::DispatchLoaderDynamic& dispatch) {
	const auto& in      = record.inputs;
	const auto  barrier = [&](vk::Image image, uint32_t level, uint32_t layer, vk::ImageLayout from, vk::ImageLayout to,
                             vk::PipelineStageFlags2 source_stage, vk::AccessFlags2 source_access,
                             vk::PipelineStageFlags2 destination_stage, vk::AccessFlags2 destination_access) {
		vk::ImageMemoryBarrier2 b {};
		b.srcStageMask        = source_stage;
		b.srcAccessMask       = source_access;
		b.dstStageMask        = destination_stage;
		b.dstAccessMask       = destination_access;
		b.oldLayout           = from;
		b.newLayout           = to;
		b.srcQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED;
		b.dstQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED;
		b.image               = image;
		b.subresourceRange    = {vk::ImageAspectFlagBits::eColor, level, 1, layer, 1};
		vk::DependencyInfo dependency {};
		dependency.imageMemoryBarrierCount = 1;
		dependency.pImageMemoryBarriers    = &b;
		record.command.pipelineBarrier2(dependency, dispatch);
	};
	const auto shaders = vk::PipelineStageFlagBits2::eAllGraphics | vk::PipelineStageFlagBits2::eComputeShader;
	barrier(in.color.image, record.color_level, record.color_layer, in.color.layout, vk::ImageLayout::eTransferSrcOptimal,
	        shaders, vk::AccessFlagBits2::eNone, vk::PipelineStageFlagBits2::eTransfer, vk::AccessFlagBits2::eTransferRead);
	barrier(in.output.image, record.output_level, record.output_layer, in.output.layout, in.output.layout, shaders,
	        vk::AccessFlagBits2::eShaderRead | vk::AccessFlagBits2::eShaderWrite, vk::PipelineStageFlagBits2::eTransfer,
	        vk::AccessFlagBits2::eTransferWrite);
	vk::ImageBlit blit {};
	blit.srcSubresource = {vk::ImageAspectFlagBits::eColor, record.color_level, record.color_layer, 1};
	blit.srcOffsets[1]  = vk::Offset3D {static_cast<int32_t>(in.color.extent.width), static_cast<int32_t>(in.color.extent.height), 1};
	blit.dstSubresource = {vk::ImageAspectFlagBits::eColor, record.output_level, record.output_layer, 1};
	blit.dstOffsets[1]  = vk::Offset3D {static_cast<int32_t>(in.output.extent.width), static_cast<int32_t>(in.output.extent.height),
                                       1};
	record.command.blitImage(in.color.image, vk::ImageLayout::eTransferSrcOptimal, in.output.image, in.output.layout, 1, &blit,
	                         vk::Filter::eLinear, dispatch);
	barrier(in.color.image, record.color_level, record.color_layer, vk::ImageLayout::eTransferSrcOptimal, in.color.layout,
	        vk::PipelineStageFlagBits2::eTransfer, vk::AccessFlagBits2::eNone, shaders, vk::AccessFlagBits2::eShaderRead);
	barrier(in.output.image, record.output_level, record.output_layer, in.output.layout, in.output.layout,
	        vk::PipelineStageFlagBits2::eTransfer, vk::AccessFlagBits2::eTransferWrite, shaders,
	        vk::AccessFlagBits2::eShaderRead | vk::AccessFlagBits2::eShaderWrite);
}

// KYTY_SR_TIMING=1 (diagnostic): the GPU time of the upscale and of the exposure pass, from timestamps written around
// them (three per dispatch, a ring of 16), read back 8 dispatches later; their means printed every 300.
struct Timing {
	static constexpr uint32_t Entries = 16, Stamps = 3;
	vk::Device     device;
	vk::QueryPool  pool;
	double         period_ns = 1.0;
	uint64_t       written   = 0; // (dispatches timed: the next entry)
	uint64_t       read      = 0;
	double         upscale_ms = 0.0, exposure_ms = 0.0;
	uint32_t       samples    = 0;
};
Timing* SrTiming(GraphicContext& graphics) {
	static const bool on = [] {
		const char* value = std::getenv("KYTY_SR_TIMING");
		return value != nullptr && *value == '1';
	}();
	if (!on) return nullptr;
	static Timing* timing = [&]() -> Timing* {
		vk::QueryPoolCreateInfo info {};
		info.queryType  = vk::QueryType::eTimestamp;
		info.queryCount = Timing::Entries * Timing::Stamps;
		vk::QueryPool pool;
		if (graphics.device.createQueryPool(&info, nullptr, &pool) != vk::Result::eSuccess) return nullptr;
		auto* made      = new Timing;
		made->device    = graphics.device;
		made->pool      = pool;
		made->period_ns = graphics.GetPhysicalDeviceProperties().limits.timestampPeriod;
		return made;
	}();
	return timing;
}
// GPU thread: the results of entries 8 or more dispatches old that the GPU wrote.
void ReadTiming(Timing& timing) {
	while (timing.read + 8 <= timing.written) {
		const auto entry = static_cast<uint32_t>(timing.read % Timing::Entries);
		std::array<uint64_t, Timing::Stamps> stamps {};
		if (timing.device.getQueryPoolResults(timing.pool, entry * Timing::Stamps, Timing::Stamps, sizeof(stamps), stamps.data(),
		                                      sizeof(uint64_t), vk::QueryResultFlagBits::e64) != vk::Result::eSuccess)
			break;
		timing.upscale_ms += static_cast<double>(stamps[1] - stamps[0]) * timing.period_ns / 1e6;
		timing.exposure_ms += static_cast<double>(stamps[2] - stamps[1]) * timing.period_ns / 1e6;
		++timing.read;
		if (++timing.samples == 300) {
			std::printf("Super resolution GPU: upscale %.3f ms, exposure %.3f ms (means of 300)\n", timing.upscale_ms / 300.0,
			            timing.exposure_ms / 300.0);
			std::fflush(stdout);
			timing.samples    = 0;
			timing.upscale_ms = timing.exposure_ms = 0.0;
		}
	}
}

void RunUpscale(const UpscaleRecord& record, const vk::detail::DispatchLoaderDynamic& dispatch) {
	const auto stamp = [&](uint32_t index) {
		if (record.timing == nullptr) return;
		const auto first = record.timing_entry * Timing::Stamps;
		if (index == 0) record.command.resetQueryPool(record.timing->pool, first, Timing::Stamps, dispatch);
		record.command.writeTimestamp2(vk::PipelineStageFlagBits2::eAllCommands, record.timing->pool, first + index, dispatch);
	};
	stamp(0);
	const bool upscaled = FrameGen::Upscale(record.command, record.inputs);
#ifdef KYTY_LOCAL_VULKAN_RECORDING
	LocalVulkanRecording::InvalidateReplayState(); // (what DLSS bound)
#endif
	if (!upscaled) Stretch(record, dispatch);
	stamp(1);
	ApplyExposure(record, dispatch);
	stamp(2);
#ifdef KYTY_LOCAL_VULKAN_RECORDING
	LocalVulkanRecording::InvalidateReplayState(); // (the pass's pipeline)
#endif
}

#ifdef KYTY_LOCAL_VULKAN_RECORDING
void ReplayUpscale(std::span<const LocalVulkanRecording::Segment> segments, const vk::detail::DispatchLoaderDynamic& dispatch) {
	UpscaleRecord record;
	std::memcpy(static_cast<void*>(&record), segments[0].data, sizeof(record));
	RunUpscale(record, dispatch);
}
#endif

} // namespace

void RenderExecutor::RunSuperResolution(CommandBuffer& buffer, const SuperResolution::Packet& packet) {
	EXIT_IF(buffer.IsInvalid());
	// (A hole of a speculative translation: the commit, on the GPU thread, runs it - as DispatchDirect.)
	if (Spec::Current() != nullptr) return Report("a speculative translation reached a dispatch: skipped");
	m_context.GetCommandScheduler().PopPendingOperations();
	RenderLockGuard lock(m_context.GetMutex());
	FrameGen::NoteScene(); // (the game's 3D view, as its TAA pass notes it)
	auto&                             cache = m_context.GetTextureCache();
	constexpr std::array<uint32_t, 4> slots {SlotColor, SlotMotion, SlotDepth, SlotOutput};
	std::array<TextureBinding, 4>     bindings;
	for (uint32_t i = 0; i < slots.size(); i++) {
		const auto slot    = slots[i];
		const bool storage = slot == SlotOutput;
		if ((packet.textures_given & (1u << slot)) == 0) {
			ResetBindings();
			return Report("a dispatch without its color, depth, motion or output: skipped");
		}
		ShaderTextureResource descriptor {};
		std::memcpy(descriptor.fields, packet.textures[slot], sizeof(descriptor.fields));
		ShaderRecompiler::IR::ImageResource resource {};
		resource.source         = 0x5352u + slot; // (its own key in the resolution cache)
		resource.resource_class = storage ? ShaderRecompiler::IR::ImageResourceClass::Storage
		                                  : ShaderRecompiler::IR::ImageResourceClass::Sampled;
		resource.numeric_class  = Prospero::SampledTextureNumericClass(descriptor.Format());
		resource.dimension      = ShaderRecompiler::Decoder::ImageDimension::Dim2D;
		resource.read           = !storage;
		resource.written        = storage;
		ShaderRecompiler::IR::DescriptorValue value {};
		std::copy(std::begin(descriptor.fields), std::end(descriptor.fields), value.dwords.begin());
		value.dword_count = 8;
		bindings[i]       = ResolveTexture(resource, value);
		if (bindings[i].desc.info.data.Empty()) {
			ResetBindings();
			return Report("an image the texture cache could not make (bound as null): skipped");
		}
		BindImage(bindings[i].image_id, storage);
	}
	// (As AcquireImages: the images' contents current, the output's write noted.)
	for (auto& binding: bindings) {
		auto       desc    = binding.desc;
		const bool storage = desc.type == TextureCache::BindingType::Storage;
		if (storage) desc.view_info.level_count = 1;
		binding.image_view = cache.FindTexture(binding.image_id, desc);
		auto& image        = cache.GetImage(binding.image_id);
		if (storage && !image.usage.storage) ++image.validity;
		image.usage.storage |= storage;
		image.usage.texture |= !storage;
	}
	// (Frame generation's depth and motion, as the TAA pass's: DLSS-G's and FSR 3's.)
	FrameGen::OnUpscale(bindings[2].image_id, bindings[2].desc.info.data.address, bindings[1].image_id,
		                    bindings[1].desc.info.data.address);
	// (pt1d, BB_PATHTRACING) The PS5 Pro path has no TAA dispatch (log: "its upscaler in place of the TAA"): the colour
	// this packet upscales (binding 0) is the frame's lit HDR image.
	PathTrace::NoteTaaInput(cache, std::span<const TextureBinding>(bindings.data(), 1), 0, 0);
	buffer.EndRendering();
	const auto vk_buffer = buffer.Handle();
	// (KYTY_HWRT: the frame's scene acceleration structures - the PS5 Pro path has no TAA dispatch)
	if (HwScene::Active()) HwScene::EndFrame(m_context.GetGraphics(), vk_buffer, "the PS5 Pro super-resolution packet");
	auto&      color     = cache.GetImage(bindings[0].image_id);
	auto&      motion    = cache.GetImage(bindings[1].image_id);
	auto&      depth     = cache.GetImage(bindings[2].image_id);
	auto&      output    = cache.GetImage(bindings[3].image_id);
	const auto range     = [](const TextureBinding& binding) {
        const auto& view = binding.desc.view_info;
        return ImageSubresourceRange {view.base_level, 1, view.base_layer, 1};
	};
	const auto extent = [](const TextureBinding& binding, const Image& image) {
		const auto level = binding.desc.view_info.base_level;
		return vk::Extent2D {std::max(image.info.extent.width >> level, 1u), std::max(image.info.extent.height >> level, 1u)};
	};
	// KYTY_SR_STRETCH=1 (diagnostic): the stretch where DLSS is ready too (the PS5 Pro path's picture without it).
	// KYTY_SR_EXPOSURE=0 (diagnostic): the output without the game's exposure.
	static const bool stretch = [] {
		const char* value = std::getenv("KYTY_SR_STRETCH");
		return value != nullptr && *value == '1';
	}();
	static const bool exposure = [] {
		const char* value = std::getenv("KYTY_SR_EXPOSURE");
		return value == nullptr || *value != '0';
	}();
	const bool dlss         = FrameGen::UpscalerReady() && !stretch;
	const auto depth_layout = depth.info.IsDepth() ? vk::ImageLayout::eDepthStencilReadOnlyOptimal
	                                               : vk::ImageLayout::eShaderReadOnlyOptimal;
	const auto upscale_image = [&](const TextureBinding& binding, const Image& image, vk::ImageLayout layout) {
		FrameGen::UpscaleImage out;
		out.image  = image.backing.image;
		out.view   = binding.image_view;
		out.layout = layout;
		out.format = binding.desc.view_info.format;
		out.extent = extent(binding, image);
		out.usage  = image.backing.usage;
		out.level  = binding.desc.view_info.base_level;
		out.layer  = binding.desc.view_info.base_layer;
		return out;
	};
	UpscaleRecord record;
	record.command        = vk_buffer;
	record.color_level    = bindings[0].desc.view_info.base_level;
	record.color_layer    = bindings[0].desc.view_info.base_layer;
	record.output_level   = bindings[3].desc.view_info.base_level;
	record.output_layer   = bindings[3].desc.view_info.base_layer;
	auto& inputs          = record.inputs;
	inputs.color          = upscale_image(bindings[0], color, vk::ImageLayout::eShaderReadOnlyOptimal);
	inputs.motion         = upscale_image(bindings[1], motion, vk::ImageLayout::eShaderReadOnlyOptimal);
	inputs.depth          = upscale_image(bindings[2], depth, depth_layout);
	inputs.output         = upscale_image(bindings[3], output, vk::ImageLayout::eGeneral);
	inputs.jitter_x       = Word(packet, JitterWord);
	inputs.jitter_y       = Word(packet, JitterWord + 1);
	inputs.motion_scale_x = Word(packet, MotionScaleWord);
	inputs.motion_scale_y = Word(packet, MotionScaleWord + 1);
	inputs.reset          = reinterpret_cast<const uint8_t*>(packet.parameters)[ResetByte] != 0;
	for (uint32_t i = 0; i < 16; i++) inputs.view_to_clip[i] = Word(packet, ViewToClipWord + i);
	PathTrace::NoteViewToClip(inputs.view_to_clip.data()); // (pt1, BB_PATHTRACING: the depth's distance, next frame's passes)
	inputs.near_plane = Word(packet, NearWord);
	inputs.far_plane  = Word(packet, FarWord);
	inputs.graphics   = &m_context.GetGraphics();
	// (hwrt2, KYTY_HWRT_REFL: the scene EndFrame built just above, for the reflections' ray queries)
	if (HwScene::Active()) {
		HwScene::RayScene scene;
		if (HwScene::CurrentRayScene(scene)) {
			inputs.hwrt_tlas      = scene.tlas;
			inputs.hwrt_info      = scene.info;
			inputs.hwrt_info_size = scene.size;
		}
	}
	// (rtparticles) The color's guest address (the pre-particle copy is matched to it); with KYTY_RT_PARTICLES_DEBUG the
	// game's own reactive mask slot (6), as it describes it, once.
	inputs.color_address = bindings[0].desc.info.data.address;
	if (FrameGen::RtParticlesDebug()) {
		static bool said = false;
		if (!said) {
			said = true;
			constexpr uint32_t    slot_reactive = 6;
			ShaderTextureResource reactive {};
			std::memcpy(reactive.fields, packet.textures[slot_reactive], sizeof(reactive.fields));
			if ((packet.textures_given & (1u << slot_reactive)) != 0 && !reactive.IsNull())
				std::printf("RT particles: the game's super-resolution reactive mask: slot 6 at 0x%" PRIx64 ", %ux%u, format %u, type %u\n",
				            reactive.Base40(), static_cast<uint32_t>(reactive.Width5()) + 1u, static_cast<uint32_t>(reactive.Height5()) + 1u,
				            static_cast<uint32_t>(reactive.Format()), static_cast<uint32_t>(reactive.Type()));
			else
				std::printf("RT particles: the game's super-resolution packet gives no reactive mask (slot 6: given 0x%x)\n",
				            packet.textures_given);
			std::fflush(stdout);
		}
	}
	// The exposure: the float the 1x1 32-bit float texture of slot 5 holds (the game's constants), read as a buffer.
	ShaderTextureResource exposure_texture {};
	std::memcpy(exposure_texture.fields, packet.textures[SlotExposure], sizeof(exposure_texture.fields));
	if (exposure && (packet.textures_given & (1u << SlotExposure)) != 0 && !exposure_texture.IsNull() &&
	    exposure_texture.Format() == Prospero::BufferFormat::k32Float) {
		const auto [values, offset] = m_context.GetBufferCache().ObtainBuffer(exposure_texture.Base40(), sizeof(float), false);
		const auto& pass            = Exposure(m_context.GetGraphics());
		if (values == nullptr && pass.pipeline != nullptr) {
			// (12-11, flasheo blanco) Without the game's buffer this frame used to go out without the exposure (~2.2x
			// as bright): now with the last good one (the state buffer stands in for the values, index 0xffffffff).
			SrExposicion::g_sin_bufer.fetch_add(1, std::memory_order_relaxed);
			record.exposure_buffer = vk::Buffer(pass.state);
			record.exposure_base   = 0;
			record.exposure_range  = 64;
			record.exposure_index  = 0xffffffffu;
			record.exposure_pass   = pass;
			auto view_info    = bindings[3].desc.view_info;
			view_info.usage   = vk::ImageUsageFlagBits::eSampled;
			view_info.mapping = {};
			std::scoped_lock view_lock {cache.m_lock};
			record.output_sampled = output.FindView(view_info);
		}
		if (values != nullptr) {
			const auto alignment   = m_context.GetGraphics().GetPhysicalDeviceProperties().limits.minStorageBufferOffsetAlignment;
			const auto base        = offset & ~(static_cast<uint64_t>(alignment) - 1u);
			record.exposure_buffer = values->Handle();
			record.exposure_base   = base;
			record.exposure_range  = offset - base + sizeof(float);
			record.exposure_index  = static_cast<uint32_t>((offset - base) / sizeof(float));
			record.exposure_pass   = pass;
			inputs.exposure_buffer = record.exposure_buffer;
			inputs.exposure_base   = record.exposure_base;
			inputs.exposure_range  = record.exposure_range;
			inputs.exposure_index  = record.exposure_index;
			// (A view the pass samples: the output's own, the image's to keep and destroy.)
			auto view_info    = bindings[3].desc.view_info;
			view_info.usage   = vk::ImageUsageFlagBits::eSampled;
			view_info.mapping = {};
			std::scoped_lock view_lock {cache.m_lock};
			record.output_sampled = output.FindView(view_info);
		}
	}
	const uint64_t fotograma_sr = SrExposicion::g_fotogramas.fetch_add(1, std::memory_order_relaxed);
	if (const auto& pass = record.exposure_pass; pass.pipeline != nullptr && pass.state_map != nullptr && record.output_sampled != nullptr)
		record.detector_slot = Detector::Fotograma(fotograma_sr, m_context.GetGraphics().allocator, pass.state_mem, pass.state_map);
	if (exposure && (packet.textures_given & (1u << SlotExposure)) == 0)
		SrExposicion::g_sin_ranura.fetch_add(1, std::memory_order_relaxed);
	if (const auto& pass = record.exposure_pass; pass.state_map != nullptr) {
		const auto now = static_cast<int64_t>(std::chrono::duration_cast<std::chrono::seconds>(
		                                          std::chrono::steady_clock::now().time_since_epoch())
		                                          .count());
		if (SrExposicion::g_ultimo == 0) SrExposicion::g_ultimo = now;
		if (now - SrExposicion::g_ultimo >= 10) {
			SrExposicion::g_ultimo = now;
			vmaInvalidateAllocation(m_context.GetGraphics().allocator, pass.state_mem, 0, VK_WHOLE_SIZE);
			float last = 0.0f, mn = 0.0f, mx = 0.0f;
			std::memcpy(&last, pass.state_map, 4);
			std::memcpy(&mn, pass.state_map + 4, 4);
			std::memcpy(&mx, pass.state_map + 5, 4);
			std::printf("[sr-exposicion] %llu fot (acumulado): exposicion del juego ultima %.4f (min %.4f, max %.4f) | fotogramas "
			            "que antes salian SIN exposicion (~2.2x mas claros = flasheo blanco), ahora con la ultima buena: valor "
			            "invalido %u, sin bufer %llu | saltos >1.5x de un fotograma a otro %u | sin ranura de exposicion (como "
			            "siempre) %llu\n",
			            static_cast<unsigned long long>(SrExposicion::g_fotogramas.load()), last, mn, mx, pass.state_map[1],
			            static_cast<unsigned long long>(SrExposicion::g_sin_bufer.load()), pass.state_map[3],
			            static_cast<unsigned long long>(SrExposicion::g_sin_ranura.load()));
			std::fflush(stdout);
		}
	}
	if (static std::atomic<uint32_t> reports {0}; reports.fetch_add(1, std::memory_order_relaxed) < 2) {
		static const char* const upscaler_name = [] {
			const char* value = std::getenv("KYTY_UPSCALER");
			const std::string kind = value != nullptr ? value : "";
			return kind == "xess" ? "XeSS" : kind == "fsr" ? "FSR 3.1" : kind == "fsr4" ? "AMD FSR 4" : "DLSS";
		}();
		std::printf("Super resolution: %s, the game's exposure %s\n", dlss ? upscaler_name : "stretch",
		            record.exposure_pass.pipeline != nullptr ? "applied" : "not applied");
		std::fflush(stdout);
	}
	if (auto* timing = SrTiming(m_context.GetGraphics()); timing != nullptr && dlss) {
		ReadTiming(*timing);
		record.timing       = timing;
		record.timing_entry = static_cast<uint32_t>(timing->written++ % Timing::Entries);
	}
	// KYTY_SSR with KYTY_SSR_GBUF: the G-buffer target holding roughness, sampled read only (its contents untouched).
	Image*                 ssr_material = nullptr;
	ImageSubresourceRange  ssr_range {};
	if (dlss && FrameGen::SsrPassWanted()) {
		FrameGen::SsrTarget target;
		int                 channel = -1;
		bool                gloss   = false;
		if (FrameGen::SsrMaterial(target, channel, gloss)) {
			Image* image = cache.TryGetImage(target.id);
			if (image != nullptr && image->info.data.address == target.address && target.width == inputs.color.extent.width &&
			    target.height == inputs.color.extent.height && image != &color && image != &depth && image != &motion &&
			    image != &output && !image->info.IsDepth()) {
				auto view_info        = target.view;
				view_info.usage       = vk::ImageUsageFlagBits::eSampled;
				view_info.mapping     = {};
				view_info.level_count = 1;
				view_info.layer_count = 1;
				view_info.type        = vk::ImageViewType::e2D;
				vk::ImageView view    = nullptr;
				{
					std::scoped_lock view_lock {cache.m_lock};
					view = image->FindView(view_info);
				}
				if (view != nullptr) {
					inputs.material.image   = image->backing.image;
					inputs.material.view    = view;
					inputs.material.layout  = vk::ImageLayout::eShaderReadOnlyOptimal;
					inputs.material.format  = view_info.format;
					inputs.material.extent  = {target.width, target.height};
					inputs.material.usage   = image->backing.usage;
					inputs.material.level   = view_info.base_level;
					inputs.material.layer   = view_info.base_layer;
					inputs.material_channel = channel;
					inputs.material_gloss   = gloss;
					ssr_material            = image;
					ssr_range               = ImageSubresourceRange {view_info.base_level, 1, view_info.base_layer, 1};
				}
			}
		}
	}
	// KYTY_SSR: the packed (R32_UINT) G-buffer layers, sampled read only (normals / roughness decoded in ssr.comp).
	std::array<Image*, 4>                packed_images {};
	std::array<ImageSubresourceRange, 4> packed_ranges {};
	if (dlss && FrameGen::SsrPassWanted()) {
		std::array<FrameGen::SsrTarget, 4> targets {};
		const uint32_t                     n = FrameGen::SsrPackedTargets(targets);
		for (uint32_t i = 0; i < n; ++i) {
			const auto& target = targets[i];
			Image*      image  = cache.TryGetImage(target.id);
			if (image == nullptr || image->info.data.address != target.address || target.width != inputs.color.extent.width ||
			    target.height != inputs.color.extent.height || image == &color || image == &depth || image == &motion ||
			    image == &output || image->info.IsDepth() || image == ssr_material)
				break;
			auto view_info        = target.view;
			view_info.format      = vk::Format::eR32Uint;
			view_info.usage       = vk::ImageUsageFlagBits::eSampled;
			view_info.mapping     = {};
			view_info.level_count = 1;
			view_info.layer_count = 1;
			view_info.type        = vk::ImageViewType::e2D;
			vk::ImageView view    = nullptr;
			{
				std::scoped_lock view_lock {cache.m_lock};
				view = image->FindView(view_info);
			}
			if (view == nullptr) break;
			auto& p    = inputs.packed[i];
			p.image    = image->backing.image;
			p.view     = view;
			p.layout   = vk::ImageLayout::eShaderReadOnlyOptimal;
			p.format   = vk::Format::eR32Uint;
			p.extent   = {target.width, target.height};
			p.usage    = image->backing.usage;
			p.level    = view_info.base_level;
			p.layer    = view_info.base_layer;
			packed_images[i]    = image;
			packed_ranges[i]    = ImageSubresourceRange {view_info.base_level, 1, view_info.base_layer, 1};
			inputs.packed_count = i + 1;
		}
	}
	if (dlss) {
		color.Transit(vk::ImageLayout::eShaderReadOnlyOptimal, vk::AccessFlagBits2::eShaderRead, range(bindings[0]), vk_buffer);
		for (uint32_t i = 0; i < inputs.packed_count; ++i)
			packed_images[i]->Transit(vk::ImageLayout::eShaderReadOnlyOptimal, vk::AccessFlagBits2::eShaderRead, packed_ranges[i],
			                          vk_buffer);
		if (ssr_material != nullptr)
			ssr_material->Transit(vk::ImageLayout::eShaderReadOnlyOptimal, vk::AccessFlagBits2::eShaderRead, ssr_range, vk_buffer);
		motion.Transit(vk::ImageLayout::eShaderReadOnlyOptimal, vk::AccessFlagBits2::eShaderRead, range(bindings[1]), vk_buffer);
		depth.Transit(depth_layout, vk::AccessFlagBits2::eShaderRead, range(bindings[2]), vk_buffer);
		output.Transit(vk::ImageLayout::eGeneral, vk::AccessFlagBits2::eShaderRead | vk::AccessFlagBits2::eShaderWrite,
		               range(bindings[3]), vk_buffer);
#ifdef KYTY_LOCAL_VULKAN_RECORDING
		const LocalVulkanRecording::Segment segment {&record, sizeof(record)};
		if (!LocalVulkanRecording::EnqueuePacket(ReplayUpscale, {&segment, 1}))
			LocalVulkanRecording::ReplayInline(ReplayUpscale, {&segment, 1});
#else
		RunUpscale(record, VULKAN_HPP_DEFAULT_DISPATCHER);
#endif
		buffer.InvalidateGraphicsState(); // (what DLSS bound)
	} else {
		// No DLSS: the input stretched to the output (no anti-aliasing), then the exposure.
		if (static bool said = false; !said && FrameGen::SsgiWanted()) {
			said = true;
			std::printf("SSGI: skipped (no upscaler active: it runs only before DLSS / XeSS / FSR)\n");
			std::fflush(stdout);
		}
		color.Transit(vk::ImageLayout::eTransferSrcOptimal, vk::AccessFlagBits2::eTransferRead, range(bindings[0]), vk_buffer);
		output.Transit(vk::ImageLayout::eTransferDstOptimal, vk::AccessFlagBits2::eTransferWrite, range(bindings[3]), vk_buffer);
		vk::ImageBlit blit {};
		blit.srcSubresource = {vk::ImageAspectFlagBits::eColor, record.color_level, record.color_layer, 1};
		blit.srcOffsets[1]  = vk::Offset3D {static_cast<int32_t>(inputs.color.extent.width),
		                                    static_cast<int32_t>(inputs.color.extent.height), 1};
		blit.dstSubresource = {vk::ImageAspectFlagBits::eColor, record.output_level, record.output_layer, 1};
		blit.dstOffsets[1]  = vk::Offset3D {static_cast<int32_t>(inputs.output.extent.width),
		                                    static_cast<int32_t>(inputs.output.extent.height), 1};
		vk_buffer.blitImage(color.backing.image, vk::ImageLayout::eTransferSrcOptimal, output.backing.image,
		                    vk::ImageLayout::eTransferDstOptimal, 1, &blit, vk::Filter::eLinear);
		output.Transit(vk::ImageLayout::eGeneral, vk::AccessFlagBits2::eShaderRead | vk::AccessFlagBits2::eShaderWrite,
		               range(bindings[3]), vk_buffer);
		ApplyExposure(record, VULKAN_HPP_DEFAULT_DISPATCHER);
	}
	// (KYTY_HWRT_DEBUG: the ray query view over the upscaled output)
	if (HwScene::Active())
		HwScene::DebugView(m_context.GetGraphics(), vk_buffer, bindings[3].image_view, output.backing.format, extent(bindings[3], output));
	ResetBindings();
}

} // namespace Libs::Graphics
