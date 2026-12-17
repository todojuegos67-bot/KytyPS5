// Traído de todojuegos67-bot/kytyps5 (GPL-2): KYTY_GTAO (frame-gen.cpp GtaoApply / gtao.comp), como módulo aparte al
// estilo de dof.cpp. Diferencias con el original: sin cache de pases (pipeline cache nula), sin RtFlicker, sin la copia
// del G-buffer (normales de la profundidad, oclusión especular apagada: sus entradas son sustitutos y sus banderas 0),
// sin KYTY_HWRT_AO. Tope de VRAM: antes de crear las imágenes se mira el presupuesto de VMA (y 7 GB en gráficas de
// 8 GB, como vram-prop); si no caben, GTAO se queda apagado y lo dice el log.
//
// KYTY_GTAO=0|1|2|3: 1 media resolución, 2 x 8 pasos; 2 resolución completa, 3 x 12; 3 completa, 4 x 16. Temporal
// (reproyección por vectores de movimiento, reinicio por desoclusión) + a-trous con bordes + composición (oscurece,
// se desvanece con la distancia, el cielo no). KYTY_GTAO_STRENGTH (0.5), _RADIUS (m, 0.35), _THICKNESS (0.6 x radio),
// _MAXSCREEN (0.1 de la altura), _BENT (0), _FLOOR (0.7: como mucho un 30 % menos).
#include "local/gtao.h"

#include "graphics/presentation/videoOut.h"
#include "gpu_tiler_shaders/gtao_spv.h"
#include "local/efectos-comun.h"
#include "local/gbuf-captura.h"
#include "local/ssgi.h"
#include "local/ssr.h"
#include "local/godrays.h"
#include "local/cshadow.h"

#include <algorithm>
#include <array>
#include <chrono>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>

namespace Libs::Graphics::FrameGen {
namespace {
using namespace Efectos;

struct Push { // gtao.comp Push (128 bytes)
	float   proj[4];
	float   depth_map[4];
	float   motion[4];
	float   trace[4];
	int32_t misc[4];
	float   extra[4];
	float   rot[8];
};
static_assert(sizeof(Push) == 128);

constexpr uint32_t Bindings = 19;
constexpr uint32_t SoBytes  = 64 + 64; // gtao.comp SoBuf: header + stats (todo a 0: oclusión especular apagada)

vk::DescriptorType DescType(uint32_t i) {
	if (i >= 17) return vk::DescriptorType::eStorageBuffer;
	if (i == 7 || i == 8 || i == 10) return vk::DescriptorType::eStorageImage;
	return vk::DescriptorType::eCombinedImageSampler;
}

struct State {
	vk::DescriptorSetLayout set_layout = nullptr;
	vk::PipelineLayout      layout     = nullptr;
	vk::Pipeline            pipeline   = nullptr;
	vk::Sampler             point = nullptr, linear = nullptr;
	bool                    failed = false, vram_refused = false;
	VkBuffer                so = VK_NULL_HANDLE;
	VmaAllocation           so_mem = VK_NULL_HANDLE;
	bool                    so_ready = false;
	Image                   dummy_f, dummy_u; // 1x1 RGBA16F / R32_UINT stand-ins
	vk::Extent2D            render {}, trace {};
	int                     level = 0;
	Image                   raw, tmp_a, tmp_b, out, history[2], gbuf[2], count[2];
	uint32_t                frame = 0;
	bool                    history_valid = false;
	vk::QueryPool           pool = nullptr;
	double                  period_ns = 1.0;
	uint64_t                written = 0, read = 0;
	double                  ms_sum = 0.0;
	uint32_t                ms_n = 0;
} g;

std::array<Image*, 10> Images() {
	return {&g.raw, &g.tmp_a, &g.tmp_b, &g.out, &g.history[0], &g.history[1], &g.gbuf[0], &g.gbuf[1], &g.count[0], &g.count[1]};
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
	module_info.codeSize    = sizeof(GTAO_SPV);
	module_info.pCode       = GTAO_SPV;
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
		sampler.mipmapMode   = vk::SamplerMipmapMode::eNearest;
		sampler.addressModeU = vk::SamplerAddressMode::eClampToEdge;
		sampler.addressModeV = vk::SamplerAddressMode::eClampToEdge;
		sampler.addressModeW = vk::SamplerAddressMode::eClampToEdge;
		sampler.maxLod       = 0.0f;
		if (device.createSampler(&sampler, nullptr, k == 0 ? &g.point : &g.linear) != vk::Result::eSuccess) return false;
	}
	VkBufferCreateInfo buffer {VK_STRUCTURE_TYPE_BUFFER_CREATE_INFO};
	buffer.size  = SoBytes;
	buffer.usage = VK_BUFFER_USAGE_STORAGE_BUFFER_BIT | VK_BUFFER_USAGE_TRANSFER_DST_BIT;
	VmaAllocationCreateInfo dev {};
	dev.usage = VMA_MEMORY_USAGE_AUTO_PREFER_DEVICE;
	if (vmaCreateBuffer(graphics.allocator, &buffer, &dev, &g.so, &g.so_mem, nullptr) != VK_SUCCESS) {
		g.so = VK_NULL_HANDLE;
		return false;
	}
	if (!MakeImage(graphics, vk::Format::eR32Uint, {1, 1}, g.dummy_u, false)) return false;
	if (!MakeImage(graphics, vk::Format::eR16G16B16A16Sfloat, {1, 1}, g.dummy_f, false)) return false;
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
	if (g.vram_refused && g.render == render && g.level == level) return false;
	const vk::Extent2D trace = level >= 2 ? render : vk::Extent2D {std::max(1u, (render.width + 1) / 2), std::max(1u, (render.height + 1) / 2)};
	for (auto* img: Images()) FreeImage(graphics, *img);
	g.render = render, g.level = level;
	const uint64_t need = (static_cast<uint64_t>(render.width) * render.height + 9ull * trace.width * trace.height) * 8ull;
	g.vram_refused      = !FitsVram(graphics, need, "GTAO");
	if (g.vram_refused) return false;
	bool ok = MakeImage(graphics, vk::Format::eR16G16B16A16Sfloat, render, g.out);
	for (auto* img: {&g.raw, &g.tmp_a, &g.tmp_b, &g.history[0], &g.history[1], &g.gbuf[0], &g.gbuf[1], &g.count[0], &g.count[1]})
		ok = ok && MakeImage(graphics, vk::Format::eR16G16B16A16Sfloat, trace, *img);
	if (!ok) {
		for (auto* img: Images()) FreeImage(graphics, *img);
		g.vram_refused = true; // (no se reintenta cada fotograma: solo con otra resolución o nivel)
		std::printf("[efectos] GTAO: apagado (no se pudieron crear sus imágenes)\n");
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

// [efectos] contadores
uint32_t g_fx_frames = 0, g_fx_gtao = 0, g_fx_ssgi = 0, g_fx_ssr = 0, g_fx_gr = 0;
uint64_t g_fx_copies = 0;
std::chrono::steady_clock::time_point g_fx_last = std::chrono::steady_clock::now();

} // namespace

int GtaoLevel() {
	static const int level = [] {
		const char* v = std::getenv("KYTY_GTAO");
		return v != nullptr && *v != '\0' ? std::clamp(std::atoi(v), 0, 3) : 0;
	}();
	return level;
}

bool GtaoApply(vk::CommandBuffer command, UpscaleInputs& inputs, GraphicContext* graphics) {
	const int level = GtaoLevel();
	if (level == 0) return false; // apagado: nada creado ni grabado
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
		if (!said && !g.vram_refused) {
			said = true;
			std::printf("[efectos] GTAO: apagado (no se pudo crear su pipeline o sus imágenes)\n");
			std::fflush(stdout);
		}
		return false;
	}
	const float strength  = EnvF("KYTY_GTAO_STRENGTH", 0.5f, 1.0f);
	const float radius    = std::max(EnvF("KYTY_GTAO_RADIUS", 0.35f, 8.0f), 0.05f);
	const float thickness = std::max(EnvF("KYTY_GTAO_THICKNESS", 0.6f * radius, 4.0f), 0.02f);
	const float max_r     = std::max(EnvF("KYTY_GTAO_MAXSCREEN", 0.1f, 0.5f), 0.01f);
	const float bent      = EnvF("KYTY_GTAO_BENT", 0.0f, 1.0f);
	static const float floor_v = std::clamp(EnvF("KYTY_GTAO_FLOOR", 0.7f, 1.0f), 0.3f, 0.95f);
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
	push.trace[2] = strength, push.trace[3] = radius;
	push.extra[1] = bent, push.extra[2] = thickness, push.extra[3] = max_r;
	{
		static bool said = false;
		if (!said) {
			said = true;
			std::printf("[efectos] GTAO: encendido (nivel %d, %ux%u para %ux%u, fuerza %g, radio %g m, normales de la profundidad%s)\n",
			            level, g.trace.width, g.trace.height, color.extent.width, color.extent.height, strength, radius,
			            have_proj ? "" : ", sin proyección: 60 grados supuestos");
			std::fflush(stdout);
		}
	}
	ReadTiming(*graphics);
	const auto entry = static_cast<uint32_t>(g.written % 8);
	const bool timed = g.pool != nullptr;
	if (timed) {
		command.resetQueryPool(g.pool, entry * 2, 2);
		command.writeTimestamp2(vk::PipelineStageFlagBits2::eAllCommands, g.pool, entry * 2);
	}
	Barrier(command, vk::PipelineStageFlagBits2::eAllCommands, vk::AccessFlagBits2::eMemoryRead | vk::AccessFlagBits2::eMemoryWrite,
	        vk::PipelineStageFlagBits2::eTransfer, vk::AccessFlagBits2::eTransferWrite);
	if (!g.so_ready) { // (cabecera y estadísticas a 0: oclusión especular apagada; el exposure de sustituto = este búfer)
		g.so_ready = true;
		command.fillBuffer(vk::Buffer(g.so), 0, SoBytes, 0);
		for (Image* d: {&g.dummy_u, &g.dummy_f}) {
			ToGeneral(command, *d);
			vk::ClearColorValue zero {};
			zero.uint32 = std::array<uint32_t, 4> {0, 0, 0, 0};
			const vk::ImageSubresourceRange whole {vk::ImageAspectFlagBits::eColor, 0, 1, 0, 1};
			command.clearColorImage(vk::Image(d->image), vk::ImageLayout::eGeneral, &zero, 1, &whole);
		}
	}
	for (auto* img: Images()) ToGeneral(command, *img);
	Barrier(command, vk::PipelineStageFlagBits2::eAllCommands, vk::AccessFlagBits2::eMemoryRead | vk::AccessFlagBits2::eMemoryWrite,
	        vk::PipelineStageFlagBits2::eComputeShader, vk::AccessFlagBits2::eShaderRead | vk::AccessFlagBits2::eShaderWrite);
	const uint32_t cur  = g.frame & 1u;
	const uint32_t prev = cur ^ 1u;
	push.misc[1] = static_cast<int32_t>(g.frame);
	push.misc[2] = level;
	push.misc[3] = (inputs.reset ? 1 : 0) | (g.history_valid ? 2 : 0); // (sin normales del G-buffer)
	command.bindPipeline(vk::PipelineBindPoint::eCompute, g.pipeline);
	const auto gen = vk::ImageLayout::eGeneral;
	const auto run = [&](int mode, const Image& a, const Image& b, const Image& out, const Image& gout, const Image& aux_in,
	                     const Image& aux_out, float step, vk::Extent2D size) {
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
		infos[9]  = {pt, aux_in.view, gen};
		infos[10] = {nullptr, aux_out.view, gen};
		for (uint32_t l = 11; l < 15; ++l) infos[l] = {pt, g.dummy_u.view, gen};
		infos[15] = infos[1];
		infos[16] = {pt, g.dummy_f.view, gen};
		const vk::DescriptorBufferInfo so_buf {vk::Buffer(g.so), 0, SoBytes};
		vk::WriteDescriptorSet         writes[Bindings] {};
		for (uint32_t i = 0; i < Bindings; ++i) {
			writes[i].dstBinding      = i;
			writes[i].descriptorCount = 1;
			writes[i].descriptorType  = DescType(i);
			if (i >= 17) writes[i].pBufferInfo = &so_buf;
			else writes[i].pImageInfo = &infos[i];
		}
		push.misc[0]  = mode;
		push.extra[0] = step;
		command.pushDescriptorSetKHR(vk::PipelineBindPoint::eCompute, g.layout, 0, Bindings, writes);
		command.pushConstants(g.layout, vk::ShaderStageFlagBits::eCompute, 0, sizeof(push), &push);
		command.dispatch((size.width + 7) / 8, (size.height + 7) / 8, 1);
		Barrier(command, vk::PipelineStageFlagBits2::eComputeShader, vk::AccessFlagBits2::eShaderStorageWrite,
		        vk::PipelineStageFlagBits2::eComputeShader, vk::AccessFlagBits2::eShaderRead | vk::AccessFlagBits2::eShaderWrite);
	};
	run(0, g.tmp_a, g.tmp_b, g.raw, g.gbuf[cur], g.count[prev], g.tmp_b, 0.0f, g.trace);                // GTAO
	run(1, g.raw, g.history[prev], g.history[cur], g.tmp_b, g.count[prev], g.count[cur], 0.0f, g.trace); // temporal
	const Image* src     = &g.history[cur];
	const Image* ping[2] = {&g.tmp_a, &g.raw};
	const int    passes  = level >= 3 ? 4 : level >= 2 ? 3 : 2;
	for (int i = 0; i < passes; ++i) {
		const Image* dst = ping[i & 1];
		run(2, *src, g.tmp_b, *dst, g.tmp_b, g.count[cur], g.tmp_b, static_cast<float>(1 << i), g.trace); // a-trous
		src = dst;
	}
	run(4, *src, g.tmp_b, g.out, g.tmp_b, g.count[cur], g.tmp_b, floor_v, g.render); // composición
	Barrier(command, vk::PipelineStageFlagBits2::eComputeShader, vk::AccessFlagBits2::eShaderStorageWrite, vk::PipelineStageFlagBits2::eAllCommands,
	        vk::AccessFlagBits2::eMemoryRead);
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

void EfectosTick(const EfectosHechos& done) {
	static bool started = false;
	const int   ssgi = SsgiLevel(), gtao = GtaoLevel(), ssr = SsrLevel(), gr = GodraysLevel();
	if (!started) {
		started = true;
		std::printf("[efectos] SSGI=%d GTAO=%d SSR=%d GODRAYS=%d MOTAS=%d, copia del G-buffer %s%s; sol de los godrays: %s; "
		            "humo (KYTY_SMOKE)/shine/torch/volshadow: aún no traídos a esta rama\n",
		            ssgi, gtao, ssr, GodraysEnvLevelPublic(), MotesLevel(), GbufWanted() ? "sí" : "no",
		            ssgi == 0 && gtao == 0 && ssr == 0 && gr == 0 ? " (todo apagado: KYTY_SSGI / KYTY_GTAO / KYTY_SSR sin poner o 0)" : "",
		            ContactShadowsWanted() ? "KYTY_RT_SHADOWS (cshadow.cpp, como el fork viejo)" : "ninguno (sin KYTY_RT_SHADOWS)");
		std::fflush(stdout);
	}
	if (ssgi == 0 && gtao == 0 && ssr == 0 && gr == 0) return; // (apagado: ni contador)
	++g_fx_frames;
	if (done.gtao) ++g_fx_gtao;
	if (done.ssgi) ++g_fx_ssgi;
	if (done.ssr) ++g_fx_ssr;
	if (done.godrays) ++g_fx_gr;
	const auto now = std::chrono::steady_clock::now();
	if (now - g_fx_last < std::chrono::seconds(5)) return;
	double   ssgi_ms = 0.0;
	uint32_t ssgi_n  = 0;
	SsgiTakeTiming(ssgi_ms, ssgi_n);
	double   ssr_ms = 0.0;
	uint32_t ssr_n  = 0;
	SsrTakeTiming(ssr_ms, ssr_n);
	double   gr_ms = 0.0;
	uint32_t gr_n  = 0;
	GodraysTakeTiming(gr_ms, gr_n);
	const uint64_t copies = GbufCopies();
	std::printf("[efectos] 5 s: %u fotogramas; SSGI en %u (GPU %.3f ms); GTAO en %u (GPU %.3f ms)%s; SSR en %u (GPU %.3f ms); "
	            "godrays en %u (GPU %.3f ms); copias del G-buffer %llu\n",
	            g_fx_frames, g_fx_ssgi, ssgi_ms, g_fx_gtao, g.ms_n > 0 ? g.ms_sum / g.ms_n : 0.0, g.vram_refused ? " sin VRAM" : "", g_fx_ssr,
	            ssr_ms, g_fx_gr, gr_ms, static_cast<unsigned long long>(copies - g_fx_copies));
	std::fflush(stdout);
	g_fx_copies = copies;
	g_fx_frames = g_fx_gtao = g_fx_ssgi = g_fx_ssr = g_fx_gr = 0;
	g.ms_sum = 0.0, g.ms_n = 0;
	g_fx_last = now;
}

} // namespace Libs::Graphics::FrameGen
