// wolv-weave-b (2g-2h): simulacion del CAMINO COMPLETO del weave: lector -> workers -> empalme en el hilo GPU, con el
// codigo REAL de weave.h/weave.cpp (hilos, alimentacion, anillo de parcelas, Start/StopAll, BeginParcel/PublishParcel/
// AbandonParcel/PassParcel, DrawScope, Hold, Refuse), de weave-walk.h (el recorrido del worker) y de weave-cut.h (el
// corte del lector: Cut::Run; el orden de apertura del hilo GPU: Cut::Match; el tramo empalmado: Cut::Spliced). Lo
// que en el emulador hace el renderizador va modelado aqui con la misma regla que weaveTurn.cpp:
//  - Un hilo "juego" hace envios con cabeceras PM4 reales: registros (SET_SH_REG), NOP, marcadores, draws directos,
//    CLEAR_STATE y NOP de estado de contexto (los sigue el lector), dispatch que cambia un registro solo en el hilo GPU
//    (el lector no lo ve: "registros"), saltos a otro bufer (el lector pierde el paso), predicados, tipo 0, relleno,
//    puntos de suspension (reinicio). A veces reescribe un envio ya dado al lector ("comandos-cambiados").
//  - Otro hilo del juego escribe memoria (paginas con version) que los draws leen.
//  - El lector (Kyty.WeaveRead de weave.cpp) se pone en paso con el estado que publica el hilo GPU al empezar un envio
//    (el mismo protocolo want/done de weaveTurn.cpp) y corta con Cut::Run.
//  - 8 workers (Kyty.WeaveN de weave.cpp): estado del procesador de la parcela, Walk::Run, cada draw en DrawScope;
//    busqueda en la cache SIN crear (si falta: Weave::Refuse), lecturas de memoria apuntadas con su version.
//  - Hilo GPU (este): cada paquete en orden; Cut::Spliced/Cut::Match; al abrir: espera al worker, comprueba comandos,
//    registros, lecturas y usos de cache; acepta (los draws del tramo solo se cuentan) o la hace el. Bajo Hold cambia
//    generaciones de la cache y borra entradas.
// Referencia: al aceptar, con la memoria del juego quieta, cada draw de la parcela traducido en un hilo desde el estado
// del hilo GPU. Exige 0 diferencias, 0 descuadres de draws, y que se acepten parcelas.
// BUGX: 1 sin comparar comandos; 2 sin comparar registros; 3 sin revalidar lecturas; 4 sin revalidar la cache;
//       5 el tramo empalmado no cuenta su ultimo draw.
// 7 el lector aplica mal un registro indirecto (se salta el ultimo par): el control de estado lo caza.
// 8 el lector no sigue los registros indirectos (lo de a53ff6806: pierde el paso en 0x9F/0x63).
// Recorte (Walk::RunCut, weave-draw.cpp): un draw rechazado ya no tira la parcela; se empalma [first, ultimo draw
// hecho). Los workers aplican 0x9F/0x63 con su copia de la lista, apuntada (ReadLog) y comprobada al abrir.
// 9 el empalme cubre la parcela entera aunque se recorto; 10 el worker no apunta la lista indirecta que leyo (con
// ESCRIBE_TABLAS=1); 11 sin recorte (control: 0 diferencias, menos aceptadas).
// Registros indirectos (0x9F SET_CONTEXT_REG_INDIRECT, 0x63 SET_SH_REG_INDIRECT, 5 dwords, lista de pares en memoria
// del juego, como en el log real del 17/12): el hilo GPU los aplica leyendo la lista; el lector la copia en una
// lectura vigilada (seqlock) y la aplica; la parcela se corta antes (el worker no los toma). ESCRIBE_TABLAS=1: el juego
// reescribe listas ya dadas (el hilo GPU las ve distintas: registros distintos al abrir -> rechazo, 0 diferencias).
// 6 el candado de rangos sucios cogido dos veces con el weave activo (pantalla negra del 17/12: el vigia dice COLGADO).
// (18/12) Paquetes nuevos que la parcela ya no corta: EVENT_WRITE de vaciado parcial (0x46, tipos 7/0xF/0x10: una
// barrera; el worker la graba en su sitio y el hilo GPU, dentro del tramo, no), NOP de marcadores (R 0x0B/0x0C: solo
// estado del hilo GPU, que los sigue haciendo) y SET_BASE (0x11: registro). Y el dispatch que cambia el tamano de ola
// (m_sh_ctx): el lector lo sigue. Se comprueba el FLUJO GRABADO entero (draws y barreras en orden): cada barrera del
// juego sale una sola vez y en su sitio.
// (18/12 c) ACQUIRE_MEM (NOP R 0x14 de 8 dwords y 0x58 de 7) y los eventos de cache (0x16/0x31/0x2A/0x2C/0x2E con indice
// 0 o 7: EmitGuestBarrier) tampoco cortan: el worker graba su barrera en su sitio y el hilo GPU, dentro del tramo, no.
// 0x39 (volcado de oclusion, 4 dwords) y un indice invalido siguen cortando. Y la SUBIDA COMO DEUDA: cada clave de la
// cache tiene su contenido en la GPU (subido) y en la memoria del juego (otro hilo lo cambia); un draw lee lo subido
// tras sincronizar. El worker no sincroniza: apunta la deuda; el hilo GPU, al empalmar, comprueba la generacion y
// sincroniza antes de reproducir. Se compara el contenido que ve cada draw empalmado con un solo hilo.
// 17 el hilo GPU graba tambien el ACQUIRE_MEM dentro del tramo; 18 el worker no graba el evento de cache; 19 el hilo
// GPU no paga las deudas de subida; 20 el empalme paga solo las deudas apuntadas (no la region modificada despues).
// 12 el hilo GPU graba tambien la barrera dentro del tramo (doble); 13 el worker no graba la barrera; 14 el worker la
// graba al final del tramo (fuera de su sitio); 15 el lector no sigue el tamano de ola del dispatch (solo rechazos
// "registros", 0 diferencias); 16 SET_BASE no lo aplica el worker (el control de registros no lo ve: diferencias).
// (18/12 d) DRAW_INDIRECT(_MULTI) (0x24/0x2C): el hilo GPU deja en el estado lo que lee de los argumentos en memoria
// del juego (la instancia inicial en un SGPR: RegInst) o las instancias pendientes (RegPend) que el siguiente draw
// directo toma (NumInstances). El lector lo sigue (WeaveFollowDraw) leyendo la misma memoria por delante; el empalme lo
// comprueba (registros). 21 el lector no sigue el draw indirecto (lo de antes: solo mas rechazos "registros", control);
// 22 el empalme no compara RegInst (diferencias); 23 el lector toma las instancias pendientes ANTES de guardar el
// estado de la parcela (solo rechazos, control); 24 el worker no rechaza un draw con instancias pendientes (diferencias).
// (18/12 e) DEUDA EN ORDEN: RELEASE_MEM (NOP R 0x18), ZPASS_DONE (EVENT_WRITE 0x39) y WRITE_DATA (0x37) ya no cortan
// (salvo interrupcion, data_sel 5, indice/destino invalido o predicado: siguen cortando). El worker graba la barrera de
// RELEASE_MEM en su sitio; el hilo GPU, al recorrer cada paquete, escribe la etiqueta / los datos / el volcado en la
// memoria del juego (deuda pagada en el MISMO punto del recorrido). Lo escrito puede caer en una pagina que leen los
// draws (entonces el empalme tiene que rechazar: "solape") o en etiquetas que el juego espera (el productor espera la
// etiqueta de su envio de hace 3). Se comprueba: cada draw empalmado contra la traduccion EN ORDEN (en su sitio del
// recorrido, con la memoria tal y como esta tras las deudas anteriores), el registro de escrituras (posicion, draws
// recorridos antes, direccion, valor) y los envios por interrupcion (draws grabados antes) frente al envio sin weave.
// 25 el hilo GPU graba tambien la barrera de RELEASE_MEM dentro del tramo; 26 el worker no la graba; 27 el empalme no
// comprueba el solape; 28 el hilo GPU paga las deudas al abrir (todas de golpe, fuera de su sitio).
#include "local/weave-cut.h"
#include "local/weave-parcel.h"
#include "local/weave-walk.h"
#include "local/weave.h"

#include <algorithm>
#include <atomic>
#include <chrono>
#include <condition_variable>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <deque>
#include <memory>
#include <mutex>
#include <random>
#include <shared_mutex>
#include <thread>
#include <unordered_map>
#include <vector>

#ifndef BUGX
#define BUGX 0
#endif

// --- Lo que weave.cpp toma de la plataforma (Linux, sin fijar CPUs) ---
namespace LocalPlatform {
void SetThreadName(const char*) {}
void CoreCounts(uint32_t& c, uint32_t& p, uint32_t& l) { c = p = l = 32; }
void AvoidCpuList(const char*) {}
bool ProcessCpusIdleTime(uint64_t* idle, uint64_t* total) {
	*idle = *total = 0;
	return false;
}
} // namespace LocalPlatform

static constexpr uint32_t Regs = 16, Pages = 32, Keys = 24, NWorkers = 8;

// El estado del procesador (CommandProcessorState: weave-parcel.h solo lo declara).
struct CP {
	uint32_t regs[Regs] {};
	uint32_t saved[Regs] {};
	uint32_t marker = 0;
	bool     pushed = false;
	bool operator==(const CP&) const = default;
};
namespace Libs::Graphics {
struct CommandProcessorState {
	CP cp;
};
} // namespace Libs::Graphics

static uint32_t Mix(uint32_t a, uint32_t b) {
	a ^= b + 0x9e3779b9u + (a << 6) + (a >> 2);
	return a * 0x5bd1e995u;
}

// --- Memoria del juego: valor y version en un atomico ---
static std::atomic<uint64_t> g_pages[Pages];
static std::mutex            g_game; // el escritor la coge; el hilo GPU la coge para la referencia
// --- Cache (como BufferCache: la estructura es del hilo GPU, cambios bajo Hold; los workers leen en DrawScope) ---
static std::mutex                             g_cache_mutex;
// wolv-weave-b (arreglo pantalla negra): m_dirty_ranges_mutex de BufferCache. El hilo GPU lo coge en exclusiva para
// restar rangos (RefineWithWriteBitmap, en cada lectura de lo que escribio un dispatch); los workers en compartido
// (HasGpuDirtyBytesShared). BUGX=6 repite el fallo: con el weave activo se volvia a coger dentro (bloqueo del hilo).
static std::shared_mutex g_dirty_mutex;
static uint64_t          g_dirty_ranges = 0;
static std::atomic<uint64_t> g_progress {0};
static bool              g_compute_start = false; // ESCENARIO=computo: arranque solo con dispatches (log del 17/12)
static void RefineWithWriteBitmap() {
	std::unique_lock lock(g_dirty_mutex);
	g_dirty_ranges++;
#if BUGX == 6
	std::unique_lock weave_lock(g_dirty_mutex, std::defer_lock);
	if (Weave::Active()) weave_lock.lock();
#endif
	g_dirty_ranges--;
}
static std::unordered_map<uint32_t, uint64_t> g_cache; // clave -> generacion
// (18/12 c) El contenido de cada clave: en la memoria del juego (lo cambia el escritor, bajo g_game) y el subido a la
// GPU (solo el hilo GPU lo cambia al sincronizar). Modificada: distintos.
static std::atomic<uint64_t> g_mem[Keys], g_uploaded[Keys];
static std::atomic<uint64_t> g_debts_noted {0}, g_debts_paid {0}, g_content_checked {0}, g_content_diffs {0};
static uint64_t                               g_cache_serial = 0;

// --- (18/12 e) Etiquetas y direcciones del juego: paginas (las leen los draws) y etiquetas (las espera el juego) ---
static constexpr uint32_t Labels = 16;
static std::atomic<uint64_t> g_labels[Labels];
static std::atomic<uint64_t> g_label_waits {0};
static constexpr uint64_t PageAddr(uint32_t page) { return 0x10000ull + uint64_t {page} * 0x100u; }
static constexpr uint64_t LabelAddr(uint32_t label) { return 0x100000ull + uint64_t {label} * 0x100u; }
// --- PM4 ---
static constexpr uint32_t H(uint32_t op, uint32_t count, uint32_t r = 0) {
	return 0xC0000000u | (count << 16u) | (op << 8u) | (r << 2u);
}
static constexpr uint32_t OpCxInd = 0x9F, OpShInd = 0x63;
static constexpr uint32_t OpSetSh = 0x76, OpNop = 0x10, OpDrawAuto = 0x2D, OpClear = 0x12, OpDispatch = 0x15,
                          OpIb = 0x3F, OpSetBase = 0x11, OpEvent = 0x46;
// (18/12) El tamano de ola del CS y la base indirecta: dos registros del modelo.
static constexpr uint32_t RegWave = Regs - 1, RegBase = Regs - 2;
// (18/12 d) Lo que deja un draw indirecto: la instancia inicial (SGPR) y las instancias pendientes (pagina + 1).
static constexpr uint32_t RegInst = Regs - 3, RegPend = Regs - 4, OpDrawInd = 0x24, OpDrawIndMulti = 0x2C;
static uint32_t ArgsOf(uint32_t page) { return static_cast<uint32_t>(g_pages[page % Pages].load(std::memory_order_acquire)) & 0xffffu; }
// El hilo GPU (CpOpDrawIndirect/Multi) y el lector (WeaveFollowDraw): el mismo efecto en el estado.
static void IndirectDrawState(CP& cp, const uint32_t* p) {
	if (((p[0] >> 8u) & 0xffu) == OpDrawIndMulti) cp.regs[RegInst] = ArgsOf(p[1]) ^ p[2]; // (indice de draw y start)
	else cp.regs[RegPend] = p[1] % Pages + 1;
}
// Un draw directo con instancias pendientes (NumInstances): las toma.
static void TakePending(CP& cp) {
	if (cp.regs[RegPend] == 0) return;
	cp.regs[RegInst] = ArgsOf(cp.regs[RegPend] - 1);
	cp.regs[RegPend] = 0;
}
static std::atomic<uint64_t> g_indraw_followed {0}, g_indraw_gpu {0}, g_pending_taken {0};
static constexpr uint32_t WaveOf(uint32_t mode) { return ((mode >> 15u) & 1u) != 0 ? 32u : 64u; }
// El flujo grabado: un draw (su hash) o una barrera (FlushTag | tipo | posicion del paquete en el envio).
static constexpr uint64_t FlushTag = 1ull << 63u;
// (18/12 c) La ficha de una barrera del flujo: su paquete (opcode y tipo) y su posicion.
static uint64_t FlushToken(const uint32_t* q, const uint32_t* base) {
	const uint32_t op = (q[0] >> 8u) & 0xffu;
	const uint32_t what = op == OpEvent ? (q[1] & 0x3fu) : 0x100u | op;
	return FlushTag | (uint64_t {what} << 32u) | static_cast<uint64_t>(q - base);
}

// Un paquete de registros: los mismos efectos en el hilo GPU, el lector y el worker (el "manejador").
static uint32_t ApplyRegister(CP& cp, const uint32_t* p) {
	if (((p[0] >> 8u) & 0xffu) == OpSetBase) { // (18/12) SET_BASE: la base de los argumentos indirectos
		cp.regs[RegBase] = p[2];
		return 4;
	}
	const uint32_t count = (p[0] >> 16u) & 0x3fffu; // valores (tras el registro base)
	const uint32_t base  = p[1];
	for (uint32_t i = 0; i < count; i++) cp.regs[(base + i) % Regs] = p[2 + i];
	return count + 2;
}
// Listas de pares de los registros indirectos (memoria del juego; version par = quieta, impar = escribiendose).
struct PairTable {
	std::atomic<uint64_t> version {0};
	uint32_t              count = 0;
	std::atomic<uint32_t> pairs[16];
};
static std::mutex                              g_tables_mutex;
static std::deque<std::unique_ptr<PairTable>> g_tables;
static bool                                    g_write_tables = false, g_write_tables_fast = false;
static PairTable& Table(uint32_t index) {
	std::lock_guard lock(g_tables_mutex);
	return *g_tables[index];
}
// El manejador (CpOpIndirectCxRegs/ShRegs): pares {registro, valor} de una lista.
static void ApplyPairs(CP& cp, const uint32_t* pairs, uint32_t count) {
	for (uint32_t i = 0; i < count; i++) cp.regs[pairs[i * 2] % Regs] = pairs[i * 2 + 1];
}
// Hilo GPU: la lista en su sitio.
static void GpuIndirect(CP& cp, const uint32_t* p) {
	auto&    t = Table(p[1]);
	uint32_t local[32];
	const uint32_t count = p[4] & 0x3fffu;
	for (uint32_t i = 0; i < count * 2; i++) local[i] = t.pairs[i].load(std::memory_order_relaxed);
	ApplyPairs(cp, local, count);
}
// Lector: lectura vigilada (si cambia mientras, false: pierde el paso).
static bool ReaderIndirect(CP& cp, const uint32_t* p, uint32_t dwords) {
	if (dwords != 5) return false;
	const uint32_t count = p[4] & 0x3fffu;
	if (count == 0) return true;
	auto&          t     = Table(p[1]);
	const uint64_t stamp = t.version.load(std::memory_order_acquire);
	if ((stamp & 1u) != 0) return false;
	uint32_t local[32];
	for (uint32_t i = 0; i < count * 2; i++) local[i] = t.pairs[i].load(std::memory_order_relaxed);
	std::atomic_thread_fence(std::memory_order_acquire);
	if (t.version.load(std::memory_order_relaxed) != stamp) return false;
#if BUGX == 7
	ApplyPairs(cp, local, count - 1);
#else
	ApplyPairs(cp, local, count);
#endif
	return true;
}
// Control de estado: lo que el lector dejo en los registros de cada paquete indirecto (envio, posicion) frente a lo
// que deja el hilo GPU en el mismo paquete.
static std::mutex                                                 g_check_mutex;
static std::unordered_map<uint64_t, std::vector<uint32_t>>        g_check;
static std::atomic<uint64_t> g_ind_followed {0}, g_ind_lost {0}, g_ind_checked {0}, g_ind_state_diff {0};
static uint64_t CheckKey(uint64_t seq, uint32_t pos) { return (seq << 24u) | pos; }
static std::vector<uint32_t> TouchedValues(const CP& cp, const uint32_t* p) {
	auto&                 t = Table(p[1]);
	std::vector<uint32_t> out;
	for (uint32_t i = 0; i < (p[4] & 0x3fffu); i++) out.push_back(cp.regs[t.pairs[i * 2].load() % Regs]);
	return out;
}
static void ApplyContextOp(CP& cp, uint32_t op) {
	if (op == 0) std::memset(cp.regs, 0, sizeof(cp.regs));
	if (op == 1 || op == 3) {
		std::memcpy(cp.saved, cp.regs, sizeof(cp.regs));
		cp.pushed = true;
	}
	if (op == 3) std::memset(cp.regs, 0, sizeof(cp.regs));
	if (op == 2 && cp.pushed) {
		std::memcpy(cp.regs, cp.saved, sizeof(cp.regs));
		cp.pushed = false;
	}
}
static void ApplyMarker(CP& cp, uint32_t id) {
	if (id == 0x4 || id == 0xd) cp.marker = id;
}

// --- La traduccion de un draw ---
struct Read {
	uint32_t page;
	uint64_t value;
};
struct Use {
	uint32_t key;
	uint64_t gen;
	bool     debt = false; // (18/12 c) region modificada: la sincroniza el hilo GPU al empalmar
};
struct DrawOut {
	uint32_t hash;
};
// Gpu: crea bajo Hold; Worker: sin crear (Weave::Refuse); Peek: sin crear, la referencia (0xdeadbeef si falta).
enum class Mode { Gpu, Worker, Peek };
static uint32_t Translate(const CP& cp, const uint32_t* p, Mode mode, std::vector<Read>* reads, std::vector<Use>* uses) {
	uint32_t h = Mix(cp.marker, p[1]);
	for (uint32_t i = 0; i < Regs; i++) h = Mix(h, cp.regs[i]);
	// (El coste de traducir un draw, el mismo en el worker y en el hilo GPU.)
	for (uint32_t k = 0; k < 1500; k++) h = Mix(h, k);
	const uint32_t page  = cp.regs[1] % Pages;
	const uint64_t value = g_pages[page].load(std::memory_order_acquire);
	if (reads) reads->push_back({page, value});
	h = Mix(h, static_cast<uint32_t>(value)) ^ static_cast<uint32_t>(value >> 32u);
	const uint32_t key = cp.regs[2] % Keys;
	uint64_t       gen = 0;
	{
		std::unique_lock lock(g_cache_mutex);
		auto             it = g_cache.find(key);
		if (it == g_cache.end()) {
			if (mode == Mode::Peek) return 0xdeadbeefu;
			if (mode == Mode::Worker) {
				lock.unlock();
				Weave::Refuse("bufer-no-creado");
			}
			lock.unlock();
			const Weave::Hold hold;
			std::lock_guard   relock(g_cache_mutex);
			it = g_cache.emplace(key, ++g_cache_serial).first;
		}
		gen = it->second;
	}
	// (18/12 c) ObtainBuffer: el hilo GPU sincroniza (lo subido = la memoria); el worker apunta la deuda.
	const bool modified = g_mem[key].load(std::memory_order_acquire) != g_uploaded[key].load(std::memory_order_acquire);
	if (mode == Mode::Gpu && modified) g_uploaded[key].store(g_mem[key].load(std::memory_order_acquire), std::memory_order_release);
	if (uses) uses->push_back({key, gen, mode == Mode::Worker && modified});
	if (mode == Mode::Worker && modified) g_debts_noted++;
	return Mix(h, static_cast<uint32_t>(gen));
}

// --- Lo que un worker deja por ranura ---
struct TableRead { // una lista de registros indirectos leida por el worker (el ReadLog real)
	uint32_t              index;
	std::vector<uint32_t> words;
};
struct SimResult {
	std::vector<uint32_t>  hashes;
	std::vector<uint64_t>  stream; // (18/12) lo grabado en orden: draws y barreras
	std::vector<uint32_t>  stream_pos; // (18/12) y el paquete de cada uno (posicion en el envio)
	std::vector<Read>      reads;
	std::vector<Use>       uses;
	std::vector<TableRead> tables;
	const uint32_t*        end     = nullptr; // splice_end (direccion del juego)
	const char*            cut     = nullptr; // cut_reason
	bool                   spoiled = true;
};
static std::atomic<uint64_t> g_worker_ind {0}, g_cut_parcels {0}, g_worker_debt_barriers {0};
// Worker: la lista con lectura vigilada (seqlock), apuntada con sus palabras; false si cambia mientras.
static bool WorkerIndirect(CP& cp, const uint32_t* p, std::vector<TableRead>& tables) {
	const uint32_t count = p[4] & 0x3fffu;
	if (count == 0) return true;
	auto&          t     = Table(p[1]);
	const uint64_t stamp = t.version.load(std::memory_order_acquire);
	if ((stamp & 1u) != 0) return false;
	std::vector<uint32_t> local(count * 2);
	for (uint32_t i = 0; i < count * 2; i++) local[i] = t.pairs[i].load(std::memory_order_relaxed);
	std::atomic_thread_fence(std::memory_order_acquire);
	if (t.version.load(std::memory_order_relaxed) != stamp) return false;
	ApplyPairs(cp, local.data(), count);
#if BUGX != 10
	tables.push_back({p[1], std::move(local)});
#endif
	g_worker_ind++;
	return true;
}
static SimResult g_results[Weave::ParcelSlots];

static void Make(uint32_t worker, Weave::Parcel& parcel) {
	auto& r = g_results[parcel.serial % Weave::ParcelSlots];
	r.hashes.clear();
	r.stream.clear();
	r.stream_pos.clear();
	r.reads.clear();
	r.uses.clear();
	r.tables.clear();
	r.end     = nullptr;
	r.cut     = nullptr;
	r.spoiled = true;
	if (parcel.cp_state == nullptr || parcel.commands == nullptr) return;
	{
		std::shared_lock dirty(g_dirty_mutex); // (HasGpuDirtyBytesShared)
		(void)g_dirty_ranges;
	}
	CP              cp   = parcel.cp_state->cp;
	const uint32_t* copy = parcel.commands->data();
	struct Ops {
		uint32_t       worker;
		Weave::Parcel& parcel;
		SimResult&     r;
		CP&            cp;
		const uint32_t* copy;
		const uint32_t* made_end = nullptr;
		bool           Dropped() const { return parcel.dropped.load(std::memory_order_relaxed); }
		void           Marker(uint32_t id) { ApplyMarker(cp, id); }
		uint32_t       Register(const uint32_t* p, uint64_t, const char*&) {
#if BUGX == 16
			if (((p[0] >> 8u) & 0xffu) == OpSetBase) return 4;
#endif
			return ApplyRegister(cp, p);
		}
		std::vector<uint64_t> held; // (BUGX 14)
		std::vector<uint32_t> held_pos;
		uint32_t       Flush(const uint32_t* p, uint64_t left, const char*& why) {
			if (left < 2) {
				why = "evento";
				return 0;
			}
			const uint64_t token = FlushToken(p, copy);
			// (18/12 e) deuda en orden: ZPASS/WRITE_DATA no graban nada; RELEASE_MEM su barrera si la lleva.
			{
				const auto debt = Weave::Walk::DebtOf(p, Weave::Walk::Length(p[0]));
#if BUGX == 26
				if (debt == Weave::Walk::Debt::ReleaseMem) return Weave::Walk::Length(p[0]);
#endif
				if (debt == Weave::Walk::Debt::Zpass || debt == Weave::Walk::Debt::WriteData ||
				    (debt == Weave::Walk::Debt::ReleaseMem && !Weave::Walk::ReleaseMemBarrier(p)))
					return Weave::Walk::Length(p[0]) <= left ? Weave::Walk::Length(p[0]) : 0;
				g_worker_debt_barriers += debt == Weave::Walk::Debt::ReleaseMem;
			}
#if BUGX == 18
			if (((p[0] >> 8u) & 0xffu) == OpEvent && (p[1] & 0x3fu) == 0x2Cu) return Weave::Walk::Length(p[0]);
#endif
#if BUGX == 13
			(void)token;
#elif BUGX == 14
			held.push_back(token);
			held_pos.push_back(static_cast<uint32_t>(p - copy));
#else
			r.stream.push_back(token);
			r.stream_pos.push_back(static_cast<uint32_t>(p - copy));
#endif
			return Weave::Walk::Length(p[0]) <= left ? Weave::Walk::Length(p[0]) : 0;
		}
		uint32_t       Indirect(const uint32_t* p, uint64_t left, const char*& why) {
			if (left < 5 || !WorkerIndirect(cp, p, r.tables)) {
				why = "registro-indirecto";
				return 0;
			}
			return 5;
		}
		uint32_t       Draw(const uint32_t* p, uint64_t left, const char*& why) {
			const Weave::DrawScope scope(worker);
			// LENTO=1: de vez en cuando un draw de worker tarda 80 ms (red de seguridad: el Hold del hilo GPU corta el
			// weave a los 50 ms con "[weave] espera-cortada" y el camino termina igual, todo en el hilo GPU).
			static const bool slow = std::getenv("LENTO") != nullptr;
			if (slow && (p[1] % 997) == 0) std::this_thread::sleep_for(std::chrono::milliseconds(80));
			try {
#if BUGX != 24
				if (cp.regs[RegPend] != 0) Weave::Refuse("instancias-indirectas"); // (NumInstances: KeepsOut)
#else
				TakePending(cp);
#endif
				r.hashes.push_back(Translate(cp, p, Mode::Worker, &r.reads, &r.uses));
				r.stream.push_back(r.hashes.back());
				r.stream_pos.push_back(static_cast<uint32_t>(p - copy));
			} catch (const Weave::Refused& refused) {
				why = refused.what;
				return 0;
			}
			return Weave::Walk::Length(p[0]) <= left ? Weave::Walk::Length(p[0]) : 0;
		}
		void Made(const uint32_t* p, uint32_t dwords) { made_end = p + dwords; }
		void Progress(const uint32_t* p) { parcel.progress.store(static_cast<uint64_t>(p - parcel.commands->data()), std::memory_order_relaxed); }
	};
	// El recorte real (Walk::RunCut): cada vuelta desde cero.
	const auto pass = [&](const uint32_t* stop, const uint32_t*& made_end) -> const char* {
		r.hashes.clear();
		r.stream.clear();
		r.stream_pos.clear();
		r.reads.clear();
		r.uses.clear();
		r.tables.clear();
		cp = parcel.cp_state->cp;
		Ops ops {worker, parcel, r, cp, copy};
		const char* why = Weave::Walk::Run(copy + (parcel.first - parcel.guest), stop, ops);
		made_end        = ops.made_end;
		r.stream.insert(r.stream.end(), ops.held.begin(), ops.held.end()); // (BUGX 14: al final)
		r.stream_pos.insert(r.stream_pos.end(), ops.held_pos.begin(), ops.held_pos.end());
		return why;
	};
	const char*     why  = nullptr;
	const char*     cut  = nullptr;
#if BUGX == 11
	// (sin recorte: la primera vuelta que falla tira la parcela; igual de correcto, menos aceptadas)
	const uint32_t* dummy = nullptr;
	const uint32_t* stop  = pass(copy + (parcel.end - parcel.guest), dummy) == nullptr ? copy + (parcel.end - parcel.guest) : nullptr;
#else
	const uint32_t* stop = Weave::Walk::RunCut(copy + (parcel.first - parcel.guest), copy + (parcel.end - parcel.guest), pass, why, cut);
#endif
	if (stop == nullptr) return;
	r.end     = parcel.guest + (stop - copy);
	r.cut     = cut;
	r.spoiled = false;
}
static void Release(Weave::Parcel& parcel) {
	parcel.commands.reset();
	parcel.cp_state.reset();
}

// --- Envios ---
struct Submission {
	uint64_t                                     seq = 0;
	std::shared_ptr<std::vector<uint32_t>>       live; // lo que recorre el hilo GPU
	std::shared_ptr<const std::vector<uint32_t>> fed;  // lo que se dio al lector
	bool                                         suspend = false;
};
static std::mutex              g_queue_mutex;
static std::condition_variable g_queue_cv;
static std::deque<Submission>  g_queue;
static bool                    g_producer_done = false;

// --- Puesta en paso (el protocolo de weaveTurn.cpp) ---
static std::atomic<uint64_t>                                      g_post_want {0}, g_post_done {0};
static std::mutex                                                 g_post_mutex;
static uint64_t                                                   g_post_seq = 0;
static std::shared_ptr<const Libs::Graphics::CommandProcessorState> g_post_state;
static std::atomic<bool>                                          g_out_of_step {true};
static std::atomic<uint64_t>                                      g_syncs {0}, g_sync_missed {0}, g_lost_step {0};

static bool Sync(CP& cp, uint64_t sequence) {
	g_post_want.store(sequence, std::memory_order_seq_cst);
	for (;;) {
		if (Weave::Stopping() || !Weave::Active()) {
			g_post_want.store(0);
			return false;
		}
		const auto seen = Weave::ReaderWakes();
		if (g_post_done.load(std::memory_order_seq_cst) >= sequence) break;
		Weave::WaitReader(seen);
	}
	g_post_want.store(0, std::memory_order_seq_cst);
	std::shared_ptr<const Libs::Graphics::CommandProcessorState> state;
	{
		std::lock_guard lock(g_post_mutex);
		if (g_post_seq == sequence) state = g_post_state;
	}
	if (state == nullptr) {
		g_sync_missed++;
		return false;
	}
	cp = state->cp;
	g_syncs++;
	return true;
}

static void ReaderBody() {
	CP       cp;
	bool     in_step  = false;
	uint64_t last_seq = 0;
	for (;;) {
		if (Weave::Stopping()) return;
		const auto  seen = Weave::ReaderWakes();
		Weave::Feed feed;
		if (!Weave::PeekFeed(feed)) {
			Weave::WaitReader(seen);
			continue;
		}
		Weave::TakeFeed();
		if (feed.sequence != last_seq + 1 || feed.reset || g_out_of_step.exchange(false)) in_step = false;
		last_seq = feed.sequence;
		if (!in_step) in_step = Sync(cp, feed.sequence);
		if (!in_step) continue;
		struct Ops {
			CP&                                                 cp;
			const Weave::Feed&                                  feed;
			Weave::Parcel*                                      parcel = nullptr;
			static bool Stopping() { return Weave::Stopping(); }
			bool        Register(const uint32_t* p, uint64_t, uint32_t& taken) {
				taken = ApplyRegister(cp, p);
				return true;
			}
			void Marker(uint32_t id) { ApplyMarker(cp, id); }
			bool StateOnly(const uint32_t* p, uint32_t dwords) {
				if ((p[0] & 1u) != 0) return false;
				const uint32_t op = Weave::Walk::Opcode(p[0]);
				if (op == Weave::Cut::OpClearState) {
					ApplyContextOp(cp, 0);
					return true;
				}
				if (op == OpNop && ((p[0] >> 2u) & 0x3fu) == Weave::Cut::RContextState && dwords == 3 && p[1] <= 3) {
					ApplyContextOp(cp, p[1]);
					return true;
				}
				if (op == OpDispatch && dwords == 3) { // (18/12) el tamano de ola (SetCsWaveSize)
#if BUGX != 15
					if (p[1] == 0xfffffffeu) cp.regs[RegWave] = WaveOf(p[2]);
#endif
					return p[1] == 0xffffffffu || p[1] == 0xfffffffeu; // (otro: un registro que solo ve el hilo GPU)
				}
				if ((op == OpDrawInd || op == OpDrawIndMulti) && dwords == 3) { // (18/12 d)
#if BUGX == 21
					return false;
#endif
					IndirectDrawState(cp, p);
					g_indraw_followed++;
					return true;
				}
				if (op == OpCxInd || op == OpShInd) {
#if BUGX == 8
					g_ind_lost++;
					return false;
#endif
					if (!ReaderIndirect(cp, p, dwords)) {
						g_ind_lost++;
						return false;
					}
					g_ind_followed++;
					if (!g_write_tables) {
						const uint32_t  pos = static_cast<uint32_t>(p - feed.owned->data());
						std::lock_guard lock(g_check_mutex);
						g_check[CheckKey(feed.sequence, pos)] = TouchedValues(cp, p);
					}
					return true;
				}
				return false;
			}
			bool Draw(uint32_t at) {
#if BUGX == 23
				TakePending(cp);
#endif
				if (parcel != nullptr) {
					TakePending(cp);
					return true;
				}
				parcel = Weave::BeginParcel();
				if (parcel == nullptr) return false;
				auto state = std::make_shared<Libs::Graphics::CommandProcessorState>();
				state->cp  = cp;
				TakePending(cp); // (18/12 d) despues de guardar: el hilo GPU compara el estado de ANTES del draw
				parcel->sequence = feed.sequence;
				parcel->guest    = feed.commands;
				parcel->first    = feed.commands + at;
				parcel->commands = feed.owned;
				parcel->cp_state = std::move(state);
				return true;
			}
			void Close(uint32_t at, uint32_t draws) {
				if (parcel == nullptr) return;
				parcel->end   = feed.commands + at;
				parcel->draws = draws;
				if (draws >= 4) Weave::PublishParcel(*parcel);
				else Weave::AbandonParcel(*parcel);
				parcel = nullptr;
			}
		} ops {cp, feed};
		in_step = Weave::Cut::Run(feed.owned->data(), static_cast<uint32_t>(feed.owned->size()), 128, ops);
		if (!in_step) g_lost_step++;
	}
}

// --- El juego: envios ---
static void Producer(uint64_t submissions, uint32_t seed) {
	std::mt19937 rng(seed);
	auto         rnd = [&](uint32_t n) { return static_cast<uint32_t>(rng() % n); };
	uint64_t     seq = 0;
	bool         reset = true;
	for (uint64_t s = 0; s < submissions; s++) {
		if (rnd(50) == 0) { // punto de suspension: reinicio del procesador
			std::lock_guard lock(g_queue_mutex);
			g_queue.push_back({0, nullptr, nullptr, true});
			reset = true;
			g_queue_cv.notify_one();
			continue;
		}
		auto           cmds = std::make_shared<std::vector<uint32_t>>();
		const uint32_t n    = 60 + rnd(400);
		for (uint32_t i = 0; i < n; i++) {
			const uint32_t k = rnd(100);
			if (k < 30) {
				const uint32_t count = 1 + rnd(3);
				cmds->push_back(H(OpSetSh, count));
				cmds->push_back(rnd(Regs));
				for (uint32_t v = 0; v < count; v++) cmds->push_back(rnd(64));
			} else if (k < 70 && g_compute_start && s < submissions * 3 / 4) {
				cmds->push_back(H(OpDispatch, 1)); // (arranque solo con computo: ningun draw)
				cmds->push_back(0xffffffffu);
				cmds->push_back(rnd(64));
			} else if (k < 70 && rnd(10) == 0) { // (18/12 d) draw indirecto (a veces con predicado: pierde el paso)
				cmds->push_back(H(rnd(2) ? OpDrawInd : OpDrawIndMulti, 1) | (rnd(20) == 0 ? 1u : 0u));
				cmds->push_back(rnd(Pages));
				cmds->push_back(rnd(4));
			} else if (k < 70) {
				cmds->push_back(H(OpDrawAuto, 1));
				cmds->push_back(rnd(1000));
				cmds->push_back(0);
			} else if (k < 75) {
				cmds->push_back(H(OpNop, 0));
				cmds->push_back(rnd(2) ? 0x68750000u | (rnd(2) ? 0x4u : 0xdu) : 0u);
			} else if (k < 79) {
				cmds->push_back(H(OpNop, 1, 0x1A)); // estado de contexto
				cmds->push_back(rnd(4));
				cmds->push_back(0);
			} else if (k < 80) {
				cmds->push_back(H(OpClear, 0));
				cmds->push_back(0);
			} else if (k < 84) { // dispatch: un registro que solo cambia el hilo GPU (a veces), o el tamano de ola
				cmds->push_back(H(OpDispatch, 1));
				const uint32_t what = rnd(4);
				cmds->push_back(what == 0 ? rnd(Regs) : what == 1 ? 0xfffffffeu : 0xffffffffu);
				cmds->push_back(what == 1 ? (rnd(2) << 15u) | rnd(64) : rnd(64));
				if (rnd(16) == 0) (*cmds)[cmds->size() - 3] |= 1u; // (con predicado: el lector pierde el paso)
			} else if (k < 85) { // salto a otro bufer: cambia un registro; el lector pierde el paso
				cmds->push_back(H(OpIb, 2));
				cmds->push_back(rnd(Regs));
				cmds->push_back(rnd(64));
				cmds->push_back(0);
			} else if (k < 87) { // draw con predicado: lo hace el hilo GPU
				cmds->push_back(H(OpDrawAuto, 1) | 1u);
				cmds->push_back(rnd(1000));
				cmds->push_back(0);
			} else if (k < 88) {
				cmds->push_back(0x00010000u); // tipo 0, 3 dwords
				cmds->push_back(0);
				cmds->push_back(0);
			} else if (k < 89) {
				cmds->push_back(0x80000000u);
			} else if (k >= 94 && k < 96) { // (18/12) EVENT_WRITE: vaciado parcial (7, 0xF, 0x10) u otro evento (0x16)
				const uint32_t types[4] = {0x07u, 0x0Fu, 0x10u, 0x16u};
				cmds->push_back(H(OpEvent, 0));
				cmds->push_back(0x400u | types[rnd(8) == 0 ? 3 : rnd(3)]);
			} else if (k == 96) { // (18/12) NOP de marcador (R 0x0B push con nombre, 0x0C pop) o SET_BASE
				const uint32_t w = rnd(3);
				if (w == 0) {
					cmds->push_back(H(OpNop, 1, 0x0B));
					cmds->push_back(0x6e656353u);
					cmds->push_back(0x65u);
				} else if (w == 1) {
					cmds->push_back(H(OpNop, 0, 0x0C));
					cmds->push_back(0);
				} else {
					cmds->push_back(H(OpSetBase, 2));
					cmds->push_back(1);
					cmds->push_back(rnd(1u << 20u) << 3u);
					cmds->push_back(0);
				}
			} else if (k == 97) { // (18/12 c) ACQUIRE_MEM: NOP R 0x14 (8 dwords) o 0x58 (7 dwords)
				if (rnd(3) != 0) {
					cmds->push_back(H(OpNop, 6, 0x14));
					for (int w = 0; w < 7; w++) cmds->push_back(rnd(64));
				} else {
					cmds->push_back(0xC0055800u);
					for (int w = 0; w < 6; w++) cmds->push_back(rnd(64));
				}
			} else if (k == 98) { // (18/12 c) eventos de cache (indice 0 o 7; a veces otro: corta) u oclusion (0x39)
				const uint32_t types[5] = {0x16u, 0x31u, 0x2Au, 0x2Cu, 0x2Eu};
				if (rnd(10) == 0) {
					cmds->push_back(H(OpEvent, 2));
					cmds->push_back(0x100u | 0x39u);
					cmds->push_back(rnd(64) << 3u);
					cmds->push_back(0);
				} else {
					cmds->push_back(H(OpEvent, 0));
					const uint32_t index = rnd(12) == 0 ? 3u : (rnd(2) ? 7u : 0u);
					cmds->push_back((index << 8u) | types[rnd(5) == 0 ? rnd(5) : 3]);
				}
			} else if (k == 99 || (k >= 89 && k < 90)) { // (18/12 e) RELEASE_MEM / WRITE_DATA / ZPASS_DONE
				const uint32_t what = rnd(10);
				const uint64_t address = rnd(5) == 0 ? PageAddr(rnd(Pages)) : LabelAddr(1 + rnd(Labels - 1));
				if (what < 4) {
					const uint32_t data_sel = rnd(20) == 0 ? 5u : rnd(4);
					const uint32_t sel      = rnd(10) == 0 ? 1u + rnd(2) : (rnd(2) ? 3u : 0u);
					cmds->push_back(0xC0061060u);
					cmds->push_back((rnd(2) ? 0x28u : 0x14u) | ((rnd(3) == 0 ? (1u << 9u) : 0u) << 12u));
					cmds->push_back((data_sel << 29u) | (sel << 24u));
					cmds->push_back(static_cast<uint32_t>(address));
					cmds->push_back(static_cast<uint32_t>(address >> 32u));
					cmds->push_back(rnd(1u << 16u));
					cmds->push_back(0);
					cmds->push_back(0);
				} else if (what < 7) {
					const uint32_t n = 1 + rnd(2);
					cmds->push_back(H(0x37, 2 + n));
					cmds->push_back((1u << 30u) | (1u << 9u) | (rnd(3) == 0 ? (1u << 16u) : 0u)); // (dst_sel 5)
					cmds->push_back(static_cast<uint32_t>(address));
					cmds->push_back(static_cast<uint32_t>(address >> 32u));
					for (uint32_t v = 0; v < n; v++) cmds->push_back(rnd(1u << 16u));
				} else {
					cmds->push_back(H(OpEvent, 2));
					cmds->push_back((rnd(10) == 0 ? 0u : 0x100u) | 0x39u);
					cmds->push_back(static_cast<uint32_t>(address));
					cmds->push_back(static_cast<uint32_t>(address >> 32u));
				}
			} else if (k < 94) { // registro indirecto (0x9F / 0x63): lista de pares en memoria del juego
				auto           t     = std::make_unique<PairTable>();
				const uint32_t count = 1 + rnd(8);
				t->count             = count;
				for (uint32_t v = 0; v < count; v++) {
					t->pairs[v * 2].store(rnd(Regs));
					t->pairs[v * 2 + 1].store(rnd(64));
				}
				uint32_t index;
				{
					std::lock_guard lock(g_tables_mutex);
					index = static_cast<uint32_t>(g_tables.size());
					g_tables.push_back(std::move(t));
				}
				cmds->push_back(H(rnd(2) ? OpCxInd : OpShInd, 3));
				cmds->push_back(index);
				cmds->push_back(0);
				cmds->push_back(0x80000000u);
				cmds->push_back(count);
			} else {
				cmds->push_back(H(OpSetSh, 2));
				cmds->push_back(1 + rnd(2));
				cmds->push_back(rnd(64));
				cmds->push_back(rnd(64));
			}
		}
		// (18/12 e) La etiqueta del envio (RELEASE_MEM data_sel 1, sin interrupcion): el juego la espera 3 envios despues.
		cmds->push_back(0xC0061060u);
		cmds->push_back(0x14u);
		cmds->push_back(1u << 29u);
		cmds->push_back(static_cast<uint32_t>(LabelAddr(0)));
		cmds->push_back(0);
		cmds->push_back(static_cast<uint32_t>(seq + 1));
		cmds->push_back(0);
		cmds->push_back(0);
		if (seq >= 3) {
			while (g_labels[0].load(std::memory_order_acquire) < seq - 2) std::this_thread::yield();
			g_label_waits++;
		}
		auto fed = std::make_shared<const std::vector<uint32_t>>(*cmds);
		// A veces el juego reescribe un registro del envio despues de darlo (el lector tiene la copia vieja).
		if (rnd(8) == 0) {
			for (uint32_t i = 0; i + 2 < cmds->size(); i++)
				if ((*cmds)[i] == H(OpSetSh, 2)) {
					(*cmds)[i + 2] ^= 1u + rnd(7);
					break;
				}
		}
		Weave::Feed feed;
		feed.sequence = ++seq;
		feed.commands = cmds->data();
		feed.dwords   = static_cast<uint32_t>(cmds->size());
		feed.reset    = reset;
		feed.owned    = fed;
		reset         = false;
		std::unique_lock lock(g_queue_mutex);
		(void)Weave::PushFeed(feed); // (con el candado de la cola, como GuestGpu::Enqueue)
		g_queue.push_back({seq, cmds, fed, false});
		g_queue_cv.notify_one();
		// No mas de 64 envios por delante del hilo GPU.
		while (g_queue.size() > 64) {
			lock.unlock();
			std::this_thread::yield();
			lock.lock();
		}
	}
	std::lock_guard lock(g_queue_mutex);
	g_producer_done = true;
	g_queue_cv.notify_all();
}

static std::atomic<bool> g_writer_stop {false};
static void Writer(uint32_t seed) {
	std::mt19937 rng(seed);
	while (!g_writer_stop.load(std::memory_order_relaxed)) {
		{
			std::lock_guard lock(g_game);
			const uint32_t  page = rng() % Pages;
			const uint64_t  old  = g_pages[page].load(std::memory_order_relaxed);
			g_pages[page].store((((old >> 32u) + 1) << 32u) | (rng() & 0xffffu), std::memory_order_release);
			if (rng() % 2 == 0) g_mem[rng() % Keys].fetch_add(1, std::memory_order_acq_rel); // (18/12 c) un bufer cambia
		}
		if (g_write_tables) {
			std::lock_guard game(g_game); // (como las paginas: la referencia del hilo GPU ve la memoria quieta)
			PairTable* t = nullptr;
			{
				std::lock_guard lock(g_tables_mutex);
				if (!g_tables.empty()) t = g_tables[g_tables.size() - 1 - rng() % std::min<size_t>(g_tables.size(), g_write_tables_fast ? 2048 : 64)].get();
			}
			if (t != nullptr) {
				t->version.fetch_add(1, std::memory_order_acq_rel);
				t->pairs[(rng() % t->count) * 2 + 1].store(rng() % 64, std::memory_order_relaxed);
				t->version.fetch_add(1, std::memory_order_release);
			}
		}
		// (ESCRIBE_TABLAS=2: el juego reescribe listas sin pausa: el hueco entre la lectura del worker y el empalme.)
		if (!g_write_tables_fast)
			for (int i = 0; i < 200; i++) std::this_thread::yield();
	}
}

// --- Hilo GPU ---
struct GpuStats {
	uint64_t draws = 0, spliced_draws = 0, self_draws = 0, opened = 0, accepted = 0, diffs = 0, miscounts = 0;
	uint64_t flushes = 0, flushes_spliced = 0, stream_diffs = 0, markers = 0, set_bases = 0; // (18/12)
	uint64_t reject_tables = 0, reject_cmds = 0, reject_regs = 0, reject_reads = 0, reject_uses = 0, reject_spoiled = 0, reject_late = 0,
	         reject_worker = 0;
};
static GpuStats g_s;
// (18/12 e) El registro de escrituras del hilo GPU en el envio en curso: (posicion, draws recorridos antes, direccion,
// valor) y los envios por interrupcion (posicion, draws grabados antes). Sin weave: lo mismo calculado del envio.
struct MemEvent {
	uint32_t pos = 0, draws = 0;
	uint64_t address = 0, value = 0;
	bool operator==(const MemEvent&) const = default;
};
static std::vector<MemEvent> g_mem_events;
static uint32_t              g_walked_draws = 0, g_recorded_draws = 0;
static uint64_t              g_zpass_counter = 0;
static std::atomic<uint64_t> g_mem_diffs {0}, g_inorder_checked {0}, g_inorder_diffs {0}, g_debt_rejects {0},
    g_debts_spliced {0}, g_debt_writes {0}, g_interrupts {0};
// Lo que escribe un RELEASE_MEM / ZPASS_DONE / WRITE_DATA (todos, deuda o no; size 0: nada). value: el del paquete.
static bool PacketWrite(const uint32_t* p, uint64_t& address, uint64_t& value, bool& interrupt) {
	const uint32_t op = (p[0] >> 8u) & 0xffu;
	interrupt         = false;
	if (op == OpNop && ((p[0] >> 2u) & 0x3fu) == 0x18u) {
		const uint32_t data_sel = (p[2] >> 29u) & 7u, sel = (p[2] >> 24u) & 7u;
		interrupt = sel == 1u || sel == 2u || sel == 4u;
		address   = Weave::Walk::Address64(p[3], p[4]);
		value     = data_sel == 5u ? 0x6d5u : Weave::Walk::Address64(p[5], p[6]);
		return data_sel != 0u && address != 0;
	}
	if (op == OpEvent && (p[1] & 0x3fu) == 0x39u && Weave::Walk::Length(p[0]) == 4u) {
		address = Weave::Walk::Address64(p[2], p[3]);
		value   = ~0ull; // (el contador sintetico: lo pone el hilo GPU)
		return address != 0 && ((p[1] >> 8u) & 7u) == 1u;
	}
	if (op == 0x37u) {
		address = Weave::Walk::Address64(p[2], p[3]);
		value   = p[Weave::Walk::Length(p[0]) - 1];
		return Weave::Walk::Length(p[0]) > 4u && address != 0;
	}
	return false;
}
// La escritura en la memoria del juego (hilo GPU): una pagina que leen los draws o una etiqueta.
static void ApplyWrite(uint64_t address, uint64_t value) {
	if (address >= PageAddr(0) && address < PageAddr(Pages)) {
		const uint32_t page = static_cast<uint32_t>((address - PageAddr(0)) / 0x100u);
		const uint64_t old  = g_pages[page].load(std::memory_order_relaxed);
		g_pages[page].store((((old >> 32u) + 1) << 32u) | (value & 0xffffu), std::memory_order_release);
	} else if (address >= LabelAddr(0) && address < LabelAddr(Labels)) {
		g_labels[(address - LabelAddr(0)) / 0x100u].store(value, std::memory_order_release);
	}
}
static std::unique_lock<std::mutex> g_splice_game; // (la memoria del juego quieta durante el tramo empalmado)
static std::vector<uint32_t>        g_splice_hashes;
static std::vector<const uint32_t*> g_paid_at_open; // (BUGX 28)
static uint64_t                     g_debt_rejects_counter = 0, g_zpass_expected = 0;
static std::vector<uint32_t> g_out_pos; // (18/12) el flujo grabado del envio en curso (posiciones)
static uint32_t rng_open() {
	static std::mt19937 rng(31);
	return static_cast<uint32_t>(rng());
}

int main(int argc, char** argv) {
	const uint64_t submissions = argc > 1 ? std::strtoull(argv[1], nullptr, 10) : 20000;
	g_write_tables = std::getenv("ESCRIBE_TABLAS") != nullptr;
	g_write_tables_fast = g_write_tables && std::strcmp(std::getenv("ESCRIBE_TABLAS"), "2") == 0;
	if (const char* e = std::getenv("ESCENARIO"); e != nullptr && std::strcmp(e, "computo") == 0) g_compute_start = true;
	// Vigia: si el hilo GPU no avanza en 20 s, esta colgado (pantalla negra).
	std::thread([] {
		uint64_t last = ~0ull;
		for (;;) {
			std::this_thread::sleep_for(std::chrono::seconds(20));
			const uint64_t now = g_progress.load();
			if (now == last) {
				std::printf("COLGADO: el hilo GPU no avanza (envio %llu)\nFALLO\n", (unsigned long long)now);
				std::fflush(stdout);
				std::_Exit(2);
			}
			last = now;
		}
	}).detach();
	for (auto& page: g_pages) page.store(0);
	kyty_local_weave_mode.store(1);
	kyty_local_weave_workers.store(NWorkers);
	Weave::ApplyStartGates();
	Weave::Bodies bodies {&ReaderBody, &Make, &Release};
	if (!Weave::Start(bodies)) {
		std::printf("FALLO: Start\n");
		return 1;
	}
	std::thread producer(Producer, submissions, 1234u);
	std::thread writer(Writer, 99u);
	std::mt19937 rng(7);

	CP                  gpu;
	uint64_t            next = 0;
	Weave::Cut::Spliced spliced;
	auto start = std::chrono::steady_clock::now();
	for (;;) {
		Submission sub;
		{
			std::unique_lock lock(g_queue_mutex);
			g_queue_cv.wait(lock, [] { return !g_queue.empty() || g_producer_done; });
			if (g_queue.empty()) break;
			sub = std::move(g_queue.front());
			g_queue.pop_front();
		}
		g_progress++;
		if (sub.suspend) {
			gpu = CP {};
			continue;
		}
		// Cambios de la cache bajo Hold (estructura del hilo GPU).
		if (rng() % 3 == 0) {
			const Weave::Hold hold;
			std::lock_guard   lock(g_cache_mutex);
			const uint32_t    key = rng() % Keys;
			if (rng() % 2) g_cache.erase(key);
			else g_cache[key] = ++g_cache_serial;
		}
		// AtSubmission: el estado para el lector que lo pide.
		{
			const auto want = g_post_want.load(std::memory_order_seq_cst);
			if (want == sub.seq) {
				auto state = std::make_shared<Libs::Graphics::CommandProcessorState>();
				state->cp  = gpu;
				std::lock_guard lock(g_post_mutex);
				g_post_seq   = sub.seq;
				g_post_state = std::move(state);
			}
			g_post_done.store(sub.seq, std::memory_order_seq_cst);
			Weave::WakeReader();
		}
		spliced                   = {};
		bool            in_splice = false;
		const uint32_t* base      = sub.live->data();
		const uint32_t  total     = static_cast<uint32_t>(sub.live->size());
		for (uint32_t pos = 0; pos < total;) {
			const uint32_t* p      = base + pos;
			const uint32_t  header = p[0];
			if (header == 0x80000000u) {
				pos++;
				continue;
			}
			if ((header >> 30u) == 0u) {
				pos += ((header >> 16u) & 0x3fffu) + 2u;
				continue;
			}
			// AtPacket
			switch (spliced.Where(base, 1, p)) {
				case Weave::Cut::Spliced::At::Inside: in_splice = true; break;
				case Weave::Cut::Spliced::At::Other: in_splice = false; break;
				case Weave::Cut::Spliced::At::Left:
					if (spliced.seen != spliced.expected) g_s.miscounts++;
					if (g_splice_game.owns_lock()) g_splice_game.unlock();
					spliced   = {};
					in_splice = false;
					break;
				case Weave::Cut::Spliced::At::None: in_splice = false; break;
			}
			if (!spliced.active) {
				struct Ops {
					CP&                  gpu;
					Weave::Cut::Spliced& spliced;
					const uint32_t*      packet;
					bool&                in_splice;
					static uint64_t        Published() { return Weave::Published(); }
					static uint64_t        Sequence(uint64_t s) { return Weave::ParcelAt(s).sequence; }
					static const uint32_t* Guest(uint64_t s) { return Weave::ParcelAt(s).guest; }
					static const uint32_t* First(uint64_t s) { return Weave::ParcelAt(s).first; }
					static void            Late(uint64_t s) {
						g_s.reject_late++;
						Weave::PassParcel(Weave::ParcelAt(s));
					}
					void Open(uint64_t serial) {
						auto& parcel = Weave::ParcelAt(serial);
						g_s.opened++;
						auto state = parcel.state.load(std::memory_order_acquire);
						// (18/12 b) Como WeaveTurn::Open: el hilo GPU no espera al worker (ESPERA_GPU=1: la espera de
						// 4 ms de antes, para seguir probando el empalme con muchas aceptadas).
						static const bool wait_gpu = std::getenv("ESPERA_GPU") != nullptr && std::getenv("ESPERA_GPU")[0] == '1';
						const auto deadline = std::chrono::steady_clock::now() + std::chrono::milliseconds(4);
						while (wait_gpu && state == Weave::Parcel::Taken && std::chrono::steady_clock::now() < deadline)
							state = parcel.state.load(std::memory_order_acquire);
						const auto reject = [&](uint64_t& counter) {
							counter++;
							if (g_splice_game.owns_lock()) g_splice_game.unlock();
							Weave::PassParcel(parcel);
						};
						if (state != Weave::Parcel::Done) return reject(g_s.reject_worker);
						auto& r = g_results[serial % Weave::ParcelSlots];
						if (r.spoiled) return reject(g_s.reject_spoiled);
						const size_t offset = static_cast<size_t>(parcel.first - parcel.guest);
#if BUGX == 9
						const uint32_t* splice_end = parcel.end; // (el empalme cubre la parcela entera aunque se recorto)
#else
						const uint32_t* splice_end = r.end;
#endif
						if (splice_end == nullptr || splice_end <= parcel.first || splice_end > parcel.end) return reject(g_s.reject_spoiled);
						const size_t bytes  = static_cast<size_t>(splice_end - parcel.first) * 4;
#if BUGX != 1
						if (std::memcmp(parcel.commands->data() + offset, packet, bytes) != 0) return reject(g_s.reject_cmds);
#endif
#if BUGX != 2
#if BUGX == 22
						CP seen = parcel.cp_state->cp;
						seen.regs[RegInst] = gpu.regs[RegInst];
						if (!(seen == gpu)) {
#else
						if (!(parcel.cp_state->cp == gpu)) {
#endif
							g_out_of_step.store(true);
							Weave::WakeReader();
							return reject(g_s.reject_regs);
						}
#endif
						// la memoria quieta: revalidar y referencia a la vez (18/12 e: y todo el tramo, para la referencia en orden)
						g_splice_game = std::unique_lock(g_game);
						// ESCRIBE_TABLAS=2: el juego reescribe una lista indirecta de la parcela justo antes de abrirla (tras
						// la lectura del worker): el empalme tiene que verlo.
						if (g_write_tables_fast && rng_open() % 4 == 0) {
							for (const uint32_t* q = packet; q < parcel.end;) {
								const auto pk = Weave::Walk::Classify(q, static_cast<uint64_t>(parcel.end - q));
								if (pk.kind == Weave::Walk::Kind::Indirect && (q[4] & 0x3fffu) != 0) {
									auto& t = Table(q[1]);
									t.version.fetch_add(1);
									t.pairs[1].store(t.pairs[1].load() ^ 1u);
									t.version.fetch_add(1);
									break;
								}
								q += pk.dwords != 0 ? pk.dwords : 1;
							}
						}
#if BUGX != 3
						for (const auto& read: r.reads)
							if (g_pages[read.page].load() != read.value) return reject(g_s.reject_reads);
						// (WeaveProgramReadsStill: las listas indirectas que leyo el worker, iguales ahora)
						for (const auto& t: r.tables) {
							auto& table = Table(t.index);
							for (size_t i = 0; i < t.words.size(); i++)
								if (table.pairs[i].load() != t.words[i]) return reject(g_s.reject_tables);
						}
#endif
#if BUGX != 4
						{
							std::lock_guard lock(g_cache_mutex);
							for (const auto& use: r.uses) {
								auto it = g_cache.find(use.key);
								if (it == g_cache.end() || it->second != use.gen) return reject(g_s.reject_uses);
							}
						}
#endif
						// (18/12 e) Lo que escriben las deudas en orden del tramo no lo lee ningun draw del tramo (CheckDebtWrites).
						{
							uint64_t found = 0;
							bool     overlap = false;
							for (const uint32_t* q = packet; q < splice_end;) {
								const auto pk = Weave::Walk::Classify(q, static_cast<uint64_t>(splice_end - q));
								if (pk.dwords == 0) break;
								uint64_t a = 0, as = 0;
								if (pk.kind == Weave::Walk::Kind::Flush &&
								    Weave::Walk::DebtWrite(q, pk.dwords, a, as) != Weave::Walk::Debt::None) {
									found++;
									for (const auto& read: r.reads)
										if (as != 0 && a < PageAddr(read.page) + 8 && PageAddr(read.page) < a + as) overlap = true;
								}
								q += pk.dwords;
							}
#if BUGX != 27
							if (overlap) return reject(g_debt_rejects_counter);
#endif
							g_debts_spliced += found;
						}
						// (18/12 c) Las deudas de subida, antes de reproducir (la generacion ya se comprobo arriba).
#if BUGX != 19
						// (CheckBuffers: la deuda del worker y la region que se modifico despues, las dos.)
						for (const auto& use: r.uses)
#if BUGX == 20
							if (use.debt) {
#else
							if (use.debt || g_mem[use.key].load() != g_uploaded[use.key].load()) {
#endif
								g_uploaded[use.key].store(g_mem[use.key].load());
								g_debts_paid++;
							}
#endif
						// El contenido que ve cada draw empalmado (lo subido) frente a un solo hilo (la memoria, quieta:
						// cada draw habria sincronizado su clave).
						for (const auto& use: r.uses) {
							g_content_checked++;
							if (g_uploaded[use.key].load() != g_mem[use.key].load()) g_content_diffs++;
						}
						// Referencia: los draws del tramo desde el estado del hilo GPU, en un hilo.
						CP              ref = gpu;
						const uint32_t* q   = packet;
						const uint32_t* end = splice_end;
						size_t          i   = 0;
						std::vector<uint64_t> ref_stream; // (18/12) draws y barreras en orden
						while (q < end) {
							const auto pk = Weave::Walk::Classify(q, static_cast<uint64_t>(end - q));
							if (pk.kind == Weave::Walk::Kind::Flush) {
								const auto debt = Weave::Walk::DebtOf(q, pk.dwords);
								if (debt == Weave::Walk::Debt::None ||
								    (debt == Weave::Walk::Debt::ReleaseMem && Weave::Walk::ReleaseMemBarrier(q)))
									ref_stream.push_back(FlushToken(q, parcel.guest));
								q += pk.dwords;
								continue;
							}
							if (pk.kind == Weave::Walk::Kind::Register) q += ApplyRegister(ref, q);
							else if (pk.kind == Weave::Walk::Kind::Indirect) {
								GpuIndirect(ref, q);
								q += pk.dwords;
							} else {
								if (pk.kind == Weave::Walk::Kind::Marker) ApplyMarker(ref, pk.marker);
								if (pk.kind == Weave::Walk::Kind::Draw) {
									TakePending(ref);
									const uint32_t h = Translate(ref, q, Mode::Peek, nullptr, nullptr);
									ref_stream.push_back(h);
									if (i >= r.hashes.size() || r.hashes[i] != h) g_s.diffs++;
									i++;
								}
								q += pk.dwords != 0 ? pk.dwords : 1;
							}
						}
						if (i != r.hashes.size()) g_s.diffs++;
						if (ref_stream != r.stream) g_s.diffs++; // (18/12) las barreras en su sitio
						g_out_pos.insert(g_out_pos.end(), r.stream_pos.begin(), r.stream_pos.end());
						for (const uint64_t t: r.stream)
							if ((t & FlushTag) != 0) g_s.flushes_spliced++;
						if (r.cut != nullptr) g_cut_parcels++;
						spliced = {.base = parcel.guest, .first = parcel.first, .end = splice_end,
						           .expected = static_cast<uint32_t>(r.hashes.size()), .seen = 0, .active = true};
#if BUGX == 5
						spliced.expected++;
#endif
						in_splice = true;
						g_splice_hashes   = r.hashes;
						g_recorded_draws += static_cast<uint32_t>(r.hashes.size()); // (lo grabado se empalma ya)
#if BUGX == 28
						// (el error: las deudas del tramo pagadas al abrir, todas de golpe)
						for (const uint32_t* q = packet; q < splice_end;) {
							const auto pk = Weave::Walk::Classify(q, static_cast<uint64_t>(splice_end - q));
							if (pk.dwords == 0) break;
							uint64_t a = 0, v = 0;
							bool     irq = false;
							if (pk.kind == Weave::Walk::Kind::Flush && PacketWrite(q, a, v, irq)) {
								if (v == ~0ull) v = ++g_zpass_counter;
								g_mem_events.push_back({static_cast<uint32_t>(q - parcel.guest), g_walked_draws, a, v});
								ApplyWrite(a, v);
								g_paid_at_open.push_back(q);
							}
							q += pk.dwords;
						}
#endif
						g_s.accepted++;
						Weave::PassParcel(parcel);
					}
				} ops {gpu, spliced, p, in_splice};
				Weave::Cut::Match(next, sub.seq, base, p, ops);
			}
			// El paquete, como el hilo GPU.
			const uint32_t op     = (header >> 8u) & 0xffu;
			const uint32_t dwords = ((header >> 16u) & 0x3fffu) + 2u;
			if (op == OpSetSh && (header & 1u) == 0) {
				pos += ApplyRegister(gpu, p);
				continue;
			}
			if (op == OpDrawAuto) {
				g_s.draws++;
				g_walked_draws++;
				if ((header & 1u) == 0) {
					if (gpu.regs[RegPend] != 0) g_pending_taken++;
					TakePending(gpu); // (NumInstances; dentro del tramo el worker ya lo rechazo antes)
				}
				if (in_splice && (header & 1u) == 0) {
					// (18/12 e) la traduccion EN ORDEN, en su sitio del recorrido (tras las deudas anteriores).
					g_inorder_checked++;
					if (spliced.seen >= g_splice_hashes.size() ||
					    Translate(gpu, p, Mode::Peek, nullptr, nullptr) != g_splice_hashes[spliced.seen])
						g_inorder_diffs++;
					spliced.seen++;
					g_s.spliced_draws++;
				} else {
					// (Hecho por el hilo GPU: la referencia es el mismo calculo.)
					(void)Translate(gpu, p, Mode::Gpu, nullptr, nullptr);
					g_recorded_draws++;
					g_s.self_draws++;
					g_out_pos.push_back(pos);
				}
			} else if (op == OpEvent && (p[1] & 0x3fu) == 0x39u) { // (18/12 e) ZPASS_DONE: volcado (CPU), sin barrera
				uint64_t a = 0, v = 0;
				bool     irq = false;
				if (PacketWrite(p, a, v, irq) && std::find(g_paid_at_open.begin(), g_paid_at_open.end(), p) == g_paid_at_open.end()) {
					v = ++g_zpass_counter;
					g_mem_events.push_back({pos, g_walked_draws, a, v});
					ApplyWrite(a, v);
					g_debt_writes += in_splice;
				}
			} else if ((op == OpNop && ((header >> 2u) & 0x3fu) == 0x18u) || op == 0x37u) { // (18/12 e) RELEASE_MEM / WRITE_DATA
				const bool barrier = op == OpNop && Weave::Walk::ReleaseMemBarrier(p);
#if BUGX == 25
				if (barrier) g_out_pos.push_back(pos);
#else
				if (barrier && !in_splice) g_out_pos.push_back(pos);
#endif
				uint64_t a = 0, v = 0;
				bool     irq = false;
				const bool writes = PacketWrite(p, a, v, irq);
				if (irq) { // (interrupcion: BufferFlush, el envio con lo grabado hasta aqui)
					g_interrupts++;
					g_mem_events.push_back({pos, g_recorded_draws, 0, 1});
				}
				if (writes && std::find(g_paid_at_open.begin(), g_paid_at_open.end(), p) == g_paid_at_open.end()) {
					g_mem_events.push_back({pos, g_walked_draws, a, v});
					ApplyWrite(a, v);
					g_debt_writes += in_splice;
				}
			} else if (op == OpEvent) { // (18/12) TriggerEvent: la barrera, salvo dentro del tramo empalmado
				g_s.flushes++;
				const uint32_t type    = p[1] & 0x3fu, index = (p[1] >> 8u) & 7u;
				const bool     partial = type == 0x07u || type == 0x0Fu || type == 0x10u;
				const bool     cache   = (type == 0x16u || type == 0x31u || type == 0x2Au || type == 0x2Cu || type == 0x2Eu) &&
				                   (index == 0u || index == 7u); // (18/12 c)
#if BUGX == 12
				g_out_pos.push_back(pos);
				(void)partial;
				(void)cache;
#else
				if (!((partial || cache) && in_splice)) g_out_pos.push_back(pos);
#endif
			} else if ((op == OpNop && ((header >> 2u) & 0x3fu) == 0x14u) || op == 0x58u) { // (18/12 c) CpOpAcquireMem
				g_s.flushes++;
#if BUGX == 17
				g_out_pos.push_back(pos);
#else
				if (!in_splice) g_out_pos.push_back(pos);
#endif
			} else if (op == OpSetBase && (header & 1u) == 0) {
				g_s.set_bases++;
				pos += ApplyRegister(gpu, p);
				continue;
			} else if (op == OpNop && (((header >> 2u) & 0x3fu) == 0x0B || ((header >> 2u) & 0x3fu) == 0x0C)) {
				g_s.markers++; // (estado propio del hilo GPU: nombre del pase)
			} else if (op == OpNop && ((header >> 2u) & 0x3fu) == 0x1A) {
				ApplyContextOp(gpu, p[1]);
			} else if (op == OpNop && dwords == 2) {
				if ((p[1] & 0xffff0000u) == 0x68750000u) ApplyMarker(gpu, p[1] & 0xfffu);
			} else if (op == OpClear) {
				ApplyContextOp(gpu, 0);
			} else if (op == OpDispatch) {
				if (p[1] == 0xfffffffeu) gpu.regs[RegWave] = WaveOf(p[2]); // (18/12) SetCsWaveSize
				else if (p[1] != 0xffffffffu) gpu.regs[p[1] % Regs] = p[2];
				RefineWithWriteBitmap(); // (la lectura de lo escrito por el dispatch)
				// (Un Hold como los de las caches al compilar el programa de computo.)
				if (rng() % 8 == 0) { const Weave::Hold hold; }
			} else if (op == OpIb) {
				gpu.regs[p[1] % Regs] = p[2];
			} else if ((op == OpDrawInd || op == OpDrawIndMulti) && (header & 1u) == 0) { // (18/12 d)
				g_s.draws++;
				g_walked_draws++;
				g_recorded_draws++;
				g_indraw_gpu++;
				IndirectDrawState(gpu, p);
				g_out_pos.push_back(pos);
			} else if (op == OpDrawInd || op == OpDrawIndMulti) {
				g_s.draws++;
				g_walked_draws++;
				g_recorded_draws++;
				if (rng() % 2 == 0) IndirectDrawState(gpu, p); // (con predicado: a veces se ejecuta)
				g_out_pos.push_back(pos);
			} else if ((op == OpCxInd || op == OpShInd) && (header & 1u) == 0) {
				GpuIndirect(gpu, p);
				if (!g_write_tables) {
					std::vector<uint32_t> seen;
					bool                  have = false;
					{
						std::lock_guard lock(g_check_mutex);
						auto            it = g_check.find(CheckKey(sub.seq, pos));
						if (it != g_check.end()) {
							seen = std::move(it->second);
							g_check.erase(it);
							have = true;
						}
					}
					if (have) {
						g_ind_checked++;
						if (seen != TouchedValues(gpu, p)) g_ind_state_diff++;
					}
				}
			}
			pos += dwords;
		}
		if (spliced.active && spliced.seen != spliced.expected) g_s.miscounts++;
		if (g_splice_game.owns_lock()) g_splice_game.unlock();
		// (18/12 e) Las escrituras y los envios por interrupcion, frente al envio recorrido sin weave.
		{
			std::vector<MemEvent> expected;
			uint32_t              draws = 0;
			for (uint32_t at = 0; at < total;) {
				const uint32_t hd = base[at];
				if (hd == 0x80000000u) { at++; continue; }
				const uint32_t len = ((hd >> 16u) & 0x3fffu) + 2u;
				if ((hd >> 30u) == 3u) {
					const uint32_t o = (hd >> 8u) & 0xffu;
					uint64_t a = 0, v = 0;
					bool     irq = false;
					const bool writes = PacketWrite(base + at, a, v, irq);
					if (irq) expected.push_back({at, draws, 0, 1});
					if (writes) {
						if (v == ~0ull) v = ++g_zpass_expected;
						expected.push_back({at, draws, a, v});
					}
					if (o == OpDrawAuto || o == OpDrawInd || o == OpDrawIndMulti) draws++;
				}
				at += len;
			}
			if (expected != g_mem_events) g_mem_diffs++;
			g_mem_events.clear();
			g_paid_at_open.clear();
			g_walked_draws = g_recorded_draws = 0;
		}
		// (18/12) El flujo grabado del envio: cada draw y cada evento una vez, en el orden del envio.
		{
			std::vector<uint32_t> expected;
			for (uint32_t at = 0; at < total;) {
				const uint32_t hd = base[at];
				if (hd == 0x80000000u) { at++; continue; }
				const uint32_t len = ((hd >> 16u) & 0x3fffu) + 2u;
				const uint32_t o = (hd >> 8u) & 0xffu;
				if ((hd >> 30u) == 3u && (o == OpDrawAuto || o == OpDrawInd || o == OpDrawIndMulti || (o == OpEvent && (base[at + 1] & 0x3fu) != 0x39u) || o == 0x58u || (o == OpNop && ((hd >> 2u) & 0x3fu) == 0x14u) ||
				                          (o == OpNop && ((hd >> 2u) & 0x3fu) == 0x18u && Weave::Walk::ReleaseMemBarrier(base + at))))
					expected.push_back(at);
				at += len;
			}
			if (g_out_pos != expected) g_s.stream_diffs++;
			g_out_pos.clear();
		}
	}
	g_writer_stop = true;
	writer.join();
	producer.join();
	// Lo que queda publicado y no visto: suelto.
	for (const uint64_t published = Weave::Published(); next < published; next++) Weave::PassParcel(Weave::ParcelAt(next));
	Weave::StopAll();
	const double secs = std::chrono::duration<double>(std::chrono::steady_clock::now() - start).count();
	std::printf("camino completo: %llu envios, %llu draws (%llu empalmados, %llu del hilo GPU), parcelas abiertas %llu, "
	            "aceptadas %llu; desconfiadas: comandos %llu, registros %llu, lecturas %llu, cache %llu, worker "
	            "(rechazo) %llu, sin terminar %llu, tarde %llu; lector en paso %llu, sin paso %llu/%llu; %.1f s\n",
	            (unsigned long long)submissions, (unsigned long long)g_s.draws, (unsigned long long)g_s.spliced_draws,
	            (unsigned long long)g_s.self_draws, (unsigned long long)g_s.opened, (unsigned long long)g_s.accepted,
	            (unsigned long long)g_s.reject_cmds, (unsigned long long)g_s.reject_regs,
	            (unsigned long long)g_s.reject_reads, (unsigned long long)g_s.reject_uses,
	            (unsigned long long)g_s.reject_spoiled, (unsigned long long)g_s.reject_worker,
	            (unsigned long long)g_s.reject_late, (unsigned long long)g_syncs.load(),
	            (unsigned long long)g_sync_missed.load(), (unsigned long long)g_lost_step.load(), secs);
	std::printf("recorte: aceptadas recortadas %llu; registros indirectos aplicados por los workers %llu; listas "
	            "cambiadas al abrir (rechazo) %llu\n",
	            (unsigned long long)g_cut_parcels.load(), (unsigned long long)g_worker_ind.load(),
	            (unsigned long long)g_s.reject_tables);
	std::printf("eventos (vaciados y otros) %llu, de ellos dentro de tramos empalmados (grabados por el worker) %llu; "
	            "marcadores %llu; SET_BASE %llu; envios con el flujo grabado distinto %llu\n",
	            (unsigned long long)g_s.flushes, (unsigned long long)g_s.flushes_spliced, (unsigned long long)g_s.markers,
	            (unsigned long long)g_s.set_bases, (unsigned long long)g_s.stream_diffs);
	std::printf("subida como deuda: apuntadas %llu, pagadas %llu; contenido de buferes comprobado %llu, distinto %llu\n",
	            (unsigned long long)g_debts_noted.load(), (unsigned long long)g_debts_paid.load(),
	            (unsigned long long)g_content_checked.load(), (unsigned long long)g_content_diffs.load());
	std::printf("draws indirectos (18/12 d): del hilo GPU %llu, seguidos por el lector %llu; instancias pendientes tomadas "
	            "%llu\n",
	            (unsigned long long)g_indraw_gpu.load(), (unsigned long long)g_indraw_followed.load(),
	            (unsigned long long)g_pending_taken.load());
	std::printf("deuda en orden (18/12 e): deudas en tramos empalmados %llu (escrituras pagadas en su sitio %llu), barreras "
	            "de RELEASE_MEM grabadas por los workers %llu, rechazos por solape %llu; draws empalmados comprobados en orden "
	            "%llu, distintos %llu; envios con escrituras/interrupciones distintas %llu; interrupciones %llu; esperas del "
	            "juego a su etiqueta %llu\n",
	            (unsigned long long)g_debts_spliced.load(), (unsigned long long)g_debt_writes.load(),
	            (unsigned long long)g_worker_debt_barriers.load(), (unsigned long long)g_debt_rejects_counter,
	            (unsigned long long)g_inorder_checked.load(), (unsigned long long)g_inorder_diffs.load(),
	            (unsigned long long)g_mem_diffs.load(), (unsigned long long)g_interrupts.load(),
	            (unsigned long long)g_label_waits.load());
	std::printf("DIFERENCIAS %llu, DESCUADRES %llu\n", (unsigned long long)g_s.diffs, (unsigned long long)g_s.miscounts);
	std::printf("registros indirectos 0x9F/0x63: seguidos por el lector %llu, pierde el paso %llu; estado comprobado "
	            "frente al hilo GPU %llu, distinto %llu\n",
	            (unsigned long long)g_ind_followed.load(), (unsigned long long)g_ind_lost.load(),
	            (unsigned long long)g_ind_checked.load(), (unsigned long long)g_ind_state_diff.load());
	const bool ok = g_s.diffs == 0 && g_s.miscounts == 0 && g_s.accepted > 0 && g_ind_state_diff == 0 &&
	                g_indraw_followed > 0 && g_pending_taken > 0 &&
	                g_inorder_diffs == 0 && g_mem_diffs == 0 && g_debt_writes > 0 && g_debt_rejects_counter > 0 &&
	                g_s.stream_diffs == 0 && g_s.flushes_spliced > 0 && g_content_diffs == 0 && g_debts_paid > 0 &&
	                (g_write_tables || (g_ind_lost == 0 && g_ind_checked > 0));
	std::printf("%s\n", ok ? "OK" : "FALLO");
	return ok ? 0 : 1;
}
