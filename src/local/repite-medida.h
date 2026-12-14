#pragma once
// (repite-medida, 12-14) KYTY_REPITE_MEDIDA=1 (SOLO MEDIDA, apagado por defecto: una carga de un static por gancho).
// Fase 1 de "traducir una vez y repetir": cuanto de lo que el hilo de render / los trabajadores del modo 4 traducen cada
// fotograma de la DCB (cola 0) es IGUAL al del fotograma anterior en la misma posicion, y por que no lo es.
// Unidad ("trozo"): un segmento de un trabajador del modo 4 (entre huecos / cortes, Speculation::Translate) contado en la
// entrega cuando se envia (CommitSegments, en el orden del juego), o lo que el hilo de render traduce de la DCB entre dos
// de esos segmentos (huecos, re-traduccion tras una parada, o la DCB entera sin el modo 4). Posicion = su ordinal en el
// fotograma (FrameBoundary a FrameBoundary).
// Dos huellas por trozo, hechas de componentes (cada una un hash de 64 bits):
//   (b) ESTRUCTURAL: paquetes (cabeceras = opcode + longitud), registros directos que no son user data (offset + valor),
//       contenido de las tablas *_REG_INDIRECT sin los user data, programas de cada draw/dispatch de tabla (direcciones de
//       VS/PS + hash del programa + estado de la variante), descriptores (palabras T#/S# del conjunto de imagenes) y
//       cuentas (dims de dispatch directo, cuenta de DRAW_INDEX_AUTO, palabras de control de los draws).
//   (a) EXACTA: lo anterior + valores de user data (SET_SH_REG y tablas SH), contenido de los bloques de tabla que lee cada
//       draw/dispatch (incluye las direcciones de las copias del anillo) y el resto de palabras de los paquetes
//       (direcciones de tablas/argumentos/etiquetas, referencias de esperas, NOP propios).
// Cada 5 s una linea [repite]: % de draws+dispatches en trozos repetidos segun (a) y (b), contra el fotograma anterior
// (1f) y contra cualquiera de los 3 anteriores en esa posicion (3f), ms/fotograma de traduccion de esos trozos, y los
// motivos de no repeticion mas frecuentes.
#include <algorithm>
#include <array>
#include <chrono>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <mutex>
#include <unordered_set>
#include <utility>
#include <vector>

namespace Repite {

[[nodiscard]] inline bool On() {
	static const bool on = [] {
		const char* v = std::getenv("KYTY_REPITE_MEDIDA");
		return v != nullptr && v[0] == '1' && v[1] == '\0';
	}();
	return on;
}

enum Comp : uint32_t {
	SPm4,  // cabeceras de paquete (opcode + longitud)
	SRegs, // registros directos que no son user data
	STabla, // tablas *_REG_INDIRECT (CX / UC enteras, SH sin user data)
	SProg, // programas + estado de la variante de cada draw/dispatch de tabla
	SDesc, // palabras T#/S# (descriptores de imagen)
	SCnt,  // cuentas / dims / control de draws y dispatches
	EUd,   // valores de user data (directos y de tablas SH)
	EBloq, // contenido de los bloques de tabla (incluye direcciones del anillo)
	EDir,  // resto de palabras de paquetes (direcciones, etiquetas, referencias)
	NComp
};
inline constexpr uint32_t NStruct = EUd;
inline constexpr const char* Names[NComp] = {"paquetes", "registros", "tablas-reg", "programas", "descriptores",
                                             "cuentas", "user-data", "bloques", "direcciones"};

struct Acc {
	std::array<uint64_t, NComp> c {};
	uint32_t                    draws = 0, dispatches = 0;
	uint64_t                    ns    = 0;
	const uint32_t*             last  = nullptr; // (un paquete suspendido y reanudado se cuenta una vez)
	bool                        any   = false;
	void Reset() { *this = Acc {}; }
};
struct Rec {
	std::array<uint64_t, NComp> c {};
	uint32_t                    draws = 0, dispatches = 0;
	uint64_t                    ns     = 0;
	bool                        worker = false;
	[[nodiscard]] uint64_t Exact() const {
		uint64_t h = 0x9e3779b97f4a7c15ull;
		for (const auto v: c) h = (h ^ v) * 0xff51afd7ed558ccdull, h ^= h >> 29u;
		return h;
	}
	// (c) Todo menos los bloques de tabla (que llevan direcciones del anillo del EMULADOR): lo que el juego da igual. Si (c)
	// repite, con sitios fijos por posicion para bloques y copias del anillo el comando grabado seria el mismo (fase 2 A).
	[[nodiscard]] uint64_t Game() const {
		uint64_t h = 0x9e3779b97f4a7c15ull;
		for (uint32_t i = 0; i < NComp; ++i)
			if (i != EBloq) h = (h ^ c[i]) * 0xff51afd7ed558ccdull, h ^= h >> 29u;
		return h;
	}
	[[nodiscard]] uint64_t Struct() const {
		uint64_t h = 0x9e3779b97f4a7c15ull;
		for (uint32_t i = 0; i < NStruct; ++i) h = (h ^ c[i]) * 0xff51afd7ed558ccdull, h ^= h >> 29u;
		return h;
	}
};

// El acumulador del hilo (null: este hilo no traduce ahora un trozo de la DCB).
inline thread_local Acc* t_acc = nullptr;
// El del hilo de render, para la DCB que traduce (GuestGpu::Process de la cola 0).
inline thread_local Acc t_render;

inline void Mix(uint32_t comp, uint64_t v) {
	auto& h = t_acc->c[comp];
	h       = (h ^ v) * 0x9e3779b97f4a7c15ull;
	h ^= h >> 31u;
	t_acc->any = true;
}
inline void MixSpan(uint32_t comp, const uint32_t* p, size_t n) {
	for (size_t i = 0; i < n; ++i) Mix(comp, p[i]);
	Mix(comp, n);
}

// SH: user data de PS/VS/GS/ES/HS/LS (0x0C..0x2B de cada bloque de 0x40), sus ADDR_LO/HI (2, 3) y COMPUTE_USER_DATA.
[[nodiscard]] inline bool UserDataSh(uint32_t offset) {
	if (offset < 0x200u) {
		const uint32_t o = offset & 0x3fu;
		return (o >= 0x0Cu && o <= 0x2Bu) || o == 2u || o == 3u;
	}
	return offset >= 0x240u && offset <= 0x24Fu;
}

// Cada paquete que el procesador recorre (ProcessPm4), con el acumulador del hilo puesto.
inline void Packet(const uint32_t* p, uint32_t remaining) {
	auto* a = t_acc;
	if (a == nullptr || p == a->last) return;
	a->last          = p;
	const uint32_t h = p[0];
	if ((h >> 30u) != 3u || h == 0x80000000u) return Mix(SPm4, h);
	const uint32_t len = std::min<uint32_t>(((h >> 16u) & 0x3fffu) + 2u, remaining);
	const uint32_t op  = (h >> 8u) & 0xffu;
	Mix(SPm4, h);
	if (len < 2) return;
	const uint32_t* body = p + 1;
	const uint32_t  n    = len - 1;
	switch (op) {
		case 0x76: { // SET_SH_REG: offset + valores consecutivos
			const uint32_t base = body[0] & 0xffffu;
			Mix(SRegs, body[0]);
			for (uint32_t i = 1; i < n; ++i) {
				const uint32_t off = base + i - 1;
				if (UserDataSh(off)) Mix(EUd, body[i]);
				else Mix(SRegs, (uint64_t {off} << 32u) | body[i]);
			}
			return;
		}
		case 0x69: case 0x68: case 0x79: case 0x7A: case 0x78: // SET_CONTEXT/CONFIG/UCONFIG/QUEUE_REG
			return MixSpan(SRegs, body, n);
		case 0x63: case 0x64: case 0x9F: // *_REG_INDIRECT: direccion = dato; tamano = estructura (contenido: Table*)
			MixSpan(EDir, body, std::min<uint32_t>(n, 2u));
			if (n > 2) MixSpan(SPm4, body + 2, n - 2);
			return;
		case 0x15: // DISPATCH_DIRECT
		case 0x2D: // DRAW_INDEX_AUTO
			++(op == 0x15 ? a->dispatches : a->draws);
			return MixSpan(SCnt, body, n);
		case 0x16: // DISPATCH_INDIRECT: desplazamiento de los argumentos = dato
			++a->dispatches;
			Mix(EDir, body[0]);
			if (n > 1) MixSpan(SCnt, body + 1, n - 1);
			return;
		case 0x24: case 0x25: case 0x2C: case 0x38: // DRAW_(INDEX_)INDIRECT(_MULTI): desplazamiento = dato
			++a->draws;
			Mix(EDir, body[0]);
			if (n > 1) MixSpan(SCnt, body + 1, n - 1);
			return;
		case 0x27: // DRAW_INDEX_2: max, direccion lo/hi, cuenta, iniciador
			++a->draws;
			Mix(SCnt, body[0]);
			MixSpan(EDir, body + 1, std::min<uint32_t>(n - 1, 2u));
			if (n > 3) MixSpan(SCnt, body + 3, n - 3);
			return;
		case 0x35: // DRAW_INDEX_OFFSET_2
			++a->draws;
			return MixSpan(SCnt, body, n);
		default: return MixSpan(EDir, body, n);
	}
}

// Tablas *_REG_INDIRECT (los manejadores, tras sincronizar la memoria): pares (offset, valor). sh: offsets normalizados.
template <typename Normalize>
inline void Table(bool sh, const uint32_t* pairs, uint32_t count, Normalize normalize) {
	if (t_acc == nullptr || pairs == nullptr) return;
	for (uint32_t i = 0; i < count; ++i, pairs += 2) {
		if (sh && UserDataSh(normalize(pairs[0]))) {
			Mix(STabla, pairs[0]);
			Mix(EUd, pairs[1]);
		} else {
			Mix(STabla, (uint64_t {pairs[0]} << 32u) | pairs[1]);
		}
	}
	Mix(STabla, count);
}

// Un draw / dispatch de tabla con sus bloques hechos (table-xpr.inc).
inline void TableUse(uint64_t vs, uint64_t ps, uint64_t hash0, uint64_t hash1, uint64_t variant_state, const uint32_t* words,
                     size_t n_words, const uint32_t* block0, size_t n0, const uint32_t* block1, size_t n1) {
	if (t_acc == nullptr) return;
	Mix(SProg, vs), Mix(SProg, ps), Mix(SProg, hash0), Mix(SProg, hash1), Mix(SProg, variant_state);
	MixSpan(SDesc, words, n_words);
	Mix(SProg, n0), Mix(SProg, n1); // (forma de los bloques: estructura)
	MixSpan(EBloq, block0, n0);
	MixSpan(EBloq, block1, n1);
}

[[nodiscard]] inline Rec Close(Acc& a, uint64_t ns, bool worker) {
	Rec r;
	r.c          = a.c;
	r.draws      = a.draws;
	r.dispatches = a.dispatches;
	r.ns         = ns != 0 ? ns : a.ns;
	r.worker     = worker;
	a.Reset();
	return r;
}

[[nodiscard]] inline uint64_t NowNs() {
	return static_cast<uint64_t>(
	    std::chrono::duration_cast<std::chrono::nanoseconds>(std::chrono::steady_clock::now().time_since_epoch()).count());
}

// --- El fotograma y el informe (bajo un cerrojo: la entrega puede no ser del hilo de render) ---
struct Store {
	std::mutex                       mutex;
	std::vector<Rec>                 cur;
	std::array<std::vector<Rec>, 3>  hist; // [0] el anterior
	uint32_t                         hist_n = 0;
	// Ventana
	uint64_t frames = 0, frames_cmp = 0, same_count = 0, units = 0, work = 0, draws = 0, disps = 0;
	uint64_t w_a1 = 0, w_a3 = 0, w_b1 = 0, w_b3 = 0, w_aany = 0, w_bany = 0, ns_bany = 0, w_c1 = 0, w_c3 = 0, ns_c3 = 0;
	uint64_t ns = 0, ns_render = 0, ns_a1 = 0, ns_a3 = 0, ns_b1 = 0, ns_b3 = 0;
	uint64_t units_b3 = 0;
	std::array<uint64_t, NComp + 1> why_b {}; // (por trabajo, vs anterior; [NComp] = sin posicion)
	std::array<uint64_t, NComp>     why_a {}; // (estructura igual, datos no: que datos)
	uint64_t                        t0 = 0;
};
inline Store& S() {
	static Store s;
	return s;
}

inline void PushLocked(Store& s, const Rec& r) { s.cur.push_back(r); }

// El trozo del hilo de render pendiente, como uno (antes de un segmento de trabajador y al acabar la DCB).
inline void FlushRender() {
	if (!t_render.any && t_render.draws == 0 && t_render.dispatches == 0) return t_render.Reset();
	const Rec r = Close(t_render, 0, false);
	auto&     s = S();
	std::lock_guard lock(s.mutex);
	PushLocked(s, r);
}
inline void PushWorker(const Rec& r) {
	FlushRender();
	auto&           s = S();
	std::lock_guard lock(s.mutex);
	PushLocked(s, r);
}

inline void EndFrame() {
	FlushRender();
	auto&           s = S();
	std::lock_guard lock(s.mutex);
	const uint64_t  now = NowNs();
	if (s.t0 == 0) s.t0 = now;
	++s.frames;
	const auto& p1 = s.hist[0];
	// (Sin posicion: el trozo igual en cualquier sitio de los 3 fotogramas anteriores; cortes que se mueven de sitio.)
	std::unordered_set<uint64_t> any_a, any_b;
	for (uint32_t k = 0; k < std::min<uint32_t>(s.hist_n, 3u); ++k)
		for (const auto& q: s.hist[k]) any_a.insert(q.Exact()), any_b.insert(q.Struct());
	if (s.hist_n >= 1) {
		++s.frames_cmp;
		if (p1.size() == s.cur.size()) ++s.same_count;
	}
	for (size_t i = 0; i < s.cur.size(); ++i) {
		const auto&    r = s.cur[i];
		const uint64_t w = uint64_t {r.draws} + r.dispatches;
		++s.units;
		s.work += w, s.draws += r.draws, s.disps += r.dispatches;
		s.ns += r.ns;
		if (!r.worker) s.ns_render += r.ns;
		if (s.hist_n < 1) continue;
		const uint64_t ex = r.Exact(), st = r.Struct();
		const uint64_t gm = r.Game();
		bool           a1 = false, b1 = false, a3 = false, b3 = false, c1 = false, c3 = false;
		for (uint32_t k = 0; k < std::min<uint32_t>(s.hist_n, 3u); ++k) {
			if (i >= s.hist[k].size()) continue;
			const auto& q  = s.hist[k][i];
			const bool  ea = q.Exact() == ex, eb = q.Struct() == st, ec = q.Game() == gm;
			a3 |= ea, b3 |= eb, c3 |= ec;
			if (k == 0) a1 = ea, b1 = eb, c1 = ec;
		}
		if (a1) s.w_a1 += w, s.ns_a1 += r.ns;
		if (a3) s.w_a3 += w, s.ns_a3 += r.ns;
		if (b1) s.w_b1 += w, s.ns_b1 += r.ns;
		if (b3) s.w_b3 += w, s.ns_b3 += r.ns, ++s.units_b3;
		if (c1) s.w_c1 += w;
		if (c3) s.w_c3 += w, s.ns_c3 += r.ns;
		if (any_a.count(ex) != 0) s.w_aany += w;
		if (any_b.count(st) != 0) s.w_bany += w, s.ns_bany += r.ns;
		// Motivos contra el anterior en la misma posicion (el primer componente distinto; peso = draws+dispatches, 1 si 0).
		const uint64_t ww = std::max<uint64_t>(w, 1);
		if (i >= p1.size()) {
			if (!b3) s.why_b[NComp] += ww;
		} else if (!b1) {
			for (uint32_t c = 0; c < NStruct; ++c)
				if (p1[i].c[c] != r.c[c]) {
					s.why_b[c] += ww;
					break;
				}
		} else if (!a1) {
			for (uint32_t c = NStruct; c < NComp; ++c)
				if (p1[i].c[c] != r.c[c]) s.why_a[c] += ww; // (todos los que cambian: suelen ir juntos)
		}
	}
	s.hist[2].swap(s.hist[1]);
	s.hist[1].swap(s.hist[0]);
	s.hist[0].swap(s.cur);
	s.cur.clear();
	s.hist_n = std::min<uint32_t>(s.hist_n + 1, 3u);
	if (now - s.t0 < 5'000'000'000ull || s.frames_cmp == 0) return;
	const double f   = static_cast<double>(s.frames);
	const double fc  = static_cast<double>(s.frames_cmp);
	const double wk  = static_cast<double>(std::max<uint64_t>(s.work, 1));
	const auto   pct = [&](uint64_t v) { return 100.0 * static_cast<double>(v) / wk; };
	const auto   ms  = [&](uint64_t v) { return static_cast<double>(v) / 1e6 / f; };
	std::printf("[repite] fot=%llu trozos/fot=%.1f (mismo n que el anterior %.0f%%) draws/fot=%.0f disp/fot=%.0f | "
	            "EXACTA(a) 1f %.1f%% 3f %.1f%% | JUEGO(c, a sin bloques) 1f %.1f%% 3f %.1f%% (%.2f ms) | ESTRUCTURAL(b) 1f %.1f%% 3f %.1f%% | ms/fot traduccion total %.2f (render %.2f, "
	            "trabajadores %.2f) a1 %.2f a3 %.2f b1 %.2f b3 %.2f | cualquier posicion 3f: a %.1f%% b %.1f%% (%.2f ms)\n",
	            static_cast<unsigned long long>(s.frames), static_cast<double>(s.units) / f,
	            100.0 * static_cast<double>(s.same_count) / fc, static_cast<double>(s.draws) / f,
	            static_cast<double>(s.disps) / f, pct(s.w_a1), pct(s.w_a3), pct(s.w_c1), pct(s.w_c3), ms(s.ns_c3), pct(s.w_b1), pct(s.w_b3), ms(s.ns), ms(s.ns_render),
	            ms(s.ns - s.ns_render), ms(s.ns_a1), ms(s.ns_a3), ms(s.ns_b1), ms(s.ns_b3),
	            pct(s.w_aany), pct(s.w_bany), ms(s.ns_bany));
	// Motivos (b no repite vs el anterior) y (a no repite con b igual), por peso, los 6 mayores de cada uno.
	uint64_t tb = 0, ta = 0;
	for (const auto v: s.why_b) tb += v;
	for (const auto v: s.why_a) ta += v;
	std::printf("[repite] motivos(b) peso %.0f/fot:", static_cast<double>(tb) / f);
	std::array<uint32_t, NComp + 1> ord {};
	for (uint32_t i = 0; i <= NComp; ++i) ord[i] = i;
	std::sort(ord.begin(), ord.end(), [&](uint32_t x, uint32_t y) { return s.why_b[x] > s.why_b[y]; });
	for (uint32_t k = 0; k < 6; ++k)
		if (s.why_b[ord[k]] != 0)
			std::printf(" %s %.0f%%", ord[k] == NComp ? "sin-posicion" : Names[ord[k]],
			            100.0 * static_cast<double>(s.why_b[ord[k]]) / static_cast<double>(tb));
	std::printf(" | datos que cambian con (b) igual (a no) peso %.0f/fot:", static_cast<double>(ta) / f);
	for (uint32_t c = NStruct; c < NComp; ++c)
		if (s.why_a[c] != 0) std::printf(" %s %.0f%%", Names[c], 100.0 * static_cast<double>(s.why_a[c]) / static_cast<double>(ta));
	std::printf("\n");
	std::fflush(stdout);
	// Ventana nueva (la historia de fotogramas se queda).
	s.frames = s.frames_cmp = s.same_count = s.units = s.work = s.draws = s.disps = 0;
	s.w_a1 = s.w_a3 = s.w_b1 = s.w_b3 = s.w_aany = s.w_bany = s.ns_bany = s.w_c1 = s.w_c3 = s.ns_c3 = 0;
	s.ns = s.ns_render = s.ns_a1 = s.ns_a3 = s.ns_b1 = s.ns_b3 = 0;
	s.units_b3 = 0;
	s.why_b = {};
	s.why_a = {};
	s.t0     = now;
}

// Scope del hilo de render por envio (GuestGpu::Process): con una DCB (cola 0) su acumulador puesto mientras traduce, y al
// acabar la DCB su trozo; con cualquier otro envio (ACB, flips) ninguno (nada suyo entra en la huella de la DCB).
struct DcbScope {
	Acc* prev = nullptr;
	bool on = false, dcb = false;
	explicit DcbScope(bool is_dcb): on(On()), dcb(is_dcb) {
		if (on) prev = std::exchange(t_acc, dcb ? &t_render : nullptr);
	}
	void Complete(bool complete) const {
		if (on && dcb && complete) FlushRender();
	}
	~DcbScope() {
		if (on) t_acc = prev;
	}
};
// Scope de una traduccion de trabajador (Speculation::Translate): su propio acumulador.
struct SwapScope {
	Acc* prev = nullptr;
	bool on   = false;
	SwapScope(Acc* own, bool dcb): on(own != nullptr && dcb && On()) {
		if (on) prev = std::exchange(t_acc, own), own->Reset();
		else if (On()) prev = std::exchange(t_acc, nullptr), on = true; // (una ACB: nada de lo suyo en la DCB)
	}
	~SwapScope() {
		if (on) t_acc = prev;
	}
};
// CommandProcessor::Process: una pasada de estado (KYTY_SPECULATE=4) no traduce nada (acumulador quitado); en el hilo de
// render con la DCB puesta, su tiempo va al trozo del render.
struct ProcessScope {
	Acc*     prev  = nullptr;
	uint64_t t0    = 0;
	bool     muted = false;
	explicit ProcessScope(bool state_only) {
		if (!On()) return;
		if (state_only) muted = true, prev = std::exchange(t_acc, nullptr);
		else if (t_acc == &t_render) t0 = NowNs();
	}
	~ProcessScope() {
		if (muted) t_acc = prev;
		else if (t0 != 0 && t_acc == &t_render) t_render.ns += NowNs() - t0;
	}
};

} // namespace Repite
