#ifndef EMULATOR_SRC_GRAPHICS_HOST_GPU_RENDERER_CACHE_MTJOURNAL_H_
#define EMULATOR_SRC_GRAPHICS_HOST_GPU_RENDERER_CACHE_MTJOURNAL_H_

// KYTY_MT=3 + KYTY_MT_JOURNAL=1 (docs/WOLV-MT-PLAN.md, tranche B4b-1): what each graphics slice's
// translation reads and writes in the buffer cache, checked in order against everything written
// between the game's submit and the slice's translation. It answers, with the game's real data,
// how a translation started at submit time (on a worker, B4c) would fare: how many slices read
// something written meanwhile (they would have to be translated again or wait), and how many
// change the cache in ways that must be deferred (uploads) or cannot be (new buffers: "holes").
// Nothing it records changes what is translated. [mt-journal] every 5 s. Off: one static bool.

#include <algorithm>
#include <atomic>
#include <chrono>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <iterator>
#include <mutex>
#include <vector>

namespace Libs::Graphics::MtJournal {

[[nodiscard]] inline bool Enabled() noexcept {
	static const bool on = [] {
		const char* mt = std::getenv("KYTY_MT");
		const char* v  = std::getenv("KYTY_MT_JOURNAL");
		return mt != nullptr && mt[0] >= '3' && mt[0] <= '9' && v != nullptr && v[0] == '1';
	}();
	return on;
}

// The global write log: every buffer write the cache learns of, GPU (an obtain for writing, any
// queue) or CPU (InvalidateMemory, any thread), with a sequence number.
struct Entry {
	uint64_t seq = 0, begin = 0, end = 0;
	bool     cpu = false;
};
inline constexpr size_t kLogSize = size_t {1} << 17u;
struct Log {
	std::mutex         mutex;
	std::vector<Entry> ring = std::vector<Entry>(kLogSize);
	uint64_t           next = 1; // seq of the next entry
};
inline Log& GetLog() {
	static Log log;
	return log;
}
[[nodiscard]] inline uint64_t Seq() {
	auto&           log = GetLog();
	std::lock_guard lock(log.mutex);
	return log.next;
}
inline void NoteWrite(uint64_t vaddr, uint64_t size, bool cpu) {
	if (size == 0) return;
	auto&           log = GetLog();
	std::lock_guard lock(log.mutex);
	log.ring[log.next % kLogSize] = {log.next, vaddr, vaddr + size, cpu};
	log.next++;
}

// The slice being translated on this thread.
struct Slice {
	bool                                       active = false;
	bool                                       self_contained = false;
	uint64_t                                   submit_seq = 0, start_seq = 0;
	uint64_t                                   obtains = 0, uploads = 0, creates = 0, writes = 0;
	std::vector<std::pair<uint64_t, uint64_t>> reads; // [begin, end)
	std::vector<std::pair<uint64_t, uint64_t>> wranges; // written [begin, end) (contention measure)
};
inline thread_local Slice t_slice;

struct Stats {
	std::atomic<uint64_t> slices {0}, self_slices {0}, obtains {0}, uploads {0}, creates {0}, writes {0},
	    with_uploads {0}, with_creates {0}, conflict_before {0}, conflict_before_self {0}, conflict_cpu {0},
	    conflict_during {0}, overflow {0}, read_ranges {0}, log_scanned {0};
};
inline Stats g_stats;

inline void NoteObtain(uint64_t vaddr, uint64_t size, bool is_written) {
	auto& s = t_slice;
	if (!s.active) {
		if (is_written) NoteWrite(vaddr, size, false); // (outside a slice: another queue's GPU write)
		return;
	}
	s.obtains++;
	if (is_written) {
		s.writes++;
		NoteWrite(vaddr, size, false);
		if (s.wranges.size() < 65536) s.wranges.emplace_back(vaddr, vaddr + size);
	} else if (s.reads.size() < 65536) {
		s.reads.emplace_back(vaddr, vaddr + size);
	}
}
inline void NoteUpload() {
	if (t_slice.active) t_slice.uploads++;
}
inline void NoteCreate() {
	if (t_slice.active) t_slice.creates++;
}

inline void Begin(uint64_t submit_seq, bool self_contained) {
	auto& s          = t_slice;
	s.active         = true;
	s.self_contained = self_contained;
	s.submit_seq     = submit_seq;
	s.start_seq      = Seq();
	s.obtains = s.uploads = s.creates = s.writes = 0;
	s.reads.clear();
	s.wranges.clear();
}

// Contention measure (KYTY_MT_JOURNAL=1, MT in series): the BufferCache page ranges ("shards", at
// 64 KB and 2 MB) every self-contained slice touches, against the last kWindow self-contained ones
// (the slices that would run at the same time with kWindow+1 workers). Shared: a fine lock per
// shard would make them wait; written: one writes a shard the other touches (a real dependency, the
// later one must wait for the earlier). Line [mt-contencion] every 5 s.
namespace Contention {
inline constexpr size_t kWindow = 3;
struct Touch {
	std::vector<uint64_t> all, written; // sorted, unique shard ids
};
struct State {
	std::mutex mutex;
	Touch      last[2][kWindow]; // [64 KB, 2 MB][ring]
	size_t     filled = 0, next = 0;
	uint64_t   slices = 0, shards[2] = {0, 0}, shared[2] = {0, 0}, written[2] = {0, 0}, shared_pairs[2] = {0, 0};
	std::chrono::steady_clock::time_point report = std::chrono::steady_clock::now();
};
inline State& Get() {
	static State st;
	return st;
}
inline void Shards(const std::vector<std::pair<uint64_t, uint64_t>>& r, unsigned shift, std::vector<uint64_t>& out) {
	for (const auto& [b, e]: r) {
		if (e <= b) continue;
		const uint64_t last = (e - 1) >> shift;
		for (uint64_t x = b >> shift; x <= last && out.size() < 262144; x++) out.push_back(x);
	}
	std::sort(out.begin(), out.end());
	out.erase(std::unique(out.begin(), out.end()), out.end());
}
[[nodiscard]] inline bool Meet(const std::vector<uint64_t>& a, const std::vector<uint64_t>& b) {
	size_t i = 0, j = 0;
	while (i < a.size() && j < b.size()) {
		if (a[i] == b[j]) return true;
		(a[i] < b[j]) ? i++ : j++;
	}
	return false;
}
inline void Note(const Slice& s) {
	static const unsigned shifts[2] = {16u, 21u};
	Touch now[2];
	for (int k = 0; k < 2; k++) {
		Shards(s.reads, shifts[k], now[k].all);
		Shards(s.wranges, shifts[k], now[k].written);
		std::vector<uint64_t> merged;
		std::merge(now[k].all.begin(), now[k].all.end(), now[k].written.begin(), now[k].written.end(),
		           std::back_inserter(merged));
		merged.erase(std::unique(merged.begin(), merged.end()), merged.end());
		now[k].all = std::move(merged);
	}
	auto&           st = Get();
	std::lock_guard lock(st.mutex);
	st.slices++;
	for (int k = 0; k < 2; k++) {
		st.shards[k] += now[k].all.size();
		bool shared = false, written = false;
		for (size_t w = 0; w < st.filled; w++) {
			const Touch& o = st.last[k][w];
			if (Meet(now[k].all, o.all)) {
				shared = true;
				st.shared_pairs[k]++;
				written |= Meet(now[k].written, o.all) || Meet(now[k].all, o.written);
			}
		}
		st.shared[k] += shared ? 1 : 0;
		st.written[k] += written ? 1 : 0;
		st.last[k][st.next] = std::move(now[k]);
	}
	st.next   = (st.next + 1) % kWindow;
	st.filled = std::min(st.filled + 1, kWindow);
	if (const auto t = std::chrono::steady_clock::now(); t - st.report >= std::chrono::seconds(5)) {
		st.report      = t;
		const double n = std::max<double>(1.0, static_cast<double>(st.slices));
		std::fprintf(stderr,
		             "[mt-contencion] autocontenidos=%.0f (ventana %zu) | 64KB: rangos/trozo %.0f, comparten con otro %.0f%%, "
		             "escritura cruzada %.0f%%, pares/trozo %.2f | 2MB: rangos/trozo %.0f, comparten %.0f%%, escritura "
		             "cruzada %.0f%%, pares/trozo %.2f\n",
		             n, kWindow, st.shards[0] / n, 100.0 * st.shared[0] / n, 100.0 * st.written[0] / n,
		             st.shared_pairs[0] / n, st.shards[1] / n, 100.0 * st.shared[1] / n, 100.0 * st.written[1] / n,
		             st.shared_pairs[1] / n);
		st.slices = 0;
		for (int k = 0; k < 2; k++) st.shards[k] = st.shared[k] = st.written[k] = st.shared_pairs[k] = 0;
	}
}
} // namespace Contention

inline void End() {
	auto& s = t_slice;
	if (!s.active) return;
	s.active       = false;
	const auto end = Seq();
	// Merge the reads, then look every logged write since the submit up in them.
	auto& r = s.reads;
	std::sort(r.begin(), r.end());
	size_t m = 0;
	for (size_t i = 0; i < r.size(); i++) {
		if (m != 0 && r[i].first <= r[m - 1].second) {
			r[m - 1].second = std::max(r[m - 1].second, r[i].second);
		} else {
			r[m++] = r[i];
		}
	}
	r.resize(m);
	if (s.self_contained) {
		Contention::Note(s);
	}
	const auto hits = [&](uint64_t b, uint64_t e) {
		auto it = std::upper_bound(r.begin(), r.end(), std::pair<uint64_t, uint64_t> {b, UINT64_MAX});
		if (it != r.begin() && std::prev(it)->second > b) return true;
		return it != r.end() && it->first < e;
	};
	bool before = false, before_cpu = false, during = false, overflow = false;
	{
		auto&           log = GetLog();
		std::lock_guard lock(log.mutex);
		uint64_t        from = s.submit_seq;
		if (log.next > kLogSize && from < log.next - kLogSize) {
			overflow = true;
			from     = log.next - kLogSize;
		}
		for (uint64_t q = from; q < end && !(before && during); q++) {
			const auto& en = log.ring[q % kLogSize];
			if (en.seq != q || !hits(en.begin, en.end)) continue;
			// Writes the slice made itself, from its start on, are its own (in order already); a
			// CPU write while it ran is a reader race any translation has.
			if (q < s.start_seq) {
				before = true;
				before_cpu |= en.cpu;
			} else if (en.cpu) {
				during = true;
			}
		}
		g_stats.log_scanned.fetch_add(end > from ? end - from : 0, std::memory_order_relaxed);
	}
	auto& g = g_stats;
	g.slices.fetch_add(1, std::memory_order_relaxed);
	g.self_slices.fetch_add(s.self_contained ? 1 : 0, std::memory_order_relaxed);
	g.obtains.fetch_add(s.obtains, std::memory_order_relaxed);
	g.uploads.fetch_add(s.uploads, std::memory_order_relaxed);
	g.creates.fetch_add(s.creates, std::memory_order_relaxed);
	g.writes.fetch_add(s.writes, std::memory_order_relaxed);
	g.read_ranges.fetch_add(r.size(), std::memory_order_relaxed);
	g.with_uploads.fetch_add(s.uploads != 0 ? 1 : 0, std::memory_order_relaxed);
	g.with_creates.fetch_add(s.creates != 0 ? 1 : 0, std::memory_order_relaxed);
	g.conflict_before.fetch_add(before ? 1 : 0, std::memory_order_relaxed);
	g.conflict_before_self.fetch_add(before && s.self_contained ? 1 : 0, std::memory_order_relaxed);
	g.conflict_cpu.fetch_add(before_cpu ? 1 : 0, std::memory_order_relaxed);
	g.conflict_during.fetch_add(during ? 1 : 0, std::memory_order_relaxed);
	g.overflow.fetch_add(overflow ? 1 : 0, std::memory_order_relaxed);

	static std::atomic<int64_t> last {0};
	const int64_t now = std::chrono::duration_cast<std::chrono::milliseconds>(
	                        std::chrono::steady_clock::now().time_since_epoch())
	                        .count();
	int64_t prev = last.load(std::memory_order_relaxed);
	if (prev == 0) {
		last.compare_exchange_strong(prev, now);
	} else if (now - prev >= 5000 && last.compare_exchange_strong(prev, now)) {
		const auto   x  = [](std::atomic<uint64_t>& a) { return static_cast<double>(a.exchange(0)); };
		const double n  = std::max(1.0, x(g.slices));
		const double ns = x(g.self_slices);
		const double cb = x(g.conflict_before), cbs = x(g.conflict_before_self), cc = x(g.conflict_cpu);
		const double cd = x(g.conflict_during), wu = x(g.with_uploads), wc = x(g.with_creates);
		std::fprintf(stderr,
		             "[mt-journal] B4b-1 trozos=%.0f (autocontenidos %.0f) | por trozo: obtain %.0f, rangos leidos %.0f, "
		             "escrituras %.0f, subidas %.1f, buffers nuevos %.2f | con subidas %.0f%% (diferibles), con buffers "
		             "nuevos %.0f%% (huecos) | leen algo escrito entre el envio y su traduccion: %.0f%% (autocontenidos "
		             "%.0f%%, por la CPU %.0f%%) | escritura CPU mientras traducia %.0f%% | registro desbordado %.0f | "
		             "escaneado %.0f entradas/trozo\n",
		             n, ns, x(g.obtains) / n, x(g.read_ranges) / n, x(g.writes) / n, x(g.uploads) / n, x(g.creates) / n,
		             100.0 * wu / n, 100.0 * wc / n, 100.0 * cb / n, ns > 0 ? 100.0 * cbs / ns : 0.0, 100.0 * cc / n,
		             100.0 * cd / n, x(g.overflow), x(g.log_scanned) / n);
	}
}

} // namespace Libs::Graphics::MtJournal

#endif // EMULATOR_SRC_GRAPHICS_HOST_GPU_RENDERER_CACHE_MTJOURNAL_H_
