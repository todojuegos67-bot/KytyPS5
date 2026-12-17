// Traído de todojuegos67-bot/kytyps5 (GPL-2): KYTY_SSR (frame-gen.cpp SsrApply, SsrEnsure, SsrAnalyze, SsrViewRotation,
// SsrUpInView / ssr.comp), como módulo aparte. Diferencias: sin KYTY_SSR_GBUF (el objetivo de material de los draws:
// los draws del G-buffer van por los workers del weave), las capas empaquetadas solo de la copia de gbuf-captura (nunca
// la imagen viva), la cámara de EfectosViewProj, sin cache de pases. Tope de VRAM como vram-prop.
#include "local/ssr.h"

#include "graphics/presentation/videoOut.h"
#include "gpu_tiler_shaders/ssr_spv.h"
#include "local/efectos-comun.h"
#include "local/gbuf-captura.h"

#include <chrono>
#include <cstring>
#include <string>

namespace Libs::Graphics::FrameGen {
namespace {
using namespace Efectos;

struct Push { // ssr.comp Push (128 bytes)
	float   proj[4];
	float   depth_map[4];
	float   motion[4];
	float   trace[4];
	int32_t misc[4];
	float   extra[4];
	float   up[4];
	int32_t dec[4];
};
static_assert(sizeof(Push) == 128);

constexpr uint32_t Bindings   = 19;
constexpr uint32_t CalibRuns  = 24;
constexpr uint32_t CalibInts  = 41 + 16 * 3;
constexpr uint32_t CalibBytes = 48 + CalibInts * 4;

vk::DescriptorType DescType(uint32_t i) {
	return i == 18 ? vk::DescriptorType::eStorageBuffer
	               : (i == 7 || i == 8 || i == 10 || i == 13) ? vk::DescriptorType::eStorageImage : vk::DescriptorType::eCombinedImageSampler;
}

struct State {
	vk::DescriptorSetLayout set_layout = nullptr;
	vk::PipelineLayout      layout     = nullptr;
	vk::Pipeline            pipeline   = nullptr;
	vk::Sampler             point = nullptr, linear = nullptr;
	bool                    failed = false, refused = false;
	vk::Extent2D            render {}, trace {};
	int                     level = 0;
	Image                   raw, tmp_a, tmp_b, out, mat, hit, history[2], gbuf[2];
	Image                   dummy_u;
	bool                    dummy_ready = false;
	VkBuffer                calib = VK_NULL_HANDLE;
	VmaAllocation           calib_mem = nullptr;
	const int32_t*          calib_mapped = nullptr;
	uint32_t                calib_runs = 0, calib_wait = 0, calib_tick = 0;
	bool                    calib_done = false;
	int32_t                 dec_normal = -1, dec_rough = -1, dec_metal = -1;
	uint32_t                frame = 0;
	bool                    history_valid = false;
	vk::QueryPool           pool = nullptr;
	double                  period_ns = 1.0;
	uint64_t                written = 0, read = 0;
	double                  ms_sum = 0.0;
	uint32_t                ms_n = 0;
} g;

std::array<Image*, 10> All() {
	return {&g.raw, &g.tmp_a, &g.tmp_b, &g.out, &g.mat, &g.hit, &g.history[0], &g.history[1], &g.gbuf[0], &g.gbuf[1]};
}

int32_t FieldEnv(const char* name) {
	const char* value = std::getenv(name);
	if (value == nullptr) return -1;
	int  layer = -1, shift = -1, bits = -1;
	char flag = 0;
	if (std::sscanf(value, "%d:%d:%d%c", &layer, &shift, &bits, &flag) < 3) return -1;
	if (layer < 0 || layer > 3 || shift < 0 || bits < 1 || bits > 16 || shift + bits > 32) return -1;
	return layer | (shift << 2) | (bits << 7) | (flag == 'g' ? 4096 : 0);
}
int32_t NormalEnv() {
	const char* value = std::getenv("KYTY_SSR_NORMAL");
	if (value == nullptr) return -1;
	int layer = -1, layout = -1;
	if (std::sscanf(value, "%d:%d", &layer, &layout) < 2 || layer < 0 || layer > 3 || layout < 0 || layout > 4) return -1;
	const std::string v = value;
	return layer | (layout << 2) | (v.find('w') != std::string::npos ? 32 : 0) | (v.find('n') != std::string::npos ? 64 : 0);
}

bool Inverse4(const std::array<float, 16>& m, std::array<double, 16>& inv) {
	// (Row-major, m[i*4+j]; the classic cofactor expansion.)
	double a[16];
	for (int i = 0; i < 16; ++i) a[i] = m[i];
	inv[0]  = a[5] * a[10] * a[15] - a[5] * a[11] * a[14] - a[9] * a[6] * a[15] + a[9] * a[7] * a[14] + a[13] * a[6] * a[11] - a[13] * a[7] * a[10];
	inv[4]  = -a[4] * a[10] * a[15] + a[4] * a[11] * a[14] + a[8] * a[6] * a[15] - a[8] * a[7] * a[14] - a[12] * a[6] * a[11] + a[12] * a[7] * a[10];
	inv[8]  = a[4] * a[9] * a[15] - a[4] * a[11] * a[13] - a[8] * a[5] * a[15] + a[8] * a[7] * a[13] + a[12] * a[5] * a[11] - a[12] * a[7] * a[9];
	inv[12] = -a[4] * a[9] * a[14] + a[4] * a[10] * a[13] + a[8] * a[5] * a[14] - a[8] * a[6] * a[13] - a[12] * a[5] * a[10] + a[12] * a[6] * a[9];
	inv[1]  = -a[1] * a[10] * a[15] + a[1] * a[11] * a[14] + a[9] * a[2] * a[15] - a[9] * a[3] * a[14] - a[13] * a[2] * a[11] + a[13] * a[3] * a[10];
	inv[5]  = a[0] * a[10] * a[15] - a[0] * a[11] * a[14] - a[8] * a[2] * a[15] + a[8] * a[3] * a[14] + a[12] * a[2] * a[11] - a[12] * a[3] * a[10];
	inv[9]  = -a[0] * a[9] * a[15] + a[0] * a[11] * a[13] + a[8] * a[1] * a[15] - a[8] * a[3] * a[13] - a[12] * a[1] * a[11] + a[12] * a[3] * a[9];
	inv[13] = a[0] * a[9] * a[14] - a[0] * a[10] * a[13] - a[8] * a[1] * a[14] + a[8] * a[2] * a[13] + a[12] * a[1] * a[10] - a[12] * a[2] * a[9];
	inv[2]  = a[1] * a[6] * a[15] - a[1] * a[7] * a[14] - a[5] * a[2] * a[15] + a[5] * a[3] * a[14] + a[13] * a[2] * a[7] - a[13] * a[3] * a[6];
	inv[6]  = -a[0] * a[6] * a[15] + a[0] * a[7] * a[14] + a[4] * a[2] * a[15] - a[4] * a[3] * a[14] - a[12] * a[2] * a[7] + a[12] * a[3] * a[6];
	inv[10] = a[0] * a[5] * a[15] - a[0] * a[7] * a[13] - a[4] * a[1] * a[15] + a[4] * a[3] * a[13] + a[12] * a[1] * a[7] - a[12] * a[3] * a[5];
	inv[14] = -a[0] * a[5] * a[14] + a[0] * a[6] * a[13] + a[4] * a[1] * a[14] - a[4] * a[2] * a[13] - a[12] * a[1] * a[6] + a[12] * a[2] * a[5];
	inv[3]  = -a[1] * a[6] * a[11] + a[1] * a[7] * a[10] + a[5] * a[2] * a[11] - a[5] * a[3] * a[10] - a[9] * a[2] * a[7] + a[9] * a[3] * a[6];
	inv[7]  = a[0] * a[6] * a[11] - a[0] * a[7] * a[10] - a[4] * a[2] * a[11] + a[4] * a[3] * a[10] + a[8] * a[2] * a[7] - a[8] * a[3] * a[6];
	inv[11] = -a[0] * a[5] * a[11] + a[0] * a[7] * a[9] + a[4] * a[1] * a[11] - a[4] * a[3] * a[9] - a[8] * a[1] * a[7] + a[8] * a[3] * a[5];
	inv[15] = a[0] * a[5] * a[10] - a[0] * a[6] * a[9] - a[4] * a[1] * a[10] + a[4] * a[2] * a[9] + a[8] * a[1] * a[6] - a[8] * a[2] * a[5];
	const double det = a[0] * inv[0] + a[1] * inv[4] + a[2] * inv[8] + a[3] * inv[12];
	if (!(std::abs(det) > 1e-30)) return false;
	for (auto& v: inv) v /= det;
	return true;
}

// view = P^-1 * VP (P: the upscaler's view_to_clip, transposed to the VP's convention); out: its 3x3, or the up axis.
bool ViewFromVp(const std::array<float, 16>& m, const std::array<float, 16>& vp, std::array<double, 16>& pinv) {
	std::array<float, 16> pc {};
	for (int i = 0; i < 4; ++i)
		for (int j = 0; j < 4; ++j) pc[i * 4 + j] = m[j * 4 + i];
	(void)vp;
	return Inverse4(pc, pinv);
}
bool ViewRotation(const std::array<float, 16>& m, const std::array<float, 16>& vp, std::array<float, 12>& rows) {
	std::array<double, 16> pinv {};
	if (!ViewFromVp(m, vp, pinv)) return false;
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
	if (!ViewFromVp(m, vp, pinv)) return false;
	double d[3] {};
	for (int i = 0; i < 3; ++i)
		for (int k = 0; k < 4; ++k) d[i] += pinv[i * 4 + k] * vp[k * 4 + axis.first];
	const double n = std::sqrt(d[0] * d[0] + d[1] * d[1] + d[2] * d[2]);
	if (!(n > 1e-9) || !std::isfinite(n)) return false;
	for (int i = 0; i < 3; ++i) up[i] = static_cast<float>(axis.second * d[i] / n);
	return true;
}

void Analyze(GraphicContext& graphics) {
	if (g.calib_mapped == nullptr) return;
	(void)vmaInvalidateAllocation(graphics.allocator, g.calib_mem, 0, VK_WHOLE_SIZE);
	const int32_t* c = g.calib_mapped + 12;
	const double   n = static_cast<double>(c[0]);
	static const char* const layouts[5] = {"oct 16:16", "oct 12:12 bits 0..23", "oct 12:12 bits 8..31", "oct 11:11 bits 0..21", "xyz 10:10:10"};
	int    best       = -1;
	double best_score = 0.0;
	if (n >= 200.0) {
		for (uint32_t layer = 0; layer < 4; ++layer)
			for (int l = 0; l < 5; ++l)
				for (int space = 0; space < 2; ++space) {
					const double score = c[1 + (layer * 5 + l) * 2 + space] / 1000.0 / n;
					if (std::abs(score) > std::abs(best_score)) best_score = score, best = static_cast<int>(layer) | (l << 2) | (space << 5);
				}
	}
	if (best >= 0 && std::abs(best_score) >= 0.85) {
		if (best_score < 0.0) best |= 64;
		if (g.dec_normal < 0) g.dec_normal = best;
		std::printf("[efectos] SSR: normal del G-buffer = capa %d, %s, espacio %s%s (cos medio %.3f)\n", best & 3, layouts[(best >> 2) & 7],
		            (best & 32) ? "mundo" : "vista", (best & 64) ? ", negada" : "", std::abs(best_score));
		const int layout = (best >> 2) & 7, layer = best & 3;
		const int shift  = layout == 1 ? 24 : layout == 2 ? 0 : -1;
		if (g.dec_rough < 0 && shift >= 0) {
			const int    f    = layer * 4 + shift / 8;
			const double mean = c[41 + f * 3] / 1000.0 / n, sq = c[42 + f * 3] / 1000.0 / n;
			if (std::sqrt(std::max(sq - mean * mean, 0.0)) > 0.02) {
				g.dec_rough = layer | (shift << 2) | (8 << 7);
				std::printf("[efectos] SSR: rugosidad = capa %d bits %d..%d (supuesta; KYTY_SSR_ROUGH la cambia)\n", layer, shift, shift + 7);
			}
		}
	} else {
		std::printf("[efectos] SSR: normal del G-buffer no identificada (%.0f muestras, mejor |cos| %.3f < 0.85): normales de la profundidad\n", n,
		            std::abs(best_score));
	}
	if (g.dec_rough < 0) std::printf("[efectos] SSR: rugosidad desconocida: máscara heurística\n");
	std::fflush(stdout);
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
	module_info.codeSize    = sizeof(SSR_SPV);
	module_info.pCode       = SSR_SPV;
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
	vk::QueryPoolCreateInfo query {};
	query.queryType  = vk::QueryType::eTimestamp;
	query.queryCount = 16;
	if (device.createQueryPool(&query, nullptr, &g.pool) != vk::Result::eSuccess) g.pool = nullptr;
	g.period_ns = graphics.GetPhysicalDeviceProperties().limits.timestampPeriod;
	if (!MakeImage(graphics, vk::Format::eR32Uint, {1, 1}, g.dummy_u, false)) return false;
	VkBufferCreateInfo buffer {VK_STRUCTURE_TYPE_BUFFER_CREATE_INFO};
	buffer.size  = CalibBytes;
	buffer.usage = VK_BUFFER_USAGE_STORAGE_BUFFER_BIT | VK_BUFFER_USAGE_TRANSFER_DST_BIT;
	VmaAllocationCreateInfo host {};
	host.usage = VMA_MEMORY_USAGE_AUTO_PREFER_HOST;
	host.flags = VMA_ALLOCATION_CREATE_HOST_ACCESS_RANDOM_BIT | VMA_ALLOCATION_CREATE_MAPPED_BIT;
	VmaAllocationInfo mapped {};
	if (vmaCreateBuffer(graphics.allocator, &buffer, &host, &g.calib, &g.calib_mem, &mapped) != VK_SUCCESS) {
		g.calib = VK_NULL_HANDLE;
		return false;
	}
	g.calib_mapped = static_cast<const int32_t*>(mapped.pMappedData);
	g.failed       = false;
	return true;
}

bool EnsureImages(GraphicContext& graphics, vk::Extent2D render, int level) {
	if (g.out.image != VK_NULL_HANDLE && g.render == render && g.level == level) return true;
	if (g.refused && g.render == render && g.level == level) return false;
	for (auto* img: All()) FreeImage(graphics, *img);
	g.render = render, g.level = level;
	const vk::Extent2D trace = level >= 2 ? render : vk::Extent2D {std::max(1u, (render.width + 1) / 2), std::max(1u, (render.height + 1) / 2)};
	const uint64_t need = (static_cast<uint64_t>(render.width) * render.height + 9ull * trace.width * trace.height) * 8ull;
	g.refused = !FitsVram(graphics, need, "SSR");
	if (g.refused) return false;
	bool ok = MakeImage(graphics, vk::Format::eR16G16B16A16Sfloat, render, g.out);
	for (auto* img: All())
		if (img != &g.out) ok = ok && MakeImage(graphics, vk::Format::eR16G16B16A16Sfloat, trace, *img);
	if (!ok) {
		for (auto* img: All()) FreeImage(graphics, *img);
		g.refused = true;
		std::printf("[efectos] SSR: apagado (no se pudieron crear sus imágenes)\n");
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

} // namespace

int SsrLevel() {
	static const int level = [] {
		const char* v = std::getenv("KYTY_SSR");
		return v != nullptr && *v != '\0' ? std::clamp(std::atoi(v), 0, 3) : 0;
	}();
	return level;
}

void SsrTakeTiming(double& ms, uint32_t& n) {
	ms = g.ms_n > 0 ? g.ms_sum / g.ms_n : 0.0, n = g.ms_n;
	g.ms_sum = 0.0, g.ms_n = 0;
}

bool SsrApply(vk::CommandBuffer command, UpscaleInputs& inputs, GraphicContext* graphics) {
	const int level = SsrLevel();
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
	if (!(m[0] != 0.0f && m[5] != 0.0f && (m[11] != 0.0f || m[15] != 0.0f)) || !std::all_of(m.begin(), m.end(), [](float v) { return std::isfinite(v); }))
		return false;
	if (!EnsurePipeline(*graphics) || !EnsureImages(*graphics, color.extent, level)) {
		static bool said = false;
		if (!said && !g.refused) {
			said = true;
			std::printf("[efectos] SSR: apagado (no se pudo crear su pipeline)\n");
			std::fflush(stdout);
		}
		return false;
	}
	GbufCopy   gb;
	const bool have_copy    = GbufGet(gb) && gb.extent == color.extent;
	const uint32_t packed_count = have_copy ? 4u : 0u;
	{
		static int said = -1;
		if (said != static_cast<int>(have_copy)) {
			said = static_cast<int>(have_copy);
			std::printf("[efectos] SSR: G-buffer %s\n", have_copy ? "de la copia de antes de la iluminación" : "sin copia este fotograma (máscara heurística)");
			std::fflush(stdout);
		}
	}
	{
		static bool env_done = false;
		if (!env_done) {
			env_done = true;
			const int32_t n = NormalEnv(), r = FieldEnv("KYTY_SSR_ROUGH"), mt = FieldEnv("KYTY_SSR_METAL");
			if (n >= 0) g.dec_normal = n, g.calib_done = true;
			if (r >= 0) g.dec_rough = r;
			if (mt >= 0) g.dec_metal = mt;
		}
	}
	const bool eligible  = have_copy && !g.calib_done && g.calib_runs < CalibRuns;
	const bool calibrate = eligible && (g.calib_tick++ & 3u) == 0;
	if (have_copy && !g.calib_done && g.calib_runs >= CalibRuns && ++g.calib_wait > 8) {
		g.calib_done = true;
		Analyze(*graphics);
	}
	const auto    usable     = [&](int32_t code) { return have_copy && code >= 0 ? code : -1; };
	const int32_t dec_normal = usable(g.dec_normal), dec_rough = usable(g.dec_rough), dec_metal = usable(g.dec_metal);
	std::array<float, 16> vp {};
	const bool            have_vp = EfectosViewProj(vp);
	std::array<float, 12> view_rows {1, 0, 0, 0, 0, 1, 0, 0, 0, 0, 1, 0};
	const bool            have_rows = have_vp && ViewRotation(m, vp, view_rows);
	std::array<float, 3>  up {};
	const bool            have_up = have_vp && UpInView(m, vp, up);
	const float strength = EnvF("KYTY_SSR_STRENGTH", 0.8f, 2.0f);
	const float thick    = std::max(EnvF("KYTY_SSR_THICKNESS", 0.25f, 4.0f), 0.01f);
	Push        push {};
	push.proj[0] = m[0], push.proj[1] = m[5], push.proj[2] = m[8], push.proj[3] = m[9];
	push.depth_map[0] = m[10], push.depth_map[1] = m[14], push.depth_map[2] = m[11], push.depth_map[3] = m[15];
	push.motion[0] = inputs.motion_scale_x, push.motion[1] = inputs.motion_scale_y;
	push.motion[2] = static_cast<float>(color.extent.width), push.motion[3] = static_cast<float>(color.extent.height);
	push.trace[0] = static_cast<float>(g.trace.width), push.trace[1] = static_cast<float>(g.trace.height);
	push.trace[2] = strength, push.trace[3] = level >= 3 ? 60.0f : level >= 2 ? 40.0f : 25.0f;
	push.extra[3] = thick;
	push.up[0] = up[0], push.up[1] = up[1], push.up[2] = up[2];
	push.dec[0] = (dec_normal & 32) != 0 && !have_rows ? -1 : dec_normal;
	push.dec[1] = dec_rough, push.dec[2] = dec_metal, push.dec[3] = static_cast<int32_t>(packed_count);
	{
		static bool said = false;
		if (!said) {
			said = true;
			std::printf("[efectos] SSR: encendido (nivel %d, %ux%u para %ux%u, fuerza %g, grosor %g, cámara %s)\n", level, g.trace.width,
			            g.trace.height, color.extent.width, color.extent.height, strength, thick,
			            have_vp ? "vista" : "aún no vista (normales en vista / |y| supuesto)");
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
	for (auto* img: All()) ToGeneral(command, *img);
	Barrier(command, vk::PipelineStageFlagBits2::eAllCommands, vk::AccessFlagBits2::eMemoryRead | vk::AccessFlagBits2::eMemoryWrite,
	        vk::PipelineStageFlagBits2::eTransfer, vk::AccessFlagBits2::eTransferWrite);
	if (!g.dummy_ready) {
		g.dummy_ready = true;
		ToGeneral(command, g.dummy_u);
		vk::ClearColorValue zero {};
		zero.uint32 = std::array<uint32_t, 4> {0, 0, 0, 0};
		const vk::ImageSubresourceRange whole {vk::ImageAspectFlagBits::eColor, 0, 1, 0, 1};
		command.clearColorImage(vk::Image(g.dummy_u.image), vk::ImageLayout::eGeneral, &zero, 1, &whole);
		command.fillBuffer(vk::Buffer(g.calib), 0, VK_WHOLE_SIZE, 0);
		Barrier(command, vk::PipelineStageFlagBits2::eTransfer, vk::AccessFlagBits2::eTransferWrite, vk::PipelineStageFlagBits2::eTransfer,
		        vk::AccessFlagBits2::eTransferWrite);
	}
	command.updateBuffer(vk::Buffer(g.calib), 0, sizeof(float) * view_rows.size(), view_rows.data());
	Barrier(command, vk::PipelineStageFlagBits2::eAllCommands, vk::AccessFlagBits2::eMemoryRead | vk::AccessFlagBits2::eMemoryWrite,
	        vk::PipelineStageFlagBits2::eComputeShader, vk::AccessFlagBits2::eShaderRead | vk::AccessFlagBits2::eShaderWrite);
	const uint32_t cur  = g.frame & 1u;
	const uint32_t prev = cur ^ 1u;
	push.misc[1] = static_cast<int32_t>(g.frame);
	push.misc[2] = level;
	push.misc[3] = (inputs.reset ? 1 : 0) | (g.history_valid ? 2 : 0) | (have_up ? 8 : 0);
	command.bindPipeline(vk::PipelineBindPoint::eCompute, g.pipeline);
	const auto gen = vk::ImageLayout::eGeneral;
	const auto run = [&](int mode, const Image& a, const Image& b, const Image& out, const Image& gout, const Image& aux_in, const Image& aux_out,
	                     const Image& mat_in, const Image& mat_out, float step, vk::Extent2D size) {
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
		infos[11] = {pt, color.view, color.layout}; // (sin objetivo de material: bandera 4 apagada)
		infos[12] = {pt, mat_in.view, gen};
		infos[13] = {nullptr, mat_out.view, gen};
		for (uint32_t i = 0; i < 4; ++i)
			infos[14 + i] = have_copy ? vk::DescriptorImageInfo {pt, gb.views[i], vk::ImageLayout::eShaderReadOnlyOptimal}
			                          : vk::DescriptorImageInfo {pt, g.dummy_u.view, gen};
		const vk::DescriptorBufferInfo calib_info {vk::Buffer(g.calib), 0, VK_WHOLE_SIZE};
		vk::WriteDescriptorSet         writes[Bindings] {};
		for (uint32_t i = 0; i < Bindings; ++i) {
			writes[i].dstBinding      = i;
			writes[i].descriptorCount = 1;
			writes[i].descriptorType  = DescType(i);
			if (i == 18) writes[i].pBufferInfo = &calib_info;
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
	if (calibrate) {
		run(5, g.tmp_a, g.tmp_a, g.tmp_b, g.tmp_b, g.tmp_a, g.tmp_b, g.tmp_a, g.tmp_b, 0.0f, vk::Extent2D {160, 90});
		++g.calib_runs;
	}
	run(0, g.tmp_a, g.tmp_a, g.raw, g.gbuf[cur], g.tmp_a, g.hit, g.tmp_a, g.mat, 0.0f, g.trace);            // trace
	run(1, g.raw, g.history[prev], g.history[cur], g.tmp_b, g.hit, g.tmp_b, g.mat, g.tmp_b, 0.0f, g.trace); // temporal
	const Image* src     = &g.history[cur];
	const Image* ping[2] = {&g.tmp_a, &g.raw};
	const int    passes  = level >= 3 ? 4 : level >= 2 ? 3 : 2;
	for (int i = 0; i < passes; ++i) {
		const Image* dst = ping[i & 1];
		run(2, *src, g.tmp_b, *dst, g.tmp_b, g.hit, g.tmp_b, g.mat, g.tmp_b, static_cast<float>(1 << i), g.trace);
		src = dst;
	}
	run(4, *src, g.tmp_b, g.out, g.tmp_b, g.hit, g.tmp_b, g.mat, g.tmp_b, 0.0f, g.render); // composición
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

} // namespace Libs::Graphics::FrameGen
