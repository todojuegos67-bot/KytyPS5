#pragma once
// (pase-mapa) KYTY_PASE_MAPA=1 with KYTY_NATIVE_RENDER=map: per pass of the game, what the native multithreaded plan
// (docs/PLAN-NATIVO-MT.md) needs to know, measured on the GPU thread's PM4 walk (frame-map-probe.cpp WalkPacketSlow;
// measurement only: nothing is skipped or changed). Every 5 s, with the [f5] report, a "[pase-mapa]" table:
//   ms     : the GPU thread's exclusive translation time of the pass (the frame map's own figure), per frame.
//   dcb    : submissions (GuestGpu slices = one DCB/ACB submission processed) in which the pass ran a packet, per frame.
//   draws / disp : per frame (frame map's counts).
//   hereda : % of those submissions in which, at the pass's first draw/dispatch of the submission, some register that
//            an earlier submission of the same queue had set was NOT set yet in this one (the pass inherits it from the
//            previous DCB). ctx/sh/uc: mean number of such registers (context / SH / uconfig) when it inherits.
//            CLEAR_STATE and R_CONTEXT_STATE clear count as setting every context register (known defaults).
//   esperas: WAIT_REG_MEM(_64) per frame of the pass; "enlaces": the address waited on was last written (RELEASE_MEM
//            with a label, i.e. not the profiler's clock writes, or WRITE_DATA) by pass X on queue q -> "<-X@q xN/frame".
//            "?" = writer not seen by the walk (CPU or a write before the probe).
// Ghidra (01.007.000): 0x913f10 sets the state block with dirty flags / cached pointer (param_1[0x14]) and skips it
// when cached; 0x9035e0 -> 0x903690 takes a new command buffer and 0x912860 starts it: whether a new DCB re-emits the
// state is what "hereda" measures at run time.
#include <algorithm>
#include <bit>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>
#include <vector>

namespace NativeRender::PaseMapa {

inline bool ReadOn() {
	const char* v = std::getenv("KYTY_PASE_MAPA");
	return v != nullptr && v[0] == '1';
}
inline bool On() {
	static const bool on = ReadOn();
	return on;
}

constexpr uint32_t Words(uint32_t bits) { return bits / 64u; }
constexpr uint32_t CtxBits = 1024, ShBits = 1024, UcBits = 16384;
struct Regs {
	uint64_t ctx[Words(CtxBits)] {}, sh[Words(ShBits)] {}, uc[Words(UcBits)] {};
	void     Clear() { std::memset(this, 0, sizeof(*this)); }
};
inline void SetBit(uint64_t* w, uint32_t bits, uint32_t r) {
	if (r < bits) w[r >> 6u] |= uint64_t {1} << (r & 63u);
}
inline uint32_t Missing(const uint64_t* ever, const uint64_t* cur, uint32_t words) {
	uint32_t n = 0;
	for (uint32_t i = 0; i < words; ++i) n += static_cast<uint32_t>(std::popcount(ever[i] & ~cur[i]));
	return n;
}

constexpr uint32_t MaxP = 1024; // >= MaxPasses (checked in frame-map-probe.cpp)
constexpr uint32_t QN   = 8;
constexpr uint32_t Out  = MaxP - 1; // packets outside any pass (per queue they share this row)

struct PassAcc {
	uint64_t dcbs = 0, inherit = 0, miss_ctx = 0, miss_sh = 0, miss_uc = 0;
	uint64_t last_slice = ~uint64_t {0}; // slice seq the pass was last seen in
	uint64_t probed_slice = ~uint64_t {0};
};
struct Link {
	uint32_t waiter, writer, wq;
	uint64_t n;
};
struct Writer {
	uint64_t addr = 0;
	uint32_t pass = 0, queue = 0;
};
constexpr uint32_t WBits = 12;

struct State {
	Regs              cur[QN], ever[QN];
	uint64_t          slice_seq = 0;
	uint64_t          queue_slice[QN] {};
	PassAcc           p[MaxP];
	Writer            writers[1u << WBits];
	std::vector<Link> links;
	uint64_t          walk_ns_unused = 0;
};
inline State* g = nullptr;

inline void Init() {
	if (g == nullptr) g = new State;
	std::printf("[pase-mapa] KYTY_PASE_MAPA=1: tabla por pasada cada 5 s (ms, DCB, draws, dispatches, herencia de registros, "
	            "enlaces por etiquetas/esperas); solo medida\n");
}

inline void SliceBegin(uint32_t q) {
	if (g == nullptr) return;
	g->cur[q].Clear();
	g->queue_slice[q] = ++g->slice_seq;
}

inline uint32_t Hash(uint64_t a) { return static_cast<uint32_t>((a >> 2u) * 0x9e3779b97f4a7c15ull >> (64u - WBits)); }
inline void     NoteWrite(uint64_t addr, uint32_t pass, uint32_t q) {
	Writer& w = g->writers[Hash(addr)];
	w         = Writer {addr, pass, q};
}
inline void NoteWait(uint64_t addr, uint32_t pass) {
	const Writer&  w      = g->writers[Hash(addr)];
	const uint32_t writer = w.addr == addr ? w.pass : MaxP; // MaxP = unknown
	const uint32_t wq     = w.addr == addr ? w.queue : 0u;
	for (auto& l: g->links)
		if (l.waiter == pass && l.writer == writer && l.wq == wq) {
			++l.n;
			return;
		}
	if (g->links.size() < 4096) g->links.push_back(Link {pass, writer, wq, 1});
}

inline void SetRegs(uint64_t* w, uint32_t bits, const uint32_t* packet, uint32_t len) {
	const uint32_t r0 = packet[1] & 0xffffu;
	for (uint32_t i = 2; i < len; ++i) SetBit(w, bits, r0 + (i - 2u));
}
inline void SetIndirect(uint64_t* w, uint32_t bits, const uint32_t* packet, uint32_t len) {
	if (len < 5u) return;
	const auto* block = reinterpret_cast<const uint32_t*>((uint64_t {packet[1]} & 0xfffffffcu) | (uint64_t {packet[2]} << 32u));
	const uint32_t pairs = packet[4] & 0x3fffu;
	if (block == nullptr || reinterpret_cast<uint64_t>(block) < 0x10000) return;
	for (uint32_t i = 0; i < pairs; ++i) {
		const uint32_t raw = block[2u * i];
		if (raw != 0xffffffffu) SetBit(w, bits, raw & 0xffffu);
	}
}
inline void AllCtx(Regs& r) { std::memset(r.ctx, 0xff, sizeof(r.ctx)); }

// One whole type-3 packet of queue `q` (innermost pass `pass`, or NoPass) about to run.
inline void Packet(uint32_t q, uint32_t pass, uint32_t opcode, const uint32_t* p, uint32_t len) {
	State& s  = *g;
	const uint32_t id = pass < Out ? pass : Out;
	PassAcc&       a  = s.p[id];
	const uint64_t sl = s.queue_slice[q];
	if (a.last_slice != sl) {
		a.last_slice = sl;
		++a.dcbs;
	}
	Regs& cur = s.cur[q];
	Regs& ev  = s.ever[q];
	switch (opcode) {
		case 0x69: SetRegs(cur.ctx, CtxBits, p, len), SetRegs(ev.ctx, CtxBits, p, len); return;      // SET_CONTEXT_REG
		case 0x76: SetRegs(cur.sh, ShBits, p, len), SetRegs(ev.sh, ShBits, p, len); return;          // SET_SH_REG
		case 0x79:                                                                                   // SET_UCONFIG_REG
		case 0x7a: SetRegs(cur.uc, UcBits, p, len), SetRegs(ev.uc, UcBits, p, len); return;          // .._INDEX
		case 0x9f: SetIndirect(cur.ctx, CtxBits, p, len), SetIndirect(ev.ctx, CtxBits, p, len); return; // CONTEXT_INDIRECT
		case 0x63: SetIndirect(cur.sh, ShBits, p, len), SetIndirect(ev.sh, ShBits, p, len); return;     // SH_INDIRECT
		case 0x64: SetIndirect(cur.uc, UcBits, p, len), SetIndirect(ev.uc, UcBits, p, len); return;     // UCONFIG_INDIRECT
		case 0x12: AllCtx(cur); return;                                                              // CLEAR_STATE
		case 0x10:
			// R_CONTEXT_STATE (NOP-encoded, pm4.h): 0 clear, 3 push+clear set every context register to defaults
			if (((p[0] >> 2u) & 0x3fu) == 0x1au && len >= 2u && (p[1] == 0u || p[1] == 3u)) AllCtx(cur);
			return;
		case 0x24: case 0x25: case 0x27: case 0x2c: case 0x2d: case 0x35: case 0x38: // draws
		case 0x15: case 0x16:                                                       // dispatches
			if (a.probed_slice != sl) {
				a.probed_slice = sl;
				const uint32_t mc = Missing(ev.ctx, cur.ctx, Words(CtxBits)), ms = Missing(ev.sh, cur.sh, Words(ShBits)),
				               mu = Missing(ev.uc, cur.uc, Words(UcBits));
				if (mc + ms + mu > 0) {
					++a.inherit;
					a.miss_ctx += mc, a.miss_sh += ms, a.miss_uc += mu;
				}
			}
			return;
		case 0x3c: // WAIT_REG_MEM
		case 0x93: // WAIT_REG_MEM_64
			if (len >= 4u && (p[1] & 0x10u) != 0)
				NoteWait((p[2] & ~0x7u) | (uint64_t {p[3] & 0x3ffffu} << 32u), id);
			return;
		case 0x49: // RELEASE_MEM: labels only (data_sel 1/2; 3 = the profiler's clock)
			if (len >= 5u) {
				const uint32_t ds = (p[2] >> 29u) & 7u;
				if (ds == 1u || ds == 2u) NoteWrite((uint64_t {p[3]} | uint64_t {p[4]} << 32u) & ~0x7ull, id, q);
			}
			return;
		case 0x37: // WRITE_DATA
			if (len >= 4u) NoteWrite((uint64_t {p[2]} | uint64_t {p[3]} << 32u) & ~0x7ull, id, q);
			return;
		default: return;
	}
}

// `name(id)`, `ms(id)`, `draws(id)`, `disp(id)`, `waits(id)`: the frame map's per-frame figures of the window.
template <class Name, class Fig>
void Report(double frames, uint32_t n, Name&& name, Fig&& fig) {
	if (g == nullptr) return;
	State& s = *g;
	std::vector<uint32_t> ids;
	for (uint32_t id = 0; id < n && id < Out; ++id)
		if (s.p[id].dcbs > 0) ids.push_back(id);
	std::sort(ids.begin(), ids.end(), [&](uint32_t a, uint32_t b) { return fig(a).ms > fig(b).ms; });
	std::printf("[pase-mapa] %.0f frames | pasada | ms | dcb | draws | disp | hereda%% | ctx sh uc | esperas | enlaces\n", frames);
	const auto row = [&](uint32_t id, const char* nm) {
		const PassAcc& a  = s.p[id];
		const auto     f  = fig(id);
		const double   in = a.inherit > 0 ? static_cast<double>(a.inherit) : 1.0;
		std::string    ln;
		char           b[96];
		std::vector<const Link*> mine;
		for (const auto& l: s.links)
			if (l.waiter == id) mine.push_back(&l);
		std::sort(mine.begin(), mine.end(), [](const Link* x, const Link* y) { return x->n > y->n; });
		for (size_t i = 0; i < mine.size() && i < 4; ++i) {
			const Link* l = mine[i];
			if (l->writer == MaxP) std::snprintf(b, sizeof(b), " <-? x%.1f", static_cast<double>(l->n) / frames);
			else std::snprintf(b, sizeof(b), " <-%s@%u x%.1f", l->writer == Out ? "fuera" : name(l->writer), l->wq,
				              static_cast<double>(l->n) / frames);
			ln += b;
		}
		std::printf("[pase-mapa] %s | %.3f | %.2f | %.1f | %.1f | %.0f | %.0f %.0f %.0f | %.2f |%s\n", nm, f.ms,
		            static_cast<double>(a.dcbs) / frames, f.draws, f.disp,
		            a.dcbs > 0 ? 100.0 * static_cast<double>(a.inherit) / static_cast<double>(a.dcbs) : 0.0,
		            static_cast<double>(a.miss_ctx) / in, static_cast<double>(a.miss_sh) / in, static_cast<double>(a.miss_uc) / in,
		            f.waits, ln.empty() ? " -" : ln.c_str());
	};
	for (const uint32_t id: ids) row(id, name(id));
	if (s.p[Out].dcbs > 0) row(Out, "(fuera de pasadas)");
	std::fflush(stdout);
	for (auto& a: s.p) a.dcbs = a.inherit = a.miss_ctx = a.miss_sh = a.miss_uc = 0;
	s.links.clear();
}

} // namespace NativeRender::PaseMapa
