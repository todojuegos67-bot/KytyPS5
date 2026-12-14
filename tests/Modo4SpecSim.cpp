// (modo4-verifica, 12-14) Simulacion en Linux de la especulacion del modo 4 (KYTY_PAR_RENDER=6 KYTY_BC_PAR=1): un trabajador
// traduce una DCB por segmentos leyendo memoria del invitado con el Spec::State REAL (NoteCleanRead como el camino de
// respaldo / SyncGpuCleanBacking, ReadJournaled como los descriptores y tablas, Journal como las etiquetas), la CPU del juego
// escribe memoria entre la traduccion y la entrega (y en medio de la traduccion), y la entrega en orden usa la comprobacion
// REAL (Spec::CleanValsChanged): si para, el resto se traduce en orden. El resultado (lo que vio cada draw) se compara con
// la traduccion en orden en el momento de cada entrega: tiene que dar 0 diferencias.
//   modo 1: como queda (trabajador con t_track_values = true)        -> 0 diferencias exigidas
//   modo 0: como estaba (t_track_values = false en los trabajadores)  -> diferencias (la causa)
// Uso: modo4_spec_sim [casos] [semilla]   (SIM_DEBUG=1: vuelca el primer caso con diferencias; SIN_ETIQ=1: sin etiquetas)
// Compilar (Linux, sin CMake): clang++ -std=c++20 -O2 -march=x86-64-v3 -DFMT_HEADER_ONLY -DTRACY_ENABLE -I src -I src/local
//   -I 3rdparty/fmt/include -I 3rdparty/Vulkan-Headers/include -I 3rdparty/VulkanMemoryAllocator/include -I 3rdparty/tracy/public
//   tests/Modo4SpecSim.cpp + stubs de Common::DbgExit/DbgExitHandler y kyty_local_range_set_fast_mode
#include "local/speculation-state.h"

#include <cstdio>
#include <random>

namespace Libs::LibKernel::Memory {
bool TryReadBackingToHost(uint64_t vaddr, void* data, uint64_t size) {
	std::memcpy(data, reinterpret_cast<const void*>(vaddr), size);
	return true;
}
bool ReadFaults(uint64_t, uint64_t) { return false; }
} // namespace Libs::LibKernel::Memory

namespace {
using Libs::Graphics::Spec::State;

constexpr size_t kMem = 1u << 20u;
alignas(64) uint8_t g_mem[kMem];
uint64_t Addr(uint64_t off) { return reinterpret_cast<uint64_t>(g_mem) + off; }

enum class OpKind { ReadBacking, ReadJournaled, Label, Draw, Close };
struct Op {
	OpKind   kind;
	uint64_t off = 0, size = 0;
	uint32_t value = 0;
};
struct Write {
	uint64_t off;
	std::vector<uint8_t> bytes;
};

uint64_t Mix(uint64_t h, uint64_t v) { return (h ^ v) * 0x100000001b3ull + 0x9e3779b97f4a7c15ull; }

// Una DCB aleatoria: lecturas (pequenas, medianas y > 4 KiB), etiquetas, draws y cierres de segmento.
std::vector<Op> MakeDcb(std::mt19937_64& rng) {
	std::vector<Op> ops;
	const int       n = 20 + static_cast<int>(rng() % 60);
	for (int i = 0; i < n; ++i) {
		const auto r = rng() % 100;
		if (r < 40) {
			uint64_t size = (rng() % 4 == 0) ? 4096 + 4 * (rng() % 4096) : 4 * (1 + rng() % 64);
			uint64_t off  = (rng() % ((kMem - size) / 4)) * 4;
			// (compactacion: muchas lecturas repetidas o vecinas en las mismas paginas, como descriptores y tablas)
			if (rng() % 2 == 0) size = 4 * (1 + rng() % 16), off = 0x40000 + 4 * (rng() % 3000);
			// (adversaria: a veces lee justo donde escribio una etiqueta anterior de la misma DCB)
			for (auto it = ops.rbegin(); it != ops.rend() && rng() % 3 == 0; ++it)
				if (it->kind == OpKind::Label) {
					off = it->off, size = 4;
					break;
				}
			ops.push_back({rng() % 2 ? OpKind::ReadBacking : OpKind::ReadJournaled, off, size});
		} else if (r < 50 && !std::getenv("SIN_ETIQ")) {
			ops.push_back({OpKind::Label, (rng() % (kMem / 4)) * 4, 4, static_cast<uint32_t>(rng())});
		} else if (r < 85) {
			ops.push_back({OpKind::Draw});
		} else {
			ops.push_back({OpKind::Close});
		}
	}
	ops.push_back({OpKind::Draw});
	ops.push_back({OpKind::Close});
	return ops;
}

// Segmentos: [inicio, fin) de ops (cada Close cierra uno).
std::vector<std::pair<size_t, size_t>> Segments(const std::vector<Op>& ops) {
	std::vector<std::pair<size_t, size_t>> s;
	size_t                                 b = 0;
	for (size_t i = 0; i < ops.size(); ++i)
		if (ops[i].kind == OpKind::Close) s.emplace_back(b, i + 1), b = i + 1;
	return s;
}

// En orden (el hilo de render): lee la memoria de ahora, escribe las etiquetas en su punto. Salida: un hash por draw.
void InOrder(const std::vector<Op>& ops, size_t b, size_t e, std::vector<uint64_t>& out) {
	uint64_t h = 0;
	for (size_t i = b; i < e; ++i) {
		const auto& op = ops[i];
		if (op.kind == OpKind::ReadBacking || op.kind == OpKind::ReadJournaled)
			h = Mix(h, Libs::Graphics::Spec::RingHash(g_mem + op.off, op.size));
		else if (op.kind == OpKind::Label) std::memcpy(g_mem + op.off, &op.value, 4);
		else if (op.kind == OpKind::Draw) out.push_back(h), h = 0;
	}
}

void Apply(const std::vector<Write>& ws) {
	for (const auto& w: ws) std::memcpy(g_mem + w.off, w.bytes.data(), w.bytes.size());
}

// La CPU del juego: escrituras sobre lo que la DCB lee (a menudo), en otro sitio, o con el mismo valor.
std::vector<Write> Adversary(std::mt19937_64& rng, const std::vector<Op>& ops, size_t b, size_t e) {
	std::vector<Write> ws;
	const int          n = static_cast<int>(rng() % 4);
	for (int k = 0; k < n; ++k) {
		Write w;
		const auto len = 1 + rng() % 16;
		if (rng() % 3 != 0) {
			// (sobre lo que la DCB lee o escribe: lecturas y etiquetas, de cualquier segmento)
			const auto& op = ops[rng() % ops.size()];
			const auto  sz = op.size == 0 ? 4 : op.size;
			w.off          = std::min<uint64_t>(op.off + rng() % sz, kMem - len);
		} else {
			w.off = rng() % (kMem - len);
		}
		w.bytes.resize(len);
		if (rng() % 5 == 0) std::memcpy(w.bytes.data(), g_mem + w.off, len); // (mismo valor)
		else for (auto& x: w.bytes) x = static_cast<uint8_t>(rng());
		ws.push_back(std::move(w));
	}
	return ws;
}

struct Totals {
	uint64_t cases = 0, draws = 0, diffs = 0, stops = 0, refused = 0, pieces_over = 0, reads = 0, runs = 0;
};

void RunCase(std::mt19937_64& rng, bool track, Totals& t) {
	static std::vector<uint8_t> init(kMem);
	for (auto& x: init) x = static_cast<uint8_t>(rng());
	const auto ops  = MakeDcb(rng);
	const auto segs = Segments(ops);
	// Escrituras: durante la traduccion (en medio de una lectura: entre su nota y su copia) y antes de cada entrega.
	std::vector<std::vector<Write>> before(segs.size());
	for (size_t s = 0; s < segs.size(); ++s)
		if (rng() % 2) before[s] = Adversary(rng, ops, segs[s].first, segs[s].second);
	struct During {
		size_t op;
		Write  w;
	};
	std::vector<During> during;
	for (size_t i = 0; i < ops.size(); ++i)
		if (rng() % 8 == 0) { // (en cualquier punto: entre una lectura y el cierre de su segmento tambien)
			auto ws = Adversary(rng, ops, i, i + 1);
			if (!ws.empty()) during.push_back({i, ws[0]});
		}

	// Referencia: en orden, cada segmento en el momento de su entrega.
	std::memcpy(g_mem, init.data(), kMem);
	for (const auto& d: during) Apply({d.w}); // (antes de cualquier entrega)
	std::vector<uint64_t> ref;
	for (size_t s = 0; s < segs.size(); ++s) Apply(before[s]), InOrder(ops, segs[s].first, segs[s].second, ref);

	// Especulativa: el trabajador traduce todo (etiquetas al diario, no a memoria).
	std::memcpy(g_mem, init.data(), kMem);
	State st;
	Libs::Graphics::Spec::t_track_values = track;
	std::vector<std::vector<uint64_t>> spec_out(segs.size());
	size_t                             refused_at = segs.size();
	{
		uint64_t h = 0;
		size_t   s = 0, di = 0;
		for (size_t i = 0; i < ops.size() && refused_at == segs.size(); ++i) {
			const auto& op = ops[i];
			const auto  at = Addr(op.off);
			if (op.kind != OpKind::ReadBacking)
				while (di < during.size() && during[di].op == i) Apply({during[di++].w});
			if (op.kind == OpKind::ReadBacking) {
				// (SpeculationReadsClean + TryReadBackingToHost: nota, luego copia)
				if (st.JournalIntersects(at, op.size)) {
					refused_at = s;
					break;
				}
				st.NoteCleanRead(at, op.size);
				while (di < during.size() && during[di].op == i) Apply({during[di++].w});
				std::vector<uint8_t> tmp(op.size);
				std::memcpy(tmp.data(), g_mem + op.off, op.size);
				h = Mix(h, Libs::Graphics::Spec::RingHash(tmp.data(), op.size));
			} else if (op.kind == OpKind::ReadJournaled) {
				std::vector<uint32_t> w(op.size / 4);
				if (!st.ReadJournaled(at, static_cast<uint32_t>(w.size()), w.data())) {
					refused_at = s;
					break;
				}
				h = Mix(h, Libs::Graphics::Spec::RingHash(reinterpret_cast<const uint8_t*>(w.data()), op.size));
			} else if (op.kind == OpKind::Label) {
				st.Journal(at, op.value, 4);
			} else if (op.kind == OpKind::Draw) {
				spec_out[s].push_back(h), h = 0;
			} else {
				st.CloseSegment(0), ++s, h = 0;
			}
		}
		for (; di < during.size(); ++di) Apply({during[di].w});
	}
	for (const auto& v: st.clean_vals) t.pieces_over += v.bytes > State::MaxCleanVal ? 1 : 0;
	t.runs += st.clean_vals.size();
	for (size_t i = 0; i < ops.size(); ++i) t.reads += ops[i].kind == OpKind::ReadBacking || ops[i].kind == OpKind::ReadJournaled;
	// Entrega en orden.
	std::vector<uint64_t> got;
	for (size_t s = 0; s < segs.size(); ++s) {
		Apply(before[s]);
		const bool ok = s < refused_at && s < st.closed.size() && Libs::Graphics::Spec::CleanValsChanged(st, s) == nullptr &&
		                Libs::Graphics::Spec::ChainReadsChanged(st, s) == nullptr;
		if (!ok) {
			if (s >= refused_at) ++t.refused;
			else ++t.stops;
			for (size_t k = s; k < segs.size(); ++k) {
				if (k != s) Apply(before[k]);
				InOrder(ops, segs[k].first, segs[k].second, got);
			}
			break;
		}
		got.insert(got.end(), spec_out[s].begin(), spec_out[s].end());
		for (size_t i = segs[s].first; i < segs[s].second; ++i) // (After: sus etiquetas en orden)
			if (ops[i].kind == OpKind::Label) std::memcpy(g_mem + ops[i].off, &ops[i].value, 4);
	}
	++t.cases;
	t.draws += ref.size();
	const uint64_t d0 = t.diffs;
	if (got.size() != ref.size()) ++t.diffs;
	else
		for (size_t i = 0; i < ref.size(); ++i) t.diffs += got[i] != ref[i] ? 1 : 0;
	if (std::getenv("SIM_DEBUG") && t.diffs != d0 && track) {
		std::printf("case %llu: sizes %zu/%zu segs %zu closed %zu refused %zu vals %zu unhashed %zu\n", (unsigned long long)t.cases,
		            got.size(), ref.size(), segs.size(), st.closed.size(), refused_at, st.clean_vals.size(), st.unhashed_from);
		for (size_t i = 0; i < ref.size() && i < got.size(); ++i) if (got[i] != ref[i]) { std::printf(" first draw %zu\n", i); break; }
		for (size_t i = 0; i < ops.size(); ++i) std::printf(" op%zu k%d off %llx size %llu\n", i, (int)ops[i].kind, (unsigned long long)ops[i].off, (unsigned long long)ops[i].size);
		for (size_t s2 = 0; s2 < st.closed.size(); ++s2) std::printf(" seg%zu vals_end %zu ops %zu-%zu out %zu\n", s2, st.closed[s2].end.clean_vals, segs[s2].first, segs[s2].second, spec_out[s2].size());
		std::exit(2);
	}
}
} // namespace

int main(int argc, char** argv) {
	const uint64_t cases = argc > 1 ? std::strtoull(argv[1], nullptr, 10) : 5000;
	const uint64_t seed  = argc > 2 ? std::strtoull(argv[2], nullptr, 10) : 1;
	int            rc    = 0;
	for (int track = 1; track >= 0; --track) {
		std::mt19937_64 rng(seed);
		Totals          t;
		for (uint64_t c = 0; c < cases; ++c) RunCase(rng, track != 0, t);
		std::printf("[modo4-sim] semilla %llu %s: casos %llu draws %llu DIFERENCIAS %llu | paradas %llu rechazos %llu "
		            "piezas>4K %llu | lecturas %llu -> comprobaciones en la entrega %llu\n",
		            static_cast<unsigned long long>(seed), track ? "ARREGLADO (t_track_values en trabajadores)" : "ANTES (sin hash)",
		            static_cast<unsigned long long>(t.cases), static_cast<unsigned long long>(t.draws),
		            static_cast<unsigned long long>(t.diffs), static_cast<unsigned long long>(t.stops),
		            static_cast<unsigned long long>(t.refused), static_cast<unsigned long long>(t.pieces_over),
		            static_cast<unsigned long long>(t.reads), static_cast<unsigned long long>(t.runs));
		if (track && (t.diffs != 0 || t.pieces_over != 0)) rc = 1;
	}
	return rc;
}
