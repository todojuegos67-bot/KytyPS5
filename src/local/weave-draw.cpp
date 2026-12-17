// wolv-weave-b (2f): weave-draw.h. Copiado/adaptado de DevList1454/KytyPS5 (weave-base 7bc1a47b2, GPL-2:
// weave-worker.inc, weave-draw.inc) al procesador, executors y Recorder de Wolverine.
//
// Se compila con excepciones (CMakeLists.txt): aqui se cogen Weave::Refused y CommandScheduler::RecorderRefusal.

#include "weave-draw.h"

#include "common/assert.h"
#include "graphics/guest_gpu/command_processor/commandProcessor.h"
#include "graphics/guest_gpu/command_processor/pm4Dispatch.h"
#include "graphics/guest_gpu/pm4.h"
#include "graphics/host_gpu/renderer/commandScheduler.h"
#include "graphics/host_gpu/renderer/pipeline/weaveProgramLookup.h"
#include "graphics/host_gpu/renderer/renderContext.h"
#include "vulkan-recording.h"
#include "weave-executors.h"
#include "weave-parcel.h"
#include "weave-walk.h"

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
              Walk::OpSetUconfigRegIndex == Pm4::IT_SET_UCONFIG_REG_INDEX);
static_assert(Walk::Length(0xc0073a00u) == 9u && Walk::Opcode(0xc0073a00u) == Pm4::IT_DISPATCH_DRAW_PREAMBLE);

namespace {

using Libs::Graphics::CommandProcessor;
using Libs::Graphics::CommandScheduler;
using Libs::Graphics::RenderContext;

// Lo de un worker: hecho en el hilo GPU (Prepare), usado solo por su worker.
struct Translator {
	RenderContext*                               renderer = nullptr;
	std::unique_ptr<WorkerExecutors>             executors;
	std::unique_ptr<CommandScheduler::Recorder>  recorder;
	std::unique_ptr<CommandProcessor>            processor;
};
std::vector<std::unique_ptr<Translator>> g_translators;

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
	uint32_t Draw(const uint32_t* p, uint64_t left, const char*& why) {
		uint32_t taken = 0;
		{
			const DrawScope scope(worker);
			taken = RunHandler(cp, p, left, total, why);
		}
		// (Un sitio de estado saltado por el draw: Weave::KeepsOut. El primero cuenta; se limpia siempre.)
		const char* distrust = TakeDistrust();
		if (why == nullptr) why = distrust;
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
		t->processor = std::make_unique<CommandProcessor>(renderer, interrupt_event_id);
		g_translators.push_back(std::move(t));
	}
}

void Destroy() {
	EXIT_IF(t_thread != Thread::None || Active());
	for (auto& t: g_translators) {
		t->renderer->GetCommandScheduler().DestroyRecorder(std::move(t->recorder));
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
	result.chunks.reset();
	result.reads.reset();
	(void)TakeDistrust(); // (nada de una parcela anterior)

	if (parcel.cp_state == nullptr || parcel.commands == nullptr || parcel.guest == nullptr ||
	    parcel.first < parcel.guest || parcel.end < parcel.first ||
	    static_cast<uint64_t>(parcel.end - parcel.guest) > parcel.commands->size()) {
		Spoil(result, "parcela-sin-estado");
		return;
	}
	if (t_producer == nullptr) t_producer = std::make_unique<LocalVulkanRecording::PassiveProducerScope>();

	auto& cp        = *t.processor;
	auto& scheduler = t.renderer->GetCommandScheduler();
	auto& programs  = Libs::Graphics::WeaveProgram::ThreadWorker();
	programs.BeginParcel();
	cp.CopyStateFrom(*parcel.cp_state);

	const WorkerExecutors::Bind bind(*t.executors, /*fresh=*/true, /*on_gpu_thread=*/false);
	const RecorderScope         recorder_scope(t.recorder.get());
	const char*                 why = nullptr;
	try {
		scheduler.BeginRecording(*t.recorder, cp.GetCtx(), cp.GetUcfg(), cp.GetShCtx());
	} catch (const CommandScheduler::RecorderRefusal& refusal) {
		why = refusal.what != nullptr ? refusal.what : "grabacion";
	}
	if (why == nullptr) {
		const uint32_t* copy = parcel.commands->data();
		WorkerOps       ops {worker, parcel, result, cp, copy, static_cast<uint32_t>(parcel.commands->size())};
		why = Walk::Run(copy + (parcel.first - parcel.guest), copy + (parcel.end - parcel.guest), ops);
	}
	try {
		scheduler.EndRecording(*t.recorder);
	} catch (const CommandScheduler::RecorderRefusal& refusal) {
		if (why == nullptr) why = refusal.what != nullptr ? refusal.what : "grabacion";
	}
	if (why == nullptr && !t.recorder->recorded.empty() && !t.recorder->recorded.back().chunks.failed) {
		result.chunks = std::make_shared<LocalVulkanRecording::ChunkList>(std::move(t.recorder->recorded.back().chunks));
		result.reads  = std::make_shared<Libs::Graphics::WeaveProgram::ReadLog>(std::move(programs.reads));
	} else {
		Spoil(result, why != nullptr ? why : "grabacion-fallida");
	}
	t.recorder->recorded.clear(); // (lo no tomado se descarta: sus chunks vuelven a su pool)
	programs.BeginParcel();
}

void Release(Parcel& parcel) {
	if (parcel.result != nullptr) {
		parcel.result->chunks.reset();
		parcel.result->reads.reset();
		parcel.result->made.clear();
	}
	parcel.commands.reset();
	parcel.cp_state.reset();
}

void Fill(Bodies& bodies) noexcept {
	bodies.make    = &Make;
	bodies.release = &Release;
}

} // namespace Weave::DrawBodies
