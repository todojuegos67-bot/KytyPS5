#include "graphics/host_gpu/renderer/cache/bufSingle.h"
#include "graphics/host_gpu/renderer/cache/texOffload.h"
#include "graphics/host_gpu/pageManager.h"
#include "kernel/memory.h"

#include <algorithm>
#include <array>
#include <chrono>
#include <cinttypes>
#include <cstdio>
#include <cstdlib>
#include <iterator>
#include <map>
#include <mutex>
#include <condition_variable>
#include <cstring>
#include <deque>
#include <thread>
#include <xxhash.h>

namespace Libs::Graphics::BufSingle {

namespace {

std::mutex                g_mutex;
std::atomic<uint64_t>     g_generation {0};
std::map<uint64_t, Entry> g_entries; // por begin; sin solapes
std::atomic<uint64_t>     g_count {0};
std::atomic<uint64_t>     g_lo {UINT64_MAX}, g_hi {0}; // cota rapida

struct KindStats {
	std::atomic<uint64_t> n {0}, us {0}, worst_us {0}, bytes {0};
};
std::array<KindStats, static_cast<size_t>(Kind::Count)>             g_kind;
std::array<std::atomic<uint64_t>, static_cast<size_t>(Skip::Count)> g_skip {};
std::atomic<uint64_t> g_dropped_now {0}, g_dropped_total {0}, g_dropped_count {0};
std::atomic<uint64_t> g_helper_miss {0}, g_lost {0}, g_errors {0}, g_verify_bytes {0}, g_verify_count {0};
std::atomic<uint64_t> g_host_bytes {0}, g_host_zones {0};

constexpr const char* KindName(size_t k) {
	constexpr const char* names[] = {"fallo-cpu", "lectura-emu", "escritura-emu", "subida", "borrado", "otro"};
	return names[k];
}
constexpr const char* SkipName(size_t k) {
	constexpr const char* names[] = {"activa", "readback", "cpu-sucia", "gpu-sucia", "compartida", "textura",
	                                 "alias",  "amm",      "apr",       "no-exacta", "cambio",     "so-rechaza"};
	return names[k];
}

void AtomicMax(std::atomic<uint64_t>& a, uint64_t v) {
	uint64_t cur = a.load(std::memory_order_relaxed);
	while (cur < v && !a.compare_exchange_weak(cur, v, std::memory_order_relaxed)) {
	}
}

bool EnvOn(const char* name, bool fallback) {
	const char* v = std::getenv(name);
	return v == nullptr ? fallback : v[0] == '1';
}

std::atomic<uint64_t> g_gpu_us {0}, g_gpu_frames {0}, g_gpu_worst {0};
std::atomic<uint64_t> g_w_cmp_us {0}, g_w_cmp_n {0}, g_w_cmp_worst {0}, g_w_drop_us {0}, g_w_drop_n {0}, g_w_drop_worst {0};

uint64_t NowUs() {
	return static_cast<uint64_t>(
	    std::chrono::duration_cast<std::chrono::microseconds>(std::chrono::steady_clock::now().time_since_epoch()).count());
}

struct Job {
	bool        drop = false;
	CheckJob    check;
	Entry       entry;
	uint64_t    hash_lo = 0, hash_hi = 0;
};

// Como el trabajador de texOffload: el hilo de la GPU solo encola y recoge resultados.
class Worker {
public:
	static Worker& Get() {
		static Worker* w = new Worker; // (vive hasta el final: sin orden de destruccion)
		return *w;
	}
	void Post(Job job) {
		{
			std::lock_guard lock(m_mutex);
			m_jobs.push_back(std::move(job));
		}
		m_cv.notify_one();
	}
	bool TakeResult(CheckResult* out) {
		std::lock_guard lock(m_mutex);
		if (m_results.empty()) {
			return false;
		}
		*out = m_results.front();
		m_results.pop_front();
		return true;
	}
	bool TakeCancelled(uint64_t* begin) {
		std::lock_guard lock(m_mutex);
		if (m_cancelled.empty()) {
			return false;
		}
		*begin = m_cancelled.front();
		m_cancelled.pop_front();
		return true;
	}

private:
	Worker() {
		std::thread([this] { Run(); }).detach();
	}
	void Run() {
		TexOffload::t_helper    = true; // (sus lecturas del respaldo no piden vueltas)
		TexOffload::t_restoring = true; // (ni pasan por el gancho: lee a sabiendas las paginas que vigila)
		for (;;) {
			Job job;
			{
				std::unique_lock lock(m_mutex);
				m_cv.wait(lock, [this] { return !m_jobs.empty(); });
				job = std::move(m_jobs.front());
				m_jobs.pop_front();
			}
			if (job.drop) {
				Drop(job);
			} else {
				auto            r = Compare(job.check);
				std::lock_guard lock(m_mutex);
				m_results.push_back(r);
			}
		}
	}
	static CheckResult Compare(const CheckJob& job) {
		const uint64_t t0   = NowUs();
		const uint64_t size = job.end - job.begin;
		CheckResult    r;
		r.token = job.token;
		const uint8_t* ram  = Libs::LibKernel::Memory::TexOffloadBackingOk(job.begin, size)
		                          ? Libs::LibKernel::Memory::FindBacking(job.begin, size)
		                          : nullptr;
		int busy = 0;
		if (ram == nullptr) {
			r.skip = Skip::Alias;
		} else if (Libs::TexOffloadAmprBusy(job.begin, size, &busy)) {
			r.skip = busy == 1 ? Skip::Amm : Skip::Apr;
		} else if (std::memcmp(ram, job.staging, size) != 0) {
			r.skip = Skip::Inexact;
		} else {
			const auto h = XXH3_128bits(job.staging, size);
			r.ok         = true;
			r.hash_lo    = h.low64;
			r.hash_hi    = h.high64;
		}
		const uint64_t us = NowUs() - t0;
		g_w_cmp_us.fetch_add(us, std::memory_order_relaxed);
		g_w_cmp_n.fetch_add(1, std::memory_order_relaxed);
		AtomicMax(g_w_cmp_worst, us);
		return r;
	}
	void Drop(const Job& job) {
		const uint64_t t0 = NowUs();
		// La proteccion que el hilo de la GPU encolo, aplicada: desde aqui todo acceso de la CPU falla.
		Libs::Graphics::DrainProtectionHelper(Libs::Graphics::ProtectDrainReason::SynchronousProtection);
		// Los recorridos limpios (CleanReadScope) que pudieron coger un puntero a estas paginas antes de la entrada,
		// terminados (los que empiezan despues ven la entrada y fallan).
		TexOffload::WaitCleanReaders();
		const auto& e         = job.entry;
		bool        cancelled = false;
		{
			std::lock_guard lock(e.state->mutex);
			if (e.state->state.load() == State::Arming) {
				// Segunda comparacion, con las paginas ya cerradas: ninguna escritura puede colarse despues.
				const uint8_t* ram  = Libs::LibKernel::Memory::FindBacking(e.begin, e.end - e.begin);
				bool           same = false;
				if (ram != nullptr) {
					const auto h = XXH3_128bits(ram, e.end - e.begin);
					same         = h.low64 == job.hash_lo && h.high64 == job.hash_hi;
				}
				if (same && Libs::LibKernel::Memory::TexOffloadDiscard(e.begin, e.end - e.begin)) {
					e.state->state.store(State::Dropped);
					NoteDropped(e.end - e.begin);
				} else {
					e.state->state.store(State::Cancelled);
					NoteSkip(same ? Skip::Os : Skip::Changed);
					cancelled = true;
				}
			}
		}
		if (cancelled) {
			std::lock_guard lock(m_mutex);
			m_cancelled.push_back(e.begin);
		}
		const uint64_t us = NowUs() - t0;
		g_w_drop_us.fetch_add(us, std::memory_order_relaxed);
		g_w_drop_n.fetch_add(1, std::memory_order_relaxed);
		AtomicMax(g_w_drop_worst, us);
	}

	std::mutex              m_mutex;
	std::condition_variable m_cv;
	std::deque<Job>         m_jobs;
	std::deque<CheckResult> m_results;
	std::deque<uint64_t>    m_cancelled;
};

} // namespace

void PostCheck(const CheckJob& job) {
	Job j;
	j.check = job;
	Worker::Get().Post(std::move(j));
}

bool TakeCheckResult(CheckResult* out) {
	return Worker::Get().TakeResult(out);
}

void PostDrop(const Entry& entry, uint64_t hash_lo, uint64_t hash_hi) {
	Job j;
	j.drop    = true;
	j.entry   = entry;
	j.hash_lo = hash_lo;
	j.hash_hi = hash_hi;
	Worker::Get().Post(std::move(j));
}

bool TakeCancelled(uint64_t* begin) {
	return Worker::Get().TakeCancelled(begin);
}

void NoteGpuThreadFrame(uint64_t us) noexcept {
	g_gpu_us.fetch_add(us, std::memory_order_relaxed);
	g_gpu_frames.fetch_add(1, std::memory_order_relaxed);
	AtomicMax(g_gpu_worst, us);
}

bool Enabled() noexcept {
	static const bool on = EnvOn("KYTY_BUF_SINGLE", false);
	return on;
}

bool HostEnabled() noexcept {
	static const bool on = Enabled() && EnvOn("KYTY_BUF_SINGLE_HOST", false); // opcional: unico cambio de buf-single que actua al arrancar
	return on;
}

Activity* ActivityTable() noexcept {
	static Activity* table = Enabled() ? new Activity[kWins] : nullptr;
	return table;
}

bool Overlaps(uint64_t vaddr, uint64_t size) noexcept {
	if (g_count.load(std::memory_order_acquire) == 0 || size == 0) {
		return false;
	}
	const uint64_t end = vaddr + size;
	if (end <= g_lo.load(std::memory_order_relaxed) || vaddr >= g_hi.load(std::memory_order_relaxed)) {
		return false;
	}
	std::lock_guard lock(g_mutex);
	auto            it = g_entries.upper_bound(vaddr);
	if (it != g_entries.begin()) {
		auto prev = std::prev(it);
		if (prev->second.end > vaddr) {
			return true;
		}
	}
	return it != g_entries.end() && it->first < end;
}

uint64_t Generation() noexcept {
	return g_generation.load(std::memory_order_seq_cst);
}

void Add(const Entry& entry) {
	std::lock_guard lock(g_mutex);
	g_generation.fetch_add(1, std::memory_order_seq_cst);
	g_entries[entry.begin] = entry;
	AtomicMax(g_hi, entry.end);
	uint64_t lo = g_lo.load(std::memory_order_relaxed);
	while (entry.begin < lo && !g_lo.compare_exchange_weak(lo, entry.begin, std::memory_order_relaxed)) {
	}
	g_count.store(g_entries.size(), std::memory_order_release);
}

void Remove(uint64_t begin) {
	std::lock_guard lock(g_mutex);
	g_generation.fetch_add(1, std::memory_order_seq_cst);
	g_entries.erase(begin);
	g_count.store(g_entries.size(), std::memory_order_release);
}

std::vector<Entry> Find(uint64_t vaddr, uint64_t size) {
	std::vector<Entry> out;
	if (g_count.load(std::memory_order_acquire) == 0 || size == 0) {
		return out;
	}
	const uint64_t  end = vaddr + size;
	std::lock_guard lock(g_mutex);
	auto            it = g_entries.upper_bound(vaddr);
	if (it != g_entries.begin()) {
		--it;
	}
	for (; it != g_entries.end() && it->first < end; ++it) {
		if (it->second.end > vaddr) {
			out.push_back(it->second);
		}
	}
	return out;
}

void NoteRestore(Kind kind, uint64_t bytes, uint64_t us) noexcept {
	auto& s = g_kind[static_cast<size_t>(kind)];
	s.n.fetch_add(1, std::memory_order_relaxed);
	s.us.fetch_add(us, std::memory_order_relaxed);
	s.bytes.fetch_add(bytes, std::memory_order_relaxed);
	AtomicMax(s.worst_us, us);
}

void NoteSkip(Skip skip) noexcept {
	g_skip[static_cast<size_t>(skip)].fetch_add(1, std::memory_order_relaxed);
}

void NoteDropped(uint64_t bytes) noexcept {
	g_dropped_now.fetch_add(bytes, std::memory_order_relaxed);
	g_dropped_total.fetch_add(bytes, std::memory_order_relaxed);
	g_dropped_count.fetch_add(1, std::memory_order_relaxed);
}

void NoteReleased(uint64_t bytes) noexcept {
	g_dropped_now.fetch_sub(std::min(bytes, g_dropped_now.load(std::memory_order_relaxed)), std::memory_order_relaxed);
}

void NoteHelperMiss(uint64_t vaddr, uint64_t size) noexcept {
	if (g_helper_miss.fetch_add(1, std::memory_order_relaxed) < 8) {
		std::fprintf(stderr,
		             "[buf-single] AVISO: un hilo ayudante toco 0x%" PRIx64 "+0x%" PRIx64 " soltada (no puede pedir la vuelta)\n",
		             vaddr, size);
	}
}

void NoteLost(uint64_t vaddr, uint64_t size) noexcept {
	if (g_lost.fetch_add(1, std::memory_order_relaxed) < 8) {
		std::fprintf(stderr, "[buf-single] ERROR: no se pudo descargar 0x%" PRIx64 "+0x%" PRIx64 " de la GPU\n", vaddr, size);
	}
}

void NoteError(const char* what, uint64_t vaddr, uint64_t size) noexcept {
	if (g_errors.fetch_add(1, std::memory_order_relaxed) < 8) {
		std::fprintf(stderr, "[buf-single] ERROR: %s 0x%" PRIx64 "+0x%" PRIx64 "\n", what, vaddr, size);
	}
}

void NoteVerify(uint64_t bytes) noexcept {
	g_verify_bytes.fetch_add(bytes, std::memory_order_relaxed);
	g_verify_count.fetch_add(1, std::memory_order_relaxed);
}

void NoteHostZone(uint64_t bytes, bool imported) noexcept {
	if (imported) {
		g_host_bytes.fetch_add(bytes, std::memory_order_relaxed);
		g_host_zones.fetch_add(1, std::memory_order_relaxed);
	} else {
		g_host_bytes.fetch_sub(std::min(bytes, g_host_bytes.load(std::memory_order_relaxed)), std::memory_order_relaxed);
		const auto z = g_host_zones.load(std::memory_order_relaxed);
		g_host_zones.store(z > 0 ? z - 1 : 0, std::memory_order_relaxed);
	}
}

void Report() {
	if (!Enabled()) {
		return;
	}
	static auto     last          = std::chrono::steady_clock::now();
	static uint64_t last_protects = g_protects.load();
	const auto      now           = std::chrono::steady_clock::now();
	if (now - last < std::chrono::seconds(5)) {
		return;
	}
	const double secs = std::chrono::duration<double>(now - last).count();
	last              = now;
	const uint64_t protects = g_protects.load();
	const double   vp_s     = static_cast<double>(protects - last_protects) / secs;
	last_protects           = protects;
	char       line[3072];
	int        n  = 0;
	const auto mb = [](uint64_t b) { return static_cast<double>(b) / (1024.0 * 1024.0); };
	n += std::snprintf(line + n, sizeof(line) - n,
	                   "[buf-single] soltado %.1f MB en %llu ventanas (total %.1f MB, %llu veces; comprobadas %llu, %.1f MB)"
	                   " | solo host %.1f MB en %llu zonas | VirtualProtect/s %.0f | re-descargas (5 s):",
	                   mb(g_dropped_now.load()), static_cast<unsigned long long>(g_count.load()), mb(g_dropped_total.load()),
	                   static_cast<unsigned long long>(g_dropped_count.load()),
	                   static_cast<unsigned long long>(g_verify_count.load()), mb(g_verify_bytes.load()),
	                   mb(g_host_bytes.load()), static_cast<unsigned long long>(g_host_zones.load()), vp_s);
	for (size_t k = 0; k < g_kind.size() && n < static_cast<int>(sizeof(line)); k++) {
		auto&      s     = g_kind[k];
		const auto count = s.n.exchange(0);
		const auto us    = s.us.exchange(0);
		const auto worst = s.worst_us.exchange(0);
		const auto bytes = s.bytes.exchange(0);
		n += std::snprintf(line + n, sizeof(line) - n, " %s %llu (%.1f MB, %.2f ms, peor %.2f ms)", KindName(k),
		                   static_cast<unsigned long long>(count), mb(bytes), static_cast<double>(us) / 1000.0,
		                   static_cast<double>(worst) / 1000.0);
	}
	if (n < static_cast<int>(sizeof(line))) {
		n += std::snprintf(line + n, sizeof(line) - n, " | excluidas (5 s):");
	}
	for (size_t k = 0; k < g_skip.size() && n < static_cast<int>(sizeof(line)); k++) {
		n += std::snprintf(line + n, sizeof(line) - n, " %s=%llu", SkipName(k),
		                   static_cast<unsigned long long>(g_skip[k].exchange(0)));
	}
	if (n < static_cast<int>(sizeof(line))) {
		const auto cmp_n  = std::max<uint64_t>(1, g_w_cmp_n.exchange(0));
		const auto drop_n = std::max<uint64_t>(1, g_w_drop_n.exchange(0));
		const auto frames = std::max<uint64_t>(1, g_gpu_frames.exchange(0));
		n += std::snprintf(line + n, sizeof(line) - n, " | hilo GPU %.3f ms/fotograma (peor %.2f ms)",
		                   static_cast<double>(g_gpu_us.exchange(0)) / 1000.0 / static_cast<double>(frames),
		                   static_cast<double>(g_gpu_worst.exchange(0)) / 1000.0);
		n += std::snprintf(line + n, sizeof(line) - n,
		                   " | trabajador: comparar %.2f ms/ventana (peor %.2f), soltar %.2f ms/ventana (peor %.2f)",
		                   static_cast<double>(g_w_cmp_us.exchange(0)) / 1000.0 / static_cast<double>(cmp_n),
		                   static_cast<double>(g_w_cmp_worst.exchange(0)) / 1000.0,
		                   static_cast<double>(g_w_drop_us.exchange(0)) / 1000.0 / static_cast<double>(drop_n),
		                   static_cast<double>(g_w_drop_worst.exchange(0)) / 1000.0);
	}
	if (n < static_cast<int>(sizeof(line))) {
		std::snprintf(line + n, sizeof(line) - n, " | ayudante=%llu perdidas=%llu errores=%llu",
		              static_cast<unsigned long long>(g_helper_miss.load()), static_cast<unsigned long long>(g_lost.load()),
		              static_cast<unsigned long long>(g_errors.load()));
	}
	std::fprintf(stderr, "%s\n", line);
}

} // namespace Libs::Graphics::BufSingle
