// Copiado/adaptado de DevList1454/KytyPS5 (weave-base, GPL-2). Copyright de sus autores; se distribuye bajo GPL-2 (ver LICENSE).
#pragma once
// The weave (KYTY_WEAVE, docs/WEAVE.md): queue 0's draws translated on worker threads and woven back, in order, into
// the GPU thread's stream.
//
// The reader (Kyty.WeaveRead) copies each queue-0 graphics submission as GuestGpu::Enqueue queues it, walks the copy
// ahead of the GPU thread with the real register handlers and cuts it into parcels of up to KYTY_WEAVE_CALLS table
// calls, each ending early at a packet only the GPU thread can run. Workers (Kyty.Weave1 on) make a parcel's draws with
// the table path's worker instantiation, recording their Vulkan calls apart, and leave a draw they cannot make as a
// hole. At a parcel's first draw the GPU thread opens it (its start registers and everything it read checked), then at
// each strand's first draw does the strand's needs, tests it from its lists, does its actions and splices a part of it
// into its own stream; holes and the draws after a failing test it makes itself, today's way, between the spliced
// parts.
//
// What workers read of the GPU thread's structures is safe by safepoints: the GPU thread holds every worker outside a
// draw (Hold) before a structural write of what they read, notes each pair, set and draw state it frees (NoteFreed),
// and keeps a retired buffer or image slot until no worker that might have seen it is still in that draw (HoldsSlot). A
// worker never waits for the GPU thread inside a draw.
//
// Off (KYTY_WEAVE=0, or where its start gates stand it down) none of this runs: each check on a path the GPU thread takes
// is one relaxed load of a plain global.
// The weave runs only while KYTY_SPECULATE is 0 (one parallel path at a time).

#include <atomic>
#include <cstdint>
#include <span>
#include <vector>
#include "write-guard.h" // (traslado weave P4: GuardedBacking/g_count, lado de lectura)

extern "C" {
extern volatile std::atomic_uint32_t kyty_local_weave_mode;    // KYTY_WEAVE: 0 off, 1 on (Weave::DefaultMode unset)
extern volatile std::atomic_uint32_t kyty_local_weave_workers; // KYTY_WEAVE_WORKERS: 0 auto, 1-8
extern volatile std::atomic_uint32_t kyty_local_weave_calls;   // KYTY_WEAVE_CALLS: 16-1024, default 128
}

namespace Weave {

// KYTY_WEAVE unset: on where its start gates let it run (ApplyStartGates; elsewhere mode 0, as upstream's). The Steam
// Deck build: off, as its scout is (under 10 logical CPUs it would stand down anyway).
// (Traslado: en este emulador apagado por defecto en todas las compilaciones hasta validarlo; KYTY_WEAVE=1 lo pide.)
inline constexpr uint32_t DefaultMode = 0;

struct Registers;
struct RegisterLog;
struct Parcel;

inline constexpr uint32_t MaxWorkers     = 8;
// Draw packets a stretch (its needs grouped; a strand breaks there too). 1024 beat 64 in every round, and 4096 added
// nothing (S297, S300): a parcel of 128 calls seldom reaches it, so the GPU thread pays a strand's work less often.
inline constexpr uint32_t StretchDraws   = 1024;
inline constexpr uint32_t ShortestParcel = 16; // the fewest draws a parcel is published with
inline constexpr uint32_t WaitBudgetUs   = 20; // the GPU thread's wait at an open, by the worker's pace
// Each worker's upload ring: its size, its records, its alignment; the slab a parcel takes of it, and what an empty
// slab keeps (so the ring's tail never meets its head while a slab is live).
inline constexpr uint64_t RingBytes = uint64_t {16} << 20u, SlabBytes = uint64_t {1} << 20u, RingAlign = 256;
inline constexpr uint32_t RingRecords   = 1024;
inline constexpr uint64_t SlabKeepBytes = 256;
inline constexpr uint32_t ParcelSlots = 512, FeedEntries = 1024, FreedEntries = 65536, CopyRecords = 16384;
// A held range's CPU epoch no range has: the turn tests a range noted with it by its pages (WeaveTest), never by an
// unchanged epoch. KYTY_WEAVE_KEEP_DIRTY notes with it a V# a worker took over CPU-dirty pages (E), and a range proven
// by its own pages while its regions' epoch read 0 (F): noted 0, the turn would pass it untested.
inline constexpr uint64_t UnprovenEpoch = UINT64_MAX;
// The logical CPUs of the performance class UploadCpuFallback needs. On 10 or 11 the weave runs, but the CPU kept for
// the upload worker costs the other threads more than the worker's own wait saves.
inline constexpr uint32_t UploadCpuMinCpus = 12;

// --- Start-up and run time ---

// InitializePerformanceSwitches, after mode 4's gates: the stand-downs (each one line; the run stays in mode 0, and
// kyty_local_weave_mode is 0 after one) and the worker count.
void ApplyStartGates();
// Whether ApplyStartGates will let the weave run, from the environment and the CPUs, for what is decided before the
// switches are read: Linux's write watch (main, VirtualMemory::SetWeaveAsked) and the Vulkan device's extensions. A
// start that fails later, at queue 0's first draw (Start), is not foreseen. KYTY_SPECULATE set stands it down unless
// mode 4 stands down itself (its memory and CPU gates, as InitializePerformanceSwitches applies them).
[[nodiscard]] bool Predicted();
// What an unset KYTY_RENDER_CORE stands for (KeepRenderCoreAlone's fallback; the start line names it): "auto" while
// the weave stays up after its gates (the GPU thread's core kept for it), else null.
[[nodiscard]] const char* RenderCoreFallback() noexcept;
// Whether an unset KYTY_LINUX_UPLOAD_CPU keeps the upload worker alone on a CPU (Linux, async-upload.h): while the
// weave stays up after its gates on UploadCpuMinCpus or more logical CPUs of the performance class.
[[nodiscard]] bool UploadCpuFallback() noexcept;
// The resolved worker count (0 when stood down).
[[nodiscard]] uint32_t Workers() noexcept;
// The switch on and not stood down (the start-up result: a stand-down sets the switch to 0).
[[nodiscard]] inline bool Enabled() noexcept {
	return kyty_local_weave_mode.load(std::memory_order_relaxed) != 0;
}
// Workers may be inside a draw: the holds, the free-log notes and the slot holds act. Set by Start and Resume, cleared
// by Pause and StopAll (weave.cpp).
extern std::atomic<bool> g_active;

[[nodiscard]] inline bool Active() noexcept {
	return g_active.load(std::memory_order_relaxed);
}
// KYTY_WEAVE_KEEP_DIRTY (live weave_keep_dirty, 3 with the weave), made by Start before the weave's threads: bit 1 (E) a
// worker takes a V# over 16 KiB whose pages the guest wrote and the turn uploads it before the splice, and the turn
// uploads a held V# the guest wrote since instead of cutting its strand; bit 2 (F) a buffer reference a worker takes or
// the turn tests is judged by its own pages, not also by a write protection queued elsewhere in its tracker regions;
// 3 both. Read once a parcel by its worker and once an open by the GPU thread. 0 (and before Start): today's path.
extern std::atomic<int64_t>* g_keep_dirty;

[[nodiscard]] inline uint32_t KeepDirty() noexcept {
	const auto* keep = g_keep_dirty;
	return keep != nullptr ? static_cast<uint32_t>(keep->load(std::memory_order_relaxed)) & 3u : 0u;
}
// KYTY_WEAVE_TURN_CUTS (live weave_turn_cuts, 15 with the weave), made by Start before the weave's threads: the turn's exact
// cuts, by bit. Bit 1 (b1): the GPU thread reclaims the workers' released slabs at every 16th draw packet outside a
// parcel, at each submission, and at once after a worker's Take found no room, not at every such packet. Bit 2 (b5): a
// worker lists its draws of CPU-written indices (Result::cpu_index_draws), and the strand test walks the list instead
// of every draw. Bit 4 (b6): a worker marks each strand's first draw of a draw state and of a (set, draw state)
// (Made::first_state, first_set), and a part spliced from its strand's first draw finds what its layouts placed by the
// marks. Bit 8 (b7): a spliced part's packet counts added once an opcode, and its packets and draws taken from the
// register log's sums (RegisterLog::Draw::packets_sum, draws_sum). 0 (and before Start): today's path.
extern std::atomic<int64_t>* g_turn_cuts;

[[nodiscard]] inline uint32_t TurnCuts() noexcept {
	const auto* cuts = g_turn_cuts;
	return cuts != nullptr ? static_cast<uint32_t>(cuts->load(std::memory_order_relaxed)) & 15u : 0u;
}
// KYTY_WEAVE_TURN_LISTS (live weave_turn_lists, 2 with the weave), made by Start beside it. Bit 2: with bit 4's marks, a
// worker lists each strand's draws that are a first use (Made::first_state, first_set) or begin a pass
// (Lists::events), and a part spliced from its strand's first draw walks only those in its layouts loop, the draws
// between them doing nothing there. Bit 4 (verify): the list compared with the marks at each such part, a difference
// counted, and today's loop run. 0 (and before Start): today's path.
extern std::atomic<int64_t>* g_turn_lists;

[[nodiscard]] inline uint32_t TurnLists() noexcept {
	const auto* lists = g_turn_lists;
	return lists != nullptr ? static_cast<uint32_t>(lists->load(std::memory_order_relaxed)) & 6u : 0u;
}
// KYTY_WEAVE_CONTRACT (live weave_contract, 1 with the weave), made by Start beside them; read once a parcel by its worker
// (Result::contract). 1: a strand's draws are marked where they bring an image range its strand hasn't used
// (Made::contract_state, contract_set), a range used at two layouts makes a hole, and the strand notes no target or
// transit needs: the turn places its marked draws with today's functions and splices it only from its first draw.
// 2 (verify): marked, and today's needs and loop, with the marks checked against them at the turn, by the calls' own
// moves of the images epoch (ThreadImagesMoves). 3: the verify with a move of the GPU thread's own planted in every
// 64th checked call, each to be found. 0: today's path.
extern std::atomic<int64_t>* g_contract;

[[nodiscard]] inline uint32_t Contract() noexcept {
	const auto* contract = g_contract;
	const auto  value    = contract != nullptr ? contract->load(std::memory_order_relaxed) : 0;
	return value >= 1 && value <= 3 ? static_cast<uint32_t>(value) : 0u;
}
// The GPU thread, between queue 0's submissions: Pause with KYTY_SPECULATE not 0, at the top of ThreadRun's loop right
// after a live change set it (every parcel dropped, the reader stops cutting, every worker outside a draw and idle,
// every slot and slab released, Active() false); Resume at a queue-0 graphics submission's first slice with it 0 again
// (Active(), the reader out of step until the GPU thread posts its registers). Both no-ops before Start.
void Pause();
void Resume();
// The GPU thread, before Scout::Stop (the reader and the workers read its write clock): the reader and the workers
// stopped and joined, Active() false, every held slot let go.
void StopAll();

enum class Thread : uint8_t { None, Reader, Worker };
// The calling thread's part in the weave (weave.cpp's threads set theirs). Read only after Enabled() or Active().
extern thread_local Thread t_thread;

[[nodiscard]] inline bool OffGpuThread() noexcept {
	return Active() && t_thread != Thread::None;
}

// ([weave-desconfia] ampliada, diagnostico) El ultimo escritor de cada registro SH en el hilo de la GPU (solo el escribe y
// lee esto: sin atomicos), para nombrar en cada rechazo de registros quien puso el campo distinto. Los registros SH solo
// los escriben SET_SH_REG (directo) y las tablas SET_SH_REG_INDIRECT; las tablas Cx/Uc escriben otros bancos. Se anota
// solo con el weave activo y en el hilo de la GPU (KYTY_WEAVE apagado: nada). `cp`: el procesador que escribio (las
// colas de computo del hilo de la GPU tienen el suyo).
enum class Escritor : uint8_t { Ninguno, Directo, TablaSh };
struct EscritorSh {
	const void* cp      = nullptr;
	uint64_t    paquete = 0; // la cabecera del paquete (direccion del juego)
	uint64_t    tabla   = 0; // la tabla (TablaSh)
	uint64_t    orden   = 0; // cuanto mas alto, mas reciente
	Escritor    tipo    = Escritor::Ninguno;
};
inline constexpr uint32_t EscritorShRegs = 0x300; // (Pm4::SH_NUM; static_assert en pm4Handlers.cpp)
inline EscritorSh*        g_escritor_sh  = nullptr;
inline uint64_t           g_escritor_orden = 0;
[[nodiscard]] inline bool DesNota() noexcept {
	return Active() && t_thread == Thread::None;
}
inline void NotaSh(const void* cp, uint32_t offset, uint32_t n, Escritor tipo, uint64_t paquete, uint64_t tabla) noexcept {
	if (g_escritor_sh == nullptr) g_escritor_sh = new EscritorSh[EscritorShRegs] {};
	const uint64_t orden = ++g_escritor_orden;
	for (uint32_t i = 0; i < n && offset + i < EscritorShRegs; ++i)
		g_escritor_sh[offset + i] = {.cp = cp, .paquete = paquete, .tabla = tabla, .orden = orden, .tipo = tipo};
}
// (args) El ultimo SET_BASE de cada hilo (direccion del juego de su cabecera): el lector lo toma de t_lector_at (el
// paquete que su bucle tiene, pues lee una copia) y lo deja en la parcela al cortar su primer draw.
inline thread_local uint64_t t_set_base_at = 0;
inline thread_local uint64_t t_lector_at   = 0;

// --- Safepoints ---

// Hold: the GPU thread, around a structural write of what workers read (pairs, variants, sets, draw states and their
// maps): it waits until no worker is inside a draw (a short spin, then asleep until the worker leaves it) and keeps
// them out until it ends; a line once a wait passes 1 s, naming the worker. A no-op unless Active(). While
// Active() it does EXIT_IF(t_thread != Thread::None): a hold taken on a weave thread would wait for itself, and a
// worker never reaches a structural write. Holds nest.
class Hold {
public:
	Hold() noexcept {
		if (Active()) [[unlikely]]
			Open();
	}
	~Hold() {
		if (m_open) [[unlikely]]
			Close();
	}
	Hold(const Hold&)            = delete;
	Hold& operator=(const Hold&) = delete;

private:
	void Open() noexcept;
	void Close() noexcept;

	bool m_open = false;
};
// DrawScope: worker `worker`, around one draw's table path. Its begin waits while the GPU thread holds; nothing inside
// it waits for the GPU thread.
class DrawScope {
public:
	explicit DrawScope(uint32_t worker) noexcept;
	~DrawScope();
	// The slot clock as this draw began (HoldsSlot: a slot stamped later may be one it finds, kept while it lasts).
	[[nodiscard]] uint64_t Seen() const noexcept;
	DrawScope(const DrawScope&)            = delete;
	DrawScope& operator=(const DrawScope&) = delete;

private:
	uint32_t m_worker = 0;
};

// The slot clock now: it moves at each buffer or image slot retired (HoldsSlot's first ask). Unmoved since a draw's
// DrawScope::Seen, no slot that draw could have found has been erased.
[[nodiscard]] uint64_t SlotClock() noexcept;

// The free log: the GPU thread notes a pair, set or draw state before freeing it (a no-op unless Active()).
void NoteFreed(const void* object) noexcept;
// Entries written so far: a worker reads it as its parcel begins.
[[nodiscard]] uint64_t FreedClock() noexcept;
// The log read on from entry `scanned` by the GPU thread (which alone writes it), each entry once: an object found in
// `sorted` (ascending) appended to `hits`, `scanned` moved to the log's end. 0 none found, 1 one was, 2 the log turned
// over past `scanned` (not every free since is in it).
[[nodiscard]] uint32_t FreedHits(uint64_t& scanned, std::span<const void* const> sorted,
                                 std::vector<const void*>& hits);

// Deferred erase (EraseRetired's predicate in both caches): true keeps the slot until every worker that was inside a
// draw when it was first asked about here has left that draw. For an image `generation` is its id's (a buffer's ask
// passes none). Called only while Active().
enum class Slot : uint8_t { Buffer, Image };
[[nodiscard]] bool HoldsSlot(Slot kind, uint32_t index, uint32_t generation = 0) noexcept;
// An image retiring, by its id (index and generation): asked about by HoldsSlot, its erase not yet known done. A
// retired buffer is out of every lookup a worker makes (by address), but a retired image keeps its id alive until its
// erase, and a set or a draw state still names it: a worker inside a draw asks here before it reads an image by such
// an id, and leaves a retiring one to the GPU thread. ImagesRetiring: whether any is (one load).
[[nodiscard]] bool ImagesRetiring() noexcept;
[[nodiscard]] bool ImageRetiring(uint32_t index, uint32_t generation) noexcept;

// Why a worker made a draw a hole (counted by group, never per reason).
enum class Miss : uint8_t { Packet, Pair, Shaders, Variant, State, Targets, Tables, Set, Buffers, Ring, Memory, Other };
// (int-traslado-worker, linea [weave] cada 5 s) Huecos de los workers por motivo (RenderExecutor::WeaveHole) y el tiempo
// del hilo de la GPU en los ganchos del weave (CommandProcessor::WeaveAt: abrir, reproducir y saltar), en ns.
inline constexpr uint32_t MissKinds = 12;
inline std::atomic<uint64_t> g_holes_by_miss[MissKinds] {};
inline std::atomic<uint64_t> g_turn_ns {0}, g_turn_calls {0}, g_spoiled {0};
// (int-traslado-worker, bufferes) Por que TableBlocksT<Weave::Worker> no resolvio un V# (cada `return false` de la rama
// del worker; lo que queda de "bufferes" sin ninguno de estos es un fallo DESPUES de los bufferes con el motivo por defecto).
enum class BufWhy : uint8_t { Especializado, Escrito, Imagen, LecturaVuelta, Alineado, Sucio, GrandeCpu, SinBufer, Losa, IndicesArgs, Count };
inline constexpr uint32_t BufWhyKinds = static_cast<uint32_t>(BufWhy::Count);
inline std::atomic<uint64_t> g_buf_why[BufWhyKinds] {};
inline std::atomic<uint64_t> g_buf_formateados {0}, g_buf_indice_solo {0}, g_buf_sin_epoca {0}; // (tomados por cada via nueva)
// (int-traslado-worker, set/variante, linea [weave-set]) Por que TableSetT<Weave::Worker> no dio set, y por que la
// busqueda de la variante (WeaveTabla::Busca / LeePipelineMt) fue hueco. IaWhy: el desglose de "indices/args".
enum class SetWhy : uint8_t { NoExiste, Rechazado, Bda, LeeEscribe, Count };
enum class VarWhy : uint8_t { SinPrograma, NoEsta, Rechazada, SinPipeline, HandleNulo, Count };
enum class IaWhy : uint8_t { ArgsSucios, SucioEpoca0, SinBufer, Count };
inline std::atomic<uint64_t> g_set_why[static_cast<uint32_t>(SetWhy::Count)] {};
inline std::atomic<uint64_t> g_var_why[static_cast<uint32_t>(VarWhy::Count)] {};
inline std::atomic<uint64_t> g_ia_why[static_cast<uint32_t>(IaWhy::Count)] {};
inline std::atomic<uint64_t> g_set_validar {0}, g_ia_cpu_tomados {0}; // (sets sin probar validados por el turno; IB de la CPU subidos por el turno)
// (int-traslado-worker, linea [weave-abre]) Por que una parcela cortada no se abrio, en los caminos que antes no se
// contaban: el hilo de la GPU ya paso su primer paquete (detras) o desconfiaba de ella; su worker no la tomo o la
// solto (sin-terminar: Free/Filling; saltada: Skipped/Releasing); y los motivos callados de WeaveOpen y WeaveWalk.
enum class AbreWhy : uint8_t { Detras, Desconfiada, SinTerminar, Saltada, Estropeada, SinDraws, SinLosa, Pipelines, SinEmpezar, Count };
inline std::atomic<uint64_t> g_abre_why[static_cast<uint32_t>(AbreWhy::Count)] {};
// ([weave-desconfia]) Cada salida de paso del lector (WeaveOutOfStep) por su origen, y en las de registros que parte
// del registro del lector no es la del hilo de la GPU (varias a la vez se cuentan todas); el primer dword distinto de
// ctx y sh, el ultimo visto. Solo en el camino del fallo: nada con todo bien ni con KYTY_WEAVE apagado.
enum class DesWhy : uint8_t { Registros, Cambio, Indice, Args, Instancias, Marca, Predicado, Pila, Sh, Ucfg, Ctx, CtxGuardado, Count };
inline std::atomic<uint64_t> g_des_why[static_cast<uint32_t>(DesWhy::Count)] {};
inline std::atomic<int64_t>  g_des_ctx_dw {-1}, g_des_sh_dw {-1};
template <class E>
inline void Cuenta(std::atomic<uint64_t>* tabla, E e) noexcept { tabla[static_cast<uint32_t>(e)].fetch_add(1, std::memory_order_relaxed); }

// --- Threads, the feed and the parcels (weave.cpp) ---

// What weave.cpp's threads run, given once at Start: the reader's loop (returns once Stopping()), one parcel on worker
// `worker` (the parcel Taken; its state is Done after), and the release of what a parcel holds besides its slot (its
// slab, its apart buffers, its commands' copy), run once on whichever thread frees the slot.
struct Bodies {
	void (*read)()                                = nullptr;
	void (*make)(uint32_t worker, Parcel& parcel) = nullptr;
	void (*release)(Parcel& parcel)               = nullptr;
};
// The GPU thread, at queue 0's first draw packet with the weave enabled: the reader and Workers() workers started, the
// start line printed, Active(); once (later calls return the first one's answer). False: none run (stood down, the
// scout not running, KYTY_SPECULATE not 0, or a thread could not start).
[[nodiscard]] bool Start(const Bodies& bodies);
// The GPU thread, after a start that failed past the start-up gates (CommandProcessor::WeaveStart, once it has freed
// what it made): the switch 0, and the GPU thread's core given back if only the weave kept it (RenderCoreFallback's
// "auto", LocalPlatform::ReleaseRenderCore). The run goes on in mode 0 as if the weave had never been asked.
void StartFailed() noexcept;
// StopAll has begun: every loop returns.
[[nodiscard]] bool Stopping() noexcept;

// A queue-0 graphics submission for the reader, as GuestGpu::Enqueue feeds the scout.
struct Feed {
	uint64_t        sequence = 0;       // the scout's sequence number
	const uint32_t* commands = nullptr; // the guest's commands
	uint32_t        dwords   = 0;
	bool            constant = false; // it has constant engine commands
	bool            reset    = false; // the command processor is reset before it (its own or a flip preparation's)
};
// GuestGpu::Enqueue (the queue mutex held): the feed queued and the reader woken; false, nothing queued, when the ring
// of FeedEntries is full (the reader then finds a gap in the sequence numbers).
bool PushFeed(const Feed& feed) noexcept;
// The reader: the oldest feed not taken (false: none), and its take.
[[nodiscard]] bool PeekFeed(Feed& feed) noexcept;
void               TakeFeed() noexcept;
// The reader's wake count: it moves with each feed, each WakeReader and StopAll. The reader reads it before it looks
// for work; WaitReader(seen) returns once it has moved from `seen` (at once if it has), spinning first while
// SpinGate::Open(false), then blocking. WakeReader: any thread (the GPU thread posting its registers, sending the
// reader out of step).
[[nodiscard]] uint32_t ReaderWakes() noexcept;
void                   WaitReader(uint32_t seen) noexcept;
void                   WakeReader() noexcept;

// The reader: the slot of the next parcel (serial Published()), Filling, its fields the reader's to fill; it waits
// while that slot is not Free (a worker or the GPU thread still holds the parcel there). Null once Stopping() or while
// not Active().
[[nodiscard]] Parcel* BeginParcel() noexcept;
// The reader: the parcel cut whole, Cut and counted in Published(), a worker woken; or one begun and not published (too
// short, or the read stopped), Free again with its serial unused.
void PublishParcel(Parcel& parcel) noexcept;
void AbandonParcel(Parcel& parcel) noexcept;
// Parcels published so far: serials 0 to Published() - 1, each cut once.
[[nodiscard]] uint64_t Published() noexcept;
// The slot of parcel `serial` (its serial % ParcelSlots); the slot's `serial` names the parcel it holds now.
[[nodiscard]] Parcel& ParcelAt(uint64_t serial) noexcept;
// The GPU thread, done with a parcel (opened and closed, or gone past): dropped; a Cut one no worker took becomes
// Skipped; a Skipped or Done one is released now (Bodies::release, then Free), a Taken one by its worker as it stops.
void PassParcel(Parcel& parcel) noexcept;

// --- The table path's two instantiations (render.h, table-xpr.inc) ---

// The GPU thread's, today's code; and a worker's, whose writes to shared state are skipped, kept private, or noted for
// the GPU thread's turn.
struct Ordered {
	static constexpr bool worker = false;
};
struct Worker {
	static constexpr bool worker = true;
};

// --- Linear copies ---

// The GPU thread's last linear copy (BufferCache::CopyBuffer writes it while Active(): path 1 the CPU copy, 2 the GPU
// path; cleared before each top-level DISPATCH_DIRECT the weave's loop checks, read after it), compared with the
// reader's record of that copy.
struct CopyDone {
	uint64_t dst = 0, src = 0, bytes = 0;
	uint8_t  path = 0;
};
inline thread_local CopyDone t_copy_done;

} // namespace Weave
