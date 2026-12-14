#ifndef EMULATOR_SRC_GRAPHICS_GUEST_GPU_SPECULATION_H_
#define EMULATOR_SRC_GRAPHICS_GUEST_GPU_SPECULATION_H_

#include "common/common.h"
#include "graphics/guest_gpu/command_processor/commandProcessor.h"
#include "graphics/host_gpu/rangeSet.h"
#include "graphics/host_gpu/renderer/commandScheduler.h"
#include "graphics/host_gpu/renderer/renderContext.h"
#include "speculation-state.h"
#include "local/tej-repro.h" // (par-verifica: TejRepro::Acc / DrawRec)

#include <array>
#include <atomic>
#include <cstdlib>
#include <algorithm>
#include <condition_variable>
#include <cstdint>
#include <deque>
#include <functional>
#include <memory>
#include <mutex>
#include <optional>
#include <span>
#include <thread>
#include <unordered_map>
#include <vector>

#include "local/repite-medida.h" // (repite-medida)

extern "C" {
// 1: graphics command buffers are translated speculatively and committed; 3: the graphics queue's command buffers
// queued after one translated ahead; 4: ahead on the speculation's threads, from when they are submitted
// (KYTY_SPECULATE).
extern volatile std::atomic_uint32_t kyty_local_speculate_mode;
// KYTY_SPECULATE=4: its threads (KYTY_SPECULATE_THREADS).
extern volatile std::atomic_uint32_t kyty_local_speculate_threads;
}

namespace Libs::Graphics {

class StreamBuffer;

// (par-verifica) Una lectura limpia de una traduccion que se verifica: direccion, tamano y hash de los bytes leidos.
struct SpecVfVal {
	uint64_t address = 0, bytes = 0, hash = 0;
};

// Speculative translation of graphics command buffers (KYTY_SPECULATE, docs/PARALLEL-TRANSLATION.md): a command
// buffer is translated into command buffers of its own, by its own processor and executors, without changing what
// other translations see (src/local/speculation-state.h), then committed in guest order: the uploads, page-table
// preparation and image transitions its work needs before it, its command buffers, then the effects it noted after.
// A draw, dispatch, end-of-pipe event or wait it cannot translate is a hole, translated the normal way at commit
// between the work before it and the work after it (a wait not satisfied then blocks the commit); another packet it
// cannot translate stops it, and the command buffer is translated on from there the normal way. A wait on memory only
// the CPU writes stops it too: what the guest writes before the label is for the commands after it
// (bdaDirtyRegions.h). The speculation's executors draw with what the graphics queue's learned
// (RenderExecutor::ReadCatalogOf); its holes and the rest of the command buffer are translated by those.
class Speculation {
public:
	explicit Speculation(RenderContext& renderer);
	// (envio2, KYTY_ENVIO2) The compute queues' (ACB): one translator whose processor serves a compute queue
	// (`queue_event_id`), and its own thread (Kyty.Acb2) that translates what the GPU thread hands it (Hand).
	Speculation(RenderContext& renderer, int queue_event_id, std::function<void()> wake, uint32_t number = 0,
	            bool verify = false);
	// (corte-acb) La primera ranura de traductor libre tras los trabajadores del modo 4 y su verificador.
	[[nodiscard]] uint32_t FreeTranslatorSlot() const noexcept {
		return static_cast<uint32_t>(m_translators.size()) + (m_verifier ? 1u : 0u);
	}
	// (corte-acb3, KYTY_CORTE_ACB) El modo 4 de KYTY_CORTE_PAR para UNA cola de computo (ACB): misma pasada de estado (Push al
	// encolar el juego, StatePass), mismos trabajadores (AheadRun, `workers` hilos en las ranuras `first_slot`...), misma
	// entrega en orden con la re-validacion (CommitReady / CommitSegments / Before con H1 / After) y la misma verificacion
	// (el traductor de verificacion del modo 4 de la cola grafica, compartido: solo se usa en el hilo de render). La entrega es
	// en el MISMO momento en que el render la traduciria (su turno de la cola): el orden es el de un solo hilo, sin barreras.
	struct ComputeTag {};
	Speculation(RenderContext& renderer, ComputeTag, int queue_event_id, uint32_t first_slot, uint32_t workers);
	// (corte-acb3, hilo de render, al empezar cada envio) `on`: la ventana deja empujar. Devuelve si su registro debe recibir
	// lo que el render escribe (encendido, o con trabajo aun en vuelo); apagado y sin nada: deja de empujarse y se vacia.
	[[nodiscard]] bool UpdateFeed(bool on);
	void SetSharedVerifier(Speculation* graphics) noexcept {
		m_verifier_shared = graphics != nullptr ? graphics->m_verifier.get() : nullptr;
	}
	// (corte-acb3, medida) Esperas del render a un trabajador de esta cola (n, ns) desde la ultima lectura.
	void TakeWaits(uint64_t& n, uint64_t& ns) noexcept {
		n = m_c_waits.exchange(0, std::memory_order_relaxed), ns = m_c_wait_ns.exchange(0, std::memory_order_relaxed);
	}
	// (corte-acb, medida) Por que el ultimo CommitReady volvio None (CorteAcb::Miss).
	[[nodiscard]] uint32_t LastMiss() const noexcept { return m_last_miss; }
	~Speculation();
	KYTY_CLASS_NO_COPY(Speculation);

	// (tej, KYTY_TEJ F1 "sombra", local/tej.h) One translator (number 7: its own packet slot and catalog role), small
	// rings, no thread of its own: the caller's thread (Kyty.Tej) translates graphics command buffers with it into a
	// recorder that is never submitted (Shadow: dropped at once, Finish), from a state of its own (`start`), leaving the
	// state after it in `end`. Nothing is committed, nothing is logged as an effect.
	struct ShadowTag {};
	// (tej F1b) `number`: its packet slot (catalog role 1 + number); rings of table_mib + shader_mib.
	Speculation(RenderContext& renderer, ShadowTag, uint32_t number = 7, uint32_t table_mib = 16, uint32_t shader_mib = 8);
	struct ShadowOut {
		const char* stop      = nullptr; // why it stopped before the end (null: it did not)
		bool        failed    = false;   // partly recorded packet / recorder refusal
		uint32_t    holes     = 0;
		bool        progressed = false;
		uint64_t    translate_ns = 0; // (tej F1b) Translate alone (the rest: Finish)
	};
	void      ShadowThreadInit(); // (on the thread that calls Shadow, once)
	// (tej-cose, KYTY_TEJ=4) What a Shadow translation fenced with `pending` (held by Spec::t_hold_hook) gets `tick`
	// (0: nothing used it): applied on the Shadow thread before its next translation.
	void      ShadowRelease(uint64_t pending, uint64_t tick);
	// (tej-cosibles) `chain`: pending guest memory writes before it (the state passes of the command buffers before, not
	// processed yet): read from there as from a previous speculation's (chain reads, checked by value). Null: none.
	ShadowOut Shadow(const CommandProcessor& start, std::span<const uint32_t> commands, CommandProcessor& end,
	                 const Spec::State* chain = nullptr);

	// Blocked: committed up to a wait hole not satisfied yet (the submission waits; Resume goes on from there). Chunk:
	// committed up to the end of its chunk (mode 4: the execution is where the next begins).
	enum class Outcome { Whole, Partly, None, Blocked, Chunk };
	// The command buffer translated speculatively from `cp`'s state, from where `execution` is (its start, or a wait the
	// normal translation stopped at), and committed: whole (`cp` then has its state after it), partly or not at all
	// (the rest is translated the normal way from `execution`, where `cp` has the state; nothing committed: as it was).
	[[nodiscard]] Outcome TranslateAndCommit(CommandProcessor& cp, uint64_t serial, std::span<const uint32_t> commands,
	                                         Pm4Execution& execution);
	// The commit blocked at a wait of the command buffer with that serial, gone on with.
	[[nodiscard]] bool    Blocked(uint64_t serial) const noexcept { return m_blocked && m_blocked->serial == serial; }
	[[nodiscard]] Outcome Resume(CommandProcessor& cp, Pm4Execution& execution);
	// A submission of the graphics queue: its place in the queue, a graphics command buffer a speculation takes (its
	// commands), a flip preparation (between them: the processor state goes on), or another (ends a run ahead); whether
	// the processor is reset before it.
	struct Job {
		enum class Kind { Graphics, Flip, Other };
		uint64_t                  serial = 0;
		std::span<const uint32_t> commands;
		bool                      reset = false;
		Kind                      kind  = Kind::Graphics;
		bool                      light = false; // (par-ligero) state pass only, whole, no chunks for the workers
		bool                      whole = false; // (par-entera) one chunk, the whole of it, for a worker
	};
	// KYTY_SPECULATE=3 (run-ahead): the command buffer committed from its start as TranslateAndCommit does, from the
	// speculation translated ahead for it when that started from the state `cp` has, and the graphics queue's command
	// buffers queued after it (`queued`, in order) translated ahead, each from the state the one before leaves (and with
	// its pending guest memory writes: Spec::State::previous).
	[[nodiscard]] Outcome CommitAhead(CommandProcessor& cp, const Job& job, std::span<const Job> queued,
	                                  Pm4Execution& execution);
	// KYTY_SPECULATE=4: the graphics queue's submissions, as they are submitted (Push), pass a state pass (in order:
	// the processor state each leaves, CommandProcessor::SetStateOnly), which cuts them into chunks (ChunkWork draws
	// and dispatches) whose start states and positions it gives, and the speculation's threads translate the chunks,
	// each from the state the pass gave it (reading through the pending writes of the chunk before: its translation, or
	// the pass's record of it). The GPU thread commits them in order (CommitReady, chunk by chunk: None when there is
	// none for it, then it translates that chunk the normal way, up to `end`: where the next begins, none: the end, or
	// it did not start from the state `cp` has), waiting only for one being translated, and gives the state after each
	// submission (Done): a state pass that could not follow one goes on from there.
	void Push(const Job& job);
	// (corte-acb3) Push solo mientras el render alimenta su registro de efectos (UpdateFeed): false = no empujado.
	[[nodiscard]] bool TryPush(const Job& job);
	[[nodiscard]] Outcome CommitReady(CommandProcessor& cp, const Job& job, uint32_t chunk, Pm4Execution& execution,
	                                  std::optional<Pm4Execution>& end);
	void                  Done(uint64_t serial, const CommandProcessor& cp);
	// (envio2) The ACB thread's: a submission (from `cp`'s state, at `execution`) handed to it (false: it cannot take
	// one more: Full). Pending: one handed or blocked (what the GPU thread translates meanwhile is logged: Log).
	// CommitHanded: on the GPU thread, in guest order: waits for its translation (`waited_ns`: how long) and commits it
	// as TranslateAndCommit does.
	// (envio3, KYTY_ENVIO3) Several in flight (a FIFO, at most `max_in_flight`, one per serial: a queue's head), each
	// with its own start state and the effects log's end when it was handed; a commit blocked at a wait is kept by
	// serial (Blocked / ResumeHanded). ENVIO2 alone: max_in_flight 1, as before.
	[[nodiscard]] bool    Hand(uint64_t serial, const CommandProcessor& cp, std::span<const uint32_t> commands,
	                           const Pm4Execution& execution);
	[[nodiscard]] bool    Full() const noexcept { return m_in_flight.size() >= m_max_in_flight; }
	[[nodiscard]] bool    Pending() const noexcept { return !m_in_flight.empty() || m_blocked != nullptr; }
	[[nodiscard]] size_t  InFlight() const noexcept { return m_in_flight.size(); }
	[[nodiscard]] Outcome CommitHanded(uint64_t serial, CommandProcessor& cp, Pm4Execution& execution, uint64_t& waited_ns);
	[[nodiscard]] bool    BlockedHanded(uint64_t serial) const noexcept;
	[[nodiscard]] Outcome ResumeHanded(uint64_t serial, CommandProcessor& cp, Pm4Execution& execution);
	void                  SetMaxInFlight(size_t count) noexcept { m_max_in_flight = std::max<size_t>(count, 1); }
	// (orden-acb, KYTY_TRADUCCION_MT=1) Ready: the translation of the one with that serial is done (its commit would not
	// wait). Uncommitted: one handed and not committed nor blocked at a wait of its own commit (where the single-thread
	// order would have it done before anything the GPU thread translates now).
	[[nodiscard]] bool    Ready(uint64_t serial);
	[[nodiscard]] bool    Uncommitted() const noexcept;
	static constexpr uint32_t ChunkWork = 128;
	// (spec5) KYTY_SPECULATE_CHUNK=N (32-4096; default ChunkWork): draws/dispatches per chunk. Bigger chunks: fewer
	// per-segment commits (prepare, submit, after) on the GPU thread, a longer wait for the first.
	[[nodiscard]] static uint32_t ChunkWorkSize() noexcept {
		static const uint32_t size = [] {
			const char* value = std::getenv("KYTY_SPECULATE_CHUNK");
			const long  n     = value != nullptr ? std::strtol(value, nullptr, 10) : 0;
			return n >= 32 && n <= 4096 ? static_cast<uint32_t>(n) : ChunkWork;
		}();
		return size;
	}
	// The graphics queue's time in a slice of a command buffer (the report's total).
	void NoteQueueTime(uint64_t ns) noexcept { m_queue_ns += ns; }
	// (par-ligero) The report, when due, from the GPU thread after a light submission (no commit to call it then).
	void ReportIfDue();
	// (espera-pase) The normal translation's time inside the graphics queue's slices (the report's "rest" split).
	void NoteNormalTime(uint64_t ns) noexcept { m_ep_normal_ns += ns; }
	// (fuera-region, medida; any thread, relaxed) The GPU thread's Process time by kind of submission, and Done().
	enum OutKind : size_t { OutRegion, OutCcb, OutNotPushed, OutCompute, OutFlip, OutDone, OutKinds };
	void NoteOutside(OutKind kind, uint64_t ns) noexcept {
		m_out_ns[kind].fetch_add(ns, std::memory_order_relaxed);
		m_out_n[kind].fetch_add(1, std::memory_order_relaxed);
	}
	// What the normal translation does while a speculation is not committed (Spec::t_effects of the thread that
	// commits).
	[[nodiscard]] Spec::EffectsLog& Log() noexcept { return m_log; }
	[[nodiscard]] static uint64_t NowNs() noexcept;

private:
	// A packet left to the commit (Spec::State::closed: it follows the segment of its index), why, and the
	// speculation's execution past it.
	struct Hole {
		const uint32_t* packet = nullptr;
		uint32_t        dwords = 0;
		const char*     reason = nullptr;
		Pm4Execution    after;
	};
	enum class Progress { Complete, Stopped, Blocked };
	enum class HoleRun { Done, Changed, Blocked };
	// What the speculation's work assumed of the caches: no buffer or image registered or released, no mapping changed
	// since (and the surface metadata it found not cleared still not: Spec::State::meta_facts).
	struct Epochs {
		uint64_t buffers = 0, images = 0, mapping = 0;
		bool     operator==(const Epochs&) const = default;
	};
	struct Translator;
	// A command buffer's speculative translation, until it is committed: its segments' work (Spec::State, recorded
	// into its recorder), the holes between them and the processor state each is translated from, the processor state
	// at its end or stop; the translator whose it is.
	struct Result {
		Translator*                                    owner  = nullptr;
		uint64_t                                       serial = 0; // its command buffer's (Job::serial)
		uint32_t                                       chunk  = 0; // (mode 4)
		uint64_t                                       pass   = 0; // the state pass it started from (mode 4)
		Spec::State                                    state;
		std::vector<Hole>                              holes;
		std::vector<std::unique_ptr<CommandProcessor>> hole_states; // (more than holes: kept for reuse)
		std::unique_ptr<CommandProcessor>              start_state, end_state;
		std::unique_ptr<CommandScheduler::Recorder>    recorder;
		Epochs                                         epochs;
		uint64_t                                       effects_from = 0; // the effects log's end when it began
		// Why it stopped before the end (null: it did not; stop_execution is at that packet), whether nothing it
		// recorded can be committed, whether it translated anything.
		const char*  stop = nullptr;
		Pm4Execution stop_execution;
		Pm4Execution start_at; // where its translation began
		bool         failed = false, progressed = false;
		bool         blind  = false; // translated without the one before it while that was not done (mode 4)
		bool         whole  = false; // (par-entera) a whole small DCB in one chunk
		uint8_t      cat    = 0;     // (corte-par2) Chunk::cat
		size_t       submitted = 0, next = 0; // recorded command buffers submitted, segments committed
		uint64_t     last_tick = 0;           // the tick the last of them was submitted with (0: none)
		size_t       blocked   = SIZE_MAX;    // the wait hole the commit waits at
		uint64_t     retired   = 0;           // when Finish kept it for reuse (m_clock; 0: in use)
		// When its translation started and ended, when each segment's ended.
		uint64_t              start_ns = 0, end_ns = 0;
		std::vector<uint64_t> segment_ends;
		// (par-verifica, KYTY_PAR_VERIFICA=1, modo 4) Lo que cada draw / dispatch de la traduccion vio (estado por
		// categoria, por la clave PM4), el fin de cada segmento en esa lista, los seguidores (graficos / compute: vuelven a
		// cero en cada segmento, como el estado de draw que se olvida en cada hueco); los comandos de la DCB y el fin del
		// trozo (CommitReady) para traducir otra vez.
		// (Y los bytes que leyo en la CPU como limpios: direccion, tamano, hash; fin de cada segmento en esa lista.)
		std::vector<SpecVfVal>           v_vals;
		std::vector<size_t>              v_val_seg;
		std::vector<TejRepro::DrawRec>   v_draws;
		std::vector<size_t>              v_seg;
		std::unique_ptr<TejRepro::Acc>   v_acc, v_acc_cs;
		std::span<const uint32_t>        v_commands;
		std::optional<Pm4Execution>      v_end;
		Repite::Acc                      repite_acc; // (repite-medida, KYTY_REPITE_MEDIDA=1) su trozo abierto
		std::vector<Repite::Rec>         repite;     // (repite-medida) uno por segmento cerrado
		bool                             v_on = false; // capturado en su traduccion
	};
	// What translates: a processor, executors that read the graphics queue's catalog, upload rings, its finished
	// results (for reuse) and what the commits released of them (pending tick, tick: applied before its next
	// translation, on its thread); its thread (KYTY_SPECULATE=4; the first translates on the GPU thread in modes 1 and
	// 3), the serial it translates, its latest result (the commits unlink it), when the translation going on began
	// (m_clock; 0: none: it walks no speculation before it).
	struct Translator {
		explicit Translator(RenderContext& renderer, uint32_t number, int queue_event_id = 0, uint32_t table_mib = 64,
		                    uint32_t shader_mib = 16);
		uint32_t                                   index = 0;
		std::unique_ptr<RenderExecutor>            draw, compute;
		RenderContext::Executors                   executors;
		std::unique_ptr<CommandProcessor>          cp;
		std::unique_ptr<StreamBuffer>              table_upload, shader_upload;
		std::vector<std::unique_ptr<Result>>       free;     // (under m_mutex)
		std::vector<std::pair<uint64_t, uint64_t>> resolved; // (under m_mutex)
		std::thread                                thread;
		uint64_t                                   translating = 0; // (under m_mutex: serial, chunk)
		uint32_t                                   translating_chunk = 0;
		const Spec::State*                         shadow_chain = nullptr; // (tej-cosibles: Shadow's `chain`, its thread)
		Result*                                    current     = nullptr;
		uint64_t                                   since       = 0;
	};
	// A chunk of a submission (mode 4), once the state pass passed it: the processor state and position it starts at,
	// where it ends (where the next begins; `last`: the submission's end), the pass's record of it (Spec::t_record),
	// whether a translation took it.
	struct Chunk {
		std::unique_ptr<CommandProcessor> start;
		Pm4Execution                      at, end;
		bool                              last  = false;
		bool                              taken = false;
		bool                              worker = true; // (sombras-hilo: false = only the GPU thread, the normal way)
		uint8_t                           cat    = 0;    // (corte-par2) 1 = worker only because of KYTY_CORTE_PAR2
		std::unique_ptr<Spec::State>      record;
	};
	// A submission (mode 4), until the GPU thread did it: its chunks so far and which pass gave them.
	struct Entry {
		Job               job;
		std::deque<Chunk> chunks;
		uint64_t          pass      = 0;
		uint64_t          pushed_ns = 0; // (the report's)
	};
	// (From `previous`'s state when it is a speculation not committed yet, else from `record` while it is the record of
	// a submission not done: Spec::State::previous.)
	// (Up to `stop` when it is given: a chunk's end.)
	[[nodiscard]] std::unique_ptr<Result> Translate(Translator& translator, const CommandProcessor& cp,
	                                                std::span<const uint32_t> commands, const Pm4Execution& execution,
	                                                const Result* previous = nullptr, const Spec::State* record = nullptr,
	                                                const Pm4Execution* stop = nullptr);
	// The result committed (cp and execution as TranslateAndCommit leaves them), from where it is.
	[[nodiscard]] Outcome Commit(std::unique_ptr<Result> result, CommandProcessor& cp, Pm4Execution& execution);
	[[nodiscard]] Outcome Continue(std::unique_ptr<Result> result, CommandProcessor& cp, Pm4Execution& execution);
	[[nodiscard]] Epochs  CurrentEpochs() const;
	// Why the work of the segment no longer holds (a buffer or image it used registered over, a mapping changed), or
	// null.
	[[nodiscard]] const char* Changed(const Result& result, size_t index) const;
	// The segments committed, the holes after them run: all, or up to what the work after it no longer holds
	// (Result::next: the segments committed).
	[[nodiscard]] Progress CommitSegments(Result& result, CommandProcessor& cp);
	// The segment before its work and after it.
	void Before(Result& result, size_t index);
	void After(Result& result, size_t index);
	// The hole translated the normal way: changed what the work after it assumed, or a wait not satisfied yet.
	[[nodiscard]] HoleRun RunHole(Result& result, CommandProcessor& cp, size_t index);
	// KYTY_SPECULATE=4: a speculation thread; the state pass of a submission (the state it starts from, null: none to
	// translate, or the pass could not follow it); the state pass on from the GPU thread's last submission when it
	// cannot follow or is behind (under m_mutex).
	void AheadRun(Translator& translator);
	// The state pass of a submission (its chunks given to its entry as it passes them, while the pass is `which`):
	// false: it could not follow it.
	[[nodiscard]] bool StatePass(const Job& job, uint64_t which);
	void               ResyncStatePass();
	// (Under m_mutex.) The submission's entry (null: done, or not pushed), the chunk's record (null: none any more); what
	// links to `from` links to `to` (results, the translations going on, records); when the oldest translation going on
	// began (m_clock; UINT64_MAX: none): what was retired before is reached by none; a record for a state pass (a
	// retired one reused), a record retired; whether the GPU thread took the chunk the normal way (or passed it).
	[[nodiscard]] Entry*                       EntryOf(uint64_t serial);
	[[nodiscard]] const Spec::State*           RecordOf(uint64_t serial, uint32_t chunk);
	[[nodiscard]] bool                         Taken(uint64_t serial, uint32_t chunk) const noexcept {
		return serial < m_taken || (serial == m_taken && chunk <= m_taken_chunk);
	}
	void                                       Unlink(const Spec::State* from, const Spec::State* to);
	[[nodiscard]] uint64_t                     Horizon() const;
	[[nodiscard]] std::unique_ptr<Spec::State> TakeRecord();
	void                                       Retire(std::unique_ptr<Spec::State> record);
	// What a result fenced with `pending` (its rings' and executors') gets `tick` (on the thread that translates).
	void ResolvePending(Translator& translator, uint64_t pending, uint64_t tick);
	// The segments from `first` on dropped (none of them submitted), and what the result fenced given the tick of the
	// scheduler's open command buffer (after all it submitted); the result kept for reuse.
	void Finish(std::unique_ptr<Result> result, size_t first);
	void Report();
	static uint64_t ReportEvery();
	// (par-verifica) The segment translated again on the GPU thread from `start` (the processor state the commit has
	// there) and compared with the worker's (only measures: nothing of it is submitted).
	void Verify(Result& result, size_t index, const CommandProcessor& start);
	// (verifica-hilo) Runs `work` (the verifier's Translate) on a translation thread of its own and waits for it.
	void VerifyOnThread(Translator& translator, const std::function<void()>& work);
	std::unique_ptr<Translator> m_verifier; // (par-verifica: its own rings and executors; null: off)
	Translator* m_verifier_shared = nullptr; // (corte-acb3: el de la cola grafica)
	[[nodiscard]] Translator* Verifier() const noexcept { return m_verifier ? m_verifier.get() : m_verifier_shared; }
	bool                  m_compute = false; // (corte-acb3: modo 4 de una cola de computo)
	bool                  m_feed    = false; // (corte-acb3, bajo m_mutex)
	std::atomic<uint64_t> m_c_waits {0}, m_c_wait_ns {0};
	uint32_t                    m_last_miss = 0; // (corte-acb, medida)
	void DetachedRun(); // (envio2) the ACB thread

	RenderContext&                           m_renderer;
	std::vector<std::unique_ptr<Translator>> m_translators;
	std::deque<std::unique_ptr<Result>>      m_ahead;     // translated ahead (under m_mutex in mode 4)
	std::unique_ptr<Result>                  m_blocked;   // a commit waiting at a wait hole
	std::unique_ptr<CommandProcessor>        m_chain;     // mode 3: the state the next one ahead starts from
	static constexpr size_t                  MaxAhead = 8;
	std::atomic<uint64_t>                    m_pending {CommandScheduler::PendingTick}; // the latest pending tick
	// What the normal translation did, and what of it was logged since the result being committed began.
	Spec::EffectsLog                     m_log;
	Spec::Effects                        m_effects;
	// (commit-barato) TSC por comprobacion de CommitSegments ([commit-checks]); items: 0 segmentos, 4 lecturas limpias.
	static constexpr size_t CheckParts = 9;
	std::array<uint64_t, CheckParts> m_check_ticks {};
	std::array<uint64_t, CheckParts> m_check_items {};
	uint64_t                         m_check_tsc0 = 0, m_check_ns0 = 0;
	// Outcomes since the last report: command buffers committed whole, partly, not at all; segments and holes
	// committed; why packets became holes, why speculations or commits stopped.
	uint64_t m_whole = 0, m_partly = 0, m_none = 0, m_segments = 0, m_holes_run = 0, m_waits_blocked = 0;
	std::unordered_map<const char*, uint64_t> m_hole_reasons, m_stop_reasons;
	// Time (ns) translating the segments committed and the others, committing (holes apart), in holes, in the graphics
	// queue; the frame of the last report.
	uint64_t m_kept_ns = 0, m_lost_ns = 0, m_commit_ns = 0, m_hole_ns = 0, m_queue_ns = 0, m_report_frame = 0;
	uint64_t m_prepare_ns = 0, m_submit_ns = 0, m_after_ns = 0, m_chunks_committed = 0; // (spec5: the report's split)
	// (espera-pase, GPU thread / under m_mutex in CommitReady) misses with the chunk's end unknown (the whole rest of the
	// submission the normal way) / known, waits for the state pass, chunks it cut in time, timeouts, ns waited, normal ns.
	std::array<uint64_t, 5> m_ep_why {}; // (espera-pase) why not cut: see Report
	uint64_t                m_ep_first = 0;
	std::array<std::atomic<uint64_t>, OutKinds> m_out_ns {}, m_out_n {}; // (fuera-region)
	uint64_t m_ep_tail = 0, m_ep_chunk = 0, m_ep_waits = 0, m_ep_hits = 0, m_ep_timeouts = 0, m_ep_wait_ns = 0, m_ep_normal_ns = 0;
	// (par-render etapa 2, medida) Before() by step: lock, written ranges, read ranges, BDA, texture invalidation, images.
	static constexpr size_t           PrepParts = 6;
	std::array<uint64_t, PrepParts> m_prep_parts {}, m_prep_items {};
	std::mutex m_mutex;
	bool       m_quit  = false;
	uint64_t   m_clock = 0; // (under m_mutex) orders translations beginning and results retired
	// KYTY_SPECULATE=4 (under m_mutex): the submissions the GPU thread has not done; the state pass's processor, the
	// last submission it passed, which pass (a pass that went wrong starts another: what began from it is dropped),
	// whether a thread runs it and whether it cannot follow the submission broken_at; the last submission the GPU
	// thread took the normal way and the last it did, with its state after it.
	std::condition_variable           m_ahead_wake;
	std::deque<Entry>                 m_jobs;
	std::unique_ptr<CommandProcessor> m_state;
	uint64_t                          m_state_serial = 0, m_pass = 1, m_broken_at = 0;
	bool                              m_state_busy = false, m_broken = false;
	uint64_t                          m_taken = 0, m_done_serial = 0; // (taken: with m_taken_chunk)
	uint32_t                          m_taken_chunk = 0;
	std::unique_ptr<CommandProcessor> m_done_state;
	Spec::State*                      m_pass_record = nullptr; // the record the state pass fills
	std::vector<std::pair<uint64_t, std::unique_ptr<Spec::State>>> m_retired_records; // (when: m_clock)
	std::vector<std::unique_ptr<CommandProcessor>> m_free_starts; // (velo: chunk start states, under m_mutex)
	bool m_pass_dedicated = false; // (velo2: worker 0 only does state passes; the others only translate)
	uint64_t                          m_waits_for_ahead = 0, m_ahead_misses = 0; // (the report's)
	// (par-trozo) The report's: waits for a command buffer's first chunk (count, ns), chunks the ramp cut short.
	uint64_t                          m_waits_first = 0, m_wait_first_ns = 0, m_ramp_chunks = 0;
	// (par-entera) Render thread (Finish/Report/CommitReady): whole DCBs committed, their first-chunk waits (count, ns),
	// push-to-start; frames with no chunked result (light) and with one (heavy); holes, segments and hole reasons of the
	// frame being finished, then by light / heavy frame.
	uint64_t m_ent_results = 0, m_ent_waits = 0, m_ent_wait_ns = 0, m_ent_start_ns = 0, m_ent_started = 0;
	uint64_t m_ent_frame = UINT64_MAX, m_ent_light_frames = 0, m_ent_heavy_frames = 0;
	bool     m_ent_frame_heavy = false;
	uint64_t m_ent_f_holes = 0, m_ent_f_segs = 0, m_ent_f_results = 0;
	uint64_t m_ent_l_holes = 0, m_ent_l_segs = 0, m_ent_l_results = 0, m_ent_h_holes = 0, m_ent_h_segs = 0, m_ent_h_results = 0;
	std::unordered_map<const char*, uint64_t> m_ent_f_reasons, m_ent_l_reasons, m_ent_h_reasons;
	void                                      EnteraNote(const Result& r);
	uint64_t                          m_blind = 0, m_stopped = 0, m_blind_stopped = 0; // (the report's)
	// (The report's: the GPU thread's time waiting for a translation; from a push to its translation's start; the
	// translations by duration: < 0.5, 1, 2, 4, 8 ms and longer, and the longest.)
	uint64_t                          m_wait_ns = 0, m_start_delay_ns = 0, m_started = 0, m_longest_ns = 0;
	std::array<uint64_t, 6>           m_durations {};

	// (envio2/envio3) The ACB thread; its jobs to translate (FIFO) and its results (under m_detached_mutex); start
	// states for reuse; the GPU thread's: what is in flight (handed, translated or blocked at a wait: its serial and
	// the effects log's end when it was handed: the log keeps what the oldest needs), the blocked commits.
	struct DetachedJob {
		uint64_t                          serial = 0;
		std::unique_ptr<CommandProcessor> start;
		std::span<const uint32_t>         commands;
		Pm4Execution                      execution;
		uint64_t                          effects_from = 0;
	};
	struct Flying {
		uint64_t serial = 0, effects_from = 0;
	};
	[[nodiscard]] bool DetachedOn() const noexcept { return m_detached.joinable(); }
	void               Landed(uint64_t serial); // (out of flight: committed, or stopped / dropped)
	std::thread                                    m_detached;
	std::function<void()>                          m_detached_wake;
	std::mutex                                     m_detached_mutex;
	std::condition_variable                        m_detached_job_cv, m_detached_done_cv;
	std::deque<DetachedJob>                        m_detached_jobs;
	std::vector<std::unique_ptr<Result>>           m_detached_results;
	std::vector<std::unique_ptr<CommandProcessor>> m_detached_starts;
	bool                                           m_detached_quit = false;
	std::vector<Flying>                           m_in_flight;
	std::vector<std::unique_ptr<Result>>           m_detached_blocked;
	size_t                                         m_max_in_flight = 1;
	int                                            m_queue_event_id = 0;
	const char*                       m_name   = "Speculation";
};

} // namespace Libs::Graphics

#endif // EMULATOR_SRC_GRAPHICS_GUEST_GPU_SPECULATION_H_
