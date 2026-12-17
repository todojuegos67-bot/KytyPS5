// Traído de todojuegos67-bot/kytyps5 (GPL-2): KYTY_SSGI (frame-gen.cpp SsgiApply / ssgi.comp), como módulo aparte.
// Diferencias con el original: sin cache de pases, sin RtFlicker, sin las partículas RT (KYTY_RT_PARTICLES: sin la
// copia de antes de las partículas, bandera 4 apagada, sin máscara reactiva). El albedo de la luz emisiva sale de
// gbuf-captura (capa 0 del G-buffer). Tope de VRAM como vram-prop (efectos-comun.h).
#include "local/ssgi.h"

#include "graphics/presentation/videoOut.h"
#include "gpu_tiler_shaders/ssgi_spv.h"
#include "local/efectos-comun.h"
#include "local/gbuf-captura.h"

#include <bit>
#include <chrono>
#include <cstring>

namespace Libs::Graphics::FrameGen {
namespace {
using namespace Efectos;

struct Push { // ssgi.comp Push (128 bytes)
	float   proj[4];
	float   depth_map[4];
	float   motion[4];
	float   trace[4];
	int32_t misc[4];
	float   extra[4];
	float   emis[4];
	int32_t emisc[4];
};
static_assert(sizeof(Push) == 128);

constexpr uint32_t Bindings    = 17;
constexpr uint32_t Cells       = 32 * 18;
constexpr uint32_t LightsBytes = 64 + Cells * 4 + Cells * 48;
constexpr uint32_t StatWords   = 8;

vk::DescriptorType DescType(uint32_t i) {
	if (i == 13 || i == 14) return vk::DescriptorType::eStorageBuffer;
	if (i == 7 || i == 8 || i == 10 || i == 16) return vk::DescriptorType::eStorageImage;
	return vk::DescriptorType::eCombinedImageSampler;
}

struct State {
	vk::DescriptorSetLayout set_layout = nullptr;
	vk::PipelineLayout      layout     = nullptr;
	vk::Pipeline            pipeline   = nullptr;
	vk::Sampler             point = nullptr, linear = nullptr;
	bool                    failed = false, refused = false;
	vk::Extent2D            render {}, trace {};
	int                     level = 0;
	Image                   raw, tmp_a, tmp_b, out, history[2], gbuf[2], moments[2], var_a, var_b, gihist[2];
	Image                   emi_raw, emi_tmp, emi_hist[2], emi_mom[2];
	bool                    emi_on = false;
	Image                   dummy_u;
	VkBuffer                lights = VK_NULL_HANDLE, readback = VK_NULL_HANDLE;
	VmaAllocation           lights_mem = nullptr, readback_mem = nullptr;
	const uint32_t*         readback_map = nullptr;
	bool                    dummy_ready = false;
	double                  em_acc[8] {};
	uint32_t                em_frames = 0, em_gbuf_frames = 0;
	std::chrono::steady_clock::time_point em_last = std::chrono::steady_clock::now();
	uint32_t                frame = 0;
	bool                    history_valid = false;
	vk::QueryPool           pool = nullptr;
	double                  period_ns = 1.0;
	uint64_t                written = 0, read = 0;
	double                  ms_sum = 0.0;
	uint32_t                ms_n = 0;
} g;

std::array<Image*, 14> Main() {
	return {&g.raw, &g.tmp_a, &g.tmp_b, &g.out, &g.history[0], &g.history[1], &g.gbuf[0], &g.gbuf[1], &g.moments[0], &g.moments[1],
	        &g.var_a, &g.var_b, &g.gihist[0], &g.gihist[1]};
}
std::array<Image*, 6> Emis() { return {&g.emi_raw, &g.emi_tmp, &g.emi_hist[0], &g.emi_hist[1], &g.emi_mom[0], &g.emi_mom[1]}; }

float Emissive() {
	static const float strength = SsgiLevel() <= 0 ? 0.0f : EnvF("KYTY_SSGI_EMISSIVE", SsgiLevel() >= 2 ? 1.0f : 0.0f, 4.0f);
	return strength;
}

bool MakeBuf(GraphicContext& graphics, VkDeviceSize size, VkBufferUsageFlags usage, bool host, VkBuffer& buf, VmaAllocation& mem, void** map) {
	VkBufferCreateInfo buffer {VK_STRUCTURE_TYPE_BUFFER_CREATE_INFO};
	buffer.size  = size;
	buffer.usage = usage;
	VmaAllocationCreateInfo info {};
	info.usage = host ? VMA_MEMORY_USAGE_AUTO_PREFER_HOST : VMA_MEMORY_USAGE_AUTO_PREFER_DEVICE;
	if (host) info.flags = VMA_ALLOCATION_CREATE_HOST_ACCESS_RANDOM_BIT | VMA_ALLOCATION_CREATE_MAPPED_BIT;
	VmaAllocationInfo mapped {};
	if (vmaCreateBuffer(graphics.allocator, &buffer, &info, &buf, &mem, &mapped) != VK_SUCCESS) {
		buf = VK_NULL_HANDLE;
		return false;
	}
	if (map != nullptr) *map = mapped.pMappedData;
	return true;
}

bool EnsurePipeline(GraphicContext& graphics) {
	if (g.pipeline != nullptr) return true;
	if (g.failed) return false;
	g.failed          = true;
	const auto device = graphics.device;
	std::array<vk::DescriptorSetLayoutBinding, Bindings> bindings {};
	for (uint32_t i = 0; i < Bindings; ++i) {
		bindings[i].binding         = i;
		bindings[i].descriptorType  = DescType(i);
		bindings[i].descriptorCount = 1;
		bindings[i].stageFlags      = vk::ShaderStageFlagBits::eCompute;
	}
	vk::DescriptorSetLayoutCreateInfo set_info {};
	set_info.flags        = vk::DescriptorSetLayoutCreateFlagBits::ePushDescriptorKHR;
	set_info.bindingCount = Bindings;
	set_info.pBindings    = bindings.data();
	if (device.createDescriptorSetLayout(&set_info, nullptr, &g.set_layout) != vk::Result::eSuccess) return false;
	vk::PushConstantRange        push {vk::ShaderStageFlagBits::eCompute, 0, sizeof(Push)};
	vk::PipelineLayoutCreateInfo layout_info {};
	layout_info.setLayoutCount         = 1;
	layout_info.pSetLayouts            = &g.set_layout;
	layout_info.pushConstantRangeCount = 1;
	layout_info.pPushConstantRanges    = &push;
	if (device.createPipelineLayout(&layout_info, nullptr, &g.layout) != vk::Result::eSuccess) return false;
	vk::ShaderModuleCreateInfo module_info {};
	module_info.codeSize    = sizeof(SSGI_SPV);
	module_info.pCode       = SSGI_SPV;
	vk::ShaderModule module = nullptr;
	if (device.createShaderModule(&module_info, nullptr, &module) != vk::Result::eSuccess) return false;
	vk::ComputePipelineCreateInfo pipeline_info {};
	pipeline_info.stage.stage  = vk::ShaderStageFlagBits::eCompute;
	pipeline_info.stage.module = module;
	pipeline_info.stage.pName  = "main";
	pipeline_info.layout       = g.layout;
	const auto created = device.createComputePipelines(vk::PipelineCache {}, 1, &pipeline_info, nullptr, &g.pipeline);
	device.destroyShaderModule(module, nullptr);
	if (created != vk::Result::eSuccess) {
		g.pipeline = nullptr;
		return false;
	}
	for (int k = 0; k < 2; ++k) {
		vk::SamplerCreateInfo sampler {};
		sampler.magFilter    = k == 0 ? vk::Filter::eNearest : vk::Filter::eLinear;
		sampler.minFilter    = sampler.magFilter;
		sampler.addressModeU = vk::SamplerAddressMode::eClampToEdge;
		sampler.addressModeV = vk::SamplerAddressMode::eClampToEdge;
		sampler.addressModeW = vk::SamplerAddressMode::eClampToEdge;
		if (device.createSampler(&sampler, nullptr, k == 0 ? &g.point : &g.linear) != vk::Result::eSuccess) return false;
	}
	if (!MakeBuf(graphics, LightsBytes, VK_BUFFER_USAGE_STORAGE_BUFFER_BIT | VK_BUFFER_USAGE_TRANSFER_DST_BIT | VK_BUFFER_USAGE_TRANSFER_SRC_BIT,
	             false, g.lights, g.lights_mem, nullptr))
		return false;
	void* map = nullptr;
	if (MakeBuf(graphics, 4 * StatWords * 4, VK_BUFFER_USAGE_TRANSFER_DST_BIT, true, g.readback, g.readback_mem, &map))
		g.readback_map = static_cast<const uint32_t*>(map);
	if (!MakeImage(graphics, vk::Format::eR32Uint, {1, 1}, g.dummy_u, false)) return false;
	vk::QueryPoolCreateInfo query {};
	query.queryType  = vk::QueryType::eTimestamp;
	query.queryCount = 16;
	if (device.createQueryPool(&query, nullptr, &g.pool) != vk::Result::eSuccess) g.pool = nullptr;
	g.period_ns = graphics.GetPhysicalDeviceProperties().limits.timestampPeriod;
	g.failed    = false;
	return true;
}

bool EnsureImages(GraphicContext& graphics, vk::Extent2D render, int level) {
	if (g.out.image != VK_NULL_HANDLE && g.render == render && g.level == level) return true;
	if (g.refused && g.render == render && g.level == level) return false;
	for (auto* img: Main()) FreeImage(graphics, *img);
	for (auto* img: Emis()) FreeImage(graphics, *img);
	g.render = render, g.level = level, g.emi_on = false;
	const vk::Extent2D trace = level >= 2 ? render : vk::Extent2D {std::max(render.width / 2, 1u), std::max(render.height / 2, 1u)};
	const uint64_t     px_r = static_cast<uint64_t>(render.width) * render.height, px_t = static_cast<uint64_t>(trace.width) * trace.height;
	const bool         emis = Emissive() > 0.0f;
	const uint64_t     need = (3 * px_r + 11 * px_t + (emis ? 6 * px_t : 0)) * 8ull;
	g.refused               = !FitsVram(graphics, need, "SSGI");
	if (g.refused) return false;
	bool ok = MakeImage(graphics, vk::Format::eR16G16B16A16Sfloat, render, g.out);
	for (auto* img: {&g.raw, &g.tmp_a, &g.tmp_b, &g.history[0], &g.history[1], &g.gbuf[0], &g.gbuf[1], &g.moments[0], &g.moments[1], &g.var_a,
	                 &g.var_b})
		ok = ok && MakeImage(graphics, vk::Format::eR16G16B16A16Sfloat, trace, *img);
	for (auto* img: {&g.gihist[0], &g.gihist[1]}) ok = ok && MakeImage(graphics, vk::Format::eR16G16B16A16Sfloat, render, *img);
	if (ok && emis) {
		bool e = true;
		for (auto* img: Emis()) e = e && MakeImage(graphics, vk::Format::eR16G16B16A16Sfloat, trace, *img);
		if (!e) {
			for (auto* img: Emis()) FreeImage(graphics, *img);
			std::printf("[efectos] SSGI: luz emisiva apagada (no se pudieron crear sus imágenes)\n");
			std::fflush(stdout);
		}
		g.emi_on = e;
	}
	if (!ok) {
		for (auto* img: Main()) FreeImage(graphics, *img);
		for (auto* img: Emis()) FreeImage(graphics, *img);
		g.refused = true;
		std::printf("[efectos] SSGI: apagado (no se pudieron crear sus imágenes)\n");
		std::fflush(stdout);
		return false;
	}
	g.trace         = trace;
	g.history_valid = false;
	return true;
}

void ReadTiming(GraphicContext& graphics) {
	while (g.pool != nullptr && g.read + 4 <= g.written) {
		const auto              entry = static_cast<uint32_t>(g.read % 8);
		std::array<uint64_t, 2> stamps {};
		if (graphics.device.getQueryPoolResults(g.pool, entry * 2, 2, sizeof(stamps), stamps.data(), sizeof(uint64_t),
		                                        vk::QueryResultFlagBits::e64) != vk::Result::eSuccess)
			break;
		g.ms_sum += static_cast<double>(stamps[1] - stamps[0]) * g.period_ns / 1e6;
		++g.ms_n;
		++g.read;
	}
}

void EmisStats(bool have_gbuf) {
	if (g.readback_map == nullptr) return;
	if (g.frame >= 4) {
		const uint32_t* w = g.readback_map + ((g.frame + 1) % 4) * StatWords;
		for (uint32_t i = 0; i < StatWords; ++i) g.em_acc[i] += static_cast<double>(w[i]);
		++g.em_frames;
		if (have_gbuf) ++g.em_gbuf_frames;
	}
	const auto now = std::chrono::steady_clock::now();
	if (now - g.em_last < std::chrono::seconds(10) || g.em_frames == 0) return;
	const double* a = g.em_acc;
	std::printf("[efectos] SSGI emisiva: %.2f %% píxeles emisivos, %.1f luces por fotograma, %.1f %% píxeles iluminados, albedo del "
	            "G-buffer %u/%u fotogramas\n",
	            a[2] > 0 ? 100.0 * a[3] / a[2] : 0.0, a[0] / g.em_frames, a[4] > 0 ? 100.0 * a[5] / a[4] : 0.0, g.em_gbuf_frames, g.em_frames);
	std::fflush(stdout);
	for (double& v: g.em_acc) v = 0.0;
	g.em_frames = g.em_gbuf_frames = 0;
	g.em_last = now;
}

} // namespace

int SsgiLevel() {
	static const int level = [] {
		const char* v = std::getenv("KYTY_SSGI");
		return v != nullptr && *v != '\0' ? std::clamp(std::atoi(v), 0, 3) : 0;
	}();
	return level;
}

void SsgiTakeTiming(double& ms, uint32_t& n) {
	ms = g.ms_n > 0 ? g.ms_sum / g.ms_n : 0.0, n = g.ms_n;
	g.ms_sum = 0.0, g.ms_n = 0;
}

bool SsgiApply(vk::CommandBuffer command, UpscaleInputs& inputs, GraphicContext* graphics) {
	const int level = SsgiLevel();
	if (level == 0) return false;
	if (graphics == nullptr || command == nullptr) return false;
	if (VideoOut::MoviePlaying()) {
		g.history_valid = false;
		return false;
	}
	const auto& color = inputs.color;
	if (color.view == nullptr || inputs.depth.view == nullptr || inputs.motion.view == nullptr || color.extent.width < 16 ||
	    color.extent.height < 16 || inputs.depth.extent != color.extent)
		return false;
	const auto& m = inputs.view_to_clip;
	if (!std::all_of(m.begin(), m.end(), [](float v) { return std::isfinite(v); })) return false;
	if (!EnsurePipeline(*graphics) || !EnsureImages(*graphics, color.extent, level)) {
		static bool said = false;
		if (!said && !g.refused) {
			said = true;
			std::printf("[efectos] SSGI: apagado (no se pudo crear su pipeline)\n");
			std::fflush(stdout);
		}
		return false;
	}
	const float intensity = EnvF("KYTY_SSGI_INTENSITY", level >= 3 ? 1.25f : level >= 2 ? 1.1f : 0.85f, 4.0f);
	const float ao        = EnvF("KYTY_SSGI_AO", 0.25f, 1.0f);
	Push        push {};
	const bool  have_proj = m[0] != 0.0f && m[5] != 0.0f && (m[11] != 0.0f || m[15] != 0.0f);
	if (have_proj) {
		push.proj[0] = m[0], push.proj[1] = m[5], push.proj[2] = m[8], push.proj[3] = m[9];
		push.depth_map[0] = m[10], push.depth_map[1] = m[14], push.depth_map[2] = m[11], push.depth_map[3] = m[15];
	} else {
		const float f  = 1.0f / std::tan(0.5f * 1.0472f);
		const float ar = static_cast<float>(color.extent.width) / static_cast<float>(color.extent.height);
		push.proj[0] = f / ar, push.proj[1] = f;
		push.depth_map[1] = inputs.near_plane, push.depth_map[2] = 1.0f;
	}
	push.motion[0] = inputs.motion_scale_x, push.motion[1] = inputs.motion_scale_y;
	push.motion[2] = static_cast<float>(color.extent.width), push.motion[3] = static_cast<float>(color.extent.height);
	push.trace[0] = static_cast<float>(g.trace.width), push.trace[1] = static_cast<float>(g.trace.height);
	push.trace[2] = intensity, push.trace[3] = ao;
	push.extra[1] = level >= 3 ? 4.0f : 3.5f, push.extra[2] = 0.45f;
	const bool emissive = g.emi_on;
	GbufCopy   gb;
	const bool have_albedo   = emissive && GbufGet(gb) && gb.extent == color.extent && gb.views[0] != nullptr;
	const bool game_exposure = inputs.exposure_buffer != nullptr && inputs.exposure_range >= sizeof(float);
	if (emissive) {
		push.emis[0]  = Emissive() * 3.0f;
		push.emis[1]  = std::max(EnvF("KYTY_SSGI_EMISSIVE_LUM", 1.5f, 100.0f), 0.05f);
		push.emis[2]  = std::max(EnvF("KYTY_SSGI_EMISSIVE_RATIO", 12.0f, 1000.0f), 1.0f);
		push.emis[3]  = std::max(EnvF("KYTY_SSGI_EMISSIVE_RANGE", 8.0f, 50.0f), 0.5f);
		push.emisc[0] = 1 | (have_albedo ? 2 : 0);
		push.emisc[1] = game_exposure ? static_cast<int32_t>(inputs.exposure_index) : 1;
		push.emisc[2] = static_cast<int32_t>(EnvF("KYTY_SSGI_EMISSIVE_VIEW", 0.0f, 2.0f));
	}
	{
		static bool said = false;
		if (!said) {
			said = true;
			std::printf("[efectos] SSGI: encendido (nivel %d, %ux%u para %ux%u, intensidad %g, ao %g, luz emisiva %s)%s\n", level, g.trace.width,
			            g.trace.height, color.extent.width, color.extent.height, intensity, ao,
			            !emissive ? "apagada" : have_albedo ? "con albedo del G-buffer" : "solo luminancia hasta que llegue la copia del G-buffer",
			            have_proj ? "" : " (sin proyección: 60 grados)");
			std::fflush(stdout);
		}
	}
	ReadTiming(*graphics);
	if (emissive) EmisStats(have_albedo);
	const auto entry = static_cast<uint32_t>(g.written % 8);
	const bool timed = g.pool != nullptr;
	if (timed) {
		command.resetQueryPool(g.pool, entry * 2, 2);
		command.writeTimestamp2(vk::PipelineStageFlagBits2::eAllCommands, g.pool, entry * 2);
	}
	for (auto* img: Main()) ToGeneral(command, *img);
	if (emissive)
		for (auto* img: Emis()) ToGeneral(command, *img);
	Barrier(command, vk::PipelineStageFlagBits2::eAllCommands, vk::AccessFlagBits2::eMemoryRead | vk::AccessFlagBits2::eMemoryWrite,
	        vk::PipelineStageFlagBits2::eTransfer, vk::AccessFlagBits2::eTransferWrite);
	if (!g.dummy_ready) {
		g.dummy_ready = true;
		ToGeneral(command, g.dummy_u);
		vk::ClearColorValue zero {};
		zero.uint32 = std::array<uint32_t, 4> {0, 0, 0, 0};
		const vk::ImageSubresourceRange whole {vk::ImageAspectFlagBits::eColor, 0, 1, 0, 1};
		command.clearColorImage(vk::Image(g.dummy_u.image), vk::ImageLayout::eGeneral, &zero, 1, &whole);
	}
	{ // (la cabecera de las luces: lista y contadores a 0, palabra 1 = 1.0 de exposición por defecto)
		std::array<uint32_t, 16> hdr {};
		hdr[1] = std::bit_cast<uint32_t>(1.0f);
		command.updateBuffer(vk::Buffer(g.lights), 0, sizeof(hdr), hdr.data());
	}
	Barrier(command, vk::PipelineStageFlagBits2::eAllCommands, vk::AccessFlagBits2::eMemoryRead | vk::AccessFlagBits2::eMemoryWrite,
	        vk::PipelineStageFlagBits2::eComputeShader, vk::AccessFlagBits2::eShaderRead | vk::AccessFlagBits2::eShaderWrite);
	const uint32_t cur  = g.frame & 1u;
	const uint32_t prev = cur ^ 1u;
	push.misc[1] = static_cast<int32_t>(g.frame);
	push.misc[2] = level;
	push.misc[3] = (inputs.reset ? 1 : 0) | (g.history_valid ? 2 : 0);
	command.bindPipeline(vk::PipelineBindPoint::eCompute, g.pipeline);
	const auto   gen     = vk::ImageLayout::eGeneral;
	const Image* aux_in  = &g.moments[prev];
	const Image* aux_out = &g.moments[cur];
	const auto   run     = [&](int mode, const Image& a, const Image& b, const Image& out, const Image& gout, float step, vk::Extent2D size) {
        const vk::Sampler       lin = g.linear, pt = g.point;
        vk::DescriptorImageInfo infos[Bindings] {};
        infos[0]  = {lin, color.view, color.layout};
        infos[1]  = {pt, inputs.depth.view, inputs.depth.layout};
        infos[2]  = {pt, inputs.motion.view, inputs.motion.layout};
        infos[3]  = {lin, a.view, gen};
        infos[4]  = {lin, b.view, gen};
        infos[5]  = {pt, g.gbuf[cur].view, gen};
        infos[6]  = {pt, g.gbuf[prev].view, gen};
        infos[7]  = {nullptr, out.view, gen};
        infos[8]  = {nullptr, gout.view, gen};
        infos[9]  = {lin, aux_in->view, gen};
        infos[10] = {nullptr, aux_out->view, gen};
        infos[11] = {lin, emissive ? g.emi_tmp.view : a.view, gen};
        infos[12] = have_albedo ? vk::DescriptorImageInfo {pt, gb.views[0], vk::ImageLayout::eShaderReadOnlyOptimal}
                                : vk::DescriptorImageInfo {pt, g.dummy_u.view, gen};
        infos[15] = {pt, color.view, color.layout}; // (sin la copia de antes de las partículas: bandera 4 apagada)
        infos[16] = {nullptr, out.view, gen};       // (sin máscara reactiva: el modo 6 no se graba)
        const vk::DescriptorBufferInfo lights_info {vk::Buffer(g.lights), 0, VK_WHOLE_SIZE};
        const vk::DescriptorBufferInfo exposure_info =
            emissive && game_exposure ? vk::DescriptorBufferInfo {inputs.exposure_buffer, inputs.exposure_base, inputs.exposure_range}
                                      : lights_info;
        vk::WriteDescriptorSet writes[Bindings] {};
        for (uint32_t i = 0; i < Bindings; ++i) {
            auto& w           = writes[i];
            w.dstBinding      = i;
            w.descriptorCount = 1;
            w.descriptorType  = DescType(i);
            if (i == 13) w.pBufferInfo = &lights_info;
            else if (i == 14) w.pBufferInfo = &exposure_info;
            else w.pImageInfo = &infos[i];
        }
        push.misc[0]  = mode;
        push.extra[0] = step;
        command.pushDescriptorSetKHR(vk::PipelineBindPoint::eCompute, g.layout, 0, Bindings, writes);
        command.pushConstants(g.layout, vk::ShaderStageFlagBits::eCompute, 0, sizeof(push), &push);
        if (mode == 5) command.dispatch(32, 18, 1);
        else command.dispatch((size.width + 7) / 8, (size.height + 7) / 8, 1);
        Barrier(command, vk::PipelineStageFlagBits2::eComputeShader, vk::AccessFlagBits2::eShaderStorageWrite,
                vk::PipelineStageFlagBits2::eComputeShader, vk::AccessFlagBits2::eShaderRead | vk::AccessFlagBits2::eShaderWrite);
	};
	if (emissive) {
		run(5, g.tmp_a, g.tmp_b, g.raw, g.tmp_b, 0.0f, g.render);
		aux_out = &g.emi_raw;
	}
	run(0, g.tmp_a, g.tmp_b, g.raw, g.gbuf[cur], 0.0f, g.trace);
	aux_in = &g.moments[prev], aux_out = &g.moments[cur];
	run(1, g.raw, g.history[prev], g.tmp_a, g.tmp_b, 0.0f, g.trace);
	aux_in = &g.moments[cur], aux_out = &g.var_a;
	run(2, g.tmp_a, g.raw, g.history[cur], g.tmp_b, 1.0f, g.trace);
	aux_in = &g.var_a, aux_out = &g.var_b;
	run(2, g.history[cur], g.raw, g.tmp_b, g.raw, 2.0f, g.trace);
	aux_in = &g.var_b, aux_out = &g.var_a;
	run(2, g.tmp_b, g.raw, g.tmp_a, g.raw, 4.0f, g.trace);
	const Image* final_gi = &g.tmp_a;
	if (level >= 3) {
		aux_in = &g.var_a, aux_out = &g.var_b;
		run(2, g.tmp_a, g.raw, g.tmp_b, g.raw, 8.0f, g.trace);
		final_gi = &g.tmp_b;
	}
	if (emissive) {
		aux_in = &g.emi_mom[prev], aux_out = &g.emi_mom[cur];
		run(1, g.emi_raw, g.emi_hist[prev], g.emi_tmp, g.emi_raw, 0.0f, g.trace);
		aux_in = &g.emi_mom[cur], aux_out = &g.var_a;
		run(2, g.emi_tmp, g.emi_raw, g.emi_hist[cur], g.emi_raw, 1.0f, g.trace);
		aux_in = &g.var_a, aux_out = &g.var_b;
		run(2, g.emi_hist[cur], g.emi_raw, g.emi_tmp, g.emi_raw, 2.0f, g.trace);
	}
	aux_in = &g.var_a, aux_out = &g.var_b;
	run(4, *final_gi, g.gihist[prev], g.out, g.gihist[cur], 0.0f, g.render);
	Barrier(command, vk::PipelineStageFlagBits2::eComputeShader, vk::AccessFlagBits2::eShaderStorageWrite, vk::PipelineStageFlagBits2::eAllCommands,
	        vk::AccessFlagBits2::eMemoryRead);
	if (emissive && g.readback != VK_NULL_HANDLE) {
		const vk::BufferCopy region {0, (g.frame % 4) * StatWords * 4, StatWords * 4};
		command.copyBuffer(vk::Buffer(g.lights), vk::Buffer(g.readback), 1, &region);
		Barrier(command, vk::PipelineStageFlagBits2::eTransfer, vk::AccessFlagBits2::eTransferWrite, vk::PipelineStageFlagBits2::eHost,
		        vk::AccessFlagBits2::eHostRead);
	}
	if (timed) {
		command.writeTimestamp2(vk::PipelineStageFlagBits2::eAllCommands, g.pool, entry * 2 + 1);
		++g.written;
	}
	++g.frame;
	g.history_valid     = true;
	inputs.color.image  = vk::Image(g.out.image);
	inputs.color.view   = g.out.view;
	inputs.color.layout = vk::ImageLayout::eGeneral;
	inputs.color.format = vk::Format::eR16G16B16A16Sfloat;
	inputs.color.usage  = vk::ImageUsageFlagBits::eSampled | vk::ImageUsageFlagBits::eStorage | vk::ImageUsageFlagBits::eTransferSrc |
	                     vk::ImageUsageFlagBits::eTransferDst;
	inputs.color.base_level   = 0;
	inputs.color.base_layer   = 0;
	inputs.color.image_format = vk::Format::eUndefined;
	return true;
}

} // namespace Libs::Graphics::FrameGen
