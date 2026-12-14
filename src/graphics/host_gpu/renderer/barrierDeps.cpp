#include "graphics/host_gpu/renderer/barrierDeps.h"

#include <algorithm>
#include <atomic>
#include <chrono>
#include <cstdio>
#include <mutex>
#include <string>
#include <unordered_map>
#include <vector>

namespace Libs::Graphics::BarrierDeps::Detail {

namespace {

constexpr size_t RangeCap = 2048; // per segment and kind; beyond it the flush is not judged

struct Range {
	uint64_t begin, end;
};

struct Segment {
	std::vector<Range> reads, writes;
	bool               overflow = false;
	void Clear() {
		reads.clear();
		writes.clear();
		overflow = false;
	}
	void Add(uint64_t b, uint64_t e, bool write) {
		auto& list = write ? writes : reads;
		if (!list.empty() && list.back().begin == b && list.back().end == e) return;
		if (list.size() >= RangeCap) {
			overflow = true;
			return;
		}
		list.push_back({b, e});
	}
	void Merge(const Segment& o) {
		for (const auto& r: o.reads) Add(r.begin, r.end, false);
		for (const auto& r: o.writes) Add(r.begin, r.end, true);
		overflow = overflow || o.overflow;
	}
};

bool Overlap(const std::vector<Range>& a, const std::vector<Range>& b) {
	for (const auto& x: a) {
		for (const auto& y: b) {
			if (x.begin < y.end && y.begin < x.end) return true;
		}
	}
	return false;
}

// Per recording thread (each guest queue's packets are processed in order on one thread).
struct State {
	Segment  before;          // A: work before the pending flush
	Segment  current;         // B: work after it
	bool     pending  = false; // a flush between A and B is waiting for B to end
	uint64_t pending_shader = 0;
	uint64_t last_shader    = 0;
};
thread_local State t_state;

struct ShaderCount {
	uint64_t flushes = 0, skippable = 0;
};
std::mutex                                g_mutex;
uint64_t                                  g_flushes = 0, g_skippable = 0, g_unjudged = 0, g_frames = 0;
std::unordered_map<uint64_t, ShaderCount> g_shaders;
std::chrono::steady_clock::time_point     g_start {};

void Judge(State& s) {
	const bool unjudged = s.before.overflow || s.current.overflow;
	const bool conflict = unjudged || Overlap(s.current.reads, s.before.writes) ||
	                      Overlap(s.current.writes, s.before.writes) ||
	                      Overlap(s.current.writes, s.before.reads);
	{
		std::lock_guard lock(g_mutex);
		g_flushes++;
		if (unjudged) g_unjudged++;
		auto& c = g_shaders[s.pending_shader];
		c.flushes++;
		if (!conflict) {
			g_skippable++;
			c.skippable++;
		}
	}
	if (!conflict) {
		// Skipped: B is not ordered after A, so the next flush must also cover A.
		s.current.Merge(s.before);
	}
	s.before = std::move(s.current);
	s.current.Clear();
}

} // namespace

void NoteSlow(uint64_t begin, uint64_t end, bool write) {
	t_state.current.Add(begin, end, write);
}

void DispatchSlow(uint64_t shader_hash) {
	t_state.last_shader = shader_hash;
}

void FlushSlow() {
	auto& s = t_state;
	if (s.pending) {
		Judge(s);
	} else {
		s.before = std::move(s.current);
		s.current.Clear();
	}
	s.pending        = true;
	s.pending_shader = s.last_shader;
}

void FrameEndSlow() {
	std::lock_guard lock(g_mutex);
	g_frames++;
	const auto now = std::chrono::steady_clock::now();
	if (g_start.time_since_epoch().count() == 0) {
		g_start = now;
		std::fprintf(stderr, "[barrier-deps] on (KYTY_BARRIER_DEPS_STATS=1, measure only)\n");
		return;
	}
	if (now - g_start < std::chrono::seconds(5)) return;
	const double f = static_cast<double>(std::max<uint64_t>(g_frames, 1));
	std::vector<std::pair<uint64_t, ShaderCount>> list(g_shaders.begin(), g_shaders.end());
	std::sort(list.begin(), list.end(), [](const auto& a, const auto& b) { return a.second.flushes > b.second.flushes; });
	std::string top;
	for (size_t i = 0; i < list.size() && i < 12; i++) {
		char text[96];
		std::snprintf(text, sizeof(text), " %016llx=%.1f/%.1f", static_cast<unsigned long long>(list[i].first),
		              list[i].second.skippable / f, list[i].second.flushes / f);
		top += text;
	}
	std::fprintf(stderr,
	             "[barrier-deps] %.0f frames: CS_PARTIAL_FLUSH %.1f/f, skippable %.1f/f (%.0f%%), not judged %.1f/f | "
	             "by last shader (skippable/flushes per frame):%s\n",
	             f, g_flushes / f, g_skippable / f, g_flushes ? 100.0 * g_skippable / g_flushes : 0.0,
	             g_unjudged / f, top.c_str());
	g_flushes = g_skippable = g_unjudged = g_frames = 0;
	g_shaders.clear();
	g_start = now;
}

} // namespace Libs::Graphics::BarrierDeps::Detail
