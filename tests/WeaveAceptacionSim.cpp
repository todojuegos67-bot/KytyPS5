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
// uso: WeaveAceptacionSim [frames] [control 0-3] [semilla] [p_hueco]
//   control 0 normal; 1 sin safepoint (cambios estructurales sin Hold); 2 sin registro de liberados (el worker no mira
//   FreedClock); 3 una draw saltada sin hacer (el turno no hace un hueco).
#include "weave.h"
#include "weave-parcel.h"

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
			g_worker_draws.fetch_add(1, std::memory_order_relaxed);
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
	g_struct_writing.store(0, std::memory_order_seq_cst);
}

static void InitCatalog() {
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
		if (KindOf(p) == KDraw) out.push_back({ValOf(p), g_cat[ValOf(p) % Objects].load()->a.load()});
		else if (KindOf(p) == KStruct) Structural(ValOf(p), false, nullptr);
	}
	return out;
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
			out.push_back({d, g_cat[d % Objects].load()->a.load()});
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
					           rec.obj->a.load() == rec.value) {
						Spin(150), out.push_back({rec.draw, rec.value}), ++st.spliced;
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

int main(int argc, char** argv) {
	const uint32_t frames = argc > 1 ? uint32_t(std::atoi(argv[1])) : 20;
	g_control             = argc > 2 ? std::atoi(argv[2]) : 0;
	const uint64_t seed   = argc > 3 ? std::strtoull(argv[3], nullptr, 10) : 1;
	g_p_hole              = argc > 4 ? std::atof(argv[4]) : 0.05;
	g_scale               = argc > 5 ? std::atof(argv[5]) : 1.0;
	Shape shape;
	Generate(frames, seed, shape);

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
	const bool bad = deadlock || diffs != 0 || g_torn.load() != 0 || g_uaf.load() != 0 || g_overlap.load() != 0;
	std::printf("%s\n", bad ? "RESULTADO: FALLO DETECTADO" : "RESULTADO: OK");
	return bad ? 1 : 0;
}
