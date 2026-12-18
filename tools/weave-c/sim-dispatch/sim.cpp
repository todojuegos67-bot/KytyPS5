// wolv-weave-c (pasos 4-5): simulacion del flujo entero con dispatches y draws mezclados dentro de las parcelas.
// Cabeceras REALES: weave-walk.h (Classify/Run/RunCut del worker), weave-cut.h (Cut::Run del lector) y
// weave-buffer-writes.h (Ledger, paso 3). Lo demas es un modelo de lo que hace el codigo:
// - lector: Ops con Dispatches() (el DISPATCH_DIRECT abre o sigue la parcela; Draw antes de StateOnly: el estado
//   guardado es el de antes del primer paquete; StateOnly aplica la ola como SetCsWaveSize).
// - worker (hilos aparte): WorkerOps::Dispatch como weave-draw.cpp y RenderExecutor::WeaveDispatchDirect: NextOp, RT
//   corta (recorte), barrera de antes APUNTADA antes de los accesos si escribe, la de despues tras el dispatch, la nota
//   (hash, lanes) del dispatch.
// - hilo GPU: Open compara el estado, Ledger::Check, empalma (lo grabado por el worker en su sitio), paga escrituras
//   (marcas) y, en cada 0x15 del tramo, la nota en su paquete (SplicedDispatch); fuera, traduce como siempre.
// - GPU: entre dos barreras, los comandos se ejecutan AL REVES (lo peor que puede hacer una GPU sin barrera): una
//   barrera que falta cambia el resultado.
// Referencia: el mismo flujo todo en el hilo GPU (sin weave). Se comparan las salidas de los draws (por paquete), la
// memoria final, la secuencia de eventos del hilo GPU (notas de dispatch y WRITE_DATA en orden) y las marcas.
// BUGX: 1 barrera de antes apuntada pero no grabada, 2 RT sin cortar (el worker no lo graba bien), 3 notas pagadas al
// empalmar en vez de en su paquete, 4 el lector no aplica la ola, 6 sin barrera de despues, 7 dispatch sin Made.
#include "weave-buffer-writes.h"
#include "weave-cut.h"
#include "weave-walk.h"

#include <atomic>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <map>
#include <mutex>
#include <random>
#include <set>
#include <string>
#include <thread>
#include <vector>

#ifndef BUGX
#define BUGX 0
#endif

namespace {
using namespace Weave;
constexpr uint32_t H(uint32_t op, uint32_t count) { return 0xC0000000u | (count << 16u) | (op << 8u); }
constexpr uint32_t Slots = 12;

struct State {
	uint32_t mask = 0, wave = 0;
	bool operator==(const State&) const = default;
};
enum class C : uint8_t { Barrier, Draw, Dispatch };
struct Cmd {
	C        kind  = C::Barrier;
	uint32_t pos   = 0, x = 0, reads = 0;
	int      write = -1;
};
struct Note {
	uint64_t hash = 0;
	uint32_t lanes = 0;
};
uint64_t Mix(uint64_t a, uint64_t b) {
	a ^= b + 0x9e3779b97f4a7c15ull + (a << 6u) + (a >> 2u);
	return a * 0xff51afd7ed558ccdull;
}

std::vector<uint32_t> Generate(std::mt19937_64& rng) {
	std::vector<uint32_t> s;
	const uint32_t n = 20 + rng() % 120;
	for (uint32_t i = 0; i < n; i++) {
		const uint32_t k = rng() % 100;
		if (k < 15) s.insert(s.end(), {H(0x76, 1), 0u, static_cast<uint32_t>(rng() & ((1u << Slots) - 1u))});
		else if (k < 45) s.insert(s.end(), {H(0x2D, 1), 3u, 0u});
		else if (k < 82) {
			const uint32_t x     = 1u + static_cast<uint32_t>(rng() % 200);
			const uint32_t reads = static_cast<uint32_t>(rng() & ((1u << Slots) - 1u)) & static_cast<uint32_t>(rng());
			const uint32_t w     = rng() % 3 == 0 ? 0u : 1u + static_cast<uint32_t>(rng() % Slots);
			s.insert(s.end(), {H(0x15, 3), x, reads, w, static_cast<uint32_t>(rng() & 1u)});
		} else if (k < 90) s.insert(s.end(), {H(0x46, 0), 0x07u});
		else if (k < 96) s.insert(s.end(), {H(0x37, 3), 0u, 1u + static_cast<uint32_t>(rng() % 1000), 0u, 7u});
		else s.insert(s.end(), {0xc0021600u, 0u, 0u, 0u}); // DISPATCH_INDIRECT: corta
	}
	return s;
}
bool Rt(uint32_t x) { return x % 7 == 0; }

// La traduccion del hilo GPU de un paquete (fuera de un tramo empalmado, y la referencia).
void GpuTranslate(const uint32_t* p, State& st, std::vector<Cmd>& cmds, std::vector<std::string>& events,
                  std::set<int>& marks, uint32_t pos) {
	const uint32_t op = Walk::Opcode(p[0]);
	if (p[0] == 0xc0021600u) {
		cmds.push_back({C::Barrier});
		events.push_back("I" + std::to_string(pos));
		return;
	}
	switch (op) {
		case 0x76: st.mask = p[2]; break;
		case 0x2D: cmds.push_back({C::Draw, pos, 0, st.mask}); break;
		case 0x15: {
			st.wave        = p[4] & 1u;
			const int  w   = p[3] == 0 ? -1 : static_cast<int>(p[3] - 1);
			if (w >= 0) cmds.push_back({C::Barrier});
			cmds.push_back({C::Dispatch, pos, p[1], p[2], w});
			cmds.push_back({C::Barrier});
			events.push_back("D" + std::to_string(p[1]) + "/" + std::to_string(st.wave ? 2 : 1));
			if (w >= 0) marks.insert(w);
			break;
		}
		case 0x46: cmds.push_back({C::Barrier}); break;
		case 0x37: events.push_back("W" + std::to_string(p[2])); break;
	}
}

struct Run {
	std::map<uint32_t, uint64_t> out;
	uint64_t                     mem[Slots] {};
	std::vector<std::string>     events;
	std::set<int>                marks;
};
void Execute(const std::vector<Cmd>& cmds, Run& r, uint64_t seed) {
	for (uint32_t i = 0; i < Slots; i++) r.mem[i] = Mix(seed, i);
	size_t a = 0;
	while (a < cmds.size()) {
		size_t b = a;
		while (b < cmds.size() && cmds[b].kind != C::Barrier) b++;
		for (size_t i = b; i-- > a;) { // al reves entre barreras
			const auto& c = cmds[i];
			uint64_t    v = c.x;
			for (uint32_t s = 0; s < Slots; s++)
				if ((c.reads >> s) & 1u) v = Mix(v, r.mem[s]);
			if (c.kind == C::Draw) r.out[c.pos] = v;
			if (c.kind == C::Dispatch && c.write >= 0) r.mem[c.write] = Mix(v, c.pos);
		}
		a = b + 1;
	}
}

struct Parcel {
	uint32_t                first = 0, end = 0, splice_end = 0;
	State                   state;
	std::atomic<int>        done {0}; // 0 sin hacer, 1 hecha, 2 estropeada
	std::vector<Cmd>        cmds;
	std::vector<Note>       notes;
	BufferWrites::Ledger    ledger;
	uint32_t                made = 0;
	const char*             cut  = nullptr;
};

// El worker: weave-draw.cpp Make (RunCut + Walk::Run) con los Ops del modelo.
void Make(const std::vector<uint32_t>& s, Parcel& parcel) {
	State                 st;
	std::vector<Cmd>      cmds;
	std::vector<Note>     notes;
	BufferWrites::Ledger  ledger;
	uint32_t              made = 0;
	const uint32_t*       base = s.data();
	const auto pass = [&](const uint32_t* stop, const uint32_t*& made_end) -> const char* {
		st = parcel.state;
		cmds.clear();
		notes.clear();
		ledger.Clear();
		made     = 0;
		made_end = nullptr;
		struct Ops {
			State& st; std::vector<Cmd>& cmds; std::vector<Note>& notes; BufferWrites::Ledger& ledger; uint32_t& made;
			const uint32_t*& made_end; const uint32_t* base;
			bool     Dropped() const { return false; }
			void     Marker(uint32_t) {}
			uint32_t Register(const uint32_t* p, uint64_t, const char*& why) {
				if (Walk::Opcode(p[0]) != 0x76) return why = "registro", 0;
				st.mask = p[2];
				return 3;
			}
			uint32_t Indirect(const uint32_t*, uint64_t, const char*& why) { return why = "indirecto", 0; }
			uint32_t Flush(const uint32_t* p, uint64_t, const char*&) {
				if (Walk::Opcode(p[0]) == 0x46) {
					cmds.push_back({C::Barrier});
					ledger.Barrier();
				}
				return Walk::Length(p[0]); // (WRITE_DATA: deuda en orden del hilo GPU)
			}
			uint32_t Draw(const uint32_t* p, uint64_t, const char*&) {
				ledger.NextOp();
				for (uint32_t i = 0; i < Slots; i++)
					if ((st.mask >> i) & 1u) ledger.NoteRead(i * 16u, 16u);
				cmds.push_back({C::Draw, static_cast<uint32_t>(p - base), 0, st.mask});
				return 3;
			}
			uint32_t Dispatch(const uint32_t* p, uint64_t, const char*& why) {
				ledger.NextOp();
				const size_t notes0 = notes.size(), cmds0 = cmds.size();
				st.wave = p[4] & 1u; // (CommandProcessor::DispatchDirect del worker: SetCsWaveSize)
				const int w = p[3] == 0 ? -1 : static_cast<int>(p[3] - 1);
				if (Rt(p[1]) && BUGX != 2) {
					why = "computo-rt";
					ledger.DropOp();
					cmds.resize(cmds0);
					notes.resize(notes0);
					return 0;
				}
				if (w >= 0) ledger.Barrier(); // (paso 4: apuntada antes de los accesos)
				for (uint32_t i = 0; i < Slots; i++)
					if ((p[2] >> i) & 1u) ledger.NoteRead(i * 16u, 16u);
				if (w >= 0) ledger.NoteWrite(static_cast<uint64_t>(w), w * 16u, 16u, w * 16u, 16u);
				if (w >= 0 && BUGX != 1) cmds.push_back({C::Barrier});
				const int recorded_write = Rt(p[1]) ? -1 : w; // (BUGX 2: el worker no sabe grabar el RT)
				cmds.push_back({C::Dispatch, static_cast<uint32_t>(p - base), p[1], p[2], recorded_write});
				if (BUGX != 6) {
					cmds.push_back({C::Barrier});
					ledger.Barrier();
				}
				notes.push_back({p[1], st.wave ? 2u : 1u});
				return 5;
			}
			void Made(const uint32_t* p, uint32_t dwords) {
				if (BUGX == 7 && Walk::Opcode(p[0]) == 0x15) return;
				made++;
				made_end = p + dwords;
			}
			void Progress(const uint32_t*) {}
		} ops {st, cmds, notes, ledger, made, made_end, base};
		return Walk::Run(base + parcel.first, stop, ops);
	};
	const char*     why = nullptr;
	const char*     cut = nullptr;
	const uint32_t* stop = Walk::RunCut(base + parcel.first, base + parcel.end, pass, why, cut);
	if (stop == nullptr) {
		parcel.done.store(2, std::memory_order_release);
		return;
	}
	parcel.splice_end = static_cast<uint32_t>(stop - base);
	parcel.cmds       = std::move(cmds);
	parcel.notes      = std::move(notes);
	parcel.ledger     = std::move(ledger);
	parcel.made       = made;
	parcel.cut        = cut;
	parcel.done.store(1, std::memory_order_release);
}

struct Totals {
	uint64_t runs = 0, diffs = 0, parcels = 0, accepted = 0, dispatches_spliced = 0, rejected = 0, registers = 0,
	         ledger = 0, miscounts = 0, cut = 0, spoiled = 0;
};

void OneRun(uint64_t seed, Totals& t) {
	std::mt19937_64 rng(seed);
	const auto      s = Generate(rng);
	// Referencia.
	Run              ref;
	{
		State            st;
		std::vector<Cmd> cmds;
		for (uint32_t pos = 0; pos < s.size(); pos += Walk::Length(s[pos])) GpuTranslate(&s[pos], st, cmds, ref.events, ref.marks, pos);
		Execute(cmds, ref, seed);
	}
	// Lector.
	std::vector<std::unique_ptr<Parcel>> parcels;
	{
		struct Ops {
			std::vector<std::unique_ptr<Parcel>>& parcels; State st; Parcel* open = nullptr;
			static bool Stopping() { return false; }
			static bool Dispatches() { return true; }
			bool Register(const uint32_t* p, uint64_t, uint32_t& taken) {
				if (Walk::Opcode(p[0]) != 0x76) return false;
				st.mask = p[2];
				taken   = 3;
				return true;
			}
			void Marker(uint32_t) {}
			bool StateOnly(const uint32_t* p, uint32_t dwords) {
				if (Walk::Opcode(p[0]) == 0x15 && dwords == 5) {
					if (BUGX != 4) st.wave = p[4] & 1u;
					return true;
				}
				return p[0] == 0xc0021600u;
			}
			bool Draw(uint32_t at) {
				if (open == nullptr) {
					parcels.push_back(std::make_unique<Parcel>());
					open        = parcels.back().get();
					open->first = at;
					open->state = st;
				}
				return true;
			}
			void Close(uint32_t at, uint32_t) {
				if (open != nullptr) open->end = at;
				open = nullptr;
			}
		} ops {parcels};
		(void)Cut::Run(s.data(), static_cast<uint32_t>(s.size()), 6, ops);
	}
	t.parcels += parcels.size();
	// Workers (hilos), a la vez que el hilo GPU.
	std::atomic<size_t>      next {0};
	std::vector<std::thread> workers;
	for (int w = 0; w < 3; w++)
		workers.emplace_back([&] {
			for (size_t i; (i = next.fetch_add(1)) < parcels.size();) Make(s, *parcels[i]);
		});
	// Hilo GPU.
	Run              weave;
	State            st;
	std::vector<Cmd> cmds;
	size_t           pi = 0;
	uint32_t         splice_end = 0, expected = 0, seen = 0;
	const Parcel*    spliced = nullptr;
	size_t           note_next = 0;
	for (uint32_t pos = 0; pos < s.size();) {
		const uint32_t* p = &s[pos];
		if (spliced != nullptr && pos >= splice_end) {
			if (seen != expected) t.miscounts++;
			spliced = nullptr;
		}
		if (spliced == nullptr && pi < parcels.size() && parcels[pi]->first == pos) {
			Parcel& parcel = *parcels[pi++];
			int     done;
			while ((done = parcel.done.load(std::memory_order_acquire)) == 0) std::this_thread::yield();
			const char* why = nullptr;
			if (done != 1) why = "estropeada";
			else if (!(parcel.state == st)) why = "registros";
			else if (parcel.ledger.Check({}) != nullptr) why = "ledger";
			if (why == nullptr) {
				t.accepted++;
				if (parcel.cut) t.cut++;
				cmds.insert(cmds.end(), parcel.cmds.begin(), parcel.cmds.end());
				parcel.ledger.Pay([&](const BufferWrites::Write& w) { weave.marks.insert(static_cast<int>(w.id)); });
				spliced    = &parcel;
				splice_end = parcel.splice_end;
				expected   = parcel.made;
				seen       = 0;
				note_next  = 0;
				if (BUGX == 3)
					for (; note_next < parcel.notes.size(); note_next++)
						weave.events.push_back("D" + std::to_string(parcel.notes[note_next].hash) + "/" +
						                       std::to_string(parcel.notes[note_next].lanes));
			} else {
				t.rejected++;
				t.registers += std::strcmp(why, "registros") == 0;
				t.ledger += std::strcmp(why, "ledger") == 0;
				t.spoiled += std::strcmp(why, "estropeada") == 0;
			}
		}
		if (spliced != nullptr) { // dentro del tramo: el hilo GPU aplica registros, cuenta y paga en su paquete
			const uint32_t op = Walk::Opcode(p[0]);
			if (op == 0x76) st.mask = p[2];
			if (op == 0x2D) seen++;
			if (op == 0x15) {
				seen++;
				st.wave = p[4] & 1u;
				t.dispatches_spliced++;
				if (BUGX != 3 && note_next < spliced->notes.size()) {
					const auto& n = spliced->notes[note_next++];
					weave.events.push_back("D" + std::to_string(n.hash) + "/" + std::to_string(n.lanes));
				}
			}
			if (op == 0x37) weave.events.push_back("W" + std::to_string(p[2]));
		} else {
			GpuTranslate(p, st, cmds, weave.events, weave.marks, pos);
		}
		pos += Walk::Length(p[0]);
	}
	if (spliced != nullptr && seen != expected) t.miscounts++;
	for (auto& w: workers) w.join();
	Execute(cmds, weave, seed);
	t.runs++;
	if (weave.out != ref.out || std::memcmp(weave.mem, ref.mem, sizeof(ref.mem)) != 0 || weave.events != ref.events ||
	    weave.marks != ref.marks)
		t.diffs++;
}
} // namespace

int main(int argc, char** argv) {
	const uint64_t runs = argc > 1 ? std::strtoull(argv[1], nullptr, 10) : 100000;
	const uint64_t seed = argc > 2 ? std::strtoull(argv[2], nullptr, 10) : 0;
	Totals         t;
	for (uint64_t i = 0; i < runs; i++) OneRun(seed * 1000003ull + i, t);
	std::printf("sim-dispatch BUGX=%d semilla %llu: %llu envios, %llu parcelas, aceptadas %llu (recortadas %llu), dispatches "
	            "empalmados %llu, rechazadas %llu (registros %llu, ledger %llu, estropeadas %llu), descuadres %llu, "
	            "DIFERENCIAS %llu\n",
	            BUGX, static_cast<unsigned long long>(seed), static_cast<unsigned long long>(t.runs),
	            static_cast<unsigned long long>(t.parcels), static_cast<unsigned long long>(t.accepted),
	            static_cast<unsigned long long>(t.cut), static_cast<unsigned long long>(t.dispatches_spliced),
	            static_cast<unsigned long long>(t.rejected), static_cast<unsigned long long>(t.registers),
	            static_cast<unsigned long long>(t.ledger), static_cast<unsigned long long>(t.spoiled),
	            static_cast<unsigned long long>(t.miscounts), static_cast<unsigned long long>(t.diffs));
	return t.diffs == 0 && t.miscounts == 0 && t.registers == 0 ? 0 : 1;
}
