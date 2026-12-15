#ifndef EMULATOR_SRC_GRAPHICS_HOST_GPU_RENDERER_BARRIERSKIPCORE_H_
#define EMULATOR_SRC_GRAPHICS_HOST_GPU_RENDERER_BARRIERSKIPCORE_H_

// KYTY_BARRIER_SKIP, the decision core (no Vulkan, no globals): shared by the renderer
// (barrierSkip.cpp) and the validator (tools/wolverine/barrier_skip_sim.cpp), so the simulated
// code is the shipped code.
//
// One instance per renderer thread (one guest queue's packets, in order). It keeps:
//   pre  = accesses of this thread's dispatches recorded before the latest guest CS_PARTIAL_FLUSH
//          that may not yet be ordered against what comes next (no barrier known between them);
//   post = accesses of this thread's dispatches recorded after it.
// Flush():        pre += post, post = {}; pending = true.
// Judge(D):       with a flush pending, D may pass it only if D is judgeable and
//                 D.reads ∩ pre.writes = D.writes ∩ pre.writes = D.writes ∩ pre.reads = ∅.
//                 Not independent: the layer records the barrier before D (if still held), so
//                 everything before the flush is ordered before D: pre = {}, pending = false.
//                 Either way D joins post (kept until a later flush moves it to pre: safe even
//                 when the barrier was recorded early, before some of post).
// Pre over the cap, or an unjudgeable dispatch: never independent.
// Untagged work (draws, copies, other threads) is not seen here: the layer (barrierSink.cpp)
// records a held flush before it and never holds a flush that follows it (see 'mixed').

#include <algorithm>
#include <cstdint>
#include <vector>

namespace Libs::Graphics::BarrierSkip {

struct Range {
	uint64_t begin = 0, end = 0; // [begin, end)
};

// Sorted, non-overlapping intervals (touching ones merged).
class RangeSet {
public:
	static constexpr size_t Cap = 16384;

	void Clear() {
		m_list.clear();
		m_over = false;
	}
	[[nodiscard]] bool Over() const { return m_over; }
	[[nodiscard]] size_t Size() const { return m_list.size(); }

	void Add(uint64_t b, uint64_t e) {
		if (e <= b) return;
		if (m_over) return;
		auto it = std::lower_bound(m_list.begin(), m_list.end(), b,
		                           [](const Range& r, uint64_t v) { return r.end < v; });
		// it: first interval with end >= b (may touch or overlap).
		auto last = it;
		while (last != m_list.end() && last->begin <= e) {
			b = std::min(b, last->begin);
			e = std::max(e, last->end);
			++last;
		}
		if (it != last) {
			it->begin = b;
			it->end   = e;
			m_list.erase(it + 1, last);
		} else {
			if (m_list.size() >= Cap) {
				m_over = true;
				return;
			}
			m_list.insert(it, Range {b, e});
		}
	}
	void AddAll(const RangeSet& o) {
		if (o.m_over) m_over = true;
		for (const auto& r: o.m_list) Add(r.begin, r.end);
	}
	// True when [b, e) overlaps any interval (or the set overflowed: unknown).
	[[nodiscard]] bool Hits(uint64_t b, uint64_t e) const {
		if (m_over) return true;
		if (e <= b) return false;
		auto it = std::upper_bound(m_list.begin(), m_list.end(), b,
		                           [](uint64_t v, const Range& r) { return v < r.end; });
		// it: first interval with end > b.
		return it != m_list.end() && it->begin < e;
	}

private:
	std::vector<Range> m_list;
	bool               m_over = false;
};

struct Access {
	std::vector<Range> reads, writes;
	bool               judgeable = true;
	void Clear() {
		reads.clear();
		writes.clear();
		judgeable = true;
	}
};

struct Verdict {
	bool     independent = false; // may pass the pending flush of (tag, seq)
	uint64_t seq         = 0;
};

class Core {
public:
	// A guest CS_PARTIAL_FLUSH on this thread. Returns its sequence number.
	uint64_t Flush() {
		m_pre_reads.AddAll(m_post_reads);
		m_pre_writes.AddAll(m_post_writes);
		m_post_reads.Clear();
		m_post_writes.Clear();
		m_pending = true;
		return ++m_seq;
	}
	// Any other guest barrier of this thread: recorded at once (full), it orders everything.
	void FullBarrier() {
		m_pre_reads.Clear();
		m_pre_writes.Clear();
		m_post_reads.Clear();
		m_post_writes.Clear();
		m_pending = false;
	}
	Verdict Judge(const Access& d) {
		Verdict v;
		v.seq = m_seq;
		if (m_pending) {
			bool conflict = !d.judgeable;
			for (size_t i = 0; !conflict && i < d.reads.size(); i++) {
				conflict = m_pre_writes.Hits(d.reads[i].begin, d.reads[i].end);
			}
			for (size_t i = 0; !conflict && i < d.writes.size(); i++) {
				conflict = m_pre_writes.Hits(d.writes[i].begin, d.writes[i].end) ||
				           m_pre_reads.Hits(d.writes[i].begin, d.writes[i].end);
			}
			v.independent = !conflict;
			if (conflict) {
				m_pre_reads.Clear();
				m_pre_writes.Clear();
				m_pending = false;
			}
		}
		if (!d.judgeable) {
			// Its accesses are unknown: nothing after a later flush may pass it.
			m_post_reads.Add(0, UINT64_MAX);
			m_post_writes.Add(0, UINT64_MAX);
		} else {
			for (const auto& r: d.reads) m_post_reads.Add(r.begin, r.end);
			for (const auto& r: d.writes) m_post_writes.Add(r.begin, r.end);
		}
		return v;
	}
	[[nodiscard]] bool Pending() const { return m_pending; }

private:
	RangeSet m_pre_reads, m_pre_writes, m_post_reads, m_post_writes;
	bool     m_pending = false;
	uint64_t m_seq     = 0;
};

// The layer's side, per command buffer (barrierSink.cpp). Pure state machine.
struct LayerState {
	bool     pending      = false; // a skippable guest flush is held
	uint32_t pending_tag  = 0;
	uint64_t pending_seq  = 0;
	uint32_t work_tag     = 0;    // the tag of every action since the last full barrier (0: none)
	bool     mixed        = true; // untagged or other-tag work since the last full barrier

	void Begin() { *this = {}; }
	void Full() {
		work_tag = 0;
		mixed    = false;
	}
	// A skippable guest flush of `tag`: true = hold it, false = record it now (then Full()).
	[[nodiscard]] bool HoldFlush(uint32_t tag, uint64_t seq, bool rendering) {
		if (rendering || mixed || (work_tag != 0 && work_tag != tag) || (pending && pending_tag != tag)) {
			return false;
		}
		pending     = true;
		pending_tag = tag;
		pending_seq = seq;
		return true;
	}
	// The sink's rule for a skippable barrier outside rendering (a guest CS_PARTIAL_FLUSH, or with
	// KYTY_EMU_BARRIER_SKIP the emulator's own barrier around a direct dispatch): held only when nothing
	// but held skippable barriers is pending (`any_pending`: the layer's pending barrier of any kind).
	[[nodiscard]] bool TryHold(bool any_pending, uint32_t tag, uint64_t seq, bool rendering) {
		if (any_pending && !pending) return false;
		return HoldFlush(tag, seq, rendering);
	}
	// An action command; tag 0 = not a judged dispatch of a renderer thread. Returns true when the
	// held flush must be recorded before it (then Full() is applied by the caller's record).
	[[nodiscard]] bool BeforeAction(uint32_t tag, uint64_t seq, bool independent) {
		bool flush = false;
		if (pending) {
			flush = !(tag != 0 && independent && tag == pending_tag && seq == pending_seq);
		}
		return flush;
	}
	void AfterAction(uint32_t tag) {
		if (tag == 0) {
			mixed = true;
		} else if (work_tag == 0) {
			work_tag = tag;
		} else if (work_tag != tag) {
			mixed = true;
		}
	}
};

} // namespace Libs::Graphics::BarrierSkip

#endif // EMULATOR_SRC_GRAPHICS_HOST_GPU_RENDERER_BARRIERSKIPCORE_H_
