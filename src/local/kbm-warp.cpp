// Traído de todojuegos67-bot/kytyps5 (GPL-2): KYTY_KBM_WARP (kbm-warp.h).
#include "kbm-warp.h"

#include "frame-gen.h"
#include "gpu_tiler_shaders/kbm_warp_spv.h"
#include "graphics/presentation/window/hostInput.h"
#include "loader/demonsSoulsCamera.h"

#include <algorithm>
#include <array>
#include <chrono>
#include <cmath>
#include <map>
#include <mutex>
#include <string>
#include <cstdio>
#include <cstdlib>
#include <initializer_list>
#include <string_view>

namespace Libs::Graphics::KbmWarp {

namespace {

bool EnvIs(const char* name, const char* value) {
	const char* v = std::getenv(name);
	return v != nullptr && std::string_view(v) == value;
}
float EnvNum(const char* name, float def) {
	const char* v = std::getenv(name);
	if (v == nullptr || *v == '\0') return def;
	const float f = std::strtof(v, nullptr);
	return std::isfinite(f) ? f : def;
}

struct Scratch {
	VulkanImage   image;
	vk::ImageView view = nullptr;
};

struct View {
	vk::Image     image = nullptr;
	vk::ImageView view  = nullptr;
};

struct State {
	vk::DescriptorSetLayout set_layout = nullptr;
	vk::PipelineLayout      layout     = nullptr;
	vk::Pipeline            pipeline   = nullptr;
	vk::Sampler             sampler    = nullptr;
	bool                    failed     = false;
	Scratch                 color;
	std::array<View, 6>     views {}; // the HUD-less images' views, a slot reused 6 frames later
	uint32_t                next_view = 0;
	uint32_t                logs      = 0;
	Scratch                 hud;           // (DLSS-G) the warped HUD-less image, copied back into it
	Scratch                 fsr_color;     // (FSR) the presented frame warped
	Scratch                 dummy16, dummy8; // 1x1: the bindings a mode does not use
	std::array<Scratch, 4>  masks;         // (FSR) the real frames' HUD masks, in turn
	uint32_t                next_mask = 0;
	std::array<vk::ImageView, 16> back_views {}; // (FSR) FFX's backbuffers' views, destroyed 16 presents later
	uint32_t                next_back_view = 0;
} g;

bool Ensure(GraphicContext& graphics, Scratch& s, vk::Extent3D extent, vk::Format format = vk::Format::eR16G16B16A16Sfloat);

std::mutex      g_mutex;              // (FFX's present callback may run on its own thread)
GraphicContext* g_graphics = nullptr; // (the present thread's, for the callback)

int64_t NowNs() {
	return std::chrono::duration_cast<std::chrono::nanoseconds>(std::chrono::steady_clock::now().time_since_epoch()).count();
}

// [warp] every 5 s.
struct Stats {
	uint32_t                        real = 0, generated = 0, mouse = 0, pad = 0, moved = 0;
	double                          deg = 0.0, ms = 0.0, late_ms = 0.0;
	uint32_t                        ms_n = 0, late_n = 0;
	std::map<std::string, uint32_t> skipped;
	int64_t                         since = 0;
} g_stats;

void MaybeLog() { // (g_mutex held)
	auto&         st  = g_stats;
	const int64_t now = NowNs();
	if (st.since == 0) st.since = now;
	if (now - st.since < 5000000000LL) return;
	std::string skipped;
	for (const auto& [why, n]: st.skipped) skipped += " " + why + " " + std::to_string(n) + ",";
	if (!skipped.empty()) skipped.pop_back();
	const uint32_t warped = st.real + st.generated;
	std::printf("[warp] 5 s: %u desplazados (%u reales, %u generados; raton %u, mando %u, se movieron %u), giro medio %.2f "
	            "grados, lectura del raton/mando -> present %.2f ms (%u)%s, sin warp:%s\n",
	            warped, st.real, st.generated, st.mouse, st.pad, st.moved, warped != 0 ? st.deg / warped : 0.0,
	            st.ms_n != 0 ? st.ms / st.ms_n : 0.0, st.ms_n,
	            st.late_n != 0 ? (", FSR: lectura " + std::to_string(st.late_ms / st.late_n).substr(0, 5) +
	                              " ms despues de grabar el fotograma real").c_str()
	                           : "",
	            skipped.empty() ? " ninguno" : skipped.c_str());
	std::fflush(stdout);
	st       = {};
	st.since = now;
}

void Count(const Turn& turn, bool generated, bool moved) { // (g_mutex held)
	auto& st = g_stats;
	(generated ? st.generated : st.real)++;
	st.mouse += turn.mouse ? 1u : 0u;
	st.pad += turn.pad ? 1u : 0u;
	st.moved += moved ? 1u : 0u;
	st.deg += std::sqrt(turn.yaw * turn.yaw + turn.pitch * turn.pitch);
	MaybeLog();
}

void Skip(const char* why) { // (g_mutex held)
	g_stats.skipped[why]++;
	MaybeLog();
}

// Degrees to the source rectangle (UV of the game's region `w` x `h`; pinhole: f = (w/2) / tan(hfov/2)), held inside the
// constant edge zoom's margin. Returns whether it moves at least half a pixel.
bool SourceRect(const Turn& turn, float w, float h, float rect[4], float* sx, float* sy) {
	static const float hfov = std::clamp(EnvNum("KYTY_KBM_WARP_FOV", 70.0f), 20.0f, 150.0f);
	static const float zoom = std::clamp(EnvNum("KYTY_KBM_WARP_ZOOM", 0.05f), 0.0f, 0.25f);
	constexpr double   kPi  = 3.14159265358979323846;
	const double       f    = 0.5 * w / std::tan(0.5 * hfov * kPi / 180.0);
	auto               px   = [&](double deg) {
		const double v = f * std::tan(std::clamp(deg, -60.0, 60.0) * kPi / 180.0);
		return std::isfinite(v) ? static_cast<float>(v) : 0.0f;
	};
	auto keep = [](float v, float m) { return m <= 0.0f ? 0.0f : m * std::tanh(v / m); };
	const float shift_x = keep(px(turn.yaw), zoom * 0.5f * w), shift_y = keep(px(turn.pitch), zoom * 0.5f * h);
	const float scale   = 1.0f - zoom;
	rect[0] = 0.5f - 0.5f * scale + shift_x / w;
	rect[1] = 0.5f - 0.5f * scale + shift_y / h;
	rect[2] = scale;
	rect[3] = scale;
	*sx     = shift_x;
	*sy     = shift_y;
	return std::fabs(shift_x) >= 0.5f || std::fabs(shift_y) >= 0.5f;
}

bool BlitDst(GraphicContext& graphics, vk::Format format) {
	static std::map<int, bool> known; // (g_mutex held)
	auto it = known.find(static_cast<int>(format));
	if (it != known.end()) return it->second;
	const auto props = graphics.physical_device.getFormatProperties(format);
	const bool ok    = static_cast<bool>(props.optimalTilingFeatures & vk::FormatFeatureFlagBits::eBlitDst);
	known[static_cast<int>(format)] = ok;
	return ok;
}

bool EnsureDummies(GraphicContext& graphics, vk::CommandBuffer command) {
	if (!Ensure(graphics, g.dummy16, {1, 1, 1}) || !Ensure(graphics, g.dummy8, {1, 1, 1}, vk::Format::eR8Unorm)) return false;
	for (auto* d: {&g.dummy16, &g.dummy8})
		if (d->image.state.layout != vk::ImageLayout::eGeneral)
			FrameGen::Transition(command, d->image, vk::ImageAspectFlagBits::eColor, vk::ImageLayout::eGeneral,
			                     vk::AccessFlagBits2::eShaderRead | vk::AccessFlagBits2::eShaderWrite,
			                     vk::PipelineStageFlagBits2::eComputeShader);
	return true;
}

bool Ensure(GraphicContext& graphics, Scratch& s, vk::Extent3D extent, vk::Format format) {
	if (s.image.image != nullptr && s.image.extent.width == extent.width && s.image.extent.height == extent.height) return true;
	if (s.view != nullptr) graphics.device.destroyImageView(s.view, nullptr);
	s.view = nullptr;
	if (s.image.image != nullptr) graphics.DeleteImage(s.image);
	s.image.image = nullptr;
	vk::ImageCreateInfo create {};
	create.imageType     = vk::ImageType::e2D;
	create.extent        = vk::Extent3D {extent.width, extent.height, 1};
	create.mipLevels     = 1;
	create.arrayLayers   = 1;
	create.format        = format;
	create.tiling        = vk::ImageTiling::eOptimal;
	create.initialLayout = vk::ImageLayout::eUndefined;
	create.usage = vk::ImageUsageFlagBits::eStorage | vk::ImageUsageFlagBits::eTransferSrc | vk::ImageUsageFlagBits::eSampled;
	create.sharingMode = vk::SharingMode::eExclusive;
	create.samples     = vk::SampleCountFlagBits::e1;
	if (!graphics.CreateImage(create, s.image)) {
		s.image.image = nullptr;
		return false;
	}
	s.image.state = {};
	vk::ImageViewCreateInfo view {};
	view.image            = s.image.image;
	view.viewType         = vk::ImageViewType::e2D;
	view.format           = format;
	view.subresourceRange = {vk::ImageAspectFlagBits::eColor, 0, 1, 0, 1};
	if (graphics.device.createImageView(&view, nullptr, &s.view) != vk::Result::eSuccess) {
		graphics.DeleteImage(s.image);
		s.image.image = nullptr;
		s.view        = nullptr;
		return false;
	}
	return true;
}

bool EnsurePipeline(GraphicContext& graphics) {
	if (g.pipeline != nullptr) return true;
	if (g.failed) return false;
	g.failed          = true; // until it is made
	const auto device = graphics.device;
	std::array<vk::DescriptorSetLayoutBinding, 5> bindings {};
	for (uint32_t i = 0; i < 5; ++i) {
		bindings[i].binding         = i;
		bindings[i].descriptorType  = i < 2 ? vk::DescriptorType::eCombinedImageSampler : vk::DescriptorType::eStorageImage;
		bindings[i].descriptorCount = 1;
		bindings[i].stageFlags      = vk::ShaderStageFlagBits::eCompute;
	}
	vk::DescriptorSetLayoutCreateInfo set_info {};
	set_info.flags        = vk::DescriptorSetLayoutCreateFlagBits::ePushDescriptorKHR;
	set_info.bindingCount = static_cast<uint32_t>(bindings.size());
	set_info.pBindings    = bindings.data();
	if (device.createDescriptorSetLayout(&set_info, nullptr, &g.set_layout) != vk::Result::eSuccess) return false;
	vk::PushConstantRange        push {vk::ShaderStageFlagBits::eCompute, 0, 64};
	vk::PipelineLayoutCreateInfo layout_info {};
	layout_info.setLayoutCount         = 1;
	layout_info.pSetLayouts            = &g.set_layout;
	layout_info.pushConstantRangeCount = 1;
	layout_info.pPushConstantRanges    = &push;
	if (device.createPipelineLayout(&layout_info, nullptr, &g.layout) != vk::Result::eSuccess) return false;
	vk::ShaderModuleCreateInfo module_info {};
	module_info.codeSize    = sizeof(KBM_WARP_SPV);
	module_info.pCode       = KBM_WARP_SPV;
	vk::ShaderModule module = nullptr;
	if (device.createShaderModule(&module_info, nullptr, &module) != vk::Result::eSuccess) return false;
	vk::ComputePipelineCreateInfo pipeline_info {};
	pipeline_info.stage.stage  = vk::ShaderStageFlagBits::eCompute;
	pipeline_info.stage.module = module;
	pipeline_info.stage.pName  = "main";
	pipeline_info.layout       = g.layout;
	const auto created         = device.createComputePipelines(nullptr, 1, &pipeline_info, nullptr, &g.pipeline);
	device.destroyShaderModule(module, nullptr);
	if (created != vk::Result::eSuccess) {
		g.pipeline = nullptr;
		return false;
	}
	vk::SamplerCreateInfo sampler {};
	sampler.magFilter    = vk::Filter::eLinear;
	sampler.minFilter    = vk::Filter::eLinear;
	sampler.mipmapMode   = vk::SamplerMipmapMode::eNearest;
	sampler.addressModeU = vk::SamplerAddressMode::eClampToEdge;
	sampler.addressModeV = vk::SamplerAddressMode::eClampToEdge;
	sampler.addressModeW = vk::SamplerAddressMode::eClampToEdge;
	sampler.maxLod       = 0.0f;
	if (device.createSampler(&sampler, nullptr, &g.sampler) != vk::Result::eSuccess) return false;
	g.failed = false;
	return true;
}

vk::ImageView HudlessView(GraphicContext& graphics, const VulkanImage& image) {
	// One per frame, kept for the next few (the presenter waits for each present's work long before a slot comes back).
	auto& slot  = g.views[g.next_view];
	g.next_view = (g.next_view + 1) % static_cast<uint32_t>(g.views.size());
	if (slot.view != nullptr) graphics.device.destroyImageView(slot.view, nullptr);
	slot = {};
	vk::ImageViewCreateInfo view {};
	view.image            = image.image;
	view.viewType         = vk::ImageViewType::e2D;
	view.format           = image.format;
	view.subresourceRange = {vk::ImageAspectFlagBits::eColor, 0, 1, 0, 1};
	vk::ImageView created = nullptr;
	if (graphics.device.createImageView(&view, nullptr, &created) != vk::Result::eSuccess) return nullptr;
	slot = {image.image, created};
	return created;
}

struct Push {
	float   rect[4];
	float   prev[4];
	float   threshold;
	int32_t radius;
	int32_t mode;
	int32_t write1;
	float   mv_sign;
	float   pad[3];
};
static_assert(sizeof(Push) == 64);

} // namespace

bool On() {
	static const bool on = [] {
		const bool asked = EnvIs("KYTY_KBM_WARP", "1");
		if (asked) {
			std::printf("[warp] camara instantanea encendida (KYTY_KBM_WARP=1): cada fotograma presentado (real o generado con "
			            "FSR 3; real con DLSS-G y sin FG) se desplaza por el giro del raton%s y del mando que aun no muestra, "
			            "leido justo antes de presentarlo; el HUD quieto\n",
			            EnvIs("KYTY_KBM", "1") ? "" : " (sin KYTY_KBM: solo el mando)");
			std::fflush(stdout);
		}
		return asked;
	}();
	return on;
}

Mark TakeMark() {
	Mark m;
	m.kbm_seq = HostInputKbmOnFlip();
	m.turned  = Loader::DemonsSoulsCamera::DirectTurnedMark();
	m.hook_ns = Loader::DemonsSoulsCamera::HookNs();
	m.valid   = true;
	return m;
}

Turn ReadTurn(const Mark& shown) {
	Turn t;
	t.read_ns = NowNs();
	if (!shown.valid) return t;
	static const bool kbm = EnvIs("KYTY_KBM", "1");
	if (kbm) {
		double yaw = 0.0, pitch = 0.0, direct = 0.0;
		if (!HostInputKbmWarpDegrees(shown.kbm_seq, &yaw, &pitch)) yaw = pitch = 0.0;
		// The direct mouse camera turns by exactly counts x degrees per count: its yaw is the calibrated one.
		if (Loader::DemonsSoulsCamera::DirectWarpYawDeg(shown.turned, &direct)) yaw = direct;
		if (std::isfinite(yaw) && std::isfinite(pitch) && (std::fabs(yaw) > 1e-3 || std::fabs(pitch) > 1e-3)) {
			t.yaw += yaw, t.pitch += pitch;
			t.mouse = true;
		}
	}
	double yaw = 0.0, pitch = 0.0;
	if (Loader::DemonsSoulsCamera::PadWarpDeg(shown.hook_ns, t.read_ns, &yaw, &pitch)) {
		t.yaw += yaw, t.pitch += pitch;
		t.pad = true;
	}
	return t;
}

void NoteSkipped(const char* why) {
	std::lock_guard lock(g_mutex);
	Skip(why);
}

void NotePresentCall(const Turn& turn) {
	if (turn.read_ns == 0) return;
	std::lock_guard lock(g_mutex);
	const double ms = static_cast<double>(NowNs() - turn.read_ns) * 1e-6;
	if (ms >= 0.0 && ms < 1000.0) g_stats.ms += ms, g_stats.ms_n++;
}

VulkanImage* Record(GraphicContext& graphics, vk::CommandBuffer command, VulkanImage& final_image, vk::ImageView final_view,
                    VulkanImage* hudless, const Turn& turn, bool write_hudless) {
	std::lock_guard lock(g_mutex);
	g_graphics = &graphics;
	if (!On() || final_image.image == nullptr || final_view == nullptr ||
	    !(final_image.usage & vk::ImageUsageFlagBits::eSampled) || final_image.extent.width == 0 ||
	    final_image.extent.height == 0 || final_image.state.layout != vk::ImageLayout::eTransferSrcOptimal) {
		Skip("imagen");
		return nullptr;
	}
	if (hudless != nullptr &&
	    (hudless->image == nullptr || !(hudless->usage & vk::ImageUsageFlagBits::eSampled) ||
	     hudless->extent.width != final_image.extent.width || hudless->extent.height != final_image.extent.height ||
	     hudless->state.layout != vk::ImageLayout::eTransferSrcOptimal))
		hudless = nullptr; // (the whole image moves this frame)
	if (write_hudless && hudless != nullptr &&
	    (!(hudless->usage & vk::ImageUsageFlagBits::eTransferDst) || !BlitDst(graphics, hudless->format))) {
		Skip("dlssg-sin-hud-escribible"); // (DLSS-G would take the moved 3D for HUD)
		return nullptr;
	}
	if (!EnsurePipeline(graphics) || !EnsureDummies(graphics, command)) {
		Skip("error");
		return nullptr;
	}
	const vk::Extent3D size {final_image.extent.width, final_image.extent.height, 1};
	const bool         write1 = write_hudless && hudless != nullptr;
	if (!Ensure(graphics, g.color, size) || (write1 && !Ensure(graphics, g.hud, size))) {
		Skip("error");
		return nullptr;
	}
	const auto hudless_view = hudless != nullptr ? HudlessView(graphics, *hudless) : final_view;
	if (hudless_view == nullptr) {
		Skip("error");
		return nullptr;
	}
	float rect[4];
	float shift_x = 0.0f, shift_y = 0.0f;
	const bool moved = SourceRect(turn, static_cast<float>(size.width), static_cast<float>(size.height), rect, &shift_x, &shift_y);

	static const float threshold = EnvNum("KYTY_KBM_WARP_THRESHOLD", 3.0f / 1023.0f);
	static const int   radius    = std::clamp(static_cast<int>(EnvNum("KYTY_KBM_WARP_RADIUS", 2.0f)), 0, 6);
	FrameGen::Transition(command, final_image, vk::ImageAspectFlagBits::eColor, vk::ImageLayout::eShaderReadOnlyOptimal,
	                     vk::AccessFlagBits2::eShaderRead, vk::PipelineStageFlagBits2::eComputeShader);
	if (hudless != nullptr)
		FrameGen::Transition(command, *hudless, vk::ImageAspectFlagBits::eColor, vk::ImageLayout::eShaderReadOnlyOptimal,
		                     vk::AccessFlagBits2::eShaderRead, vk::PipelineStageFlagBits2::eComputeShader);
	FrameGen::Transition(command, g.color.image, vk::ImageAspectFlagBits::eColor, vk::ImageLayout::eGeneral,
	                     vk::AccessFlagBits2::eShaderWrite, vk::PipelineStageFlagBits2::eComputeShader);
	if (write1)
		FrameGen::Transition(command, g.hud.image, vk::ImageAspectFlagBits::eColor, vk::ImageLayout::eGeneral,
		                     vk::AccessFlagBits2::eShaderWrite, vk::PipelineStageFlagBits2::eComputeShader);
	{
		vk::DescriptorImageInfo images[5] {};
		images[0] = {g.sampler, final_view, vk::ImageLayout::eShaderReadOnlyOptimal};
		images[1] = {g.sampler, hudless_view, vk::ImageLayout::eShaderReadOnlyOptimal};
		images[2] = {nullptr, g.color.view, vk::ImageLayout::eGeneral};
		images[3] = {nullptr, write1 ? g.hud.view : g.dummy16.view, vk::ImageLayout::eGeneral};
		images[4] = {nullptr, g.dummy8.view, vk::ImageLayout::eGeneral};
		vk::WriteDescriptorSet writes[5] {};
		for (uint32_t i = 0; i < 5; ++i) {
			writes[i].dstBinding      = i;
			writes[i].descriptorCount = 1;
			writes[i].descriptorType  = i < 2 ? vk::DescriptorType::eCombinedImageSampler : vk::DescriptorType::eStorageImage;
			writes[i].pImageInfo      = &images[i];
		}
		const Push push {{rect[0], rect[1], rect[2], rect[3]}, {0.0f, 0.0f, 1.0f, 1.0f}, threshold, radius, 0, write1 ? 1 : 0, 1.0f, {}};
		command.bindPipeline(vk::PipelineBindPoint::eCompute, g.pipeline);
		command.pushDescriptorSetKHR(vk::PipelineBindPoint::eCompute, g.layout, 0, 5, writes);
		command.pushConstants(g.layout, vk::ShaderStageFlagBits::eCompute, 0, sizeof(push), &push);
		command.dispatch((size.width + 7) / 8, (size.height + 7) / 8, 1);
	}
	// All back to transfer sources (the present blit, the HUD-less image's other readers).
	FrameGen::Transition(command, final_image, vk::ImageAspectFlagBits::eColor, vk::ImageLayout::eTransferSrcOptimal,
	                     vk::AccessFlagBits2::eTransferRead, vk::PipelineStageFlagBits2::eTransfer);
	if (write1) {
		// (DLSS-G) its HUD-less image moved as the frame: it takes the HUD where the two differ.
		FrameGen::Transition(command, g.hud.image, vk::ImageAspectFlagBits::eColor, vk::ImageLayout::eTransferSrcOptimal,
		                     vk::AccessFlagBits2::eTransferRead, vk::PipelineStageFlagBits2::eTransfer);
		FrameGen::Transition(command, *hudless, vk::ImageAspectFlagBits::eColor, vk::ImageLayout::eTransferDstOptimal,
		                     vk::AccessFlagBits2::eTransferWrite, vk::PipelineStageFlagBits2::eTransfer);
		vk::ImageBlit blit {};
		blit.srcSubresource = {vk::ImageAspectFlagBits::eColor, 0, 0, 1};
		blit.dstSubresource = {vk::ImageAspectFlagBits::eColor, 0, 0, 1};
		blit.srcOffsets[1]  = vk::Offset3D {static_cast<int32_t>(size.width), static_cast<int32_t>(size.height), 1};
		blit.dstOffsets[1]  = blit.srcOffsets[1];
		command.blitImage(g.hud.image.image, vk::ImageLayout::eTransferSrcOptimal, hudless->image,
		                  vk::ImageLayout::eTransferDstOptimal, 1, &blit, vk::Filter::eNearest);
		FrameGen::Transition(command, *hudless, vk::ImageAspectFlagBits::eColor, vk::ImageLayout::eTransferSrcOptimal,
		                     vk::AccessFlagBits2::eTransferRead, vk::PipelineStageFlagBits2::eTransfer);
	} else if (hudless != nullptr) {
		FrameGen::Transition(command, *hudless, vk::ImageAspectFlagBits::eColor, vk::ImageLayout::eTransferSrcOptimal,
		                     vk::AccessFlagBits2::eTransferRead, vk::PipelineStageFlagBits2::eTransfer);
	}
	FrameGen::Transition(command, g.color.image, vk::ImageAspectFlagBits::eColor, vk::ImageLayout::eTransferSrcOptimal,
	                     vk::AccessFlagBits2::eTransferRead, vk::PipelineStageFlagBits2::eTransfer);
	if (hudless == nullptr) Skip("aviso-sin-imagen-sin-HUD(HUD movido)");
	if (g.logs < 3 && moved) {
		++g.logs;
		std::printf("[warp] 3D desplazado %.1f,%.1f px (%.2f / %.2f grados%s%s) %s%s (%ux%u)\n", shift_x, shift_y, turn.yaw,
		            turn.pitch, turn.mouse ? ", raton" : "", turn.pad ? ", mando" : "",
		            hudless != nullptr ? "bajo el HUD quieto" : "(sin imagen sin HUD: el HUD tambien)",
		            write1 ? ", imagen sin HUD de DLSS-G desplazada igual" : "", size.width, size.height);
		std::fflush(stdout);
	}
	Count(turn, false, moved);
	return &g.color.image;
}

// ---- FSR 3 (FFX's presentCallback) ----

namespace {

struct FsrFrame {
	uint64_t   id = 0;
	Mark       mark, prev; // its real frame's, and the real frame before (the generated frame lies between)
	int        mask = -1;
	vk::Rect2D region {};
	int64_t    bound_ns = 0;
};
std::array<FsrFrame, 8> g_fsr {};
Mark                    g_fsr_pending, g_fsr_last;
int                     g_fsr_pending_mask = -1;
bool                    g_fsr_states_logged = false;

void Barrier(vk::CommandBuffer command, vk::Image image, vk::ImageLayout from, vk::ImageLayout to, vk::AccessFlags2 access,
             vk::PipelineStageFlags2 stage) {
	vk::ImageMemoryBarrier2 barrier {};
	barrier.srcStageMask        = vk::PipelineStageFlagBits2::eAllCommands;
	barrier.srcAccessMask       = vk::AccessFlagBits2::eMemoryWrite | vk::AccessFlagBits2::eMemoryRead;
	barrier.dstStageMask        = stage;
	barrier.dstAccessMask       = access;
	barrier.oldLayout           = from;
	barrier.newLayout           = to;
	barrier.srcQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED;
	barrier.dstQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED;
	barrier.image               = image;
	barrier.subresourceRange    = {vk::ImageAspectFlagBits::eColor, 0, 1, 0, 1};
	vk::DependencyInfo dependency {};
	dependency.imageMemoryBarrierCount = 1;
	dependency.pImageMemoryBarriers    = &barrier;
	command.pipelineBarrier2(dependency);
}

Mark Between(const Mark& a, const Mark& b) {
	if (!a.valid) return b;
	Mark m    = b;
	m.kbm_seq = a.kbm_seq; // (the earlier frame's reads: the later ones are not in the generated frame yet)
	m.turned  = a.turned + (b.turned - a.turned) / 2;
	m.hook_ns = a.hook_ns != 0 && b.hook_ns != 0 ? a.hook_ns + (b.hook_ns - a.hook_ns) / 2 : b.hook_ns;
	return m;
}

} // namespace

void NoteFsrFrame(const Mark& mark) {
	std::lock_guard lock(g_mutex);
	g_fsr_pending      = mark;
	g_fsr_pending_mask = -1;
}

void RecordFsrMask(GraphicContext& graphics, vk::CommandBuffer command, VulkanImage& final_copy, vk::ImageView final_view,
                   VulkanImage& hudless, vk::ImageView hudless_view) {
	std::lock_guard lock(g_mutex);
	g_graphics = &graphics;
	if (final_view == nullptr || hudless_view == nullptr || final_copy.extent.width != hudless.extent.width ||
	    final_copy.extent.height != hudless.extent.height || !EnsurePipeline(graphics) || !EnsureDummies(graphics, command))
		return;
	const uint32_t index = g.next_mask;
	auto&          mask  = g.masks[index];
	const vk::Extent3D size {final_copy.extent.width, final_copy.extent.height, 1};
	if (!Ensure(graphics, mask, size, vk::Format::eR8Unorm)) return;
	g.next_mask = (g.next_mask + 1) % static_cast<uint32_t>(g.masks.size());
	FrameGen::Transition(command, final_copy, vk::ImageAspectFlagBits::eColor, vk::ImageLayout::eShaderReadOnlyOptimal,
	                     vk::AccessFlagBits2::eShaderRead, vk::PipelineStageFlagBits2::eComputeShader);
	FrameGen::Transition(command, hudless, vk::ImageAspectFlagBits::eColor, vk::ImageLayout::eShaderReadOnlyOptimal,
	                     vk::AccessFlagBits2::eShaderRead, vk::PipelineStageFlagBits2::eComputeShader);
	FrameGen::Transition(command, mask.image, vk::ImageAspectFlagBits::eColor, vk::ImageLayout::eGeneral,
	                     vk::AccessFlagBits2::eShaderWrite, vk::PipelineStageFlagBits2::eComputeShader);
	static const float threshold = EnvNum("KYTY_KBM_WARP_THRESHOLD", 3.0f / 1023.0f);
	static const int   radius    = std::clamp(static_cast<int>(EnvNum("KYTY_KBM_WARP_RADIUS", 2.0f)), 0, 6);
	vk::DescriptorImageInfo images[5] {};
	images[0] = {g.sampler, final_view, vk::ImageLayout::eShaderReadOnlyOptimal};
	images[1] = {g.sampler, hudless_view, vk::ImageLayout::eShaderReadOnlyOptimal};
	images[2] = {nullptr, g.dummy16.view, vk::ImageLayout::eGeneral};
	images[3] = {nullptr, g.dummy16.view, vk::ImageLayout::eGeneral};
	images[4] = {nullptr, mask.view, vk::ImageLayout::eGeneral};
	vk::WriteDescriptorSet writes[5] {};
	for (uint32_t i = 0; i < 5; ++i) {
		writes[i].dstBinding      = i;
		writes[i].descriptorCount = 1;
		writes[i].descriptorType  = i < 2 ? vk::DescriptorType::eCombinedImageSampler : vk::DescriptorType::eStorageImage;
		writes[i].pImageInfo      = &images[i];
	}
	const Push push {{0.0f, 0.0f, 1.0f, 1.0f}, {0.0f, 0.0f, 1.0f, 1.0f}, threshold, radius, 3, 0, 1.0f, {}};
	command.bindPipeline(vk::PipelineBindPoint::eCompute, g.pipeline);
	command.pushDescriptorSetKHR(vk::PipelineBindPoint::eCompute, g.layout, 0, 5, writes);
	command.pushConstants(g.layout, vk::ShaderStageFlagBits::eCompute, 0, sizeof(push), &push);
	command.dispatch((size.width + 7) / 8, (size.height + 7) / 8, 1);
	FrameGen::Transition(command, mask.image, vk::ImageAspectFlagBits::eColor, vk::ImageLayout::eShaderReadOnlyOptimal,
	                     vk::AccessFlagBits2::eShaderRead, vk::PipelineStageFlagBits2::eAllCommands);
	g_fsr_pending_mask = static_cast<int>(index);
}

void BindFsrFrame(uint64_t id, vk::Rect2D region) {
	std::lock_guard lock(g_mutex);
	auto& f    = g_fsr[id % g_fsr.size()];
	f.id       = id;
	f.mark     = g_fsr_pending;
	f.prev     = g_fsr_last;
	f.mask     = g_fsr_pending_mask;
	f.region   = region;
	f.bound_ns = NowNs();
	g_fsr_last = g_fsr_pending;
	g_fsr_pending      = {};
	g_fsr_pending_mask = -1;
}

void RecordFsrPresent(vk::CommandBuffer command, vk::Image back, vk::ImageLayout back_layout, vk::Image out,
                      vk::ImageLayout out_layout, vk::Extent2D extent, vk::Format format, bool generated, uint64_t id) {
	std::lock_guard lock(g_mutex);
	if (!g_fsr_states_logged) {
		g_fsr_states_logged = true;
		std::printf("[warp] FSR 3: presentCallback de FFX en uso (backbuffer %s, salida %s, %ux%u %s)\n",
		            vk::to_string(back_layout).c_str(), vk::to_string(out_layout).c_str(), extent.width, extent.height,
		            vk::to_string(format).c_str());
		std::fflush(stdout);
	}
	const vk::ImageLayout out_final = out_layout == vk::ImageLayout::eUndefined ? vk::ImageLayout::ePresentSrcKHR : out_layout;
	const FsrFrame*       frame     = nullptr;
	for (const auto& f: g_fsr)
		if (f.id == id && f.bound_ns != 0) frame = &f;
	const char* why = nullptr;
	GraphicContext* graphics = g_graphics;
	if (frame == nullptr) why = "fsr-sin-fotograma";
	else if (!frame->mark.valid) why = "menu-o-sin-escena-3D";
	else if (frame->mask < 0) why = "fsr-sin-mascara-HUD";
	else if (graphics == nullptr || g.pipeline == nullptr || g.dummy16.view == nullptr) why = "error";
	else if (g.masks[frame->mask].image.extent.width != extent.width || g.masks[frame->mask].image.extent.height != extent.height)
		why = "fsr-tamano";
	else if (!BlitDst(*graphics, format)) why = "fsr-formato";
	else if (!Ensure(*graphics, g.fsr_color, {extent.width, extent.height, 1})) why = "error";
	vk::ImageView back_view = nullptr;
	if (why == nullptr) {
		vk::ImageViewCreateInfo view {};
		view.image            = back;
		view.viewType         = vk::ImageViewType::e2D;
		view.format           = format;
		view.subresourceRange = {vk::ImageAspectFlagBits::eColor, 0, 1, 0, 1};
		if (graphics->device.createImageView(&view, nullptr, &back_view) != vk::Result::eSuccess) {
			back_view = nullptr;
			why       = "error";
		} else {
			auto& slot = g.back_views[g.next_back_view];
			g.next_back_view = (g.next_back_view + 1) % static_cast<uint32_t>(g.back_views.size());
			if (slot != nullptr) graphics->device.destroyImageView(slot, nullptr);
			slot = back_view;
		}
	}
	if (why != nullptr) {
		// As FFX does without a callback: the frame copied as it is.
		Barrier(command, back, back_layout, vk::ImageLayout::eTransferSrcOptimal, vk::AccessFlagBits2::eTransferRead,
		        vk::PipelineStageFlagBits2::eTransfer);
		Barrier(command, out, out_layout, vk::ImageLayout::eTransferDstOptimal, vk::AccessFlagBits2::eTransferWrite,
		        vk::PipelineStageFlagBits2::eTransfer);
		vk::ImageCopy copy {};
		copy.srcSubresource = {vk::ImageAspectFlagBits::eColor, 0, 0, 1};
		copy.dstSubresource = {vk::ImageAspectFlagBits::eColor, 0, 0, 1};
		copy.extent         = vk::Extent3D {extent.width, extent.height, 1};
		command.copyImage(back, vk::ImageLayout::eTransferSrcOptimal, out, vk::ImageLayout::eTransferDstOptimal, copy);
		Barrier(command, back, vk::ImageLayout::eTransferSrcOptimal, back_layout == vk::ImageLayout::eUndefined ? vk::ImageLayout::eGeneral : back_layout,
		        vk::AccessFlagBits2::eMemoryRead | vk::AccessFlagBits2::eMemoryWrite, vk::PipelineStageFlagBits2::eAllCommands);
		Barrier(command, out, vk::ImageLayout::eTransferDstOptimal, out_final, vk::AccessFlagBits2::eMemoryRead,
		        vk::PipelineStageFlagBits2::eAllCommands);
		Skip(why);
		return;
	}
	const Turn turn = ReadTurn(generated ? Between(frame->prev, frame->mark) : frame->mark);
	{
		const double late = static_cast<double>(turn.read_ns - frame->bound_ns) * 1e-6;
		if (late >= 0.0 && late < 1000.0) g_stats.late_ms += late, g_stats.late_n++;
	}
	const auto& r  = frame->region;
	const float rw = static_cast<float>(std::max(1u, r.extent.width)), rh = static_cast<float>(std::max(1u, r.extent.height));
	float rect[4];
	float shift_x = 0.0f, shift_y = 0.0f;
	const bool moved = SourceRect(turn, rw, rh, rect, &shift_x, &shift_y);
	const float W = static_cast<float>(extent.width), H = static_cast<float>(extent.height);
	const float region_uv[4] = {static_cast<float>(r.offset.x) / W, static_cast<float>(r.offset.y) / H, rw / W, rh / H};
	auto&       mask         = g.masks[frame->mask];
	Barrier(command, back, back_layout, vk::ImageLayout::eShaderReadOnlyOptimal, vk::AccessFlagBits2::eShaderRead,
	        vk::PipelineStageFlagBits2::eComputeShader);
	Barrier(command, mask.image.image, vk::ImageLayout::eShaderReadOnlyOptimal, vk::ImageLayout::eShaderReadOnlyOptimal,
	        vk::AccessFlagBits2::eShaderRead, vk::PipelineStageFlagBits2::eComputeShader);
	Barrier(command, g.fsr_color.image.image, vk::ImageLayout::eUndefined, vk::ImageLayout::eGeneral,
	        vk::AccessFlagBits2::eShaderWrite, vk::PipelineStageFlagBits2::eComputeShader);
	{
		static const float threshold = EnvNum("KYTY_KBM_WARP_THRESHOLD", 3.0f / 1023.0f);
		vk::DescriptorImageInfo images[5] {};
		images[0] = {g.sampler, back_view, vk::ImageLayout::eShaderReadOnlyOptimal};
		images[1] = {g.sampler, mask.view, vk::ImageLayout::eShaderReadOnlyOptimal};
		images[2] = {nullptr, g.fsr_color.view, vk::ImageLayout::eGeneral};
		images[3] = {nullptr, g.dummy16.view, vk::ImageLayout::eGeneral};
		images[4] = {nullptr, g.dummy8.view, vk::ImageLayout::eGeneral};
		vk::WriteDescriptorSet writes[5] {};
		for (uint32_t i = 0; i < 5; ++i) {
			writes[i].dstBinding      = i;
			writes[i].descriptorCount = 1;
			writes[i].descriptorType  = i < 2 ? vk::DescriptorType::eCombinedImageSampler : vk::DescriptorType::eStorageImage;
			writes[i].pImageInfo      = &images[i];
		}
		const Push push {{rect[0], rect[1], rect[2], rect[3]},
		                 {region_uv[0], region_uv[1], region_uv[2], region_uv[3]},
		                 threshold,
		                 0,
		                 2,
		                 0,
		                 1.0f,
		                 {}};
		command.bindPipeline(vk::PipelineBindPoint::eCompute, g.pipeline);
		command.pushDescriptorSetKHR(vk::PipelineBindPoint::eCompute, g.layout, 0, 5, writes);
		command.pushConstants(g.layout, vk::ShaderStageFlagBits::eCompute, 0, sizeof(push), &push);
		command.dispatch((extent.width + 7) / 8, (extent.height + 7) / 8, 1);
	}
	g.fsr_color.image.state = {}; // (tracked by hand here: the callback's command lists are FFX's)
	Barrier(command, g.fsr_color.image.image, vk::ImageLayout::eGeneral, vk::ImageLayout::eTransferSrcOptimal,
	        vk::AccessFlagBits2::eTransferRead, vk::PipelineStageFlagBits2::eTransfer);
	Barrier(command, back, vk::ImageLayout::eShaderReadOnlyOptimal,
	        back_layout == vk::ImageLayout::eUndefined ? vk::ImageLayout::eGeneral : back_layout,
	        vk::AccessFlagBits2::eMemoryRead | vk::AccessFlagBits2::eMemoryWrite, vk::PipelineStageFlagBits2::eAllCommands);
	Barrier(command, out, out_layout, vk::ImageLayout::eTransferDstOptimal, vk::AccessFlagBits2::eTransferWrite,
	        vk::PipelineStageFlagBits2::eTransfer);
	vk::ImageBlit blit {};
	blit.srcSubresource = {vk::ImageAspectFlagBits::eColor, 0, 0, 1};
	blit.dstSubresource = {vk::ImageAspectFlagBits::eColor, 0, 0, 1};
	blit.srcOffsets[1]  = vk::Offset3D {static_cast<int32_t>(extent.width), static_cast<int32_t>(extent.height), 1};
	blit.dstOffsets[1]  = blit.srcOffsets[1];
	command.blitImage(g.fsr_color.image.image, vk::ImageLayout::eTransferSrcOptimal, out, vk::ImageLayout::eTransferDstOptimal,
	                  1, &blit, vk::Filter::eNearest);
	Barrier(command, out, vk::ImageLayout::eTransferDstOptimal, out_final, vk::AccessFlagBits2::eMemoryRead,
	        vk::PipelineStageFlagBits2::eAllCommands);
	if (g.logs < 3 && moved) {
		++g.logs;
		std::printf("[warp] FSR 3 %s desplazado %.1f,%.1f px (%.2f / %.2f grados%s%s) bajo el HUD quieto (%ux%u)\n",
		            generated ? "generado" : "real", shift_x, shift_y, turn.yaw, turn.pitch, turn.mouse ? ", raton" : "",
		            turn.pad ? ", mando" : "", extent.width, extent.height);
		std::fflush(stdout);
	}
	Count(turn, generated, moved);
}

} // namespace Libs::Graphics::KbmWarp
