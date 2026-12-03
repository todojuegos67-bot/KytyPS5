// (audio-vigia) KYTY_AUDIO_VIGIA: que tiene parado el sonido en cada corte (local/audio-vigia.h).

#include "local/audio-vigia.h"

#include "local/local-platform.h"

#include <algorithm>
#include <atomic>
#include <chrono>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <iterator>
#include <map>
#include <string>
#include <thread>
#include <utility>
#include <vector>

#if defined(_WIN32)
#include "local/perfil.h"
#endif

namespace AudioVigia {

#if defined(_WIN32)

namespace {

constexpr uint32_t MaxThreads = 512;
constexpr uint64_t EbootBegin = 0x900000000ull, EbootEnd = 0x904000000ull; // (01.007.000)
constexpr uint64_t GapUs      = 40000;
constexpr uint64_t SampleAtUs[] = {40000, 100000, 250000, 600000, 1200000, 2000000};
constexpr uint32_t MaxReports = 12;
constexpr size_t   Words      = 24;

struct Thread {
	std::atomic<bool> ready {false};
	std::atomic<bool> alive {false};
	uint32_t          tid    = 0;
	uint64_t          handle = 0; // (escrito antes de ready; solo el vigia lo cierra)
	char              name[32] {};
};

Thread                g_threads[MaxThreads];
std::atomic<uint32_t> g_count {0};
std::atomic<uint64_t> g_last_us {0};

uint64_t NowUs() {
	return static_cast<uint64_t>(
	    std::chrono::duration_cast<std::chrono::microseconds>(std::chrono::steady_clock::now().time_since_epoch()).count());
}

// "hilo 12" -> "hilo": los trabajadores del mismo grupo juntos.
std::string Group(const char* name) {
	std::string g = name;
	while (!g.empty() && ((g.back() >= '0' && g.back() <= '9') || g.back() == '_' || g.back() == ' ' || g.back() == '#'))
		g.pop_back();
	return g.empty() ? std::string("?") : g;
}

std::string NameOf(uint64_t a) {
	if (a >= EbootBegin && a < EbootEnd) {
		char buf[32];
		std::snprintf(buf, sizeof(buf), "eboot+0x%llx", static_cast<unsigned long long>(a - EbootBegin));
		return buf;
	}
	return Perfil::Name(a);
}

bool InExe(uint64_t a) {
	const auto* m = Perfil::FindModule(a);
	return m != nullptr && m->name == "exe";
}

void Run() {
	LocalPlatform::SetThreadName("Kyty.AudioVigia");
	LocalPlatform::PrepareSampling();
	bool                       in_gap   = false;
	uint64_t                   gap_base = 0, gap_from = 0;
	uint32_t                   samples = 0, reports = 0;
	uint64_t                   r0 = 0, b0 = 0, us0 = 0, s0 = 0;
	std::map<std::string, int> groups;
	uint32_t                   threads_seen = 0;
	uint64_t                   words[Words];
	for (;;) {
		std::this_thread::sleep_for(std::chrono::milliseconds(10));
		// Cerrar las asas de los hilos que acabaron (solo este hilo las usa).
		const uint32_t n = std::min(g_count.load(std::memory_order_acquire), MaxThreads);
		for (uint32_t i = 0; i < n; ++i) {
			Thread& t = g_threads[i];
			if (t.ready.load(std::memory_order_acquire) && !t.alive.load(std::memory_order_acquire) && t.handle != 0) {
				LocalPlatform::CloseThreadForSampling(t.handle);
				t.handle = 0;
			}
		}
		const uint64_t last = g_last_us.load(std::memory_order_acquire);
		if (last == 0) continue;
		const uint64_t now = NowUs();
		if (in_gap && last != gap_base) {
			// El sonido volvio: el informe del hueco.
			in_gap             = false;
			const uint64_t gap = last > gap_base ? last - gap_base : 0;
			if (samples == 0 || reports >= MaxReports) continue;
			++reports;
			const uint64_t r = g_reads.load(std::memory_order_relaxed) - r0;
			const uint64_t b = g_read_bytes.load(std::memory_order_relaxed) - b0;
			const uint64_t u = g_read_us.load(std::memory_order_relaxed) - us0;
			const uint64_t s = g_reads_small.load(std::memory_order_relaxed) - s0;
			std::vector<std::pair<int, std::string>> sorted;
			for (auto& [k, c]: groups) sorted.emplace_back(c, k);
			std::sort(sorted.begin(), sorted.end(), [](const auto& x, const auto& y) { return x.first > y.first; });
			std::printf("[audio-hueco] %.0f ms sin salida de audio a los %.1f s (desde el arranque del vigia): lecturas APR del "
			            "juego en el hueco %llu (%.1f MB, %.1f ms sumados, %llu de <= 64 KiB, hasta %u a la vez); %u muestras de "
			            "%u hilos del juego; donde estaban (veces, hilo, pc | primera funcion del emulador | eboot):\n",
			            static_cast<double>(gap) / 1000.0, static_cast<double>(gap_from) / 1e6, static_cast<unsigned long long>(r),
			            static_cast<double>(b) / 1e6, static_cast<double>(u) / 1000.0, static_cast<unsigned long long>(s),
			            g_reads_in_flight_max.load(std::memory_order_relaxed), samples, threads_seen);
			for (size_t i = 0; i < sorted.size() && i < 24; ++i)
				std::printf("[audio-hueco]   %d x %s\n", sorted[i].first, sorted[i].second.c_str());
			std::fflush(stdout);
			continue;
		}
		if (now < last || now - last < GapUs) continue;
		if (!in_gap) {
			in_gap   = true;
			gap_base = last;
			static const uint64_t start = now;
			gap_from = now - start;
			samples  = 0;
			groups.clear();
			threads_seen = 0;
			r0           = g_reads.load(std::memory_order_relaxed);
			b0           = g_read_bytes.load(std::memory_order_relaxed);
			us0          = g_read_us.load(std::memory_order_relaxed);
			s0           = g_reads_small.load(std::memory_order_relaxed);
			g_reads_in_flight_max.store(g_reads_in_flight.load(std::memory_order_relaxed), std::memory_order_relaxed);
		}
		if (reports >= MaxReports || samples >= std::size(SampleAtUs) || now - last < SampleAtUs[samples]) continue;
		++samples;
		threads_seen = 0;
		for (uint32_t i = 0; i < n; ++i) {
			Thread& t = g_threads[i];
			if (!t.ready.load(std::memory_order_acquire) || !t.alive.load(std::memory_order_acquire) || t.handle == 0) continue;
			std::memset(words, 0, sizeof(words));
			if (!LocalPlatform::SampleThread(t.handle, 0, 0, words, Words)) continue;
			++threads_seen;
			// (Tras ResumeThread: nombrar no asigna con el hilo parado. La cache de modulos de Perfil::Name, con su cerrojo.)
			AcquireSRWLockExclusive(&Perfil::g_write_lock);
			std::string key = Group(t.name) + " | " + NameOf(words[0]);
			for (size_t k = 0; k < Words && words[k] != 0; ++k) {
				if (words[k] < EbootBegin && InExe(words[k])) {
					if (k != 0) key += " | " + NameOf(words[k]);
					break;
				}
			}
			key += " |";
			int eboot = 0;
			for (size_t k = 0; k < Words && words[k] != 0 && eboot < 4; ++k) {
				if (words[k] >= EbootBegin && words[k] < EbootEnd) {
					key += " " + NameOf(words[k]);
					++eboot;
				}
			}
			ReleaseSRWLockExclusive(&Perfil::g_write_lock);
			++groups[key];
		}
	}
}

void Start() {
	static std::atomic<bool> started {false};
	if (started.exchange(true)) return;
	try {
		std::thread(Run).detach();
	} catch (...) {
	}
}

} // namespace

void RegisterSlow(const char* name) noexcept {
	const uint32_t i = g_count.fetch_add(1, std::memory_order_acq_rel);
	if (i >= MaxThreads) return;
	Thread& t = g_threads[i];
	t.tid     = LocalPlatform::ThreadId();
	t.handle  = LocalPlatform::OpenThreadForSampling(t.tid);
	std::snprintf(t.name, sizeof(t.name), "%s", name != nullptr ? name : "?");
	t.alive.store(true, std::memory_order_release);
	t.ready.store(true, std::memory_order_release);
}

void UnregisterSlow() noexcept {
	const uint32_t tid = LocalPlatform::ThreadId();
	const uint32_t n   = std::min(g_count.load(std::memory_order_acquire), MaxThreads);
	for (uint32_t i = 0; i < n; ++i) {
		Thread& t = g_threads[i];
		if (t.ready.load(std::memory_order_acquire) && t.tid == tid) t.alive.store(false, std::memory_order_release);
	}
}

void NoteOutputSlow() noexcept {
	if (g_last_us.exchange(NowUs(), std::memory_order_acq_rel) == 0) Start();
}

#else

void RegisterSlow(const char* /*name*/) noexcept {}
void UnregisterSlow() noexcept {}
void NoteOutputSlow() noexcept {}

#endif

} // namespace AudioVigia
