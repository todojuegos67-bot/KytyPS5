#include "graphics/host_gpu/renderer/cache/texOffload.h"
#include "graphics/host_gpu/renderer/cache/bufSingle.h"
#include "graphics/host_gpu/pageManager.h"
#include "kernel/memory.h"

#include <condition_variable>
#include <cstring>
#include <deque>
#include <thread>
#include <xxhash.h>

#include <algorithm>
#include <array>
#include <chrono>
#include <cinttypes>
#include <cstdio>
#include <cstdlib>
#include <iterator>
#include <map>
#include <mutex>

namespace Libs::Graphics::TexOffload {

namespace {

std::mutex                    g_mutex;
std::map<uint64_t, Entry>     g_entries; // por begin; sin solapes
std::atomic<uint64_t>         g_count {0};
std::atomic<uint64_t>         g_lo {UINT64_MAX}, g_hi {0}; // cota rapida

struct KindStats {
	std::atomic<uint64_t> n {0}, us {0}, worst_us {0}, bytes {0};
};
std::array<KindStats, static_cast<size_t>(Kind::Count)>        g_kind;
std::array<std::atomic<uint64_t>, static_cast<size_t>(Skip::Count)> g_skip {};
std::atomic<uint64_t> g_dropped_now {0}, g_dropped_total {0}, g_dropped_count {0};
std::atomic<uint64_t> g_helper_miss {0}, g_lost {0}, g_verify_bytes {0}, g_verify_count {0};

constexpr const char* KindName(size_t k) {
	constexpr const char* names[] = {"fallo-cpu", "lectura-emu", "escritura-emu", "gpu-escribe", "borrado", "otro"};
	return names[k];
}
constexpr const char* SkipName(size_t k) {
	constexpr const char* names[] = {"dispersa", "profundidad", "sin-descarga", "solapada", "alias",      "compartida", "gpu-sucia",
	                                 "amm",      "apr",         "no-exacta",    "cambio",   "so-rechaza", "sin-pagina", "ayudante",
	                                 "grande"};
	return names[k];
}

void AtomicMax(std::atomic<uint64_t>& a, uint64_t v) {
	uint64_t cur = a.load(std::memory_order_relaxed);
	while (cur < v && !a.compare_exchange_weak(cur, v, std::memory_order_relaxed)) {
	}
}

// Tiempos: hilo de la GPU por fotograma (comprobar / armar) y trabajador por tarea (comparar / soltar).
std::atomic<uint64_t> g_gpu_check_us {0}, g_gpu_arm_us {0}, g_gpu_frames {0}, g_gpu_worst_us {0};
std::atomic<uint64_t> g_w_cmp_us {0}, g_w_cmp_n {0}, g_w_cmp_worst {0}, g_w_drop_us {0}, g_w_drop_n {0}, g_w_drop_worst {0};

uint64_t NowUs() {
	return static_cast<uint64_t>(std::chrono::duration_cast<std::chrono::microseconds>(
	                                 std::chrono::steady_clock::now().time_since_epoch())
	                                 .count());
}

// El trabajador: un hilo, una cola FIFO de tareas (comparar o soltar). Nunca bloquea al hilo de la GPU: este solo
// encola y recoge resultados.
struct DropJob {
	Entry    entry;
	uint64_t hash_lo = 0, hash_hi = 0;
};
struct Job {
	bool     drop = false;
	CheckJob check;
	DropJob  drop_job;
};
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
		t_helper    = true; // (sus lecturas del respaldo no piden vueltas)
		t_restoring = true; // (y no pasan por el gancho: lee a sabiendas las paginas que ella misma vigila)
		for (;;) {
			Job job;
			{
				std::unique_lock lock(m_mutex);
				m_cv.wait(lock, [this] { return !m_jobs.empty(); });
				job = std::move(m_jobs.front());
				m_jobs.pop_front();
			}
			if (job.drop) {
				Drop(job.drop_job);
			} else {
				auto r = Compare(job.check);
				std::lock_guard lock(m_mutex);
				m_results.push_back(r);
			}
		}
	}
	static CheckResult Compare(const CheckJob& job) {
		const uint64_t t0 = NowUs();
		CheckResult    r;
		r.token = job.token;
		// Otra direccion virtual de la misma memoria directa (el juego leeria por ahi sin fallar), o sin un solo
		// respaldo. (Aqui y no en el hilo de la GPU: toma el mutex de la memoria fisica.)
		const uint8_t* ram = Libs::LibKernel::Memory::TexOffloadBackingOk(job.begin, job.end - job.begin)
		                         ? Libs::LibKernel::Memory::FindBacking(job.addr, job.size)
		                         : nullptr;
		int busy = 0;
		if (ram == nullptr) {
			r.skip = Skip::Alias;
		} else if (Libs::TexOffloadAmprBusy(job.begin, job.end - job.begin, &busy)) {
			r.skip = busy == 1 ? Skip::Amm : Skip::Apr;
		} else if (std::memcmp(ram, job.staging, job.size) != 0) {
			r.skip = Skip::Inexact;
		} else {
			const auto h = XXH3_128bits(job.staging + (job.begin - job.addr), job.end - job.begin);
			r.ok         = true;
			r.hash_lo    = h.low64;
			r.hash_hi    = h.high64;
		}
		r.us = NowUs() - t0;
		g_w_cmp_us.fetch_add(r.us, std::memory_order_relaxed);
		g_w_cmp_n.fetch_add(1, std::memory_order_relaxed);
		AtomicMax(g_w_cmp_worst, r.us);
		return r;
	}
	void Drop(const DropJob& job) {
		const uint64_t t0 = NowUs();
		// La proteccion que el hilo de la GPU encolo, aplicada: desde aqui toda escritura de la CPU falla.
		Libs::Graphics::DrainProtectionHelper(Libs::Graphics::ProtectDrainReason::SynchronousProtection);
		// Los recorridos limpios que pudieron coger un puntero a estas paginas antes de la entrada, terminados.
		WaitCleanReaders();
		const auto& e = job.entry;
		bool        cancelled = false;
		{
			std::lock_guard lock(e.state->mutex);
			if (e.state->state.load() == State::Arming) {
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
	j.drop     = true;
	j.drop_job = {entry, hash_lo, hash_hi};
	Worker::Get().Post(std::move(j));
}

bool TakeCancelled(uint64_t* begin) {
	return Worker::Get().TakeCancelled(begin);
}

void NoteGpuThreadFrame(uint64_t check_us, uint64_t arm_us) noexcept {
	g_gpu_check_us.fetch_add(check_us, std::memory_order_relaxed);
	g_gpu_arm_us.fetch_add(arm_us, std::memory_order_relaxed);
	g_gpu_frames.fetch_add(1, std::memory_order_relaxed);
	AtomicMax(g_gpu_worst_us, check_us + arm_us);
}

bool Enabled() noexcept {
	static const bool on = [] {
		const char* v = std::getenv("KYTY_TEX_OFFLOAD");
		return v != nullptr && v[0] == '1';
	}();
	return on;
}

namespace {
constexpr uint64_t HelperGranuleBits = 16; // 64 KB
constexpr uint64_t HelperBits        = uint64_t {1} << 22u; // 512 KB de mapa
std::array<std::atomic<uint64_t>, HelperBits / 64> g_helper_bits {};
uint64_t HelperSlot(uint64_t granule) {
	return (granule * 0x9e3779b97f4a7c15ull) >> (64u - 22u);
}
} // namespace

void NoteHelperRange(uint64_t vaddr, uint64_t size) noexcept {
	if (size == 0) {
		return;
	}
	const uint64_t last = (vaddr + size - 1) >> HelperGranuleBits;
	for (uint64_t g = vaddr >> HelperGranuleBits; g <= last; g++) {
		const uint64_t slot = HelperSlot(g);
		const uint64_t bit  = uint64_t {1} << (slot & 63u);
		auto&          word = g_helper_bits[slot >> 6u];
		if ((word.load(std::memory_order_relaxed) & bit) == 0) {
			word.fetch_or(bit, std::memory_order_relaxed);
		}
	}
}

bool HelperTouched(uint64_t vaddr, uint64_t size) noexcept {
	if (size == 0) {
		return false;
	}
	const uint64_t first = vaddr >> HelperGranuleBits;
	const uint64_t last  = (vaddr + size - 1) >> HelperGranuleBits;
	for (uint64_t g = first; g <= last; g++) {
		const uint64_t slot = HelperSlot(g);
		if ((g_helper_bits[slot >> 6u].load(std::memory_order_relaxed) >> (slot & 63u)) & 1u) {
			return true;
		}
	}
	return false;
}

namespace {
std::atomic<uint64_t> g_generation {0};
std::atomic<uint64_t> g_clean_epoch {0};
std::array<std::atomic<uint64_t>, 2> g_clean_active {};
} // namespace

uint64_t Generation() noexcept {
	return g_generation.load(std::memory_order_seq_cst);
}

// (tambien con [buf-single], que espera a los mismos recorridos antes de soltar)
CleanReadScope::CleanReadScope() noexcept: m_on(Enabled() || BufSingle::Enabled()) {
	if (!m_on) {
		return;
	}
	for (;;) {
		const uint64_t epoch = g_clean_epoch.load(std::memory_order_seq_cst);
		m_parity             = static_cast<uint32_t>(epoch & 1u);
		g_clean_active[m_parity].fetch_add(1, std::memory_order_seq_cst);
		if (g_clean_epoch.load(std::memory_order_seq_cst) == epoch) {
			return;
		}
		// (la paridad cambio entre medias: se cuenta en la nueva, sin quedarse en la vieja)
		g_clean_active[m_parity].fetch_sub(1, std::memory_order_seq_cst);
	}
}

CleanReadScope::~CleanReadScope() {
	if (m_on) {
		g_clean_active[m_parity].fetch_sub(1, std::memory_order_seq_cst);
	}
}

void WaitCleanReaders() {
	const uint64_t old = g_clean_epoch.fetch_add(1, std::memory_order_seq_cst);
	auto&          active = g_clean_active[old & 1u];
	for (uint32_t spin = 0; active.load(std::memory_order_seq_cst) != 0; spin++) {
		if (spin < 64) {
			std::this_thread::yield();
		} else {
			std::this_thread::sleep_for(std::chrono::microseconds(50));
		}
	}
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
	auto it = g_entries.upper_bound(vaddr);
	if (it != g_entries.begin()) {
		auto prev = std::prev(it);
		if (prev->second.end > vaddr) {
			return true;
		}
	}
	return it != g_entries.end() && it->first < end;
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
		std::fprintf(stderr, "[tex-offload] AVISO: un hilo ayudante toco 0x%" PRIx64 "+0x%" PRIx64 " soltada (no puede pedir la vuelta)\n",
		             vaddr, size);
	}
}

void NoteLost(uint64_t vaddr, uint64_t size) noexcept {
	if (g_lost.fetch_add(1, std::memory_order_relaxed) < 8) {
		std::fprintf(stderr, "[tex-offload] ERROR: no se pudo descargar 0x%" PRIx64 "+0x%" PRIx64 " de la GPU\n", vaddr, size);
	}
}

void NoteVerify(uint64_t bytes) noexcept {
	g_verify_bytes.fetch_add(bytes, std::memory_order_relaxed);
	g_verify_count.fetch_add(1, std::memory_order_relaxed);
}

void Report() {
	if (!Enabled()) {
		return;
	}
	static auto last = std::chrono::steady_clock::now();
	const auto  now  = std::chrono::steady_clock::now();
	if (now - last < std::chrono::seconds(5)) {
		return;
	}
	last = now;
	char        line[3072];
	int         n  = 0;
	const auto  mb = [](uint64_t b) { return static_cast<double>(b) / (1024.0 * 1024.0); };
	n += std::snprintf(line + n, sizeof(line) - n,
	                   "[tex-offload] liberado %.1f MB en %llu texturas (total soltado %.1f MB, %llu veces; comprobadas %llu, %.1f MB)"
	                   " | re-descargas (5 s):",
	                   mb(g_dropped_now.load()), static_cast<unsigned long long>(g_count.load()), mb(g_dropped_total.load()),
	                   static_cast<unsigned long long>(g_dropped_count.load()), static_cast<unsigned long long>(g_verify_count.load()),
	                   mb(g_verify_bytes.load()));
	for (size_t k = 0; k < g_kind.size(); k++) {
		auto&      s     = g_kind[k];
		const auto count = s.n.exchange(0);
		const auto us    = s.us.exchange(0);
		const auto worst = s.worst_us.exchange(0);
		const auto bytes = s.bytes.exchange(0);
		n += std::snprintf(line + n, sizeof(line) - n, " %s %llu (%.1f MB, %.2f ms, peor %.2f ms)", KindName(k),
		                   static_cast<unsigned long long>(count), mb(bytes), static_cast<double>(us) / 1000.0,
		                   static_cast<double>(worst) / 1000.0);
	}
	{
		const auto frames = std::max<uint64_t>(1, g_gpu_frames.exchange(0));
		const auto cmp_n  = std::max<uint64_t>(1, g_w_cmp_n.exchange(0));
		const auto drop_n = std::max<uint64_t>(1, g_w_drop_n.exchange(0));
		n += std::snprintf(line + n, sizeof(line) - n,
		                   " | hilo GPU por fotograma: comprobar %.3f ms, soltar(armar) %.3f ms, peor %.2f ms"
		                   " | trabajador: comparar %.2f ms/tarea (peor %.2f), soltar %.2f ms/tarea (peor %.2f)",
		                   static_cast<double>(g_gpu_check_us.exchange(0)) / 1000.0 / static_cast<double>(frames),
		                   static_cast<double>(g_gpu_arm_us.exchange(0)) / 1000.0 / static_cast<double>(frames),
		                   static_cast<double>(g_gpu_worst_us.exchange(0)) / 1000.0,
		                   static_cast<double>(g_w_cmp_us.exchange(0)) / 1000.0 / static_cast<double>(cmp_n),
		                   static_cast<double>(g_w_cmp_worst.exchange(0)) / 1000.0,
		                   static_cast<double>(g_w_drop_us.exchange(0)) / 1000.0 / static_cast<double>(drop_n),
		                   static_cast<double>(g_w_drop_worst.exchange(0)) / 1000.0);
	}
	n += std::snprintf(line + n, sizeof(line) - n, " | excluidas (total):");
	for (size_t k = 0; k < g_skip.size(); k++) {
		n += std::snprintf(line + n, sizeof(line) - n, " %s=%llu", SkipName(k), static_cast<unsigned long long>(g_skip[k].load()));
	}
	std::snprintf(line + n, sizeof(line) - n, " | ayudante=%llu perdidas=%llu", static_cast<unsigned long long>(g_helper_miss.load()),
	              static_cast<unsigned long long>(g_lost.load()));
	std::fprintf(stderr, "%s\n", line);
}

} // namespace Libs::Graphics::TexOffload
