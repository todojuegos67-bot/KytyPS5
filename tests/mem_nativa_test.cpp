// Traído de todojuegos67-bot/kytyps5 (GPL-2). Test of src/local/mem-nativa.h (Linux/POSIX):
//  1. Classify against an independent oracle, 2,000,000 random samples (and edge values) - must agree everywhere.
//  2. Audit of the native-memory committer while 6 threads commit (TSan-clean): an honest OS (a granule's shadow flag
//     set inside the commit, before its bit) gives 0 incoherences over thousands of passes; an OS that "decommits"
//     committed granules behind the committer (the injected error) must be caught, every time, at the right offset.
// Mutants (each must FAIL the test): run with MUTANT=<n> after building from a mutated copy (tests/mem_nativa_mutants.sh).
// Build: g++ -O2 -std=c++20 -pthread -I src tests/mem_nativa_test.cpp -o /tmp/mnt && /tmp/mnt
#include "local/mem-nativa.h"

#include <atomic>
#include <cstdio>
#include <random>
#include <thread>
#include <vector>

using namespace MemNativa;
static constexpr uint64_t Mib = uint64_t {1} << 20u;

static int Oracle(const Sample& s, uint64_t low_avail, uint64_t low_head) {
	int lvl = 0;
	const bool ram = s.ram_total > 0, com = s.commit_limit > 0;
	const uint64_t head = (s.commit_total >= s.commit_limit) ? 0 : (s.commit_limit - s.commit_total);
	if (s.os_low) lvl = 1;
	if (ram && s.ram_avail < low_avail) lvl = 1;
	if (com && head < low_head) lvl = 1;
	if (ram && 2 * s.ram_avail < low_avail - (low_avail & 1)) lvl = 2; // floor(low/2) > avail
	if (com && 2 * head < low_head - (low_head & 1)) lvl = 2;
	return lvl;
}

static int TestClassify() {
	std::mt19937_64 rng(12345);
	int             bad = 0;
	// Defaults
	{
		auto t = DefaultThresholds(16ull << 30u, 0, 0);
		if (t.low_avail != 1024 * Mib || t.low_headroom != 2048 * Mib) bad++;
		t = DefaultThresholds(64ull << 30u, 0, 0);
		if (t.low_avail != 4096 * Mib) bad++;
		t = DefaultThresholds(64ull << 30u, 3000, 500);
		if (t.low_avail != 3000 * Mib || t.low_headroom != 500 * Mib) bad++;
	}
	for (int i = 0; i < 2000000; i++) {
		Sample s;
		const uint64_t scale = (rng() & 1) ? (64ull << 30u) : (4096 * Mib);
		s.ram_total    = (rng() % 8 == 0) ? 0 : 1 + rng() % scale;
		s.ram_avail    = rng() % (scale / 2);
		s.commit_limit = (rng() % 8 == 0) ? 0 : rng() % scale;
		s.commit_total = rng() % (scale + 1);
		s.os_low       = rng() % 16 == 0;
		Thresholds t;
		t.low_avail    = rng() % (8192 * Mib) + (rng() & 1);
		t.low_headroom = rng() % (8192 * Mib) + (rng() & 1);
		if (i % 7 == 0) s.ram_avail = t.low_avail / 2 + (rng() % 3) - 1;        // edges
		if (i % 13 == 0) s.ram_avail = t.low_avail + (rng() % 3) - 1;
		if (i % 17 == 0 && s.commit_limit) s.commit_total = s.commit_limit - t.low_headroom + (rng() % 3) - 1;
		if (i % 11 == 0 && s.commit_limit) s.commit_total = s.commit_limit - t.low_headroom / 2 + (rng() % 3) - 1;
		if (Classify(s, t) != Oracle(s, t.low_avail, t.low_headroom)) {
			if (bad++ < 3)
				std::printf("classify mismatch: avail %llu head-limit %llu total %llu thr %llu %llu os %d -> %d vs %d\n",
				            (unsigned long long)s.ram_avail, (unsigned long long)s.commit_limit,
				            (unsigned long long)s.commit_total, (unsigned long long)t.low_avail,
				            (unsigned long long)t.low_headroom, s.os_low, Classify(s, t),
				            Oracle(s, t.low_avail, t.low_headroom));
		}
	}
	std::printf("classify: %d mismatches\n", bad);
	return bad;
}

// Fake OS: the committer region is a plain buffer; a granule's "OS commit" is a shadow flag.
static constexpr uint64_t Size = uint64_t {256} << 20u; // 4096 granules
static constexpr uint64_t G    = NativeMemory::Committer::Granule;
static std::vector<uint8_t>              g_region(G); // only the base pointer is used
static std::atomic<uint8_t>*             g_os = nullptr;
static uint8_t*                          g_base = nullptr;

static bool FakeCommit(void* a, uint64_t s) {
	const uint64_t off = static_cast<uint8_t*>(a) - g_base;
	for (uint64_t g = off / G; g < (off + s + G - 1) / G; g++) g_os[g].store(1, std::memory_order_release);
	return true;
}

static int TestAudit(bool inject) {
	static std::atomic<uint8_t> os[Size / G];
	for (auto& o : os) o.store(0);
	g_os   = os;
	g_base = reinterpret_cast<uint8_t*>(uintptr_t {1} << 40u); // never dereferenced
	NativeMemory::Committer c;
	c.Init(g_base, Size, FakeCommit);
	std::atomic<bool> stop {false};
	std::vector<std::thread> committers;
	for (int t = 0; t < 6; t++)
		committers.emplace_back([&, t] {
			std::mt19937_64 rng(t + 1);
			while (!stop.load(std::memory_order_relaxed)) {
				const uint64_t off = rng() % Size, sz = 1 + rng() % (4 * Mib);
				(void)c.Ensure(off, sz);
				(void)c.OnFault(reinterpret_cast<uint64_t>(g_base) + rng() % Size);
			}
		});
	uint64_t incoherent = 0, checked = 0, next = 0, injected = 0, caught_right = 0;
	std::mt19937_64 rng(99);
	for (int pass = 0; pass < 20000; pass++) {
		uint64_t bad_g = UINT64_MAX;
		if (inject && pass % 10 == 5) {
			// The error: a granule the committer committed taken away behind its back. Picked inside the next window.
			for (uint64_t k = 0; k < 256; k++) {
				const uint64_t g = (next + rng() % 256) % (Size / G);
				if (c.IsSet(g)) {
					os[g].store(0, std::memory_order_release);
					bad_g = g;
					injected++;
					break;
				}
			}
		}
		const auto r = Audit(c, next, 256, [](const uint8_t* a) {
			return g_os[(a - g_base) / G].load(std::memory_order_acquire) != 0;
		});
		next = r.next;
		checked += r.checked;
		incoherent += r.incoherent;
		if (bad_g != UINT64_MAX) {
			if (r.incoherent == 1 && r.first_bad == bad_g * G) caught_right++;
			os[bad_g].store(1, std::memory_order_release); // restored
		}
	}
	stop = true;
	for (auto& t : committers) t.join();
	// Final full sweep: every set bit committed (honest run).
	const auto full = Audit(c, 0, Size / G, [](const uint8_t* a) { return g_os[(a - g_base) / G].load() != 0; });
	std::printf("audit(%s): checked %llu, incoherent %llu, injected %llu caught exactly %llu; final %llu/%llu, committed %llu MiB\n",
	            inject ? "inject" : "honest", (unsigned long long)checked, (unsigned long long)incoherent,
	            (unsigned long long)injected, (unsigned long long)caught_right, (unsigned long long)full.incoherent,
	            (unsigned long long)full.checked, (unsigned long long)(c.CommittedBytes() / Mib));
	if (full.incoherent != 0 || full.next != 0) return 1;
	if (!inject) return incoherent != 0 || checked == 0;
	return !(injected >= 200 && caught_right == injected && incoherent == injected);
}

// 3. The gate (17/12): never before GateMinSeconds nor before GateFlips flips; with no probe only at GateNoProbeSeconds.
static int TestGate() {
	int bad = 0;
	for (uint64_t sec = 0; sec <= 400; ++sec)
		for (uint64_t f = 0; f <= 2000; f += 7) {
			const bool want = sec >= GateMinSeconds && f >= GateFlips;
			if (Ready(true, f, sec) != want) bad++;
			if (Ready(false, f, sec) != (sec >= GateNoProbeSeconds)) bad++;
		}
	if (Ready(true, 0, 100000)) bad++; // a game with no flip: never
	std::printf("gate: %d errors\n", bad);
	return bad != 0;
}

int main() {
	int fails = TestClassify();
	fails += TestGate();
	fails += TestAudit(false);
	fails += TestAudit(true);
	std::printf("%s\n", fails == 0 ? "OK" : "FALLO");
	return fails == 0 ? 0 : 1;
}
