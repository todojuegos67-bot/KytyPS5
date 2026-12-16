// Simulacion de aceptacion del weave trasladado (DevList1454/KytyPS5-DSW, GPL-2; este archivo se distribuye bajo GPL-2).
//
// QUE EJECUTA DE VERDAD: src/local/weave.cpp tal cual (enlazado, no copiado): Start/ApplyStartGates, el hilo lector y
// los 4 workers reales (ReaderMain/WorkerMain), las parcelas (BeginParcel/PublishParcel/AbandonParcel/PassParcel, sus
// estados Free/Filling/Cut/Taken/Done/Skipped/Releasing y la liberacion), los safepoints (Hold / DrawScope), el
// registro de liberados (NoteFreed/FreedClock) y StopAll.
// QUE ES MODELO: los cuerpos (Bodies::read/make) y el turno del hilo de GPU son versiones reducidas de
// weave-reader.inc / weave-worker.inc / weave-turn.inc (esos .inc necesitan RenderExecutor, Vulkan y la memoria del
// emulador: no se pueden ejecutar fuera del PC). Siguen sus reglas: el lector corta la parcela en cada "ender"
// (dispatch, copia), publica solo con >= ShortestParcel draws y como mucho KYTY_WEAVE_CALLS llamadas; el worker hace cada
// draw dentro de un DrawScope, mira `dropped`, olvida lo cacheado cuando FreedClock se mueve, y anota la epoca de lo que
// leyo; el turno abre la parcela en su sitio del orden, espera como mucho WaitBudgetUs, empalma lo hecho si la epoca
// sigue igual, hace en serie los huecos, y hace en serie la parcela entera si el worker no llego.
// El tiempo de render (ms) sale de un modelo de eventos aparte, con 4 workers en nucleos propios (32 hilos), alimentado
// con los numeros de los logs del usuario y con los huecos/parcelas que da el flujo generado.
//
// (int-traslado-worker) LA RUTA DE TABLA DEL WORKER, DE VERDAD: cada draw del worker hace la busqueda real de
// TableTryT<Weave::Worker> (src/local/weave-tabla-worker.h, WeaveTabla::Busca: la MISMA plantilla que compila
// table-xpr.inc) sobre un catalogo de pares/variantes/estados de dibujo que el hilo de GPU cambia en orden (pares nuevos,
// stores de variantes y estados, generacion del mapa de shaders, resets de par, barridos de pares, estados reemplazados
// en su sitio), con el cerrojo real del catalogo (TejLinea::BrLock: CatalogWrite en la serie, CatalogRead en el worker)
// y el registro real de liberados (Weave::NoteFreed / FreedClock / FreedHits). Toda escritura a las estructuras de la
// serie pasa por SW(), que cuenta las hechas desde un worker. Es MODELO: el resto de la draw (evaluacion, bloques,
// grabacion) y el turno (sus pruebas: el registro de liberados y los shaders registrados desde la draw).
//
// uso: WeaveAceptacionSim [frames] [control 0-6] [semilla] [p_hueco]
//   control 0 normal; 1 sin safepoint (cambios estructurales sin Hold); 2 sin registro de liberados (el worker no mira
//   FreedClock); 3 una draw saltada sin hacer (el turno no hace un hueco); 4 el worker escribe en la serie como la ruta
//   de antes (variant_hint, used_frame); 5 el worker sin CatalogRead; 6 el turno empalma sin probar el registro de
//   liberados ni los shaders. Los controles 1-6 tienen que dar FALLO.
#include "weave.h"
#include "weave-parcel.h"
#include "weave-tabla-worker.h"
#include "tej-linea.h"

#include <algorithm>
#include <atomic>
#include <chrono>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <mutex>
#include <optional>
#include <random>
#include <thread>
#include <memory>
#include <shared_mutex>
#include <unordered_map>
#include <vector>

extern "C" {
volatile std::atomic_uint32_t kyty_local_speculate_mode {0};
volatile std::atomic_uint32_t kyty_local_speculate_threads {0};
volatile std::atomic_uint32_t kyty_local_scout_mode {1};
volatile std::atomic_uint32_t kyty_local_vulkan_recording_mode {1};
volatile std::atomic_uint32_t kyty_local_table_xpr_mode {1};
volatile std::atomic_uint32_t kyty_local_native_xpr_mode {1};
}

// ---- Flujo (DCB generada con las frecuencias de los logs) ----
enum Kind : uint32_t { KDraw = 1, KDispatch = 2, KCopy = 3, KStruct = 4 };
static uint32_t Pk(Kind k, uint32_t v) { return (uint32_t(k) << 28u) | (v & 0x0fffffffu); }
static Kind     KindOf(uint32_t p) { return Kind(p >> 28u); }
static uint32_t ValOf(uint32_t p) { return p & 0x0fffffffu; }

constexpr uint32_t Objects = 512; // pares/estados de draw del catalogo

struct Obj {
	std::atomic<uint32_t> a {0}, b {0}; // invariante a == b (un cambio estructural los escribe por separado)
	std::atomic<uint32_t> alive {1};
	uint64_t              epoch = 0;
};

static int                     g_control = 0;
static double                  g_p_hole  = 0.05;
static std::vector<uint32_t>   g_stream;              // la DCB de todos los frames
static std::vector<uint32_t>   g_frame_start;         // indice de cada frame en el flujo
static std::atomic<Obj*>       g_cat[Objects];        // catalogo (lo cambia el hilo de GPU)
static std::vector<Obj*>       g_graveyard;           // liberados (envenenados, nunca reutilizados)
static std::atomic<uint64_t>   g_torn {0}, g_uaf {0}; // errores vistos por los workers
static std::atomic<uint64_t>   g_worker_draws {0};
static std::atomic<uint32_t>   g_struct_writing {0}; // el hilo de GPU dentro de un cambio estructural
static std::atomic<uint64_t>   g_overlap {0};        // cambios estructurales vistos dentro de una draw

struct MadeRec {
	uint32_t pos;   // posicion en el flujo
	uint32_t draw;  // id de la draw
	bool     hole;
	uint32_t value; // estado leido
	Obj*     obj;
	uint64_t epoch;
	// (int-traslado-worker) la draw de tabla del worker (WeaveTabla::Busca)
	uint64_t    tvalue    = 0;
	const void* tpair     = nullptr;
	const void* tstate    = nullptr;
	uint64_t    freed_at  = 0; // FreedClock antes de la busqueda
	uint64_t    code_seen = 0; // el codigo de shader con el que la probo
	uint64_t    proved    = 0; // la generacion que probo (para el sello del turno)
};
static std::vector<MadeRec> g_made[Weave::ParcelSlots];

// Costes reales en tiempo de pared (los del modelo): la ruta de tabla 0.736 us por draw, el lector 0.257 us, el empalme
// del turno 0.15 us (supuesto).
static double g_scale = 1.0;
static void   Spin(double ns) {
	const auto end = std::chrono::steady_clock::now() + std::chrono::nanoseconds(int64_t(ns * g_scale));
	while (std::chrono::steady_clock::now() < end) asm volatile("pause");
}
static uint64_t Mix(uint64_t x) {
	x ^= x >> 33u; x *= 0xff51afd7ed558ccdull; x ^= x >> 33u; x *= 0xc4ceb9fe1a85ec53ull; x ^= x >> 33u;
	return x;
}
static bool IsHole(uint32_t draw) { return double(Mix(draw * 2654435761ull + 7) % 1000000) / 1e6 < g_p_hole; }


// ---- (int-traslado-worker) El catalogo de la ruta de tabla (TablePair / TableVariant / NativeXprDrawState reducidos) ----
constexpr uint32_t TPairs = 192, TStates = 96;
static thread_local bool       t_is_worker = false;
static std::atomic<uint64_t>   g_worker_writes {0}, g_ttorn {0}, g_tdraws_worker {0}, g_tholes {0}, g_tvalidated_serial {0};
static std::atomic<uint64_t>   g_tpaso[8] {};
// Toda escritura a una estructura de la serie: contada si la hace un worker.
template <class T>
static T& SW(T& field) {
	if (t_is_worker) g_worker_writes.fetch_add(1, std::memory_order_relaxed);
	return field;
}
struct MProgram { uint64_t shader_hash = 0; };
struct MVariant {
	uint64_t    state    = 0;
	bool        refused  = false;
	const void* pipeline = nullptr;
};
struct MPair {
	uint64_t                         vs = 0, ps = 0;
	int32_t                          start_instance = -1;
	std::array<const MProgram*, 2>   programs {};
	std::array<uint64_t, 2>          generation {};
	bool                             respecialize = false, refused = false;
	std::vector<MVariant>            variants;
	uint32_t                         variant_hint = 0;
	uint64_t                         used_frame   = 0;
};
struct MState { std::atomic<uint64_t> a {0}, b {0}; }; // invariante a == b (el reemplazo en su sitio escribe a y luego b)
struct MTable {
	std::array<uint64_t, 3>                    found_key {};
	MPair*                                     found_pair = nullptr;
	std::array<std::pair<uint64_t, MPair*>, 256> pair_cache {};
};
struct MKeys {
	uint64_t      state_key = 0, last_state_key = 0;
	const MState* last_state = nullptr;
};
using MPairs  = std::unordered_map<uint64_t, MPair>;
using MStates = std::unordered_map<uint64_t, std::unique_ptr<MState>>;
// (TSan no modela las barreras sueltas de BrLock (atomic_thread_fence: g++ lo avisa con -Wtsan) y da por carreras sus
// lecturas protegidas; para TSan se compila con -DSIM_CATALOGO_SHARED_MUTEX: el mismo protocolo con std::shared_mutex.)
#ifdef SIM_CATALOGO_SHARED_MUTEX
using CatalogLock = std::shared_mutex;
#else
using CatalogLock = TejLinea::BrLock;
#endif
static CatalogLock                      g_catalog;                 // m_catalog_mutex
// CatalogWrite: el cerrojo exclusivo, y dentro la marca de "la serie cambia el catalogo" que el worker mira al empezar y
// al acabar su draw (con CatalogRead nunca la ve).
static std::atomic<uint32_t> g_tcat_writing {0};
static std::atomic<uint64_t> g_tcat_overlap {0};
struct CatalogWrite {
	std::unique_lock<CatalogLock> lock;
	CatalogWrite(): lock(g_catalog_ref()) { g_tcat_writing.store(1, std::memory_order_seq_cst); }
	~CatalogWrite() { g_tcat_writing.store(0, std::memory_order_seq_cst); }
	static CatalogLock& g_catalog_ref();
};
static MPairs                           g_pairs;                   // OwnTable().pairs
static MStates                          g_states;                  // m_native_xpr->states
static std::atomic<uint64_t>            g_shader_gen {1};          // ShaderMapGeneration()
static std::atomic<uint64_t>            g_code[TPairs];            // el codigo de cada VS en la memoria del guest
static std::unordered_map<uint64_t, std::unique_ptr<MProgram>> g_programs; // (nunca liberados, como los compilados)
CatalogLock& CatalogWrite::g_catalog_ref() { return g_catalog; }

static uint64_t TKeyVs(uint32_t draw) { return 0x10000u + uint64_t {draw % TPairs} * 0x100u; }
static uint64_t TStateKey(uint32_t draw) { return 0x500000u + (draw / 7u) % TStates; }
static uint32_t TPairOf(uint64_t vs) { return static_cast<uint32_t>((vs - 0x10000u) / 0x100u); }
static std::array<uint64_t, 3> TPairKey(uint32_t draw) {
	const auto vs = TKeyVs(draw);
	return {vs, vs + 0x80u, uint64_t {static_cast<uint32_t>(-1)}};
}
static uint64_t THash(const std::array<uint64_t, 3>& k) { return Mix(k[0] * 31u + k[1] * 7u + k[2]); }
static const void* TPipeline(uint64_t state, uint64_t shader) { return reinterpret_cast<const void*>(Mix(state ^ (shader << 1u)) | 1u); }
static uint64_t TValue(const MPair& pair, std::size_t variant, const MState& state) {
	return Mix(pair.programs[0]->shader_hash ^ reinterpret_cast<uintptr_t>(pair.variants[variant].pipeline) ^ (state.a.load() << 7u));
}
static const MProgram* TProgram(uint64_t hash) {
	auto& slot = g_programs[hash];
	if (!slot) slot = std::make_unique<MProgram>(MProgram {hash});
	return slot.get();
}

static void TInit() {
	std::unique_lock w(g_catalog);
	g_pairs.clear(), g_states.clear();
	g_shader_gen.store(1);
	for (uint32_t i = 0; i < TPairs; ++i) g_code[i].store(Mix(i + 1));
}

// La draw de tabla del hilo de GPU, en orden (TableTryT<Serie> reducido: par nuevo, generacion y reset, store de
// programas, de variante y de estado, variant_hint y used_frame). El valor dibujado.
static uint64_t SerieTabla(uint32_t draw, uint64_t frame) {
	const auto key  = TPairKey(draw);
	const auto hash = THash(key);
	auto       it   = g_pairs.find(hash);
	if (it == g_pairs.end()) {
		const CatalogWrite w;
		it            = g_pairs.try_emplace(hash).first;
		auto& fresh   = it->second;
		SW(fresh.vs) = key[0], SW(fresh.ps) = key[1], SW(fresh.start_instance) = -1;
	}
	auto&      pair = it->second;
	const auto p    = TPairOf(pair.vs);
	SW(pair.used_frame) = frame;
	if (const auto gen = g_shader_gen.load(); gen != pair.generation[0]) {
		if (pair.programs[0] != nullptr && g_code[p].load() != pair.programs[0]->shader_hash) {
			const CatalogWrite w;
			Weave::NoteFreed(&pair); // (TableReset)
			SW(pair.programs) = {};
			SW(pair.variants).clear();
		}
		std::atomic_ref<uint64_t>(SW(pair.generation[0])).store(gen, std::memory_order_relaxed);
	}
	if (pair.programs[0] == nullptr) { // (store: los programas)
		const CatalogWrite w;
		SW(pair.programs)[0] = TProgram(g_code[p].load());
	}
	const auto sk = TStateKey(draw);
	auto variant  = std::find_if(pair.variants.begin(), pair.variants.end(), [&](const MVariant& v) { return v.state == sk; });
	if (variant == pair.variants.end()) { // (store: la variante)
		const CatalogWrite w;
		SW(pair.variants).push_back({.state = sk, .pipeline = TPipeline(sk, pair.programs[0]->shader_hash)});
		variant = pair.variants.end() - 1;
	}
	SW(pair.variant_hint) = static_cast<uint32_t>(variant - pair.variants.begin());
	auto state = g_states.find(sk);
	if (state == g_states.end()) { // (store: el estado de dibujo)
		const CatalogWrite w;
		auto fresh = std::make_unique<MState>();
		fresh->a.store(sk * 3u), fresh->b.store(sk * 3u);
		state = SW(g_states).emplace(sk, std::move(fresh)).first;
	}
	return TValue(pair, static_cast<std::size_t>(variant - pair.variants.begin()), *state->second);
}

// Un cambio estructural de la tabla del hilo de GPU (en el sitio del KStruct del flujo), bajo CatalogWrite.
static void TablaStructural(uint32_t v) {
	const uint32_t which = Mix(v) % 4u;
	if (which == 0) { // shaders reescritos en su direccion (el mapa de shaders se mueve; el par se resetea en su draw)
		g_code[v % TPairs].fetch_add(1);
		g_shader_gen.fetch_add(1);
		return;
	}
	const CatalogWrite w;
	if (which == 1) { // un estado de dibujo reemplazado en su sitio (NativeXprStore), en dos pasos
		const auto it = g_states.find(0x500000u + v % TStates);
		if (it == g_states.end()) return;
		Weave::NoteFreed(it->second.get());
		const auto nv = it->second->a.load() + 1;
		SW(it->second->a).store(nv);
		for (int i = 0; i < 2000; ++i) asm volatile("" ::: "memory");
		SW(it->second->b).store(nv);
	} else if (which == 2) { // un par reseteado (respecialize / TableReset)
		const auto it = g_pairs.find(THash(TPairKey(v)));
		if (it == g_pairs.end()) return;
		Weave::NoteFreed(&it->second);
		SW(it->second.programs) = {};
		SW(it->second.variants).clear();
	} else { // un par barrido (TableSweepPairs): su nodo liberado
		const auto it = g_pairs.find(THash(TPairKey(v)));
		if (it == g_pairs.end()) return;
		Weave::NoteFreed(&it->second);
		SW(g_pairs).erase(it);
	}
}

// La draw de tabla del worker: WeaveTabla::Busca (la de TableTryT<Weave::Worker>) bajo CatalogRead, con su tabla y sus
// claves. Rellena el registro; false: hueco.
static thread_local MTable  t_table;
static thread_local MKeys   t_keys;
static thread_local uint64_t t_tfreed_seen = UINT64_MAX;
static bool WorkerTabla(uint32_t draw, MadeRec& rec) {
	std::optional<std::shared_lock<CatalogLock>> read;
	if (g_control != 5) read.emplace(g_catalog); // CatalogRead
	if (g_tcat_writing.load(std::memory_order_seq_cst) != 0) g_tcat_overlap.fetch_add(1);
	rec.freed_at = Weave::FreedClock();
	if (g_control != 2 && rec.freed_at != t_tfreed_seen) {
		t_table = {}, t_keys = {}; // ForgetObjects
		t_tfreed_seen = rec.freed_at;
	}
	t_keys.state_key  = TStateKey(draw);
	const auto key    = TPairKey(draw);
	const auto& pairs  = std::as_const(g_pairs);
	const auto& states = std::as_const(g_states);
	uint64_t code_seen = 0;
	const auto prove  = [&](const MPair& pair) { // (ShaderHashAtNoFault: la memoria del guest, solo leida)
		code_seen = g_code[TPairOf(pair.vs)].load();
		return code_seen == pair.programs[0]->shader_hash;
	};
	WeaveTabla::Hallado<MPair, MState> found;
	const auto paso = WeaveTabla::Busca(t_table, pairs, states, t_keys, key, THash(key), 256, g_shader_gen.load(), prove, found);
	g_tpaso[static_cast<uint32_t>(paso)].fetch_add(1, std::memory_order_relaxed);
	if (paso != WeaveTabla::Paso::Ok) return false;
	if (code_seen == 0) code_seen = g_code[TPairOf(found.pair->vs)].load();
	// (El resto de la draw lee el estado y la variante hallados: un reemplazo a medias seria una lectura rota.)
	const auto a = found.state->a.load(std::memory_order_relaxed);
	Spin(200);
	const auto b = found.state->b.load(std::memory_order_relaxed);
	if (a != b) g_ttorn.fetch_add(1);
	if (g_tcat_writing.load(std::memory_order_seq_cst) != 0) g_tcat_overlap.fetch_add(1);
	rec.tvalue    = TValue(*found.pair, found.variant, *found.state);
	rec.tpair     = found.pair;
	rec.tstate    = found.state;
	rec.code_seen = code_seen;
	rec.proved    = found.proved;
	if (g_control == 4) { // (la ruta de antes: el worker escribe en la serie)
		auto& pair = const_cast<MPair&>(*found.pair);
		SW(pair.variant_hint) = static_cast<uint32_t>(found.variant);
		SW(pair.used_frame)   = 1;
	}
	return true;
}

// ---- Cuerpos ----
static std::atomic<uint64_t> g_feed_frames {0};

static void ReadBody() {
	uint32_t seen = Weave::ReaderWakes();
	while (!Weave::Stopping()) {
		Weave::Feed feed;
		if (!Weave::PeekFeed(feed)) {
			Weave::WaitReader(seen);
			seen = Weave::ReaderWakes();
			continue;
		}
		Weave::TakeFeed();
		const uint32_t* base = g_stream.data();
		const uint32_t  from = static_cast<uint32_t>(feed.commands - base), to = from + feed.dwords;
		Weave::Parcel*  parcel = nullptr;
		auto close = [&] {
			if (parcel == nullptr) return;
			auto& cut = *std::exchange(parcel, nullptr);
			if (cut.draws < Weave::ShortestParcel) Weave::AbandonParcel(cut);
			else Weave::PublishParcel(cut);
		};
		const uint32_t max_calls = kyty_local_weave_calls.load(std::memory_order_relaxed);
		for (uint32_t at = from; at < to && !Weave::Stopping(); ++at) {
			const auto k = KindOf(base[at]);
			if (k == KDraw) {
				if (parcel != nullptr && parcel->calls >= max_calls) close();
				if (parcel == nullptr) {
					parcel = Weave::BeginParcel();
					if (parcel == nullptr) break;
					parcel->sequence = feed.sequence;
					parcel->first = parcel->end = base + at;
				}
				Spin(257);
				++parcel->calls, ++parcel->draws;
				parcel->end = base + at + 1;
			} else if (k == KStruct) {
				// (un cambio de registros/estado: el lector sigue; lo estructural lo hace el GPU thread en su orden)
			} else {
				close(); // dispatch / copia: ender
			}
		}
		close();
		g_feed_frames.fetch_add(1);
	}
}

static thread_local uint64_t t_freed_seen = UINT64_MAX;
static thread_local Obj*     t_cache[Objects];

static void MakeBody(uint32_t worker, Weave::Parcel& parcel) {
	t_is_worker = true;
	auto& out = g_made[parcel.serial % Weave::ParcelSlots];
	out.clear();
	const uint32_t* base = g_stream.data();
	for (const uint32_t* p = parcel.first; p < parcel.end; ++p) {
		if (parcel.dropped.load(std::memory_order_acquire)) return;
		const Weave::DrawScope scope(worker);
		if (g_control != 2) {
			if (const auto freed = Weave::FreedClock(); freed != t_freed_seen) {
				std::memset(t_cache, 0, sizeof(t_cache));
				t_freed_seen = freed;
			}
		}
		const bool     w0   = g_struct_writing.load(std::memory_order_seq_cst) != 0;
		const uint32_t draw = ValOf(*p);
		MadeRec        rec {static_cast<uint32_t>(p - base), draw, IsHole(draw), 0, nullptr, 0};
		if (!rec.hole) {
			const uint32_t o   = draw % Objects;
			Obj*           obj = t_cache[o];
			if (obj == nullptr) obj = t_cache[o] = g_cat[o].load(std::memory_order_acquire);
			const uint32_t a = obj->a.load(std::memory_order_relaxed);
			Spin(736); // (el coste de la draw en la ruta de tabla)
			const uint32_t b = obj->b.load(std::memory_order_relaxed);
			if (obj->alive.load(std::memory_order_relaxed) == 0) g_uaf.fetch_add(1);
			else if (a != b) g_torn.fetch_add(1);
			rec.value = a, rec.obj = obj, rec.epoch = obj->epoch;
			// (int-traslado-worker) la draw de tabla: la busqueda real del worker; si no la hace, hueco
			if (WorkerTabla(draw, rec)) g_worker_draws.fetch_add(1, std::memory_order_relaxed);
			else rec.hole = true, g_tholes.fetch_add(1, std::memory_order_relaxed);
		}
		if (w0 || g_struct_writing.load(std::memory_order_seq_cst) != 0) g_overlap.fetch_add(1);
		out.push_back(rec);
		parcel.progress.store(rec.pos, std::memory_order_relaxed);
	}
}
static void ReleaseBody(Weave::Parcel& parcel) { g_made[parcel.serial % Weave::ParcelSlots].clear(); }

// ---- El hilo de GPU (serie y turno) ----
struct OutRec {
	uint32_t draw, value;
	uint64_t tvalue = 0;
	bool     operator==(const OutRec&) const = default;
};
struct Stats {
	uint64_t spliced = 0, holes_serial = 0, late_serial = 0, epoch_serial = 0, parcels_opened = 0, parcels_late = 0;
	uint64_t long_waits = 0, holds = 0;
	int64_t  max_wait_ns = 0, max_hold_ns = 0;
};

static int64_t Now() {
	return std::chrono::duration_cast<std::chrono::nanoseconds>(std::chrono::steady_clock::now().time_since_epoch()).count();
}

static void Structural(uint32_t v, bool use_hold, Stats* st) {
	const uint32_t o   = v % Objects;
	const int64_t  t0  = Now();
	std::optional<Weave::Hold> hold;
	if (use_hold) hold.emplace();
	const int64_t waited = Now() - t0;
	if (st != nullptr) {
		++st->holds;
		st->max_hold_ns = std::max(st->max_hold_ns, waited);
		if (waited > 50000) ++st->long_waits;
	}
	g_struct_writing.store(1, std::memory_order_seq_cst);
	Obj* old   = g_cat[o].load(std::memory_order_relaxed);
	Obj* fresh = new Obj;
	// (un cambio en dos pasos: un worker dentro de una draw sin safepoint lo ve a medias)
	const uint32_t nv = old->a.load() + 1;
	old->a.store(nv, std::memory_order_relaxed);
	for (int i = 0; i < 2000; ++i) asm volatile("" ::: "memory");
	old->b.store(nv, std::memory_order_relaxed);
	fresh->a.store(nv), fresh->b.store(nv), fresh->epoch = old->epoch + 1;
	Weave::NoteFreed(old);
	g_cat[o].store(fresh, std::memory_order_release);
	old->alive.store(0, std::memory_order_relaxed); // liberado: envenenado (nunca se reutiliza)
	g_graveyard.push_back(old);
	TablaStructural(v); // (int-traslado-worker)
	g_struct_writing.store(0, std::memory_order_seq_cst);
}

static void InitCatalog() {
	TInit();
	for (auto* o: g_graveyard) delete o;
	g_graveyard.clear();
	for (uint32_t i = 0; i < Objects; ++i) {
		if (auto* o = g_cat[i].load(); o != nullptr) delete o;
		auto* o = new Obj;
		o->a = o->b = i * 7;
		g_cat[i].store(o);
	}
}

static std::vector<OutRec> RunSerial() {
	InitCatalog();
	std::vector<OutRec> out;
	for (uint32_t pos = 0; pos < g_stream.size(); ++pos) {
		const auto p = g_stream[pos];
		if (KindOf(p) == KDraw) out.push_back({ValOf(p), g_cat[ValOf(p) % Objects].load()->a.load(), SerieTabla(ValOf(p), pos)});
		else if (KindOf(p) == KStruct) Structural(ValOf(p), false, nullptr);
	}
	return out;
}

// (int-traslado-worker) Las pruebas del turno sobre una draw de tabla del worker (modelo de weave-turn.inc): el registro
// de liberados (Weave::FreedHits, el real) sobre su par y su estado desde su busqueda, y los shaders registrados en su
// direccion desde entonces (ShaderRegisteredAtSince); pasadas, los sellos que debe (used_frame, variant_hint, la
// generacion probada si el mapa sigue en ella). Falsa: la serie hace la draw en su sitio.
static bool TurnoTabla(const MadeRec& rec, uint64_t frame) {
	uint64_t scanned = rec.freed_at;
	std::array<const void*, 2> objects {rec.tpair, rec.tstate};
	std::sort(objects.begin(), objects.end());
	std::vector<const void*> hits;
	if (g_control == 6) return g_tdraws_worker.fetch_add(1), true; // (control 6: el turno sin sus pruebas)
	if (Weave::FreedHits(scanned, objects, hits) != 0) return g_tvalidated_serial.fetch_add(1), false;
	auto& pair = *const_cast<MPair*>(static_cast<const MPair*>(rec.tpair));
	if (g_code[TPairOf(pair.vs)].load() != rec.code_seen) return g_tvalidated_serial.fetch_add(1), false;
	SW(pair.used_frame) = frame;
	if (rec.proved != 0 && pair.generation[0] != rec.proved && g_shader_gen.load() == rec.proved)
		std::atomic_ref<uint64_t>(SW(pair.generation[0])).store(rec.proved, std::memory_order_relaxed);
	g_tdraws_worker.fetch_add(1);
	return true;
}

static std::vector<OutRec> RunWeave(Stats& st, bool& deadlock) {
	InitCatalog();
	std::vector<OutRec> out;
	out.reserve(g_stream.size());
	uint64_t next = 0; // la siguiente parcela por abrir
	bool     skipped_one = false;
	uint32_t frame = 0;
	const int64_t start = Now();
	for (uint32_t pos = 0; pos < g_stream.size();) {
		if (Now() - start > 120ll * 1000000000ll) { deadlock = true; break; }
		if (frame < g_frame_start.size() && pos == g_frame_start[frame]) {
			const uint32_t end = frame + 1 < g_frame_start.size() ? g_frame_start[frame + 1] : uint32_t(g_stream.size());
			Weave::Feed feed {.sequence = frame, .commands = g_stream.data() + pos, .dwords = end - pos};
			while (!Weave::PushFeed(feed)) std::this_thread::yield();
			++frame;
		}
		const uint32_t* here = g_stream.data() + pos;
		// (las parcelas que el lector corto por detras de este punto: pasadas)
		while (Weave::Published() > next && Weave::ParcelAt(next).first < here) Weave::PassParcel(Weave::ParcelAt(next++));
		const auto p = g_stream[pos];
		if (KindOf(p) == KStruct) { Structural(ValOf(p), g_control != 1, &st); ++pos; continue; }
		if (KindOf(p) != KDraw) { ++pos; continue; }
		auto serial_draw = [&](uint32_t at) {
			const auto d = ValOf(g_stream[at]);
			Spin(736);
			out.push_back({d, g_cat[d % Objects].load()->a.load(), SerieTabla(d, at)});
		};
		if (Weave::Published() > next && Weave::ParcelAt(next).first == here) {
			auto& parcel = Weave::ParcelAt(next++);
			++st.parcels_opened;
			// La apertura: espera al worker como mucho WaitBudgetUs (las esperas propias del weave).
			const int64_t t0 = Now();
			while (parcel.state.load(std::memory_order_acquire) != Weave::Parcel::Done &&
			       Now() - t0 < int64_t(Weave::WaitBudgetUs) * 1000)
				std::this_thread::yield();
			const auto end = static_cast<uint32_t>(parcel.end - g_stream.data());
			if (parcel.state.load(std::memory_order_acquire) == Weave::Parcel::Done) {
				// (el turno recorre la parcela en orden: lo que no es draw lo hace el hilo de GPU en su sitio)
				const auto& made = g_made[parcel.serial % Weave::ParcelSlots];
				size_t      mi   = 0;
				for (uint32_t at = pos; at < end; ++at) {
					if (KindOf(g_stream[at]) == KStruct) { Structural(ValOf(g_stream[at]), g_control != 1, &st); continue; }
					if (KindOf(g_stream[at]) != KDraw) continue;
					if (mi >= made.size() || made[mi].pos != at) { serial_draw(at), ++st.late_serial; continue; }
					const auto& rec = made[mi++];
					if (rec.hole) {
						if (g_control == 3 && !skipped_one) { skipped_one = true; continue; } // control 3
						serial_draw(rec.pos), ++st.holes_serial;
					} else if (g_cat[rec.draw % Objects].load() == rec.obj && rec.obj->epoch == rec.epoch &&
					           rec.obj->a.load() == rec.value && TurnoTabla(rec, at)) {
						Spin(150), out.push_back({rec.draw, rec.value, rec.tvalue}), ++st.spliced;
					} else {
						serial_draw(rec.pos), ++st.epoch_serial; // (validacion en orden: lo leido cambio)
					}
				}
			} else {
				++st.parcels_late;
				for (uint32_t at = pos; at < end; ++at) {
					if (KindOf(g_stream[at]) == KStruct) Structural(ValOf(g_stream[at]), g_control != 1, &st);
					else if (KindOf(g_stream[at]) == KDraw) serial_draw(at), ++st.late_serial;
				}
			}
			Weave::PassParcel(parcel);
			pos = end;
			continue;
		}
		serial_draw(pos);
		++pos;
	}
	while (Weave::Published() > next) Weave::PassParcel(Weave::ParcelAt(next++));
	return out;
}

// ---- Generacion del flujo ----
struct Shape {
	double draws_per_frame = 10900, dispatch_per_draw = 0.09, copies_per_frame = 600, run_mean = 86, struct_per_frame = 40;
};
static void Generate(uint32_t frames, uint64_t seed, const Shape& s) {
	std::mt19937_64 rng(seed);
	g_stream.clear(), g_frame_start.clear();
	uint32_t draw_id = 1;
	for (uint32_t f = 0; f < frames; ++f) {
		g_frame_start.push_back(static_cast<uint32_t>(g_stream.size()));
		const auto draws = static_cast<uint32_t>(s.draws_per_frame);
		// Tramos de draws entre "enders" (dispatches agrupados en pases de computo, copias lineales en ellos): media
		// run_mean draws por tramo (log 103716: 844167 draws a 9864 parcelas = 85.6).
		std::exponential_distribution<double> run(1.0 / s.run_mean);
		const double enders_total = draws * s.dispatch_per_draw + s.copies_per_frame;
		uint32_t     made = 0, groups = 0;
		std::vector<uint32_t> structs;
		std::uniform_int_distribution<uint32_t> sp(0, draws);
		for (uint32_t i = 0; i < uint32_t(s.struct_per_frame); ++i) structs.push_back(sp(rng));
		std::sort(structs.begin(), structs.end());
		size_t si = 0;
		while (made < draws) {
			const auto n = std::max<uint32_t>(1, std::min<uint32_t>(draws - made, uint32_t(run(rng)) + 1));
			for (uint32_t i = 0; i < n; ++i, ++made) {
				while (si < structs.size() && structs[si] <= made) g_stream.push_back(Pk(KStruct, uint32_t(rng()))), ++si;
				g_stream.push_back(Pk(KDraw, draw_id++));
			}
			++groups;
		}
		// los enders repartidos entre los tramos
		std::vector<uint32_t> fixed;
		const double per_group = enders_total / std::max<uint32_t>(groups, 1);
		// (reconstruye la DCB del frame metiendo per_group enders tras cada tramo)
		std::vector<uint32_t> frame(g_stream.begin() + g_frame_start.back(), g_stream.end());
		g_stream.resize(g_frame_start.back());
		double acc = 0;
		uint32_t copies_left = uint32_t(s.copies_per_frame);
		std::uniform_real_distribution<double> u(0, 1);
		for (size_t i = 0; i < frame.size(); ++i) {
			g_stream.push_back(frame[i]);
			const bool run_end = i + 1 == frame.size() || (KindOf(frame[i]) == KDraw && u(rng) < 1.0 / s.run_mean);
			if (run_end) {
				acc += per_group;
				while (acc >= 1) {
					acc -= 1;
					if (copies_left > 0 && u(rng) < s.copies_per_frame / enders_total) g_stream.push_back(Pk(KCopy, 0)), --copies_left;
					else g_stream.push_back(Pk(KDispatch, 0));
				}
			}
		}
	}
}

// ---- Modelo de tiempo (eventos) con 4 workers en nucleos propios ----
struct TimeModel {
	// Del log 055948 (MT=0): render 14.32 ms = grafica 11.26 + ACB 3.06. Coste de la ruta de tabla por draw: 0.736 us
	// (log 103716, "ns por llamada en el worker 736"). Lector: 0.722 ms/fot de copia+recorrido para ~2808 draws
	// (103716) = 0.257 us/draw, en su hilo.
	double render_mt0 = 14.32, acb = 3.06, draw_us = 0.736, reader_us = 0.257;
	double turn_us = 0.15;  // el turno por draw empalmada (pruebas, sellos, empalme): SUPUESTO
	double open_us = 2.0;   // apertura/paso de una parcela: SUPUESTO
	uint32_t workers = 4;
};
struct TimeResult { double render_ms, in_workers_pct, wait_ms; };

static TimeResult Simulate(const TimeModel& m, uint32_t frames) {
	// Parcelas tal como las corta el lector (mismas reglas) sobre el flujo, sin hilos: tiempo virtual.
	const uint32_t max_calls = kyty_local_weave_calls.load();
	double         gpu = 0, reader = 0, waited = 0;
	std::vector<double> worker_free(m.workers, 0);
	uint64_t draws = 0, in_workers = 0;
	const double draws_frame = 10900;
	const double other_graphics = (m.render_mt0 - m.acb) - draws_frame * m.draw_us / 1000.0; // ms no-draw de la grafica
	for (uint32_t f = 0; f < frames; ++f) {
		const uint32_t from = g_frame_start[f], to = f + 1 < frames ? g_frame_start[f + 1] : uint32_t(g_stream.size());
		reader = std::max(reader, gpu); // la DCB llega con el frame
		const double frame_start = gpu;
		uint32_t at = from;
		std::vector<std::pair<uint32_t, uint32_t>> parcels;
		{ // lector
			uint32_t first = 0, n = 0;
			bool open = false;
			for (uint32_t i = from; i < to; ++i) {
				const auto k = KindOf(g_stream[i]);
				if (k == KDraw) {
					if (open && n >= max_calls) { parcels.push_back({first, i}); open = false; }
					if (!open) first = i, n = 0, open = true;
					++n;
				} else if (k != KStruct && open) {
					if (n >= Weave::ShortestParcel) parcels.push_back({first, i});
					open = false;
				}
			}
			if (open && n >= Weave::ShortestParcel) parcels.push_back({first, to});
		}
		size_t pi = 0;
		double reader_t = reader;
		std::vector<double> ready(parcels.size());
		for (size_t k = 0; k < parcels.size(); ++k) {
			uint32_t nd = 0;
			for (uint32_t i = parcels[k].first; i < parcels[k].second; ++i) nd += KindOf(g_stream[i]) == KDraw;
			reader_t += nd * m.reader_us / 1000.0;
			auto w = std::min_element(worker_free.begin(), worker_free.end());
			const double begin = std::max(*w, reader_t);
			*w = begin + nd * m.draw_us / 1000.0;
			ready[k] = *w;
		}
		reader = reader_t;
		while (at < to) {
			if (pi < parcels.size() && parcels[pi].first == at) {
				const double r = ready[pi];
				double wait = std::max(0.0, r - gpu);
				gpu += m.open_us / 1000.0;
				if (wait <= Weave::WaitBudgetUs / 1000.0) {
					gpu += wait, waited += wait;
					for (uint32_t i = parcels[pi].first; i < parcels[pi].second; ++i) {
						if (KindOf(g_stream[i]) != KDraw) continue;
						++draws;
						if (IsHole(ValOf(g_stream[i]))) gpu += m.draw_us / 1000.0;
						else gpu += m.turn_us / 1000.0, ++in_workers;
					}
				} else {
					gpu += Weave::WaitBudgetUs / 1000.0, waited += Weave::WaitBudgetUs / 1000.0;
					for (uint32_t i = parcels[pi].first; i < parcels[pi].second; ++i)
						if (KindOf(g_stream[i]) == KDraw) gpu += m.draw_us / 1000.0, ++draws;
				}
				at = parcels[pi].second, ++pi;
				continue;
			}
			if (KindOf(g_stream[at]) == KDraw) gpu += m.draw_us / 1000.0, ++draws;
			++at;
		}
		gpu += other_graphics + m.acb;
		(void)frame_start;
	}
	return {gpu / frames, 100.0 * double(in_workers) / double(std::max<uint64_t>(draws, 1)), waited / frames};
}


// ---- (int-traslado-worker, bufferes) Modelo de los V# de TableBlocksT<Weave::Worker> ----
// Reproduce las decisiones de la rama del worker (table-xpr.inc) ANTES (9a10226eb) y AHORA, y la prueba del turno
// (weave-turn.inc: un rango con cpu_epoch 0 no se mira; uno con otra epoca y paginas sucias se recopia/sube/corta).
// Proporcion: calibrada para que la regla de ANTES de el 93 % de draws con hueco de bufferes (log 20261216-211700-831:
// bufferes 1 666 000 de 1 800 000 huecos, casi todas las draws hueco). El reparto por motivo NO esta en ese log (la
// linea [weave-buf] lo dara): es SUPUESTO, por V#: con formato 35 %, epoca 0 (proteccion en cola) 10 %, pagina sin sello
// del render 34 %, sucio por la CPU > 16 KiB 1 %, sucio <= 16 KiB 10 % (copia a la losa), imagen que empieza en un V# con
// formato 0,5 %; la CPU escribe el rango entre el worker y el turno con prob. 5 %.
// Controles (tienen que dar FALLO): SIM_BUF_CONTROL=1 la epoca 0 se anota 0 (el turno no la mira); =2 el indice sin
// sello sin probar antes el rango con el tracker; =3 un V# con formato sin mirar si empieza una imagen.
struct BufRes { uint64_t draws = 0, hole_old = 0, hole_new = 0, stale = 0, cut_turn = 0; };
static BufRes ModeloBuferes(uint64_t draws, uint64_t seed, int control) {
	std::mt19937_64                        rng(seed);
	std::uniform_real_distribution<double> u(0, 1);
	BufRes                                 r;
	for (uint64_t d = 0; d < draws; ++d) {
		++r.draws;
		bool old_hole = false, new_hole = false, stale = false, cut = false;
		for (int v = 0; v < 3; ++v) {
			const bool formatted = u(rng) < 0.35, epoch0 = u(rng) < 0.10, unstamped = u(rng) < 0.34;
			const bool dirty_big = u(rng) < 0.01, dirty_small = !dirty_big && u(rng) < 0.10;
			const bool image     = formatted && u(rng) < 0.005;
			const bool written_after = u(rng) < 0.05; // la CPU escribe antes del turno
			// ANTES: con formato, epoca 0, sin sello o sucio grande: hueco (la copia pequena ya iba a la losa)
			if (!dirty_small && (formatted || epoch0 || unstamped || dirty_big)) old_hole = true;
			// AHORA
			if (dirty_small) continue; // copia en la losa: lee sus bytes, no los del bufer
			if (formatted && image && control != 3) { new_hole = true; continue; }
			const bool range_clean = !dirty_big || control == 2;
			if (!range_clean) { new_hole = true; continue; }
			// tomado (con sello o por el indice solo); epoca anotada
			const bool noted_zero = epoch0 && control == 1;
			if (formatted && image) stale = true; // (control 3) bytes de la imagen sin sincronizar
			// (control 2) sucio YA al tomarlo: la epoca anotada es la de ahora, el turno la ve igual y no lo mira
			if (dirty_big) {
				if (epoch0 && !noted_zero) cut = true; // anotada sin probar: el turno mira las paginas
				else stale = true;
				continue;
			}
			const bool truly_dirty = written_after; // escrito entre el worker y el turno: otra epoca
			if (truly_dirty) {
				if (noted_zero) stale = true; // el turno no lo mira
				else cut = true;              // el turno ve otra epoca y paginas sucias: recopia, sube o corta
			}
		}
		r.hole_old += old_hole;
		if (new_hole) ++r.hole_new;
		else if (stale) ++r.stale;
		else if (cut) ++r.cut_turn;
	}
	return r;
}

// ---- (int-traslado-worker, set/indices) Modelo del set, los indices/argumentos y la variante del worker ----
// Proporciones del log 20261216-220605-735 (por 5 s, sobre ~580 000 draws: hechas por workers ~105 000 = 18 %, huecos
// ~475 000): set 205 000, bufferes 184 000 (indices/args ~todo), variante 53 000, paquete 31 000, memoria+destinos 2 000.
// El reparto DENTRO de set (no existe / lee-escribe / rechazado / bda) y de indices/args (indices de la CPU / args sucios /
// sin bufer) NO esta en el log: lo dara [weave-set]. Por eso el modelo barre f_raw (parte de "set" que es lee-escribe) y
// f_idx (parte de indices/args que son indices de la CPU con epoca) y da un rango.
// Reglas AHORA (table-xpr.inc): lee-escribe solo es hueco con KYTY_DRAW_READ_AFTER_WRITE (la serie tampoco hace barrera
// sin el); indices de la CPU se toman con ~epoca y cpu_indices: el turno los sube (SynchronizeAtTurn) antes del empalme o
// corta si siguen sucios; args sucios y epoca 0 sucia: hueco.
// Controles (FALLO): SIM_SET_CONTROL=1 indices sucios tomados sin cpu_indices (anotada la epoca de ahora: el turno no los
// sube); =2 argumentos sucios tomados (el turno no sube argumentos); =3 lee-escribe en el worker con la bandera encendida
// (falta la barrera por draw que hace la serie).
struct SetRes { uint64_t draws = 0, made = 0, stale = 0, uploads = 0, cut = 0; };
static SetRes ModeloSet(uint64_t draws, uint64_t seed, int control, double f_raw, double f_idx, bool raw_flag, bool raw_worker = false) {
	std::mt19937_64                        rng(seed);
	std::uniform_real_distribution<double> u(0, 1);
	SetRes                                 r;
	const double p_pkt = 31.0 / 580, p_var = 53.0 / 580, p_set = 205.0 / 580, p_mem = 2.0 / 580;
	const double p_buf_after_set = 184.0 / (580 - 31 - 53 - 205); // (de las que pasan el set)
	for (uint64_t d = 0; d < draws; ++d) {
		++r.draws;
		if (u(rng) < p_pkt || u(rng) < p_var / (1 - p_pkt)) continue; // paquete, variante: sin cambio
		if (u(rng) < p_set / (1 - p_pkt - p_var)) {
			const bool raw = u(rng) < f_raw;
			if (!raw) continue;                                   // no existe / rechazado / bda: sigue hueco
			if (!raw_worker && control != 3) continue;            // (sin KYTY_WEAVE_RAW_WORKER=1: hueco, como 0138278b3)
			if (raw_flag && control != 3) continue;               // bandera: hueco, como el fork
			if (raw_flag && control == 3) { ++r.stale; continue; } // sin la barrera de la serie
		}
		if (u(rng) < p_mem) continue;
		if (u(rng) < p_buf_after_set) {
			const bool idx_cpu = u(rng) < f_idx;
			const bool args    = !idx_cpu && u(rng) < 0.5;
			if (!idx_cpu && !(args && control == 2)) continue; // sigue hueco
			// tomado sucio: escrito por la CPU; la CPU puede volver a escribir antes del turno (5 %)
			const bool again = u(rng) < 0.05;
			const bool marked = args ? false : control != 1;
			if (!marked) { ++r.stale; continue; } // el turno no lo sube: la GPU leeria lo viejo
			++r.uploads;
			if (again && u(rng) < 0.5) { ++r.cut; continue; } // sigue sucio tras subir (escritura en medio): corta
			++r.made;
			continue;
		}
		++r.made;
	}
	return r;
}

int main(int argc, char** argv) {
	const uint32_t frames = argc > 1 ? uint32_t(std::atoi(argv[1])) : 20;
	g_control             = argc > 2 ? std::atoi(argv[2]) : 0;
	const uint64_t seed   = argc > 3 ? std::strtoull(argv[3], nullptr, 10) : 1;
	g_p_hole              = argc > 4 ? std::atof(argv[4]) : 0.05;
	g_scale               = argc > 5 ? std::atof(argv[5]) : 1.0;
	Shape shape;
	Generate(frames, seed, shape);

	if (std::getenv("SIM_BUFERES") != nullptr) { // (int-traslado-worker, bufferes) solo el modelo de los V#
		const int    control = std::getenv("SIM_BUF_CONTROL") ? std::atoi(std::getenv("SIM_BUF_CONTROL")) : 0;
		const auto   b       = ModeloBuferes(uint64_t(frames) * 1000000ull, seed, control);
		const double n       = double(b.draws);
		// Los demas huecos del log, en draws: variante ~4,6 %, paquete ~1,7 %, set ~0,6 %, destinos+memoria ~0,05 %.
		const double other = 0.046 + 0.017 + 0.006 + 0.0005;
		const double made  = (1.0 - double(b.hole_new) / n) * (1.0 - other);
		const double made_min = made - double(b.cut_turn) / n; // (si todo lo que el turno prueba se cortara)
		std::printf("BUFERES (control %d): %llu draws | hueco de bufferes ANTES %.1f %% AHORA %.2f %% | probadas en el turno "
		            "(recopia/subida/corte) %.2f %% | leidas con bytes viejos %llu | empalmables esperadas %.1f-%.1f %%\n",
		            control, (unsigned long long)b.draws, 100.0 * b.hole_old / n, 100.0 * b.hole_new / n, 100.0 * b.cut_turn / n,
		            (unsigned long long)b.stale, 100.0 * made_min, 100.0 * made);
		const bool bad = b.stale != 0;
		std::printf("%s\n", bad ? "RESULTADO: FALLO DETECTADO" : "RESULTADO: OK");
		return bad ? 1 : 0;
	}
	if (std::getenv("SIM_SET") != nullptr) { // (int-traslado-worker, set/indices)
		const int  control = std::getenv("SIM_SET_CONTROL") ? std::atoi(std::getenv("SIM_SET_CONTROL")) : 0;
		bool       bad     = false;
		const uint64_t n   = uint64_t(frames) * 100000ull;
		for (const double f_raw: {0.0, 0.5, 1.0})
			for (const double f_idx: {0.0, 0.5, 1.0})
				for (const bool flag: {false, true})
				for (const bool rw: {false, true}) {
					const auto r = ModeloSet(n, seed + uint64_t(f_raw * 10 + f_idx * 100 + flag), control, f_raw, f_idx, flag, rw);
					std::printf("SET f_raw %.1f f_idx %.1f bandera %d raw-worker %d: hechas por workers %.1f %% del TOTAL (log: 18 %%) | subidas "
					            "en el turno %.1f %% | cortes %.2f %% | viejas %llu\n",
					            f_raw, f_idx, flag, rw, 100.0 * r.made / r.draws, 100.0 * r.uploads / r.draws, 100.0 * r.cut / r.draws,
					            (unsigned long long)r.stale);
					bad |= r.stale != 0;
				}
		std::printf("%s\n", bad ? "RESULTADO: FALLO DETECTADO" : "RESULTADO: OK");
		return bad ? 1 : 0;
	}
	if (std::getenv("SIM_SOLO_MODELO") != nullptr) {
		TimeModel tm;
		if (const char* v = std::getenv("SIM_TURN_US")) tm.turn_us = std::atof(v);
		if (const char* v = std::getenv("SIM_OPEN_US")) tm.open_us = std::atof(v);
		const auto t = Simulate(tm, frames);
		std::printf("p_hueco %.2f turno %.2f us: render %.2f ms (%.1f %%), en workers %.1f %%\n", g_p_hole, tm.turn_us,
		            t.render_ms, 100.0 * (t.render_ms - tm.render_mt0) / tm.render_mt0, t.in_workers_pct);
		return 0;
	}
	const auto serial = RunSerial();

	kyty_local_weave_mode.store(1);
	kyty_local_weave_workers.store(4); // 4 workers, sin reservar nucleo (KYTY_RENDER_CORE sin poner)
	Weave::ApplyStartGates();
	Weave::Bodies bodies {.read = ReadBody, .make = MakeBody, .release = ReleaseBody};
	if (!Weave::Start(bodies)) { std::printf("FALLO: Start\n"); return 2; }
	Stats st;
	bool  deadlock = false;
	const auto woven = RunWeave(st, deadlock);
	Weave::StopAll();

	size_t diffs = 0;
	if (woven.size() != serial.size()) diffs = std::max(woven.size(), serial.size()) - std::min(woven.size(), serial.size());
	for (size_t i = 0; i < std::min(woven.size(), serial.size()); ++i) diffs += !(woven[i] == serial[i]);
	const uint64_t total = serial.size();
	std::printf("frames %u semilla %llu control %d p_hueco %.2f | draws %llu | empalmadas (worker) %llu = %.1f %% | huecos en "
	            "serie %llu, por epoca %llu, parcelas tarde %llu (%llu draws) de %llu abiertas\n",
	            frames, (unsigned long long)seed, g_control, g_p_hole, (unsigned long long)total, (unsigned long long)st.spliced,
	            100.0 * double(st.spliced) / double(total), (unsigned long long)st.holes_serial, (unsigned long long)st.epoch_serial,
	            (unsigned long long)st.parcels_late, (unsigned long long)st.late_serial, (unsigned long long)st.parcels_opened);
	std::printf("interbloqueos %d | diferencias de orden/estado %zu | lecturas a medias %llu | cambios estructurales dentro de una draw %llu | usos de liberados %llu | "
	            "safepoints %llu, esperas de la serie > 50 us %llu (max %.1f us)\n",
	            deadlock ? 1 : 0, diffs, (unsigned long long)g_torn.load(), (unsigned long long)g_overlap.load(), (unsigned long long)g_uaf.load(),
	            (unsigned long long)st.holds, (unsigned long long)st.long_waits, st.max_hold_ns / 1000.0);
	TimeModel tm;
	if (const char* v = std::getenv("SIM_TURN_US")) tm.turn_us = std::atof(v);
	if (const char* v = std::getenv("SIM_OPEN_US")) tm.open_us = std::atof(v);
	const auto t = Simulate(tm, frames);
	std::printf("MODELO 9950X3D, 4 workers: render %.2f ms/fot frente a MT=0 %.2f (%.1f %%), draws en workers %.1f %%, "
	            "espera de apertura %.3f ms/fot\n",
	            t.render_ms, tm.render_mt0, 100.0 * (t.render_ms - tm.render_mt0) / tm.render_mt0, t.in_workers_pct, t.wait_ms);
	std::printf("RUTA DE TABLA DEL WORKER (WeaveTabla::Busca real): draws hechas por workers y empalmadas %llu de %llu (%.1f %%) | "
	            "huecos de tabla %llu (par nuevo %llu, clave %llu, shaders %llu, par %llu, variante %llu, estado %llu) | "
	            "rehechas por el turno %llu | escrituras del worker en la serie %llu | lecturas rotas %llu | cambios del catalogo dentro "
	            "de una draw del worker %llu\n",
	            (unsigned long long)g_tdraws_worker.load(), (unsigned long long)total,
	            100.0 * double(g_tdraws_worker.load()) / double(std::max<uint64_t>(total, 1)), (unsigned long long)g_tholes.load(),
	            (unsigned long long)g_tpaso[1].load(), (unsigned long long)g_tpaso[2].load(), (unsigned long long)g_tpaso[3].load(),
	            (unsigned long long)g_tpaso[4].load(), (unsigned long long)g_tpaso[5].load(), (unsigned long long)g_tpaso[6].load(),
	            (unsigned long long)g_tvalidated_serial.load(), (unsigned long long)g_worker_writes.load(),
	            (unsigned long long)g_ttorn.load(), (unsigned long long)g_tcat_overlap.load());
	const bool bad = deadlock || diffs != 0 || g_torn.load() != 0 || g_uaf.load() != 0 || g_overlap.load() != 0 ||
	                 g_worker_writes.load() != 0 || g_ttorn.load() != 0 || g_tcat_overlap.load() != 0;
	std::printf("%s\n", bad ? "RESULTADO: FALLO DETECTADO" : "RESULTADO: OK");
	return bad ? 1 : 0;
}
