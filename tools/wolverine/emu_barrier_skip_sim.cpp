// KYTY_EMU_BARRIER_SKIP validator (Wolverine).
// Build: clang++ -std=c++20 -O2 -I src tools/wolverine/emu_barrier_skip_sim.cpp -o /tmp/emu_sim
// Run:   /tmp/emu_sim <seed> <random streams> <frames>
//
// Runs the shipped decision code (barrierSkipCore.h: Core, RangeSet, LayerState with TryHold /
// BeforeAction / AfterAction / Full) and, line for line, the rest of the decisions:
//   renderer (renderCompute.cpp, DispatchDirectRecord): pre barrier only for a dispatch with storage
//     writes; emu_barriers = EmuEnabled && !hudless && !ray_tracing -> NoteEmuBarrier (Core::Flush) +
//     emuDispatchBarrier, else the plain ShaderWriteHazardBarrier / ShaderAccessBarrier; JudgeDispatch
//     right before the dispatch; indirect and ray-tracing dispatches keep their plain barriers;
//   layer (barrierSink.cpp): PipelineBarrier2 (guest / emulator tagged full barrier: TryHold, else record
//     pending + record + NoteFull), HookBarrier (v1: record pending, record, NoteFull only when full),
//     Hook<>::Call (timestamps pass, judged dispatches may pass, anything else records the pending one),
//     Begin/EndRendering, EndCommandBuffer, BarrierSinkNoteUnhooked (FidelityFX / NGX).
// Reference = the base build: every guest and emulator barrier recorded where it is requested.
// Violation = a pair X before Y with a real RAW/WAR/WAW on the real ranges (what the GPU touches,
// which for BDA / flat SRT / bindless / alias / indirect is not what the renderer can declare) that the
// reference orders and the tested stream does not.

#include "graphics/host_gpu/renderer/barrierSkipCore.h"

#include <algorithm>
#include <cstdio>
#include <cstdlib>
#include <random>
#include <vector>

using namespace Libs::Graphics::BarrierSkip;

namespace {

struct SimMark {
	uint32_t tag = 0;
	uint64_t seq = 0;
	bool independent = false;
};

enum class Op {
	Dispatch,         // direct dispatch (judged when judgeable)
	HudlessDispatch,  // direct dispatch while frame generation's HUD-less pass is wanted (not judged)
	RtDispatch,       // direct dispatch with a ray-tracing pipeline (plain barriers, trace rays)
	IndirectDispatch, // DispatchIndirectRecord (plain barriers, convert barrier)
	Draw,             // inside rendering
	Copy,             // emulator upload / copy / fill / clear (untagged, outside rendering)
	Timestamp,
	GuestCsFlush,
	GuestFull,
	EmuOther,         // other emulator barriers (v1, not full): image layout, buffer cache, ...
	AsBuild,          // BuildAS / CopyAS / markers / events (hooked, untagged)
	Native,           // FidelityFX / NGX through their own pointers (unhooked, announced)
	EndCmd
};

struct Cmd {
	Op                 op     = Op::Dispatch;
	int                thread = 0;
	std::vector<Range> real_r, real_w; // what the GPU touches
	std::vector<Range> decl_r, decl_w; // what the renderer declares (== real when judgeable)
	bool               judgeable = true;
	bool               writes    = false; // has_storage_writes (the pre barrier)
};

struct Event {
	bool barrier = false;
	int  cmd     = -1;
};

enum class Mode { Base, SkipOnly, Emu, NaiveEmu };

struct Stats {
	uint64_t barriers = 0, dispatch_barriers_requested = 0, dispatch_barriers_recorded = 0;
};

// The layer for one command buffer (barrierSink.cpp CommandState, KYTY_BARRIER_SINK off).
struct Layer {
	bool               rendering = false;
	bool               pending   = false;
	LayerState         skip;
	std::vector<Event>* out = nullptr;
	Stats*             st  = nullptr;
	bool               pending_has_dispatch = false; // statistics only

	void Begin() {
		rendering = false;
		pending   = false;
		skip      = {}; // HookBeginCommand: s = {}
		pending_has_dispatch = false;
	}
	void NoteFull() { skip.Full(); }
	void Emit(bool dispatch_barrier) {
		out->push_back({true, -1});
		st->barriers++;
		if (dispatch_barrier) st->dispatch_barriers_recorded++;
	}
	void RecordPending() {
		Emit(pending_has_dispatch);
		pending              = false;
		skip.pending         = false;
		pending_has_dispatch = false;
		NoteFull();
	}
	void Flush() { // Flush(): inside rendering Restart (end, record, begin): same order
		if (pending) RecordPending();
	}
	// PipelineBarrier2 with a full memory barrier: guest (tag may be 0) or emulator (tag != 0).
	void TaggedFull(uint32_t tag, uint64_t seq, bool dispatch_barrier) {
		if (tag != 0 && !rendering) {
			if (skip.TryHold(pending, tag, seq, false)) {
				pending = true;
				pending_has_dispatch |= dispatch_barrier;
				return;
			}
		}
		if (rendering) { // guest barrier inside rendering: merged and restarted (recorded)
			pending_has_dispatch |= dispatch_barrier;
			pending = true;
			RecordPending();
			return;
		}
		if (pending) RecordPending();
		Emit(dispatch_barrier);
		NoteFull();
	}
	// HookBarrier (v1); `full` per IsFull1.
	void V1(bool full, bool dispatch_barrier) {
		Flush();
		Emit(dispatch_barrier);
		if (!rendering && full) NoteFull();
	}
	// Hook<>::Call for an action command (outside rendering unless a draw).
	void Action(int cmd, uint32_t tag, uint64_t seq, bool independent, bool no_memory) {
		if (pending && skip.pending && !rendering) {
			if (no_memory) return;
			if (!skip.BeforeAction(tag, seq, independent)) {
				skip.AfterAction(tag);
				out->push_back({false, cmd});
				return;
			}
		}
		if (pending) Flush();
		if (!no_memory) skip.AfterAction(tag);
		if (!no_memory) out->push_back({false, cmd});
	}
	void BeginRendering() {
		if (pending) RecordPending();
		rendering = true;
	}
	void EndRendering() {
		if (!rendering) return;
		rendering = false;
		if (pending) RecordPending();
	}
	void Unhooked() { // BarrierSinkNoteUnhooked
		if (pending && skip.pending && !rendering) RecordPending();
		skip.mixed = true;
	}
	void End() {
		if (pending) {
			rendering = false;
			RecordPending();
		}
	}
};

bool Overlap(const std::vector<Range>& a, const std::vector<Range>& b) {
	for (auto& x: a)
		for (auto& y: b)
			if (x.begin < y.end && y.begin < x.end) return true;
	return false;
}

std::vector<Event> Record(const std::vector<Cmd>& cmds, int threads, Mode mode, Stats& st) {
	std::vector<Event> out;
	std::vector<Core>  cores(threads);
	Layer              L;
	L.out = &out;
	L.st  = &st;
	L.Begin();
	const bool skip_on = mode == Mode::SkipOnly || mode == Mode::Emu; // BarrierSkip::Enabled()
	const bool emu_on  = mode == Mode::Emu;                            // BarrierSkip::EmuEnabled()
	// naive: drop an emulator barrier / guest flush when the next direct dispatch's declared ranges do
	// not overlap the previous direct dispatch's declared ranges (no tags, no guards, no history).
	const Cmd* naive_prev = nullptr;
	bool       naive_held = false;
	auto naive_next_dispatch = [&](int i) -> const Cmd* {
		for (int j = i; j < static_cast<int>(cmds.size()); j++)
			if (cmds[j].op == Op::Dispatch) return &cmds[j];
		return nullptr;
	};
	auto naive_barrier = [&](int i, bool dispatch_barrier) {
		st.dispatch_barriers_requested += dispatch_barrier;
		const Cmd* n = naive_next_dispatch(i + (cmds[i].op == Op::Dispatch ? 1 : 0));
		if (naive_prev != nullptr && n != nullptr && !Overlap(naive_prev->decl_w, n->decl_r) &&
		    !Overlap(naive_prev->decl_w, n->decl_w) && !Overlap(naive_prev->decl_r, n->decl_w)) {
			naive_held = true;
			return;
		}
		out.push_back({true, -1});
		st.barriers++;
		st.dispatch_barriers_recorded += dispatch_barrier;
		naive_held = false;
	};
	for (int i = 0; i < static_cast<int>(cmds.size()); i++) {
		const auto&    c   = cmds[i];
		const uint32_t tag = static_cast<uint32_t>(c.thread + 1);
		if (mode == Mode::NaiveEmu) {
			switch (c.op) {
				case Op::Dispatch:
					if (c.writes) naive_barrier(i, true);
					out.push_back({false, i});
					naive_prev = &c;
					naive_barrier(i, true);
					break;
				case Op::GuestCsFlush: naive_barrier(i, false); break;
				case Op::Timestamp:
				case Op::EndCmd: break;
				default:
					if (c.op == Op::GuestFull || c.op == Op::EmuOther) {
						out.push_back({true, -1});
						st.barriers++;
					} else {
						out.push_back({false, i});
					}
					break;
			}
			continue;
		}
		if (c.op != Op::Draw && c.op != Op::Timestamp && c.op != Op::GuestCsFlush && c.op != Op::GuestFull &&
		    c.op != Op::EndCmd)
			L.EndRendering();
		switch (c.op) {
			case Op::Dispatch:
			case Op::HudlessDispatch:
			case Op::RtDispatch: {
				const bool hudless      = c.op == Op::HudlessDispatch;
				const bool rt           = c.op == Op::RtDispatch;
				const bool emu_barriers = emu_on && !hudless && !rt;
				if (c.writes) {
					st.dispatch_barriers_requested++;
					if (emu_barriers) {
						const uint64_t seq = cores[c.thread].Flush();
						L.TaggedFull(tag, seq, true);
					} else {
						L.V1(false, true); // ShaderWriteHazardBarrier: ALL -> COMPUTE
					}
				}
				if (rt) {
					L.V1(false, false); // rt barrier before
					L.Action(i, 0, 0, false, false); // traceRays (Hook<92>)
					L.V1(false, false); // rt barrier after
				} else {
					SimMark m;
					if (skip_on && !hudless) {
						Access a;
						a.judgeable = c.judgeable;
						a.reads     = c.decl_r;
						a.writes    = c.decl_w;
						const Verdict v = cores[c.thread].Judge(a);
						m               = {tag, v.seq, v.independent};
					}
					L.Action(i, m.tag, m.seq, m.independent, false);
				}
				st.dispatch_barriers_requested++;
				if (emu_barriers) {
					const uint64_t seq = cores[c.thread].Flush();
					L.TaggedFull(tag, seq, true);
				} else {
					L.V1(false, true); // ShaderAccessBarrier: COMPUTE -> ALL
				}
				break;
			}
			case Op::IndirectDispatch:
				if (c.writes) {
					st.dispatch_barriers_requested++;
					L.V1(false, true);
				}
				L.V1(false, false); // convert barrier
				L.Action(i, 0, 0, false, false);
				st.dispatch_barriers_requested++;
				L.V1(false, true);
				break;
			case Op::Draw:
				if (!L.rendering) L.BeginRendering();
				L.Action(i, 0, 0, false, false);
				break;
			case Op::Copy:
			case Op::AsBuild: L.Action(i, 0, 0, false, false); break;
			case Op::Timestamp: L.Action(i, 0, 0, false, true); break;
			case Op::GuestCsFlush: {
				SimMark m;
				if (skip_on) {
					m.tag = tag;
					m.seq = cores[c.thread].Flush();
				}
				L.TaggedFull(m.tag, m.seq, false);
				break;
			}
			case Op::GuestFull:
				if (skip_on) cores[c.thread].FullBarrier();
				L.TaggedFull(0, 0, false);
				break;
			case Op::EmuOther: L.V1(false, false); break;
			case Op::Native:
				L.Unhooked();
				out.push_back({false, i});
				break;
			case Op::EndCmd:
				L.End();
				L.Begin();
				break;
		}
	}
	L.End();
	return out;
}

// The base build: every barrier recorded where it is requested.
std::vector<Event> Reference(const std::vector<Cmd>& cmds) {
	std::vector<Event> out;
	for (int i = 0; i < static_cast<int>(cmds.size()); i++) {
		const auto& c = cmds[i];
		switch (c.op) {
			case Op::Dispatch:
			case Op::HudlessDispatch:
			case Op::RtDispatch:
			case Op::IndirectDispatch:
				if (c.writes) out.push_back({true, -1});
				out.push_back({false, i});
				out.push_back({true, -1});
				break;
			case Op::GuestCsFlush:
			case Op::GuestFull:
			case Op::EmuOther: out.push_back({true, -1}); break;
			case Op::Timestamp:
			case Op::EndCmd: break;
			default: out.push_back({false, i}); break;
		}
	}
	return out;
}

uint64_t Check(const std::vector<Cmd>& cmds, const std::vector<Event>& ref, const std::vector<Event>& got,
               uint64_t space, uint64_t& pairs) {
	const size_t     n = cmds.size();
	std::vector<int> ref_b(n, -1), got_b(n, -1), order;
	int              b = 0;
	for (auto& e: ref) {
		if (e.barrier) b++;
		else ref_b[e.cmd] = b;
	}
	b = 0;
	for (auto& e: got) {
		if (e.barrier) b++;
		else {
			got_b[e.cmd] = b;
			order.push_back(e.cmd);
		}
	}
	std::vector<std::vector<int>> w(space), r(space);
	uint64_t                      viol = 0;
	for (int y: order) {
		const auto& c          = cmds[y];
		auto        check_list = [&](const std::vector<int>& list) {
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

Range RandRange(std::mt19937_64& rng, uint64_t space) {
	const uint64_t b   = rng() % space;
	const uint64_t len = 1 + rng() % std::max<uint64_t>(1, space / 8);
	return {b, std::min(space, b + len)};
}

// Fills declared ranges: judgeable = real; otherwise what the renderer would see (a part, or nothing:
// BDA / flat SRT / bindless / image alias / table / indirect resources / GDS / LDS).
void Declare(std::mt19937_64& rng, Cmd& c) {
	if (c.judgeable) {
		c.decl_r = c.real_r;
		c.decl_w = c.real_w;
	} else {
		for (auto& x: c.real_r)
			if (rng() % 2) c.decl_r.push_back(x);
		if (rng() % 3 == 0) c.real_w.push_back({c.real_w.empty() ? 0 : c.real_w[0].begin, (c.real_w.empty() ? 0 : c.real_w[0].begin) + 1});
	}
	c.writes = !c.decl_w.empty() || (!c.judgeable && rng() % 2 == 0);
}

std::vector<Cmd> RandomStream(std::mt19937_64& rng, int threads, int length, uint64_t space) {
	std::vector<Cmd> cmds;
	for (int i = 0; i < length; i++) {
		Cmd c;
		c.thread     = static_cast<int>(rng() % threads);
		const auto k = rng() % 100;
		c.op = k < 44 ? Op::Dispatch
		       : k < 46 ? Op::HudlessDispatch
		       : k < 48 ? Op::RtDispatch
		       : k < 52 ? Op::IndirectDispatch
		       : k < 59 ? Op::Draw
		       : k < 66 ? Op::Copy
		       : k < 68 ? Op::AsBuild
		       : k < 69 ? Op::Native
		       : k < 72 ? Op::Timestamp
		       : k < 90 ? Op::GuestCsFlush
		       : k < 92 ? Op::GuestFull
		       : k < 96 ? Op::EmuOther
		                : Op::EndCmd;
		const bool work = c.op != Op::Timestamp && c.op != Op::GuestCsFlush && c.op != Op::GuestFull &&
		                  c.op != Op::EmuOther && c.op != Op::EndCmd;
		if (work) {
			const int nr = static_cast<int>(rng() % 3), nw = static_cast<int>(rng() % 3);
			for (int j = 0; j < nr; j++) c.real_r.push_back(RandRange(rng, space));
			for (int j = 0; j < nw; j++) c.real_w.push_back(RandRange(rng, space));
			if (rng() % 8 == 0 && !c.real_w.empty()) c.real_r.push_back(c.real_w[0]); // atomics
			c.judgeable = c.op == Op::Dispatch ? rng() % 8 != 0 : false;
			if (c.op == Op::Dispatch) Declare(rng, c);
			else c.writes = !c.real_w.empty() || rng() % 2;
		}
		cmds.push_back(std::move(c));
	}
	return cmds;
}

// One presentation-like frame: ~1000 direct dispatches (two renderer threads: graphics queue and async
// compute), ~700 guest CS flushes between them, chains (19% RAW on the previous outputs, some WAW
// accumulations with atomics), uploads before dispatches (the buffer cache / flat SRT copies), image and
// buffer views of the same memory (alias), unjudgeable dispatches (BDA, flat SRT, bindless), indirect
// dispatches reading arguments a dispatch wrote, render passes with draws reading compute results,
// clears, RT dispatches, BuildAS, FidelityFX/NGX, other emulator barriers and command buffer ends.
std::vector<Cmd> FrameStream(std::mt19937_64& rng, int dispatches) {
	std::vector<Cmd>   cmds;
	uint64_t           next = 0;
	std::vector<Range> recent, inputs;
	auto alloc = [&](uint64_t size) {
		const Range r {next, next + size};
		next += size + (rng() % 3);
		return r;
	};
	for (int i = 0; i < 64; i++) inputs.push_back(alloc(4));
	auto recent_pick = [&]() { return recent.empty() ? alloc(4) : recent[rng() % recent.size()]; };
	for (int d = 0; d < dispatches; d++) {
		const int th = rng() % 8 == 0 ? 1 : 0;
		const auto k = rng() % 1000;
		if (k < 30) { // upload: a copy into an input a dispatch reads (WAR with earlier readers)
			Cmd c;
			c.op = Op::Copy;
			c.real_w.push_back(inputs[rng() % inputs.size()]);
			cmds.push_back(c);
		} else if (k < 40) { // clear / fill of a recent output
			Cmd c;
			c.op = Op::Copy;
			c.real_w.push_back(recent_pick());
			cmds.push_back(c);
		} else if (k < 55) { // render pass: draws read compute results, write targets
			const int n = 1 + static_cast<int>(rng() % 6);
			for (int j = 0; j < n; j++) {
				Cmd c;
				c.op = Op::Draw;
				c.real_r.push_back(recent_pick());
				c.real_w.push_back(alloc(8));
				recent.push_back(c.real_w[0]);
				cmds.push_back(c);
			}
		} else if (k < 60) {
			Cmd c;
			c.op = Op::IndirectDispatch;
			c.real_r.push_back(recent_pick()); // arguments a dispatch wrote
			c.real_w.push_back(alloc(8));
			c.writes = true;
			cmds.push_back(c);
		} else if (k < 64) {
			Cmd c;
			c.op = rng() % 2 ? Op::RtDispatch : Op::AsBuild;
			c.real_r.push_back(recent_pick());
			c.real_w.push_back(alloc(8));
			c.writes = true;
			cmds.push_back(c);
		} else if (k < 66) {
			Cmd c;
			c.op = Op::Native;
			c.real_r.push_back(recent_pick());
			c.real_w.push_back(alloc(8));
			cmds.push_back(c);
		} else if (k < 72) {
			cmds.push_back({Op::EmuOther});
		} else if (k < 74) {
			Cmd c;
			c.op = Op::HudlessDispatch;
			c.real_r.push_back(recent_pick());
			c.real_w.push_back(alloc(8));
			c.writes = true;
			cmds.push_back(c);
		}
		Cmd c;
		c.op     = Op::Dispatch;
		c.thread = th;
		c.real_r.push_back(inputs[rng() % inputs.size()]); // constants / own inputs
		const auto dep = rng() % 100;
		if (!recent.empty() && dep < 19) c.real_r.push_back(recent[recent.size() - 1 - rng() % std::min<size_t>(recent.size(), 4)]);
		if (!recent.empty() && dep >= 19 && dep < 24) { // accumulation into an earlier output (atomics, WAW)
			const Range r = recent[rng() % recent.size()];
			c.real_r.push_back(r);
			c.real_w.push_back(r);
		} else if (rng() % 10 != 0) {
			c.real_w.push_back(alloc(16)); // 90% write
		}
		if (!c.real_w.empty() && rng() % 20 == 0) { // image view over a buffer another dispatch reads (alias)
			const Range a = recent_pick();
			c.real_w.push_back({a.begin, a.begin + 1});
		}
		c.judgeable = rng() % 12 != 0; // BDA / flat SRT / bindless / image alias / tables
		Declare(rng, c);
		for (auto& w: c.real_w) recent.push_back(w);
		while (recent.size() > 24) recent.erase(recent.begin());
		cmds.push_back(c);
		if (rng() % 3 == 0) cmds.push_back({Op::Timestamp});
		if (rng() % 100 < 70) {
			Cmd fl;
			fl.op     = Op::GuestCsFlush;
			fl.thread = th;
			cmds.push_back(fl);
		}
		if (rng() % 400 == 0) cmds.push_back({Op::GuestFull});
		if (rng() % 30 == 0) cmds.push_back({Op::EndCmd});
	}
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

#ifndef EMU_SIM_NO_MAIN
int main(int argc, char** argv) {
	const uint64_t seed    = argc > 1 ? std::strtoull(argv[1], nullptr, 0) : 0x5eed2026121501ull;
	const uint64_t streams = argc > 2 ? std::strtoull(argv[2], nullptr, 0) : 2000000;
	const uint64_t frames  = argc > 3 ? std::strtoull(argv[3], nullptr, 0) : 2000;
	std::mt19937_64 rng(seed);

	const Mode       modes[] = {Mode::Base, Mode::SkipOnly, Mode::Emu, Mode::NaiveEmu};
	const char*      names[] = {"base (flags off)", "KYTY_BARRIER_SKIP=1 only", "KYTY_EMU_BARRIER_SKIP=1", "naive rule"};
	uint64_t         viol[4] = {}, pairs[4] = {}, cmds_total = 0;
	Stats            st[4];
	for (uint64_t s = 0; s < streams; s++) {
		const int  threads = 1 + static_cast<int>(rng() % 3);
		const int  length  = 8 + static_cast<int>(rng() % 56);
		const auto space   = 16 + rng() % 48;
		const auto cmds    = RandomStream(rng, threads, length, space);
		cmds_total += cmds.size();
		const auto ref = Reference(cmds);
		for (int m = 0; m < 4; m++) viol[m] += Check(cmds, ref, Record(cmds, threads, modes[m], st[m]), space, pairs[m]);
	}
	std::printf("random: seed 0x%llx, %llu streams, %llu commands\n", (unsigned long long)seed,
	            (unsigned long long)streams, (unsigned long long)cmds_total);
	for (int m = 0; m < 4; m++)
		std::printf("  %-26s %llu violations / %llu ordered conflicting pairs\n", names[m], (unsigned long long)viol[m],
		            (unsigned long long)pairs[m]);

	uint64_t fviol[4] = {}, fpairs[4] = {}, fdisp = 0;
	Stats    fst[4];
	for (uint64_t f = 0; f < frames; f++) {
		const int  n     = 950 + static_cast<int>(rng() % 101);
		const auto cmds  = FrameStream(rng, n);
		const auto space = SpaceOf(cmds);
		const auto ref   = Reference(cmds);
		for (auto& c: cmds) fdisp += c.op == Op::Dispatch;
		for (int m = 0; m < 4; m++) fviol[m] += Check(cmds, ref, Record(cmds, 2, modes[m], fst[m]), space, fpairs[m]);
	}
	std::printf("frames: %llu frames, %.0f direct dispatches/f\n", (unsigned long long)frames, double(fdisp) / frames);
	for (int m = 0; m < 4; m++)
		std::printf("  %-26s %llu violations / %llu pairs; barriers recorded %.1f/f; dispatch barriers %.1f/f of %.1f/f\n",
		            names[m], (unsigned long long)fviol[m], (unsigned long long)fpairs[m], double(fst[m].barriers) / frames,
		            double(fst[m].dispatch_barriers_recorded) / frames, double(fst[m].dispatch_barriers_requested) / frames);
	const bool ok = viol[0] == 0 && viol[1] == 0 && viol[2] == 0 && fviol[0] == 0 && fviol[1] == 0 && fviol[2] == 0 &&
	                viol[3] + fviol[3] > 0;
	std::printf("%s\n", ok ? "OK: 0 violations with the shipped rules, the naive rule is caught" : "FAIL");
	return ok ? 0 : 2;
}
#endif // EMU_SIM_NO_MAIN
