#pragma once
// KYTY_NIEBLA_FIX (default OFF since 28/11: the user found the streaks are not the forced AF; =1 keeps it available): the launcher's forced anisotropic filtering (KYTY_FORCE_AF) is no longer
// given to a sampler that samples a 3D/volume, cube, 1D or many-layer image, or a GPU-written image (render targets,
// the fog's froxel volumes kRTT_FogScatter0/1/kRTT_FogRaymarch made by eboot FUN_009168e0, noise volumes): the PS5 runs
// those with the guest's own filter (no aniso). Forced AF on them grew with the screen-space stretch towards the left
// and right edges (widest horizontal footprint) and drew dark, shifting vertical streaks inside the fog there.
// The decision is per bound image + sampler pair (descriptors.cpp), the sampler cache keys the variant apart.
#include <cstdlib>
#include <cstring>

namespace Kyty::NieblaFix {
inline int Mode() {
	static const int mode = [] {
		const char* e = std::getenv("KYTY_NIEBLA_FIX");
		return (e != nullptr && std::strcmp(e, "1") == 0) ? 1 : 0;
	}();
	return mode;
}
} // namespace Kyty::NieblaFix
