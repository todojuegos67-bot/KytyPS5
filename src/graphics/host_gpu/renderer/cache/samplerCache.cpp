#include "graphics/host_gpu/renderer/cache/samplerCache.h"

#include "common/assert.h"
#include "common/logging/log.h"
#include "graphics/guest_gpu/gpu_defs.h"
#include "graphics/host_gpu/renderer/renderContext.h"
#include "loader/demonsSoulsRenderSize.h" // (texturas nitidas: g_lod_render_height / g_lod_display_height)
#include "local/ajuste-vivo.h"
#include "port-live.h" // Traido de todojuegos67-bot/kytyps5 (GPL-2): (menu-nativo-ui) filtrado anisotropico en vivo

#include <algorithm>
#include <atomic>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>

namespace Libs::Graphics {

namespace {
std::atomic<float> g_upscale_lod_bias {0.0f};
} // namespace

void SetUpscaleLodBias(float bias) {
	g_upscale_lod_bias.store(bias, std::memory_order_relaxed);
}

// Traido de todojuegos67-bot/kytyps5 (GPL-2): "Texturas nitidas", tal cual del fork viejo.
// KYTY_TEXTURE_LOD_BIAS=<float|auto> (default off): an extra mip LOD bias for scene textures when the 3D renders below
// the display and an upscaler (DLSS/XeSS/FSR) makes the display image - the vendors' log2(render/display), so the mips
// are picked for the output's resolution, not the render's. "auto": log2(render height / display height) from what
// KYTY_UPSCALE_RATIO resolved to (loader/demonsSoulsRenderSize), clamped to [-2, 0]; a number: that bias exactly
// (e.g. -1 more for DLSS). Process-constant, so the guest-field sampler key stays valid.
static float TextureLodBiasEnv();
// (menu-nativo-ui) PortLive::tex_sharp >= 0: the mode chosen in the game's Options (0 off, 1 auto, 2 extra: auto - 1, at
// least -2; -0.5 without an upscaler), as ds-settings.cpp's BuildLaunch writes KYTY_TEXTURE_LOD_BIAS; else the environment's.
float SamplerCache::TextureLodBias() {
	const int mode = PortLive::tex_sharp.load(std::memory_order_relaxed);
	if (mode < 0) return TextureLodBiasEnv();
	if (mode == 0) return 0.0f;
	// (reescalado-vivo) From the render height in effect (DemonsSoulsRenderSize: SetRenderHeightLive updates it), so a
	// live Resolución 3D / Calidad del reescalado moves the bias with it; the bias is in the sampler key (new samplers).
	const uint32_t render  = Loader::DemonsSoulsRenderSize::g_lod_render_height;
	const uint32_t display = Loader::DemonsSoulsRenderSize::g_lod_display_height;
	double         ratio   = render != 0 && display != 0 ? static_cast<double>(display) / render : 0.0;
	if (ratio == 0.0) {
		const char* r = std::getenv("KYTY_UPSCALE_RATIO");
		ratio         = r != nullptr ? std::strtod(r, nullptr) : 0.0;
	}
	const float auto_bias = ratio >= 1.0 ? std::clamp(static_cast<float>(-std::log2(ratio)), -2.0f, 0.0f) : 0.0f;
	const float extra     = static_cast<float>(std::max(-2.0, ratio > 1.0 ? -std::log2(ratio) - 1.0 : -0.5));
	static std::atomic<uint32_t> logged {0};
	if (logged.exchange(render, std::memory_order_relaxed) != render) {
		std::printf("[reescalado-vivo] LOD bias de texturas: render %u / pantalla %u -> auto %.3f, extra %.3f (actualizado)\n",
		            render, display, auto_bias, extra);
		std::fflush(stdout);
	}
	const float bias = mode == 1 ? auto_bias : extra;
	// (menu-22) Redondeado a 1/256 (la precision de la tarjeta): el mismo ratio a otra salida (2160/1270, 1440/847) da los
	// mismos samplers, no otros nuevos por cada resolucion probada.
	return AjusteVivo::Vivo() ? std::round(bias * 256.0f) / 256.0f : bias;
}

static float TextureLodBiasEnv() {
	static const float bias = [] {
		const char* e = std::getenv("KYTY_TEXTURE_LOD_BIAS");
		if (e == nullptr || *e == 0) return 0.0f;
		float v = 0.0f;
		if (std::strcmp(e, "auto") == 0) {
			uint32_t render  = Loader::DemonsSoulsRenderSize::g_lod_render_height;
			uint32_t display = Loader::DemonsSoulsRenderSize::g_lod_display_height;
			if (render == 0 || display == 0) {
				const char* r = std::getenv("KYTY_UPSCALE_RATIO");
				const double ratio = r != nullptr ? std::strtod(r, nullptr) : 0.0;
				if (ratio >= 1.0) {
					display = 2160;
					render  = static_cast<uint32_t>(std::lround(display / ratio));
				}
			}
			if (render != 0 && display != 0)
				v = std::clamp(static_cast<float>(std::log2(static_cast<double>(render) / display)), -2.0f, 0.0f);
			std::printf("Texture LOD bias: %.3f (auto from render %u / display %u)\n", v, render, display);
		} else {
			v = static_cast<float>(std::atof(e));
			std::printf("Texture LOD bias: %.3f (KYTY_TEXTURE_LOD_BIAS)\n", v);
		}
		std::fflush(stdout);
		return v;
	}();
	return bias;
}

bool SamplerCache::LodBiasLegacyAll() {
	static const bool all = [] {
		const char* e = std::getenv("KYTY_TEXTURE_LOD_BIAS_ALL");
		return e != nullptr && e[0] == '1';
	}();
	return all;
}

// The scene-texture test: linear min filter and linear mips, a max LOD of at least 1 above the min, no depth compare
// (shadow maps), normalized coordinates. Render targets and post-process buffers are sampled with no mips.
bool SamplerCache::IsSceneSampler(const ShaderSamplerResource& r) {
	const auto min_filter = static_cast<Prospero::SamplerFilter>(r.XyMinFilter());
	if (min_filter != Prospero::SamplerFilter::kBilinear && min_filter != Prospero::SamplerFilter::kAnisoLinear) return false;
	if (static_cast<Prospero::SamplerMipFilter>(r.MipFilter()) != Prospero::SamplerMipFilter::kLinear) return false;
	if (r.DepthCompareFunc() != 0 || r.ForceUnormCoords()) return false;
	const float min_lod = static_cast<float>(r.MinLod()) / 256.0f;
	const float max_lod = static_cast<float>(r.MaxLod()) / 256.0f;
	return max_lod >= 1.0f && max_lod > min_lod;
}

SamplerCache::~SamplerCache() {
	for (const auto& [key, sampler]: m_samplers) {
		(void)key;
		m_graphics.device.destroySampler(sampler, nullptr);
	}
}

bool UpscaleBiasApplies(bool pixel, uint32_t color_targets) {
	static const uint32_t least = [] {
		const char* value = std::getenv("KYTY_UPSCALE_LOD_BIAS_TARGETS");
		return value != nullptr && *value != 0 ? static_cast<uint32_t>(std::strtoul(value, nullptr, 10)) : 3u;
	}();
	return pixel && (color_targets == 0 || color_targets >= least);
}

// Traido de todojuegos67-bot/kytyps5 (GPL-2). KYTY_FORCE_AF=2..16 (the launcher's "Filtrado x16") or the game's Options
// entry live (PortLive::force_af >= 0: 0 off, else 2..16): anisotropic filtering forced on the scene textures' samplers.
static float ForcedAf() {
	const float live = PortLive::force_af.load(std::memory_order_relaxed);
	if (live >= 0.0f) return live >= 2.0f ? (live > 16.0f ? 16.0f : live) : 0.0f;
	static const float env = [] {
		const char* e = std::getenv("KYTY_FORCE_AF");
		const float v = e != nullptr ? static_cast<float>(std::atof(e)) : 0.0f;
		return v >= 2.0f ? (v > 16.0f ? 16.0f : v) : 0.0f;
	}();
	return env;
}

vk::Sampler SamplerCache::GetSampler(const ShaderSamplerResource& r, bool material, bool lod_bias) {
	// (texturas nitidas, as the old fork's MakeKey) The bias flag only splits the key when a bias is on and the legacy mode
	// (sampler-level) is off; the bias in effect is part of the key (changed in the game's Options: new samplers). Off: the
	// key as it was.
	lod_bias = lod_bias && TextureLodBias() != 0.0f && !LodBiasLegacyAll();
	const float    key_bias = (lod_bias || LodBiasLegacyAll()) ? TextureLodBias() : 0.0f;
	const uint32_t key_lb   = static_cast<uint32_t>(static_cast<int32_t>(std::lround(key_bias * 64.0f)) & 0xffff);
	// (A material's sampler is one of its own only while the upscaler's bias is on: else it would be the same one.)
	const auto biased = static_cast<uint32_t>(material) *
	                    static_cast<uint32_t>(g_upscale_lod_bias.load(std::memory_order_relaxed) != 0.0f);
	// (The forced AF in effect is part of the key: changed in the game's Options, the next binds get samplers made with
	// the new value; the old ones stay valid in the map.)
	const float      force_af = ForcedAf();
	const SamplerKey key {r.fields[0], r.fields[1], r.fields[2], r.fields[3], biased | (static_cast<uint32_t>(force_af) << 1u) |
	                                                                       (lod_bias ? 0x80u : 0u) | (key_lb << 16u)};
	// Samplers live as long as the cache: a thread's recent lookups need neither the lock nor
	// the map.
	struct Recent {
		const SamplerCache* owner = nullptr;
		SamplerKey          key {};
		vk::Sampler         sampler;
	};
	thread_local std::array<Recent, 64> recent {};
	auto& slot = recent[SamplerKeyHash {}(key) % recent.size()];
	if (slot.owner == this && slot.key == key) return slot.sampler;

	Common::LockGuard lock(m_mutex);
	if (auto iter = m_samplers.find(key); iter != m_samplers.end()) {
		slot = {this, key, iter->second};
		return iter->second;
	}

	float      aniso_ratio = 1.0f;
	const auto mag_filter  = r.XyMagFilter();
	const auto min_filter  = r.XyMinFilter();

	auto is_aniso_filter = [](uint8_t filter) {
		switch (static_cast<Prospero::SamplerFilter>(filter)) {
			case Prospero::SamplerFilter::kAnisoPoint:
			case Prospero::SamplerFilter::kAnisoLinear: return true;
			case Prospero::SamplerFilter::kPoint:
			case Prospero::SamplerFilter::kBilinear: return false;
			default: EXIT("unknown sampler filter: %u\n", filter);
		}
		return false;
	};

	auto to_vk_filter = [](uint8_t filter) {
		switch (static_cast<Prospero::SamplerFilter>(filter)) {
			case Prospero::SamplerFilter::kPoint:
			case Prospero::SamplerFilter::kAnisoPoint: return vk::Filter::eNearest;
			case Prospero::SamplerFilter::kBilinear:
			case Prospero::SamplerFilter::kAnisoLinear: return vk::Filter::eLinear;
			default: EXIT("unknown sampler filter: %u\n", filter);
		}
		return vk::Filter::eNearest;
	};

	const bool aniso = is_aniso_filter(mag_filter) || is_aniso_filter(min_filter);
	if (aniso) {
		switch (static_cast<Prospero::SamplerAnisoRatio>(r.MaxAnisoRatio())) {
			case Prospero::SamplerAnisoRatio::kOne: aniso_ratio = 1.0f; break;
			case Prospero::SamplerAnisoRatio::kTwo: aniso_ratio = 2.0f; break;
			case Prospero::SamplerAnisoRatio::kFour: aniso_ratio = 4.0f; break;
			case Prospero::SamplerAnisoRatio::kEight: aniso_ratio = 8.0f; break;
			case Prospero::SamplerAnisoRatio::kSixteen: aniso_ratio = 16.0f; break;
			default:
				EXIT("unknown ratio: %d dwords=%08x,%08x,%08x,%08x\n",
				     static_cast<int>(r.MaxAnisoRatio()), r.fields[0], r.fields[1], r.fields[2],
				     r.fields[3]);
		}
	}

	const auto mip_filter = r.MipFilter();
	float      min_lod    = 0.0f;
	float      max_lod    = 0.0f;
	if (static_cast<Prospero::SamplerMipFilter>(mip_filter) != Prospero::SamplerMipFilter::kNone) {
		min_lod = static_cast<float>(r.MinLod()) / 256.0f;
		max_lod = static_cast<float>(r.MaxLod()) / 256.0f;
	}

	vk::SamplerCreateInfo sampler_info {};

	auto to_vk_address_mode = [](uint8_t clamp) {
		switch (static_cast<Prospero::SamplerClampMode>(clamp)) {
			case Prospero::SamplerClampMode::kWrap: return vk::SamplerAddressMode::eRepeat;
			case Prospero::SamplerClampMode::kMirror:
				return vk::SamplerAddressMode::eMirroredRepeat;
			case Prospero::SamplerClampMode::kClampLastTexel:
				return vk::SamplerAddressMode::eClampToEdge;
			case Prospero::SamplerClampMode::kMirrorOnceLastTexel:
				return vk::SamplerAddressMode::eMirrorClampToEdge;
			case Prospero::SamplerClampMode::kClampHalfBorder:
				return vk::SamplerAddressMode::eClampToBorder;
			case Prospero::SamplerClampMode::kMirrorOnceHalfBorder:
				return vk::SamplerAddressMode::eMirrorClampToEdge;
			case Prospero::SamplerClampMode::kClampBorder:
				return vk::SamplerAddressMode::eClampToBorder;
			case Prospero::SamplerClampMode::kMirrorOnceBorder:
				return vk::SamplerAddressMode::eMirrorClampToEdge;
			default: EXIT("unknown clamp: %u\n", clamp);
		}
		return vk::SamplerAddressMode::eClampToBorder;
	};

	// Float border colors: the game samples UNORM, float and depth formats, for which Vulkan leaves an INT border color
	// undefined (read as its bits as a float, opaque white is ~0). A shadow map's compare sampler clamped to an opaque white
	// border (lit outside the map) then read as in shadow, and past sunShadowMaxDistance, which the Low and Lowest presets
	// shorten, surfaces went dark. Transparent black is zero either way; integer formats would want INT colors.
	vk::BorderColor border = vk::BorderColor::eFloatTransparentBlack;
	switch (static_cast<Prospero::SamplerBorderColor>(r.BorderColorType())) {
		case Prospero::SamplerBorderColor::kTransBlack:
			border = vk::BorderColor::eFloatTransparentBlack;
			break;
		case Prospero::SamplerBorderColor::kOpaqueBlack:
			border = vk::BorderColor::eFloatOpaqueBlack;
			break;
		case Prospero::SamplerBorderColor::kOpaqueWhite:
			border = vk::BorderColor::eFloatOpaqueWhite;
			break;
		case Prospero::SamplerBorderColor::kFromTable:
			LOGF(
			    "temporary: approximating table border color as transparent black, index = %" PRIu16
			    "\n",
			    r.BorderColorPtr());
			border = vk::BorderColor::eFloatTransparentBlack;
			break;
		default: EXIT("unknown border color: %d", static_cast<int>(r.BorderColorType()));
	}

	sampler_info.magFilter = to_vk_filter(mag_filter);
	sampler_info.minFilter = to_vk_filter(min_filter);
	sampler_info.mipmapMode =
	    (static_cast<Prospero::SamplerMipFilter>(mip_filter) == Prospero::SamplerMipFilter::kLinear
	         ? vk::SamplerMipmapMode::eLinear
	         : vk::SamplerMipmapMode::eNearest);
	sampler_info.addressModeU = to_vk_address_mode(r.ClampX());
	sampler_info.addressModeV = to_vk_address_mode(r.ClampY());
	sampler_info.addressModeW = to_vk_address_mode(r.ClampZ());
	sampler_info.mipLodBias =
	    static_cast<float>(static_cast<int16_t>((r.LodBias() ^ 0x2000u) - 0x2000u)) / 256.0f;
	// The upscaler's texture LOD bias (SetUpscaleLodBias; issue #224): textures read at the output's resolution, not the
	// 3D's. Only the materials' samplers (`material`, UpscaleBiasApplies), anisotropic and mipmapped: the frame's other
	// passes read their images and lighting at levels they pick themselves, which a sampler's bias moves too.
	if (const float bias = g_upscale_lod_bias.load(std::memory_order_relaxed) * static_cast<float>(biased);
	    bias != 0.0f && aniso && static_cast<Prospero::SamplerMipFilter>(mip_filter) != Prospero::SamplerMipFilter::kNone &&
	    !r.ForceUnormCoords()) {
		sampler_info.mipLodBias += bias;
		if (static bool noted = false; !noted) {
			noted = true;
			std::printf("Samplers: the materials' (anisotropic) read with the upscaler's texture LOD bias %.2f\n", bias);
			std::fflush(stdout);
		}
	}
	sampler_info.anisotropyEnable        = (aniso ? VK_TRUE : VK_FALSE);
	sampler_info.maxAnisotropy           = aniso_ratio;
	// (Forced AF: only scene texture samplers - linear min/mag and mips, MaxLod >= 1 and > MinLod, no depth compare,
	// normalized coordinates. Point, unnormalized, shadow and no-mip samplers (render targets, post-process, the fog's
	// lookups) keep the guest's: forcing AF on them broke the ground mist, white puffs along walls.)
	if (force_af > 0.0f && sampler_info.minFilter == vk::Filter::eLinear && sampler_info.magFilter == vk::Filter::eLinear &&
	    sampler_info.mipmapMode == vk::SamplerMipmapMode::eLinear && r.DepthCompareFunc() == 0 && !r.ForceUnormCoords() &&
	    max_lod >= 1.0f && max_lod > min_lod && force_af > (aniso ? aniso_ratio : 1.0f)) {
		sampler_info.anisotropyEnable = VK_TRUE;
		sampler_info.maxAnisotropy    = force_af;
		if (static bool noted = false; !noted) {
			noted = true;
			std::printf("Samplers: anisotropic filtering forced x%.0f on the scene textures (KYTY_FORCE_AF / the game's Options)\n",
			            static_cast<double>(force_af));
			std::fflush(stdout);
		}
	}
	// KYTY_TEXTURE_LOD_BIAS (traido del fork viejo): applied only to the variant the descriptor code asks for (lod_bias,
	// keyed apart) - it decides per bound IMAGE + sampler pair (2D BC color textures of 512+ texels and 8+ mips that the GPU
	// never wrote; pipeline/descriptors.cpp), so fog/smoke/noise volumes, small or uncompressed or GPU-written images keep
	// the guest's bias. KYTY_TEXTURE_LOD_BIAS_ALL=1 (legacy): every scene sampler not clamped on both U and V.
	if (const float extra = TextureLodBias(); extra != 0.0f) {
		const auto clamps = [](vk::SamplerAddressMode m) {
			return m == vk::SamplerAddressMode::eClampToEdge || m == vk::SamplerAddressMode::eClampToBorder;
		};
		const bool apply = LodBiasLegacyAll()
		                       ? IsSceneSampler(r) && !(clamps(sampler_info.addressModeU) && clamps(sampler_info.addressModeV))
		                       : lod_bias && IsSceneSampler(r);
		if (apply) {
			static const float limit = m_graphics.physical_device_properties.limits.maxSamplerLodBias;
			sampler_info.mipLodBias = std::clamp(sampler_info.mipLodBias + extra, -limit, limit);
		}
	}
	sampler_info.compareEnable           = (r.DepthCompareFunc() != 0 ? VK_TRUE : VK_FALSE);
	sampler_info.compareOp               = static_cast<vk::CompareOp>(r.DepthCompareFunc());
	sampler_info.minLod                  = min_lod;
	sampler_info.maxLod                  = max_lod;
	sampler_info.borderColor             = border;
	sampler_info.unnormalizedCoordinates = (r.ForceUnormCoords() ? VK_TRUE : VK_FALSE);

	if (r.ForceUnormCoords()) {
		sampler_info.addressModeU     = vk::SamplerAddressMode::eClampToEdge;
		sampler_info.addressModeV     = vk::SamplerAddressMode::eClampToEdge;
		sampler_info.addressModeW     = vk::SamplerAddressMode::eClampToEdge;
		sampler_info.mipmapMode       = vk::SamplerMipmapMode::eNearest;
		sampler_info.minLod           = 0.0f;
		sampler_info.maxLod           = 0.0f;
		sampler_info.anisotropyEnable = VK_FALSE;
		sampler_info.maxAnisotropy    = 1.0f;
		sampler_info.compareEnable    = VK_FALSE;
		sampler_info.mipLodBias       = 0.0f;
	}
	// (In the log: the first sampler of each opaque border color that samples its border.)
	if (static bool noted[2] {}; border != vk::BorderColor::eFloatTransparentBlack) {
		const bool white   = border == vk::BorderColor::eFloatOpaqueWhite;
		const auto borders = [](vk::SamplerAddressMode mode) { return mode == vk::SamplerAddressMode::eClampToBorder; };
		if (!noted[white ? 1 : 0] && (borders(sampler_info.addressModeU) || borders(sampler_info.addressModeV) ||
		                              borders(sampler_info.addressModeW))) {
			noted[white ? 1 : 0] = true;
			std::printf("Samplers: the first with an opaque %s border (clamp %u/%u/%u, depth compare %u)\n", white ? "white" : "black",
			            static_cast<unsigned>(r.ClampX()), static_cast<unsigned>(r.ClampY()), static_cast<unsigned>(r.ClampZ()),
			            static_cast<unsigned>(r.DepthCompareFunc()));
		}
	}

	vk::Sampler vk_sampler = nullptr;
	const auto  result     = m_graphics.device.createSampler(&sampler_info, nullptr, &vk_sampler);
	EXIT_NOT_IMPLEMENTED(result != vk::Result::eSuccess || vk_sampler == nullptr);

	m_samplers.emplace(key, vk_sampler);
	slot = {this, key, vk_sampler};
	return vk_sampler;
}

} // namespace Libs::Graphics
