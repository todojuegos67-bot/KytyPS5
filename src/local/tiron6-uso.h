#pragma once
// (tiron6-uso, KYTY_TIRON6_USO=1 by default; =0 off) A diagnostic line, twice a session (60 s and 180 s after the first
// map): of the pipelines Tiron6 made before play (PipelineCache::Tiron1WarmCompute), how many the game has bound
// (Pipeline::use_noted). Log 20261202-020139 (16 GB): 1779 recipes made before play (1049 compute) cost +1162 MiB
// resident, and no log said how many of them the zone played used; the precreated set is the last session's bound set
// (tiron6-usados.seeds: 1328 of its 1334 are tags of m02, the map played), so a per-map filter cannot cut it. This line
// gives the share never bound: the only RAM a smaller precreation could save without new pipelines on the render thread.
// Read-only: no lock (pipelines stay owned by the cache, eviction keeps the objects), no effect on the game.
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <string>
#include <vector>

namespace Tiron6Uso {
inline bool On() {
	static const bool on = [] {
		const char* value = std::getenv("KYTY_TIRON6_USO");
		return value == nullptr || value[0] != '0';
	}();
	return on;
}
// Resident MiB per precreated pipeline, as this session measured the warm (its working set before and after).
inline double MibEach(uint64_t after, uint64_t before, size_t made) {
	if (made == 0 || after <= before) return 0.0;
	return static_cast<double>(after - before) / 1048576.0 / static_cast<double>(made);
}
template <typename P>
inline void Report(int seconds, const std::string& scene, const std::vector<const P*>& compute,
                   const std::vector<const P*>& graphics, double mib_each) {
	size_t bound_c = 0, bound_g = 0;
	for (const auto* p: compute) bound_c += p->use_noted ? 1 : 0;
	for (const auto* p: graphics) bound_g += p->use_noted ? 1 : 0;
	const size_t unused = (compute.size() - bound_c) + (graphics.size() - bound_g);
	std::printf("[tiron6-uso] %d s en %s: precreados %zu (compute %zu, graficos %zu); usados %zu (compute %zu, graficos "
	            "%zu); sin usar %zu (compute %zu) = ~%.0f MiB de RAM (%.2f MiB cada uno, medido en la precarga)\n",
	            seconds, scene.c_str(), compute.size() + graphics.size(), compute.size(), graphics.size(), bound_c + bound_g,
	            bound_c, bound_g, unused, compute.size() - bound_c, static_cast<double>(unused) * mib_each, mib_each);
	std::fflush(stdout);
}
} // namespace Tiron6Uso
