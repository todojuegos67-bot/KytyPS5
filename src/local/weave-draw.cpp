// wolv-weave-b (2f): weave-draw.h. Copiado/adaptado de DevList1454/KytyPS5 (weave-base 7bc1a47b2, GPL-2:
// weave-worker.inc, weave-draw.inc) al procesador, executors y Recorder de Wolverine.
//
// Se compila con excepciones (CMakeLists.txt): aqui se cogen Weave::Refused y CommandScheduler::RecorderRefusal.

#include "weave-draw.h"

#include "common/assert.h"
#include "graphics/guest_gpu/command_processor/commandProcessor.h"
#include "graphics/guest_gpu/command_processor/pm4Dispatch.h"
#include "graphics/guest_gpu/pm4.h"
#include "graphics/guest_gpu/weaveTurn.h"
#include "graphics/host_gpu/renderer/commandScheduler.h"
#include "graphics/host_gpu/renderer/pipeline/weaveProgramLookup.h"
#include "graphics/host_gpu/renderer/renderContext.h"
#include "graphics/host_gpu/renderer/cache/streamBuffer.h"
#include "graphics/host_gpu/renderer/pipeline/descriptorHeap.h"
#include "graphics/host_gpu/renderer/weaveImageDebts.h"
#include "weave-debts.h"
#include "vulkan-recording.h"
#include "weave-executors.h"
#include "weave-parcel.h"
#include "weave-cut.h"
#include "weave-walk.h"

#include <algorithm>
#include <array>
#include <atomic>
#include <memory>
#include <utility>
#include <vector>

namespace Weave::DrawBodies {

namespace Pm4 = Libs::Graphics::Pm4;
static_assert(Walk::OpNop == Pm4::IT_NOP && Walk::OpIndexBufferSize == Pm4::IT_INDEX_BUFFER_SIZE &&
              Walk::OpIndexBase == Pm4::IT_INDEX_BASE && Walk::OpDrawIndex2 == Pm4::IT_DRAW_INDEX_2 &&
              Walk::OpIndexType == Pm4::IT_INDEX_TYPE && Walk::OpDrawIndexAuto == Pm4::IT_DRAW_INDEX_AUTO &&
              Walk::OpNumInstances == Pm4::IT_NUM_INSTANCES && Walk::OpDrawIndexOffset2 == Pm4::IT_DRAW_INDEX_OFFSET_2 &&
              Walk::OpDispatchDrawPreamble == Pm4::IT_DISPATCH_DRAW_PREAMBLE &&
              Walk::OpSetContextReg == Pm4::IT_SET_CONTEXT_REG && Walk::OpSetShReg == Pm4::IT_SET_SH_REG &&
              Walk::OpSetUconfigReg == Pm4::IT_SET_UCONFIG_REG &&
              Walk::OpSetUconfigRegIndex == Pm4::IT_SET_UCONFIG_REG_INDEX && Walk::OpSetBase == Pm4::IT_SET_BASE &&
              Walk::OpEventWrite == Pm4::IT_EVENT_WRITE && Walk::RPushMarker == Pm4::R_PUSH_MARKER &&
              Walk::RPopMarker == Pm4::R_POP_MARKER && Walk::RAcquireMem == Pm4::R_ACQUIRE_MEM &&
              Walk::OpAcquireMem == Pm4::IT_ACQUIRE_MEM && Weave::Cut::OpDispatchDirect == Pm4::IT_DISPATCH_DIRECT &&
              Weave::Cut::OpDispatchIndirect == Pm4::IT_DISPATCH_INDIRECT);
static_assert(Walk::Length(Walk::AcquireNopHeader) == 8u && Walk::Length(Walk::AcquireMemHeader) == 7u); // (CpOpAcquireMem: 7/6 + 1)
static_assert(Walk::Length(0xc0073a00u) == 9u && Walk::Opcode(0xc0073a00u) == Pm4::IT_DISPATCH_DRAW_PREAMBLE);

namespace {

using Libs::Graphics::CommandProcessor;
using Libs::Graphics::CommandScheduler;
using Libs::Graphics::RenderContext;

// (2f-b) Una losa: el monton de conjuntos y el anillo de subida de una parcela.
struct Slab {
	std::unique_ptr<Libs::Graphics::DescriptorHeap> heap;
	std::unique_ptr<Libs::Graphics::StreamBuffer>   ring;
};

// Lo de un worker: hecho en el hilo GPU (Prepare), usado solo por su worker (las losas las devuelve quien libera).
struct Translator {
	RenderContext*                               renderer = nullptr;
	std::unique_ptr<WorkerExecutors>             executors;
	std::unique_ptr<CommandScheduler::Recorder>  recorder;
	std::unique_ptr<CommandProcessor>            processor;
	std::array<Slab, SlabsPerWorker>             slabs;
	Debts::Slabs<SlabsPerWorker>                 slab_state;
};
std::vector<std::unique_ptr<Translator>> g_translators;

// (17/12) El draw en que falla la primera vuelta de cada parcela: 0, 1-3, 4-15, 16+.
std::array<std::atomic<uint64_t>, 4> g_fail_draws {};

// La losa de la parcela que traduce el hilo (null: ninguna).
thread_local Slab* t_slab = nullptr;
class SlabScope {
public:
	explicit SlabScope(Slab* slab) noexcept { t_slab = slab; }
	~SlabScope() {
		t_slab = nullptr;
		Libs::Graphics::WeaveBeginDebts(nullptr);
		Libs::Graphics::WeaveTurn::BeginBufferUses(nullptr);
	}
	SlabScope(const SlabScope&)            = delete;
	SlabScope& operator=(const SlabScope&) = delete;
};

// El productor pasivo del hilo del worker (su segmento recibe lo que el Recorder graba): uno por hilo, vive con el.
thread_local std::unique_ptr<LocalVulkanRecording::PassiveProducerScope> t_producer;

// El Recorder del hilo puesto mientras dura (y quitado al salir, tambien por una excepcion).
class RecorderScope {
public:
	explicit RecorderScope(CommandScheduler::Recorder* recorder) noexcept {
		CommandScheduler::SetThreadRecorder(recorder);
	}
	~RecorderScope() { CommandScheduler::SetThreadRecorder(nullptr); }
	RecorderScope(const RecorderScope&)            = delete;
	RecorderScope& operator=(const RecorderScope&) = delete;
};

// Un paquete por su manejador del hilo GPU (g_cp_op_func, con la misma cabecera y los mismos argumentos que
// CommandProcessor::ProcessPm4), cogiendo lo que corta el draw. Los dwords que tomo, o 0 con `why`.
uint32_t RunHandler(CommandProcessor& cp, const uint32_t* p, uint64_t left, uint32_t total, const char*& why) {
	const uint32_t header = p[0];
	uint32_t       taken  = 0;
	try {
		taken = Libs::Graphics::g_cp_op_func[Walk::Opcode(header)](cp, header & ~1u, p + 1,
		                                                          static_cast<uint32_t>(left), total) +
		        1;
	} catch (const Refused& refused) {
		why = refused.what != nullptr ? refused.what : "rechazo";
	} catch (const CommandScheduler::RecorderRefusal& refusal) {
		why = refusal.what != nullptr ? refusal.what : "grabacion";
	}
	return why != nullptr ? 0 : taken;
}

struct WorkerOps {
	uint32_t          worker;
	Parcel&           parcel;
	Result&           result;
	CommandProcessor& cp;
	const uint32_t*   copy  = nullptr; // la copia del lector (parcel.commands)
	uint32_t          total = 0;

	[[nodiscard]] bool Dropped() const noexcept { return parcel.dropped.load(std::memory_order_relaxed); }
	void               Marker(uint32_t id) {
		// (CpOpMarker para los ids que Walk::Classify deja: 0 nada, 0x4 Vsharp, 0xd Region.)
		if (id == 0x4) cp.SetUserDataMarker(Libs::Graphics::HW::UserSgprType::Vsharp);
		if (id == 0xd) cp.SetUserDataMarker(Libs::Graphics::HW::UserSgprType::Region);
	}
	uint32_t Register(const uint32_t* p, uint64_t left, const char*& why) {
		const uint32_t taken = RunHandler(cp, p, left, total, why);
		if (why == nullptr) why = TakeDistrust();
		return why != nullptr ? 0 : taken;
	}
	// wolv-weave-b: 0x9F/0x63/0x64 como el lector (la lista en el ReadLog de la parcela); si no se puede, recorte.
	uint32_t Indirect(const uint32_t* p, uint64_t left, const char*& why) {
		const uint32_t dwords = Walk::Length(p[0]);
		if (dwords > left || !Libs::Graphics::WeaveTurn::WorkerRegisterIndirect(cp, p, dwords)) {
			(void)TakeDistrust();
			why = "registro-indirecto";
			return 0;
		}
		return dwords;
	}
	// (18/12) EVENT_WRITE de vaciado parcial: su barrera en el sitio (WeaveTurn::WorkerFlush); si no, recorte.
	uint32_t Flush(const uint32_t* p, uint64_t left, const char*& why) {
		const uint32_t dwords = Walk::Length(p[0]);
		if (dwords > left) {
			why = "evento";
			return 0;
		}
		why = Libs::Graphics::WeaveTurn::WorkerFlush(cp, p);
		if (why == nullptr) why = TakeDistrust();
		return why != nullptr ? 0 : dwords;
	}
	uint32_t Draw(const uint32_t* p, uint64_t left, const char*& why) {
		uint32_t taken = 0;
		Libs::Graphics::WeaveNextDraw(); // (2f-b) su numero en las deudas
		Libs::Graphics::WeaveTurn::NoteNextOp(); // (paso 3) y en las escrituras de bufer
		{
			const DrawScope scope(worker);
			taken = RunHandler(cp, p, left, total, why);
		}
		// (Un sitio de estado saltado por el draw: Weave::KeepsOut. El primero cuenta; se limpia siempre.)
		const char* distrust = TakeDistrust();
		if (why == nullptr) why = distrust;
		if (why != nullptr && result.buffer_uses != nullptr) result.buffer_uses->writes.DropOp(); // (paso 3)
		return why != nullptr ? 0 : taken;
	}
	// wolv-weave-c (paso 5): un DISPATCH_DIRECT limpio (Walk::Kind::Dispatch) por su manejador, como un draw: su numero en
	// las deudas y en las escrituras de bufer, y SOLO aqui las escrituras de bufer apuntadas (BufferWrites::Allow). El
	// manejador acaba en RenderExecutor::WeaveDispatchDirect, que corta (Weave::Refuse) todo lo que no sea limpio.
	uint32_t Dispatch(const uint32_t* p, uint64_t left, const char*& why) {
		uint32_t taken = 0;
		Libs::Graphics::WeaveNextDraw();
		Libs::Graphics::WeaveTurn::NoteNextOp();
		const size_t notes = result.buffer_uses != nullptr ? result.buffer_uses->dispatches.size() : 0;
		{
			const DrawScope                     scope(worker);
			const Weave::BufferWrites::Allow    allow(true);
			taken = RunHandler(cp, p, left, total, why);
		}
		const char* distrust = TakeDistrust();
		if (why == nullptr) why = distrust;
		if (why == nullptr && (result.buffer_uses == nullptr || result.buffer_uses->dispatches.size() != notes + 1))
			why = "dispatch-sin-grabar"; // (el manejador no llego a grabarlo: lo hace el hilo GPU)
		if (why != nullptr && result.buffer_uses != nullptr) {
			result.buffer_uses->writes.DropOp();
			result.buffer_uses->dispatches.resize(std::min(notes, result.buffer_uses->dispatches.size()));
		}
		return why != nullptr ? 0 : taken;
	}
	void Made(const uint32_t* p, uint32_t dwords) {
		Weave::Made made;
		made.packet     = parcel.guest + (p - copy);
		made.packet_end = made.packet + dwords;
		result.made.push_back(made);
	}
	void Progress(const uint32_t* p) {
		parcel.progress.store(static_cast<uint64_t>(p - copy), std::memory_order_relaxed);
	}
};

void Spoil(Result& result, const char* why) {
	result.spoiled = true;
	result.reason  = why;
	result.chunks.reset();
	result.made.clear();
	if (result.debts != nullptr) result.debts->Clear();
}

// (2f-b) La losa de la parcela vuelve a su worker con el tick del envio que la uso (0: nada se envio).
void GiveSlab(Result& result) noexcept {
	if (result.slab.ring < 0 || result.worker >= g_translators.size()) return;
	g_translators[result.worker]->slab_state.Give(static_cast<uint32_t>(result.slab.ring), result.used_tick);
	result.slab.ring = -1;
	result.used_tick = 0;
}

} // namespace

void Prepare(RenderContext& renderer, int interrupt_event_id) {
	EXIT_IF(t_thread != Thread::None || !g_translators.empty());
	auto& scheduler = renderer.GetCommandScheduler();
	for (uint32_t i = 0; i < Workers(); i++) {
		auto t       = std::make_unique<Translator>();
		t->renderer  = &renderer;
		t->executors = std::make_unique<WorkerExecutors>(renderer);
		t->recorder  = scheduler.CreateRecorder();
		t->recorder->weave_pass = true; // (18/12 f) el render pass a traves del empalme (weave-pass.h)
		t->processor = std::make_unique<CommandProcessor>(renderer, interrupt_event_id);
		for (auto& slab: t->slabs) {
			slab.heap = std::make_unique<Libs::Graphics::DescriptorHeap>(
			    renderer.GetGraphics(), scheduler.GetMasterSemaphore(), Libs::Graphics::DescriptorHeap::WeaveSlab {});
			slab.ring = std::make_unique<Libs::Graphics::StreamBuffer>(
			    renderer.GetGraphics(), scheduler, Libs::Graphics::MemoryUsage::Stream, SlabRingBytes);
		}
		g_translators.push_back(std::move(t));
	}
}

void Destroy() {
	EXIT_IF(t_thread != Thread::None || Active());
	for (auto& t: g_translators) {
		t->renderer->GetCommandScheduler().DestroyRecorder(std::move(t->recorder));
		// (2f-b) Sus losas, cuando la GPU ha pasado el ultimo tick que las uso (todas devueltas: Active() es false).
		t->renderer->GetCommandScheduler().GetMasterSemaphore().Wait(
		    t->renderer->GetCommandScheduler().GetMasterSemaphore().CurrentTick() - 1);
	}
	g_translators.clear();
}

void Make(uint32_t worker, Parcel& parcel) {
	EXIT_IF(t_thread != Thread::Worker || worker >= g_translators.size());
	auto& t      = *g_translators[worker];
	auto& result = *parcel.result;
	result.made.clear();
	result.spoiled = false;
	result.lost    = false;
	result.reason  = nullptr;
	result.splice_end = nullptr;
	result.cut_reason = nullptr;
	result.chunks.reset();
	result.reads.reset();
	(void)TakeDistrust(); // (nada de una parcela anterior)
	GiveSlab(result);     // (2f-b: una losa que nadie devolvio: no se empalmo)
	result.worker = worker;
	if (result.debts == nullptr) result.debts = std::make_shared<Libs::Graphics::WeaveDebtList>();
	result.debts->Clear();
	// (2h) los buferes que tomen sus draws, y las epocas de registro desde las que el empalme los comprueba (leidas
	// antes de cualquier busqueda: un registro posterior se ve).
	if (result.buffer_uses == nullptr) result.buffer_uses = std::make_shared<Libs::Graphics::WeaveBufferUses>();
	result.buffer_uses->Clear(); // (paso 3; paso 5: y los dispatches)
	result.buffer_epoch = t.renderer->GetBufferCache().RegistrationEpoch();
	result.image_epoch  = t.renderer->GetTextureCache().ResolutionEpoch();

	if (parcel.cp_state == nullptr || parcel.commands == nullptr || parcel.guest == nullptr ||
	    parcel.first < parcel.guest || parcel.end < parcel.first ||
	    static_cast<uint64_t>(parcel.end - parcel.guest) > parcel.commands->size()) {
		Spoil(result, "parcela-sin-estado");
		return;
	}
	if (t_producer == nullptr) t_producer = std::make_unique<LocalVulkanRecording::PassiveProducerScope>();
	// (2f-b) Una losa libre (la GPU paso el tick con el que volvio), sin esperar; si no, la parcela se desconfia.
	auto&          master = t.renderer->GetCommandScheduler().GetMasterSemaphore();
	const uint32_t taken  = t.slab_state.Take([&master](uint64_t tick) { return master.IsFree(tick); });
	if (taken == Debts::Slabs<SlabsPerWorker>::None) {
		Spoil(result, "losa-ocupada");
		return;
	}
	result.slab.ring = static_cast<int32_t>(taken);
	auto& slab       = t.slabs[taken];
	const SlabScope slab_scope(&slab);

	auto&           cp        = *t.processor;
	auto&           scheduler = t.renderer->GetCommandScheduler();
	auto&           programs  = Libs::Graphics::WeaveProgram::ThreadWorker();
	const uint32_t* copy      = parcel.commands->data();
	const uint32_t* begin     = copy + (parcel.first - parcel.guest);
	const uint32_t* end       = copy + (parcel.end - parcel.guest);
	// Una vuelta: [begin, stop) desde cero (wolv-weave-b, recorte: Walk::RunCut la repite hasta el ultimo draw hecho si
	// uno se rechaza). Todo lo de la vuelta anterior (grabacion, deudas, buferes, lecturas, losa, executors) se tira.
	bool       first_pass = true;
	const auto pass = [&](const uint32_t* stop, const uint32_t*& made_end) -> const char* {
		result.made.clear();
		result.chunks.reset();
		result.pass.reset();
		result.reads.reset();
		(void)TakeDistrust();
		result.buffer_uses->Clear(); // (paso 3; paso 5: y los dispatches)
		result.buffer_epoch = t.renderer->GetBufferCache().RegistrationEpoch();
		result.image_epoch  = t.renderer->GetTextureCache().ResolutionEpoch();
		slab.heap->WeaveSlabReset();
		slab.ring->WeaveSlabBegin();
		Libs::Graphics::WeaveBeginDebts(result.debts.get()); // (vacia la lista y el enlace del worker)
		Libs::Graphics::WeaveTurn::BeginBufferUses(result.buffer_uses.get());
		programs.BeginParcel();
		cp.CopyStateFrom(*parcel.cp_state);
		const char* why = nullptr;
		{
			const WorkerExecutors::Bind bind(*t.executors, /*fresh=*/true, /*on_gpu_thread=*/false);
			const RecorderScope         recorder_scope(t.recorder.get());
			try {
				scheduler.BeginRecording(*t.recorder, cp.GetCtx(), cp.GetUcfg(), cp.GetShCtx());
			} catch (const CommandScheduler::RecorderRefusal& refusal) {
				why = refusal.what != nullptr ? refusal.what : "grabacion";
			}
			if (why == nullptr) {
				WorkerOps ops {worker, parcel, result, cp, copy, static_cast<uint32_t>(parcel.commands->size())};
				why = Walk::Run(begin, stop, ops);
			}
			try {
				scheduler.EndRecording(*t.recorder);
			} catch (const CommandScheduler::RecorderRefusal& refusal) {
				if (why == nullptr) why = refusal.what != nullptr ? refusal.what : "grabacion";
			}
			result.slab.used = slab.ring->Size(); // (2f-b: la losa entera es de la parcela)
			if (why == nullptr && (t.recorder->recorded.empty() || t.recorder->recorded.back().chunks.failed))
				why = "grabacion-fallida";
			if (why == nullptr) {
				result.chunks =
				    std::make_shared<LocalVulkanRecording::ChunkList>(std::move(t.recorder->recorded.back().chunks));
				result.pass = std::move(t.recorder->recorded.back().pass);
				result.reads = std::make_shared<Libs::Graphics::WeaveProgram::ReadLog>(std::move(programs.reads));
			}
			t.recorder->recorded.clear(); // (lo no tomado se descarta: sus chunks vuelven a su pool)
			programs.BeginParcel();
		}
		made_end = result.made.empty() ? nullptr : copy + (result.made.back().packet_end - parcel.guest);
		if (why != nullptr && first_pass && why != Walk::DroppedWhy) {
			const size_t n = result.made.size();
			g_fail_draws[n == 0 ? 0 : n < 4 ? 1 : n < 16 ? 2 : 3].fetch_add(1, std::memory_order_relaxed);
		}
		first_pass = false;
		return why;
	};
	const char*     why     = nullptr;
	const char*     cut_why = nullptr;
	const uint32_t* stop    = Walk::RunCut(begin, end, pass, why, cut_why);
	if (stop == nullptr) {
		Spoil(result, why != nullptr ? why : "grabacion-fallida");
		return;
	}
	result.splice_end = parcel.guest + (stop - copy);
	result.cut_reason = cut_why;
}

void Release(Parcel& parcel) {
	if (parcel.result != nullptr) {
		parcel.result->chunks.reset();
		parcel.result->reads.reset();
		parcel.result->made.clear();
		if (parcel.result->debts != nullptr) parcel.result->debts->Clear();
		if (parcel.result->buffer_uses != nullptr) {
			parcel.result->buffer_uses->Clear(); // (paso 3; paso 5: y los dispatches)
		}
		GiveSlab(*parcel.result); // (2f-b) con el tick del envio que la uso (0: no se empalmo)
	}
	parcel.commands.reset();
	parcel.cp_state.reset();
}

void TakeFailDraws(uint64_t (&out)[4]) noexcept {
	for (size_t i = 0; i < 4; i++) out[i] = g_fail_draws[i].exchange(0, std::memory_order_relaxed);
}

Libs::Graphics::DescriptorHeap& SlabHeap() {
	if (t_slab == nullptr) Refuse("conjunto-descriptores"); // (fuera de una parcela: nunca en el camino del worker)
	return *t_slab->heap;
}

Libs::Graphics::StreamBuffer& SlabRing() {
	if (t_slab == nullptr) Refuse("subida-stream");
	return *t_slab->ring;
}

void Fill(Bodies& bodies) noexcept {
	// (bodies.read: el lector, weaveTurn.cpp)
	bodies.make    = &Make;
	bodies.release = &Release;
}

} // namespace Weave::DrawBodies
