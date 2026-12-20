// wolv-weave-b (2g, 2h, 2j): weaveTurn.h. Copiado/adaptado de DevList1454/KytyPS5 (weave-base 7bc1a47b2, GPL-2):
// scout.cpp (el lector) y weave-turn.inc (la apertura y el empalme), sobre lo que Wolverine ya tiene del weave (piezas
// a-f, 2a-2f-b). Se compila con excepciones (CMakeLists.txt): el lector coge Weave::Refused de los manejadores.

#include "graphics/guest_gpu/weaveTurn.h"

#include "common/assert.h"
#include "graphics/guest_gpu/command_processor/commandProcessor.h"
#include "graphics/guest_gpu/command_processor/pm4Dispatch.h"
#include "graphics/guest_gpu/graphicsRun.h"
#include "graphics/guest_gpu/pm4.h"
#include "graphics/host_gpu/pageManager.h"
#include "graphics/host_gpu/renderer/barrierSink.h"
#include "graphics/host_gpu/renderer/blackBox.h"
#include "graphics/host_gpu/renderer/dispatchRun.h"
#include "graphics/host_gpu/renderer/drawPrep.h"
#include "graphics/host_gpu/renderer/gpuTiming.h"
#include "graphics/host_gpu/renderer/pickShader.h"
#include "graphics/host_gpu/renderer/wolverineHudless.h"
#include "graphics/host_gpu/renderer/barrierSkip.h"
#include "graphics/host_gpu/renderer/cache/bufferCache.h"
#include "graphics/host_gpu/renderer/cache/textureCache.h"
#include "graphics/host_gpu/renderer/commandRecorder.h"
#include "graphics/host_gpu/renderer/commandScheduler.h"
#include "graphics/host_gpu/renderer/pipeline/pipelineCache.h"
#include "graphics/host_gpu/renderer/pipeline/shaderResourceBarrier.h"
#include "graphics/host_gpu/renderer/pipeline/weaveProgramLookup.h"
#include "graphics/host_gpu/renderer/renderContext.h"
#include "graphics/host_gpu/renderer/renderStats.h"
#include "graphics/host_gpu/renderer/syncToggle.h"
#include "graphics/host_gpu/renderer/weaveImageDebts.h"
#include "kernel/memory.h"
#include "local/vulkan-recording.h"
#include "local/weave-balance.h"
#include "local/weave-cut.h"
#include "local/weave-dispatch-census.h"
#include "local/weave-debts.h"
#include "local/weave-draw.h"
#include "local/weave-parcel.h"
#include "local/weave-reresolve.h"
#include "local/weave-walk.h"
#include "local/weave.h"

#include <algorithm>
#include <array>
#include <atomic>
#include <chrono>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <map>
#include <memory>
#include <mutex>
#include <string>
#include <tuple>
#include <utility>
#include <vector>

#if defined(_M_X64) || defined(__x86_64__)
#include <immintrin.h>
#endif

namespace Libs::Graphics::WeaveTurn {

namespace {

namespace Walk = Weave::Walk;
static_assert(Weave::Cut::OpClearState == Pm4::IT_CLEAR_STATE && Weave::Cut::RContextState == Pm4::R_CONTEXT_STATE && Weave::Cut::OpContextControl == Pm4::IT_CONTEXT_CONTROL &&
              Weave::Cut::OpIndirectBufferConst == Pm4::IT_INDIRECT_BUFFER_CNST &&
              Weave::Cut::OpIndirectBuffer == Pm4::IT_INDIRECT_BUFFER &&
              Weave::Cut::OpSetShRegIndirect == Pm4::IT_SET_SH_REG_INDIRECT &&
              Weave::Cut::OpSetUconfigRegIndirect == Pm4::IT_SET_UCONFIG_REG_INDIRECT &&
              Weave::Cut::OpSetContextRegIndirect == Pm4::IT_SET_CONTEXT_REG_INDIRECT);
static_assert(Weave::Cut::OpDrawIndirect == Pm4::IT_DRAW_INDIRECT && Weave::Cut::OpDrawIndexIndirect == Pm4::IT_DRAW_INDEX_INDIRECT &&
              Weave::Cut::OpDrawIndirectMulti == Pm4::IT_DRAW_INDIRECT_MULTI &&
              Weave::Cut::OpDrawIndexIndirectMulti == Pm4::IT_DRAW_INDEX_INDIRECT_MULTI);

static_assert(Walk::RReleaseMem == Pm4::R_RELEASE_MEM && Walk::OpWriteData == Pm4::IT_WRITE_DATA &&
              Walk::OpEventWrite == Pm4::IT_EVENT_WRITE && Walk::OpNop == Pm4::IT_NOP);

// --- Worker ---
thread_local WeaveBufferUses* t_buffer_uses = nullptr;

// (18/12 e) Deuda en orden (RELEASE_MEM, ZPASS_DONE, WRITE_DATA): el lector cuenta las que quedan dentro de parcelas
// publicadas y los motivos de las que siguen cortando; el hilo GPU, las de tramos empalmados y los rechazos por solape.
constexpr const char* DebtNames[4] = {"-", "RELEASE_MEM", "ZPASS_DONE", "WRITE_DATA"};
constexpr const char* DebtCutNames[] = {"release-cabecera", "release-destino", "release-interrupcion", "release-gds",
                                        "release-data-sel", "release-predicado", "zpass-longitud", "zpass-invalido",
                                        "zpass-predicado", "write-data-corto", "write-data-destino", "write-data-nulo",
                                        "write-data-predicado"};
constexpr size_t DebtCutCount = sizeof(DebtCutNames) / sizeof(DebtCutNames[0]);
std::array<std::atomic<uint64_t>, 4>            g_debt_read {};
std::array<std::atomic<uint64_t>, DebtCutCount + 1> g_debt_cut {};
uint64_t g_debt_spliced[4] = {}, g_debt_overlap[4] = {}; // (hilo GPU)
// (18/12 g) La segunda busqueda (como deuda) de los workers que falla (NoteSecondMiss).
std::array<std::atomic<uint64_t>, 16> g_second_miss {};
std::array<std::atomic<uint64_t>, 2>  g_second_gpu {};
std::array<std::atomic<uint64_t>, 3>  g_second_size {};
void NoteDebtCut(const char* why) {
	size_t i = 0;
	while (i < DebtCutCount && std::strcmp(DebtCutNames[i], why) != 0) i++;
	g_debt_cut[i].fetch_add(1, std::memory_order_relaxed);
}

// --- El lector y el hilo GPU: estado compartido ---
RenderContext*                    g_renderer = nullptr; // (puesto antes de arrancar los hilos)
std::unique_ptr<CommandProcessor> g_reader_cp;          // el procesador del lector (hecho en el hilo GPU)

// En paso: el lector pide (want) el estado del hilo GPU al empezar el envio `want`; el hilo GPU, al empezar cada envio,
// lo da si se lo piden y apunta que paso por el (done). Un envio que el hilo GPU empezo antes de que el lector lo pidiera
// se salta (el lector lo pide otra vez en el siguiente).
std::atomic<uint64_t>                                g_post_want {0};
std::atomic<uint64_t>                                g_post_done {0};
std::mutex                                           g_post_mutex;
uint64_t                                             g_post_seq = 0;
std::shared_ptr<const CommandProcessorState>         g_post_state;
// El hilo GPU vio registros distintos al abrir una parcela: el lector se pone en paso en su siguiente envio.
std::atomic<bool> g_out_of_step {true};

// Contadores del lector (su hilo los suma, el hilo GPU los lee cada 5 s).
struct ReaderCounters {
	std::atomic<uint64_t> submissions {0}, draws {0}, parcel_draws {0}, short_runs {0}, syncs {0}, sync_missed {0},
	    unreadable {0}, lost_step {0}, indirect_followed {0}, indirect_draws {0};
};
ReaderCounters g_reader;
// wolv-weave-b: por que el lector pierde el paso (el log lo dice en la linea [weave]): paquete que corta el paso
// (salto INDIRECT_BUFFER, CONTEXT_CONTROL, registros indirectos) y escritura de registro rechazada, por opcode PM4;
// mas paquete mas largo que el envio y parada.
std::atomic<uint64_t> g_lost_cut[256] {};
std::atomic<uint64_t> g_lost_reg[256] {};
std::atomic<uint64_t> g_lost_long {0};

// --- Enqueue (candado de la cola) ---
uint64_t g_feed_seq = 0;

// --- Hilo GPU ---
bool            g_tried = false, g_started = false;
uint64_t        g_cur_seq  = 0;
const uint32_t* g_cur_base = nullptr;
uint64_t        g_next_serial = 0;
Weave::Cut::Spliced g_splice;
bool   g_in_splice = false; // el paquete actual es de una parcela empalmada (solo el hilo GPU lo escribe y lo lee)

// [weave] (hilo GPU).
struct Reason {
	const char* what   = nullptr;
	const char* detail = nullptr;
	uint64_t    count  = 0;
};
struct Stats {
	uint64_t            published_seen = 0;
	uint64_t            opened = 0, accepted = 0, distrusted = 0, late = 0;
	uint64_t            draws_accepted = 0, miscounts = 0;
	// wolv-weave-b: parcelas aceptadas recortadas (un draw rechazado: se empalma lo de antes) y sus motivos; draws que
	// el lector puso en parcelas aceptadas pero quedaron tras el recorte (los hace el hilo GPU).
	uint64_t            cut = 0, draws_left = 0;
	std::vector<Reason> reasons, cut_reasons;
	std::chrono::steady_clock::time_point last = std::chrono::steady_clock::now();
};
Stats g_stats;

void Count(const char* what, const char* detail, std::vector<Reason>& list = g_stats.reasons) {
	if (what == nullptr) what = "?";
	for (auto& reason: list)
		if ((reason.what == what || std::strcmp(reason.what, what) == 0) &&
		    (reason.detail == detail || (reason.detail != nullptr && detail != nullptr && std::strcmp(reason.detail, detail) == 0))) {
			reason.count++;
			return;
		}
	list.push_back({what, detail, 1});
}

void SpinPause() {
#if defined(_M_X64) || defined(__x86_64__)
	_mm_pause();
#endif
}

// ------------------------------------------------------------------------------------------------------------------
// El lector (2g), hilo Kyty.WeaveRead.
// ------------------------------------------------------------------------------------------------------------------

// Un manejador de registros del hilo GPU en el procesador del lector; false si no pudo (rechazo o sitio desconfiado):
// el estado del lector ya no es seguro.
bool RunRegister(CommandProcessor& cp, const uint32_t* p, uint64_t left, uint32_t total, uint32_t& taken) {
	const uint32_t header = p[0];
	try {
		taken = g_cp_op_func[Walk::Opcode(header)](cp, header & ~1u, p + 1, static_cast<uint32_t>(left), total) + 1;
	} catch (const Weave::Refused&) {
		(void)Weave::TakeDistrust();
		return false;
	}
	return Weave::TakeDistrust() == nullptr && taken != 0 && taken <= left;
}

// wolv-weave-b: SET_CONTEXT_REG_INDIRECT (0x9F), SET_SH_REG_INDIRECT (0x63) y SET_UCONFIG_REG_INDIRECT (0x64): 5 dwords
// (cabecera, direccion lo/hi de una lista de pares {registro, valor} en memoria del juego, 0x80000000, numero de pares).
// El hilo GPU los aplica con CpOpIndirectCxRegs/ShRegs/UcRegs leyendo la lista en su sitio. El lector la copia por la
// vista de respaldo dentro de una lectura vigilada y da la copia local al MISMO manejador (como
// DrawPrepScanner::ApplyRegisterIndirect), con g_cp_lenient: un registro desconocido no para el proceso, deja el
// estado inseguro (false: pierde el paso). Un registro fuera de tabla (SH/UC) tambien es false antes de llamar al
// manejador (alli seria EXIT). Si el juego reescribe la lista despues, el hilo GPU lo ve al abrir la parcela (registros
// distintos) y la rechaza. El worker tambien los aplica (WorkerRegisterIndirect, con su lista en el ReadLog): la
// parcela ya no se corta en ellos.
bool ApplyRegisterIndirect(CommandProcessor& cp, const uint32_t* p, uint32_t dwords, bool worker = false) {
	if (dwords != 5) return false;
	const uint32_t op      = Walk::Opcode(p[0]);
	const uint64_t address = (static_cast<uint64_t>(p[1]) & 0xfffffffcu) | (static_cast<uint64_t>(p[2]) << 32u);
	const uint32_t count   = p[4] & 0x3fffu;
	if (count == 0) return true; // (el manejador no hace nada)
	if (address == 0) return false;
	const uint64_t bytes = uint64_t {count} * 2u * sizeof(uint32_t);
	thread_local std::vector<uint32_t> pairs;
	pairs.resize(static_cast<size_t>(count) * 2u);
	if (worker) {
		// wolv-weave-b: el worker lee la lista por la lectura limpia del weave (la misma que el recorrido de los
		// programas) y la apunta con sus bytes en el ReadLog de la parcela: el empalme la vuelve a leer en el hilo GPU
		// por el camino exacto (WeaveProgramReadsStill) y, si cambio, rechaza ("programa-cambiado").
		if (!Libs::LibKernel::Memory::TryReadGpuCleanBackingWeave(address, pairs.data(), bytes)) return false;
		auto& reads = WeaveProgram::ThreadWorker().reads;
		reads.Note(address, pairs.data(), pairs.size());
		if (reads.Full()) return false;
	} else {
		const auto& pages = g_renderer->GetPageManager();
		uint64_t    stamp = 0;
		if (!pages.BeginWatchedRead(address, bytes, &stamp)) return false;
		if (const uint8_t* backing = Libs::LibKernel::Memory::TryGetBackingPointer(address, bytes); backing != nullptr)
			std::memcpy(pairs.data(), backing, bytes);
		else if (!Libs::LibKernel::Memory::TryReadBacking(address, pairs.data(), bytes))
			return false;
		if (!pages.EndWatchedRead(address, bytes, stamp)) return false;
	}
	for (uint32_t i = 0; i < count; i++) {
		const uint32_t raw = pairs[i * 2u];
		const uint32_t reg = raw & ~0x70000000u; // (NormalizeRegisterOffset)
		if (op == Pm4::IT_SET_SH_REG_INDIRECT && !(reg == Pm4::SH_NOP || raw == 0xffffffffu) && reg >= Pm4::SH_NUM)
			return false;
		if (op == Pm4::IT_SET_UCONFIG_REG_INDIRECT && reg != Pm4::UC_NOP && reg >= Pm4::UC_NUM) return false;
	}
	const auto                    local = reinterpret_cast<uint64_t>(pairs.data());
	const std::array<uint32_t, 4> body {static_cast<uint32_t>(local), static_cast<uint32_t>(local >> 32u), p[3], p[4]};
	g_cp_lenient        = true;
	g_cp_lenient_failed = false;
	bool ok             = true;
	try {
		(void)g_cp_op_func[op](cp, p[0] & ~1u, body.data(), 5u, 5u);
	} catch (const Weave::Refused&) {
		ok = false;
	}
	g_cp_lenient = false;
	if (Weave::TakeDistrust() != nullptr) ok = false;
	return ok && !g_cp_lenient_failed;
}

// (18/12 d) El lector lee `bytes` de memoria del juego en `vaddr` (los argumentos de un draw indirecto) dentro de una
// lectura vigilada, como la lista de ApplyRegisterIndirect. False: no se puede ahora.
bool ReaderReadGuest(uint64_t vaddr, void* out, uint64_t bytes) {
	if (vaddr == 0 || bytes == 0) return false;
	const auto& pages = g_renderer->GetPageManager();
	uint64_t    stamp = 0;
	if (!pages.BeginWatchedRead(vaddr, bytes, &stamp)) return false;
	if (const uint8_t* backing = Libs::LibKernel::Memory::TryGetBackingPointer(vaddr, bytes); backing != nullptr)
		std::memcpy(out, backing, bytes);
	else if (!Libs::LibKernel::Memory::TryReadBacking(vaddr, out, bytes))
		return false;
	return pages.EndWatchedRead(vaddr, bytes, stamp);
}

// Los dwords del envio: la copia de KYTY_COPY_SUBMISSIONS tal cual, o los del juego copiados por la vista de respaldo
// dentro de una lectura vigilada (null: no se pueden leer ahora).
std::shared_ptr<const std::vector<uint32_t>> ReadCommands(const Weave::Feed& feed) {
	if (feed.owned != nullptr) return feed.owned;
	const auto vaddr = reinterpret_cast<uint64_t>(feed.commands);
	const auto bytes = uint64_t {feed.dwords} * sizeof(uint32_t);
	if (vaddr == 0 || bytes == 0) return nullptr;
	const auto& pages = g_renderer->GetPageManager();
	uint64_t    stamp = 0;
	if (!pages.BeginWatchedRead(vaddr, bytes, &stamp)) return nullptr;
	auto copy = std::make_shared<std::vector<uint32_t>>(feed.dwords);
	// (Un solo mapeo: en su sitio; si no, por trozos de mapeo.)
	if (const uint8_t* backing = Libs::LibKernel::Memory::TryGetBackingPointer(vaddr, bytes); backing != nullptr)
		std::memcpy(copy->data(), backing, bytes);
	else if (!Libs::LibKernel::Memory::TryReadBacking(vaddr, copy->data(), bytes))
		return nullptr;
	if (!pages.EndWatchedRead(vaddr, bytes, stamp)) return nullptr;
	return copy;
}

// (17/12) Los tramos cortos (menos de ShortestParcel draws): sus draws y por que paquete se cerraron.
std::atomic<uint64_t>                  g_short_draws {0};
std::array<std::atomic<uint64_t>, 258> g_short_cut {};
std::array<std::atomic<uint64_t>, 64>  g_short_nop_r {}; // (18/12) los NOP que cierran, por su codigo propio
std::array<std::atomic<uint64_t>, 64>  g_short_event {}; // (18/12 b) los EVENT_WRITE que cierran, por tipo de evento

// Ponerse en paso: el estado del hilo GPU al empezar el envio `sequence`. False: el hilo GPU ya lo habia empezado (o
// el weave para): ese envio se salta.
bool Sync(CommandProcessor& cp, uint64_t sequence) {
	g_post_want.store(sequence, std::memory_order_seq_cst);
	for (;;) {
		if (Weave::Stopping() || !Weave::Active()) {
			g_post_want.store(0, std::memory_order_seq_cst);
			return false;
		}
		const auto seen = Weave::ReaderWakes();
		if (g_post_done.load(std::memory_order_seq_cst) >= sequence) break;
		Weave::WaitReader(seen);
	}
	g_post_want.store(0, std::memory_order_seq_cst);
	std::shared_ptr<const CommandProcessorState> state;
	{
		std::lock_guard lock(g_post_mutex);
		if (g_post_seq == sequence) state = g_post_state;
	}
	if (state == nullptr) {
		g_reader.sync_missed.fetch_add(1, std::memory_order_relaxed);
		return false;
	}
	cp.CopyStateFrom(*state);
	g_reader.syncs.fetch_add(1, std::memory_order_relaxed);
	return true;
}

// Un envio leido y cortado en parcelas (Weave::Cut::Run). False: el estado del lector deja de valer (hay que volver a
// ponerse en paso).
bool ReadSubmission(CommandProcessor& cp, const Weave::Feed& feed) {
	const auto copy = ReadCommands(feed);
	if (copy == nullptr) {
		g_reader.unreadable.fetch_add(1, std::memory_order_relaxed);
		return false;
	}
	g_reader.submissions.fetch_add(1, std::memory_order_relaxed);
	struct Ops {
		CommandProcessor&                                   cp;
		const Weave::Feed&                                  feed;
		const std::shared_ptr<const std::vector<uint32_t>>& copy;
		Weave::Parcel*                                      parcel = nullptr;
		int                                                 reg_fail = -1, cut_op = -1;

		[[nodiscard]] static bool Stopping() noexcept { return Weave::Stopping(); }
		// wolv-weave-c (paso 5): los DISPATCH_DIRECT entran en las parcelas (Walk::Kind::Dispatch).
		[[nodiscard]] static bool Dispatches() noexcept { return DispatchesOn(); }
		bool Register(const uint32_t* p, uint64_t left, uint32_t& taken) {
			const bool ok = RunRegister(cp, p, left, static_cast<uint32_t>(copy->size()), taken);
			if (!ok || taken == 0 || taken > left) reg_fail = static_cast<int>(Walk::Opcode(p[0]));
			return ok;
		}
		void Marker(uint32_t id) {
			// (CpOpMarker para los ids que Classify deja: 0 nada, 0x4 Vsharp, 0xd Region; como el worker.)
			if (id == 0x4) cp.SetUserDataMarker(HW::UserSgprType::Vsharp);
			if (id == 0xd) cp.SetUserDataMarker(HW::UserSgprType::Region);
		}
		// CLEAR_STATE y el NOP de estado de contexto: lo que hacen CpOpClearState y CpOpContextState.
		bool StateOnly(const uint32_t* p, uint32_t dwords) {
			cut_op = static_cast<int>(Walk::Opcode(p[0])); // (si Run sale por LosesStep, fue este)
			// (18/12 e) RELEASE_MEM / ZPASS_DONE / WRITE_DATA que no van como deuda: por que siguen cortando.
			if (const char* why = Walk::DebtCut(p, dwords); why != nullptr) NoteDebtCut(why);
			if ((p[0] & 1u) != 0) return false; // (con predicado: lo decide el hilo GPU)
			const uint32_t op = Walk::Opcode(p[0]);
			if (op == Weave::Cut::OpClearState) {
				cp.ApplyContextStateOperation(ContextStateOperation::Clear);
				return true;
			}
			if (op == Walk::OpNop && ((p[0] >> 2u) & 0x3fu) == Weave::Cut::RContextState && (dwords == 3 || dwords == 5) &&
			    p[1] <= static_cast<uint32_t>(ContextStateOperation::PushClear)) {
				cp.ApplyContextStateOperation(static_cast<ContextStateOperation>(p[1]));
				return true;
			}
			// (18/12) Un dispatch: lo unico que cambia del estado es el tamano de ola del CS (DispatchDirect /
			// DispatchIndirect: m_sh_ctx.SetCsWaveSize, como DrawPrepScanner). Sin esto el lector seguia con el de
			// antes y el empalme veia "registros:m_sh_ctx".
			if (op == Weave::Cut::OpDispatchDirect && dwords == 5) {
				cp.GetShCtx().SetCsWaveSize(Pm4::ComputeWaveSize(p[4]));
				return true;
			}
			if (op == Weave::Cut::OpDispatchIndirect && (p[0] == 0xc0021600u || p[0] == 0xc0011600u)) {
				cp.GetShCtx().SetCsWaveSize(Pm4::ComputeWaveSize(p[0] == 0xc0021600u ? p[3] : p[2]));
				return true;
			}
			// (18/12 d) Un draw indirecto: lo que deja en el estado (WeaveFollowDraw); si no, pierde el paso.
			if (Weave::Cut::IndirectDraw(op)) {
				if (!cp.WeaveFollowDraw(p, dwords)) return false;
				g_reader.indirect_draws.fetch_add(1, std::memory_order_relaxed);
				return true;
			}
			if (op == Weave::Cut::OpSetContextRegIndirect || op == Weave::Cut::OpSetShRegIndirect ||
			    op == Weave::Cut::OpSetUconfigRegIndirect) {
				if (ApplyRegisterIndirect(cp, p, dwords)) {
					g_reader.indirect_followed.fetch_add(1, std::memory_order_relaxed);
					return true;
				}
				return false;
			}
			return false;
		}
		bool Draw(uint32_t at) {
			g_reader.draws.fetch_add(1, std::memory_order_relaxed);
			const bool fresh = parcel == nullptr;
			if (fresh) {
				parcel = Weave::BeginParcel();
				if (parcel == nullptr) return false; // (parado o en pausa)
				// (el estado de ANTES del primer draw: el que el hilo GPU compara al abrir)
				auto state = std::make_shared<CommandProcessorState>();
				cp.SaveStateTo(*state);
				parcel->sequence = feed.sequence;
				parcel->guest    = feed.commands;
				parcel->first    = feed.commands + at;
				parcel->commands = copy;
				parcel->cp_state = std::move(state);
			}
			// (18/12 d) lo que el draw deja en el estado: las instancias pendientes de un DRAW_INDIRECT que el hilo GPU
			// toma aqui (NumInstances). Si no se pueden leer, el lector pierde el paso.
			if (!cp.WeaveFollowDraw(copy->data() + at, Walk::Length((*copy)[at]))) {
				cut_op = static_cast<int>(Walk::Opcode((*copy)[at]));
				if (fresh) { // (sin draws: Run no la cierra)
					Weave::AbandonParcel(*parcel);
					parcel = nullptr;
				}
				return false;
			}
			return true;
		}
		void Close(uint32_t at, uint32_t draws) {
			if (parcel == nullptr) return;
			parcel->end   = feed.commands + at;
			parcel->draws = draws;
			if (draws >= Weave::ShortestParcel) {
				g_reader.parcel_draws.fetch_add(draws, std::memory_order_relaxed);
				// (18/12 e) las deudas en orden que quedan dentro de la parcela.
				for (uint32_t q = static_cast<uint32_t>(parcel->first - feed.commands); q < at;) {
					if ((*copy)[q] >> 30u != 3u) break; // (no pasa: tipo 0 y relleno cierran la parcela)
					const uint32_t len = Walk::Length((*copy)[q]);
					if (len > at - q) break;
					const auto debt = Walk::DebtOf(copy->data() + q, len);
					if (debt != Walk::Debt::None && Walk::Classify(copy->data() + q, at - q).kind == Walk::Kind::Flush)
						g_debt_read[static_cast<size_t>(debt)].fetch_add(1, std::memory_order_relaxed);
					q += len;
				}
				Weave::PublishParcel(*parcel);
			} else {
				g_reader.short_runs.fetch_add(1, std::memory_order_relaxed);
				g_short_draws.fetch_add(draws, std::memory_order_relaxed);
				// (17/12) lo que cierra el tramo corto: el opcode del paquete en `at` (256 tipo 0/relleno, 257 fin).
				uint32_t what = 257;
				if (at < copy->size()) {
					const uint32_t header = (*copy)[at];
					what = (header >> 30u) == 3u ? Walk::Opcode(header) : 256u;
				}
				g_short_cut[what].fetch_add(1, std::memory_order_relaxed);
				// (18/12) un NOP que cierra: su codigo propio (KYTY_PM4_R).
				if (what == Walk::OpNop) g_short_nop_r[((*copy)[at] >> 2u) & 0x3fu].fetch_add(1, std::memory_order_relaxed);
				// (18/12 b) un EVENT_WRITE que cierra: su tipo de evento (los de vaciado parcial ya no cierran).
				if (what == Walk::OpEventWrite && at + 1 < copy->size())
					g_short_event[(*copy)[at + 1] & 0x3fu].fetch_add(1, std::memory_order_relaxed);
				Weave::AbandonParcel(*parcel);
			}
			parcel = nullptr;
		}
	} ops {cp, feed, copy};
	const bool kept = Weave::Cut::Run(copy->data(), static_cast<uint32_t>(copy->size()),
	                                  kyty_local_weave_calls.load(std::memory_order_relaxed), ops);
	if (!kept && !Weave::Stopping()) {
		if (ops.reg_fail >= 0) g_lost_reg[ops.reg_fail].fetch_add(1, std::memory_order_relaxed);
		else if (ops.cut_op >= 0 && Weave::Cut::LosesStep(static_cast<uint32_t>(ops.cut_op)))
			g_lost_cut[ops.cut_op].fetch_add(1, std::memory_order_relaxed);
		else g_lost_long.fetch_add(1, std::memory_order_relaxed); // (paquete mas largo que el envio, o sin hueco)
	}
	return kept;
}

// Bodies::read: hasta que el weave para.
void ReaderBody() {
	auto&    cp       = *g_reader_cp;
	bool     in_step  = false;
	uint64_t last_seq = 0;
	for (;;) {
		if (Weave::Stopping()) return;
		const auto     seen = Weave::ReaderWakes();
		Weave::Feed    feed;
		if (!Weave::PeekFeed(feed)) {
			Weave::WaitReader(seen);
			continue;
		}
		Weave::TakeFeed();
		if (last_seq == 0) {
			std::printf("[weave] arranque: el lector ve su primer envio (n %llu, %u palabras)\n",
			            static_cast<unsigned long long>(feed.sequence), feed.dwords);
			std::fflush(stdout);
		}
		// Un hueco (un envio que no llego), un reinicio del procesador o registros distintos vistos por el hilo GPU.
		if (feed.sequence != last_seq + 1 || feed.reset || g_out_of_step.exchange(false, std::memory_order_acq_rel))
			in_step = false;
		last_seq = feed.sequence;
		if (!in_step) in_step = Sync(cp, feed.sequence);
		if (!in_step) continue;
		in_step = ReadSubmission(cp, feed);
		if (!in_step) g_reader.lost_step.fetch_add(1, std::memory_order_relaxed);
	}
}

// ------------------------------------------------------------------------------------------------------------------
// El empalme (2h), hilo GPU.
// ------------------------------------------------------------------------------------------------------------------

// (18/12 d) worker-sin-terminar: por cuartos de la parcela hechos, tiempo desde que el worker la tomo y draws.
struct Unfinished {
	uint64_t quarter[4] = {}, taken_us = 0, draws = 0, count = 0;
};
Unfinished g_unfinished;

// (18/12 d) registros:m_sh_ctx: que campos del estado SH difieren (hilo GPU `gpu` frente al lector `reader`), con el
// registro PM4 de cada SGPR de usuario (SPI_SHADER_USER_DATA_*_n / COMPUTE_USER_DATA_n). Solo el hilo GPU.
std::map<std::string, uint64_t> g_sh_diff;
void NoteShDifference(const HW::Shader& gpu, const HW::Shader& reader) {
	const auto sgprs = [](const char* stage, uint32_t base, const HW::UserSgprInfo& a, const HW::UserSgprInfo& b) {
		if (a == b) return;
		char name[64];
		if (a.count != b.count) {
			std::snprintf(name, sizeof(name), "%s.count(%u/%u)", stage, a.count, b.count);
			g_sh_diff[name]++;
		}
		for (int i = 0; i < HW::UserSgprInfo::SGPRS_MAX; i++) {
			if (a.value[i] != b.value[i]) {
				std::snprintf(name, sizeof(name), "%s[%d](0x%03X)", stage, i, base + static_cast<uint32_t>(i));
				g_sh_diff[name]++;
			} else if (a.type[i] != b.type[i]) {
				std::snprintf(name, sizeof(name), "%s.tipo[%d]", stage, i);
				g_sh_diff[name]++;
			}
		}
	};
	const auto& gv = gpu.GetVs();
	const auto& rv = reader.GetVs();
	if (!(gv.es_regs == rv.es_regs)) g_sh_diff["es_regs"]++;
	if (!(gv.ls_regs == rv.ls_regs)) g_sh_diff["ls_regs"]++;
	if (!(gv.hs_regs == rv.hs_regs)) g_sh_diff["hs_regs"]++;
	if (!(gv.gs_regs == rv.gs_regs)) g_sh_diff["gs_regs"]++;
	if (!(gpu.GetPs().ps_regs == reader.GetPs().ps_regs)) g_sh_diff["ps_regs"]++;
	const auto& gc = gpu.GetCs().cs_regs;
	const auto& rc = reader.GetCs().cs_regs;
	if (!(gc == rc)) g_sh_diff[gc.wave_size != rc.wave_size ? "cs_regs.wave_size" : "cs_regs"]++;
	sgprs("hs_sgpr", Pm4::SPI_SHADER_USER_DATA_HS_0, gv.hs_user_sgpr, rv.hs_user_sgpr);
	sgprs("gs_sgpr", Pm4::SPI_SHADER_USER_DATA_GS_0, gv.gs_user_sgpr, rv.gs_user_sgpr);
	sgprs("ps_sgpr", Pm4::SPI_SHADER_USER_DATA_PS_0, gpu.GetPs().ps_user_sgpr, reader.GetPs().ps_user_sgpr);
	sgprs("cs_sgpr", Pm4::COMPUTE_USER_DATA_0, gpu.GetCs().cs_user_sgpr, reader.GetCs().cs_user_sgpr);
}

// (18/12 g) ZPASS_DONE dentro de las parcelas desconfiadas, por motivo (subida, imagen-registrada, otras): parcelas con
// alguno y cuantos (hilo GPU).
uint64_t g_zrej[3][2] = {};
void NoteRejectedZpass(const Weave::Parcel& parcel, const char* what) {
	if (parcel.commands == nullptr || parcel.guest == nullptr || parcel.first == nullptr || parcel.end == nullptr ||
	    parcel.end <= parcel.first)
		return;
	const uint32_t* data  = parcel.commands->data();
	const auto      begin = static_cast<uint32_t>(parcel.first - parcel.guest);
	const auto      end   = std::min<uint64_t>(static_cast<uint64_t>(parcel.end - parcel.guest), parcel.commands->size());
	uint64_t        n     = 0;
	for (uint32_t q = begin; q < end;) {
		const auto packet = Walk::Classify(data + q, static_cast<uint32_t>(end - q));
		if (packet.dwords == 0) break;
		uint64_t a = 0, as = 0;
		if (packet.kind == Walk::Kind::Flush && Walk::DebtWrite(data + q, packet.dwords, a, as) == Walk::Debt::Zpass) n++;
		q += packet.dwords;
	}
	if (n == 0) return;
	const size_t k = std::strcmp(what, "subida") == 0 ? 0 : std::strcmp(what, "imagen-registrada") == 0 ? 1 : 2;
	g_zrej[k][0]++;
	g_zrej[k][1] += n;
}

void Reject(Weave::Parcel& parcel, const char* what, const char* detail = nullptr) {
	g_stats.distrusted++;
	if (what != nullptr) NoteRejectedZpass(parcel, what); // (18/12 g)
	Count(what, detail);
	Weave::PassParcel(parcel);
}

void MarkAfterSplice() noexcept; // (wolv-weave-d, [weave] balance)

// (18/12 f) El flujo Vulkan con weave por fotograma (la linea [weave] gpu): lo del hilo GPU (t_vk_flow de su hilo) mas
// lo de los workers en las parcelas empalmadas; los cortes de render pass y barreras que el empalme mete de mas, y los
// draws que el hilo GPU grabo dentro de un tramo empalmado (duplicados: deben ser 0).
struct GpuFlow {
	VkFlowCount seen_gpu {};                    // t_vk_flow del hilo GPU en el ultimo informe
	VkFlowCount workers {};                     // de las parcelas empalmadas
	uint64_t    extra_pass = 0, extra_barrier = 0, duplicated = 0, continued = 0, tails = 0, splices = 0;
	uint64_t    draws_at_splice = 0;            // t_vk_flow.draws del hilo GPU al empalmar
};
GpuFlow g_flow;

void CloseSplice() {
	if (g_splice.active) g_flow.duplicated += t_vk_flow.draws - g_flow.draws_at_splice; // (18/12 f)
	if (g_splice.active) MarkAfterSplice(); // (wolv-weave-d: el siguiente draw entero vuelve a ligar todo)
	if (g_splice.active && g_splice.seen != g_splice.expected) {
		g_stats.miscounts++;
		Count("descuadre-de-draws", nullptr);
	}
	g_splice    = {};
	g_in_splice = false;
}

// Los buferes de la parcela: vivos, y la misma busqueda sin crear da hoy el mismo bufer y desplazamiento sin nada que
// subir. Null si todo coincide.
const char* CheckBuffers(BufferCache& cache, const Weave::Result& result, const char*& detail,
                         std::vector<WeaveBufferUse>& unique, std::vector<WeaveBufferUse>& debts) {
	unique.clear();
	debts.clear();
	if (result.buffer_uses != nullptr) unique = result.buffer_uses->list;
	std::sort(unique.begin(), unique.end(), [](const WeaveBufferUse& a, const WeaveBufferUse& b) {
		return std::tie(a.vaddr, a.size, a.streamed, a.lookup_only, a.id, a.debt) <
		       std::tie(b.vaddr, b.size, b.streamed, b.lookup_only, b.id, b.debt);
	});
	unique.erase(std::unique(unique.begin(), unique.end(),
	                         [](const WeaveBufferUse& a, const WeaveBufferUse& b) {
		                         return a.vaddr == b.vaddr && a.size == b.size && a.streamed == b.streamed &&
		                                a.lookup_only == b.lookup_only && a.id == b.id && a.debt == b.debt;
	                         }),
	             unique.end());
	for (const auto& use: unique) {
		// (17/12) la copia al anillo de la losa: sus bytes los comprueba el ReadLog; aqui, que el hilo GPU daria lo mismo.
		if (use.streamed) {
			if (!cache.WeaveStreamStill(use.vaddr, use.size)) return "subida-al-empalmar";
			continue;
		}
		if (cache.GetBufferIfLive(use.id) == nullptr) return "bufer-muerto";
		const bool registered = cache.RegisteredSince(use.vaddr, use.size, result.buffer_epoch);
		if (use.lookup_only) {
			if (registered && cache.RegisteredBuffer(use.vaddr, use.size) != use.id) return "bufer-registrado";
			continue;
		}
		// (18/12 c) Una region modificada no es fallo: el hilo GPU la sincroniza (ObtainBuffer lo haria en el draw); la
		// deuda del worker y la que aparecio despues se pagan igual, si el bufer y su desplazamiento son los mismos.
		BufferCache::WeaveBufferMiss miss     = BufferCache::WeaveBufferMiss::None;
		BufferId                     id {};
		bool                         modified = false;
		const auto found = cache.ObtainBufferNoCreate(use.vaddr, use.size, false, false, use.id, miss, &id, &modified);
		if (miss != BufferCache::WeaveBufferMiss::None) {
			detail = BufferCache::WeaveBufferMissName(miss);
			return "bufer-al-empalmar";
		}
		if (found.first != use.buffer || found.second != use.offset || id != use.id)
			return registered ? "bufer-registrado" : "bufer-cambiado";
		if (use.debt || modified) debts.push_back(use);
	}
	return nullptr;
}

// (18/12 c) Las deudas de subida, en orden, antes de reproducir: lo que ObtainBuffer haria en cada draw (SynchronizeBuffer
// del bufer de la cache). Ningun draw de la parcela escribe buferes (ObtainBufferWritten corta) ni una imagen escrita
// solapa un bufer de la parcela (CheckWrites): sincronizar antes del primer draw deja los mismos bytes que en su draw.
uint64_t g_debts_paid = 0;
std::atomic<uint64_t> g_debts_noted {0}, g_debts_noted_gpu {0};
void PayBufferDebts(BufferCache& cache, const std::vector<WeaveBufferUse>& debts) {
	for (const auto& use: debts) {
		cache.WeavePayBufferDebt(use.id, use.vaddr, use.size);
		g_debts_paid++;
	}
}

// ---- wolv-weave-c (paso 5) solo weave
// Los dispatches del tramo empalmado: lo que el hilo GPU paga al pasar por cada 0x15 (SplicedDispatch), en orden, y la
// linea [weave] dispatches aceptados.
std::vector<WeaveDispatchNote> g_splice_dispatches;
size_t                         g_splice_dispatch_next = 0;
uint64_t g_dispatch_accepted = 0, g_dispatch_ns = 0, g_dispatch_paid = 0, g_dispatch_parcels = 0;
uint64_t g_dispatch_accepted_window = 0; // (wolv-weave-d: los de la ventana de [weave] balance)
// Lo que el worker dio por hecho de cada dispatch y que el hilo GPU podia haber cambiado despues: los borrados de
// metadatos (ConsumeComputeMetaClear mira TextureCache::IsMeta: MetaGeneration) y la imagen sin HUD de la generacion de
// fotogramas (WolverineHudless::Wanted). Null si vale.
const char* CheckDispatches(TextureCache& cache, const Weave::Result& result) {
	if (result.buffer_uses == nullptr || result.buffer_uses->dispatches.empty()) return nullptr;
	const uint64_t meta = cache.MetaGeneration();
	const bool     hudless = WolverineHudless::Wanted();
	for (const auto& d: result.buffer_uses->dispatches) {
		if (d.meta_generation != meta) return "dispatch-metadatos-cambiados";
		if (d.hudless != hudless) return "dispatch-sin-hud";
	}
	return nullptr;
}
// ---- fin (paso 5)

// ---- wolv-weave-c (paso 3) solo weave
// Las escrituras de bufer de la parcela: pagables al principio (Ledger::Check contra las deudas de subida), y lo escrito
// no lo leen los programas por memoria, ni es una imagen de la parcela, ni los comandos del tramo. Null si vale.
uint64_t g_buffer_writes_paid = 0;
const char* CheckBufferWrites(TextureCache& cache, const Weave::Parcel& parcel, const Weave::Result& result,
                              const std::vector<WeaveBufferUse>& debts) {
	if (result.buffer_uses == nullptr || result.buffer_uses->writes.Empty()) return nullptr;
	const auto& writes = result.buffer_uses->writes;
	static std::vector<uint64_t> uploads;
	uploads.clear();
	for (const auto& use: debts) {
		uploads.push_back(use.vaddr);
		uploads.push_back(use.size);
	}
	if (const char* why = writes.Check(uploads); why != nullptr) return why;
	if (result.reads != nullptr) {
		if (result.reads->Full()) return "escritura-solapa-lectura";
		for (const auto& w: writes.Writes())
			if (result.reads->Overlaps(w.written_vaddr, w.written_size)) return "escritura-solapa-lectura";
	}
	if (result.debts != nullptr) {
		for (const auto& e: result.debts->ledger.Entries()) {
			const auto* image = cache.TryGetImage(ImageId {e.index, e.generation});
			if (image == nullptr) return "imagen-ya-no-esta";
			if (writes.WriteOverlaps(image->info.data.address, image->info.data.size)) return "escritura-solapa-imagen";
		}
	}
	if (writes.WriteOverlaps(reinterpret_cast<uint64_t>(parcel.first),
	                         static_cast<uint64_t>(result.splice_end - parcel.first) * sizeof(uint32_t)))
		return "escritura-solapa-comandos";
	return nullptr;
}
// ---- fin (paso 3)

Weave::ReResolve::Stats g_reresolve; // (wolv-weave-d: la linea [weave] imagen-registrada)

// Las imagenes que buscaron sus draws (texturas y objetivos): ninguna registrada encima desde que empezo el worker
// (StillResolved), y al dia (RefreshAtCommit). Null si todo coincide; `images`: cada una una vez.
const char* CheckImages(TextureCache& cache, const Weave::Result& result, std::vector<ImageId>& images) {
	images.clear();
	if (result.debts == nullptr) return nullptr;
	for (const auto& entry: result.debts->ledger.Entries()) {
		if (entry.kind != Weave::Debts::Kind::Texture && entry.kind != Weave::Debts::Kind::Color &&
		    entry.kind != Weave::Debts::Kind::Depth)
			continue;
		const ImageId id {entry.index, entry.generation};
		if (std::find(images.begin(), images.end(), id) == images.end()) images.push_back(id);
	}
	// wolv-weave-d: las que tuvieron altas/bajas encima no tiran la parcela si cada FindImage del worker da hoy la misma
	// imagen (weave-reresolve.h); primero todas las comprobaciones, luego RefreshAtCommit (que cambia cosas) de todas.
	static std::vector<ImageId> failed;
	failed.clear();
	static const bool alias_refresh = [] {
		const char* value = std::getenv("KYTY_ALIAS_REFRESH");
		return value != nullptr && value[0] == '1';
	}();
	for (const auto id: images) {
		const auto serial = TextureCache::WeaveSerial(id);
		// (18/12 f) Por rangos exactos (el registro de altas y bajas), no por paginas de 1 MiB: una imagen que el hilo GPU
		// crea o quita en la misma pagina sin tocar los bytes de esta no cambia lo que FindImage encontraria (SameBacking
		// pide el mismo rango). Con KYTY_ALIAS_REFRESH=1 (mira candidatas de la region) sigue por paginas.
		if (!(alias_refresh ? cache.StillResolved(id, serial, result.image_epoch)
		                    : cache.StillResolvedExact(id, serial, result.image_epoch))) {
			cache.WeaveNoteRegisteredWhy(id, serial, result.image_epoch); // (18/12 g, la linea [weave] imagen-registrada)
			if (alias_refresh) return "imagen-registrada"; // (con alias-refresh, como antes)
			failed.push_back(id);
		}
	}
	// Y las imagenes de las busquedas del worker que no son deuda (una FindImage cuyo resultado no acabo en una textura u
	// objetivo de la parcela): sin esto, una alta encima de ellas no se veia (no estaban en `images`).
	if (!alias_refresh) {
		for (const auto& l: result.debts->lookups) {
			if (l.off_range || std::find(images.begin(), images.end(), l.id) != images.end() ||
			    std::find(failed.begin(), failed.end(), l.id) != failed.end())
				continue;
			if (!cache.StillResolvedExact(l.id, TextureCache::WeaveSerial(l.id), result.image_epoch)) failed.push_back(l.id);
		}
	}
	{
		static std::vector<const WeaveDebtList::Lookup*> scratch;
		const char* why = Weave::ReResolve::Decide(
		    result.debts->lookups, failed, scratch,
		    [&](const WeaveDebtList::Lookup& l) { return cache.WeaveStillFinds(l.desc, l.exact, l.id); },
		    [](const WeaveDebtList::Lookup& l) { return l.off_range; },
		    [](const ImageId& a, const ImageId& b) { return a == b; },
		    [&](const ImageId& id) {
			    const auto& linked = result.debts->linked;
			    return std::find(linked.begin(), linked.end(), id) != linked.end();
		    },
		    g_reresolve);
		if (why != nullptr) return why;
	}
	for (const auto id: images)
		if (!cache.RefreshAtCommit(id, TextureCache::WeaveSerial(id))) return "imagen-modificada";
	return nullptr;
}

// (17/12) Las imagenes escritas por shader en la parcela (transicion con ShaderWrite) contra las demas imagenes y los
// buferes que tomo: ningun solape de direcciones. Null si no hay.
const char* CheckWrites(TextureCache& cache, const Weave::Result& result, const std::vector<WeaveBufferUse>& buffers) {
	if (result.debts == nullptr) return nullptr;
	const auto& entries = result.debts->ledger.Entries();
	const auto  overlap = [](uint64_t a, uint64_t as, uint64_t b, uint64_t bs) {
		return as != 0 && bs != 0 && a < b + bs && b < a + as;
	};
	for (const auto& w: entries) {
		if (w.kind != Weave::Debts::Kind::Transit || (w.access & Weave::Debts::Ledger::AccessShaderWrite) == 0)
			continue;
		const auto* written = cache.TryGetImage(ImageId {w.index, w.generation});
		if (written == nullptr) return "imagen-ya-no-esta";
		const uint64_t a = written->info.data.address, as = written->info.data.size;
		if (as == 0) continue; // (la imagen nula: sin memoria del juego)
		for (const auto& e: entries) {
			if (e.index == w.index && e.generation == w.generation) continue;
			const auto* other = cache.TryGetImage(ImageId {e.index, e.generation});
			if (other == nullptr) return "imagen-ya-no-esta";
			if (overlap(a, as, other->info.data.address, other->info.data.size)) return "escritura-solapada";
		}
		for (const auto& use: buffers)
			if (overlap(a, as, use.vaddr, use.size)) return "escritura-solapa-bufer";
	}
	return nullptr;
}

// (18/12 e) Las deudas en orden del tramo (RELEASE_MEM, ZPASS_DONE, WRITE_DATA): el hilo GPU las paga al recorrer cada
// paquete, DESPUES de que el worker grabara los draws siguientes. Vale solo si lo que escriben no lo toca ningun draw del
// tramo (antes o despues): ningun bufer, imagen, lectura de programa (SRT, listas indirectas), indice, uso retenido o del
// anillo, ni los propios comandos. Si lo toca, la parcela la hace el hilo GPU (como sin weave). Null si no hay solape.
const char* CheckDebtWrites(TextureCache& cache, const Weave::Parcel& parcel, const Weave::Result& result,
                            const std::vector<WeaveBufferUse>& buffers, uint32_t (&found)[4]) {
	found[0] = found[1] = found[2] = found[3] = 0;
	const uint32_t* data  = parcel.commands->data();
	const uint32_t  begin = static_cast<uint32_t>(parcel.first - parcel.guest);
	const uint32_t  end   = static_cast<uint32_t>(result.splice_end - parcel.guest);
	const auto overlap = [](uint64_t a, uint64_t as, uint64_t b, uint64_t bs) {
		return as != 0 && bs != 0 && a < b + bs && b < a + as;
	};
	for (uint32_t q = begin; q < end;) {
		const auto packet = Walk::Classify(data + q, end - q);
		if (packet.dwords == 0) break; // (no pasa: el worker tomo todo el tramo)
		uint64_t a = 0, as = 0;
		const auto debt = packet.kind == Walk::Kind::Flush ? Walk::DebtWrite(data + q, packet.dwords, a, as) : Walk::Debt::None;
		q += packet.dwords;
		if (debt == Walk::Debt::None) continue;
		found[static_cast<size_t>(debt)]++;
		if (as == 0) continue;
		const char* why = nullptr;
		const auto  commands = reinterpret_cast<uint64_t>(parcel.first);
		if (overlap(a, as, commands, static_cast<uint64_t>(result.splice_end - parcel.first) * sizeof(uint32_t)))
			why = "deuda-solapa-comandos";
		for (size_t i = 0; why == nullptr && i < buffers.size(); i++)
			if (overlap(a, as, buffers[i].vaddr, buffers[i].size)) why = "deuda-solapa-bufer";
		if (why == nullptr && result.reads != nullptr && (result.reads->Full() || result.reads->Overlaps(a, as)))
			why = "deuda-solapa-lectura";
		for (size_t i = 0; why == nullptr && i < result.made.size(); i++)
			if (result.made[i].indexed && overlap(a, as, result.made[i].index_base, result.made[i].index_bytes))
				why = "deuda-solapa-indices";
		for (size_t i = 0; why == nullptr && i < result.held_uses.size(); i++)
			if (overlap(a, as, result.held_uses[i].address, result.held_uses[i].size)) why = "deuda-solapa-bufer";
		for (size_t i = 0; why == nullptr && i < result.held_buffers.size(); i++)
			if (overlap(a, as, result.held_buffers[i].begin, result.held_buffers[i].end - result.held_buffers[i].begin))
				why = "deuda-solapa-bufer";
		for (size_t i = 0; why == nullptr && i < result.ring_uses.size(); i++)
			if (overlap(a, as, result.ring_uses[i].address, result.ring_uses[i].size)) why = "deuda-solapa-bufer";
		for (size_t i = 0; why == nullptr && i < result.touched.size(); i++)
			if (overlap(a, as, result.touched[i].address, result.touched[i].size)) why = "deuda-solapa-bufer";
		if (why == nullptr && result.debts != nullptr)
			for (const auto& e: result.debts->ledger.Entries()) {
				const auto* image = cache.TryGetImage(ImageId {e.index, e.generation});
				if (image == nullptr) {
					why = "imagen-ya-no-esta";
					break;
				}
				if (overlap(a, as, image->info.data.address, image->info.data.size)) {
					why = "deuda-solapa-imagen";
					break;
				}
			}
		if (why != nullptr) {
			g_debt_overlap[static_cast<size_t>(debt)]++;
			return why;
		}
	}
	return nullptr;
}

// El hilo GPU en el primer draw de la parcela: espera al worker si va bien, comprueba y empalma, o la suelta.
void OpenBody(CommandProcessor& cp, Weave::Parcel& parcel, const uint32_t* packet) { // (WeaveTurn::Open)
	g_stats.opened++;
	const auto state = parcel.state.load(std::memory_order_acquire);
	if (state == Weave::Parcel::Cut) return Reject(parcel, "sin-worker");
	// (18/12 b) El hilo GPU no espera nunca al worker (antes hasta 4 ms por parcela): si no la tiene terminada al llegar,
	// la hace el mismo como sin el weave ("worker-sin-terminar"). Asi el weave no puede costar mas que sus comprobaciones.
	if (state == Weave::Parcel::Taken) {
		// (18/12 d) cuanto llevaba el worker (dwords de la parcela), desde cuando, y cuantos draws tiene.
		const auto total = static_cast<uint64_t>(parcel.end - parcel.first);
		const auto at    = parcel.progress.load(std::memory_order_relaxed);
		const auto from  = static_cast<uint64_t>(parcel.first - parcel.guest);
		const uint64_t done = at > from ? at - from : 0;
		const uint32_t q    = total == 0 ? 0u : static_cast<uint32_t>(std::min<uint64_t>(3u, done * 4u / total));
		g_unfinished.quarter[q]++;
		const int64_t taken = parcel.taken_ns.load(std::memory_order_relaxed);
		if (taken != 0)
			g_unfinished.taken_us += static_cast<uint64_t>(
			    std::max<int64_t>(0, std::chrono::duration_cast<std::chrono::nanoseconds>(
			                             std::chrono::steady_clock::now().time_since_epoch()).count() - taken) / 1000);
		g_unfinished.draws += parcel.draws;
		g_unfinished.count++;
		return Reject(parcel, "worker-sin-terminar");
	}
	if (state != Weave::Parcel::Done) return Reject(parcel, "worker-tarde");
	auto& result = *parcel.result;
	if (result.spoiled || result.lost || result.chunks == nullptr || result.chunks->failed)
		return Reject(parcel, result.reason != nullptr ? result.reason : "grabacion");
	if (result.made.empty()) return Reject(parcel, "vacia");
	if (parcel.first != packet || parcel.commands == nullptr) return Reject(parcel, "posicion");
	// (wolv-weave-b, recorte: solo [first, splice_end) se empalma; lo de despues lo hace el hilo GPU como siempre.)
	const uint32_t* splice_end = result.splice_end;
	if (splice_end == nullptr || splice_end <= parcel.first || splice_end > parcel.end) return Reject(parcel, "recorte");
	// 1. Los mismos comandos (el juego no reescribio el bufer desde que el lector lo copio).
	const auto offset = static_cast<size_t>(parcel.first - parcel.guest);
	const auto bytes  = static_cast<size_t>(splice_end - parcel.first) * sizeof(uint32_t);
	if (std::memcmp(parcel.commands->data() + offset, packet, bytes) != 0) return Reject(parcel, "comandos-cambiados");
	// 2. Los mismos registros y estado de draw (SameDrawState y los registros).
	if (const char* member = cp.WeaveDrawDifference(*parcel.cp_state); member != nullptr) {
		if (std::strcmp(member, "m_sh_ctx") == 0) NoteShDifference(cp.GetShCtx(), parcel.cp_state->m_sh_ctx);
		g_out_of_step.store(true, std::memory_order_release);
		Weave::WakeReader();
		return Reject(parcel, "registros", member);
	}
	// 3. Lo que leyeron sus programas.
	if (result.reads != nullptr && !WeaveProgramReadsStill(*result.reads)) return Reject(parcel, "programa-cambiado");
	auto&                              renderer = *g_renderer;
	static std::vector<WeaveBufferUse> buffers;
	static std::vector<WeaveBufferUse> debts;
	static std::vector<ImageId>        images;
	// 4. Los buferes.
	const char* detail = nullptr;
	if (const char* why = CheckBuffers(renderer.GetBufferCache(), result, detail, buffers, debts); why != nullptr)
		return Reject(parcel, why, detail);
	// 5. Las imagenes.
	auto& textures = renderer.GetTextureCache();
	if (const char* why = CheckImages(textures, result, images); why != nullptr) return Reject(parcel, why);
	// 5b. (17/12) Una imagen que la parcela escribe (storage) no puede solapar otra imagen ni un bufer de la parcela: el
	// hilo GPU, draw a draw, refrescaria o sincronizaria lo solapado DESPUES de la escritura; pagada al principio, no.
	if (const char* why = CheckWrites(textures, result, buffers); why != nullptr) return Reject(parcel, why);
	// 5c. (18/12 e) Lo que escriben las deudas en orden del tramo no lo toca ningun draw del tramo.
	uint32_t found[4];
	if (const char* why = CheckDebtWrites(textures, parcel, result, buffers, found); why != nullptr)
		return Reject(parcel, why);
	// 5d. wolv-weave-c (paso 3): las escrituras de bufer de la parcela (weave-buffer-writes.h).
	if (const char* why = CheckBufferWrites(textures, parcel, result, debts); why != nullptr) return Reject(parcel, why);
	// 5e. wolv-weave-c (paso 5): lo que los dispatches del worker dieron por hecho sigue igual.
	if (const char* why = CheckDispatches(textures, result); why != nullptr) return Reject(parcel, why);
	// 6. (18/12 c) Las deudas de subida (buferes), en orden, antes de reproducir; luego las de imagen.
	PayBufferDebts(renderer.GetBufferCache(), debts);
	auto& scheduler = renderer.GetCommandScheduler();
	if (result.debts != nullptr && !result.debts->ledger.Empty()) {
		const char* why = nullptr;
		if (!WeavePayImageDebts(textures, scheduler.Current(), *result.debts, why))
			return Reject(parcel, "deuda-imagen", why);
	}
	// 6b. (paso 3) Las escrituras de bufer, en orden de op, antes de reproducir (lo que ObtainBufferWritten haria en
	// cada una tras sincronizar el enlace: su deuda de subida, ya pagada; ninguna solapa una escritura).
	if (result.buffer_uses != nullptr) {
		result.buffer_uses->writes.Pay([&](const Weave::BufferWrites::Write& w) {
			renderer.GetBufferCache().WeavePayBufferWrite(
			    BufferId {static_cast<uint32_t>(w.id), static_cast<uint32_t>(w.id >> 32u)}, w.vaddr, w.written_vaddr,
			    w.written_size);
			g_buffer_writes_paid++;
		});
	}
	// Empalme: lo grabado tras lo que ya hay en el bufer abierto (SpliceSerial se mueve), el tick que usa su losa, y el
	// uso de buferes e imagenes que el worker debe.
	// (18/12 f) El render pass del hilo GPU sigue en la parcela si es el mismo; la cola abierta del worker sigue despues.
	bool extra_pass = false, extra_barrier = false;
	(void)scheduler.SpliceChunks(std::move(result.chunks), result.pass.get(), &extra_pass, &extra_barrier);
	g_flow.splices++;
	g_flow.extra_pass += extra_pass ? 1u : 0u;
	g_flow.extra_barrier += extra_barrier ? 1u : 0u;
	if (const auto* pass = result.pass.get(); pass != nullptr) {
		g_flow.workers.begins += pass->begins;
		g_flow.workers.ends += pass->ends;
		g_flow.workers.barriers += pass->barriers;
		g_flow.workers.guest_barriers += pass->guest_barriers;
		g_flow.workers.draws += pass->draws;
		g_flow.continued += pass->head_deferred && !extra_pass ? 1u : 0u;
		g_flow.tails += pass->tail_open ? 1u : 0u;
	}
	g_flow.draws_at_splice = t_vk_flow.draws;
	result.used_tick = scheduler.CurrentTick();
	auto& buffer_cache = renderer.GetBufferCache();
	for (const auto& use: buffers)
		if (!use.streamed) buffer_cache.WeaveCommitUse(use.id);
	for (const auto id: images)
		textures.TouchSpeculated(id, TextureCache::WeaveSerial(id));
	g_splice = {.base     = parcel.guest,
	            .first    = parcel.first,
	            .end      = splice_end,
	            .expected = static_cast<uint32_t>(result.made.size()),
	            .seen     = 0,
	            .active   = true};
	g_in_splice = true;
	// (paso 5) los dispatches del tramo, para pagarlos en su paquete.
	g_splice_dispatches.clear();
	g_splice_dispatch_next = 0;
	if (result.buffer_uses != nullptr && !result.buffer_uses->dispatches.empty()) {
		g_splice_dispatches = result.buffer_uses->dispatches;
		g_dispatch_parcels++;
		g_dispatch_accepted += g_splice_dispatches.size();
		g_dispatch_accepted_window += g_splice_dispatches.size();
		for (const auto& d: g_splice_dispatches) g_dispatch_ns += d.ns;
	}
	g_stats.accepted++;
	g_stats.draws_accepted += result.made.size();
	for (size_t i = 1; i < 4; i++) g_debt_spliced[i] += found[i];
	if (result.cut_reason != nullptr) {
		g_stats.cut++;
		Count(result.cut_reason, nullptr, g_stats.cut_reasons);
		if (parcel.draws > result.made.size()) g_stats.draws_left += parcel.draws - result.made.size();
	}
	Weave::PassParcel(parcel);
}

// (18/12 b) El coste del weave en el hilo GPU: abrir, comprobar, empalmar o rechazar (la linea [weave] coste).
uint64_t g_gpu_open_ns = 0, g_gpu_opens = 0;

// wolv-weave-d: la linea [weave] balance. Lo que le cuesta al hilo GPU un draw de la cola 0 hecho entero, uno empalmado
// (solo oclusion y CompleteDraw) y el primero entero tras un empalme (SpliceChunks sube CommandSerial: vuelve a ligar
// pipeline y conjuntos); muestras de 1 de cada 4 (el primero tras un empalme, siempre), del manejador del paquete
// (AtPacket abre, AfterPacket cierra; una muestra que no se cierra, un paquete suspendido, se tira). Y las esperas del
// hilo GPU (sin trabajo, bloqueado, SRT) para "ocupado". Solo el hilo GPU.
struct Balance {
	uint64_t full_ns = 0, full_n = 0, full_seen = 0;          // draws enteros (muestra / todos)
	uint64_t spliced_ns = 0, spliced_n = 0, spliced_seen = 0; // draws de un tramo empalmado
	uint64_t after_ns = 0, after_n = 0;                       // el primer draw entero tras un empalme
	uint64_t disp_ns = 0, disp_n = 0, disp_seen = 0;          // dispatches 0x15 enteros de la cola 0
	uint64_t wait_ns[3] {};                                   // sin trabajo, bloqueado, descarga del SRT
	uint64_t splices = 0;
	uint32_t tick = 0;
	uint32_t kind = 0; // la muestra abierta: 0 ninguna, 1 entero, 2 empalmado, 3 primero tras empalme, 4 dispatch
	bool     after_splice = false;
	std::chrono::steady_clock::time_point start {};
};
thread_local Balance t_balance;

[[nodiscard]] constexpr bool BalanceDraw(uint32_t op) noexcept {
	return op == Walk::OpDrawIndex2 || op == Walk::OpDispatchDrawPreamble || op == Walk::OpDrawIndexOffset2 ||
	       op == Walk::OpDrawIndexAuto;
}

void MarkAfterSplice() noexcept {
	t_balance.after_splice = true;
	t_balance.splices++;
}

// La muestra del paquete `packet` (tras abrir o no su parcela: g_in_splice ya dice si es de un tramo empalmado).
void BalanceAt(size_t depth, const uint32_t* base, const uint32_t* packet) noexcept {
	auto& b = t_balance;
	b.kind  = 0; // (una abierta sin cerrar: suspendida, se tira)
	if (depth != 1 || base != g_cur_base) return;
	const uint32_t header = packet[0];
	if ((header >> 30u) != 3u) return;
	const uint32_t op = Walk::Opcode(header);
	if (BalanceDraw(op)) {
		if (g_in_splice) {
			b.spliced_seen++;
			b.kind = (b.tick++ & 3u) == 0 ? 2u : 0u;
		} else {
			b.full_seen++;
			if (b.after_splice) {
				b.after_splice = false;
				b.kind         = 3;
			} else {
				b.kind = (b.tick++ & 3u) == 0 ? 1u : 0u;
			}
		}
	} else if (op == Weave::Cut::OpDispatchDirect && !g_in_splice) {
		b.disp_seen++;
		b.kind = (b.tick++ & 3u) == 0 ? 4u : 0u;
	}
	if (b.kind != 0) b.start = std::chrono::steady_clock::now();
}

void Open(CommandProcessor& cp, Weave::Parcel& parcel, const uint32_t* packet) {
	const auto start = std::chrono::steady_clock::now();
	OpenBody(cp, parcel, packet);
	g_gpu_open_ns += static_cast<uint64_t>(
	    std::chrono::duration_cast<std::chrono::nanoseconds>(std::chrono::steady_clock::now() - start).count());
	g_gpu_opens++;
}

void Report() {
	const auto now     = std::chrono::steady_clock::now();
	const auto elapsed = std::chrono::duration<double>(now - g_stats.last).count();
	if (elapsed < 5.0) return;
	g_stats.last           = now;
	const uint64_t flips   = Weave::TakeGameFlips();
	const uint64_t published = Weave::Published();
	const uint64_t cut     = published - g_stats.published_seen;
	g_stats.published_seen = published;
	// wolv-weave-b: el reparto de motivos (cada uno con su % de las desconfiadas; los 8 primeros y "otros").
	const auto spread = [](std::vector<Reason>& list, uint64_t total) {
		std::sort(list.begin(), list.end(), [](const Reason& a, const Reason& b) { return a.count > b.count; });
		std::string out;
		uint64_t    rest = 0;
		for (size_t i = 0; i < list.size(); i++) {
			const auto& r = list[i];
			if (i >= 8) {
				rest += r.count;
				continue;
			}
			char item[192];
			std::snprintf(item, sizeof(item), "%s%s%s%s %llu (%.0f %%)", i == 0 ? "" : ", ", r.what,
			              r.detail != nullptr ? ":" : "", r.detail != nullptr ? r.detail : "",
			              static_cast<unsigned long long>(r.count),
			              total != 0 ? 100.0 * static_cast<double>(r.count) / static_cast<double>(total) : 0.0);
			out += item;
		}
		if (rest != 0) {
			char item[64];
			std::snprintf(item, sizeof(item), ", otros %llu", static_cast<unsigned long long>(rest));
			out += item;
		}
		return out.empty() ? std::string("-") : out;
	};
	const std::string top      = spread(g_stats.reasons, g_stats.distrusted);
	const std::string cut_top  = spread(g_stats.cut_reasons, g_stats.cut);
	const auto take = [](std::atomic<uint64_t>& counter) { return counter.exchange(0, std::memory_order_relaxed); };
	std::printf("[weave] %.1f s: parcelas cortadas %llu, abiertas %llu, aceptadas %llu, desconfiadas %llu (%.1f %% "
	            "aceptadas); draws aceptados %llu (por fotograma %.1f); motivos de desconfianza: %s; lector: envios %llu, draws vistos %llu, "
	            "en parcelas %llu, tramos cortos %llu, en paso %llu, sin paso %llu/%llu, sin leer %llu; descuadres %llu; esperas cortadas %llu\n",
	            elapsed, static_cast<unsigned long long>(cut), static_cast<unsigned long long>(g_stats.opened),
	            static_cast<unsigned long long>(g_stats.accepted), static_cast<unsigned long long>(g_stats.distrusted),
	            g_stats.opened != 0 ? 100.0 * static_cast<double>(g_stats.accepted) / static_cast<double>(g_stats.opened)
	                                : 0.0,
	            static_cast<unsigned long long>(g_stats.draws_accepted),
	            flips != 0 ? static_cast<double>(g_stats.draws_accepted) / static_cast<double>(flips) : 0.0,
	            top.c_str(), static_cast<unsigned long long>(take(g_reader.submissions)),
	            static_cast<unsigned long long>(take(g_reader.draws)),
	            static_cast<unsigned long long>(take(g_reader.parcel_draws)),
	            static_cast<unsigned long long>(take(g_reader.short_runs)),
	            static_cast<unsigned long long>(take(g_reader.syncs)),
	            static_cast<unsigned long long>(take(g_reader.sync_missed)),
	            static_cast<unsigned long long>(take(g_reader.lost_step)),
	            static_cast<unsigned long long>(take(g_reader.unreadable)),
	            static_cast<unsigned long long>(g_stats.miscounts),
	            static_cast<unsigned long long>(Weave::TakeCutWaits()));
	{
		// wolv-weave-b: por que el lector pierde el paso (si "draws vistos" es 0, esto dice por que no hay parcelas).
		std::string lost;
		const auto add = [&](const char* what, int op, uint64_t n) {
			if (n == 0) return;
			char item[64];
			if (op >= 0) std::snprintf(item, sizeof(item), "%s%s 0x%02X %llu", lost.empty() ? "" : ", ", what, op, static_cast<unsigned long long>(n));
			else std::snprintf(item, sizeof(item), "%s%s %llu", lost.empty() ? "" : ", ", what, static_cast<unsigned long long>(n));
			lost += item;
		};
		for (int op = 0; op < 256; op++) add("paquete", op, g_lost_cut[op].exchange(0, std::memory_order_relaxed));
		for (int op = 0; op < 256; op++) add("registro", op, g_lost_reg[op].exchange(0, std::memory_order_relaxed));
		add("largo-o-sin-hueco", -1, g_lost_long.exchange(0, std::memory_order_relaxed));
		std::printf("[weave] lector pierde el paso en: %s (registros indirectos 0x9F/0x63/0x64 seguidos: %llu; draws "
		            "indirectos 0x24/0x25/0x2C/0x38 seguidos: %llu)\n",
		            lost.empty() ? "-" : lost.c_str(),
		            static_cast<unsigned long long>(g_reader.indirect_followed.exchange(0, std::memory_order_relaxed)),
		            static_cast<unsigned long long>(g_reader.indirect_draws.exchange(0, std::memory_order_relaxed)));
		// (18/12 d) Que registros SH difieren al abrir (registros:m_sh_ctx), los 5 mas frecuentes, con el registro PM4.
		std::vector<std::pair<uint64_t, std::string>> sh;
		for (auto& [name, n]: g_sh_diff) sh.emplace_back(n, name);
		g_sh_diff.clear();
		std::sort(sh.rbegin(), sh.rend());
		std::string sh_list;
		for (size_t i = 0; i < sh.size() && i < 5; i++)
			sh_list += (i == 0 ? "" : ", ") + sh[i].second + " " + std::to_string(sh[i].first);
		std::printf("[weave] registros:m_sh_ctx que difieren (hilo GPU frente al lector): %s\n",
		            sh_list.empty() ? "-" : sh_list.c_str());
		const auto& u = g_unfinished;
		std::printf("[weave] worker-sin-terminar %llu: hecho <25 %% %llu, 25-50 %% %llu, 50-75 %% %llu, >=75 %% %llu; "
		            "tomada por el worker hace %.0f us de media; %.1f draws por parcela\n",
		            static_cast<unsigned long long>(u.count), static_cast<unsigned long long>(u.quarter[0]),
		            static_cast<unsigned long long>(u.quarter[1]), static_cast<unsigned long long>(u.quarter[2]),
		            static_cast<unsigned long long>(u.quarter[3]),
		            u.count != 0 ? static_cast<double>(u.taken_us) / static_cast<double>(u.count) : 0.0,
		            u.count != 0 ? static_cast<double>(u.draws) / static_cast<double>(u.count) : 0.0);
		g_unfinished = {};
	}
	{
		// wolv-weave-b (17/12): donde falla la primera vuelta del worker, las texturas de escritura, las subidas y los
		// tramos cortos.
		uint64_t fail[4] = {};
		Weave::DrawBodies::TakeFailDraws(fail);
		std::printf("[weave] fallo en el draw (primera vuelta del worker): 0 %llu, 1-3 %llu, 4-15 %llu, 16+ %llu\n",
		            static_cast<unsigned long long>(fail[0]), static_cast<unsigned long long>(fail[1]),
		            static_cast<unsigned long long>(fail[2]), static_cast<unsigned long long>(fail[3]));
		std::printf("[weave] escritura: %s\n", g_renderer->GetTextureCache().WeaveTakeStorageStats().c_str());
		std::printf("[weave] subida: %s\n", BufferCache::WeaveTakeUploadStats().c_str());
		{
			// (18/12 g) La region modificada cuya busqueda como deuda fallo (de ahi a la losa o a "subida"), por que.
			std::string list;
			for (uint32_t m = 0; m < 16; m++)
				if (const uint64_t n = g_second_miss[m].exchange(0, std::memory_order_relaxed); n != 0) {
					char item[64];
					std::snprintf(item, sizeof(item), "%s%s %llu", list.empty() ? "" : ", ",
					              m <= static_cast<uint32_t>(BufferCache::WeaveBufferMiss::Shared)
					                  ? BufferCache::WeaveBufferMissName(static_cast<BufferCache::WeaveBufferMiss>(m))
					                  : "?",
					              static_cast<unsigned long long>(n));
					list += item;
				}
			std::printf("[weave] subida: busqueda como deuda fallida: %s; GPU-modificada %llu, solo CPU %llu; tamano <=16 KiB "
			            "%llu, <=256 KiB %llu, mas %llu\n",
			            list.empty() ? "-" : list.c_str(),
			            static_cast<unsigned long long>(g_second_gpu[1].exchange(0, std::memory_order_relaxed)),
			            static_cast<unsigned long long>(g_second_gpu[0].exchange(0, std::memory_order_relaxed)),
			            static_cast<unsigned long long>(g_second_size[0].exchange(0, std::memory_order_relaxed)),
			            static_cast<unsigned long long>(g_second_size[1].exchange(0, std::memory_order_relaxed)),
			            static_cast<unsigned long long>(g_second_size[2].exchange(0, std::memory_order_relaxed)));
			std::printf("[weave] imagen-registrada: %s; re-busqueda (wolv-weave-d): parcelas salvadas %llu, sin busqueda "
			            "apuntada %llu, otra imagen %llu, otro rango cambiado %llu, busquedas repetidas %llu\n",
			            TextureCache::WeaveRegisteredReport().c_str(),
			            static_cast<unsigned long long>(g_reresolve.parcels_rescued),
			            static_cast<unsigned long long>(g_reresolve.not_covered),
			            static_cast<unsigned long long>(g_reresolve.other_image),
			            static_cast<unsigned long long>(g_reresolve.off_range_fail),
			            static_cast<unsigned long long>(g_reresolve.lookups_redone));
			g_reresolve = {};
			std::printf("[weave] ZPASS en desconfiadas: subida %llu (en %llu parcelas), imagen-registrada %llu (en %llu), "
			            "otras %llu (en %llu)\n",
			            static_cast<unsigned long long>(g_zrej[0][1]), static_cast<unsigned long long>(g_zrej[0][0]),
			            static_cast<unsigned long long>(g_zrej[1][1]), static_cast<unsigned long long>(g_zrej[1][0]),
			            static_cast<unsigned long long>(g_zrej[2][1]), static_cast<unsigned long long>(g_zrej[2][0]));
			for (auto& z: g_zrej) z[0] = z[1] = 0;
		}
		// (18/12 c) La subida como deuda: apuntadas por los workers (de ellas GPU-modificadas) y pagadas al empalmar.
		std::printf("[weave] subida como deuda: apuntadas %llu (GPU-modificadas %llu), pagadas por el hilo GPU %llu\n",
		            static_cast<unsigned long long>(g_debts_noted.exchange(0, std::memory_order_relaxed)),
		            static_cast<unsigned long long>(g_debts_noted_gpu.exchange(0, std::memory_order_relaxed)),
		            static_cast<unsigned long long>(std::exchange(g_debts_paid, 0)));
		// wolv-weave-c (paso 5): dispatches de la cola grafica hechos por los workers y aceptados.
		{
			const double f = flips != 0 ? static_cast<double>(flips) : 1.0;
			std::printf("[weave] dispatches aceptados: %.1f/f (%llu en %llu parcelas, pagados en su paquete %llu), ms ahorrados "
			            "al hilo GPU %.3f ms/f (lo que tardaron los workers en traducirlos)%s\n",
			            static_cast<double>(g_dispatch_accepted) / f, static_cast<unsigned long long>(g_dispatch_accepted),
			            static_cast<unsigned long long>(g_dispatch_parcels), static_cast<unsigned long long>(g_dispatch_paid),
			            static_cast<double>(g_dispatch_ns) / 1e6 / f, DispatchesOn() ? "" : " [apagado: KYTY_WEAVE_DISPATCH=0, KYTY_DISPATCH_RUNS=1 o sin barreras de dispatch]");
			g_dispatch_accepted = g_dispatch_ns = g_dispatch_paid = g_dispatch_parcels = 0;
		}
		// wolv-weave-c (paso 3): escrituras de bufer de los workers pagadas en orden al empalmar.
		std::printf("[weave] escrituras de bufer: pagadas por el hilo GPU %llu\n",
		            static_cast<unsigned long long>(std::exchange(g_buffer_writes_paid, 0)));
		std::vector<std::pair<uint64_t, uint32_t>> cuts;
		for (uint32_t op = 0; op < g_short_cut.size(); op++)
			if (const uint64_t n = g_short_cut[op].exchange(0, std::memory_order_relaxed); n != 0) cuts.emplace_back(n, op);
		std::sort(cuts.rbegin(), cuts.rend());
		std::string list;
		for (size_t i = 0; i < cuts.size() && i < 8; i++) {
			char item[48];
			if (cuts[i].second == 256) std::snprintf(item, sizeof(item), "%stipo0/relleno %llu", i ? ", " : "", static_cast<unsigned long long>(cuts[i].first));
			else if (cuts[i].second == 257) std::snprintf(item, sizeof(item), "%sfin %llu", i ? ", " : "", static_cast<unsigned long long>(cuts[i].first));
			else std::snprintf(item, sizeof(item), "%s0x%02X %llu", i ? ", " : "", cuts[i].second, static_cast<unsigned long long>(cuts[i].first));
			list += item;
		}
		// (18/12) los NOP que cierran, por codigo propio (R): 0x14 ACQUIRE_MEM, 0x18 RELEASE_MEM, 0x17 flip, 0x09 ...
		std::string nops;
		for (uint32_t r = 0; r < g_short_nop_r.size(); r++)
			if (const uint64_t n = g_short_nop_r[r].exchange(0, std::memory_order_relaxed); n != 0) {
				char item[32];
				std::snprintf(item, sizeof(item), "%sR0x%02X %llu", nops.empty() ? "" : ", ", r, static_cast<unsigned long long>(n));
				nops += item;
			}
		std::string events;
		for (uint32_t t = 0; t < g_short_event.size(); t++)
			if (const uint64_t n = g_short_event[t].exchange(0, std::memory_order_relaxed); n != 0) {
				char item[32];
				std::snprintf(item, sizeof(item), "%s0x%02X %llu", events.empty() ? "" : ", ", t, static_cast<unsigned long long>(n));
				events += item;
			}
		std::printf("[weave] tramos cortos: EVENT_WRITE por tipo: %s\n", events.empty() ? "-" : events.c_str());
		std::printf("[weave] tramos cortos: draws %llu; cerrados por: %s; NOP por codigo: %s\n",
		            static_cast<unsigned long long>(g_short_draws.exchange(0, std::memory_order_relaxed)),
		            list.empty() ? "-" : list.c_str(), nops.empty() ? "-" : nops.c_str());
	}
	{
		// (18/12 e) Deuda en orden: dentro de parcelas (lector), pagadas en tramos empalmados y rechazos por solape (hilo
		// GPU), y por que siguen cortando las demas.
		std::string read, spliced, cuts;
		for (size_t i = 1; i < 4; i++) {
			char item[96];
			std::snprintf(item, sizeof(item), "%s%s %llu", i == 1 ? "" : ", ", DebtNames[i],
			              static_cast<unsigned long long>(g_debt_read[i].exchange(0, std::memory_order_relaxed)));
			read += item;
			std::snprintf(item, sizeof(item), "%s%s %llu (solape %llu)", i == 1 ? "" : ", ", DebtNames[i],
			              static_cast<unsigned long long>(g_debt_spliced[i]), static_cast<unsigned long long>(g_debt_overlap[i]));
			spliced += item;
			g_debt_spliced[i] = g_debt_overlap[i] = 0;
		}
		for (size_t i = 0; i <= DebtCutCount; i++)
			if (const uint64_t n = g_debt_cut[i].exchange(0, std::memory_order_relaxed); n != 0) {
				char item[64];
				std::snprintf(item, sizeof(item), "%s%s %llu", cuts.empty() ? "" : ", ", i < DebtCutCount ? DebtCutNames[i] : "otro",
				              static_cast<unsigned long long>(n));
				cuts += item;
			}
		std::printf("[weave] deuda en orden: como deuda dentro de parcelas %s; pagadas en tramos empalmados %s; siguen "
		            "cortando: %s\n",
		            read.c_str(), spliced.c_str(), cuts.empty() ? "-" : cuts.c_str());
	}
	{
		// (18/12 f) El flujo Vulkan por fotograma: con weave (hilo GPU + workers empalmados) y lo que sobra frente a sin
		// weave (cortes de render pass y barreras que mete el empalme; draws grabados dos veces).
		const double f  = flips != 0 ? static_cast<double>(flips) : 1.0;
		const auto&  now_gpu = t_vk_flow;
		const auto   d = [&](uint64_t VkFlowCount::*m) { return static_cast<double>(now_gpu.*m - g_flow.seen_gpu.*m); };
		const double passes   = d(&VkFlowCount::begins) + static_cast<double>(g_flow.workers.begins);
		const double barriers = d(&VkFlowCount::barriers) + static_cast<double>(g_flow.workers.barriers);
		const double guest    = d(&VkFlowCount::guest_barriers) + static_cast<double>(g_flow.workers.guest_barriers);
		const double draws    = d(&VkFlowCount::draws) + static_cast<double>(g_flow.workers.draws);
		std::printf("[weave] gpu: render passes extra %.2f, barreras extra %.2f, draws duplicados %.2f por fotograma "
		            "(%llu en %llu empalmes; pase continuado %llu, cola abierta %llu); flujo con weave por fotograma: render "
		            "passes %.1f (workers %.1f), barreras %.1f + del juego %.1f (workers %.1f + %.1f), draws %.1f (workers "
		            "%.1f), executeCommands 0 (se reproduce en el mismo bufer)\n",
		            static_cast<double>(g_flow.extra_pass) / f, static_cast<double>(g_flow.extra_barrier) / f,
		            static_cast<double>(g_flow.duplicated) / f,
		            static_cast<unsigned long long>(g_flow.extra_pass + g_flow.extra_barrier + g_flow.duplicated),
		            static_cast<unsigned long long>(g_flow.splices), static_cast<unsigned long long>(g_flow.continued),
		            static_cast<unsigned long long>(g_flow.tails), passes / f,
		            static_cast<double>(g_flow.workers.begins) / f, barriers / f, guest / f,
		            static_cast<double>(g_flow.workers.barriers) / f, static_cast<double>(g_flow.workers.guest_barriers) / f,
		            draws / f, static_cast<double>(g_flow.workers.draws) / f);
		const auto draws_at_splice = g_flow.draws_at_splice;
		g_flow                 = {};
		g_flow.seen_gpu        = now_gpu;
		g_flow.draws_at_splice = draws_at_splice;
	}
	// (18/12 f) Con que imagenes sale "imagen-no-creada" (busquedas de los workers).
	std::printf("[weave] imagen-no-creada por uso: %s\n", TextureCache::WeaveAbsentReport().c_str());
	// wolv-weave-b: las aceptadas recortadas (se empalma hasta el draw rechazado) y por que.
	std::printf("[weave] recortadas %llu de %llu aceptadas (draws dejados al hilo GPU %llu); motivos del recorte: %s\n",
	            static_cast<unsigned long long>(g_stats.cut), static_cast<unsigned long long>(g_stats.accepted),
	            static_cast<unsigned long long>(g_stats.draws_left), cut_top.c_str());
	{
		// (18/12 b) Lo que cuesta el weave por fotograma del juego: hilo GPU (abrir/comprobar/empalmar/rechazar las
		// parcelas, y lo que espera en el walk_mutex de un programa que tiene un worker) y workers (suma de todos).
		const double frames  = flips != 0 ? static_cast<double>(flips) : 1.0;
		const uint64_t waits = WeaveProgram::g_gpu_walk_waits.exchange(0, std::memory_order_relaxed);
		const uint64_t wait_ns = WeaveProgram::g_gpu_walk_wait_ns.exchange(0, std::memory_order_relaxed);
		const uint64_t worker_ns = Weave::TakeWorkerNs();
		std::printf("[weave] coste por fotograma: hilo GPU %.3f ms en %llu parcelas (abrir/comprobar/empalmar/rechazar) + "
		            "%.3f ms esperando walk_mutex (%llu veces); workers %.3f ms (suma)\n",
		            static_cast<double>(g_gpu_open_ns) / 1e6 / frames, static_cast<unsigned long long>(g_gpu_opens),
		            static_cast<double>(wait_ns) / 1e6 / frames, static_cast<unsigned long long>(waits),
		            static_cast<double>(worker_ns) / 1e6 / frames);
		// wolv-weave-d: el balance del hilo GPU (BalanceText: weave-balance.h, el mismo texto que la simulacion).
		uint64_t holds = 0, hold_waits = 0, hold_ns = 0;
		Weave::TakeHoldStats(holds, hold_waits, hold_ns);
		auto& b = t_balance;
		Weave::Balance::Input in;
		in.elapsed_ns   = static_cast<uint64_t>(elapsed * 1e9);
		in.frames       = flips;
		in.wait_ns[0]   = b.wait_ns[0];
		in.wait_ns[1]   = b.wait_ns[1];
		in.wait_ns[2]   = b.wait_ns[2];
		in.full_ns      = b.full_ns;
		in.full_n       = b.full_n;
		in.full_seen    = b.full_seen;
		in.spliced_ns   = b.spliced_ns;
		in.spliced_n    = b.spliced_n;
		in.spliced_seen = b.spliced_seen;
		in.after_ns     = b.after_ns;
		in.after_n      = b.after_n;
		in.splices      = b.splices;
		in.accepted     = g_stats.draws_accepted;
		in.disp_ns      = b.disp_ns;
		in.disp_n       = b.disp_n;
		in.disp_seen    = b.disp_seen;
		in.disp_accepted = g_dispatch_accepted_window;
		in.open_ns      = g_gpu_open_ns;
		in.walk_ns      = wait_ns;
		in.hold_ns      = hold_ns;
		in.holds        = holds;
		in.hold_waits   = hold_waits;
		in.srt_early    = BufferCache::SrtEarlyEnabled();
		in.multi_replay = RenderStats::MultiDrawReplayActive();
		in.dispatches_on = DispatchesOn();
		std::printf("%s\n", Weave::Balance::Text(in).c_str());
		{
			// wolv-weave-d: por que el worker llega tarde (worker-sin-terminar): cuanto tarda en tomar la parcela, cuanto
			// le cuesta cada draw (frente a los us de un draw entero del hilo GPU de la linea de arriba) y cuanto espera
			// fuera de un draw a que acabe un Hold del hilo GPU.
			uint64_t take_ns = 0, takes = 0, wdraws = 0, scope_ns = 0, scope_waits = 0;
			Weave::TakeWorkerStats(take_ns, takes, wdraws, scope_ns, scope_waits);
			std::printf("[weave] workers: tomar la parcela tras publicarla %.1f us de media (%llu tomas); %.2f us por draw "
			            "hecho (%llu draws hechos, %.1f/f; el hilo GPU %.2f us por draw entero); esperando Holds fuera de un "
			            "draw %.3f ms/f (%llu veces)\n",
			            takes != 0 ? static_cast<double>(take_ns) / 1000.0 / static_cast<double>(takes) : 0.0,
			            static_cast<unsigned long long>(takes),
			            wdraws != 0 ? static_cast<double>(worker_ns) / 1000.0 / static_cast<double>(wdraws) : 0.0,
			            static_cast<unsigned long long>(wdraws), static_cast<double>(wdraws) / frames,
			            b.full_n != 0 ? static_cast<double>(b.full_ns) / 1000.0 / static_cast<double>(b.full_n) : 0.0,
			            static_cast<double>(scope_ns) / 1e6 / frames, static_cast<unsigned long long>(scope_waits));
		}
		const bool after_splice = b.after_splice;
		b = Balance {};
		b.after_splice = after_splice;
		g_dispatch_accepted_window = 0;
		g_gpu_open_ns = 0;
		g_gpu_opens   = 0;
	}
	// wolv-weave-c: censo de los dispatches (que fraccion necesita SRT de GPU, rt, coste en ms del hilo GPU).
	Weave::DispatchCensus::Report(static_cast<double>(flips));
	std::printf("[fps-juego] %.1f (flips del juego en %.1f s)\n", static_cast<double>(flips) / elapsed, elapsed);
	std::fflush(stdout);
	g_stats.opened = g_stats.accepted = g_stats.distrusted = g_stats.late = 0;
	g_stats.draws_accepted = g_stats.miscounts = 0;
	g_stats.cut = g_stats.draws_left = 0;
	g_stats.reasons.clear();
	g_stats.cut_reasons.clear();
}

void StartWeave(RenderContext& renderer) {
	if (GuestGpu::AsyncThreadConfigured()) {
		std::printf("Weave: off: the compute queues run on their own thread (KYTY_SYNC_TOGGLE_MODE=async): the splice "
		            "needs the GPU thread alone.\n");
		std::fflush(stdout);
		return;
	}
	g_renderer  = &renderer;
	g_reader_cp = std::make_unique<CommandProcessor>(renderer, 0);
	g_reader_cp->Reset();
	Weave::DrawBodies::Prepare(renderer, 0);
	Weave::Bodies bodies;
	Weave::DrawBodies::Fill(bodies);
	bodies.read = &ReaderBody;
	if (!Weave::Start(bodies)) {
		Weave::DrawBodies::Destroy();
		g_reader_cp.reset();
		return;
	}
	g_started = true;
}

} // namespace

void BeginBufferUses(WeaveBufferUses* uses) noexcept {
	t_buffer_uses = uses;
}

bool WorkerRegisterIndirect(CommandProcessor& cp, const uint32_t* p, uint32_t dwords) {
	if (!Weave::OffGpuThread()) return false;
	return ApplyRegisterIndirect(cp, p, dwords, /*worker=*/true);
}

const char* WorkerFlush(CommandProcessor& cp, const uint32_t* p) {
	if (!Weave::OffGpuThread()) return "evento";
	// (18/12 e) Deuda en orden: ZPASS_DONE y WRITE_DATA no graban nada (todo es CPU, lo hace el hilo GPU al recorrer el
	// paquete); RELEASE_MEM graba aqui su barrera (si la lleva) y el resto lo hace el hilo GPU en su sitio.
	const auto debt = Weave::Walk::DebtOf(p, Weave::Walk::Length(p[0]));
	if (debt == Weave::Walk::Debt::Zpass || debt == Weave::Walk::Debt::WriteData) return nullptr;
	if (debt == Weave::Walk::Debt::ReleaseMem) {
		// (KYTY_LABELS_AT_COMPLETION: la etiqueta va con el tick del envio abierto, que ya lleva los draws siguientes del
		// tramo: se corta.)
		if (SyncToggle::PeriodSeconds() != 0) return "evento-toggle";
		if (GuestGpu::LabelsAtCompletion()) return "release-etiqueta-al-terminar";
		if (!Weave::Walk::ReleaseMemBarrier(p) || SyncToggle::NoGuestBarriers()) return nullptr;
	}
	// Lo que en el hilo GPU cambiaria la barrera (EmitPartialFlushBarrier): KYTY_PRECISE_FLUSHES / ventanas de
	// SyncToggle (la barrera por etapa), las capas skip/sink (el weave las apaga) y el DrawPipe (apagado con el weave).
	static const bool precise_env = [] {
		const char* value = std::getenv("KYTY_PRECISE_FLUSHES");
		return value != nullptr && value[0] == '1';
	}();
	if (SyncToggle::PeriodSeconds() != 0) return "evento-toggle";
	if (BarrierSkip::Enabled() || BarrierSinkEnabled()) return "evento-capa";
	const uint32_t op = Weave::Walk::Opcode(p[0]);
	// (18/12 c) ACQUIRE_MEM (NOP R 0x14 o 0x58): CpOpAcquireMem graba EmitGlobalBarrier salvo con DispatchSync (entonces
	// nada; aqui se sigue cortando).
	if (debt == Weave::Walk::Debt::ReleaseMem) { // (EmitGuestBarrier -> EmitGlobalBarrier)
		{ cp.WeaveFlushBarrier(); NoteWorkerBarrier(); }
		return nullptr;
	}
	if (op == Weave::Walk::OpNop || op == Weave::Walk::OpAcquireMem) {
		if (p[0] != Weave::Walk::AcquireNopHeader && p[0] != Weave::Walk::AcquireMemHeader) return "evento";
		// (18/12 f) Con DispatchSync, CpOpAcquireMem no graba nada (los dispatches llevan su barrera, y un DISPATCH corta
		// la parcela): el worker tampoco. Antes cortaba aqui: 182 de 185 aceptadas recortadas en el ACQUIRE, y por eso
		// ninguna deuda en orden (RELEASE_MEM, ZPASS, WRITE_DATA, que van despues) llegaba a un tramo empalmado.
		if (DispatchSyncEnabled()) return nullptr;
		{ cp.WeaveFlushBarrier(); NoteWorkerBarrier(); }
		return nullptr;
	}
	if (op != Weave::Walk::OpEventWrite || !Weave::Walk::BarrierEvent(p[1])) return "evento";
	const uint32_t type = p[1] & 0x3fu;
	// (18/12 c) Eventos de cache (0x16, 0x31, 0x2A, 0x2C, 0x2E): TriggerEvent -> EmitGuestBarrier: nada con
	// KYTY_NO_GUEST_BARRIERS=1 (fijo: la ventana de SyncToggle ya corta arriba), si no EmitGlobalBarrier.
	if (Weave::Walk::GuestCacheEvent(type)) {
		if (!SyncToggle::NoGuestBarriers()) { cp.WeaveFlushBarrier(); NoteWorkerBarrier(); }
		return nullptr;
	}
	if (precise_env) return "evento-toggle";
	// La de EmitGlobalBarrier sin el mutex del renderizador (un worker no lo coge: abrazo con Hold) y en su Recorder.
	{ cp.WeaveFlushBarrier(); NoteWorkerBarrier(); }
	return nullptr;
}

void NoteDebt(bool gpu) noexcept {
	g_debts_noted.fetch_add(1, std::memory_order_relaxed);
	if (gpu) g_debts_noted_gpu.fetch_add(1, std::memory_order_relaxed);
}

// (18/12 g) La segunda busqueda (como deuda) que tambien falla: por motivo, GPU-modificada o no, y tamano.
void NoteSecondMiss(uint32_t miss, bool gpu, uint64_t size) noexcept {
	g_second_miss[std::min<uint32_t>(miss, 15)].fetch_add(1, std::memory_order_relaxed);
	g_second_gpu[gpu ? 1 : 0].fetch_add(1, std::memory_order_relaxed);
	g_second_size[size <= (16u << 10u) ? 0 : size <= (256u << 10u) ? 1 : 2].fetch_add(1, std::memory_order_relaxed);
}

void NoteBufferUse(const WeaveBufferUse& use) {
	if (t_buffer_uses == nullptr) Weave::Refuse("bufer-sin-lista");
	t_buffer_uses->list.push_back(use);
	t_buffer_uses->writes.NoteRead(use.vaddr, use.size); // (paso 3)
}

// ---- wolv-weave-c (paso 3) solo weave
void NoteBufferWrite(uint64_t id, uint64_t vaddr, uint64_t size, uint64_t written_vaddr, uint64_t written_size) {
	if (t_buffer_uses == nullptr) Weave::Refuse("bufer-sin-lista");
	t_buffer_uses->writes.NoteWrite(id, vaddr, size, written_vaddr, written_size);
}
void NoteNextOp() noexcept {
	if (t_buffer_uses != nullptr) t_buffer_uses->writes.NextOp();
}
void NoteWorkerBarrier() noexcept {
	if (t_buffer_uses != nullptr) t_buffer_uses->writes.Barrier();
}
// ---- wolv-weave-c (paso 5) solo weave
void NoteDispatch(WeaveDispatchNote note) {
	if (t_buffer_uses == nullptr) Weave::Refuse("dispatch-sin-lista");
	note.op = t_buffer_uses->writes.Op();
	t_buffer_uses->dispatches.push_back(note);
}
uint32_t CurrentOp() noexcept {
	return t_buffer_uses != nullptr ? t_buffer_uses->writes.Op() : 0u;
}
bool DispatchesOn() noexcept {
	static const bool on = [] {
		const char* value = std::getenv("KYTY_WEAVE_DISPATCH");
		const bool  asked = value == nullptr || value[0] != '0';
		return asked && !DispatchRunsEnabled() && DispatchSyncEnabled() && !SyncToggle::SkipDispatchBarrier();
	}();
	return on;
}
// ---- fin (paso 5)
// ---- fin (paso 3)

uint64_t Feed(std::span<const uint32_t> commands, std::shared_ptr<const std::vector<uint32_t>> owned, bool constant,
              bool reset) {
	const uint64_t sequence = ++g_feed_seq;
	Weave::Feed    feed;
	feed.sequence = sequence;
	feed.commands = commands.data();
	feed.dwords   = static_cast<uint32_t>(commands.size());
	feed.constant = constant;
	feed.reset    = reset;
	feed.owned    = std::move(owned);
	(void)Weave::PushFeed(feed); // (lleno o sin arrancar: el lector ve el hueco y se pone en paso)
	return sequence;
}

void AtSubmission(RenderContext& renderer, CommandProcessor& cp, uint64_t sequence, const uint32_t* commands) {
	if (!g_tried) {
		g_tried = true;
		std::printf("[weave] arranque: primer envio de la cola 0 en el hilo GPU (n %llu)\n",
		            static_cast<unsigned long long>(sequence));
		std::fflush(stdout);
		StartWeave(renderer);
	}
	Report();
	if (!g_started) return;
	if (g_splice.active) CloseSplice();
	g_cur_seq  = sequence;
	g_cur_base = commands;
	const auto want = g_post_want.load(std::memory_order_seq_cst);
	if (want == sequence) {
		auto state = std::make_shared<CommandProcessorState>();
		cp.SaveStateTo(*state);
		std::lock_guard lock(g_post_mutex);
		g_post_seq   = sequence;
		g_post_state = std::move(state);
	}
	g_post_done.store(sequence, std::memory_order_seq_cst);
	Weave::WakeReader(); // (un lector que lo pidio tras leer `want` espera este paso)
}

namespace {
void AtPacketBody(CommandProcessor& cp, const uint32_t* base, size_t depth, const uint32_t* packet);
} // namespace

void AtPacket(CommandProcessor& cp, const uint32_t* base, size_t depth, const uint32_t* packet) {
	if (!g_started) return;
	AtPacketBody(cp, base, depth, packet);
	BalanceAt(depth, base, packet); // (wolv-weave-d)
}

void AfterPacket() noexcept {
	auto& b = t_balance;
	if (b.kind == 0) return;
	const auto ns = static_cast<uint64_t>(
	    std::chrono::duration_cast<std::chrono::nanoseconds>(std::chrono::steady_clock::now() - b.start).count());
	switch (b.kind) {
		case 1: b.full_ns += ns, b.full_n++; break;
		case 2: b.spliced_ns += ns, b.spliced_n++; break;
		case 3: b.after_ns += ns, b.after_n++; break;
		default: b.disp_ns += ns, b.disp_n++; break;
	}
	b.kind = 0;
}

void NoteGpuWait(uint32_t kind, uint64_t ns) noexcept {
	if (kind < 3) t_balance.wait_ns[kind] += ns;
}

namespace {
void AtPacketBody(CommandProcessor& cp, const uint32_t* base, size_t depth, const uint32_t* packet) {
	switch (g_splice.Where(base, depth, packet)) {
		case Weave::Cut::Spliced::At::Inside: g_in_splice = true; return;
		case Weave::Cut::Spliced::At::Other: g_in_splice = false; return; // (no cierra: otro bufer)
		case Weave::Cut::Spliced::At::Left: CloseSplice(); break;
		case Weave::Cut::Spliced::At::None: break;
	}
	g_in_splice = false;
	if (depth != 1 || base != g_cur_base) return;
	struct Ops {
		CommandProcessor& cp;
		const uint32_t*   packet;
		[[nodiscard]] static uint64_t        Published() noexcept { return Weave::Published(); }
		[[nodiscard]] static uint64_t        Sequence(uint64_t serial) noexcept { return Weave::ParcelAt(serial).sequence; }
		[[nodiscard]] static const uint32_t* Guest(uint64_t serial) noexcept { return Weave::ParcelAt(serial).guest; }
		[[nodiscard]] static const uint32_t* First(uint64_t serial) noexcept { return Weave::ParcelAt(serial).first; }
		void Open(uint64_t serial) { WeaveTurn::Open(cp, Weave::ParcelAt(serial), packet); }
		static void Late(uint64_t serial) {
			// (Un envio anterior, o el hilo GPU ya paso su primer draw: el lector llego tarde.)
			g_stats.late++;
			Reject(Weave::ParcelAt(serial), "tarde");
		}
	} ops {cp, packet};
	Weave::Cut::Match(g_next_serial, g_cur_seq, base, packet, ops);
}
} // namespace

bool SplicedDraw() noexcept {
	if (Weave::OffGpuThread() || !g_in_splice) return false;
	g_splice.seen++;
	return true;
}

bool SplicedFlush() noexcept {
	return !Weave::OffGpuThread() && g_in_splice;
}

// ---- wolv-weave-c (paso 5) solo weave
// Lo que DispatchDirect/DispatchDirectRecord hacen en el hilo GPU y el worker no: NoteComputeLanes (GetComputeProgram),
// NoteGoodPair (con DrawPrep), la caja negra y PickShader, en el mismo orden de paquetes.
bool SplicedDispatch() {
	if (Weave::OffGpuThread() || !g_in_splice) return false;
	g_splice.seen++;
	if (g_splice_dispatch_next >= g_splice_dispatches.size()) {
		// (no pasa: el worker apunto un dispatch por cada 0x15 hecho; si faltara, el descuadre sale en la linea)
		g_stats.miscounts++;
		Count("descuadre-de-dispatches", nullptr);
		return true;
	}
	const auto& d = g_splice_dispatches[g_splice_dispatch_next++];
	GpuTiming::NoteComputeLanes(d.hash, d.lanes);
	if (DrawPrep::Enabled()) DrawPrep::NoteGoodPair(d.cs_addr, UINT64_MAX);
	if (BlackBox::On()) BlackBox::NoteDispatch(d.hash);
	if (PickShader::Active()) PickShader::NoteDispatch(d.hash);
	g_dispatch_paid++;
	return true;
}
// ---- fin (paso 5)

void Shutdown() {
	if (!g_started) return;
	Weave::StopAll();
	Weave::DrawBodies::Destroy();
	g_reader_cp.reset();
	g_started = false;
	g_splice  = {};
	g_in_splice = false;
}

} // namespace Libs::Graphics::WeaveTurn

namespace Libs::Graphics {

// wolv-weave-b (18/12 d): ver commandProcessor.h. El lector, en su procesador: lo mismo que CpOpDrawIndirect /
// CpOpDrawIndirectMulti y DrawIndirect / DrawIndirectMulti (graphicsRun.cpp) dejan en el estado, sin dibujar. Lo que
// alli seria EXIT aqui es false. Los argumentos se leen ahora (el lector va por delante): si el juego o la GPU los
// cambian antes de que el hilo GPU llegue, el empalme ve registros distintos y rechaza (como con la lista de 0x63).
bool CommandProcessor::WeaveFollowDraw(const uint32_t* packet, uint32_t dwords) {
	const uint32_t  header = packet[0];
	const uint32_t* buffer = packet + 1;
	if ((header & 1u) != 0) return false; // (con predicado: no se sabe si el hilo GPU lo ejecuta)
	static const bool gpu_indirect = [] {
		const char* value = std::getenv("KYTY_GPU_INDIRECT_DRAWS");
		return value == nullptr || value[0] != '0';
	}();
	const auto index_size_ok = [&] { return m_index_type_and_size <= 2u; };
	// Un draw directo (NumInstances, DrawIndex y DrawIndexAuto): las instancias pendientes de un DRAW_INDIRECT.
	const uint32_t op = (header >> 8u) & 0xffu;
	if (op == Pm4::IT_DRAW_INDEX_2 || op == Pm4::IT_DISPATCH_DRAW_PREAMBLE || op == Pm4::IT_DRAW_INDEX_OFFSET_2 ||
	    op == Pm4::IT_DRAW_INDEX_AUTO) {
		if (m_num_instances_args == 0) return true;
		bool takes = op == Pm4::IT_DRAW_INDEX_2 || op == Pm4::IT_DRAW_INDEX_OFFSET_2;
		if (op == Pm4::IT_DISPATCH_DRAW_PREAMBLE) takes = header == 0xc0073a00u && dwords == 9 && buffer[6] == 0;
		if (op == Pm4::IT_DRAW_INDEX_AUTO) takes = !gpu_indirect;
		if (!takes) return true;
		uint32_t instances = 0;
		if (!WeaveTurn::ReaderReadGuest(m_num_instances_args + sizeof(uint32_t), &instances, sizeof(instances)))
			return false;
		m_num_instances      = instances;
		m_num_instances_args = 0;
		return true;
	}
	if (header == 0xc0032400u || header == 0xc0032500u) { // DRAW_INDIRECT / DRAW_INDEX_INDIRECT
		if (dwords != 5) return false;
		const bool indexed = header == 0xc0032500u;
		if ((buffer[3] & ~0x20u) != 2u || m_draw_indirect_args_base_addr == 0) return false;
		const uint64_t args_addr = m_draw_indirect_args_base_addr + buffer[0];
		if (!indexed && gpu_indirect) {
			m_start_instance_register = buffer[2] & 0xffffu;
			m_num_instances_args      = args_addr;
			return true;
		}
		if (indexed && !index_size_ok()) return false;
		uint32_t args[5] = {};
		if (!WeaveTurn::ReaderReadGuest(args_addr, args, indexed ? 20u : 16u)) return false;
		m_start_instance_register = buffer[2] & 0xffffu;
		m_num_instances           = args[1];
		m_num_instances_args      = 0;
		if (!indexed) WriteIndirectStartInstance(args[3]);
		return true;
	}
	if (header == 0xc0082c00u || header == 0xc0083800u) { // DRAW_INDIRECT_MULTI / DRAW_INDEX_INDIRECT_MULTI
		if (dwords != 10) return false;
		const bool indexed = header == 0xc0083800u;
		if ((buffer[3] & (1u << 27u)) != 0) return false; // (User-VGPR: EXIT alli)
		const uint32_t draw_index_register = (buffer[3] & 0x80000000u) != 0 ? buffer[3] & 0xffffu : Pm4::SH_NOP;
		const bool     count_indirect      = ((buffer[3] >> 30u) & 0x1u) != 0;
		const uint32_t max_count           = buffer[4];
		const uint64_t count_addr = count_indirect ? (buffer[5] | (static_cast<uint64_t>(buffer[6]) << 32u)) : 0;
		const uint32_t stride     = buffer[7];
		if ((buffer[8] & ~0x20u) != 2u || m_draw_indirect_args_base_addr == 0) return false;
		uint32_t draw_count = max_count;
		if (count_indirect) {
			if (count_addr == 0 || !WeaveTurn::ReaderReadGuest(count_addr, &draw_count, sizeof(draw_count))) return false;
			if (draw_count > max_count) draw_count = max_count;
		}
		m_start_instance_register = buffer[2] & 0xffffu;
		if (draw_count == 0) return true;
		if (stride < (indexed ? 20u : 16u)) return false;
		if (indexed && !index_size_ok()) return false;
		if (draw_index_register != Pm4::SH_NOP &&
		    (draw_index_register >= Pm4::SH_NUM || g_hw_sh_indirect_func[draw_index_register] == nullptr))
			return false;
		// Cada draw escribe lo mismo en los mismos sitios: lo que queda es lo del ultimo.
		const uint32_t i = draw_count - 1u;
		uint32_t       args[5] = {};
		const uint64_t args_addr = m_draw_indirect_args_base_addr + buffer[0] + static_cast<uint64_t>(i) * stride;
		if (!WeaveTurn::ReaderReadGuest(args_addr, args, indexed ? 20u : 16u)) return false;
		if (draw_index_register != Pm4::SH_NOP) {
			SetUserDataMarker(HW::UserSgprType::Unknown);
			g_hw_sh_indirect_func[draw_index_register](*this, draw_index_register, i);
		}
		m_num_instances      = args[1];
		m_num_instances_args = 0;
		if (!indexed) WriteIndirectStartInstance(args[3]);
		return true;
	}
	// wolv-weave-c (paso 5): DISPATCH_DIRECT en una parcela (Walk::Kind::Dispatch): no toca nada del estado de draw (la
	// ola del CS la aplica StateOnly).
	if (op == Pm4::IT_DISPATCH_DIRECT && dwords == 5) return true;
	return false;
}

// wolv-weave-b (18/12): ver commandProcessor.h. Un worker (su Recorder es el Current() de su hilo).
void CommandProcessor::WeaveFlushBarrier() {
	vk::MemoryBarrier2 barrier {};
	barrier.srcStageMask  = vk::PipelineStageFlagBits2::eAllCommands;
	barrier.srcAccessMask = vk::AccessFlagBits2::eMemoryWrite;
	barrier.dstStageMask  = vk::PipelineStageFlagBits2::eAllCommands;
	barrier.dstAccessMask = vk::AccessFlagBits2::eMemoryRead | vk::AccessFlagBits2::eMemoryWrite;
	vk::DependencyInfo dependency {};
	dependency.memoryBarrierCount = 1;
	dependency.pMemoryBarriers    = &barrier;
	GetScheduler().EndRendering();
	CurrentBuffer().Recorder().pipelineBarrier2(dependency);
}

// ---- wolv-weave-b (17/12): BufferCache, la subida pequena de un worker (bufferCache.h)
namespace {
// "subida" (ObtainBufferNoCreate: region modificada) en los workers, por que (la linea [weave] subida).
struct WeaveUploadStats {
	std::atomic<uint64_t> streamed {0}, gpu {0}, big {0}, odd {0}, untracked {0}, address {0}, unreadable {0}, full {0};
	std::atomic<uint64_t> large {0}; // (18/12) copiadas de mas de 16 KiB
	std::atomic<uint64_t> bytes {0};
};
WeaveUploadStats g_weave_upload;
} // namespace

std::pair<Buffer*, uint64_t> BufferCache::WeaveStreamCopy(uint64_t vaddr, uint64_t size, bool needs_device_address) {
	// El atajo de ObtainBuffer (hilo GPU): una lectura de como mucho una pagina de cache, CPU-modificada y sin nada
	// GPU-modificado, se copia al stream buffer y no toca la cache. El worker hace lo mismo en el anillo de su losa, con
	// la copia apuntada en el ReadLog de la parcela: el empalme vuelve a leer los bytes (WeaveProgramReadsStill) y
	// comprueba que el hilo GPU daria los mismos (WeaveStreamStill). Si no se puede: "subida" como antes.
	auto& st   = g_weave_upload;
	const auto refuse = [](std::atomic<uint64_t>& counter) -> std::pair<Buffer*, uint64_t> {
		counter.fetch_add(1, std::memory_order_relaxed);
		Weave::Refuse(WeaveBufferMissName(WeaveBufferMiss::Modified));
	};
	bool cpu = false, gpu = false;
	if (!m_memory_tracker.RegionDirtyNoCreate(vaddr, size, cpu, gpu)) return refuse(st.untracked);
	if (gpu || !cpu) return refuse(st.gpu);
	// (18/12) Hasta el tamano de la losa (antes una pagina de cache, 16 KiB, como el atajo del hilo GPU). Por encima el
	// hilo GPU sincroniza el bufer de la cache (SynchronizeBuffer: copia de los mismos bytes de la memoria del juego,
	// region solo CPU-modificada); el worker no toca la cache: los copia a su losa, apuntados en el ReadLog (el empalme
	// los relee enteros) y WeaveStreamStill al empalmar. El bufer de la cache sigue CPU-modificado: el hilo GPU lo
	// sincroniza cuando lo use el. Lo que no quepa en lo que queda de la losa: "anillo-lleno" (recorte).
	if (size > Weave::DrawBodies::SlabRingBytes) return refuse(st.big);
	if (size > CACHING_PAGESIZE) st.large.fetch_add(1, std::memory_order_relaxed);
	if (size == 0 || (size % sizeof(uint32_t)) != 0) return refuse(st.odd);
	auto& ring = Weave::DrawBodies::SlabRing();
	if (needs_device_address && !ring.HasDeviceAddress()) return refuse(st.address);
	thread_local std::vector<uint32_t> words;
	words.resize(static_cast<size_t>(size / sizeof(uint32_t)));
	if (!Libs::LibKernel::Memory::TryReadGpuCleanBackingWeave(vaddr, words.data(), size)) return refuse(st.unreadable);
	auto& reads = WeaveProgram::ThreadWorker().reads;
	reads.Note(vaddr, words.data(), words.size());
	if (reads.Full()) return refuse(st.full);
	// (18/12) La alineacion de uniforme y la de almacenamiento (una lectura grande puede ir como bufer de almacenamiento).
	const auto& limits    = m_graphics.physical_device_properties.limits;
	const auto  alignment = std::max<uint64_t>(
        std::max<uint64_t>(limits.minUniformBufferOffsetAlignment, limits.minStorageBufferOffsetAlignment), 1);
	const auto [mapped, offset] = ring.Map(size, alignment, false); // (lleno: "anillo-lleno")
	std::memcpy(mapped, words.data(), size);
	ring.Commit();
	st.streamed.fetch_add(1, std::memory_order_relaxed);
	st.bytes.fetch_add(size, std::memory_order_relaxed);
	WeaveTurn::NoteBufferUse({.id = {}, .vaddr = vaddr, .size = size, .offset = offset, .buffer = &ring,
	                          .lookup_only = false, .streamed = true});
	return {&ring, offset};
}

bool BufferCache::WeaveStreamStill(uint64_t vaddr, uint64_t size) {
	// (Hilo GPU, al empalmar: el atajo seguiria valiendo; si ya no esta CPU-modificada el hilo GPU sincronizaria el
	// bufer, que tiene los mismos bytes que la memoria: da igual. GPU-modificada no: el bufer tendria otros.)
	return !IsShared(vaddr, size) && !TexOffload::Overlaps(vaddr, size) &&
	       !m_memory_tracker.IsRegionGpuModified(vaddr, size);
}

std::string BufferCache::WeaveTakeUploadStats() {
	auto&      st   = g_weave_upload;
	const auto take = [](std::atomic<uint64_t>& c) {
		return static_cast<unsigned long long>(c.exchange(0, std::memory_order_relaxed));
	};
	const auto streamed = take(st.streamed);
	const auto bytes    = take(st.bytes);
	const auto large    = take(st.large);
	char       out[384];
	std::snprintf(out, sizeof(out),
	              "copiadas a la losa %llu (%llu KiB; de mas de 16 KiB %llu); rechazadas: GPU-modificada %llu, mas de %llu KiB "
	              "%llu, tamano impar %llu, sin seguimiento %llu, sin direccion %llu, no legible %llu, registro lleno %llu",
	              streamed, bytes / 1024, large, take(st.gpu),
	              static_cast<unsigned long long>(Weave::DrawBodies::SlabRingBytes / 1024), take(st.big), take(st.odd),
	              take(st.untracked), take(st.address), take(st.unreadable), take(st.full));
	return out;
}
// ---- fin (17/12)

} // namespace Libs::Graphics
