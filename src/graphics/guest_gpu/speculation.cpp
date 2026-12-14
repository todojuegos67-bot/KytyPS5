#include "local/acb-diag.h" // (acb-diag, KYTY_ACB_DIAG: solo medida)
#include "graphics/guest_gpu/speculation.h"
#include "local/buffercache-par.h" // (buffercache-par, KYTY_BC_PAR)
#include "local/live-census.h" // (par3-medida)
#include "local/frame-nativo2.h" // (FRAME-NATIVO2 v19f: pendientes -> tick real)
#include "local/corte.h"       // (corte-par, KYTY_CORTE_PAR)
#include "local/velo.h"       // (velo: medida por fases del trabajo en serie)
#include "local/corte-anillo.h" // (corte-anillo: copias del anillo de los trabajadores, recopiadas en la entrega)
#include "local/par-queues.h"  // (corte-lote: no con KYTY_PAR_QUEUES)
#include "local/par-render.h"  // (par-render: DCB en vuelo, parte empujada)
#include "local/espera-pase.h" // (espera-pase, KYTY_PAR_ESPERA_PASE)
#include "local/par-ccd.h"     // (par-ccd: trabajadores fuera de las CPU del juego, KYTY_PAR_CCD)
#include "local/techo.h"       // (par3-medida)
#include "local/huecos.h"      // (huecos: KYTY_HUECO_SET / _CLEAR / _IMG / _PAIR)
#include "local/modo4-mezcla.h" // (modo4-mezcla)

#include "common/assert.h"
#include "graphics/guest_gpu/command_processor/commandProcessor.h"
#include "graphics/guest_gpu/graphicsRun.h"
#include "graphics/guest_gpu/pm4.h"
#include "kernel/memory.h" // (par-verifica: TryReadBackingToHost)
#include "graphics/host_gpu/bdaDirtyRegions.h"
#include "graphics/host_gpu/pageManager.h"
#include "graphics/host_gpu/renderer/cache/streamBuffer.h"
#include "graphics/host_gpu/renderer/image/image.h"
#include "draw-state-observer.h"
#include "envio2.h"
#include "envio3.h"
#include "local-platform.h"
#include "vulkan-recording.h"

#include <algorithm>
#include <array>
#include <atomic>
#include <chrono>
#include <condition_variable>
#include <exception>
#include <functional>
#include <mutex>
#include <thread>
#include <cstdio>
#include <cstring>
#include <string>
#include <utility>
#include <vector>

extern "C" {
volatile std::atomic_uint32_t kyty_local_speculate_mode {0};
volatile std::atomic_uint32_t kyty_local_speculate_threads {2};
}

namespace Libs::Graphics {

// (corte-limpias / corte-tex, 12-14) Commit checks of what a worker read too early; [corte-limpias] line in Report.
namespace CorteLimpias {
inline std::atomic<uint64_t> g_checked {0}, g_stops {0}, g_ns {0};
// (corte-acb-m4) KYTY_CORTE_LIMPIAS=0: sin la comprobacion (solo para medir su coste; encendida por defecto).
static bool On() {
	static const bool on = [] {
		const char* v = std::getenv("KYTY_CORTE_LIMPIAS");
		return !(v != nullptr && v[0] == '0');
	}();
	return on;
}
static const char* Check(const Spec::State& state, size_t index) {
	if (!On()) return nullptr;
	const size_t from = index == 0 ? 0 : state.closed[index - 1].end.clean_vals;
	const size_t to   = std::min(state.closed[index].end.clean_vals, state.clean_vals.size());
	if (from >= to && index < state.unhashed_from) return nullptr;
	const uint64_t t0  = Speculation::NowNs();
	const char*    why = Spec::CleanValsChanged(state, index); // (modo4-verifica: probado en tests/Modo4SpecSim.cpp)
	g_checked.fetch_add(to - from, std::memory_order_relaxed);
	if (why != nullptr) g_stops.fetch_add(1, std::memory_order_relaxed);
	g_ns.fetch_add(Speculation::NowNs() - t0, std::memory_order_relaxed);
	return why;
}
} // namespace CorteLimpias
namespace CorteTex {
inline std::atomic<uint64_t> g_stops {0};
} // namespace CorteTex
// (copia-orden, 12-14) Las copias de memoria del juego que un trabajador apunto para hacerlas en la CPU en su entrega
// (BufferCache::CopyBuffer con Spec::Current(): origen y destino sin escritura de GPU vista EN LA TRADUCCION, que va por
// delante de las otras colas). En la entrega (Speculation::After, hilo de render, en orden) se mira otra vez lo que el
// camino en orden miraria en ese mismo punto; si la GPU ya tiene el origen/destino la copia va por la GPU. Linea
// [copia-orden] cada 5 s (computo/grafica: CPU, re-decididas a GPU; y la primera re-decidida con sus direcciones).
namespace CopiaOrden {
inline std::atomic<uint64_t> g_n[2][2] {}; // [compute][gpu]
static bool On() {
	static const bool on = [] {
		const char* v = std::getenv("KYTY_COPIA_ORDEN");
		const bool  r = !(v != nullptr && v[0] == '0');
		std::printf("[copia-orden] KYTY_COPIA_ORDEN=%d: las copias CPU de los trabajadores se re-deciden en su entrega con la "
		            "regla del camino en orden (GPU si la GPU tiene ya origen/destino)\n", r ? 1 : 0);
		std::fflush(stdout);
		return r;
	}();
	return on;
}
template <typename B, typename T>
static bool NeedsGpu(B& buffers, T& textures, uint64_t dst, uint64_t src, uint64_t size) {
	if (size == 0 || (src < dst + size && dst < src + size)) return false; // (solapadas: la GPU no puede; como antes)
	return buffers.IsRegionGpuModified(dst, size) || buffers.IsRegionGpuModified(src, size) ||
	       static_cast<bool>(textures.FindImageFromRange(src, size));
}
static void Note(bool compute, bool gpu, uint64_t dst, uint64_t src, uint64_t size) {
	g_n[compute ? 1 : 0][gpu ? 1 : 0].fetch_add(1, std::memory_order_relaxed);
	static std::atomic<uint32_t> first {0};
	if (gpu && first.fetch_add(1, std::memory_order_relaxed) < 8) {
		std::printf("[copia-orden] re-decidida a GPU (%s): dst 0x%llx src 0x%llx %llu bytes\n", compute ? "ACB" : "DCB",
		            static_cast<unsigned long long>(dst), static_cast<unsigned long long>(src), static_cast<unsigned long long>(size));
		std::fflush(stdout);
	}
	static std::atomic<uint64_t> last {0};
	const uint64_t now  = Speculation::NowNs();
	uint64_t       prev = last.load(std::memory_order_relaxed);
	if (prev == 0) return void(last.store(now, std::memory_order_relaxed));
	if (now - prev < 5000000000ull || !last.compare_exchange_strong(prev, now)) return;
	uint64_t n[2][2];
	for (int c = 0; c < 2; ++c)
		for (int g = 0; g < 2; ++g) n[c][g] = g_n[c][g].exchange(0, std::memory_order_relaxed);
	std::printf("[copia-orden] 5 s: ACB copias CPU %llu, re-decididas a GPU %llu | DCB copias CPU %llu, re-decididas a GPU %llu\n",
	            static_cast<unsigned long long>(n[1][0]), static_cast<unsigned long long>(n[1][1]),
	            static_cast<unsigned long long>(n[0][0]), static_cast<unsigned long long>(n[0][1]));
	std::fflush(stdout);
}
} // namespace CopiaOrden

uint64_t Speculation::NowNs() noexcept {
	return static_cast<uint64_t>(
	    std::chrono::duration_cast<std::chrono::nanoseconds>(std::chrono::steady_clock::now().time_since_epoch()).count());
}

// The packets a refusal makes a hole of: draws, dispatches, end-of-pipe events and waits (what they change besides
// their work is checked when the commit translates them: Speculation::RunHole; a wait not satisfied then blocks it).
static bool IsHole(uint32_t header) {
	switch ((header >> 8u) & 0xffu) {
		case Pm4::IT_DISPATCH_DIRECT:
		case Pm4::IT_DISPATCH_INDIRECT:
		case Pm4::IT_DRAW_INDEX_2:
		case Pm4::IT_DRAW_INDEX_OFFSET_2:
		case Pm4::IT_DRAW_INDEX_AUTO:
		case Pm4::IT_DRAW_INDIRECT:
		case Pm4::IT_DRAW_INDEX_INDIRECT:
		case Pm4::IT_DRAW_INDIRECT_MULTI:
		case Pm4::IT_DRAW_INDEX_INDIRECT_MULTI:
		case Pm4::IT_EVENT_WRITE_EOP:
		case Pm4::IT_EVENT_WRITE_EOS:
		case Pm4::IT_RELEASE_MEM:
		case Pm4::IT_WAIT_REG_MEM:
		case Pm4::IT_WAIT_REG_MEM_64: return true;
		// (A wait for a display buffer's flip: the commit waits there before the rendering after it. A super resolution
		// dispatch runs its upscaler there.)
		case Pm4::IT_NOP:
			return KYTY_PM4_R(header) == Pm4::R_RELEASE_MEM || KYTY_PM4_R(header) == Pm4::R_WAIT_FLIP_DONE ||
			       KYTY_PM4_R(header) == Pm4::R_FLIP || KYTY_PM4_R(header) == Pm4::R_SUPER_RESOLUTION;
		case Pm4::IT_GET_LOD_STATS: return true;
		default: return false;
	}
}

// (par-expo) Whether a graphics DCB holds the R_SUPER_RESOLUTION packet: the frame's exposure chain (local/par-render.h
// ExposureMain). A walk over the type-3 headers; an unknown packet type ends it (not found).
static bool HoldsExposureChain(std::span<const uint32_t> commands) {
	for (size_t i = 0; i < commands.size();) {
		const uint32_t header = commands[i];
		switch (header >> 30u) {
			case 3: {
				if (((header >> 8u) & 0xffu) == Pm4::IT_NOP && KYTY_PM4_R(header) == Pm4::R_SUPER_RESOLUTION) return true;
				i += KYTY_PM4_LEN(header);
				break;
			}
			case 2: i += 1; break;
			default: return false;
		}
	}
	return false;
}

// (par-efectos) The DCB's first dispatch (local/par-render.h EfectosFix), null: none. A walk over the type-3 headers.
static const uint32_t* FirstDispatch(std::span<const uint32_t> commands) {
	for (size_t i = 0; i < commands.size();) {
		const uint32_t header = commands[i];
		switch (header >> 30u) {
			case 3: {
				const uint32_t op = (header >> 8u) & 0xffu;
				if (op == Pm4::IT_DISPATCH_DIRECT || op == Pm4::IT_DISPATCH_INDIRECT) return commands.data() + i;
				i += KYTY_PM4_LEN(header);
				break;
			}
			case 2: i += 1; break;
			default: return nullptr;
		}
	}
	return nullptr;
}

// (par-verifica) Los bytes de cada lectura limpia de la traduccion que se verifica (Spec::t_clean_value_hook): su hash.
static thread_local std::vector<SpecVfVal>* t_vf_vals = nullptr;
static void VfCleanValue(uint64_t address, uint64_t bytes, const void* data) {
	if (t_vf_vals == nullptr || data == nullptr || bytes == 0 || bytes > (uint64_t {1} << 20)) return;
	t_vf_vals->push_back({address, bytes, TejRepro::ContentHash(static_cast<const uint8_t*>(data), bytes)});
}

// (corte-anillo) Copias del anillo recopiadas en la entrega del segmento que se verifica ahora (hilo que entrega).
static thread_local uint64_t t_ring_refreshed = 0;
// (corte-anillo) Diferencias de verificacion en segmentos cuyas copias del anillo se recopiaron (la verificacion compara
// con el bloque de la traduccion del trabajador, que apuntaba el contenido viejo: lo que se ENVIA ya es el de ahora).
static std::atomic<uint64_t> g_vf_dif_recopiado {0};

// A chunk's translation stopped where the next chunk begins (Result::stop).
static constexpr char ChunkEnd[] = "chunk end";

// "Work wrote what it read", by the write's kind and what logged it (null: not found).
static const char* WroteWhatItRead(const Spec::EffectsLog::Entry* entry) {
	static constexpr std::array<std::array<const char*, 3>, 2> names {
	    {{"commit: GPU work wrote what it read (normal)", "commit: GPU work wrote what it read (hole)",
	      "commit: GPU work wrote what it read (commit)"},
	     {"commit: a processor write wrote what it read (normal)", "commit: a processor write wrote what it read (hole)",
	      "commit: a processor write wrote what it read (commit)"}}};
	if (entry == nullptr) return "commit: work wrote what it read";
	return names[entry->kind == Spec::EffectsLog::Kind::GpuWrite ? 0 : 1][static_cast<size_t>(entry->source)];
}

Speculation::Translator::Translator(RenderContext& renderer, uint32_t number, int queue_event_id, uint32_t table_mib,
                                    uint32_t shader_mib)
    : index(number), draw(std::make_unique<RenderExecutor>(renderer)), compute(std::make_unique<RenderExecutor>(renderer)),
      executors {draw.get(), compute.get()}, cp(std::make_unique<CommandProcessor>(renderer, queue_event_id)),
      table_upload(std::make_unique<StreamBuffer>(renderer.GetGraphics(), renderer.GetCommandScheduler(), MemoryUsage::Upload,
                                                  uint64_t {table_mib} << 20u,
                                                  AllFlags | vk::BufferUsageFlagBits::eShaderDeviceAddress)),
      shader_upload(std::make_unique<StreamBuffer>(renderer.GetGraphics(), renderer.GetCommandScheduler(),
                                                   MemoryUsage::Upload, uint64_t {shader_mib} << 20u)) {
	draw->ReadCatalogOf(renderer.DefaultRenderExecutor(), 1 + number);
	compute->ReadCatalogOf(renderer.DefaultComputeRenderExecutor(), 1 + number);
}

Speculation::Speculation(RenderContext& renderer)
    : m_renderer(renderer), m_chain(std::make_unique<CommandProcessor>(renderer, 0)),
      m_state(std::make_unique<CommandProcessor>(renderer, 0)) {
	m_state->SetStateOnly(true);
	const auto threads = kyty_local_speculate_mode.load(std::memory_order_relaxed) == 4
	                         ? std::clamp<uint32_t>(kyty_local_speculate_threads.load(std::memory_order_relaxed), 1u,
	                                                static_cast<uint32_t>(Spec::MaxPacketSlots))
	                         : 1u;
	for (uint32_t i = 0; i < threads; ++i) m_translators.push_back(std::make_unique<Translator>(renderer, i));
	m_pass_dedicated = Velo::PaseDedicada(threads);
	// (par-verifica, KYTY_PAR_VERIFICA=1, solo medida) Su traductor: numero = hilos (ranura de paquetes y papel del catalogo
	// propios; la 7 es de la sombra de tej). Con mas de 6 hilos no hay ranura: apagado.
	// (corte-acb) Tambien con KYTY_CORTE_VERIFICA (antes solo KYTY_PAR_VERIFICA creaba el traductor: con KYTY_CORTE_VERIFICA=1
	// sola Verifica() valia 1 pero m_verifier era nulo y no se verificaba nada).
	if (kyty_local_speculate_mode.load(std::memory_order_relaxed) == 4 &&
	    (ParRender::VerificaPedida() || Corte::VerificaEnv() || Corte::VerificaAb())) {
		if (threads <= 6) {
			m_verifier = std::make_unique<Translator>(renderer, threads);
		} else {
			std::printf("[par-verifica] APAGADO: con %u hilos no queda ranura para el traductor de verificacion (6 como mucho)\n",
			            threads);
			std::fflush(stdout);
		}
	}
}

// (envio2) No state pass, no Push: Hand / CommitHanded only.
// (corte-acb) `number`: su ranura de paquetes y papel del catalogo (0 sin el modo 4; con el, el primero libre tras sus
// trabajadores y su verificador); `verify`: su traductor de verificacion en number + 1 (KYTY_CORTE_VERIFICA).
Speculation::Speculation(RenderContext& renderer, int queue_event_id, std::function<void()> wake, uint32_t number, bool verify)
    : m_renderer(renderer), m_chain(std::make_unique<CommandProcessor>(renderer, queue_event_id)),
      m_state(std::make_unique<CommandProcessor>(renderer, queue_event_id)), m_detached_wake(std::move(wake)),
      m_name(Envio3::Mode() != 0 ? "Speculation (envio3, ACB)" : "Speculation (envio2, ACB)") {
	m_queue_event_id = queue_event_id;
	m_max_in_flight  = Envio3::Mode() != 0 ? Envio3::MaxInFlight : 1;
	m_translators.push_back(std::make_unique<Translator>(renderer, number, queue_event_id));
	if (verify) m_verifier = std::make_unique<Translator>(renderer, number + 1, queue_event_id);
	m_detached = std::thread([this] { DetachedRun(); });
}

// (corte-acb3) El modo 4 de una cola de computo: su pasada de estado y sus procesadores sirven a esa cola (su id de
// interrupcion); sus trabajadores en las ranuras libres tras los de la cola grafica y su verificador.
Speculation::Speculation(RenderContext& renderer, ComputeTag, int queue_event_id, uint32_t first_slot, uint32_t workers)
    : m_renderer(renderer), m_chain(std::make_unique<CommandProcessor>(renderer, queue_event_id)),
      m_state(std::make_unique<CommandProcessor>(renderer, queue_event_id)), m_name("Speculation (corte-acb3, ACB)") {
	m_queue_event_id = queue_event_id;
	m_compute        = true;
	m_state->SetStateOnly(true);
	for (uint32_t i = 0; i < std::max<uint32_t>(workers, 1u); ++i)
		m_translators.push_back(std::make_unique<Translator>(renderer, first_slot + i, queue_event_id, 32, 8)); // (ACB pequenas)
}

bool Speculation::TryPush(const Job& job) {
	{
		std::lock_guard lock(m_mutex);
		if (!m_feed) return false;
		if (!m_translators[0]->thread.joinable())
			for (auto& translator: m_translators)
				translator->thread = std::thread([this, worker = translator.get()] { AheadRun(*worker); });
		m_jobs.push_back({job});
		m_jobs.back().pushed_ns = NowNs();
	}
	m_ahead_wake.notify_all();
	return true;
}

bool Speculation::UpdateFeed(bool on) {
	std::lock_guard lock(m_mutex);
	if (on) return m_feed = true;
	if (!m_feed) return false;
	// (Apagado: se sigue alimentando hasta que no quede nada empujado, traducido ni traduciendose.)
	const bool busy = !m_jobs.empty() || !m_ahead.empty() || m_blocked != nullptr ||
	                  std::ranges::any_of(m_translators, [](const auto& t) { return t->translating != 0; });
	if (busy) return true;
	m_feed = false;
	m_log.DropBefore(m_log.End());
	return false;
}

// (tej, KYTY_TEJ F1) The shadow translator: number 7 (packet slot 7, catalog role 8; KYTY_SPECULATE=4 uses 0..threads-1,
// envio2 0), rings of 16 + 8 MiB instead of 64 + 16.
Speculation::Speculation(RenderContext& renderer, ShadowTag, uint32_t number, uint32_t table_mib, uint32_t shader_mib)
    : m_renderer(renderer), m_chain(std::make_unique<CommandProcessor>(renderer, 0)),
      m_state(std::make_unique<CommandProcessor>(renderer, 0)), m_name("Speculation (tej, sombra)") {
	m_translators.push_back(std::make_unique<Translator>(
	    renderer, std::min(number, static_cast<uint32_t>(Spec::MaxPacketSlots - 1)), 0, table_mib, shader_mib));
}

void Speculation::ShadowThreadInit() {
	auto& translator = *m_translators[0];
	RenderContext::SetThreadExecutors(&translator.executors);
	GuestGpu::SetSpeculationThread(true);
	Spec::t_packet_slot = translator.index;
	BcPar::t_reader     = true; // (buffercache-par: lee el indice de BufferCache con cerrojo compartido)
}

Speculation::ShadowOut Speculation::Shadow(const CommandProcessor& start, std::span<const uint32_t> commands,
                                           CommandProcessor& end, const Spec::State* chain) {
	auto&     translator = *m_translators[0];
	const auto t0         = NowNs();
	translator.shadow_chain = chain;
	auto      result     = Translate(translator, start, commands, Pm4Execution {});
	translator.shadow_chain = nullptr;
	const auto t1         = NowNs();
	// (Its packets passed: what the GPU thread retired while it read is destroyed once this is seen, Spec::PacketsPassed.)
	Spec::LeavePackets();
	ShadowOut out;
	out.stop       = result->stop == ChunkEnd ? nullptr : result->stop;
	out.failed     = result->failed;
	out.holes      = static_cast<uint32_t>(result->holes.size());
	out.progressed = result->progressed;
	out.translate_ns = t1 - t0;
	if (Spec::t_shadow_end_hook != nullptr) Spec::t_shadow_end_hook(&result->state); // (tej F1d)
	end.CopyStateFrom(*result->end_state, false);
	// (Never submitted: its command buffers discarded, its rings' and executors' pending work freed before the next.)
	Finish(std::move(result), 0);
	m_hole_reasons.clear(); // (Finish counts them for a report this translator never prints)
	return out;
}

void Speculation::DetachedRun() {
	LocalPlatform::SetThreadName("Kyty.Acb2");
	// (Off the GPU thread's CPUs, as the speculation's threads: it goes on meanwhile.)
	LocalPlatform::AvoidCpuList(std::getenv("KYTY_RENDER_CPUS"));
	auto& translator = *m_translators[0];
	// (Its Vulkan calls go to the driver as they are made, no recording stream: its recorder is its own.)
	RenderContext::SetThreadExecutors(&translator.executors);
	GuestGpu::SetSpeculationThread(true);
	Spec::t_packet_slot = translator.index;
	BcPar::t_reader     = true; // (buffercache-par: hilo lector del indice de BufferCache)
	Spec::t_track_values = true; // (corte-limpias: its clean reads' bytes, compared at the commit)
	Envio2::t_acb2      = true; // (traduccion-mt2: espera el mismo a las etiquetas de la CPU)
	std::unique_lock lock(m_detached_mutex);
	for (;;) {
		m_detached_job_cv.wait(lock, [&] { return m_detached_quit || !m_detached_jobs.empty(); });
		if (m_detached_quit) return;
		// (In the order handed: the GPU thread commits each queue's head; one handed later waits less.)
		auto job = std::move(m_detached_jobs.front());
		m_detached_jobs.pop_front();
		lock.unlock();
		// (Its start state is its own: Hand copied it.)
		const auto start  = NowNs();
		auto       result = Translate(translator, *job.start, job.commands, job.execution);
		result->serial    = job.serial;
		if (m_verifier) result->v_commands = job.commands; // (corte-acb: KYTY_CORTE_VERIFICA tambien en las ACB)
		// (envio3) What the GPU thread did since it was handed is checked, not only since its translation began: the
		// log keeps it (m_in_flight). ENVIO2 alone kept the translation's start, as before.
		if (Envio3::Mode() != 0) result->effects_from = std::min(result->effects_from, job.effects_from);
		Envio2::Add(Envio2::g_totals.acb2_ns, NowNs() - start);
		lock.lock();
		m_detached_starts.push_back(std::move(job.start));
		m_detached_results.push_back(std::move(result));
		lock.unlock();
		m_detached_done_cv.notify_all();
		if (m_detached_wake) m_detached_wake(); // (the GPU thread may sleep with the submission blocked)
		lock.lock();
	}
}

bool Speculation::Hand(uint64_t serial, const CommandProcessor& cp, std::span<const uint32_t> commands,
                       const Pm4Execution& execution) {
	if (Full() || !DetachedOn()) return false;
	if (std::ranges::any_of(m_in_flight, [&](const Flying& f) { return f.serial == serial; })) return false;
	uint64_t effects_from = 0;
	{
		std::lock_guard lock(m_mutex);
		// (Nothing in flight: what the normal translation logged so far is needed by no result.)
		if (m_in_flight.empty()) m_log.DropBefore(m_log.End());
		effects_from = m_log.End();
	}
	Envio3::NoteDepth(m_in_flight.size() + 1);
	m_in_flight.push_back({serial, effects_from});
	{
		std::lock_guard lock(m_detached_mutex);
		DetachedJob job;
		if (!m_detached_starts.empty()) {
			job.start = std::move(m_detached_starts.back());
			m_detached_starts.pop_back();
		} else {
			job.start = std::make_unique<CommandProcessor>(m_renderer, m_queue_event_id);
		}
		job.start->CopyStateFrom(cp, false);
		job.serial       = serial;
		job.commands     = commands;
		job.execution    = execution;
		job.effects_from = effects_from;
		m_detached_jobs.push_back(std::move(job));
	}
	m_detached_job_cv.notify_one();
	return true;
}

void Speculation::Landed(uint64_t serial) {
	std::erase_if(m_in_flight, [&](const Flying& f) { return f.serial == serial; });
	// (What no result in flight began before is dropped.)
	std::lock_guard lock(m_mutex);
	auto            oldest = m_log.End();
	for (const auto& f: m_in_flight) oldest = std::min(oldest, f.effects_from);
	m_log.DropBefore(oldest);
}

Speculation::Outcome Speculation::CommitHanded(uint64_t serial, CommandProcessor& cp, Pm4Execution& execution,
                                               uint64_t& waited_ns) {
	EXIT_IF(!std::ranges::any_of(m_in_flight, [&](const Flying& f) { return f.serial == serial; }));
	std::unique_ptr<Result> result;
	{
		std::unique_lock lock(m_detached_mutex);
		waited_ns       = 0;
		const auto mine = [&] {
			return std::ranges::find_if(m_detached_results, [&](const auto& r) { return r->serial == serial; });
		};
		if (mine() == m_detached_results.end()) {
			const auto start = NowNs();
			Envio2::g_render_waiting.fetch_add(1, std::memory_order_relaxed); // (traduccion-mt2: Acb2 deja de esperar)
			m_detached_done_cv.wait(lock, [&] { return mine() != m_detached_results.end(); });
			Envio2::g_render_waiting.fetch_sub(1, std::memory_order_relaxed);
			waited_ns = NowNs() - start;
		}
		const auto found = mine();
		result           = std::move(*found);
		m_detached_results.erase(found);
	}
	Envio2::t_commit_acb = true; // (orden-acb: its holes' labels are its own, never held)
	const auto outcome   = Commit(std::move(result), cp, execution);
	Envio2::t_commit_acb = false;
	if (outcome == Outcome::Blocked) {
		m_detached_blocked.push_back(std::move(m_blocked)); // (still in flight: its effects are kept)
		return outcome;
	}
	Landed(serial);
	return outcome;
}

bool Speculation::Ready(uint64_t serial) {
	std::lock_guard lock(m_detached_mutex);
	return std::ranges::any_of(m_detached_results, [&](const auto& r) { return r->serial == serial; });
}

bool Speculation::Uncommitted() const noexcept {
	return std::ranges::any_of(m_in_flight, [&](const Flying& f) { return !BlockedHanded(f.serial); });
}

bool Speculation::BlockedHanded(uint64_t serial) const noexcept {
	return std::ranges::any_of(m_detached_blocked, [&](const auto& r) { return r->serial == serial; });
}

Speculation::Outcome Speculation::ResumeHanded(uint64_t serial, CommandProcessor& cp, Pm4Execution& execution) {
	const auto found = std::ranges::find_if(m_detached_blocked, [&](const auto& r) { return r->serial == serial; });
	EXIT_IF(found == m_detached_blocked.end());
	auto result = std::move(*found);
	m_detached_blocked.erase(found);
	Envio2::t_commit_acb = true; // (orden-acb)
	const auto outcome   = Continue(std::move(result), cp, execution);
	Envio2::t_commit_acb = false;
	if (outcome == Outcome::Blocked) {
		m_detached_blocked.push_back(std::move(m_blocked));
		return outcome;
	}
	Landed(serial);
	return outcome;
}

Speculation::~Speculation() {
	if (m_detached.joinable()) {
		{
			std::lock_guard lock(m_detached_mutex);
			m_detached_quit = true;
		}
		m_detached_job_cv.notify_all();
		m_detached.join();
		for (auto& result: m_detached_results) m_renderer.GetCommandScheduler().DestroyRecorder(std::move(result->recorder));
		for (auto& result: m_detached_blocked) m_renderer.GetCommandScheduler().DestroyRecorder(std::move(result->recorder));
	}
	{
		std::lock_guard lock(m_mutex);
		m_quit = true;
	}
	m_ahead_wake.notify_all();
	for (auto& translator: m_translators)
		if (translator->thread.joinable()) translator->thread.join();
	auto& scheduler = m_renderer.GetCommandScheduler();
	if (m_blocked) scheduler.DestroyRecorder(std::move(m_blocked->recorder));
	for (auto& result: m_ahead) scheduler.DestroyRecorder(std::move(result->recorder));
	for (auto& translator: m_translators)
		for (auto& result: translator->free) scheduler.DestroyRecorder(std::move(result->recorder));
	if (m_verifier) // (par-verifica)
		for (auto& result: m_verifier->free) scheduler.DestroyRecorder(std::move(result->recorder));
}

Speculation::Epochs Speculation::CurrentEpochs() const {
	auto& resources = m_renderer.GetGpuResources();
	auto& textures  = m_renderer.GetTextureCache();
	return {m_renderer.GetBufferCache().RegistrationEpoch(), textures.ResolutionEpoch(), resources.MappingEpoch()};
}

Speculation::Outcome Speculation::TranslateAndCommit(CommandProcessor& cp, uint64_t serial,
                                                     std::span<const uint32_t> commands, Pm4Execution& execution) {
	auto result    = Translate(*m_translators[0], cp, commands, execution);
	result->serial = serial;
	return Commit(std::move(result), cp, execution);
}

Speculation::Outcome Speculation::Resume(CommandProcessor& cp, Pm4Execution& execution) {
	return Continue(std::move(m_blocked), cp, execution);
}

void Speculation::Push(const Job& job) {
	{
		std::lock_guard lock(m_mutex);
		if (!m_translators[0]->thread.joinable())
			for (auto& translator: m_translators)
				translator->thread = std::thread([this, worker = translator.get()] { AheadRun(*worker); });
		m_jobs.push_back({job});
		m_jobs.back().pushed_ns = NowNs();
		if (!m_compute) ParRender::g_inflight.fetch_add(1, std::memory_order_acq_rel); // (par-render)
	}
	m_ahead_wake.notify_all();
}

void Speculation::Done(uint64_t serial, const CommandProcessor& cp) {
	std::lock_guard lock(m_mutex);
	while (!m_jobs.empty() && m_jobs.front().job.serial <= serial) {
		// (Its records' writes are made: what read through them reads memory.)
		for (auto& chunk: m_jobs.front().chunks)
			if (auto record = std::move(chunk.record)) {
				Unlink(record.get(), nullptr);
				Retire(std::move(record));
			}
		m_jobs.pop_front();
		if (!m_compute) ParRender::g_inflight.fetch_sub(1, std::memory_order_acq_rel); // (par-render)
	}
	if (m_compute) {
		// (corte-acb3) ~70 ACB/fot: el estado solo se copia cuando la pasada lo necesitara (rota, o detras del render);
		// si la pasada ya paso esta ACB sigue su propia cadena (CommitReady compara el estado al entregar). Y el registro
		// de efectos se recorta aqui tambien (lo que ninguna traduccion en vuelo empezo antes): sin entregas no crece.
		auto oldest = m_log.End();
		for (const auto& ahead: m_ahead) oldest = std::min(oldest, ahead->effects_from);
		for (const auto& translator: m_translators)
			if (translator->translating != 0 && translator->current != nullptr)
				oldest = std::min(oldest, translator->current->effects_from);
		if (m_blocked) oldest = std::min(oldest, m_blocked->effects_from);
		m_log.DropBefore(oldest);
		if (!m_broken && m_state_serial >= serial) {
			m_done_serial = std::max(m_done_serial, serial);
			if (!m_jobs.empty()) m_ahead_wake.notify_all();
			return;
		}
	}
	m_done_serial = serial;
	if (!m_done_state) m_done_state = std::make_unique<CommandProcessor>(m_renderer, m_queue_event_id);
	m_done_state->CopyStateFrom(cp, false);
	// (par-render: with nothing pushed - an A window - the workers have nothing to do; they resync when one comes, Push.)
	if (!m_jobs.empty()) m_ahead_wake.notify_all();
}

void Speculation::ResyncStatePass() {
	if (m_state_busy || m_done_serial == 0) return;
	// (It cannot follow, and the GPU thread did that submission; or it is behind the GPU thread.)
	if (m_broken ? m_done_serial >= m_broken_at : m_state_serial < m_done_serial) {
		m_state->CopyStateFrom(*m_done_state, false);
		m_state_serial = m_done_serial;
		m_broken       = false;
	}
}

bool Speculation::StatePass(const Job& job, uint64_t which) {
	if (job.reset) m_state->Reset();
	if (job.kind != Job::Kind::Graphics) return job.kind == Job::Kind::Flip; // (a flip preparation leaves the state as it is)
	m_state->ResetDeCe();
	m_state->SetFlip({});
	const bool shadow_only = ParRender::ShadowOnly(); // (sombras-hilo, KYTY_SOMBRAS_HILO=3)
	// (par-trozo, KYTY_PAR_TROZO_RAMPA=N, 8-128, in KYTY_CONVAR_AB windows; 0/off: as before) A command buffer's first
	// chunk N draws, each next one twice the one before up to ChunkWorkSize(): the first translation of a just-pushed
	// command buffer - the one the GPU thread catches up with and waits for - is done sooner. Where a chunk ends does
	// not change what is translated (any KYTY_SPECULATE_CHUNK cuts the same packets the same way, in order).
	const uint32_t full = shadow_only ? ParRender::ShadowChunkMax : ChunkWorkSize();
	uint32_t       size = full;
	if (!shadow_only) {
		static std::atomic<int>* ramp_slot = nullptr; // (the state pass: one thread at a time)
		// (adelanta, 12-14) Por entorno tambien, y 16 por defecto en el modo 4 (=0 lo quita): log 20261214-055251-490,
		// esperas al primer trozo 1.00 ms/fot (2.0/fot) con trozos de 128 draws; la ventana A/B, si la hay, manda.
		static const int ramp_env = [] {
			const char* v = std::getenv("KYTY_PAR_TROZO_RAMPA");
			return v != nullptr ? static_cast<int>(std::strtol(v, nullptr, 10)) : 16;
		}();
		const int ramp_ab = AbInterruptores::Cached(ramp_slot, "KYTY_PAR_TROZO_RAMPA");
		const int ramp    = ramp_ab > 0 ? ramp_ab : ramp_env;
		if (ramp > 0) size = std::min<uint32_t>(full, static_cast<uint32_t>(std::clamp(ramp, 8, 128)));
	}
	// (par-ligero) A light one: no boundaries, one chunk, the whole of it, for its record only (not for the workers).
	// (corte-acb3) Una ACB: un solo trozo, entera, para un trabajador (son pequenas: ~0.05 ms de traduccion).
	if (job.light || job.whole || m_compute) m_state->SetChunking(0); // (par-entera: whole, one chunk, for a worker)
	else m_state->SetChunking(size, shadow_only);
	// (corte-par, KYTY_CORTE_PAR=1, local/corte.h) Chunks end at the safe cut points too (C1); a chunk goes to a worker
	// only when its segment is safe and big (>= Corte::MinWork). Which chunk goes where is a cost decision only: a worker
	// chunk is committed through the same validation as any mode-4 chunk (C3/C4), so a misclassified one is not wrong.
	const bool corte = Corte::ParOn() && !shadow_only && !job.light && !job.whole && !m_compute;
	static Corte::PlanOut plan; // (the state pass: one thread at a time, m_state_busy)
	if (corte) {
		Corte::Plan(job.commands, job.reset, plan);
		m_state->SetChunkCuts(plan.cuts.data(), static_cast<uint32_t>(plan.cuts.size()));
		(plan.big ? Corte::gp.dcb_big : Corte::gp.dcb_small).fetch_add(1, std::memory_order_relaxed);
		bool p1_big = false, p2_any = false; // (corte-par2)
		for (const auto& sg: plan.segs) {
			const bool w = sg.safe && sg.work >= Corte::MinWork();
			if (w && sg.work >= Corte::Par1Min()) p1_big = true;
			if (w && sg.work < Corte::Par1Min()) {
				p2_any = true;
				Corte::gp.p2_seg.fetch_add(1, std::memory_order_relaxed);
				Corte::gp.p2_work.fetch_add(sg.work, std::memory_order_relaxed);
			}
			(w ? Corte::gp.seg_worker : Corte::gp.seg_render).fetch_add(1, std::memory_order_relaxed);
			(w ? Corte::gp.work_worker : Corte::gp.work_render).fetch_add(sg.work, std::memory_order_relaxed);
		}
		if (p2_any && !p1_big) Corte::gp.p2_dcb.fetch_add(1, std::memory_order_relaxed); // (empujada solo por PAR2)
	}
	// (par-expo) The DCB with the exposure chain: every chunk of it to the GPU thread, in order (local/par-render.h).
	const bool expo_main = !m_compute && !job.light && ParRender::ExposureMain() && HoldsExposureChain(job.commands);
	if (expo_main) ParRender::g_expo_dcb.fetch_add(1, std::memory_order_relaxed);
	Pm4Execution execution;
	for (;;) {
		// A chunk from here: where it starts, and its record, which reads through the one before while that is not done.
		Chunk chunk;
		const uint32_t first_work = m_state->ChunkTotal(); // (corte-par: the chunk's first draw/dispatch index)
		// (velo) The chunk's start state from the pool (AheadRun gives it back after its translation): no new 48 KiB+
		// processor zeroed and freed per chunk on the pass, which the workers' first chunks wait for.
		const auto prep_t0 = NowNs();
		{
			std::lock_guard lock(m_mutex);
			if (!m_free_starts.empty()) {
				chunk.start = std::move(m_free_starts.back());
				m_free_starts.pop_back();
			}
		}
		if (chunk.start) Velo::g_pool_hit.fetch_add(1, std::memory_order_relaxed);
		else {
			chunk.start = std::make_unique<CommandProcessor>(m_renderer, m_queue_event_id);
			Velo::g_pool_new.fetch_add(1, std::memory_order_relaxed);
		}
		chunk.start->CopyStateFrom(*m_state, false);
		Velo::g_pass_prep_ns.fetch_add(NowNs() - prep_t0, std::memory_order_relaxed);
		Velo::g_pass_chunks.fetch_add(1, std::memory_order_relaxed);
		chunk.at = execution;
		{
			std::lock_guard lock(m_mutex);
			chunk.record = TakeRecord();
			if (const auto* entry = EntryOf(job.serial); entry != nullptr && !entry->chunks.empty())
				chunk.record->previous = entry->chunks.back().record.get();
			else if (const auto* before = EntryOf(job.serial - 1); before != nullptr && !before->chunks.empty())
				chunk.record->previous = before->chunks.back().record.get();
			m_pass_record = chunk.record.get();
		}
		chunk.record->Inherit(); // (a copy's source the records before it write is not read: Spec::State::Resolve)
		Spec::t_record       = chunk.record.get();
		const auto processed = m_state->Process(execution, job.commands);
		Spec::t_record       = nullptr;
		const bool boundary  = processed != Pm4ProcessResult::Complete && m_state->TakeBoundary();
		chunk.end            = execution;
		chunk.last           = !boundary;
		if (shadow_only) { // (sombras-hilo) only the depth-only chunks go to the workers
			chunk.worker = m_state->ChunkClass() == 1;
			(chunk.worker ? ParRender::g_tramos_sombra : ParRender::g_tramos_otros).fetch_add(1, std::memory_order_relaxed);
		}
		if (corte) { // (corte-par) the segment the chunk starts in (C1: it does not leave it)
			const auto it = std::upper_bound(plan.segs.begin(), plan.segs.end(), first_work,
			                                 [](uint32_t w, const Corte::Segment& sg) { return w < sg.first; });
			const bool w  = it != plan.segs.begin() && std::prev(it)->safe && std::prev(it)->work >= Corte::MinWork();
			chunk.worker  = w;
			chunk.cat     = w && std::prev(it)->work < Corte::Par1Min() ? 1 : 0; // (corte-par2)
			if (chunk.cat != 0) Corte::gp.p2_trozos.fetch_add(1, std::memory_order_relaxed);
			(w ? Corte::gp.trozos_worker : Corte::gp.trozos_render).fetch_add(1, std::memory_order_relaxed);
		}
		if (job.light) chunk.worker = false; // (par-ligero)
		if (m_compute) chunk.worker = true;   // (corte-acb3)
		if (expo_main) {
			chunk.worker = false;
			ParRender::g_expo_trozos.fetch_add(1, std::memory_order_relaxed);
		}
		std::lock_guard lock(m_mutex);
		m_pass_record = nullptr;
		// (Not followed: what is not passed is translated the normal way.)
		auto*      entry    = EntryOf(job.serial);
		const bool followed = processed == Pm4ProcessResult::Complete || boundary;
		if (entry != nullptr && which == m_pass && followed) {
			if (boundary && size < full) ++m_ramp_chunks; // (par-trozo)
			if (entry->chunks.empty() && !m_compute && entry->pushed_ns != 0) { // (adelanta)
				Velo::g_cut0_ns.fetch_add(NowNs() - entry->pushed_ns, std::memory_order_relaxed);
				Velo::g_cut0_n.fetch_add(1, std::memory_order_relaxed);
			}
			entry->pass = which;
			entry->chunks.push_back(std::move(chunk));
			m_ahead_wake.notify_all();
		} else {
			Unlink(chunk.record.get(), nullptr);
			Retire(std::move(chunk.record));
		}
		if (!boundary || entry == nullptr || which != m_pass) {
			m_state->SetChunking(0);
			return followed && entry != nullptr;
		}
		if (size < full) m_state->SetChunkEvery(size = std::min(full, size * 2)); // (par-trozo)
	}
}

const Spec::State* Speculation::RecordOf(uint64_t serial, uint32_t chunk) {
	const auto* entry = EntryOf(serial);
	return entry != nullptr && chunk < entry->chunks.size() ? entry->chunks[chunk].record.get() : nullptr;
}

Speculation::Entry* Speculation::EntryOf(uint64_t serial) {
	for (auto& entry: m_jobs)
		if (entry.job.serial == serial) return &entry;
	return nullptr;
}

void Speculation::Unlink(const Spec::State* from, const Spec::State* to) {
	const auto relink = [&](Spec::State& state) {
		if (state.previous.load(std::memory_order_relaxed) == from) state.previous = to;
	};
	for (auto& ahead: m_ahead) relink(ahead->state);
	for (auto& translator: m_translators)
		if (translator->current != nullptr) relink(translator->current->state);
	for (auto& entry: m_jobs)
		for (auto& chunk: entry.chunks)
			if (chunk.record) relink(*chunk.record);
	if (m_pass_record != nullptr) relink(*m_pass_record);
}

uint64_t Speculation::Horizon() const {
	uint64_t horizon = UINT64_MAX;
	for (const auto& translator: m_translators)
		if (translator->since != 0) horizon = std::min(horizon, translator->since);
	return horizon;
}

std::unique_ptr<Spec::State> Speculation::TakeRecord() {
	const auto horizon = Horizon();
	for (auto it = m_retired_records.begin(); it != m_retired_records.end(); ++it)
		if (it->first < horizon) {
			auto record = std::move(it->second);
			m_retired_records.erase(it);
			record->Clear();
			return record;
		}
	return std::make_unique<Spec::State>();
}

void Speculation::Retire(std::unique_ptr<Spec::State> record) {
	m_retired_records.emplace_back(++m_clock, std::move(record));
}

void Speculation::AheadRun(Translator& translator) {
	LocalPlatform::SetThreadName("Kyty.Speculation");
	// (Off the GPU thread's CPUs: it commits what they translate, and waits for it.)
	LocalPlatform::AvoidCpuList(std::getenv("KYTY_RENDER_CPUS"));
	// (Its Vulkan calls go to the driver as they are made, no recording stream: what they name is alive then.)
	RenderContext::SetThreadExecutors(&translator.executors);
	GuestGpu::SetSpeculationThread(true);
	Spec::t_packet_slot = translator.index;
	BcPar::t_reader     = true; // (buffercache-par: hilo lector del indice de BufferCache)
	// (modo4-verifica, 12-14) CAUSA de parpadeos del modo 4: 11dc4bf20 puso esto solo en DetachedRun (hilo Kyty.Acb2), no
	// aqui: los trabajadores del modo 4 no guardaban el hash de sus lecturas limpias (State::clean_vals vacio), asi que
	// CorteLimpias::Check no comprobaba nada en la entrega y los V#/T#/S#, datos de usuario, tablas de registros y
	// constantes que la CPU del juego reescribe entre la traduccion y la entrega se entregaban con los bytes viejos.
	Spec::t_track_values = true;
	std::unique_lock lock(m_mutex);
	for (;;) {
		Entry*   pass       = nullptr;
		Entry*   work       = nullptr;
		uint32_t work_chunk = 0;
		m_ahead_wake.wait(lock, [&] {
			if (m_quit) return true;
			ResyncStatePass();
			// (velo2) With a dedicated pass worker (index 0) the pass never waits behind a chunk translation: it begins
			// as soon as the DCB is pushed (start delay); the other workers only translate chunks.
			const bool may_pass = !m_pass_dedicated || translator.index == 0;
			const bool may_work = !m_pass_dedicated || translator.index != 0;
			pass = may_pass && !m_state_busy && !m_broken ? EntryOf(m_state_serial + 1) : nullptr;
			work = nullptr;
			if (pass == nullptr && may_work)
				for (auto& entry: m_jobs) {
					if (entry.pass != m_pass || entry.job.serial <= m_done_serial) continue;
					for (uint32_t c = 0; c < entry.chunks.size() && work == nullptr; ++c)
						if (!entry.chunks[c].taken && entry.chunks[c].worker && !Taken(entry.job.serial, c)) {
							work       = &entry;
							work_chunk = c;
						}
					if (work != nullptr) break;
				}
			return pass != nullptr || work != nullptr;
		});
		if (m_quit) return;
		if (pass != nullptr) {
			// The state pass of the next submission (one thread at a time; the state it starts from goes to it, and its
			// record, which reads through the one before while that is not done).
			m_state_busy     = true;
			translator.since = ++m_clock;
			const auto job   = pass->job;
			const auto which = m_pass;
			// (Chunks of an earlier pass over it go: what read through their records reads memory.)
			for (auto& chunk: pass->chunks)
				if (auto record = std::move(chunk.record)) {
					Unlink(record.get(), nullptr);
					Retire(std::move(record));
				}
			pass->chunks.clear();
			const auto pushed_ns = pass->pushed_ns; // (velo)
			lock.unlock();
			const auto pass_t0   = NowNs();
			AcbDiag::WorkerBegin(m_compute, translator.index, job.serial, 0, true); // (acb-diag (d))
			const bool followed = StatePass(job, which);
			AcbDiag::WorkerEnd(m_compute, translator.index);
			if (!m_compute) { // (velo: la cola grafica)
				const auto pass_t1 = NowNs();
				Velo::g_pass_ns.fetch_add(pass_t1 - pass_t0, std::memory_order_relaxed);
				Velo::g_pass_dcb.fetch_add(1, std::memory_order_relaxed);
				if (pushed_ns != 0 && pass_t0 > pushed_ns) Velo::g_push_pass_ns.fetch_add(pass_t0 - pushed_ns, std::memory_order_relaxed);
			}
			lock.lock();
			translator.since = 0;
			m_state_busy     = false;
			if (!followed) {
				m_broken    = true;
				m_broken_at = job.serial;
			}
			if (which == m_pass) m_state_serial = job.serial;
			m_ahead_wake.notify_all();
			continue;
		}
		// A translation, from the state the pass gave it (with the pending writes of the one before when it is done).
		auto& chunk                  = work->chunks[work_chunk];
		chunk.taken                  = true;
		translator.translating       = work->job.serial;
		translator.translating_chunk = work_chunk;
		translator.since             = ++m_clock; // (before `previous` can be retired: it is not reused meanwhile)
		const auto         job       = work->job;
		const auto         which     = work->pass;
		const uint8_t      cat       = chunk.cat; // (corte-par2)
		auto               start     = std::move(chunk.start);
		const Pm4Execution at        = chunk.at;
		const auto         stop      = chunk.last ? std::optional<Pm4Execution> {} : std::optional {chunk.end};
		// The chunk before it: its translation not committed yet, else the pass's record of it.
		const auto* before_entry = work_chunk > 0 ? work : EntryOf(job.serial - 1);
		const auto  before_serial = work_chunk > 0 ? job.serial : job.serial - 1;
		const auto  before_chunk  = work_chunk > 0 ? work_chunk - 1
		                            : before_entry != nullptr && !before_entry->chunks.empty()
		                                ? static_cast<uint32_t>(before_entry->chunks.size() - 1)
		                                : UINT32_MAX;
		const Result* previous = nullptr;
		for (const auto& ahead: m_ahead)
			if (ahead->serial == before_serial && ahead->chunk == before_chunk && ahead->pass == which) previous = ahead.get();
		if (work_chunk == 0) {
			m_start_delay_ns += NowNs() - work->pushed_ns;
			++m_started;
			if (job.whole) m_ent_start_ns += NowNs() - work->pushed_ns, ++m_ent_started; // (par-entera, under m_mutex)
		}
		const Spec::State* record = RecordOf(before_serial, before_chunk);
		const bool         blind  = previous == nullptr && record == nullptr && job.serial > m_done_serial + 1;
		lock.unlock();
		const auto began  = NowNs();
		const auto ccd    = ParCcd::Begin(began); // (par-ccd)
		AcbDiag::WorkerBegin(m_compute, translator.index, job.serial, work_chunk, false); // (acb-diag (d))
		auto       result = Translate(translator, *start, job.commands, at, previous, record, stop ? &*stop : nullptr);
		AcbDiag::WorkerEnd(m_compute, translator.index);
		ParCcd::End(ccd, NowNs());
		result->serial = job.serial;
		result->chunk  = work_chunk;
		result->pass   = which;
		result->blind  = blind;
		result->whole  = job.whole; // (par-entera)
		result->cat    = cat;       // (corte-par2)
		Spec::LeavePackets();
		lock.lock();
		if (start && m_free_starts.size() < 64) m_free_starts.push_back(std::move(start)); // (velo: pool, state pass)
		{
			const auto took = NowNs() - began;
			const auto ms   = took / 1000000.0;
			++m_durations[ms < 0.5 ? 0 : ms < 1 ? 1 : ms < 2 ? 2 : ms < 4 ? 3 : ms < 8 ? 4 : 5];
			m_longest_ns = std::max(m_longest_ns, took);
		}
		translator.translating = 0;
		m_ahead.push_back(std::move(result));
		m_ahead_wake.notify_all();
	}
}

Speculation::Outcome Speculation::CommitReady(CommandProcessor& cp, const Job& job, uint32_t chunk, Pm4Execution& execution,
                                              std::optional<Pm4Execution>& end) {
	std::unique_ptr<Result> result;
	bool                    waited_pass = false; // (espera-pase)
	{
		const auto lock_t0 = NowNs(); // (velo2: lo que el render espera al cerrojo de los trabajadores)
		std::unique_lock lock(m_mutex);
		if (!m_compute) Velo::g_cr_lock_ns.fetch_add(NowNs() - lock_t0, std::memory_order_relaxed);
		// Where the chunk ends (the rest of it the normal way, up to there, when there is none for it or its commit
		// stops).
		const auto chunk_end = [&] {
			end.reset();
			if (const auto* entry = EntryOf(job.serial);
			    entry != nullptr && entry->pass == m_pass && chunk < entry->chunks.size() && !entry->chunks[chunk].last)
				end = entry->chunks[chunk].end;
		};
		// The normal way: the speculation's threads do not begin it, nor, its end unknown, any chunk of it after it.
		const auto take = [&] {
			chunk_end();
			const auto taken = end ? chunk : UINT32_MAX;
			if (job.serial > m_taken || (job.serial == m_taken && taken > m_taken_chunk)) {
				m_taken       = job.serial;
				m_taken_chunk = taken;
			}
		};
		for (;;) {
			// (Those of chunks before it, taken the normal way since, or of a state pass that went wrong.)
			for (size_t i = 0; i < m_ahead.size();) {
				if ((m_ahead[i]->serial > job.serial || (m_ahead[i]->serial == job.serial && m_ahead[i]->chunk >= chunk)) &&
				    m_ahead[i]->pass == m_pass) {
					++i;
					continue;
				}
				auto dropped = std::move(m_ahead[i]);
				m_ahead.erase(m_ahead.begin() + static_cast<ptrdiff_t>(i));
				lock.unlock();
				const auto drop_t0 = NowNs(); // (velo2: traducciones tiradas)
				Finish(std::move(dropped), 0);
				if (!m_compute) Velo::g_cr_drop_ns.fetch_add(NowNs() - drop_t0, std::memory_order_relaxed),
				                Velo::g_cr_drop_n.fetch_add(1, std::memory_order_relaxed);
				lock.lock();
				i = 0;
			}
			const auto found = std::ranges::find_if(m_ahead, [&](const auto& ahead) {
				return ahead->serial == job.serial && ahead->chunk == chunk;
			});
			if (found != m_ahead.end()) {
				result = std::move(*found);
				m_ahead.erase(found);
				break;
			}
			// Being translated: its result (the normal translation would write what tells the guest the command
			// buffer is done, which it may then reuse under the speculation's thread). Not begun: this thread translates
			// it the normal way, the speculation's threads do not begin it.
			const auto translating = [&] {
				return std::ranges::any_of(m_translators, [&](const auto& translator) {
					return translator->translating == job.serial && translator->translating_chunk == chunk;
				});
			};
			// (corte-lote) What the render carried goes before it waits for a worker: that worker may wait for the GPU to
			// finish a ring of its own fenced with the carried tick (Finish: last_tick), which only that submission signals.
			const auto flush_carried = [&] {
				auto& scheduler = m_renderer.GetCommandScheduler();
				if (scheduler.Carried() == 0) return false;
				lock.unlock();
				scheduler.FlushDeferred();
				lock.lock();
				return scheduler.Carried() == 0; // (never loops: FlushDeferred submits whenever something is carried)
			};
			if (translating()) {
				if (flush_carried()) continue;
				++m_waits_for_ahead;
				const auto waited = NowNs();
				m_ahead_wake.wait(lock, [&] { return !translating(); });
				m_wait_ns += NowNs() - waited;
				if (m_compute) m_c_waits.fetch_add(1, std::memory_order_relaxed),
				               m_c_wait_ns.fetch_add(NowNs() - waited, std::memory_order_relaxed); // (corte-acb3)
				if (chunk == 0) ++m_waits_first, m_wait_first_ns += NowNs() - waited; // (par-trozo)
				if (const auto* e = chunk == 0 ? EntryOf(job.serial) : nullptr; e != nullptr && e->job.whole)
					++m_ent_waits, m_ent_wait_ns += NowNs() - waited; // (par-entera)
				continue;
			}
			// (espera-pase, KYTY_PAR_ESPERA_PASE: local/espera-pase.h) Not cut by the state pass yet, and the pass is on this
			// submission or the next it will begin is this one: wait for it to cut this chunk (bounded, once), then the
			// usual way. (12-13b) entry->pass is only set when the pass pushes its FIRST chunk, so with none cut yet - the
			// render caught up with the game, the DCB just pushed - it still held the pass before (0): the old condition
			// never matched (log 20261213-195854-823: 1.08 whole tails/frame, 0.00 waits). The pass behind (on an earlier
			// DCB the render already did) or broken at one before (the render did it: Done) resyncs to this one too.
			if (!waited_pass && !m_compute && EsperaPase::On()) { // (corte-acb3: las ACB nunca esperan a la pasada)
				ResyncStatePass();
				const auto* entry     = EntryOf(job.serial);
				const bool  resync_ok = !(m_broken && m_done_serial < m_broken_at);
				const bool  reachable = entry != nullptr && resync_ok && m_state_serial < job.serial &&
				                       (m_state_serial + 1 == job.serial || m_done_serial + 1 == job.serial);
				if (reachable && (entry->pass != m_pass || chunk >= entry->chunks.size())) {
					if (flush_carried()) continue;
					waited_pass = true;
					++m_ep_waits;
					m_ahead_wake.notify_all(); // (a worker idle on a pass it could not begin before: it resyncs now)
					const auto t0  = NowNs();
					const bool cut = m_ahead_wake.wait_for(lock, std::chrono::nanoseconds(EsperaPase::PlazoNs()), [&] {
						const auto* e = EntryOf(job.serial);
						return m_quit || e == nullptr || (e->pass == m_pass && chunk < e->chunks.size()) ||
						       m_state_serial >= job.serial || (m_broken && m_done_serial < m_broken_at);
					});
					m_ep_wait_ns += NowNs() - t0;
					++(cut ? m_ep_hits : m_ep_timeouts);
					continue;
				}
			}
			// (espera-pase, medida) Why a chunk was not cut when the render got to it.
			{
				const auto* entry = EntryOf(job.serial);
				const int   why   = entry == nullptr                                        ? 4
				                    : m_broken && m_done_serial < m_broken_at              ? 3
				                    : m_state_serial >= job.serial                         ? 4
				                    : m_state_serial + 1 < job.serial                      ? 2
				                    : entry->pass != m_pass || entry->chunks.empty()       ? 0
				                                                                           : 1;
				++m_ep_why[why];
				if (chunk == 0) ++m_ep_first;
				// (corte-acb, medida) Causa fina para [corte-acb]: un trozo del render por plan (no es de un trabajador) o
				// una pasada hecha sin ese trozo, separados de "sin entrada".
				m_last_miss = entry == nullptr                                         ? CorteAcb::MissNoEntry
				              : why == 3                                               ? CorteAcb::MissPassBroken
				              : why == 0 || why == 1 || why == 2                       ? CorteAcb::MissPassLate
				              : entry->pass == m_pass && chunk < entry->chunks.size() && !entry->chunks[chunk].worker
				                  ? CorteAcb::MissRenderSeg
				                  : CorteAcb::MissNoChunk;
			}
			take();
			++(end ? m_ep_chunk : m_ep_tail);
			++m_ahead_misses;
			return Outcome::None;
		}
		if (!cp.SameState(*result->start_state) || !CommandProcessor::SamePosition(execution, result->start_at)) {
			// From another state or place: the state pass went wrong (what began from it goes); it goes on from the state
			// after this submission (Done), which is translated on the normal way.
			++m_stop_reasons["ahead: another start state"];
			++m_pass;
			m_broken    = true;
			m_broken_at = job.serial;
			m_taken     = job.serial;
			m_taken_chunk = UINT32_MAX;
			end.reset();
			lock.unlock();
			Finish(std::move(result), 0);
			return Outcome::None;
		}
		chunk_end();
	}
	if (Verifier() != nullptr) { // (par-verifica: para traducir otra vez cada segmento al entregarlo)
		result->v_commands = job.commands;
		result->v_end      = end;
	}
	return Commit(std::move(result), cp, execution);
}

Speculation::Outcome Speculation::CommitAhead(CommandProcessor& cp, const Job& job, std::span<const Job> queued,
                                              Pm4Execution& execution) {
	auto& translator = *m_translators[0];
	// Speculations of command buffers taken the normal way since, or begun from another state.
	const auto drop_ahead = [&] {
		while (!m_ahead.empty()) {
			auto dropped = std::move(m_ahead.front());
			m_ahead.pop_front();
			Finish(std::move(dropped), 0);
		}
	};
	while (!m_ahead.empty() && m_ahead.front()->serial < job.serial) {
		auto dropped = std::move(m_ahead.front());
		m_ahead.pop_front();
		Finish(std::move(dropped), 0);
	}
	std::unique_ptr<Result> result;
	if (!m_ahead.empty() && m_ahead.front()->serial == job.serial) {
		result = std::move(m_ahead.front());
		m_ahead.pop_front();
		if (!cp.SameState(*result->start_state)) {
			++m_stop_reasons["ahead: another start state"];
			Finish(std::move(result), 0);
			drop_ahead();
		}
	}
	if (!result) {
		result         = Translate(translator, cp, job.commands, execution);
		result->serial = job.serial;
	}
	// The ones queued after the last translated, from the state it leaves: while each takes the one before's place
	// and none stopped before its end.
	const Result* last = m_ahead.empty() ? result.get() : m_ahead.back().get();
	auto&         from = m_chain;
	from->CopyStateFrom(*last->end_state, false);
	uint64_t serial = last->serial;
	for (const auto& next: queued) {
		if (next.serial <= serial) continue;
		if (next.serial != serial + 1 || next.kind == Job::Kind::Other || last->stop != nullptr || last->failed ||
		    m_ahead.size() >= MaxAhead)
			break;
		serial = next.serial;
		if (next.reset) from->Reset();
		if (next.kind == Job::Kind::Flip) continue;
		from->ResetDeCe();
		from->SetFlip({});
		auto ahead    = Translate(translator, *from, next.commands, Pm4Execution {}, last);
		ahead->serial = next.serial;
		m_ahead.push_back(std::move(ahead));
		last = m_ahead.back().get();
		from->CopyStateFrom(*last->end_state, false);
	}
	return Commit(std::move(result), cp, execution);
}

std::unique_ptr<Speculation::Result> Speculation::Translate(Translator& translator, const CommandProcessor& cp,
                                                            std::span<const uint32_t> commands,
                                                            const Pm4Execution& execution, const Result* previous,
                                                            const Spec::State* record, const Pm4Execution* stop) {
	auto&                                      scheduler = m_renderer.GetCommandScheduler();
	std::unique_ptr<Result>                    result;
	std::vector<std::pair<uint64_t, uint64_t>> resolved;
	{
		std::lock_guard lock(m_mutex);
		if (translator.since == 0) translator.since = ++m_clock;
		// (One retired before every translation going on began: none of them reaches it through `previous` any more.)
		const auto horizon = Horizon();
		if (const auto reusable = std::ranges::find_if(translator.free, [&](const auto& kept) { return kept->retired < horizon; });
		    reusable != translator.free.end()) {
			result = std::move(*reusable);
			translator.free.erase(reusable);
		}
		resolved.swap(translator.resolved);
	}
	// (What the commits released of its rings, released on the thread that uses them.)
	for (const auto& [pending, tick]: resolved) ResolvePending(translator, pending, tick);
	if (!result) {
		result              = std::make_unique<Result>();
		result->owner       = &translator;
		result->recorder    = scheduler.CreateRecorder();
		result->start_state = std::make_unique<CommandProcessor>(m_renderer, 0);
		result->end_state   = std::make_unique<CommandProcessor>(m_renderer, 0);
	}
	auto& r = *result;
	// (A speculation's thread records and ends its buffers; the GPU thread's go through its recording stream.)
	r.recorder->own_thread   = !GuestGpu::IsGpuThread();
	r.recorder->pending_tick = m_pending.fetch_add(1, std::memory_order_relaxed) + 1;
	auto& processor          = *translator.cp;
	processor.CopyStateFrom(cp, false); // (no packet it takes uses the constant RAM)
	r.start_state->CopyStateFrom(cp, false);
	r.serial = 0;
	r.pass   = 0;
	r.blind  = false;
	r.state.Clear();
	r.state.table_upload  = translator.table_upload.get();
	r.state.shader_upload = translator.shader_upload.get();
	{
		// (Linked under the lock: one committed or dropped since it was chosen is not; Finish unlinks the others.)
		std::lock_guard lock(m_mutex);
		r.retired = 0;
		if (previous != nullptr && previous->retired == 0)
			r.state.previous = &previous->state;
		else if (record != nullptr && std::ranges::any_of(m_jobs, [&](const Entry& entry) {
			         return std::ranges::any_of(entry.chunks, [&](const Chunk& chunk) { return chunk.record.get() == record; });
		         }))
			r.state.previous = record;
		else
			r.state.previous = translator.shadow_chain; // (tej-cosibles: null but in Shadow with a chain)
		// (Where its effects begin, as it becomes the translation going on: the log keeps what it may need.)
		r.effects_from     = m_log.End();
		translator.current = &r;
	}
	r.state.Inherit();
	r.holes.clear();
	r.epochs = CurrentEpochs();
	r.segment_ends.clear();
	r.stop           = nullptr;
	r.stop_execution = {};
	r.failed         = false;
	r.submitted      = 0;
	r.last_tick      = 0;
	r.next           = 0;
	r.blocked        = SIZE_MAX;
	r.start_ns       = NowNs();
	r.start_at       = execution;
	r.repite.clear(); // (repite-medida)
	const bool repite_dcb = Repite::On() && !cp.IsAsyncComputeQueue();
	const auto repite_close = [&r, repite_dcb] { // (repite-medida) el segmento recien cerrado, con su tiempo de traduccion
		if (!repite_dcb) return;
		const auto n  = r.segment_ends.size();
		const auto t0 = n >= 2 ? r.segment_ends[n - 2] : r.start_ns;
		r.repite.push_back(Repite::Close(r.repite_acc, r.segment_ends.back() - t0, true));
	};
	Pm4Execution spec = execution;
	// (A chunk's: up to where the next begins.)
	Pm4Execution stop_at;
	if (stop != nullptr) stop_at = *stop;
	processor.SetStopAt(stop != nullptr ? &stop_at : nullptr);
	// (What it translates is not done: nothing it does is an effect.)
	auto* const effects  = std::exchange(Spec::t_effects, nullptr);
	auto* const effects2 = std::exchange(Spec::t_effects2, nullptr); // (corte-acb)
	const auto  effects_c = std::exchange(Spec::t_effects_c, {}); // (corte-acb3)
	RenderContext::SetThreadExecutors(&translator.executors);
	{
	// (par-verifica, KYTY_PAR_VERIFICA=1) Lo que ve cada draw / dispatch, por segmento (seguidores a cero en cada uno).
	r.v_on = false;
	r.v_draws.clear();
	r.v_seg.clear();
	r.v_vals.clear();
	r.v_val_seg.clear();
	const auto v_reset = [&r] {
		for (auto* acc: {r.v_acc.get(), r.v_acc_cs.get()}) {
			acc->dl = nullptr;
			acc->ResetAll();
			acc->dl = &r.v_draws;
		}
	};
	TejRepro::Acc* const v_acc0 = TejRepro::t_acc;
	TejRepro::Acc* const v_cs0  = TejRepro::t_acc_cs;
	const uint64_t       v_key0 = TejRepro::t_key;
	const uint32_t       v_sub0 = TejRepro::t_sub;
	auto* const          v_hook0 = Spec::t_clean_value_hook;
	auto* const          v_vals0 = t_vf_vals;
	if (Verifier() != nullptr && ParRender::Verifica()) {
		if (!r.v_acc) r.v_acc = std::make_unique<TejRepro::Acc>(), r.v_acc_cs = std::make_unique<TejRepro::Acc>();
		v_reset();
		TejRepro::t_acc = r.v_acc.get(), TejRepro::t_acc_cs = r.v_acc_cs.get(), TejRepro::t_key = 0, TejRepro::t_sub = 0;
		TejRepro::Sync();
		t_vf_vals = &r.v_vals, Spec::t_clean_value_hook = &VfCleanValue;
		r.v_on = true;
	}
	Spec::t_state = &r.state;
	const Repite::SwapScope repite_swap(&r.repite_acc, !cp.IsAsyncComputeQueue()); // (repite-medida: su propio trozo)
	CommandScheduler::SetThreadRecorder(r.recorder.get());
	LiveCensus::g_worker = Techo::On(); // (par3-medida, solo KYTY_TECHO=1)
	try {
		processor.BufferInit();
		// (par-efectos) Where the DCB's dispatches begin, for its indirect draws (graphicsRun.cpp ProcessPm4).
		struct EfectosScope {
			EfectosScope(std::span<const uint32_t> c) {
				ParRender::t_primer_dispatch = ParRender::EfectosFix() ? FirstDispatch(c) : nullptr;
				ParRender::t_dcb_fin         = c.data() + c.size();
			}
			~EfectosScope() { ParRender::t_primer_dispatch = ParRender::t_dcb_fin = nullptr; }
		} efectos_scope(commands);
		for (;;) {
			const auto processed = processor.Process(spec, commands);
			if (r.state.refused == nullptr) {
				// (Its chunk's end, or a constant engine wait.)
				if (processed != Pm4ProcessResult::Complete) r.stop = processor.TakeStopReached() ? ChunkEnd : "suspended";
				break;
			}
			uint32_t   dwords  = 0;
			const auto packet  = CommandProcessor::SuspendedPacket(spec, dwords);
			const bool partial = LocalVulkanRecording::RecordedWrites() != r.state.checkpoint_work;
			const bool journal = std::exchange(BcPar::t_journal, false);
			r.state.Rollback();
			if (partial) { // (its recorded work cannot be taken back)
				static const auto names = [] {
					std::array<std::string, 256> all;
					for (uint32_t i = 0; i < 256; ++i) all[i] = "partly recorded packet " + std::to_string(i);
					return all;
				}();
				static std::atomic<uint32_t> reports {0};
				if (reports.fetch_add(1, std::memory_order_relaxed) < 16)
					std::printf("Speculation: packet 0x%08x refused (%s) after recording work\n", *packet, r.state.refused);
				r.failed = true;
				r.stop   = names[(*packet >> 8u) & 0xffu].c_str();
				break;
			}
			// (buffercache-par, KYTY_BC_PAR) Lee memoria que escribe el procesador en el segmento abierto: el segmento se
			// cierra antes del paquete (un corte sin paquete: el Commit hace las escrituras de la DCB de los segmentos
			// anteriores antes del trabajo del siguiente) y el paquete se traduce otra vez en el nuevo. Una vez por paquete; solo
			// draws/dispatches (los que ya serian hueco: misma suposicion de estado del procesador que RunHole).
			if (journal && IsHole(*packet) && !r.state.stop && BcPar::SplitOn() &&
			    (r.holes.empty() || r.holes.back().dwords != 0 || r.holes.back().packet != packet)) {
				if (r.hole_states.size() == r.holes.size()) r.hole_states.push_back(std::make_unique<CommandProcessor>(m_renderer, 0));
				r.hole_states[r.holes.size()]->CopyStateFrom(processor, false);
				auto& cut  = r.holes.emplace_back();
				cut.packet = packet;
				cut.dwords = 0; // (corte: ningun paquete en el Commit)
				cut.reason = "buffercache-par: corte por escrituras de la DCB";
				cut.after  = spec; // (el paquete otra vez, si el Commit para aqui)
				scheduler.EndRecording(*r.recorder);
				r.state.CloseSegment(r.recorder->recorded.size());
				r.segment_ends.push_back(NowNs());
				repite_close(); // (repite-medida)
				if (r.v_on) r.v_seg.push_back(r.v_draws.size()), r.v_val_seg.push_back(r.v_vals.size()), v_reset(); // (par-verifica)
				r.state.refused = nullptr;
				BcPar::g_splits.fetch_add(1, std::memory_order_relaxed);
				DrawStateObserver::Invalidate();
				translator.draw->NativeXprForgetState();
				processor.BufferInit();
				continue;
			}
			if (journal) BcPar::Refused(BcPar::JournalRefused);
			if (!IsHole(*packet) || r.state.stop) {
				r.stop = r.state.refused;
				break;
			}
			// A hole: the segment ends before it, the next begins after it, from the processor state there.
			if (r.hole_states.size() == r.holes.size()) r.hole_states.push_back(std::make_unique<CommandProcessor>(m_renderer, 0));
			r.hole_states[r.holes.size()]->CopyStateFrom(processor, false);
			auto& hole  = r.holes.emplace_back();
			hole.packet = packet;
			hole.dwords = dwords;
			hole.reason = r.state.refused;
			if (Spec::t_hole_hook != nullptr) Spec::t_hole_hook(packet, r.state.refused); // (tej: el hueco, contado)
			CommandProcessor::SkipSuspendedPacket(spec);
			hole.after = spec;
			scheduler.EndRecording(*r.recorder);
			r.state.CloseSegment(r.recorder->recorded.size());
			r.segment_ends.push_back(NowNs());
			repite_close(); // (repite-medida)
			if (r.v_on) r.v_seg.push_back(r.v_draws.size()), r.v_val_seg.push_back(r.v_vals.size()), v_reset(); // (par-verifica)
			r.state.refused = nullptr;
			// (The work after it does not continue the draw state of the work before it.)
			DrawStateObserver::Invalidate();
			translator.draw->NativeXprForgetState();
			processor.BufferInit();
		}
		scheduler.EndRecording(*r.recorder);
	} catch (const CommandScheduler::RecorderRefusal& refusal) {
		r.failed = true;
		r.stop   = refusal.what;
	}
	if (r.v_on) { // (par-verifica: los seguidores del hilo como estaban)
		TejRepro::t_acc = v_acc0, TejRepro::t_acc_cs = v_cs0, TejRepro::t_key = v_key0, TejRepro::t_sub = v_sub0;
		TejRepro::Sync();
		t_vf_vals = v_vals0, Spec::t_clean_value_hook = v_hook0;
	}
	CommandScheduler::SetThreadRecorder(nullptr);
	LiveCensus::g_worker = false; // (par3-medida)
	Spec::t_state = nullptr;
	processor.SetStopAt(nullptr);
	(void)processor.TakeStopReached();
	// (The draw state the translation goes on from is not this thread's shadow any more.)
	DrawStateObserver::Invalidate();
	translator.draw->NativeXprForgetState();
	}
	if (GuestGpu::IsGpuThread()) RenderContext::SetThreadExecutors(nullptr);
	Spec::t_effects  = effects;
	Spec::t_effects2 = effects2; // (corte-acb)
	Spec::t_effects_c = effects_c; // (corte-acb3)
	DrawStateObserver::Invalidate();
	r.end_ns     = NowNs();
	r.progressed = !r.holes.empty() || spec.MadeProgress();
	if (r.progressed && !r.failed) {
		r.state.CloseSegment(r.recorder->recorded.size());
		r.segment_ends.push_back(r.end_ns);
		repite_close(); // (repite-medida)
		if (r.v_on) r.v_seg.push_back(r.v_draws.size()), r.v_val_seg.push_back(r.v_vals.size()); // (par-verifica)
		r.stop_execution = std::move(spec);
	}
	r.end_state->CopyStateFrom(processor, false);
	{
		std::lock_guard lock(m_mutex);
		translator.since = 0;
	}
	return result;
}

Speculation::Outcome Speculation::Commit(std::unique_ptr<Result> result, CommandProcessor& cp, Pm4Execution& execution) {
	auto& r = *result;
	// Stopped at its first packet (a wait it does not find satisfied yet): nothing to commit.
	if (!r.progressed) {
		Finish(std::move(result), 0);
		return Outcome::None;
	}
	if (r.stop != nullptr && r.stop != ChunkEnd) ++m_stop_reasons[r.stop];
	m_effects.Clear(r.effects_from);
	return Continue(std::move(result), cp, execution);
}

Speculation::Outcome Speculation::Continue(std::unique_ptr<Result> result, CommandProcessor& cp, Pm4Execution& execution) {
	auto&      r        = *result;
	const auto start    = NowNs();
	const auto progress = r.failed ? Progress::Stopped : CommitSegments(r, cp);
	m_commit_ns += NowNs() - start;
	if (progress == Progress::Blocked) {
		m_blocked = std::move(result);
		return Outcome::Blocked;
	}
	const auto committed = r.next;
	m_blind += r.blind ? 1 : 0;
	if (progress == Progress::Stopped) {
		++m_stopped;
		m_blind_stopped += r.blind ? 1 : 0;
	}
	const auto kept      = committed == 0 ? r.start_ns : r.segment_ends[committed - 1];
	m_kept_ns += kept - r.start_ns;
	m_lost_ns += r.end_ns - kept;
	if (Corte::ParOn()) { // (corte-par2) per category: segments >= KYTY_CORTE_MIN (PAR) / only PAR2's
		(r.cat != 0 ? Corte::gp.kept_p2_ns : Corte::gp.kept_p1_ns).fetch_add(kept - r.start_ns, std::memory_order_relaxed);
		(r.cat != 0 ? Corte::gp.lost_p2_ns : Corte::gp.lost_p1_ns).fetch_add(r.end_ns - kept, std::memory_order_relaxed);
	}
	if (DetachedOn() && Envio3::Mode() != 0) { // (envio3: the ACB thread's time whose work went to the GPU)
		Envio2::Add(Envio3::g_totals.moved_ns, kept - r.start_ns);
		Envio2::Add(Envio3::g_totals.lost_ns, r.end_ns - kept);
	}
	m_segments += committed;
	auto outcome = Outcome::None;
	if (progress == Progress::Complete) {
		EXIT_IF(committed != r.state.closed.size());
		// Committed whole: the processor state at its end (or at the packet it stopped at).
		cp.CopyStateFrom(*r.end_state, false);
		outcome = r.stop == nullptr ? Outcome::Whole : r.stop == ChunkEnd ? Outcome::Chunk : Outcome::Partly;
		if (r.stop != nullptr) execution = std::move(r.stop_execution);
	} else if (committed != 0) {
		// Stopped after the hole that followed the last segment committed (`cp` translated it).
		execution = std::move(r.holes[committed - 1].after);
		outcome   = Outcome::Partly;
	}
	++(outcome == Outcome::Whole || outcome == Outcome::Chunk ? m_whole : outcome == Outcome::Partly ? m_partly : m_none);
	Finish(std::move(result), committed);
	{
		// What no result began before: of those translated ahead (in the order they were done, not begun) and those
		// being translated (from when their translator took them: its current result's until then).
		std::lock_guard lock(m_mutex);
		auto            oldest = m_log.End();
		for (const auto& ahead: m_ahead) oldest = std::min(oldest, ahead->effects_from);
		for (const auto& translator: m_translators)
			if (translator->translating != 0 && translator->current != nullptr)
				oldest = std::min(oldest, translator->current->effects_from);
		// (envio2/envio3: the ACB thread's in flight, from when each was handed.)
		for (const auto& f: m_in_flight) oldest = std::min(oldest, f.effects_from);
		m_log.DropBefore(oldest);
	}
	Report();
	return outcome;
}

const char* Speculation::Changed(const Result& result, size_t index) const {
	auto&       buffers  = m_renderer.GetBufferCache();
	auto&       textures = m_renderer.GetTextureCache();
	const auto& state    = result.state;
	const auto& epochs   = result.epochs;
	const auto& segment  = state.closed[index];
	const auto  from     = index == 0 ? Spec::Counts {} : state.closed[index - 1].end;
	// (Memory mapped since changes nothing it used; memory unmapped under what it read or uses does.)
	auto&      resources = m_renderer.GetGpuResources();
	const bool mapping   = resources.MappingEpoch() != epochs.mapping;
	// (Nothing registered, released or unmapped since it began, mostly: no range or image to look at.)
	if (mapping || buffers.RegistrationEpoch() != epochs.buffers)
		for (size_t i = from.buffer_ranges; i < segment.end.buffer_ranges; ++i) {
			const auto& range = state.buffer_ranges[i];
			if (buffers.RegisteredSince(range.begin, range.end - range.begin, epochs.buffers)) return "commit: buffers registered";
			if (mapping && resources.UnmappedSince(epochs.mapping, range.begin, range.end - range.begin))
				return "commit: memory unmapped";
		}
	if (mapping) {
		for (size_t i = from.clean_reads; i < segment.end.clean_reads; ++i) {
			const auto& read = state.clean_reads[i];
			if (resources.UnmappedSince(epochs.mapping, read.begin, read.end - read.begin)) return "commit: memory unmapped";
		}
		for (const auto& use: segment.images)
			if (resources.UnmappedSince(epochs.mapping, use.image->info.data.address, use.image->info.data.size))
				return "commit: memory unmapped";
	}
	// (corte-tex, 12-14) A texture the work used that the game's CPU (or a GPU buffer write) dirtied after the worker
	// translated it: the in-order translation uploads it at its draw (FindTexture / TableValidateSet refresh); the worker
	// refused only what was dirty THEN. Its bits now against then (images alive: checked after the epochs below).
	const auto dirtied = [&]() -> const char* {
		const size_t end = std::min(segment.end.touched_images, state.touched_dirty.size());
		for (size_t i = from.touched_images; i < end; ++i)
			if ((TextureCache::DirtyBits(*state.touched_images[i].first) & ~state.touched_dirty[i]) != 0) {
				CorteTex::g_stops.fetch_add(1, std::memory_order_relaxed);
				return "commit: texture dirtied by the CPU since";
			}
		return nullptr;
	};
	if (textures.ResolutionEpoch() == epochs.images) return dirtied();
	for (const auto& use: segment.images)
		if (!textures.StillResolved(*use.image, use.serial, epochs.images)) return "commit: images registered";
	for (size_t i = from.touched_images; i < segment.end.touched_images; ++i)
		if (!textures.StillResolved(*state.touched_images[i].first, state.touched_images[i].second, epochs.images))
			return "commit: images registered";
	return dirtied();
}

// (spec5) The commit's "a surface cleared" stop by who cleared it (TextureCache::MetaClearOrigin).
static const char* ClearedWhy(uint8_t origin) {
	// (spec6: Spec::ClearOriginNow - bit 3 in a hole)
	static constexpr const char* names[16] = {
	    "commit: a surface cleared (other)",           "commit: a surface cleared (compute clear)",
	    "commit: a surface cleared (depth clear draw)", "commit: a surface cleared (CP fill)",
	    "commit: a surface cleared (DCC fill)",         "commit: a surface cleared (depth bind record)",
	    "commit: a surface cleared (?6)",               "commit: a surface cleared (?7)",
	    "commit: a surface cleared (other, in a hole)", "commit: a surface cleared (compute clear, in a hole)",
	    "commit: a surface cleared (depth clear draw, in a hole)", "commit: a surface cleared (CP fill, in a hole)",
	    "commit: a surface cleared (DCC fill, in a hole)", "commit: a surface cleared (depth bind record, in a hole)",
	    "commit: a surface cleared (?6, in a hole)",   "commit: a surface cleared (?7, in a hole)"};
	return names[origin & 15u];
}

Speculation::Progress Speculation::CommitSegments(Result& result, CommandProcessor& cp) {
	auto&       scheduler = m_renderer.GetCommandScheduler();
	const auto& state     = result.state;
	const auto  segments  = state.closed.size();
	EXIT_IF(result.holes.size() + 1 != segments);
	// (Blocked at a wait hole: from there.)
	if (const auto hole = std::exchange(result.blocked, SIZE_MAX); hole != SIZE_MAX) {
		const auto run = RunHole(result, cp, hole);
		if (run == HoleRun::Blocked) return result.blocked = hole, Progress::Blocked;
		if (run == HoleRun::Changed) return Progress::Stopped;
	}
	while (result.next < segments) {
		const auto index = result.next;
		uint64_t   ck    = __rdtsc(); // (commit-barato) cada comprobacion cronometrada aparte ([commit-checks])
		const auto lap   = [&](size_t part) {
			const uint64_t now = __rdtsc();
			m_check_ticks[part] += now - ck;
			ck = now;
		};
		m_effects.Take(m_log);
		lap(0);
		// What the work assumed: nothing registered or released since; the surface metadata it found not cleared not
		// cleared since; the guest memory it read as no GPU work had written it not written since (the effects
		// logged since it began); the words it read from a speculation before it in memory now; the waits it found
		// satisfied satisfied.
		if (const char* why = Changed(result, index)) return ++m_stop_reasons[why], Progress::Stopped;
		lap(1);
		// (corte-limpias, 12-14) The guest memory the worker read on the CPU (descriptors, user data, tables, constants),
		// hashed again now from the backing: the game's CPU rewrote it after the worker translated (not in the effects
		// log; a fault-path write is no host write) -> the render thread translates the rest in order (re-translation),
		// as the in-order path reads it now. Nothing kept (the render thread's own or the verifier's): nothing to do.
		if (const char* why = CorteLimpias::Check(result.state, index)) return ++m_stop_reasons[why], Progress::Stopped;
		lap(2);
		// (envio3) An image the work uses that a sweep found CPU-written since it was handed (logged as host writes by
		// GpuResourceManager::InvalidateCpuWrittenPages): its upload is the GPU thread's; the rest the normal way.
		// (spec5: and for the graphics speculation under KYTY_NATIVE_MEMORY, its sweeps logged the same way.)
		if (((DetachedOn() && Envio3::Mode() != 0) || PageManager::NativeWriteWatch()) && !m_effects.host_writes.Empty())
			for (const auto& use: state.closed[index].images)
				if (m_effects.HostWriteOver(use.image->info.data.address, use.image->info.data.size))
					return Envio2::Add(Envio3::g_totals.sweep_stops), ++m_stop_reasons["commit: CPU wrote an image (sweep)"],
					       Progress::Stopped;
		for (const auto& fact: state.meta_facts)
			if (!fact.cleared && fact.first <= index && index <= fact.last && !(fact.pre && fact.first == index) &&
			    m_renderer.GetTextureCache().IsMetaCleared(fact.address, fact.slice))
				return ++m_stop_reasons[ClearedWhy(m_renderer.GetTextureCache().MetaClearOrigin(fact.address))], Progress::Stopped;
		lap(3);
		{
			const auto  from    = index == 0 ? Spec::Counts {} : state.closed[index - 1].end;
			const auto& to      = state.closed[index].end;
			const auto& effects = m_effects;
			// The guest memory it read on the CPU as no GPU work wrote it (and as it was): not written since.
			if (!effects.gpu_writes.Empty() || !effects.host_writes.Empty())
				for (size_t i = from.clean_reads; i < to.clean_reads; ++i) {
					const auto& read = state.clean_reads[i];
					if (effects.AnyWriteOver(read.begin, read.end - read.begin))
						return ++m_stop_reasons[WroteWhatItRead(m_log.FirstWriteOver(result.effects_from, read.begin,
						                                                             read.end - read.begin))],
						       Progress::Stopped;
				}
			lap(4);
			m_check_items[4] += to.clean_reads - from.clean_reads;
			// The descriptor sets it binds: none retired since (one may be reused under it).
			if (from.sets != to.sets)
			for (const auto retired: effects.retired_sets)
				if (std::find(state.sets.begin() + static_cast<ptrdiff_t>(from.sets),
				              state.sets.begin() + static_cast<ptrdiff_t>(to.sets), retired) !=
				    state.sets.begin() + static_cast<ptrdiff_t>(to.sets))
					return ++m_stop_reasons["commit: a hole retired a set"], Progress::Stopped;
			if (!effects.gpu_writes.Empty())
				for (size_t i = from.cpu_copies; i < to.cpu_copies; ++i) {
					const auto& copy = state.cpu_copies[i];
					if (effects.GpuWriteOver(copy.begin, copy.end - copy.begin))
						return ++m_stop_reasons["commit: GPU work wrote what it copies"], Progress::Stopped;
				}
			if (const char* why = Spec::ChainReadsChanged(state, index)) return ++m_stop_reasons[why], Progress::Stopped;
			for (size_t i = from.waits; i < to.waits; ++i) {
				const auto& wait  = state.waits[i];
				uint64_t    value = 0;
				std::memcpy(&value, reinterpret_cast<const void*>(wait.address), wait.bytes);
				if (!TestWaitRegMemValue(value, wait.reference, wait.mask, wait.function))
					return ++m_stop_reasons["commit: a wait not satisfied"], Progress::Stopped;
			}
			lap(5);
		}
		// (corte-anillo, 12-14) Las copias de memoria del juego que la traduccion hizo en su anillo, con los bytes de AHORA
		// (la CPU del juego las reescribe entre la traduccion del trabajador y la entrega: local/corte-anillo.h). Antes de
		// verificar (la verificacion ve lo que se va a enviar) y de enviar. Sin copias de especulacion: nada.
		{
			const auto  rfrom = index == 0 ? size_t {0} : state.closed[index - 1].end.ring_copies;
			const auto  rto   = state.closed[index].end.ring_copies;
			const bool  ron   = CorteAnillo::On(); // (corte-acb-m4: KYTY_CORTE_ANILLO=0, medida)
			const auto  rt0   = ron && rfrom < rto ? NowNs() : 0;
			t_ring_refreshed  = ron ? CorteAnillo::Refresh(state.ring_copies, rfrom, rto) : 0;
			if (rt0 != 0) CorteAnillo::g_ns.fetch_add(NowNs() - rt0, std::memory_order_relaxed);
		}
		lap(6);
		// (par-verifica, solo medida) El segmento que se va a entregar (paso todas las comprobaciones), traducido otra vez
		// aqui desde el estado que la entrega tiene ahora y comparado. Si esa traduccion registro algo bajo el trabajo (las
		// epocas), la entrega para como para cualquier registro (Changed): lo grabado nunca usa un bufer fundido.
		bool sampled = false; // (modo4-verifica 2: H1 tras Before)
		if (Verifier() != nullptr && result.v_on && result.owner != Verifier() && ParRender::VerificaMuestra()) {
			sampled = true;
			const auto verified = CurrentEpochs();
			const auto vf_dif0  = ParRender::g_vf_segs_dif.load(std::memory_order_relaxed); // (corte-acb)
			Verify(result, index,
			       index == 0                              ? *result.start_state
			       : result.holes[index - 1].dwords == 0 ? *result.hole_states[index - 1] // (corte: ningun paquete)
			                                               : cp);
			if (m_compute) { // (corte-acb3: las ACB)
				CorteAcb::Add(CorteAcb::g.vf_segs);
				if (ParRender::g_vf_segs_dif.load(std::memory_order_relaxed) != vf_dif0) CorteAcb::Add(CorteAcb::g.vf_dif);
			}
			if (CurrentEpochs() != verified && Changed(result, index) != nullptr)
				return ++m_stop_reasons["par-verifica: la verificacion registro bajo el segmento"], Progress::Stopped;
		}
		lap(7);
		const auto prepared = CurrentEpochs();
		const auto prep_t0  = NowNs(); // (spec5: the report's main-thread split)
		Before(result, index);
		const auto prep_t1 = NowNs();
		m_prepare_ns += prep_t1 - prep_t0;
		if (sampled) { // (modo4-verifica 2) Lo que el segmento lee en la GPU y sigue sucio de CPU tras su preparacion.
			auto&      bc    = m_renderer.GetBufferCache();
			const auto bfrom = index == 0 ? size_t {0} : state.closed[index - 1].end.buffer_ranges;
			uint64_t   n     = 0;
			for (size_t i = bfrom; i < state.closed[index].end.buffer_ranges; ++i) {
				const auto& r = state.buffer_ranges[i];
				n += r.end > r.begin && bc.IsRegionCpuModified(r.begin, r.end - r.begin) ? 1 : 0;
			}
			if (n != 0)
				ParRender::g_vf_h1_post.fetch_add(n, std::memory_order_relaxed),
				    ParRender::g_vf_h1_post_segs.fetch_add(1, std::memory_order_relaxed);
		}
		// (Its preparation registers what the work did not find registered (BDA ranges): a buffer merged away under
		// the recorded work leaves it reading a destroyed one. The work after it is translated in order.)
		if (CurrentEpochs() != prepared && Changed(result, index) != nullptr)
			return ++m_stop_reasons["commit: preparation registered buffers"], Progress::Stopped;
		const auto& segment = state.closed[index];
		// (corte-lote, KYTY_CORTE_LOTE) Carried into the next submission while the GPU has a backlog (render thread only:
		// not with the ACB thread of KYTY_PAR_QUEUES nor the detached one, which also commit).
		const bool carry = Corte::LoteOn() && !ParQueues::On() && !DetachedOn();
		if (const auto tick = scheduler.SubmitRecorded(*result.recorder, segment.recorded - result.submitted, carry); tick != 0)
			result.last_tick = tick;
		result.submitted = segment.recorded;
		const auto after_t0 = NowNs();
		m_submit_ns += after_t0 - prep_t1;
		After(result, index);
		m_after_ns += NowNs() - after_t0;
		++m_chunks_committed;
		result.next = index + 1;
		// (repite-medida, KYTY_REPITE_MEDIDA=1) El segmento entregado, en el orden del juego (tras lo pendiente del render).
		if (Repite::On() && !cp.IsAsyncComputeQueue() && index < result.repite.size()) Repite::PushWorker(result.repite[index]);
		lap(8);
		++m_check_items[0];
		if (index < result.holes.size()) {
			const auto run = RunHole(result, cp, index);
			if (run == HoleRun::Blocked) return result.blocked = index, Progress::Blocked;
			if (run == HoleRun::Changed) return Progress::Stopped;
		}
	}
	return Progress::Complete;
}

// (par-verifica, KYTY_PAR_VERIFICA=1: local/par-render.h Verifica; solo medida) El segmento `index` del trabajador traducido
// otra vez en este hilo con el traductor de verificacion, desde `start` (el estado que la entrega tiene ahora: el de
// despues del hueco anterior) y su posicion, hasta el paquete que lo cierra (el hueco siguiente, incluido) o el fin del
// trozo; nada de ello se entrega (Finish lo tira, como una especulacion que se descarta). Se compara lo que vio cada
// draw / dispatch del segmento del trabajador con lo que ve ahora el mismo draw / dispatch (clave PM4 + n-esimo vkCmd).
// (verifica-hilo) Un hilo persistente para las traducciones del verificador: mismos estados de hilo que AheadRun.
void Speculation::VerifyOnThread(Translator& translator, const std::function<void()>& work) {
	struct Hilo {
		std::mutex                    run; // (una verificacion a la vez: el traductor es uno)
		std::mutex                    m;
		std::condition_variable       cv;
		const std::function<void()>*  job  = nullptr;
		bool                          done = false;
		std::exception_ptr            error;
		size_t                        slot = 0;
		std::thread                   thread;
	};
	static Hilo* const h = [] {
		auto* n   = new Hilo; // (vive hasta el final del proceso: nunca se destruye con el hilo en marcha)
		n->thread = std::thread([n] {
			LocalPlatform::SetThreadName("Kyty.Verifica");
			GuestGpu::SetSpeculationThread(true);
			BcPar::t_reader      = true;
			Spec::t_track_values = true;
			std::unique_lock lock(n->m);
			for (;;) {
				n->cv.wait(lock, [n] { return n->job != nullptr; });
				const auto* job = n->job;
				lock.unlock();
				Spec::t_packet_slot = n->slot;
				std::exception_ptr error;
				try {
					(*job)();
				} catch (...) { error = std::current_exception(); }
				CommandScheduler::SetThreadRecorder(nullptr);
				Spec::t_state = nullptr;
				RenderContext::SetThreadExecutors(nullptr);
				lock.lock();
				n->job   = nullptr;
				n->error = error;
				n->done  = true;
				n->cv.notify_all();
			}
		});
		n->thread.detach();
		return n;
	}();
	std::lock_guard  run(h->run);
	std::unique_lock lock(h->m);
	h->slot  = std::min<size_t>(translator.index, Spec::MaxPacketSlots - 1);
	h->done  = false;
	h->error = nullptr;
	h->job   = &work;
	h->cv.notify_all();
	h->cv.wait(lock, [] { return h->done; });
	if (h->error) std::rethrow_exception(h->error);
}

void Speculation::Verify(Result& result, size_t index, const CommandProcessor& start) {
	const auto& st = result.state;
	if (result.v_commands.empty() || result.v_seg.size() != st.closed.size() || index >= st.closed.size() ||
	    &m_renderer.GetRenderExecutor() != &m_renderer.DefaultRenderExecutor() || Spec::t_state != nullptr) {
		ParRender::g_vf_saltados.fetch_add(1, std::memory_order_relaxed);
		return;
	}
	auto&      buffers  = m_renderer.GetBufferCache();
	auto&      textures = m_renderer.GetTextureCache();
	const auto from     = index == 0 ? Spec::Counts {} : st.closed[index - 1].end;
	const auto to       = st.closed[index].end;
	// H1: rangos que el trabajo lee en la GPU, sucios de CPU ahora, que la entrega no sube (ni "current" ni escritos ni
	// escritos en la CPU por los huecos desde: Before sube esos).
	const auto covered = [&](const Spec::Range& r) {
		const auto in = [&](const std::vector<Spec::Range>& v, size_t a, size_t b) {
			for (size_t i = a; i < b; ++i)
				if (v[i].begin <= r.begin && r.end <= v[i].end) return true;
			return false;
		};
		return in(st.current, from.current, to.current) || in(st.written, from.written, to.written) ||
		       m_effects.host_writes.Intersects(r.begin, r.end - r.begin);
	};
	uint64_t h1 = 0, h2 = 0, h1_at = 0, h2_at = 0;
	for (size_t i = from.buffer_ranges; i < to.buffer_ranges; ++i) {
		const auto& r = st.buffer_ranges[i];
		if (r.end > r.begin && !covered(r) && buffers.IsRegionCpuModified(r.begin, r.end - r.begin)) {
			if (h1++ == 0) h1_at = r.begin;
		}
	}
	// H2: memoria leida en la CPU como limpia que ahora es de la GPU (sin que el registro de efectos parara la entrega).
	for (size_t i = from.clean_reads; i < to.clean_reads; ++i) {
		const auto& r = st.clean_reads[i];
		if (r.end > r.begin && (buffers.HasGpuDirtyBytes(r.begin, r.end - r.begin) ||
		                        textures.IsRegionGpuModified(r.begin, r.end - r.begin))) {
			if (h2++ == 0) h2_at = r.begin;
		}
	}
	// H3: bytes que la traduccion leyo en la CPU (descriptores, datos de usuario, tablas) que ya no son esos: alguien los
	// escribio entre la traduccion y la entrega sin que el registro de efectos lo viera (la CPU del juego, una vuelta de
	// GPU a CPU...). Se leen del respaldo (sin fallos de pagina).
	uint64_t h3 = 0, h3_at = 0;
	if (result.v_val_seg.size() == st.closed.size()) {
		std::vector<uint8_t> now;
		for (size_t i = index == 0 ? 0 : result.v_val_seg[index - 1]; i < result.v_val_seg[index]; ++i) {
			const auto& v = result.v_vals[i];
			now.resize(v.bytes);
			if (!Libs::LibKernel::Memory::TryReadBackingToHost(v.address, now.data(), v.bytes)) continue;
			if (TejRepro::ContentHash(now.data(), v.bytes) != v.hash && h3++ == 0) h3_at = v.address;
		}
	}
	if (h3 != 0) ParRender::g_vf_h3.fetch_add(h3, std::memory_order_relaxed), ParRender::g_vf_h3_segs.fetch_add(1, std::memory_order_relaxed);
	ParRender::g_vf_segs.fetch_add(1, std::memory_order_relaxed);
	if (h1 != 0) ParRender::g_vf_h1.fetch_add(h1, std::memory_order_relaxed), ParRender::g_vf_h1_segs.fetch_add(1, std::memory_order_relaxed);
	if (h2 != 0) ParRender::g_vf_h2.fetch_add(h2, std::memory_order_relaxed), ParRender::g_vf_h2_segs.fetch_add(1, std::memory_order_relaxed);
	// La traduccion otra vez.
	const Pm4Execution          at = index == 0 ? result.start_at : result.holes[index - 1].after;
	std::optional<Pm4Execution> stop;
	if (index < result.holes.size()) stop = result.holes[index].after;
	else if (result.v_end) stop = *result.v_end;
	// (verifica-hilo, 12-14) La traduccion otra vez en un hilo de traduccion propio (Kyty.Verifica), como la de un
	// trabajador, y no en el hilo que entrega: en el hilo de la GPU Translate graba por el flujo de grabacion
	// (own_thread = false), y las rutas que solo miran GuestGpu::IsGpuThread() (ligado disperso, subidas nativas,
	// sincronias de bufer...) hacian trabajo real para una traduccion que luego se tira. Asi lo que la verificacion
	// hace es exactamente lo que hace un trabajador cuyo resultado se descarta (camino probado del modo 4). El hilo que
	// entrega espera (la verificacion sigue siendo sincrona) y no cambia ninguno de sus estados de hilo.
	std::unique_ptr<Result> vres;
	VerifyOnThread(*Verifier(), [&] { vres = Translate(*Verifier(), start, result.v_commands, at, nullptr, nullptr, stop ? &*stop : nullptr); });
	// Comparacion.
	const auto  w_from = index == 0 ? size_t {0} : result.v_seg[index - 1];
	const auto  w_to   = result.v_seg[index];
	const auto  kid    = [](const TejRepro::DrawRec& d) {
        return TejRepro::Mix(TejRepro::Mix(d.key, d.sub), d.indexed == 2 ? 0xd15ull : 0xd7aull);
	};
	std::unordered_map<uint64_t, size_t> mine;
	if (vres->v_on) {
		mine.reserve(vres->v_draws.size() * 2);
		for (size_t i = 0; i < vres->v_draws.size(); ++i) mine.emplace(kid(vres->v_draws[i]), i);
	}
	bool seg_dif = false;
	for (size_t i = w_from; i < w_to; ++i) {
		const auto& w    = result.v_draws[i];
		const bool  disp = w.indexed == 2;
		(disp ? ParRender::g_vf_disp : ParRender::g_vf_draws).fetch_add(1, std::memory_order_relaxed);
		const auto found = mine.find(kid(w));
		if (found == mine.end()) {
			ParRender::g_vf_faltan.fetch_add(1, std::memory_order_relaxed);
			continue;
		}
		const auto& v = vres->v_draws[found->second];
		// Exacto donde los handles son de caches compartidas (pipeline, estado dinamico); sin handles donde son del
		// traductor (sets, anillos: el push y VB/IB van por CONTENIDO de lo subido).
		uint32_t cats = 0;
		if (w.x[TejRepro::CPipe] != v.x[TejRepro::CPipe]) cats |= 1u << 0;
		if (w.xn[TejRepro::CSet] != v.xn[TejRepro::CSet]) cats |= 1u << 1;
		if (w.xn[TejRepro::CPush] != v.xn[TejRepro::CPush]) cats |= 1u << 2;
		if (w.xn[TejRepro::CVbib] != v.xn[TejRepro::CVbib]) cats |= 1u << 3;
		if (w.x[TejRepro::CDyn] != v.x[TejRepro::CDyn]) cats |= 1u << 4;
		if (w.vn != v.vn) cats |= 1u << 5;
		if (cats == 0) {
			ParRender::g_vf_iguales.fetch_add(1, std::memory_order_relaxed);
			continue;
		}
		if (t_ring_refreshed != 0 && cats == (1u << 2)) { // (corte-anillo: solo push, ya corregido en la entrega)
			g_vf_dif_recopiado.fetch_add(1, std::memory_order_relaxed);
			continue;
		}
		seg_dif = true;
		if ((w.x[TejRepro::CPipe] == 0) != (v.x[TejRepro::CPipe] == 0)) ParRender::g_vf_un_lado.fetch_add(1, std::memory_order_relaxed);
		(disp ? ParRender::g_vf_dif_disp : ParRender::g_vf_dif_draw).fetch_add(1, std::memory_order_relaxed);
		if (h1 != 0 || h2 != 0 || h3 != 0) ParRender::g_vf_dif_con_h.fetch_add(1, std::memory_order_relaxed);
		for (uint32_t c = 0; c < 6; ++c)
			if ((cats >> c) & 1u) ParRender::g_vf_cat[c].fetch_add(1, std::memory_order_relaxed);
		// El paquete (si es de la DCB raiz) y si es un draw indirecto no indexado (las particulas 0x1d0b040).
		const auto hi = static_cast<uint32_t>(w.key >> 32u), lo = static_cast<uint32_t>(w.key);
		uint32_t   op = 0xffff;
		if (hi == lo && lo < result.v_commands.size() && (result.v_commands[lo] >> 30u) == 3u)
			op = (result.v_commands[lo] >> 8u) & 0xffu;
		if (op == Pm4::IT_DRAW_INDIRECT || op == Pm4::IT_DRAW_INDIRECT_MULTI)
			ParRender::g_vf_dif_efecto.fetch_add(1, std::memory_order_relaxed);
		if (ParRender::g_vf_logs.fetch_add(1, std::memory_order_relaxed) >= ParRender::VerificaN()) continue;
		// Quien escribio entre la traduccion y la entrega: lo primero del registro de efectos (desde que empezo) sobre lo
		// que el segmento lee (en la GPU o en la CPU).
		const Spec::EffectsLog::Entry* who = nullptr;
		for (size_t k = from.buffer_ranges; k < to.buffer_ranges && who == nullptr; ++k)
			who = m_log.FirstWriteOver(result.effects_from, st.buffer_ranges[k].begin,
			                           st.buffer_ranges[k].end - st.buffer_ranges[k].begin);
		for (size_t k = from.clean_reads; k < to.clean_reads && who == nullptr; ++k)
			who = m_log.FirstWriteOver(result.effects_from, st.clean_reads[k].begin,
			                           st.clean_reads[k].end - st.clean_reads[k].begin);
		static constexpr const char* kinds[3]   = {"GPU", "CPU", "set"};
		static constexpr const char* sources[3] = {"normal", "hueco", "entrega"};
		uint32_t holes_disp = 0;
		for (size_t k = 0; k < index; ++k)
			if (const auto* p = result.holes[k].packet; p != nullptr && result.holes[k].dwords != 0) {
				const auto o = (*p >> 8u) & 0xffu;
				holes_disp += o == Pm4::IT_DISPATCH_DIRECT || o == Pm4::IT_DISPATCH_INDIRECT ? 1u : 0u;
			}
		// (par-h1, punto a) Los valores de las palabras distintas, trabajador / otra vez: una direccion de anillo de subida
		// SIN sustituir por contenido (subida > 4 KiB o no por StreamBuffer::Copy) sale como direccion en los dos lados
		// (benigno si lo apuntado es igual); un hash de contenido (bit 0 puesto, sustituido) distinto = datos distintos.
		char vals[256] = "";
		{
			size_t n = 0;
			const uint64_t lo = TejRepro::g_bda_lo.load(std::memory_order_relaxed), hi = TejRepro::g_bda_hi.load(std::memory_order_relaxed);
			for (uint32_t q = 0; q < TejRepro::kPushQ && n + 64 < sizeof(vals); ++q)
				if (w.pw[q] != v.pw[q]) {
					const auto in_ring = [&](uint64_t x) {
						const uint64_t a = x & 0xffffffffull, b = x >> 32u; // (pares de dwords a cualquier alineacion: aprox.)
						return (x >= lo && x < hi) || (a >= lo && a < hi) || (b >= lo && b < hi);
					};
					n += static_cast<size_t>(std::snprintf(vals + n, sizeof(vals) - n, "%s%u:%llx/%llx%s", n ? " " : "", q * 2,
					                                       static_cast<unsigned long long>(w.pw[q]),
					                                       static_cast<unsigned long long>(v.pw[q]),
					                                       in_ring(w.pw[q]) || in_ring(v.pw[q]) ? "(anillo)" : ""));
				}
		}
		char words[96] = "";
		{
			size_t n = 0;
			for (uint32_t q = 0; q < TejRepro::kPushQ && n + 4 < sizeof(words); ++q)
				if (w.pw[q] != v.pw[q]) n += static_cast<size_t>(std::snprintf(words + n, sizeof(words) - n, "%s%u", n ? "," : "", q * 2));
		}
		std::string what;
		for (uint32_t c = 0; c < 6; ++c)
			if ((cats >> c) & 1u) what += (what.empty() ? "" : "+") + std::string(ParRender::VfCat[c]);
		const auto ep = CurrentEpochs();
		// (modo4-verifica) La causa: que estado leido por el trabajador difiere en la entrega.
		const char* causa = h3 != 0 ? "CAUSA bytes de CPU releidos distintos (descriptor/datos de usuario/tabla/constante: H3)"
		                    : h2 != 0 ? "CAUSA memoria leida limpia que ahora es de la GPU (H2)"
		                    : h1 != 0 ? "CAUSA rango de bufer sucio de CPU que la entrega no sube (H1)"
		                    : who != nullptr ? "CAUSA escritura del emulador entre traduccion y entrega (registro de efectos)"
		                    : ep.buffers != result.epochs.buffers || ep.images != result.epochs.images ||
		                            ep.mapping != result.epochs.mapping
		                        ? "CAUSA caches registradas/liberadas (epocas)"
		                    : (cats & 1u) != 0 ? "CAUSA pipeline/renderpass distinto (estado de registros o catalogo)"
		                    : (cats & (1u << 4)) != 0 ? "CAUSA estado dinamico distinto"
		                                              : "CAUSA no identificada (estado propio del traductor)";
		std::printf("[par-verifica] %s\n", causa);
		std::printf("[par-verifica] DIF serie %llu trozo %u seg %zu/%zu %s %u (op 0x%x) pos 0x%x/0x%x sub %u: %s | pipe "
		            "%016llx vs %016llx | push dw distintos [%s] {%s} | huecos antes %zu (dispatch %u), trad->entrega %.2f ms | "
		            "escrito entre medias: %s%s%s 0x%llx+0x%llx | epocas buf %s img %s map %s | H1 %llu (0x%llx) H2 %llu "
		            "(0x%llx) H3 %llu (0x%llx)\n",
		            static_cast<unsigned long long>(result.serial), result.chunk, index, st.closed.size(),
		            disp ? "dispatch" : "draw", static_cast<uint32_t>(i - w_from), op, hi, lo, w.sub, what.c_str(),
		            static_cast<unsigned long long>(w.x[TejRepro::CPipe]), static_cast<unsigned long long>(v.x[TejRepro::CPipe]),
		            words, vals, index, holes_disp,
		            static_cast<double>(NowNs() - (index == 0 ? result.start_ns : result.segment_ends[index - 1])) / 1e6,
		            who == nullptr ? "nada" : kinds[static_cast<size_t>(who->kind)], who == nullptr ? "" : "/",
		            who == nullptr ? "" : sources[static_cast<size_t>(who->source)],
		            static_cast<unsigned long long>(who != nullptr ? who->address : 0),
		            static_cast<unsigned long long>(who != nullptr ? who->size : 0),
		            ep.buffers != result.epochs.buffers ? "SI" : "no", ep.images != result.epochs.images ? "SI" : "no",
		            ep.mapping != result.epochs.mapping ? "SI" : "no", static_cast<unsigned long long>(h1),
		            static_cast<unsigned long long>(h1_at), static_cast<unsigned long long>(h2),
		            static_cast<unsigned long long>(h2_at), static_cast<unsigned long long>(h3),
		            static_cast<unsigned long long>(h3_at));
		// (bloque-dif) Un push que es la direccion de un bloque de tabla (sustituida por el hash de su contenido): que dwords
		// del bloque difieren, crudo trabajador/entrega y sustituido (A = direccion del anillo de subida, C = otra direccion
		// de dispositivo apuntada = bufer de la cache, - = no apuntada: valor tal cual).
		for (uint32_t q = 0; q < TejRepro::kPushQ; ++q) {
			if (w.pw[q] == v.pw[q]) continue;
			TejRepro::BlockDump a, b;
			const bool ga = TejRepro::BlockDumpGet(w.pw[q], a), gb = TejRepro::BlockDumpGet(v.pw[q], b);
			if (!ga || !gb) {
				std::printf("[par-verifica] BLOQUE dw%u: sin volcado (trabajador %s, entrega %s)\n", q * 2, ga ? "si" : "no",
				            gb ? "si" : "no");
				continue;
			}
			const uint64_t lo = TejRepro::g_bda_lo.load(std::memory_order_relaxed), hi = TejRepro::g_bda_hi.load(std::memory_order_relaxed);
			std::string line;
			char        tmp[160];
			for (uint32_t d = 0; d < std::max(a.n, b.n) && line.size() < 900; ++d) {
				const uint32_t ra = d < a.n ? a.raw[d] : 0, rb = d < b.n ? b.raw[d] : 0;
				const uint32_t sa = d < a.n ? a.sub[d] : 0, sb = d < b.n ? b.sub[d] : 0;
				if (sa == sb) continue;
				const auto kind = [&](const TejRepro::BlockDump& x) {
					if (d >= x.n) return '?';
					const auto pair = [&](uint32_t k) { return x.raw[k] | uint64_t {x.raw[k + 1]} << 32; };
					const uint64_t p0 = d + 1 < x.n ? pair(d) : 0, p1 = d > 0 ? pair(d - 1) : 0;
					const auto     in = [&](uint64_t y) { return y >= lo && y < hi; };
					if (x.sub[d] != x.raw[d]) return in(p0) || in(p1) ? 'A' : 'C';
					return '-';
				};
				std::snprintf(tmp, sizeof(tmp), " %u:%08x/%08x(%c%c)", d, ra, rb, kind(a), kind(b));
				line += tmp;
			}
			std::printf("[par-verifica] BLOQUE dw%u: %u/%u dwords, distintos:%s\n", q * 2, a.n, b.n, line.c_str());
		}
		std::fflush(stdout);
	}
	if (seg_dif) ParRender::g_vf_segs_dif.fetch_add(1, std::memory_order_relaxed);
	// Tirado (nada entregado); sus huecos no cuentan en el informe.
	std::vector<const char*> reasons;
	for (const auto& hole: vres->holes) reasons.push_back(hole.reason);
	vres->serial = 0; // (par-entera: a verification's, not counted: EnteraNote)
	Finish(std::move(vres), 0);
	for (const auto* reason: reasons)
		if (auto it = m_hole_reasons.find(reason); it != m_hole_reasons.end() && it->second != 0) --it->second;
}

void Speculation::Before(Result& result, size_t index) {
	const Spec::EffectSourceScope source(Spec::EffectSource::Commit);
	auto&       resources = m_renderer.GetGpuResources();
	auto&       buffers   = m_renderer.GetBufferCache();
	auto&       textures  = m_renderer.GetTextureCache();
	auto&       scheduler = m_renderer.GetCommandScheduler();
	auto&       state     = result.state;
	const auto& segment   = state.closed[index];
	const auto  from      = index == 0 ? Spec::Counts {} : state.closed[index - 1].end;
	const auto& to        = segment.end;
	// (par-render etapa 2, medida) Each step of the preparation timed apart ([par-prep] line in the report): what of it
	// could leave the GPU thread is decided with these numbers (docs/PARALLEL-TRANSLATION.md section 10).
	uint64_t   prep_t = NowNs();
	const auto step   = [&](size_t part, uint64_t items) {
		const auto now = NowNs();
		m_prep_parts[part] += now - prep_t;
		m_prep_items[part] += items;
		prep_t = now;
	};
	BdaDirtyRegions::Publish();
	// In the scheduler's command buffer (submitted before the segment's): the ranges it writes obtained written
	// (their CPU-dirty pages uploaded, then GPU-owned), those it reads made current, its BDA reads prepared, and each
	// image where the work found it.
	RenderLockGuard lock(m_renderer.GetMutex());
	step(0, 1);
	{
		// (acb-wb) Su escritura de vuelta nativa se apunta en After, con el tick de despues del trabajo del segmento.
		const BufferCache::NativeWriteDeferScope defer_wb;
		for (size_t i = from.written; i < to.written; ++i) {
			const auto& range = state.written[i];
			(void)buffers.ObtainBuffer(range.begin, range.end - range.begin, true);
		}
	}
	step(1, to.written - from.written);
	for (size_t i = from.current; i < to.current; ++i) {
		const auto& range = state.current[i];
		buffers.EnsureBufferContents(range.begin, range.end - range.begin);
	}
	// (What the holes wrote on the CPU since, over ranges it reads on the GPU.)
	if (!m_effects.host_writes.Empty())
		for (size_t i = from.buffer_ranges; i < to.buffer_ranges; ++i) {
			const auto& range = state.buffer_ranges[i];
			if (!m_effects.host_write.May(range.begin, range.end - range.begin)) continue; // (commit-barato: nada que cortar)
			m_effects.host_writes.ForEachIntersection(range.begin, range.end - range.begin, [&](RangeSet::Range written) {
				buffers.EnsureBufferContents(written.address, written.size);
			});
		}
	// (par-h1, 12-13) KYTY_PAR_H1_SUBIR (encendido por defecto; =0 lo apaga; solo con el modo 4 y trabajadores): lo que
	// el trabajo lee en la GPU y la CPU del juego ensucio DESPUES de que el trabajador lo tradujera (y nadie sube: ni
	// "current", ni escrito, ni escrito por los huecos) se sube aqui, en el bufer del planificador que va ANTES del del
	// segmento: exactamente la prueba H1 de par-verifica (log 20261213-213755-240: 5630 rangos en 917 segmentos / 5 s
	// sin subir = el trabajo leia datos viejos = los parpadeos de efectos). SynchronizeBuffer sube solo las paginas
	// sucias. Orden: la escritura de la CPU es anterior a esta comprobacion (hilo de render, entrega), la copia se graba
	// antes que el segmento en la cola -> la GPU lee lo de ahora, igual que el camino normal (que sube al traducir en el
	// hilo de render). Si FindBuffer registrara algo, Changed lo ve tras Before (epocas) y la entrega para.
	if (ParRender::H1Subir()) {
		const auto t0 = NowNs();
		uint64_t   n = 0, bytes = 0;
		for (size_t i = from.buffer_ranges; i < to.buffer_ranges; ++i) {
			const auto& r = state.buffer_ranges[i];
			if (r.end <= r.begin || !buffers.IsRegionCpuModified(r.begin, r.end - r.begin)) continue;
			buffers.EnsureBufferContents(r.begin, r.end - r.begin);
			++n, bytes += r.end - r.begin;
		}
		ParRender::g_h1_checked.fetch_add(to.buffer_ranges - from.buffer_ranges, std::memory_order_relaxed);
		if (n != 0)
			ParRender::g_h1_up.fetch_add(n, std::memory_order_relaxed),
			    ParRender::g_h1_bytes.fetch_add(bytes, std::memory_order_relaxed),
			    ParRender::g_h1_segs.fetch_add(1, std::memory_order_relaxed);
		ParRender::g_h1_ns.fetch_add(NowNs() - t0, std::memory_order_relaxed);
	}
	step(2, to.current - from.current);
	if (segment.bda_all) {
		resources.PrepareBda();
	} else {
		for (size_t first = from.bda; first < to.bda; first += 128) {
			const std::span ranges(state.bda.data() + first, std::min<size_t>(128, to.bda - first));
			if (!resources.PrepareBdaReadRanges(ranges)) resources.PrepareBda();
		}
	}
	step(3, segment.bda_all ? 1 : to.bda - from.bda);
	for (size_t i = from.invalidated; i < to.invalidated; ++i) {
		const auto& range = state.invalidated[i];
		textures.InvalidateMemoryFromGPU(range.begin, range.end - range.begin, "speculation");
	}
	step(4, to.invalidated - from.invalidated);
	// (huecos CLEAR) The pending DCC fast clears of the targets its draws drew into (FindRenderTarget's, in order: before
	// the images are put where the work found them). Not pending any more: nothing, as the normal path.
	for (size_t i = from.pre_clears; i < to.pre_clears; ++i) {
		const auto& clear = state.pre_clears[i];
		EXIT_IF(clear.image->serial != clear.serial); // (nothing released images since: Epochs)
		const TextureCache::ImageDesc desc {clear.info, clear.view, TextureCache::BindingType::RenderTarget};
		Huecos::Add(textures.ApplyPendingDccClear(clear.id, desc) ? Huecos::ClearApplied : Huecos::ClearGone);
	}
	for (const auto& use: segment.images) {
		EXIT_IF(use.image->serial != use.serial); // (nothing released images since: Epochs)
		use.image->RestoreState(use.found, use.found_subresources, scheduler.Current().Handle());
	}
	step(5, segment.images.size());
}

void Speculation::After(Result& result, size_t index) {
	const Spec::EffectSourceScope source(Spec::EffectSource::Commit);
	auto&       buffers  = m_renderer.GetBufferCache();
	auto&       textures = m_renderer.GetTextureCache();
	auto&       state    = result.state;
	const auto& segment  = state.closed[index];
	const auto  from     = index == 0 ? Spec::Counts {} : state.closed[index - 1].end;
	const auto& to       = segment.end;
	// Its writes are the latest GPU work over those ranges; the images as it left them; the caches' LRU; the command
	// processor's guest memory writes.
	for (size_t i = from.written; i < to.written; ++i) {
		const auto& range = state.written[i];
		buffers.NoteSpeculativeWrite(range.begin, range.end - range.begin);
	}
	// (corte-acb4, KYTY_CORTE_ACB) Lo que este segmento escribe en la GPU, a los registros de efectos de las OTRAS
	// especulaciones en vuelo (la de la cola grafica y los modos 4 de las colas de computo), como la traduccion normal
	// (ObtainBuffer -> Spec::NoteGpuWrite). Sin esto, una DCB de un trabajador que copio en la CPU (CopyBuffer: NoteCpuCopy)
	// o leyo del anillo (NoteCleanRead) memoria que una ACB anterior en orden escribe en la GPU no paraba en su entrega
	// (y al reves): GIScene::ReadbackOcclusionResults (eboot 0x9a4330) leia una copia vieja del CBuffer de oclusion ->
	// cuenta basura -> crash 0x9a44c8 (log 20261214-042809-857). El propio registro no: su cadena (previous/record) lo ve.
	// Sin KYTY_CORTE_ACB (ningun registro de computo y no es una cola de computo): nada, identico.
	if (from.written != to.written &&
	    (m_compute || std::ranges::any_of(Spec::t_effects_c, [](const auto* log) { return log != nullptr; }))) {
		auto* const own = &m_log;
		auto* const e1  = Spec::t_effects;
		auto* const e2  = Spec::t_effects2;
		const auto  ec  = Spec::t_effects_c;
		if (Spec::t_effects == own) Spec::t_effects = nullptr;
		if (Spec::t_effects2 == own) Spec::t_effects2 = nullptr;
		for (auto*& log: Spec::t_effects_c)
			if (log == own) log = nullptr;
		for (size_t i = from.written; i < to.written; ++i)
			Spec::NoteGpuWrite(state.written[i].begin, state.written[i].end - state.written[i].begin);
		Spec::t_effects = e1, Spec::t_effects2 = e2, Spec::t_effects_c = ec;
	}
	for (auto& use: state.closed[index].images) {
		const Image::StateLock lock(*use.image);
		use.image->backing.state              = use.left;
		use.image->backing.subresource_states = std::move(use.left_subresources);
		use.image->transit_group              = use.left_group;
	}
	if (!state.closed[index].images.empty()) MoveImageStateEpoch();
	for (size_t i = from.touched_images; i < to.touched_images; ++i)
		textures.TouchSpeculated(*state.touched_images[i].first, state.touched_images[i].second);
	for (size_t i = from.touched_buffers; i < to.touched_buffers; ++i) buffers.TouchSpeculated(state.touched_buffers[i]);
	for (size_t i = from.writes; i < to.writes; ++i) {
		const auto& write = state.writes[i];
		if (write.copy) {
			// (copia-orden, KYTY_COPIA_ORDEN=0 lo apaga) La copia que el trabajador decidio hacer en la CPU (CopyBuffer: ni
			// origen ni destino escritos por la GPU EN SU TRADUCCION) se decide otra vez aqui, en su punto de orden, con la
			// regla del camino en orden: si AHORA la GPU tiene el origen o el destino (o hay imagen sobre el origen), la copia
			// va por la GPU detras del trabajo ya entregado (+ su instantanea de vuelta, como CopyLinear), no con un memcpy
			// de los bytes viejos de la memoria del juego (que ademas deja el destino en manos de la CPU: nadie lo descarga).
			if (CopiaOrden::On() && CopiaOrden::NeedsGpu(buffers, textures, write.address, write.value, write.size)) {
				RenderLockGuard lock(m_renderer.GetMutex());
				if (AcbDiag::On()) // (acb-diag3)
					AcbDiag::NoteCopyDone(write.address, write.value, write.size, 2, true, false,
					                      !Libs::LibKernel::Memory::ReadFaults(write.value, 8));
				buffers.CopyBuffer(write.address, write.value, write.size, false, false);
				buffers.ScheduleCopyFeedback(write.address, write.size);
				CopiaOrden::Note(m_compute, true, write.address, write.value, write.size);
			} else {
				if (AcbDiag::On()) // (acb-diag3: la copia de verdad, con las palabras del origen en ese momento)
					AcbDiag::NoteCopyDone(write.address, write.value, write.size, 1, buffers.IsRegionGpuModified(write.value, write.size),
					                      static_cast<bool>(textures.FindImageFromRange(write.value, write.size)),
					                      !Libs::LibKernel::Memory::ReadFaults(write.value, 8));
				buffers.CopyGuestMemory(write.address, write.value, write.size);
				CopiaOrden::Note(m_compute, false, write.address, write.value, write.size);
			}
		} else {
			std::memcpy(reinterpret_cast<void*>(write.address), &write.value, write.size);
			// (A speculation translated after it that read memory there before: Spec::EffectsLog.)
			Spec::NoteHostWrite(write.address, write.size);
			Spec::NoteLabel(write.address);
		}
	}
	if (from.feedbacks != to.feedbacks) {
		RenderLockGuard lock(m_renderer.GetMutex());
		for (size_t i = from.feedbacks; i < to.feedbacks; ++i)
			buffers.ScheduleCopyFeedback(state.feedbacks[i].begin, state.feedbacks[i].end - state.feedbacks[i].begin);
	}
}

Speculation::HoleRun Speculation::RunHole(Result& result, CommandProcessor& cp, size_t index) {
	const Spec::EffectSourceScope source(Spec::EffectSource::Hole);
	const auto& hole  = result.holes[index];
	if (hole.dwords == 0) return HoleRun::Done; // (buffercache-par: corte sin paquete)
	// (corte-acb) Un hueco de etiqueta visible para la CPU de una entrega del modo 4 con una ACB entregada a Kyty.Acb2 sin
	// confirmar: orden de un solo hilo (orden-acb). Se para ANTES de ejecutarlo (un hueco es un solo paquete: nada
	// aplicado), como en una espera; la DCB vuelve a la cola sin bloquear y la ACB se confirma antes de seguir aqui.
	if (!DetachedOn() && GuestGpu::OrdenAcbHole(hole.packet)) {
		CorteAcb::Add(CorteAcb::g.hole_blocks);
		return HoleRun::Blocked;
	}
	const auto& state = *result.hole_states[index];
	cp.CopyStateFrom(state, false);
	// (The draw state it starts from is not the shadow's.)
	auto& executor = m_renderer.GetRenderExecutor();
	DrawStateObserver::Invalidate();
	executor.NativeXprForgetState();
	Pm4Execution execution;
	const auto   start     = NowNs();
	const auto   processed = cp.Process(execution, {hole.packet, hole.dwords});
	m_hole_ns += NowNs() - start;
	DrawStateObserver::Invalidate();
	executor.NativeXprForgetState();
	// (A wait not satisfied yet: the commit waits there. Draws, dispatches and end-of-pipe events do not wait.)
	if (processed != Pm4ProcessResult::Complete) {
		EXIT_IF(!CommandProcessor::AtWait(execution));
		++m_waits_blocked;
		return HoleRun::Blocked;
	}
	++m_holes_run;
	// The work after it assumed it changed no processor state but its registers' (they are the same). (What it wrote
	// and retired: Spec::Effects, checked before each segment.)
	if (!cp.SameDrawState(state)) return ++m_stop_reasons["commit: a hole changed the draw state"], HoleRun::Changed;
	return HoleRun::Done;
}

void Speculation::Finish(std::unique_ptr<Result> result, size_t first) {
	auto& scheduler = m_renderer.GetCommandScheduler();
	auto& r         = *result;
	for (const auto& hole: r.holes) ++m_hole_reasons[hole.reason];
	EnteraNote(r); // (par-entera)
	if (first < r.state.closed.size() || !r.recorder->recorded.empty() || r.recorder->open != SIZE_MAX)
		scheduler.DiscardRecorded(*r.recorder);
	// (Its rings' data is read by the command buffers it submitted, done with the last; none submitted: free now. Not
	// the open command buffer's tick: a speculation thread waiting for its ring would wait for a submission that may
	// wait for it.)
	const auto tick    = r.last_tick;
	const auto pending = r.recorder->pending_tick;
	auto&      owner   = *r.owner;
	if (!r.recorder->own_thread) ResolvePending(owner, pending, tick);
	std::lock_guard lock(m_mutex);
	// (A speculation thread's: released when it begins its next translation.)
	// (tej-cose, KYTY_TEJ=4: la sombra retiene sus anillos hasta el tick del render que reprodujo sus draws)
	if (r.recorder->own_thread && (Spec::t_hold_hook == nullptr || !Spec::t_hold_hook(pending)))
		owner.resolved.emplace_back(pending, tick);
	// (Its pending writes are made or dropped: what was translated after it reads through its command buffer's record
	// while that is not done, else memory.)
	Unlink(&r.state, RecordOf(r.serial, r.chunk));
	r.retired = ++m_clock;
	owner.free.push_back(std::move(result));
}

// (par-entera) A committed or dropped result (render thread, Finish): its frame light (no chunked result in it) or heavy,
// its holes and reasons with that frame's once the next frame's first comes.
void Speculation::EnteraNote(const Result& r) {
	if (r.serial == 0) return; // (a verification's; the tej shadow is another Speculation: its own members)
	const auto frame = m_renderer.FrameNumber();
	if (frame != m_ent_frame) {
		if (m_ent_frame != UINT64_MAX && m_ent_f_results != 0) {
			auto& holes   = m_ent_frame_heavy ? m_ent_h_holes : m_ent_l_holes;
			auto& segs    = m_ent_frame_heavy ? m_ent_h_segs : m_ent_l_segs;
			auto& results = m_ent_frame_heavy ? m_ent_h_results : m_ent_l_results;
			auto& reasons = m_ent_frame_heavy ? m_ent_h_reasons : m_ent_l_reasons;
			++(m_ent_frame_heavy ? m_ent_heavy_frames : m_ent_light_frames);
			holes += m_ent_f_holes, segs += m_ent_f_segs, results += m_ent_f_results;
			for (const auto& [reason, n]: m_ent_f_reasons) reasons[reason] += n;
		}
		m_ent_frame       = frame;
		m_ent_frame_heavy = false;
		m_ent_f_holes = m_ent_f_segs = m_ent_f_results = 0;
		m_ent_f_reasons.clear();
	}
	if (r.whole) ++m_ent_results;
	else m_ent_frame_heavy = true;
	++m_ent_f_results;
	m_ent_f_holes += r.holes.size();
	m_ent_f_segs += r.segment_ends.size();
	for (const auto& hole: r.holes) ++m_ent_f_reasons[hole.reason];
}

void Speculation::ShadowRelease(uint64_t pending, uint64_t tick) {
	std::lock_guard lock(m_mutex);
	m_translators[0]->resolved.emplace_back(pending, tick);
}

void Speculation::ResolvePending(Translator& translator, uint64_t pending, uint64_t tick) {
	::FrameNativo2::OnPendingResolved(pending, tick); // (v19f: la cuarentena de FN2 espera a este tick, no al pendiente)
	translator.table_upload->ResolvePendingTicks(pending, tick);
	translator.shader_upload->ResolvePendingTicks(pending, tick);
	translator.draw->ResolvePendingTicks(pending, tick);
	translator.compute->ResolvePendingTicks(pending, tick);
}

uint64_t Speculation::ReportEvery() {
	static const uint64_t every = [] {
		const char* v = std::getenv("KYTY_PAR_INFORME");
		const long  k = v != nullptr ? std::strtol(v, nullptr, 10) : 0;
		return k > 0 ? static_cast<uint64_t>(k) : uint64_t {300};
	}();
	return every;
}

void Speculation::ReportIfDue() {
	// (par-ligero) Only by frames: the commit count's multiple-of-2000 rule would print at every light one while it
	// does not move.
	if (m_renderer.FrameNumber() - m_report_frame >= ReportEvery()) Report();
}

void Speculation::Report() {
	// (par-render medida, 12-13) Antes solo cada 2000 DCB comprometidas: con KYTY_SOMBRAS_HILO=3 o ventanas A/B cortas
	// no llegaba nunca (log 20261212-200834-824: ninguna linea "main thread ... (prepare"). Ahora tambien cada
	// KYTY_PAR_INFORME fotogramas (300 por defecto, ~5 s) con algo comprometido.
	const uint64_t every = ReportEvery();
	if (m_compute && m_renderer.FrameNumber() - m_report_frame < every) return; // (corte-acb3: solo por fotogramas)
	if (!m_compute && (m_whole + m_partly + m_none) % 2000 != 0 && m_renderer.FrameNumber() - m_report_frame < every) return;
	if (m_compute) { // (corte-acb3) Solo lo suyo: los contadores globales del modo 4 son de la cola grafica.
		const auto frame  = m_renderer.FrameNumber();
		const auto frames = static_cast<double>(std::max<uint64_t>(frame - m_report_frame, 1));
		m_report_frame    = frame;
		const auto ms     = [&](uint64_t ns) { return static_cast<double>(ns) / 1e6 / frames; };
		std::printf("[corte-acb3] cola 0x%x por fotograma: ACB enteras %.1f, en parte %.1f, ninguna %.1f; segmentos %.1f, huecos "
		            "%.1f; trabajador conservado %.2f ms, tirado %.2f ms; entrega %.2f ms (preparar %.2f, enviar %.2f, despues "
		            "%.2f, huecos %.2f); esperas al trabajador %.2f ms; sin trozo listo %.1f; arranque medio %.3f ms",
		            static_cast<unsigned>(m_queue_event_id), m_whole / frames, m_partly / frames, m_none / frames,
		            m_segments / frames, m_holes_run / frames, ms(m_kept_ns), ms(m_lost_ns), ms(m_commit_ns), ms(m_prepare_ns),
		            ms(m_submit_ns), ms(m_after_ns), ms(m_hole_ns), ms(m_wait_ns), m_ahead_misses / frames,
		            m_started != 0 ? static_cast<double>(m_start_delay_ns) / 1e6 / static_cast<double>(m_started) : 0.0);
		std::vector<std::pair<const char*, uint64_t>> sorted(m_stop_reasons.begin(), m_stop_reasons.end());
		std::ranges::sort(sorted, [](const auto& x, const auto& y) { return x.second > y.second; });
		std::printf("; paradas:");
		for (size_t i = 0; i < sorted.size() && i < 6; ++i)
			std::printf(" %s %llu", sorted[i].first, static_cast<unsigned long long>(sorted[i].second));
		std::printf("\n");
		std::fflush(stdout);
		m_stop_reasons.clear(), m_hole_reasons.clear();
		m_whole = m_partly = m_none = m_segments = m_holes_run = m_waits_blocked = 0;
		m_kept_ns = m_lost_ns = m_commit_ns = m_hole_ns = m_queue_ns = 0;
		m_prepare_ns = m_submit_ns = m_after_ns = m_chunks_committed = 0;
		{
			std::lock_guard lock(m_mutex);
			m_wait_ns = m_ahead_misses = m_start_delay_ns = m_started = m_waits_for_ahead = 0;
		}
		return;
	}
	if (Modo4Mezcla::Mode() != 0) { // (modo4-mezcla) draws del trabajador con mezcla de color / total, por fotograma
		const auto frames = static_cast<double>(std::max<uint64_t>(m_renderer.FrameNumber() - m_report_frame, 1));
		const auto blend  = Modo4Mezcla::g_blend.exchange(0, std::memory_order_relaxed);
		const auto draws  = Modo4Mezcla::g_draws.exchange(0, std::memory_order_relaxed);
		std::printf("[modo4-mezcla] modo %d: draws del trabajador con mezcla %.1f/fot de %.1f/fot (%.1f %%)%s\n",
		            Modo4Mezcla::Mode(), static_cast<double>(blend) / frames, static_cast<double>(draws) / frames,
		            draws != 0 ? 100.0 * static_cast<double>(blend) / static_cast<double>(draws) : 0.0,
		            Modo4Mezcla::Mode() == 2 ? " -> huecos en orden (tiempo en 'huecos' de la linea del modo 4)" : "");
	}
	const auto print = [](const char* title, std::unordered_map<const char*, uint64_t>& counts) {
		std::vector<std::pair<const char*, uint64_t>> sorted(counts.begin(), counts.end());
		std::ranges::sort(sorted, [](const auto& a, const auto& b) { return a.second > b.second; });
		std::printf("; %s:", title);
		for (const auto& [reason, count]: sorted) std::printf(" %s %llu", reason, static_cast<unsigned long long>(count));
		counts.clear();
	};
	const auto frame  = m_renderer.FrameNumber();
	// (par-render: with KYTY_PAR_RENDER_AB only the B windows' DCB come here: per frame of a B window, by the share pushed.)
	const double share  = ParRender::TakePushedShare();
	const auto frames = static_cast<double>(std::max<uint64_t>(frame - m_report_frame, 1)) * (share > 0.01 ? share : 1.0);
	m_report_frame    = frame;
	const auto ms     = [&](uint64_t ns) { return static_cast<double>(ns) / 1e6 / frames; };
	if (ParRender::AbConfigured())
		std::printf("[par-render] informe por fotograma de ventana B (%.0f %% de las DCB graficas fueron a los %u hilos)\n",
		            share * 100.0, static_cast<unsigned>(m_translators.size()));
	std::printf("%s: %llu whole, %llu partly, %llu not committed; %llu segments, %llu holes (%llu waits blocked); "
	            "ahead: %llu being translated, %llu not yet; blind %llu (stopped %llu of %llu); per frame: queue %.2f ms, "
	            "translation kept %.2f ms, lost %.2f ms, commit %.2f ms (holes %.2f ms), waits %.2f ms; start delay %.2f ms; "
	            "translations %llu/%llu/%llu/%llu/%llu/%llu (<0.5/1/2/4/8 ms/more, longest %.1f ms)",
	            m_name, static_cast<unsigned long long>(m_whole), static_cast<unsigned long long>(m_partly),
	            static_cast<unsigned long long>(m_none), static_cast<unsigned long long>(m_segments),
	            static_cast<unsigned long long>(m_holes_run), static_cast<unsigned long long>(m_waits_blocked),
	            static_cast<unsigned long long>(m_waits_for_ahead), static_cast<unsigned long long>(m_ahead_misses),
	            static_cast<unsigned long long>(m_blind), static_cast<unsigned long long>(m_blind_stopped),
	            static_cast<unsigned long long>(m_stopped),
	            ms(m_queue_ns), ms(m_kept_ns), ms(m_lost_ns), ms(m_commit_ns - m_hole_ns), ms(m_hole_ns), ms(m_wait_ns),
	            m_started != 0 ? static_cast<double>(m_start_delay_ns) / 1e6 / static_cast<double>(m_started) : 0.0,
	            static_cast<unsigned long long>(m_durations[0]), static_cast<unsigned long long>(m_durations[1]),
	            static_cast<unsigned long long>(m_durations[2]), static_cast<unsigned long long>(m_durations[3]),
	            static_cast<unsigned long long>(m_durations[4]), static_cast<unsigned long long>(m_durations[5]),
	            static_cast<double>(m_longest_ns) / 1e6);
	// (spec5) The GPU thread's time against the workers': what the speculation leaves on the main thread per frame
	// (its queue time: commits - preparation, submission, after, holes -, waits, and the normal translation), and the
	// segment count (per-segment delivery).
	std::printf("%s: main thread %.2f ms/frame (prepare %.2f, submit %.2f, after %.2f, holes %.2f, waits %.2f, rest %.2f), "
	            "workers %.2f ms/frame (kept %.2f, lost %.2f); %.1f segments/frame, chunk %u draws\n",
	            m_name, ms(m_queue_ns), ms(m_prepare_ns), ms(m_submit_ns), ms(m_after_ns), ms(m_hole_ns), ms(m_wait_ns),
	            ms(m_queue_ns > m_commit_ns + m_wait_ns ? m_queue_ns - m_commit_ns - m_wait_ns : 0),
	            ms(m_kept_ns + m_lost_ns), ms(m_kept_ns), ms(m_lost_ns), static_cast<double>(m_chunks_committed) / frames,
	            ChunkWorkSize());
	Huecos::Report(frames); // (huecos) [huecos] line
	if (Corte::ParOn()) { // (corte-par) per frame of a pushed window
		static uint64_t vram_before = 0;
		uint64_t        vram = 0, budget = 0;
		const bool      have = LocalPlatform::QueryVideoMemory(&vram, &budget);
		const double    dv   = have && vram_before != 0 ? (static_cast<double>(vram) - static_cast<double>(vram_before)) / 1048576.0 : 0.0;
		if (have) vram_before = vram;
		auto take = [](std::atomic<uint64_t>& a) { return static_cast<double>(a.exchange(0, std::memory_order_relaxed)); };
		const double sw = take(Corte::gp.seg_worker), sr = take(Corte::gp.seg_render), tw = take(Corte::gp.trozos_worker),
		             tr = take(Corte::gp.trozos_render), ww = take(Corte::gp.work_worker), wr = take(Corte::gp.work_render),
		             db = take(Corte::gp.dcb_big), ds = take(Corte::gp.dcb_small);
		const double main_cost = ms(m_prepare_ns + m_submit_ns + m_after_ns + m_hole_ns + m_wait_ns);
		std::printf("[corte-par] por fotograma: segmentos a trabajadores %.1f (trozos %.1f, trabajo %.0f) / al render %.1f (trozos "
		            "%.1f, trabajo %.0f); DCB con segmento grande %.1f, sin %.1f; trabajadores %.2f ms (conservado %.2f, re-traducido "
		            "en el render %.2f); render ahorrado ~%.2f ms (conservado - entrega %.2f: preparar+enviar+despues+huecos+esperas); "
		            "esperas del secuenciador %.2f ms; re-validaciones: paradas %.2f (re-traduccion), subidas H1 %.2f; VRAM %+.0f MB "
		            "desde el informe anterior\n",
		            sw / frames, tw / frames, ww / frames, sr / frames, tr / frames, wr / frames, db / frames, ds / frames,
		            ms(m_kept_ns + m_lost_ns), ms(m_kept_ns), ms(m_lost_ns), ms(m_kept_ns) - main_cost, main_cost, ms(m_wait_ns),
		            static_cast<double>(m_stopped) / frames,
		            static_cast<double>(ParRender::g_h1_up.load(std::memory_order_relaxed)) / frames, dv);
		// (corte-par2) Ms off the render thread per category (worker time kept = translation the render thread no longer does).
		{
			const double k1 = take(Corte::gp.kept_p1_ns) / 1e6, k2 = take(Corte::gp.kept_p2_ns) / 1e6,
			             l1 = take(Corte::gp.lost_p1_ns) / 1e6, l2 = take(Corte::gp.lost_p2_ns) / 1e6,
			             s2 = take(Corte::gp.p2_seg), w2 = take(Corte::gp.p2_work), d2 = take(Corte::gp.p2_dcb),
			             t2 = take(Corte::gp.p2_trozos);
			std::printf("[corte-par2] %s (umbral %u, PAR %u), por fotograma: ms quitados al render: segmentos >=%u %.2f (re-traducido "
			            "%.2f) / solo PAR2 (%u-%u) %.2f (re-traducido %.2f); PAR2: segmentos %.1f (trozos %.1f, trabajo %.0f), DCB "
			            "empujadas solo por PAR2 %.1f; ACB/compute: 0 (no paralelizado)\n",
			            Corte::Par2On() ? "PUESTO" : "apagado", Corte::MinWork(), Corte::Par1Min(), Corte::Par1Min(), k1 / frames,
			            l1 / frames, Corte::Par2Min(), Corte::Par1Min() - 1, k2 / frames, l2 / frames, s2 / frames, t2 / frames,
			            w2 / frames, d2 / frames);
		}
		// (corte-lote) Segments carried into the next submission instead of a vkQueueSubmit each, and why not.
		auto& lote = CommandScheduler::g_lote;
		std::printf("[corte-lote] %s, por fotograma: segmentos llevados a la siguiente entrega %.1f, entregas que los llevaron "
		            "%.1f, segmentos entregados solos %.1f (GPU sin cola %.1f, sin sitio/sin buffer abierto %.1f)\n",
		            Corte::LoteOn() ? "PUESTO" : "apagado", static_cast<double>(take(lote.carried)) / frames,
		            static_cast<double>(take(lote.merged_submits)) / frames, static_cast<double>(take(lote.recorded_submits)) / frames,
		            static_cast<double>(take(lote.refused_backlog)) / frames, static_cast<double>(take(lote.refused_room)) / frames);
	}
	// (espera-pase) What bounds the render in the parallel region: whole submission tails translated the normal way
	// because the render got to a chunk before the state pass cut it, and the waits for the pass (KYTY_PAR_ESPERA_PASE).
	std::printf("[espera-pase] %s, por fotograma: traduccion normal en la region %.2f ms; trozos sin cortar al llegar el render: "
	            "cola entera de la DCB al render %.2f, solo ese trozo %.2f; esperas a la pasada %.2f (%.3f ms, cortado a tiempo "
	            "%.2f, plazo agotado %.2f)\n",
	            EsperaPase::On() ? "ARREGLO PUESTO" : "arreglo apagado", ms(m_ep_normal_ns), static_cast<double>(m_ep_tail) / frames,
	            static_cast<double>(m_ep_chunk) / frames, static_cast<double>(m_ep_waits) / frames, ms(m_ep_wait_ns),
	            static_cast<double>(m_ep_hits) / frames, static_cast<double>(m_ep_timeouts) / frames);
	std::printf("[espera-pase] por que no estaba cortado (por fotograma): pasada en la DCB sin ningun trozo aun %.2f, con trozos "
	            "pero no este %.2f, pasada atras en otra DCB %.2f, pasada rota esperando al render %.2f, pasada ya pasada/sin "
	            "entrada %.2f; en el primer trozo %.2f\n",
	            static_cast<double>(m_ep_why[0]) / frames, static_cast<double>(m_ep_why[1]) / frames,
	            static_cast<double>(m_ep_why[2]) / frames, static_cast<double>(m_ep_why[3]) / frames,
	            static_cast<double>(m_ep_why[4]) / frames, static_cast<double>(m_ep_first) / frames);
	{ // (fuera-region, medida) The GPU thread's Process time outside the parallel region, by kind, and Done().
		uint64_t o[OutKinds], n[OutKinds];
		for (size_t i = 0; i < OutKinds; ++i) {
			o[i] = m_out_ns[i].exchange(0, std::memory_order_relaxed);
			n[i] = m_out_n[i].exchange(0, std::memory_order_relaxed);
		}
		std::printf("[fuera-region] hilo de render por fotograma fuera de la region paralela: DCB con CCB %.2f ms (%.1f), DCB no "
		            "empujadas %.2f ms (%.1f), colas de computo/ACB %.2f ms (%.1f), flip/fin de fotograma %.2f ms (%.1f); Done (copia "
		            "del estado por DCB) %.2f ms (%.1f); Process de las DCB de la region %.2f ms (%.1f; menos 'queue' = fuera del bucle de "
		            "trozos)\n",
		            ms(o[OutCcb]), static_cast<double>(n[OutCcb]) / frames, ms(o[OutNotPushed]),
		            static_cast<double>(n[OutNotPushed]) / frames, ms(o[OutCompute]), static_cast<double>(n[OutCompute]) / frames,
		            ms(o[OutFlip]), static_cast<double>(n[OutFlip]) / frames, ms(o[OutDone]),
		            static_cast<double>(n[OutDone]) / frames, ms(o[OutRegion]), static_cast<double>(n[OutRegion]) / frames);
	}
	m_ep_tail = m_ep_chunk = m_ep_waits = m_ep_hits = m_ep_timeouts = m_ep_wait_ns = m_ep_normal_ns = m_ep_first = 0;
	m_ep_why = {};
	// (par-trozo) Of the waits, those for a command buffer's first chunk (count/frame, ms/frame), and the chunks the
	// KYTY_PAR_TROZO_RAMPA ramp cut short (per frame).
	std::printf("[par-trozo] esperas al primer trozo %.1f/frame %.2f ms de %.1f/frame %.2f ms; trozos cortos de la rampa "
	            "%.1f/frame\n",
	            static_cast<double>(m_waits_first) / frames, ms(m_wait_first_ns),
	            static_cast<double>(m_waits_for_ahead) / frames, ms(m_wait_ns), static_cast<double>(m_ramp_chunks) / frames);
	m_waits_first = m_wait_first_ns = m_ramp_chunks = 0;
	{ // (par-entera) Whole small DCBs (one chunk each, to the workers) and light / heavy frames' holes, separately.
		const auto ent   = ParRender::g_ent_dcb.exchange(0, std::memory_order_relaxed);
		const auto draws = ParRender::g_ent_draws.exchange(0, std::memory_order_relaxed);
		uint64_t   start_ns = 0, started = 0;
		{
			std::lock_guard lock(m_mutex);
			start_ns = std::exchange(m_ent_start_ns, 0);
			started  = std::exchange(m_ent_started, 0);
		}
		const auto per = [](uint64_t a, uint64_t b) { return b != 0 ? static_cast<double>(a) / static_cast<double>(b) : 0.0; };
		std::printf("[par-entera] KYTY_PAR_ENTERA=%u: DCB enteras empujadas %.1f/frame (%.1f draws cada una), comprometidas "
		            "%.1f/frame; empuje->inicio %.3f ms de media; esperas a su trozo %.1f/frame %.2f ms; fotogramas ligeros "
		            "(sin trozos de DCB grandes) %llu: %.1f traducciones/frame, segmentos %.1f, huecos %.1f (%.0f %%); "
		            "pesados %llu: %.1f traducciones/frame, segmentos %.1f, huecos %.1f (%.0f %%)",
		            ParRender::EnteraUmbral(), static_cast<double>(ent) / frames, per(draws, ent),
		            static_cast<double>(m_ent_results) / frames, per(start_ns, started) / 1e6,
		            static_cast<double>(m_ent_waits) / frames, ms(m_ent_wait_ns),
		            static_cast<unsigned long long>(m_ent_light_frames), per(m_ent_l_results, m_ent_light_frames),
		            per(m_ent_l_segs, m_ent_light_frames), per(m_ent_l_holes, m_ent_light_frames),
		            100.0 * per(m_ent_l_holes, m_ent_l_holes + m_ent_l_segs),
		            static_cast<unsigned long long>(m_ent_heavy_frames), per(m_ent_h_results, m_ent_heavy_frames),
		            per(m_ent_h_segs, m_ent_heavy_frames), per(m_ent_h_holes, m_ent_heavy_frames),
		            100.0 * per(m_ent_h_holes, m_ent_h_holes + m_ent_h_segs));
		print("huecos en fotogramas ligeros", m_ent_l_reasons);
		print("huecos en fotogramas pesados", m_ent_h_reasons);
		std::printf("\n");
		m_ent_results = m_ent_waits = m_ent_wait_ns = m_ent_light_frames = m_ent_heavy_frames = 0;
		m_ent_l_holes = m_ent_l_segs = m_ent_l_results = m_ent_h_holes = m_ent_h_segs = m_ent_h_results = 0;
	}
	{ // (par-ligero) Per DCB at its push: few draws, the GPU thread the normal way; the rest to the workers.
		const auto lig   = ParRender::g_lig_dcb.exchange(0, std::memory_order_relaxed);
		const auto lig_d = ParRender::g_lig_draws.exchange(0, std::memory_order_relaxed);
		const auto lig_t = ParRender::g_lig_ns.exchange(0, std::memory_order_relaxed);
		const auto spe   = ParRender::g_spec_dcb.exchange(0, std::memory_order_relaxed);
		const auto spe_d = ParRender::g_spec_draws.exchange(0, std::memory_order_relaxed);
		std::printf("[par-ligero] KYTY_PAR_LIGERO=%u, por fotograma: DCB a los trabajadores %.1f (%.0f draws+disp, %.2f ms "
		            "del hilo de render), ligeras al hilo de render %.1f (%.0f draws+disp, %.2f ms)\n",
		            ParRender::LigeroUmbral(), static_cast<double>(spe) / frames, static_cast<double>(spe_d) / frames,
		            ms(m_queue_ns), static_cast<double>(lig) / frames, static_cast<double>(lig_d) / frames, ms(lig_t));
	}
	if (ParRender::ShadowOnly()) // (sombras-hilo, KYTY_SOMBRAS_HILO=3)
		std::printf("[sombras-hilo] tramos solo-profundidad a los hilos %.1f/frame, tramos del hilo de render %.1f/frame "
		            "(ahorro del hilo de render = 'translation kept' menos commit/holes/waits de esta linea)\n",
		            static_cast<double>(ParRender::g_tramos_sombra.exchange(0, std::memory_order_relaxed)) / frames,
		            static_cast<double>(ParRender::g_tramos_otros.exchange(0, std::memory_order_relaxed)) / frames);
	std::printf("[par-efectos] KYTY_PAR_EFECTOS=%d: draws indirectos de los hilos tras un dispatch de su DCB %.1f/frame, "
	            "hechos hueco por argumentos aun sin escribir por la GPU %.1f/frame\n",
	            ParRender::EfectosFix() ? 1 : 0,
	            static_cast<double>(ParRender::g_efectos_vistos.exchange(0, std::memory_order_relaxed)) / frames,
	            static_cast<double>(ParRender::g_efectos_huecos.exchange(0, std::memory_order_relaxed)) / frames);
	// (par-efectos 3) Rules T / C and the draws no rule covers that read arguments the GPU writes on the CPU (riesgo).
	std::printf("[par-efectos3] T(KYTY_PAR_EFECTOS_TODOS)=%d C(KYTY_PAR_EFECTOS_CADENA)=%d, por fotograma: indirectos tras "
	            "dispatch no indexados %.1f, indexados %.1f; con argumentos de la GPU aun sin entregar en su cadena %.1f; "
	            "huecos T %.1f, huecos C %.1f; RIESGO sin cubrir %.1f\n",
	            ParRender::EfectosTodos() ? 1 : 0, ParRender::EfectosCadena() ? 1 : 0,
	            static_cast<double>(ParRender::g_ef_vistos_noidx.exchange(0, std::memory_order_relaxed)) / frames,
	            static_cast<double>(ParRender::g_ef_vistos_idx.exchange(0, std::memory_order_relaxed)) / frames,
	            static_cast<double>(ParRender::g_ef_cadena_vistos.exchange(0, std::memory_order_relaxed)) / frames,
	            static_cast<double>(ParRender::g_ef_huecos_t.exchange(0, std::memory_order_relaxed)) / frames,
	            static_cast<double>(ParRender::g_ef_huecos_c.exchange(0, std::memory_order_relaxed)) / frames,
	            static_cast<double>(ParRender::g_ef_riesgo.exchange(0, std::memory_order_relaxed)) / frames);
	if (ParRender::H1Subir()) { // (par-h1) coste del arreglo en el hilo de render
		const auto t = [](std::atomic<uint64_t>& a) { return static_cast<double>(a.exchange(0, std::memory_order_relaxed)); };
		const double chk = t(ParRender::g_h1_checked), up = t(ParRender::g_h1_up), by = t(ParRender::g_h1_bytes),
		             sg = t(ParRender::g_h1_segs), ns = t(ParRender::g_h1_ns);
		std::printf("[par-h1] KYTY_PAR_H1_SUBIR=1, por fotograma: rangos GPU mirados %.1f, sucios de CPU tras traducir "
		            "subidos en la entrega %.2f (en %.2f segmentos), tamano de esos rangos %.3f MB (cota alta: se suben solo "
		            "sus paginas sucias), coste en el hilo de render %.3f ms\n",
		            chk / frames, up / frames, sg / frames, by / frames / 1048576.0, ns / frames / 1e6);
	}
	if (m_verifier) { // (par-verifica, KYTY_PAR_VERIFICA=1: totales del intervalo, no por fotograma)
		const auto t = [](std::atomic<uint64_t>& a) {
			return static_cast<unsigned long long>(a.exchange(0, std::memory_order_relaxed));
		};
		const auto segs = t(ParRender::g_vf_segs), segs_dif = t(ParRender::g_vf_segs_dif), skip = t(ParRender::g_vf_saltados);
		const auto draws = t(ParRender::g_vf_draws), disp = t(ParRender::g_vf_disp), same = t(ParRender::g_vf_iguales);
		const auto miss = t(ParRender::g_vf_faltan), dd = t(ParRender::g_vf_dif_draw), dc = t(ParRender::g_vf_dif_disp);
		const auto h1 = t(ParRender::g_vf_h1), h1s = t(ParRender::g_vf_h1_segs), h2 = t(ParRender::g_vf_h2),
		           h2s = t(ParRender::g_vf_h2_segs), dh = t(ParRender::g_vf_dif_con_h), de = t(ParRender::g_vf_dif_efecto);
		const auto h3 = t(ParRender::g_vf_h3), h3s = t(ParRender::g_vf_h3_segs), un = t(ParRender::g_vf_un_lado);
		unsigned long long cat[6];
		for (size_t c = 0; c < 6; ++c) cat[c] = t(ParRender::g_vf_cat[c]);
		std::printf("[par-verifica] segmentos verificados %llu (con diferencias %llu, saltados %llu) | draws %llu dispatches "
		            "%llu: iguales %llu, DISTINTOS draws %llu dispatches %llu (de ellos indirectos no indexados = particulas "
		            "%llu; en segmentos con H1/H2 %llu), sin pareja (hueco/corte en la verificacion) %llu | por categoria: "
		            "pipeline %llu descriptores %llu push %llu vb/ib %llu dinamico %llu argumentos %llu | H1 rangos GPU sucios "
		            "de CPU sin subir %llu (en %llu segmentos) | H2 lecturas CPU ahora de la GPU %llu (en %llu segmentos) | H3 "
		            "bytes leidos en la CPU que ya no son esos %llu (en %llu segmentos) | sin grabar en un solo lado (pipeline 0) %llu\n",
		            segs, segs_dif, skip, draws, disp, same, dd, dc, de, dh, miss, cat[0], cat[1], cat[2], cat[3], cat[4],
		            cat[5], h1, h1s, h2, h2s, h3, h3s, un);
		std::printf("[par-verifica] H1 TRAS PREPARAR (lo que la GPU leeria viejo de verdad) %llu rangos en %llu segmentos\n",
		            t(ParRender::g_vf_h1_post), t(ParRender::g_vf_h1_post_segs));
		std::printf("[par-verifica] (corte-anillo) push distintos SOLO por copias del anillo que la entrega recopio con los "
		            "bytes de ahora (no cuentan arriba: lo enviado ya es lo de la traduccion en orden) %llu\n",
		            static_cast<unsigned long long>(g_vf_dif_recopiado.exchange(0, std::memory_order_relaxed)));
	}
	if (Corte::ParOn() || CorteAnillo::g_noted.load(std::memory_order_relaxed) != 0) { // (corte-anillo)
		const auto t = [](std::atomic<uint64_t>& a) { return static_cast<double>(a.exchange(0, std::memory_order_relaxed)); };
		const double no = t(CorteAnillo::g_noted), ch = t(CorteAnillo::g_checked), rf = t(CorteAnillo::g_refreshed),
		             by = t(CorteAnillo::g_refreshed_bytes), sg = t(CorteAnillo::g_segs), ns = t(CorteAnillo::g_ns);
		std::printf("[corte-anillo] %s; por fotograma: copias de memoria del juego al anillo hechas por los trabajadores %.1f, "
		            "revisadas en la entrega %.1f, RECOPIADAS porque la CPU las cambio tras traducir %.2f (%.1f KB, en %.2f "
		            "segmentos) = destellos evitados; coste en el hilo de render %.3f ms; repetidas leidas una vez (velo) %.1f\n",
		            CorteAnillo::On() ? "PUESTO" : "APAGADO (KYTY_CORTE_ANILLO=0, solo medida)", no / frames, ch / frames, rf / frames, by / frames / 1024.0, sg / frames, ns / frames / 1e6,
		            t(CorteAnillo::g_dups) / frames);
	}
	if (!m_compute) Velo::Report(frames); // (velo; adelanta: tambien en el modo 4 solo)
	if (Corte::ParOn() || CorteLimpias::g_checked.load(std::memory_order_relaxed) != 0) { // (corte-limpias / corte-tex)
		const auto t = [](std::atomic<uint64_t>& a) { return static_cast<double>(a.exchange(0, std::memory_order_relaxed)); };
		const double ch = t(CorteLimpias::g_checked), st = t(CorteLimpias::g_stops), ns = t(CorteLimpias::g_ns),
		             tx = t(CorteTex::g_stops);
		std::printf("[corte-limpias] %s; por fotograma: lecturas de CPU de los trabajadores (descriptores, datos de usuario, "
		            "tablas) revisadas en la entrega %.1f, CAMBIADAS por la CPU tras traducir -> re-traduccion %.2f; texturas "
		            "ensuciadas por la CPU tras traducir -> re-traduccion %.2f = destellos evitados; coste en el hilo de render "
		            "%.3f ms\n",
		            CorteLimpias::On() ? "PUESTO" : "APAGADO (KYTY_CORTE_LIMPIAS=0, solo medida)", ch / frames, st / frames, tx / frames, ns / frames / 1e6);
	}
	std::printf("[par-expo] KYTY_PAR_EXPO=%d: DCB con la cadena de la exposicion (TAA, ComputeExposure 0x9e5570, "
	            "R_SUPER_RESOLUTION, postproceso) traducidas en el hilo de render %.2f/frame (%.1f trozos/frame)\n",
	            ParRender::ExposureMain() ? 1 : 0,
	            static_cast<double>(ParRender::g_expo_dcb.exchange(0, std::memory_order_relaxed)) / frames,
	            static_cast<double>(ParRender::g_expo_trozos.exchange(0, std::memory_order_relaxed)) / frames);
	// (par-render etapa 2, medida) The preparation by step, per frame: ms and items (ranges / images).
	{
		static constexpr const char* names[PrepParts] = {"cerrojo", "escritos(ObtainBuffer)", "leidos(EnsureBufferContents)",
		                                                 "BDA", "invalidar-tex", "imagenes(RestoreState)"};
		std::printf("[par-prep] preparar por paso, por fotograma:");
		for (size_t i = 0; i < PrepParts; ++i)
			std::printf(" %s %.3f ms (%.1f)", names[i], ms(m_prep_parts[i]),
			            static_cast<double>(m_prep_items[i]) / frames);
		std::printf("\n");
		m_prep_parts.fill(0);
		m_prep_items.fill(0);
	}
	{ // (commit-barato) La entrega por comprobacion, por fotograma (TSC calibrado con el reloj entre informes).
		const uint64_t tsc = __rdtsc(), now = NowNs();
		const double   tpn = m_check_tsc0 != 0 && now > m_check_ns0
		                         ? static_cast<double>(tsc - m_check_tsc0) / static_cast<double>(now - m_check_ns0)
		                         : 0.0;
		m_check_tsc0 = tsc, m_check_ns0 = now;
		static constexpr const char* names[CheckParts] = {"efectos(Take)", "Changed", "corte-limpias", "barrido+meta",
		                                                  "lecturas-limpias", "sets+copias+cadena+esperas", "corte-anillo",
		                                                  "verifica", "Before+envio+After"};
		if (tpn > 0.0) {
			std::printf("[commit-checks] entrega por comprobacion, por fotograma (%.1f segmentos):", static_cast<double>(m_check_items[0]) / frames);
			for (size_t i = 0; i < CheckParts; ++i)
				std::printf(" %s %.3f ms", names[i], static_cast<double>(m_check_ticks[i]) / tpn / frames / 1e6);
			std::printf("; lecturas limpias %.1f/fot\n", static_cast<double>(m_check_items[4]) / frames);
		}
		m_check_ticks.fill(0);
		m_check_items.fill(0);
	}
	ParCcd::Report(frames); // (par-ccd)
	m_prepare_ns = m_submit_ns = m_after_ns = m_chunks_committed = 0;
	m_waits_for_ahead = m_ahead_misses = 0;
	m_blind = m_stopped = m_blind_stopped = 0;
	m_kept_ns = m_lost_ns = m_commit_ns = m_hole_ns = m_queue_ns = 0;
	{
		std::lock_guard lock(m_mutex);
		m_wait_ns = m_start_delay_ns = m_started = m_longest_ns = 0;
		m_durations.fill(0);
	}
	print("stops", m_stop_reasons);
	print("holes", m_hole_reasons);
	std::printf("\n");
	std::fflush(stdout);
	m_whole = m_partly = m_none = m_segments = m_holes_run = m_waits_blocked = 0;
}

} // namespace Libs::Graphics
