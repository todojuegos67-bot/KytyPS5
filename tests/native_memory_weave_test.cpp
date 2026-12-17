// Traído de todojuegos67-bot/kytyps5 (GPL-2). Simulation of src/local/native-memory.h under the weave's use (Linux/POSIX):
// the section is a memfd, "uncommitted" pages of the emulator's alias are PROT_NONE (Windows: MEM_RESERVE in a
// SEC_RESERVE section; the commit is the section's, so a guest view of an uncommitted page faults too: modelled by
// checking the committer's bits on every guest access). Thousands of random map / unmap / protect / zero / guest write /
// GPU write-back (TryWriteCpuBacking) operations, and a concurrent "weave worker" thread reading through stable alias
// pointers (TryGetBackingPointer) of ranges mapped now or before (a freed range still read before its EBR epoch ends),
// run once with all committed (the fork today) and once with the commit on demand; every read checksum must match.
// Injected errors (each must be caught): no commit at map, an off-by-one commit, no fault net.
// Build: g++ -O2 -std=c++20 -pthread -I src tests/native_memory_weave_test.cpp -o /tmp/nmw && /tmp/nmw
#include "local/native-memory.h"

#include <csignal>
#include <cstdio>
#include <random>
#include <sys/mman.h>
#include <sys/wait.h>
#include <thread>
#include <unistd.h>
#include <vector>

static constexpr uint64_t Size  = uint64_t {64} << 20u; // 64 MiB section
static constexpr uint64_t Page  = 4096;
static uint8_t*           g_alias = nullptr;
static NativeMemory::Committer g_c;
static int                g_bug = 0; // 1 no commit at map, 2 off-by-one, 3 no fault net

static bool CommitFn(void* a, uint64_t s) {
	if (g_bug == 2 && s > Page) s -= Page;
	return mprotect(a, s, PROT_READ | PROT_WRITE) == 0;
}
static void OnSegv(int, siginfo_t* info, void*) {
	if (g_bug != 3 && g_c.OnFault(reinterpret_cast<uint64_t>(info->si_addr))) return;
	_exit(11);
}

struct Map { uint64_t off, size; uint8_t* view; };

// One run: returns the checksum of all reads, or exits 12 on a guest access to an uncommitted page.
static uint64_t Run(bool native, uint64_t seed, int ops) {
	int fd  = static_cast<int>(memfd_create("nmw", 0));
	if (fd < 0 || ftruncate(fd, Size) != 0) _exit(20);
	g_alias = static_cast<uint8_t*>(mmap(nullptr, Size, native ? PROT_NONE : PROT_READ | PROT_WRITE, MAP_SHARED, fd, 0));
	if (native) g_c.Init(g_alias, Size, CommitFn);
	auto guest_ok = [&](uint64_t off, uint64_t s) {
		if (!native) return;
		for (uint64_t g = off / NativeMemory::Committer::Granule; g < (off + s + NativeMemory::Committer::Granule - 1) / NativeMemory::Committer::Granule; g++)
			if (!g_c.IsSet(g)) _exit(12);
	};
	std::mt19937_64       rng(seed);
	std::vector<Map>      maps;
	std::vector<uint64_t> ever; // offsets once mapped (the weave may still hold pointers into them)
	std::atomic<bool>     stop {false};
	std::atomic<uint64_t> reader_sum {0};
	std::atomic<uint64_t> published[256];
	for (auto& p: published) p.store(~uint64_t {0});
	// Weave worker: reads published ranges through the alias (stable pointers), reads only a 4 KiB page's word 0
	// of a never-mapped offset too (a path that does not map first: the fault net).
	std::thread reader([&] {
		uint64_t s = 0, i = 0;
		while (!stop.load(std::memory_order_acquire)) {
			uint64_t off = published[i++ % 256].load(std::memory_order_acquire);
			if (off == ~uint64_t {0}) continue;
			s += __atomic_load_n(reinterpret_cast<uint64_t*>(g_alias + off), __ATOMIC_RELAXED) != 0; // (guest data: racy by design)
		}
		reader_sum.store(s);
	});
	uint64_t sum = 0;
	for (int op = 0; op < ops; op++) {
		const int kind = static_cast<int>(rng() % 6);
		if (kind == 0 || maps.empty()) { // map
			uint64_t pages = 1 + rng() % 64, off = (rng() % (Size / Page - pages)) * Page, s = pages * Page;
			if (native && g_bug != 1) {
				if (!g_c.Ensure(off, s)) _exit(21);
			}
			auto* v = static_cast<uint8_t*>(mmap(nullptr, s, PROT_READ | PROT_WRITE, MAP_SHARED, fd, static_cast<off_t>(off)));
			maps.push_back({off, s, v});
			ever.push_back(off);
			published[op % 256].store(off, std::memory_order_release);
		} else if (kind == 1) { // unmap (pointers in `ever` stay readable: EBR)
			auto i = rng() % maps.size();
			munmap(maps[i].view, maps[i].size);
			maps.erase(maps.begin() + static_cast<long>(i));
		} else if (kind == 2) { // guest write through its view
			auto& m = maps[rng() % maps.size()];
			uint64_t at = (rng() % (m.size / 8)) * 8;
			guest_ok(m.off + at, 8);
			__atomic_store_n(reinterpret_cast<uint64_t*>(m.view + at), rng() | 1, __ATOMIC_RELAXED);
		} else if (kind == 3) { // protect (guest view read-only and back: commit untouched)
			auto& m = maps[rng() % maps.size()];
			mprotect(m.view, m.size, PROT_READ);
			mprotect(m.view, m.size, PROT_READ | PROT_WRITE);
		} else if (kind == 4) { // TryWriteCpuBacking / ZeroRange through the alias of a mapped range
			auto& m = maps[rng() % maps.size()];
			uint64_t at = (rng() % (m.size / 8)) * 8;
			__atomic_store_n(reinterpret_cast<uint64_t*>(g_alias + m.off + at), rng(), __ATOMIC_RELAXED);
		} else { // weave read: TryGetBackingPointer of something mapped once (now or before)
			uint64_t off = ever[rng() % ever.size()];
			const uint8_t* p = g_alias + off;
			for (uint64_t k = 0; k < Page; k += 512) sum = sum * 1000003u + p[k];
		}
		if (op % 997 == 0) { // a never-mapped offset read by the weave (fault net)
			uint64_t off = (rng() % (Size / Page)) * Page;
			sum = sum * 31u + g_alias[off];
		}
	}
	stop.store(true);
	reader.join();
	for (auto& m: maps) munmap(m.view, m.size);
	munmap(g_alias, Size);
	close(fd);
	return sum;
}

static int Child(bool native, uint64_t seed, int ops, int bug, uint64_t* out) {
	int p[2];
	if (pipe(p) != 0) return -1;
	pid_t pid = fork();
	if (pid == 0) {
		g_bug = bug;
		struct sigaction sa {};
		sa.sa_sigaction = OnSegv;
		sa.sa_flags     = SA_SIGINFO;
		sigaction(SIGSEGV, &sa, nullptr);
		uint64_t s = Run(native, seed, ops);
		if (write(p[1], &s, 8) != 8) _exit(30);
		_exit(0);
	}
	close(p[1]);
	int st = 0;
	waitpid(pid, &st, 0);
	if (read(p[0], out, 8) != 8) *out = 0;
	close(p[0]);
	return WIFEXITED(st) ? WEXITSTATUS(st) : 99;
}

int main() {
	int fails = 0, cases = 0;
	for (uint64_t seed = 1; seed <= 200; seed++) {
		uint64_t a = 0, b = 0;
		int ra = Child(false, seed, 5000, 0, &a), rb = Child(true, seed, 5000, 0, &b);
		cases++;
		if (ra != 0 || rb != 0 || a != b) { fails++; std::printf("seed %llu: base %d native %d sums %s\n", (unsigned long long)seed, ra, rb, a == b ? "=" : "!="); }
	}
	std::printf("equivalencia: %d semillas x 5000 ops, %d fallos\n", cases, fails);
	const char* names[] = {"", "sin commit al proyectar", "commit con una pagina de menos", "sin red de fallos"};
	int caught = 0;
	for (int bug = 1; bug <= 3; bug++) {
		int hit = 0;
		for (uint64_t seed = 1; seed <= 20; seed++) {
			uint64_t a = 0, b = 0;
			Child(false, seed, 5000, 0, &a);
			if (Child(true, seed, 5000, bug, &b) != 0 || a != b) hit++;
		}
		std::printf("error metido '%s': cazado en %d/20\n", names[bug], hit);
		if (hit > 0) caught++;
	}
	std::printf("RESULTADO: %s\n", fails == 0 && caught == 3 ? "OK" : "FALLO");
	return fails == 0 && caught == 3 ? 0 : 1;
}
