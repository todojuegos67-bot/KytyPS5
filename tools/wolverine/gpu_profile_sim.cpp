// KYTY_GPU_PROFILE (gpuProfileCore.h): checks Sweep with simulated timestamps.
// For every case: work + bubbles + tail == busy for each command buffer, the busy total equals the
// union of the command buffer spans (computed apart), and, tick by tick, every tick of the union
// is given to exactly one item/gap/tail (none twice, none lost) with the same totals per label.
// clang++ -std=c++20 -O2 -I src tools/wolverine/gpu_profile_sim.cpp -o /tmp/gps && /tmp/gps 1 1000000
#include "graphics/host_gpu/renderer/gpuProfileCore.h"

#include <cstdio>
#include <cstdlib>
#include <map>
#include <random>

using namespace Libs::Graphics::GpuProfile;

int main(int argc, char** argv) {
	const uint64_t seed  = argc > 1 ? std::strtoull(argv[1], nullptr, 10) : 1;
	const uint64_t cases = argc > 2 ? std::strtoull(argv[2], nullptr, 10) : 1000000;
	std::mt19937_64 rng(seed);
	uint64_t errors = 0, cmdbufs = 0, items_total = 0, ticks_total = 0;
	for (uint64_t c = 0; c < cases; c++) {
		const bool     small = (c & 1u) == 0; // small: tick-by-tick check
		const uint64_t range = small ? 400 : (uint64_t {1} << (20 + rng() % 30));
		const int      n     = 1 + static_cast<int>(rng() % 6);
		std::vector<Trace> traces;
		for (int k = 0; k < n; k++) {
			Trace t;
			t.begin = 1 + rng() % range;
			t.end   = (rng() % 20 == 0) ? t.begin - std::min<uint64_t>(t.begin - 1, rng() % 5) : t.begin + rng() % (range / 2 + 1);
			const int m = static_cast<int>(rng() % 12);
			uint64_t  cur = t.begin;
			for (int i = 0; i < m; i++) {
				Item it;
				const uint64_t span = t.end > t.begin ? t.end - t.begin + 1 : 2;
				// mostly ordered, sometimes overlapping, out of order or past the end
				it.s = (rng() % 4 == 0) ? t.begin + rng() % span : cur + rng() % (span / 4 + 1);
				it.e = (rng() % 5 == 0) ? it.s - std::min<uint64_t>(it.s, rng() % 3) : it.s + rng() % (span / 3 + 1);
				if (rng() % 10 == 0) it.e += span;
				it.label = static_cast<uint32_t>(rng() % 5);
				it.gap   = static_cast<uint32_t>(rng() % 4);
				cur      = std::max(cur, it.e);
				t.items.push_back(it);
			}
			traces.push_back(std::move(t));
		}
		std::sort(traces.begin(), traces.end(), [](const Trace& a, const Trace& b) { return a.begin < b.begin; });
		// union of the spans, apart
		uint64_t uni = 0, ub = 0, ue = 0;
		bool     open = false;
		for (const auto& t: traces) {
			if (t.end <= t.begin) continue;
			if (!open) { ub = t.begin; ue = t.end; open = true; continue; }
			if (t.begin > ue) { uni += ue - ub; ub = t.begin; }
			ue = std::max(ue, t.end);
		}
		if (open) uni += ue - ub;
		uint64_t last = 0, busy = 0;
		std::map<uint32_t, uint64_t> work, gaps;
		for (const auto& t: traces) {
			uint64_t w = 0, g = 0;
			const auto r = Sweep(t, last, [&](uint32_t l, uint64_t x) { work[l] += x; w += x; },
			                     [&](uint32_t l, uint64_t x) { gaps[l] += x; g += x; });
			if (w + g + r.tail != r.busy) errors++;
			busy += r.busy;
			cmdbufs++;
			items_total += t.items.size();
		}
		// last only moves forward if every trace with end > begin ends after it: the union needs
		// last = max(end); Sweep sets last = end only when it adds time, so check the union too.
		if (busy != uni) errors++;
		ticks_total += busy;
		if (small) {
			std::vector<int> owners(2 * range + 2, 0);
			std::map<uint32_t, uint64_t> rw, rg;
			uint64_t lst = 0;
			for (const auto& t: traces) {
				if (t.end <= t.begin) continue;
				const uint64_t start = std::max(t.begin, lst);
				if (t.end <= start) continue;
				uint64_t cursor = start;
				for (const auto& it: t.items) {
					const uint64_t s = std::min(it.s, t.end), e = std::min(it.e, t.end);
					for (uint64_t x = cursor; x < s; x++) { owners[x]++; rg[it.gap]++; }
					cursor = std::max(cursor, s);
					for (uint64_t x = cursor; x < e; x++) { owners[x]++; rw[it.label]++; }
					cursor = std::max(cursor, e);
				}
				for (uint64_t x = cursor; x < t.end; x++) owners[x]++;
				lst = t.end;
			}
			uint64_t covered = 0;
			for (int o: owners) {
				if (o > 1) errors++;
				covered += o;
			}
			if (covered != uni || rw != work || rg != gaps) errors++;
		}
	}
	std::printf("seed %llu: %llu cases, %llu cmdbufs, %llu items, %llu ticks: %llu errors\n",
	            (unsigned long long)seed, (unsigned long long)cases, (unsigned long long)cmdbufs,
	            (unsigned long long)items_total, (unsigned long long)ticks_total, (unsigned long long)errors);
	return errors != 0;
}
