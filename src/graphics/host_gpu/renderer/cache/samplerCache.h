#ifndef EMULATOR_SRC_GRAPHICS_HOST_GPU_RENDERER_SAMPLERCACHE_H_
#define EMULATOR_SRC_GRAPHICS_HOST_GPU_RENDERER_SAMPLERCACHE_H_

#include "common/abi.h"
#include "common/assert.h"
#include "common/common.h"
#include "common/threads.h"
#include "graphics/host_gpu/vulkanCommon.h"
#include "graphics/shader/shaderBindings.h"

#include <array>
#include <cstddef>
#include <unordered_map>

namespace Libs::Graphics {

struct GraphicContext;

class SamplerCache {
public:
	explicit SamplerCache(GraphicContext& graphics): m_graphics(graphics) {
		EXIT_NOT_IMPLEMENTED(!Common::Thread::IsMainThread());
		Publicar();
	}
	~SamplerCache();
	KYTY_CLASS_NO_COPY(SamplerCache);

	// lod_bias: the KYTY_TEXTURE_LOD_BIAS variant (descriptors.cpp decides it per image + sampler pair).
	// no_force_af: KYTY_NIEBLA_FIX, the sampler is paired with a 3D/volume or GPU-written image: no forced AF.
	vk::Sampler GetSampler(const ShaderSamplerResource& r, bool lod_bias = false, bool no_force_af = false);
	// (desc-mt, KYTY_CACHE_MT) GetSampler's hit only, from any thread: never creates; nullptr = ask the render thread.
	vk::Sampler FindSamplerMt(const ShaderSamplerResource& r, bool lod_bias = false, bool no_force_af = false);
	// KYTY_FORCE_AF's ratio (0 when off); process-constant.
	static float ForcedAf();

	// KYTY_TEXTURE_LOD_BIAS (auto|float), 0 when off; process-constant.
	static float TextureLodBias();
	// KYTY_TEXTURE_LOD_BIAS_ALL=1: legacy sampler-level selection.
	static bool LodBiasLegacyAll();
	static bool IsSceneSampler(const ShaderSamplerResource& r);

	using SamplerKey = std::array<uint32_t, 5>;
	struct Recent;

private:
	// (sombras-puras =2, native/rn/rn-sombras-tex.h) FindSamplerMt para el hilo del juego.
	void              Publicar();
	static SamplerKey MakeKey(const ShaderSamplerResource& r, bool& lod_bias, bool& no_force_af);

	struct SamplerKeyHash {
		std::size_t operator()(const SamplerKey& key) const {
			std::size_t hash = 0;
			for (auto value: key) {
				hash ^= static_cast<std::size_t>(value) +
				        static_cast<std::size_t>(0x9e3779b97f4a7c15ull) + (hash << 6u) +
				        (hash >> 2u);
			}
			return hash;
		}
	};

	GraphicContext&                                             m_graphics;
	Common::Mutex                                               m_mutex;
	std::unordered_map<SamplerKey, vk::Sampler, SamplerKeyHash> m_samplers;
};

} // namespace Libs::Graphics

#endif // EMULATOR_SRC_GRAPHICS_HOST_GPU_RENDERER_SAMPLERCACHE_H_
