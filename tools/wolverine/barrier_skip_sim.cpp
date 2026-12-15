// KYTY_BARRIER_SKIP validator (Wolverine). Build: clang++ -std=c++20 -O2 -I src tools/wolverine/barrier_skip_sim.cpp
// Runs the shipped decision code (src/graphics/host_gpu/renderer/barrierSkipCore.h) and a copy of the
// Vulkan layer's rules (barrierSink.cpp, KYTY_BARRIER_SKIP branches) over:
//   - random command streams with a seed: 1-3 renderer threads (tags) interleaved into the same command
//     buffers, judged dispatches, dispatches the renderer cannot judge (BDA/flat memory, atomics on unknown
//     addresses: the real ranges differ from what the renderer sees), indirect dispatches, draws inside
//     rendering, copies/fills (untagged), timestamps, other guest barriers, emulator barriers, command
//     buffer ends, and aliasing (buffers and images over the same small address space);
//   - "frame" streams shaped like the presentation scene's [barrier-deps] lines (650-720 CS_PARTIAL_FLUSH
//     per frame, ~80% of them between independent work, chains like 1bd19fe3e986f08e / 532d13b88a3072c5).
// Reference: with every guest flush recorded (the current build), X before Y is ordered when any barrier
// lies between them. A violation is a pair with a real RAW/WAR/WAW on the real ranges that the current
// build orders and the new stream does not (no barrier recorded between them).
// "before" = the naive rule the stats line measures (skip when the declared ranges do not overlap, no
// layer guards); "after" = the shipped rules.

#include "graphics/host_gpu/renderer/barrierSkipCore.h"

#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <random>
#include <vector>

using namespace Libs::Graphics::BarrierSkip;

namespace {

// RtAs: trace rays, acceleration-structure builds/copies, buffer markers, events, render passes, multi
// draws (hooked by the sink since the review; `unhooked_rt` plays the old layer that let them pass).
// Native: FidelityFX/NGX recording through their own pointers, announced with NoteUnhookedCommands.
enum class Op { Dispatch, IndirectDispatch, Draw, Copy, Timestamp, GuestCsFlush, GuestFull, EmuBarrier, EndCmd, RtAs, Native };

struct Cmd {
	Op                 op     = Op::Dispatch;
	int                thread = 0; // renderer thread of a guest command
	std::vector<Range> real_r, real_w;  // what the GPU really touches
	bool               judgeable = true; // what the renderer can see (declared == real when judgeable)
};

struct Event { // the recorded stream
	bool     barrier = false;
	int      cmd     = -1; // index into the command list for work
};

struct Result {
	uint64_t pairs_checked = 0, violations = 0, flushes = 0, flushes_recorded = 0;
};

// Per-cell access lists for the check (address space split into cells of 1).
struct Checker {
	uint64_t cells;
	std::vector<std::vector<int>> writes, reads; // positions in the work order
	explicit Checker(uint64_t n): cells(n), writes(n), reads(n) {}
};

Range RandRange(std::mt19937_64& rng, uint64_t space) {
	const uint64_t b = rng() % space;
	const uint64_t len = 1 + rng() % std::max<uint64_t>(1, space / 8);
	return {b, std::min(space, b + len)};
}

struct Policy {
	bool naive       = false;
	bool unhooked_rt = false; // the layer before the review: RtAs commands not hooked
};

// Plays the stream through the renderer cores + layer; returns recorded events.
std::vector<Event> Record(const std::vector<Cmd>& cmds, int threads, Policy p, Result& res) {
	std::vector<Core>  cores(threads);
	std::vector<uint64_t> seqs(threads, 0);
	LayerState         layer;
	layer.Begin();
	bool               rendering = false;
	bool               pending   = false; // layer.pending mirror for the barrier
	std::vector<Event> out;
	auto record_barrier = [&] {
		out.push_back({true, -1});
		layer.pending = false;
		pending       = false;
		layer.Full();
	};
	auto flush_pending = [&] {
		if (pending) {
			res.flushes_recorded++;
			record_barrier();
		}
	};
	auto end_rendering = [&] {
		if (rendering) {
			rendering = false;
			flush_pending();
		}
	};
	// naive: per thread, the declared accesses since the last flush (the stats' A/B segments)
	std::vector<Access> naive_pre(threads), naive_post(threads);
	std::vector<bool>   naive_pending(threads, false);
	for (int i = 0; i < static_cast<int>(cmds.size()); i++) {
		const auto& c = cmds[i];
		switch (c.op) {
			case Op::GuestCsFlush: {
				res.flushes++;
				end_rendering();
				if (p.naive) {
					// The stats' rule: decide now from what follows until the next flush of the thread is
					// unknown; we emulate the optimistic version: hold and drop when the next dispatch of the
					// same thread does not overlap the declared ranges (no tags, no untagged guards).
					auto& pre = naive_pre[c.thread];
					for (auto& r: naive_post[c.thread].reads) pre.reads.push_back(r);
					for (auto& r: naive_post[c.thread].writes) pre.writes.push_back(r);
					naive_post[c.thread].Clear();
					naive_pending[c.thread] = true;
					pending = true;
					break;
				}
				const uint64_t seq = cores[c.thread].Flush();
				const uint32_t tag = static_cast<uint32_t>(c.thread + 1);
				const bool was = pending && layer.pending;
				if ((!pending || layer.pending) && layer.HoldFlush(tag, seq, rendering)) {
					(void)was;
					pending = true;
				} else {
					flush_pending();
					res.flushes_recorded++;
					record_barrier();
				}
				break;
			}
			case Op::GuestFull:
				end_rendering();
				if (!p.naive) cores[c.thread].FullBarrier();
				else {
					naive_pre[c.thread].Clear();
					naive_post[c.thread].Clear();
					naive_pending[c.thread] = false;
				}
				flush_pending();
				record_barrier();
				break;
			case Op::EmuBarrier:
				flush_pending();
				record_barrier();
				break;
			case Op::EndCmd:
				end_rendering();
				flush_pending();
				layer.Begin(); // new command buffer
				break;
			case Op::Timestamp: break; // no memory, no event
			case Op::Draw:
				if (!rendering) {
					flush_pending(); // BeginRendering
					rendering = true;
				}
				if (!p.naive) {
					if (pending && layer.pending && !rendering) {
					}
					layer.AfterAction(0);
				} else {
					flush_pending();
				}
				out.push_back({false, i});
				break;
			case Op::RtAs:
				end_rendering();
				if (!p.naive && !p.unhooked_rt) {
					flush_pending(); // Hook<70..102>, OutsideWork
					layer.AfterAction(0);
				}
				out.push_back({false, i});
				break;
			case Op::Native:
				end_rendering();
				if (!p.naive) {
					// BarrierSinkNoteUnhooked before and after the native work
					flush_pending();
					layer.mixed = true;
				}
				out.push_back({false, i});
				if (!p.naive) layer.mixed = true;
				break;
			case Op::Copy:
			case Op::IndirectDispatch:
				end_rendering();
				if (p.naive) {
					// naive: untagged work does not look at held flushes
				} else {
					flush_pending();
					layer.AfterAction(0);
				}
				out.push_back({false, i});
				break;
			case Op::Dispatch: {
				end_rendering();
				if (p.naive) {
					auto& pre = naive_pre[c.thread];
					bool  conflict = false;
					auto  hit = [](const std::vector<Range>& a, const Range& r) {
						for (auto& x: a)
							if (x.begin < r.end && r.begin < x.end) return true;
						return false;
					};
					// the renderer sees the real ranges only when judgeable; otherwise nothing
					if (c.judgeable) {
						for (auto& r: c.real_r) conflict = conflict || hit(pre.writes, r);
						for (auto& r: c.real_w) conflict = conflict || hit(pre.writes, r) || hit(pre.reads, r);
					}
					if (naive_pending[c.thread] && conflict) {
						flush_pending();
						pre.Clear();
						naive_pending[c.thread] = false;
					}
					if (c.judgeable) {
						for (auto& r: c.real_r) naive_post[c.thread].reads.push_back(r);
						for (auto& r: c.real_w) naive_post[c.thread].writes.push_back(r);
					}
					out.push_back({false, i});
					break;
				}
				Access a;
				a.judgeable = c.judgeable;
				if (c.judgeable) {
					a.reads  = c.real_r;
					a.writes = c.real_w;
				}
				const Verdict  v   = cores[c.thread].Judge(a);
				const uint32_t tag = static_cast<uint32_t>(c.thread + 1);
				if (pending && layer.pending) {
					if (layer.BeforeAction(tag, v.seq, v.independent)) flush_pending();
				}
				layer.AfterAction(tag);
				out.push_back({false, i});
				break;
			}
		}
	}
	flush_pending();
	return out;
}

// The current build: every guest flush and barrier recorded at its place.
std::vector<Event> Reference(const std::vector<Cmd>& cmds) {
	std::vector<Event> out;
	for (int i = 0; i < static_cast<int>(cmds.size()); i++) {
		switch (cmds[i].op) {
			case Op::GuestCsFlush:
			case Op::GuestFull:
			case Op::EmuBarrier: out.push_back({true, -1}); break;
			case Op::Timestamp:
			case Op::EndCmd: break;
			default: out.push_back({false, i}); break;
		}
	}
	return out;
}

// Violations: real conflicting pairs ordered in `ref` and not in `got`.
uint64_t Check(const std::vector<Cmd>& cmds, const std::vector<Event>& ref, const std::vector<Event>& got,
               uint64_t space, uint64_t& pairs) {
	// barrier count before each work item, in both streams
	const size_t       n = cmds.size();
	std::vector<int>   ref_b(n, -1), got_b(n, -1);
	int                b = 0;
	for (auto& e: ref) {
		if (e.barrier) b++;
		else ref_b[e.cmd] = b;
	}
	b = 0;
	std::vector<int> order; // work order of the recorded stream (same as command order)
	for (auto& e: got) {
		if (e.barrier) b++;
		else {
			got_b[e.cmd] = b;
			order.push_back(e.cmd);
		}
	}
	// per cell: latest positions (command index) of writes and reads, as lists
	std::vector<std::vector<int>> w(space), r(space);
	uint64_t                      viol = 0;
	for (int y: order) {
		const auto& c = cmds[y];
		auto        check_list = [&](const std::vector<int>& list) {
			// latest X with ref_b[X] < ref_b[y] (ordered in the reference)
			for (auto it = list.rbegin(); it != list.rend(); ++it) {
				const int x = *it;
				if (ref_b[x] < ref_b[y]) {
					pairs++;
					if (got_b[x] == got_b[y]) viol++;
					return;
				}
			}
		};
		for (auto& rr: c.real_r)
			for (uint64_t a = rr.begin; a < rr.end; a++) check_list(w[a]);
		for (auto& ww: c.real_w)
			for (uint64_t a = ww.begin; a < ww.end; a++) {
				check_list(w[a]);
				check_list(r[a]);
			}
		for (auto& rr: c.real_r)
			for (uint64_t a = rr.begin; a < rr.end; a++) r[a].push_back(y);
		for (auto& ww: c.real_w)
			for (uint64_t a = ww.begin; a < ww.end; a++) w[a].push_back(y);
	}
	return viol;
}

std::vector<Cmd> RandomStream(std::mt19937_64& rng, int threads, int length, uint64_t space) {
	std::vector<Cmd> cmds;
	for (int i = 0; i < length; i++) {
		Cmd      c;
		c.thread       = static_cast<int>(rng() % threads);
		const auto k   = rng() % 100;
		c.op = k < 41 ? Op::Dispatch
		       : k < 44 ? Op::RtAs
		       : k < 45 ? Op::Native
		       : k < 50 ? Op::IndirectDispatch
		       : k < 58 ? Op::Draw
		       : k < 64 ? Op::Copy
		       : k < 67 ? Op::Timestamp
		       : k < 90 ? Op::GuestCsFlush
		       : k < 93 ? Op::GuestFull
		       : k < 97 ? Op::EmuBarrier
		                : Op::EndCmd;
		if (c.op == Op::Dispatch || c.op == Op::IndirectDispatch || c.op == Op::Draw || c.op == Op::Copy ||
		    c.op == Op::RtAs || c.op == Op::Native) {
			const int nr = static_cast<int>(rng() % 3), nw = static_cast<int>(rng() % 3);
			for (int j = 0; j < nr; j++) c.real_r.push_back(RandRange(rng, space));
			for (int j = 0; j < nw; j++) c.real_w.push_back(RandRange(rng, space));
			if (rng() % 8 == 0 && !c.real_w.empty()) c.real_r.push_back(c.real_w[0]); // atomic: read+write
			if (c.op == Op::Dispatch) c.judgeable = rng() % 10 != 0; // BDA / flat memory / bindless
		}
		cmds.push_back(std::move(c));
	}
	return cmds;
}

// One presentation frame: chains of dependent dispatches separated by flushes, ~80% of the flushes
// between independent work, some draws/copies, async-compute thread 2 interleaved.
std::vector<Cmd> FrameStream(std::mt19937_64& rng, int flushes) {
	std::vector<Cmd> cmds;
	uint64_t         next = 0;
	auto alloc = [&](uint64_t size) {
		const Range r {next, next + size};
		next += size + (rng() % 4);
		return r;
	};
	std::vector<Range> recent;
	for (int f = 0; f < flushes; f++) {
		const int th = rng() % 10 == 0 ? 1 : 0;
		const int nd = 1 + static_cast<int>(rng() % 3);
		for (int d = 0; d < nd; d++) {
			Cmd c;
			c.op     = Op::Dispatch;
			c.thread = th;
			// 19% of the dispatches read what the previous segment wrote (a real dependency)
			if (!recent.empty() && rng() % 100 < 19) c.real_r.push_back(recent[rng() % recent.size()]);
			c.real_r.push_back(alloc(64)); // constants / own inputs
			c.real_w.push_back(alloc(256));
			c.judgeable = rng() % 50 != 0;
			recent.push_back(c.real_w[0]);
			if (recent.size() > 8) recent.erase(recent.begin());
			cmds.push_back(c);
			if (rng() % 3 == 0) cmds.push_back({Op::Timestamp});
		}
		if (rng() % 30 == 0 && !recent.empty()) {
			// skinning wrote X, flush, then BuildAS / TraceRays reads X (the reviewer's case)
			Cmd c;
			c.op = Op::RtAs;
			c.real_r.push_back(recent.back());
			c.real_w.push_back(alloc(128));
			cmds.push_back(c);
		}
		if (rng() % 80 == 0) {
			Cmd c;
			c.op = Op::Native;
			c.real_r.push_back(recent.empty() ? alloc(16) : recent.back());
			c.real_w.push_back(alloc(64));
			cmds.push_back(c);
		}
		if (rng() % 40 == 0) {
			Cmd c;
			c.op = Op::Copy;
			c.real_r.push_back(recent.empty() ? alloc(16) : recent.back());
			c.real_w.push_back(alloc(64));
			cmds.push_back(c);
		}
		if (rng() % 60 == 0) {
			Cmd c;
			c.op = Op::Draw;
			c.real_r.push_back(recent.empty() ? alloc(16) : recent.front());
			c.real_w.push_back(alloc(512));
			cmds.push_back(c);
		}
		Cmd fl;
		fl.op     = Op::GuestCsFlush;
		fl.thread = th;
		cmds.push_back(fl);
		if (rng() % 150 == 0) cmds.push_back({Op::EndCmd});
	}
	(void)next;
	return cmds;
}

uint64_t SpaceOf(const std::vector<Cmd>& cmds) {
	uint64_t m = 1;
	for (auto& c: cmds) {
		for (auto& r: c.real_r) m = std::max(m, r.end);
		for (auto& r: c.real_w) m = std::max(m, r.end);
	}
	return m;
}

} // namespace

int main(int argc, char** argv) {
	const uint64_t seed    = argc > 1 ? std::strtoull(argv[1], nullptr, 0) : 20261215;
	const uint64_t streams = argc > 2 ? std::strtoull(argv[2], nullptr, 0) : 2000000;
	const uint64_t frames  = argc > 3 ? std::strtoull(argv[3], nullptr, 0) : 2000;
	std::mt19937_64 rng(seed);

	// Unit checks of the interval set.
	{
		RangeSet s;
		s.Add(10, 20);
		s.Add(30, 40);
		s.Add(20, 30);
		if (s.Size() != 1 || !s.Hits(39, 41) || s.Hits(40, 50) || s.Hits(0, 10)) {
			std::printf("RangeSet FAIL\n");
			return 1;
		}
		std::mt19937_64 r2(seed ^ 0x55);
		for (int t = 0; t < 200000; t++) {
			RangeSet            set;
			std::vector<Range>  plain;
			for (int i = 0; i < 12; i++) {
				const Range r = RandRange(r2, 256);
				set.Add(r.begin, r.end);
				plain.push_back(r);
			}
			const Range q = RandRange(r2, 256);
			bool        expect = false;
			for (auto& x: plain) expect = expect || (x.begin < q.end && q.begin < x.end);
			if (expect != set.Hits(q.begin, q.end)) {
				std::printf("RangeSet mismatch at %d\n", t);
				return 1;
			}
		}
	}

	Result naive_res, res, old_res;
	uint64_t old_viol = 0, old_pairs = 0;
	uint64_t naive_viol = 0, viol = 0, pairs = 0, naive_pairs = 0, cmds_total = 0;
	for (uint64_t s = 0; s < streams; s++) {
		const int  threads = 1 + static_cast<int>(rng() % 3);
		const int  length  = 8 + static_cast<int>(rng() % 56);
		const auto space   = 16 + rng() % 48;
		const auto cmds    = RandomStream(rng, threads, length, space);
		cmds_total += cmds.size();
		const auto ref = Reference(cmds);
		viol += Check(cmds, ref, Record(cmds, threads, {false}, res), space, pairs);
		naive_viol += Check(cmds, ref, Record(cmds, threads, {true}, naive_res), space, naive_pairs);
		Policy old;
		old.unhooked_rt = true;
		old_viol += Check(cmds, ref, Record(cmds, threads, old, old_res), space, old_pairs);
	}
	std::printf("random: seed %llu, %llu streams, %llu commands, %llu ordered conflicting pairs checked\n",
	            (unsigned long long)seed, (unsigned long long)streams, (unsigned long long)cmds_total,
	            (unsigned long long)pairs);
	std::printf("  naive (declared ranges only): %llu violations; flushes recorded %.1f%%\n",
	            (unsigned long long)naive_viol, 100.0 * naive_res.flushes_recorded / std::max<uint64_t>(1, naive_res.flushes));
	std::printf("  layer before the review (RT/AS/markers/events/render passes unhooked): %llu violations\n",
	            (unsigned long long)old_viol);
	std::printf("  shipped rules:                %llu violations; flushes recorded %.1f%%\n", (unsigned long long)viol,
	            100.0 * res.flushes_recorded / std::max<uint64_t>(1, res.flushes));

	Result fres, fnaive;
	uint64_t fviol = 0, fnviol = 0, fpairs = 0, fnp = 0;
	for (uint64_t f = 0; f < frames; f++) {
		const int  flushes = 650 + static_cast<int>(rng() % 71);
		const auto cmds    = FrameStream(rng, flushes);
		const auto space   = SpaceOf(cmds);
		const auto ref     = Reference(cmds);
		fviol += Check(cmds, ref, Record(cmds, 2, {false}, fres), space, fpairs);
		fnviol += Check(cmds, ref, Record(cmds, 2, {true}, fnaive), space, fnp);
	}
	std::printf("frames: %llu frames of 650-720 CS flushes, %llu ordered conflicting pairs\n", (unsigned long long)frames,
	            (unsigned long long)fpairs);
	std::printf("  naive: %llu violations; shipped: %llu violations; flushes recorded %.1f/f of %.1f/f (%.0f%% removed)\n",
	            (unsigned long long)fnviol, (unsigned long long)fviol, double(fres.flushes_recorded) / frames,
	            double(fres.flushes) / frames, 100.0 - 100.0 * fres.flushes_recorded / std::max<uint64_t>(1, fres.flushes));
	return (viol == 0 && fviol == 0) ? 0 : 2;
}
