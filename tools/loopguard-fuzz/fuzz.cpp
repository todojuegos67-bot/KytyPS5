// Fuzz of the 15/12 start-up device loss guards (g++ -O2 fuzz.cpp -o fuzz; ./fuzz <seeds> <steps>).
// Model: per step the host may upload a count buffer (or not yet), make it resident (or not), and
// record a dispatch of a compute shader shaped as a0c0e96d0440cb53: an outer loop whose trip count
// is read from memory (0 / garbage / unwritten / legit) with an inner bitmask loop (<= 32), plus
// write-bitmap marks (EmitWriteBitmapMark) with random tracked bases and indices.
// Violations: a "hang" (exit decisions of one invocation above the TDR budget), a bitmap access out
// of its 32 MiB, a legit loop cut short (false trip). Old = without the guards, new = with them.
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <random>

static constexpr uint64_t kBitmapWords = uint64_t {1} << 23u;   // 32 MiB / 4
static constexpr uint64_t kLimit       = uint64_t {1} << 20u;   // KYTY_LOOP_GUARD_COMPUTE_LIMIT
static constexpr uint64_t kTdrBudget   = uint64_t {1} << 22u;   // decisions that still finish < 2 s
static constexpr uint32_t kLegitMax    = 4096;                  // legit outer count (lights/tile)

struct Result { uint64_t hang = 0, oob = 0, false_trip = 0, cases = 0, trips = 0; };

// Decisions of one invocation; guard = the emitted counter (every exit decision of every loop).
// Exact (outer + inner bitmask loop) up to 65536 outer trips; past that, each outer trip costs 1 to
// 33 decisions, so the totals are bounded without walking billions of trips.
static uint64_t RunLoop(uint32_t count, uint64_t& x, bool guard, bool& tripped) {
	tripped = false;
	if (count > 65536u) {
		if (guard) { tripped = true; return kLimit; }          // the cap is reached before 65537 * 1
		return uint64_t {count} + 1u;                          // at least one decision per trip
	}
	uint64_t decisions = 0;
	for (uint64_t i = 0;; i++) {
		decisions++; // outer exit decision
		if (guard && decisions >= kLimit) { tripped = true; break; }
		if (i >= count) break;
		x ^= x << 13u; x ^= x >> 7u; x ^= x << 17u;
		uint32_t mask = static_cast<uint32_t>(x);
		for (;;) { // inner loop: while (mask != 0) mask &= mask - 1
			decisions++;
			if (guard && decisions >= kLimit) { tripped = true; return decisions; }
			if (mask == 0) break;
			mask &= mask - 1;
		}
	}
	return decisions;
}

// EmitWriteBitmapMark: returns the word touched (or UINT64_MAX when none).
static uint64_t Mark(uint64_t bitmap, uint64_t base, uint32_t index, uint32_t elem_shift, bool guard,
                     uint32_t& bit_out) {
	if (base == 0) return UINT64_MAX;
	if (guard && bitmap == 0) return UINT64_MAX;
	const uint64_t address = base + (uint64_t {index} << elem_shift);
	const uint64_t page    = address >> 12u;
	uint64_t       word    = page >> 5u;
	uint32_t       bit     = 1u << (page & 31u);
	if (guard && word >= kBitmapWords) { word = 0; bit = 0; }
	bit_out = bit;
	return word;
}

static void Run(uint64_t seed, uint64_t steps, bool guard, Result& r) {
	std::mt19937_64 rng(seed);
	uint64_t        x = seed | 1u;
	bool     uploaded = false, resident = false, written_by_gpu = false;
	uint32_t memory   = 0; // the count word as the dispatch sees it
	for (uint64_t s = 0; s < steps; s++) {
		switch (rng() % 6) {
			case 0: uploaded = true; break;                       // CPU upload of the legit count
			case 1: resident = true; break;                       // memory becomes resident
			case 2: written_by_gpu = (rng() & 1) != 0; break;     // producer dispatch (race: maybe not yet visible)
			case 3: uploaded = resident = written_by_gpu = false; break; // new frame / buffer recycled
			default: break;
		}
		const uint32_t legit = static_cast<uint32_t>(rng() % (kLegitMax + 1));
		const bool     ready = uploaded && resident;
		if (ready) memory = legit;
		else switch (rng() % 4) {                                  // what an unready read returns
			case 0: memory = 0; break;                            // robust/zeroed
			case 1: memory = static_cast<uint32_t>(rng());         // garbage
			case 2: memory = 0xffffffffu; break;                   // all ones (fill / -1)
			default: memory = written_by_gpu ? legit : static_cast<uint32_t>(rng() >> 40u); break;
		}
		bool       tripped   = false;
		const auto decisions = RunLoop(memory, x, guard, tripped);
		r.cases++;
		if (decisions > kTdrBudget) r.hang++;
		if (tripped) r.trips++;
		if (tripped && ready) r.false_trip++;
		// write-bitmap mark: the host bounds base+size <= 2^40, but the base can be stale, 0 bitmap
		// (unavailable), or index past the bound range at start-up.
		const uint64_t bitmap = (rng() % 16 == 0) ? 0 : 0x1f000000ull;
		uint64_t       base   = 0;
		switch (rng() % 4) {
			case 0: base = 0; break;
			case 1: base = (rng() % (uint64_t {1} << 40u)) & ~0xfffull; break;
			case 2: base = rng() & ((uint64_t {1} << 44u) - 1u); break; // stale V# (44-bit)
			default: base = (uint64_t {1} << 40u) - 4096u; break;
		}
		uint32_t bit  = 0;
		const auto w  = Mark(bitmap, base, static_cast<uint32_t>(rng()), static_cast<uint32_t>(rng() % 5), guard, bit);
		if (w != UINT64_MAX) {
			r.cases++;
			if (bitmap == 0 || w >= kBitmapWords) r.oob++;
		}
	}
}

int main(int argc, char** argv) {
	const uint64_t seeds = argc > 1 ? std::strtoull(argv[1], nullptr, 10) : 20;
	const uint64_t steps = argc > 2 ? std::strtoull(argv[2], nullptr, 10) : 100000;
	for (int g = 0; g < 2; g++) {
		Result r;
		for (uint64_t s = 1; s <= seeds; s++) Run(s * 0x9e3779b97f4a7c15ull, steps, g == 1, r);
		std::printf("%s: cases %llu, hangs %llu, bitmap out of range %llu, guard trips %llu, legit cut %llu\n",
		            g ? "new" : "old", (unsigned long long)r.cases, (unsigned long long)r.hang,
		            (unsigned long long)r.oob, (unsigned long long)r.trips, (unsigned long long)r.false_trip);
	}
	return 0;
}
