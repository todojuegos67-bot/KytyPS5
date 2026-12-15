// (mt PROHIBIDO GRABAR, docs §24) Simulacion de la decision de barrera pura frente a la de GetBarriers.
// BarreraGen.inc lo genera tests/BarreraPuraCheck.py con el texto LITERAL de GetBarriers de 81b9911b3 (OrigFast) y de
// ahora (NewFast): in_place, la via rapida entera y la parcial, y la llamada final de in_place de la via lenta.
// Por estado aleatorio comprueba:
//  A) NewFast == OrigFast: misma salida (via rapida 1/2 o lenta), misma respuesta final, mismos contadores P7, mismas
//     llamadas a RecordedWritesNow (KYTY_MT=0 identico).
//  B) Consulta (BarrierDecision::NeedsBarrier, como la llama Image::ConsultaBarrera) frente a aplicacion: si dice "no
//     barrera", GetBarriers sale por una via rapida (sin barrera, sin cerrojo, sin epoch, sin tocar estado). Y al reves
//     sin especulacion (exacta). Con especulacion siempre "barrera".
//  C) La consulta no cambia nada: estado, subrecursos, grupo, transit_writes y contadores P7 iguales antes y despues.
// Controles (deben detectarse): K1 consulta que escribe el estado; K2 decision sin `precise`; K3 consulta que ignora los
// subrecursos.
// uso: g++ -std=c++20 -O2 -I src -I <dir de BarreraGen.inc> tests/BarreraPuraSim.cpp && ./a.out [n]
#include "graphics/host_gpu/renderer/image/barrierDecision.h"

#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <optional>
#include <random>
#include <vector>

using namespace Libs::Graphics;
using DL = uint32_t;
using DA = uint32_t;
using DS = uint32_t;

struct VulkanImageState {
	DS   pl_stage    = 0;
	DA   access_mask = 0;
	DL   layout      = 0;
	bool guest       = false;
	bool operator==(const VulkanImageState&) const = default;
};
struct Rng {
	uint32_t base_level = 0, level_count = 1, base_layer = 0, layer_count = 1;
};
struct Img {
	struct {
		VulkanImageState              state;
		std::vector<VulkanImageState> subresource_states;
	} backing;
	struct {
		struct {
			uint32_t levels = 1, layers = 1;
		} resources;
	} info;
	uint64_t transit_group  = 0;
	uint64_t transit_writes = UINT64_MAX;
};

namespace P7 {
enum { DedupeDrops, StageUncovered, DedupeUnproven, PreciseAdded, N };
inline uint64_t cnt[N];
inline bool     track = false;
inline bool     Tracking() { return track; }
inline void     Add(int i) { ++cnt[i]; }
} // namespace P7

static uint64_t g_transit_group = 0;
static bool     g_dedupe        = false;
static uint64_t g_now           = 0;
static uint64_t g_now_calls     = 0;
static bool     DedupeTransitGroups() { return g_dedupe; }
static uint64_t RecordedWritesNow() noexcept { ++g_now_calls; return g_now; }
// Etapas: bit 7 = todos los comandos; si no, cubre si `wanted` esta dentro de `previous`.
static bool StagesCover(DS previous, DS wanted) noexcept { return (previous & 0x80u) != 0 || (wanted & ~previous) == 0; }

#include "BarreraGen.inc"

struct Caso {
	Img                img;
	DL                 dl = 0;
	DA                 da = 0;
	DS                 ds = 0;
	bool               raw = false, precise = false, spec = false;
	std::optional<Rng> range;
	VulkanImageState   final_state;
	uint64_t           final_group = 0;
};

static VulkanImageState RandState(std::mt19937_64& r) {
	static const DA acc[] = {0, 1, 2, 4, 5, 8, 12};
	static const DS stg[] = {0x80, 1, 2, 3, 0x81};
	return {stg[r() % 5], acc[r() % 7], static_cast<DL>(r() % 3), (r() & 1) != 0};
}

static Caso RandCaso(std::mt19937_64& r) {
	Caso c;
	auto& i                     = c.img;
	i.info.resources.levels     = 1 + r() % 3;
	i.info.resources.layers     = 1 + r() % 3;
	i.backing.state             = RandState(r);
	const uint32_t total        = i.info.resources.levels * i.info.resources.layers;
	const uint32_t sub_mode     = r() % 4; // vacio, entero, corto, entero igual a `state`
	if (sub_mode == 1 || sub_mode == 2) {
		const uint32_t n = sub_mode == 2 ? r() % total : total;
		for (uint32_t k = 0; k < n; ++k) i.backing.subresource_states.push_back(r() % 3 ? i.backing.state : RandState(r));
	} else if (sub_mode == 3) {
		i.backing.subresource_states.assign(total, i.backing.state);
	}
	g_transit_group = (r() % 3) ? 7 + r() % 2 : 0;
	i.transit_group = r() % 3 == 0 ? 0 : 7 + r() % 2;
	g_now           = r() % 3 == 0 ? UINT64_MAX : 5;
	i.transit_writes = r() % 3 == 0 ? UINT64_MAX : 4 + r() % 2;
	g_dedupe        = (r() & 1) != 0;
	P7::track       = (r() & 1) != 0;
	// Destino: a menudo igual al estado para llegar a las vias rapidas.
	const auto d = r() % 3 ? i.backing.state : RandState(r);
	c.dl = d.layout, c.da = d.access_mask, c.ds = r() % 2 ? d.pl_stage : RandState(r).pl_stage;
	c.raw = (r() % 4) == 0, c.precise = (r() & 1) != 0, c.spec = (r() % 6) == 0;
	if (r() % 3) {
		Rng g;
		g.base_level  = r() % (i.info.resources.levels + 1);
		g.level_count = r() % (i.info.resources.levels + 1);
		g.base_layer  = r() % (i.info.resources.layers + 1);
		g.layer_count = r() % (i.info.resources.layers + 1);
		c.range       = g;
	}
	c.final_state = r() % 2 ? i.backing.state : RandState(r);
	c.final_group = r() % 2 ? i.transit_group : g_transit_group;
	return c;
}

struct Salida {
	int      via = 0, fin = -1;
	uint64_t p7[P7::N] {};
	uint64_t now_calls = 0;
	bool     operator==(const Salida& o) const {
        if (via != o.via || fin != o.fin || now_calls != o.now_calls) return false;
        for (int k = 0; k < P7::N; ++k)
            if (p7[k] != o.p7[k]) return false;
        return true;
	}
};

template <bool New>
static Salida Aplica(Caso c) { // copia: la aplicacion no toca el caso
	for (auto& x : P7::cnt) x = 0;
	g_now_calls = 0;
	// Lo que GetBarriers calcula antes de los bloques (mismas expresiones que image.cpp).
	const bool partial = c.range && (c.range->base_level != 0 || c.range->level_count != c.img.info.resources.levels ||
	                                 c.range->base_layer != 0 || c.range->layer_count != c.img.info.resources.layers);
	const bool guest   = g_transit_group != 0;
	int        dummy   = 0;
	const void* entry  = c.spec ? &dummy : nullptr;
	Salida s;
	s.via = New ? NewFast(c.img, c.dl, c.da, c.ds, 12u, guest, c.raw, c.precise, partial, entry, c.range, s.fin, c.final_state,
	                      c.final_group)
	            : OrigFast(c.img, c.dl, c.da, c.ds, 12u, guest, c.raw, c.precise, partial, entry, c.range, s.fin,
	                       c.final_state, c.final_group);
	for (int k = 0; k < P7::N; ++k) s.p7[k] = P7::cnt[k];
	s.now_calls = g_now_calls;
	return s;
}

// La consulta como la hace Image::ConsultaBarrera (Spec::Current() != nullptr => true antes). Variante de control:
// 0 = la buena, 1 = K1 (escribe el estado), 2 = K2 (sin precise), 3 = K3 (ignora los subrecursos).
static bool Consulta(Caso& c, int variante) {
	if (c.spec) return true;
	const bool partial = c.range && (c.range->base_level != 0 || c.range->level_count != c.img.info.resources.levels ||
	                                 c.range->base_layer != 0 || c.range->layer_count != c.img.info.resources.layers);
	const bool guest   = g_transit_group != 0;
	BarrierDecision::Ctx ctx {guest, g_transit_group, c.raw, DedupeTransitGroups(), variante == 2 ? false : c.precise, false,
	                          partial, c.img.transit_writes};
	static const std::vector<VulkanImageState> vacio;
	const auto& subs = variante == 3 ? vacio : c.img.backing.subresource_states;
	const bool  need = BarrierDecision::NeedsBarrier(c.img.backing.state, subs, c.img.transit_group,
	                                                 c.img.info.resources.layers, partial ? c.range->base_level : 0,
	                                                 partial ? c.range->level_count : 0, partial ? c.range->base_layer : 0,
	                                                 partial ? c.range->layer_count : 0, c.dl, c.da, c.ds, DA {12u}, ctx,
	                                                 StagesCover, RecordedWritesNow);
	if (variante == 1 && !need) c.img.backing.state.layout = c.dl + 1;
	return need;
}

struct Res {
	uint64_t a = 0, b = 0, cc = 0, rapidas = 0, consultas_no = 0;
};

static Res Corre(uint64_t n, uint64_t semilla, int variante) {
	std::mt19937_64 r(semilla);
	Res             res;
	for (uint64_t k = 0; k < n; ++k) {
		Caso c = RandCaso(r);
		const auto so = Aplica<false>(c);
		if (variante == 0) {
			const auto sn = Aplica<true>(c);
			if (!(so == sn)) ++res.a;
		}
		// C) la consulta no cambia nada.
		const Caso antes = c;
		for (auto& x : P7::cnt) x = 0;
		const bool need = Consulta(c, variante);
		bool       igual = c.img.backing.state == antes.img.backing.state &&
		             c.img.backing.subresource_states == antes.img.backing.subresource_states &&
		             c.img.transit_group == antes.img.transit_group && c.img.transit_writes == antes.img.transit_writes;
		for (auto x : P7::cnt) igual = igual && x == 0;
		if (!igual) ++res.cc;
		// B) consulta frente a aplicacion.
		const bool rapida = so.via == 1 || so.via == 2;
		res.rapidas += rapida;
		res.consultas_no += !need;
		if ((!need && !rapida) || (!antes.spec && need && rapida)) ++res.b;
		if (antes.spec && !need) ++res.b;
		if (variante == 2 && c.precise) { // K2: la decision sin precise frente a la de verdad
			Caso d = antes;
			if (Consulta(d, 0) != need) ++res.a;
		}
	}
	return res;
}

int main(int argc, char** argv) {
	const uint64_t n  = argc > 1 ? std::strtoull(argv[1], nullptr, 10) : 3000000;
	bool           ok = true;
	for (uint64_t semilla : {1ull, 2ull, 3ull}) {
		const auto r = Corre(n, semilla, 0);
		std::printf("semilla %llu: %llu estados, A distintos %llu, B consulta!=aplicacion %llu, C consulta con efectos %llu "
		            "(vias rapidas %llu, consultas 'no barrera' %llu)\n",
		            (unsigned long long)semilla, (unsigned long long)n, (unsigned long long)r.a, (unsigned long long)r.b,
		            (unsigned long long)r.cc, (unsigned long long)r.rapidas, (unsigned long long)r.consultas_no);
		ok = ok && r.a == 0 && r.b == 0 && r.cc == 0 && r.rapidas > n / 20 && r.consultas_no > n / 20;
	}
	const auto k1 = Corre(n / 10, 9, 1);
	const auto k2 = Corre(n / 10, 9, 2);
	const auto k3 = Corre(n / 10, 9, 3);
	std::printf("controles: K1 (consulta escribe estado) detectados %llu; K2 (sin precise) %llu; K3 (ignora subrecursos) %llu\n",
	            (unsigned long long)k1.cc, (unsigned long long)(k2.a + k2.b), (unsigned long long)k3.b);
	ok = ok && k1.cc > 0 && (k2.a + k2.b) > 0 && k3.b > 0;
	std::printf("RESULTADO: %s\n", ok ? "OK" : "FALLO");
	return ok ? 0 : 1;
}
