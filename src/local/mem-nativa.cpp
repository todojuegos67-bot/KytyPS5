// Traído de todojuegos67-bot/kytyps5 (GPL-2) (ram-guard.cpp, ram-monton.h, soft-release.cpp), adaptado al weave: ver
// mem-nativa.h. Nada aquí toca la memoria del juego ni su vista de respaldo.
#include "mem-nativa.h"

#include "mem-guard.h"

#include <atomic>
#include <chrono>
#include <cstdio>
#include <cstdlib>
#include <thread>

#if defined(_WIN32)
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#include <psapi.h>
#else
#include <sys/sysinfo.h>
#include <unistd.h>
#endif

namespace MemNativa {

namespace {

constexpr uint64_t Mib = uint64_t {1} << 20u;

std::atomic<void (*)()> g_collector {nullptr};
std::atomic<bool>       g_started {false};
std::atomic<uint64_t (*)()> g_flips {nullptr};

uint64_t EnvU64(const char* name, uint64_t fallback) {
	const char* v = std::getenv(name);
	if (v == nullptr || *v == '\0') return fallback;
	return std::strtoull(v, nullptr, 10);
}
bool EnvOn(const char* name) {
	const char* v = std::getenv(name);
	return v != nullptr && v[0] == '1';
}

struct Process {
	uint64_t private_bytes = 0;
	uint64_t working_set   = 0;
};

Sample QuerySystem() {
	Sample s;
#if defined(_WIN32)
	// (One call, nothing else: the page file figures are the commit limit and what is left of it.)
	MEMORYSTATUSEX m {};
	m.dwLength = sizeof(m);
	if (GlobalMemoryStatusEx(&m) != 0) {
		s.ram_total    = m.ullTotalPhys;
		s.ram_avail    = m.ullAvailPhys;
		s.commit_limit = m.ullTotalPageFile;
		s.commit_total = m.ullTotalPageFile > m.ullAvailPageFile ? m.ullTotalPageFile - m.ullAvailPageFile : 0;
	}
#else
	struct sysinfo info {};
	if (sysinfo(&info) == 0) {
		s.ram_total    = static_cast<uint64_t>(info.totalram) * info.mem_unit;
		s.ram_avail    = static_cast<uint64_t>(info.freeram + info.bufferram) * info.mem_unit;
		s.commit_limit = static_cast<uint64_t>(info.totalram + info.totalswap) * info.mem_unit;
		s.commit_total = s.commit_limit - static_cast<uint64_t>(info.freeram + info.freeswap) * info.mem_unit;
	}
#endif
	return s;
}

Process QueryProcess() {
	Process p;
#if defined(_WIN32)
	PROCESS_MEMORY_COUNTERS_EX c {};
	c.cb = sizeof(c);
	if (K32GetProcessMemoryInfo(GetCurrentProcess(), reinterpret_cast<PROCESS_MEMORY_COUNTERS*>(&c), sizeof(c)) != 0) {
		p.private_bytes = c.PrivateUsage;
		p.working_set   = c.WorkingSetSize;
	}
#else
	if (FILE* f = std::fopen("/proc/self/statm", "r"); f != nullptr) {
		unsigned long long size = 0, resident = 0;
		if (std::fscanf(f, "%llu %llu", &size, &resident) == 2) {
			const auto page = static_cast<uint64_t>(sysconf(_SC_PAGESIZE));
			p.private_bytes = size * page;
			p.working_set   = resident * page;
		}
		std::fclose(f);
	}
#endif
	return p;
}

bool OsCommitted(const uint8_t* address) {
#if defined(_WIN32)
	MEMORY_BASIC_INFORMATION mbi {};
	if (VirtualQuery(address, &mbi, sizeof(mbi)) == 0) return false;
	return mbi.State == MEM_COMMIT;
#else
	(void)address;
	return true; // (Linux: no SEC_RESERVE commit; the committer is inactive there)
#endif
}

// The heaps' free blocks decommitted (ram-monton): no page file, nothing read back. Then mimalloc's collection.
void OptimizeHeaps() {
#if defined(_WIN32)
	// HeapOptimizeResources (3) with HEAP_OPTIMIZE_RESOURCES_INFORMATION {CURRENT_VERSION 1, 0}; a null heap: every
	// heap of the process (spelled out: older SDK / mingw headers lack the names).
	struct {
		DWORD version;
		DWORD flags;
	} optimize {1, 0};
	(void)HeapSetInformation(nullptr, static_cast<HEAP_INFORMATION_CLASS>(3), &optimize, sizeof(optimize));
#endif
	if (auto* collect = g_collector.load(std::memory_order_acquire); collect != nullptr) collect();
}

uint64_t Drop(const Process& before, const Process& after) {
	const uint64_t a = before.private_bytes > after.private_bytes ? before.private_bytes - after.private_bytes : 0;
	const uint64_t b = before.working_set > after.working_set ? before.working_set - after.working_set : 0;
	return a > b ? a : b;
}

void Watch() {
	// (17/12) Nothing until the game is playing (Ready): only a sleep and the flip counter's atomic read.
	{
		auto* const flips = g_flips.load(std::memory_order_acquire);
		for (uint64_t waited = 1;; ++waited) {
			std::this_thread::sleep_for(std::chrono::seconds(1));
			if (Ready(flips != nullptr, flips != nullptr ? flips() : 0, waited)) {
				std::printf("[mem-nativa] vigilando desde el segundo %llu (%llu flips del juego)\n",
				            static_cast<unsigned long long>(waited),
				            static_cast<unsigned long long>(flips != nullptr ? flips() : 0));
				break;
			}
		}
	}
	const bool     monton   = EnvOn("KYTY_RAM_MONTON");
	uint64_t       monton_s = EnvU64("KYTY_RAM_MONTON_S", 60);
	if (monton_s < 30) monton_s = 30;
	const Sample   first = QuerySystem();
	const Thresholds t = DefaultThresholds(first.ram_total, EnvU64("KYTY_RAM_LOW_AVAIL_MB", 0),
	                                       EnvU64("KYTY_RAM_LOW_COMMIT_MB", 0));
	std::printf("[mem-nativa] encendida: umbral RAM %llu MiB, holgura %llu MiB, monton %s cada %llu s\n",
	            static_cast<unsigned long long>(t.low_avail / Mib), static_cast<unsigned long long>(t.low_headroom / Mib),
	            monton ? "si" : "no", static_cast<unsigned long long>(monton_s));
	std::fflush(stdout);

	uint64_t freed_total = 0, passes = 0, incoherent_total = 0, audit_next = 0;
	uint64_t last_heap_s = 0, last_line_s = 0, last_critical_s = 0, seconds = 0;
	int      last_level = None;
	for (seconds = 1;; ++seconds) {
		std::this_thread::sleep_for(std::chrono::seconds(1));
		const Sample s     = QuerySystem();
		const int    level = Classify(s, t);

		// Coherence: 64 granules (4 MiB) a second, cyclic, read only (VirtualQuery of granules already committed); a granule the committer has that the OS does not.
		uint64_t incoherent_now = 0, first_bad = 0;
		if (auto* c = NativeMemory::Store().load(std::memory_order_acquire); c != nullptr && c->Active()) {
			const AuditResult r = Audit(*c, audit_next, 64, OsCommitted);
			audit_next          = r.next;
			incoherent_now      = r.incoherent;
			first_bad           = r.first_bad;
			incoherent_total += r.incoherent;
		}

		const bool heap_due = (monton && seconds - last_heap_s >= monton_s) ||
		                      (level == Critical && seconds - last_heap_s >= 5);
		uint64_t   freed    = 0;
		const char* why     = nullptr;
		const bool critical_due = level == Critical && (last_critical_s == 0 || seconds - last_critical_s >= 5);
		if (critical_due || level == Low || heap_due) {
			const Process before = QueryProcess();
			if (critical_due) {
				last_critical_s = seconds;
				MemGuard::OnPressure("mem-nativa: presion critica"); // (17/12: no ReleaseNow, which waits)
				why = "critica";
			} else if (level != None) {
				MemGuard::OnPressure("mem-nativa: presion baja");
				why = "baja";
			}
			if (heap_due) {
				OptimizeHeaps();
				last_heap_s = seconds;
				if (why == nullptr) why = "monton";
			}
			freed = Drop(before, QueryProcess());
			freed_total += freed;
			passes++;
		}

		const bool line = critical_due || heap_due || level != last_level || incoherent_now != 0 || seconds - last_line_s >= 30;
		last_level      = level;
		if (!line) continue;
		last_line_s     = seconds;
		const Process p = QueryProcess();
		static const char* const names[] = {"normal", "baja", "critica"};
		std::printf("[mem-nativa] nivel %s, RAM disp %llu MiB, holgura commit %llu MiB, privado %llu MiB, RAM proceso "
		            "%llu MiB; liberado %llu MiB (pase: %s %llu MiB, %llu pases); juego comprometido %llu MiB, fallos "
		            "%llu; incoherencias %llu\n",
		            names[level], static_cast<unsigned long long>(s.ram_avail / Mib),
		            static_cast<unsigned long long>(Headroom(s) / Mib),
		            static_cast<unsigned long long>(p.private_bytes / Mib),
		            static_cast<unsigned long long>(p.working_set / Mib),
		            static_cast<unsigned long long>(freed_total / Mib), why != nullptr ? why : "-",
		            static_cast<unsigned long long>(freed / Mib), static_cast<unsigned long long>(passes),
		            static_cast<unsigned long long>(NativeMemory::CommittedBytes() / Mib),
		            static_cast<unsigned long long>([] {
			            auto* c = NativeMemory::Store().load(std::memory_order_acquire);
			            return c != nullptr ? c->Faults() : 0;
		            }()),
		            static_cast<unsigned long long>(incoherent_total));
		if (incoherent_now != 0)
			std::printf("[mem-nativa] AVISO incoherencia: %llu granulos de 64 KiB comprometidos para el weave ya no lo "
			            "estan (primero en +0x%llx de la memoria del juego): alguien los libero sin pasar por el "
			            "comprometedor\n",
			            static_cast<unsigned long long>(incoherent_now), static_cast<unsigned long long>(first_bad));
		std::fflush(stdout);
	}
}

} // namespace

void SetHeapCollector(void (*collect)()) { g_collector.store(collect, std::memory_order_release); }

bool Start(uint64_t (*game_flips)()) {
	if (!EnvOn("KYTY_MEM_NATIVA")) return false;
	if (g_started.exchange(true)) return true;
	g_flips.store(game_flips, std::memory_order_release);
	std::printf("[mem-nativa] en espera: empieza cuando el juego lleve %llu flips (y %llu s)\n",
	            static_cast<unsigned long long>(GateFlips), static_cast<unsigned long long>(GateMinSeconds));
	std::fflush(stdout);
	std::thread(Watch).detach();
	return true;
}

} // namespace MemNativa
