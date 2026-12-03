#pragma once
// (tabla-gemela) KYTY_TABLA_GEMELA=1 (off by default; only "1" turns it on): the arrival hitches at a world's entry.
//
// Ghidra (eboot 1.07): Shader::Factory 0xb8f0d0 (PS5Shader.cpp) -> 0xb8ec80 allocates GPU memory for every Shader
// resource the game loads (heap 0x7f9cf0, 256-aligned) and memcpys each program's code and data into it (one copy per
// resource: per material and per world package), then registers it (0x1d0a530); ShaderList::Factory 0x97d780 / 0x97d860
// resolves a package's shader list to those resources. The same binary therefore runs from many addresses at once
// (log 20261203-071038-260: VS 0x7833ddbaf675c1c3 at 0x39fd3ac00, 0x3db277000, 0x39ff29d00, 0x26c8bf100 in one burst;
// 3551 of 4691 table pairs of the session were the same hashes as a pair learned before, 90-100 % at the later arrivals).
// The table path keys a pair by its shaders' ADDRESSES and a draw state by registers that hold them (es/gs/ps data_addr),
// so every copy was learned again from zero: a store per pair and state (its draw down the normal path, ~60-140 us) and
// the pair's other draws deferred to native records or the normal path, 1000-2400 of them in the arrival frame
// (table_store_variant), 42-60 ms frames with the render thread busy.
//
// With it on, a new pair's draw under a state it has no variant for adopts what a TWIN learned: a pair with the same
// shader hashes (vertex, its NGG back stage, pixel) and start-instance SGPR whose variant for the same state - the
// state key computed with the twin's addresses in place of ours, every other register the same - has its pipeline and
// whose captured draw state is in the catalog. The draw's programs are asked for as TableStore asks (the same call, the
// same export mapping and portable formats) and must be the twin's very programs; then the pair takes them, the twin's
// pipeline (made from the same programs and state: the same pipeline) and a copy of the twin's draw state, and the draw
// is drawn the table way at once: no store, no normal-path draw, nothing waits. Anything that does not match leaves the
// draw to the store as before. A [gemela] line every 5 s and one per arrival frame (>= 32 adoptions) with the ms avoided.
#include <atomic>
#include <chrono>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string_view>
#include <xxhash.h>

namespace TablaGemela {

inline bool On() {
	static const bool on = [] {
		const char* value = std::getenv("KYTY_TABLA_GEMELA");
		const bool  is    = value != nullptr && std::string_view(value) == "1";
		std::printf("[gemela] %s (KYTY_TABLA_GEMELA=%s): %s\n", is ? "ON" : "off", is ? "1" : "0",
		            is ? "un par de shaders nuevo (otra copia del mismo shader en otra direccion) toma lo aprendido por su gemelo: "
		                 "sin store ni draw por la ruta normal al llegar a un mundo"
		               : "cada copia de un shader se aprende desde cero (store por par y estado), como antes");
		std::fflush(stdout);
		return is;
	}();
	return on;
}

// The draw state key's context + user configuration hash, as NativeXprStateKey last computed it on this thread.
inline thread_local uint64_t t_cfg_hash = 0;

// The registers' bytes as hashed, with their first word (data_addr) moved from one copy's address to the other's.
template <typename Regs>
inline uint64_t HashRegsAt(const Regs& regs, uint64_t seed, const uint64_t (&from)[3], const uint64_t (&to)[3]) {
	static_assert(sizeof(Regs) >= sizeof(uint64_t));
	alignas(8) unsigned char bytes[sizeof(Regs)];
	std::memcpy(bytes, &regs, sizeof(Regs));
	uint64_t address = 0;
	std::memcpy(&address, bytes, sizeof(address));
	if (address != 0)
		for (int i = 0; i < 3; ++i)
			if (from[i] != 0 && address == from[i]) {
				address = to[i];
				break;
			}
	std::memcpy(bytes, &address, sizeof(address));
	return XXH3_64bits_withSeed(bytes, sizeof(Regs), seed);
}

// NativeXprStateKey's tail (after the context and configuration hash), the shader addresses `from` (es, gs, ps) read as
// `to`: with from == to it is the key itself (TableTry checks that before trusting it).
template <typename Vs, typename Ps>
inline uint64_t StateKeyAs(uint64_t cfg_hash, const Vs& vs, const Ps& ps, const uint64_t (&from)[3], const uint64_t (&to)[3]) {
	auto hash = cfg_hash;
	hash      = HashRegsAt(vs.es_regs, hash, from, to);
	hash      = HashRegsAt(vs.ls_regs, hash, from, to);
	hash      = HashRegsAt(vs.hs_regs, hash, from, to);
	hash      = HashRegsAt(vs.gs_regs, hash, from, to);
	hash      = HashRegsAt(ps.ps_regs, hash, from, to);
	for (const auto* sgprs: {&vs.hs_user_sgpr, &vs.gs_user_sgpr, &ps.ps_user_sgpr}) {
		hash = XXH3_64bits_withSeed(sgprs->type, sizeof(sgprs->type), hash);
		hash = XXH3_64bits_withSeed(&sgprs->count, sizeof(sgprs->count), hash);
	}
	return hash;
}

inline uint64_t TwinKey(uint64_t vs_hash, uint64_t gs_hash, uint64_t ps_hash, int64_t start_instance) {
	const uint64_t words[4] = {vs_hash, gs_hash, ps_hash, static_cast<uint64_t>(start_instance)};
	return XXH3_64bits(words, sizeof(words));
}

inline int64_t NowNs() {
	return std::chrono::duration_cast<std::chrono::nanoseconds>(std::chrono::steady_clock::now().time_since_epoch()).count();
}

// Adoptions and why the others went to the store.
enum Reason { Adopted, NoTwin, NoVariant, NoState, Programs, Pending, KeyCheck, Reasons };
inline std::atomic<uint64_t> g_count[Reasons] {};
inline std::atomic<uint64_t> g_adopt_us {0};

// The store an adoption avoided: its normal-path draw and body, as tiron1 measured them this session (KYTY_TIRON1=1),
// else ~61 us (log 20261124-120220-003: 1536 ms of store draws and 131 ms of bodies for ~27K stores).
inline double StoreUs(uint64_t stores, uint64_t store_us) {
	return stores >= 32 ? static_cast<double>(store_us) / static_cast<double>(stores) : 61.0;
}

// The arrival frame's line: once a frame closes with >= 32 adoptions (at most 200 lines a session).
struct FrameTally {
	uint64_t frame = 0, adoptions = 0, adopt_ns = 0, refused = 0;
};
inline thread_local FrameTally t_frame;
inline std::atomic<uint32_t>   g_frame_lines {0};

inline void FrameLine(uint64_t frame, uint64_t stores, uint64_t store_us) {
	auto& t = t_frame;
	if (t.frame == frame) return;
	if (t.adoptions >= 32 && g_frame_lines.fetch_add(1, std::memory_order_relaxed) < 200) {
		const double each  = StoreUs(stores, store_us);
		const double spent = static_cast<double>(t.adopt_ns) / 1e6;
		const double saved = static_cast<double>(t.adoptions) * each / 1000.0;
		std::printf("[gemela] llegada: fotograma %llu: %llu pares/estados tomados de su gemelo en %.2f ms (sin gemelo valido: "
		            "%llu, al store como antes) | stores evitados %llu x %.0f us = %.1f ms del hilo de render | neto %.1f ms "
		            "evitados en el fotograma de llegada\n",
		            static_cast<unsigned long long>(t.frame), static_cast<unsigned long long>(t.adoptions), spent,
		            static_cast<unsigned long long>(t.refused), static_cast<unsigned long long>(t.adoptions), each, saved,
		            saved - spent);
		std::fflush(stdout);
	}
	t = {.frame = frame};
}

inline void Line(uint64_t stores, uint64_t store_us) {
	static int64_t  last_ns = 0;
	static uint64_t last[Reasons + 1] {};
	const auto      now = NowNs();
	if (last_ns != 0 && now - last_ns < 5000000000LL) return;
	uint64_t cur[Reasons + 1];
	for (int i = 0; i < Reasons; ++i) cur[i] = g_count[i].load(std::memory_order_relaxed);
	cur[Reasons] = g_adopt_us.load(std::memory_order_relaxed);
	if (last_ns != 0) {
		uint64_t d[Reasons + 1];
		for (int i = 0; i <= Reasons; ++i) d[i] = cur[i] - last[i];
		if (d[Adopted] + d[NoTwin] + d[NoVariant] + d[NoState] + d[Programs] + d[Pending] + d[KeyCheck] != 0) {
			const double each = StoreUs(stores, store_us);
			std::printf("[gemela] 5 s: tomados de su gemelo %llu (%.1f ms) | al store como antes: sin gemelo %llu, gemelo sin ese "
			            "estado %llu, estado no capturado %llu, programas distintos %llu, compilando %llu, clave %llu | stores "
			            "evitados ~%.1f ms del hilo de render (%.0f us cada uno)\n",
			            static_cast<unsigned long long>(d[Adopted]), static_cast<double>(d[Reasons]) / 1000.0,
			            static_cast<unsigned long long>(d[NoTwin]), static_cast<unsigned long long>(d[NoVariant]),
			            static_cast<unsigned long long>(d[NoState]), static_cast<unsigned long long>(d[Programs]),
			            static_cast<unsigned long long>(d[Pending]), static_cast<unsigned long long>(d[KeyCheck]),
			            static_cast<double>(d[Adopted]) * each / 1000.0 - static_cast<double>(d[Reasons]) / 1000.0, each);
			std::fflush(stdout);
		}
	}
	for (int i = 0; i <= Reasons; ++i) last[i] = cur[i];
	last_ns = now;
}

// --- Compute dispatches (KYTY_TABLA_GEMELA_CS=1, off by default; only "1" turns it on) ---------------------------------
// A dispatch shader's copy at a new address went the normal way twice (TableDispatch takes a shader only from its second
// normal-path sighting: TableDispatchSeen), each evaluating its resource tables in full. With it on, the copy's SECOND
// dispatch goes the table way at once when a twin - the same code hash and the same dispatch words but the address -
// already went the table way (its program and pipeline made, never refused) and no copy of that code was ever taken by
// a special path (linear copy, clears): its own program is made as before and must be the twin's very program, else the
// dispatch goes the normal way as before. The first dispatch of every copy still goes the normal way (special paths).
inline bool OnCs() {
	static const bool on = [] {
		const char* value = std::getenv("KYTY_TABLA_GEMELA_CS");
		const bool  is    = value != nullptr && std::string_view(value) == "1";
		std::printf("[gemela] compute %s (KYTY_TABLA_GEMELA_CS=%s): %s\n", is ? "ON" : "off", is ? "1" : "0",
		            is ? "la copia nueva de un compute shader va por tabla desde su 2o dispatch si su gemelo ya iba (1 dispatch "
		                 "por la ruta normal en vez de 2)"
		               : "cada copia de un compute shader pasa 2 dispatches por la ruta normal antes de la tabla, como antes");
		std::fflush(stdout);
		return is;
	}();
	return on;
}
inline uint64_t TwinKeyCs(uint64_t cs_hash, uint64_t w1, uint64_t w2, uint64_t w3) {
	const uint64_t words[5] = {0xC5C5C5C5ull, cs_hash, w1, w2, w3};
	return XXH3_64bits(words, sizeof(words));
}
enum CsReason { CsAdopted, CsNoTwin, CsSpecial, CsProgram, CsPending, CsReasons };
inline std::atomic<uint64_t> g_cs_count[CsReasons] {};
// The normal-path dispatches still made to learn a copy (first sightings): from TableDispatch's refusal to the next table
// try on this thread (TableTry / TableDispatch) - their cost, measured in this session, is what an adoption avoids.
inline thread_local int64_t   t_cs_normal_begin = 0;
inline std::atomic<uint64_t>  g_cs_normal_n {0}, g_cs_normal_us {0};
inline thread_local uint64_t  t_cs_frame = 0, t_cs_frame_adopted = 0;
inline std::atomic<uint32_t>  g_cs_frame_lines {0};
inline void CsNormalBegin() {
	t_cs_normal_begin = NowNs();
}
inline void CsNormalEnd() {
	if (t_cs_normal_begin == 0) return;
	const auto ns     = NowNs() - t_cs_normal_begin;
	t_cs_normal_begin = 0;
	if (ns > 0 && ns < 50000000) {
		g_cs_normal_n.fetch_add(1, std::memory_order_relaxed);
		g_cs_normal_us.fetch_add(static_cast<uint64_t>(ns / 1000), std::memory_order_relaxed);
	}
}
inline double CsNormalUs() {
	const auto n = g_cs_normal_n.load(std::memory_order_relaxed);
	return n != 0 ? static_cast<double>(g_cs_normal_us.load(std::memory_order_relaxed)) / static_cast<double>(n) : 0.0;
}
// Once a frame closes with >= 16 compute adoptions: the arrival frame's line (at most 200 a session).
inline void CsFrame(uint64_t frame) {
	if (t_cs_frame == frame) return;
	if (t_cs_frame_adopted >= 16 && g_cs_frame_lines.fetch_add(1, std::memory_order_relaxed) < 200) {
		const double each = CsNormalUs();
		std::printf("[gemela] llegada compute: fotograma %llu: %llu dispatches por tabla desde su 2o dispatch (gemelo) | "
		            "dispatches por la ruta normal evitados %llu x %.0f us (medido) = %.1f ms del hilo de render evitados\n",
		            static_cast<unsigned long long>(t_cs_frame), static_cast<unsigned long long>(t_cs_frame_adopted),
		            static_cast<unsigned long long>(t_cs_frame_adopted), each,
		            static_cast<double>(t_cs_frame_adopted) * each / 1000.0);
		std::fflush(stdout);
	}
	t_cs_frame         = frame;
	t_cs_frame_adopted = 0;
}
inline void LineCs() {
	static int64_t  last_ns = 0;
	static uint64_t last[CsReasons] {};
	const auto      now = NowNs();
	if (last_ns != 0 && now - last_ns < 5000000000LL) return;
	uint64_t cur[CsReasons], d[CsReasons], any = 0;
	for (int i = 0; i < CsReasons; ++i) cur[i] = g_cs_count[i].load(std::memory_order_relaxed), d[i] = cur[i] - last[i], any |= d[i];
	if (last_ns != 0 && any != 0) {
		const double each = CsNormalUs();
		std::printf("[gemela] compute 5 s: por tabla desde su 2o dispatch %llu (~%.1f ms evitados, %.0f us cada dispatch normal "
		            "medido) | como antes: sin gemelo %llu, codigo de ruta especial %llu, programa distinto %llu, compilando %llu\n",
		            static_cast<unsigned long long>(d[CsAdopted]), static_cast<double>(d[CsAdopted]) * each / 1000.0, each,
		            static_cast<unsigned long long>(d[CsNoTwin]), static_cast<unsigned long long>(d[CsSpecial]),
		            static_cast<unsigned long long>(d[CsProgram]), static_cast<unsigned long long>(d[CsPending]));
		std::fflush(stdout);
	}
	for (int i = 0; i < CsReasons; ++i) last[i] = cur[i];
	last_ns = now;
}

} // namespace TablaGemela
