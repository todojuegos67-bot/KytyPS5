#include "graphics/host_gpu/renderer/pipeline/pipelineCache.h"
#include "graphics/shader/recompiler/Rtq2Patch.h" // (rtq2: suelo estable, the disk key)

#include "common/assert.h"
#include "common/emulatorConfig.h"
#include "common/file.h"
#include "common/logging/log.h"
#include "common/profiler.h"
#include "graphics/guest_gpu/graphicsRun.h"
#include "graphics/guest_gpu/hardwareContext.h"
#include "graphics/host_gpu/renderer/colorRenderTarget.h"
#include "graphics/host_gpu/renderer/debug.h"
#include "graphics/host_gpu/renderer/depthRenderTarget.h"
#include "graphics/host_gpu/renderer/image/imageView.h"
#include "graphics/host_gpu/renderer/pipeline/driverCachePolicy.h"
#include "graphics/host_gpu/renderer/pipeline/moduleStore.h"
#include "graphics/host_gpu/renderer/pipeline/pipelineBinaries.h"
#include "graphics/host_gpu/renderer/pipeline/pipelineCacheBlobs.h"
#include "graphics/host_gpu/renderer/pipeline/shaderReadObserver.h"
#include "graphics/host_gpu/renderer/render.h"
#include "graphics/host_gpu/renderer/renderContext.h"
#include "graphics/shader/recompiler/ShaderRecompiler.h"
#include "graphics/shader/recompiler/backend/spirv/SpirvEmitter.h" // (ram-23: PixelQuadOperations, the disk key)
#include "graphics/shader/recompiler/frontend/translate/Translate.h"
#include "graphics/shader/recompiler/ir/passes/BindingLayout.h"
#include "graphics/shader/recompiler/ir/passes/LinearSrt.h"
#include "resource-plan-serial.h"
#include "graphics/shader/shaderCompiler.h"
#include "kernel/memory.h"
#include "kytyGitVersion.h"
#if __has_include("kytyTranslatorId.h")
#include "kytyTranslatorId.h" // (ram-23) KYTY_TRANSLATOR_ID, KYTY_TRANSLATOR_ENV: generate_translator_id.cmake
#endif
#ifndef KYTY_TRANSLATOR_ID
#define KYTY_TRANSLATOR_ID ""
#define KYTY_TRANSLATOR_SOURCES ""
#define KYTY_TRANSLATOR_ENV ""
#endif
#include "loader/systemContent.h"
#include "native-preparation-scratch.h"
#include "native-resource-state.h"
#include "shader-warmup-cache.h"
#include "scene-tags.h"
#include "scene-ruta.h" // (tirones-16gb, KYTY_RUTA: el precalentado por ruta de los PCs que no precalientan)
#include "local/memoria-ahorro.h" // (mem-22: KYTY_CACHE_DRIVER_MB)
#include "ram-emulador.h" // (ram-emulador: la linea [ram-emulador] y el tope de las especulativas de la ruta)
#include "shaders-contador.h" // (fork-weave-port, shcache: linea [shaders])

// (shcache) Un pipeline compilado por el driver (no del almacen estatico) despues del primer mapa: cuenta para [shaders].
static inline void CuentaPipelinePartida(bool from_store, bool render) {
	if (from_store || SceneTags::Current() == SceneTags::None) return;
	ShadersContador::g_pipelines_partida.fetch_add(1, std::memory_order_relaxed);
	if (render) ShadersContador::g_pipelines_render.fetch_add(1, std::memory_order_relaxed);
}
// (tirones-16gb) La linea [pipelines-render]: cada pipeline que el hilo de render tuvo que hacer el mismo en partida
// (CreateGraphicsPipeline/CreateComputePipeline, el camino normal), repartidas por que no estaban hechas: sin receta (su
// shader no se graba: nunca se precalientan), receta nueva (la primera vez que se ve: queda grabada y etiquetada en la
// escena para la proxima) o receta que la escena ya tenia (se pudo precalentar y no se hizo: sin RAM, sin precalentado o
// la ruta no la pidio a tiempo). Solo cuenta y escribe una linea como mucho cada 10 s si algo cambio.
namespace PipelinesRender {
inline std::atomic<uint64_t> g_total {0}, g_sin_receta {0}, g_nueva {0}, g_de_escena {0}, g_us {0};
inline void Cuenta(uint64_t recipe, bool tenia, std::chrono::steady_clock::time_point begin) {
	if (SceneTags::Current() == SceneTags::None) return;
	const auto now = std::chrono::steady_clock::now();
	g_total.fetch_add(1, std::memory_order_relaxed);
	g_us.fetch_add(static_cast<uint64_t>(std::chrono::duration_cast<std::chrono::microseconds>(now - begin).count()),
	               std::memory_order_relaxed);
	(recipe == 0 ? g_sin_receta : tenia ? g_de_escena : g_nueva).fetch_add(1, std::memory_order_relaxed);
	static std::chrono::steady_clock::time_point logged {}; // (solo el hilo de render, bajo el mutex de la cache)
	if (now - logged < std::chrono::seconds(10)) return;
	logged = now;
	std::printf("[pipelines-render] hechas por el hilo de render en partida: %llu (%.0f ms); %llu con receta que la escena ya "
	            "tenia (precalentables), %llu de receta nueva (primera vez que se ven: grabadas para la proxima), %llu sin "
	            "receta (shader que no se graba)\n",
	            static_cast<unsigned long long>(g_total.load(std::memory_order_relaxed)),
	            static_cast<double>(g_us.load(std::memory_order_relaxed)) / 1000.0,
	            static_cast<unsigned long long>(g_de_escena.load(std::memory_order_relaxed)),
	            static_cast<unsigned long long>(g_nueva.load(std::memory_order_relaxed)),
	            static_cast<unsigned long long>(g_sin_receta.load(std::memory_order_relaxed)));
	std::fflush(stdout);
}
} // namespace PipelinesRender
#include "live-census.h"
#include "live-counters.h"
#include "device-fault.h"
#include "local-platform.h"
#include "mode-toggle.h"
#include "slow-log.h"
#include "speculation-state.h"
#include "spin-gate.h"
#include "startup-progress.h"

#include <algorithm>
#include <array>
#include <atomic>
#include <bit>
#include <cctype>
#include <charconv>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <deque>
#include <mutex>
#include <fstream>
#include <functional>
#include <condition_variable>
#include <fmt/format.h>
#include <limits>
#include <map>
#include <memory>
#include <iterator>
#include <optional>
#include <set>
#include <span>
#include <spirv-tools/libspirv.hpp>
#include <string_view>
#include <thread>
#include <tuple>
#include <unordered_set>
#include <utility>
#include <vector>
#include <xxhash.h>

#include "sim-cpus.h" // (bloques: KYTY_SIM_CPUS en los repartos de fondo)

// (bloques) Las CPUs que cuentan los repartos de fondo (traduccion adelantada de shaders, warmup al lado del juego,
// hilos de compilacion): las simuladas con KYTY_SIM_CPUS (sim-cpus.h), como ya hacian la precompilacion y el warmup
// delante del juego (sim-cpus2). Antes contaban hardware_concurrency: con KYTY_SIM_CPUS=12 en un 9950X3D (32 CPUs)
// eran 16 hilos de traduccion + 16 de warmup al lado del juego metidos en las 12 CPUs del proceso, que en un PC de 12
// hilos de verdad son 2 y 2. Log 20261221-014852-678 (4K, 12 hilos simulados): los tirones al entrar en Boletaria
// (bloque 20070) de 72,6/48,1/126,9/198,2 ms (render idle 59,6/38,3/113,2 ms: el juego tarde; [lecturas-gpu] 48
// ms/fot en vez de 2-13; la de 198 ms, el hilo de render 119 de sus 133 muestras en el safepoint del weave esperando
// a un worker) caen entre "translate on 16 threads" y "all 10325 programs translated"; con la traduccion acabada
// antes de entrar al mundo (log 20261221-004450-059) esos tirones no salen. Sin KYTY_SIM_CPUS nada cambia
// (SimCpus::Logical da las reales). KYTY_SIM_CPUS_FONDO=0: como antes (todas las CPUs del PC aunque se simulen
// menos).
static uint32_t BackgroundCpus() {
	const uint32_t real = std::max(1u, std::thread::hardware_concurrency());
	static const bool sim_on = [] {
		const char* value = std::getenv("KYTY_SIM_CPUS_FONDO");
		return value == nullptr || *value == '\0' || *value != '0';
	}();
	return sim_on ? std::max(1u, SimCpus::Logical(real)) : real;
}

extern "C" {
// 1: find graphics pipelines through a block-hashed index of the full key.
volatile std::atomic<uint32_t> kyty_local_pipeline_index_mode {1};
// (speculation.cpp, KYTY_SPECULATE) Speculative translations going on and results unfinished, and EvictIdlePipelines
// destroying handles (a translation does not begin meanwhile).
extern volatile std::atomic_uint32_t kyty_local_speculations_live;
extern volatile std::atomic_uint32_t kyty_local_pipelines_evicting;
// Weave workers recording a strand's secondary (weave-worker.inc WeaveSecondary): its calls bind pipelines there, so
// EvictIdlePipelines destroys none while there are any, as for a translation.
volatile std::atomic_uint32_t kyty_local_pipeline_recordings {0};
}

namespace Libs::Graphics {

namespace {

vk::PolygonMode ResolvePolygonMode(const HW::ModeControl& mode, bool cull_front, bool cull_back) {
	// CxPrimitiveSetup::PolygonMode disables both per-face modes when it is zero.
	if (mode.poly_mode == 0) {
		return vk::PolygonMode::eFill;
	}
	EXIT_NOT_IMPLEMENTED(mode.poly_mode != 1);
	if (cull_front && cull_back) {
		return vk::PolygonMode::eFill;
	}
	if (!cull_front && !cull_back && mode.polymode_front_ptype != mode.polymode_back_ptype) {
		EXIT("Pipeline: different polygon modes for two visible faces are unsupported\n");
	}
	// Vulkan has one polygon mode. A culled face does not constrain that mode.
	const auto polygon_mode = cull_front ? mode.polymode_back_ptype : mode.polymode_front_ptype;
	switch (polygon_mode) {
		case 0: return vk::PolygonMode::ePoint;
		case 1: return vk::PolygonMode::eLine;
		case 2: return vk::PolygonMode::eFill;
		default: EXIT("Pipeline: invalid polygon mode %u\n", polygon_mode);
	}
}

std::string DriverCacheSignature(const vk::PhysicalDeviceProperties& properties,
                                std::string_view binary_key) {
	constexpr char hex[] = "0123456789abcdef";
	std::string    uuid(VK_UUID_SIZE * 2, '0');
	for (size_t i = 0; i < VK_UUID_SIZE; i++) {
		uuid[i * 2]     = hex[properties.pipelineCacheUUID[i] >> 4u];
		uuid[i * 2 + 1] = hex[properties.pipelineCacheUUID[i] & 0xfu];
	}
	// A keyed (local) cache spans emulator builds: the driver's own UUID and version below scope
	// its binaries, and it finds a pipeline by the pipeline's whole input.
	const auto revision = binary_key.empty() ? std::string(KYTY_GIT_REVISION) : fmt::format("local:{}", binary_key);
	return fmt::format("KytyPC1:{}:{:08x}:{:08x}:{:08x}:{}\n", revision,
	                   properties.vendorID, properties.deviceID, properties.driverVersion, uuid);
}

// Compiler inputs are portable across executable rebuilds; the schema version
// and device capabilities still constrain them. Driver binaries are scoped by the
// launcher's cache key. Every warm program is checked against live source.
std::string ShaderInputDeviceSignature(const vk::PhysicalDeviceProperties& properties) {
	const auto signature = DriverCacheSignature(properties, {});
	return signature.substr(signature.size() - (8 * 3 + VK_UUID_SIZE * 2 + 5));
}

std::string PipelineCacheTitleId() {
	std::string title_id;
	if ((!Loader::SystemContentParamSfoGetString("TITLE_ID", &title_id) || title_id.empty()) &&
	    (!Loader::SystemContentParamSfoGetString("CONTENT_ID", &title_id) || title_id.empty())) {
		return {};
	}
	if (!std::ranges::all_of(title_id, [](unsigned char c) {
		    return std::isalnum(c) != 0 || c == '-' || c == '_';
	    })) {
		return {};
	}
	return title_id;
}

template <typename... Args>
void PipelineCacheLog(fmt::format_string<Args...> format, Args&&... args) {
	auto message = fmt::format(format, std::forward<Args>(args)...);
	message += '\n';
	if (Log::GetDirection() != Log::Direction::Console) {
		std::fwrite(message.data(), 1, message.size(), stdout);
		std::fflush(stdout);
	}
	Log::Write(message);
	Log::Flush();
}

// The name of the caches made from one build of the game (the static precompile's, the warmup recording): its
// title and version, such as PPSA01341_01.007.000, since versions need not share shaders (Demon's Souls
// 01.005.000 and 01.007.000 have 10 of about 21000 in common). The driver's pipeline cache stays the title's:
// the driver finds a pipeline by its whole input. (Caches named by the title alone, from before, are renamed
// by run-windows.ps1 and precompile-windows.ps1.)
const std::string& PipelineCacheGameId() {
	static const std::string id = [] {
		const auto  title = PipelineCacheTitleId();
		std::string version;
		if (title.empty() || !Loader::SystemContentParamSfoGetString("APP_VER", &version) || version.empty() ||
		    !std::ranges::all_of(version, [](unsigned char c) { return std::isalnum(c) != 0 || c == '.'; }))
			return title;
		return title + "_" + version;
	}();
	return id;
}

// Reads through a null pointer (a draw the game leaves unset during loads): no guest memory is mapped
// there, and the GPU reads zeros where the host would fault. Likewise past the guest address space (1 TiB, the
// trackers' range): an in-game world change (archstone travel to Latria) read an SRT pointer of -1.
constexpr uint64_t NullPageEnd     = 0x10000;
constexpr uint64_t GuestAddressEnd = uint64_t {1} << 40u;
[[nodiscard]] constexpr bool NoGuestMemory(uint64_t address, uint64_t size) {
	return address < NullPageEnd || address >= GuestAddressEnd || GuestAddressEnd - address < size;
}

bool ReadShaderGuestMemory(void*, uint64_t address, uint32_t* value) {
	if (value != nullptr && NoGuestMemory(address, sizeof(*value))) {
		*value = 0;
		return true;
	}
	if (value != nullptr && Libs::LibKernel::Memory::TryReadGpuCleanBackingToHost(address, value, sizeof(*value))) return true;
	// (TableWorkerEntry's adopt-only, record-making and reuse lookups on a worker: a specialization word it could not read
	// clean, the GPU's or its own speculation's pending or written range, would make the materialization pick another
	// specialization than the in-order one, quietly: a failed read, the lookup refused. Mode 0 tests the global first, on
	// this failure path only.)
	if (Spec::On() && PipelineCache::t_no_fault_reads &&
	    (PipelineCache::t_adopt_only || PipelineCache::t_adopt_records || PipelineCache::t_strict_reads)) [[unlikely]] {
		// (Mode 4: a buffer word GPU work wrote, not the translation's own write, fails the in-order read too
		// (TryReadGpuCleanBackingToHost on the GPU thread: GPU-dirty bytes, no clean read), and the lookup goes on
		// unspecialized there as here: false, as in order, noted for the commit to find it failing still
		// (Speculation's SrtVerifyHolds; a clean read there stops the segment). The translation's own written and journaled
		// ranges are tested first, then SrtVerifyEligible: no image over the word.)
		if (auto* spec = Spec::Current(); spec != nullptr && kyty_local_speculate_mode.load(std::memory_order_relaxed) == 4 &&
		                                  !spec->WrittenIntersects(address, sizeof(uint32_t)) &&
		                                  !spec->JournalIntersects(address, sizeof(uint32_t)) &&
		                                  Libs::LibKernel::Memory::SrtVerifyEligible(address, sizeof(uint32_t))) {
			auto& reads = spec->srt_verify;
			if (reads.size() == spec->Sealed().srt_verify || reads.back().address != address || !reads.back().expect_fail)
				reads.push_back({address, 0, true});
			return false;
		}
		PipelineCache::t_no_fault_failed = true;
	}
	return false;
}

bool SyncShaderGuestMemory(void*, uint64_t address, uint64_t size) {
	return Libs::LibKernel::Memory::SyncGpuCleanBacking(address, size);
}

bool ReadShaderRawGuestMemory(void*, uint64_t address, uint32_t* value) {
	// A GPU-written neighbour may protect a clean descriptor on the same page.
	// Reading its checked backing alias avoids an unnecessary GPU drain. Dirty,
	// unmapped and untracked addresses retain the original load/fault behavior.
	if (NoGuestMemory(address, sizeof(*value))) {
		*value = 0;
	} else if (Spec::On() && PipelineCache::t_no_fault_reads) [[unlikely]] {
		// (A speculation's program lookup: never a fault, which would wait for the GPU thread under the cache's lock. Set
		// only under a speculation: mode 0 tests the global, as the base reads no thread-local here.)
		if (!Libs::LibKernel::Memory::TryReadGuestNoFault(address, value, sizeof(*value))) {
			// (Mode 4: a buffer word GPU work wrote (SrtVerifyEligible: its GPU-dirty bytes, no image over it), not the
			// translation's own write or journaled one: the word of the stale clean backing, noted with its value
			// (Spec::State::srt_verify; the same word with the same value once in the open segment) and checked at the commit
			// against the in-order read (Speculation's SrtVerifyHolds), instead of refusing the lookup.)
			if (auto* spec = Spec::Current(); spec != nullptr && kyty_local_speculate_mode.load(std::memory_order_relaxed) == 4 &&
			                                  !spec->WrittenIntersects(address, sizeof(*value)) &&
			                                  !spec->JournalIntersects(address, sizeof(*value)) &&
			                                  Libs::LibKernel::Memory::SrtVerifyEligible(address, sizeof(*value)) &&
			                                  Libs::LibKernel::Memory::TryReadBackingToHost(address, value, sizeof(*value))) {
				auto& reads = spec->srt_verify;
				if (reads.size() == spec->Sealed().srt_verify || reads.back().address != address || reads.back().value != *value ||
				    reads.back().expect_fail)
					reads.push_back({address, *value});
				return true;
			}
			PipelineCache::t_no_fault_failed = true;
			*value                           = 0;
		}
	} else if (Libs::LibKernel::Memory::TryReadGpuCleanBackingOnWatchedPage(address, value, sizeof(*value))) {
		LiveCounters::Add(LiveCounters::SrtWatchedReads);
	} else {
		std::memcpy(value, reinterpret_cast<const void*>(address), sizeof(*value));
	}
	return true;
}

uint64_t ShaderMappingEnd(void*, uint64_t address) {
	return Libs::LibKernel::Memory::MappingEnd(address);
}

bool ReadShaderMemorySpan(void*, uint64_t address, uint32_t* values, uint32_t count, bool clean) {
	// Clean spans also read whole tables (resource materialization); raw spans are SRT groups. The
	// null page goes word by word (the readers above).
	return count >= 2 && count <= (clean ? 1024u : 16u) && !NoGuestMemory(address, uint64_t {count} * 4u) &&
	       Libs::LibKernel::Memory::TryReadGpuShaderSpan(address, values, count * 4u, clean);
}

// A guest read can fault into a GPU-thread readback (BufferCache::ReadMemory -> SendCommandSync); never under
// PipelineCache::m_mutex, which the GPU thread takes for its own lookups: a speculation's thread that faulted in
// ProgramCache::Get copying a table job's code (pages a level load's DMA had just written) waited for the GPU thread
// holding it, the GPU thread for it (a mode 4 freeze). Off the GPU thread the program's code is copied here, before the
// lock, and Get reads the copy. A speculation's thread copies without a fault: code it cannot copy (GPU-written bytes)
// stays unread, and Get refuses the lookup only where it would read it (UnreadCode); a lookup that finds its
// permutation reads no code. (The GPU thread reads the code in place: its own fault reads back on it.)
void CopyShaderCode(ShaderParams& params, std::vector<uint32_t>& code, std::vector<uint32_t>& back_code) {
	const auto copy = [](std::span<const uint32_t> from, std::vector<uint32_t>& to) {
		to.resize(from.size());
		if (from.empty()) return true;
		if (!GuestGpu::IsTranslatingThread()) {
			std::memcpy(to.data(), from.data(), from.size_bytes());
			return true;
		}
		return Libs::LibKernel::Memory::TryReadGuestNoFault(reinterpret_cast<uint64_t>(from.data()), to.data(),
		                                                    from.size_bytes());
	};
	if (!copy(params.code, code) || !copy(params.back_code, back_code)) {
		params.code_unread = true;
		return;
	}
	params.code_address = reinterpret_cast<uint64_t>(params.code.data()); // (Base(): the SRT's shader base stays the guest's)
	params.code         = code;
	params.back_code    = back_code;
}

// A lookup that would read code CopyShaderCode could not copy: refused (the GPU thread looks it up itself). (A worker
// set's lookup, t_no_fault_reads: t_no_fault_failed, as for an SRT word it cannot read.)
ShaderProgram UnreadCode() {
	Spec::Refuse("GPU-written shader code");
	if (PipelineCache::t_no_fault_reads) PipelineCache::t_no_fault_failed = true;
	return {};
}

// The invariant: a speculation (non-GPU) thread never takes a fault that needs the GPU thread. Its lookup holds the
// catalog read (TableResolveSet), which the GPU thread's CatalogWrite waits for, so PrepareProgramInto's guest reads too
// are made without a fault there (PrepareNoFault: the code's hash on a miss of the thread's hash cache, the AGC metadata,
// the vertex tables; ShaderReadGuest); one it could not make refuses the lookup before m_mutex ("worker set: code unread").
// (Speculation threads run only while the mode is not 0: started after it is set, joined before it is cleared. Mode 0
// tests the global and calls neither: only the GPU thread looks programs up there.)
bool PrepareNoFault() {
	return Spec::On() && GuestGpu::IsTranslatingThread() && !GuestGpu::IsGpuThread();
}
// Off the GPU thread (a speculation's): the code copied before the lock (CopyShaderCode). Mode 0: never, as the base.
bool CopiesCodeFirst() {
	return Spec::On() && !GuestGpu::IsGpuThread();
}
void PrepareUnread() {
	Spec::Refuse("worker set: code unread");
	if (PipelineCache::t_no_fault_reads) PipelineCache::t_no_fault_failed = true;
}

} // namespace

void MaterializationReaders(ShaderRecompiler::IR::SrtRuntime& runtime) {
	runtime.read_memory                = ReadShaderRawGuestMemory;
	runtime.read_specialization_memory = ReadShaderGuestMemory;
	runtime.sync_memory                = SyncShaderGuestMemory;
	runtime.try_read_memory_span       = ReadShaderMemorySpan;
	runtime.mapping_end                = ShaderMappingEnd;
}

uint32_t ReadSrtWordInOrder(uint64_t address) {
	EXIT_IF(!GuestGpu::IsGpuThread());
	// (The in-order read: never a speculation's no-fault read, whatever this thread's lookup state.)
	const bool no_fault = std::exchange(PipelineCache::t_no_fault_reads, false);
	uint32_t   value    = 0;
	(void)ReadShaderRawGuestMemory(nullptr, address, &value);
	PipelineCache::t_no_fault_reads = no_fault;
	return value;
}

bool ReadSpecializationWordInOrder(uint64_t address) {
	EXIT_IF(!GuestGpu::IsGpuThread());
	const bool no_fault = std::exchange(PipelineCache::t_no_fault_reads, false); // (the in-order read, as above)
	uint32_t   value    = 0;
	const bool read     = ReadShaderGuestMemory(nullptr, address, &value);
	PipelineCache::t_no_fault_reads = no_fault;
	return read;
}

namespace {

// Native XPR records evaluate their SRT again over memory the guest may have reused since: a stale
// pointer on the way fails the evaluation instead of faulting.
bool ReadMappedRawGuestMemory(void* userdata, uint64_t address, uint32_t* value) {
	return Libs::LibKernel::Memory::IsFullyMapped(address, sizeof(*value)) &&
	       ReadShaderRawGuestMemory(userdata, address, value);
}

bool ReadMappedMemorySpan(void* userdata, uint64_t address, uint32_t* values, uint32_t count, bool clean) {
	return Libs::LibKernel::Memory::IsFullyMapped(address, uint64_t {count} * 4u) &&
	       ReadShaderMemorySpan(userdata, address, values, count, clean);
}

// KYTY_SPEC_PIPECACHE_SPLIT (live spec_pipecache_split; on under KYTY_SPECULATE=4, 0 otherwise: mode-toggle.h), read at
// each GetGraphicsPrograms / GetComputeProgram (a lookup in progress keeps what it read): the GPU thread's lookup that must
// translate a program builds it with the cache's m_mutex released and publishes it under it, the first publish winning
// (ProgramCache::BuildUnlocked; set, in either mode); a speculation's thread's lookup reads a known program's plan back
// and materializes with the lock released, the lock taken again to find or adopt (mode 4: speculation threads exist only
// there); the "Shaders:" line from running counts. Off: the locked lookup, as before.
[[nodiscard]] bool PipecacheSplitOn() {
	static auto& on = LiveSwitch::Find("spec_pipecache_split", ModeToggle::Default("spec_pipecache_split"));
	return on.load(std::memory_order_relaxed) != 0;
}

// (fluidez1) KYTY_SHADERS_CONTEO: the "Shaders:" line from the running counts also without the split (default 1; 0: the
// walk over every program at each new permutation, as before).
[[nodiscard]] static bool ShadersConteoOn() {
	static const bool on = [] {
		const char* value = std::getenv("KYTY_SHADERS_CONTEO");
		return value == nullptr || *value == '\0' || value[0] != '0';
	}();
	return on;
}

// An indirect dispatch takes a failed evaluation back (GetComputeProgram): with no thread groups in its
// arguments the GPU never reads its tables, which then hold anything.
thread_local std::string* g_unevaluated = nullptr;
// A failed evaluation without a caller to take it back (draws, direct dispatches): the caller skips the work
// (TakeMaterializationFailure) instead of the game ending over one draw whose tables hold a stale pointer.
thread_local bool g_materialization_failed = false;
// The last materialization's MaterializeReport::fmask_changed (ReportMaterialization; GetComputeProgram clears it first).
thread_local bool g_fmask_changed = false;

// KYTY_FMASK_FONDO (ShaderRecompiler::IR::FmaskFondoOn; default 1). A compute specialization the rule before
// KYTY_FMASK_INDIRECTO never made (an indirect table that lost a candidate the rule before kept: the GI volume tables of
// 6be32a28a3623a8b, db63cac096be744a and the rest, whose dispatches that rule skipped) is translated and its pipeline
// compiled on FondoWorkers (one thread, below normal priority); its dispatches are skipped meanwhile, as that rule skipped
// them. Log 20261221-004450-059: on the render thread, 0.4 to 7.6 s a pipeline and 25-72 ms a translation's front,
// frames of 2.4 and 16.3 s.
using ShaderRecompiler::IR::FmaskFondoOn;

bool ReportMaterialization(const char* label, ShaderType stage, uint64_t hash,
                           const ShaderRecompiler::IR::MaterializeReport& report, bool ok) {
	g_fmask_changed = ok && report.fmask_changed;
	if (!ok) {
		auto message = fmt::format("shader resource materialization failed: stage={} hash=0x{:016x} reason={}\n",
		                           static_cast<uint32_t>(stage), hash, report.reason);
		if (g_unevaluated == nullptr) {
			g_materialization_failed = true;
			static std::atomic<uint32_t> logged {0};
			if (logged.fetch_add(1, std::memory_order_relaxed) < 32) {
				std::printf("%s (skipped)\n", message.substr(0, message.size() - 1).c_str());
				std::fflush(stdout);
			}
			return false;
		}
		*g_unevaluated = std::move(message);
		return false;
	}
	if (!report.dropped_summary.empty()) {
		LOGF("%s indirect image tables: hash=0x%016" PRIx64 " dropped=%" PRIu32 " shapes=%" PRIu32
		     "%s\n",
		     label, hash, report.dropped_candidates, report.dropped_shapes,
		     report.dropped_summary.c_str());
	}
	return true;
}

// KYTY_DUMP_HASHES=<hash,hash,...>: the SPIR-V and guest code of these programs, without the whole
// graphics debug dump (tools/local/spirv-stats.py reads the driver's statistics of the modules).
bool DumpWanted(uint64_t hash) {
	static const std::string list = [] {
		const char* value = std::getenv("KYTY_DUMP_HASHES");
		return value != nullptr ? std::string(value) : std::string();
	}();
	return !list.empty() && list.find(fmt::format("{:016x}", hash)) != std::string::npos;
}

void DumpShaderSpirv(const char* stage_name, uint64_t shader_hash,
                     const std::vector<uint32_t>& spirv) {
	if (!Config::GraphicsDebugDumpEnabled() && !DumpWanted(shader_hash)) {
		return;
	}
	static std::atomic_int id = 0;
	const auto path = Config::GetShaderLogFolder() / fmt::format("{:04d}_new_shader_{}_{:016x}.spv",
	                                                             id++, stage_name, shader_hash);
	Common::File::CreateDirectories(path.parent_path());
	Common::File file(path);
	if (file.IsInvalid()) {
		const auto path_text = Common::PathToString(path);
		LOGF_COLOR(Log::Color::BrightRed, "Can't create file: %s\n", path_text.c_str());
		return;
	}
	file.Write(spirv.data(), spirv.size() * sizeof(uint32_t));
}

void DumpShaderOriginal(const char* stage_name, uint64_t shader_hash,
                        std::span<const uint32_t> code, const std::string& decoded_dump) {
	if (!Config::GraphicsDebugDumpEnabled() && !DumpWanted(shader_hash)) {
		return;
	}
	EXIT_IF(code.empty());
	static std::atomic_int id = 0;
	const auto base = Config::GetShaderLogFolder() / "original" /
	                  fmt::format("{:04d}_new_shader_{}_{:016x}", id++, stage_name, shader_hash);
	Common::File::CreateDirectories(base.parent_path());
	for (const auto& [suffix, data, size]: {
	         std::tuple {".bin", static_cast<const void*>(code.data()), code.size_bytes()},
	         std::tuple {".rdna2", static_cast<const void*>(decoded_dump.data()),
	                     decoded_dump.size()},
	     }) {
		if (size == 0) {
			continue;
		}
		auto path = base;
		path += suffix;
		Common::File file(path);
		if (file.IsInvalid()) {
			const auto path_text = Common::PathToString(path);
			LOGF_COLOR(Log::Color::BrightRed, "Can't create file: %s\n", path_text.c_str());
		} else {
			file.Write(data, size);
		}
	}
}

bool ValidateShaderSpirv(const char* label, uint64_t shader_hash,
                         const std::vector<uint32_t>& spirv) {
	if (!Config::ShaderValidationEnabled()) {
		return true;
	}
	spvtools::SpirvTools tools(SPV_ENV_VULKAN_1_3);
	std::string          messages;
	tools.SetMessageConsumer([&messages](spv_message_level_t, const char*,
	                                     const spv_position_t& position, const char* message) {
		messages += fmt::format("{}: {} ({}) {}\n", static_cast<int>(position.line),
		                        static_cast<int>(position.column), static_cast<int>(position.index),
		                        message);
	});
	if (tools.Validate(spirv)) {
		return true;
	}
	spvtools::SpirvTools disassembler(SPV_ENV_VULKAN_1_2);
	std::string          text;
	disassembler.Disassemble(spirv, &text,
	                         static_cast<uint32_t>(SPV_BINARY_TO_TEXT_OPTION_NO_HEADER) |
	                             static_cast<uint32_t>(SPV_BINARY_TO_TEXT_OPTION_FRIENDLY_NAMES) |
	                             static_cast<uint32_t>(SPV_BINARY_TO_TEXT_OPTION_COMMENT) |
	                             static_cast<uint32_t>(SPV_BINARY_TO_TEXT_OPTION_INDENT) |
	                             static_cast<uint32_t>(SPV_BINARY_TO_TEXT_OPTION_COLOR));
	LOGF_COLOR(Log::Color::BrightRed, "%s SPIR-V validation failed hash=0x%016" PRIx64 ":\n%s",
	           label, shader_hash, messages.c_str());
	std::fprintf(stderr, "%s SPIR-V validation failed hash=0x%016" PRIx64 ":\n%s", label, shader_hash, messages.c_str());
	LOGF("%s\n", text.c_str());
	return false;
}

} // namespace

// Resource plans out of memory (ProgramCache::SweepPlans): zstd-compressed ResourcePlanSerial bytes in a scratch file,
// as the shader prefetch spills its own. A plan is ~77 KB of IR in memory and ~2.6 KB there (the prefetch's 20,133:
// 1,555 MiB, 52 MiB written); the warmup's (32 GB of RAM: 9,018 programs, ~700 MB) and those of every place played
// stayed in memory all session. KYTY_PLAN_EVICT=0 keeps them.
struct SpilledPlan {
	uint64_t file = 0, offset = 0;
	uint32_t bytes = 0, raw = 0; // (bytes 0: not written)
};

static bool PlanEvictionEnabled() {
	static const bool enabled = [] {
		const char* value = std::getenv("KYTY_PLAN_EVICT");
		return value == nullptr || std::string_view(value) != "0";
	}();
	return enabled;
}

// The plans' budget in memory (SweepPlans): RAM/128 in plans of ~77 KB (RAM the system does not report: 0).
static size_t PlanBudget() {
	static const size_t budget = [] {
		const uint64_t ram = LocalPlatform::EmulatorMemory();
		return static_cast<size_t>(ram / 128u / (77u * 1024u));
	}();
	return budget;
}

// KYTY_SPEC_PRELOAD_FIX (live spec_preload_fix; on under KYTY_SPECULATE=4, 0 otherwise: mode-toggle.h; set, it acts in
// either mode): a preload never displaces a plan a lookup used. The sweep sends the preloaded plans no lookup used yet out
// first, the oldest preload first (before any idle plan a lookup met, whatever their age), and one sent out so is not
// preloaded again until a lookup has used it; a worker's read an erase made stale leaves its live entry listed out again
// (PreloadPlans meets it again). Off: the sweep and the preload as before.
static bool PreloadFixOn() {
	static auto& on = LiveSwitch::Find("spec_preload_fix", ModeToggle::Default("spec_preload_fix"));
	return on.load(std::memory_order_relaxed) != 0;
}

// (Mode 4) The plans of the programs the ahead pool prepares kept in memory until their first lookup (AheadJob).
static bool AheadPlanPinOn() {
	return ::kyty_local_speculate_mode.load(std::memory_order_relaxed) == 4;
}

// A plan's bytes written (any thread: the file's end reserved atomically).
static bool SpillPlanBytes(const ShaderRecompiler::IR::ResourcePlan& plan, SpilledPlan& out) {
	static std::once_flag        once;
	static uint64_t              file = 0;
	static std::atomic<uint64_t> end {0};
	std::call_once(once, [] { file = LocalPlatform::OpenScratchFile(); });
	std::vector<uint8_t> bytes;
	if (file == 0 || !ResourcePlanSerial::Save(plan, bytes) || bytes.size() > UINT32_MAX) return false;
	const auto packed = ZstdPack(bytes.data(), bytes.size());
	if (packed.empty()) return false;
	const auto offset = end.fetch_add(packed.size(), std::memory_order_relaxed);
	if (!LocalPlatform::WriteScratchFile(file, offset, packed.data(), packed.size())) return false;
	out = {file, offset, static_cast<uint32_t>(packed.size()), static_cast<uint32_t>(bytes.size())};
	return true;
}

// A plan SpillPlanBytes or the shader prefetch wrote (its linear SRT plan left to the caller); false when it cannot be
// read.
static bool LoadPlanBytes(const SpilledPlan& in, ShaderRecompiler::IR::ResourcePlan& plan, bool& linear) {
	std::vector<char>    packed(in.bytes);
	std::vector<uint8_t> bytes(in.raw);
	return LocalPlatform::ReadScratchFile(in.file, in.offset, packed.data(), packed.size()) &&
	       ZstdUnpack(packed, bytes.data(), bytes.size()) && ResourcePlanSerial::Load(bytes, plan, &linear);
}

// KYTY_TABLE_FORMAT_INDEX (live table_format_index; -1, the default: on under KYTY_SPECULATE=4).
static bool TableFormatIndexOn() {
	static auto& index_on = LiveSwitch::Find("table_format_index", -1);
	const auto   value    = index_on.load(std::memory_order_relaxed);
	return value >= 0 ? value != 0 : ::kyty_local_speculate_mode.load(std::memory_order_relaxed) == 4;
}

// KYTY_TABLE_DEAD_USER_DATA (live table_dead_user_data; mode-toggle.h: on under KYTY_SPECULATE=4, off otherwise): a
// table mode translation whose user data do not fit the push constants laid out again without the registers only
// handles the table module emits nothing for read (IR::AllocateBindings). Read where a table translation is asked for
// (the job's options, the static precompile's): a module made keeps its layout.
static bool TableDeadUserDataOn() {
	static auto& on = LiveSwitch::Find("table_dead_user_data", ModeToggle::Default("table_dead_user_data"));
	return on.load(std::memory_order_relaxed) != 0;
}

// KYTY_SPEC_PAIR_PUSH_FIT (live spec_pair_push_fit; mode-toggle row {1, 0}: on under KYTY_SPECULATE=4): a table pair whose vertex program is
// refused because its shader data do not fit the push constants after its pixel program's (the pixel stage's push data
// come first, GetGraphicsPrograms; Demon's Souls' VS 0xb2f062027869d4ee after PS 0x4d86d2e2bb1b49cd: cursor 32, needs 2,
// ~4 'table: pair refused' holes a frame) takes its pixel program's REDUCED table form (CompileOptions::
// table_reduce_user_data: TableLiveUserData's registers alone, KYTY_TABLE_DEAD_USER_DATA's layout, laid out whether the
// plain one fits or not) and its vertex program at the cursor after that, when that cursor is earlier. The reduced form is
// a permutation of its own (Permutation::table_reduced), found only by a lookup asking for it (GetGraphicsPrograms' retry),
// never by a plain one (Get, the ahead paths, TableFormatOnlyBuffers); and a refusal for push constants is taken as the
// refusal at its own cursor only (Permutation::table_overflow_cursor; a refused permutation otherwise matches any cursor),
// in Get's find and the ahead paths (AheadJob, AheadPermutation). So a vertex program refused for push constants at one
// cursor is compiled at every other cursor it is met at (with the switch off the first refusal stood for all cursors, the
// result depending on which cursor came first): that VS's modules at those cursors are new too (counted:
// spec_pair_push_fit_other_cursor). Every other program and pair is looked up and compiled as with the switch off (the
// same SPIR-V, the same pipeline keys); the new modules are the pixel program's reduced form and those vertex programs'
// at new cursors, for pairs refused today (their pipelines are new keys; nothing on disk records table programs).
static bool PairPushFitOn() {
	if (::kyty_local_speculate_mode.load(std::memory_order_relaxed) != 4) return false;
	static auto& on = LiveSwitch::Find("spec_pair_push_fit", ModeToggle::Default("spec_pair_push_fit"));
	return on.load(std::memory_order_relaxed) != 0;
}
// (A refused permutation passed over by a lookup at `cursor` with the switch on: a refusal for push constants made at
// another cursor.)
template <typename P>
static bool OverflowElsewhere(const P& p, uint32_t cursor, bool push_fit) {
	return push_fit && !p.handle && p.table_overflow_cursor != UINT32_MAX && p.table_overflow_cursor != cursor;
}

// KYTY_SPEC_PAIR_DENSE_INDIRECT (live spec_pair_dense_indirect; mode-toggle row {1, 0}: KYTY_SPECULATE=4 only, the mode checked first):
// a vertex or pixel table translation takes a dense indirect image (a T# table indexed by a bounded key: Demon's Souls'
// material pixel programs, ~3 'table: pair refused' holes a frame) as an indirect root, as a compute program's address
// probe is (CompileOptions::table_dense_indirect, IR::EnterTableMode; the renderer enumerates it per draw, TableEvaluate's
// TableEnumerateDense, and binds its elements in that order, TableResolveSet). Read where a table translation is asked
// for (the job's options, AheadJob's, the static precompile's), as table_dead_user_data: a module made keeps its form, a
// program refused before it is on stays refused (on from start-up, by its environment variable). Off: EnterTableMode
// refuses those programs as before, so no module, key or path changes. On: new table modules only for the programs
// refused today for that root ("indirect image root (compute only)"), and new table pipeline keys for their pairs.
static bool TableDenseIndirectOn() {
	if (::kyty_local_speculate_mode.load(std::memory_order_relaxed) != 4) return false;
	static auto& on = LiveSwitch::Find("spec_pair_dense_indirect", ModeToggle::Default("spec_pair_dense_indirect"));
	return on.load(std::memory_order_relaxed) != 0;
}

struct PipelineCache::ProgramCache {
	struct ProgramKey {
		ShaderType            stage           = ShaderType::Unknown;
		uint64_t              hash            = 0;
		uint32_t              user_data_count = 0;
		uint32_t              code_size       = 0;
		std::vector<uint32_t> static_state;

		bool operator==(const ProgramKey&) const = default;
	};

	struct Permutation {
		ShaderRecompiler::IR::ResourceSpecialization specialization;
		ShaderRecompiler::IR::CompiledShaderInfo     program;
		ShaderProgram                                handle;
		bool                                         table_mode = false; // an empty handle: refused
		// (Mode 4, under the cache's m_mutex) A table permutation published ahead (AheadPermutation) that no lookup has
		// found yet: no draw holds it (every pointer a draw holds comes from a lookup, which clears it). DropAheadUnmet.
		bool ahead_unmet = false;
		// KYTY_SPEC_PAIR_PUSH_FIT: a table permutation in the reduced form (found only by a lookup asking for it); and a table
		// refusal because the shader data did not fit the push constants: the cursor it was refused at (UINT32_MAX: none).
		bool     table_reduced         = false;
		uint32_t table_overflow_cursor = UINT32_MAX;
	};

	// A permutation the prefetch translated, its SPIR-V in the prefetch's scratch file: zstd-compressed (spirv_bytes,
	// a fifth of it), or as it is (spirv_bytes 0).
	struct PrefetchedModule {
		ShaderRecompiler::IR::ResourceSpecialization specialization; // compiled with
		ShaderRecompiler::IR::CompiledShaderInfo     program;
		uint64_t                                     spirv_offset = 0;
		size_t                                       spirv_words  = 0;
		size_t                                       spirv_bytes  = 0;
		uint64_t                                     spirv_hash   = 0; // XXH3 of the SPIR-V (NotePipelineKeyModule)
		bool                                         cached       = false; // from the prefetch cache: checked before use
	};

	// A table mode permutation a compile worker translates (Get): the next Get of its specialization and push data
	// start publishes it. It owns what the translation reads.
	struct TableJob {
		ShaderRecompiler::IR::ResourceSpecialization   specialization;
		uint32_t                                       push_data_cursor = 0;
		bool                                           table_reduced    = false; // KYTY_SPEC_PAIR_PUSH_FIT's reduced form
		std::vector<uint32_t>                          code, back_code, user_data;
		ShaderVertexInputInfo                          vertex;
		ShaderPixelInputInfo                           pixel;
		ShaderComputeInputInfo                         compute;
		ShaderRecompiler::CompileOptions               options;
		std::optional<ShaderRecompiler::CompileResult> result;
		ShaderRecompiler::IR::CompiledShaderInfo       info;             // the result's, taken by the worker
		vk::ShaderModule                               module = nullptr; // the result's, made by the worker
		std::string                                    refused;
		std::atomic<bool>                              done {false};
		// (Mode 4, PostTableAhead) Made ahead of its draw from a recorded seed. `claimed`: its translation taken by a worker
		// (the ahead pool's, or the table workers' once a draw met it queued: `promoted`); `taken`: a draw or
		// AheadPermutation took its result (its module then the permutation's, under the cache's m_mutex); `after`: run by
		// the worker that translated it, before `done` (the paired vertex programs' jobs); `after_done`: just after `done`
		// (the pair's table pipelines, PipelinesAhead).
		bool                           ahead = false;
		std::atomic<bool>              claimed {false}, promoted {false};
		bool                           taken  = false;
		vk::Device                     device = nullptr;
		std::function<void(TableJob&)> after, after_done;
		TableJob() = default;
		KYTY_CLASS_NO_COPY(TableJob);
		~TableJob() {
			// (Made ahead and never taken: its module destroyed, as a dropped program's.)
			if (!ahead || taken || module == nullptr || !device) return;
			DestroyShaderModule(device, module);
			LiveCounters::g_shader_modules.fetch_sub(1, std::memory_order_relaxed);
		}
	};
	// A table job's translation, on the worker that takes it: the one call both the draw's job (Get) and one made ahead
	// (PostTableAhead) run, over the job's own inputs.
	// KYTY_SPEC_PAIR_DENSE_INDIRECT (spec_pair_dense_root_*): a vertex or pixel table translation refused with the option on,
	// by the condition its text names: a root of another form (a loop bound, a key bound over 64, not dense), more roots
	// than IndirectMaxRoots, a written or dynamic-mip image, no runtime search, other than 16 elements (TableIndirectForm
	// left it: a group of more candidates, more images), a heap table mode cannot address, a candidate without its root,
	// shader data not fitting the push constants with the LOD words in the block.
	static void NoteDenseRefusal(const std::string& refused) {
		using L         = LiveCounters::Id;
		const auto root = refused.find(ShaderRecompiler::IR::TableDenseRootText);
		if (root != std::string::npos) {
			const auto what = std::string_view(refused).substr(root + std::strlen(ShaderRecompiler::IR::TableDenseRootText));
			LiveCounters::Add(what.starts_with("another form") ? L::SpecPairDenseRootForm
			                  : what.starts_with("roots")      ? L::SpecPairDenseRootRoots
			                  : what.starts_with("image form") ? L::SpecPairDenseRootImage
			                  : what.starts_with("search")     ? L::SpecPairDenseRootSearch
			                  : what.starts_with("elements")   ? L::SpecPairDenseRootElements
			                                                   : L::SpecPairDenseRootAddress);
		} else if (refused.find("indirect image candidate without its root") != std::string::npos) {
			LiveCounters::Add(L::SpecPairDenseRootCandidate);
		} else if (refused.find(ShaderRecompiler::IR::TableDensePushText) != std::string::npos) {
			LiveCounters::Add(L::SpecPairDenseRootPush);
		}
	}
	static void RunTableJob(TableJob& job, vk::Device device) {
		const auto begin = std::chrono::steady_clock::now(); // (KYTY_SPEC_PAIR_DENSE_INDIRECT's compile time)
		try {
			Common::RecoverableExitScope recoverable;
			auto translated = ShaderRecompiler::TranslateProgram(job.code, job.options);
			job.result      = ShaderRecompiler::CompileProgram(std::move(translated), job.options, job.specialization,
			                                                   job.push_data_cursor);
			job.module      = CreateModule(device, job.options, job.result->spirv);
			job.info        = TakeOnWorker(*job.result);
		} catch (const Common::RecoverableExit& refused) {
			// (A line of its own in the log: most exit messages end without one.)
			job.refused = refused.message;
			if (job.refused.empty() || job.refused.back() != '\n') job.refused += '\n';
		}
		// KYTY_SPEC_PAIR_DENSE_INDIRECT: a vertex or pixel table module with a dense root (the only indirect root those
		// stages take), counted with its time; the first ones printed with how it was asked for (a draw's job: its pair's
		// draws took the normal path until it was done; ahead: before its first draw).
		if (job.options.table_dense_indirect && job.result && job.options.stage != ShaderType::Compute &&
		    !job.info.table_plan.indirect.empty()) [[unlikely]] {
			const auto us = static_cast<uint64_t>(
			    std::chrono::duration_cast<std::chrono::microseconds>(std::chrono::steady_clock::now() - begin).count());
			LiveCounters::Add(LiveCounters::SpecPairDenseCompiles);
			LiveCounters::Add(LiveCounters::SpecPairDenseCompileUs, us);
			static std::atomic<uint32_t> reports {0};
			if (reports.fetch_add(1, std::memory_order_relaxed) < 32)
				std::printf("Table: dense indirect module: %s 0x%016llx compiled in %.1f ms (%s)\n",
				            job.options.stage == ShaderType::Pixel ? "PS" : "VS",
				            static_cast<unsigned long long>(job.options.shader_hash), static_cast<double>(us) / 1000.0,
				            job.ahead ? "ahead" : "draw");
		}
		// (Refused with the option on: each condition counted, by the texts EnterTableMode and AllocateBindings give.)
		if (job.options.table_dense_indirect && !job.refused.empty() && job.options.stage != ShaderType::Compute)
			[[unlikely]] NoteDenseRefusal(job.refused);
		if (job.ahead && job.after) job.after(job);
		job.done.store(true, std::memory_order_release);
		if (job.ahead && job.after_done) job.after_done(job);
	}

	struct SourceEntry {
		explicit SourceEntry(ShaderRecompiler::IR::ResourcePlan plan)
		    : resource_plan(std::move(plan)) {}

		ShaderRecompiler::IR::ResourcePlan                resource_plan;
		ShaderRecompiler::IR::ResourceSpecializationGuard specialization_guard;
		// ShaderStageRuntime keeps a pointer into a compiled permutation. Later
		// specializations of the same source must not invalidate an earlier draw.
		std::deque<Permutation> permutations;
		// The permutation the specialization guard selected at `guarded_publication`.
		const Permutation* guarded_permutation = nullptr;
		uint64_t           guarded_publication = 0;
		// Verified against live shader bytes on first use, then released. This
		// also rejects warm records from a changed game with a reused shader hash.
		std::vector<uint32_t> warm_code, warm_back_code;
		// SourceDigest of the code it was made of: a warmup running beside the game adds a record's permutation to a
		// program the game made only of the same code (TranslateWarmup).
		uint64_t source_digest = 0;
		// Prefetched permutations not used yet (AdoptPrefetchedModule).
		std::vector<PrefetchedModule> prefetched;
		// Table mode permutations being translated.
		std::vector<std::shared_ptr<TableJob>> table_jobs;
		// KYTY_FMASK_FONDO: normal permutations of new specializations (MaterializeReport::fmask_changed) being translated.
		struct FondoJob {
			std::shared_ptr<TableJob>                    job;   // (the table job's worker body; options.table_mode false)
			ShaderRecompiler::IR::ResourceSpecialization exact; // the materialized one (the job's may be its portable form)
			uint32_t                                     push_data_cursor = 0;
			std::chrono::steady_clock::time_point        posted;
		};
		std::vector<std::shared_ptr<FondoJob>> fondo_jobs;
		// The plan out of memory (SweepPlans): its bytes, whether only they hold it, its linear SRT plan meanwhile (made
		// from the plan alone: rebuilding it took ~1 ms), the sweep of its last use.
		SpilledPlan                                                 plan_spilled;
		bool                                                        plan_out = false;
		std::shared_ptr<const ShaderRecompiler::IR::LinearSrtPlan> plan_linear;
		uint32_t                                                    plan_use = 0;
		bool                                                        plan_loading = false; // a worker reads it (PreloadPlans)
		// Its place in plans_out_by_use while out of memory and not asked of a worker (plan_listed).
		std::multimap<uint32_t, SourceEntry*>::iterator             plan_node {};
		bool                                                        plan_listed = false;
		bool                                                        plan_preloaded = false; // back by a worker, not used since
		// (Mode 4) Its plan kept in memory until its first lookup (AheadJob).
		bool plan_pinned = false;
		// KYTY_SPEC_PRELOAD_FIX: sent out as a preload no lookup used; not preloaded again until a lookup uses it.
		bool preload_shunned = false;
		// (Mode 4) The scene whose warmup listed it last (KeepScenePlans; SceneTags::None: none), and whether a lookup has
		// met it since.
		bool     keep_met   = false;
		uint32_t keep_scene = SceneTags::None;
	};
	// (Mode 4) The pinned plans (AheadJob): released at their first lookup (EnsurePlan), when the entry leaves the programs,
	// and at each scene change (SceneLoop, WarmScene).
	size_t plan_pins = 0;
	void   Unpin(SourceEntry& source) {
		if (!source.plan_pinned) return;
		source.plan_pinned = false;
		--plan_pins;
	}
	// (Under the cache's m_mutex.)
	void ReleasePlanPins() {
		if (plan_pins == 0) return;
		for (auto& [key, source]: programs) {
			(void)key;
			Unpin(source);
		}
	}
	// Plans: sweeps so far (one a flip, SweepPlans), out of memory now, brought back (by the render thread; by workers).
	uint32_t plan_clock = 0;
	uint32_t last_sweep_clock = 0; // (KYTY_SPEC_PRELOAD_FIX: plan_clock at the last sweep that ran)
	size_t   plans_out = 0;
	uint64_t plan_reloads = 0, plan_preloads = 0, plan_preload_uses = 0;

	// A place's plans come back together: a frame at 1-1 back from other worlds rebuilt ~70 (29 ms of IR, operator new
	// the most of it) on the render thread. The first one it brings back sends the others of its time (last used within
	// PreloadWindow flips of it) to the compile workers, and the render thread takes theirs as they come (EnsurePlan,
	// each flip SweepPlans). The plans out of memory by their last use; the workers' results (by entry, with the count of
	// erased programs when they were asked: an entry erased since may be gone, its result dropped unread).
	std::multimap<uint32_t, SourceEntry*> plans_out_by_use;
	struct LoadedPlan {
		ShaderRecompiler::IR::ResourcePlan plan;
		bool                               linear = false;
		uint64_t                           erased = 0;
		bool                               failed = false; // (a pin's read-back that failed: nothing to restore)
	};
	struct PlanLoads {
		std::mutex                                   mutex;
		std::unordered_map<SourceEntry*, LoadedPlan> plans;
	};
	std::shared_ptr<PlanLoads> plan_loads = std::make_shared<PlanLoads>();
	uint64_t                   programs_erased = 0;
	// (KYTY_SPEC_PRELOAD_FIX, or a pin's read-back) The entries a worker's read was posted for, not erased since
	// (ForgetPlanLoads takes one out), whose result is not taken yet: a result an erase made stale is a live entry's exactly
	// when its entry is here (no scan of the programs). At most the reads in flight; empty with the switch off in mode 0.
	std::unordered_set<const SourceEntry*> loads_tracked;
	void UnlistPlan(SourceEntry& source) {
		if (!source.plan_listed) return;
		plans_out_by_use.erase(source.plan_node);
		source.plan_listed = false;
	}
	// An entry about to be erased: no queue keeps it (rare: a warm program whose code changed).
	void ForgetPlanLoads(SourceEntry& entry) {
		UnlistPlan(entry);
		programs_erased++;
		if (!loads_tracked.empty()) loads_tracked.erase(&entry);
	}

	// The plan back in the entry (its linear SRT plan kept meanwhile).
	void RestorePlan(SourceEntry& source, ShaderRecompiler::IR::ResourcePlan plan) {
		UnlistPlan(source);
		plan.linear_srt      = std::move(source.plan_linear);
		source.resource_plan = std::move(plan);
		// (The guard knows the plan by its address: the same, but it is checked again from the start.)
		source.specialization_guard = {};
		source.guarded_permutation  = nullptr;
		source.plan_out             = false;
		plans_out--;
	}

	// A worker's result for the entry, taken (false: none, or one not to use).
	bool TakeLoadedPlan(SourceEntry& source, ShaderRecompiler::IR::ResourcePlan& plan) {
		LoadedPlan loaded;
		{
			std::lock_guard lock(plan_loads->mutex);
			const auto      found = plan_loads->plans.find(&source);
			if (found == plan_loads->plans.end()) return false;
			loaded = std::move(found->second);
			plan_loads->plans.erase(found);
		}
		if (!loads_tracked.empty()) loads_tracked.erase(&source);
		source.plan_loading = false;
		if (loaded.failed || loaded.erased != programs_erased || loaded.linear != (source.plan_linear != nullptr)) return false;
		plan = std::move(loaded.plan);
		return true;
	}

	// The plans out of memory last used within PreloadWindow flips of `around` to the compile workers.
	void PreloadPlans(uint32_t around) {
		// (16 GB simulated, 5 worlds x2: 600 flips brought back 14,072 plans beside the render thread, 3,861 of them used
		// before leaving again, and left it 207 of its own; 150 flips missed some: spins at 1-1 and Latria fell to 30-38 fps.)
		static constexpr uint32_t PreloadWindow = 600;
		static constexpr size_t   MaxPlans = 256, PlansPerJob = 4;
		if (!push_job || plans_out_by_use.empty()) return;
		std::vector<std::pair<SourceEntry*, SpilledPlan>> batch;
		const bool fix = PreloadFixOn(); // (KYTY_SPEC_PRELOAD_FIX)
		for (auto it = plans_out_by_use.lower_bound(around > PreloadWindow ? around - PreloadWindow : 0);
		     it != plans_out_by_use.end() && it->first <= around + PreloadWindow && batch.size() < MaxPlans;) {
			auto* entry        = it->second;
			it                 = plans_out_by_use.erase(it); // (listed again when out again)
			entry->plan_listed = false;
			if (!entry->plan_out || entry->plan_loading) continue;
			if (fix && entry->preload_shunned) continue; // (KYTY_SPEC_PRELOAD_FIX: left until a lookup uses it)
			entry->plan_loading = true;
			if (fix) loads_tracked.insert(entry);
			batch.emplace_back(entry, entry->plan_spilled);
		}
		for (size_t first = 0; first < batch.size(); first += PlansPerJob) {
			std::vector<std::pair<SourceEntry*, SpilledPlan>> part(
			    batch.begin() + static_cast<std::ptrdiff_t>(first),
			    batch.begin() + static_cast<std::ptrdiff_t>(std::min(batch.size(), first + PlansPerJob)));
			push_job([loads = plan_loads, part = std::move(part), erased = programs_erased] {
				for (const auto& [entry, spilled]: part) {
					LoadedPlan loaded;
					loaded.erased = erased;
					if (!LoadPlanBytes(spilled, loaded.plan, loaded.linear)) continue; // (the render thread reads it)
					std::lock_guard lock(loads->mutex);
					loads->plans[entry] = std::move(loaded);
				}
			}, true);
		}
	}

	// The workers' results in their entries (each flip): those of entries still out, a use noted (their place is back).
	void DrainLoadedPlans() {
		std::unordered_map<SourceEntry*, LoadedPlan> plans;
		{
			std::lock_guard lock(plan_loads->mutex);
			if (plan_loads->plans.empty()) return;
			plans.swap(plan_loads->plans);
		}
		// (A tracked entry whose read an erase made stale, or whose pin read-back failed: not loading any more, and listed out
		// again, so it can be preloaded or pin-loaded again. Once a result: a read posted after it is stale only after another
		// erase.)
		const auto relist = [this](SourceEntry& entry) {
			entry.plan_loading = false;
			if (!entry.plan_out || entry.plan_listed) return;
			entry.plan_node   = plans_out_by_use.emplace(entry.plan_use, &entry);
			entry.plan_listed = true;
		};
		for (auto& [entry, loaded]: plans) {
			// (Tracked: posted under KYTY_SPEC_PRELOAD_FIX or as a pin's read-back and not erased since: a live entry.)
			const bool tracked = !loads_tracked.empty() && loads_tracked.erase(entry) != 0;
			if (loaded.erased != programs_erased) { // (the entry may be gone)
				if (tracked) relist(*entry);
				continue;
			}
			if (loaded.failed) {
				relist(*entry);
				continue;
			}
			entry->plan_loading = false;
			if (!entry->plan_out || loaded.linear != (entry->plan_linear != nullptr)) continue;
			RestorePlan(*entry, std::move(loaded.plan));
			entry->plan_use       = plan_clock;
			entry->plan_preloaded = true;
			plan_preloads++;
		}
	}

	// KYTY_SPEC_PIPECACHE_SPLIT (a speculation's lookup, `split` held, the entry's plan out of memory): EnsurePlan with the
	// file read made with `split` released (UnlockedRead); its plan_use, preload and loaded-plan take as there, under the
	// lock. Then the entry found again by its key: gone or another (retired meanwhile), false (the lookup refuses); brought
	// back meanwhile by another lookup, this read dropped; else restored as EnsurePlan restores it.
	template <typename Entry>
	bool EnsurePlanUnlocked(Common::Mutex& split, Entry& entry) {
		auto& source = entry->second;
		Unpin(source);                  // ((Mode 4) its first lookup)
		source.preload_shunned = false; // (KYTY_SPEC_PRELOAD_FIX: a lookup used it)
		source.keep_met        = true;  // ((Mode 4) met since its scene's warmup)
		const auto last_use    = source.plan_use;
		source.plan_use        = plan_clock;
		if (source.plan_preloaded) {
			source.plan_preloaded = false;
			plan_preload_uses++;
		}
		ShaderRecompiler::IR::ResourcePlan plan;
		if (TakeLoadedPlan(source, plan)) {
			RestorePlan(source, std::move(plan));
			plan_reloads++;
			return true;
		}
		PreloadPlans(last_use);
		const auto         spilled = source.plan_spilled;
		const auto         key     = lookup_key;
		SourceEntry* const was     = &source;
		bool               read    = false;
		bool               linear  = false;
		{
			const UnlockedRead unlocked(*this, split);
			read = LoadPlanBytes(spilled, plan, linear);
		}
		lookup_key = key;
		entry      = programs.find(key);
		if (entry == programs.end() || &entry->second != was) return false;
		if (!was->plan_out) {
			// (KYTY_SPEC_PRELOAD_FIX: restored meanwhile by DrainLoadedPlans, and used by this lookup: not an unused preload.)
			if (was->plan_preloaded && PreloadFixOn()) {
				was->plan_preloaded = false;
				plan_preload_uses++;
			}
			return true;
		}
		if (!read || linear != (was->plan_linear != nullptr))
			EXIT("a shader's resource plan could not be read back from the scratch file\n");
		RestorePlan(*was, std::move(plan));
		plan_reloads++;
		return true;
	}

	// The source's plan in memory again (before each use of it), its last use noted.
	void EnsurePlan(SourceEntry& source) {
		Unpin(source);                  // ((Mode 4) its first lookup)
		source.preload_shunned = false; // (KYTY_SPEC_PRELOAD_FIX: a lookup used it)
		source.keep_met        = true;  // ((Mode 4) met since its scene's warmup)
		const auto last_use    = source.plan_use;
		source.plan_use        = plan_clock;
		if (source.plan_preloaded) {
			source.plan_preloaded = false;
			plan_preload_uses++;
		}
		if (!source.plan_out) return;
		ShaderRecompiler::IR::ResourcePlan plan;
		if (!TakeLoadedPlan(source, plan)) {
			PreloadPlans(last_use);
			bool linear = false;
			if (!LoadPlanBytes(source.plan_spilled, plan, linear) || linear != (source.plan_linear != nullptr))
				EXIT("a shader's resource plan could not be read back from the scratch file\n");
		}
		RestorePlan(source, std::move(plan));
		plan_reloads++;
	}

	// Each flip; every PlanSweepFlips, the plans no use needed for PlanIdleFlips leave memory beyond a budget of RAM/128
	// (the emulator's: LocalPlatform::EmulatorMemory; ~77 KB a plan: 1,700 at 16 GB, 3,400 at 32 GB, 13,600 at 128 GB),
	// the least recently used first, written first
	// where no file holds them yet (a few a sweep: programs translated during play; the warmup's and the prefetch's are).
	// They are destroyed on a compile worker (the warmup's thousands at once: their IR nodes freed off the render thread).
	// Without the budget every idle plan left, also on PCs with RAM to spare: a place came back with a frame of reloads
	// (~70 plans, 29 ms of IR rebuilt): a walk at 1-1 back from other worlds peaked at 42 ms each time, 20-24 ms kept;
	// Stonefang's walk 1% low 54-57 fps, 78-81 kept.
	void SweepPlans() {
		// (KYTY_PLAN_IDLE_FLIPS=<n>: another idle time, and a sweep each n/30 flips: a test of plans leaving and coming
		// back all the time.)
		static const uint32_t PlanIdleFlips = [] {
			const char* value = std::getenv("KYTY_PLAN_IDLE_FLIPS");
			return value != nullptr && *value != '\0' ? std::max(30u, static_cast<uint32_t>(std::strtoul(value, nullptr, 10)))
			                                          : 3600u;
		}();
		static constexpr uint32_t PlanWritesPerSweep = 4;
		const uint32_t            PlanSweepFlips     = PlanIdleFlips / 30u;
		DrainLoadedPlans();
		if (!PlanEvictionEnabled() || ++plan_clock % PlanSweepFlips != 0) return;
		if (unlocked_readers != 0) return; // (KYTY_SPEC_PIPECACHE_SPLIT: a plan read with the lock released; the next)
		// KYTY_SPEC_PRELOAD_FIX: the previous sweep's clock: a preload restored before it has had a whole sweep period.
		const uint32_t previous_sweep = std::exchange(last_sweep_clock, plan_clock);
		// (RAM the system does not report: a budget of 0, every idle plan leaves.)
		const size_t              budget       = PlanBudget();
		const bool                pins         = plan_pins != 0 && AheadPlanPinOn(); // ((Mode 4) a pinned plan counts, stays)
		const bool                unused_first = PreloadFixOn(); // (KYTY_SPEC_PRELOAD_FIX: unused preloads go first)
		size_t                    in_memory    = 0;
		std::vector<SourceEntry*> idle;
		size_t                    unused = 0; // (KYTY_SPEC_PRELOAD_FIX: the unused preloads, at the front of `idle`)
		for (auto& [key, source]: programs) {
			(void)key;
			if (source.plan_out) continue;
			in_memory++;
			if (pins && source.plan_pinned) continue;
			if (unused_first && source.plan_preloaded) {
				// (A preload no lookup used, restored before the previous sweep (its plan_use the restore's, a lookup clearing
				// plan_preloaded): out first. One restored since keeps its place until the next sweep.)
				if (source.plan_use < previous_sweep) {
					idle.push_back(&source);
					std::swap(idle[unused++], idle.back());
				}
			} else if (plan_clock - source.plan_use >= PlanIdleFlips) {
				idle.push_back(&source);
			}
		}
		if (in_memory <= budget || idle.empty()) return;
		// (The unused preloads, oldest preload first, then the idle plans, least recently used first.)
		const auto by_use = [](const SourceEntry* source) { return source->plan_use; };
		if (unused != 0) std::ranges::sort(idle.begin(), idle.begin() + static_cast<std::ptrdiff_t>(unused), {}, by_use);
		// (Mode 4) Among the idle plans the current scene's last (KeepScenePlans): those a lookup met since its warmup, then
		// those not met yet (what a first arrival needs); each least recently used first. The budget still wins.
		const uint32_t keep_scene = ::kyty_local_speculate_mode.load(std::memory_order_relaxed) == 4 ? SceneTags::Current()
		                                                                                              : SceneTags::None;
		if (keep_scene != SceneTags::None) {
			const auto by_rank = [keep_scene](const SourceEntry* source) {
				const uint32_t rank = source->keep_scene != keep_scene ? 0u : source->keep_met ? 1u : 2u;
				return std::pair {rank, source->plan_use};
			};
			std::ranges::sort(idle.begin() + static_cast<std::ptrdiff_t>(unused), idle.end(), {}, by_rank);
		} else {
			std::ranges::sort(idle.begin() + static_cast<std::ptrdiff_t>(unused), idle.end(), {}, by_use);
		}
		idle.resize(std::min(idle.size(), in_memory - budget));
		uint32_t writes = 0;
		auto     freed  = std::make_shared<std::vector<ShaderRecompiler::IR::ResourcePlan>>();
		for (auto* entry: idle) {
			auto& source = *entry;
			if (source.plan_spilled.bytes == 0) {
				if (writes >= PlanWritesPerSweep || !SpillPlanBytes(source.resource_plan, source.plan_spilled)) continue;
				writes++;
			}
			source.plan_linear = std::move(source.resource_plan.linear_srt);
			freed->push_back(std::move(source.resource_plan));
			source.resource_plan = {};
			source.plan_out       = true;
			if (unused_first && source.plan_preloaded && source.plan_use < previous_sweep) source.preload_shunned = true;
			source.plan_preloaded = false;
			plans_out++;
			source.plan_node   = plans_out_by_use.emplace(source.plan_use, &source);
			source.plan_listed = true;
		}
		if (freed->empty()) return;
		if (freed->size() >= 256)
			PipelineCacheLog("Shader plans: {} out of memory ({} now), {} brought back so far ({} beside the render thread, "
			                 "{} of those used)",
			                 plans_out, freed->size(), plan_reloads + plan_preloads, plan_preloads, plan_preload_uses);
		if (push_job) push_job([freed] { freed->clear(); }, true);
	}
	// Runs a job on the pipeline cache's compile workers (set by PipelineCache); `background`: a plan preload or housekeeping
	// (mode 4: the table workers' background lane).
	std::function<void(std::function<void()>, bool)> push_job;
	std::function<void(std::function<void()>)>       push_fondo; // (KYTY_FMASK_FONDO: PipelineCache::FondoWorkers)
	// The last table mode Get found its permutation still translating (empty, not refused), and that translation's
	// completion. Mode 0: the members, as the base (only the GPU thread looks programs up). Under a speculation, per
	// thread (spec_worker_sets: a speculation's set build looks programs up beside the GPU thread; each reads the
	// answer of its own lookup). (The mode changes only on the GPU thread between submissions, with no speculation
	// thread running, so a lookup and its answer read the same pair.)
	bool                                                                table_pending = false;
	std::shared_ptr<const std::atomic<bool>>                            table_waiting;
	static inline thread_local bool                                     t_table_pending = false;
	// (Defined out of the class, below: an inline thread_local shared_ptr member made lld-link fail an instrumented
	// ThinLTO build with "Associative COMDAT symbol ... table_waiting".)
	static thread_local std::shared_ptr<const std::atomic<bool>> t_table_waiting;
	bool&                                     Pending() noexcept { return Spec::On() ? t_table_pending : table_pending; }
	std::shared_ptr<const std::atomic<bool>>& Waiting() noexcept { return Spec::On() ? t_table_waiting : table_waiting; }
	// KYTY_SPEC_PIPECACHE_SPLIT: the cache's m_mutex, offered for the lookup's scope (SplitOffer): on the GPU thread, a
	// translation may be built with it released (t_split_lock); on a speculation's thread, a known program's plan read and
	// its materialization (t_worker_split). Null otherwise.
	static inline thread_local Common::Mutex* t_split_lock   = nullptr;
	static inline thread_local Common::Mutex* t_worker_split = nullptr;
	struct SplitOffer {
		Common::Mutex** slot = nullptr;
		Common::Mutex*  old  = nullptr;
		explicit SplitOffer(Common::Mutex& mutex) {
			if (!PipecacheSplitOn()) return;
			if (GuestGpu::IsGpuThread()) {
				if (!PipelineCache::t_find_only) slot = &t_split_lock;
			} else if (Spec::On() && Spec::Current() != nullptr) {
				slot = &t_worker_split;
			}
			if (slot != nullptr) old = std::exchange(*slot, &mutex);
		}
		~SplitOffer() {
			if (slot != nullptr) *slot = old;
		}
		SplitOffer(const SplitOffer&)            = delete;
		SplitOffer& operator=(const SplitOffer&) = delete;
	};
	// (Under m_mutex) the lookups reading a plan with the lock released now. While any does, no entry is freed (a dropped
	// one is retired: Get's warm-code compare; ReleaseRetired waits) and no plan leaves memory (SweepPlans skips).
	size_t unlocked_readers = 0;
	// m_mutex released for a read of a plan (`cache.unlocked_readers` counting it), taken again at the scope's end (also
	// when the read throws); the last reader out releases what was retired meanwhile.
	struct UnlockedRead {
		ProgramCache&  cache;
		Common::Mutex& mutex;
		UnlockedRead(ProgramCache& owner, Common::Mutex& lock): cache(owner), mutex(lock) {
			++cache.unlocked_readers;
			mutex.Unlock();
		}
		~UnlockedRead() {
			mutex.Lock();
			if (--cache.unlocked_readers == 0 && !cache.retired.empty() && !cache.warming) cache.ReleaseRetired();
		}
		UnlockedRead(const UnlockedRead&)            = delete;
		UnlockedRead& operator=(const UnlockedRead&) = delete;
	};
	// KYTY_SPEC_PIPECACHE_SPLIT: the permutations of the programs in `programs` by their key's stage (the "Shaders:" line),
	// counted by one walk at the first line printed with the switch on, then kept while `permutations_counted`: one more at
	// each permutation stored (every push into a SourceEntry's permutations), an entry's all fewer when it leaves
	// `programs` (erased or retired). A line printed with the switch off walks, as before, and stops the count.
	std::array<size_t, static_cast<size_t>(ShaderType::Mesh) + 1> permutation_counts {};
	bool permutations_counted = false;
	void CountPermutations(ShaderType stage, size_t added) {
		if (permutations_counted) permutation_counts[static_cast<size_t>(stage)] += added;
	}
	void UncountPermutations(ShaderType stage, size_t removed) {
		if (permutations_counted) permutation_counts[static_cast<size_t>(stage)] -= removed;
	}
	// KYTY_FMASK_FONDO: a lookup refused while its permutation (or pipeline) is made on a worker; the dispatch is skipped
	// (renderCompute), as when the rule before failed its materialization.
	static ShaderProgram FondoPending() {
		static const std::string text =
		    "[fmask-fondo] specialization compiling on a worker (KYTY_FMASK_FONDO): skipped meanwhile, as before\n";
		if (g_unevaluated != nullptr) *g_unevaluated = text;
		else g_materialization_failed = true;
		return {};
	}
	// KYTY_FMASK_FONDO: the normal permutation of `specialization` (at `push_data_cursor`) of a compute program, translated by
	// a table worker (RunTableJob, as the sync path's TranslateProgram and CompilePermutation, its portable form as there):
	// false while it is not done (posted at the first call), or when it was refused (its dispatches stay skipped, as
	// before); true once its permutation is the source's last one.
	bool FondoCompute(SourceEntry& source, const ShaderParams& params, const ShaderRecompiler::CompileOptions& options,
	                  const ShaderComputeInputInfo& input_info,
	                  const ShaderRecompiler::IR::ResourceSpecialization& specialization, uint32_t push_data_cursor) {
		auto found = std::ranges::find_if(source.fondo_jobs, [&](const auto& fondo) {
			return fondo->push_data_cursor == push_data_cursor && fondo->exact == specialization;
		});
		if (found == source.fondo_jobs.end()) {
			if (params.code_unread) return false;
			auto fondo              = std::make_shared<SourceEntry::FondoJob>();
			fondo->exact            = specialization;
			fondo->push_data_cursor = push_data_cursor;
			fondo->posted           = std::chrono::steady_clock::now();
			auto job                = std::make_shared<TableJob>();
			job->specialization     = specialization;
			if (auto portable = specialization; ShaderRecompiler::IR::PortableFormats(source.resource_plan.info, portable))
				job->specialization = std::move(portable);
			job->push_data_cursor = push_data_cursor;
			job->code.assign(params.code.begin(), params.code.end());
			job->back_code.assign(params.back_code.begin(), params.back_code.end());
			job->user_data                  = params.user_data;
			job->options                    = options;
			job->options.table_mode         = false;
			job->options.user_data          = job->user_data;
			job->options.back_code          = job->back_code;
			job->options.input_info         = {};
			job->compute                    = input_info;
			job->options.input_info.compute = &job->compute;
			fondo->job                      = job;
			source.fondo_jobs.push_back(fondo);
			if (push_fondo) push_fondo([job, device = device] { RunTableJob(*job, device); });
			else push_job([job, device = device] { RunTableJob(*job, device); }, false);
			static std::atomic<uint32_t> logged {0};
			if (logged.fetch_add(1, std::memory_order_relaxed) < 32)
				std::printf("[fmask-fondo] CS %016llx: especializacion nueva traduciendose en segundo plano (sus dispatches se "
				            "saltan mientras, como antes)\n",
				            static_cast<unsigned long long>(params.hash));
			return false;
		}
		auto& fondo = **found;
		if (!fondo.job->done.load(std::memory_order_acquire)) return false;
		if (!fondo.job->result) {
			if (!fondo.job->taken) {
				fondo.job->taken = true; // (logged once; kept: its dispatches stay skipped)
				std::printf("[fmask-fondo] CS %016llx: traduccion rechazada, sus dispatches se siguen saltando: %s",
				            static_cast<unsigned long long>(params.hash), fondo.job->refused.c_str());
			}
			return false;
		}
		const ShaderParams job_params {.code = fondo.job->code, .user_data = fondo.job->user_data, .hash = params.hash,
		                               .back_code = fondo.job->back_code};
		auto permutation = FinishPermutation(job_params, fondo.job->options, *fondo.job->result, std::move(fondo.job->info),
		                                     ShaderRecompiler::IR::ResourceSpecialization {fondo.job->specialization},
		                                     fondo.job->module);
		permutation.specialization = fondo.exact;
		fondo.job->taken           = true;
		source.permutations.push_back(std::move(permutation));
		CountPermutations(ShaderType::Compute, 1);
		static std::atomic<uint32_t> logged {0};
		if (logged.fetch_add(1, std::memory_order_relaxed) < 32)
			std::printf("[fmask-fondo] CS %016llx: traducida en segundo plano (%.0f ms desde el primer dispatch)\n",
			            static_cast<unsigned long long>(params.hash),
			            std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - fondo.posted).count());
		source.fondo_jobs.erase(found);
		return true;
	}
	// KYTY_SPEC_PAIR_PUSH_FIT (switch on only): this thread's last table lookup (Get) returned the refusal made at its own
	// cursor because the shader data did not fit the push constants. Cleared by GetGraphicsPrograms before the vertex
	// lookup it reads it after.
	static inline thread_local bool t_push_overflow = false;
	void                                      ClearTable() noexcept {
		if (Spec::On()) {
			t_table_pending = false;
			t_table_waiting.reset();
		} else {
			table_pending = false;
			table_waiting.reset();
		}
	}

	struct ProgramKeyHash {
		std::size_t operator()(const ProgramKey& key) const {
			std::size_t hash = static_cast<std::size_t>(key.stage);
			PipelineKeyHash::Mix(hash, static_cast<std::size_t>(key.hash));
			if constexpr (sizeof(std::size_t) < sizeof(uint64_t)) {
				PipelineKeyHash::Mix(hash, static_cast<std::size_t>(key.hash >> 32u));
			}
			PipelineKeyHash::Mix(hash, key.user_data_count);
			PipelineKeyHash::Mix(hash, key.code_size);
			PipelineKeyHash::Mix(hash, key.static_state.size());
			// Bucket same-shape static variants by source. ProgramKey equality performs the one
			// exact state comparison needed on a stable hit without hashing up to 429 words first.
			return hash;
		}
	};

	// KYTY_SHADER_PREFETCH (default on; 0 off): the programs of the static precompile's inputs
	// (StaticInputsPath: every shader the game ships, with the resource specialization it most likely
	// gets) are translated on low-priority threads while the game runs, largest first, so a program
	// met for the first time after the warmup needs only its shader module (Get). Their SPIR-V
	// (gigabytes for the whole game) and resource plans wait in a temporary file, the infos in memory.
	// Heap bytes of a prefetched group by part (AddGroupMemory).
	enum PrefetchMemoryPart : size_t { MemPlanValues, MemPlanMemoryInfo, MemPlanOther, MemPlanInfo, MemModuleInfo,
		MemModuleTable, MemModuleBda, MemModuleBindings, MemModuleSpecialization, MemGroup, PrefetchMemoryParts };
	struct Prefetch {
		enum State : uint8_t { Pending, Running, Done, Taken };
		struct Group { // the inputs of one program
			ProgramKey                                        key;
			uint64_t                                          source = 0; // SourceDigest
			size_t                                            code_words = 0;
			uint32_t                                          recorded = UINT32_MAX; // its first record in this PC's play
			uint32_t                                          first_record = UINT32_MAX; // (by_record's index of it)
			std::vector<uint32_t>                             records;
			std::atomic<uint8_t>                              state {Pending};
			// (Held apart: most groups' plans are in the scratch file, and an empty optional took a ResourcePlan's 520
			// bytes in each group, ~10 MiB of the ~20,000 groups' 14 MiB.)
			std::unique_ptr<ShaderRecompiler::IR::ResourcePlan> plan;
			std::vector<PrefetchedModule>                       modules;
			// The plan in the scratch file instead (zstd-compressed ResourcePlanSerial bytes): `plan` stays empty until
			// the game takes the group over (LoadSpilledPlan). Its linear SRT plan stays here where PrefetchKeepsLinear:
			// rebuilding it (its code generated) took up to ~1 ms of the render thread's per plan; the plan's values ~0.2.
			uint64_t                                                          plan_offset = 0;
			uint32_t                                                          plan_bytes = 0, plan_raw = 0;
			uint64_t                                                          plan_hash = 0; // XXH3 of the bytes there
			std::shared_ptr<const ShaderRecompiler::IR::LinearSrtPlan>       plan_linear;
			bool plan_linear_dropped = false; // (not PrefetchBuildsLinear: LoadSpilledPlan makes it)
			// The shader cache's (ApplyDiskCache): XXH3 of the group's records (its entries are for these inputs), and the
			// translation came from it.
			uint64_t inputs = 0;
			bool     cached = false;
		};
		~Prefetch() {
			{
				std::lock_guard lock(follow_mutex);
				stop.store(true, std::memory_order_relaxed);
			}
			follow_cv.notify_all();
			if (loader.joinable()) loader.join();
			for (auto& thread: threads) thread.join();
			// (Stored modules read their SPIR-V from it: CreateModuleInPlace.)
			if (spill_owned && !spill_in_store.load(std::memory_order_relaxed)) LocalPlatform::CloseScratchFile(spill);
		}

		LocalShaderWarmup::Cache                               inputs;
		std::vector<std::unique_ptr<Group>>                    groups; // in translation order
		std::unordered_map<ProgramKey, Group*, ProgramKeyHash> index;  // read-only once `ready`
		std::atomic<bool>                                      ready {false}, stop {false};
		std::atomic<size_t>                                    next {0}, finished {0};
		// The groups of recorded programs (the first ones) and how many workers go on after them (StartPrefetch).
		size_t   recorded_groups = 0;
		uint32_t gentle_threads  = 1;
		// Following play (Follow, Followed): each record of this PC's recorded play's group, in recorded order (read-only
		// once `ready`), and windows of records after programs the game met, translated before the rest (the newest
		// window first). Play meets programs in about the order it recorded them: of the 157 programs a 16 GB laptop still
		// translated itself in a boot and prologue walk (1.3 s; the oldest and newest alternately had not reached the middle
		// of its 11,501 records), 84 were within 64 records of the 40 programs met before, often the very next record:
		// runs of 9 and 10 met in one frame (~110 ms), which helper threads (FollowWork) translate beside the render
		// thread. Not followed 120 and 157 (0.9 and 1.3 s), followed 74 (0.56 s), with the helpers 32 and 48 (0.24 and
		// 0.27 s); the walk's fps alike (22.5-25 either way, run to run).
		static constexpr uint32_t FollowWindow = 256, FollowWindows = 8;
		struct Window {
			uint32_t start = UINT32_MAX, next = UINT32_MAX;
		};
		std::vector<Group*>                by_record;
		std::mutex                         follow_mutex;
		std::condition_variable            follow_cv;
		std::array<Window, FollowWindows>  windows {};
		uint32_t                           newest     = 0; // windows[newest % FollowWindows]: the last one opened
		uint64_t                           generation = 0; // windows opened
		std::atomic<size_t>                followed {0};
		// Any thread taking a program over: play met the program whose first record this is. (KYTY_SHADER_FOLLOW=0: not
		// followed.)
		void Follow(uint32_t record) {
			static const bool off = [] {
				const char* value = std::getenv("KYTY_SHADER_FOLLOW");
				return value != nullptr && std::string_view(value) == "0";
			}();
			if (off || record >= by_record.size()) return;
			{
				std::lock_guard lock(follow_mutex);
				for (const auto& window: windows)
					if (window.start != UINT32_MAX && record - window.start < FollowWindow) return; // (followed already)
				windows[++newest % FollowWindows] = {record, record + 1};
				generation++;
			}
			follow_cv.notify_all();
		}
		// The next pending group of the windows, the newest first, or null (`seen`: the windows opened by then).
		Group* Followed(uint64_t* seen = nullptr) {
			std::lock_guard lock(follow_mutex);
			if (seen != nullptr) *seen = generation;
			for (uint32_t age = 0; age < FollowWindows; ++age) {
				auto& window = windows[(newest - age) % FollowWindows];
				while (window.start != UINT32_MAX && window.next - window.start < FollowWindow && window.next < by_record.size()) {
					auto* group = by_record[window.next++];
					if (group != nullptr && group->state.load(std::memory_order_relaxed) == Pending) return group;
				}
			}
			return nullptr;
		}
		std::atomic<uint64_t>                                  spill_end {0};
		std::atomic<uint64_t>                                  spirv_bytes {0}; // before compression
		uint64_t                                               spill = 0;
		bool                                                   spill_owned = true; // (not the shader cache's data file)
		std::atomic<bool>                                      spill_in_store {false};
		std::thread                                            loader;
		std::vector<std::thread>                               threads;
		// Render thread: programs and modules taken over, programs translated there while pending; groups of warm programs
		// taken over (TakePrefetchedModules) and found not done yet.
		size_t adopted = 0, adopted_modules = 0, claimed = 0, taken = 0, take_early = 0;
		// Render thread: spilled plans loaded back, and the time it took (LoadSpilledPlan).
		size_t plans_loaded = 0;
		double plan_load_ms = 0.0, plan_load_max_ms = 0.0, plan_read_ms = 0.0, plan_values_ms = 0.0, plan_linear_ms = 0.0;
		// What the translated groups held in memory before their plans were spilled (AddGroupMemory), summed by the
		// workers as they finish them.
		std::array<std::atomic<uint64_t>, PrefetchMemoryParts> memory {};
		// Plans written to the scratch file (SpillPlan) and their bytes there.
		std::atomic<uint64_t> spilled_plans {0}, spilled_plan_bytes {0}, dropped_linear {0};
		// Groups the shader cache had translated (ApplyDiskCache).
		size_t cache_loaded = 0;
	};
	std::unique_ptr<Prefetch> prefetch;
	// `prefetch` for threads without the pipeline cache's lock (GetPrefetchProgress, the live report): a warmup beside
	// the game starts the prefetch once done.
	std::atomic<Prefetch*> prefetch_live {nullptr};
	// Whether the prefetch is over, for a game held until it is (PipelineCache::HoldForShaderPrefetch): 0 not yet (or not
	// started yet), 1 every program translated, 2 none runs (KYTY_SHADER_PREFETCH=0, no inputs, no scratch file).
	std::atomic<uint32_t> prefetch_end {0};

	// Heap bytes of a prefetched group by part (container capacities, list and string nodes; allocator headers left
	// out): what keeping every program's plan and infos costs.
	template <typename T> static uint64_t Capacity(const std::vector<T>& v) { return v.capacity() * sizeof(T); }
	static uint64_t InfoBytes(const ShaderRecompiler::IR::ShaderInfo& info) {
		uint64_t n = Capacity(info.buffers) + Capacity(info.images) + Capacity(info.samplers) + Capacity(info.sampled_pairs) +
		             Capacity(info.inputs) + Capacity(info.outputs);
		for (const auto& image: info.images) n += Capacity(image.indirect_resources);
		for (const auto& input: info.inputs) n += input.debug_name.capacity() > 15 ? input.debug_name.capacity() + 1 : 0;
		for (const auto& output: info.outputs) n += output.debug_name.capacity() > 15 ? output.debug_name.capacity() + 1 : 0;
		return n;
	}
	static void AddGroupMemory(Prefetch& p, const Prefetch::Group& group) {
		std::array<uint64_t, PrefetchMemoryParts> n {};
		n[MemGroup] = sizeof(group) + Capacity(group.records) + Capacity(group.modules);
		if (group.plan) {
			n[MemGroup] += sizeof(*group.plan);
			const auto& plan = *group.plan;
			for (const auto& inst: plan.value_storage)
				n[MemPlanValues] += sizeof(inst) + inst.NumArgs() * sizeof(ShaderRecompiler::IR::Value) +
				                    inst.NumPhiBlocks() * sizeof(void*) + inst.Uses().capacity() * sizeof(ShaderRecompiler::IR::Use);
			n[MemPlanMemoryInfo] = Capacity(plan.memory_info) + Capacity(plan.plan_memory);
			n[MemPlanOther]      = Capacity(plan.descriptor_sources) + Capacity(plan.control_flow) +
			                       Capacity(plan.materialization_sources) + Capacity(plan.srt_reads) + Capacity(plan.clean_flat_slots);
			for (const auto& block: plan.control_flow) n[MemPlanOther] += Capacity(block.successors) + Capacity(block.sources);
			if (plan.linear_srt) {
				const auto& linear = *plan.linear_srt;
				n[MemPlanOther] += sizeof(linear) + Capacity(linear.nodes) + Capacity(linear.read_groups) +
				                   Capacity(linear.descriptor_words) + Capacity(linear.flat_words) + Capacity(linear.sources) +
				                   Capacity(linear.clean_slots) + Capacity(linear.descriptor_sizes) + Capacity(linear.active_sources);
			}
			n[MemPlanInfo] = InfoBytes(plan.info);
		}
		for (const auto& module: group.modules) {
			const auto& info = module.program;
			n[MemModuleInfo] += InfoBytes(info.info);
			n[MemModuleTable] += Capacity(info.table_plan.slots) + Capacity(info.table_plan.buffers) +
			                     Capacity(info.table_plan.images) + Capacity(info.table_plan.samplers) +
			                     Capacity(info.table_plan.gpu) + Capacity(info.table_plan.cpu) + Capacity(info.table_plan.indirect);
			n[MemModuleBda] += Capacity(info.bda_read_plan.spans);
			n[MemModuleBindings] += Capacity(info.bindings.user_data_registers) + Capacity(info.bindings.descriptors);
			for (const auto& binding: info.bindings.descriptors) n[MemModuleBindings] += Capacity(binding.resources);
			n[MemModuleSpecialization] += Capacity(module.specialization.buffers) + Capacity(module.specialization.images);
		}
		for (size_t i = 0; i < PrefetchMemoryParts; ++i) p.memory[i].fetch_add(n[i], std::memory_order_relaxed);
	}

	// (rtq2) With the IBL patch (KYTY_RTQ2_IBL=1) or the TAA patch (KYTY_ONDA_JUEGO=1) on, the code holding its signature
	// gets another digest, as the old fork's disk key: its patched translation is made and kept beside the unpatched one
	// (which stays for the patch off). Both off: the digest as it was (the user's cache untouched).
	// [traductor-id: principio] (ram-23: what is between these marks counts in KYTY_TRANSLATOR_ID; five parts)
	static uint64_t SourceDigest(std::span<const uint32_t> code, std::span<const uint32_t> back_code) {
		uint64_t h = XXH3_64bits_withSeed(back_code.data(), back_code.size_bytes(), XXH3_64bits(code.data(), code.size_bytes()));
		if (ShaderRecompiler::Rtq2Patch::TaaOn() && ShaderRecompiler::Rtq2Patch::HoldsTaaSignature(code)) h ^= 0x6f6e646133544141ull;
		if (ShaderRecompiler::Rtq2Patch::IblOn() && ShaderRecompiler::Rtq2Patch::HoldsIblSignature(code)) h ^= 0x7274713249424c31ull;
		return h;
	}
	// [traductor-id: fin]

	// The shaders' translations kept between sessions (KYTY_PREFETCH_CACHE, default on; 0 off. Issue #200, after
	// Psychowarden's patch): <game>.prefetch beside the static inputs holds their SPIR-V and plans, and <game>.prefetch.idx
	// lists the programs translated (their keys, their plans' and modules' places in it, the modules' infos), appended as
	// they are done. The start-up warmup (24 GB of RAM or more) takes a recorded input's plan and module from it where it
	// lists them, and adds those it translates: a desktop's 18,892 recorded inputs took 22 s on 10 threads at every start.
	// The shader prefetch then takes the file as its scratch file, its translations left where it writes them, and the
	// groups listed for the same inputs as translated: a 6-core PC translated the game's ~20K programs on 2 threads for
	// minutes after every start, beside the game (issue #157), and their SPIR-V (1.9 GB compressed on a desktop with every
	// world's hints) no longer waits in a temporary file that Windows keeps in memory. Both only for the same executable,
	// GPU, driver and translation settings. What comes from the file is checked before use: a module's SPIR-V against its
	// hash, a plan's bytes against theirs.
	static bool PrefetchCacheEnabled() {
		static const bool enabled = [] {
			const char* value = std::getenv("KYTY_PREFETCH_CACHE");
			return value == nullptr || std::string_view(value) != "0";
		}();
		return enabled;
	}
	static constexpr uint32_t PrefetchCacheMagic   = 0x5346504bu; // "KPFS"
	static constexpr uint32_t PrefetchCacheVersion = 1;
	// The index gets the entries noted since it last did once a minute while they are translated, and when the warmup or
	// the prefetch ends.
	static constexpr auto PrefetchCacheSaveEvery = std::chrono::seconds(60);

	static std::filesystem::path PrefetchCachePath(std::string_view suffix) {
		return std::filesystem::path("_PipelineCache") / "static" / (PipelineCacheGameId() + std::string(suffix));
	}

	// What the translations are good for: the inputs' identity (the title, GPU and driver), this executable (its revision,
	// size and time: another build may translate otherwise), the translation features, the compute subgroup size and the
	// settings the translation reads. Empty when the executable's file cannot be told. KYTY_PREFETCH_CACHE_BUILD=<id> (a
	// development build's: tools/local/deck gives the translator sources' hash) stands for the executable: builds with
	// the same translator keep the cache (a Steam Deck translates ~1,200 programs again otherwise, for minutes).
	// (ram-23) KYTY_PREFETCH_TRADUCTOR (on unless 0: the executable, as before): the shader translator's identity
	// (KYTY_TRANSLATOR_ID, generate_translator_id.cmake: a hash of every source a translation depends on) stands for the
	// executable, with the values of the switches those sources read. A translation is a function of that code, those
	// switches, the device's features and the recorded input, all in the key or the entry: another build of the same
	// translator makes the same bytes. Checked, not only assumed: a new build's first session translates a sample again
	// and compares it (VerifyDiskCache). Of the 73 commits of 20-22/12 five touched the translator; every one of them
	// had made the 20,137 programs again (0.5-0.9 GB of RAM until the last was done, 3.5-7 minutes into the session).
	static bool TranslatorKeyOn() {
		static const bool on = [] {
			const char* value = std::getenv("KYTY_PREFETCH_TRADUCTOR");
			return std::string_view(KYTY_TRANSLATOR_ID).size() == 32 && (value == nullptr || value[0] != '0');
		}();
		return on;
	}
	// This executable (its revision, size and time); empty when its file cannot be told.
	static std::string ExecutableId() {
		const auto exe = LocalPlatform::ExecutablePath();
		if (exe.empty()) return {};
		std::error_code error;
		const auto      path = Common::PathFromUtf8(exe);
		const auto      size = std::filesystem::file_size(path, error);
		if (error) return {};
		const auto time = std::filesystem::last_write_time(path, error);
		if (error) return {};
		return fmt::format("{}|{}|{}", KYTY_GIT_REVISION, size, static_cast<int64_t>(time.time_since_epoch().count()));
	}
	static std::string PrefetchCacheKey(const std::string& identity, uint32_t host_subgroup_size) {
		std::string build;
		if (const char* id = std::getenv("KYTY_PREFETCH_CACHE_BUILD"); id != nullptr && *id != 0) {
			build = fmt::format("build {}", id);
		} else if (TranslatorKeyOn()) {
			build = fmt::format("translator {}|storage bounds {}|pixel quads {}", KYTY_TRANSLATOR_ID,
			                    ShaderRecompiler::DeviceStorageBufferBoundsSet() ? 1 : 0,
			                    ShaderRecompiler::Spirv::PixelQuadOperations() ? 1 : 0);
			std::string_view names = KYTY_TRANSLATOR_ENV;
			while (!names.empty()) {
				const auto        comma = names.find(',');
				const std::string name(names.substr(0, comma));
				const char*       value = std::getenv(name.c_str());
				if (value != nullptr) build += fmt::format("|{}={}", name, value);
				names = comma == std::string_view::npos ? std::string_view {} : names.substr(comma + 1);
			}
		} else {
			build = ExecutableId();
			if (build.empty()) return {};
		}
		return fmt::format("{}|{}{}", identity, build, PrefetchCacheKeyTail(host_subgroup_size));
	}
	static std::string PrefetchCacheKeyTail(uint32_t host_subgroup_size) {
		auto tail = fmt::format("|features {}|subgroup {}", ShaderRecompiler::Frontend::TranslatorFeatureSet(), host_subgroup_size);
		// (KYTY_CUBE_SEAM_FIX: las lecturas de cubos se traducen de otra forma con el apagado.)
		for (const char* name: {"KYTY_LANE_LOCAL", "KYTY_PS_WAVE_OR", "KYTY_PS_WAVE64", "KYTY_COMPUTE_WAVE64", "KYTY_CUBE_SEAM_FIX"}) {
			const char* value = std::getenv(name);
			tail += fmt::format("|{}={}", name, value != nullptr ? value : "");
		}
		return tail;
	}
	// (ram-23) A cache keyed by its executable (the builds before KYTY_TRANSLATOR_ID) whose commit is one of those with this
	// translator (`git diff` of every source of the identity against each: empty; 22/12 04:04 to 21:30): this PC, driver and
	// settings' too, its translations are this build's. It is taken, and verified as another build's (VerifyDiskCache).
	static bool SameTranslatorKey(std::string_view key, const std::string& identity, uint32_t host_subgroup_size) {
		// (The list is for these sources of the translator only: any change to it, and no older cache is taken.)
		if (std::string_view(KYTY_TRANSLATOR_SOURCES) != "c67840cae171c3cc898a37cf7d7a51cd") return false;
		static constexpr std::string_view Commits[] = {
		    "00d83dbaaeaeefd5dee62ae5a0630b047f5b7ace",
		    "099e441b31db975d2a34e649fa7509182fa24a33",
		    "00a3189988ed037da559859c27a79e21899860e1",
		    "deed5ee25f46c2e5a3dbe0e9a26557c13137c7fb",
		    "4a91d79732a422840601105efad7df3a10bb5770",
		    "753ea823edfef32d8fbb9b0640201149dd51bced",
		    "996f22ca0688bd8ad5ed2ebced0690ebd91824e3",
		    "2f626e7b54ae735b905a84ad5dcfdc08cd71736d",
		    "d4a210bf698af6663c7a7c3e1f2d2d5132857370",
		    "57588994990e25b5d1c0f7faa1a6b8c23acce879",
		    "b7863b6386c5ccb9adc0945d81c22a1eee57f12e",
		    "363044b711b2ae88e3e1427b05d133917378e9fb",
		    "9509fb4161729efb3e4b953bc301637c8d75d5b9",
		    "d3fa8e7970f08403fe2a9a9435c8fb6fd3da44e5",
		    "3c764797c6d739dbbd4328637e334da9fabe4e88",
		    "b0144ffdfb76fe135e5eca2d8e2a3a5ddccf5b4c",
		};
		const auto tail = PrefetchCacheKeyTail(host_subgroup_size);
		if (!key.starts_with(identity + "|") || !key.ends_with(tail) || key.size() < identity.size() + 1 + tail.size()) return false;
		const auto build = key.substr(identity.size() + 1, key.size() - identity.size() - 1 - tail.size());
		const auto bar   = build.find('|');
		return bar != std::string_view::npos && std::ranges::find(Commits, build.substr(0, bar)) != std::end(Commits) &&
		       build.substr(bar).find_first_not_of("0123456789|-") == std::string_view::npos;
	}
	// The index again with this build's key and the entries after byte `entries` of `index` as they were: beside it, then in
	// its place (`index` too). False: nothing changed.
	static bool RekeyDiskIndex(const std::filesystem::path& path, const std::string& key, size_t entries, std::vector<uint8_t>& index) {
		std::vector<uint8_t> bytes;
		bytes.reserve(index.size() + key.size());
		CachePut(bytes, PrefetchCacheMagic);
		CachePut(bytes, PrefetchCacheVersion);
		CachePut(bytes, static_cast<uint32_t>(key.size()));
		bytes.insert(bytes.end(), key.begin(), key.end());
		bytes.insert(bytes.end(), index.begin() + static_cast<std::ptrdiff_t>(entries), index.end());
		auto made = path;
		made += ".tmp";
		std::error_code error;
		{
			std::ofstream out(made, std::ios::binary | std::ios::trunc);
			out.write(reinterpret_cast<const char*>(bytes.data()), static_cast<std::streamsize>(bytes.size()));
			out.close();
			if (!out) {
				std::filesystem::remove(made, error);
				return false;
			}
		}
		std::filesystem::rename(made, path, error);
		if (error) {
			std::filesystem::remove(made, error);
			return false;
		}
		index = std::move(bytes);
		return true;
	}

	template <typename T>
	static void CachePut(std::vector<uint8_t>& out, const T& value) {
		static_assert(std::is_trivially_copyable_v<T>);
		const auto* bytes = reinterpret_cast<const uint8_t*>(&value);
		out.insert(out.end(), bytes, bytes + sizeof(T));
	}
	template <typename T>
	static bool CacheGet(std::span<const uint8_t> in, size_t& at, T& value) {
		static_assert(std::is_trivially_copyable_v<T>);
		if (at > in.size() || in.size() - at < sizeof(T)) return false;
		std::memcpy(&value, in.data() + at, sizeof(T));
		at += sizeof(T);
		return true;
	}

	// XXH3 of the group's records: an entry is for the inputs it was translated from.
	static uint64_t GroupInputs(const Prefetch& p, const Prefetch::Group& group) {
		uint64_t digest = group.records.size();
		for (const auto index: group.records) {
			const auto& record = p.inputs.records[index];
			digest             = XXH3_64bits_withSeed(record.data(), record.size() * sizeof(uint32_t), digest);
		}
		return digest;
	}

	// A plan's zstd-compressed ResourcePlanSerial bytes in the data file (bytes 0: none).
	struct PlanPlace {
		uint64_t offset = 0, hash = 0;
		uint32_t bytes = 0, raw = 0;
	};
	// An entry's head: the program's key and code, the inputs it was translated from (0: a record of the warmup's) and
	// its plan's place; its modules follow it.
	struct CachedProgram {
		ProgramKey key;
		uint64_t   source = 0, code_words = 0, inputs = 0;
		PlanPlace  plan;
	};
	struct DiskCache {
		std::mutex            open_mutex; // opened, the index
		bool                  opened = false;
		uint64_t              file   = 0; // the data file (0: the cache off); never closed (stored modules read from it)
		std::string           key;
		uint64_t              listed_end = 0;  // the data file's size when opened: the index names bytes below it
		std::atomic<bool>     enabled {false}; // entries noted and saved
		std::atomic<uint64_t> end {0};         // where the warmup's next bytes go (the prefetch's spill_end goes on from it)
		// The index's entries as read (decoded where used: the infos of 20K programs' modules are hundreds of MB) and their
		// places in it by their key's hash (ProgramKeyHash), until the prefetch took its own (ReleaseDiskIndex).
		std::vector<uint8_t>                                         index;
		size_t                                                       first_entry = 0, entries_end = 0;
		std::unordered_multimap<size_t, std::pair<size_t, uint32_t>> by_key;
		std::mutex                                                   mutex; // pending, warm_plans
		std::vector<std::vector<uint8_t>>                            pending; // entries noted since the last save
		// The plans the warmup wrote this session, of a program's code: its other records' entries name the same.
		std::unordered_map<ProgramKey, std::pair<uint64_t, PlanPlace>, ProgramKeyHash> warm_plans;
		std::mutex                                                     save_mutex;
		std::chrono::steady_clock::time_point                          saved;
		std::atomic<size_t>                                            damaged {0};
	};
	DiskCache disk;
	bool      keep_disk_index = false; // (KYTY_RUTA; puesto antes de que nada abra la cache)

	// [traductor-id: principio]
	// An entry: its head (as CachedProgram), then its `modules` modules (EncodeModule).
	static void EncodeHead(std::vector<uint8_t>& entry, const ProgramKey& key, uint64_t source, uint64_t code_words,
	                       uint64_t inputs, const PlanPlace& plan, uint32_t modules) {
		CachePut(entry, key.stage);
		CachePut(entry, key.hash);
		CachePut(entry, key.user_data_count);
		CachePut(entry, key.code_size);
		CachePut(entry, static_cast<uint32_t>(key.static_state.size()));
		for (const auto word: key.static_state) CachePut(entry, word);
		CachePut(entry, source);
		CachePut(entry, code_words);
		CachePut(entry, inputs);
		CachePut(entry, plan.offset);
		CachePut(entry, plan.bytes);
		CachePut(entry, plan.raw);
		CachePut(entry, plan.hash);
		CachePut(entry, modules);
	}
	// False for a module the format does not hold (the entry then not noted).
	static bool EncodeModule(std::vector<uint8_t>& entry, const ShaderRecompiler::IR::CompiledShaderInfo& program,
	                         const ShaderRecompiler::IR::ResourceSpecialization& specialization, const PrefetchedModule& place) {
		CachePut(entry, place.spirv_offset);
		CachePut(entry, static_cast<uint64_t>(place.spirv_words));
		CachePut(entry, static_cast<uint64_t>(place.spirv_bytes));
		CachePut(entry, place.spirv_hash);
		return ResourcePlanSerial::SaveModule(program, specialization, entry);
	}

	// An entry read back (the bytes it names below `data_end`): its head, then its `count` modules from `at`; false for a
	// malformed one.
	static constexpr uint64_t CachedMaxBytes = uint64_t {256} << 20u; // (a plan's or a module's: far above any)
	static bool DecodeHead(std::span<const uint8_t> entry, size_t& at, uint64_t data_end, CachedProgram& head,
	                       uint32_t& count) {
		uint32_t words = 0;
		auto&    key   = head.key;
		auto&    plan  = head.plan;
		if (!CacheGet(entry, at, key.stage) || !CacheGet(entry, at, key.hash) || !CacheGet(entry, at, key.user_data_count) ||
		    !CacheGet(entry, at, key.code_size) || !CacheGet(entry, at, words) || words > MaxStaticKeyWords)
			return false;
		key.static_state.resize(words);
		for (auto& word: key.static_state)
			if (!CacheGet(entry, at, word)) return false;
		return CacheGet(entry, at, head.source) && CacheGet(entry, at, head.code_words) && CacheGet(entry, at, head.inputs) &&
		       CacheGet(entry, at, plan.offset) && CacheGet(entry, at, plan.bytes) && CacheGet(entry, at, plan.raw) &&
		       CacheGet(entry, at, plan.hash) && CacheGet(entry, at, count) && plan.raw <= CachedMaxBytes &&
		       plan.offset <= data_end && data_end - plan.offset >= plan.bytes && count <= entry.size();
	}
	static bool DecodeModules(std::span<const uint8_t> entry, size_t& at, uint64_t data_end, uint32_t count,
	                          std::vector<PrefetchedModule>& modules) {
		modules.resize(count);
		for (auto& module: modules) {
			uint64_t spirv_words = 0, spirv_bytes = 0;
			if (!CacheGet(entry, at, module.spirv_offset) || !CacheGet(entry, at, spirv_words) ||
			    !CacheGet(entry, at, spirv_bytes) || !CacheGet(entry, at, module.spirv_hash) ||
			    !ResourcePlanSerial::LoadModule(entry, at, module.program, module.specialization))
				return false;
			const uint64_t stored = spirv_bytes != 0 ? spirv_bytes : spirv_words * sizeof(uint32_t);
			if (spirv_words == 0 || spirv_words * sizeof(uint32_t) > CachedMaxBytes || stored > CachedMaxBytes ||
			    module.spirv_offset > data_end || data_end - module.spirv_offset < stored)
				return false;
			module.spirv_words = spirv_words;
			module.spirv_bytes = spirv_bytes;
			module.cached      = true;
		}
		return at == entry.size();
	}
	// [traductor-id: fin]

	// An entry noted for the next save (one once a minute from here).
	static void NoteDiskEntry(DiskCache& cache, std::vector<uint8_t> entry) {
		bool save = false;
		{
			std::lock_guard lock(cache.mutex);
			cache.pending.push_back(std::move(entry));
			save = std::chrono::steady_clock::now() - cache.saved >= PrefetchCacheSaveEvery;
		}
		if (save) SaveDiskCache(cache, false);
	}

	// The entries noted since the last save appended to the index, after the bytes they name are on the disk (an entry
	// the index lost to a crash is translated again). `wait`: after a save under way (else none is made then).
	static void SaveDiskCache(DiskCache& cache, bool wait) {
		std::unique_lock save(cache.save_mutex, std::defer_lock);
		if (wait) {
			save.lock();
		} else if (!save.try_lock()) {
			return;
		}
		std::vector<std::vector<uint8_t>> entries;
		{
			std::lock_guard lock(cache.mutex);
			entries.swap(cache.pending);
			cache.saved = std::chrono::steady_clock::now();
		}
		if (entries.empty() || !cache.enabled.load(std::memory_order_relaxed)) return;
		const auto           begin = std::chrono::steady_clock::now();
		std::vector<uint8_t> bytes;
		for (const auto& entry: entries) {
			CachePut(bytes, static_cast<uint32_t>(entry.size()));
			bytes.insert(bytes.end(), entry.begin(), entry.end());
		}
		std::vector<std::vector<uint8_t>>().swap(entries);
		// (An index without its header - removed since - gets none: the next session starts over.)
		const auto path  = Common::PathToString(PrefetchCachePath(".prefetch.idx"));
		const auto index = LocalPlatform::OpenDataFile(path.c_str());
		const auto at    = LocalPlatform::ScratchFileSize(index);
		// (tirones) The data file is not flushed first unless KYTY_PREFETCH_CACHE_FLUSH=1 (as before): its handle is
		// synchronous, so every read and write of it by other threads waited behind the flush of the ~1 GB the prefetch
		// wrote. Log 20-12 21:36: the render thread's compute pipeline at the world's load 567.6 ms (compile=581.4 of a
		// 616.8 ms frame) and seven pipeline workers 353-1000 ms, each ending as "added ... in 938 / 1149 ms" did. An
		// entry whose bytes a crash of Windows lost is read back as damaged (the plan's and the SPIR-V's XXH3) and
		// translated again; a crash of the process loses nothing the system has.
		static const bool flush_data = [] {
			const char* value = std::getenv("KYTY_PREFETCH_CACHE_FLUSH");
			return value != nullptr && value[0] == '1';
		}();
		const bool saved = index != 0 && at != 0 && (!flush_data || LocalPlatform::FlushScratchFile(cache.file)) &&
		                   LocalPlatform::WriteScratchFile(index, at, bytes.data(), bytes.size()) &&
		                   LocalPlatform::FlushScratchFile(index);
		LocalPlatform::CloseScratchFile(index);
		if (!saved) cache.enabled.store(false, std::memory_order_relaxed); // (none noted after: the index may end torn)
		static std::atomic<uint32_t> reports {0};
		if (!saved || reports.fetch_add(1, std::memory_order_relaxed) < 4)
			PipelineCacheLog("Shader prefetch cache: {} {} KiB of entries to {} in {} ms", saved ? "added" : "could not add",
			                 bytes.size() >> 10u, path,
			                 std::chrono::duration_cast<std::chrono::milliseconds>(std::chrono::steady_clock::now() - begin).count());
	}

	// The cache's data file, opened once (by the warmup's thread or the prefetch's loader, whichever comes first), and its
	// index read: its entries found by their keys (a torn end - a crash while one was added - cut off, so that the next
	// entries are appended where they are read), or the cache made again when the index is another build's, GPU's,
	// driver's or translation settings'. The file stays 0 when the cache is off or another emulator has it.
	DiskCache& OpenDiskCache(const std::string& identity, uint32_t host_subgroup_size) {
		std::lock_guard lock(disk.open_mutex);
		if (disk.opened) return disk;
		disk.opened = true;
		if (!PrefetchCacheEnabled() || !PlanSpillEnabled()) return disk;
		const auto begin = std::chrono::steady_clock::now();
		disk.key         = PrefetchCacheKey(identity, host_subgroup_size);
		if (disk.key.empty()) {
			PipelineCacheLog("Shader prefetch cache: off (this executable's file could not be found)");
			return disk;
		}
		const auto      data_path  = PrefetchCachePath(".prefetch");
		const auto      index_path = PrefetchCachePath(".prefetch.idx");
		std::error_code error;
		std::filesystem::create_directories(data_path.parent_path(), error);
		const auto file = LocalPlatform::OpenDataFile(Common::PathToString(data_path).c_str());
		if (file == 0) {
			PipelineCacheLog("Shader prefetch cache: off ({} could not be opened: another emulator may have it)",
			                 Common::PathToString(data_path));
			return disk;
		}
		auto& index = disk.index;
		if (std::ifstream in(index_path, std::ios::binary); in) index.assign(std::istreambuf_iterator<char>(in), {});
		const uint64_t data_end = LocalPlatform::ScratchFileSize(file);
		size_t         at       = 0;
		uint32_t       magic = 0, version = 0, key_size = 0;
		const char*    reason   = nullptr;
		if (index.empty()) {
			reason = "none yet";
		} else if (!CacheGet(index, at, magic) || magic != PrefetchCacheMagic || !CacheGet(index, at, version) ||
		           version != PrefetchCacheVersion || !CacheGet(index, at, key_size) || index.size() - at < key_size) {
			reason = "unreadable";
		} else if (const std::string_view kept(reinterpret_cast<const char*>(index.data()) + at, key_size);
		           kept != disk.key &&
		           !(TranslatorKeyOn() && SameTranslatorKey(kept, identity, host_subgroup_size) && // (ram-23)
		             RekeyDiskIndex(index_path, disk.key, at + key_size, index) && (key_size = static_cast<uint32_t>(disk.key.size())) != 0)) {
			reason = "made by another build, GPU, driver or translation settings";
		} else if (TranslatorKeyOn() && data_end > CacheMaxBytes) {
			// (ram-23: kept across builds, it only grows, by the programs whose recorded inputs changed: ~2.3 GB when new.)
			reason = "grown past its limit";
		}
		if (reason != nullptr) {
			std::vector<uint8_t>().swap(index);
			// Started over: the index first (it never names bytes written again).
			std::vector<uint8_t> header;
			CachePut(header, PrefetchCacheMagic);
			CachePut(header, PrefetchCacheVersion);
			CachePut(header, static_cast<uint32_t>(disk.key.size()));
			header.insert(header.end(), disk.key.begin(), disk.key.end());
			std::filesystem::remove(index_path, error);
			const auto out     = LocalPlatform::OpenDataFile(Common::PathToString(index_path).c_str());
			const bool written = out != 0 && LocalPlatform::ResizeScratchFile(file, 0) &&
			                     LocalPlatform::WriteScratchFile(out, 0, header.data(), header.size()) &&
			                     LocalPlatform::FlushScratchFile(out);
			LocalPlatform::CloseScratchFile(out);
			if (!written) {
				LocalPlatform::CloseScratchFile(file);
				PipelineCacheLog("Shader prefetch cache: off ({} could not be written)", Common::PathToString(index_path));
				return disk;
			}
			disk.file = file;
			disk.enabled.store(true, std::memory_order_relaxed);
			disk.saved = std::chrono::steady_clock::now();
			if (TranslatorKeyOn()) WriteCacheBuild(ExecutableId()); // (made by this build: nothing to verify later)
			PipelineCacheLog("Shader prefetch cache: {} {}: every program translated and kept", Common::PathToString(index_path),
			                 reason);
			return disk;
		}
		at += key_size;
		disk.first_entry = at;
		size_t   end = at;
		uint32_t entries = 0;
		for (uint32_t size = 0; CacheGet(index, at, size) && index.size() - at >= size; at += size, end = at, entries++) {
			CachedProgram head;
			uint32_t      count = 0;
			size_t        read  = 0;
			if (DecodeHead(std::span(index).subspan(at, size), read, data_end, head, count))
				disk.by_key.emplace(ProgramKeyHash {}(head.key), std::pair {at, size});
		}
		disk.entries_end = end;
		bool repaired    = true;
		if (end != index.size()) {
			const auto out = LocalPlatform::OpenDataFile(Common::PathToString(index_path).c_str());
			repaired       = out != 0 && LocalPlatform::ResizeScratchFile(out, end);
			LocalPlatform::CloseScratchFile(out);
		}
		// (Not repaired: the file is read but gets no more entries, which the next session would not read past the end.
		// New bytes go after every byte there: those no entry names are a crashed session's.)
		disk.file       = file;
		disk.listed_end = data_end;
		disk.enabled.store(repaired, std::memory_order_relaxed);
		disk.end.store(data_end, std::memory_order_relaxed);
		disk.saved = std::chrono::steady_clock::now();
		PipelineCacheLog("Shader prefetch cache: {} entries ({} MiB in {}), read in {} ms{}", entries, data_end >> 20u,
		                 Common::PathToString(data_path),
		                 std::chrono::duration_cast<std::chrono::milliseconds>(std::chrono::steady_clock::now() - begin).count(),
		                 repaired ? "" : "; its index's torn end could not be cut off: nothing added this session");
		return disk;
	}

	// (ram-23) The last build that made or verified the cache, in a file beside it (<game>.prefetch.build).
	static constexpr uint64_t CacheMaxBytes = uint64_t {6} << 30u;
	static void               WriteCacheBuild(const std::string& build) {
		std::ofstream(PrefetchCachePath(".prefetch.build"), std::ios::binary | std::ios::trunc) << build;
	}
	static std::string ReadCacheBuild() {
		std::string build;
		if (std::ifstream in(PrefetchCachePath(".prefetch.build"), std::ios::binary); in)
			build.assign(std::istreambuf_iterator<char>(in), {});
		return build;
	}
	// (ram-23) The first session of another build with the same translator (TranslatorKeyOn): VerifySample of the groups the
	// cache gave, spread over them all, translated again here (the prefetch's loader, before any is offered to the game) and
	// compared with what it holds: the modules' SPIR-V, infos and specializations, the plan's size. All the same: this build
	// is noted and later sessions trust it. One difference: none of the cache is used (every group pending again) and it is
	// made again from nothing next session. About a second, once a build.
	static constexpr size_t VerifySample = 32;
	enum class Verdict { Same, Different, Untranslated };
	Verdict VerifyGroup(const Prefetch& p, const Prefetch::Group& group, bool& plan_bytes_same) const {
		size_t               at = 0;
		std::vector<uint8_t> plan_bytes;
		bool                 planned = false;
		for (const auto index: group.records) {
			LocalShaderWarmup::Record record;
			LocalShaderWarmup::Reader reader {p.inputs.records[index]};
			if (!LocalShaderWarmup::Visit(reader, record)) continue;
			std::vector<uint32_t> user_data(record.user_data_count);
			const auto            options = LocalShaderWarmup::Options(record, user_data);
			try {
				Common::RecoverableExitScope recoverable;
				auto translated = ShaderRecompiler::TranslateProgram(record.code, options);
				if (!planned) {
					const auto plan = ShaderRecompiler::IR::ExtractResourcePlan(translated.program, PrefetchBuildsLinear());
					planned         = ResourcePlanSerial::Save(plan, plan_bytes);
				}
				ShaderRecompiler::IR::CanonicalizeSpecialization(translated.program.info, record.specialization);
				auto       result = ShaderRecompiler::CompileProgram(std::move(translated), options, record.specialization,
				                                                     record.push_cursor);
				const auto info   = std::move(result.program).TakeCompiledInfo();
				if (at >= group.modules.size()) return Verdict::Different;
				const auto& kept = group.modules[at++];
				if (kept.spirv_words != result.spirv.size() ||
				    kept.spirv_hash != XXH3_64bits(result.spirv.data(), result.spirv.size() * sizeof(uint32_t)) ||
				    !ResourcePlanSerial::Same(kept.program, kept.specialization, info, record.specialization))
					return Verdict::Different;
				ShaderRecompiler::RecycleSpirv(std::move(result.spirv));
			} catch (const Common::RecoverableExit&) {
			}
		}
		if (at != group.modules.size()) return Verdict::Different;
		if (at == 0) return Verdict::Untranslated;
		if (planned != (group.plan_bytes != 0)) return Verdict::Different;
		if (planned) {
			std::vector<char>    packed(group.plan_bytes);
			std::vector<uint8_t> bytes(group.plan_raw);
			if (!LocalPlatform::ReadScratchFile(p.spill, group.plan_offset, packed.data(), packed.size()) ||
			    XXH3_64bits(packed.data(), packed.size()) != group.plan_hash || !ZstdUnpack(packed, bytes.data(), bytes.size()) ||
			    bytes.size() != plan_bytes.size())
				return Verdict::Different;
			// (Byte by byte too, told in the line only: the plan's structures have padding, whose bytes are anyone's.)
			plan_bytes_same = bytes == plan_bytes;
		}
		return Verdict::Same;
	}
	// The groups of the cache to translate again: at most `sample` of `count`, the first and the last among them.
	static std::vector<size_t> VerifyPicks(size_t count, size_t sample) {
		std::vector<size_t> picks;
		if (count == 0 || sample == 0) return picks;
		const size_t n = std::min(count, sample);
		for (size_t i = 0; i < n; ++i) picks.push_back(n == 1 ? 0 : i * (count - 1) / (n - 1));
		return picks;
	}
	void VerifyDiskCache(Prefetch& p) {
		if (!TranslatorKeyOn() || p.cache_loaded == 0) return;
		const auto build = ExecutableId();
		if (build.empty() || ReadCacheBuild() == build) return;
		const auto                    begin = std::chrono::steady_clock::now();
		std::vector<Prefetch::Group*> cached;
		for (const auto& group: p.groups)
			if (group->cached && !group->modules.empty()) cached.push_back(group.get());
		size_t same = 0, plans = 0;
		bool   different = false;
		for (const auto pick: VerifyPicks(cached.size(), VerifySample)) {
			if (p.stop.load(std::memory_order_relaxed)) return;
			bool       plan_bytes = false;
			const auto verdict    = VerifyGroup(p, *cached[pick], plan_bytes);
			if (verdict == Verdict::Different) {
				different = true;
				PipelineCacheLog("Shader prefetch cache: program 0x{:016x} translates otherwise with this build", cached[pick]->key.hash);
				break;
			}
			same++;
			plans += plan_bytes ? 1 : 0;
		}
		const auto ms = std::chrono::duration_cast<std::chrono::milliseconds>(std::chrono::steady_clock::now() - begin).count();
		if (!different) {
			WriteCacheBuild(build);
			PipelineCacheLog("Shader prefetch cache: another build's with the same translator ({}): {} programs translated again and "
			                 "compared, all the same ({} plans byte for byte) in {} ms: kept (KYTY_PREFETCH_TRADUCTOR=0: every build "
			                 "translates all again)",
			                 KYTY_TRANSLATOR_ID, same, plans, ms);
			return;
		}
		for (const auto& group: p.groups) {
			if (!group->cached) continue;
			group->modules.clear();
			group->plan_offset = group->plan_hash = 0;
			group->plan_bytes = group->plan_raw = 0;
			group->plan_linear_dropped          = false;
			group->cached                       = false;
			group->state.store(Prefetch::Pending, std::memory_order_relaxed);
		}
		p.cache_loaded = 0;
		disk.enabled.store(false, std::memory_order_relaxed); // (nothing added: made again next session)
		std::error_code error;
		std::filesystem::remove(PrefetchCachePath(".prefetch.idx"), error);
		std::filesystem::remove(PrefetchCachePath(".prefetch.build"), error);
		PipelineCacheLog("Shader prefetch cache: not this build's translations ({} the same before): every program translated "
		                 "again, the cache made again next session",
		                 same);
	}

	// The prefetch's groups listed for the same code and inputs taken as translated (its loader thread: the groups made,
	// no worker running yet; the warmup done). The number taken.
	size_t ApplyDiskCache(Prefetch& p) {
		for (auto& group: p.groups) group->inputs = GroupInputs(p, *group);
		size_t   loaded = 0;
		uint32_t malformed = 0;
		for (size_t at = disk.first_entry, next = at; at + sizeof(uint32_t) <= disk.entries_end; at = next) {
			uint32_t size = 0;
			(void)CacheGet(disk.index, at, size);
			next = at + size;
			const auto    entry = std::span(disk.index).subspan(at, size);
			size_t        read  = 0;
			uint32_t      count = 0;
			CachedProgram head;
			if (!DecodeHead(entry, read, disk.listed_end, head, count)) {
				malformed++;
				continue;
			}
			if (head.inputs == 0) continue; // (a warmup's record)
			const auto found = p.index.find(head.key);
			if (found == p.index.end()) continue; // (a program this session's inputs lack)
			auto& group = *found->second;
			if (group.source != head.source || group.code_words != head.code_words || group.inputs != head.inputs ||
			    group.state.load(std::memory_order_relaxed) != Prefetch::Pending)
				continue;
			std::vector<PrefetchedModule> modules;
			if (!DecodeModules(entry, read, disk.listed_end, count, modules)) {
				malformed++;
				continue;
			}
			group.plan_offset         = head.plan.offset;
			group.plan_bytes          = head.plan.bytes;
			group.plan_raw            = head.plan.raw;
			group.plan_hash           = head.plan.hash;
			group.plan_linear_dropped = head.plan.bytes != 0; // (made when the plan comes back: LoadSpilledPlan)
			group.modules             = std::move(modules);
			group.cached              = true;
			ShadersContador::g_disco.fetch_add(1, std::memory_order_relaxed); // (shcache)
			group.state.store(Prefetch::Done, std::memory_order_relaxed);
			loaded++;
		}
		PipelineCacheLog("Shader prefetch cache: {} of {} programs translated before{}", loaded, p.groups.size(),
		                 malformed != 0 ? fmt::format(" ({} entries unreadable)", malformed) : std::string());
		return loaded;
	}

	// The index out of memory, once the prefetch took its own (or none starts).
	void ReleaseDiskIndex() {
		std::lock_guard lock(disk.open_mutex);
		// (KYTY_RUTA: el precalentado por ruta lee de la cache de disco, solo lectura, las traducciones de lo que va a
		// hacer (TranslateRuta); el indice se queda, tal como se leyo.)
		if (keep_disk_index) {
			// (ram-emulador: lo que el indice ocupa mientras la ruta lo deja en memoria; ~48 bytes por entrada de by_key.)
			RamEmulador::Pon(RamEmulador::IndiceDisco, disk.index.capacity() + disk.by_key.size() * 48u);
			return;
		}
		std::vector<uint8_t>().swap(disk.index);
		std::unordered_multimap<size_t, std::pair<size_t, uint32_t>>().swap(disk.by_key);
		disk.first_entry = disk.entries_end = 0;
	}

	// Something from the cache read back damaged (translated again where it is used): the first time, its index is
	// removed, so that the next session makes the cache again, and nothing is added to it.
	static void DiskCacheDamaged(DiskCache& cache, const char* what, uint64_t hash) {
		if (cache.damaged.fetch_add(1, std::memory_order_relaxed) == 0) {
			// (A save under way keeps the file: the next session finds the damage again.)
			cache.enabled.store(false, std::memory_order_relaxed);
			std::error_code error;
			std::filesystem::remove(PrefetchCachePath(".prefetch.idx"), error);
		}
		if (cache.damaged.load(std::memory_order_relaxed) <= 8)
			PipelineCacheLog("Shader prefetch cache: {} of 0x{:016x} reads back damaged: translated again (the cache is made "
			                 "again next session)",
			                 what, hash);
	}

	// A cached module's SPIR-V read back from `file` as it was translated (false: damaged on the disk).
	static bool ReadCachedSpirv(uint64_t file, const PrefetchedModule& module, std::vector<uint32_t>& spirv) {
		spirv.resize(module.spirv_words);
		const auto bytes = spirv.size() * sizeof(uint32_t);
		if (module.spirv_bytes != 0) {
			std::vector<char> packed(module.spirv_bytes);
			if (!LocalPlatform::ReadScratchFile(file, module.spirv_offset, packed.data(), packed.size()) ||
			    !ZstdUnpack(packed, spirv.data(), bytes))
				return false;
		} else if (!LocalPlatform::ReadScratchFile(file, module.spirv_offset, spirv.data(), bytes)) {
			return false;
		}
		return XXH3_64bits(spirv.data(), bytes) == module.spirv_hash;
	}
	bool CachedModuleIntact(const PrefetchedModule& module) {
		std::vector<uint32_t> spirv;
		return ReadCachedSpirv(prefetch->spill, module, spirv);
	}

	// A plan the cache holds, read back and checked; `linear`: whether it had a linear SRT plan (left to the caller).
	static bool ReadDiskPlan(uint64_t file, const PlanPlace& place, ShaderRecompiler::IR::ResourcePlan& plan, bool& linear) {
		std::vector<char>    packed(place.bytes);
		std::vector<uint8_t> bytes(place.raw);
		return place.bytes != 0 && LocalPlatform::ReadScratchFile(file, place.offset, packed.data(), packed.size()) &&
		       XXH3_64bits(packed.data(), packed.size()) == place.hash && ZstdUnpack(packed, bytes.data(), bytes.size()) &&
		       ResourcePlanSerial::Load(bytes, plan, &linear);
	}

	// What the cache lists of a recorded input's program (its key and code): the plan of an entry, the modules of all (the
	// warmup's records' and the prefetch's groups').
	struct DiskProgram {
		PlanPlace                     plan;
		std::vector<PrefetchedModule> modules;
	};
	static DiskProgram FindDiskProgram(const DiskCache& cache, const ProgramKey& key, uint64_t source, uint64_t code_words) {
		DiskProgram found;
		const auto [first, last] = cache.by_key.equal_range(ProgramKeyHash {}(key));
		for (auto it = first; it != last; ++it) {
			const auto                    entry = std::span(cache.index).subspan(it->second.first, it->second.second);
			size_t                        at    = 0;
			uint32_t                      count = 0;
			CachedProgram                 head;
			std::vector<PrefetchedModule> modules;
			if (!DecodeHead(entry, at, cache.listed_end, head, count) || !(head.key == key) || head.source != source ||
			    head.code_words != code_words || !DecodeModules(entry, at, cache.listed_end, count, modules))
				continue;
			if (found.plan.bytes == 0) found.plan = head.plan;
			for (auto& module: modules) found.modules.push_back(std::move(module));
		}
		return found;
	}

	// Loads the inputs on a thread of its own, leaves out the programs the warmup holds (`warm`), and
	// starts the translation: first the programs of this PC's recorded play (`recorded`, the warmup's records when it
	// translated none) in the order they were first met, then the rest, the biggest first. A PC without recorded play
	// (`recorded` and `warm` empty: a new install) takes the release's instead (`released`, a recorded seed file; its
	// compute records made for `host_subgroup_size`).
	void StartPrefetch(std::filesystem::path path, std::string identity, std::vector<ProgramKey> warm,
	                   std::vector<std::vector<uint32_t>> recorded, std::filesystem::path released,
	                   uint32_t host_subgroup_size) {
		prefetch = std::make_unique<Prefetch>();
		prefetch_live.store(prefetch.get(), std::memory_order_release);
		prefetch->loader = std::thread([this, path = std::move(path), identity = std::move(identity),
		                                warm = std::move(warm), recorded = std::move(recorded),
		                                released = std::move(released), host_subgroup_size]() mutable {
			LocalPlatform::SetThreadName("Kyty.Prefetch");
			LocalPlatform::MakeBackgroundThread(std::getenv("KYTY_RENDER_CPUS"));
			auto&      p     = *prefetch;
			const auto begin = std::chrono::steady_clock::now();
			// The release's recorded play (other PCs' tours of every world and players' play: the release's
			// specialization hints, which precompile-windows.ps1 completes with this PC's seed file). A new install's prefetch
			// went biggest first and had not reached the level's programs when the game got there: entering 1-1, the render
			// thread translated ~490 programs (~1.1 s: a first frame of 1.1-1.2 s, 16-18 slow frames). Taken over now as
			// from a recording of its own: a first frame of 0.4 s, 9 slow frames, none translated there.
			bool from_release = false;
			if (recorded.empty() && warm.empty() && !released.empty()) {
				std::vector<std::vector<uint32_t>> pipelines;
				from_release = LocalShaderWarmup::Cache::ReadInputs(released, recorded, pipelines) && !recorded.empty();
				PipelineCacheLog("Shader prefetch: no recorded play on this PC: the release's {} {} ({} records)",
				                 from_release ? "from" : "could not be read from", Common::PathToString(released),
				                 recorded.size());
				if (!from_release) recorded.clear();
			}
			if (!std::filesystem::exists(path) || !p.inputs.Open(path, identity) || p.inputs.records.empty()) {
				PipelineCacheLog("Shader prefetch: no inputs for this GPU and driver in {} (precompile-windows.ps1 "
				                 "writes them){}", Common::PathToString(path), recorded.empty() ? "" : ": the recording's only");
				if (recorded.empty()) {
					ReleaseDiskIndex();
					prefetch_end.store(2, std::memory_order_release);
					return;
				}
				p.inputs.records.clear();
			}
			p.inputs.KeepRecordsOnly(); // (the records alone are read: the recipes go)
			const std::unordered_set<ProgramKey, ProgramKeyHash> skip(warm.begin(), warm.end());
			for (uint32_t i = 0; i < p.inputs.records.size() && !p.stop.load(std::memory_order_relaxed); ++i) {
				LocalShaderWarmup::Record record;
				LocalShaderWarmup::Reader reader {p.inputs.records[i]};
				if (!LocalShaderWarmup::Visit(reader, record) || !LocalShaderWarmup::ValidKey(record)) continue;
				ProgramKey key {record.stage, record.hash, record.user_data_count,
				                static_cast<uint32_t>(record.code.size()), record.static_key};
				if (skip.contains(key)) continue;
				auto [found, inserted] = p.index.try_emplace(key, nullptr);
				if (inserted) {
					auto& group      = *p.groups.emplace_back(std::make_unique<Prefetch::Group>());
					group.key        = std::move(key);
					group.source     = SourceDigest(record.code, record.back_code);
					group.code_words = record.code.size();
					found->second    = &group;
				}
				found->second->records.push_back(i);
			}
			// A PC with too little RAM to translate its recorded play at start-up (16 GB): the programs it needs while the
			// game starts and loads are among the first recorded (1,138 translated on the render thread at the laptop's
			// tutorial start, 13.8 s, 58% of them in the oldest tenth of the recording, all in it), and the biggest-first
			// order reached them minutes later (20K programs on 4 threads). The newest are the place played last, where the
			// save most likely is: oldest first, a 16 GB laptop walking 1-1 a minute after its HUD still translated 201
			// programs itself (2.4 s, up to 121 ms each), 177 of them in the newest tenth of its 11,492 records. So the
			// oldest and the newest alternately (RecordedRank, as the warmup's WarmOrder).
			// The recording's records the static inputs lack (play since the last precompile, or a warmup that stopped at its
			// budget before them: the inputs hold the seeds' guesses and the hints) are inputs too, each record once: those
			// the warmup did not translate, also of its programs (their other specializations: TakePrefetchedModules).
			uint32_t ranked = 0, added = 0;
			p.by_record.resize(recorded.size());
			for (uint32_t i = 0; i < recorded.size() && !p.stop.load(std::memory_order_relaxed); ++i) {
				LocalShaderWarmup::Record record;
				LocalShaderWarmup::Reader reader {recorded[i]};
				if (!LocalShaderWarmup::Visit(reader, record) || !LocalShaderWarmup::ValidKey(record)) continue;
				// The release's compute records hold one subgroup size for every GPU (the hints' default): this GPU's, as
				// the precompile takes them, else none of their programs is the one a dispatch looks up (on NVIDIA 9,974
				// of the release's 17,809 programs).
				if (from_release && record.stage == ShaderType::Compute &&
				    record.compute.host_subgroup_size != host_subgroup_size) {
					record.compute.host_subgroup_size = host_subgroup_size;
					BuildStageStaticKey(record.compute, record.static_key);
					LocalShaderWarmup::Writer writer;
					(void)LocalShaderWarmup::Visit(writer, record);
					recorded[i] = std::move(writer.words);
				}
				ProgramKey key {record.stage, record.hash, record.user_data_count,
				                static_cast<uint32_t>(record.code.size()), record.static_key};
				auto [found, inserted] = p.index.try_emplace(key, nullptr);
				if (inserted) {
					auto& group      = *p.groups.emplace_back(std::make_unique<Prefetch::Group>());
					group.key        = std::move(key);
					group.source     = SourceDigest(record.code, record.back_code);
					group.code_words = record.code.size();
					found->second    = &group;
				}
				auto& group    = *found->second;
				p.by_record[i] = &group;
				if (std::ranges::none_of(group.records, [&](uint32_t index) { return p.inputs.records[index] == recorded[i]; })) {
					group.records.push_back(static_cast<uint32_t>(p.inputs.records.size()));
					p.inputs.records.push_back(std::move(recorded[i]));
					added++;
				}
				if (group.recorded == UINT32_MAX) {
					// (The release's in its own order: its newest records are no place this PC played last.)
					group.recorded     = from_release ? i : RecordedRank(i, static_cast<uint32_t>(recorded.size()));
					group.first_record = i;
					ranked++;
				}
			}
			std::vector<std::vector<uint32_t>>().swap(recorded);
			std::ranges::stable_sort(p.groups, {}, [](const auto& group) {
				return std::pair {group->recorded, ~group->code_words};
			});
			// The shader cache's data file as the scratch file (else a temporary one), the groups it lists taken.
			if (const auto& cache = OpenDiskCache(identity, host_subgroup_size); cache.file != 0) {
				p.spill       = cache.file;
				p.spill_owned = false;
				p.spill_end.store(cache.end.load(std::memory_order_relaxed), std::memory_order_relaxed);
				p.cache_loaded = ApplyDiskCache(p);
				VerifyDiskCache(p); // (ram-23)
			}
			ReleaseDiskIndex();
			if (p.spill == 0) p.spill = LocalPlatform::OpenScratchFile();
			if (p.spill == 0) {
				PipelineCacheLog("Shader prefetch: no temporary file for the SPIR-V");
				prefetch_end.store(2, std::memory_order_release);
				return;
			}
			uint32_t threads = SpareThreads();
			// The recording's programs (the place played, what the game soon needs) on all of them, the rest (places not
			// played on this PC yet) on half: they ran into the play, on the other half of the render thread's core too.
			// Standing at 1-1 on an 8-core laptop, the render thread took 24.2-25.2 ms a frame beside 4 prefetch threads,
			// 21.6 ms beside 2 and 19.4 ms once the prefetch was done (all of it: 3.5 minutes on 4 threads, 5.5 on 2).
			// KYTY_SHADER_PREFETCH_THREADS: that many all along.
			p.gentle_threads = std::max(1u, threads / 2);
			if (const char* value = std::getenv("KYTY_SHADER_PREFETCH_THREADS"); value != nullptr && *value != '\0')
				p.gentle_threads = threads = std::clamp(static_cast<uint32_t>(std::strtoul(value, nullptr, 10)), 1u, 64u);
			// (The release's play orders the work alone: it names most of the game's programs, translated on the gentle
			// threads as without it.)
			p.recorded_groups = from_release ? 0
			                                 : static_cast<size_t>(std::ranges::count_if(p.groups, [](const auto& group) {
				                                   return group->recorded != UINT32_MAX;
			                                   }));
			{
				// (ram-emulador: los registros de entrada del prefetch, en memoria hasta que acaba de traducir.)
				uint64_t bytes = p.inputs.records.capacity() * sizeof(std::vector<uint32_t>);
				for (const auto& words: p.inputs.records) bytes += words.capacity() * sizeof(uint32_t);
				RamEmulador::Pon(RamEmulador::EntradasPrefetch, bytes);
				// (ram-23) Those of the programs the cache gave are read no more.
				for (const auto& group: p.groups)
					if (group->state.load(std::memory_order_relaxed) == Prefetch::Done) ReleaseInputs(p, *group);
			}
			PipelineCacheLog("Shader prefetch: {} programs ({} inputs, {} of them recorded play's; {} recorded first) to "
			                 "translate on {} threads ({} after the recorded ones), loaded in {} ms",
			                 p.groups.size(), p.inputs.records.size(), added, ranked, threads, p.gentle_threads,
			                 std::chrono::duration_cast<std::chrono::milliseconds>(std::chrono::steady_clock::now() - begin).count());
			p.ready.store(true, std::memory_order_release);
			// (Nothing spins while it translates beside the weave, until the "all" line: spin-gate.h's Quiet.)
			if (!p.groups.empty()) SpinGate::Quiet(SpinGate::QuietPrefetch, true);
			// (No program at all, every input the warmup's: no worker reaches the "all" line, so it is written here.)
			if (p.groups.empty()) {
				PipelineCacheLog("Shader prefetch: all 0 programs translated (every input the warmup's)");
				prefetch_end.store(1, std::memory_order_release);
			}
			for (uint32_t t = 0; t < threads; ++t) p.threads.emplace_back([this, t] { PrefetchWork(t); });
			// (KYTY_SHADER_FOLLOW_THREADS: that many helpers, 0 none.)
			uint32_t helpers = p.by_record.empty() ? 0 : 2;
			if (const char* value = std::getenv("KYTY_SHADER_FOLLOW_THREADS"); value != nullptr && *value != '\0')
				helpers = std::min(static_cast<uint32_t>(std::strtoul(value, nullptr, 10)), 16u);
			for (uint32_t t = 0; t < helpers; ++t) p.threads.emplace_back([this] { FollowWork(); });
		});
	}

	// The CPUs the game leaves to work beside it (the shader prefetch, a warmup beside the game): its loading keeps
	// about 12 threads busy (guest job threads, the GPU and recording threads), and threads beside them (on the other
	// half of a core) slow them however low their priority. An 8-core laptop (16 CPUs) with 8 prefetch threads took
	// 120+ s instead of 20 s to load 1-1 (start-up to the game 264-300 s; with 4: 107 s), and with a 16-thread warmup
	// showed the intro after 74-100 s instead of 24 s (2 threads); half the CPUs at most (a 32-CPU desktop keeps 16).
	static uint32_t SpareThreads() {
		const uint32_t cpus = BackgroundCpus(); // (bloques: las simuladas con KYTY_SIM_CPUS)
		return std::clamp(cpus > 12u ? cpus - 12u : 2u, 2u, std::max(2u, cpus / 2u));
	}

	// A recorded record's place in the prefetch's order: the oldest and the newest alternately (0, n-1, 1, n-2, ...).
	static uint32_t RecordedRank(uint32_t index, uint32_t count) {
		return index <= (count - 1) / 2 ? 2 * index : 2 * (count - 1 - index) + 1;
	}

	// (ram-23) A group's recorded inputs (its programs' code: ~208 MiB in all) out of memory once translated, not all at the
	// end: each record is one group's, read by its translation alone (RunGroup's owner), and by the loader before `ready`.
	// KYTY_PREFETCH_SUELTA=0: all at the end, as before.
	static void ReleaseInputs(Prefetch& p, const Prefetch::Group& group) {
		static const bool on = [] {
			const char* value = std::getenv("KYTY_PREFETCH_SUELTA");
			return value == nullptr || value[0] != '0';
		}();
		if (!on) return;
		uint64_t bytes = 0;
		for (const auto index: group.records) {
			auto& words = p.inputs.records[index];
			bytes += words.capacity() * sizeof(uint32_t);
			std::vector<uint32_t>().swap(words);
		}
		RamEmulador::Bytes()[RamEmulador::EntradasPrefetch].fetch_sub(bytes, std::memory_order_relaxed);
	}

	void PrefetchWork(uint32_t worker) {
		LocalPlatform::SetThreadName("Kyty.Prefetch");
		LocalPlatform::MakeBackgroundThread(std::getenv("KYTY_RENDER_CPUS"));
		auto& p = *prefetch;
		while (!p.stop.load(std::memory_order_relaxed)) {
			// The recorded programs after those the game met first.
			if (auto* group = p.Followed()) {
				if (RunGroup(p, *group)) p.followed.fetch_add(1, std::memory_order_relaxed);
				continue;
			}
			if (worker >= p.gentle_threads && p.next.load(std::memory_order_relaxed) >= p.recorded_groups) break;
			if (WaitForMemory(p)) continue; // (a program play just met first)
			const size_t n = p.next.fetch_add(1, std::memory_order_relaxed);
			if (n >= p.groups.size()) break;
			auto& group = *p.groups[n];
			(void)RunGroup(p, group);
			// (One a helper translates now is counted once it is done: the inputs it reads are freed after the last.)
			for (auto state = group.state.load(std::memory_order_acquire); state == Prefetch::Running;
			     state      = group.state.load(std::memory_order_acquire))
				group.state.wait(Prefetch::Running, std::memory_order_acquire);
			ReleaseInputs(p, group); // (ram-23: one the game translated itself; the others are empty already)
			if (p.finished.fetch_add(1, std::memory_order_relaxed) + 1 == p.groups.size()) {
				PipelineCacheLog("Shader prefetch: all {} programs translated ({} of them before: the prefetch cache), {} MiB "
				                 "of SPIR-V made ({} MiB compressed in the file)",
				                 p.groups.size(), p.cache_loaded, p.spirv_bytes.load(std::memory_order_relaxed) >> 20u,
				                 p.spill_end.load(std::memory_order_relaxed) >> 20u);
				SpinGate::Quiet(SpinGate::QuietPrefetch, false);
				if (!p.spill_owned) SaveDiskCache(disk, true);
				std::vector<std::vector<uint32_t>>().swap(p.inputs.records); // no longer read
				RamEmulador::Pon(RamEmulador::EntradasPrefetch, 0); // (ram-emulador)
				const auto mib = [&](PrefetchMemoryPart part) { return p.memory[part].load(std::memory_order_relaxed) >> 20u; };
				PipelineCacheLog("Shader prefetch memory (MiB): plan values {} memory infos {} other {} info {}, modules info {} "
				                 "table plans {} read plans {} bindings {} specializations {}, groups {}",
				                 mib(MemPlanValues), mib(MemPlanMemoryInfo), mib(MemPlanOther), mib(MemPlanInfo), mib(MemModuleInfo),
				                 mib(MemModuleTable), mib(MemModuleBda), mib(MemModuleBindings), mib(MemModuleSpecialization),
				                 mib(MemGroup));
				PipelineCacheLog("Shader prefetch: {} plans in the temporary file ({} MiB compressed); the linear SRT plans "
				                 "of {} made at their programs' first use",
				                 p.spilled_plans.load(std::memory_order_relaxed),
				                 p.spilled_plan_bytes.load(std::memory_order_relaxed) >> 20u,
				                 p.dropped_linear.load(std::memory_order_relaxed));
				prefetch_end.store(1, std::memory_order_release);
			}
		}
	}

	// While the PC has less physical memory left than KYTY_PREFETCH_MIN_AVAIL_MB (default 1024 MiB), the prefetch makes
	// none of the programs play has not met (they are for later): its translations, SPIR-V and plan file add to the paging
	// the PC is doing then, the game loading beside it on 16 GB (issue #50: a bug check 0x1A in a protection change of the
	// game's memory, while a level loaded with the prefetch translating 20,000 programs). True when one play met came up.
	static bool WaitForMemory(Prefetch& p) {
		static const uint64_t minimum = [] {
			const char* value = std::getenv("KYTY_PREFETCH_MIN_AVAIL_MB");
			return (value != nullptr && *value != '\0' ? std::strtoull(value, nullptr, 10) : uint64_t {1024}) << 20u;
		}();
		static std::atomic<uint32_t> reports {0};
		bool                         waited = false;
		while (!p.stop.load(std::memory_order_relaxed)) {
			const uint64_t available = LocalPlatform::AvailablePhysicalMemory();
			if (available == 0 || available >= minimum) break;
			if (!waited && reports.fetch_add(1, std::memory_order_relaxed) < 8)
				PipelineCacheLog("Shader prefetch: waits, {} MiB of physical memory left (below {} MiB)", available >> 20u,
				                 minimum >> 20u);
			waited = true;
			if (p.Followed() != nullptr) return true;
			std::this_thread::sleep_for(std::chrono::milliseconds(250));
		}
		return false;
	}

	// The group translated here unless another thread took it.
	bool RunGroup(Prefetch& p, Prefetch::Group& group) {
		auto expected = static_cast<uint8_t>(Prefetch::Pending);
		if (!group.state.compare_exchange_strong(expected, Prefetch::Running, std::memory_order_acq_rel)) return false;
		PrefetchTranslate(group);
		ReleaseInputs(p, group); // (ram-23)
		AddGroupMemory(p, group);
		SpillPlan(p, group);
		NotePrefetchCache(group);
		group.state.store(Prefetch::Done, std::memory_order_release);
		group.state.notify_all();
		return true;
	}

	// A translated group's entry in the shader cache (before the group is done: the game takes its modules after that),
	// unless its plan stays in memory (a write failed); the index gets it at the next save.
	void NotePrefetchCache(const Prefetch::Group& group) {
		if (prefetch->spill_owned || !disk.enabled.load(std::memory_order_relaxed) || (group.plan && group.plan_bytes == 0))
			return;
		std::vector<uint8_t> entry;
		EncodeHead(entry, group.key, group.source, group.code_words, group.inputs,
		           {group.plan_offset, group.plan_hash, group.plan_bytes, group.plan_raw},
		           static_cast<uint32_t>(group.modules.size()));
		for (const auto& module: group.modules)
			if (!EncodeModule(entry, module.program, module.specialization, module)) return; // (translated again)
		NoteDiskEntry(disk, std::move(entry));
	}

	// A helper of the prefetch: idle but for the windows of programs play just met (Follow), which it translates beside
	// the workers (each busy with a program of its own, up to ~100 ms) and the render thread meeting them.
	void FollowWork() {
		LocalPlatform::SetThreadName("Kyty.Follow");
		LocalPlatform::MakeBackgroundThread(std::getenv("KYTY_RENDER_CPUS"));
		auto& p = *prefetch;
		while (!p.stop.load(std::memory_order_relaxed) && p.finished.load(std::memory_order_relaxed) < p.groups.size()) {
			uint64_t seen = 0;
			if (auto* group = p.Followed(&seen)) {
				if (RunGroup(p, *group)) p.followed.fetch_add(1, std::memory_order_relaxed);
				continue;
			}
			std::unique_lock lock(p.follow_mutex);
			p.follow_cv.wait_for(lock, std::chrono::milliseconds(250),
			                     [&] { return p.stop.load(std::memory_order_relaxed) || p.generation != seen; });
		}
	}

	// The group's plan to the scratch file (KYTY_PLAN_SPILL=0 keeps it in memory): 20K plans were ~2.5 GB of RAM.
	static bool PlanSpillEnabled() {
		static const bool enabled = [] {
			const char* value = std::getenv("KYTY_PLAN_SPILL");
			return value == nullptr || std::string_view(value) != "0";
		}();
		return enabled;
	}
	// Whether a spilled plan's linear SRT plan stays in memory (KYTY_PREFETCH_LINEAR=1|0; default: not with 16 GiB or
	// less for the emulator, LocalPlatform::EmulatorMemory). Kept, it is ready the moment the game first uses the
	// program; but the prefetch translates every
	// program of the game and a session uses few of them: 16 GB simulated, 1-1 for 6 min, 21,785 prefetched, ~1,000
	// taken, and the kept plans' nodes were the heap's largest part (~300 MB; their code stays in the JIT arena for the
	// session too). Not kept, the prefetch does not make it: LoadSpilledPlan does when the plan comes back, ~0.4 ms of
	// the render thread's each.
	static bool PrefetchKeepsLinear() {
		static const bool keeps = [] {
			const char* value = std::getenv("KYTY_PREFETCH_LINEAR");
			if (value != nullptr && *value != '\0') return *value != '0';
			const auto ram = LocalPlatform::EmulatorMemory();
			return ram == 0 || ram > (uint64_t {16} << 30u);
		}();
		return keeps;
	}
	// Whether PrefetchTranslate makes the plans' linear SRT plans: not where they would leave memory with the plans.
	static bool PrefetchBuildsLinear() { return PrefetchKeepsLinear() || !PlanSpillEnabled(); }
	void SpillPlan(Prefetch& p, Prefetch::Group& group) {
		if (!group.plan || !PlanSpillEnabled()) return;
		// (A plan that stays in memory after all gets the linear SRT plan PrefetchTranslate left out.)
		if (!WritePlan(p, group) && !PrefetchBuildsLinear() && !group.plan->linear_srt)
			ShaderRecompiler::IR::BuildLinearSrtPlan(*group.plan);
	}
	// [traductor-id: principio]
	bool WritePlan(Prefetch& p, Prefetch::Group& group) {
		std::vector<uint8_t> bytes;
		if (!ResourcePlanSerial::Save(*group.plan, bytes) || bytes.size() > UINT32_MAX) return false;
		const auto packed = ZstdPack(bytes.data(), bytes.size());
		if (packed.empty()) return false;
		const auto packed_size = packed.size();
		const auto offset      = p.spill_end.fetch_add(packed_size, std::memory_order_relaxed);
		if (!LocalPlatform::WriteScratchFile(p.spill, offset, packed.data(), packed_size)) return false;
		group.plan_offset = offset;
		group.plan_bytes  = static_cast<uint32_t>(packed_size);
		group.plan_raw    = static_cast<uint32_t>(bytes.size());
		group.plan_hash   = XXH3_64bits(packed.data(), packed_size);
		group.plan_linear = std::move(group.plan->linear_srt); // (made from the plan alone: no reference into it)
		if (!PrefetchBuildsLinear()) {
			group.plan_linear_dropped = true; // (made when the plan comes back: LoadSpilledPlan)
			p.dropped_linear.fetch_add(1, std::memory_order_relaxed);
		}
		group.plan.reset();
		p.spilled_plans.fetch_add(1, std::memory_order_relaxed);
		p.spilled_plan_bytes.fetch_add(packed_size, std::memory_order_relaxed);
		return true;
	}
	// [traductor-id: fin]
	// The plan SpillPlan wrote, back in the group (render thread, the group taken over); false when it cannot be read.
	bool LoadSpilledPlan(Prefetch::Group& group) {
		if (group.plan || group.plan_bytes == 0) return group.plan != nullptr;
		const auto begin = std::chrono::steady_clock::now();
		std::vector<char>    packed(group.plan_bytes);
		std::vector<uint8_t> bytes(group.plan_raw);
		// (The hash: a plan from the prefetch cache that the disk damaged is translated again.)
		if (!LocalPlatform::ReadScratchFile(prefetch->spill, group.plan_offset, packed.data(), packed.size()) ||
		    (group.plan_hash != 0 && XXH3_64bits(packed.data(), packed.size()) != group.plan_hash) ||
		    !ZstdUnpack(packed, bytes.data(), bytes.size())) {
			if (group.cached) DiskCacheDamaged(disk, "the plan", group.key.hash);
			return false;
		}
		const auto read = std::chrono::steady_clock::now();
		ShaderRecompiler::IR::ResourcePlan plan;
		bool                               linear = false;
		if (!ResourcePlanSerial::Load(bytes, plan, &linear)) return false;
		const auto values = std::chrono::steady_clock::now();
		if (group.plan_linear_dropped) {
			// (Left out by PrefetchTranslate: made now as ExtractResourcePlan ends, from the plan alone; a plan it fails
			// for stays with the interpreter.)
			ShaderRecompiler::IR::BuildLinearSrtPlan(plan);
		} else {
			if (linear != (group.plan_linear != nullptr)) return false;
			plan.linear_srt = std::move(group.plan_linear);
		}
		group.plan = std::make_unique<ShaderRecompiler::IR::ResourcePlan>(std::move(plan));
		const auto end = std::chrono::steady_clock::now();
		prefetch->plan_read_ms += std::chrono::duration<double, std::milli>(read - begin).count();
		prefetch->plan_values_ms += std::chrono::duration<double, std::milli>(values - read).count();
		prefetch->plan_linear_ms += std::chrono::duration<double, std::milli>(end - values).count();
		const double ms = std::chrono::duration<double, std::milli>(end - begin).count();
		prefetch->plans_loaded++;
		prefetch->plan_load_ms += ms;
		prefetch->plan_load_max_ms = std::max(prefetch->plan_load_max_ms, ms);
		if (std::has_single_bit(prefetch->plans_loaded) && prefetch->plans_loaded >= 64)
			PipelineCacheLog("Shader prefetch: {} plans loaded back from the temporary file in {:.1f} ms (at most {:.2f} ms; "
			                 "read {:.1f}, values {:.1f}, linear SRT {:.1f})",
			                 prefetch->plans_loaded, prefetch->plan_load_ms, prefetch->plan_load_max_ms, prefetch->plan_read_ms,
			                 prefetch->plan_values_ms, prefetch->plan_linear_ms);
		return true;
	}

	// What PrepareWarmJob does for a recorded input, for each of the program's.
	// [traductor-id: principio]
	void PrefetchTranslate(Prefetch::Group& group) {
		auto& p = *prefetch;
		for (const auto index: group.records) {
			LocalShaderWarmup::Record record;
			LocalShaderWarmup::Reader reader {p.inputs.records[index]};
			if (!LocalShaderWarmup::Visit(reader, record)) continue;
			std::vector<uint32_t> user_data(record.user_data_count);
			const auto            options = LocalShaderWarmup::Options(record, user_data);
			try {
				// Inputs the recompiler rejects (code the game never runs) are left out, as the precompile did.
				Common::RecoverableExitScope recoverable;
				auto translated = ShaderRecompiler::TranslateProgram(record.code, options);
				if (!group.plan)
					group.plan = std::make_unique<ShaderRecompiler::IR::ResourcePlan>(
					    ShaderRecompiler::IR::ExtractResourcePlan(translated.program, PrefetchBuildsLinear()));
				ShaderRecompiler::IR::CanonicalizeSpecialization(translated.program.info, record.specialization);
				auto result = ShaderRecompiler::CompileProgram(std::move(translated), options, record.specialization,
				                                               record.push_cursor);
				// Compressed (a fifth of the bytes): the file of a whole game's SPIR-V (4.5 GB) is kept in memory by the
				// system as a temporary file, which an 8 GB-GPU laptop with 32 GB of RAM did not have to spare.
				const auto  bytes      = result.spirv.size() * sizeof(uint32_t);
				const auto  packed     = ZstdPack(result.spirv.data(), bytes);
				const bool  compressed = !packed.empty() && packed.size() < bytes;
				const void* data       = compressed ? static_cast<const void*>(packed.data()) : result.spirv.data();
				const auto  stored     = compressed ? packed.size() : bytes;
				const auto  offset      = p.spill_end.fetch_add(stored, std::memory_order_relaxed);
				p.spirv_bytes.fetch_add(bytes, std::memory_order_relaxed);
				if (!LocalPlatform::WriteScratchFile(p.spill, offset, data, stored)) continue;
				group.modules.push_back({std::move(record.specialization), std::move(result.program).TakeCompiledInfo(),
				                         offset, result.spirv.size(), compressed ? stored : 0,
				                         XXH3_64bits(result.spirv.data(), bytes)});
				ShaderRecompiler::RecycleSpirv(std::move(result.spirv));
			} catch (const Common::RecoverableExit&) {
			}
		}
	}
	// [traductor-id: fin]

	// The prefetched translation of the program `lookup_key` names, met for the first time: taken over
	// once done (waiting for it when a worker translates it now), else null and left to the caller.
	// (`adopt_only`: a worker's adopt-only lookup (TableWorkerEntry, mode 4), Get's own gate; false on every other lookup.)
	Prefetch::Group* PrefetchedGroup(const ShaderParams& params, bool adopt_only = false) {
		if (prefetch == nullptr || !prefetch->ready.load(std::memory_order_acquire)) return nullptr;
		const auto found = prefetch->index.find(lookup_key);
		if (found == prefetch->index.end()) return nullptr;
		auto& group = *found->second;
		// (A worker's adopt-only lookup: a group not done yet is left to the GPU thread's lookup, which claims or waits.)
		if (adopt_only && group.state.load(std::memory_order_acquire) != Prefetch::Done) return nullptr;
		prefetch->Follow(group.first_record);
		auto state = group.state.load(std::memory_order_acquire);
		if (state == Prefetch::Pending &&
		    group.state.compare_exchange_strong(state, Prefetch::Taken, std::memory_order_acq_rel)) {
			prefetch->claimed++;
			return nullptr;
		}
		for (; state == Prefetch::Running; state = group.state.load(std::memory_order_acquire))
			group.state.wait(Prefetch::Running, std::memory_order_acquire);
		if (state != Prefetch::Done || group.source != SourceDigest(params.code, params.back_code) || !LoadSpilledPlan(group))
			return nullptr;
		group.state.store(Prefetch::Taken, std::memory_order_relaxed);
		prefetch->adopted++;
		return &group;
	}
	// (An adopt-only lookup: a group PrefetchedGroup took whose plan then did not materialize for the worker's draw (a failed
	// evaluation, a guest word it could not read) goes back to Done, under m_mutex as it was taken; nothing of it was moved
	// (its plan only loaded), so the in-order lookup takes it over as it would have.)
	void ReturnPrefetchedGroup(Prefetch::Group& group) {
		group.state.store(Prefetch::Done, std::memory_order_release);
		prefetch->adopted--;
	}

	// The prefetched translations of a program the warmup already holds (the recording's records it did not translate:
	// the program's other specializations) join its modules, once the prefetch's worker is done with them (pending or
	// running: left to it, the caller translates); false when none came.
	bool TakePrefetchedModules(SourceEntry& source, const ShaderParams& params) {
		if (prefetch == nullptr || !prefetch->ready.load(std::memory_order_acquire)) return false;
		const auto found = prefetch->index.find(lookup_key);
		if (found == prefetch->index.end()) return false;
		auto& group = *found->second;
		auto  state = static_cast<uint8_t>(Prefetch::Done);
		if (group.source != SourceDigest(params.code, params.back_code)) return false;
		if (!group.state.compare_exchange_strong(state, Prefetch::Taken, std::memory_order_acq_rel)) {
			prefetch->take_early += state != Prefetch::Taken;
			return false;
		}
		prefetch->taken++;
		for (auto& module: group.modules) source.prefetched.push_back(std::move(module));
		group.modules.clear();
		return !source.prefetched.empty();
	}

	// A prefetched module of the source compiled with the specialization a translation would compile
	// here (portable formats, see Get) and a push data start the cursor allows: its permutation.
	const Permutation* AdoptPrefetchedModule(SourceEntry& source, const ShaderRecompiler::CompileOptions& options,
	                                         ShaderRecompiler::IR::ResourceSpecialization& specialization,
	                                         uint32_t push_data_cursor) {
		if (source.prefetched.empty() || prefetch == nullptr) return nullptr;
		auto compiled = specialization;
		(void)ShaderRecompiler::IR::PortableFormats(source.resource_plan.info, compiled);
		// The exact specialization first (a module of the recording's records: they hold the exact one, as the warmup
		// compiles them), then the portable one (the static inputs': the precompile's modules).
		const auto with = [&](const ShaderRecompiler::IR::ResourceSpecialization& wanted) {
			return std::ranges::find_if(source.prefetched, [&](const PrefetchedModule& candidate) {
				const auto& layout = candidate.program.bindings;
				return candidate.specialization == wanted &&
				       layout.push_data_start_dword ==
				           ShaderRecompiler::IR::PushData::StartFor(push_data_cursor, layout.ShaderDataDwords());
			});
		};
		auto module = with(specialization);
		if (module == source.prefetched.end()) module = with(compiled);
		if (module == source.prefetched.end()) return nullptr;
		if (module->cached && !CachedModuleIntact(*module)) {
			DiskCacheDamaged(disk, "a module", options.shader_hash);
			source.prefetched.erase(module);
			return nullptr;
		}
		if (const auto stored = CreateModuleInPlace(options, *module)) {
			source.permutations.push_back(
			    ModulePermutation(options, {}, std::move(module->program), std::move(specialization), stored));
			CountPermutations(options.stage, 1);
			source.prefetched.erase(module);
			prefetch->adopted_modules++;
			return &source.permutations.back();
		}
		std::vector<uint32_t> spirv(module->spirv_words);
		const auto            bytes = spirv.size() * sizeof(uint32_t);
		if (module->spirv_bytes != 0) {
			std::vector<char> packed(module->spirv_bytes);
			if (!LocalPlatform::ReadScratchFile(prefetch->spill, module->spirv_offset, packed.data(), packed.size()) ||
			    !ZstdUnpack(packed, spirv.data(), bytes))
				return nullptr;
		} else if (!LocalPlatform::ReadScratchFile(prefetch->spill, module->spirv_offset, spirv.data(), bytes)) {
			return nullptr;
		}
		source.permutations.push_back(
		    ModulePermutation(options, spirv, std::move(module->program), std::move(specialization)));
		CountPermutations(options.stage, 1);
		source.prefetched.erase(module);
		prefetch->adopted_modules++;
		return &source.permutations.back();
	}

	static constexpr std::size_t MaxStaticKeyWords = 13 + ShaderVertexInputInfo::RES_MAX * 13;

	Permutation CompilePermutation(const ShaderParams&                          params,
	                               const ShaderRecompiler::CompileOptions&      options,
	                               ShaderRecompiler::TranslateResult            translated,
	                               ShaderRecompiler::IR::ResourceSpecialization specialization,
	                               uint32_t push_data_start_dword) {
		auto result = ShaderRecompiler::CompileProgram(std::move(translated), options,
		                                               specialization, push_data_start_dword);
		return FinishPermutation(params, options, std::move(result), std::move(specialization));
	}

	// The device half of CompilePermutation.
	Permutation FinishPermutation(const ShaderParams& params, const ShaderRecompiler::CompileOptions& options,
	                              ShaderRecompiler::CompileResult              result,
	                              ShaderRecompiler::IR::ResourceSpecialization specialization) {
		auto info = std::move(result.program).TakeCompiledInfo();
		return FinishPermutation(params, options, result, std::move(info), std::move(specialization));
	}

	// On the worker that compiled `result`: its compiled info, and its IR freed there. Both walk every instruction
	// of the program (the BDA read plan, the destructors), up to ~0.2 s for the largest shaders, which the render
	// thread paid when it published a worker's permutation.
	static ShaderRecompiler::IR::CompiledShaderInfo TakeOnWorker(ShaderRecompiler::CompileResult& result) {
		auto                        info = std::move(result.program).TakeCompiledInfo();
		[[maybe_unused]] const auto ir   = std::move(result.program);
		return info;
	}

	// The device half of CompilePermutation for a result whose info TakeOnWorker took (the SPIR-V and the module
	// may come from a worker).
	Permutation FinishPermutation(const ShaderParams& params, const ShaderRecompiler::CompileOptions& options,
	                              const ShaderRecompiler::CompileResult&       result,
	                              ShaderRecompiler::IR::CompiledShaderInfo     info,
	                              ShaderRecompiler::IR::ResourceSpecialization specialization,
	                              vk::ShaderModule                             module = nullptr) {
		DumpShaderOriginal(StageName(options.stage), options.shader_hash, params.code, result.decoded_dump);
		auto permutation = ModulePermutation(options, result.spirv, std::move(info), std::move(specialization), module);
		if (options.dump_ir) {
			if (!options.early_dump) {
				LOGF("%s decoded RDNA2:\n%s", options.dump_label, result.decoded_dump.c_str());
				LOGF("%s IR:\n%s", options.dump_label, result.ir_dump.c_str());
			}
			LOGF("%s SPIR-V words=%" PRIu64 " wave_size=%u\n", options.dump_label,
			     static_cast<uint64_t>(result.spirv.size()), options.wave_size);
		}
		return permutation;
	}

	static const char* StageName(ShaderType stage) {
		const char* name = nullptr;
		switch (stage) {
			case ShaderType::Vertex: name = "vs"; break;
			case ShaderType::Mesh: name = "ms"; break;
			case ShaderType::Pixel: name = "ps"; break;
			case ShaderType::Compute: name = "cs"; break;
			default: EXIT("invalid pipeline shader stage\n");
		}
		return name;
	}

	// The shader module of a program's SPIR-V, on any thread (a compile worker makes a table mode program's).
	static vk::ShaderModule CreateModule(vk::Device device, const ShaderRecompiler::CompileOptions& options,
	                                     const std::vector<uint32_t>& spirv) {
		const char* stage_name = StageName(options.stage);
		if (!ValidateShaderSpirv(options.dump_label, options.shader_hash, spirv)) {
			DumpShaderSpirv(stage_name, options.shader_hash, spirv);
			EXIT("%s failed hash=0x%016" PRIx64 ": SPIR-V validation failed\n", options.dump_label,
			     options.shader_hash);
		}
		DumpShaderSpirv(stage_name, options.shader_hash, spirv);
		// With the slow-call log: each module's SPIR-V (what the driver and static caches are keyed by).
		if (SlowLog::Threshold() > 0.0) {
			std::printf("MODULE %s hash=0x%016llx spirv=%016llx\n", stage_name,
			            static_cast<unsigned long long>(options.shader_hash),
			            static_cast<unsigned long long>(XXH3_64bits(spirv.data(), spirv.size() * sizeof(uint32_t))));
		}

		// (The store's, where pipelines take SPIR-V inline: moduleStore.h.)
		vk::ShaderModule module = ModuleStore::Add(spirv);
		const bool       stored = module != nullptr;
		if (!stored) {
			vk::ShaderModuleCreateInfo create_info {};
			create_info.codeSize = spirv.size() * sizeof(uint32_t);
			create_info.pCode    = spirv.data();
			RequireVulkanSuccess(device.createShaderModule(&create_info, nullptr, &module),
			                     "create recompiled shader module");
			EXIT_IF(module == nullptr);
		}
		LiveCounters::g_shader_modules.fetch_add(1, std::memory_order_relaxed);
		if (ModuleSpirvHashesRecorded()) {
			NotePipelineKeyModule(module, options.shader_hash, XXH3_64bits(spirv.data(), spirv.size() * sizeof(uint32_t)),
			                      spirv.size() * sizeof(uint32_t));
		}
		if (!stored) SetVulkanObjectNameF(device, module, "Kyty.Shader.{}[0x{:016x}]", stage_name, options.shader_hash);
		return module;
	}

	// CreateModule for SPIR-V a file holds (the prefetch's, the shader cache's): a stored module of it there (no copy), or
	// null (the store is off; the SPIR-V validated or dumped here).
	static vk::ShaderModule StoredModule(uint64_t file, const ShaderRecompiler::CompileOptions& options,
	                                     const PrefetchedModule& place) {
		if (Config::ShaderValidationEnabled() || Config::GraphicsDebugDumpEnabled() || DumpWanted(options.shader_hash) ||
		    place.spirv_words > UINT32_MAX)
			return nullptr;
		const auto bytes  = place.spirv_words * sizeof(uint32_t);
		const auto module = ModuleStore::AddFrom(file, place.spirv_offset,
		                                         static_cast<uint32_t>(place.spirv_bytes != 0 ? place.spirv_bytes : bytes),
		                                         static_cast<uint32_t>(place.spirv_words), place.spirv_bytes != 0);
		if (module == nullptr) return nullptr;
		if (SlowLog::Threshold() > 0.0) {
			std::printf("MODULE %s hash=0x%016llx spirv=%016llx\n", StageName(options.stage),
			            static_cast<unsigned long long>(options.shader_hash),
			            static_cast<unsigned long long>(place.spirv_hash));
		}
		LiveCounters::g_shader_modules.fetch_add(1, std::memory_order_relaxed);
		if (ModuleSpirvHashesRecorded()) NotePipelineKeyModule(module, options.shader_hash, place.spirv_hash, bytes);
		return module;
	}
	vk::ShaderModule CreateModuleInPlace(const ShaderRecompiler::CompileOptions& options, const PrefetchedModule& prefetched) {
		const auto module = StoredModule(prefetch->spill, options, prefetched);
		if (module != nullptr) prefetch->spill_in_store.store(true, std::memory_order_relaxed);
		return module;
	}

	// A program's permutation and its shader module (`module`: made already, else here); its SPIR-V translated here,
	// by a warmup worker, the prefetch or a compile worker.
	Permutation ModulePermutation(const ShaderRecompiler::CompileOptions& options, const std::vector<uint32_t>& spirv,
	                              ShaderRecompiler::IR::CompiledShaderInfo     program,
	                              ShaderRecompiler::IR::ResourceSpecialization specialization,
	                              vk::ShaderModule                             module = nullptr) {
		if (module == nullptr) module = CreateModule(device, options, spirv);
		return {
		    .specialization = std::move(specialization),
		    .program        = std::move(program),
		    .handle         = {.id = ++next_shader_id, .module = module},
		};
	}

	// The warmup record of a permutation Get makes (or finds unrecorded): one builder, so both hold the same fields.
	template <typename InputInfo>
	void FillRecord(LocalShaderWarmup::Record& record, ShaderType stage, const ShaderParams& params, const InputInfo& input_info,
	                uint32_t push_data_cursor, const ShaderRecompiler::IR::ResourceSpecialization& specialization) const {
		record.stage           = stage;
		record.hash            = params.hash;
		record.user_data_count = static_cast<uint32_t>(params.user_data.size());
		record.push_cursor     = push_data_cursor;
		record.static_key      = lookup_key.static_state;
		record.code.assign(params.code.begin(), params.code.end());
		record.back_code.assign(params.back_code.begin(), params.back_code.end());
		record.specialization = specialization;
		if constexpr (std::is_same_v<InputInfo, ShaderVertexInputInfo>) record.vertex = input_info;
		else if constexpr (std::is_same_v<InputInfo, ShaderPixelInputInfo>) record.pixel = input_info;
		else record.compute = input_info;
	}
	// (Mode 4, TableWorkerEntry) A permutation a worker's adopt-only lookup adopted is not recorded there (its segment may
	// never commit; its inputs are the worker's). Its shader id waits here, and it is recorded once, by the first of:
	// - a lookup that is not find-only and finds it (RecordFound, at Get's two finds): the lookup that would have adopted it
	//   and called warmup.Add in order; the record is made from that lookup's own inputs (its push cursor, input info, static
	//   key, and the permutation's specialization, which the find matched) at its place in the stream;
	// - the commit of a worker entry resting on it (RecordMet, from the entry's own lookup's record, t_met_records);
	// - the warmup beside the game meeting it for a record of the file first (TranslateWarmup): the record's index, as when
	//   the warmup makes the permutation before the game's lookup.
	// One none meets stays unrecorded, as in order (no in-order lookup made it). Under m_mutex. Empty unless a worker adopted
	// (mode 0: always empty, Get's finds test only that).
	std::unordered_set<uint64_t> unrecorded;
	// The records this thread's find-only or adopt-only lookups would make of the unrecorded permutations they meet, from
	// their own inputs (the push cursor, input info, static key of this lookup and the permutation's specialization, which its
	// find matched or its adoption made), in t_adopt_ids' order: what the in-order lookup of the same draw records
	// (FillRecord, as there). Taken by PipelineCache::TakeAdoptedRecords.
	static inline thread_local std::array<LocalShaderWarmup::Record, 2> t_met_records {};
	static inline thread_local std::array<bool, 2>                      t_met_made {};
	// (A find-only or adopt-only lookup met unrecorded permutation `id`: noted for its caller, with its record if asked.)
	template <typename InputInfo>
	void NoteMet(uint64_t id, ShaderType stage, const ShaderParams& params, const InputInfo& input_info, uint32_t push_data_cursor,
	             const ShaderRecompiler::IR::ResourceSpecialization& specialization) {
		const auto n = PipelineCache::t_adopt_ids_n;
		if (n >= PipelineCache::t_adopt_ids.size()) return;
		PipelineCache::t_adopt_ids[n] = id;
		// (Not where the code was not copied before the lock (params.code_unread: `code` is the guest's span, which may fault
		// here under m_mutex, or hold bytes not yet in order): no record, so no entry.)
		t_met_made[n] = PipelineCache::t_adopt_records && warmup.Enabled() && !params.code_unread;
		if (t_met_made[n]) {
			t_met_records[n] = {};
			FillRecord(t_met_records[n], stage, params, input_info, push_data_cursor, specialization);
		}
		PipelineCache::t_adopt_ids_n = n + 1;
	}
	// (At the commit of an entry resting on it: recorded with the entry's own record, unless something recorded it since.)
	void RecordMet(uint64_t id, LocalShaderWarmup::Record& record) {
		if (unrecorded.erase(id) == 0) return;
		const auto index = warmup.Add(record);
		if (index != LocalShaderWarmup::NoShader) recorded_programs[id] = index;
	}
	template <typename InputInfo>
	void RecordFound(const Permutation& found, ShaderType stage, const ShaderParams& params, const InputInfo& input_info,
	                 uint32_t push_data_cursor) {
		const auto it = unrecorded.find(found.handle.id);
		if (it == unrecorded.end()) return;
		// (A find-only lookup, a worker's: not recorded there; its caller learns it met one.)
		if (PipelineCache::g_find_only_users.load(std::memory_order_relaxed) != 0 && PipelineCache::t_find_only) {
			NoteMet(found.handle.id, stage, params, input_info, push_data_cursor, found.specialization);
			return;
		}
		unrecorded.erase(it);
		LocalShaderWarmup::Record record;
		FillRecord(record, stage, params, input_info, push_data_cursor, found.specialization);
		const auto index = warmup.Add(record);
		if (index != LocalShaderWarmup::NoShader) recorded_programs[found.handle.id] = index;
	}

	// KYTY_SPEC_PIPECACHE_SPLIT (Get's translation on the GPU thread, normal mode; `split` held by this thread, the
	// specialization of a known program materialized under it): the program built with `split` released, as the locked
	// build makes it: TranslateProgram; for a new program its plan (ExtractResourcePlan) and its materialization over this
	// lookup's runtime; the portable choice (PortableFormats, a known program's plan read under the lock first);
	// CompileProgram, the shader module (CreateModule) and the compiled info (TakeOnWorker), as a table job makes them on a
	// worker. Then `split` taken again (also when the build throws), and the result published where the locked build puts
	// it, unless another thread's publish came first:
	// - a known program (still the same entry, found again by its address: nothing erases it while `split` is released.
	//   The one erase or retire of a program entry is a lookup's warm-code compare, the GPU thread's or a worker's
	//   (any lookup not find-only), and it takes only an entry holding warm code; `known` holds none, as this lookup's own
	//   compare before cleared it (or erased the entry: then no `known`), and warm code is set only on an entry the warmup
	//   makes new. The map's nodes do not move) holding a permutation of this specialization and cursor now: that one is
	//   taken, as this lookup's find would take it after that publish (its record as there), and this module destroyed;
	// - a new program another thread made meanwhile (the warmup beside the game): this build dropped and the lookup made
	//   again, locked throughout;
	// - else this permutation published (FinishPermutation: its program id the next, taken under the lock at the publish,
	//   so a dropped build takes none; the portable module under the exact specialization, as the locked build). Get
	//   records it, as after the locked build.
	// Nothing of the cache is read or written while `split` is released: the key is copied (lookup_key is the cache's
	// scratch), and the materialization's failure report and the shader hash global are made after the lock is taken
	// again. Returns the result to return (a permutation taken, or a refusal), else nothing (published in `entry`).
	template <typename InputInfo, typename Entry>
	std::optional<ShaderProgram> BuildUnlocked(Common::Mutex& split, const ShaderParams& params, InputInfo& input_info,
	                                           uint32_t& push_data_cursor, uint32_t table_portable, ShaderType stage,
	                                           const char* label, Entry& entry,
	                                           const ShaderRecompiler::IR::SrtRuntime& runtime,
	                                           ShaderRecompiler::IR::ResourceSnapshot& resources,
	                                           ShaderRecompiler::IR::ResourceSpecialization& specialization,
	                                           ShaderRecompiler::IR::MaterializeReport& report,
	                                           const ShaderRecompiler::CompileOptions& options, double& front_ms) {
		const auto   key   = lookup_key;
		SourceEntry* known = entry != programs.end() ? &entry->second : nullptr;
		std::optional<ShaderRecompiler::IR::ResourceSpecialization> portable;
		if (known != nullptr) {
			auto value = specialization;
			if (ShaderRecompiler::IR::PortableFormats(known->resource_plan.info, value)) portable = std::move(value);
		}
		std::optional<ShaderRecompiler::IR::ResourcePlan> new_plan;
		std::optional<ShaderRecompiler::CompileResult>    compiled;
		ShaderRecompiler::IR::CompiledShaderInfo          info;
		vk::ShaderModule                                  module       = nullptr;
		bool                                              materialized = true;
		const auto                                        front_begin  = std::chrono::steady_clock::now();
		{
			split.Unlock();
			struct Relock {
				Common::Mutex& mutex;
				~Relock() { mutex.Lock(); }
			} relock {split};
			auto translated = ShaderRecompiler::TranslateProgram(params.code, options);
			front_ms = std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - front_begin).count();
			if (known == nullptr) {
				new_plan.emplace(ShaderRecompiler::IR::ExtractResourcePlan(translated.program));
				materialized =
				    ShaderRecompiler::IR::MaterializeResources(*new_plan, runtime, resources, specialization, &report);
				if (materialized) {
					auto value = specialization;
					if (ShaderRecompiler::IR::PortableFormats(new_plan->info, value)) portable = std::move(value);
				}
			}
			if (materialized) {
				compiled.emplace(ShaderRecompiler::CompileProgram(std::move(translated), options,
				                                                  portable ? *portable : specialization, push_data_cursor));
				module = CreateModule(device, options, compiled->spirv);
				info   = TakeOnWorker(*compiled);
			}
		}
		Libs::LibKernel::Memory::g_srt_shader_hash = params.hash;
		if (!materialized) return ReportMaterialization(label, stage, params.hash, report, false), ShaderProgram {};
		const auto drop = [&] {
			DestroyShaderModule(device, module);
			LiveCounters::g_shader_modules.fetch_sub(1, std::memory_order_relaxed);
		};
		auto again = programs.find(key);
		if (known == nullptr ? again != programs.end() : again == programs.end() || &again->second != known) {
			drop();
			struct NoSplit {
				Common::Mutex* old = std::exchange(t_split_lock, nullptr);
				~NoSplit() { t_split_lock = old; }
			} no_split;
			return Get(params, input_info, push_data_cursor, false, table_portable);
		}
		if (known != nullptr) {
			const auto found = std::ranges::find_if(known->permutations, [&](const Permutation& candidate) {
				const auto& layout = candidate.program.bindings;
				return !candidate.table_mode &&
				       layout.push_data_start_dword ==
				           ShaderRecompiler::IR::PushData::StartFor(push_data_cursor, layout.ShaderDataDwords()) &&
				       candidate.specialization == specialization;
			});
			if (found != known->permutations.end()) {
				drop();
				if (!unrecorded.empty()) [[unlikely]] // (as Get's find)
					RecordFound(*found, stage, params, input_info, push_data_cursor);
				if (&resources != &input_info.stage.resources) input_info.stage.resources = std::move(resources);
				input_info.stage.program = &found->program;
				found->program.bindings.AdvancePushData(push_data_cursor);
				return found->handle;
			}
			entry = again;
		} else {
			(void)ReportMaterialization(label, stage, params.hash, report, true);
			entry                       = programs.try_emplace(key, std::move(*new_plan)).first;
			entry->second.plan_use      = plan_clock;
			entry->second.source_digest = SourceDigest(params.code, params.back_code);
		}
		const bool made_portable = portable.has_value();
		entry->second.permutations.push_back(FinishPermutation(params, options, *compiled, std::move(info),
		                                                       made_portable ? std::move(*portable) : specialization, module));
		CountPermutations(stage, 1);
		if (made_portable) entry->second.permutations.back().specialization = std::move(specialization);
		return std::nullopt;
	}

	template <typename InputInfo>
	// `table_mode`: the permutation compiled in table mode (ShaderRecompiler::IR::EnterTableMode), empty
	// when the program does not allow it. `table_reduced` (table mode, KYTY_SPEC_PAIR_PUSH_FIT's retry only): its reduced
	// form (CompileOptions::table_reduce_user_data), a permutation of its own.
	ShaderProgram Get(const ShaderParams& params, InputInfo& input_info,
	                  uint32_t& push_data_cursor, bool table_mode = false, uint32_t table_portable = 0,
	                  bool table_reduced = false) {
		ShaderType stage;
		if constexpr (std::is_same_v<InputInfo, ShaderVertexInputInfo>) {
			stage = input_info.mesh.threads_num[0] != 0 ? ShaderType::Mesh : ShaderType::Vertex;
		} else if constexpr (std::is_same_v<InputInfo, ShaderPixelInputInfo>) {
			stage = ShaderType::Pixel;
		} else {
			static_assert(std::is_same_v<InputInfo, ShaderComputeInputInfo>);
			stage = ShaderType::Compute;
		}
		const char* label = nullptr;
		switch (stage) {
			case ShaderType::Vertex: label = "ShaderRecompiler VS"; break;
			case ShaderType::Mesh: label = "ShaderRecompiler MS"; break;
			case ShaderType::Pixel: label = "ShaderRecompiler PS"; break;
			case ShaderType::Compute: label = "ShaderRecompiler CS"; break;
			default: EXIT("invalid pipeline shader stage\n");
		}

		Libs::LibKernel::Memory::g_srt_shader_hash = params.hash;
		lookup_key.stage           = stage;
		lookup_key.hash            = params.hash;
		lookup_key.user_data_count = static_cast<uint32_t>(params.user_data.size());
		lookup_key.code_size       = static_cast<uint32_t>(params.code.size());
		BuildStageStaticKey(input_info, lookup_key.static_state);
		auto                                         entry = programs.find(lookup_key);
		// (A worker's find-only lookup, TableWorkerEntry's, mode 4: a program entry kept for its warm code (the boot warmup's,
		// not compared with the game's code by an in-order lookup yet). The compare the in-order lookup makes below, made here
		// on the worker's own copy of the code only: the bytes CopyShaderCode copied BEFORE this lock through the guarded read
		// (code_address set, code_unread clear); never a guest read under m_mutex (a fault there waits for the GPU thread,
		// which waits for this lock). Not copied, or another code: empty (the entry left as it is: its erase or retire stays
		// the in-order lookup's). Equal: on to the find, the entry left as it is too (its warm code kept for the in-order
		// lookup's own compare): read only. The permutations found are the warmup's, recorded at the boot: the find records
		// nothing, as the in-order find records nothing.)
		bool warm_checked = false;
		if (entry != programs.end() && !entry->second.warm_code.empty() &&
		    PipelineCache::g_find_only_users.load(std::memory_order_relaxed) != 0 && PipelineCache::t_find_only) {
			if (params.code_unread || params.code_address == 0 || !std::ranges::equal(params.code, entry->second.warm_code) ||
			    !std::ranges::equal(params.back_code, entry->second.warm_back_code))
				return {};
			warm_checked = true;
		}
		if (entry != programs.end() && !entry->second.warm_code.empty() && !warm_checked) {
			if (params.code_unread) return UnreadCode();
			if (!std::ranges::equal(params.code, entry->second.warm_code) ||
			    !std::ranges::equal(params.back_code, entry->second.warm_back_code)) {
				std::erase_if(by_program, [&](const auto& item) { return item.second.first == &entry->second; });
				ForgetPlanLoads(entry->second);
				UncountPermutations(entry->first.stage, entry->second.permutations.size());
				Unpin(entry->second);
				// (A warmup beside the game may be making pipelines of its permutations: kept until it is done. So too while
				// table pipelines made ahead (mode 4) are queued or building, and while a lookup reads a plan with the lock
				// released (KYTY_SPEC_PIPECACHE_SPLIT): ReleaseRetired.)
				if (warming || ahead_pipeline_builds != 0 || unlocked_readers != 0) {
					retired.push_back(programs.extract(entry));
				} else {
					for (const auto& p : entry->second.permutations) {
						DestroyShaderModule(device, p.handle.module);
						if (p.handle.module) LiveCounters::g_shader_modules.fetch_sub(1, std::memory_order_relaxed);
					}
					programs.erase(entry);
				}
				entry = programs.end();
			} else {
				std::vector<uint32_t>().swap(entry->second.warm_code);
				std::vector<uint32_t>().swap(entry->second.warm_back_code);
			}
		}
		// KYTY_SPEC_PIPECACHE_SPLIT: a speculation's lookup reads the plan and materializes with the lock released; the entry
		// found again after each (gone: refused). (Mode 0: no speculation thread; the global read first.)
		Common::Mutex* const worker_split = Spec::On() ? t_worker_split : nullptr;
		if (entry != programs.end()) {
			if (worker_split != nullptr && entry->second.plan_out) {
				if (!EnsurePlanUnlocked(*worker_split, entry)) return {};
			} else {
				EnsurePlan(entry->second);
			}
		}
		ShaderRecompiler::IR::ResourceSnapshot temporary_resources;
		auto& resources = NativePreparationScratchEnabled() ? input_info.stage.resources
		                                                    : temporary_resources;
		NativePreparationScratch<ShaderRecompiler::IR::ResourceSpecialization> specialization_storage;
		auto& specialization = specialization_storage.Get();
		const auto publish_stage = [&](const auto& program) {
			if (&resources != &input_info.stage.resources) {
				input_info.stage.resources = std::move(resources);
			}
			input_info.stage.program = &program;
		};
		const ShaderRecompiler::IR::SrtRuntime input_runtime {
		    .user_data                  = params.user_data,
		    .shader_base                = params.Base(),
		    .read_memory                = ReadShaderRawGuestMemory,
		    .read_specialization_memory = ReadShaderGuestMemory,
		    .sync_memory                = SyncShaderGuestMemory,
		    .try_read_memory_span       = ReadShaderMemorySpan,
		    .mapping_end                = ShaderMappingEnd,
		};
		ShaderReadObserver::Runtime observed_runtime(input_runtime);
		const auto& runtime = observed_runtime.Get();
		ShaderRecompiler::IR::MaterializeReport report;
		// Table mode reads every buffer's stride from the renderer (EmitTableMode) and decodes the formats the
		// specialization chose, as the specialized module does (the renderer checks every use's V#s against them,
		// TableBlocks), but for the buffers of `table_portable` (bits by buffer) whose V#s were seen to change format:
		// those decode the buffer word's (IR::PortableFormats). Its permutation is that, whatever the base's low bits.
		ShaderRecompiler::IR::ResourceSpecialization table_specialization;
		const auto table_form = [&](const ShaderRecompiler::IR::ResourceSpecialization& value) {
			table_specialization = value;
			const auto& buffers  = entry->second.resource_plan.info.buffers;
			for (size_t i = 0; i < table_specialization.buffers.size(); ++i) {
				auto& buffer            = table_specialization.buffers[i];
				buffer.byte_base_offset = false;
				if (i < 32 && ((table_portable >> i) & 1u) != 0 && i < buffers.size() &&
				    ShaderRecompiler::IR::RuntimeBufferFormat(buffers[i])) {
					buffer.descriptor_format  = Prospero::BufferFormat::kInvalid;
					buffer.descriptor_swizzle = DstSel(4, 5, 6, 7);
				}
			}
			// An indirect image with the table program's elements (its candidates' count is the draw's or dispatch's:
			// one program takes any), the snapshot it binds from padded alike (TableResolveSet).
			(void)ShaderRecompiler::IR::TableIndirectForm(table_specialization, &resources.images,
			                                              TableDenseIndirectOn() && (stage == ShaderType::Vertex || stage == ShaderType::Pixel));
		};
		if (entry != programs.end()) {
			const ShaderRecompiler::IR::ResourceSpecialization* borrowed_specialization = nullptr;
			bool                                                materialized            = false;
			if (worker_split != nullptr) {
				// KYTY_SPEC_PIPECACHE_SPLIT: over a private copy of the specialization guard, made under the lock (the shared
				// one is written by a materialization), with the lock released (UnlockedRead: the plan is immutable, and no
				// entry is freed nor plan swept while it is out); then the entry found again (gone: refused). The copy, with
				// what this materialization taught it, is published back as the shared guard when the shared one is still the
				// one copied (its publication unchanged: no locked lookup published another, and no RestorePlan reset it from a
				// publication past 0) and the copy is this plan's (owner: the entry's plan, the same plan: only the GPU
				// thread's sweep sends it out, and not while a reader is out); a specialization it lent then points into the
				// shared guard, as a locked lookup's would, and the guard's selected-permutation shortcut applies. Else the
				// shared guard is kept (another state of it, as right) and a lent specialization is taken by value for the
				// find below. Which correct guard state is kept is all this decides.
				ShaderRecompiler::IR::ResourceSpecializationGuard guard_copy = entry->second.specialization_guard;
				const uint64_t                                    copied_publication = guard_copy.publication;
				const auto                                        key                = lookup_key;
				SourceEntry* const                                was                = &entry->second;
				{
					const UnlockedRead unlocked(*this, *worker_split);
					materialized = ShaderRecompiler::IR::MaterializeResources(was->resource_plan, runtime, resources,
					                                                          specialization, &report, &guard_copy,
					                                                          &borrowed_specialization);
				}
				lookup_key = key;
				entry      = programs.find(key);
				if (entry == programs.end() || &entry->second != was) return {};
				auto& shared = was->specialization_guard;
				if (materialized && shared.publication == copied_publication &&
				    (guard_copy.owner == nullptr || guard_copy.owner == &was->resource_plan)) {
					const bool lent = borrowed_specialization != nullptr;
					shared          = std::move(guard_copy);
					if (lent) borrowed_specialization = &shared.specialization;
				} else if (borrowed_specialization != nullptr) {
					specialization          = *borrowed_specialization;
					borrowed_specialization = nullptr;
				}
			} else {
				materialized = ShaderRecompiler::IR::MaterializeResources(entry->second.resource_plan, runtime, resources,
				                                                          specialization, &report,
				                                                          &entry->second.specialization_guard,
				                                                          &borrowed_specialization);
			}
			if (!ReportMaterialization(label, stage, params.hash, report, materialized)) return {};
			if (table_mode) table_form(borrowed_specialization ? *borrowed_specialization : specialization);
			const auto& active_specialization =
			    table_mode ? table_specialization : borrowed_specialization ? *borrowed_specialization : specialization;
			const auto compatible_push_data = [&](const Permutation& candidate) {
				const auto& layout = candidate.program.bindings;
				return layout.push_data_start_dword == ShaderRecompiler::IR::PushData::StartFor(
				    push_data_cursor, layout.ShaderDataDwords());
			};
			// (KYTY_SPEC_PAIR_PUSH_FIT: the reduced form found by a lookup asking for it alone; a refusal for push constants
			// made at another cursor passed over, so this cursor's own lookup is made.)
			const bool push_fit         = table_mode && PairPushFitOn();
			const auto find_permutation = [&] { return std::ranges::find_if(
			        entry->second.permutations, [&](const Permutation& candidate) {
				        if (!(candidate.table_mode == table_mode && compatible_push_data(candidate) &&
				              candidate.specialization == active_specialization && candidate.table_reduced == table_reduced))
					        return false;
				        if (push_fit && candidate.table_overflow_cursor != UINT32_MAX &&
				            candidate.table_overflow_cursor != push_data_cursor) [[unlikely]]
					        return LiveCounters::Add(LiveCounters::SpecPairPushFitOtherCursor), false;
				        return true;
			        }); };
			// A borrowed specialization comes from the guard: the permutation it
			// selected under the same publication is still the right one.
			auto& source = entry->second;
			if (!table_mode && borrowed_specialization && source.guarded_permutation &&
			    source.guarded_publication == source.specialization_guard.publication &&
			    compatible_push_data(*source.guarded_permutation)) {
				const auto* selected = source.guarded_permutation;
				if (!unrecorded.empty()) [[unlikely]] // (one adopted off the in-order path, recorded here as its adoption would have)
					RecordFound(*selected, stage, params, input_info, push_data_cursor);
				publish_stage(selected->program);
				selected->program.bindings.AdvancePushData(push_data_cursor);
				return selected->handle;
			}
			if (const auto permutation = find_permutation();
			    permutation != entry->second.permutations.end()) {
				if (!permutation->handle) { // table mode refused
					if (push_fit && permutation->table_overflow_cursor == push_data_cursor) t_push_overflow = true;
					return {};
				}
				// (Mode 4: a table permutation published ahead, found by its first lookup: a draw holds it from here on.)
				if (permutation->ahead_unmet) [[unlikely]] permutation->ahead_unmet = false;
				// Only a borrowed result certifies this exact guard publication.
				// An ineligible reference transaction must not relabel an old guard.
				if (borrowed_specialization && !table_mode) {
					source.guarded_permutation = &*permutation;
					source.guarded_publication = source.specialization_guard.publication;
				}
				if (!unrecorded.empty()) [[unlikely]] // (as above)
					RecordFound(*permutation, stage, params, input_info, push_data_cursor);
				publish_stage(permutation->program);
				permutation->program.bindings.AdvancePushData(push_data_cursor);
				return permutation->handle;
			}
			if (borrowed_specialization) specialization = *borrowed_specialization;
		}
		// (A worker's find-only lookup, t_find_only: no permutation in memory: none is adopted, translated or recorded.
		// t_adopt_only: one the prefetch holds done is adopted below, as here on the GPU thread; one that would be translated
		// is not.)
		const bool find_only  = PipelineCache::g_find_only_users.load(std::memory_order_relaxed) != 0 && PipelineCache::t_find_only;
		const bool adopt_only = find_only && PipelineCache::t_adopt_only;
		if (find_only && !adopt_only) return {};
		// (A guest word this lookup, or the pixel program's before it, could not read made the specialization of a zero:
		// nothing is adopted for it; the caller refuses the draw as a read.)
		if (adopt_only && PipelineCache::t_no_fault_failed) return {};

		ShaderStageInputInfo stage_input {};
		if constexpr (std::is_same_v<InputInfo, ShaderVertexInputInfo>) {
			stage_input.vertex = &input_info;
		} else if constexpr (std::is_same_v<InputInfo, ShaderPixelInputInfo>) {
			stage_input.pixel = &input_info;
		} else {
			stage_input.compute = &input_info;
		}
		ShaderRecompiler::CompileOptions options;
		options.stage       = stage;
		options.enable_lod_stats = true;
		options.shader_hash = params.hash;
		options.user_data   = params.user_data;
		options.back_code      = params.back_code;
		options.dump_ir     = Config::GetShaderLogDirection() != Config::ShaderLogDirection::Silent;
		options.early_dump  = options.dump_ir;
		options.dump_label  = label;
		options.input_info  = stage_input;
		options.scratch_dwords = input_info.scratch_size_dwords;
		if constexpr (std::is_same_v<InputInfo, ShaderVertexInputInfo>) {
			options.user_data_base = 8;
			if (stage == ShaderType::Mesh) {
				options.user_data_base = 0;
				options.wave_size      = input_info.mesh.wave_size;
				options.scratch_dwords = input_info.mesh.scratch_size_dwords;
			}
		} else if constexpr (std::is_same_v<InputInfo, ShaderComputeInputInfo>) {
			options.wave_size = input_info.wave_size;
		}
		// Table mode: a program the normal path compiled first, in the table form of its specialization, translated
		// by a compile worker (table_pending until then); a refused one keeps an empty permutation.
		if (table_mode) {
			if (entry == programs.end()) return {};
			auto&      jobs  = entry->second.table_jobs;
			const auto found = std::ranges::find_if(jobs, [&](const auto& job) {
				return job->push_data_cursor == push_data_cursor && job->specialization == table_specialization &&
				       job->table_reduced == table_reduced;
			});
			if (found == jobs.end()) {
				if (params.code_unread) return UnreadCode();
				auto job              = std::make_shared<TableJob>();
				job->specialization   = table_specialization;
				job->push_data_cursor = push_data_cursor;
				job->table_reduced    = table_reduced;
				job->code.assign(params.code.begin(), params.code.end());
				job->back_code.assign(params.back_code.begin(), params.back_code.end());
				job->user_data         = params.user_data;
				job->options           = options;
				job->options.table_mode = true;
				job->options.table_dead_user_data = TableDeadUserDataOn();
				job->options.table_reduce_user_data = table_reduced;
				job->options.table_dense_indirect = TableDenseIndirectOn();
				job->options.user_data = job->user_data;
				job->options.back_code = job->back_code;
				job->options.input_info = {};
				if constexpr (std::is_same_v<InputInfo, ShaderVertexInputInfo>) {
					job->vertex                    = input_info;
					job->options.input_info.vertex = &job->vertex;
				} else if constexpr (std::is_same_v<InputInfo, ShaderPixelInputInfo>) {
					job->pixel                    = input_info;
					job->options.input_info.pixel = &job->pixel;
				} else {
					job->compute                    = input_info;
					job->options.input_info.compute = &job->compute;
				}
				jobs.push_back(job);
				// (KYTY_FMASK_FONDO: the table form of a specialization only KYTY_FMASK_INDIRECTO makes, on the one
				// background thread too.)
				if (stage == ShaderType::Compute && g_fmask_changed && FmaskFondoOn() && push_fondo)
					push_fondo([job, device = device] { RunTableJob(*job, device); });
				else
					push_job([job, device = device] { RunTableJob(*job, device); }, false);
				Pending() = true;
				Waiting() = std::shared_ptr<const std::atomic<bool>>(job, &job->done);
				return {};
			}
			const auto job = *found;
			// (Mode 4: a job posted ahead (PostTableAhead) still queued on the ahead pool moves to the table workers now, as
			// the draw's own would be, run by whichever takes it first.)
			if (job->ahead && !job->done.load(std::memory_order_acquire) && !job->promoted.exchange(true, std::memory_order_relaxed))
				[[unlikely]] push_job([job, device = device] {
					if (!job->claimed.exchange(true, std::memory_order_acq_rel)) RunTableJob(*job, device);
				}, false);
			if (!job->done.load(std::memory_order_acquire)) {
				Pending() = true;
				Waiting() = std::shared_ptr<const std::atomic<bool>>(job, &job->done);
				return {};
			}
			jobs.erase(found);
			job->taken = true; // (its module, if any, the permutation's below)
			Permutation permutation {.specialization = table_specialization, .table_mode = true};
			if (job->result) {
				const ShaderParams job_params {.code = job->code, .user_data = job->user_data, .hash = params.hash,
				                               .back_code = job->back_code};
				permutation = FinishPermutation(job_params, job->options, *job->result, std::move(job->info),
				                                ShaderRecompiler::IR::ResourceSpecialization {table_specialization},
				                                job->module);
				permutation.table_mode = true;
			} else {
				static std::atomic<uint32_t> reports {0};
				if (reports.fetch_add(1, std::memory_order_relaxed) < 200)
					std::printf("Table: %s 0x%016llx: %s", label, static_cast<unsigned long long>(params.hash),
					            job->refused.c_str());
				// (KYTY_SPEC_PAIR_PUSH_FIT: a refusal for push constants is this cursor's alone. Noted with the switch on, so
				// a refusal made before it was turned on matches any cursor, as with it off.)
				if (PairPushFitOn() && job->refused.find(ShaderRecompiler::IR::TablePushOverflowText) != std::string::npos)
					permutation.table_overflow_cursor = job->push_data_cursor;
			}
			permutation.table_reduced = job->table_reduced;
			const auto& stored = entry->second.permutations.emplace_back(std::move(permutation));
			CountPermutations(stage, 1);
			if (!stored.handle) {
				if (stored.table_overflow_cursor == push_data_cursor) t_push_overflow = true; // (set with the switch on only)
				return {};
			}
			if (TableFormatIndexOn()) // (TableFormatOnlyBuffers' index: KYTY_TABLE_FORMAT_INDEX only, mode 0 as before)
				by_program.try_emplace(&stored.program, std::pair {&entry->second, &stored});
			publish_stage(stored.program);
			stored.program.bindings.AdvancePushData(push_data_cursor);
			return stored.handle;
		}
		if (params.code_unread) return UnreadCode(); // (the prefetch's digest, the translation, the warmup record)
		// A program met for the first time that the prefetch translated: its plan, materialized for
		// this draw, and its modules are taken over.
		if (entry == programs.end()) {
			if (auto* group = PrefetchedGroup(params, adopt_only)) {
				// KYTY_SPEC_PIPECACHE_SPLIT: the group (taken: this lookup's alone until it moves or goes back) materialized
				// with the lock released; a program made meanwhile (the GPU thread's lookup, which found the group taken,
				// translated it): the group goes back, the lookup refused.
				bool group_materialized = false;
				if (worker_split != nullptr) {
					const auto key = lookup_key;
					{
						const UnlockedRead unlocked(*this, *worker_split);
						group_materialized =
						    ShaderRecompiler::IR::MaterializeResources(*group->plan, runtime, resources, specialization, &report);
					}
					lookup_key = key;
					if (programs.find(key) != programs.end()) return ReturnPrefetchedGroup(*group), ShaderProgram {};
				} else {
					group_materialized =
					    ShaderRecompiler::IR::MaterializeResources(*group->plan, runtime, resources, specialization, &report);
				}
				if (!ReportMaterialization(label, stage, params.hash, report, group_materialized)) {
					if (adopt_only) ReturnPrefetchedGroup(*group); // (left as found for the in-order lookup)
					return {};
				}
				// (A word the worker could not read: the specialization is not this draw's; the group goes back.)
				if (adopt_only && PipelineCache::t_no_fault_failed) return ReturnPrefetchedGroup(*group), ShaderProgram {};
				entry = programs.try_emplace(lookup_key, std::move(*group->plan)).first;
				entry->second.source_digest = group->source;
				entry->second.prefetched = std::move(group->modules);
				// (Bytes written without the linear SRT plan LoadSpilledPlan made since are not the plan's now: a sweep
				// writes its own, else a plan brought back would not match the linear SRT plan kept for it.)
				if (!group->plan_linear_dropped)
					entry->second.plan_spilled = {prefetch->spill, group->plan_offset, group->plan_bytes, group->plan_raw};
				entry->second.plan_use     = plan_clock;
				group->plan.reset();
			}
		}
		// (KYTY_PIPELINE_SOURCE_LOG: a PROGSRC line per permutation made here - adopted from the prefetch or translated -
		// with its time.)
		const auto source_begin = PipelineSourceLog() ? std::chrono::steady_clock::now() : std::chrono::steady_clock::time_point {};
		bool       translated_here = false;
		double     translate_ms    = 0.0;
		const auto adopt = [&] { return AdoptPrefetchedModule(entry->second, options, specialization, push_data_cursor); };
		bool need_translation = entry == programs.end() ||
		                        (adopt() == nullptr && (!TakePrefetchedModules(entry->second, params) || adopt() == nullptr));
		if (need_translation && adopt_only) return {};
		if (adopt_only) ++PipelineCache::t_adopt_adopted;
		if constexpr (std::is_same_v<InputInfo, ShaderComputeInputInfo>) {
			// KYTY_FMASK_FONDO: a specialization the rule before never made, translated on a worker (FondoCompute); adopted
			// here once done (the source's last permutation, recorded below as a translated one).
			if (need_translation && !table_mode && entry != programs.end() && g_fmask_changed && FmaskFondoOn()) {
				if (!FondoCompute(entry->second, params, options, input_info, specialization, push_data_cursor)) {
					// Meanwhile what the dispatch ran before: the rule before's specialization, when its permutation is
					// here (its pipeline as this one's, TryCreateComputePipelineFondo: none compiled on this thread); a
					// failure (FMASK) or one not here: skipped, as the rule before skipped it or compiled it here.
					ShaderRecompiler::IR::ResourceSpecialization legacy;
					ShaderRecompiler::IR::MaterializeReport      legacy_report;
					ShaderRecompiler::IR::t_fmask_legacy = true;
					const bool legacy_ok = ShaderRecompiler::IR::MaterializeResources(
					    entry->second.resource_plan, runtime, resources, legacy, &legacy_report);
					ShaderRecompiler::IR::t_fmask_legacy = false;
					if (legacy_ok) {
						const auto found = std::ranges::find_if(entry->second.permutations, [&](const Permutation& candidate) {
							const auto& layout = candidate.program.bindings;
							return !candidate.table_mode && !candidate.table_reduced && candidate.handle &&
							       candidate.specialization == legacy &&
							       layout.push_data_start_dword ==
							           ShaderRecompiler::IR::PushData::StartFor(push_data_cursor, layout.ShaderDataDwords());
						});
						if (found != entry->second.permutations.end()) {
							static std::atomic<uint32_t> logged {0};
							if (logged.fetch_add(1, std::memory_order_relaxed) < 8)
								std::printf("[fmask-fondo] CS %016llx: mientras, la especializacion de antes (como hasta ahora)\n",
								            static_cast<unsigned long long>(params.hash));
							publish_stage(found->program);
							found->program.bindings.AdvancePushData(push_data_cursor);
							return found->handle;
						}
					}
					return FondoPending();
				}
				need_translation = false;
			}
		}
		if (need_translation) {
			translated_here = true;
			// With the slow-call log: the translation's specialization-independent part (front) and
			// whether the program had other permutations already.
			const bool known_program = entry != programs.end();
			const auto front_begin   = std::chrono::steady_clock::now();
			double     front_ms      = 0.0;
			SlowLog::Scope translate_slow([&](double ms) {
				std::printf("SLOW TranslateProgram %.1f ms %s hash=0x%016llx front=%.1f ms %s\n", ms, label,
				            static_cast<unsigned long long>(params.hash), front_ms,
				            known_program ? "specialization" : "program");
			}, SlowLog::HitchThreshold());
			LiveCensus::WaitScope compiling(LiveCensus::WaitCompile);
			// KYTY_SPEC_PIPECACHE_SPLIT: built with the lock released, published under it (BuildUnlocked: it returns the
			// lookup's result when the permutation found or made meanwhile is taken instead; else the permutation is
			// published in `entry`).
			if (auto* const split = t_split_lock; split != nullptr && !table_mode) {
				if (auto taken = BuildUnlocked(*split, params, input_info, push_data_cursor, table_portable, stage, label,
				                               entry, runtime, resources, specialization, report, options, front_ms))
					return *taken;
				translate_ms = front_ms;
				render_translations++;
				LiveCensus::NoteMade(LiveCensus::MadeTranslations); // (fluidez1)
				if (SceneTags::Current() != SceneTags::None) ShadersContador::g_traducidos_partida.fetch_add(1, std::memory_order_relaxed); // (shcache)
				render_translate_ms +=
				    std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - front_begin).count();
			} else {
				auto translated = ShaderRecompiler::TranslateProgram(params.code, options);
				front_ms = std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - front_begin).count();
				translate_ms = front_ms;
				if (entry == programs.end()) {
					auto resource_plan = ShaderRecompiler::IR::ExtractResourcePlan(translated.program);
					if (!ReportMaterialization(label, stage, params.hash, report,
					                           ShaderRecompiler::IR::MaterializeResources(
					                               resource_plan, runtime, resources, specialization, &report)))
						return {};
					entry = programs.try_emplace(lookup_key, std::move(resource_plan)).first;
					entry->second.plan_use      = plan_clock;
					entry->second.source_digest = SourceDigest(params.code, params.back_code);
					if constexpr (std::is_same_v<InputInfo, ShaderComputeInputInfo>) {
						// KYTY_FMASK_FONDO: the program's plan (this translation's) kept; the specialization's permutation made
						// on a worker (FondoCompute), as for a known program.
						if (!table_mode && g_fmask_changed && FmaskFondoOn()) {
							(void)FondoCompute(entry->second, params, options, input_info, specialization, push_data_cursor);
							render_translations++;
							render_translate_ms += translate_ms;
							return FondoPending();
						}
					}
				}
				// A specialization met for the first time whose formatted buffers can decode their formats at
				// run time gets the portable module (IR::PortableFormats) under its own specialization: the
				// static precompile (WarmSeeds) holds that module's pipelines, so no driver compilation holds
				// up this draw. The warmup file records the exact specialization, and the next start compiles
				// its specialized module.
				auto portable = specialization;
				if (ShaderRecompiler::IR::PortableFormats(entry->second.resource_plan.info, portable)) {
					entry->second.permutations.push_back(CompilePermutation(
					    params, options, std::move(translated), std::move(portable), push_data_cursor));
					entry->second.permutations.back().specialization = std::move(specialization);
				} else {
					entry->second.permutations.push_back(CompilePermutation(
					    params, options, std::move(translated), std::move(specialization), push_data_cursor));
				}
				CountPermutations(stage, 1);
				render_translations++;
				LiveCensus::NoteMade(LiveCensus::MadeTranslations); // (fluidez1)
				if (SceneTags::Current() != SceneTags::None) ShadersContador::g_traducidos_partida.fetch_add(1, std::memory_order_relaxed); // (shcache)
				render_translate_ms +=
				    std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - front_begin).count();
			}
		}
		const auto& permutation = entry->second.permutations.back();
		if (PipelineSourceLog())
			std::printf("PROGSRC %s hash=%016llx translated=%d translate_ms=%.1f ms=%.1f\n", label,
			            static_cast<unsigned long long>(params.hash), translated_here ? 1 : 0, translate_ms,
			            std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - source_begin).count());
		if (warmup.Enabled()) {
			if (adopt_only) {
				// (Not recorded on the worker; kept unrecorded, recorded in order: `unrecorded` above. Its shader id goes to the
				// caller, which records it at its entry's commit, or makes no entry on it.)
				NoteMet(permutation.handle.id, stage, params, input_info, push_data_cursor, permutation.specialization);
				unrecorded.insert(permutation.handle.id);
			} else {
				LocalShaderWarmup::Record record;
				FillRecord(record, stage, params, input_info, push_data_cursor, permutation.specialization);
				const auto index = warmup.Add(record);
				if (index != LocalShaderWarmup::NoShader) recorded_programs[permutation.handle.id] = index;
			}
		}
		publish_stage(permutation.program);
		permutation.program.bindings.AdvancePushData(push_data_cursor);

		// (KYTY_SPEC_PIPECACHE_SPLIT: the running counts, the same numbers, instead of a walk over every program under the
		// lock at each new permutation; the walk made once when the count starts.)
		std::array<size_t, static_cast<size_t>(ShaderType::Mesh) + 1> counts {};
		// (fluidez1) KYTY_SHADERS_CONTEO (por defecto 1; 0: como antes): las cuentas que se llevan sin recorrer, tambien sin
		// el split. Antes, sin el split (el modo normal), cada permutacion nueva recorria los ~20.000 programas de `programs`
		// en el hilo de render solo para esta linea: en una tanda de 75 compute nuevos en un fotograma (log 20261217-191322,
		// SLOW Frame 198.5 ms) eran 75 recorridos. Los mismos numeros (CountPermutations/UncountPermutations en cada push y
		// cada salida de `programs`).
		if (PipecacheSplitOn() || ShadersConteoOn()) {
			if (!permutations_counted) {
				for (const auto& [key, source]: programs) {
					counts[static_cast<size_t>(key.stage)] += source.permutations.size();
				}
				permutation_counts   = counts;
				permutations_counted = true;
			}
			counts = permutation_counts;
		} else {
			permutations_counted = false;
			for (const auto& [key, source]: programs) {
				counts[static_cast<size_t>(key.stage)] += source.permutations.size();
			}
		}
		// Guest geometry shaders are compiled through the host mesh stage.
		std::printf("Shaders: VS %zu | PS %zu | CS %zu | GS %zu\n",
		            counts[static_cast<size_t>(ShaderType::Vertex)],
		            counts[static_cast<size_t>(ShaderType::Pixel)],
		            counts[static_cast<size_t>(ShaderType::Compute)],
		            counts[static_cast<size_t>(ShaderType::Mesh)]);
		return permutation.handle;
	}

	// Warmup recompiles on KYTY_SHADER_WARMUP_THREADS workers (default 1: this thread
	// only). Recompiling a record is pure, so workers translate a chunk to SPIR-V and make its module, and
	// TranslateWarmup registers the results in its order; a worker's result for a record it then skips is dropped.
	struct WarmJob {
		LocalShaderWarmup::Record          record;
		std::vector<uint32_t>              user_data;
		ShaderRecompiler::IR::ResourcePlan       plan;
		SpilledPlan                              spilled; // (its bytes, written by the worker: SweepPlans)
		ShaderRecompiler::CompileResult          result;
		ShaderRecompiler::IR::CompiledShaderInfo info;             // the result's, taken by the worker
		vk::ShaderModule                         module = nullptr; // the result's, made by the worker
		bool                                     cached = false;   // from the shader cache (no result: TakeDiskTranslation)
	};

	// In front of the game KYTY_SHADER_WARMUP_THREADS (default 16); beside it KYTY_SHADER_WARMUP_BACKGROUND_THREADS
	// (default SpareThreads).
	static uint32_t WarmupThreads(bool background) {
		const uint32_t fallback = background ? SpareThreads() : 16;
		uint32_t       threads  = fallback;
		const char* name = background ? "KYTY_SHADER_WARMUP_BACKGROUND_THREADS" : "KYTY_SHADER_WARMUP_THREADS";
		if (const char* value = std::getenv(name); value && *value) {
			const auto end    = value + std::strlen(value);
			const auto parsed = std::from_chars(value, end, threads);
			if (parsed.ec != std::errc {} || parsed.ptr != end || threads == 0 || threads > 64) threads = fallback;
		}
		return threads;
	}

	// A record translated (`cache`, the shader cache: taken from it where it lists the translation, else kept in it).
	// (`keep` false, KYTY_RUTA: la cache solo se lee; lo traducido aqui no se escribe en ella - con el prefetch en marcha
	// sus bytes van detras de los de el, que parten de cache.end.)
	// [traductor-id: principio]
	static std::unique_ptr<WarmJob> PrepareWarmJob(vk::Device device, std::span<const uint32_t> saved, DiskCache* cache,
	                                               bool keep = true) {
		auto                      job = std::make_unique<WarmJob>();
		LocalShaderWarmup::Reader reader {saved};
		if (!LocalShaderWarmup::Visit(reader, job->record) || !LocalShaderWarmup::ValidKey(job->record)) return nullptr;
		job->user_data.resize(job->record.user_data_count);
		const auto options = LocalShaderWarmup::Options(job->record, job->user_data);
		// (Not a module whose SPIR-V is validated or dumped: CreateModule does that of a translation.)
		if (Config::ShaderValidationEnabled() || Config::GraphicsDebugDumpEnabled() || DumpWanted(options.shader_hash))
			cache = nullptr;
		DiskProgram listed;
		if (cache != nullptr) {
			const auto& record = job->record;
			listed             = FindDiskProgram(*cache, WarmKey(record), SourceDigest(record.code, record.back_code),
			                                     record.code.size());
			if (TakeDiskTranslation(device, *cache, options, listed, *job)) return job;
		}
		auto translated    = ShaderRecompiler::TranslateProgram(job->record.code, options);
		job->plan          = ShaderRecompiler::IR::ExtractResourcePlan(translated.program);
		// Recorded before buffer words (or without them): the permutation the game now selects.
		ShaderRecompiler::IR::CanonicalizeSpecialization(translated.program.info, job->record.specialization);
		job->result        = ShaderRecompiler::CompileProgram(std::move(translated), options, job->record.specialization,
		                                                      job->record.push_cursor);
		job->info          = TakeOnWorker(job->result);
		if (cache != nullptr && keep) job->module = KeepWarmTranslation(*cache, options, listed.plan, *job);
		if (PlanEvictionEnabled() && job->spilled.bytes == 0) (void)SpillPlanBytes(job->plan, job->spilled);
		if (job->module == nullptr) job->module = CreateModule(device, options, job->result.spirv);
		return job;
	}

	static ProgramKey WarmKey(const LocalShaderWarmup::Record& record) {
		return {record.stage, record.hash, record.user_data_count, static_cast<uint32_t>(record.code.size()), record.static_key};
	}

	// The record's translation from the shader cache: its program's plan read back, the record's specialization
	// canonicalized with it (as with the translation's), and the module of that specialization and push data start, its
	// SPIR-V read back as translated; false (the job as it was) where the cache lists none.
	static bool TakeDiskTranslation(vk::Device device, DiskCache& cache, const ShaderRecompiler::CompileOptions& options,
	                                DiskProgram& listed, WarmJob& job) {
		if (listed.modules.empty() || listed.plan.bytes == 0) return false;
		ShaderRecompiler::IR::ResourcePlan plan;
		bool                               linear = false;
		if (!ReadDiskPlan(cache.file, listed.plan, plan, linear)) {
			DiskCacheDamaged(cache, "the plan", options.shader_hash);
			listed.plan = {}; // (the translation's entry names its own)
			return false;
		}
		auto specialization = job.record.specialization;
		ShaderRecompiler::IR::CanonicalizeSpecialization(plan.info, specialization);
		const auto module = std::ranges::find_if(listed.modules, [&](const PrefetchedModule& candidate) {
			const auto& layout = candidate.program.bindings;
			return candidate.specialization == specialization &&
			       layout.push_data_start_dword ==
			           ShaderRecompiler::IR::PushData::StartFor(job.record.push_cursor, layout.ShaderDataDwords());
		});
		if (module == listed.modules.end()) return false;
		std::vector<uint32_t> spirv;
		if (!ReadCachedSpirv(cache.file, *module, spirv)) {
			DiskCacheDamaged(cache, "a module", options.shader_hash);
			return false;
		}
		// Its linear SRT plan made as ExtractResourcePlan makes it; SweepPlans takes the bytes where they tell the same.
		ShaderRecompiler::IR::BuildLinearSrtPlan(plan);
		if (PlanEvictionEnabled()) {
			if (linear == (plan.linear_srt != nullptr)) job.spilled = {cache.file, listed.plan.offset, listed.plan.bytes, listed.plan.raw};
			else (void)SpillPlanBytes(plan, job.spilled);
		}
		job.module = StoredModule(cache.file, options, *module);
		if (job.module == nullptr) job.module = CreateModule(device, options, spirv);
		job.plan                  = std::move(plan);
		job.info                  = std::move(module->program);
		job.record.specialization = std::move(specialization);
		job.cached                = true;
		ShadersContador::g_disco.fetch_add(1, std::memory_order_relaxed); // (shcache)
		return true;
	}

	// A record's translation kept in the shader cache: its SPIR-V written, its program's plan unless an entry or another
	// record's translation wrote it, and an entry noted. Its stored module, or null (the caller makes one).
	static vk::ShaderModule KeepWarmTranslation(DiskCache& cache, const ShaderRecompiler::CompileOptions& options,
	                                            PlanPlace plan, WarmJob& job) {
		if (!cache.enabled.load(std::memory_order_relaxed)) return nullptr;
		const auto&    record = job.record;
		const auto     key    = WarmKey(record);
		const uint64_t source = SourceDigest(record.code, record.back_code);
		if (plan.bytes == 0) {
			std::lock_guard lock(cache.mutex);
			if (const auto found = cache.warm_plans.find(key); found != cache.warm_plans.end() && found->second.first == source)
				plan = found->second.second;
		}
		if (plan.bytes == 0) {
			std::vector<uint8_t> bytes;
			if (!ResourcePlanSerial::Save(job.plan, bytes) || bytes.size() > UINT32_MAX) return nullptr;
			const auto packed = ZstdPack(bytes.data(), bytes.size());
			if (packed.empty()) return nullptr;
			const auto offset = cache.end.fetch_add(packed.size(), std::memory_order_relaxed);
			if (!LocalPlatform::WriteScratchFile(cache.file, offset, packed.data(), packed.size())) return nullptr;
			plan = {offset, XXH3_64bits(packed.data(), packed.size()), static_cast<uint32_t>(packed.size()),
			        static_cast<uint32_t>(bytes.size())};
			if (PlanEvictionEnabled()) job.spilled = {cache.file, plan.offset, plan.bytes, plan.raw}; // (this plan's)
			std::lock_guard lock(cache.mutex);
			cache.warm_plans.try_emplace(key, source, plan);
		}
		const auto&      spirv      = job.result.spirv;
		const auto       bytes      = spirv.size() * sizeof(uint32_t);
		const auto       packed     = ZstdPack(spirv.data(), bytes);
		const bool       compressed = !packed.empty() && packed.size() < bytes;
		const auto       stored     = compressed ? packed.size() : bytes;
		PrefetchedModule place;
		place.spirv_offset = cache.end.fetch_add(stored, std::memory_order_relaxed);
		place.spirv_words  = spirv.size();
		place.spirv_bytes  = compressed ? stored : 0;
		place.spirv_hash   = XXH3_64bits(spirv.data(), bytes);
		if (!LocalPlatform::WriteScratchFile(cache.file, place.spirv_offset,
		                                     compressed ? static_cast<const void*>(packed.data()) : spirv.data(), stored))
			return nullptr;
		std::vector<uint8_t> entry;
		EncodeHead(entry, key, source, record.code.size(), 0, plan, 1);
		if (EncodeModule(entry, job.info, record.specialization, place)) NoteDiskEntry(cache, std::move(entry));
		return StoredModule(cache.file, options, place);
	}
	// [traductor-id: fin]

	// The module of a job whose record is skipped.
	static void DropWarmJob(vk::Device device, WarmJob& job) {
		DestroyShaderModule(device, job.module);
		if (job.module) LiveCounters::g_shader_modules.fetch_sub(1, std::memory_order_relaxed);
		job.module = nullptr;
	}

	// The order the warmup translates the records in: newest first (in front of the game: a time limit leaves the
	// oldest out), or beside it from both ends of the recording - its oldest records are what the game starts with
	// (the intro, the menus, the loading screens), its newest the place played last (where the save most likely is).
	static size_t WarmOrder(size_t n, size_t count, bool both_ends) {
		return both_ends ? (n % 2 == 0 ? n / 2 : count - 1 - n / 2) : count - 1 - n;
	}

	// Streams the records, in WarmOrder, through the workers; they stay at most Window records ahead because a result
	// holds a whole program. Beside the game (`background`) they run below normal priority.
	class WarmWorkers {
	public:
		WarmWorkers(vk::Device device, std::span<const std::span<const uint32_t>> records, uint32_t threads,
		            bool background, DiskCache* cache)
		    : device(device), records(records), jobs(records.size()), ready(records.size()), background(background),
		      cache(cache) {
			for (uint32_t t = 0; t < threads; ++t) pool.emplace_back([this] { Run(); });
		}
		~WarmWorkers() {
			stop.store(true, std::memory_order_relaxed);
			consumed.fetch_add(1, std::memory_order_release);
			consumed.notify_all();
			for (auto& thread: pool) thread.join();
			for (auto& job: jobs)
				if (job) DropWarmJob(device, *job); // (made, never taken: a stop or a time limit)
		}
		WarmWorkers(const WarmWorkers&)            = delete;
		WarmWorkers& operator=(const WarmWorkers&) = delete;
		// TranslateWarmup takes every index once, in WarmOrder; null for an invalid record.
		std::unique_ptr<WarmJob> Take(size_t index) {
			ready[index].wait(0, std::memory_order_acquire);
			consumed.fetch_add(1, std::memory_order_release);
			consumed.notify_all();
			return std::move(jobs[index]);
		}

	private:
		static constexpr size_t Window = 512;
		void Run() {
			if (background) {
				LocalPlatform::SetThreadName("Kyty.Warmup");
				LocalPlatform::MakeBackgroundThread(std::getenv("KYTY_RENDER_CPUS"));
			}
			for (;;) {
				const size_t n = taken.fetch_add(1, std::memory_order_relaxed);
				if (n >= jobs.size()) return;
				for (size_t c = consumed.load(std::memory_order_acquire); n >= c + Window;
				     c = consumed.load(std::memory_order_acquire)) {
					if (stop.load(std::memory_order_relaxed)) return;
					consumed.wait(c, std::memory_order_acquire);
				}
				if (stop.load(std::memory_order_relaxed)) return;
				const size_t index = WarmOrder(n, jobs.size(), background);
				jobs[index]        = PrepareWarmJob(device, records[index], cache);
				ready[index].store(1, std::memory_order_release);
				ready[index].notify_one();
			}
		}
		vk::Device                                 device;
		std::span<const std::span<const uint32_t>> records;
		std::vector<std::unique_ptr<WarmJob>>      jobs;
		std::vector<std::atomic<uint8_t>>          ready;
		bool                                       background = false;
		DiskCache*                                 cache      = nullptr;
		std::atomic<size_t>                        taken {0};
		std::atomic<size_t>                        consumed {0};
		std::atomic<bool>                          stop {false};
		std::vector<std::thread>                   pool;
	};

	// The recording (`path`; or `adopt_from`'s, while this device signature has none): the shader inputs and pipeline
	// recipes the warmup replays (TranslateWarmup, PipelineCache::WarmPipelines). It reads them as warm_records and
	// warm_recipes, since the game's recording appends to the cache's vectors meanwhile (Get, AddPipeline): a record's
	// words stay where they are (growing the vector moves each record's buffer along, not its words).
	void LoadWarmup(const std::filesystem::path& path, const std::string& identity,
	                const std::filesystem::path& adopt_from = {}) {
		if (!warmup.Open(path, identity))
			PipelineCacheLog("Shader warmup: ignoring invalid cache {}", Common::PathToString(path));
		if (!adopt_from.empty() && warmup.records.empty()) {
			if (warmup.Adopt(adopt_from))
				PipelineCacheLog("Shader warmup: adopted {} inputs and {} pipeline recipes from {}", warmup.records.size(),
				                 warmup.pipelines.size(), Common::PathToString(adopt_from));
			else PipelineCacheLog("Shader warmup: could not adopt {}", Common::PathToString(adopt_from));
		}
		PipelineCacheLog("Shader warmup: loaded {} shader inputs and {} pipeline recipes", warmup.records.size(), warmup.pipelines.size());
		warm_records.assign(warmup.records.begin(), warmup.records.end());
		warm_recipes = warmup.pipelines;
	}

	// The recording's records translated (warm_permutations: each record's permutation). In front of the game
	// (KYTY_SHADER_WARMUP_BACKGROUND=0, a -Precompile run): newest first, until KYTY_SHADER_WARMUP_SECONDS. Beside it
	// (`background`): every record in WarmOrder, each registered under `mutex` (the pipeline cache's) by this thread
	// alone - a worker below normal priority holding it while the game's threads kept every CPU would hold up the
	// render thread. The game's Get may have made the program meanwhile, or the permutation: a record then adds what
	// the program lacks, of the same code only.
	// The permutation TranslateWarmup made (or found) for a recorded input, while the cache still has it; null: the
	// program left (its code changed) or never had it. Under the pipeline cache's mutex, `warming` set while it is used.
	Permutation* FindRecorded(const LocalShaderWarmup::Record& record) {
		const ProgramKey key {record.stage, record.hash, record.user_data_count, static_cast<uint32_t>(record.code.size()),
		                      record.static_key};
		const auto entry = programs.find(key);
		if (entry == programs.end() || entry->second.source_digest != SourceDigest(record.code, record.back_code)) return nullptr;
		const auto found = std::ranges::find_if(entry->second.permutations, [&](const auto& p) {
			return !p.table_mode && p.specialization == record.specialization &&
			       p.program.bindings.push_data_start_dword ==
			           ShaderRecompiler::IR::PushData::StartFor(record.push_cursor, p.program.bindings.ShaderDataDwords());
		});
		if (found == entry->second.permutations.end()) return nullptr;
		// (One a worker adopted that no in-order lookup has met is not there yet for the recording's warmup, as in order:
		// its pipelines are made where the draw makes them, with their recipes.)
		if (!unrecorded.empty() && unrecorded.contains(found->handle.id)) return nullptr;
		return &*found;
	}

	// (Mode 4) The table programs of a scene's recorded pairs, translated on the ahead pool (push_ahead: background threads
	// off the render CPUs) before a draw meets them, into the program entry's table jobs where the draw's own Get would post
	// its job: a draw whose table specialization and push data cursor are a job's finds it there (made, or moved to the
	// table workers if still queued) instead of posting one. Then each pair's table pipelines, one per recipe, once both of
	// its table programs are made (PipelinesAhead).
	std::function<void(std::function<void()>)> push_ahead;
	// (Set under the cache's m_mutex before the pools are reset at shutdown (FinishCompileWorkers): no job is pushed to the
	// ahead pool after it, so none makes a pool again; read under that lock too, by PushAhead and a job's `after`.)
	bool ahead_stopping = false;
	// (Under the cache's m_mutex) Table pipelines made ahead queued or building, which read their table permutations'
	// programs and modules: while any is, a dropped entry is retired, not freed (ReleaseRetired).
	uint32_t ahead_pipeline_builds = 0;
	// (Mode 4, the warmup thread in WarmScene) The programs of the recording's recipes (those of `only` where given)
	// marked as `scene`'s, not met since: the sweep sends them out last while the scene is current (SweepPlans). The
	// records decoded without the cache's lock (the warmup thread's own views), the programs marked under `mutex` (the
	// cache's); a program the cache lacks, or holds of other code, is left. A program two scenes list is the last warmed
	// one's; a scene left behind: its marks are not read, its plans age as any.
	void KeepScenePlans(uint32_t scene, const std::unordered_set<uint64_t>* only, Common::Mutex& mutex) {
		std::vector<uint8_t> needed(warm_records.size(), 0);
		for (const auto& words: warm_recipes) {
			if (only != nullptr && !only->contains(LocalShaderWarmup::RecipeKey(words))) continue;
			LocalShaderWarmup::PipelineRecord recipe;
			LocalShaderWarmup::Reader         reader {words};
			if (!LocalShaderWarmup::VisitPipeline(reader, recipe)) continue;
			for (const auto index: {recipe.vertex, recipe.pixel, recipe.compute})
				if (index < needed.size()) needed[index] = 1;
		}
		std::vector<std::pair<ProgramKey, uint64_t>> keys; // (the key, the code's digest)
		for (size_t i = 0; i < needed.size(); ++i) {
			if (needed[i] == 0) continue;
			LocalShaderWarmup::Record record;
			LocalShaderWarmup::Reader reader {warm_records[i]};
			if (!LocalShaderWarmup::Visit(reader, record)) continue;
			keys.emplace_back(ProgramKey {record.stage, record.hash, record.user_data_count,
			                              static_cast<uint32_t>(record.code.size()), record.static_key},
			                  SourceDigest(record.code, record.back_code));
		}
		Common::LockGuard lock(mutex);
		for (const auto& [key, digest]: keys) {
			const auto entry = programs.find(key);
			if (entry == programs.end() || entry->second.source_digest != digest) continue;
			entry->second.keep_scene = scene;
			entry->second.keep_met   = false;
		}
	}
	struct AheadSeed {
		ProgramKey                key;
		uint64_t                  digest = 0;
		LocalShaderWarmup::Record record;
	};
	// The table form of a seed's specialization, as Get's table branch makes it (table_portable 0: no byte-base offsets,
	// the indirect image's form; a dense root's for a vertex or pixel program only, as Get's).
	static ShaderRecompiler::IR::ResourceSpecialization AheadSpecialization(const AheadSeed& seed) {
		auto table_specialization = seed.record.specialization;
		for (auto& buffer: table_specialization.buffers) buffer.byte_base_offset = false;
		const auto stage = seed.record.stage;
		(void)ShaderRecompiler::IR::TableIndirectForm(table_specialization, nullptr,
		                                              TableDenseIndirectOn() &&
		                                                  (stage == ShaderType::Vertex || stage == ShaderType::Pixel));
		return table_specialization;
	}
	// The job of `seed`'s table program at `cursor`, put into its entry as Get's table branch makes one (under the cache's
	// m_mutex): the same inputs, but for the user data's values, which the translation does not read (the count only:
	// Translate's user_data_base / count, DetectEmbeddedVertexFetch's size; the values are the SRT walker's at the draw).
	// Null where the entry is not there or holds other code, or the job or a table permutation of it is there already.
	std::shared_ptr<TableJob> AheadJob(const AheadSeed& seed, uint32_t cursor) {
		const auto& record = seed.record;
		if (record.stage != ShaderType::Vertex && record.stage != ShaderType::Pixel) return nullptr;
		const auto entry = programs.find(seed.key);
		if (entry == programs.end() || entry->second.source_digest != seed.digest) return nullptr;
		auto& source               = entry->second;
		auto  table_specialization = AheadSpecialization(seed);
		// (KYTY_SPEC_PAIR_PUSH_FIT's reduced forms are not the plain program's: passed over; so is a refusal for push
		// constants made at another cursor, as Get's find passes it over.)
		for (const auto& job: source.table_jobs)
			if (job->push_data_cursor == cursor && job->specialization == table_specialization && !job->table_reduced)
				return nullptr;
		const bool push_fit = PairPushFitOn();
		for (const auto& p: source.permutations)
			if (p.table_mode && !p.table_reduced && !OverflowElsewhere(p, cursor, push_fit) &&
			    p.specialization == table_specialization &&
			    p.program.bindings.push_data_start_dword ==
			        ShaderRecompiler::IR::PushData::StartFor(cursor, p.program.bindings.ShaderDataDwords()))
				return nullptr;
		auto job              = std::make_shared<TableJob>();
		job->ahead            = true;
		job->device           = device;
		job->specialization   = std::move(table_specialization);
		job->push_data_cursor = cursor;
		job->code             = record.code;
		job->back_code        = record.back_code;
		job->user_data.assign(record.user_data_count, 0u);
		// (Get's options, field by field; then its table job's.)
		auto& options            = job->options;
		options.stage            = record.stage;
		options.enable_lod_stats = true;
		options.shader_hash      = record.hash;
		options.dump_ir          = Config::GetShaderLogDirection() != Config::ShaderLogDirection::Silent;
		options.early_dump       = options.dump_ir;
		options.dump_label       = record.stage == ShaderType::Vertex ? "ShaderRecompiler VS" : "ShaderRecompiler PS";
		if (record.stage == ShaderType::Vertex) {
			job->vertex               = record.vertex;
			options.input_info.vertex = &job->vertex;
			options.scratch_dwords    = job->vertex.scratch_size_dwords;
			options.user_data_base    = 8;
		} else {
			job->pixel               = record.pixel;
			options.input_info.pixel = &job->pixel;
			options.scratch_dwords   = job->pixel.scratch_size_dwords;
		}
		options.table_mode           = true;
		options.table_dead_user_data = TableDeadUserDataOn();
		options.table_dense_indirect = TableDenseIndirectOn();
		options.user_data            = job->user_data;
		options.back_code            = job->back_code;
		source.table_jobs.push_back(job);
		// The program's plan kept in memory until its first lookup (EnsurePlan), while pinned plans are fewer than half the
		// plans' budget (they count against it: SweepPlans takes other idle plans first); out of memory, read back on the
		// ahead pool, restored as a preload is (DrainLoadedPlans at the next flip, or TakeLoadedPlan at the lookup). The
		// ahead pool's programs were swept as any idle plan, and read back on the GPU thread or a worker at their first
		// lookup (a full specialization check after each restore).
		if (AheadPlanPinOn() && !source.plan_pinned && plan_pins < PlanBudget() / 2) {
			source.plan_pinned = true;
			++plan_pins;
			if (source.plan_out && !source.plan_loading && push_ahead && !ahead_stopping) {
				UnlistPlan(source);
				source.plan_loading = true;
				loads_tracked.insert(&source);
				push_ahead([loads = plan_loads, entry = &source, spilled = source.plan_spilled, erased = programs_erased] {
					LoadedPlan loaded;
					loaded.erased = erased;
					loaded.failed = !LoadPlanBytes(spilled, loaded.plan, loaded.linear); // (failed: the lookup reads it)
					std::lock_guard lock(loads->mutex);
					loads->plans[entry] = std::move(loaded);
				});
			}
		}
		return job;
	}
	void PushAhead(const std::shared_ptr<TableJob>& job) {
		if (ahead_stopping) return; // (shutdown: left unrun, freed with its entry)
		push_ahead([job, device = device] {
			if (!job->claimed.exchange(true, std::memory_order_acq_rel)) RunTableJob(*job, device);
		});
	}
	// A recorded pair's seeds and the fixed-function states of its recipes (each one pipeline of the pair the game made),
	// whose table pipelines are made on the ahead pool once both table programs are (PipelinesAhead).
	struct AheadPair {
		std::shared_ptr<AheadSeed>                     vertex, pixel; // (pixel null: a pair without a pixel shader)
		std::vector<LocalShaderWarmup::PipelineRecord> recipes;
	};
	// (The pipeline cache's, set in its constructor; called under its m_mutex.)
	std::function<void(const std::vector<LocalShaderWarmup::PipelineRecord>&, const Permutation&, const ShaderVertexInputInfo&,
	                   const Permutation*, const ShaderPixelInputInfo*)>
	    table_pipelines_ahead;
	// (Under the cache's m_mutex) `seed`'s table permutation at `cursor`. Its job made ahead and done is published first, as
	// the draw's Get publishes it (its table branch: the job out of the entry's jobs, the permutation finished from its
	// result and stored), which the draw then finds as one made. Null: not made yet (a job of a draw's own or still running),
	// refused, or the entry gone.
	Permutation* AheadPermutation(const AheadSeed& seed, uint32_t cursor) {
		const auto entry = programs.find(seed.key);
		if (entry == programs.end() || entry->second.source_digest != seed.digest) return nullptr;
		auto&      source               = entry->second;
		const auto table_specialization = AheadSpecialization(seed);
		const auto found                = std::ranges::find_if(source.table_jobs, [&](const auto& job) {
            return job->push_data_cursor == cursor && job->specialization == table_specialization && !job->table_reduced;
        });
		if (found != source.table_jobs.end()) {
			const auto job = *found;
			if (!job->ahead || !job->done.load(std::memory_order_acquire) || !job->result) return nullptr;
			source.table_jobs.erase(found);
			job->taken = true;
			const ShaderParams job_params {.code = job->code, .user_data = job->user_data, .hash = seed.record.hash,
			                               .back_code = job->back_code};
			auto permutation = FinishPermutation(job_params, job->options, *job->result, std::move(job->info),
			                                     ShaderRecompiler::IR::ResourceSpecialization {table_specialization}, job->module);
			permutation.table_mode = true;
			auto& stored           = source.permutations.emplace_back(std::move(permutation));
			CountPermutations(entry->first.stage, 1);
			if (!stored.handle) return nullptr;
			stored.ahead_unmet = true; // (until a lookup finds it: DropAheadUnmet)
			if (TableFormatIndexOn()) by_program.try_emplace(&stored.program, std::pair {&source, &stored});
			return &stored;
		}
		const bool push_fit = PairPushFitOn(); // (a refusal for push constants made at another cursor: passed over)
		for (auto& p: source.permutations)
			if (p.table_mode && !p.table_reduced && !OverflowElsewhere(p, cursor, push_fit) &&
			    p.specialization == table_specialization &&
			    p.program.bindings.push_data_start_dword ==
			        ShaderRecompiler::IR::PushData::StartFor(cursor, p.program.bindings.ShaderDataDwords()))
				return p.handle ? &p : nullptr;
		return nullptr;
	}
	// (Under the cache's m_mutex, at a scene's warmup before it posts its own: PipelineCache::DropTableAheadUnmet, after
	// the table pipelines) The bound on what the ahead pool holds: what the earlier scenes' batches made ahead that no draw
	// took goes.
	// - A job made ahead that no draw met (`promoted`: set by the Get that finds it unmade; one a Get finds made is taken at
	//   once, out of the jobs), not running: out of its entry's jobs (one still queued claimed first, so the pool skips it);
	//   freed with its last reference, its module with it (~TableJob).
	// - A table permutation published ahead that no lookup has found (`ahead_unmet`) and no table pipeline building now
	//   reads (`building`): its module destroyed and its slot made one no lookup matches: program cleared, no handle, no
	//   specialization, push data start PushData::DwordCount + 1, a value PushData::StartFor never returns (the cursor, at
	//   most DwordCount, or NoStart), so no scan comparing it with StartFor's matches it (Get's find, AheadJob's,
	//   AheadPermutation's, PostTableAhead's); table_mode kept, so no normal lookup matches it either. Out of by_program. The
	//   slot stays: draws hold pointers to the deque's other permutations, which an erase would move.
	// A later draw's lookup then finds none and makes it as with nothing made ahead: Get's table branch posts its own job,
	// the same translation over the draw's inputs (RunTableJob), the same SPIR-V; a new shader id, as any program made the
	// first time (ids are the session's, never recorded).
	void DropAheadUnmet(const std::unordered_set<const ShaderRecompiler::IR::CompiledShaderInfo*>& building) {
		for (auto& [key, source]: programs) {
			(void)key;
			for (auto it = source.table_jobs.begin(); it != source.table_jobs.end();) {
				const auto& job  = *it;
				const bool  drop = job->ahead && !job->promoted.load(std::memory_order_relaxed) &&
				                  (!job->claimed.exchange(true, std::memory_order_acq_rel) || job->done.load(std::memory_order_acquire));
				it = drop ? source.table_jobs.erase(it) : it + 1;
			}
			for (auto& permutation: source.permutations) {
				if (!permutation.ahead_unmet || building.contains(&permutation.program)) continue;
				by_program.erase(&permutation.program);
				DestroyShaderModule(device, permutation.handle.module);
				if (permutation.handle.module) LiveCounters::g_shader_modules.fetch_sub(1, std::memory_order_relaxed);
				permutation.handle                                 = {};
				permutation.program                                = {};
				permutation.program.bindings.push_data_start_dword = ShaderRecompiler::IR::PushData::DwordCount + 1u;
				permutation.specialization                         = {};
				permutation.ahead_unmet                            = false;
			}
		}
	}
	// (Under the cache's m_mutex) `pair`'s table pipelines, its vertex program's table permutation at `cursor` and its pixel
	// program's at 0 both made (else nothing: the later of the two jobs' after_done comes here again), queued on the ahead
	// pool by the pipeline cache (table_pipelines_ahead) where none is there for the key.
	void PipelinesAhead(const AheadPair& pair, uint32_t cursor) {
		if (!table_pipelines_ahead || ahead_stopping || pair.recipes.empty()) return;
		Permutation* vertex = AheadPermutation(*pair.vertex, cursor);
		if (vertex == nullptr) return;
		Permutation* pixel = pair.pixel != nullptr ? AheadPermutation(*pair.pixel, 0) : nullptr;
		if (pair.pixel != nullptr && pixel == nullptr) return;
		table_pipelines_ahead(pair.recipes, *vertex, pair.vertex->record.vertex, pixel,
		                      pixel != nullptr ? &pair.pixel->record.pixel : nullptr);
	}
	// The scene's recorded pairs (`recipes`, `only`: its recipe keys; null: all) whose vertex shader is a table one (no vertex
	// buffers): each pixel seed's table program at cursor 0, then, once it is made, its paired vertex seeds' at the cursor
	// after its push data (GetGraphicsPrograms looks the pixel program up first); a pair without a pixel shader's vertex
	// seed at 0. Each pair's table pipelines too, one per recipe of it, once both of its table programs are made (the
	// after_done of each job: whichever comes second finds both; PipelinesAhead). The seeds decoded here, off the lock; the
	// jobs put in under `mutex` (the cache's). Returns the jobs posted.
	size_t PostTableAhead(std::span<const std::span<const uint32_t>> records, const std::vector<std::vector<uint32_t>>& recipes,
	                      const std::unordered_set<uint64_t>* only, Common::Mutex& mutex) {
		if (!push_ahead) return 0;
		using Pairs = std::vector<std::shared_ptr<AheadPair>>;
		std::unordered_map<uint32_t, std::shared_ptr<AheadSeed>> seeds;
		std::unordered_map<uint32_t, std::shared_ptr<Pairs>>     by_pixel;
		Pairs                                                    vertex_alone;
		const auto seed_of = [&](uint32_t index) -> std::shared_ptr<AheadSeed> {
			if (index >= records.size()) return nullptr;
			if (const auto found = seeds.find(index); found != seeds.end()) return found->second;
			auto                      seed = std::make_shared<AheadSeed>();
			LocalShaderWarmup::Reader reader {records[index]};
			if (!LocalShaderWarmup::Visit(reader, seed->record)) seed = nullptr;
			if (seed != nullptr) {
				const auto& r = seed->record;
				seed->key     = {r.stage, r.hash, r.user_data_count, static_cast<uint32_t>(r.code.size()), r.static_key};
				seed->digest  = SourceDigest(r.code, r.back_code);
			}
			return seeds[index] = seed;
		};
		// (A pair once per vertex seed, its recipes gathered.)
		const auto pair_in = [&](Pairs& pairs, const std::shared_ptr<AheadSeed>& vertex, const std::shared_ptr<AheadSeed>& pixel,
		                         const LocalShaderWarmup::PipelineRecord& recipe) {
			auto found = std::ranges::find_if(pairs, [&](const auto& pair) { return pair->vertex == vertex; });
			if (found == pairs.end()) {
				auto pair    = std::make_shared<AheadPair>();
				pair->vertex = vertex;
				pair->pixel  = pixel;
				found        = pairs.insert(pairs.end(), std::move(pair));
			}
			(*found)->recipes.push_back(recipe);
		};
		for (const auto& words: recipes) {
			if (only != nullptr && !only->contains(LocalShaderWarmup::RecipeKey(words))) continue;
			LocalShaderWarmup::PipelineRecord recipe;
			LocalShaderWarmup::Reader         reader {words};
			if (!LocalShaderWarmup::VisitPipeline(reader, recipe) || recipe.compute != LocalShaderWarmup::NoShader) continue;
			if (recipe.vertex_input.binding_count != 0) continue; // (a table pair's vertex shader fetches no vertex buffer)
			const auto vertex = seed_of(recipe.vertex);
			if (vertex == nullptr || vertex->record.stage != ShaderType::Vertex) continue;
			if (recipe.pixel == LocalShaderWarmup::NoShader) {
				pair_in(vertex_alone, vertex, nullptr, recipe);
				continue;
			}
			const auto pixel = seed_of(recipe.pixel);
			if (pixel == nullptr || pixel->record.stage != ShaderType::Pixel) continue;
			auto& list = by_pixel[recipe.pixel];
			if (list == nullptr) list = std::make_shared<Pairs>();
			pair_in(*list, vertex, pixel, recipe);
		}
		size_t               posted  = 0;
		auto* const          self    = this;
		Common::Mutex* const lock_of = &mutex;
		// (A pair's vertex seed at `cursor`, under the lock; its pipelines from the job's after_done, or at once where no job
		// is posted (its table program there already, or another's job).)
		const auto post_vertex = [self, lock_of](const std::shared_ptr<AheadPair>& pair, uint32_t cursor) -> size_t {
			const auto job = self->AheadJob(*pair->vertex, cursor);
			if (job == nullptr) {
				self->PipelinesAhead(*pair, cursor);
				return 0;
			}
			job->after_done = [self, lock_of, pair, cursor](TableJob&) {
				Common::LockGuard relock(*lock_of);
				self->PipelinesAhead(*pair, cursor);
			};
			self->PushAhead(job);
			return 1;
		};
		// (The cache's lock a pair at a time: the GPU thread's lookups wait for one pair's jobs at most.)
		for (const auto& [index, pairs]: by_pixel) {
			const auto&       pixel = *seeds[index];
			Common::LockGuard lock(mutex);
			if (const auto job = AheadJob(pixel, 0)) {
				job->after = [self, lock_of, pairs, post_vertex](TableJob& made) {
					if (!made.result) return; // (refused in table mode: its pair is refused, nothing to pair)
					uint32_t cursor = 0;
					made.info.bindings.AdvancePushData(cursor);
					Common::LockGuard relock(*lock_of);
					if (self->ahead_stopping) return; // (shutdown: no more jobs)
					for (const auto& pair: *pairs) (void)post_vertex(pair, cursor);
				};
				// (The pairs whose vertex job ran first, or was not posted: their pipelines now.)
				job->after_done = [self, lock_of, pairs, held = seeds[index]](TableJob& made) {
					if (!made.result) return;
					Common::LockGuard relock(*lock_of);
					const auto*       published = self->AheadPermutation(*held, 0);
					if (published == nullptr) return;
					uint32_t cursor = 0;
					published->program.bindings.AdvancePushData(cursor);
					for (const auto& pair: *pairs) self->PipelinesAhead(*pair, cursor);
				};
				PushAhead(job);
				++posted;
				continue;
			}
			// (The pixel program's table permutation made already, at cursor 0: its vertex seeds at once.)
			const auto entry = programs.find(pixel.key);
			if (entry == programs.end() || entry->second.source_digest != pixel.digest) continue;
			const auto table_specialization = AheadSpecialization(pixel);
			for (const auto& p: entry->second.permutations) {
				if (!p.table_mode || p.table_reduced || !p.handle || p.specialization != table_specialization ||
				    p.program.bindings.push_data_start_dword !=
				        ShaderRecompiler::IR::PushData::StartFor(0, p.program.bindings.ShaderDataDwords()))
					continue;
				uint32_t cursor = 0;
				p.program.bindings.AdvancePushData(cursor);
				for (const auto& pair: *pairs) posted += post_vertex(pair, cursor);
				break;
			}
		}
		for (const auto& pair: vertex_alone) {
			Common::LockGuard lock(mutex);
			posted += post_vertex(pair, 0);
		}
		return posted;
	}

	void TranslateWarmup(Common::Mutex& mutex, bool background, const std::atomic<bool>& stop) {
		const auto begin = std::chrono::steady_clock::now();
		// At most a minute of start-up warmup (KYTY_SHADER_WARMUP_SECONDS; 0: all recorded inputs, as a precompile run,
		// KYTY_SHADER_WARMUP_ONLY, takes them): with an empty driver cache (the first launch, a driver update) its ~4400
		// pipelines took 4.5 minutes; the rest are built at their first use and cached from then on.
		uint32_t budget_seconds = std::getenv("KYTY_SHADER_WARMUP_ONLY") != nullptr ? 0 : 60;
		if (const char* value = std::getenv("KYTY_SHADER_WARMUP_SECONDS"); value && *value) {
			const auto end = value + std::strlen(value);
			const auto parsed = std::from_chars(value, end, budget_seconds);
			if (parsed.ec != std::errc {} || parsed.ptr != end || budget_seconds > 3600) budget_seconds = 0;
		}
		// (It bounds the wait in front of the game; beside it, the warmup goes on: what it does not make, the game makes
		// where first needed.)
		if (budget_seconds && !background) warm_deadline = begin + std::chrono::seconds(budget_seconds);
		const auto translate_deadline = background ? std::chrono::steady_clock::time_point::max() : warm_deadline;
		const size_t count = warm_records.size();
		warm_permutations.assign(count, nullptr);
		warm_total.store(count, std::memory_order_relaxed);
		warm_done.store(0, std::memory_order_relaxed);
		if (background) warm_phase.store(1, std::memory_order_release);
		size_t compiled = 0, left = 0, from_cache = 0;
		const uint32_t threads = WarmupThreads(background);
		// (The shader cache, where RunWarmup opened it.)
		DiskCache* const cache = disk.file != 0 ? &disk : nullptr;
		std::optional<WarmWorkers> workers;
		if (threads > 1 || background) workers.emplace(device, warm_records, threads, background, cache);
		for (size_t n = 0; n < count; ++n) {
			if (stop.load(std::memory_order_relaxed) || std::chrono::steady_clock::now() >= translate_deadline) {
				left = count - n;
				break;
			}
			if (!background) StartupProgress::Report("Preparing shaders", n, count);
			warm_done.store(n, std::memory_order_relaxed);
			const size_t index = WarmOrder(n, count, background);
			const auto   job   = workers ? workers->Take(index) : PrepareWarmJob(device, warm_records[index], cache);
			if (!job) continue;
			auto&          record = job->record;
			const uint64_t digest = SourceDigest(record.code, record.back_code);
			// The compiler consumes the user-data width; values are resolved anew by
			// MaterializeResources when the guest actually draws or dispatches.
			std::vector<uint32_t> user_data = std::move(job->user_data);
			auto                  options   = LocalShaderWarmup::Options(record, user_data);
			ProgramKey            key {record.stage, record.hash, record.user_data_count,
			                           static_cast<uint32_t>(record.code.size()), record.static_key};
			Common::LockGuard lock(mutex);
			auto entry = programs.find(key);
			if (entry != programs.end() && entry->second.source_digest != digest) {
				DropWarmJob(device, *job);
				continue;
			}
			if (entry != programs.end()) {
				const auto found = std::ranges::find_if(entry->second.permutations, [&](const auto& p) {
					return !p.table_mode && p.specialization == record.specialization &&
					       p.program.bindings.push_data_start_dword ==
					           ShaderRecompiler::IR::PushData::StartFor(record.push_cursor, p.program.bindings.ShaderDataDwords());
				});
				if (found != entry->second.permutations.end()) {
					warm_permutations[index] = &*found;
					// (One a worker adopted unrecorded is this record's, as when the warmup makes it before the game's
					// lookup; the game's find then records nothing.)
					if (!unrecorded.empty() && unrecorded.erase(found->handle.id) != 0) recorded_programs[found->handle.id] = uint32_t(index);
					DropWarmJob(device, *job);
					continue;
				}
			} else {
				warm_keys.push_back(key);
				entry = programs.try_emplace(std::move(key), std::move(job->plan)).first;
				entry->second.plan_spilled   = job->spilled;
				entry->second.plan_use       = plan_clock;
				entry->second.warm_code      = record.code;
				entry->second.warm_back_code = record.back_code;
				entry->second.source_digest  = digest;
			}
			ShaderParams params {record.code, std::move(user_data), record.hash, record.back_code};
			entry->second.permutations.push_back(FinishPermutation(params, options, job->result, std::move(job->info),
			                                                       std::move(record.specialization), job->module));
			CountPermutations(entry->first.stage, 1);
			job->module       = nullptr;
			auto& permutation = entry->second.permutations.back();
			recorded_programs[permutation.handle.id] = uint32_t(index);
			warm_permutations[index] = &permutation;
			from_cache += job->cached ? 1 : 0;
			if (++compiled % 1000 == 0) PipelineCacheLog("Shader warmup: compiling {}/{}", compiled, count);
		}
		workers.reset();
		PipelineCacheLog("Shader warmup: compiled {}/{} permutations in {} ms ({} threads{}{}); {} records left to the shader "
		    "prefetch", compiled, count,
		    std::chrono::duration_cast<std::chrono::milliseconds>(std::chrono::steady_clock::now() - begin).count(),
		    threads, background ? ", beside the game" : "",
		    cache != nullptr ? fmt::format(", {} from the shader cache", from_cache) : std::string(), left);
		if (cache != nullptr) {
			SaveDiskCache(*cache, true);
			std::lock_guard lock(cache->mutex);
			decltype(cache->warm_plans)().swap(cache->warm_plans);
		}
	}
	// (tirones-16gb, KYTY_RUTA) Los registros `indices` de warm_records que aun no tienen permutacion (warm_permutations
	// nulo: FindRecorded no la encontro), traducidos en `threads` hilos de fondo y registrados por este hilo bajo `mutex`,
	// uno a uno, como TranslateWarmup junto al juego (el mismo cuerpo: el programa nuevo con su plan, o la permutacion que
	// le falta a uno que el juego ya hizo, solo del mismo codigo). La cache de disco se lee (TakeDiskTranslation: el
	// SPIR-V ya traducido en sesiones anteriores, ~1 ms) y no se escribe (`keep` false). Devuelve {hechas, de la cache}.
	std::pair<size_t, size_t> TranslateRuta(Common::Mutex& mutex, std::span<const uint32_t> indices, uint32_t threads,
	                                        const std::atomic<bool>& stop) {
		DiskCache* cache = nullptr;
		{
			std::lock_guard lock(disk.open_mutex);
			if (disk.opened && disk.file != 0 && !disk.by_key.empty()) cache = &disk;
		}
		std::vector<uint32_t> todo;
		for (const auto index: indices)
			if (index < warm_records.size() && index < warm_permutations.size() && warm_permutations[index] == nullptr)
				todo.push_back(index);
		if (todo.empty()) return {0, 0};
		std::mutex                                                 made_mutex;
		std::condition_variable                                    made_ready;
		std::vector<std::pair<uint32_t, std::unique_ptr<WarmJob>>> made;
		uint32_t                                                   workers_done = 0;
		std::atomic<size_t>                                        next {0};
		threads = std::clamp<uint32_t>(threads, 1, static_cast<uint32_t>(todo.size()));
		size_t compiled = 0, from_cache = 0;
		{
			std::vector<std::jthread> pool;
			for (uint32_t t = 0; t < threads; ++t)
				pool.emplace_back([&] {
					LocalPlatform::SetThreadName("Kyty.Warmup");
					LocalPlatform::MakeBackgroundThread(std::getenv("KYTY_RENDER_CPUS"));
					for (size_t n; !stop.load(std::memory_order_relaxed) && (n = next.fetch_add(1, std::memory_order_relaxed)) < todo.size();) {
						auto job = PrepareWarmJob(device, warm_records[todo[n]], cache, false);
						if (!job) continue;
						{
							std::lock_guard lock(made_mutex);
							made.emplace_back(todo[n], std::move(job));
						}
						made_ready.notify_one();
					}
					{
						std::lock_guard lock(made_mutex);
						workers_done++;
					}
					made_ready.notify_one();
				});
			for (bool finished = false; !finished;) {
				std::vector<std::pair<uint32_t, std::unique_ptr<WarmJob>>> batch;
				{
					std::unique_lock lock(made_mutex);
					made_ready.wait(lock, [&] { return !made.empty() || workers_done == threads; });
					batch.swap(made);
					finished = workers_done == threads;
				}
				for (auto& [index, job]: batch) {
					auto&          record = job->record;
					const uint64_t digest = SourceDigest(record.code, record.back_code);
					std::vector<uint32_t> user_data = std::move(job->user_data);
					auto                  options   = LocalShaderWarmup::Options(record, user_data);
					ProgramKey            key {record.stage, record.hash, record.user_data_count,
					                           static_cast<uint32_t>(record.code.size()), record.static_key};
					Common::LockGuard lock(mutex);
					auto entry = programs.find(key);
					if (entry != programs.end() && entry->second.source_digest != digest) {
						DropWarmJob(device, *job);
						continue;
					}
					if (entry != programs.end()) {
						const auto found = std::ranges::find_if(entry->second.permutations, [&](const auto& p) {
							return !p.table_mode && p.specialization == record.specialization &&
							       p.program.bindings.push_data_start_dword ==
							           ShaderRecompiler::IR::PushData::StartFor(record.push_cursor, p.program.bindings.ShaderDataDwords());
						});
						if (found != entry->second.permutations.end()) {
							// (El juego la hizo mientras tanto: la suya, como en TranslateWarmup.)
							warm_permutations[index] = &*found;
							if (!unrecorded.empty() && unrecorded.erase(found->handle.id) != 0) recorded_programs[found->handle.id] = index;
							DropWarmJob(device, *job);
							continue;
						}
					} else {
						entry = programs.try_emplace(std::move(key), std::move(job->plan)).first;
						entry->second.plan_spilled   = job->spilled;
						entry->second.plan_use       = plan_clock;
						entry->second.warm_code      = record.code;
						entry->second.warm_back_code = record.back_code;
						entry->second.source_digest  = digest;
					}
					ShaderParams params {record.code, std::move(user_data), record.hash, record.back_code};
					entry->second.permutations.push_back(FinishPermutation(params, options, job->result, std::move(job->info),
					                                                       std::move(record.specialization), job->module));
					CountPermutations(entry->first.stage, 1);
					job->module       = nullptr;
					auto& permutation = entry->second.permutations.back();
					recorded_programs[permutation.handle.id] = index;
					warm_permutations[index]                 = &permutation;
					from_cache += job->cached ? 1 : 0;
					++compiled;
				}
			}
		}
		// (Parado a medias: lo que quedo hecho sin registrar suelta su modulo.)
		for (auto& [index, job]: made)
			if (job) DropWarmJob(device, *job);
		return {compiled, from_cache};
	}
	LocalShaderWarmup::Cache warmup;
	// The warmup's view of the recording (LoadWarmup), each record's permutation (TranslateWarmup) and the keys of the
	// programs it made (the shader prefetch leaves their static inputs out); all freed once it is done.
	std::vector<std::span<const uint32_t>> warm_records;
	std::vector<std::vector<uint32_t>>     warm_recipes;
	std::vector<ProgramKey>                warm_keys;
	// A warmup beside the game, for the HUD (PipelineCache::GetPrefetchProgress): its phase (0: none, 1: shaders, 2:
	// pipelines) and progress.
	std::atomic<uint32_t> warm_phase {0};
	std::atomic<size_t>   warm_done {0}, warm_total {0};
	std::unordered_map<uint64_t, uint32_t> recorded_programs;
	std::vector<Permutation*> warm_permutations;
	std::chrono::steady_clock::time_point warm_deadline = std::chrono::steady_clock::time_point::max();
	uint32_t RecordedIndex(const ShaderProgram& program) const {
		const auto it = recorded_programs.find(program.id);
		return it == recorded_programs.end() ? LocalShaderWarmup::NoShader : it->second;
	}

	explicit ProgramCache(vk::Device device): device(device) {
		lookup_key.static_state.reserve(MaxStaticKeyWords);
	}
	~ProgramCache() {
		ReleaseRetired(true);
		for (const auto& [key, entry]: programs) {
			(void)key;
			for (const auto& permutation: entry.permutations) {
				DestroyShaderModule(device, permutation.handle.module);
				if (permutation.handle.module) LiveCounters::g_shader_modules.fetch_sub(1, std::memory_order_relaxed);
			}
		}
	}

	std::unordered_map<ProgramKey, SourceEntry, ProgramKeyHash> programs;
	// While a warmup runs beside the game (PipelineCache::RunWarmup): programs whose recorded code the game no longer
	// has (Get) wait here, their modules alive, until it is done (it may be making their pipelines).
	bool                                       warming = false;
	std::vector<decltype(programs)::node_type> retired;
	// (`all`: the cache's end. Else none while table pipelines made ahead are queued or building (mode 4): the last done
	// releases them, RunAheadTablePipeline.)
	void ReleaseRetired(bool all = false) {
		if (!all && (ahead_pipeline_builds != 0 || unlocked_readers != 0)) return;
		for (auto& node: retired)
			for (const auto& permutation: node.mapped().permutations) {
				DestroyShaderModule(device, permutation.handle.module);
				if (permutation.handle.module) LiveCounters::g_shader_modules.fetch_sub(1, std::memory_order_relaxed);
			}
		retired.clear();
	}
	// Programs Get translated itself (none the warmup or the prefetch had), and the time it took.
	uint64_t render_translations = 0;
	double   render_translate_ms = 0.0;
	// Native XPR re-evaluation: compiled program -> its source and permutation.
	std::unordered_map<const ShaderRecompiler::IR::CompiledShaderInfo*,
	                   std::pair<SourceEntry*, const Permutation*>>
	    by_program;
	ProgramKey                                                  lookup_key;
	vk::Device                                                  device;
	uint64_t                                                    next_shader_id = 0;
};
thread_local std::shared_ptr<const std::atomic<bool>> PipelineCache::ProgramCache::t_table_waiting;

// A pipeline a CompileWorkers thread creates; `done` publishes the finished object.
struct PipelineCache::PendingComputePipeline {
	std::unique_ptr<Pipeline> pipeline = std::make_unique<Pipeline>();
	ShaderComputeInputInfo    input_info;
	vk::ShaderModule          module = nullptr;
	std::atomic<bool>         done {false};
};

struct PipelineCache::PendingGraphicsPipeline {
	std::unique_ptr<Pipeline> pipeline = std::make_unique<Pipeline>();
	PipelineRenderingState    rendering;
	PipelineVertexInputState  vertex_input;
	PipelineStaticParameters  static_params;
	ShaderVertexInputInfo     vs_input_info;
	ShaderPixelInputInfo      ps_input_info;
	bool                      ps_active = false;
	ShaderProgram             vertex_program;
	ShaderProgram             pixel_program;
	bool                      native_bindings = false;
	std::atomic<bool>         done {false};
	// (Mode 4) Made ahead of its draw from a recorded recipe (the pipeline cache's table_pipelines_ahead). `claimed`: its
	// build taken by a worker (the ahead pool's, or the table workers' once a draw met it unbuilt: `promoted`).
	bool              ahead = false;
	std::atomic<bool> claimed {false}, promoted {false};
};

// Threads that create pipelines off the render thread (vkCreate* calls are thread-safe, and the
// Vulkan recording layer only intercepts the render thread's own calls).
class PipelineCache::CompileWorkers {
public:
	// background: below-normal priority off the render CPUs, and jobs still queued at shutdown are dropped.
	explicit CompileWorkers(uint32_t count, bool background = false): m_background(background) {
		for (uint32_t i = 0; i < count; i++)
			m_threads.emplace_back([this] {
				if (m_background) LocalPlatform::MakeBackgroundThread(std::getenv("KYTY_RENDER_CPUS"));
				Run();
			});
	}
	~CompileWorkers() {
		{
			std::lock_guard lock(m_mutex);
			m_stop = true;
		}
		m_wake.notify_all();
		for (auto& thread: m_threads) thread.join();
	}
	KYTY_CLASS_NO_COPY(CompileWorkers);
	// (Mode 4, the table workers) Three lanes, each in push order: a worker takes the park lane's front first (a compile a
	// worker entry is parked on: ParkCompiling), then the asked-for lane's (a job something waits for: every job outside
	// mode 4), and the background lane's (plan preloads, housekeeping) only when both are empty, so a preload never starts
	// while an asked-for job is queued. Exact: a job's result does not depend on when a background thread runs it. A
	// lookup never waits on a preload (it reads a plan still loading itself: TakeLoadedPlan).
	enum class Lane : uint8_t { Asked, Background, Park };
	void Push(std::function<void()> job, Lane lane = Lane::Asked) {
		{
			std::lock_guard lock(m_mutex);
			(lane == Lane::Park ? m_park : lane == Lane::Background ? m_low : m_jobs).push_back(std::move(job));
		}
		m_wake.notify_one();
	}

private:
	void Run() {
		// A thread idle for IdleRelease after a job gives the translator's per-thread scratch back (ShaderRecompiler::
		// ReleaseThreadScratch): kept between a burst's programs, a buffer of it is up to ~8 MiB, and every thread of these
		// pools that once translated a big program held them for the rest of the session (at 1-1: decode vectors of 4-7
		// MiB and SPIR-V sections of 1-3 MiB, ~35 MiB).
		constexpr auto IdleRelease = std::chrono::seconds(5);
		bool           worked      = false;
		for (;;) {
			std::function<void()> job;
			{
				std::unique_lock lock(m_mutex);
				const auto       ready = [this] { return m_stop || !m_jobs.empty() || !m_park.empty() || !m_low.empty(); };
				if (worked && !m_wake.wait_for(lock, IdleRelease, ready)) {
					lock.unlock();
					ShaderRecompiler::ReleaseThreadScratch();
					worked = false;
					lock.lock();
				}
				m_wake.wait(lock, ready);
				// Queued jobs still run at shutdown: their pipelines are destroyed with the rest.
				if ((m_jobs.empty() && m_park.empty() && m_low.empty()) || (m_stop && m_background)) return;
				auto& lane = !m_park.empty() ? m_park : !m_jobs.empty() ? m_jobs : m_low;
				job        = std::move(lane.front());
				lane.pop_front();
			}
			job();
			worked = true;
		}
	}

	std::mutex                        m_mutex;
	std::condition_variable           m_wake;
	std::deque<std::function<void()>> m_jobs;
	std::deque<std::function<void()>> m_park; // (mode 4: the compiles parked worker entries wait on)
	std::deque<std::function<void()>> m_low;  // (mode 4: plan preloads, housekeeping)
	bool                              m_stop = false;
	const bool                        m_background;
	std::vector<std::thread>          m_threads;
};

PipelineCache::CompileWorkers& PipelineCache::Workers() {
	if (m_compile_workers == nullptr) {
		// The native XPR variants a new area brings (hundreds, ~100 ms each in no cache, unoptimized or not): two
		// threads queued them for seconds (their draws on the normal path meanwhile). Background threads.
		m_compile_workers = std::make_unique<CompileWorkers>(std::max(2u, BackgroundCpus() / 4u), true);
	}
	return *m_compile_workers;
}

PipelineCache::CompileWorkers& PipelineCache::TableWorkers() {
	if (m_table_workers == nullptr) {
		// As many as the shader prefetch's (background threads: they take no time the game's threads want).
		m_table_workers = std::make_unique<CompileWorkers>(std::max(2u, BackgroundCpus() / 2u), true);
	}
	return *m_table_workers;
}

PipelineCache::CompileWorkers& PipelineCache::AheadWorkers() {
	if (m_ahead_workers == nullptr) {
		// (A quarter of the table workers': background threads, behind nothing a draw waits for.)
		m_ahead_workers = std::make_unique<CompileWorkers>(std::max(1u, BackgroundCpus() / 8u), true);
	}
	return *m_ahead_workers;
}

// KYTY_FMASK_FONDO's translations and pipelines (FondoCompute, TryCreateComputePipelineFondo): one background thread
// (below normal priority, off KYTY_RENDER_CPUS), so they take no more than one core from the game. (parpadeo-23: two with
// 8 CPUs or more. What waits here is dispatches missing from the picture: log 20261222-200949, 47 pipelines no cache held,
// 43.7 s one after another, the last ones 38 s behind the first.)
PipelineCache::CompileWorkers& PipelineCache::FondoWorkers() {
	if (m_fondo_workers == nullptr) m_fondo_workers = std::make_unique<CompileWorkers>(BackgroundCpus() >= 8u ? 2u : 1u, true);
	return *m_fondo_workers;
}

PipelineCache::CompileWorkers& PipelineCache::OptimizeWorkers() {
	if (m_optimize_workers == nullptr) {
		m_optimize_workers = std::make_unique<CompileWorkers>(std::max(2u, BackgroundCpus() / 4u), true);
	}
	return *m_optimize_workers;
}

// A pipeline no cache holds: compiled unoptimized now (VK_PIPELINE_CREATE_DISABLE_OPTIMIZATION_BIT) and optimized on a
// worker, or optimized before its first use (up to seconds on NVIDIA). Unoptimized first on NVIDIA, where it was
// measured (~100x faster to compile) and tested, and on Mesa's RADV: an RX 9070 XT with a cold cache (Mesa 26.2.5,
// Boletaria 1-1 from the title, 105 s) stalled 17.8 s on compiles in 26 frames instead of 31.4 s in 51, and every one of
// the 821 unoptimized pipelines was replaced by its optimized build. (An AMD RX 6700 XT's driver crash at the first
// compute pipelines, which kept AMD's Windows driver out, was native wave64 on RDNA2: the unoptimized build was not the
// cause; that driver is not measured yet.) KYTY_PIPELINE_FAST_BUILD=1 / 0 chooses either on any GPU.
static PipelineBuild FirstBuild(const GraphicContext& graphics) {
	static const int fast = [] {
		const char* value = std::getenv("KYTY_PIPELINE_FAST_BUILD");
		return value == nullptr ? -1 : (std::string_view(value) != "0" ? 1 : 0);
	}();
	static const bool measured = [&] {
		constexpr uint32_t NvidiaVendor = 0x10DE;
		if (graphics.GetPhysicalDeviceProperties().vendorID == NvidiaVendor) return true;
		vk::PhysicalDeviceDriverProperties driver {};
		vk::PhysicalDeviceProperties2      properties {};
		properties.pNext = &driver;
		graphics.physical_device.getProperties2(&properties);
		return driver.driverID == vk::DriverId::eMesaRadv;
	}();
	return fast == 1 || (fast == -1 && measured) ? PipelineBuild::Fast : PipelineBuild::Full;
}

// An unoptimized pipeline (PipelineBuild::Fast): `build` compiles the optimized one on a worker, into
// a copy with the same layouts; PromoteOptimized() puts it in place.
void PipelineCache::BuildOptimized(Pipeline& pipeline, std::function<void(Pipeline&)> build) {
	if (!pipeline.unoptimized) return;
	m_unoptimized_builds++;
	m_optimizing.push_back(&pipeline);
	pipeline.optimized = std::make_shared<OptimizedBuild>();
	auto layouts       = pipeline;
	layouts.pipeline   = nullptr;
	layouts.optimized  = nullptr;
	OptimizeWorkers().Push([this, optimized = pipeline.optimized, layouts, build = std::move(build)]() mutable {
		if (!m_stopping.load(std::memory_order_relaxed)) build(layouts);
		optimized->pipeline = layouts.pipeline;
		optimized->done.store(true, std::memory_order_release);
		m_optimized_builds.fetch_add(1, std::memory_order_release);
		MainPipelineDone();
	});
}

void PipelineCache::PromoteFinished() {
	Common::LockGuard lock(m_mutex);
	PromoteOptimized();
	m_program_cache->SweepPlans();
	EvictIdlePipelines();
}

namespace {
// The flips (EvictIdlePipelines) and what eviction did (ReportSession).
std::atomic<uint32_t> g_pipeline_flip {1};
struct {
	std::atomic<uint64_t> kept {0}, evicted {0}, remade {0}, remake_us {0}, remake_max_us {0}, scene {0};
} g_pipeline_evictions;

// KYTY_PIPELINE_EVICT: 0 keeps every pipeline, 2 (a test) evicts whatever the video memory in use; set, it evicts on any
// GPU, else only on one short of video memory (GraphicContext::small_video_memory, under 12 GiB). KYTY_PIPELINE_EVICT_SECONDS:
// the idle time (default 180 s, at least 5).
struct EvictSettings {
	bool                     set    = false;
	bool                     on     = true;
	bool                     always = false;
	std::chrono::nanoseconds idle   = std::chrono::seconds(180);
};
const EvictSettings& PipelineEvictSettings() {
	static const EvictSettings settings = [] {
		EvictSettings out;
		const char*   evict   = std::getenv("KYTY_PIPELINE_EVICT");
		const char*   seconds = std::getenv("KYTY_PIPELINE_EVICT_SECONDS");
		out.set               = evict != nullptr && *evict != '\0';
		out.on                = !out.set || std::string_view(evict) != "0";
		out.always            = out.set && std::string_view(evict) == "2";
		if (seconds != nullptr && *seconds != '\0')
			out.idle = std::chrono::seconds(std::max<uint64_t>(std::strtoull(seconds, nullptr, 10), 5));
		return out;
	}();
	return settings;
}

// Whether the worlds the game left take their pipelines along (EvictIdlePipelines): with 16 GiB or less for the emulator
// (LocalPlatform::EmulatorMemory), where the NVIDIA driver's ~220 KB of RAM a pipeline counts (16 GB, six worlds: its
// pools 2.0 GB kept, 1.0 GB swept), or
// KYTY_PIPELINE_EVICT set. With more RAM the sweep saved nothing needed and cost its remakes: an RTX 2080 Ti (32 GB)
// remade 1,096 of them from the static store at 4.8 ms each, up to 137 ms (issue #129), not the 0.4 ms of a 5090.
bool SweepsWorldsLeft() {
	static const bool sweeps = [] {
		const auto ram = LocalPlatform::EmulatorMemory();
		return PipelineEvictSettings().set || (ram != 0 && ram <= (uint64_t {16} << 30u));
	}();
	return sweeps;
}

// A pipeline made now: the flip it was made at as its last use (not idle before a first binding); and whether it keeps
// how to make it again (made of the static store's, where it may be evicted: only there, for the inputs it keeps).
bool KeepsRemake(GraphicContext& graphics, PipelineCache::Pipeline& pipeline, bool from_store) {
	const auto& settings = PipelineEvictSettings();
	pipeline.last_flip   = g_pipeline_flip.load(std::memory_order_relaxed);
	// (Where the game reports its worlds and they are swept (SweepsWorldsLeft), on any GPU: the worlds it leaves take
	// their pipelines along.)
	const bool scenes = SceneTags::Generation() != 0 && SweepsWorldsLeft();
	if (!settings.on || (!settings.set && !graphics.small_video_memory && !scenes) || !from_store) return false;
	g_pipeline_evictions.kept.fetch_add(1, std::memory_order_relaxed);
	return true;
}
} // namespace

// What a graphics pipeline is made of, as its remake keeps it, without the draw's resource values
// (ShaderStageRuntime::resources: no part of the pipeline). Cold memory once made.
struct PipelineCache::GraphicsMakeInputs {
	PipelineRenderingState   rendering;
	PipelineVertexInputState vertex_input;
	PipelineStaticParameters static_params;
	ShaderPixelInputInfo     ps_input_info;
	ShaderProgram            vertex_program;
	ShaderProgram            pixel_program;
	bool                     ps_active       = false;
	bool                     native_bindings = false;
	bool                     table           = false; // the table pipelines' driver cache
	// The vertex input info as a warmup record holds it (LocalShaderWarmup::VisitVertexInput: what pipeline creation
	// reads of it), and its program. Whole, its three 32-slot arrays made ~10 KB of a remake's ~11 (16 GB policy at 1-1:
	// 1,337 remakes held 14.6 MiB, growing with the pipelines of every world played).
	std::vector<uint32_t>                           vs_input_words;
	const ShaderRecompiler::IR::CompiledShaderInfo* vs_program = nullptr;

	void SetVertexInput(const ShaderVertexInputInfo& info) {
		LocalShaderWarmup::Writer writer; // (only reads it)
		EXIT_IF(!LocalShaderWarmup::VisitVertexInput(writer, const_cast<ShaderVertexInputInfo&>(info)));
		vs_input_words = std::move(writer.words);
		vs_input_words.shrink_to_fit();
		vs_program = info.stage.program;
	}
};

std::shared_ptr<const std::function<void(PipelineCache::Pipeline&)>>
PipelineCache::GraphicsRemake(GraphicsMakeInputs inputs) {
	inputs.ps_input_info.stage.resources = {};
	return std::make_shared<const std::function<void(Pipeline&)>>([this, in = std::move(inputs)](Pipeline& target) {
		const auto                vs_input_info = std::make_unique<ShaderVertexInputInfo>();
		LocalShaderWarmup::Reader reader {in.vs_input_words};
		EXIT_IF(!LocalShaderWarmup::VisitVertexInput(reader, *vs_input_info) || reader.cursor != in.vs_input_words.size());
		vs_input_info->stage.program = in.vs_program;
		CreatePipelineInternal(m_graphics, target, in.rendering, in.vertex_input, *vs_input_info, in.vertex_program,
		                       in.ps_active ? &in.ps_input_info : nullptr, in.pixel_program, in.static_params,
		                       in.table ? TablePipelineCache() : m_driver_cache, in.native_bindings, PipelineBuild::Full);
	});
}

vk::Pipeline BindPipelineHandle(const PipelineCache::Pipeline& pipeline) {
	pipeline.last_flip = g_pipeline_flip.load(std::memory_order_relaxed);
	if (pipeline.recipe != 0) {
		// (esperas-render, KYTY_WARM_ARRANQUE) generation + 1: la generacion 0 (antes del primer mapa, el arranque) tambien
		// se apunta; antes scene_noted (0 al nacer) == 0 la daba por apuntada y lo ligado en el titulo nunca se calentaba.
		// Mismo coste que antes: una vez por pipeline y escena.
		if (const auto generation = SceneTags::Generation() + 1; pipeline.scene_noted != generation) {
			pipeline.scene_noted = generation;
			SceneTags::NoteUse(pipeline.recipe);
			// (KYTY_RUTA: la primera vez que se liga en esta visita a la escena; apagado, una carga relajada.)
			if (SceneRuta::Activa()) SceneRuta::NoteUse(SceneTags::Current(), pipeline.recipe);
			// (ram-emulador, KYTY_RUTA_TOPE) El primer ligado de una que hizo la ruta: deja de ser especulativa. Aqui, una vez
			// por pipeline y escena (no en cada draw); el intercambio hace exacta la cuenta si dos hilos la ligan a la vez.
			if (__atomic_load_n(&pipeline.ruta_sin_ligar, __ATOMIC_RELAXED) != 0 &&
			    __atomic_exchange_n(&pipeline.ruta_sin_ligar, uint8_t {0}, __ATOMIC_RELAXED) != 0) {
				RamEmulador::R().vivas.fetch_sub(1, std::memory_order_relaxed);
				RamEmulador::R().ligadas.fetch_add(1, std::memory_order_relaxed);
			}
		}
	}
	if (pipeline.pipeline != nullptr || pipeline.remake == nullptr) return pipeline.pipeline;
	// Made again as it was made (its layouts are the shared ones for its bindings: the same), from the static store.
	const auto              start = std::chrono::steady_clock::now();
	PipelineCache::Pipeline made;
	(*pipeline.remake)(made);
	EXIT_IF(made.pipeline == nullptr || made.pipeline_layout != pipeline.pipeline_layout ||
	        made.descriptor_set_layout != pipeline.descriptor_set_layout);
	const_cast<PipelineCache::Pipeline&>(pipeline).pipeline = made.pipeline;
	const auto us = static_cast<uint64_t>(
	    std::chrono::duration_cast<std::chrono::microseconds>(std::chrono::steady_clock::now() - start).count());
	g_pipeline_evictions.remade.fetch_add(1, std::memory_order_relaxed);
	g_pipeline_evictions.remake_us.fetch_add(us, std::memory_order_relaxed);
	// (ram-emulador, KYTY_RUTA_TOPE) Una que se llevo el tope de la ruta y un draw ha ligado despues: cuenta para apagarlo.
	if (__atomic_load_n(&pipeline.ruta_fuera, __ATOMIC_RELAXED) != 0 &&
	    __atomic_exchange_n(&pipeline.ruta_fuera, uint8_t {0}, __ATOMIC_RELAXED) != 0)
		RamEmulador::R().rehechas.fetch_add(1, std::memory_order_relaxed);
	if (us > g_pipeline_evictions.remake_max_us.load(std::memory_order_relaxed))
		g_pipeline_evictions.remake_max_us.store(us, std::memory_order_relaxed);
	return pipeline.pipeline;
}

// (EvictIdlePipelines, on the GPU thread, adds to the count, a release, after it destroyed and cleared the handles: a
// weave worker that reads it before its first handle read, and finds it unmoved at the turn, read no handle an eviction
// cleared; one that reads it moved reads none of those handles as it was before the clear.)
uint64_t PipelineEvictionCount() {
	return g_pipeline_evictions.evicted.load(std::memory_order_acquire);
}

// With the video memory in use within EvictMargin of the GPU's budget (checked every CheckFlips flips), up to MaxEvictions
// a check of the pipelines the static store gave that no binding used for KYTY_PIPELINE_EVICT_SECONDS (default 180, at
// least 5) leave it: their handles destroyed (BindPipelineHandle makes one again from the store, ~1-2 ms). Their shader
// code is video memory: on an 8 GB GPU, a 5-minute 1-1 tour took the driver's share 0.6 -> 1.0 GB while the video memory
// in use went past the budget (7.7 GB of 7.25); evicting every pipeline idle for 5 s there (a test: 9,946 evicted, 6,188
// made again at 1.1 ms each, fps unchanged) kept it at 0.8 GB. Not those an optimized build will replace, and none while
// a speculative translation (KYTY_SPECULATE) is going on or has a result unfinished: its worker binds pipelines, its
// commands hold them until the result is finished. The time since a pipeline's last binding is what keeps its
// handle out of commands still to run: GPU work is never minutes behind. Only pipelines in this cache's maps: a worker's
// result enters them on this thread, its remake set before (PipelineEvictSettings, KeepsRemake).
void PipelineCache::EvictIdlePipelines() {
	const auto& settings = PipelineEvictSettings();
	constexpr uint32_t CheckFlips   = 60;
	constexpr size_t   MaxEvictions = 256;
	constexpr uint64_t EvictMargin  = uint64_t {512} << 20u;
	const uint32_t     flip         = g_pipeline_flip.fetch_add(1, std::memory_order_relaxed) + 1;
	const auto         now          = std::chrono::steady_clock::now();
	m_flip_times[flip % m_flip_times.size()] = now.time_since_epoch().count();
	// A world the game left (SceneTags::Enter; with 20 GiB of RAM or less, SweepsWorldsLeft): once the one it went to was
	// played for SceneSettle, the pipelines no
	// binding used since the change - and none of the new world's recorded ones, which the warmup made for its places not
	// reached yet - leave whatever the video memory, a pass a check until one finds none. Each held ~220 KB of the NVIDIA
	// driver's RAM and video memory for its code, until the session ended. 16 GB policy, 1-1 -> five worlds -> 1-1, 60 s
	// in each: the driver's pools 0.87 -> 2.01 GB kept, 0.84 -> 0.98 GB with those pipelines evicted (private 4.2 -> 2.8
	// GB more); a pipeline evicted and bound again is made from the static store (~0.4 ms there). Where the warmup made
	// every recorded pipeline (a world it did not know yet), those of the other worlds go too.
	// The world just left keeps its pipelines (those bound since the world before it began): players go back through
	// the Nexus, and its sweep made each return remake them all (issue #85, an RTX 2060 back in Boletaria: 3,858 made
	// again at ~1.7 ms, 6.5 s of compiles in 64 s). Worlds further back go as before.
	constexpr auto SceneSettle = std::chrono::seconds(60);
	if (const auto generation = SceneTags::Generation(); generation != m_scene_generation) {
		m_scene_generation = generation;
		m_prev_scene_flip  = m_scene_flip;
		m_scene_flip       = flip;
		m_scene_since      = now;
		m_scene_swept      = false;
	}
	// (Under KYTY_SPECULATE a translation or an unfinished result is live most of the time: a check that finds one is
	// tried again at the next flip, until one finds none.)
	if (flip % CheckFlips == 0) m_evict_due = true;
	if (!settings.on || !m_evict_due || kyty_local_speculations_live.load(std::memory_order_relaxed) != 0) return;
	m_evict_due = false;
	const bool scene_left = SweepsWorldsLeft() && !m_scene_swept && now - m_scene_since >= SceneSettle;
	// (ram-emulador, KYTY_RUTA_TOPE; 0 = como antes) Las pipelines que hizo el precalentado por ruta y ningun draw ha
	// ligado: con mas vivas que el tope + RutaMargen, las mas antiguas (por fotograma de creacion) salen por este mismo
	// camino. Log 20261221-193814-207: la ruta hizo 5959 y el juego ligo 2066 (699 del hilo de render): >= 4592 sin ligar,
	// ~0,22-0,30 MiB de RAM del driver cada una (sus pools 1913 -> 2995 MiB mientras se hacian ~3630). Solo las que NUNCA
	// se ligaron y llevan RutaEdad o mas hechas (el minimo de upstream para una sin uso son 5 s): ningun comando puede
	// tenerlas. Si un draw liga despues una expulsada, se rehace del almacen (lo que haria un PC de 16 GB sin ruta), y
	// si vuelve una de cada cuatro o mas el tope se apaga para el resto de la sesion.
	constexpr auto RutaEdad  = std::chrono::seconds(20);
	auto&          ruta      = RamEmulador::R();
	const uint32_t ruta_tope = m_ruta ? RamEmulador::RutaTope() : 0u;
	if (ruta_tope != 0 && ruta.apagado.load(std::memory_order_relaxed) == 0 &&
	    RamEmulador::RutaVuelven(ruta.fuera.load(std::memory_order_relaxed), ruta.rehechas.load(std::memory_order_relaxed))) {
		ruta.apagado.store(1, std::memory_order_relaxed);
		std::printf("[ruta] tope de especulativas: %llu de las %llu expulsadas volvieron a ligarse: apagado para el resto de la "
		            "sesion (KYTY_RUTA_TOPE)\n",
		            static_cast<unsigned long long>(ruta.rehechas.load(std::memory_order_relaxed)),
		            static_cast<unsigned long long>(ruta.fuera.load(std::memory_order_relaxed)));
		std::fflush(stdout);
	}
	const bool ruta_toca = flip >= m_ruta_tope_espera &&
	                       RamEmulador::RutaToca(ruta.vivas.load(std::memory_order_relaxed), ruta_tope,
	                                             ruta.apagado.load(std::memory_order_relaxed) != 0);
	uint64_t video = 0, budget = 0;
	const bool known = m_graphics.QueryLocalVideoMemory(&video, &budget);
	m_evict_pressure = known && (settings.always || video + EvictMargin >= budget);
	// Pipelines evicted while idle that keep coming back cost their remakes and give nothing back: issue #85's RTX 2060
	// (6 GB), played from Boletaria's start to the dragon, evicted 11,721 and made 5,599 of them again (9.3 s of the
	// render thread, up to 66 ms each) while the driver's share of the video memory stayed at 830 MiB. Past
	// MinIdleSample evicted while idle, with a quarter of them or more made again (the worlds left's remakes counted
	// too), none is evicted while idle for the rest of the session (KYTY_PIPELINE_EVICT=2, a test, still evicts); the
	// worlds left still go (SweepsWorldsLeft).
	constexpr uint64_t MinIdleSample = 512;
	if (m_evict_pressure && !settings.always && !m_idle_evict_off) {
		// (ram-emulador: las que se lleva el tope de la ruta, y sus rehechas, no cuentan aqui: tienen su propia cuenta.)
		const auto idle_evicted = g_pipeline_evictions.evicted.load(std::memory_order_relaxed) -
		                          g_pipeline_evictions.scene.load(std::memory_order_relaxed) -
		                          ruta.fuera.load(std::memory_order_relaxed);
		const auto remade = g_pipeline_evictions.remade.load(std::memory_order_relaxed) -
		                    ruta.rehechas.load(std::memory_order_relaxed);
		if (idle_evicted >= MinIdleSample && remade * 4 >= idle_evicted) {
			m_idle_evict_off = true;
			std::printf("Pipelines out of video memory while idle: %llu of the %llu evicted made again (%.0f ms): none "
			            "evicted while idle from here on\n",
			            static_cast<unsigned long long>(remade), static_cast<unsigned long long>(idle_evicted),
			            static_cast<double>(g_pipeline_evictions.remake_us.load(std::memory_order_relaxed)) / 1000.0);
			std::fflush(stdout);
		}
	}
	if (m_idle_evict_off) m_evict_pressure = false;
	if (!m_evict_pressure && !scene_left && !ruta_toca) return;
	// The newest flip that began by the horizon among those the ring holds; none when even the oldest began after it.
	uint32_t below = 0; // bound in an earlier flip: idle since then
	if (m_evict_pressure) {
		const auto horizon = (now - settings.idle).time_since_epoch().count();
		uint32_t   first   = flip - std::min<uint32_t>(flip - 1, static_cast<uint32_t>(m_flip_times.size() - 1)), last = flip;
		if (m_flip_times[first % m_flip_times.size()] <= horizon) {
			while (first < last) {
				const uint32_t middle = first + (last - first + 1) / 2;
				if (m_flip_times[middle % m_flip_times.size()] <= horizon) first = middle;
				else last = middle - 1;
			}
			below = last;
		}
	}
	std::unordered_set<uint64_t> scene_recipes;
	if (scene_left) scene_recipes = SceneTags::Recipes(SceneTags::Current());
	size_t     evicted = 0, left = 0;
	// (ram-emulador, KYTY_RUTA_TOPE) El corte de esta pasada (CorteRuta: las mas antiguas hasta volver al tope), el
	// fotograma anterior a RutaEdad, y las que salen por el.
	RamEmulador::Corte ruta_corte;
	uint32_t           ruta_below = 0;
	size_t             ruta_ahora = 0;
	const auto evict   = [&](Pipeline& pipeline) {
		if (evicted == MaxEvictions || pipeline.pipeline == nullptr || pipeline.remake == nullptr || pipeline.unoptimized ||
		    pipeline.optimized != nullptr)
			return;
		const bool idle  = pipeline.last_flip < below;
		const bool other = scene_left && pipeline.last_flip < m_prev_scene_flip && !scene_recipes.contains(pipeline.recipe);
		// (ram-emulador, KYTY_RUTA_TOPE) Por el tope sale solo la que sigue sin ligar: el intercambio de su marca es lo
		// que lo decide (si un hilo acaba de ligarla por primera vez, la marca ya es 0 y se queda). Una sin ligar que
		// sale por otro motivo deja tambien de contar como viva.
		bool tope = false, sin_ligar = false;
		if (!idle && !other) {
			if (__atomic_load_n(&pipeline.ruta_sin_ligar, __ATOMIC_RELAXED) == 0 || pipeline.last_flip >= ruta_below ||
			    !RamEmulador::SaleRuta(ruta_corte, pipeline.last_flip))
				return;
			if (__atomic_exchange_n(&pipeline.ruta_sin_ligar, uint8_t {0}, __ATOMIC_RELAXED) == 0) return;
			tope = sin_ligar = true;
			__atomic_store_n(&pipeline.ruta_fuera, uint8_t {1}, __ATOMIC_RELAXED); // (antes de destruirla: por si se rehace)
		} else {
			sin_ligar = __atomic_load_n(&pipeline.ruta_sin_ligar, __ATOMIC_RELAXED) != 0 &&
			            __atomic_exchange_n(&pipeline.ruta_sin_ligar, uint8_t {0}, __ATOMIC_RELAXED) != 0;
		}
		DeviceFault::ForgetPipeline(static_cast<VkPipeline>(pipeline.pipeline));
		m_graphics.device.destroyPipeline(pipeline.pipeline, nullptr);
		pipeline.pipeline = nullptr;
		evicted++;
		left += idle || tope ? 0 : 1;
		if (sin_ligar) {
			ruta.vivas.fetch_sub(1, std::memory_order_relaxed);
			if (tope) ruta_ahora++;
			else ruta.fuera_otros.fetch_add(1, std::memory_order_relaxed);
		}
	};
	// (No translation begins while the flag is up: Translate counts itself, then waits for it; this sets it, then
	// sees the count. One counted since the check above puts the check off to the next flip.)
	kyty_local_pipelines_evicting.store(1, std::memory_order_seq_cst);
	if (kyty_local_speculations_live.load(std::memory_order_seq_cst) != 0 ||
	    kyty_local_pipeline_recordings.load(std::memory_order_seq_cst) != 0) {
		kyty_local_pipelines_evicting.store(0, std::memory_order_seq_cst);
		m_evict_due = true;
		return;
	}
	if (ruta_toca) {
		// (ram-emulador, KYTY_RUTA_TOPE) Aqui, con la bandera puesta y sin grabaciones ni especulaciones: las sin ligar
		// vivas se cuentan de nuevo (el contador solo dice cuando mirar) y de las que pueden salir se toma su fotograma.
		const auto horizon = (now - RutaEdad).time_since_epoch().count();
		uint32_t   first   = flip - std::min<uint32_t>(flip - 1, static_cast<uint32_t>(m_flip_times.size() - 1)), last = flip;
		if (m_flip_times[first % m_flip_times.size()] <= horizon) {
			while (first < last) {
				const uint32_t middle = first + (last - first + 1) / 2;
				if (m_flip_times[middle % m_flip_times.size()] <= horizon) first = middle;
				else last = middle - 1;
			}
			ruta_below = last;
		}
		static std::vector<uint32_t> flips; // (solo el hilo de la GPU, bajo m_mutex)
		flips.clear();
		size_t     vivas = 0;
		const auto mira  = [&](const Pipeline& pipeline) {
			if (__atomic_load_n(&pipeline.ruta_sin_ligar, __ATOMIC_RELAXED) == 0 || pipeline.pipeline == nullptr) return;
			vivas++;
			if (pipeline.remake != nullptr && !pipeline.unoptimized && pipeline.optimized == nullptr && pipeline.last_flip < ruta_below)
				flips.push_back(pipeline.last_flip);
		};
		for (const auto& [key, pipeline]: m_graphics_pipelines) mira(*pipeline);
		for (const auto& [id, pipeline]: m_compute_pipelines) mira(*pipeline);
		ruta_corte = RamEmulador::CorteRuta(flips, vivas, ruta_tope, MaxEvictions);
		// (Nada que sacar ahora - todas con menos de RutaEdad -: no se vuelve a mirar hasta dentro de 120 fotogramas.)
		if (ruta_corte.Cupo() == 0) m_ruta_tope_espera = flip + 120;
	}
	if (m_evict_pressure || scene_left || ruta_corte.Cupo() != 0) {
		for (auto& [key, pipeline]: m_graphics_pipelines) evict(*pipeline);
		for (auto& [id, pipeline]: m_compute_pipelines) evict(*pipeline);
	}
	// (Release, for PipelineEvictionCount; on x86-64 the same locked add as relaxed, with MS STL and libstdc++. Counted
	// before the flag goes down: a weave worker that finds the flag down and the count unmoved read no handle destroyed
	// here.)
	const auto total = g_pipeline_evictions.evicted.fetch_add(evicted, std::memory_order_release) + evicted;
	kyty_local_pipelines_evicting.store(0, std::memory_order_seq_cst);
	if (ruta_ahora != 0) ruta.fuera.fetch_add(ruta_ahora, std::memory_order_relaxed);
	if (scene_left && evicted < MaxEvictions) m_scene_swept = true;
	g_pipeline_evictions.scene.fetch_add(left, std::memory_order_relaxed);
	if (scene_left && m_scene_swept) {
		std::printf("Pipelines of the worlds left (%s for %lld s): %llu evicted in all, %llu made again (%.0f ms)\n",
		            SceneTags::Name(SceneTags::Current()).c_str(),
		            static_cast<long long>(std::chrono::duration_cast<std::chrono::seconds>(now - m_scene_since).count()),
		            static_cast<unsigned long long>(g_pipeline_evictions.scene.load(std::memory_order_relaxed)),
		            static_cast<unsigned long long>(g_pipeline_evictions.remade.load(std::memory_order_relaxed)),
		            static_cast<double>(g_pipeline_evictions.remake_us.load(std::memory_order_relaxed)) / 1000.0);
		std::fflush(stdout);
	}
	if (evicted == left + ruta_ahora) return; // (ram-emulador: las del tope de la ruta salen en la linea [ram-emulador])
	// (A line at most every 30 s: the totals so far.)
	static auto logged = std::chrono::steady_clock::time_point {};
	if (now - logged < std::chrono::seconds(30)) return;
	logged = now;
	std::printf("Pipelines out of video memory while idle: %llu evicted, %llu made again (%.0f ms); video memory %llu of %llu "
	            "MiB\n",
	            static_cast<unsigned long long>(total),
	            static_cast<unsigned long long>(g_pipeline_evictions.remade.load(std::memory_order_relaxed)),
	            static_cast<double>(g_pipeline_evictions.remake_us.load(std::memory_order_relaxed)) / 1000.0,
	            static_cast<unsigned long long>(video >> 20u), static_cast<unsigned long long>(budget >> 20u));
	std::fflush(stdout);
}

// Finished optimized builds replace their pipelines in place, for every holder of the Pipeline
// (native XPR records never look it up again). The unoptimized pipeline stays alive until this
// cache is destroyed: commands recorded before may still use it.
void PipelineCache::PromoteOptimized() {
	const auto finished = m_optimized_builds.load(std::memory_order_acquire);
	if (finished == m_promoted_builds) return;
	m_promoted_builds = finished;
	std::erase_if(m_optimizing, [&](Pipeline* pipeline) {
		const auto& build = *pipeline->optimized;
		if (!build.done.load(std::memory_order_acquire)) return false;
		if (build.pipeline != nullptr) {
			m_replaced_pipelines.push_back(pipeline->pipeline);
			pipeline->pipeline    = build.pipeline;
			pipeline->unoptimized = false;
		}
		pipeline->optimized.reset();
		return true;
	});
}

// A table mode pipeline's compile finished (the table cache saver waits for them to settle).
void PipelineCache::TablePipelineDone() {
	m_table_pipeline_last_done.store(std::chrono::steady_clock::now().time_since_epoch().count(), std::memory_order_release);
	m_table_pipelines_done.fetch_add(1, std::memory_order_release);
	m_table_pipeline_jobs.fetch_sub(1, std::memory_order_release);
}

// A pipeline was created with the main driver cache (the saver saves it once such compiles settle).
void PipelineCache::MainPipelineDone() {
	m_main_pipeline_last_done.store(std::chrono::steady_clock::now().time_since_epoch().count(), std::memory_order_release);
	m_main_pipelines_done.fetch_add(1, std::memory_order_release);
}

// What the session's shader prefetch, first pipeline builds and shader plans did, once: at the window's close (the
// process may end without this cache's destructor: the lines were never written, issue #20) or in the destructor.
void PipelineCache::ReportSession() {
	Common::LockGuard lock(m_mutex);
	if (m_session_reported) return;
	m_session_reported = true;
	if (const auto& prefetch = m_program_cache->prefetch; prefetch != nullptr && prefetch->ready.load(std::memory_order_acquire)) {
		PipelineCacheLog("Shader prefetch: {} plans loaded back from the temporary file in {:.1f} ms (at most {:.2f} ms)",
		                 prefetch->plans_loaded, prefetch->plan_load_ms, prefetch->plan_load_max_ms);
		PipelineCacheLog("Shader prefetch: {} of {} programs translated ({} of them following play); the game took over {} "
		                 "of them ({} modules) and translated {} itself",
		                 prefetch->finished.load(), prefetch->groups.size(), prefetch->followed.load(), prefetch->adopted,
		                 prefetch->adopted_modules, prefetch->claimed);
	}
	PipelineCacheLog("Pipelines compiled unoptimized first: {}, replaced by their optimized build: {}",
	                 m_unoptimized_builds, m_replaced_pipelines.size());
	ReportRefusedPipelines();
	PipelineCacheLog("Shader plans: {} out of memory at the end, {} brought back by the render thread, {} beside it ({} of "
	                 "those used)",
	                 m_program_cache->plans_out, m_program_cache->plan_reloads, m_program_cache->plan_preloads,
	                 m_program_cache->plan_preload_uses);
	PipelineCacheLog("Made where first needed: {} programs translated ({:.0f} ms), {} pipelines ({:.0f} ms)",
	                 m_program_cache->render_translations, m_program_cache->render_translate_ms, m_render_pipelines,
	                 m_render_pipeline_ms);
	ShadersContador::Linea("fin de sesion"); // (shcache)
	if (const auto total = PipelinesRender::g_total.load(); total != 0) // (tirones-16gb)
		PipelineCacheLog("[pipelines-render] fin de sesion: {} hechas por el hilo de render en partida ({:.0f} ms); {} con receta "
		                 "que la escena ya tenia, {} de receta nueva, {} sin receta",
		                 total, static_cast<double>(PipelinesRender::g_us.load()) / 1000.0, PipelinesRender::g_de_escena.load(),
		                 PipelinesRender::g_nueva.load(), PipelinesRender::g_sin_receta.load());
	ReportStaticStore();
	if (m_played != nullptr) m_played->Report();
	if (const auto kept = g_pipeline_evictions.kept.load(); kept != 0) {
		PipelineCacheLog("Pipelines out of video memory while idle: {} evicted of {} that could be, {} made again ({:.0f} ms, at "
		                 "most {:.1f} ms)",
		                 g_pipeline_evictions.evicted.load(), kept, g_pipeline_evictions.remade.load(),
		                 static_cast<double>(g_pipeline_evictions.remake_us.load()) / 1000.0,
		                 static_cast<double>(g_pipeline_evictions.remake_max_us.load()) / 1000.0);
	}
}

void PipelineCache::StopWarmup() {
	m_warmup_stop.store(true, std::memory_order_relaxed);
	if (m_warmup_thread.joinable()) m_warmup_thread.join();
}

void PipelineCache::FinishCompileWorkers() {
	StopWarmup();
	m_table_cache_saver = {}; // (stops and joins it)
	ReportSession();
	m_program_cache->prefetch_live.store(nullptr, std::memory_order_release);
	m_program_cache->prefetch.reset();
	m_stopping.store(true, std::memory_order_relaxed);
	{
		// (No job pushed to the ahead pool from here on, from the warmup thread or a job's `after` on a pool thread: none
		// builds the pool again while it and the table workers are reset.)
		Common::LockGuard lock(m_mutex);
		m_program_cache->ahead_stopping = true;
	}
	m_ahead_workers.reset(); // (before the table workers its jobs may move to)
	m_optimize_workers.reset();
	m_table_workers.reset();
	m_compile_workers.reset();
	m_fondo_workers.reset(); // (a background pool: what is still queued is dropped, the running job finished)
	for (auto& [key, pending]: m_pending_graphics_pipelines) {
		if (pending->done.load(std::memory_order_acquire) && pending->pipeline->pipeline != nullptr) {
			m_graphics_pipelines.emplace(key, std::move(pending->pipeline));
		}
	}
	m_pending_graphics_pipelines.clear();
	for (auto& [id, pending]: m_fondo_compute_pipelines) { // (KYTY_FMASK_FONDO: destroyed with the rest)
		if (pending->done.load(std::memory_order_acquire) && pending->pipeline->pipeline != nullptr)
			m_compute_pipelines.emplace(id, std::move(pending->pipeline));
	}
	m_fondo_compute_pipelines.clear();
}

// The compiler inputs the static precompile compiled, as a warmup file: what the shader prefetch
// translates (precompile-windows.ps1 writes it next to the static pipeline cache).
static std::filesystem::path StaticInputsPath() {
	return std::filesystem::path("_PipelineCache") / "static" / (PipelineCacheGameId() + ".shaders");
}

// Live "objects" (live-counters.h): container sizes read from the live thread (counts only, no iteration).
static PipelineCache* g_live_pipeline_cache = nullptr;

void PipelineCache::ReportObjects(uint64_t id) const {
	const auto  store    = ModuleStore::Stats();
	const auto* prefetch = m_program_cache->prefetch_live.load(std::memory_order_acquire);
	std::printf("LIVE_PIPELINE_OBJECTS id=%llu graphics_pipelines=%zu compute_pipelines=%zu pending_graphics=%zu pending_compute=%zu "
	            "replaced_unoptimized=%zu optimizing=%zu programs=%zu jit_bytes=%zu stored_modules=%llu stored_spirv_mib=%llu "
	            "store_file_mib=%llu store_loads=%llu store_load_misses=%llu plans_out=%zu plan_reloads=%llu plan_preloads=%llu plan_preload_uses=%llu prefetch_adopted=%zu "
	            "prefetch_claimed=%zu prefetch_taken=%zu prefetch_take_early=%zu prefetch_finished=%zu prefetch_followed=%zu render_translations=%llu "
	            "render_translate_ms=%.0f render_pipelines=%llu render_pipeline_ms=%.0f warmup_phase=%u\n",
	            static_cast<unsigned long long>(id), m_graphics_pipelines.size(), m_compute_pipelines.size(), m_pending_graphics_pipelines.size(),
	            m_pending_compute_pipelines.size(), m_replaced_pipelines.size(), m_optimizing.size(),
	            m_program_cache->programs.size(), JitArena::Used(), static_cast<unsigned long long>(store.modules),
	            static_cast<unsigned long long>(store.spirv_bytes >> 20u), static_cast<unsigned long long>(store.stored_bytes >> 20u),
	            static_cast<unsigned long long>(store.loads), static_cast<unsigned long long>(store.load_misses),
	            m_program_cache->plans_out, static_cast<unsigned long long>(m_program_cache->plan_reloads),
	            static_cast<unsigned long long>(m_program_cache->plan_preloads),
	            static_cast<unsigned long long>(m_program_cache->plan_preload_uses),
	            prefetch ? prefetch->adopted : size_t {0}, prefetch ? prefetch->claimed : size_t {0},
	            prefetch ? prefetch->taken : size_t {0}, prefetch ? prefetch->take_early : size_t {0},
	            prefetch ? prefetch->finished.load() : size_t {0}, prefetch ? prefetch->followed.load() : size_t {0},
	            static_cast<unsigned long long>(m_program_cache->render_translations), m_program_cache->render_translate_ms,
	            static_cast<unsigned long long>(m_render_pipelines), m_render_pipeline_ms,
	            m_program_cache->warm_phase.load(std::memory_order_relaxed));
}

PipelineCache::PipelineCache(GraphicContext& graphics)
    : m_graphics(graphics), m_program_cache(std::make_unique<ProgramCache>(graphics.device)) {
	EXIT_NOT_IMPLEMENTED(!Common::Thread::IsMainThread());
	g_live_pipeline_cache          = this;
	LiveCounters::g_objects_report = [](uint64_t id) {
		if (g_live_pipeline_cache != nullptr) g_live_pipeline_cache->ReportObjects(id);
	};
	// (Mode 4: a background job (a plan preload, housekeeping) on the table workers' background lane.)
	m_program_cache->push_job = [this](std::function<void()> job, bool background) {
		const bool low = background && kyty_local_speculate_mode.load(std::memory_order_relaxed) == 4;
		TableWorkers().Push(std::move(job), low ? CompileWorkers::Lane::Background : CompileWorkers::Lane::Asked);
	};
	m_program_cache->push_ahead = [this](std::function<void()> job) { AheadWorkers().Push(std::move(job)); };
	m_program_cache->push_fondo = [this](std::function<void()> job) { FondoWorkers().Push(std::move(job)); };
	// (Mode 4, under m_mutex, from ProgramCache::PipelinesAhead) A recorded pair's table pipelines, one per recipe, put where
	// the draw's TryCreateGraphicsPipeline puts its own compile (m_pending_graphics_pipelines, by the key it builds: the
	// recipe's rendering, vertex input and static parameters, the pair's table programs, native bindings) and built on the
	// ahead pool with the inputs that compile takes; none where the key is made or pending already.
	m_program_cache->table_pipelines_ahead = [this](const std::vector<LocalShaderWarmup::PipelineRecord>& recipes,
	                                                const ProgramCache::Permutation& vertex, const ShaderVertexInputInfo& vertex_info,
	                                                const ProgramCache::Permutation* pixel, const ShaderPixelInputInfo* pixel_info) {
		for (const auto& recipe: recipes) {
			GraphicsPipelineKey key {};
			key.rendering       = recipe.rendering;
			key.vs_shader_id    = vertex.handle.id;
			key.ps_shader_id    = pixel != nullptr ? pixel->handle.id : 0;
			key.vertex_input    = recipe.vertex_input;
			key.static_params   = recipe.state;
			key.native_bindings = true;
			if (m_graphics_pipelines.contains(key) || m_pending_graphics_pipelines.contains(key)) continue;
			auto job                         = std::make_shared<PendingGraphicsPipeline>();
			job->rendering                   = key.rendering;
			job->vertex_input                = key.vertex_input;
			job->static_params               = key.static_params;
			job->vs_input_info               = vertex_info;
			job->vs_input_info.stage.program = &vertex.program;
			job->ps_active                   = pixel != nullptr;
			if (pixel != nullptr) {
				job->ps_input_info               = *pixel_info;
				job->ps_input_info.stage.program = &pixel->program;
			}
			job->vertex_program  = vertex.handle;
			job->pixel_program   = pixel != nullptr ? pixel->handle : ShaderProgram {};
			job->native_bindings = true;
			job->ahead           = true;
			m_pending_graphics_pipelines.emplace(key, job);
			m_table_pipeline_jobs.fetch_add(1, std::memory_order_relaxed);
			++m_program_cache->ahead_pipeline_builds;
			AheadWorkers().Push([this, job] {
				if (!job->claimed.exchange(true, std::memory_order_acq_rel)) RunAheadTablePipeline(*job);
			});
		}
	};
	// (The static store first: whether it is there sets how much of the driver caches is loaded.)
	StartupProgress::Report("Loading the pipeline cache", 0, 0);
	InitializeStaticCache(false);
	InitializeDriverCache();
	// Not in the static precompile: a shell that ran the game passes its KYTY_SHADER_WARMUP(_ONLY) on.
#ifndef KYTY_STATIC_PRECOMPILE
	PipelineCacheLog("Pipelines in no cache: {}", FirstBuild(m_graphics) == PipelineBuild::Fast
	                                                  ? "made unoptimized first, the optimized build replaces them "
	                                                    "(KYTY_PIPELINE_FAST_BUILD=0: optimized at once)"
	                                                  : "made optimized (KYTY_PIPELINE_FAST_BUILD=1: unoptimized first)");
	// KYTY_SHADER_WARMUP: 1 (default), record, or 0 (none).
	const char* warmup             = std::getenv("KYTY_SHADER_WARMUP");
	bool        prefetch_by_warmup = false; // (RunWarmup starts the shader prefetch)
	if (warmup == nullptr) warmup = "1";
	if (IsBinaryDriverCacheKey(m_driver_cache_key) && m_driver_cache != nullptr &&
	    (std::string_view(warmup) == "1" || std::string_view(warmup) == "record")) {
		const auto device = ShaderInputDeviceSignature(m_graphics.GetPhysicalDeviceProperties());
		const auto title = PipelineCacheTitleId();
		const auto root = std::filesystem::path("_PipelineCache") / "warmup-v2";
		// (Its file is the game version's, its identity line the title's: PipelineCacheGameId.)
		auto path = root / fmt::format("{:016x}", XXH3_64bits(device.data(), device.size())) / (PipelineCacheGameId() + ".shaders");
		// KYTY_SHADER_WARMUP_FILE: another file (a fresh recording starts empty, nothing adopted).
		const char* file = std::getenv("KYTY_SHADER_WARMUP_FILE");
		if (file != nullptr && *file != 0) path = file;
		// No inputs for this device signature yet (a driver update, or inputs recorded on another
		// OS): start from the newest file of the same game version and GPU (vendor and device id).
		std::filesystem::path adopt_from;
		std::error_code       error;
		if ((file == nullptr || *file == 0) && !std::filesystem::exists(path, error)) {
			const auto gpu = "KytyShaderWarmup3:" + title + device.substr(0, 1 + 8 + 1 + 8 + 1);
			std::filesystem::file_time_type newest {};
			for (const auto& entry: std::filesystem::directory_iterator(root, error)) {
				const auto candidate = entry.path() / (PipelineCacheGameId() + ".shaders");
				if (!std::filesystem::is_regular_file(candidate, error) ||
				    !LocalShaderWarmup::Cache::FileIdentity(candidate).starts_with(gpu))
					continue;
				const auto written = std::filesystem::last_write_time(candidate, error);
				if (!error && (adopt_from.empty() || written > newest)) {
					adopt_from = candidate;
					newest     = written;
				}
			}
		}
		// The recorded pipelines (15K, most of other areas) cost ~1 GiB of video memory and ~3 GiB of RAM (5 GiB
		// committed): a GPU that cannot also hold the game's working set (small_video_memory) makes the graphics ones
		// (almost no video memory) and the compute ones it met most recently up to 1/16 of its video memory (a laptop's
		// 8 GB RTX 3080: making them when first used, 2-3.6 ms each, held up walks for 150-900 ms at a new view), the
		// rest when they are first used (WarmPipelines). An emulator with less RAM than the ~20 GB the game takes while
		// it loads (LocalPlatform::EmulatorMemory: the PC's less what other programs hold) makes none at start-up (~0.75
		// ms each from the static precompile's binaries when first used). Such a
		// PC records the shaders but translates none at start-up either: their
		// SPIR-V and modules took 3.1 GiB of RAM, and the shader prefetch translates every shader of the game in the
		// background anyway (16 GB reported at 1-1: +76 MiB instead of +3181, the HUD 10 s sooner, the same 59-60 fps
		// and one slow shader translation).
		constexpr uint64_t PipelineWarmupMinRam = uint64_t {20} << 30u;
		const uint64_t     ram                  = LocalPlatform::EmulatorMemory();
		const bool         low_ram              = ram != 0 && ram < PipelineWarmupMinRam;
		const bool         compile_shaders      = std::string_view(warmup) == "1" && !low_ram;
		if (low_ram && std::string_view(warmup) == "1")
			PipelineCacheLog("Shader warmup: recording only (RAM {} MiB)", ram >> 20u);
		m_program_cache->LoadWarmup(path, title + device, adopt_from);
		// The warmup by scene (local/scene-tags.h): Demon's Souls reports the map it loads (libAmpr); KYTY_SCENE_WARMUP=0
		// makes every recorded pipeline at start-up, as before.
		const char* by_scene = std::getenv("KYTY_SCENE_WARMUP");
		m_warmup_path        = path;
		m_scene_warmup       = (by_scene == nullptr || std::string_view(by_scene) != "0") && title.starts_with("PPSA0134");
		if (m_scene_warmup) {
			auto scenes = path;
			scenes += ".scenes";
			if (!SceneTags::Load(scenes, title + device))
				PipelineCacheLog("Scene warmup: ignoring invalid {}", Common::PathToString(scenes));
		}
		// KYTY_PIPELINE_WARMUP: 1 makes them all whatever the memory, 0 none; KYTY_PIPELINE_WARMUP_VIDEO_MIB: the compute
		// pipelines' video memory cap instead of a small card's: 1/16 of a budget under 8 GiB, 1/4 of one of 8-12 GiB (an
		// RTX 2080 Ti's 589 MiB left 1,288 of a map's pipelines to be made when first used, ~5 ms each in the frames
		// after a load; at 2048 MiB none was left, issue #129).
		const char*            forced = std::getenv("KYTY_PIPELINE_WARMUP");
		const std::string_view force  = forced != nullptr ? forced : "";
		const bool             warm_pipelines = force == "1" || (force != "0" && !low_ram);
		const char*            cap            = std::getenv("KYTY_PIPELINE_WARMUP_VIDEO_MIB");
		const uint64_t         budget         = m_graphics.GetTotalMemoryBudget();
		const uint64_t         compute_video  = cap != nullptr && *cap != 0 ? std::strtoull(cap, nullptr, 10) << 20u
		                                        : force != "1" && m_graphics.small_video_memory
		                                            ? budget / (budget < (uint64_t {8} << 30u) ? 16u : 4u)
		                                            : UINT64_MAX;
		if (!warm_pipelines && std::string_view(warmup) == "1")
			PipelineCacheLog("Pipeline warmup: skipped (video memory budget {} MiB, RAM {} MiB)",
			                 m_graphics.GetTotalMemoryBudget() >> 20u, ram >> 20u);
		// KYTY_SHADER_WARMUP_BACKGROUND (default on; 0: in front of the game, the "Preparing shaders" and "Preparing
		// pipelines" screens): the recorded shaders are translated and their pipelines made while the game starts, its
		// intro and menus (in front: 16 s of each start-up for a 16-thread desktop's 17,028 recorded inputs, growing with
		// every place played). What the game needs before is made where it is needed, as without a warmup. A -Precompile
		// run (KYTY_SHADER_WARMUP_ONLY) warms up in front, then exits.
		const char*    only       = std::getenv("KYTY_SHADER_WARMUP_ONLY");
		const char*    background = std::getenv("KYTY_SHADER_WARMUP_BACKGROUND");
		WarmupSettings settings;
		settings.compile_shaders = compile_shaders;
		settings.warm_pipelines  = std::string_view(warmup) == "1" && warm_pipelines;
		settings.compute_video   = compute_video;
		settings.background      = compile_shaders && !m_program_cache->warm_records.empty() &&
		                      (only == nullptr || std::string_view(only) != "1") &&
		                      (background == nullptr || std::string_view(background) != "0");
		prefetch_by_warmup = true;
		// (tirones-16gb, KYTY_RUTA=1; sin poner o 0: apagado, como antes - se enciende por defecto cuando una partida lo
		// demuestre: basta cambiar RutaPorDefecto) Un PC que no precalienta (low_ram: ni shaders ni pipelines al
		// arrancar) hace en m_warmup_thread, libre alli, el precalentado por ruta (RutaLoop). El indice de la cache de
		// disco de shaders se queda en memoria para el (ReleaseDiskIndex), puesto antes de que el prefetch la abra.
		constexpr bool RutaPorDefecto = false;
		const char*    ruta_env       = std::getenv("KYTY_RUTA");
		const bool  ruta     = low_ram && !warm_pipelines && !settings.background && std::string_view(warmup) == "1" &&
		                       m_scene_warmup && (only == nullptr || std::string_view(only) != "1") &&
		                       (ruta_env != nullptr && *ruta_env != '\0' ? std::string_view(ruta_env) != "0" : RutaPorDefecto);
		if (ruta) m_program_cache->keep_disk_index = true;
		if (settings.background) {
			m_program_cache->warmup.StartWriter();
			m_program_cache->warming = true;
			m_warmup_thread          = std::thread([this, settings] { RunWarmup(settings); });
		} else {
			RunWarmup(settings);
		}
		if (ruta) {
			const auto numero = [](const char* name, uint32_t fallback, uint32_t most) {
				const char* value = std::getenv(name);
				if (value == nullptr || *value == '\0') return fallback;
				char*      rest   = nullptr;
				const auto parsed = std::strtoul(value, &rest, 10);
				return rest == value || *rest != '\0' || parsed > most ? fallback : static_cast<uint32_t>(parsed);
			};
			auto rutas = path;
			rutas += ".ruta";
			if (!SceneRuta::Load(rutas, title + device)) PipelineCacheLog("[ruta] {} no vale: se empieza de cero", Common::PathToString(rutas));
			SceneRuta::Activar(numero("KYTY_RUTA_ADELANTE", 256, 4096), numero("KYTY_RUTA_ATRAS", 96, 4096));
			m_ruta = true;
			PipelineCacheLog("[ruta] precalentado por ruta encendido (RAM {} MiB, menos de 20 GiB: sin precalentado al arrancar): "
			                 "al entrar en cada mundo se hacen en segundo plano las pipelines que se ligaron al llegar o donde se "
			                 "dejo, y jugando las vecinas de las que se van viendo (KYTY_RUTA=1; 0 lo apaga)",
			                 ram >> 20u);
			// (ram-emulador, KYTY_RUTA_TOPE) Una linea al arrancar con el estado del tope, para que el log diga si lo tuvo.
			if (const auto tope = RamEmulador::RutaTope(); tope != 0)
				PipelineCacheLog("[ruta] tope de especulativas ENCENDIDO: como mucho {} + {} pipelines hechas por la ruta y sin ligar "
				                 "(~{}-{} MiB de RAM del driver); con mas, la ruta no pide lotes nuevos y las mas antiguas (20 s o "
				                 "mas sin ligarse) salen y se rehacen si un draw las liga (KYTY_RUTA_TOPE={}; 0 = sin tope, como antes)",
				                 tope, RamEmulador::RutaMargen, (tope + RamEmulador::RutaMargen) * 22u / 100u,
				                 (tope + RamEmulador::RutaMargen) * 30u / 100u, tope);
			else
				PipelineCacheLog("[ruta] tope de especulativas apagado (KYTY_RUTA_TOPE=0): la ruta hace todas las vecinas, como antes");
			m_warmup_thread = std::thread([this, compute_video] { RutaLoop(compute_video); });
		}
	}
	if (!prefetch_by_warmup) StartShaderPrefetch({});
#endif
}

// The start-up warmup: the recording's shaders translated (TranslateWarmup) and its pipelines made (WarmPipelines), in
// front of the game or beside it (`background`: on m_warmup_thread); then the shader prefetch, which starts with the
// records the warmup did not translate.
void PipelineCache::RunWarmup(WarmupSettings settings) {
	auto& programs = *m_program_cache;
	// (This thread alone takes m_mutex: at normal priority, its workers below it.)
	if (settings.background) LocalPlatform::SetThreadName("Kyty.Warmup");
	const auto begin         = std::chrono::steady_clock::now();
	const auto memory_before = LocalPlatform::ProcessMemory();
	m_graphics.RefreshMemoryBudget();
	const auto video_before = m_graphics.GetDeviceMemoryUsage();
	// (The shader cache: the recorded inputs' translations it lists taken, those made kept. Released builds only, as the
	// prefetch's.)
	if (settings.compile_shaders && !programs.warm_records.empty() && KYTY_BUILD == KYTY_BUILD_RELEASE &&
	    !PipelineCacheTitleId().empty())
		(void)programs.OpenDiskCache(PipelineCacheTitleId() + ShaderInputDeviceSignature(m_graphics.GetPhysicalDeviceProperties()),
		                             m_graphics.SupportsComputeWave64() ? 64u : 32u);
	if (settings.compile_shaders) programs.TranslateWarmup(m_mutex, settings.background, m_warmup_stop);
	// (The recording's records the warmup did not translate: the shader prefetch's first.)
	std::vector<std::vector<uint32_t>> recorded_inputs;
	for (size_t i = 0; i < programs.warm_records.size(); ++i)
		if (i >= programs.warm_permutations.size() || programs.warm_permutations[i] == nullptr)
			recorded_inputs.emplace_back(programs.warm_records[i].begin(), programs.warm_records[i].end());
	const auto memory_shaders = LocalPlatform::ProcessMemory();
	// By scene (local/scene-tags.h): the shader prefetch at once, the pipelines once the game loads its first scene (after
	// the title and menus, whose own it makes where needed), those of later scenes as it loads them (SceneLoop).
	const bool by_scene = settings.background && settings.warm_pipelines && m_scene_warmup;
	if (by_scene && !m_warmup_stop.load(std::memory_order_relaxed)) StartShaderPrefetch(std::move(recorded_inputs));
	if (settings.warm_pipelines && !m_warmup_stop.load(std::memory_order_relaxed)) {
		const auto pipelines_begin = std::chrono::steady_clock::now();
		if (by_scene) {
			// (No scene in SceneWaitSeconds: every recorded pipeline, as without scenes.)
			constexpr int64_t SceneWaitSeconds = 300;
			programs.warm_phase.store(0, std::memory_order_release);
			// (A game held for the shader prefetch, KYTY_PREFETCH_WAIT: the scene wait starts once it is let go, or a long
			// hold would make every recorded pipeline before its first scene.)
			while (m_game_held.load(std::memory_order_acquire) && !m_warmup_stop.load(std::memory_order_relaxed))
				std::this_thread::sleep_for(std::chrono::milliseconds(100));
			// (esperas-render, KYTY_WARM_ARRANQUE) Antes del primer mapa: los pipelines del titulo, menus y primera carga que el
			// juego ligo en la sesion anterior (SceneTags::Boot), ya traducidos arriba; asi el render no los compila (ni espera
			// dispatch a dispatch los de compute) al llegar al titulo. Mismo SPIR-V; solo cambia cuando se hacen.
			if (SceneTags::Current() == SceneTags::None && !m_warmup_stop.load(std::memory_order_relaxed)) WarmBoot(settings.compute_video);
			const auto scene_wait_begin = std::chrono::steady_clock::now();
			while (SceneTags::Current() == SceneTags::None && !m_warmup_stop.load(std::memory_order_relaxed) &&
			       std::chrono::steady_clock::now() - scene_wait_begin < std::chrono::seconds(SceneWaitSeconds))
				std::this_thread::sleep_for(std::chrono::milliseconds(100));
			if (!m_warmup_stop.load(std::memory_order_relaxed))
				WarmScene(SceneTags::Current(), settings.compute_video, true);
		} else {
			WarmPipelines(settings.compute_video, settings.background);
		}
		// What the driver had to compile is kept at once: the cache is otherwise written only
		// at a normal exit, so after a crash the next launch compiled it all again (2+ minutes). (Beside the game: by
		// the cache saver, once compiles settle: MainPipelineDone.)
		if (!settings.background && std::chrono::steady_clock::now() - pipelines_begin > std::chrono::seconds(5)) (void)Save();
	}
	programs.warm_permutations = {};
	programs.warm_recipes      = {};
	programs.warm_records      = {};
	if (settings.background) {
		Common::LockGuard lock(m_mutex);
		programs.warming = false;
		programs.ReleaseRetired();
		programs.warm_phase.store(0, std::memory_order_release);
		programs.warmup.ReleaseLoaded(); // (the recording's words: read from its file from now on)
		PipelineCacheLog("Shader warmup: done beside the game in {} ms; meanwhile the game translated {} programs itself "
		                 "({:.0f} ms) and made {} pipelines ({:.0f} ms)",
		                 std::chrono::duration_cast<std::chrono::milliseconds>(std::chrono::steady_clock::now() - begin).count(),
		                 programs.render_translations, programs.render_translate_ms, m_render_pipelines, m_render_pipeline_ms);
	} else {
		const auto memory_after = LocalPlatform::ProcessMemory();
		m_graphics.RefreshMemoryBudget();
		const auto mib = [](uint64_t to, uint64_t from) { return (static_cast<int64_t>(to) - static_cast<int64_t>(from)) >> 20; };
		PipelineCacheLog("Warmup memory: shaders {:+} MiB committed {:+} MiB resident, pipelines {:+} MiB committed {:+} MiB "
		                 "resident, video memory {:+} MiB",
		    mib(memory_shaders.private_bytes, memory_before.private_bytes),
		    mib(memory_shaders.working_set, memory_before.working_set),
		    mib(memory_after.private_bytes, memory_shaders.private_bytes),
		    mib(memory_after.working_set, memory_shaders.working_set),
		    mib(m_graphics.GetDeviceMemoryUsage(), video_before));
		m_graphics.LogVideoMemory("warmup");
		{
			Common::LockGuard lock(m_mutex);
			programs.warmup.ReleaseLoaded(); // (the recording's words: read from its file from now on)
		}
		programs.warmup.StartWriter();
		if (const char* only = std::getenv("KYTY_SHADER_WARMUP_ONLY"); only && std::string_view(only) == "1") {
			if (!Save()) {
				PipelineCacheLog("Shader precompile: failed to save cache");
				std::fflush(nullptr);
				Common::RunExitDrain();
				std::_Exit(1);
			}
			PipelineCacheLog("Shader precompile: complete ({} inputs, {} graphics and {} compute pipelines)",
			    programs.warmup.records.size(), m_graphics_pipelines.size(), m_compute_pipelines.size());
			std::fflush(nullptr);
			Common::RunExitDrain();
			std::_Exit(0);
		}
	}
	if (by_scene) {
		SceneLoop(settings.compute_video);
		return;
	}
	if (!m_warmup_stop.load(std::memory_order_relaxed)) StartShaderPrefetch(std::move(recorded_inputs));
}

void PipelineCache::WarmScene(uint32_t scene, uint64_t compute_video, bool in_memory) {
	auto& programs = *m_program_cache;
	m_scenes_warmed.insert(scene);
	// (Mode 4) What the earlier batches made ahead that no draw took dropped, before this scene posts its own.
	if (::kyty_local_speculate_mode.load(std::memory_order_relaxed) == 4) DropTableAheadUnmet();
	bool known = scene != SceneTags::None && SceneTags::Knows(scene);
	std::unordered_set<uint64_t> only;
	if (known) only = SceneTags::Recipes(scene);
	// (Later scenes: the recording read again, records and recipes only appended to it, so the indices hold; each
	// input's permutation looked up: none, the program left or the game made its own, its pipelines made where needed.
	// warm_records views `records` until the pipelines are made.)
	std::vector<std::vector<uint32_t>> records;
	if (!in_memory) {
		std::vector<std::vector<uint32_t>> recipes;
		if (!LocalShaderWarmup::Cache::ReadInputs(m_warmup_path, records, recipes)) {
			PipelineCacheLog("Scene warmup: {}: the recording could not be read", SceneTags::Name(scene));
			return;
		}
		if (known) std::erase_if(recipes, [&](const auto& words) { return !only.contains(LocalShaderWarmup::RecipeKey(words)); });
		std::vector<uint8_t> needed(records.size(), 0);
		for (const auto& words: recipes) {
			LocalShaderWarmup::PipelineRecord recipe;
			LocalShaderWarmup::Reader         reader {words};
			if (!LocalShaderWarmup::VisitPipeline(reader, recipe)) continue;
			for (const auto index: {recipe.vertex, recipe.pixel, recipe.compute})
				if (index < needed.size()) needed[index] = 1;
		}
		std::vector<std::pair<uint32_t, LocalShaderWarmup::Record>> decoded;
		for (uint32_t i = 0; i < records.size(); ++i) {
			if (needed[i] == 0) continue;
			LocalShaderWarmup::Record record;
			LocalShaderWarmup::Reader reader {records[i]};
			if (LocalShaderWarmup::Visit(reader, record)) decoded.emplace_back(i, std::move(record));
		}
		Common::LockGuard lock(m_mutex);
		programs.warming = true;
		programs.warm_permutations.assign(records.size(), nullptr);
		for (const auto& [index, record]: decoded) programs.warm_permutations[index] = programs.FindRecorded(record);
		programs.warm_records.assign(records.begin(), records.end());
		programs.warm_recipes = std::move(recipes);
	}
	// Tags of which fewer than half are among the recording's recipes are another recording's (it started over).
	size_t present = 0;
	if (known) {
		for (const auto& words: programs.warm_recipes) present += only.contains(LocalShaderWarmup::RecipeKey(words)) ? 1 : 0;
		if (present * 2 < only.size()) {
			PipelineCacheLog("Scene warmup: {}: {} of its {} pipelines recorded, the recording's taken", SceneTags::Name(scene),
			                 present, only.size());
			known = false;
		}
	}
	if (known) {
		PipelineCacheLog("Scene warmup: {}: its {} recorded pipelines", SceneTags::Name(scene), present);
	} else {
		PipelineCacheLog("Scene warmup: {}: not known yet, every recorded pipeline",
		                 scene != SceneTags::None ? SceneTags::Name(scene) : std::string("no scene"));
		m_scene_warmed_all = true;
		if (!in_memory)
			for (const auto& words: programs.warm_recipes) only.insert(LocalShaderWarmup::RecipeKey(words));
	}
	// (Mode 4) The scene's recorded table pairs' table programs queued on the ahead pool now, before its draws meet them,
	// ahead of its pipelines, and their table pipelines once both programs of a pair are made (ProgramCache::PostTableAhead).
	// The plans an earlier scene's jobs pinned that no lookup released let go first (ProgramCache::AheadJob).
	if (::kyty_local_speculate_mode.load(std::memory_order_relaxed) == 4) {
		{
			Common::LockGuard lock(m_mutex);
			programs.ReleasePlanPins();
		}
		// The programs of the scene's recipes (the set WarmPipelines makes pipelines of) marked as the scene's.
		programs.KeepScenePlans(scene, known || !in_memory ? &only : nullptr, m_mutex);
		const auto posted = programs.PostTableAhead(programs.warm_records, programs.warm_recipes,
		                                            known || !in_memory ? &only : nullptr, m_mutex);
		PipelineCacheLog("Table ahead: {}: {} table programs queued (their vertex programs follow their pixel programs)",
		                 scene != SceneTags::None ? SceneTags::Name(scene) : std::string("no scene"), posted);
	}
	WarmPipelines(compute_video, true, known || !in_memory ? &only : nullptr);
	if (!in_memory) {
		Common::LockGuard lock(m_mutex);
		programs.warming = false;
		programs.ReleaseRetired();
		programs.warm_phase.store(0, std::memory_order_release);
		programs.warm_permutations = {};
		programs.warm_records      = {};
		programs.warm_recipes      = {};
	}
}

// (tirones-16gb, KYTY_RUTA) La grabacion leida para la escena en curso: las recetas con su clave y, de los registros,
// solo los que usan las recetas de `escena` (los demas vacios: no se van a traducir). Falso: no se pudo leer (el
// escritor la esta cambiando: se vuelve a intentar).
bool PipelineCache::RutaCargar(const std::unordered_set<uint64_t>& escena) {
	auto& g = m_ruta_grabacion;
	g       = {};
	if (!LocalShaderWarmup::Cache::ReadInputs(m_warmup_path, g.records, g.recipes)) {
		g = {};
		return false;
	}
	g.keys.reserve(g.recipes.size());
	std::vector<uint8_t> needed(g.records.size(), 0);
	for (const auto& words: g.recipes) {
		const auto key = LocalShaderWarmup::RecipeKey(words);
		g.keys.push_back(key);
		if (!escena.contains(key)) continue;
		LocalShaderWarmup::PipelineRecord recipe;
		LocalShaderWarmup::Reader         reader {words};
		if (!LocalShaderWarmup::VisitPipeline(reader, recipe)) continue;
		for (const auto index: {recipe.vertex, recipe.pixel, recipe.compute})
			if (index < needed.size()) needed[index] = 1;
	}
	for (size_t i = 0; i < g.records.size(); ++i)
		if (needed[i] == 0) std::vector<uint32_t>().swap(g.records[i]);
	g.loaded = true;
	g.used   = std::chrono::steady_clock::now();
	{
		// (ram-emulador: lo que la grabacion releida ocupa mientras esta cargada.)
		uint64_t bytes = g.keys.capacity() * sizeof(uint64_t) + (g.records.capacity() + g.recipes.capacity()) * sizeof(std::vector<uint32_t>);
		for (const auto& words: g.records) bytes += words.capacity() * sizeof(uint32_t);
		for (const auto& words: g.recipes) bytes += words.capacity() * sizeof(uint32_t);
		RamEmulador::Pon(RamEmulador::GrabacionRuta, bytes);
	}
	return true;
}

// (tirones-16gb, KYTY_RUTA) Un lote: las pipelines de las recetas `keys`, como WarmScene hace las de una escena con la
// grabacion releida (las permutaciones que el juego ya tiene, FindRecorded, `warming` puesto mientras se usan), mas lo
// que alli no hace falta porque el arranque ya tradujo todo: las permutaciones que faltan (TranslateRuta).
void PipelineCache::WarmRuta(const std::vector<uint64_t>& keys, uint64_t compute_video, const char* motivo) {
	auto& programs = *m_program_cache;
	auto& g        = m_ruta_grabacion;
	if (keys.empty() || !g.loaded || m_warmup_stop.load(std::memory_order_relaxed)) return;
	const auto begin = std::chrono::steady_clock::now();
	g.used           = begin;
	const std::unordered_set<uint64_t> only(keys.begin(), keys.end());
	std::vector<std::vector<uint32_t>> recipes;
	std::vector<uint8_t>               needed(g.records.size(), 0);
	for (size_t i = 0; i < g.recipes.size(); ++i) {
		if (!only.contains(g.keys[i])) continue;
		LocalShaderWarmup::PipelineRecord recipe;
		LocalShaderWarmup::Reader         reader {g.recipes[i]};
		if (!LocalShaderWarmup::VisitPipeline(reader, recipe)) continue;
		// (Una receta de un registro que RutaCargar solto - no era de la escena al cargar - se deja: se hara donde se use.)
		bool whole = true;
		for (const auto index: {recipe.vertex, recipe.pixel, recipe.compute})
			if (index != LocalShaderWarmup::NoShader && (index >= g.records.size() || g.records[index].empty())) whole = false;
		if (!whole) continue;
		for (const auto index: {recipe.vertex, recipe.pixel, recipe.compute})
			if (index < needed.size()) needed[index] = 1;
		recipes.push_back(g.recipes[i]);
	}
	if (recipes.empty()) return;
	const size_t                                                 asked = recipes.size();
	std::vector<std::pair<uint32_t, LocalShaderWarmup::Record>> decoded;
	std::vector<uint32_t>                                        indices;
	for (uint32_t i = 0; i < g.records.size(); ++i) {
		if (needed[i] == 0) continue;
		LocalShaderWarmup::Record record;
		LocalShaderWarmup::Reader reader {g.records[i]};
		if (!LocalShaderWarmup::Visit(reader, record)) continue;
		decoded.emplace_back(i, std::move(record));
		indices.push_back(i);
	}
	size_t found = 0;
	{
		Common::LockGuard lock(m_mutex);
		programs.warming = true;
		programs.warm_permutations.assign(g.records.size(), nullptr);
		for (const auto& [index, record]: decoded) {
			programs.warm_permutations[index] = programs.FindRecorded(record);
			found += programs.warm_permutations[index] != nullptr ? 1 : 0;
		}
		programs.warm_records.assign(g.records.begin(), g.records.end());
		programs.warm_recipes = std::move(recipes);
	}
	decltype(decoded)().swap(decoded);
	const auto [translated, cached] =
	    programs.TranslateRuta(m_mutex, indices, ProgramCache::WarmupThreads(true), m_warmup_stop);
	m_ruta_ultimo = {};
	if (!m_warmup_stop.load(std::memory_order_relaxed)) WarmPipelines(compute_video, true, &only, true);
	{
		Common::LockGuard lock(m_mutex);
		programs.warming = false;
		programs.ReleaseRetired();
		programs.warm_permutations = {};
		programs.warm_records      = {};
		programs.warm_recipes      = {};
	}
	const auto& lote = m_ruta_ultimo;
	m_ruta_hechas += lote.hechas;
	// (Una linea por lote de entrada; de los lotes de ruta, los 8 primeros y luego la suma en la linea periodica.)
	static uint32_t lineas = 0; // (solo m_warmup_thread)
	const bool      ruta   = std::string_view(motivo) == "ruta";
	if (!ruta || lineas++ < 8)
		PipelineCacheLog("[ruta] {}: {} recetas pedidas, {} pipelines hechas en segundo plano ({} ya las tenia el juego, {} "
		                 "saltadas, {} de computo fuera del tope de video) en {} ms con {} hilos; shaders: {} ya en memoria, {} "
		                 "traducidos ahora ({} leidos de la cache de disco)",
		                 motivo, asked, lote.hechas, lote.del_juego + (asked > lote.trabajos ? asked - lote.trabajos : 0),
		                 lote.saltadas, lote.compute_fuera,
		                 std::chrono::duration_cast<std::chrono::milliseconds>(std::chrono::steady_clock::now() - begin).count(),
		                 lote.hilos, found, translated, cached);
}

// (tirones-16gb, KYTY_RUTA) El hilo del precalentado por ruta, hasta m_warmup_stop. Cada escena en que entra el juego:
// la grabacion releida, su orden (las recetas de la grabacion, en su orden, que la escena tiene etiquetadas) y lo seguro
// a hacer ya (SceneRuta::Entrar). Jugando, cada medio segundo: las vecinas de lo recien ligado (SceneRuta::Pedir), solo
// con al menos KYTY_RUTA_MIN_LIBRE_MB (512) de memoria fisica disponible: es especulativo (puede que no se liguen), y a un
// PC sin RAM libre no se le pide mas; sus centros quedan pendientes. Las etiquetas de escena y la ruta se guardan cada 15
// s (antes, en estos PCs, solo al salir: una sesion que acababa mal las perdia).
void PipelineCache::RutaLoop(uint64_t compute_video) {
	LocalPlatform::SetThreadName("Kyty.Warmup");
	auto& programs = *m_program_cache;
	// (La cache de disco la abre el cargador del prefetch: hasta que este listo o no vaya a haberlo, 60 s como mucho.)
	for (int i = 0; i < 600 && !m_warmup_stop.load(std::memory_order_relaxed); ++i) {
		const auto* prefetch = programs.prefetch_live.load(std::memory_order_acquire);
		if (programs.prefetch_end.load(std::memory_order_acquire) != 0 ||
		    (prefetch != nullptr && prefetch->ready.load(std::memory_order_acquire)))
			break;
		std::this_thread::sleep_for(std::chrono::milliseconds(100));
	}
	const auto megas = [](const char* name, uint64_t fallback) {
		const char* value = std::getenv(name);
		if (value == nullptr || *value == '\0') return fallback;
		char*      rest   = nullptr;
		const auto parsed = std::strtoull(value, &rest, 10);
		return rest == value || *rest != '\0' || parsed > (uint64_t {1} << 20u) ? fallback : parsed;
	};
	constexpr int64_t SaveSeconds = 15, LineSeconds = 30, IdleSeconds = 60;
	const uint64_t    min_libre   = megas("KYTY_RUTA_MIN_LIBRE_MB", 512) << 20u;
	const size_t      tope        = static_cast<size_t>(std::clamp<uint64_t>(megas("KYTY_RUTA_ENTRADA", 2048), 0, 16384));
	uint64_t          seen        = SceneTags::Generation();
	bool              primera     = true;
	uint32_t          retries     = 0;
	uint64_t          sin_ram     = 0, reported = UINT64_MAX;
	auto              saved       = std::chrono::steady_clock::now();
	auto              asked       = saved, line = saved;
	// (Una escena en la que el juego ya estaba al empezar este hilo: tambien se entra en ella.)
	if (SceneTags::Current() != SceneTags::None) seen = seen - 1;
	while (!m_warmup_stop.load(std::memory_order_relaxed)) {
		std::this_thread::sleep_for(std::chrono::milliseconds(100));
		const auto now = std::chrono::steady_clock::now();
		if (now - saved >= std::chrono::seconds(SaveSeconds)) {
			(void)SceneTags::Save();
			(void)SceneRuta::Save();
			saved = now;
		}
		if (const auto generation = SceneTags::Generation(); generation != seen) {
			const auto scene = SceneTags::Current();
			const auto tags  = SceneTags::Recipes(scene);
			if (!RutaCargar(tags)) {
				// (Hasta 5 s de reintentos; luego la escena se queda sin su lote de entrada.)
				if (++retries < 50) continue;
				PipelineCacheLog("[ruta] {}: la grabacion no se pudo leer", SceneTags::Name(scene));
			}
			retries = 0;
			seen    = generation;
			std::vector<uint64_t>        orden;
			std::unordered_set<uint64_t> listed;
			for (const auto key: m_ruta_grabacion.keys)
				if (tags.contains(key) && listed.insert(key).second) orden.push_back(key);
			const size_t known  = orden.size();
			const auto   seguro = SceneRuta::Entrar(scene, std::move(orden), primera, tope);
			PipelineCacheLog("[ruta] {}: {} de sus {} recetas etiquetadas estan en la grabacion; {} a hacer ya ({})",
			                 SceneTags::Name(scene), known, tags.size(), seguro.size(),
			                 primera ? "primera escena de la sesion: donde se dejo" : "llegada viajando");
			primera = false;
			WarmRuta(seguro, compute_video, "entrada");
			asked = std::chrono::steady_clock::now();
			continue;
		}
		if (now - asked >= std::chrono::milliseconds(500) && SceneRuta::CentrosPendientes() != 0) {
			asked = now;
			if (const auto available = LocalPlatform::AvailablePhysicalMemory(); available != 0 && available < min_libre) {
				sin_ram++;
			} else if (auto& tope = RamEmulador::R();
			           RamEmulador::RutaToca(tope.vivas.load(std::memory_order_relaxed), RamEmulador::RutaTope(),
			                                 tope.apagado.load(std::memory_order_relaxed) != 0)) {
				// (ram-emulador, KYTY_RUTA_TOPE; 0 = como antes) Ya hay mas hechas y sin ligar que el tope + su margen: no se
				// piden mas especulativas hasta que los draws liguen de las hechas o el hilo de la GPU se lleve las mas
				// antiguas (EvictIdlePipelines). Sus centros quedan pendientes, como sin RAM libre.
				tope.aplazados.fetch_add(1, std::memory_order_relaxed);
			} else {
				if (!m_ruta_grabacion.loaded && !RutaCargar(SceneTags::Recipes(SceneTags::Current()))) continue;
				WarmRuta(SceneRuta::Pedir(512), compute_video, "ruta");
			}
		}
		if (m_ruta_grabacion.loaded && now - m_ruta_grabacion.used >= std::chrono::seconds(IdleSeconds)) {
			m_ruta_grabacion = {};
			RamEmulador::Pon(RamEmulador::GrabacionRuta, 0); // (ram-emulador)
		}
		if (now - line >= std::chrono::seconds(LineSeconds)) {
			line = now;
			const auto cuenta = SceneRuta::Contar();
			if (const auto mark = cuenta.ligadas + cuenta.pedidas + m_ruta_hechas + sin_ram; mark != reported) {
				reported = mark;
				PipelineCacheLog("[ruta] sesion: {} recetas ligadas por primera vez ({} conocidas de la escena, {} centros), {} "
				                 "pedidas, {} pipelines hechas en segundo plano, {} lotes aplazados por menos de {} MiB libres; "
				                 "el hilo de render hizo {} ({} que la escena ya tenia, {} nuevas, {} sin receta)",
				                 cuenta.ligadas, cuenta.conocidas, cuenta.centros, cuenta.pedidas, m_ruta_hechas, sin_ram,
				                 min_libre >> 20u, PipelinesRender::g_total.load(), PipelinesRender::g_de_escena.load(),
				                 PipelinesRender::g_nueva.load(), PipelinesRender::g_sin_receta.load());
			}
		}
	}
	(void)SceneRuta::Save();
}

// (esperas-render, KYTY_WARM_ARRANQUE=0: apagado) Las recetas del arranque que estan en la grabacion, hechas por
// WarmScene(Boot) solo si la mayoria estan en ella (si no, WarmScene haria TODO lo grabado: el arranque seria mas lento).
void PipelineCache::WarmBoot(uint64_t compute_video) {
	static const bool on = [] {
		const char* v = std::getenv("KYTY_WARM_ARRANQUE");
		return !(v != nullptr && v[0] == '0');
	}();
	if (!on) {
		PipelineCacheLog("[warm-arranque] apagado (KYTY_WARM_ARRANQUE=0)");
		return;
	}
	if (!SceneTags::Knows(SceneTags::Boot)) {
		PipelineCacheLog("[warm-arranque] nada apuntado aun: se apunta en esta sesion, desde la siguiente se calienta antes del titulo");
		return;
	}
	const auto only    = SceneTags::Recipes(SceneTags::Boot);
	size_t     present = 0;
	for (const auto& words: m_program_cache->warm_recipes) present += only.contains(LocalShaderWarmup::RecipeKey(words)) ? 1 : 0;
	if (present == 0 || present * 2 < only.size()) {
		PipelineCacheLog("[warm-arranque] {} recetas apuntadas, {} en la grabacion: no se calienta", only.size(), present);
		return;
	}
	const auto begin = std::chrono::steady_clock::now();
	WarmScene(SceneTags::Boot, compute_video, true);
	PipelineCacheLog("[warm-arranque] {} pipelines del titulo/menus/primera carga hechos antes del titulo en {} ms", present,
	                 std::chrono::duration_cast<std::chrono::milliseconds>(std::chrono::steady_clock::now() - begin).count());
}

// The warmup thread after its start-up work: each scene the game loads gets its recorded pipelines (WarmScene; none
// once every recorded one was made), and the scene tags are saved every SaveSeconds, until m_warmup_stop.
void PipelineCache::SceneLoop(uint64_t compute_video) {
	constexpr int64_t SaveSeconds = 15;
	uint64_t          seen        = SceneTags::Generation();
	auto              saved       = std::chrono::steady_clock::now();
	while (!m_warmup_stop.load(std::memory_order_relaxed)) {
		std::this_thread::sleep_for(std::chrono::milliseconds(100));
		if (const auto now = std::chrono::steady_clock::now(); now - saved >= std::chrono::seconds(SaveSeconds)) {
			(void)SceneTags::Save();
			saved = now;
		}
		if (const auto generation = SceneTags::Generation(); generation != seen) {
			seen = generation;
			if (::kyty_local_speculate_mode.load(std::memory_order_relaxed) == 4) {
				// (Mode 4) At every scene change the plans pinned for the ahead pool's programs that no lookup released (WarmScene
				// runs only for a scene not warmed yet: the last warmed scene's, or a scene's on a return to it, would stay).
				Common::LockGuard lock(m_mutex);
				m_program_cache->ReleasePlanPins();
			}
			const auto scene = SceneTags::Current();
			ShadersContador::Linea(SceneTags::Name(scene).c_str()); // (shcache: al cambiar de mapa)
			if (!m_scene_warmed_all && !m_scenes_warmed.contains(scene)) WarmScene(scene, compute_video, false);
		}
	}
}

// KYTY_SHADER_PREFETCH (default on; 0 off): ProgramCache::StartPrefetch, the warmup's programs left out.
void PipelineCache::StartShaderPrefetch(std::vector<std::vector<uint32_t>> recorded_inputs) {
	const char* prefetch = std::getenv("KYTY_SHADER_PREFETCH");
	if ((prefetch != nullptr && std::string_view(prefetch) == "0") || KYTY_BUILD != KYTY_BUILD_RELEASE ||
	    PipelineCacheTitleId().empty()) {
		m_program_cache->ReleaseDiskIndex(); // (the warmup's)
		m_program_cache->prefetch_end.store(2, std::memory_order_release);
		return;
	}
	auto identity = PipelineCacheTitleId() + ShaderInputDeviceSignature(m_graphics.GetPhysicalDeviceProperties());
	// The release's recorded play for a PC without its own (KYTY_PREFETCH_RELEASE=0: not): next to the seed file
	// precompile-windows.ps1 used, released-<title>_<version>.seeds (the package's folder, or _Build\static-precompile in a
	// source tree).
	std::filesystem::path released;
	if (const char* value = std::getenv("KYTY_PREFETCH_RELEASE"); value == nullptr || std::string_view(value) != "0") {
		const auto      name = "released-" + PipelineCacheGameId() + ".seeds";
		std::error_code error;
		for (const auto& candidate: {std::filesystem::path(name), std::filesystem::path("_Build") / "static-precompile" / name}) {
			if (std::filesystem::is_regular_file(candidate, error)) {
				released = candidate;
				break;
			}
		}
	}
	Common::LockGuard lock(m_mutex);
	m_program_cache->StartPrefetch(StaticInputsPath(), std::move(identity), std::move(m_program_cache->warm_keys),
	                               std::move(recorded_inputs), std::move(released),
	                               m_graphics.SupportsComputeWave64() ? 64u : 32u);
}

PipelineCache::PrefetchProgress PipelineCache::GetPrefetchProgress() const {
	const auto& programs = *m_program_cache;
	if (const auto phase = programs.warm_phase.load(std::memory_order_acquire); phase != 0) {
		const auto total = programs.warm_total.load(std::memory_order_relaxed);
		return {std::min(programs.warm_done.load(std::memory_order_relaxed), total), total,
		        phase == 1 ? "Preparing recorded shaders" : "Preparing recorded pipelines"};
	}
	const auto* prefetch = programs.prefetch_live.load(std::memory_order_acquire);
	if (prefetch == nullptr || !prefetch->ready.load(std::memory_order_acquire)) return {};
	const auto total = prefetch->groups.size();
	return {std::min(prefetch->finished.load(std::memory_order_relaxed), total), total};
}

bool PipelineCache::PrefetchWaitEnabled() {
	static const bool on = [] {
		const char* value = std::getenv("KYTY_PREFETCH_WAIT");
		return value != nullptr && std::string_view(value) == "1";
	}();
	return on;
}

// No deadlock: the game is held before its first instruction (no guest thread exists yet, no guest submission, the GPU
// thread idle), and what the hold waits for needs none of it. The warmup beside the game (TranslateWarmup, and
// WarmPipelines when not by scene: m_mutex, which the idle GPU thread does not hold, and the driver) and the prefetch (its
// loader: the input files and the shader cache; its workers and helpers: the recompiler on recorded inputs, the scratch
// file) read no guest memory and wait for no guest work; the pipelines by scene (the one part that waits for the game,
// its first scene) come after the prefetch has started and are not waited for here. The window's message loop
// stays on the main thread (WindowRun), and the progress is painted there by posted tasks, never waited for. Ends
// early: the prefetch done (1) or not running (2: off, no inputs, no scratch file); else after KYTY_PREFETCH_WAIT_S (a
// PC short of memory, WaitForMemory, makes no programs play has not met: the hold times out there and the game starts).
void PipelineCache::HoldForShaderPrefetch(const std::function<void(const PrefetchProgress&)>& show) {
	if (!PrefetchWaitEnabled()) return;
	// (KYTY_PREFETCH_WAIT_S: whole seconds, clamped to 1-7200; unset, empty or not a number: 600.)
	static const int64_t limit = [] {
		constexpr int64_t Default = 600, Least = 1, Most = 7200;
		const char*       value   = std::getenv("KYTY_PREFETCH_WAIT_S");
		if (value == nullptr || *value == '\0') return Default;
		char*           rest   = nullptr;
		const long long parsed = std::strtoll(value, &rest, 10);
		if (rest == value || *rest != '\0') return Default;
		return std::clamp<int64_t>(parsed, Least, Most);
	}();
	auto&      programs = *m_program_cache;
	const auto begin    = std::chrono::steady_clock::now();
	PipelineCacheLog("Shader prefetch wait: the game starts once every program is translated (KYTY_PREFETCH_WAIT=1, at "
	                 "most {} s)",
	                 limit);
	uint32_t end = 0;
	while ((end = programs.prefetch_end.load(std::memory_order_acquire)) == 0 &&
	       std::chrono::steady_clock::now() - begin < std::chrono::seconds(limit)) {
		if (show) show(GetPrefetchProgress());
		std::this_thread::sleep_for(std::chrono::milliseconds(250));
	}
	m_game_held.store(false, std::memory_order_release);
	const double waited   = std::chrono::duration<double>(std::chrono::steady_clock::now() - begin).count();
	const auto   progress = GetPrefetchProgress();
	const auto*  prefetch = programs.prefetch_live.load(std::memory_order_acquire);
	const size_t cached   = prefetch != nullptr && prefetch->ready.load(std::memory_order_acquire) ? prefetch->cache_loaded : 0;
	if (end == 1)
		PipelineCacheLog("Shader prefetch wait: done in {:.1f} s, {} programs translated ({} of them from the prefetch cache)",
		                 waited, progress.total, cached);
	else if (end == 2)
		PipelineCacheLog("Shader prefetch wait: no shader prefetch runs; the game starts after {:.1f} s", waited);
	else
		PipelineCacheLog("Shader prefetch wait: timed out after {:.1f} s, {} of {} programs translated; the game starts",
		                 waited, progress.done, progress.total);
}

// (`ruta`, KYTY_RUTA: un lote del precalentado por ruta, jugando. Sin el cartel de progreso del HUD ni sus lineas (el que
// llama escribe la suya, m_ruta_ultimo), y lo que sale del almacen estatico guarda como rehacerse (KeepsRemake), como lo
// que hace el juego: asi el barrido de los mundos que se dejan (EvictIdlePipelines, 16 GB) tambien se lo lleva.)
void PipelineCache::WarmPipelines(uint64_t compute_video, bool background, const std::unordered_set<uint64_t>* only, bool ruta) {
	auto& programs = *m_program_cache;
	const auto begin = std::chrono::steady_clock::now();
	const auto get = [&](uint32_t index) -> ProgramCache::Permutation* {
		return index < programs.warm_permutations.size() ? programs.warm_permutations[index] : nullptr;
	};
	const auto decode = [&](uint32_t index, LocalShaderWarmup::Record& record) {
		LocalShaderWarmup::Reader reader {programs.warm_records[index]};
		return LocalShaderWarmup::Visit(reader, record);
	};
	// Recipes are resolved and deduplicated here; the driver compilations (the slow part with a cold driver cache) run
	// on KYTY_SHADER_WARMUP_THREADS workers (beside the game below normal priority), and this thread adds what they
	// made under m_mutex: a pipeline the game made meanwhile stays the game's, the warmup's is destroyed unused.
	struct Job {
		LocalShaderWarmup::PipelineRecord recipe;
		const ProgramCache::Permutation*  vertex = nullptr;
		const ProgramCache::Permutation*  pixel = nullptr;
		const ProgramCache::Permutation*  compute = nullptr;
		GraphicsPipelineKey               key;
		uint64_t                          recipe_key = 0;
	};
	std::vector<Job> jobs;
	jobs.reserve(programs.warm_recipes.size());
	std::unordered_set<GraphicsPipelineKey, GraphicsPipelineKeyHash> graphics_keys;
	std::unordered_set<uint64_t>                                     compute_ids;
	std::atomic<size_t> skipped {0};
	// The most recently recorded first (the area played last, likely the one the save is in): what a video memory cap
	// for compute pipelines leaves out are the oldest.
	for (auto recorded = programs.warm_recipes.rbegin(); recorded != programs.warm_recipes.rend(); ++recorded) {
		Job job;
		job.recipe_key = LocalShaderWarmup::RecipeKey(*recorded);
		if (only != nullptr && !only->contains(job.recipe_key)) continue;
		LocalShaderWarmup::Reader reader {*recorded};
		if (!LocalShaderWarmup::VisitPipeline(reader, job.recipe)) { ++skipped; continue; }
		if (job.recipe.compute != LocalShaderWarmup::NoShader) {
			job.compute = get(job.recipe.compute);
			if (!job.compute) { ++skipped; continue; }
			if (!compute_ids.insert(job.compute->handle.id).second) continue;
		} else {
			job.vertex = get(job.recipe.vertex);
			job.pixel  = get(job.recipe.pixel);
			if (!job.vertex || (job.recipe.pixel != LocalShaderWarmup::NoShader && !job.pixel)) { ++skipped; continue; }
			job.key = {job.recipe.rendering, job.vertex->handle.id, job.pixel ? job.pixel->handle.id : 0,
			           job.recipe.vertex_input, job.recipe.state};
			if (!graphics_keys.insert(job.key).second) continue;
		}
		jobs.push_back(std::move(job));
	}
	if (only != nullptr) {
		// (A later scene's: what an earlier one made, or the game, stays.)
		Common::LockGuard lock(m_mutex);
		std::erase_if(jobs, [&](const Job& job) {
			return job.compute != nullptr ? m_compute_pipelines.contains(job.compute->handle.id) : m_graphics_pipelines.contains(job.key);
		});
	}
	if (background && !ruta) {
		programs.warm_total.store(jobs.size(), std::memory_order_relaxed);
		programs.warm_done.store(0, std::memory_order_relaxed);
		programs.warm_phase.store(2, std::memory_order_release);
	}

	std::atomic<size_t> next {0}, computes {0}, left {0};
	// Compute pipelines while the warmup's video memory stays under `compute_video` (checked every 32 of them).
	m_graphics.RefreshMemoryBudget();
	const uint64_t    video_start = m_graphics.GetDeviceMemoryUsage();
	std::atomic<bool> compute_full {false};
	// What the workers made (job index and pipeline), for this thread to add.
	std::mutex                                                made_mutex;
	std::condition_variable                                   made_ready;
	std::vector<std::pair<size_t, std::unique_ptr<Pipeline>>> made;
	uint32_t                                                  workers_done = 0;
	const auto work = [&] {
		for (size_t n; (n = next.fetch_add(1, std::memory_order_relaxed)) < jobs.size();) {
			if (m_warmup_stop.load(std::memory_order_relaxed) || std::chrono::steady_clock::now() >= programs.warm_deadline)
				return;
			auto& job      = jobs[n];
			auto  pipeline = std::make_unique<Pipeline>();
			if (job.compute) {
				if (compute_full.load(std::memory_order_relaxed)) { ++left; continue; }
				LocalShaderWarmup::Record input;
				if (!decode(job.recipe.compute, input)) { ++skipped; continue; }
				input.compute.stage.program = &job.compute->program;
				CreatePipelineInternal(m_graphics, *pipeline, input.compute, job.compute->handle.module, m_driver_cache);
				if (ruta && pipeline->pipeline != nullptr && KeepsRemake(m_graphics, *pipeline, LastPipelineFromStore())) {
					pipeline->remake = std::make_shared<const std::function<void(Pipeline&)>>(
					    [this, input_info = input.compute, module = job.compute->handle.module](Pipeline& target) {
						    CreatePipelineInternal(m_graphics, target, input_info, module, m_driver_cache, PipelineBuild::Full);
					    });
				}
				if (compute_video != UINT64_MAX && (computes.fetch_add(1, std::memory_order_relaxed) + 1) % 32 == 0) {
					m_graphics.RefreshMemoryBudget();
					const auto video = m_graphics.GetDeviceMemoryUsage();
					if (video > video_start && video - video_start >= compute_video) compute_full.store(true);
				}
			} else {
				LocalShaderWarmup::Record vs, ps;
				if (!decode(job.recipe.vertex, vs) || (job.pixel && !decode(job.recipe.pixel, ps))) { ++skipped; continue; }
				vs.vertex.stage.program = &job.vertex->program;
				if (job.pixel) ps.pixel.stage.program = &job.pixel->program;
				CreatePipelineInternal(m_graphics, *pipeline, job.recipe.rendering, job.recipe.vertex_input,
					vs.vertex, job.vertex->handle, job.pixel ? &ps.pixel : nullptr,
					job.pixel ? job.pixel->handle : ShaderProgram {}, job.recipe.state, m_driver_cache);
				if (ruta && pipeline->pipeline != nullptr && KeepsRemake(m_graphics, *pipeline, LastPipelineFromStore())) {
					GraphicsMakeInputs inputs;
					inputs.rendering       = job.recipe.rendering;
					inputs.vertex_input    = job.recipe.vertex_input;
					inputs.static_params   = job.recipe.state;
					inputs.SetVertexInput(vs.vertex);
					inputs.ps_active       = job.pixel != nullptr;
					inputs.vertex_program  = job.vertex->handle;
					inputs.pixel_program   = job.pixel ? job.pixel->handle : ShaderProgram {};
					inputs.native_bindings = false;
					if (job.pixel) inputs.ps_input_info = ps.pixel;
					pipeline->remake = GraphicsRemake(std::move(inputs));
				}
			}
			if (pipeline->pipeline == nullptr || pipeline->pipeline_layout == nullptr) { ++skipped; continue; }
			MainPipelineDone();
			{
				std::lock_guard lock(made_mutex);
				made.emplace_back(n, std::move(pipeline));
			}
			made_ready.notify_one();
		}
	};
	const uint32_t threads = std::min<uint32_t>(ProgramCache::WarmupThreads(background),
	                                            static_cast<uint32_t>(std::max<size_t>(jobs.size(), 1)));
	size_t compiled = 0, present = 0;
	{
		std::vector<std::jthread> pool;
		for (uint32_t t = 0; t < threads; ++t)
			pool.emplace_back([&] {
				if (background) {
					LocalPlatform::SetThreadName("Kyty.Warmup");
					LocalPlatform::MakeBackgroundThread(std::getenv("KYTY_RENDER_CPUS"));
				}
				work();
				{
					std::lock_guard lock(made_mutex);
					workers_done++;
				}
				made_ready.notify_one();
			});
		for (bool finished = false; !finished;) {
			std::vector<std::pair<size_t, std::unique_ptr<Pipeline>>> batch;
			{
				std::unique_lock lock(made_mutex);
				made_ready.wait(lock, [&] { return !made.empty() || workers_done == threads; });
				batch.swap(made);
				finished = workers_done == threads;
			}
			if (batch.empty()) continue;
			{
				Common::LockGuard lock(m_mutex);
				for (auto& [n, pipeline]: batch) {
					const auto& job   = jobs[n];
					pipeline->recipe  = job.recipe_key;
					// (ram-emulador, KYTY_RUTA_TOPE) Las de la ruta nacen sin ligar: el primer ligado lo quita (BindPipelineHandle).
					// Solo las que guardan como rehacerse (las del almacen estatico: las unicas que el tope puede llevarse);
					// contar las demas pararia la ruta sin poder soltar nada.
					const bool con_tope = ruta && pipeline->remake != nullptr;
					if (con_tope) pipeline->ruta_sin_ligar = 1;
					const bool  added = job.compute != nullptr
					                        ? m_compute_pipelines.try_emplace(job.compute->handle.id, std::move(pipeline)).second
					                        : m_graphics_pipelines.try_emplace(job.key, std::move(pipeline)).second;
					added ? ++compiled : ++present;
					if (ruta && added) {
						RamEmulador::R().hechas.fetch_add(1, std::memory_order_relaxed);
						if (con_tope) RamEmulador::R().vivas.fetch_add(1, std::memory_order_relaxed);
						else RamEmulador::R().sin_rehacer.fetch_add(1, std::memory_order_relaxed);
					}
				}
			}
			for (auto& [n, pipeline]: batch)
				if (pipeline != nullptr) m_graphics.device.destroyPipeline(pipeline->pipeline, nullptr); // (the game's came first)
			if (ruta) continue;
			if (const auto done = compiled + present; done / 1000 != (done - batch.size()) / 1000)
				PipelineCacheLog("Pipeline warmup: compiling {}/{}", done, jobs.size());
			if (background) programs.warm_done.store(compiled + present, std::memory_order_relaxed);
			else StartupProgress::Report("Preparing pipelines", compiled + present, jobs.size()); // (the main thread's)
		}
	}
	if (ruta) {
		m_ruta_ultimo = {compiled, present, skipped.load(), left.load(), jobs.size(), threads};
		return;
	}
	PipelineCacheLog("Pipeline warmup: compiled {} of {} recipes ({} the game made first), skipped {}, elapsed {} ms ({} "
	                 "threads{})",
		compiled, programs.warm_recipes.size(), present, skipped.load(),
		std::chrono::duration_cast<std::chrono::milliseconds>(std::chrono::steady_clock::now() - begin).count(),
		threads, background ? ", beside the game" : "");
	if (compute_video != UINT64_MAX)
		PipelineCacheLog("Pipeline warmup: compute pipelines up to {} MiB of video memory, {} older ones made when first used",
		                 compute_video >> 20u, left.load());
}

PipelineCache::~PipelineCache() {
	LiveCounters::g_objects_report = nullptr;
	g_live_pipeline_cache          = nullptr;
	FinishCompileWorkers();
	Save();
	auto destroy = [this](const auto& pipelines) {
		for (const auto& [key, pipeline]: pipelines) {
			(void)key;
			if (pipeline->optimized != nullptr) {
				m_graphics.device.destroyPipeline(pipeline->optimized->pipeline, nullptr);
			}
			m_graphics.device.destroyPipeline(pipeline->pipeline, nullptr);
		}
	};
	destroy(m_graphics_pipelines);
	destroy(m_compute_pipelines);
	// (The pipelines' layouts are shared: once all of them are gone.)
	DestroySharedLayouts(m_graphics.device);
	m_graphics.pipeline_binaries = nullptr;
	m_graphics.pipeline_blobs    = nullptr;
	m_graphics.played_pipelines  = nullptr;
	m_played.reset();
	for (const auto pipeline: m_replaced_pipelines) {
		m_graphics.device.destroyPipeline(pipeline, nullptr);
	}
	if (m_driver_cache != nullptr) {
		m_graphics.device.destroyPipelineCache(m_driver_cache, nullptr);
	}
	if (m_table_cache != nullptr) {
		m_graphics.device.destroyPipelineCache(m_table_cache, nullptr);
	}
	if (m_static_cache != nullptr) {
		m_graphics.static_pipeline_cache = nullptr;
		m_graphics.device.destroyPipelineCache(m_static_cache, nullptr);
	}
}

// The static pipeline cache: _PipelineCache/static/<title>_<version>.bin, headed by the GPU and driver it was
// compiled on only (its pipelines are keyed by their whole create info, whatever build made them).
static std::string StaticCacheSignature(const vk::PhysicalDeviceProperties& properties) {
	return "KytyPCStatic1" + ShaderInputDeviceSignature(properties);
}

static std::filesystem::path StaticCachePath() {
	return std::filesystem::path("_PipelineCache") / "static" / (PipelineCacheGameId() + ".bin");
}

// The translation features the static store's pipelines were made with (ShaderRecompiler::Frontend::TranslatorFeatures),
// then those the last precompile translated with: _PipelineCache/static/<title>_<version>.features. The first are written
// by a precompile whose last merge made the store of its own pipelines alone (--merge --prune), the second by the last
// merge of any precompile (--stamp: with recorded play lost, or -Quick, some pipelines stay as they were: another run
// would not make them, so the store is not out of date for that). None (an older store): 0.
static std::filesystem::path StaticFeaturesPath() {
	return std::filesystem::path("_PipelineCache") / "static" / (PipelineCacheGameId() + ".features");
}

static std::pair<uint32_t, uint32_t> ReadStaticStamp() {
	std::ifstream file(StaticFeaturesPath());
	uint32_t      features = 0, attempted = 0;
	if (!(file >> features)) return {0, 0};
	return {features, file >> attempted ? attempted : features};
}

static uint32_t ReadStaticFeatures() {
	return ReadStaticStamp().first;
}

// The release's specialization hints (tools/local/static-precompile/hints-<title>_<version>.hints, read from the
// package's folder), which a precompile compiles what they add of.
static std::filesystem::path StaticHintsPath() {
	return std::filesystem::path("tools") / "local" / "static-precompile" / ("hints-" + PipelineCacheGameId() + ".hints");
}

// Their content's hash: 0 without them.
static uint64_t StaticHintsHash() {
	std::ifstream     file(StaticHintsPath(), std::ios::binary);
	std::vector<char> data((std::istreambuf_iterator<char>(file)), std::istreambuf_iterator<char>());
	return data.empty() ? 0 : XXH3_64bits(data.data(), data.size());
}

// The hints' hash the last precompile ran with (the .features file's third number): none from an older precompile.
static std::optional<uint64_t> ReadStaticHintsStamp() {
	std::ifstream file(StaticFeaturesPath());
	uint32_t      features = 0, attempted = 0;
	uint64_t      hints    = 0;
	if (!(file >> features >> attempted >> std::hex >> hints)) return std::nullopt;
	return hints;
}

// `made`: the store holds this precompile's pipelines alone. (The precompile tool's merge: the emulator has no use.)
[[maybe_unused]] static void WriteStaticFeatures(bool made) {
	namespace Translate = ShaderRecompiler::Frontend;
	const auto      used      = Translate::TranslatorFeatureSet();
	const auto      features  = made ? used : ReadStaticFeatures();
	const auto      path      = StaticFeaturesPath();
	auto            temporary = path;
	std::error_code error;
	temporary += ".tmp";
	{
		std::ofstream file(temporary, std::ios::trunc);
		file << features << ' ' << used << ' ' << std::hex << StaticHintsHash() << '\n';
		if (!file) return;
	}
	std::filesystem::rename(temporary, path, error);
	PipelineCacheLog("Static pipeline store: made with translation features {:#x} (this precompile's: {:#x})", features, used);
}

// Its pipelines as the driver's binaries (VK_KHR_pipeline_binary), read when needed: the driver keeps a
// copy of a whole pipeline cache in memory. Headed by the GPU, the driver and its global pipeline key.
static std::filesystem::path StaticBinariesPath() {
	return std::filesystem::path("_PipelineCache") / "static" / (PipelineCacheGameId() + ".binaries");
}

static std::string StaticBinariesSignature(GraphicContext& graphics) {
	const auto& properties = graphics.GetPhysicalDeviceProperties();
	auto        device     = ShaderInputDeviceSignature(properties);
#ifdef _WIN32
	// AMD's Windows driver keys pipelines by the executable's name: none of a store made before the precompile ran under
	// the emulator's name (precompile-windows.ps1, issue #28) matched the game's keys. Marked, such a store is out of
	// date (StaticCacheCurrent), so the launcher offers the precompile again; others' stores are unchanged.
	constexpr uint32_t AmdVendor = 0x1002u;
	if (properties.vendorID == AmdVendor) device += " made-as-kyty_emulator";
#endif
	return PipelineBinaries::Signature(graphics.device, device);
}

// Without pipeline binaries: each pipeline's own pipeline cache data (pipelineCacheBlobs.h), read when it is needed,
// in place of the static pipeline cache, which the driver copies into memory whole. KYTY_STATIC_BLOBS=0: the cache.
static bool StaticBlobsEnabled() {
	static const bool enabled = [] {
		const char* value = std::getenv("KYTY_STATIC_BLOBS");
		return !(value != nullptr && std::string_view(value) == "0");
	}();
	return enabled;
}

static std::filesystem::path StaticBlobsPath() {
	return std::filesystem::path("_PipelineCache") / "static" / (PipelineCacheGameId() + ".blobs");
}

static std::string StaticBlobsSignature(const vk::PhysicalDeviceProperties& properties) {
	return "KytyPCBlobs1" + ShaderInputDeviceSignature(properties);
}

// (As InitializeStaticCache takes them: none of the store's files, all.)
uint32_t PipelineCache::StaticStoreFeatures() {
	std::error_code error;
	for (const auto& path: {StaticFeaturesPath(), StaticCachePath(), StaticBinariesPath(), StaticBlobsPath()}) {
		if (std::filesystem::exists(path, error)) return ReadStaticFeatures();
	}
	return ~0u;
}

// A static pipeline cache of this GPU and driver exists (its file begins with their signature).
static bool StaticCacheFileMatches(const vk::PhysicalDeviceProperties& properties) {
	const auto    signature = StaticCacheSignature(properties);
	std::ifstream file(StaticCachePath(), std::ios::binary);
	std::string   saved(signature.size(), '\0');
	return file.read(saved.data(), static_cast<std::streamsize>(saved.size())) && saved == signature;
}

// Whether this PC's static precompile is pipeline cache blobs: without pipeline binaries, unless a static pipeline cache
// of this GPU and driver was made before them (no blobs beside it). That one stays in use, and a precompile adds to it as
// it did: a cache made once is never made again for the blobs, which come with the next cache made from nothing (a new
// install, a driver update). Decided once per process.
static bool StaticBlobsMode(GraphicContext& graphics) {
	if (graphics.pipeline_binaries_enabled || !StaticBlobsEnabled()) return false;
	static const bool mode = [&] {
		std::error_code error;
		return std::filesystem::exists(StaticBlobsPath(), error) ||
		       !StaticCacheFileMatches(graphics.GetPhysicalDeviceProperties());
	}();
	return mode;
}

// A pipeline cache file (signature, XXH3 of the payload, payload): the payload, or nothing when the
// file is missing, damaged or from another GPU or driver.
static std::vector<uint8_t> ReadPipelineCacheFile(const std::filesystem::path& path, const std::string& signature) {
	std::ifstream file(path, std::ios::binary | std::ios::ate);
	if (!file) return {};
	const auto size = static_cast<size_t>(file.tellg());
	if (size < signature.size() + sizeof(uint64_t)) return {};
	std::string          saved(signature.size(), '\0');
	uint64_t             hash = 0;
	std::vector<uint8_t> payload(size - signature.size() - sizeof(hash));
	file.seekg(0);
	file.read(saved.data(), static_cast<std::streamsize>(saved.size()));
	file.read(reinterpret_cast<char*>(&hash), sizeof(hash));
	file.read(reinterpret_cast<char*>(payload.data()), static_cast<std::streamsize>(payload.size()));
	if (!file || saved != signature || XXH3_64bits(payload.data(), payload.size()) != hash) return {};
	return payload;
}

void PipelineCache::InitializeStaticCache(bool create) {
	if (PipelineCacheTitleId().empty() || KYTY_BUILD != KYTY_BUILD_RELEASE) return;
#ifndef KYTY_STATIC_PRECOMPILE
	// The game's shaders translated as its static pipeline store's were (before any is translated: the pipeline cache's
	// construction): an older store's pipelines stay in use. No update makes a player compile again: 9935d547's
	// cooperative halves missed an older store on an 8 GB laptop, where the pipelines made at their first use (past the
	// warm-up's video memory) took 4.5-6.6 s each on the render thread. A precompile stamps the store it makes with the
	// features it translated with, and offers itself again until then (StaticCacheCurrent).
	if (!create) {
		namespace Translate = ShaderRecompiler::Frontend;
		// No store at all (none of its files): no pipeline of one to miss, the translation keeps all of this GPU's
		// features, as the precompile translates.
		std::error_code error;
		const auto      exists = [&](const std::filesystem::path& path) { return std::filesystem::exists(path, error); };
		if (exists(StaticFeaturesPath()) || exists(StaticCachePath()) || exists(StaticBinariesPath()) ||
		    exists(StaticBlobsPath()))
			Translate::SetTranslatorFeatures(ReadStaticFeatures());
		if (const auto off = Translate::TranslatorDeviceFeatures() & ~Translate::TranslatorFeatureSet(); off != 0)
			PipelineCacheLog("Translation features {:#x} off: the static pipeline store was made without them (precompile "
			                 "again to use them)",
			                 off);
	}
#endif
	// KYTY_STATIC_PIPELINE_CACHE=0: without it (first-encounter comparisons).
	if (const char* value = std::getenv("KYTY_STATIC_PIPELINE_CACHE"); !create && value != nullptr &&
	    std::string_view(value) == "0")
		return;
	const auto begin = std::chrono::steady_clock::now();
	if (m_static_binaries != nullptr || m_static_blobs != nullptr) return;
	if (StaticBlobsMode(m_graphics)) {
		RecordModuleSpirvHashes();
		m_static_blobs = PipelineCacheBlobs::Open(StaticBlobsPath(), StaticBlobsSignature(m_graphics.GetPhysicalDeviceProperties()));
		if (m_static_blobs != nullptr) {
			m_graphics.pipeline_blobs = m_static_blobs.get();
			PipelineCacheLog("Static pipeline blobs: {} pipelines, {} MiB in {} ({} ms)", m_static_blobs->Pipelines(),
			                 m_static_blobs->DataBytes() >> 20u, Common::PathToString(StaticBlobsPath()),
			                 std::chrono::duration_cast<std::chrono::milliseconds>(std::chrono::steady_clock::now() - begin)
			                     .count());
			return;
		}
		// None yet: the precompile makes them (and loads no static cache: every shard process would hold one whole); the
		// emulator takes a static cache from before them.
#ifdef KYTY_STATIC_PRECOMPILE
		return;
#else
		if (create) return;
#endif
	}
	if (m_graphics.pipeline_binaries_enabled) {
		m_static_binaries = PipelineBinaries::Open(m_graphics.device, StaticBinariesPath(), StaticBinariesSignature(m_graphics));
		if (m_static_binaries != nullptr) {
			m_graphics.pipeline_binaries = m_static_binaries.get();
			PipelineCacheLog("Static pipeline binaries: {} pipelines, {} binaries, {} MiB in {} ({} ms)",
			                 m_static_binaries->Pipelines(), m_static_binaries->Binaries(),
			                 m_static_binaries->DataBytes() >> 20u, Common::PathToString(StaticBinariesPath()),
			                 std::chrono::duration_cast<std::chrono::milliseconds>(std::chrono::steady_clock::now() - begin)
			                     .count());
			return;
		}
		// None yet (or another GPU's or driver's): a static pipeline cache still serves, and in the
		// precompile it is what the binaries are taken from without compiling.
		create = false;
	}
	const auto path    = StaticCachePath();
	const auto payload = ReadPipelineCacheFile(path, StaticCacheSignature(m_graphics.GetPhysicalDeviceProperties()));
	if (payload.empty() && !create) return;
	vk::PipelineCacheCreateInfo info {};
	info.initialDataSize = payload.size();
	info.pInitialData    = payload.empty() ? nullptr : payload.data();
	if (m_graphics.device.createPipelineCache(&info, nullptr, &m_static_cache) != vk::Result::eSuccess) {
		info.initialDataSize = 0;
		info.pInitialData    = nullptr;
		if (m_graphics.device.createPipelineCache(&info, nullptr, &m_static_cache) != vk::Result::eSuccess) {
			m_static_cache = nullptr;
			return;
		}
	}
	m_graphics.static_pipeline_cache = m_static_cache;
	PipelineCacheLog("Static pipeline cache: {} bytes from {} in {} ms{}", payload.size(), Common::PathToString(path),
	                 std::chrono::duration_cast<std::chrono::milliseconds>(std::chrono::steady_clock::now() - begin).count(),
	                 m_graphics.pipeline_cache_control_enabled ? "" : " (unused: no pipeline cache control)");
}

void PipelineCache::InitializeDriverCache() {
	const auto title_id = PipelineCacheTitleId();
	if (title_id.empty()) {
		return;
	}
	if (KYTY_BUILD != KYTY_BUILD_RELEASE) {
		PipelineCacheLog("Vulkan pipeline cache: disabled (non-Release build)");
		return;
	}
#ifdef KYTY_STATIC_PRECOMPILE
	// None in the precompile program: its shards compile into caches of their own. With the releases' key built in
	// (83bc14df) it loaded the game's, whose data holds the compression dictionary NVIDIA's driver trained in play: every
	// shard then compressed its pipelines with that from the first one on, kept none and split without end (issue #107).
	PipelineCacheLog("Vulkan pipeline cache: none in the precompile program");
	return;
#endif
	const std::string_view git_hash     = KYTY_GIT_HASH;
	const std::string_view git_revision = KYTY_GIT_REVISION;
	// The key of the driver pipeline cache (_PipelineCache/local/<key>), one for every build: the driver finds a
	// pipeline by its whole input (SPIR-V and state), so a new build reuses the pipelines of the shaders it left
	// alone. Keyed by the executable, every update compiled the ~3700 warmup pipelines again (2-2.5 minutes); it also
	// enables the shader warmup, which a modified source tree runs without otherwise. KYTY_DRIVER_CACHE_KEY: another.
	const char* cache_key = std::getenv("KYTY_DRIVER_CACHE_KEY");
	if (cache_key == nullptr) cache_key = "1f3c29b70e536c8f5a5e812e793b33ac2eb6858b4810ed98ca2a51b9fa5eed97";
	if (*cache_key != '\0') {
		if (!IsBinaryDriverCacheKey(cache_key)) {
			PipelineCacheLog("Vulkan pipeline cache: disabled (invalid executable fingerprint)");
			return;
		}
		m_driver_cache_key = cache_key;
	}
	if (git_hash == "unknown" || git_revision == "unknown") {
		PipelineCacheLog("Vulkan pipeline cache: disabled (unknown git revision)");
		return;
	}
	if (git_hash.ends_with("-dirty") && m_driver_cache_key.empty()) {
		PipelineCacheLog("Vulkan pipeline cache: disabled (dirty build)");
		return;
	}

	m_driver_cache_path     = std::filesystem::path("_PipelineCache") / (title_id + ".bin");
	if (!m_driver_cache_key.empty()) {
		m_driver_cache_path = std::filesystem::path("_PipelineCache") / "local" /
		                      m_driver_cache_key / (title_id + ".bin");
	}
	// The launcher keeps one cache across emulator builds: pipelines of changed shaders pile up in it, so past
	// 2 GiB (one build's warmup is ~130 MB) it starts over. The driver copies a loaded cache whole into the process's
	// memory (a 0.94 GB and a 0.6 GB one: 1.5 GB of RAM at 1-1): 512 MiB each below 24 GB of RAM (ordinary play
	// passes 1/64 of 16 GB: 256 MiB, 265 MiB after 30 minutes of 1-1, issue #14; a 16 GB PC is short of RAM as it is),
	// 1/16 of the RAM from 24 GB (a 1.2 GB cache on a 32 GB PC started over at every launch, issue #9): a cache that
	// starts over compiles its pipelines in play again.
	// With the static store (binaries or blobs: the precompile's recorded pipelines, their table and native variants
	// included) a driver cache only holds what the store lacks: ~4 MB a session at 1-1, the table cache nothing. Caches
	// past StoreLimit are pipelines piled up over earlier builds and stores (0.86 + 0.43 GB on a desktop, each copied
	// whole by the driver into the process: 1.5 GB of its pools) and start over once; what they held comes from the store,
	// or compiles once more (1-1: ~170 native XPR variants on the async workers, their draws on the normal path meanwhile;
	// the render thread made the same pipelines in the same time). Such small caches are also saved at least every
	// SmallSaveSeconds while compiles go on: a session that never settles 20 s and does not exit cleanly kept none of them.
	const uint64_t ram       = LocalPlatform::EmulatorMemory();
	const bool     store     = m_static_binaries != nullptr || m_static_blobs != nullptr;
	const auto     ram_limit = [ram, store](uint64_t limit) {
		constexpr uint64_t StoreLimit = uint64_t {256} << 20u;
		if (ram != 0) limit = std::min(limit, ram >= (uint64_t {20} << 30u) ? ram / 16u : uint64_t {512} << 20u);
		return store ? std::min(limit, StoreLimit) : limit;
	};
	// (mem-22, KYTY_CACHE_DRIVER_MB; memoria-ahorro.h) En un PC de menos de 20 GiB con el almacen estatico, una cache pasada de
	// 64 MiB empieza de cero, una vez: el limite se dobla cada vez que pasa (nombre.tope), hasta el de antes. En el log
	// 20261222-001148-755 las dos sumaban 377 MiB en la RAM del driver y solo 179 de 9802 pipelines no salieron del almacen.
	const auto cache_limit = [&](const std::filesystem::path& file) {
		const uint64_t before = ram_limit(uint64_t {2} << 30u);
		const uint64_t base   = MemoriaAhorro::CacheDriver();
		if (MemoriaAhorro::LimiteCache(before, ram, store, base, 0) == before) return before;
		auto note = file;
		note += ".tope";
		uint32_t times = 0;
		if (FILE* in = std::fopen(Common::PathToString(note).c_str(), "rb"); in != nullptr) {
			if (std::fscanf(in, "%u", &times) != 1 || times > 8) times = 0;
			std::fclose(in);
		}
		const uint64_t  limit = MemoriaAhorro::LimiteCache(before, ram, store, base, times);
		std::error_code error;
		const uint64_t  size = std::filesystem::file_size(file, error);
		if (!error && size > limit) {
			bool noted = false;
			if (FILE* out = std::fopen(Common::PathToString(note).c_str(), "wb"); out != nullptr) {
				noted = std::fprintf(out, "%u\n", times + 1) > 0;
				noted = std::fclose(out) == 0 && noted;
			}
			PipelineCacheLog("[mem-22] cache de pipelines del driver {}: {} MiB, mas de {}: empieza de cero (vez {}; lo que no este en el "
			                 "almacen se compila una vez; KYTY_CACHE_DRIVER_MB=0: como antes)",
			                 Common::PathToString(file), size >> 20u, limit >> 20u, times + 1);
			// (Sin poder apuntarlo empezaria de cero en cada sesion: el limite de antes.)
			if (!noted) return before;
		}
		return limit;
	};
	m_driver_cache = LoadDriverCache(m_driver_cache_path, cache_limit(m_driver_cache_path), m_driver_cache_saved_size);
	if (m_driver_cache == nullptr) return;
#ifndef KYTY_STATIC_PRECOMPILE
	// Pipelines compiled in play as their binaries beside it, for the sessions after (PlayedPipelines): AMD's Windows
	// driver gives none of them from this cache or its own once that is full (issue #78). KYTY_PLAYED_PIPELINES=0: none.
	if (const char* value = std::getenv("KYTY_PLAYED_PIPELINES");
	    m_graphics.pipeline_binaries_enabled && m_graphics.pipeline_cache_control_enabled &&
	    !(value != nullptr && std::string_view(value) == "0")) {
		auto base = m_driver_cache_path;
		base.replace_extension(".played.binaries");
		m_played                    = PlayedPipelines::Open(m_graphics.device, base, StaticBinariesSignature(m_graphics));
		m_graphics.played_pipelines = m_played.get();
	}
#endif
	// Table mode pipelines (src/local/table-xpr.inc) in a cache of their own: the static precompile holds none of
	// them (each compiles in ~0.1-4 s), they are saved once their compiles settle (not only at a clean exit), and
	// they do not push the main cache past its limit.
	m_table_cache_path = m_driver_cache_path;
	m_table_cache_path.replace_extension(".table.bin");
	m_table_cache = LoadDriverCache(m_table_cache_path, cache_limit(m_table_cache_path), m_table_cache_saved_size);
	// (ram-emulador: lo que el driver copio entero a su memoria al cargarlas, las dos caches.)
	RamEmulador::Pon(RamEmulador::CacheDriver, m_driver_cache_saved_size + m_table_cache_saved_size);
	if (m_table_cache == nullptr) return;
	m_table_cache_saver = std::jthread([this, store_sized = store](std::stop_token stop) {
		LocalPlatform::SetThreadName("Kyty.TableCache");
		LocalPlatform::MakeBackgroundThread(std::getenv("KYTY_RENDER_CPUS"));
		constexpr int64_t           SmallSaveSeconds = 60;
		std::mutex                  mutex;
		std::condition_variable_any wake;
		uint64_t                    saved      = m_table_pipelines_done.load();
		uint64_t                    main_saved = m_main_pipelines_done.load();
		auto                        table_at   = std::chrono::steady_clock::now();
		auto                        main_at    = table_at;
		auto                        played_at  = table_at;
		const auto settled = [&](const std::atomic<int64_t>& last_done, std::chrono::steady_clock::time_point saved_at) {
			const auto now  = std::chrono::steady_clock::now();
			const auto last = std::chrono::steady_clock::time_point(
			    std::chrono::steady_clock::duration(last_done.load(std::memory_order_acquire)));
			return now - last >= std::chrono::seconds(20) ||
			       (store_sized && now - saved_at >= std::chrono::seconds(SmallSaveSeconds));
		};
		while (!stop.stop_requested()) {
			{
				std::unique_lock lock(mutex);
				wake.wait_for(lock, stop, std::chrono::seconds(5), [] { return false; });
			}
			// Each cache once no pipeline has compiled into it for 20 s (a burst of new pairs or pipelines settled).
			if (stop.stop_requested()) break;
			if (const auto done = m_table_pipelines_done.load(std::memory_order_acquire);
			    done != saved && m_table_pipeline_jobs.load(std::memory_order_acquire) == 0 &&
			    settled(m_table_pipeline_last_done, table_at)) {
				std::lock_guard save(m_table_cache_mutex);
				if (SaveDriverCache(m_table_cache, m_table_cache_path, m_table_cache_saved_size)) saved = done;
				table_at = std::chrono::steady_clock::now();
			}
			if (const auto done = m_main_pipelines_done.load(std::memory_order_acquire);
			    done != main_saved && settled(m_main_pipeline_last_done, main_at)) {
				std::lock_guard save(m_main_cache_mutex);
				if (SaveDriverCache(m_driver_cache, m_driver_cache_path, m_driver_cache_saved_size)) main_saved = done;
				main_at = std::chrono::steady_clock::now();
			}
			// The pipelines kept of this session's compiles (none: nothing written), as both caches settle.
			if (m_played != nullptr && settled(m_main_pipeline_last_done, played_at) &&
			    settled(m_table_pipeline_last_done, played_at)) {
				(void)m_played->Save();
				m_played->ReportChanged();
				played_at = std::chrono::steady_clock::now();
			}
		}
	});
}

// A driver pipeline cache file: the signature (GPU, driver and cache key), the payload's XXH3, the payload; one
// past `limit` bytes starts over. Null: the cache is disabled.
vk::PipelineCache PipelineCache::LoadDriverCache(const std::filesystem::path& file_path, uint64_t limit,
                                                 size_t& loaded_size) {
	const auto path         = Common::PathToString(file_path);
	const bool cache_exists = Common::File::IsFileExisting(file_path);
	if (cache_exists) {
		PipelineCacheLog("Vulkan pipeline cache: loading {}", path);
	} else {
		PipelineCacheLog("Vulkan pipeline cache: initializing {}", path);
	}
	std::vector<uint8_t> initial_data;
	if (cache_exists) {
		Common::File file(file_path, Common::File::Mode::Read);
		const auto   file_size = file.IsInvalid() ? 0 : file.Size();
		const auto   signature = DriverCacheSignature(m_graphics.GetPhysicalDeviceProperties(), m_driver_cache_key);
		if (file_size > limit) {
			file.Close();
			PipelineCacheLog("Vulkan pipeline cache: starting {} over ({} bytes, limit {})", path, file_size, limit);
		} else if (file_size >= signature.size() + sizeof(uint64_t) &&
		           file_size <= std::numeric_limits<uint32_t>::max()) {
			std::string cached_signature(signature.size(), '\0');
			uint64_t    payload_hash = 0;
			initial_data.resize(file_size - signature.size() - sizeof(payload_hash));
			uint32_t signature_read = 0;
			uint32_t hash_read      = 0;
			uint32_t payload_read   = 0;
			file.Read(cached_signature.data(), static_cast<uint32_t>(cached_signature.size()),
			          &signature_read);
			file.Read(&payload_hash, sizeof(payload_hash), &hash_read);
			file.Read(initial_data.data(), static_cast<uint32_t>(initial_data.size()),
			          &payload_read);
			file.Close();
			if (signature_read != cached_signature.size() || hash_read != sizeof(payload_hash) ||
			    payload_read != initial_data.size() || cached_signature != signature ||
			    XXH3_64bits(initial_data.data(), initial_data.size()) != payload_hash) {
				initial_data.clear();
				PipelineCacheLog(
				    "Vulkan pipeline cache: invalidating {} (driver, emulator, or data mismatch)",
				    path);
			}
		} else {
			file.Close();
			PipelineCacheLog("Vulkan pipeline cache: invalidating {} (invalid file size)", path);
		}
	}

	vk::PipelineCache           cache = nullptr;
	vk::PipelineCacheCreateInfo create {};
	create.initialDataSize = initial_data.size();
	create.pInitialData    = initial_data.empty() ? nullptr : initial_data.data();
	auto result = m_graphics.device.createPipelineCache(&create, nullptr, &cache);
	if (result != vk::Result::eSuccess && !initial_data.empty()) {
		PipelineCacheLog("Vulkan pipeline cache: driver rejected {} ({}); starting empty", path,
		                 vk::to_string(result));
		initial_data.clear();
		create.initialDataSize = 0;
		create.pInitialData    = nullptr;
		result = m_graphics.device.createPipelineCache(&create, nullptr, &cache);
	}
	if (result != vk::Result::eSuccess) {
		PipelineCacheLog("Vulkan pipeline cache: disabled ({})", vk::to_string(result));
		return nullptr;
	}
	loaded_size = initial_data.size();
	if (!initial_data.empty()) {
		PipelineCacheLog("Vulkan pipeline cache: loaded {} bytes from {}", initial_data.size(),
		                 path);
	} else {
		PipelineCacheLog("Vulkan pipeline cache: initialized empty");
	}
	return cache;
}

// Written to a temporary file renamed to `file_path`, unless nothing compiled since it was loaded or saved
// (`saved_size`). The cache stays in use: a save right after the warmup destroyed it, so nothing compiled later
// in that session (native XPR variants, first uses, optimized builds) was cached or saved at the exit.
bool PipelineCache::SaveDriverCache(vk::PipelineCache cache, const std::filesystem::path& file_path,
                                    size_t& saved_size) {
	size_t               size = 0;
	vk::Result           result;
	std::vector<uint8_t> payload;
	for (uint32_t attempt = 0; attempt < 3; attempt++) {
		size   = 0;
		result = m_graphics.device.getPipelineCacheData(cache, &size, nullptr);
		if (result != vk::Result::eSuccess || size == 0 ||
		    size > std::numeric_limits<uint32_t>::max()) {
			break;
		}
		if (size == saved_size) return true;
		payload.resize(size);
		result = m_graphics.device.getPipelineCacheData(cache, &size, payload.data());
		if (result != vk::Result::eIncomplete) {
			break;
		}
	}
	if (result != vk::Result::eSuccess || size == 0 ||
	    size > std::numeric_limits<uint32_t>::max()) {
		PipelineCacheLog("Vulkan pipeline cache: save failed ({}, {} bytes)",
		                 vk::to_string(result), size);
		return false;
	}
	payload.resize(size);
	auto       prefix       = DriverCacheSignature(m_graphics.GetPhysicalDeviceProperties(), m_driver_cache_key);
	const auto payload_hash = XXH3_64bits(payload.data(), payload.size());
	prefix.append(reinterpret_cast<const char*>(&payload_hash), sizeof(payload_hash));
	if (!Common::File::CreateDirectories(file_path.parent_path())) {
		PipelineCacheLog("Vulkan pipeline cache: failed to create cache directory");
		return false;
	}
	auto temp_path = file_path;
	temp_path += ".tmp";
	Common::File file;
	uint32_t     prefix_written  = 0;
	uint32_t     payload_written = 0;
	if (file.Create(temp_path)) {
		file.Write(prefix.data(), static_cast<uint32_t>(prefix.size()), &prefix_written);
		file.Write(payload.data(), static_cast<uint32_t>(payload.size()), &payload_written);
	}
	const bool flushed = !file.IsInvalid() && file.Flush();
	file.Close();
	if (prefix_written != prefix.size() || payload_written != payload.size() || !flushed ||
	    !Common::File::RenameFile(temp_path, file_path)) {
		PipelineCacheLog("Vulkan pipeline cache: failed to write {}", Common::PathToString(file_path));
		return false;
	}
	PipelineCacheLog("Vulkan pipeline cache: saved {} bytes to {}", payload.size(), Common::PathToString(file_path));
	saved_size = payload.size();
	return true;
}

bool PipelineCache::Save() {
	Common::LockGuard lock(m_mutex);
	if (m_scene_warmup && !SceneTags::Save()) PipelineCacheLog("Scene warmup: saving the scene tags failed");
	if (m_ruta && !SceneRuta::Save()) PipelineCacheLog("[ruta] no se pudo guardar el archivo de la ruta"); // (KYTY_RUTA)
	const bool inputs_saved = m_program_cache->warmup.Save();
	if (!inputs_saved) PipelineCacheLog("Shader warmup: cache save failed");
	else if (m_program_cache->warmup.Enabled()) PipelineCacheLog("Shader warmup: saved {} inputs and {} pipelines",
	    m_program_cache->warmup.records.size(), m_program_cache->warmup.pipelines.size());
	bool saved = inputs_saved;
	if (m_driver_cache != nullptr) {
		std::lock_guard main(m_main_cache_mutex);
		saved &= SaveDriverCache(m_driver_cache, m_driver_cache_path, m_driver_cache_saved_size);
	}
	if (m_table_cache != nullptr) {
		std::lock_guard table(m_table_cache_mutex);
		saved &= SaveDriverCache(m_table_cache, m_table_cache_path, m_table_cache_saved_size);
	}
	if (m_played != nullptr) saved &= m_played->Save();
	return saved;
}

namespace {
template <typename Cache>
auto FindProgramSource(Cache& cache, const ShaderRecompiler::IR::CompiledShaderInfo& program) {
	auto found = cache.by_program.find(&program);
	if (found == cache.by_program.end()) {
		// Sources are node-stable and permutations live in deques, so a pair stays valid until the source is
		// erased (warm-code mismatch, first use). One pass indexes every permutation: a pass per program
		// (8900 permutations, 0.1-4 ms) ran for each program a record store met first, hundreds in one frame
		// when an area's draws were first stored (a 1.9 s frame at Boletaria 1-1).
		for (auto& [key, source]: cache.programs)
			for (const auto& permutation: source.permutations)
				cache.by_program.try_emplace(&permutation.program, std::pair {&source, &permutation});
		found = cache.by_program.find(&program);
	}
	return found;
}
} // namespace

bool PipelineCache::TraceStage(const ShaderRecompiler::IR::CompiledShaderInfo& program,
                               std::span<const uint32_t> user_data, uint64_t shader_base,
                               ShaderRecompiler::IR::SrtReadTrace& trace) {
	Common::LockGuard lock(m_mutex);
	auto&             cache = *m_program_cache;
	const auto        found = FindProgramSource(cache, program);
	if (found == cache.by_program.end()) return false;
	const ShaderRecompiler::IR::SrtRuntime runtime {
	    .user_data                  = user_data,
	    .shader_base                = shader_base,
	    .read_memory                = ReadMappedRawGuestMemory,
	    .read_specialization_memory = ReadShaderGuestMemory,
	    .sync_memory                = SyncShaderGuestMemory,
	    .try_read_memory_span       = ReadMappedMemorySpan,
	};
	cache.EnsurePlan(*found->second.first);
	return ShaderRecompiler::IR::TraceLinearSrtReads(found->second.first->resource_plan, runtime, trace);
}

ShaderRecompiler::IR::SrtUserDataUse PipelineCache::UserDataUse(const ShaderRecompiler::IR::CompiledShaderInfo& program) {
	Common::LockGuard lock(m_mutex);
	auto&             cache = *m_program_cache;
	const auto        found = FindProgramSource(cache, program);
	if (found == cache.by_program.end()) return {};
	cache.EnsurePlan(*found->second.first);
	return ShaderRecompiler::IR::UserDataUse(found->second.first->resource_plan);
}

bool PipelineCache::RematerializeStage(const ShaderRecompiler::IR::CompiledShaderInfo& program,
                                       std::span<const uint32_t> user_data, uint64_t shader_base,
                                       ShaderRecompiler::IR::ResourceSnapshot& resources) {
	Common::LockGuard lock(m_mutex);
	auto&             cache = *m_program_cache;
	const auto        found = FindProgramSource(cache, program);
	if (found == cache.by_program.end()) return false;
	auto& [source, permutation] = found->second;
	cache.EnsurePlan(*source);
	const ShaderRecompiler::IR::SrtRuntime input_runtime {
	    .user_data                  = user_data,
	    .shader_base                = shader_base,
	    .read_memory                = ReadMappedRawGuestMemory,
	    .read_specialization_memory = ReadShaderGuestMemory,
	    .sync_memory                = SyncShaderGuestMemory,
	    .try_read_memory_span       = ReadMappedMemorySpan,
	};
	ShaderReadObserver::Runtime observed_runtime(input_runtime);
	ShaderRecompiler::IR::ResourceSpecialization        specialization;
	const ShaderRecompiler::IR::ResourceSpecialization* borrowed = nullptr;
	ShaderRecompiler::IR::MaterializeReport             report;
	if (!ShaderRecompiler::IR::MaterializeResources(source->resource_plan, observed_runtime.Get(),
	                                                resources, specialization, &report,
	                                                &source->specialization_guard, &borrowed)) {
		return false;
	}
	return (borrowed != nullptr ? *borrowed : specialization) == permutation->specialization;
}

PipelineCache::GraphicsPrograms PipelineCache::GetGraphicsPrograms(
    const HW::VertexShaderInfo& vertex_regs, const HW::PixelShaderInfo& pixel_regs,
    const HW::ShaderRegisters& sh, const HW::Context& context, const HW::UserConfig& user_config,
    std::span<const Prospero::ColorComponentMapping, 8> target_export_mapping, bool pixel_active,
    ShaderVertexInputInfo& vertex_info, ShaderPixelInputInfo& pixel_info, bool table_mode,
    std::array<uint32_t, 2> table_portable) {
	LiveCensus::Scope census(LiveCensus::GraphicsPrograms, 0);
	m_program_cache->ClearTable();
	// (spec_pair_push_fit_draws_n's mark: cleared first, so no way out (PrepareUnread, an adopt-only miss) leaves the last
	// lookup's.)
	if (table_mode) t_push_fit_taken = false;
	// Reused per thread: every normal-path draw prepares both (their user data were new vectors).
	thread_local ShaderParams vertex_params, pixel_params;
	std::optional<ShaderHashNoFaultScope> no_fault; // (PrepareNoFault)
	if (PrepareNoFault()) no_fault.emplace(true), t_shader_read_failed = false;
	PrepareProgramInto(vertex_regs, context, user_config, vertex_info, vertex_params);
	const bool mesh_active   = vertex_info.mesh.threads_num[0] != 0;
	if (mesh_active) {
		EXIT_NOT_IMPLEMENTED(!m_graphics.mesh_shader_enabled);
		auto& mesh              = vertex_info.mesh;
		mesh.host_subgroup_size = m_graphics.subgroup_size;
		const auto& limits      = m_graphics.mesh_shader_properties;
		const auto  logical_threads =
		    mesh.threads_num[0] * mesh.threads_num[1] * mesh.threads_num[2];
		const auto host_threads = ((logical_threads + mesh.wave_size - 1u) / mesh.wave_size) *
		                          std::min(mesh.host_subgroup_size, mesh.wave_size);
		if (host_threads > limits.maxMeshWorkGroupInvocations ||
		    host_threads > limits.maxMeshWorkGroupSize[0] ||
		    mesh.max_vertices > limits.maxMeshOutputVertices ||
		    mesh.max_primitives > limits.maxMeshOutputPrimitives ||
		    mesh.lds_size_dwords * sizeof(uint32_t) > limits.maxMeshSharedMemorySize) {
			EXIT("mesh shader exceeds host limits: threads=%u vertices=%u primitives=%u LDS=%u\n",
			     host_threads, mesh.max_vertices, mesh.max_primitives, mesh.lds_size_dwords);
		}
	}
	if (pixel_active) {
		PrepareProgramInto(pixel_regs, sh, target_export_mapping, pixel_info, pixel_params);
	}
	if (no_fault) {
		no_fault.reset();
		if (t_shader_read_failed) return PrepareUnread(), GraphicsPrograms {};
	}
	if (context.GetClipControl().clip_disable) {
		const auto& viewport = context.GetScreenViewport().viewports[0];
		const auto& limits   = m_graphics.GetPhysicalDeviceProperties().limits;
		auto&       clip     = vertex_info.clip_space;
		clip.scale[0]        = viewport.xscale;
		clip.scale[1]        = viewport.yscale;
		clip.offset[0]       = viewport.xoffset;
		clip.offset[1]       = viewport.yoffset;
		clip.half_extent[0] =
		    static_cast<float>(std::min(limits.maxViewportDimensions[0], 16384u)) * 0.5f;
		clip.half_extent[1] =
		    static_cast<float>(std::min(limits.maxViewportDimensions[1], 16384u)) * 0.5f;
		clip.enabled = true;
	}
	if (CopiesCodeFirst()) { // (the code before the lock: CopyShaderCode)
		thread_local std::vector<uint32_t> vertex_code, vertex_back_code, pixel_code, pixel_back_code;
		CopyShaderCode(vertex_params, vertex_code, vertex_back_code);
		if (pixel_active) CopyShaderCode(pixel_params, pixel_code, pixel_back_code);
	}
	Common::LockGuard lock(m_mutex);
	const ProgramCache::SplitOffer split(m_mutex); // (KYTY_SPEC_PIPECACHE_SPLIT)
	uint32_t          push_data_cursor =
	    mesh_active ? ShaderRecompiler::IR::PushData::MeshDrawDwordCount : 0;
	GraphicsPrograms  result;
	if (pixel_active) {
		pixel_info.lod_stats_subgroup = m_graphics.fragment_subgroup_reduction;
		result.pixel = m_program_cache->Get(pixel_params, pixel_info, push_data_cursor, table_mode, table_portable[1]);
		// (A worker's adopt-only lookup: a pixel program not found or adopted left the cursor where it was: the vertex program
		// is not looked up at a cursor the draw does not have (it would be adopted for it). The caller refuses the draw.)
		if (!result.pixel && g_find_only_users.load(std::memory_order_relaxed) != 0 && t_find_only && t_adopt_only) return result;
	}
	// KYTY_SPEC_PAIR_PUSH_FIT (PairPushFitOn): a table vertex program refused at this cursor because its shader data do not
	// fit after the pixel program's: the pixel program's reduced form looked up (made by a table job as any table program;
	// pending: the caller waits as for any), and, its data ending earlier, the vertex program at the cursor after it. Both
	// found: the pair's programs; else the plain result, as with the switch off (the pixel stage's program put back). The
	// same inputs give the same programs on every call (TableStore's, a worker's, a set's), as each lookup does.
	const bool push_fit = table_mode && pixel_active && result.pixel && PairPushFitOn();
	if (push_fit) ProgramCache::t_push_overflow = false;
	result.vertex = m_program_cache->Get(vertex_params, vertex_info, push_data_cursor, table_mode, table_portable[0]);
	if (push_fit && !result.vertex && ProgramCache::t_push_overflow) [[unlikely]] {
		ProgramCache::t_push_overflow = false;
		const auto* const plain_pixel = pixel_info.stage.program;
		const uint32_t    refused_at  = push_data_cursor; // (where the plain pixel program's data end)
		uint32_t          cursor      = mesh_active ? ShaderRecompiler::IR::PushData::MeshDrawDwordCount : 0;
		const auto reduced = m_program_cache->Get(pixel_params, pixel_info, cursor, true, table_portable[1], true);
		if (!reduced) {
			pixel_info.stage.program = plain_pixel;
			LiveCounters::Add(m_program_cache->Pending() ? LiveCounters::SpecPairPushFitPending
			                                             : LiveCounters::SpecPairPushFitPsRefused);
		} else if (cursor >= refused_at) {
			pixel_info.stage.program = plain_pixel;
			LiveCounters::Add(LiveCounters::SpecPairPushFitNoGain);
		} else if (auto vertex = m_program_cache->Get(vertex_params, vertex_info, cursor, true, table_portable[0]); vertex) {
			result.pixel  = reduced;
			result.vertex = vertex;
			LiveCounters::Add(LiveCounters::SpecPairPushFitTaken);
			t_push_fit_taken = true;
		} else {
			pixel_info.stage.program = plain_pixel;
			LiveCounters::Add(m_program_cache->Pending() ? LiveCounters::SpecPairPushFitPending
			                                             : LiveCounters::SpecPairPushFitVsRefused);
		}
	}
	return result;
}

bool PipelineCache::TakeMaterializationFailure() {
	return std::exchange(g_materialization_failed, false);
}

uint32_t PipelineCache::TableFormatOnlyBuffers(const void* want, const void* got) const {
	if (want == nullptr || got == nullptr) return UINT32_MAX;
	// Under the lock: ProgramCache::Get inserts and erases programs under it, and a warmup beside the game
	// (TranslateWarmup) inserts them from its own thread. The callers (TableResolveSet, TableStore) look the
	// programs up with GetGraphicsPrograms first, which has released it by then (Common::Mutex is recursive anyway).
	Common::LockGuard lock(m_mutex);
	// KYTY_TABLE_FORMAT_INDEX (live table_format_index; -1, the default: on under KYTY_SPECULATE=4): the two programs'
	// sources and permutations from the program index (by_program: a table job's permutation enters it when stored) instead
	// of a pass over every permutation of every program (~0.8 ms under the cache's lock, on the GPU thread); a program the
	// index lacks takes the pass.
	const bool                       use = TableFormatIndexOn();
	const void*                      kw = nullptr;
	const void*                      kg = nullptr;
	const ProgramCache::Permutation* mw = nullptr;
	const ProgramCache::Permutation* mg = nullptr;
	bool                             indexed = false;
	if (use) {
		const auto& index = m_program_cache->by_program;
		const auto  fw    = index.find(static_cast<const ShaderRecompiler::IR::CompiledShaderInfo*>(want));
		const auto  fg    = index.find(static_cast<const ShaderRecompiler::IR::CompiledShaderInfo*>(got));
		if (fw != index.end() && fg != index.end()) {
			mw = fw->second.second, kw = fw->second.first;
			mg = fg->second.second, kg = fg->second.first;
			indexed = true;
		}
	}
	if (!indexed) {
		for (const auto& [key, entry]: m_program_cache->programs)
			for (const auto& p: entry.permutations) {
				if (&p.program == want) mw = &p, kw = &entry;
				if (&p.program == got) mg = &p, kg = &entry;
			}
	}
	if (mw == nullptr || mg == nullptr || kw != kg || !mw->table_mode || !mg->table_mode ||
	    mw->table_reduced != mg->table_reduced || // (KYTY_SPEC_PAIR_PUSH_FIT: a reduced form and a plain one: other layouts)
	    mw->program.bindings.push_data_start_dword != mg->program.bindings.push_data_start_dword)
		return UINT32_MAX;
	const auto& a = mw->specialization;
	const auto& b = mg->specialization;
	if (a.images != b.images || a.buffers.size() != b.buffers.size() || a.buffers.size() > 32) return UINT32_MAX;
	uint32_t mask = 0;
	for (size_t i = 0; i < a.buffers.size(); ++i) {
		const auto& x = a.buffers[i];
		const auto& y = b.buffers[i];
		if (x == y) continue;
		if (x.packed_stride != y.packed_stride || x.byte_base_offset != y.byte_base_offset) return UINT32_MAX;
		mask |= 1u << i;
	}
	return mask;
}

ShaderProgram PipelineCache::GetComputeProgram(const HW::ComputeShaderInfo& regs,
                                               const HW::ShaderRegisters&   sh,
                                               ShaderComputeInputInfo&      input_info,
                                               std::string* unevaluated, bool table_mode, uint32_t table_portable) {
	input_info.host_subgroup_size = m_graphics.SupportsComputeWave64() ? 64u : 32u;
	// Reused per thread: every dispatch prepares one (its user data was a new vector each time).
	thread_local ShaderParams params;
	if (PrepareNoFault()) {
		const ShaderHashNoFaultScope no_fault {true};
		t_shader_read_failed = false;
		PrepareProgramInto(regs, sh, input_info, params);
		if (t_shader_read_failed) return PrepareUnread(), ShaderProgram {};
	} else {
		PrepareProgramInto(regs, sh, input_info, params);
	}
	if (CopiesCodeFirst()) { // (the code before the lock: CopyShaderCode)
		thread_local std::vector<uint32_t> code, back_code;
		CopyShaderCode(params, code, back_code);
	}
	Common::LockGuard lock(m_mutex);
	// (KYTY_SPEC_PIPECACHE_SPLIT, as a draw's: the report a failed materialization makes, g_unevaluated and
	// g_materialization_failed, is this thread's, made after the lock is taken again.)
	const ProgramCache::SplitOffer split(m_mutex);
	m_program_cache->ClearTable();
	uint32_t          push_data_cursor = 0;
	g_unevaluated     = unevaluated;
	g_fmask_changed   = false;
	const auto program = m_program_cache->Get(params, input_info, push_data_cursor, table_mode, table_portable);
	g_unevaluated     = nullptr;
	t_fmask_changed   = program && !table_mode && g_fmask_changed && FmaskFondoOn();
	t_fmask_changed_table = table_mode && g_fmask_changed && FmaskFondoOn();
	return program;
}

bool PipelineStaticParameters::operator==(const PipelineStaticParameters& other) const noexcept {
	return std::memcmp(this, &other, sizeof(*this)) == 0;
}

std::size_t PipelineCache::NativeGraphicsPipelineKeyHash::operator()(
    const GraphicsPipelineKey& key) const {
	// These exact 166 bytes already define static-state equality. Do not hash the
	// other structures' padding: their equality compares members instead.
	return XXH3_64bits_withSeed(&key.static_params, sizeof(key.static_params),
	                           GraphicsPipelineKeyHash::Prefix(key));
}

PipelineCache::Pipeline& PipelineCache::CreateGraphicsPipeline(
    std::span<const RenderColorInfo> colors, const RenderDepthInfo& depth,
    const ShaderVertexInputInfo& vs_input_info, CommandBuffer& command,
    const ShaderPixelInputInfo* ps_input_info, vk::PrimitiveTopology topology,
    bool primitive_restart_enable, const ShaderProgram& vertex_program,
    const ShaderProgram& pixel_program, bool native_bindings) {
	return *CreateGraphicsPipelineImpl(colors, depth, vs_input_info, command, ps_input_info, topology,
	                                   primitive_restart_enable, vertex_program, pixel_program,
	                                   native_bindings, false);
}

PipelineCache::Pipeline* PipelineCache::TryCreateGraphicsPipeline(
    std::span<const RenderColorInfo> colors, const RenderDepthInfo& depth,
    const ShaderVertexInputInfo& vs_input_info, CommandBuffer& command,
    const ShaderPixelInputInfo* ps_input_info, vk::PrimitiveTopology topology,
    bool primitive_restart_enable, const ShaderProgram& vertex_program,
    const ShaderProgram& pixel_program, bool native_bindings) {
	return CreateGraphicsPipelineImpl(colors, depth, vs_input_info, command, ps_input_info, topology,
	                                  primitive_restart_enable, vertex_program, pixel_program,
	                                  native_bindings, true);
}

PipelineCache::Pipeline* PipelineCache::FindGraphicsPipeline(std::span<const RenderColorInfo> colors, const RenderDepthInfo& depth,
                                                             const ShaderVertexInputInfo& vs_input_info, CommandBuffer& command,
                                                             const ShaderPixelInputInfo* ps_input_info,
                                                             vk::PrimitiveTopology topology, bool primitive_restart_enable,
                                                             const ShaderProgram& vertex_program,
                                                             const ShaderProgram& pixel_program) {
	Common::LockGuard   lock(m_mutex);
	GraphicsPipelineKey key {};
	if (!NormalGraphicsKey(colors, depth, vs_input_info, command, ps_input_info, topology, primitive_restart_enable, vertex_program,
	                       pixel_program, key))
		return nullptr;
	const auto found = m_graphics_pipelines.find(key);
	return found != m_graphics_pipelines.end() ? found->second.get() : nullptr;
}

bool PipelineCache::NormalGraphicsKey(std::span<const RenderColorInfo> colors, const RenderDepthInfo& depth,
                                      const ShaderVertexInputInfo& vs_input_info, CommandBuffer& command,
                                      const ShaderPixelInputInfo* ps_input_info, vk::PrimitiveTopology topology,
                                      bool primitive_restart_enable, const ShaderProgram& vertex_program,
                                      const ShaderProgram& pixel_program, GraphicsPipelineKey& key) const {
	if (colors.size() > RENDER_COLOR_ATTACHMENTS_MAX || !vertex_program || vs_input_info.stage.program == nullptr) return false;
	const bool ps_active = ps_input_info != nullptr;
	if (ps_active && !pixel_program) return false;
	const auto color_count = static_cast<uint32_t>(colors.size());

	auto&                  ctx = command.GetRegisters();
	const HW::ModeControl& mc  = ctx.GetModeControl();

	// (`key`: value-initialized by the caller, `{}` as the create's: the static parameters compare and hash as bytes.)
	key.vs_shader_id            = vertex_program.id;
	key.ps_shader_id            = ps_active ? pixel_program.id : 0;
	key.native_bindings         = false;
	auto& static_params         = key.static_params;
	auto& rendering             = key.rendering;
	rendering.color_count       = color_count;
	uint32_t attachment_samples = 0;
	for (uint32_t i = 0; i < color_count; i++) {
		if (!colors[i].image_id || colors[i].desc.view_info.format == vk::Format::eUndefined) return false;
		static_params.color_mask[i] = colors[i].export_mapping.ApplyMask(
		    render_target_mask_slot(ctx.GetRenderTargetMask(), colors[i].target_slot));
		rendering.color_formats[i] = colors[i].desc.view_info.format;
		if (attachment_samples == 0) {
			attachment_samples = colors[i].desc.info.samples;
		} else if (attachment_samples != colors[i].desc.info.samples) {
			return false;
		}
	}
	const bool with_depth =
	    depth.desc.view_info.format != vk::Format::eUndefined && static_cast<bool>(depth.image_id);
	if (with_depth) {
		const auto aspects       = ImageViewOps::DepthAspectMask(depth.desc.view_info.format);
		rendering.depth_format   = aspects & vk::ImageAspectFlagBits::eDepth
		                               ? depth.desc.view_info.format
		                               : vk::Format::eUndefined;
		rendering.stencil_format = aspects & vk::ImageAspectFlagBits::eStencil
		                               ? depth.desc.view_info.format
		                               : vk::Format::eUndefined;
		if (attachment_samples == 0) {
			attachment_samples = depth.desc.info.samples;
		} else if (attachment_samples != depth.desc.info.samples) {
			return false;
		}
	}
	if (color_count == 0 && !with_depth) {
		attachment_samples = render_sample_count(ctx.GetAaConfig().msaa_num_samples);
		if (!static_cast<bool>(
		        m_graphics.GetPhysicalDeviceProperties().limits.framebufferNoAttachmentsSampleCounts &
		        vulkan_sample_count(attachment_samples)))
			return false;
	}
	if (attachment_samples == 0 || vulkan_sample_count(attachment_samples) == vk::SampleCountFlagBits {}) return false;

	const auto& clip_control               = ctx.GetClipControl();
	static_params.negative_one_to_one      = !clip_control.dx_clip_space;
	static_params.depth_clip_enable        = clip_control.IsZClipEnabled();
	static_params.topology                 = topology;
	static_params.primitive_restart_enable = primitive_restart_enable;
	static_params.samples                  = attachment_samples;
	static_params.sample_shading_enable =
	    ps_active && attachment_samples > 1 && ps_input_info->ps_sample_shading;
	if (static_params.sample_shading_enable && !m_graphics.sample_rate_shading_enabled) return false;
	static_params.depth_bounds_test_enable = depth.depth_bounds_test_enable;
	static_params.depth_min_bounds         = depth.depth_min_bounds;
	static_params.depth_max_bounds         = depth.depth_max_bounds;
	static_params.stencil_test_enable      = depth.stencil_test_enable;
	static_params.stencil_front            = depth.stencil_static_front;
	static_params.stencil_back             = depth.stencil_static_back;
	const bool rect_list     = topology == vk::PrimitiveTopology::ePatchList;
	static_params.cull_back  = !rect_list && mc.cull_back;
	static_params.cull_front = !rect_list && mc.cull_front;
	static_params.face       = mc.face;
	static_params.provoking_vtx_last = mc.provoking_vtx_last;
	static_params.polygon_mode =
	    ResolvePolygonMode(mc, static_params.cull_front, static_params.cull_back);

	for (uint32_t i = 0; i < color_count; i++) {
		const auto& rt                        = ctx.GetRenderTarget(colors[i].target_slot);
		const auto& bc                        = ctx.GetBlendControl(colors[i].target_slot);
		static_params.color_srcblend[i]       = bc.color_srcblend;
		static_params.color_comb_fcn[i]       = bc.color_comb_fcn;
		static_params.color_destblend[i]      = bc.color_destblend;
		static_params.alpha_srcblend[i]       = bc.alpha_srcblend;
		static_params.alpha_comb_fcn[i]       = bc.alpha_comb_fcn;
		static_params.alpha_destblend[i]      = bc.alpha_destblend;
		static_params.separate_alpha_blend[i] = bc.separate_alpha_blend;
		static_params.blend_enable[i]         = bc.enable;
		static_params.blend_bypass[i]         = rt.info.blend_bypass;
	}
	if (vs_input_info.stage.program->stage != ShaderType::Mesh) {
		if (vs_input_info.buffers_num < 0 || vs_input_info.buffers_num > ShaderVertexInputInfo::RES_MAX ||
		    vs_input_info.resources_num < 0 || vs_input_info.resources_num > ShaderVertexInputInfo::RES_MAX)
			return false;
		key.vertex_input.binding_count   = static_cast<uint8_t>(vs_input_info.buffers_num);
		key.vertex_input.attribute_count = static_cast<uint8_t>(vs_input_info.resources_num);
		uint32_t attributes_num          = 0;
		for (int binding = 0; binding < vs_input_info.buffers_num; binding++) {
			const auto& buffer = vs_input_info.buffers[binding];
			if (buffer.attr_num < 0 || buffer.attr_num > ShaderVertexInputBuffer::ATTR_MAX) return false;
			attributes_num += static_cast<uint32_t>(buffer.attr_num);
			if (attributes_num > static_cast<uint32_t>(vs_input_info.resources_num)) return false;
			key.vertex_input.bindings[binding] = {.stride   = buffer.stride,
			                                      .instance = buffer.fetch_index != 0};
			for (int attribute = 0; attribute < buffer.attr_num; attribute++) {
				const auto index = buffer.attr_indices[attribute];
				if (index < 0 || index >= vs_input_info.resources_num) return false;
				key.vertex_input.attributes[index] = {
				    .offset  = buffer.attr_offsets[attribute],
				    .binding = static_cast<uint8_t>(binding),
				};
			}
		}
		if (attributes_num != static_cast<uint32_t>(vs_input_info.resources_num)) return false;
	}
	return true;
}

PipelineCache::Pipeline* PipelineCache::TryCreateGraphicsPipelineWorker(
    std::span<const RenderColorInfo> colors, const RenderDepthInfo& depth,
    const ShaderVertexInputInfo& vs_input_info, CommandBuffer& command,
    const ShaderPixelInputInfo* ps_input_info, vk::PrimitiveTopology topology,
    bool primitive_restart_enable, const ShaderProgram& vertex_program,
    const ShaderProgram& pixel_program, bool native_bindings, std::shared_ptr<const std::atomic<bool>>& waiting) {
	return CreateGraphicsPipelineImpl(colors, depth, vs_input_info, command, ps_input_info, topology,
	                                  primitive_restart_enable, vertex_program, pixel_program,
	                                  native_bindings, true, &waiting);
}

// A compile TryCreateGraphicsPipeline posted, on the worker that takes it (and a table pipeline made ahead's, mode 4: the
// one body both run, over the job's own inputs).
void PipelineCache::RunPendingGraphicsPipeline(PendingGraphicsPipeline& pending, bool table) {
	auto* const job = &pending;
	// (KYTY_HITCH_LOG_MS: a pipeline no cache held, compiled while its draws took another path.)
	SlowLog::Scope slow([&](double ms) {
		const auto* pixel = job->ps_active ? job->ps_input_info.stage.program : nullptr;
		std::printf("SLOW AsyncGraphicsPipeline %.1f ms %s VS=0x%016llx PS=0x%016llx\n", ms, table ? "table" : "native",
		            static_cast<unsigned long long>(job->vs_input_info.stage.program->shader_hash),
		            static_cast<unsigned long long>(pixel != nullptr ? pixel->shader_hash : 0));
	}, SlowLog::HitchThreshold());
	CreatePipelineInternal(m_graphics, *job->pipeline, job->rendering, job->vertex_input,
	                       job->vs_input_info, job->vertex_program,
	                       job->ps_active ? &job->ps_input_info : nullptr, job->pixel_program,
	                       job->static_params, table ? TablePipelineCache() : m_driver_cache,
	                       job->native_bindings);
	CuentaPipelinePartida(LastPipelineFromStore(), false); // (shcache)
	if (KeepsRemake(m_graphics, *job->pipeline, LastPipelineFromStore())) {
		GraphicsMakeInputs inputs;
		inputs.rendering       = job->rendering;
		inputs.vertex_input    = job->vertex_input;
		inputs.static_params   = job->static_params;
		inputs.SetVertexInput(job->vs_input_info);
		inputs.ps_input_info   = job->ps_input_info;
		inputs.ps_active       = job->ps_active;
		inputs.vertex_program  = job->vertex_program;
		inputs.pixel_program   = job->pixel_program;
		inputs.native_bindings = job->native_bindings;
		inputs.table           = table;
		job->pipeline->remake  = GraphicsRemake(std::move(inputs));
	}
	if (table) TablePipelineDone();
	else MainPipelineDone();
	job->done.store(true, std::memory_order_release);
}

// (Mode 4) A table pipeline made ahead, built as the draw's own compile would be (RunPendingGraphicsPipeline); the last
// build done releases the program entries retired meanwhile.
void PipelineCache::RunAheadTablePipeline(PendingGraphicsPipeline& job) {
	RunPendingGraphicsPipeline(job, true);
	Common::LockGuard lock(m_mutex);
	if (--m_program_cache->ahead_pipeline_builds == 0 && !m_program_cache->warming) m_program_cache->ReleaseRetired();
}

// (Mode 4, at each scene's warmup before it posts its own batch: WarmScene) The bound on what the ahead pool holds: what
// the earlier batches made ahead that no draw took goes. Each table pipeline made ahead that no draw met (`promoted`: set by
// the draw that finds it unbuilt; one a draw finds built leaves the map at once): queued (not started), claimed so the pool
// skips it and its build's counts taken back (m_table_pipeline_jobs, ahead_pipeline_builds); built, its VkPipeline
// destroyed; building now, left, and its two programs with it; out of m_pending_graphics_pipelines. Then the programs
// (ProgramCache::DropAheadUnmet). What a draw met lives as anything a draw made: a program until its code changes (Get's
// warm-code compare), a pipeline for the session or until the pipeline eviction takes it where it keeps a remake
// (EvictIdlePipelines). A later meet of a dropped pipeline's key is TryCreateGraphicsPipeline's own compile, the same
// inputs and body. Nothing here records: the recording, the recipes and the warmup file are untouched.
void PipelineCache::DropTableAheadUnmet() {
	Common::LockGuard                                                   lock(m_mutex);
	std::unordered_set<const ShaderRecompiler::IR::CompiledShaderInfo*> building;
	for (auto it = m_pending_graphics_pipelines.begin(); it != m_pending_graphics_pipelines.end();) {
		const auto job = it->second;
		if (!job->ahead || job->promoted.load(std::memory_order_relaxed)) {
			++it;
			continue;
		}
		if (!job->claimed.exchange(true, std::memory_order_acq_rel)) {
			// (Queued, never to run: its build's counts taken back.)
			m_table_pipeline_jobs.fetch_sub(1, std::memory_order_release);
			if (--m_program_cache->ahead_pipeline_builds == 0 && !m_program_cache->warming) m_program_cache->ReleaseRetired();
		} else if (!job->done.load(std::memory_order_acquire)) {
			building.insert(job->vs_input_info.stage.program);
			if (job->ps_active) building.insert(job->ps_input_info.stage.program);
			++it;
			continue;
		} else if (job->pipeline->pipeline != nullptr) {
			DeviceFault::ForgetPipeline(static_cast<VkPipeline>(job->pipeline->pipeline));
			m_graphics.device.destroyPipeline(job->pipeline->pipeline, nullptr);
			job->pipeline->pipeline = nullptr;
		}
		it = m_pending_graphics_pipelines.erase(it);
	}
	m_program_cache->DropAheadUnmet(building);
}

// (Mode 4, ParkCompiling) The job and its key (the job held: its `done` and inputs stay readable whatever the map does).
struct PipelineCache::ParkedPipeline {
	GraphicsPipelineKey                      key;
	std::shared_ptr<PendingGraphicsPipeline> job;
};

std::shared_ptr<PipelineCache::ParkedPipeline> PipelineCache::ParkCompiling(const std::shared_ptr<const std::atomic<bool>>& waiting,
                                                                            Pipeline&                                       layouts) {
	if (waiting == nullptr) return nullptr;
	std::shared_ptr<ParkedPipeline> parked;
	{
		Common::LockGuard lock(m_mutex);
		for (const auto& [key, job]: m_pending_graphics_pipelines)
			if (&job->done == waiting.get()) {
				parked = std::make_shared<ParkedPipeline>(ParkedPipeline {key, job});
				break;
			}
	}
	if (parked == nullptr) return nullptr;
	// (The parked compile pushed again on the table workers' park lane, taken before the asked-for lane, so the commit's
	// check finds it done more often; it runs once (`claimed`: the first of its two pushes to start builds it). Only the order
	// of background compiles changes. Not for a job made ahead: a draw's meet promotes those already.)
	const auto* parked_vs = parked->job->vs_input_info.stage.program; // (a table pipeline's job: the table workers')
	if (!parked->job->ahead && parked_vs != nullptr && parked_vs->table_mode && !parked->job->done.load(std::memory_order_acquire) &&
	    !parked->job->promoted.exchange(true, std::memory_order_relaxed))
		TableWorkers().Push(
		    [this, job = parked->job] {
			    if (!job->claimed.exchange(true, std::memory_order_acq_rel)) RunPendingGraphicsPipeline(*job, true);
		    },
		    CompileWorkers::Lane::Park);
	// (The job's inputs are written before it is put in the map, under m_mutex, and never after: read here as its compile
	// reads them.)
	const auto& job = *parked->job;
	SharedGraphicsLayouts(m_graphics, layouts, job.vs_input_info, job.ps_active ? &job.ps_input_info : nullptr, job.native_bindings);
	return parked;
}

bool PipelineCache::ParkedDone(const ParkedPipeline& parked) {
	return parked.job->done.load(std::memory_order_acquire);
}

PipelineCache::Pipeline* PipelineCache::ResolveParked(const ParkedPipeline& parked) {
	if (!ParkedDone(parked)) return nullptr;
	Common::LockGuard lock(m_mutex);
	// (CreateGraphicsPipelineImpl's lookup of the key, as the GPU thread's TryCreateGraphicsPipeline makes it: the pipeline in
	// memory, else the finished job's moved in. PromoteOptimized, which that call makes first, swaps builds in place: the
	// same Pipeline either way.)
	const bool indexed = kyty_local_pipeline_index_mode.load(std::memory_order_relaxed) != 0;
	if (indexed)
		if (auto found = m_native_graphics_pipelines.find(parked.key); found != m_native_graphics_pipelines.end()) return found->second;
	if (auto iter = m_graphics_pipelines.find(parked.key); iter != m_graphics_pipelines.end()) {
		if (indexed) m_native_graphics_pipelines.emplace(iter->first, iter->second.get());
		return iter->second.get();
	}
	const auto pending = m_pending_graphics_pipelines.find(parked.key);
	if (pending == m_pending_graphics_pipelines.end() || pending->second != parked.job) return nullptr;
	auto finished = std::move(pending->second->pipeline);
	m_pending_graphics_pipelines.erase(pending);
	EXIT_NOT_IMPLEMENTED(finished->pipeline == nullptr || finished->pipeline_layout == nullptr);
	auto [iter, inserted] = m_graphics_pipelines.emplace(parked.key, std::move(finished));
	EXIT_IF(!inserted);
	if (indexed) m_native_graphics_pipelines.emplace(iter->first, iter->second.get());
	return iter->second.get();
}

PipelineCache::Pipeline* PipelineCache::CreateGraphicsPipelineImpl(
    std::span<const RenderColorInfo> colors, const RenderDepthInfo& depth,
    const ShaderVertexInputInfo& vs_input_info, CommandBuffer& command,
    const ShaderPixelInputInfo* ps_input_info, vk::PrimitiveTopology topology,
    bool primitive_restart_enable, const ShaderProgram& vertex_program,
    const ShaderProgram& pixel_program, bool native_bindings, bool async,
    std::shared_ptr<const std::atomic<bool>>* worker_waiting) {
	KYTY_PROFILER_BLOCK("PipelineCache::CreatePipeline(Gfx)", profiler::colors::DeepOrangeA200);

	EXIT_IF(colors.size() > RENDER_COLOR_ATTACHMENTS_MAX);
	EXIT_IF(!vertex_program);
	const bool ps_active = ps_input_info != nullptr;
	EXIT_IF(ps_active && !pixel_program);
	const auto color_count = static_cast<uint32_t>(colors.size());

	Common::LockGuard lock(m_mutex);
	// (A worker's call, TryCreateGraphicsPipelineWorker: left to the GPU thread, which swaps pipelines in place.)
	if (worker_waiting == nullptr) PromoteOptimized();
	auto&             ctx = command.GetRegisters();

	const HW::ModeControl& mc = ctx.GetModeControl();

	const auto vs_id = vertex_program.id;
	const auto ps_id = ps_active ? pixel_program.id : 0;

	GraphicsPipelineKey key {};
	key.vs_shader_id            = vs_id;
	key.ps_shader_id            = ps_id;
	key.native_bindings         = native_bindings;
	auto& static_params         = key.static_params;
	auto& rendering             = key.rendering;
	rendering.color_count       = color_count;
	uint32_t attachment_samples = 0;
	for (uint32_t i = 0; i < color_count; i++) {
		EXIT_IF(!colors[i].image_id || colors[i].desc.view_info.format == vk::Format::eUndefined);
		static_params.color_mask[i] = colors[i].export_mapping.ApplyMask(
		    render_target_mask_slot(ctx.GetRenderTargetMask(), colors[i].target_slot));
		rendering.color_formats[i] = colors[i].desc.view_info.format;
		if (attachment_samples == 0) {
			attachment_samples = colors[i].desc.info.samples;
		} else if (attachment_samples != colors[i].desc.info.samples) {
			EXIT("mixed color attachment sample counts are unsupported: %u and %u\n",
			     attachment_samples, colors[i].desc.info.samples);
		}
	}
	const bool with_depth =
	    depth.desc.view_info.format != vk::Format::eUndefined && static_cast<bool>(depth.image_id);
	if (with_depth) {
		const auto aspects       = ImageViewOps::DepthAspectMask(depth.desc.view_info.format);
		rendering.depth_format   = aspects & vk::ImageAspectFlagBits::eDepth
		                               ? depth.desc.view_info.format
		                               : vk::Format::eUndefined;
		rendering.stencil_format = aspects & vk::ImageAspectFlagBits::eStencil
		                               ? depth.desc.view_info.format
		                               : vk::Format::eUndefined;
		if (attachment_samples == 0) {
			attachment_samples = depth.desc.info.samples;
		} else if (attachment_samples != depth.desc.info.samples) {
			EXIT("mixed color/depth sample counts are unsupported: %u and %u\n", attachment_samples,
			     depth.desc.info.samples);
		}
	}
	if (color_count == 0 && !with_depth) {
		attachment_samples = render_sample_count(ctx.GetAaConfig().msaa_num_samples);
		EXIT_IF(!static_cast<bool>(
		    m_graphics.GetPhysicalDeviceProperties().limits.framebufferNoAttachmentsSampleCounts &
		    vulkan_sample_count(attachment_samples)));
	}
	EXIT_IF(attachment_samples == 0 ||
	        vulkan_sample_count(attachment_samples) == vk::SampleCountFlagBits {});

	if (ps_active && depth.depth_test_enable && ps_input_info->ps_execute_on_noop) {
		static std::atomic<uint32_t> log_count {0};
		if (log_count.fetch_add(1, std::memory_order_relaxed) < 16) {
			LOGF("Pipeline: temporary: accepting EXEC_ON_NOOP with depth test enabled\n");
		}
	}

	const auto& clip_control               = ctx.GetClipControl();
	static_params.negative_one_to_one      = !clip_control.dx_clip_space;
	static_params.depth_clip_enable        = clip_control.IsZClipEnabled();
	static_params.topology                 = topology;
	static_params.primitive_restart_enable = primitive_restart_enable;
	static_params.samples                  = attachment_samples;
	static_params.sample_shading_enable =
	    ps_active && attachment_samples > 1 && ps_input_info->ps_sample_shading;
	if (static_params.sample_shading_enable && !m_graphics.sample_rate_shading_enabled) {
		EXIT("Pipeline: sample-rate shading is required but unsupported by the host\n");
	}
	static_params.depth_bounds_test_enable = depth.depth_bounds_test_enable;
	static_params.depth_min_bounds         = depth.depth_min_bounds;
	static_params.depth_max_bounds         = depth.depth_max_bounds;
	static_params.stencil_test_enable      = depth.stencil_test_enable;
	static_params.stencil_front            = depth.stencil_static_front;
	static_params.stencil_back             = depth.stencil_static_back;
	const bool rect_list     = topology == vk::PrimitiveTopology::ePatchList;
	static_params.cull_back  = !rect_list && mc.cull_back;
	static_params.cull_front = !rect_list && mc.cull_front;
	static_params.face       = mc.face;
	static_params.provoking_vtx_last = mc.provoking_vtx_last;
	static_params.polygon_mode =
	    ResolvePolygonMode(mc, static_params.cull_front, static_params.cull_back);

	for (uint32_t i = 0; i < color_count; i++) {
		const auto& rt                        = ctx.GetRenderTarget(colors[i].target_slot);
		const auto& bc                        = ctx.GetBlendControl(colors[i].target_slot);
		static_params.color_srcblend[i]       = bc.color_srcblend;
		static_params.color_comb_fcn[i]       = bc.color_comb_fcn;
		static_params.color_destblend[i]      = bc.color_destblend;
		static_params.alpha_srcblend[i]       = bc.alpha_srcblend;
		static_params.alpha_comb_fcn[i]       = bc.alpha_comb_fcn;
		static_params.alpha_destblend[i]      = bc.alpha_destblend;
		static_params.separate_alpha_blend[i] = bc.separate_alpha_blend;
		static_params.blend_enable[i]         = bc.enable;
		static_params.blend_bypass[i]         = rt.info.blend_bypass;
	}
	if (vs_input_info.stage.program->stage != ShaderType::Mesh) {
		EXIT_IF(vs_input_info.buffers_num < 0 ||
		        vs_input_info.buffers_num > ShaderVertexInputInfo::RES_MAX ||
		        vs_input_info.resources_num < 0 ||
		        vs_input_info.resources_num > ShaderVertexInputInfo::RES_MAX);
		key.vertex_input.binding_count   = static_cast<uint8_t>(vs_input_info.buffers_num);
		key.vertex_input.attribute_count = static_cast<uint8_t>(vs_input_info.resources_num);
		uint32_t attributes_num          = 0;
		for (int binding = 0; binding < vs_input_info.buffers_num; binding++) {
			const auto& buffer = vs_input_info.buffers[binding];
			EXIT_IF(buffer.attr_num < 0 || buffer.attr_num > ShaderVertexInputBuffer::ATTR_MAX);
			attributes_num += static_cast<uint32_t>(buffer.attr_num);
			EXIT_IF(attributes_num > static_cast<uint32_t>(vs_input_info.resources_num));
			key.vertex_input.bindings[binding] = {.stride   = buffer.stride,
			                                      .instance = buffer.fetch_index != 0};
			for (int attribute = 0; attribute < buffer.attr_num; attribute++) {
				const auto index = buffer.attr_indices[attribute];
				EXIT_IF(index < 0 || index >= vs_input_info.resources_num);
				key.vertex_input.attributes[index] = {
				    .offset  = buffer.attr_offsets[attribute],
				    .binding = static_cast<uint8_t>(binding),
				};
			}
		}
		EXIT_IF(attributes_num != static_cast<uint32_t>(vs_input_info.resources_num));
	}

	const bool indexed = kyty_local_pipeline_index_mode.load(std::memory_order_relaxed) != 0;
	if (indexed) {
		if (auto found = m_native_graphics_pipelines.find(key);
		    found != m_native_graphics_pipelines.end()) {
			return found->second;
		}
	}
	if (auto iter = m_graphics_pipelines.find(key); iter != m_graphics_pipelines.end()) {
		if (indexed) {
			m_native_graphics_pipelines.emplace(key, iter->second.get());
		}
		return iter->second.get();
	}

	if (async) {
		if (auto pending = m_pending_graphics_pipelines.find(key);
		    pending != m_pending_graphics_pipelines.end()) {
			// (Mode 4: one made ahead still queued on the ahead pool moves to the table workers now, as the draw's own
			// compile would be, built by whichever takes it first.)
			if (const auto& ahead = pending->second; ahead->ahead && !ahead->done.load(std::memory_order_acquire) &&
			                                         !ahead->promoted.exchange(true, std::memory_order_relaxed)) [[unlikely]]
				TableWorkers().Push([this, job = ahead] {
					if (!job->claimed.exchange(true, std::memory_order_acq_rel)) RunAheadTablePipeline(*job);
				});
			if (!pending->second->done.load(std::memory_order_acquire)) {
				(worker_waiting != nullptr ? *worker_waiting : m_pipeline_waiting) =
				    std::shared_ptr<const std::atomic<bool>>(pending->second, &pending->second->done);
				return nullptr;
			}
			auto finished = std::move(pending->second->pipeline);
			m_pending_graphics_pipelines.erase(pending);
			EXIT_NOT_IMPLEMENTED(finished->pipeline == nullptr || finished->pipeline_layout == nullptr);
			auto [iter, inserted] = m_graphics_pipelines.emplace(std::move(key), std::move(finished));
			EXIT_IF(!inserted);
			if (indexed) {
				m_native_graphics_pipelines.emplace(iter->first, iter->second.get());
			}
			return iter->second.get();
		}
		auto job             = std::make_shared<PendingGraphicsPipeline>();
		job->rendering       = rendering;
		job->vertex_input    = key.vertex_input;
		job->static_params   = static_params;
		job->vs_input_info   = vs_input_info;
		job->ps_active       = ps_active;
		job->vertex_program  = vertex_program;
		job->pixel_program   = pixel_program;
		job->native_bindings = native_bindings;
		if (ps_active) {
			job->ps_input_info = *ps_input_info;
		}
		m_pending_graphics_pipelines.emplace(key, job);
		const bool table = vs_input_info.stage.program != nullptr && vs_input_info.stage.program->table_mode;
		if (table) m_table_pipeline_jobs.fetch_add(1, std::memory_order_relaxed);
		// (A table job a parked worker entry pushes again on the park lane (ParkCompiling): whichever push starts first
		// builds it.)
		(table ? TableWorkers() : Workers()).Push([this, job, table] {
			if (!table || !job->claimed.exchange(true, std::memory_order_acq_rel)) RunPendingGraphicsPipeline(*job, table);
		});
		LiveCounters::Add(LiveCounters::AsyncPipelines);
		(worker_waiting != nullptr ? *worker_waiting : m_pipeline_waiting) = std::shared_ptr<const std::atomic<bool>>(job, &job->done);
		return nullptr;
	}

	if (graphics_debug_dump_enabled()) {
		ShaderDbgDumpInputInfo(vs_input_info);
		if (ps_active) {
			ShaderDbgDumpInputInfo(*ps_input_info);
		}
		LOGF("PipelineTrace: shader modules VS=%" PRIu64 " module=%p PS=%" PRIu64 " module=%p\n",
		     vs_id, static_cast<void*>(vertex_program.module), ps_id,
		     static_cast<void*>(pixel_program.module));
	}

	SlowLog::Scope create_slow([&](double ms) {
		const auto* vs = vs_input_info.stage.program;
		const auto* ps = ps_active ? ps_input_info->stage.program : nullptr;
		std::printf("SLOW CreateGraphicsPipeline %.1f ms VS=%llu PS=%llu VS=0x%016llx PS=0x%016llx\n", ms,
		            static_cast<unsigned long long>(vs_id), static_cast<unsigned long long>(ps_id),
		            static_cast<unsigned long long>(vs != nullptr ? vs->shader_hash : 0),
		            static_cast<unsigned long long>(ps != nullptr ? ps->shader_hash : 0));
	}, SlowLog::HitchThreshold());
	LiveCensus::WaitScope compiling(LiveCensus::WaitCompile);
	auto cached = std::make_unique<Pipeline>();
	LogPipelineTrace("CreatePipelineInternal begin", vs_id, ps_id);
	const auto create_begin = std::chrono::steady_clock::now();
	CreatePipelineInternal(m_graphics, *cached, rendering, key.vertex_input, vs_input_info,
	                       vertex_program, ps_input_info, pixel_program, static_params,
	                       m_driver_cache, native_bindings, FirstBuild(m_graphics));
	const bool from_store = LastPipelineFromStore();
	NotePlayCompile(from_store, create_begin);
	CuentaPipelinePartida(from_store, true); // (shcache)
	m_render_pipelines++;
	LiveCensus::NoteMade(LiveCensus::MadePipelines); // (fluidez1)
	if (!from_store) LiveCensus::NoteMade(LiveCensus::MadeDriverCompiles);
	m_render_pipeline_ms += std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - create_begin).count();
	MainPipelineDone();
	LogPipelineTrace("CreatePipelineInternal done", vs_id, ps_id);

	EXIT_NOT_IMPLEMENTED(cached->pipeline == nullptr);
	EXIT_NOT_IMPLEMENTED(cached->pipeline_layout == nullptr);

	auto [iter, inserted] = m_graphics_pipelines.emplace(std::move(key), std::move(cached));
	EXIT_IF(!inserted);
	if (indexed) {
		m_native_graphics_pipelines.emplace(iter->first, iter->second.get());
	}
	std::optional<ShaderPixelInputInfo> pixel_info;
	if (ps_active) pixel_info = *ps_input_info;
	// Its build as `build` says (BuildOptimized: the optimized one).
	const auto make = [this, rendering, vertex_input = iter->first.vertex_input, vs_input_info, pixel_info, vertex_program,
	                   pixel_program, static_params, native_bindings](PipelineBuild build) {
		return [=, this](Pipeline& target) {
			CreatePipelineInternal(m_graphics, target, rendering, vertex_input, vs_input_info, vertex_program,
			                       pixel_info ? &*pixel_info : nullptr, pixel_program, static_params, m_driver_cache,
			                       native_bindings, build);
		};
	};
	if (KeepsRemake(m_graphics, *iter->second, from_store)) {
		GraphicsMakeInputs inputs;
		inputs.rendering       = rendering;
		inputs.vertex_input    = iter->first.vertex_input;
		inputs.static_params   = static_params;
		inputs.SetVertexInput(vs_input_info);
		inputs.ps_active       = ps_active;
		inputs.vertex_program  = vertex_program;
		inputs.pixel_program   = pixel_program;
		inputs.native_bindings = native_bindings;
		if (ps_active) inputs.ps_input_info = *ps_input_info;
		iter->second->remake = GraphicsRemake(std::move(inputs));
	}
	BuildOptimized(*iter->second, make(PipelineBuild::Optimize));
	// Warmup recipes describe the normal variant only.
	if (native_bindings) {
		return iter->second.get();
	}
	LocalShaderWarmup::PipelineRecord recipe;
	recipe.vertex = m_program_cache->RecordedIndex(vertex_program);
	recipe.pixel =
	    ps_active ? m_program_cache->RecordedIndex(pixel_program) : LocalShaderWarmup::NoShader;
	recipe.rendering    = iter->first.rendering;
	recipe.vertex_input = iter->first.vertex_input;
	recipe.state        = iter->first.static_params;
	if (recipe.vertex != LocalShaderWarmup::NoShader &&
	    (!ps_active || recipe.pixel != LocalShaderWarmup::NoShader)) {
		m_program_cache->warmup.AddPipeline(recipe);
		iter->second->recipe = LocalShaderWarmup::RecipeKey(recipe);
	}
	PipelinesRender::Cuenta(iter->second->recipe, SceneTags::Tiene(iter->second->recipe), create_begin); // (tirones-16gb)

	return iter->second.get();
}

// (TableWorkerEntry, mode 4) See the header. The private pipeline is owned here until the commit moves it into
// m_graphics_pipelines; dropped (never committed, or the cache made the key meanwhile), it is destroyed: it was never bound
// (the entry draws with its table pipeline), and its build wrote nothing that outlives it (PipelineBuild::Fast: the stores
// and the driver cache only looked up, an unoptimized build in no cache).
struct PipelineCache::AdoptedCommit {
	vk::Device                               device = nullptr;
	std::array<uint64_t, 2>                  ids {};
	std::array<LocalShaderWarmup::Record, 2> records {};
	uint32_t                                 count = 0;
	GraphicsPipelineKey                      key {};
	std::unique_ptr<Pipeline>                pipeline; // (null: the normal pipeline was in memory, or none made)
	GraphicsMakeInputs                       inputs;
	bool                                     from_store = false;
	uint64_t                                 create_us  = 0;
	~AdoptedCommit() {
		if (pipeline == nullptr || pipeline->pipeline == nullptr) return;
		DeviceFault::ForgetPipeline(static_cast<VkPipeline>(pipeline->pipeline));
		device.destroyPipeline(pipeline->pipeline, nullptr);
	}
};

std::shared_ptr<PipelineCache::AdoptedCommit> PipelineCache::TakeAdoptedRecords() {
	const auto count = t_adopt_ids_n;
	if (count == 0 || count > t_adopt_ids.size()) return nullptr;
	for (uint32_t i = 0; i < count; ++i)
		if (!ProgramCache::t_met_made[i]) return nullptr;
	auto commit    = std::make_shared<AdoptedCommit>();
	commit->device = m_graphics.device;
	commit->count  = count;
	for (uint32_t i = 0; i < count; ++i) {
		commit->ids[i]              = t_adopt_ids[i];
		commit->records[i]          = std::move(ProgramCache::t_met_records[i]);
		ProgramCache::t_met_made[i] = false;
	}
	return commit;
}

bool PipelineCache::CreatePrivateGraphicsPipeline(AdoptedCommit& commit, std::span<const RenderColorInfo> colors,
                                                  const RenderDepthInfo& depth, const ShaderVertexInputInfo& vs_input_info,
                                                  CommandBuffer& command, const ShaderPixelInputInfo* ps_input_info,
                                                  vk::PrimitiveTopology topology, bool primitive_restart_enable,
                                                  const ShaderProgram& vertex_program, const ShaderProgram& pixel_program) {
	if (commit.pipeline != nullptr || FirstBuild(m_graphics) != PipelineBuild::Fast) return false;
	// (The create's key, CreateGraphicsPipelineImpl's: NormalGraphicsKey, `commit.key` value-initialized as the create's.)
	if (!NormalGraphicsKey(colors, depth, vs_input_info, command, ps_input_info, topology, primitive_restart_enable, vertex_program,
	                       pixel_program, commit.key))
		return false;
	{
		Common::LockGuard lock(m_mutex);
		if (m_graphics_pipelines.contains(commit.key) || m_pending_graphics_pipelines.contains(commit.key)) return false;
	}
	const bool ps_active = ps_input_info != nullptr;
	auto&      in        = commit.inputs;
	in.rendering         = commit.key.rendering;
	in.vertex_input      = commit.key.vertex_input;
	in.static_params     = commit.key.static_params;
	in.SetVertexInput(vs_input_info);
	in.ps_active         = ps_active;
	if (ps_active) in.ps_input_info = *ps_input_info;
	in.vertex_program  = vertex_program;
	in.pixel_program   = pixel_program;
	in.native_bindings = false;
	in.table           = false;
	// (As the create's synchronous build, CreateGraphicsPipelineImpl: the same inputs, the driver cache, FirstBuild; off the
	// lock, as a compile worker's build: the driver cache takes concurrent creates.)
	auto       made  = std::make_unique<Pipeline>();
	const auto begin = std::chrono::steady_clock::now();
	CreatePipelineInternal(m_graphics, *made, commit.key.rendering, commit.key.vertex_input, vs_input_info, vertex_program,
	                       ps_input_info, pixel_program, commit.key.static_params, m_driver_cache, false, PipelineBuild::Fast);
	commit.from_store = LastPipelineFromStore();
	CuentaPipelinePartida(commit.from_store, false); // (shcache)
	commit.create_us  = static_cast<uint64_t>(
        std::chrono::duration_cast<std::chrono::microseconds>(std::chrono::steady_clock::now() - begin).count());
	if (made->pipeline == nullptr || made->pipeline_layout == nullptr) {
		if (made->pipeline != nullptr) {
			DeviceFault::ForgetPipeline(static_cast<VkPipeline>(made->pipeline));
			m_graphics.device.destroyPipeline(made->pipeline, nullptr);
		}
		return false;
	}
	commit.pipeline = std::move(made);
	return true;
}

bool PipelineCache::PrivateBuildsAllowed() const {
	return FirstBuild(m_graphics) == PipelineBuild::Fast;
}

void PipelineCache::CommitAdopted(AdoptedCommit& commit) {
	Common::LockGuard lock(m_mutex);
	// The permutations' records first, as the in-order lookup makes them before its draw's pipeline.
	for (uint32_t i = 0; i < commit.count; ++i) m_program_cache->RecordMet(commit.ids[i], commit.records[i]);
	if (commit.pipeline == nullptr) return;
	// (Made meanwhile, by an in-order draw before this one or an earlier commit: that one stays, recipe and all, as the
	// in-order create would have found it; this one is destroyed with `commit`.)
	if (m_graphics_pipelines.contains(commit.key) || m_pending_graphics_pipelines.contains(commit.key)) return;
	// What CreateGraphicsPipelineImpl's synchronous create does after its build, in its order.
	if (!commit.from_store) {
		m_play_compiles.fetch_add(1, std::memory_order_relaxed);
		m_play_compile_us.fetch_add(commit.create_us, std::memory_order_relaxed);
	}
	m_render_pipelines++;
	m_render_pipeline_ms += static_cast<double>(commit.create_us) / 1000.0;
	MainPipelineDone();
	auto [iter, inserted] = m_graphics_pipelines.emplace(commit.key, std::move(commit.pipeline));
	EXIT_IF(!inserted);
	if (kyty_local_pipeline_index_mode.load(std::memory_order_relaxed) != 0)
		m_native_graphics_pipelines.emplace(iter->first, iter->second.get());
	const auto& in   = commit.inputs;
	const auto  make = [this, in](PipelineBuild build) {
		return [=, this](Pipeline& target) {
			// (The vertex input info as GraphicsRemake reads it back from its record.)
			const auto                vs_input_info = std::make_unique<ShaderVertexInputInfo>();
			LocalShaderWarmup::Reader reader {in.vs_input_words};
			EXIT_IF(!LocalShaderWarmup::VisitVertexInput(reader, *vs_input_info) || reader.cursor != in.vs_input_words.size());
			vs_input_info->stage.program = in.vs_program;
			CreatePipelineInternal(m_graphics, target, in.rendering, in.vertex_input, *vs_input_info, in.vertex_program,
			                       in.ps_active ? &in.ps_input_info : nullptr, in.pixel_program, in.static_params, m_driver_cache,
			                       false, build);
		};
	};
	if (KeepsRemake(m_graphics, *iter->second, commit.from_store)) iter->second->remake = GraphicsRemake(in);
	BuildOptimized(*iter->second, make(PipelineBuild::Optimize));
	LocalShaderWarmup::PipelineRecord recipe;
	recipe.vertex       = m_program_cache->RecordedIndex(in.vertex_program);
	recipe.pixel        = in.ps_active ? m_program_cache->RecordedIndex(in.pixel_program) : LocalShaderWarmup::NoShader;
	recipe.rendering    = iter->first.rendering;
	recipe.vertex_input = iter->first.vertex_input;
	recipe.state        = iter->first.static_params;
	if (recipe.vertex != LocalShaderWarmup::NoShader && (!in.ps_active || recipe.pixel != LocalShaderWarmup::NoShader)) {
		m_program_cache->warmup.AddPipeline(recipe);
		iter->second->recipe = LocalShaderWarmup::RecipeKey(recipe);
	}
}

bool PipelineCache::AdoptedCovers(const AdoptedCommit* commit, std::span<const RenderColorInfo> colors, const RenderDepthInfo& depth,
                                  const ShaderVertexInputInfo& vs_input_info, CommandBuffer& command,
                                  const ShaderPixelInputInfo* ps_input_info, vk::PrimitiveTopology topology,
                                  bool primitive_restart_enable, const ShaderProgram& vertex_program,
                                  const ShaderProgram& pixel_program) {
	const auto met = t_adopt_ids_n;
	if (met > t_adopt_ids.size()) return false;
	for (uint32_t i = 0; i < met; ++i) {
		if (commit == nullptr) return false;
		const auto end = commit->ids.begin() + commit->count;
		if (std::find(commit->ids.begin(), end, t_adopt_ids[i]) == end) return false;
	}
	// (The key as FindGraphicsPipeline builds it, under the cache's lock as there.)
	Common::LockGuard   lock(m_mutex);
	GraphicsPipelineKey key {};
	if (!NormalGraphicsKey(colors, depth, vs_input_info, command, ps_input_info, topology, primitive_restart_enable, vertex_program,
	                       pixel_program, key))
		return false;
	if (m_graphics_pipelines.contains(key)) return true;
	return commit != nullptr && commit->pipeline != nullptr && key == commit->key;
}

PipelineCache::Pipeline&
PipelineCache::CreateComputePipeline(const ShaderComputeInputInfo& input_info,
                                     const ShaderProgram&          compute_program) {
	KYTY_PROFILER_BLOCK("PipelineCache::CreatePipeline(Compute)", profiler::colors::RedA100);

	EXIT_IF(!compute_program);

	Common::LockGuard lock(m_mutex);
	PromoteOptimized();

	if (auto iter = m_compute_pipelines.find(compute_program.id);
	    iter != m_compute_pipelines.end()) {
		return *iter->second;
	}

	if (graphics_debug_dump_enabled()) {
		ShaderDbgDumpInputInfo(input_info);
	}

	SlowLog::Scope create_slow([&](double ms) {
		const auto* cs = input_info.stage.program;
		std::printf("SLOW CreateComputePipeline %.1f ms CS=%llu CS=0x%016llx\n", ms,
		            static_cast<unsigned long long>(compute_program.id),
		            static_cast<unsigned long long>(cs != nullptr ? cs->shader_hash : 0));
	}, SlowLog::HitchThreshold());
	LiveCensus::WaitScope compiling(LiveCensus::WaitCompile);
	auto       cached       = std::make_unique<Pipeline>();
	const auto create_begin = std::chrono::steady_clock::now();
	CreatePipelineInternal(m_graphics, *cached, input_info, compute_program.module, m_driver_cache,
	                       FirstBuild(m_graphics));
	const bool from_store = LastPipelineFromStore();
	NotePlayCompile(from_store, create_begin);
	CuentaPipelinePartida(from_store, true); // (shcache)
	m_render_pipelines++;
	LiveCensus::NoteMade(LiveCensus::MadePipelines); // (fluidez1)
	if (!from_store) LiveCensus::NoteMade(LiveCensus::MadeDriverCompiles);
	m_render_pipeline_ms += std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - create_begin).count();
	MainPipelineDone();

	EXIT_NOT_IMPLEMENTED(cached->pipeline == nullptr);
	EXIT_NOT_IMPLEMENTED(cached->pipeline_layout == nullptr);

	auto [iter, inserted] = m_compute_pipelines.emplace(compute_program.id, std::move(cached));
	EXIT_IF(!inserted);
	const auto make = [this, input_info, module = compute_program.module](PipelineBuild build) {
		return [=, this](Pipeline& target) { CreatePipelineInternal(m_graphics, target, input_info, module, m_driver_cache, build); };
	};
	if (KeepsRemake(m_graphics, *iter->second, from_store))
		iter->second->remake = std::make_shared<const std::function<void(Pipeline&)>>(make(PipelineBuild::Full));
	BuildOptimized(*iter->second, make(PipelineBuild::Optimize));
	LocalShaderWarmup::PipelineRecord recipe;
	recipe.compute = m_program_cache->RecordedIndex(compute_program);
	if (recipe.compute != LocalShaderWarmup::NoShader) {
		m_program_cache->warmup.AddPipeline(recipe);
		iter->second->recipe = LocalShaderWarmup::RecipeKey(recipe);
	}
	PipelinesRender::Cuenta(iter->second->recipe, SceneTags::Tiene(iter->second->recipe), create_begin); // (tirones-16gb)

	return *iter->second;
}
bool PipelineCache::TablePending() const {
	return m_program_cache->Pending();
}

std::shared_ptr<const std::atomic<bool>> PipelineCache::TableWaiting() const {
	return m_program_cache->Waiting();
}

PipelineCache::Pipeline* PipelineCache::TryCreateComputePipeline(const ShaderComputeInputInfo& input_info,
                                                                 const ShaderProgram&          compute_program) {
	EXIT_IF(!compute_program);
	Common::LockGuard lock(m_mutex);
	PromoteOptimized();
	if (auto iter = m_compute_pipelines.find(compute_program.id); iter != m_compute_pipelines.end())
		return iter->second.get();
	if (auto pending = m_pending_compute_pipelines.find(compute_program.id);
	    pending != m_pending_compute_pipelines.end()) {
		if (!pending->second->done.load(std::memory_order_acquire)) {
			m_pipeline_waiting = std::shared_ptr<const std::atomic<bool>>(pending->second, &pending->second->done);
			return nullptr;
		}
		auto finished = std::move(pending->second->pipeline);
		m_pending_compute_pipelines.erase(pending);
		EXIT_NOT_IMPLEMENTED(finished->pipeline == nullptr || finished->pipeline_layout == nullptr);
		return m_compute_pipelines.emplace(compute_program.id, std::move(finished)).first->second.get();
	}
	auto job        = std::make_shared<PendingComputePipeline>();
	job->input_info = input_info;
	job->module     = compute_program.module;
	m_pending_compute_pipelines.emplace(compute_program.id, job);
	m_table_pipeline_jobs.fetch_add(1, std::memory_order_relaxed);
	// (KYTY_FMASK_FONDO: the table pipeline of a specialization only KYTY_FMASK_INDIRECTO makes - this thread's last table
	// GetComputeProgram's, which its callers make just before - on the one background thread.)
	(t_fmask_changed_table ? FondoWorkers() : TableWorkers()).Push([this, job] { // (table dispatches' pipelines)
		SlowLog::Scope slow([&](double ms) {
			std::printf("SLOW AsyncComputePipeline %.1f ms table CS=0x%016llx\n", ms,
			            static_cast<unsigned long long>(job->input_info.stage.program->shader_hash));
		}, SlowLog::HitchThreshold());
		CreatePipelineInternal(m_graphics, *job->pipeline, job->input_info, job->module, TablePipelineCache(),
		                       PipelineBuild::Full, true);
		CuentaPipelinePartida(LastPipelineFromStore(), false); // (shcache)
		if (KeepsRemake(m_graphics, *job->pipeline, LastPipelineFromStore())) {
			job->pipeline->remake = std::make_shared<const std::function<void(Pipeline&)>>(
			    [this, input_info = job->input_info, module = job->module](Pipeline& target) {
				    CreatePipelineInternal(m_graphics, target, input_info, module, TablePipelineCache(), PipelineBuild::Full,
				                           true);
			    });
		}
		TablePipelineDone();
		job->done.store(true, std::memory_order_release);
	});
	LiveCounters::Add(LiveCounters::AsyncPipelines);
	m_pipeline_waiting = std::shared_ptr<const std::atomic<bool>>(job, &job->done);
	return nullptr;
}
PipelineCache::Pipeline* PipelineCache::TryCreateComputePipelineFondo(const ShaderComputeInputInfo& input_info,
                                                                      const ShaderProgram&          compute_program) {
	EXIT_IF(!compute_program);
	Common::LockGuard lock(m_mutex);
	PromoteOptimized();
	if (auto iter = m_compute_pipelines.find(compute_program.id); iter != m_compute_pipelines.end())
		return iter->second.get();
	if (auto pending = m_fondo_compute_pipelines.find(compute_program.id); pending != m_fondo_compute_pipelines.end()) {
		if (!pending->second->done.load(std::memory_order_acquire)) return nullptr;
		auto finished = std::move(pending->second->pipeline);
		m_fondo_compute_pipelines.erase(pending);
		EXIT_NOT_IMPLEMENTED(finished->pipeline == nullptr || finished->pipeline_layout == nullptr);
		auto [iter, inserted] = m_compute_pipelines.emplace(compute_program.id, std::move(finished));
		EXIT_IF(!inserted);
		// (As CreateComputePipeline: the recipe, so the next start builds it before the game.)
		LocalShaderWarmup::PipelineRecord recipe;
		recipe.compute = m_program_cache->RecordedIndex(compute_program);
		if (recipe.compute != LocalShaderWarmup::NoShader) {
			m_program_cache->warmup.AddPipeline(recipe);
			iter->second->recipe = LocalShaderWarmup::RecipeKey(recipe);
		}
		static std::atomic<uint32_t> logged {0};
		if (logged.fetch_add(1, std::memory_order_relaxed) < 32)
			std::printf("[fmask-fondo] CS %016llx: pipeline lista, sus dispatches vuelven a ejecutarse\n",
			            static_cast<unsigned long long>(input_info.stage.program != nullptr
			                                                ? input_info.stage.program->shader_hash
			                                                : 0));
		return iter->second.get();
	}
	// The pipeline in the map, with its recipe (as CreateComputePipeline: the next start builds it before the game).
	const auto adopt = [&](std::unique_ptr<Pipeline> made) {
		auto [iter, inserted] = m_compute_pipelines.emplace(compute_program.id, std::move(made));
		EXIT_IF(!inserted);
		LocalShaderWarmup::PipelineRecord recipe;
		recipe.compute = m_program_cache->RecordedIndex(compute_program);
		if (recipe.compute != LocalShaderWarmup::NoShader) {
			m_program_cache->warmup.AddPipeline(recipe);
			iter->second->recipe = LocalShaderWarmup::RecipeKey(recipe);
		}
		return iter->second.get();
	};
	// (parpadeo-23) What the driver cache (or a store) holds is made now, as every pipeline is: on the worker it was ready one to
	// three frames later, and the dispatch - the particles' light - was missing from them, each time the game met one of
	// these for the first time in a session (logs: 88, 95, 142 and 145 s). Only one no cache holds goes to the worker.
	static const bool cache_first = [] {
		const char* value = std::getenv("KYTY_FMASK_CACHE");
		return value == nullptr || value[0] != '0';
	}();
	if (cache_first) {
		const auto begin = std::chrono::steady_clock::now();
		auto       made  = std::make_unique<Pipeline>();
		CreatePipelineInternal(m_graphics, *made, input_info, compute_program.module, m_driver_cache, PipelineBuild::Cached);
		const bool   from_store = LastPipelineFromStore();
		const double ms         = std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - begin).count();
		const bool   held       = made->pipeline != nullptr;
		static std::atomic<uint32_t> logged {0};
		if (logged.fetch_add(1, std::memory_order_relaxed) < 64)
			std::printf("[fmask-fondo] CS %016llx: %s (%.1f ms)\n",
			            static_cast<unsigned long long>(input_info.stage.program != nullptr ? input_info.stage.program->shader_hash : 0),
			            held ? "su pipeline estaba en la cache: hecha en el momento, sin saltar nada"
			                 : "su pipeline no esta en ninguna cache: se compila en segundo plano y sus dispatches se saltan mientras",
			            ms);
		if (held) {
			CuentaPipelinePartida(from_store, true); // (shcache)
			if (KeepsRemake(m_graphics, *made, from_store)) {
				made->remake = std::make_shared<const std::function<void(Pipeline&)>>(
				    [this, input_info, module = compute_program.module](Pipeline& target) {
					    CreatePipelineInternal(m_graphics, target, input_info, module, m_driver_cache, PipelineBuild::Full);
				    });
			}
			MainPipelineDone();
			return adopt(std::move(made));
		}
	}
	auto job        = std::make_shared<PendingComputePipeline>();
	job->input_info = input_info;
	job->module     = compute_program.module;
	m_fondo_compute_pipelines.emplace(compute_program.id, job);
	FondoWorkers().Push([this, job] {
		SlowLog::Scope slow([&](double ms) {
			std::printf("SLOW AsyncComputePipeline %.1f ms fondo CS=0x%016llx\n", ms,
			            static_cast<unsigned long long>(job->input_info.stage.program->shader_hash));
		}, SlowLog::HitchThreshold());
		CreatePipelineInternal(m_graphics, *job->pipeline, job->input_info, job->module, m_driver_cache,
		                       PipelineBuild::Full);
		const bool from_store = LastPipelineFromStore();
		CuentaPipelinePartida(from_store, false); // (shcache)
		if (KeepsRemake(m_graphics, *job->pipeline, from_store)) {
			job->pipeline->remake = std::make_shared<const std::function<void(Pipeline&)>>(
			    [this, input_info = job->input_info, module = job->module](Pipeline& target) {
				    CreatePipelineInternal(m_graphics, target, input_info, module, m_driver_cache, PipelineBuild::Full);
			    });
		}
		MainPipelineDone();
		job->done.store(true, std::memory_order_release);
	});
	LiveCounters::Add(LiveCounters::AsyncPipelines);
	return nullptr;
}
#ifdef KYTY_STATIC_PRECOMPILE
#include "staticPrecompile.inc"
#endif

} // namespace Libs::Graphics
