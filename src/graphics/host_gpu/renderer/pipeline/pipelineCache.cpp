#include "local/frame-gen.h" // (cs-fondo: the TAA pass stays on the render thread)
#include "local/cs-fondo.h" // (cs-fondo: KYTY_CS_FONDO)
#include "graphics/host_gpu/renderer/pipeline/pipelineCache.h"
#include "graphics/shader/recompiler/Rtq2Patch.h" // (rtq2: suelo estable, the disk key)

#include "common/assert.h"
#include "common/emulatorConfig.h"
#include "common/file.h"
#include "common/logging/log.h"
#include "common/profiler.h"
#include "graphics/guest_gpu/hardwareContext.h"
#include "graphics/host_gpu/renderer/colorRenderTarget.h"
#include "graphics/host_gpu/renderer/debug.h"
#include "graphics/host_gpu/renderer/depthRenderTarget.h"
#include "graphics/host_gpu/renderer/image/imageView.h"
#include "graphics/host_gpu/renderer/pipeline/driverCachePolicy.h"
#include "graphics/host_gpu/renderer/pipeline/moduleStore.h"
#include "graphics/host_gpu/renderer/pipeline/pipelineBinaries.h"
#include "graphics/host_gpu/renderer/pipeline/pipelineCacheBlobs.h"
#include "graphics/host_gpu/renderer/pipeline/programasMt.h" // (mt paso 5b.1)
#include "graphics/host_gpu/renderer/pipeline/shaderReadObserver.h"
#include "graphics/host_gpu/renderer/render.h"
#include "graphics/host_gpu/renderer/renderContext.h"
#include "graphics/shader/recompiler/ShaderRecompiler.h"
#include "graphics/shader/recompiler/frontend/translate/Translate.h"
#include "graphics/shader/recompiler/ir/passes/LinearSrt.h"
#include "resource-plan-serial.h"
#include "graphics/shader/shaderCompiler.h"
#include "kernel/memory.h"
#include "libs/trim.h"
#include "kytyGitVersion.h"
#if __has_include("kytyTranslatorHash.h")
#include "kytyTranslatorHash.h" // (spirv-disk2) generate_translator_hash.cmake
#endif
#ifndef KYTY_TRANSLATOR_HASH
#define KYTY_TRANSLATOR_HASH KYTY_GIT_REVISION // (no hash: this build's own store)
#define KYTY_TRANSLATOR_ENV  ""
#endif
#include "loader/systemContent.h"
#include "native-preparation-scratch.h"
#include "native-resource-state.h"
#include "shader-warmup-cache.h"
#include "vram-recursos.h"
#include "scene-tags.h"
#include "shader-gate.h"
#include "live-census.h"
#include "live-counters.h"
#include "device-fault.h"
#include "local-platform.h"
#include "ram-guard.h"
#include "slow-log.h"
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
#include "local/tiron6-seeds.h" // (tiron6)
#include "local/tiron6-uso.h"   // (tiron6-uso)
#include "local/picos-zona.h" // (picos-zona)
#include "local/esperas-render.h" // (esperas-render, KYTY_WARM_ARRANQUE)
#include "local/nucleo.h" // (prefetch-juego: the render thread's core)

extern "C" {
// 1: find graphics pipelines through a block-hashed index of the full key.
volatile std::atomic<uint32_t> kyty_local_pipeline_index_mode {0};
// (performance-switches.h, KYTY_SPECULATE) Speculative translation records ahead on other threads.
extern volatile std::atomic_uint32_t kyty_local_speculate_mode;
}

// (arranque-ligero 2) Graphics pipelines made before play by the light start (renderDraw.cpp prints them).
std::atomic<uint64_t> g_kyty_ligero_precreados {0};

namespace Libs::Graphics {

// (arranque-ligero) KYTY_ARRANQUE_LIGERO: 0 off; 1 no pipeline made before play; 2 the compute ones still not, but the
// graphics seeds (tiron10: the draws the game made in earlier sessions, the fog's and effects' among them) are, and a
// draw is never skipped while its pipeline compiles (renderDraw.cpp).
static int ArranqueLigeroModo() {
	static const int mode = [] {
		const char* value = std::getenv("KYTY_ARRANQUE_LIGERO");
		return value == nullptr ? 0 : value[0] == '1' ? 1 : value[0] == '2' ? 2 : 0;
	}();
	return mode;
}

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
	return value != nullptr &&
	       Libs::LibKernel::Memory::TryReadGpuCleanBackingToHost(address, value, sizeof(*value));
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

// (mt paso 5b.1) Lectores de un hilo de traduccion para evaluar la SRT (decision 1 del 15/12: datos congelados al
// traducir). Nunca leen una pagina que falla (memoria escrita por la GPU, vigilada: la leeria el hilo equivocado) ni
// sincronizan: marcan t_mt_memoria_gpu y el sondeo corta (MemoriaGpu). Lo que la GPU escribio sin vigilancia queda
// cubierto por la materializacion: M vuelve a evaluar con los lectores de siempre y compara id y recursos.
thread_local bool t_mt_memoria_gpu = false;
bool ReadShaderRawGuestMemoryMt(void* userdata, uint64_t address, uint32_t* value) {
	if (!NoGuestMemory(address, sizeof(*value)) && Libs::LibKernel::Memory::ReadFaults(address, sizeof(*value))) {
		t_mt_memoria_gpu = true;
		*value           = 0;
		return true;
	}
	return ReadShaderRawGuestMemory(userdata, address, value);
}
bool ReadShaderGuestMemoryMt(void* userdata, uint64_t address, uint32_t* value) {
	if (ReadShaderGuestMemory(userdata, address, value)) return true;
	t_mt_memoria_gpu = true;
	return false;
}
bool SyncShaderGuestMemoryMt(void*, uint64_t address, uint64_t size) {
	if (!NoGuestMemory(address, size) && Libs::LibKernel::Memory::ReadFaults(address, size)) {
		t_mt_memoria_gpu = true; // (sincronizar es M)
		return false;
	}
	return true;
}

bool ReadShaderMemorySpan(void*, uint64_t address, uint32_t* values, uint32_t count, bool clean) {
	// Clean spans also read whole tables (resource materialization); raw spans are SRT groups. The
	// null page goes word by word (the readers above).
	return count >= 2 && count <= (clean ? 1024u : 16u) && !NoGuestMemory(address, uint64_t {count} * 4u) &&
	       Libs::LibKernel::Memory::TryReadGpuShaderSpan(address, values, count * 4u, clean);
}

} // namespace

void MaterializationReaders(ShaderRecompiler::IR::SrtRuntime& runtime) {
	runtime.read_memory                = ReadShaderRawGuestMemory;
	runtime.read_specialization_memory = ReadShaderGuestMemory;
	runtime.sync_memory                = SyncShaderGuestMemory;
	runtime.try_read_memory_span       = ReadShaderMemorySpan;
	runtime.mapping_end                = ShaderMappingEnd;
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

// An indirect dispatch takes a failed evaluation back (GetComputeProgram): with no thread groups in its
// arguments the GPU never reads its tables, which then hold anything.
thread_local std::string* g_unevaluated = nullptr;
// A failed evaluation without a caller to take it back (draws, direct dispatches): the caller skips the work
// (TakeMaterializationFailure) instead of the game ending over one draw whose tables hold a stale pointer.
thread_local bool g_materialization_failed = false;

bool ReportMaterialization(const char* label, ShaderType stage, uint64_t hash,
                           const ShaderRecompiler::IR::MaterializeReport& report, bool ok) {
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

// (ds-pc-port42) Render-thread pipeline creations slow enough to log (SLOW Create*Pipeline): the session's count, at the end.
static std::atomic<uint32_t> g_render_pipeline_hitches {0};

// (ds-pc-port44) Pipelines the game made itself (where first needed: on the render thread or its async workers, not the
// warmup), and of them those the driver compiled (not made of the static store's binaries): "runtime-created pipelines"
// at the end. Their recipes go into the recording (warmup-v2), which the next start-up's warmup makes before play.
static std::atomic<uint64_t> g_runtime_pipelines {0};
static std::atomic<uint64_t> g_runtime_compiled {0};
static void CountRuntimePipeline(bool from_store) {
	g_runtime_pipelines.fetch_add(1, std::memory_order_relaxed);
	if (!from_store) g_runtime_compiled.fetch_add(1, std::memory_order_relaxed);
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

// (ram7) The flips a plan stays unused before it may leave (KYTY_PLAN_IDLE_FLIPS, 3600 by default, at least 30): was a
// static of SweepPlans, the preloads use it too.
static uint32_t PlanIdleFlips() {
	static const uint32_t flips = [] {
		const char* value = std::getenv("KYTY_PLAN_IDLE_FLIPS");
		return value != nullptr && *value != '\0' ? std::max(30u, static_cast<uint32_t>(std::strtoul(value, nullptr, 10)))
		                                          : 3600u;
	}();
	return flips;
}
// (ram7) KYTY_PLAN_BUDGET_MB set: plans a worker brought back beside one used (PreloadPlans: up to 256 of the 600 flips
// around its last use) count as used KYTY_PLAN_PRELOAD_GRACE_FLIPS (600) flips ago only, not now: one not used by then
// may leave at the next sweep. Before, each one came back as just used and stayed PlanIdleFlips: with a budget of
// 64 MiB, 6464 plans came back beside the render thread and 971 of them were used (log 21:56); the budget was never met.
static bool PlanBudgetSet() {
	static const bool set = [] {
		const char* value = std::getenv("KYTY_PLAN_BUDGET_MB");
		return value != nullptr && *value != '\0';
	}();
	return set;
}
static uint32_t PlanPreloadGraceFlips() {
	static const uint32_t flips = [] {
		const char* value = std::getenv("KYTY_PLAN_PRELOAD_GRACE_FLIPS");
		return value != nullptr && *value != '\0' ? static_cast<uint32_t>(std::strtoul(value, nullptr, 10)) : 600u;
	}();
	return std::min(flips, PlanIdleFlips());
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

// (ds-pc-port37) The shader prefetch's translations kept on disk (KYTY_SPIRV_DISK=0: not): every start translated every
// shader of the game again (the static precompile keeps the driver's pipelines, not the translation that comes before
// them): 20-24 s of 12 threads at 98% (13,168 programs, PPSA01341) at every start, hundreds of hitches on few-thread
// CPUs. Each prefetch group (one program and its specializations) is stored by the XXH3 of its input records: its
// resource plan and, per module, its specialization, compiled info and SPIR-V. The folder is named by an identity of
// everything the translation depends on (SpirvDiskIdentity: the translator's sources hashed at build time, the GPU and
// driver, the translator's device features and every switch it reads); another identity is another folder (the old ones
// removed). Each record carries the XXH3 of its bytes; a record that does not read back, or does not load, is
// forgotten and translated (and stored again).
// (spirv-disk2) Written by a thread of its own in background mode (lowest CPU and I/O priority), never by the prefetch
// workers or the render thread: they queue the record (at most KYTY_SPIRV_DISK_QUEUE_MB, default 256 MiB, waiting; more
// is left out, translated again next start). Read through 4 handles of their own (12 prefetch threads read at once).
// A file over KYTY_SPIRV_DISK_MAX_MB (default 4096) is started again (records of groups no longer met stay in it).
class SpirvDiskStore {
	// (ds-pc-port45) The length of an older build's header ("KytySpirvDisk1:<git hash>|<revision>|<the rest>\n") whose rest
	// is this identity's after "tr1|": the same translation, written before the store was keyed on the translator's
	// version (port37-port44; only translator version 1 takes them). 0: not one. (The identity holds a newline itself.)
	static size_t LegacyHeader(const std::filesystem::path& path, const std::string& identity) {
		constexpr std::string_view Prefix = "KytySpirvDisk1:";
		constexpr std::string_view Ours   = "tr1|";
		if (!identity.starts_with(Ours)) return 0;
		std::ifstream in(path, std::ios::binary);
		std::string   head(256, '\0');
		in.read(head.data(), static_cast<std::streamsize>(head.size()));
		head.resize(static_cast<size_t>(in.gcount()));
		if (!head.starts_with(Prefix)) return 0;
		const auto first  = head.find('|', Prefix.size());
		const auto second = first == std::string::npos ? std::string::npos : head.find('|', first + 1);
		if (second == std::string::npos || head.substr(0, second).find('\n') != std::string::npos) return 0;
		const std::string expected = head.substr(0, second + 1) + identity.substr(Ours.size()) + "\n";
		std::string       got(expected.size(), '\0');
		in.clear();
		in.seekg(0);
		if (!in.read(got.data(), static_cast<std::streamsize>(got.size())) || got != expected) return 0;
		return expected.size();
	}
	static uint64_t EnvMiB(const char* name, uint64_t fallback) {
		const char* value = std::getenv(name);
		return (value != nullptr && *value != '\0' ? std::strtoull(value, nullptr, 10) : fallback) << 20u;
	}

public:
	~SpirvDiskStore() {
		{
			std::lock_guard lock(m_queue_mutex);
			m_stop = true;
		}
		m_queue_cv.notify_all();
		if (m_writer.joinable()) m_writer.join();
	}

	bool Open(const std::filesystem::path& root, const std::string& identity, const std::string& game) {
		const auto id   = fmt::format("{:016x}", XXH3_64bits(identity.data(), identity.size()));
		const auto dir  = root / id;
		std::error_code ec;
		m_path = dir / (game + ".spv");
		const std::string header = "KytySpirvDisk1:" + identity + "\n";
		// (ds-pc-port45) A store of the same translation written by an older build (port37-port44: its identity began with
		// that build's git hash and revision, so every update threw it away): taken over, its file moved here, its header
		// accepted as it is.
		if (!std::filesystem::exists(m_path, ec)) {
			for (const auto& entry: std::filesystem::directory_iterator(root, ec)) {
				if (!entry.is_directory(ec) || entry.path().filename() == id) continue;
				const auto old = entry.path() / (game + ".spv");
				if (std::filesystem::is_regular_file(old, ec) && LegacyHeader(old, identity) != 0) {
					std::filesystem::create_directories(dir, ec);
					std::filesystem::rename(old, m_path, ec);
					std::printf("Shader prefetch: the disk store of %s taken over (same translator)\n",
					            Common::PathToString(entry.path().filename()).c_str());
					break;
				}
			}
		}
		// (Other identities: another translator's, driver's or GPU's translations, never read again.)
		for (const auto& entry: std::filesystem::directory_iterator(root, ec)) {
			if (entry.is_directory(ec) && entry.path().filename() != id) {
				m_removed_old++;
				std::filesystem::remove_all(entry.path(), ec);
			}
		}
		std::filesystem::create_directories(dir, ec);
		uint64_t size       = std::filesystem::exists(m_path, ec) ? std::filesystem::file_size(m_path, ec) : 0;
		bool     fresh      = true;
		size_t   header_len = 0;
		if (size > EnvMiB("KYTY_SPIRV_DISK_MAX_MB", 4096)) size = 0; // (spirv-disk2: too big, started again)
		if (size >= header.size()) {
			std::ifstream in(m_path, std::ios::binary);
			std::string   got(header.size(), '\0');
			if (in.read(got.data(), static_cast<std::streamsize>(got.size())) && got == header) header_len = header.size();
		}
		if (header_len == 0 && size > 0) header_len = LegacyHeader(m_path, identity);
		if (header_len != 0) {
			std::ifstream in(m_path, std::ios::binary);
			fresh       = false;
			uint64_t at = header_len;
			for (;;) {
				uint64_t key = 0, hash = 0;
				uint32_t len = 0;
				in.seekg(static_cast<std::streamoff>(at));
				if (!in.read(reinterpret_cast<char*>(&key), 8) || !in.read(reinterpret_cast<char*>(&len), 4) ||
				    !in.read(reinterpret_cast<char*>(&hash), 8) || at + 20 + len > size)
					break;
				// (ram8) A record of no bytes: the key's earlier record found bad (KYTY_PREFETCH_SOLTAR's group, translated
				// again next start); not one to find.
				if (len == 0)
					m_index.erase(key);
				else
					m_index[key] = {at + 20, len, hash};
				at += 20 + len;
			}
			m_end = at;
		}
		if (fresh) {
			m_index.clear();
			std::ofstream out(m_path, std::ios::binary | std::ios::trunc);
			out.write(header.data(), static_cast<std::streamsize>(header.size()));
			if (!out) return false;
			m_end = header.size();
		} else if (m_end < size) {
			std::filesystem::resize_file(m_path, m_end, ec); // (a record cut short by a closed or crashed run)
		}
		m_opened_bytes = m_end;
		m_out.open(m_path, std::ios::binary | std::ios::in | std::ios::out);
		if (!m_out) return false;
		for (auto& reader: m_readers) {
			reader.file.open(m_path, std::ios::binary);
			if (!reader.file) return false;
		}
		m_queue_limit = EnvMiB("KYTY_SPIRV_DISK_QUEUE_MB", 256);
		m_writer      = std::thread([this] { WriterThread(); });
		return true;
	}
	[[nodiscard]] size_t Entries() const { return m_index.size(); }
	// (ram8) Whether a record of `key` is on disk (any thread; it may still be found bad when read).
	[[nodiscard]] bool Contains(uint64_t key) {
		std::lock_guard lock(m_mutex);
		const auto      it = m_index.find(key);
		return it != m_index.end() && it->second.len != 0;
	}
	[[nodiscard]] const std::filesystem::path& Path() const { return m_path; }

	// The record of `key` (its bytes checked against their XXH3; a bad one forgotten), any thread.
	bool Find(uint64_t key, std::vector<uint8_t>& out) {
		const auto begin = std::chrono::steady_clock::now();
		Entry      entry;
		{
			std::lock_guard lock(m_mutex);
			const auto      it = m_index.find(key);
			if (it == m_index.end()) {
				m_misses.fetch_add(1, std::memory_order_relaxed);
				return false;
			}
			entry = it->second;
		}
		bool good = false;
		{
			auto& reader = m_readers[std::hash<std::thread::id> {}(std::this_thread::get_id()) % m_readers.size()];
			std::lock_guard lock(reader.mutex);
			out.resize(entry.len);
			reader.file.clear();
			reader.file.seekg(static_cast<std::streamoff>(entry.offset));
			good = static_cast<bool>(reader.file.read(reinterpret_cast<char*>(out.data()), static_cast<std::streamsize>(out.size()))) &&
			       XXH3_64bits(out.data(), out.size()) == entry.hash;
		}
		m_read_us.fetch_add(static_cast<uint64_t>(
		                        std::chrono::duration_cast<std::chrono::microseconds>(std::chrono::steady_clock::now() - begin).count()),
		                    std::memory_order_relaxed);
		if (!good) {
			Forget(key);
			return false;
		}
		m_read_bytes.fetch_add(entry.len, std::memory_order_relaxed);
		return true;
	}
	// A record found that did not load (LoadFromDisk): left out, so that its new translation is stored.
	void Forget(uint64_t key) {
		m_rejected.fetch_add(1, std::memory_order_relaxed);
		std::lock_guard lock(m_mutex);
		m_index.erase(key);
	}
	// Queued for the writer thread (any thread; never waits for the disk). Over the queue's limit: left out.
	void Add(uint64_t key, std::vector<uint8_t> payload) {
		if (payload.size() > UINT32_MAX) return;
		{
			std::lock_guard lock(m_mutex);
			if (m_index.contains(key)) return;
		}
		{
			std::lock_guard lock(m_queue_mutex);
			if (m_stop || m_queue_bytes + payload.size() > m_queue_limit) {
				m_dropped.fetch_add(1, std::memory_order_relaxed);
				return;
			}
			m_queue_bytes += payload.size();
			m_queue_peak = std::max(m_queue_peak, m_queue_bytes);
			m_queue.emplace_back(key, std::move(payload));
		}
		m_queue_cv.notify_one();
	}
	// "[spirv-disk] ..." with what it gave so far.
	[[nodiscard]] std::string Summary(uint64_t hits) const {
		uint64_t queued = 0, peak = 0;
		{
			std::lock_guard lock(m_queue_mutex);
			queued = m_queue_bytes;
			peak   = m_queue_peak;
		}
		return fmt::format("{} hits, {} misses, {} rejected (bad record), {} written, {} left out (queue full); read {} MiB in {} ms "
		                   "(summed over threads); file {} MiB (was {} MiB at the start), writer queue {} MiB now, {} MiB at most; "
		                   "{} old identities removed",
		                   hits, m_misses.load(std::memory_order_relaxed), m_rejected.load(std::memory_order_relaxed),
		                   m_written.load(std::memory_order_relaxed), m_dropped.load(std::memory_order_relaxed),
		                   m_read_bytes.load(std::memory_order_relaxed) >> 20u, m_read_us.load(std::memory_order_relaxed) / 1000,
		                   m_file_bytes.load(std::memory_order_relaxed) >> 20u, m_opened_bytes >> 20u, queued >> 20u, peak >> 20u,
		                   m_removed_old);
	}

private:
	void WriterThread() {
		LocalPlatform::SetThreadName("Kyty.SpirvDisk");
		LocalPlatform::MakeBackgroundIoThread();
		m_file_bytes.store(m_end, std::memory_order_relaxed);
		std::deque<std::pair<uint64_t, std::vector<uint8_t>>> batch;
		std::chrono::steady_clock::time_point                 stopping {};
		for (;;) {
			{
				std::unique_lock lock(m_queue_mutex);
				m_queue_cv.wait(lock, [&] { return m_stop || !m_queue.empty(); });
				if (m_stop && stopping == std::chrono::steady_clock::time_point {}) stopping = std::chrono::steady_clock::now();
				// (At the end: what is queued, for 2 s at most; the rest is translated again next start.)
				if (m_queue.empty() || (m_stop && std::chrono::steady_clock::now() - stopping > std::chrono::seconds(2))) return;
				batch.swap(m_queue);
			}
			std::vector<std::pair<uint64_t, Entry>> written;
			uint64_t                                 bytes = 0;
			m_out.clear();
			m_out.seekp(static_cast<std::streamoff>(m_end));
			uint64_t at = m_end;
			for (const auto& [key, payload]: batch) {
				const uint32_t len  = static_cast<uint32_t>(payload.size());
				const uint64_t hash = XXH3_64bits(payload.data(), payload.size());
				m_out.write(reinterpret_cast<const char*>(&key), 8);
				m_out.write(reinterpret_cast<const char*>(&len), 4);
				m_out.write(reinterpret_cast<const char*>(&hash), 8);
				m_out.write(reinterpret_cast<const char*>(payload.data()), static_cast<std::streamsize>(payload.size()));
				written.push_back({key, {at + 20, len, hash}});
				at += 20 + len;
				bytes += payload.size();
			}
			m_out.flush();
			{
				std::lock_guard lock(m_queue_mutex);
				m_queue_bytes -= std::min(m_queue_bytes, bytes);
			}
			batch.clear();
			if (!m_out) return; // (a disk full or gone: nothing more written; what is on disk stays good up to m_end)
			m_end = at;
			m_file_bytes.store(m_end, std::memory_order_relaxed);
			m_written.fetch_add(written.size(), std::memory_order_relaxed);
			{
				std::lock_guard lock(m_mutex);
				for (const auto& [key, entry]: written) m_index.emplace(key, entry);
			}
			bool empty = false;
			{
				std::lock_guard lock(m_queue_mutex);
				empty = m_queue.empty();
			}
			if (const auto now = std::chrono::steady_clock::now(); empty && now - m_last_log > std::chrono::seconds(10)) {
				m_last_log = now;
				PipelineCacheLog("[spirv-disk] writer: {} records written so far, file {} MiB, queue empty",
				                 m_written.load(std::memory_order_relaxed), m_end >> 20u);
			}
		}
	}

	struct Entry {
		uint64_t offset = 0;
		uint32_t len    = 0;
		uint64_t hash   = 0;
	};
	struct Reader {
		std::mutex    mutex;
		std::ifstream file;
	};
	std::filesystem::path               m_path;
	std::mutex                          m_mutex; // m_index
	std::unordered_map<uint64_t, Entry> m_index;
	std::array<Reader, 4>               m_readers;
	std::fstream                        m_out; // the writer thread's
	uint64_t                            m_end          = 0; // the writer thread's (Open before it)
	uint64_t                            m_opened_bytes = 0;
	uint32_t                            m_removed_old  = 0;
	std::thread                         m_writer;
	mutable std::mutex                  m_queue_mutex;
	std::condition_variable             m_queue_cv;
	std::deque<std::pair<uint64_t, std::vector<uint8_t>>> m_queue;
	uint64_t                            m_queue_bytes = 0, m_queue_peak = 0, m_queue_limit = 0;
	bool                                m_stop = false;
	std::chrono::steady_clock::time_point m_last_log {}; // the writer thread's
	std::atomic<uint64_t>               m_misses {0}, m_rejected {0}, m_written {0}, m_dropped {0}, m_read_us {0}, m_read_bytes {0},
	    m_file_bytes {0};
};

// (ds-pc-port45) The store's own format: bump it when the record layout (PrefetchTranslate / LoadFromDisk) or what a
// group's key holds (DiskKey) changes. (spirv-disk2) The translator itself needs no bump: its sources are hashed at build
// time (KYTY_TRANSLATOR_HASH, generate_translator_hash.cmake), so a build that changes them never reads an older one's.
static constexpr uint32_t SpirvTranslatorVersion = 2;

// Everything the translation of a program depends on besides its inputs (SpirvDiskStore's identity).
static std::string SpirvDiskIdentity(const std::string& prefetch_identity) {
	// (niebla) The features the translation uses (the static store's stamp, KYTY_* overrides), not the device's: those
	// a store made without stays without until its precompile, after which the translations on disk would be the old ones
	// (fused multiply-adds) and miss the new store's pipelines (compiled in play).
	std::string id = fmt::format("tr{}|{}|{}|{:08x}|{}", SpirvTranslatorVersion, KYTY_TRANSLATOR_HASH, prefetch_identity,
	                             ShaderRecompiler::Frontend::TranslatorFeatureSet(), ShaderRecompiler::IR::PortableShaders() ? 1 : 0);
	// (The translator's own switches: every KYTY_* its sources read, found at build time, and these.)
	std::vector<std::string> names;
	for (const char* name: {"KYTY_LANE_LOCAL", "KYTY_LANE_LOCAL_COOP_RANGE", "KYTY_LANE_LOCAL_COOP_SKIP", "KYTY_LANE_LOCAL_UNIFORM_LOADS",
	                        "KYTY_PORTABLE_SHADERS", "KYTY_PS_WAVE_OR", "KYTY_SHADOW_FILTER", "KYTY_SHADOW_FILTER_RADIUS",
	                        "KYTY_SHADOW_FILTER_SCALE", "KYTY_SHADOW_FILTER_MAX", "KYTY_LANE_LOCAL_COOP", "KYTY_COMPUTE_WAVE64",
	                        "KYTY_TRACKING_FAIL_IR", "KYTY_IR_VALIDATE"})
		names.emplace_back(name);
	for (std::string_view list = KYTY_TRANSLATOR_ENV; !list.empty();) {
		const auto comma = list.find(',');
		if (const auto name = list.substr(0, comma); !name.empty()) names.emplace_back(name);
		list = comma == std::string_view::npos ? std::string_view {} : list.substr(comma + 1);
	}
	std::ranges::sort(names);
	names.erase(std::unique(names.begin(), names.end()), names.end());
	for (const auto& name: names) {
		const char* value = std::getenv(name.c_str());
		id += fmt::format("|{}={}", name, value != nullptr ? value : "");
	}
	return id;
}

// (mt paso 5b.1, decision B) El ResourcePlan de una entrada es compartido: un traductor lo puede tener en la mano (un
// weak_ptr del indice de programas, mt). Nunca se destruye en un traductor: si el ultimo en soltarlo es uno, va a una cola
// que vacia el hilo de render (ProgramCache::Get). Con KYTY_MT=0 no hay traductores: se destruye donde siempre (en el
// trabajador al que la barrida da sus planes, o en el hilo de render).
namespace {
std::mutex                                       g_planes_mt_mx;
std::vector<ShaderRecompiler::IR::ResourcePlan*> g_planes_mt; // (bajo g_planes_mt_mx)
std::atomic<uint32_t>                            g_planes_mt_n {0};
struct BorraPlanMt {
	void operator()(ShaderRecompiler::IR::ResourcePlan* plan) const {
		if (!TexMt::IsTranslator()) {
			delete plan;
			return;
		}
		const std::lock_guard lock(g_planes_mt_mx);
		g_planes_mt.push_back(plan);
		g_planes_mt_n.fetch_add(1, std::memory_order_release);
	}
};
using PlanCompartido = std::shared_ptr<ShaderRecompiler::IR::ResourcePlan>;
// Solo al crear o restaurar un plan (nunca por acceso).
PlanCompartido NuevoPlan(ShaderRecompiler::IR::ResourcePlan plan) {
	return PlanCompartido(new ShaderRecompiler::IR::ResourcePlan(std::move(plan)), BorraPlanMt {});
}
// El plan de una entrada descargada (antes `= {}`): uno vacio compartido, sin reservar memoria en cada barrida.
const PlanCompartido& PlanVacio() {
	static const PlanCompartido vacio = NuevoPlan({});
	return vacio;
}
// (hilo de render) Lo que soltaron los traductores.
void DrenaPlanesMt() {
	if (g_planes_mt_n.load(std::memory_order_acquire) == 0) return;
	std::vector<ShaderRecompiler::IR::ResourcePlan*> planes;
	{
		const std::lock_guard lock(g_planes_mt_mx);
		planes.swap(g_planes_mt);
		g_planes_mt_n.store(0, std::memory_order_relaxed);
	}
	for (auto* plan: planes) delete plan;
}
} // namespace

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
		// (tiron11, KYTY_TIRON11=1) SpecializationHash(specialization), taken at its first lookup (0: not yet; the
		// specialization of a stored permutation never changes).
		mutable uint64_t spec_hash = 0;
	};

	// (tiron11) A hash of every field of a specialization (field by field: no padding bytes), never 0.
	static uint64_t SpecializationHash(const ShaderRecompiler::IR::ResourceSpecialization& value) {
		uint64_t   h   = 0xcbf29ce484222325ull ^ (value.buffers.size() * 0x9e3779b97f4a7c15ull) ^ value.images.size();
		const auto mix = [&](uint64_t v) {
			h ^= v + 0x9e3779b97f4a7c15ull + (h << 6) + (h >> 2);
			h *= 0x100000001b3ull;
		};
		for (const auto& b: value.buffers) {
			mix(b.packed_stride);
			mix(static_cast<uint64_t>(b.descriptor_format));
			mix(b.descriptor_swizzle);
			mix(b.byte_base_offset ? 1u : 0u);
		}
		for (const auto& i: value.images) {
			mix(static_cast<uint64_t>(i.numeric_class));
			mix(static_cast<uint64_t>(i.dimension));
			mix(i.mip_count);
			mix(static_cast<uint64_t>(i.conversion_format));
			mix(i.shader_swizzle);
			mix(i.indirect_root);
			mix(i.indirect_mapping_offset);
			mix(i.indirect_search_iterations);
			mix((i.cube ? 1u : 0u) | (i.fmask ? 2u : 0u));
		}
		return h != 0 ? h : 1;
	}
	[[nodiscard]] static bool Tiron11On() {
		static const bool on = [] {
			const char* v   = std::getenv("KYTY_TIRON11");
			const bool  set = v == nullptr || v[0] != '0'; // (picos) on by default
			std::printf("[tiron11] busqueda de permutaciones de shader por hash: %s\n", set ? "ON (KYTY_TIRON11=1)" : "off");
			std::fflush(stdout);
			return set;
		}();
		return on;
	}

	// A permutation the prefetch translated, its SPIR-V in the prefetch's scratch file: zstd-compressed (spirv_bytes,
	// a fifth of it), or as it is (spirv_bytes 0).
	struct PrefetchedModule {
		ShaderRecompiler::IR::ResourceSpecialization specialization; // compiled with
		ShaderRecompiler::IR::CompiledShaderInfo     program;
		uint64_t                                     spirv_offset = 0;
		size_t                                       spirv_words  = 0;
		size_t                                       spirv_bytes  = 0;
		uint64_t                                     spirv_hash   = 0; // XXH3 of the SPIR-V (NotePipelineKeyModule)
	};

	// A table mode permutation a compile worker translates (Get): the next Get of its specialization and push data
	// start publishes it. It owns what the translation reads.
	struct TableJob {
		ShaderRecompiler::IR::ResourceSpecialization   specialization;
		uint32_t                                       push_data_cursor = 0;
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
		// (TABLA-PRECARGA) A job made at start-up from the recording (StartTableSeeds), not by a draw: its static key,
		// and 0 free / 1 taken by Get / 2 skipped by its worker (little RAM left), set once by compare-exchange.
		bool                                           seeded = false;
		std::vector<uint32_t>                          static_key;
		std::atomic<int>                               seed_state {0};
	};

	// (TABLA-PRECARGA, KYTY_TABLA_PRECARGA; default 0, 1: on) Log 20261125-011726, the 122.3 ms frame: 1797 draws whose
	// pair had no table variant yet (table_store_variant), 1786 of them deferred to the normal path (draw.programs 30.2 +
	// draw.bindings 38.7 ms), waiting for the pair's table mode programs, which a compile worker translated anew every
	// session (nothing kept them). The table mode inputs of every program the table path published are recorded
	// (<cache>.table.inputs, next to the table pipelines' driver cache <cache>.table.bin, which already keeps their
	// pipelines); at start-up the compile workers translate them again, and Get takes the job made of a seed as if a
	// draw had asked for it (the same translation, the same specialization and push data start). A seed never asked for
	// stays in RAM until the exit: the [tabla-precarga] line counts it.
	static bool TablaPrecargaOn() {
		static const bool on = [] {
			// (Apagado por defecto: log 20261125-015727, 2124 traducidos en 2190 ms, 202 MiB de SPIR-V, y los mismos 21
			// fotogramas de mas de 50 ms: el coste de esos dibujos no era traducir. KYTY_TABLA_PRECARGA=1 lo enciende.)
			const char* v = std::getenv("KYTY_TABLA_PRECARGA");
			const bool  set = v != nullptr && v[0] == '1';
			std::printf("[tabla-precarga] programas en modo tabla de sesiones anteriores traducidos al arrancar: %s\n",
			            set ? "ON (KYTY_TABLA_PRECARGA=1)" : "off (KYTY_TABLA_PRECARGA=0)");
			std::fflush(stdout);
			return set;
		}();
		return on;
	}
	struct TableSeedStats {
		std::atomic<uint64_t> total {0}, made {0}, refused {0}, skipped {0}, taken {0}, spirv_bytes {0}, code_bytes {0};
		std::atomic<int64_t>  begin_ns {0};
		uint64_t              private_before = 0, working_before = 0;
	};
	LocalShaderWarmup::Cache                                     table_recording;
	std::mutex                                                   table_seed_mutex;
	std::unordered_multimap<uint64_t, std::shared_ptr<TableJob>> table_seeds;
	std::shared_ptr<TableSeedStats>                              table_seed_stats = std::make_shared<TableSeedStats>();
	static uint64_t TableSeedKey(ShaderType stage, uint64_t hash, uint32_t push_cursor,
	                             const ShaderRecompiler::IR::ResourceSpecialization& specialization) {
		return hash ^ (SpecializationHash(specialization) * 0x9e3779b97f4a7c15ull) ^ (uint64_t {push_cursor} << 32u) ^
		       static_cast<uint64_t>(stage);
	}
	// The seed of this program, specialization and push data start (null: none, or its worker skipped it).
	std::shared_ptr<TableJob> TakeTableSeed(ShaderType stage, const ShaderParams& params, const std::vector<uint32_t>& static_key,
	                                        uint32_t push_cursor,
	                                        const ShaderRecompiler::IR::ResourceSpecialization& specialization) {
		std::lock_guard lock(table_seed_mutex);
		if (table_seeds.empty()) return nullptr;
		const auto key   = TableSeedKey(stage, params.hash, push_cursor, specialization);
		auto [it, end]   = table_seeds.equal_range(key);
		for (; it != end; ++it) {
			auto& job = it->second;
			if (job->options.stage != stage || job->push_data_cursor != push_cursor || job->specialization != specialization ||
			    job->static_key != static_key || !std::ranges::equal(job->code, params.code) ||
			    !std::ranges::equal(job->back_code, params.back_code))
				continue;
			auto seed = std::move(job);
			table_seeds.erase(it);
			int free = 0;
			if (!seed->seed_state.compare_exchange_strong(free, 1, std::memory_order_acq_rel)) return nullptr; // (skipped)
			table_seed_stats->taken.fetch_add(1, std::memory_order_relaxed);
			return seed;
		}
		return nullptr;
	}
	// A table mode program the table path published, recorded (not one made of a seed: the recording has it).
	void RecordTableJob(const TableJob& job, const std::vector<uint32_t>& static_key) {
		if (job.seeded || !table_recording.Enabled()) return;
		LocalShaderWarmup::Record record;
		record.stage           = job.options.stage;
		record.hash            = job.options.shader_hash;
		record.user_data_count = static_cast<uint32_t>(job.user_data.size());
		record.push_cursor     = job.push_data_cursor;
		record.static_key      = static_key;
		record.code            = job.code;
		record.back_code       = job.back_code;
		record.specialization  = job.specialization;
		if (record.stage == ShaderType::Pixel) record.pixel = job.pixel;
		else if (record.stage == ShaderType::Compute) record.compute = job.compute;
		else record.vertex = job.vertex;
		(void)table_recording.Add(record);
	}
	// Opens the recording and hands every seed to the compile workers (start-up, before the game draws).
	void StartTableSeeds(const std::filesystem::path& location, const std::string& identity) {
		if (!TablaPrecargaOn() || !push_job) return;
		if (!table_recording.Open(location, "table:" + identity))
			PipelineCacheLog("[tabla-precarga] fichero no valido, se empieza de cero: {}", Common::PathToString(location));
		const size_t count = table_recording.records.size();
		auto         stats = table_seed_stats;
		const auto   mem   = LocalPlatform::ProcessMemory();
		stats->private_before = mem.private_bytes;
		stats->working_before = mem.working_set;
		stats->begin_ns.store(std::chrono::steady_clock::now().time_since_epoch().count(), std::memory_order_relaxed);
		std::vector<std::shared_ptr<TableJob>> jobs;
		jobs.reserve(count);
		for (const auto& words: table_recording.records) {
			LocalShaderWarmup::Record record;
			LocalShaderWarmup::Reader reader {words};
			if (!LocalShaderWarmup::Visit(reader, record) || !LocalShaderWarmup::ValidKey(record)) continue;
			auto job              = std::make_shared<TableJob>();
			job->seeded           = true;
			job->specialization   = record.specialization;
			job->push_data_cursor = record.push_cursor;
			job->static_key       = record.static_key;
			job->code             = std::move(record.code);
			job->back_code        = std::move(record.back_code);
			job->user_data.assign(record.user_data_count, 0u); // (as the warmup: values are resolved at each draw)
			job->vertex           = record.vertex;
			job->pixel            = record.pixel;
			job->compute          = record.compute;
			job->options          = LocalShaderWarmup::Options(record, job->user_data);
			job->options.table_mode = true;
			job->options.user_data  = job->user_data;
			job->options.back_code  = job->back_code;
			job->options.input_info = {};
			if (record.stage == ShaderType::Pixel) job->options.input_info.pixel = &job->pixel;
			else if (record.stage == ShaderType::Compute) job->options.input_info.compute = &job->compute;
			else job->options.input_info.vertex = &job->vertex;
			stats->code_bytes.fetch_add((job->code.size() + job->back_code.size()) * sizeof(uint32_t), std::memory_order_relaxed);
			jobs.push_back(std::move(job));
		}
		table_recording.ReleaseLoaded(); // (the jobs hold their inputs; each save copies the rest from the file)
		table_recording.StartWriter();
		stats->total.store(jobs.size(), std::memory_order_relaxed);
		PipelineCacheLog("[tabla-precarga] {} programas en modo tabla grabados ({} validos), a traducir beside the game",
		                 count, jobs.size());
		if (jobs.empty()) return;
		{
			std::lock_guard lock(table_seed_mutex);
			for (const auto& job: jobs)
				table_seeds.emplace(TableSeedKey(job->options.stage, job->options.shader_hash, job->push_data_cursor,
				                                 job->specialization),
				                    job);
		}
		for (auto& job: jobs) {
			push_job([job = std::move(job), device = device, stats] {
				// Little RAM left (under 2 GiB available): a seed nobody took yet is skipped (made when first used).
				int free = 0;
				if (LocalPlatform::AvailablePhysicalMemory() < (uint64_t {2} << 30u) &&
				    job->seed_state.compare_exchange_strong(free, 2, std::memory_order_acq_rel)) {
					stats->skipped.fetch_add(1, std::memory_order_relaxed);
				} else {
					try {
						Common::RecoverableExitScope recoverable;
						auto translated = ShaderRecompiler::TranslateProgram(job->code, job->options);
						job->result     = ShaderRecompiler::CompileProgram(std::move(translated), job->options,
						                                                   job->specialization, job->push_data_cursor);
						job->module     = CreateModule(device, job->options, job->result->spirv);
						job->info       = TakeOnWorker(*job->result);
						stats->spirv_bytes.fetch_add(job->result->spirv.size() * sizeof(uint32_t), std::memory_order_relaxed);
						stats->made.fetch_add(1, std::memory_order_relaxed);
					} catch (const Common::RecoverableExit& refused) {
						job->refused = refused.message;
						stats->refused.fetch_add(1, std::memory_order_relaxed);
					}
				}
				job->done.store(true, std::memory_order_release);
				const auto finished = stats->made.load() + stats->refused.load() + stats->skipped.load();
				if (finished == stats->total.load(std::memory_order_relaxed)) {
					const auto mem = LocalPlatform::ProcessMemory();
					const auto ms  = (std::chrono::steady_clock::now().time_since_epoch().count() -
					                  stats->begin_ns.load(std::memory_order_relaxed)) /
					                 1000000;
					const auto mib = [](uint64_t now, uint64_t before) {
						return static_cast<long long>((static_cast<int64_t>(now) - static_cast<int64_t>(before)) >> 20);
					};
					std::printf("[tabla-precarga] hecho en %lld ms: %llu traducidos, %llu rechazados (igual que en juego), %llu "
					            "saltados por poca RAM, %llu ya pedidos por el juego; SPIR-V %llu MiB + entradas %llu MiB; RAM "
					            "del proceso desde el inicio de la precarga: privada %+lld MiB, en uso %+lld MiB (incluye lo que el "
					            "juego cargo a la vez)\n",
					            static_cast<long long>(ms), static_cast<unsigned long long>(stats->made.load()),
					            static_cast<unsigned long long>(stats->refused.load()),
					            static_cast<unsigned long long>(stats->skipped.load()),
					            static_cast<unsigned long long>(stats->taken.load()),
					            static_cast<unsigned long long>(stats->spirv_bytes.load() >> 20u),
					            static_cast<unsigned long long>(stats->code_bytes.load() >> 20u),
					            mib(mem.private_bytes, stats->private_before), mib(mem.working_set, stats->working_before));
					std::fflush(stdout);
				}
			});
		}
	}

	struct SourceEntry {
		explicit SourceEntry(ShaderRecompiler::IR::ResourcePlan plan)
		    : resource_plan(NuevoPlan(std::move(plan))) {}

		// (mt paso 5b.1, decision B) Compartido (nunca nulo): el indice de programas publica un weak_ptr.
		PlanCompartido                                    resource_plan;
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
		// (cs-fondo, KYTY_CS_FONDO=1) Normal-path compute specializations being translated on a compile worker.
		std::vector<std::shared_ptr<TableJob>> normal_jobs;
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
	};
	// Plans: sweeps so far (one a flip, SweepPlans), out of memory now, brought back (by the render thread; by workers).
	uint32_t plan_clock = 0;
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
	};
	struct PlanLoads {
		std::mutex                                   mutex;
		std::unordered_map<SourceEntry*, LoadedPlan> plans;
	};
	std::shared_ptr<PlanLoads> plan_loads = std::make_shared<PlanLoads>();
	uint64_t                   programs_erased = 0;
	void UnlistPlan(SourceEntry& source) {
		if (!source.plan_listed) return;
		plans_out_by_use.erase(source.plan_node);
		source.plan_listed = false;
	}
	// An entry about to be erased: no queue keeps it (rare: a warm program whose code changed).
	void ForgetPlanLoads(SourceEntry& entry) {
		UnlistPlan(entry);
		programs_erased++;
	}

	// The plan back in the entry (its linear SRT plan kept meanwhile).
	void RestorePlan(SourceEntry& source, ShaderRecompiler::IR::ResourcePlan plan) {
		UnlistPlan(source);
		plan.linear_srt      = std::move(source.plan_linear);
		source.resource_plan = NuevoPlan(std::move(plan));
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
		source.plan_loading = false;
		if (loaded.erased != programs_erased || loaded.linear != (source.plan_linear != nullptr)) return false;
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
		for (auto it = plans_out_by_use.lower_bound(around > PreloadWindow ? around - PreloadWindow : 0);
		     it != plans_out_by_use.end() && it->first <= around + PreloadWindow && batch.size() < MaxPlans;) {
			auto* entry        = it->second;
			it                 = plans_out_by_use.erase(it); // (listed again when out again)
			entry->plan_listed = false;
			if (!entry->plan_out || entry->plan_loading) continue;
			entry->plan_loading = true;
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
			});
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
		for (auto& [entry, loaded]: plans) {
			if (loaded.erased != programs_erased) continue; // (the entry may be gone)
			entry->plan_loading = false;
			if (!entry->plan_out || loaded.linear != (entry->plan_linear != nullptr)) continue;
			RestorePlan(*entry, std::move(loaded.plan));
			entry->plan_use = plan_clock;
			if (PlanBudgetSet()) {
				const uint32_t age = PlanIdleFlips() - PlanPreloadGraceFlips(); // (ram7: idle once the grace is over)
				entry->plan_use    = plan_clock - std::min(plan_clock, age);
			}
			entry->plan_preloaded = true;
			plan_preloads++;
		}
	}

	// The source's plan in memory again (before each use of it), its last use noted.
	void EnsurePlan(SourceEntry& source) {
		const auto last_use = source.plan_use;
		source.plan_use     = plan_clock;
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
	// (~77 KB a plan: 1,700 at 16 GB, 3,400 at 32 GB, 13,600 at 128 GB), the least recently used first, written first
	// where no file holds them yet (a few a sweep: programs translated during play; the warmup's and the prefetch's are).
	// They are destroyed on a compile worker (the warmup's thousands at once: their IR nodes freed off the render thread).
	// Without the budget every idle plan left, also on PCs with RAM to spare: a place came back with a frame of reloads
	// (~70 plans, 29 ms of IR rebuilt): a walk at 1-1 back from other worlds peaked at 42 ms each time, 20-24 ms kept;
	// Stonefang's walk 1% low 54-57 fps, 78-81 kept.
	void SweepPlans() {
		// (KYTY_PLAN_IDLE_FLIPS=<n>: another idle time, and a sweep each n/30 flips: a test of plans leaving and coming
		// back all the time.)
		const uint32_t IdleFlips = PlanIdleFlips(); // (ram7: a function of its own, the same value)
		static constexpr uint32_t PlanWritesPerSweep = 4;
		const uint32_t            PlanSweepFlips     = IdleFlips / 30u;
		DrainLoadedPlans();
		if (!PlanEvictionEnabled() || ++plan_clock % PlanSweepFlips != 0) return;
		// (RAM the system does not report: a budget of 0, every idle plan leaves.)
		// (ram5) KYTY_PLAN_BUDGET_MB=<n> (unset: 1/128 of the RAM, as before): plans kept in memory by that many MiB, at
		// 77 KiB a plan (the prefetch's mean: 1146 MiB for 15153 plans). On 64 GB the default is 512 MiB (~6800 plans):
		// no plan ever left ("Shader plans: 0 out of memory at the end"). Only idle ones leave (KYTY_PLAN_IDLE_FLIPS,
		// 3600 flips) and come back from the scratch file when used (on the workers first: PreloadPlans).
		static const size_t budget = [] {
			if (const char* value = std::getenv("KYTY_PLAN_BUDGET_MB"); value != nullptr && *value != '\0')
				return static_cast<size_t>((std::strtoull(value, nullptr, 10) << 20u) / (77u * 1024u));
			const uint64_t ram = LocalPlatform::PhysicalMemory();
			return static_cast<size_t>(ram / 128u / (77u * 1024u));
		}();
		size_t                    in_memory = 0;
		std::vector<SourceEntry*> idle;
		for (auto& [key, source]: programs) {
			(void)key;
			if (source.plan_out) continue;
			in_memory++;
			if (plan_clock - source.plan_use >= IdleFlips) idle.push_back(&source);
		}
		if (in_memory <= budget || idle.empty()) return;
		std::ranges::sort(idle, {}, [](const SourceEntry* source) { return source->plan_use; });
		idle.resize(std::min(idle.size(), in_memory - budget));
		uint32_t writes = 0;
		auto     freed  = std::make_shared<std::vector<PlanCompartido>>(); // (decision B: los planes, compartidos)
		for (auto* entry: idle) {
			auto& source = *entry;
			if (source.plan_spilled.bytes == 0) {
				if (writes >= PlanWritesPerSweep || !SpillPlanBytes(*source.resource_plan, source.plan_spilled)) continue;
				writes++;
			}
			// (decision B) Copia y no movimiento: el objeto del plan no cambia (un traductor puede estar leyendolo); el
			// LinearSrtPlan queda en plan_linear igual que antes y se suelta del plan cuando este se destruye.
			source.plan_linear = source.resource_plan->linear_srt;
			freed->push_back(std::move(source.resource_plan));
			source.resource_plan = PlanVacio();
			source.plan_out       = true;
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
		if (push_job) push_job([freed] { freed->clear(); });
	}
	// Runs a job on the pipeline cache's compile workers (set by PipelineCache).
	std::function<void(std::function<void()>)> push_job;
	// The last table mode Get found its permutation still translating (empty, not refused), and that translation's
	// completion.
	// (mh-pipelines) Per thread: they are one call's result or request (set and read by the same caller), so several
	// translation threads using the cache at once each see their own; with one thread, the same values as before.
	static thread_local bool                                     table_pending;
	static thread_local std::shared_ptr<const std::atomic<bool>> table_waiting;
	// (cs-fondo) The next compute Get may hand a new specialization of a known program to a worker (GetComputeProgram).
	static thread_local bool                                     normal_async;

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
			std::atomic<uint32_t>                             worker {0};      // (ds-pc-port44) its translating thread
			std::atomic<bool>                                 boosted {false}; // (raised for the render thread waiting)
			// (up1120, upstream 5d4487f: held apart; an empty optional took a ResourcePlan's 520 bytes in each group.)
			std::unique_ptr<ShaderRecompiler::IR::ResourcePlan> plan;
			std::vector<PrefetchedModule>                       modules;
			// The plan in the scratch file instead (zstd-compressed ResourcePlanSerial bytes): `plan` stays empty until
			// the game takes the group over (LoadSpilledPlan). Its linear SRT plan stays here: rebuilding it (its code
			// generated, its AOT function looked up) took ~1 ms of the render thread's per plan; the plan's values ~0.2.
			uint64_t                                                          plan_offset = 0;
			uint32_t                                                          plan_bytes = 0, plan_raw = 0;
			std::shared_ptr<const ShaderRecompiler::IR::LinearSrtPlan>       plan_linear;
			// (ram8, KYTY_PREFETCH_SOLTAR) Its key in the disk store, taken before its input records' words were let go
			// (they are read only to make it and to translate the group); `inputs_released`: they are gone, so the group is
			// only loaded from the disk store, never translated (a record found bad: left to the game's own translation).
			uint64_t disk_key        = 0;
			bool     disk_key_set    = false;
			bool     inputs_released = false;
		};
		~Prefetch() {
			ShaderGate::prefetch_running.store(false, std::memory_order_release); // (ds-pc-port44)
			{
				std::lock_guard lock(follow_mutex);
				stop.store(true, std::memory_order_relaxed);
			}
			follow_cv.notify_all();
			if (loader.joinable()) loader.join();
			for (auto& thread: threads) thread.join();
			// (Stored modules read their SPIR-V from it: CreateModuleInPlace.)
			if (!spill_in_store.load(std::memory_order_relaxed)) LocalPlatform::CloseScratchFile(spill);
		}

		LocalShaderWarmup::Cache                               inputs;
		std::vector<std::unique_ptr<Group>>                    groups; // in translation order
		std::unordered_map<ProgramKey, Group*, ProgramKeyHash> index;  // read-only once `ready`
		std::atomic<bool>                                      ready {false}, stop {false};
		std::chrono::steady_clock::time_point                  started = std::chrono::steady_clock::now(); // (ds-pc-port44)
		std::atomic<size_t>                                    next {0}, finished {0};
		// The groups of recorded programs (the first ones) and how many workers go on after them (StartPrefetch).
		size_t   recorded_groups = 0;
		uint32_t gentle_threads  = 1;
		uint32_t workers         = 0;     // (prefetch-juego: PrefetchWork threads)
		bool     from_release    = false; // (prefetch-juego: the release's play orders it: a new install's, kept whole)
		std::atomic<uint32_t> play_paused {0}; // (prefetch-juego) workers stopped once a world is played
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
		// (ds-pc-port37) The translations on disk (SpirvDiskStore) and what it gave.
		std::unique_ptr<SpirvDiskStore> disk;
		std::atomic<uint64_t>           disk_hits {0}, disk_stored {0};
		// (ram8) Input records' words let go (KYTY_PREFETCH_SOLTAR): records, bytes; at the start (not in a group, or the
		// group on disk) and after each group's run; groups left untranslated because the disk record was bad.
		std::atomic<uint64_t> released_records {0}, released_bytes {0}, released_start_bytes {0}, released_untranslated {0};
		std::atomic<uint64_t>                                  spirv_bytes {0}; // before compression
		uint64_t                                               spill = 0;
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
		// Plans written to the scratch file (SpillPlan) and their bytes there; KYTY_PLAN_SPILL_VERIFY: reloads that saved
		// differently.
		std::atomic<uint64_t> spilled_plans {0}, spilled_plan_bytes {0}, spill_verify_failures {0};
	};
	std::unique_ptr<Prefetch> prefetch;
	// `prefetch` for threads without the pipeline cache's lock (GetPrefetchProgress, the live report): a warmup beside
	// the game starts the prefetch once done.
	std::atomic<Prefetch*> prefetch_live {nullptr};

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
	// (ram5) A resident plan's heap bytes, as AddGroupMemory counts them (values, memory infos, the rest, its info).
	static uint64_t PlanBytes(const ShaderRecompiler::IR::ResourcePlan& plan) {
		uint64_t n = 0;
		for (const auto& inst: plan.value_storage)
			n += sizeof(inst) + 2 * sizeof(void*) + inst.NumArgs() * sizeof(ShaderRecompiler::IR::Value) +
			     inst.NumPhiBlocks() * sizeof(void*) + inst.Uses().capacity() * sizeof(ShaderRecompiler::IR::Use);
		n += Capacity(plan.memory_info) + Capacity(plan.descriptor_sources) + Capacity(plan.control_flow) +
		     Capacity(plan.materialization_sources) + Capacity(plan.srt_reads) + Capacity(plan.clean_flat_slots);
		for (const auto& block: plan.control_flow) n += Capacity(block.successors) + Capacity(block.sources);
		return n + InfoBytes(plan.info);
	}
	// (ram5, KYTY_RAM_LINE=1; render thread, the cache's lock held) Every 60 s: what the program cache holds. One plan in
	// 16 is measured (PlanBytes) and the rest counted at their mean: ~1 ms a minute.
	void RamCensus(size_t graphics_pipelines, size_t compute_pipelines, size_t pending) {
		static const bool on = [] {
			const char* v = std::getenv("KYTY_RAM_LINE");
			return v != nullptr && v[0] == '1';
		}();
		if (!on) return;
		// (tiron13, KYTY_TIRON13=1) Not on the render thread: 20261120-022835, its first pass took 154.7 ms under the cache's
		// lock at a flip (the 183.8 ms frame: 63% of the samples in RamCensus <- PromoteFinished <- CommandProcessor::Flip).
		// A diagnostic only: the "[ram]" line (system calls) stays.
		static const bool skip = [] {
			const char* v = std::getenv("KYTY_TIRON13");
			const bool  set = v == nullptr || v[0] != '0'; // (picos) on by default
			std::printf("[tiron13] censo de la cache de pipelines en el hilo de render: %s\n", set ? "QUITADO (KYTY_TIRON13=1)" : "cada 60 s");
			std::fflush(stdout);
			return set;
		}();
		if (skip) return;
		static auto last = std::chrono::steady_clock::now();
		const auto  now  = std::chrono::steady_clock::now();
		if (now - last < std::chrono::seconds(60)) return;
		last = now;
		const auto begin = now;
		size_t   in_memory = 0, out = 0, measured = 0, permutations = 0, prefetched = 0, jobs = 0, n = 0;
		// (ram7) Plans in memory by their last use: within 10 s, 30 s, 60 s (600, 1800, 3600 flips; at most what a budget
		// can keep without reloads while playing), and brought back by a worker and not used since.
		size_t used_10 = 0, used_30 = 0, used_60 = 0, preloaded_unused = 0;
		uint64_t measured_bytes = 0, warm_bytes = 0, spilled_bytes = 0, info_bytes = 0;
		for (const auto& [key, source]: programs) {
			(void)key;
			if (source.plan_out) {
				out++;
			} else {
				in_memory++;
				const uint32_t age = plan_clock - std::min(plan_clock, source.plan_use);
				used_10 += age < 600u ? 1 : 0;
				used_30 += age < 1800u ? 1 : 0;
				used_60 += age < 3600u ? 1 : 0;
				preloaded_unused += source.plan_preloaded ? 1 : 0;
				if (n++ % 16 == 0) {
					measured++;
					measured_bytes += PlanBytes(*source.resource_plan);
				}
			}
			spilled_bytes += source.plan_spilled.bytes;
			permutations += source.permutations.size();
			for (const auto& permutation: source.permutations) info_bytes += InfoBytes(permutation.program.info);
			prefetched += source.prefetched.size();
			for (const auto& module: source.prefetched) info_bytes += InfoBytes(module.program.info);
			jobs += source.table_jobs.size();
			warm_bytes += Capacity(source.warm_code) + Capacity(source.warm_back_code);
		}
		const uint64_t plan_bytes = measured != 0 ? measured_bytes / measured * in_memory : 0;
		const auto*    p          = prefetch_live.load(std::memory_order_acquire);
		std::printf("Heap census, pipeline cache (KYTY_RAM_LINE=1, %.1f ms): %zu programs; plans in memory %zu = ~%llu MiB "
		            "(%llu KiB each, %zu measured), out %zu (%llu MiB written to the scratch file, not RAM); permutations %zu, prefetched not "
		            "used %zu, their infos %llu MiB; table jobs %zu; warm code %llu MiB; pipelines graphics %zu compute %zu "
		            "pending %zu; prefetch groups %zu; JIT %llu MiB (KYTY_PLAN_BUDGET_MB: plans kept)\n",
		            std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - begin).count(), programs.size(),
		            in_memory, static_cast<unsigned long long>(plan_bytes >> 20u),
		            static_cast<unsigned long long>(measured != 0 ? measured_bytes / measured >> 10u : 0), measured, out,
		            static_cast<unsigned long long>(spilled_bytes >> 20u), permutations, prefetched,
		            static_cast<unsigned long long>(info_bytes >> 20u), jobs, static_cast<unsigned long long>(warm_bytes >> 20u),
		            graphics_pipelines, compute_pipelines, pending, p != nullptr ? p->groups.size() : size_t {0},
		            static_cast<unsigned long long>(JitArena::Used() >> 20u));
		std::printf("Heap census, plans in memory by last use: %zu within 10 s, %zu within 30 s, %zu within 60 s; %zu brought "
		            "back beside the render thread and not used since (KYTY_PLAN_IDLE_FLIPS %u, KYTY_PLAN_BUDGET_MB %s)\n",
		            used_10, used_30, used_60, preloaded_unused, PlanIdleFlips(), PlanBudgetSet() ? "set" : "unset");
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
			n[MemPlanMemoryInfo] = Capacity(plan.memory_info);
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

	static uint64_t SourceDigest(std::span<const uint32_t> code, std::span<const uint32_t> back_code) {
		return XXH3_64bits_withSeed(back_code.data(), back_code.size_bytes(), XXH3_64bits(code.data(), code.size_bytes()));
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
		ShaderGate::prefetch_running.store(true, std::memory_order_release); // (ds-pc-port44: until all are translated)
		prefetch->loader = std::thread([this, path = std::move(path), identity = std::move(identity),
		                                warm = std::move(warm), recorded = std::move(recorded),
		                                released = std::move(released), host_subgroup_size]() mutable {
			LocalPlatform::SetThreadName("Kyty.Prefetch");
			LocalPlatform::MakeShaderWorkerThread(); // (ds-pc-port47: every CPU)
			auto&      p     = *prefetch;
			const auto begin = std::chrono::steady_clock::now();
			// (ds-pc-port44) A prefetch that ends here without workers (no inputs, no temporary file), or with nothing to
			// translate, holds no world load (local/shader-gate.h).
			struct GateRelease {
				Prefetch& p;
				~GateRelease() {
					if (!p.ready.load(std::memory_order_acquire) || p.groups.empty())
						ShaderGate::prefetch_running.store(false, std::memory_order_release);
				}
			} gate_release {p};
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
				if (recorded.empty()) return;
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
			p.spill = LocalPlatform::OpenScratchFile();
			if (p.spill == 0) {
				PipelineCacheLog("Shader prefetch: no temporary file for the SPIR-V");
				return;
			}
			if (const char* value = std::getenv("KYTY_SPIRV_DISK"); !(value != nullptr && std::string_view(value) == "0")) {
				const auto opening = std::chrono::steady_clock::now();
				auto       disk    = std::make_unique<SpirvDiskStore>();
				if (disk->Open(std::filesystem::path("_PipelineCache") / "spirv", SpirvDiskIdentity(identity), PipelineCacheGameId())) {
					PipelineCacheLog("[spirv-disk] ON (KYTY_SPIRV_DISK=0 lo apaga): {} translated programs on disk ({}, translator "
					                 "{:.12}), opened in {} ms",
					                 disk->Entries(), Common::PathToString(disk->Path()), KYTY_TRANSLATOR_HASH,
					                 std::chrono::duration_cast<std::chrono::milliseconds>(std::chrono::steady_clock::now() - opening).count());
					p.disk = std::move(disk);
				} else {
					PipelineCacheLog("[spirv-disk] the disk store of translations could not be opened: every program translated");
				}
			} else {
				PipelineCacheLog("[spirv-disk] off (KYTY_SPIRV_DISK=0): every program translated");
			}
			if (PrefetchReleaseInputs()) ReleaseInputsAtStart(p);
			uint32_t threads = SpareThreads();
			// The recording's programs (the place played, what the game soon needs) on all of them, the rest (places not
			// played on this PC yet) on half: they ran into the play, on the other half of the render thread's core too.
			// Standing at 1-1 on an 8-core laptop, the render thread took 24.2-25.2 ms a frame beside 4 prefetch threads,
			// 21.6 ms beside 2 and 19.4 ms once the prefetch was done (all of it: 3.5 minutes on 4 threads, 5.5 on 2).
			// KYTY_SHADER_PREFETCH_THREADS: that many all along.
			p.gentle_threads = threads; // (ds-pc-port47: all of them all along, was half after the recorded ones)
			if (const char* value = std::getenv("KYTY_SHADER_PREFETCH_THREADS"); value != nullptr && *value != '\0')
				p.gentle_threads = threads = std::clamp(static_cast<uint32_t>(std::strtoul(value, nullptr, 10)), 1u, 64u);
			// (The release's play orders the work alone: it names most of the game's programs, translated on the gentle
			// threads as without it.)
			p.recorded_groups = from_release ? 0
			                                 : static_cast<size_t>(std::ranges::count_if(p.groups, [](const auto& group) {
				                                   return group->recorded != UINT32_MAX;
			                                   }));
			PipelineCacheLog("Shader prefetch: {} programs ({} inputs, {} of them recorded play's; {} recorded first) to "
			                 "translate on {} threads ({} after the recorded ones), loaded in {} ms",
			                 p.groups.size(), p.inputs.records.size(), added, ranked, threads, p.gentle_threads,
			                 std::chrono::duration_cast<std::chrono::milliseconds>(std::chrono::steady_clock::now() - begin).count());
			p.from_release = from_release;
			p.workers      = threads;
			if (PlayThreads() != 0)
				PipelineCacheLog("[prefetch-juego] KYTY_PREFETCH_JUEGO={}: once a world is played, the programs not recorded "
				                 "here ({} of {}) go on {} of the {} threads, lowest priority, off the render thread's core{}",
				                 PlayThreads(), p.groups.size() - p.recorded_groups, p.groups.size(), PlayThreads(), threads,
				                 from_release ? " (not now: the release's play orders it, a new install)" : "");
			p.ready.store(true, std::memory_order_release);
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
	// (ds-pc-port47) Every logical CPU of the PC (was CPUs - 12, at most half: 16 of 32).
	static uint32_t SpareThreads() {
		return std::clamp(LocalPlatform::AllCpus(), 1u, 64u);
	}

	// A recorded record's place in the prefetch's order: the oldest and the newest alternately (0, n-1, 1, n-2, ...).
	static uint32_t RecordedRank(uint32_t index, uint32_t count) {
		return index <= (count - 1) / 2 ? 2 * index : 2 * (count - 1 - index) + 1;
	}

	// (prefetch-juego) KYTY_PREFETCH_JUEGO: how many prefetch workers go on once the first world is loaded (ShaderGate::passed)
	// and this PC's recorded programs are all handed out (0: all of them, as before). Default: 1 per 6 CPUs on a PC of 12
	// CPUs or fewer (simulated ones count: KYTY_SIM_CPUS), 0 above. Why (logs 20261202-052536-635 / -050848-181, 12
	// simulated CPUs): the prefetch translated 13,168 programs on 12 threads for 20-24 s, "shaders de fondo" 7,400-10,250
	// ms of CPU a second, the process at 97-98 % of the 12; met in play, the render thread took 33-36 ms of CPU a frame
	// (15 once the prefetch was done) and 230 frames over 25 ms in 40 s; the game took over 0 of those programs in both
	// sessions (29 in a long 32-CPU session: places played later). The warmup holds what play needs first (the recorded
	// play: "0 records left to the shader prefetch"), so the rest can wait: the stopped workers end, the others run at the
	// lowest priority off the render thread's core. A program play meets meanwhile: translated by the render thread as
	// without a prefetch (Pending), or waited for (Running, its worker raised) - as before. Not for a new install
	// (the release's play orders the prefetch: what the game needs next) nor for the recorded groups (all threads).
	static uint32_t PlayThreads() {
		static const uint32_t n = [] {
			if (const char* value = std::getenv("KYTY_PREFETCH_JUEGO"); value != nullptr && *value != '\0')
				return std::min(static_cast<uint32_t>(std::strtoul(value, nullptr, 10)), 64u);
			const uint32_t cpus = LocalPlatform::AllCpus();
			return cpus <= 12 ? std::max(1u, cpus / 6) : 0u;
		}();
		return n;
	}
	static uint64_t RenderCoreMask() {
		if (const uint64_t core = Nucleo::g_core_pub.load(std::memory_order_relaxed); core != 0) return core;
		const int ideal = VpRender::g_ideal_cpu.load(std::memory_order_relaxed);
		return ideal >= 0 && ideal < 64 ? LocalPlatform::CoreMaskOfCpu(static_cast<uint32_t>(ideal)) : 0;
	}

	void PrefetchWork(uint32_t worker) {
		LocalPlatform::SetThreadName("Kyty.Prefetch");
		LocalPlatform::MakeShaderWorkerThread(); // (ds-pc-port47: every CPU)
		auto&          p    = *prefetch;
		const uint32_t play = p.from_release ? 0 : PlayThreads();
		bool           gentle = false; // (prefetch-juego: lowest priority, off the render thread's core)
		while (!p.stop.load(std::memory_order_relaxed)) {
			// (prefetch-juego) A world is played and the recorded programs are handed out: `play` workers go on.
			if (play != 0 && ShaderGate::passed.load(std::memory_order_relaxed) &&
			    p.next.load(std::memory_order_relaxed) >= p.recorded_groups) {
				if (worker >= play) {
					if (p.play_paused.fetch_add(1, std::memory_order_relaxed) == 0) {
						PipelineCacheLog("[prefetch-juego] world played: {} prefetch workers stop, {} go on ({} of {} programs "
						                 "handed out, {} ms after the prefetch's start)",
						                 p.workers > play ? p.workers - play : 0, play,
						                 std::min(p.next.load(std::memory_order_relaxed), p.groups.size()), p.groups.size(),
						                 std::chrono::duration_cast<std::chrono::milliseconds>(std::chrono::steady_clock::now() - p.started).count());
						if (PrefetchReleaseInputs()) PipelineCacheLog("{}", ReleasedSummary(p)); // (ram8)
					}
					break;
				}
				if (!gentle) {
					gentle = true;
					LocalPlatform::ShaderWorkerOffCores(RenderCoreMask());
				}
			}
			// The recorded programs after those the game met first.
			if (auto* group = p.Followed()) {
				if (RunGroup(p, *group)) p.followed.fetch_add(1, std::memory_order_relaxed);
				continue;
			}
			if (worker >= p.gentle_threads && p.next.load(std::memory_order_relaxed) >= p.recorded_groups) break;
			if (WaitForMemory(p)) continue; // (a program play just met first)
			const size_t n = p.next.fetch_add(1, std::memory_order_relaxed);
			if (n >= p.groups.size()) break;
			(void)RunGroup(p, *p.groups[n]);
			if (gentle) LocalPlatform::ShaderWorkerOffCores(0); // (a wait of the render's raised it: lowest again, its CPUs kept)
			if (p.finished.fetch_add(1, std::memory_order_relaxed) + 1 == p.groups.size()) {
				PipelineCacheLog("Shader prefetch: all {} programs translated, {} MiB of SPIR-V ({} MiB compressed), {} ms "
				                 "after its start ({} from the disk store)",
				                 p.groups.size(), p.spirv_bytes.load(std::memory_order_relaxed) >> 20u,
				                 p.spill_end.load(std::memory_order_relaxed) >> 20u,
				                 std::chrono::duration_cast<std::chrono::milliseconds>(std::chrono::steady_clock::now() - p.started).count(),
				                 p.disk_hits.load(std::memory_order_relaxed));
				if (p.disk != nullptr) PipelineCacheLog("[spirv-disk] {}", p.disk->Summary(p.disk_hits.load(std::memory_order_relaxed)));
				ShaderGate::prefetch_running.store(false, std::memory_order_release);
				// (ram8) With KYTY_PREFETCH_SOLTAR each group's words went as it was done: the rest (programs the game
				// translated itself) stays, as a FollowWork helper may still be translating a group of its own, reading its
				// records: the outer vector freed under it was a use after free.
				if (PrefetchReleaseInputs())
					PipelineCacheLog("{}", ReleasedSummary(p));
				else
					std::vector<std::vector<uint32_t>>().swap(p.inputs.records); // no longer read
				const auto mib = [&](PrefetchMemoryPart part) { return p.memory[part].load(std::memory_order_relaxed) >> 20u; };
				PipelineCacheLog("Shader prefetch memory (MiB): plan values {} memory infos {} other {} info {}, modules info {} "
				                 "table plans {} read plans {} bindings {} specializations {}, groups {}",
				                 mib(MemPlanValues), mib(MemPlanMemoryInfo), mib(MemPlanOther), mib(MemPlanInfo), mib(MemModuleInfo),
				                 mib(MemModuleTable), mib(MemModuleBda), mib(MemModuleBindings), mib(MemModuleSpecialization),
				                 mib(MemGroup));
				PipelineCacheLog("Shader prefetch: {} plans in the temporary file ({} MiB compressed), {} reloaded differently",
				                 p.spilled_plans.load(std::memory_order_relaxed),
				                 p.spilled_plan_bytes.load(std::memory_order_relaxed) >> 20u,
				                 p.spill_verify_failures.load(std::memory_order_relaxed));
				Libs::Trim::AfterShaderPrefetch(); // (recorte1: KYTY_TRIM=1, the heap pass on its own thread)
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
			// (As the RAM guard counts it: simulated with KYTY_SIMULATE_RAM_MB; held too while it reports critical
			// pressure, the commit headroom included.)
			const uint64_t available = RamGuard::AvailablePhysical();
			if ((available == 0 || available >= minimum) && RamGuard::PressureLevel() < RamGuard::Critical) break;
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
		const auto self = LocalPlatform::ThreadId();
		group.worker.store(self, std::memory_order_release);
		PrefetchTranslate(group);
		if (PrefetchReleaseInputs()) // (ram8: read no more)
			for (const auto index: group.records) ReleaseInput(p, index, false);
		AddGroupMemory(p, group);
		SpillPlan(p, group);
		group.state.store(Prefetch::Done, std::memory_order_release);
		group.state.notify_all();
		// (ds-pc-port44) Raised while the render thread waited for this group (PrefetchedGroup): background again.
		if (group.boosted.exchange(false, std::memory_order_acq_rel)) LocalPlatform::SetThreadNormalPriority(self, false);
		return true;
	}

	// A helper of the prefetch: idle but for the windows of programs play just met (Follow), which it translates beside
	// the workers (each busy with a program of its own, up to ~100 ms) and the render thread meeting them.
	void FollowWork() {
		LocalPlatform::SetThreadName("Kyty.Follow");
		LocalPlatform::MakeShaderWorkerThread(); // (ds-pc-port47: every CPU)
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

	// (ram8) KYTY_PREFETCH_SOLTAR (default on; 0: as before): the words of the prefetch's input records (each one a
	// shader's whole code and its specialization: ~4.6 KB, the recording's mean, 41 MiB for its 9,357) let go as soon as
	// nothing reads them, not when the last group is done. Only a group's translation reads them (DiskKey and
	// PrefetchTranslate, on the thread that runs the group), so they go: at the start, those of no group (programs the
	// warmup holds, records that do not read) and those of groups the disk store holds (their key taken first: such a
	// group is loaded, never translated); after each run, the group's own. Before, they stayed until every group was done,
	// which a 16 GB PC never saw: its prefetch waits for free memory (WaitForMemory) for the rest of the session (log
	// 20261202-075631: 34,982 inputs, no "all ... translated" line), ~150 MiB of the C++ heap held to the exit.
	static bool PrefetchReleaseInputs() {
		static const bool on = [] {
			const char* value = std::getenv("KYTY_PREFETCH_SOLTAR");
			return value != nullptr && std::string_view(value) == "1"; // (mem28) como el 28/11 (99125876c): APAGADO por defecto, =1 lo enciende
		}();
		return on;
	}
	// Record `index`'s words let go (by the thread that owns them: the loader before `ready`, then the group's runner).
	static void ReleaseInput(Prefetch& p, uint32_t index, bool at_start) {
		auto& words = p.inputs.records[index];
		if (words.capacity() == 0) return;
		const uint64_t bytes = words.capacity() * sizeof(uint32_t);
		std::vector<uint32_t>().swap(words);
		p.released_records.fetch_add(1, std::memory_order_relaxed);
		p.released_bytes.fetch_add(bytes, std::memory_order_relaxed);
		if (at_start) p.released_start_bytes.fetch_add(bytes, std::memory_order_relaxed);
	}
	// The loader thread, before the workers start: records of no group, and those of the groups the disk store holds.
	void ReleaseInputsAtStart(Prefetch& p) {
		const auto begin = std::chrono::steady_clock::now();
		std::vector<uint8_t> grouped(p.inputs.records.size(), 0);
		size_t               on_disk = 0;
		for (auto& group: p.groups) {
			for (const auto index: group->records) grouped[index] = 1;
			if (p.disk == nullptr) continue;
			group->disk_key     = DiskKey(p, *group);
			group->disk_key_set = true;
			if (!p.disk->Contains(group->disk_key)) continue;
			for (const auto index: group->records) ReleaseInput(p, index, true);
			group->inputs_released = true;
			on_disk++;
		}
		size_t loose = 0;
		for (uint32_t i = 0; i < grouped.size(); ++i)
			if (grouped[i] == 0 && p.inputs.records[i].capacity() != 0) {
				ReleaseInput(p, i, true);
				loose++;
			}
		PipelineCacheLog("[prefetch-soltar] ON (KYTY_PREFETCH_SOLTAR=0 lo apaga): {} MiB soltados al empezar ({} registros: {} "
		                 "programas en el disco spirv, {} sueltos); {} ms",
		                 p.released_start_bytes.load(std::memory_order_relaxed) >> 20u,
		                 p.released_records.load(std::memory_order_relaxed), on_disk, loose,
		                 std::chrono::duration_cast<std::chrono::milliseconds>(std::chrono::steady_clock::now() - begin).count());
	}
	static std::string ReleasedSummary(const Prefetch& p) {
		return fmt::format("[prefetch-soltar] {} MiB soltados en total ({} al empezar, {} registros); {} programas no "
		                   "traducidos (registro del disco malo: los traduce el juego)",
		                   p.released_bytes.load(std::memory_order_relaxed) >> 20u,
		                   p.released_start_bytes.load(std::memory_order_relaxed) >> 20u,
		                   p.released_records.load(std::memory_order_relaxed),
		                   p.released_untranslated.load(std::memory_order_relaxed));
	}

	// The group's plan to the scratch file (KYTY_PLAN_SPILL=0 keeps it in memory): 20K plans were ~2.5 GB of RAM.
	static bool PlanSpillEnabled() {
		static const bool enabled = [] {
			const char* value = std::getenv("KYTY_PLAN_SPILL");
			return value == nullptr || std::string_view(value) != "0";
		}();
		return enabled;
	}
	void SpillPlan(Prefetch& p, Prefetch::Group& group) {
		if (!group.plan || !PlanSpillEnabled()) return;
		std::vector<uint8_t> bytes;
		if (!ResourcePlanSerial::Save(*group.plan, bytes) || bytes.size() > UINT32_MAX) return;
		static const bool verify = std::getenv("KYTY_PLAN_SPILL_VERIFY") != nullptr;
		if (verify) {
			ShaderRecompiler::IR::ResourcePlan loaded;
			std::vector<uint8_t>               again;
			bool                               linear = false;
			const bool                         reloaded = ResourcePlanSerial::Load(bytes, loaded, &linear);
			loaded.linear_srt                           = group.plan->linear_srt;
			if (!reloaded || linear != (group.plan->linear_srt != nullptr) || !ResourcePlanSerial::Save(loaded, again) ||
			    again != bytes) {
				if (p.spill_verify_failures.fetch_add(1, std::memory_order_relaxed) < 20)
					PipelineCacheLog("Shader prefetch: plan of 0x{:016x} reloads differently", group.plan->shader_hash);
				return;
			}
		}
		const auto packed = ZstdPack(bytes.data(), bytes.size());
		if (packed.empty()) return;
		const auto packed_size = packed.size();
		const auto offset      = p.spill_end.fetch_add(packed_size, std::memory_order_relaxed);
		if (!LocalPlatform::WriteScratchFile(p.spill, offset, packed.data(), packed_size)) return;
		group.plan_offset = offset;
		group.plan_bytes  = static_cast<uint32_t>(packed_size);
		group.plan_raw    = static_cast<uint32_t>(bytes.size());
		group.plan_linear = std::move(group.plan->linear_srt); // (made from the plan alone: no reference into it)
		group.plan.reset();
		p.spilled_plans.fetch_add(1, std::memory_order_relaxed);
		p.spilled_plan_bytes.fetch_add(packed_size, std::memory_order_relaxed);
	}
	// The plan SpillPlan wrote, back in the group (render thread, the group taken over); false when it cannot be read.
	bool LoadSpilledPlan(Prefetch::Group& group) {
		if (group.plan || group.plan_bytes == 0) return group.plan != nullptr;
		const auto begin = std::chrono::steady_clock::now();
		std::vector<char>    packed(group.plan_bytes);
		std::vector<uint8_t> bytes(group.plan_raw);
		if (!LocalPlatform::ReadScratchFile(prefetch->spill, group.plan_offset, packed.data(), packed.size()) ||
		    !ZstdUnpack(packed, bytes.data(), bytes.size()))
			return false;
		const auto read = std::chrono::steady_clock::now();
		ShaderRecompiler::IR::ResourcePlan plan;
		bool                               linear = false;
		if (!ResourcePlanSerial::Load(bytes, plan, &linear)) return false;
		const auto values = std::chrono::steady_clock::now();
		if (linear != (group.plan_linear != nullptr)) return false;
		plan.linear_srt = std::move(group.plan_linear);
		group.plan      = std::make_unique<ShaderRecompiler::IR::ResourcePlan>(std::move(plan));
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
	// (ds-pc-port37) The group's key in the disk store: its input records, in order (the code, the specialization, the
	// options: what TranslateProgram and CompileProgram read).
	uint64_t DiskKey(const Prefetch& p, const Prefetch::Group& group) const {
		uint64_t h = 0x6b79747973707631ull; // (chained: each record's words seeded with the hash so far, and its length)
		bool rtq2 = false;
		bool onda3 = false;
		for (const auto index: group.records) {
			const auto& words = p.inputs.records[index];
			h = XXH3_64bits_withSeed(words.data(), words.size() * sizeof(uint32_t), h ^ (static_cast<uint64_t>(words.size()) << 32u));
			// (rtq2) With the IBL patch on, the group holding the IBL's code is keyed apart: its patched translation is
			// made and stored beside the unpatched one (which stays for the patch off).
			if (!rtq2 && ShaderRecompiler::Rtq2Patch::IblOn())
				rtq2 = ShaderRecompiler::Rtq2Patch::HoldsIblSignature({words.data(), words.size()});
			// (onda3) Same for the TAA patch (KYTY_ONDA_JUEGO=1).
			if (!onda3 && ShaderRecompiler::Rtq2Patch::TaaOn())
				onda3 = ShaderRecompiler::Rtq2Patch::HoldsTaaSignature({words.data(), words.size()});
		}
		if (onda3) h ^= 0x6f6e646133544141ull;
		return rtq2 ? h ^ 0x7274713249424c31ull : h;
	}

	// The group from the disk store: its plan and modules (their SPIR-V into the scratch file, as a translation's).
	// (spirv-disk2) `payload`: the record Find gave; false when it does not load (the caller forgets it).
	bool LoadFromDisk(Prefetch& p, Prefetch::Group& group, const std::vector<uint8_t>& payload) {
		size_t     at   = 0;
		const auto take = [&](void* out, size_t n) {
			if (at + n > payload.size()) return false;
			std::memcpy(out, payload.data() + at, n);
			at += n;
			return true;
		};
		uint32_t plan_packed = 0, plan_raw = 0, count = 0;
		if (!take(&plan_packed, 4) || !take(&plan_raw, 4) || at + plan_packed > payload.size()) return false;
		std::optional<ShaderRecompiler::IR::ResourcePlan> plan;
		if (plan_raw != 0) {
			std::vector<uint8_t> raw(plan_raw);
			if (!ZstdUnpack({reinterpret_cast<const char*>(payload.data() + at), plan_packed}, raw.data(), raw.size())) return false;
			plan.emplace();
			if (!ResourcePlanSerial::Load(raw, *plan)) return false;
		}
		at += plan_packed;
		if (!take(&count, 4) || count > 4096) return false;
		std::vector<PrefetchedModule> modules;
		modules.reserve(count);
		for (uint32_t i = 0; i < count; i++) {
			uint32_t meta = 0, stored = 0;
			uint64_t words = 0, spirv_hash = 0;
			uint8_t  compressed = 0;
			if (!take(&meta, 4) || at + meta > payload.size()) return false;
			PrefetchedModule m;
			if (!ResourcePlanSerial::LoadModule({payload.data() + at, meta}, m.specialization, m.program)) return false;
			at += meta;
			if (!take(&words, 8) || !take(&stored, 4) || !take(&compressed, 1) || !take(&spirv_hash, 8) || at + stored > payload.size())
				return false;
			const auto offset = p.spill_end.fetch_add(stored, std::memory_order_relaxed);
			if (!LocalPlatform::WriteScratchFile(p.spill, offset, payload.data() + at, stored)) return false;
			at += stored;
			p.spirv_bytes.fetch_add(words * sizeof(uint32_t), std::memory_order_relaxed);
			m.spirv_offset = offset;
			m.spirv_words  = static_cast<size_t>(words);
			m.spirv_bytes  = compressed != 0 ? stored : 0;
			m.spirv_hash   = spirv_hash;
			modules.push_back(std::move(m));
		}
		if (at != payload.size()) return false;
		if (plan) group.plan = std::make_unique<ShaderRecompiler::IR::ResourcePlan>(std::move(*plan)); // (up1120)
		group.modules = std::move(modules);
		const auto hits = p.disk_hits.fetch_add(1, std::memory_order_relaxed) + 1;
		if (hits == 1 || hits % 5000 == 0) PipelineCacheLog("Shader prefetch: {} programs taken from the disk store", hits);
		return true;
	}

	void PrefetchTranslate(Prefetch::Group& group) {
		auto& p = *prefetch;
		const uint64_t disk_key = p.disk == nullptr ? 0 : group.disk_key_set ? group.disk_key : DiskKey(p, group);
		if (p.disk != nullptr) {
			std::vector<uint8_t> payload;
			if (p.disk->Find(disk_key, payload)) {
				if (LoadFromDisk(p, group, payload)) return;
				p.disk->Forget(disk_key); // (spirv-disk2: a record that does not load is translated and stored again)
			}
		}
		// (ram8) Its inputs let go (the disk store held it): nothing to translate here, nothing stored (an empty group
		// would be). The game translates it when it meets it (no plan: PrefetchedGroup leaves it to Get), as one the
		// prefetch had not reached. A record of no bytes marks the key: the next start's Open forgets the bad record, so
		// the group keeps its inputs, is translated and stored again.
		if (group.inputs_released) {
			if (p.disk != nullptr) p.disk->Add(disk_key, {});
			const auto n = p.released_untranslated.fetch_add(1, std::memory_order_relaxed) + 1;
			if (n <= 8) PipelineCacheLog("[prefetch-soltar] 0x{:016x}: its disk record did not load, left to the game", group.key.hash);
			return;
		}
		// (ds-pc-port37) Each module's stored SPIR-V bytes, for the disk store.
		std::vector<std::vector<char>> stored_spirv;
		bool                           storable = p.disk != nullptr;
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
					    ShaderRecompiler::IR::ExtractResourcePlan(translated.program));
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
				if (!LocalPlatform::WriteScratchFile(p.spill, offset, data, stored)) {
					storable = false;
					continue;
				}
				if (storable) stored_spirv.emplace_back(static_cast<const char*>(data), static_cast<const char*>(data) + stored);
				group.modules.push_back({std::move(record.specialization), std::move(result.program).TakeCompiledInfo(),
				                         offset, result.spirv.size(), compressed ? stored : 0,
				                         XXH3_64bits(result.spirv.data(), bytes)});
				ShaderRecompiler::RecycleSpirv(std::move(result.spirv));
			} catch (const Common::RecoverableExit&) {
			}
		}
		if (!storable || stored_spirv.size() != group.modules.size()) return;
		// The group into the disk store: [plan packed size][plan raw size][plan], [modules], each [meta size][meta]
		// [SPIR-V words][stored size][compressed][SPIR-V XXH3][stored bytes].
		std::vector<uint8_t> payload;
		const auto put = [&](const void* data, size_t n) {
			const auto* b = static_cast<const uint8_t*>(data);
			payload.insert(payload.end(), b, b + n);
		};
		std::vector<uint8_t> plan_raw;
		if (group.plan && !ResourcePlanSerial::Save(*group.plan, plan_raw)) return;
		std::vector<char> plan_packed;
		if (!plan_raw.empty()) {
			const auto packed = ZstdPack(plan_raw.data(), plan_raw.size());
			if (packed.empty()) return;
			plan_packed.assign(packed.begin(), packed.end());
		}
		const uint32_t pp = static_cast<uint32_t>(plan_packed.size()), pr = static_cast<uint32_t>(plan_raw.size());
		put(&pp, 4);
		put(&pr, 4);
		put(plan_packed.data(), plan_packed.size());
		const uint32_t count = static_cast<uint32_t>(group.modules.size());
		put(&count, 4);
		for (size_t i = 0; i < group.modules.size(); i++) {
			const auto&          m = group.modules[i];
			std::vector<uint8_t> meta;
			if (!ResourcePlanSerial::SaveModule(m.specialization, m.program, meta)) return;
			const uint32_t ml = static_cast<uint32_t>(meta.size());
			const uint64_t words = m.spirv_words;
			const uint32_t st = static_cast<uint32_t>(stored_spirv[i].size());
			const uint8_t  cz = m.spirv_bytes != 0 ? 1 : 0;
			put(&ml, 4);
			put(meta.data(), meta.size());
			put(&words, 8);
			put(&st, 4);
			put(&cz, 1);
			put(&m.spirv_hash, 8);
			put(stored_spirv[i].data(), stored_spirv[i].size());
		}
		p.disk->Add(disk_key, std::move(payload)); // (spirv-disk2: queued; the writer thread writes it)
		p.disk_stored.fetch_add(1, std::memory_order_relaxed);
	}

	// The prefetched translation of the program `lookup_key` names, met for the first time: taken over
	// once done (waiting for it when a worker translates it now), else null and left to the caller.
	Prefetch::Group* PrefetchedGroup(const ShaderParams& params) {
		if (prefetch == nullptr || !prefetch->ready.load(std::memory_order_acquire)) return nullptr;
		const auto found = prefetch->index.find(lookup_key);
		if (found == prefetch->index.end()) return nullptr;
		auto& group = *found->second;
		prefetch->Follow(group.first_record);
		auto state = group.state.load(std::memory_order_acquire);
		if (state == Prefetch::Pending &&
		    group.state.compare_exchange_strong(state, Prefetch::Taken, std::memory_order_acq_rel)) {
			prefetch->claimed++;
			return nullptr;
		}
		// (ds-pc-port44) The 11-01 log's dispatch.program=870 ms (translate_us=3201: not its own translation): the render
		// thread waited here for a prefetch worker translating this program at below-normal priority, time-sliced
		// against the warmup's and the driver's compile threads. The worker at normal priority for the wait.
		if (state == Prefetch::Running && !group.boosted.exchange(true, std::memory_order_acq_rel))
			LocalPlatform::SetThreadNormalPriority(group.worker.load(std::memory_order_acquire), true);
		for (; state == Prefetch::Running; state = group.state.load(std::memory_order_acquire))
			group.state.wait(Prefetch::Running, std::memory_order_acquire);
		if (state != Prefetch::Done || group.source != SourceDigest(params.code, params.back_code) || !LoadSpilledPlan(group))
			return nullptr;
		group.state.store(Prefetch::Taken, std::memory_order_relaxed);
		prefetch->adopted++;
		return &group;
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
		(void)ShaderRecompiler::IR::PortableFormats(source.resource_plan->info, compiled);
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
		if (const auto stored = CreateModuleInPlace(options, *module)) {
			source.permutations.push_back(
			    ModulePermutation(options, {}, std::move(module->program), std::move(specialization), stored));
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
		if (InlineKeyCheck()) NoteInlineSpirv(module, spirv);
		if (ModuleSpirvHashesRecorded()) {
			NotePipelineKeyModule(module, options.shader_hash, XXH3_64bits(spirv.data(), spirv.size() * sizeof(uint32_t)),
			                      spirv.size() * sizeof(uint32_t));
		}
		if (!stored) SetVulkanObjectNameF(device, module, "Kyty.Shader.{}[0x{:016x}]", stage_name, options.shader_hash);
		return module;
	}

	// CreateModule for a prefetched module: a stored module of its SPIR-V where the prefetch's file has it (no copy), or
	// null (the store is off; the SPIR-V validated, dumped or checked here).
	vk::ShaderModule CreateModuleInPlace(const ShaderRecompiler::CompileOptions& options, const PrefetchedModule& prefetched) {
		if (Config::ShaderValidationEnabled() || Config::GraphicsDebugDumpEnabled() || DumpWanted(options.shader_hash) ||
		    InlineKeyCheck() || prefetched.spirv_words > UINT32_MAX)
			return nullptr;
		const auto bytes  = prefetched.spirv_words * sizeof(uint32_t);
		const auto module = ModuleStore::AddFrom(
		    prefetch->spill, prefetched.spirv_offset,
		    static_cast<uint32_t>(prefetched.spirv_bytes != 0 ? prefetched.spirv_bytes : bytes),
		    static_cast<uint32_t>(prefetched.spirv_words), prefetched.spirv_bytes != 0);
		if (module == nullptr) return nullptr;
		prefetch->spill_in_store.store(true, std::memory_order_relaxed);
		if (SlowLog::Threshold() > 0.0) {
			std::printf("MODULE %s hash=0x%016llx spirv=%016llx\n", StageName(options.stage),
			            static_cast<unsigned long long>(options.shader_hash),
			            static_cast<unsigned long long>(prefetched.spirv_hash));
		}
		LiveCounters::g_shader_modules.fetch_add(1, std::memory_order_relaxed);
		if (ModuleSpirvHashesRecorded()) NotePipelineKeyModule(module, options.shader_hash, prefetched.spirv_hash, bytes);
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

	template <typename InputInfo>
	// `table_mode`: the permutation compiled in table mode (ShaderRecompiler::IR::EnterTableMode), empty
	// when the program does not allow it.
	ShaderProgram Get(const ShaderParams& params, InputInfo& input_info,
	                  uint32_t& push_data_cursor, bool table_mode = false, uint32_t table_portable = 0) {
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
		DrenaPlanesMt(); // (mt: planes que soltaron los traductores; sin traductores, una carga atomica)
		lookup_key.stage           = stage;
		lookup_key.hash            = params.hash;
		lookup_key.user_data_count = static_cast<uint32_t>(params.user_data.size());
		lookup_key.code_size       = static_cast<uint32_t>(params.code.size());
		BuildStageStaticKey(input_info, lookup_key.static_state);
		auto                                         entry = programs.find(lookup_key);
		if (entry != programs.end() && !entry->second.warm_code.empty()) {
			if (!std::ranges::equal(params.code, entry->second.warm_code) ||
			    !std::ranges::equal(params.back_code, entry->second.warm_back_code)) {
				std::erase_if(by_program, [&](const auto& item) { return item.second.first == &entry->second; });
				ForgetPlanLoads(entry->second);
				if (mt_indice != nullptr) mt_indice->Retirar(lookup_key); // (mt: fuera del indice; nodos con EBR)
				// (A warmup beside the game may be making pipelines of its permutations: kept until it is done.)
				if (warming) {
					retired.push_back(programs.extract(entry));
				} else if (mt_indice != nullptr) {
					// (mt) Un traductor puede tener en la mano un puntero a uno de sus programas: la entrada (y sus
					// modulos) se destruye cuando ninguna seccion anterior siga abierta (MtRecoger).
					mt_borrados.emplace_back(programs.extract(entry), TexMt::Retirar());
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
		if (entry != programs.end()) EnsurePlan(entry->second);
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
			const auto& buffers  = entry->second.resource_plan->info.buffers;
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
			(void)ShaderRecompiler::IR::TableIndirectForm(table_specialization, &resources.images);
		};
		if (entry != programs.end()) {
			const ShaderRecompiler::IR::ResourceSpecialization* borrowed_specialization = nullptr;
			if (!ReportMaterialization(label, stage, params.hash, report,
			                           ShaderRecompiler::IR::MaterializeResources(
			                               *entry->second.resource_plan, runtime, resources, specialization,
			                               &report, &entry->second.specialization_guard, &borrowed_specialization)))
				return {};
			if (table_mode) table_form(borrowed_specialization ? *borrowed_specialization : specialization);
			const auto& active_specialization =
			    table_mode ? table_specialization : borrowed_specialization ? *borrowed_specialization : specialization;
			const auto compatible_push_data = [&](const Permutation& candidate) {
				const auto& layout = candidate.program.bindings;
				return layout.push_data_start_dword == ShaderRecompiler::IR::PushData::StartFor(
				    push_data_cursor, layout.ShaderDataDwords());
			};
			// (tiron11) The hash first: a full compare (vectors of buffers and images) only where it matches.
			// 20261120-020146, the 237.7 ms frame: ProgramCache::Get<Compute> 9% of the render thread's samples in
			// ResourceSpecialization::operator== (and 5-5-3% in the 276.2 ms one, through GetGraphicsPrograms).
			const uint64_t wanted_hash = Tiron11On() ? SpecializationHash(active_specialization) : 0;
			const auto find_permutation = [&] { return std::ranges::find_if(
			        entry->second.permutations, [&](const Permutation& candidate) {
				        if (candidate.table_mode != table_mode || !compatible_push_data(candidate)) return false;
				        if (wanted_hash != 0) {
					        if (candidate.spec_hash == 0) candidate.spec_hash = SpecializationHash(candidate.specialization);
					        if (candidate.spec_hash != wanted_hash) return false;
				        }
				        return candidate.specialization == active_specialization;
			        }); };
			// A borrowed specialization comes from the guard: the permutation it
			// selected under the same publication is still the right one.
			auto& source = entry->second;
			if (!table_mode && borrowed_specialization && source.guarded_permutation &&
			    source.guarded_publication == source.specialization_guard.publication &&
			    compatible_push_data(*source.guarded_permutation)) {
				const auto* selected = source.guarded_permutation;
				publish_stage(selected->program);
				selected->program.bindings.AdvancePushData(push_data_cursor);
				MtPublica(entry->second, *selected);
				return selected->handle;
			}
			if (const auto permutation = find_permutation();
			    permutation != entry->second.permutations.end()) {
				if (!permutation->handle) return {}; // table mode refused
				// Only a borrowed result certifies this exact guard publication.
				// An ineligible reference transaction must not relabel an old guard.
				if (borrowed_specialization && !table_mode) {
					source.guarded_permutation = &*permutation;
					source.guarded_publication = source.specialization_guard.publication;
				}
				publish_stage(permutation->program);
				permutation->program.bindings.AdvancePushData(push_data_cursor);
				MtPublica(entry->second, *permutation);
				return permutation->handle;
			}
			if (borrowed_specialization) specialization = *borrowed_specialization;
		}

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
			auto& jobs  = entry->second.table_jobs;
			auto  found = std::ranges::find_if(jobs, [&](const auto& job) {
				return job->push_data_cursor == push_data_cursor && job->specialization == table_specialization;
			});
			// (TABLA-PRECARGA) Its translation started at start-up from the recording: taken as this draw's job.
			if (found == jobs.end()) {
				if (auto seed = TakeTableSeed(stage, params, lookup_key.static_state, push_data_cursor, table_specialization)) {
					jobs.push_back(std::move(seed));
					found = jobs.end() - 1;
				}
			}
			if (found == jobs.end()) {
				auto job              = std::make_shared<TableJob>();
				job->specialization   = table_specialization;
				job->push_data_cursor = push_data_cursor;
				job->code.assign(params.code.begin(), params.code.end());
				job->back_code.assign(params.back_code.begin(), params.back_code.end());
				job->user_data         = params.user_data;
				job->options           = options;
				job->options.table_mode = true;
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
				push_job([job, device = device] {
					try {
						Common::RecoverableExitScope recoverable;
						auto translated = ShaderRecompiler::TranslateProgram(job->code, job->options);
						job->result     = ShaderRecompiler::CompileProgram(std::move(translated), job->options,
						                                                   job->specialization, job->push_data_cursor);
						job->module     = CreateModule(device, job->options, job->result->spirv);
						job->info       = TakeOnWorker(*job->result);
					} catch (const Common::RecoverableExit& refused) {
						job->refused = refused.message;
					}
					job->done.store(true, std::memory_order_release);
				});
				table_pending = true;
				table_waiting = std::shared_ptr<const std::atomic<bool>>(job, &job->done);
				return {};
			}
			const auto job = *found;
			if (!job->done.load(std::memory_order_acquire)) {
				table_pending = true;
				table_waiting = std::shared_ptr<const std::atomic<bool>>(job, &job->done);
				return {};
			}
			jobs.erase(found);
			Permutation permutation {.specialization = table_specialization, .table_mode = true};
			if (job->result) {
				const ShaderParams job_params {.code = job->code, .user_data = job->user_data, .hash = params.hash,
				                               .back_code = job->back_code};
				permutation = FinishPermutation(job_params, job->options, *job->result, std::move(job->info),
				                                ShaderRecompiler::IR::ResourceSpecialization {table_specialization},
				                                job->module);
				permutation.table_mode = true;
				RecordTableJob(*job, lookup_key.static_state); // (TABLA-PRECARGA)
			} else {
				static std::atomic<uint32_t> reports {0};
				if (reports.fetch_add(1, std::memory_order_relaxed) < 200)
					std::printf("Table: %s 0x%016llx: %s", label, static_cast<unsigned long long>(params.hash),
					            job->refused.c_str());
			}
			const auto& stored = entry->second.permutations.emplace_back(std::move(permutation));
			if (!stored.handle) return {};
			publish_stage(stored.program);
			stored.program.bindings.AdvancePushData(push_data_cursor);
			return stored.handle;
		}
		// A program met for the first time that the prefetch translated: its plan, materialized for
		// this draw, and its modules are taken over.
		if (entry == programs.end()) {
			if (auto* group = PrefetchedGroup(params)) {
				if (!ReportMaterialization(label, stage, params.hash, report,
				                           ShaderRecompiler::IR::MaterializeResources(*group->plan, runtime, resources,
				                                                                      specialization, &report)))
					return {};
				entry = programs.try_emplace(lookup_key, std::move(*group->plan)).first;
				entry->second.source_digest = group->source;
				entry->second.prefetched = std::move(group->modules);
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
		if (entry == programs.end() ||
		    (adopt() == nullptr && (!TakePrefetchedModules(entry->second, params) || adopt() == nullptr))) {
			// (cs-fondo, KYTY_CS_FONDO=1) A new specialization of a known compute program: translated on a compile worker
			// (log 20261204-023716-213: 7 such translations on the render thread, 38-96 ms each, front 21-68 ms; the
			// 448.8 ms frame compile=417.2 was five of them in a row). Empty meanwhile, as table mode (table_pending):
			// the caller skips the dispatch. Done: published here as the render thread would have.
			if constexpr (std::is_same_v<InputInfo, ShaderComputeInputInfo>) {
				if (normal_async && entry != programs.end() && !FrameGen::IsTaaShader(params.hash)) { // (TAA: never skipped)
					auto& jobs  = entry->second.normal_jobs;
					auto  found = std::ranges::find_if(jobs, [&](const auto& job) {
						return job->push_data_cursor == push_data_cursor && job->specialization == specialization;
					});
					if (found == jobs.end()) {
						auto job              = std::make_shared<TableJob>();
						job->specialization   = specialization;
						job->push_data_cursor = push_data_cursor;
						job->code.assign(params.code.begin(), params.code.end());
						job->back_code.assign(params.back_code.begin(), params.back_code.end());
						job->user_data          = params.user_data;
						job->options            = options;
						job->options.user_data  = job->user_data;
						job->options.back_code  = job->back_code;
						job->options.input_info = {};
						job->compute                    = input_info;
						job->options.input_info.compute = &job->compute;
						jobs.push_back(job);
						push_job([job, device = device] {
							try {
								Common::RecoverableExitScope recoverable;
								auto translated = ShaderRecompiler::TranslateProgram(job->code, job->options);
								job->result     = ShaderRecompiler::CompileProgram(std::move(translated), job->options,
								                                                   job->specialization, job->push_data_cursor);
								job->module     = CreateModule(device, job->options, job->result->spirv);
								job->info       = TakeOnWorker(*job->result);
							} catch (const Common::RecoverableExit& refused) {
								job->refused = refused.message;
							}
							job->done.store(true, std::memory_order_release);
						});
						CsFondo::g_queued.fetch_add(1, std::memory_order_relaxed);
						table_pending = true;
						table_waiting = std::shared_ptr<const std::atomic<bool>>(job, &job->done);
						return {};
					}
					const auto job = *found;
					if (!job->done.load(std::memory_order_acquire)) {
						table_pending = true;
						table_waiting = std::shared_ptr<const std::atomic<bool>>(job, &job->done);
						return {};
					}
					jobs.erase(found);
					if (job->result) {
						const ShaderParams job_params {.code = job->code, .user_data = job->user_data, .hash = params.hash,
						                               .back_code = job->back_code};
						entry->second.permutations.push_back(FinishPermutation(job_params, job->options, *job->result,
						                                                       std::move(job->info), job->specialization,
						                                                       job->module));
						CsFondo::g_done.fetch_add(1, std::memory_order_relaxed);
						render_translations++;
						goto cs_fondo_published;
					}
					// (Refused on the worker: translated here, where the refusal is handled as before.)
				}
			}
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
			// (The render thread's own waits: the slow frame lines' translate/pipeline counts.)
			std::optional<LiveCounters::ScopedUs> translate_timed;
			if (LiveCensus::g_render) {
				LiveCounters::Add(LiveCounters::Translates);
				translate_timed.emplace(LiveCounters::TranslateUs);
			}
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
			}
			// A specialization met for the first time whose formatted buffers can decode their formats at
			// run time gets the portable module (IR::PortableFormats) under its own specialization: the
			// static precompile (WarmSeeds) holds that module's pipelines, so no driver compilation holds
			// up this draw. The warmup file records the exact specialization, and the next start compiles
			// its specialized module.
			auto portable = specialization;
			if (ShaderRecompiler::IR::PortableFormats(entry->second.resource_plan->info, portable)) {
				entry->second.permutations.push_back(CompilePermutation(
				    params, options, std::move(translated), std::move(portable), push_data_cursor));
				entry->second.permutations.back().specialization = std::move(specialization);
			} else {
				entry->second.permutations.push_back(CompilePermutation(
				    params, options, std::move(translated), std::move(specialization), push_data_cursor));
			}
			render_translations++;
			render_translate_ms +=
			    std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - front_begin).count();
		}
	cs_fondo_published:
		const auto& permutation = entry->second.permutations.back();
		if (PipelineSourceLog())
			std::printf("PROGSRC %s hash=%016llx translated=%d translate_ms=%.1f ms=%.1f\n", label,
			            static_cast<unsigned long long>(params.hash), translated_here ? 1 : 0, translate_ms,
			            std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - source_begin).count());
		if (warmup.Enabled()) {
			LocalShaderWarmup::Record record;
			record.stage = stage;
			record.hash = params.hash;
			record.user_data_count = static_cast<uint32_t>(params.user_data.size());
			record.push_cursor = push_data_cursor;
			record.static_key = lookup_key.static_state;
			record.code.assign(params.code.begin(), params.code.end());
			record.back_code.assign(params.back_code.begin(), params.back_code.end());
			record.specialization = permutation.specialization;
			if constexpr (std::is_same_v<InputInfo, ShaderVertexInputInfo>) record.vertex = input_info;
			else if constexpr (std::is_same_v<InputInfo, ShaderPixelInputInfo>) record.pixel = input_info;
			else record.compute = input_info;
			const auto index = warmup.Add(record);
			if (index != LocalShaderWarmup::NoShader) recorded_programs[permutation.handle.id] = index;
		}
		publish_stage(permutation.program);
		permutation.program.bindings.AdvancePushData(push_data_cursor);

		std::array<size_t, static_cast<size_t>(ShaderType::Mesh) + 1> counts {};
		for (const auto& [key, source]: programs) {
			counts[static_cast<size_t>(key.stage)] += source.permutations.size();
		}
		// Guest geometry shaders are compiled through the host mesh stage.
		std::printf("Shaders: VS %zu | PS %zu | CS %zu | GS %zu\n",
		            counts[static_cast<size_t>(ShaderType::Vertex)],
		            counts[static_cast<size_t>(ShaderType::Pixel)],
		            counts[static_cast<size_t>(ShaderType::Compute)],
		            counts[static_cast<size_t>(ShaderType::Mesh)]);
		MtPublica(entry->second, permutation);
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
	};

	// In front of the game KYTY_SHADER_WARMUP_THREADS (default 1); beside it KYTY_SHADER_WARMUP_BACKGROUND_THREADS
	// (default SpareThreads).
	static uint32_t WarmupThreads(bool background) {
		uint32_t threads = background ? SpareThreads() : 1;
		if (background && Tiron6::On()) threads = Tiron6::Threads(threads, LocalPlatform::AvailablePhysicalMemory()); // (tiron6)
		const char* name = background ? "KYTY_SHADER_WARMUP_BACKGROUND_THREADS" : "KYTY_SHADER_WARMUP_THREADS";
		if (const char* value = std::getenv(name); value && *value) {
			const auto end    = value + std::strlen(value);
			const auto parsed = std::from_chars(value, end, threads);
			if (parsed.ec != std::errc {} || parsed.ptr != end || threads == 0 || threads > 64)
				threads = background ? SpareThreads() : 1;
		}
		return threads;
	}

	static std::unique_ptr<WarmJob> PrepareWarmJob(vk::Device device, std::span<const uint32_t> saved) {
		auto                      job = std::make_unique<WarmJob>();
		LocalShaderWarmup::Reader reader {saved};
		if (!LocalShaderWarmup::Visit(reader, job->record) || !LocalShaderWarmup::ValidKey(job->record)) return nullptr;
		job->user_data.resize(job->record.user_data_count);
		const auto options = LocalShaderWarmup::Options(job->record, job->user_data);
		auto translated    = ShaderRecompiler::TranslateProgram(job->record.code, options);
		job->plan          = ShaderRecompiler::IR::ExtractResourcePlan(translated.program);
		if (PlanEvictionEnabled()) (void)SpillPlanBytes(job->plan, job->spilled);
		// Recorded before buffer words (or without them): the permutation the game now selects.
		ShaderRecompiler::IR::CanonicalizeSpecialization(translated.program.info, job->record.specialization);
		job->result        = ShaderRecompiler::CompileProgram(std::move(translated), options, job->record.specialization,
		                                                      job->record.push_cursor);
		job->info          = TakeOnWorker(job->result);
		job->module        = CreateModule(device, options, job->result.spirv);
		return job;
	}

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
		            bool background, const std::vector<uint8_t>* only = nullptr)
		    : device(device), records(records), jobs(records.size()), ready(records.size()), background(background),
		      only(only) {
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
				LocalPlatform::MakeShaderWorkerThread(); // (ds-pc-port47: every CPU)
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
				// (tiron1: the records asked for only; the others are taken as invalid, at once.)
				if (only == nullptr || (index < only->size() && (*only)[index] != 0))
					jobs[index] = PrepareWarmJob(device, records[index]);
				ready[index].store(1, std::memory_order_release);
				ready[index].notify_one();
			}
		}
		vk::Device                                 device;
		std::span<const std::span<const uint32_t>> records;
		std::vector<std::unique_ptr<WarmJob>>      jobs;
		std::vector<std::atomic<uint8_t>>          ready;
		bool                                       background = false;
		const std::vector<uint8_t>*                only       = nullptr; // (tiron1) the records to translate (null: all)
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
	// (KYTY_SHADER_WARMUP_BACKGROUND=0, a -Precompile run): newest first, until KYTY_SHADER_WARMUP_SECONDS or
	// KYTY_SHADER_WARMUP_TRANSLATE_SECONDS. Beside it (`background`): every record in WarmOrder, each registered under
	// `mutex` (the pipeline cache's) by this thread alone - a worker below normal priority holding it while the game's
	// threads kept every CPU would hold up the render thread. The game's Get may have made the program meanwhile, or
	// the permutation: a record then adds what the program lacks, of the same code only.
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
		return found != entry->second.permutations.end() ? &*found : nullptr;
	}

	// (tiron1) `only`: the records to translate (null: all); the others keep a null permutation.
	void TranslateWarmup(Common::Mutex& mutex, bool background, const std::atomic<bool>& stop,
	                     const std::vector<uint8_t>* only = nullptr) {
		const auto begin = std::chrono::steady_clock::now();
		// 0 means all recorded inputs. A caller can explicitly bound startup time.
		uint32_t budget_seconds = 0;
		if (const char* value = std::getenv("KYTY_SHADER_WARMUP_SECONDS"); value && *value) {
			const auto end = value + std::strlen(value);
			const auto parsed = std::from_chars(value, end, budget_seconds);
			if (parsed.ec != std::errc {} || parsed.ptr != end || budget_seconds > 3600) budget_seconds = 0;
		}
		// (It bounds the wait in front of the game; beside it, the warmup goes on: what it does not make, the game makes
		// where first needed.)
		if (budget_seconds && !background) warm_deadline = begin + std::chrono::seconds(budget_seconds);
		// In front of the game, the translation alone (KYTY_SHADER_WARMUP_TRANSLATE_SECONDS; 0, the default: no limit of
		// its own). 5 s of the newest records, the rest left to the shader prefetch and their pipelines to their first
		// use, cost a 16-thread desktop's tour 6 render-thread hitches of 15-127 ms.
		uint32_t translate_seconds = 0;
		if (const char* value = std::getenv("KYTY_SHADER_WARMUP_TRANSLATE_SECONDS"); value && *value) {
			const auto end    = value + std::strlen(value);
			const auto parsed = std::from_chars(value, end, translate_seconds);
			if (parsed.ec != std::errc {} || parsed.ptr != end || translate_seconds > 3600) translate_seconds = 0;
		}
		const char* only_env           = std::getenv("KYTY_SHADER_WARMUP_ONLY");
		auto        translate_deadline = background ? std::chrono::steady_clock::time_point::max() : warm_deadline;
		if (!background && translate_seconds != 0 && (only_env == nullptr || std::string_view(only_env) != "1"))
			translate_deadline = std::min(translate_deadline, begin + std::chrono::seconds(translate_seconds));
		const size_t count = warm_records.size();
		warm_permutations.assign(count, nullptr);
		warm_total.store(count, std::memory_order_relaxed);
		warm_done.store(0, std::memory_order_relaxed);
		if (background) warm_phase.store(1, std::memory_order_release);
		size_t compiled = 0, left = 0;
		const uint32_t threads = WarmupThreads(background);
		PipelineCacheLog("Shader warmup: {} threads of {} CPUs", threads, LocalPlatform::AllCpus()); // (ds-pc-port47)
		std::optional<WarmWorkers> workers;
		if (threads > 1 || background) workers.emplace(device, warm_records, threads, background, only);
		for (size_t n = 0; n < count; ++n) {
			if (stop.load(std::memory_order_relaxed) || std::chrono::steady_clock::now() >= translate_deadline) {
				left = count - n;
				break;
			}
			if (!background) StartupProgress::Report("Preparing shaders", n, count);
			warm_done.store(n, std::memory_order_relaxed);
			const size_t index = WarmOrder(n, count, background);
			if (!workers && only != nullptr && (index >= only->size() || (*only)[index] == 0)) continue; // (tiron1)
			const auto   job   = workers ? workers->Take(index) : PrepareWarmJob(device, warm_records[index]);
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
			job->module       = nullptr;
			auto& permutation = entry->second.permutations.back();
			recorded_programs[permutation.handle.id] = uint32_t(index);
			warm_permutations[index] = &permutation;
			if (++compiled % 1000 == 0) PipelineCacheLog("Shader warmup: compiling {}/{}", compiled, count);
		}
		workers.reset();
		PipelineCacheLog("Shader warmup: compiled {}/{} permutations in {} ms ({} threads{}); {} records left to the shader "
		    "prefetch", compiled, count,
		    std::chrono::duration_cast<std::chrono::milliseconds>(std::chrono::steady_clock::now() - begin).count(),
		    threads, background ? ", beside the game" : "", left);
	}
	LocalShaderWarmup::Cache warmup;
	// (10-27c) The static inputs (_PipelineCache/static/<id>.shaders) as the warmup's records and recipes on a PC whose
	// recording is empty, or in the precompile's driver cache shards: never saved as a recording.
	LocalShaderWarmup::Cache static_warm;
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
		ReleaseRetired();
		for (auto& b: mt_borrados) MtDestruye(b.first); // (mt: sin traductores ya)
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
	void ReleaseRetired() {
		if (mt_indice != nullptr && !retired.empty()) { // (mt: un traductor puede tener sus programas en la mano)
			const uint64_t marca = TexMt::Retirar();
			for (auto& node: retired) mt_borrados.emplace_back(std::move(node), marca);
			retired.clear();
			return;
		}
		for (auto& node: retired)
			for (const auto& permutation: node.mapped().permutations) {
				DestroyShaderModule(device, permutation.handle.module);
				if (permutation.handle.module) LiveCounters::g_shader_modules.fetch_sub(1, std::memory_order_relaxed);
			}
		retired.clear();
	}

	// ------------------------------------------------------------------ (mt paso 5b.1) indice para traductores
	// Solo con KYTY_MT=1 y KYTY_CACHE_MT != 0 (si no, mt_indice es nulo: Get no publica, no retira y nada se aplaza).
	struct PermMt {
		ShaderProgram                                   handle;
		const ShaderRecompiler::IR::CompiledShaderInfo* program = nullptr; // (en el deque de su entrada: estable)
	};
	using IndiceMt = ProgMt::Indice<ProgramKey, ProgramKeyHash, std::weak_ptr<const ShaderRecompiler::IR::ResourcePlan>,
	                                ShaderRecompiler::IR::ResourceSpecialization, PermMt>;
	std::unique_ptr<IndiceMt> mt_indice = TexMt::VistasMtOn() && CacheMt::Mode() != 0 ? std::make_unique<IndiceMt>() : nullptr;
	std::vector<std::pair<decltype(programs)::node_type, uint64_t>> mt_borrados; // (entrada borrada, marca EBR)
	void MtDestruye(decltype(programs)::node_type& node) {
		for (const auto& permutation: node.mapped().permutations) {
			DestroyShaderModule(device, permutation.handle.module);
			if (permutation.handle.module) LiveCounters::g_shader_modules.fetch_sub(1, std::memory_order_relaxed);
		}
	}
	void MtRecoger() {
		mt_indice->Recoger();
		if (mt_borrados.empty()) return;
		const uint64_t minimo = TexMt::MinimoAbierto();
		std::erase_if(mt_borrados, [&](auto& b) {
			if (!TexMt::Liberable(b.second, minimo)) return false;
			MtDestruye(b.first);
			return true;
		});
	}
	// (hilo de render, bajo m_mutex, al final de un Get con exito) Lo inmutable de la permutacion, para los traductores.
	void MtPublica(SourceEntry& source, const Permutation& permutation) {
		if (mt_indice == nullptr || permutation.table_mode || !permutation.handle) return;
		auto*       node = mt_indice->Clave(lookup_key, std::weak_ptr<const ShaderRecompiler::IR::ResourcePlan>(source.resource_plan));
		const auto& pub  = IndiceMt::PlanDe(*node);
		if (pub.owner_before(source.resource_plan) || source.resource_plan.owner_before(pub))
			mt_indice->CambiarPlan(*node, source.resource_plan); // (el plan se descargo y volvio en otro objeto)
		mt_indice->Publicar(*node, permutation.specialization, SpecializationHash(permutation.specialization), false,
		                    PermMt {permutation.handle, &permutation.program},
		                    [&](const PermMt& p) { return p.handle.id == permutation.handle.id; });
		MtRecoger();
	}
	// T (hilo de traduccion, sin cerrojo, dentro de una TexMt::Seccion abierta que dura hasta unir el trozo): el programa
	// que Get daria con la memoria de ahora, o vacio con `motivo` (1 fallo, 2 memoria de la GPU, 3 plan descargado). Sin
	// tabla (table_mode: fallo). input_info.stage.program apunta al programa publicado (vive hasta cerrar la seccion).
	template <typename InputInfo>
	ShaderProgram FindMt(const ShaderParams& params, InputInfo& input_info, uint32_t& push_data_cursor, uint32_t& motivo) const {
		motivo = 1;
		if (mt_indice == nullptr) return {};
		ProgramKey key;
		if constexpr (std::is_same_v<InputInfo, ShaderVertexInputInfo>) {
			key.stage = input_info.mesh.threads_num[0] != 0 ? ShaderType::Mesh : ShaderType::Vertex;
		} else if constexpr (std::is_same_v<InputInfo, ShaderPixelInputInfo>) {
			key.stage = ShaderType::Pixel;
		} else {
			static_assert(std::is_same_v<InputInfo, ShaderComputeInputInfo>);
			key.stage = ShaderType::Compute;
		}
		key.hash            = params.hash;
		key.user_data_count = static_cast<uint32_t>(params.user_data.size());
		key.code_size       = static_cast<uint32_t>(params.code.size());
		BuildStageStaticKey(input_info, key.static_state);
		const auto* node = mt_indice->Buscar(key);
		if (node == nullptr) return {};
		// (Se suelta al salir: si fue el ultimo, su deleter lo encola para el hilo de render.)
		const std::shared_ptr<const ShaderRecompiler::IR::ResourcePlan> plan = IndiceMt::PlanDe(*node).lock();
		if (plan == nullptr) return motivo = 3, ShaderProgram {};
		const ShaderRecompiler::IR::SrtRuntime runtime {
		    .user_data                  = params.user_data,
		    .shader_base                = params.Base(),
		    .read_memory                = ReadShaderRawGuestMemoryMt,
		    .read_specialization_memory = ReadShaderGuestMemoryMt,
		    .sync_memory                = SyncShaderGuestMemoryMt,
		    .try_read_memory_span       = ReadShaderMemorySpan,
		    .mapping_end                = ShaderMappingEnd,
		};
		t_mt_memoria_gpu = false;
		ShaderRecompiler::IR::ResourceSnapshot       resources;
		ShaderRecompiler::IR::ResourceSpecialization specialization;
		const bool ok = ShaderRecompiler::IR::MaterializeResources(*plan, runtime, resources, specialization);
		if (t_mt_memoria_gpu) return motivo = 2, ShaderProgram {};
		if (!ok) return {};
		const auto* found = IndiceMt::BuscarPerm(*node, specialization, SpecializationHash(specialization), false,
		                                         [&](const PermMt& p) {
			                                         const auto& layout = p.program->bindings;
			                                         return layout.push_data_start_dword ==
			                                                ShaderRecompiler::IR::PushData::StartFor(
			                                                    push_data_cursor, layout.ShaderDataDwords());
		                                         });
		if (found == nullptr) return {};
		input_info.stage.resources = std::move(resources);
		input_info.stage.program   = found->perm.program;
		found->perm.program->bindings.AdvancePushData(push_data_cursor);
		motivo = 0;
		return found->perm.handle;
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

// A pipeline a CompileWorkers thread creates; `done` publishes the finished object.
struct PipelineCache::PendingComputePipeline {
	std::unique_ptr<Pipeline> pipeline = std::make_unique<Pipeline>();
	ShaderComputeInputInfo    input_info;
	vk::ShaderModule          module = nullptr;
	bool                      from_store = false; // (render2) the worker's LastPipelineFromStore, read once done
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
};

// Threads that create pipelines off the render thread (vkCreate* calls are thread-safe, and the
// Vulkan recording layer only intercepts the render thread's own calls).
class PipelineCache::CompileWorkers {
public:
	// background: below-normal priority off the render CPUs, and jobs still queued at shutdown are dropped.
	explicit CompileWorkers(uint32_t count, bool background = false): m_background(background) {
		for (uint32_t i = 0; i < count; i++)
			m_threads.emplace_back([this] {
				if (m_background) LocalPlatform::MakeShaderWorkerThread(); // (ds-pc-port47: every CPU)
				// (picos2) Off the game's CPUs (KYTY_GAME_CPUS, the V-Cache CCD) when the port set them: ~20 translators on
				// every CPU took the game threads' cores (tiron3 21-11: a 125 ms frame, game threads at 46-62%).
				// KYTY_SHADER_OFF_GAME=0: every CPU, as before.
				if (m_background) {
					const char* off = std::getenv("KYTY_SHADER_OFF_GAME");
					if (off == nullptr || off[0] != '0') LocalPlatform::AvoidCpuList(std::getenv("KYTY_GAME_CPUS"));
				}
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
	void Push(std::function<void()> job) {
		{
			std::lock_guard lock(m_mutex);
			m_jobs.push_back(std::move(job));
		}
		m_wake.notify_one();
	}
	// (render2) Ahead of the queued jobs: a pipeline the GPU thread skips work for until it is made.
	void PushFront(std::function<void()> job) {
		{
			std::lock_guard lock(m_mutex);
			m_jobs.push_front(std::move(job));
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
				const auto       ready = [this] { return m_stop || !m_jobs.empty(); };
				if (worked && !m_wake.wait_for(lock, IdleRelease, ready)) {
					lock.unlock();
					ShaderRecompiler::ReleaseThreadScratch();
					worked = false;
					lock.lock();
				}
				m_wake.wait(lock, ready);
				// Queued jobs still run at shutdown: their pipelines are destroyed with the rest.
				if (m_jobs.empty() || (m_stop && m_background)) return;
				job = std::move(m_jobs.front());
				m_jobs.pop_front();
			}
			job();
			worked = true;
		}
	}

	std::mutex                        m_mutex;
	std::condition_variable           m_wake;
	std::deque<std::function<void()>> m_jobs;
	bool                              m_stop = false;
	const bool                        m_background;
	std::vector<std::thread>          m_threads;
};

PipelineCache::CompileWorkers& PipelineCache::Workers() {
	if (m_compile_workers == nullptr) {
		// The native XPR variants a new area brings (hundreds, ~100 ms each in no cache, unoptimized or not): two
		// threads queued them for seconds (their draws on the normal path meanwhile). Background threads.
		// Half the CPUs on a CPU of 24 threads or more (a quarter before): Boletaria brought ~850 variants of ~145 ms
		// in 10 minutes on a 32-thread CPU, 173 native stores a slow frame waiting for them, while the background
		// threads left most of the CPU idle. KYTY_COMPILE_WORKERS=<n> sets the count.
		const uint32_t cpus  = std::max(1u, std::thread::hardware_concurrency());
		uint32_t       count = std::max(2u, cpus >= 24 ? cpus / 2u : cpus / 4u);
		if (const char* value = std::getenv("KYTY_COMPILE_WORKERS"); value != nullptr && *value != '\0')
			count = static_cast<uint32_t>(std::clamp(std::atoi(value), 1, 64));
		m_compile_workers = std::make_unique<CompileWorkers>(count, true);
	}
	return *m_compile_workers;
}

PipelineCache::CompileWorkers& PipelineCache::TableWorkers() {
	if (m_table_workers == nullptr) {
		// As many as the shader prefetch's (background threads: they take no time the game's threads want).
		m_table_workers = std::make_unique<CompileWorkers>(std::max(2u, std::thread::hardware_concurrency() / 2u), true);
	}
	return *m_table_workers;
}

PipelineCache::CompileWorkers& PipelineCache::OptimizeWorkers() {
	if (m_optimize_workers == nullptr) {
		m_optimize_workers = std::make_unique<CompileWorkers>(std::max(2u, std::thread::hardware_concurrency() / 4u), true);
	}
	return *m_optimize_workers;
}

// A pipeline no cache holds: compiled unoptimized now (VK_PIPELINE_CREATE_DISABLE_OPTIMIZATION_BIT) and optimized on a
// worker, or optimized before its first use (up to seconds on NVIDIA). Unoptimized first only on NVIDIA, where it was
// measured (~100x faster to compile) and tested. (An AMD RX 6700 XT's driver crash at the first compute pipelines,
// which kept AMD out, was native wave64 on RDNA2: the unoptimized build was not the cause. Whether AMD's driver
// compiles faster unoptimized is not measured yet: an RX 9070 XT took 18 s for each of four compute pipelines.)
// KYTY_PIPELINE_FAST_BUILD=1 / 0 chooses either on any GPU.
static PipelineBuild FirstBuild(const GraphicContext& graphics) {
	static const int fast = [] {
		const char* value = std::getenv("KYTY_PIPELINE_FAST_BUILD");
		return value == nullptr ? -1 : (std::string_view(value) != "0" ? 1 : 0);
	}();
	constexpr uint32_t NvidiaVendor = 0x10DE;
	const bool         nvidia       = graphics.GetPhysicalDeviceProperties().vendorID == NvidiaVendor;
	return fast == 1 || (fast == -1 && nvidia) ? PipelineBuild::Fast : PipelineBuild::Full;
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
	m_program_cache->RamCensus(m_graphics_pipelines.size(), m_compute_pipelines.size(),
	                           m_pending_graphics_pipelines.size() + m_pending_compute_pipelines.size());
	EvictIdlePipelines();
}

namespace {
// The flips (EvictIdlePipelines) and what eviction did (ReportSession).
std::atomic<uint32_t> g_pipeline_flip {1};
struct {
	std::atomic<uint64_t> kept {0}, evicted {0}, remade {0}, remake_us {0}, remake_max_us {0}, scene {0};
} g_pipeline_evictions;

// KYTY_RAM_DIET=1: less resident RAM held by the driver, no working-set trimming. Pipelines no binding used for
// KYTY_PIPELINE_EVICT_SECONDS (default 180) leave whatever the video memory (each held ~220 KB of the NVIDIA driver's
// RAM), and the unoptimized pipelines an optimized build replaced are destroyed RamDietReplacedSeconds after it (they
// were kept until exit; no command buffer is kept across frames, GPU work is never a minute behind).
bool RamDietEnabled() {
	static const bool on = [] {
		const char* value = std::getenv("KYTY_RAM_DIET");
		return value != nullptr && std::string_view(value) == "1";
	}();
	return on;
}
constexpr int64_t  RamDietReplacedSeconds = 60;
constexpr uint64_t RamDietPipelineBytes   = 220 * 1024;
std::atomic<uint64_t> g_ram_diet_evicted {0}, g_ram_diet_replaced {0};
// At most a line a minute: the totals so far.
void RamDietReport() {
	static auto logged = std::chrono::steady_clock::time_point {};
	const auto  now    = std::chrono::steady_clock::now();
	if (now - logged < std::chrono::seconds(60)) return;
	const auto evicted = g_ram_diet_evicted.load(std::memory_order_relaxed);
	const auto replaced = g_ram_diet_replaced.load(std::memory_order_relaxed);
	if (evicted + replaced == 0) return;
	logged = now;
	std::printf("[ram-diet] driver pipelines released: %llu idle evicted + %llu replaced unoptimized, ~%llu MiB\n",
	            static_cast<unsigned long long>(evicted), static_cast<unsigned long long>(replaced),
	            static_cast<unsigned long long>(((evicted + replaced) * RamDietPipelineBytes) >> 20u));
	std::fflush(stdout);
}

// KYTY_PIPELINE_EVICT: 0 keeps every pipeline, 2 (a test) evicts whatever the video memory in use; set, it evicts on any
// GPU, else only on one short of video memory (GraphicContext::small_video_memory, under 12 GiB). KYTY_PIPELINE_EVICT_SECONDS:
// the idle time (default 180 s, at least 5).
struct EvictSettings {
	bool                     set    = false;
	bool                     on     = true;
	bool                     always = false;
	std::chrono::nanoseconds idle   = std::chrono::seconds(180);
	// (11-23, barrido1) KYTY_PIPELINE_EVICT_BUDGET_US: the render thread's time a check may spend destroying pipelines
	// (default 1500 us; 0 = the old limit of 256 a check whatever the time). vkDestroyPipeline cost 0.4-0.8 ms on the
	// NVIDIA driver: a 16 GB run's sweep of a world left (1,750 pipelines, 256 a check every 60 flips) made 7 frames of
	// 69-212 ms in a row (log 20261123-060740, lines 31929-32233). The rest go at the next checks.
	int64_t                  budget_us = 1500;
};
const EvictSettings& PipelineEvictSettings() {
	static const EvictSettings settings = [] {
		EvictSettings out;
		const char*   evict   = std::getenv("KYTY_PIPELINE_EVICT");
		const char*   seconds = std::getenv("KYTY_PIPELINE_EVICT_SECONDS");
		out.set               = evict != nullptr && *evict != '\0';
		out.on                = !out.set || std::string_view(evict) != "0";
		out.always            = out.set && std::string_view(evict) == "2";
		if (RamDietEnabled() && !(evict != nullptr && std::string_view(evict) == "0")) {
			out.set = true;
			out.on  = true;
		}
		if (seconds != nullptr && *seconds != '\0')
			out.idle = std::chrono::seconds(std::max<uint64_t>(std::strtoull(seconds, nullptr, 10), 5));
		if (const char* budget = std::getenv("KYTY_PIPELINE_EVICT_BUDGET_US"); budget != nullptr && *budget != '\0')
			out.budget_us = static_cast<int64_t>(std::strtoll(budget, nullptr, 10));
		return out;
	}();
	return settings;
}

// Whether the worlds the game left take their pipelines along (EvictIdlePipelines): with 20 GiB of RAM or less, where
// the NVIDIA driver's ~220 KB of RAM a pipeline counts (16 GB, six worlds: its pools 2.0 GB kept, 1.0 GB swept), or
// KYTY_PIPELINE_EVICT set. With more RAM the sweep saved nothing needed and cost its remakes: an RTX 2080 Ti (32 GB)
// remade 1,096 of them from the static store at 4.8 ms each, up to 137 ms (issue #129), not the 0.4 ms of a 5090.
bool SweepsWorldsLeft() {
	static const bool sweeps = [] {
		const auto ram = LocalPlatform::PhysicalMemory();
		return PipelineEvictSettings().set || (ram != 0 && ram <= (uint64_t {20} << 30u));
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
	if (pipeline.recipe != 0 && !pipeline.use_noted) { // (solo-usados: once per pipeline)
		pipeline.use_noted = true;
		Tiron6::NoteBound(pipeline.recipe);
	}
	if (pipeline.recipe != 0) {
		// (esperas-render) generation + 1: la generacion 0 (antes del primer mapa, el arranque) tambien se apunta; antes
		// scene_noted (0 al nacer) == 0 la daba por apuntada y lo ligado en el titulo nunca se calentaba.
		if (const auto generation = SceneTags::Generation() + 1; pipeline.scene_noted != generation) {
			pipeline.scene_noted = generation;
			SceneTags::NoteUse(pipeline.recipe);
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
	if (us > g_pipeline_evictions.remake_max_us.load(std::memory_order_relaxed))
		g_pipeline_evictions.remake_max_us.store(us, std::memory_order_relaxed);
	return pipeline.pipeline;
}

// With the video memory in use within EvictMargin of the GPU's budget (checked every CheckFlips flips), up to MaxEvictions
// a check of the pipelines the static store gave that no binding used for KYTY_PIPELINE_EVICT_SECONDS (default 180, at
// least 5) leave it: their handles destroyed (BindPipelineHandle makes one again from the store, ~1-2 ms). Their shader
// code is video memory: on an 8 GB GPU, a 5-minute 1-1 tour took the driver's share 0.6 -> 1.0 GB while the video memory
// in use went past the budget (7.7 GB of 7.25); evicting every pipeline idle for 5 s there (a test: 9,946 evicted, 6,188
// made again at 1.1 ms each, fps unchanged) kept it at 0.8 GB. Not those an optimized build will replace, and none while
// speculative translation records ahead (KYTY_SPECULATE). The time since a pipeline's last binding is what keeps its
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
	if (flip % CheckFlips == 0) { // (RECURSOS-JUSTOS: the [recursos] line's pipelines; under m_mutex here)
		VramRecursos::g_graphics.store(m_graphics_pipelines.size(), std::memory_order_relaxed);
		VramRecursos::g_compute.store(m_compute_pipelines.size(), std::memory_order_relaxed);
		VramRecursos::g_expulsados.store(g_pipeline_evictions.evicted.load(std::memory_order_relaxed), std::memory_order_relaxed);
		VramRecursos::g_rehechos.store(g_pipeline_evictions.remade.load(std::memory_order_relaxed), std::memory_order_relaxed);
	}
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
	// (barrido1) While a world left is being swept a little at a time (the destroy budget), a check every 6 flips: the
	// sweep ends in about half a minute instead of minutes, ~1.5 ms every 6 frames on the render thread.
	const bool     sweep_pending = settings.budget_us > 0 && SweepsWorldsLeft() && !m_scene_swept && now - m_scene_since >= SceneSettle;
	const uint32_t every         = sweep_pending ? 6u : CheckFlips;
	// (tej, KYTY_TEJ: el hilo de la sombra traduce con pares/pipelines del catalogo; como con KYTY_SPECULATE, sin barrido)
	static const bool tej = [] {
		const char* v = std::getenv("KYTY_TEJ");
		return v != nullptr && (std::atoi(v) == 1 || std::atoi(v) == 2);
	}();
	if (!settings.on || flip % every != 0 || kyty_local_speculate_mode.load(std::memory_order_relaxed) != 0 || tej) return;
	const bool scene_left = SweepsWorldsLeft() && !m_scene_swept && now - m_scene_since >= SceneSettle;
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
		const auto idle_evicted = g_pipeline_evictions.evicted.load(std::memory_order_relaxed) -
		                          g_pipeline_evictions.scene.load(std::memory_order_relaxed);
		const auto remade = g_pipeline_evictions.remade.load(std::memory_order_relaxed);
		// (VG-AB, 11-25) Log 20261125-102943 (grupo VRAM): 2053 expulsados, 329 rehechos (16 %, 271 ms en el hilo de
		// render, hasta 5,5 ms cada uno) y el driver siguio en 844 MiB ([recursos]): expulsar no devolvio VRAM. Corte al
		// 1/8 rehecho en vez de 1/4.
		if (idle_evicted >= MinIdleSample && remade * 8 >= idle_evicted) {
			m_idle_evict_off = true;
			std::printf("Pipelines out of video memory while idle: %llu of the %llu evicted made again (%.0f ms): none "
			            "evicted while idle from here on\n",
			            static_cast<unsigned long long>(remade), static_cast<unsigned long long>(idle_evicted),
			            static_cast<double>(g_pipeline_evictions.remake_us.load(std::memory_order_relaxed)) / 1000.0);
			std::fflush(stdout);
		}
	}
	// (PIPE-INACTIVOS, 11-25) KYTY_PIPE_INACTIVOS (apagado por defecto; =1 como antes): sin expulsar pipelines por
	// inactividad con la VRAM al limite. Expulsar no devuelve VRAM en NVIDIA (el driver se queda su monton de codigo):
	// log 20261125-195442-560, 993 expulsados y la parte del driver siguio en 1763 MiB; 555 rehechos (725 ms en el hilo
	// de render, hasta 6,5 ms cada uno). Log 20261125-102943: 2053 expulsados, driver 844 MiB antes y despues. Los
	// mundos dejados (SweepsWorldsLeft) siguen yendose, y KYTY_PIPELINE_EVICT=2 / KYTY_RAM_DIET siguen igual.
	static const bool inactivos = [] {
		const char* v = std::getenv("KYTY_PIPE_INACTIVOS");
		const bool  r = v != nullptr && v[0] == '1';
		std::printf("[pipe-inactivos] KYTY_PIPE_INACTIVOS=%d: %s (ahorro de memoria medido: 0 MiB de VRAM; evita los rehechos: "
		            "725 ms y hasta 6,5 ms por pipeline en el log 195442)\n",
		            r ? 1 : 0, r ? "pipelines inactivos expulsados con la VRAM al limite (como antes)" : "no se expulsan por inactividad");
		std::fflush(stdout);
		return r;
	}();
	if (!inactivos && !settings.always) m_evict_pressure = false;
	if (m_idle_evict_off) m_evict_pressure = false;
	// The RAM diet (KYTY_RAM_DIET=1, opt-in) still evicts, whatever the idle-evict cut-off above. RAM pressure
	// (ram-guard.h) no longer releases pipelines: only the normal idle eviction runs (a mass release under pressure
	// freed little RAM and made the game stutter remaking them).
	m_evict_pressure = m_evict_pressure || RamDietEnabled();
	if (RamDietEnabled()) {
		// Replaced unoptimized pipelines past RamDietReplacedSeconds (pushed in time order).
		const auto old = (now - std::chrono::seconds(RamDietReplacedSeconds)).time_since_epoch().count();
		size_t     done = 0;
		while (done < m_replaced_at.size() && m_replaced_at[done] <= old) {
			DeviceFault::ForgetPipeline(static_cast<VkPipeline>(m_replaced_pipelines[done]));
			m_graphics.device.destroyPipeline(m_replaced_pipelines[done], nullptr);
			done++;
		}
		if (done != 0) {
			m_replaced_pipelines.erase(m_replaced_pipelines.begin(), m_replaced_pipelines.begin() + static_cast<ptrdiff_t>(done));
			m_replaced_at.erase(m_replaced_at.begin(), m_replaced_at.begin() + static_cast<ptrdiff_t>(done));
			g_ram_diet_replaced.fetch_add(done, std::memory_order_relaxed);
		}
		RamDietReport();
	}
	if (!m_evict_pressure && !scene_left) return;
	// The newest flip that began by the horizon among those the ring holds; none when even the oldest began after it.
	uint32_t below = 0; // bound in an earlier flip: idle since then
	if (m_evict_pressure) {
		auto idle = settings.idle;
		// (PIPE-VIVOS) KYTY_PIPE_VIVOS (encendido por defecto; =0 lo apaga): con el proceso por ENCIMA del presupuesto real
		// del driver, los pipelines expulsables sin enlazar en 20 s se van en vez de esperar 180 s. Log 20261125-094604-438
		// (8 GB): 7182 vivos, driver 763 MiB, uso 107-111 %; de 414 expulsados por inactividad solo 15 se rehicieron (27 ms).
		static const bool vivos = [] {
			const char* v = std::getenv("KYTY_PIPE_VIVOS");
			const bool  r = !(v != nullptr && v[0] == '0');
			std::printf("[recursos] KYTY_PIPE_VIVOS=%d: por encima del presupuesto, pipelines sin usar en 20 s fuera (=0: 180 s)\n", r ? 1 : 0);
			std::fflush(stdout);
			return r;
		}();
		// (VG-AB, 11-25) Ya no acorta a 20 s: log 102943 (KYTY_PIPE_VIVOS=1) 329 de 2053 vueltos a usar (271 ms de
		// tirones) y el driver igual (844 MiB antes y despues). Se queda la espera normal (settings.idle, 180 s).
		(void)vivos;
		const auto horizon = (now - idle).time_since_epoch().count();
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
	bool       out_of_time = false; // (barrido1) this check's destroy time spent: the rest at the next checks
	const auto evict   = [&](Pipeline& pipeline) {
		if (evicted == MaxEvictions || out_of_time || pipeline.pipeline == nullptr || pipeline.remake == nullptr ||
		    pipeline.unoptimized || pipeline.optimized != nullptr)
			return;
		const bool idle  = pipeline.last_flip < below;
		const bool other = scene_left && pipeline.last_flip < m_prev_scene_flip && !scene_recipes.contains(pipeline.recipe);
		if (!idle && !other) return;
		DeviceFault::ForgetPipeline(static_cast<VkPipeline>(pipeline.pipeline));
		m_graphics.device.destroyPipeline(pipeline.pipeline, nullptr);
		pipeline.pipeline = nullptr;
		evicted++;
		left += idle ? 0 : 1;
		if (settings.budget_us > 0 &&
		    std::chrono::steady_clock::now() - now >= std::chrono::microseconds(settings.budget_us))
			out_of_time = true;
		if (RamDietEnabled()) g_ram_diet_evicted.fetch_add(1, std::memory_order_relaxed);
	};
	for (auto& [key, pipeline]: m_graphics_pipelines) evict(*pipeline);
	for (auto& [id, pipeline]: m_compute_pipelines) evict(*pipeline);
	if (scene_left && evicted < MaxEvictions && !out_of_time) m_scene_swept = true;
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
	if (evicted == left) {
		(void)g_pipeline_evictions.evicted.fetch_add(evicted, std::memory_order_relaxed);
		return;
	}
	const auto total = g_pipeline_evictions.evicted.fetch_add(evicted, std::memory_order_relaxed) + evicted;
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
			if (RamDietEnabled()) m_replaced_at.push_back(std::chrono::steady_clock::now().time_since_epoch().count());
			pipeline->pipeline    = build.pipeline;
			pipeline->unoptimized = false;
		}
		pipeline->optimized.reset();
		return true;
	});
	m_promoted_pub.store(finished, std::memory_order_release); // (cache-mt)
}

// (cache-mt) A compute pipeline's lookup without m_mutex: only where the locked lookup's PromoteOptimized would do
// nothing (no optimized build finished and not promoted), so the result is the locked path's. Null: take the lock.
PipelineCache::Pipeline* PipelineCache::FindComputeFast(uint64_t id) {
	if (CacheMt::Mode() == 0) return nullptr;
	if (m_optimized_builds.load(std::memory_order_acquire) != m_promoted_pub.load(std::memory_order_acquire)) return nullptr;
	return m_mt_compute.Find(id);
}

// (cache-mt) The locked lookup (m_mutex held, PromoteOptimized done): indexes a hit for the lookups without m_mutex,
// and in mode 2 compares it with what the lookup without m_mutex found.
PipelineCache::Pipeline* PipelineCache::ComputeLockedHit(uint64_t id, Pipeline* fast) {
	const auto iter  = m_compute_pipelines.find(id);
	Pipeline*  found = iter != m_compute_pipelines.end() ? iter->second.get() : nullptr;
	if (CacheMt::Mode() != 0) {
		if (found != nullptr) m_mt_compute.Insert(id, found);
		if (CacheMt::Mode() == 2) CacheMt::Check(fast, found);
		CacheMt::Note(fast != nullptr);
	}
	return found;
}

// (cache-mt) A graphics pipeline's lookup without m_mutex: the index by the key's hash gives a pipeline whose stored
// key (m_mt_graphics_keys, immutable once published) must equal `key` entirely; a hash collision takes the lock.
// Only where the locked lookup's PromoteOptimized would do nothing, as FindComputeFast.
PipelineCache::Pipeline* PipelineCache::FindGraphicsFast(const GraphicsPipelineKey& key, uint64_t hash) {
	if (CacheMt::Mode() == 0) return nullptr;
	if (m_optimized_builds.load(std::memory_order_acquire) != m_promoted_pub.load(std::memory_order_acquire)) return nullptr;
	const GraphicsHit* hit = m_mt_graphics.Find(hash);
	return hit != nullptr && hit->key == key ? hit->pipeline : nullptr;
}

// (cache-mt) Under m_mutex after a locked lookup (`found`: its result, null = miss): indexes a hit and, in mode 2,
// compares it with the lookup without m_mutex.
void PipelineCache::GraphicsLockedHit(const GraphicsPipelineKey& key, Pipeline* found, uint64_t hash, Pipeline* fast) {
	if (found != nullptr && m_mt_graphics.Find(hash) == nullptr) {
		m_mt_graphics_keys.push_back(std::make_unique<GraphicsHit>(GraphicsHit {key, found}));
		m_mt_graphics.Insert(hash, m_mt_graphics_keys.back().get());
	}
	if (CacheMt::Mode() == 2) CacheMt::Check(fast, found, CacheMt::GraphicsPipelines);
	CacheMt::Note(fast != nullptr, CacheMt::GraphicsPipelines);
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
	PipelineCacheLog("Shader plans: {} out of memory at the end, {} brought back by the render thread, {} beside it ({} of "
	                 "those used)",
	                 m_program_cache->plans_out, m_program_cache->plan_reloads, m_program_cache->plan_preloads,
	                 m_program_cache->plan_preload_uses);
	PipelineCacheLog("Made where first needed: {} programs translated ({:.0f} ms), {} pipelines ({:.0f} ms)",
	                 m_program_cache->render_translations, m_program_cache->render_translate_ms, m_render_pipelines,
	                 m_render_pipeline_ms);
	// (ds-pc-port44) Every pipeline the game made itself this session (its recipe recorded for the next start-up's warmup).
	PipelineCacheLog("runtime-created pipelines: {} ({} made by the driver: compiled or from its pipeline cache; {} of the static store's binaries)",
	                 g_runtime_pipelines.load(), g_runtime_compiled.load(), g_runtime_pipelines.load() - g_runtime_compiled.load());
	ReportStaticStore();
	std::printf("Pipeline hitches on the render thread (a frame waited >= %.0f ms for a pipeline made there): %u\n", SlowLog::HitchThreshold(),
	            g_render_pipeline_hitches.load());
	std::fflush(stdout);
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
	m_optimize_workers.reset();
	m_table_workers.reset();
	m_compile_workers.reset();
	for (auto& [key, pending]: m_pending_graphics_pipelines) {
		if (pending->done.load(std::memory_order_acquire) && pending->pipeline->pipeline != nullptr) {
			m_graphics_pipelines.emplace(key, std::move(pending->pipeline));
		}
	}
	m_pending_graphics_pipelines.clear();
	// (render2) The normal path's compute pipelines a worker finished and no dispatch took: destroyed with the rest.
	for (auto& [id, pending]: m_pending_normal_compute_pipelines) {
		if (pending->done.load(std::memory_order_acquire) && pending->pipeline->pipeline != nullptr) {
			m_compute_pipelines.emplace(id, std::move(pending->pipeline));
		}
	}
	m_pending_normal_compute_pipelines.clear();
}

// The compiler inputs the static precompile compiled, as a warmup file: what the shader prefetch
// translates (precompile-windows.ps1 writes it next to the static pipeline cache).
static std::filesystem::path StaticInputsPath() {
	return std::filesystem::path("_PipelineCache") / "static" / (PipelineCacheGameId() + ".shaders");
}

// (10-27c) The static inputs as the driver cache's warm notes them (<bin>.static-done). Keyed on what decides which
// recipes each shard compiles and how they translate: the inputs file's identity line (schema, title, GPU and driver), its
// content checksum and size, and the translator's device features. Not on its time or the emulator's build: a new exe
// that remakes the same inputs keeps the shards done (before, a rewrite of the same file threw them all away).
static std::string StaticInputsStamp() {
	std::error_code error;
	const auto      path = StaticInputsPath();
	const auto      size = std::filesystem::file_size(path, error);
	if (error) return {};
	std::ifstream file(path, std::ios::binary);
	std::string   identity;
	uint64_t      checksum = 0;
	if (!std::getline(file, identity) || !file.read(reinterpret_cast<char*>(&checksum), sizeof(checksum))) return {};
	for (auto& c: identity)
		if (c == ' ' || c == '\r') c = '_';
	return fmt::format("inputs2 {} {:016x} {} {:08x}", identity, checksum, size,
	                   ShaderRecompiler::Frontend::TranslatorDeviceFeatures());
}

// The stamp before 10-27c's content key (size and time): still read, so a run noted with it is kept.
static std::string StaticInputsLegacyStamp() {
	std::error_code error;
	const auto      path = StaticInputsPath();
	const auto      size = std::filesystem::file_size(path, error);
	if (error) return {};
	const auto time = std::filesystem::last_write_time(path, error);
	if (error) return {};
	return fmt::format("{} {}", size, static_cast<long long>(time.time_since_epoch().count()));
}

static std::filesystem::path StaticDonePath(const std::filesystem::path& driver_cache) {
	auto path = driver_cache;
	path += ".static-done";
	return path;
}

// The shards of the static inputs' recipes the driver cache holds (all: UINT32_MAX), of `shards` (0: as noted).
static uint32_t StaticShardsDone(const std::filesystem::path& driver_cache, uint32_t* shards, std::set<uint32_t>* which) {
	std::ifstream file(StaticDonePath(driver_cache));
	std::string   stamp, word;
	if (!std::getline(file, stamp) || stamp.empty() || (stamp != StaticInputsStamp() && stamp != StaticInputsLegacyStamp()))
		return 0;
	uint32_t n = 0;
	if (!(file >> n) || n == 0) return 0;
	if (shards != nullptr) {
		if (*shards != 0 && *shards != n) return 0;
		*shards = n;
	}
	std::set<uint32_t> done;
	bool               sized = false;
	while (file >> word) {
		// (10-27c) The cache's size when noted: one started over or invalidated since (a smaller file) is warm no more.
		if (word.starts_with("bytes=")) {
			uint64_t        noted = 0;
			std::error_code size_error;
			const auto      size = std::filesystem::file_size(driver_cache, size_error);
			std::from_chars(word.data() + 6, word.data() + word.size(), noted);
			if (size_error || size < noted / 10u * 9u) return 0;
			sized = true;
			continue;
		}
		if (word == "all") {
			// (A note without its size, 16bb7dc5 and before: a full cache of every recipe is GBs; a small one was started over.)
			std::error_code size_error;
			if (!sized && std::filesystem::file_size(driver_cache, size_error) < (uint64_t {512} << 20u)) return 0;
			return UINT32_MAX;
		}
		uint32_t i = 0;
		if (std::from_chars(word.data(), word.data() + word.size(), i).ec == std::errc {} && i < n) done.insert(i);
	}
	const auto count = static_cast<uint32_t>(done.size());
	if (which != nullptr) *which = std::move(done);
	return count >= n ? UINT32_MAX : count;
}

static void NoteStaticShardsDone(const std::filesystem::path& driver_cache, uint32_t shards, const std::set<uint32_t>& done,
                                 bool all) {
	const auto stamp = StaticInputsStamp();
	if (stamp.empty()) return;
	auto            path      = StaticDonePath(driver_cache);
	auto            temporary = path;
	std::error_code error;
	temporary += ".tmp";
	{
		std::ofstream file(temporary, std::ios::trunc);
		file << stamp << '\n' << shards << '\n';
		std::error_code size_error;
		if (const auto size = std::filesystem::file_size(driver_cache, size_error); !size_error) file << "bytes=" << size << '\n';
		if (all) file << "all\n";
		else
			for (const auto i: done) file << i << '\n';
		if (!file) return;
	}
	std::filesystem::rename(temporary, path, error);
}

// Live "objects" (live-counters.h): container sizes read from the live thread (counts only, no iteration).
static PipelineCache* g_live_pipeline_cache = nullptr;

// (ramemu1, KYTY_DRIVER_CACHE_LAZY) The main driver cache file left on disk and a small side cache used instead (path
// here, empty: off). With the static store's binaries every pipeline of play is made of them (20261123-085737: 4580 of
// 4580, 0 by the driver), yet NVIDIA copies a loaded cache whole into the process heap: the 233 MB warmed cache sat
// there unused. The side cache keeps what the store lacks (8 pipelines that session) for the next sessions; the main
// file is never written over, so a PC without the store or with KYTY_DRIVER_CACHE_LAZY=0 loads it as before.
static std::filesystem::path g_main_cache_side;
// (ram-cache1) The table pipelines' cache left on disk the same way (KYTY_DRV_SIN_CACHE_TABLA): its side cache.
static std::filesystem::path g_table_cache_side;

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
	m_program_cache->push_job = [this](std::function<void()> job) { TableWorkers().Push(std::move(job)); };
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
	const char* warmup             = std::getenv("KYTY_SHADER_WARMUP");
	bool        prefetch_by_warmup = false; // (RunWarmup starts the shader prefetch)
	if (warmup && IsBinaryDriverCacheKey(m_driver_cache_key) && m_driver_cache != nullptr &&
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
		// rest when they are first used (WarmPipelines). A PC with less RAM than the ~20 GB the game takes while it
		// loads makes none at start-up (~0.75 ms each from the static precompile's binaries when first used). Such a
		// PC records the shaders but translates none at start-up either: their
		// SPIR-V and modules took 3.1 GiB of RAM, and the shader prefetch translates every shader of the game in the
		// background anyway (16 GB reported at 1-1: +76 MiB instead of +3181, the HUD 10 s sooner, the same 59-60 fps
		// and one slow shader translation).
		constexpr uint64_t PipelineWarmupMinRam = uint64_t {30} << 30u;
		const uint64_t     ram                  = LocalPlatform::PhysicalMemory();
		const bool         low_ram              = ram != 0 && ram < PipelineWarmupMinRam;
		const bool         compile_shaders      = std::string_view(warmup) == "1" && !low_ram;
		if (low_ram && std::string_view(warmup) == "1")
			PipelineCacheLog("Shader warmup: recording only (RAM {} MiB)", ram >> 20u);
		m_program_cache->LoadWarmup(path, title + device, adopt_from);
		// (TABLA-PRECARGA) The table mode programs of earlier sessions, translated beside the game (on a PC under 30 GB
		// too: only those the table path used, a fraction of the 3.1 GiB the full warmup took; a worker skips its seed with
		// under 2 GiB of RAM available). Next to the table pipelines' cache: <cache>.table.inputs.
		{
			auto table_inputs = m_table_cache_path;
			if (!table_inputs.empty()) {
				table_inputs.replace_extension(".inputs");
				m_program_cache->StartTableSeeds(table_inputs, title + device);
			}
		}
		// (10-27c) A PC without recorded play (a fresh folder: warmup-v2 empty) whose driver cache the start menu's
		// precompile did not warm with every static recipe: the static inputs' recipes, compiled beside the game into
		// the driver cache only (KYTY_STATIC_WARMUP=0: not). Before, such a PC warmed 0 of 0 recipes and compiled every
		// pipeline in play.
		if (const char* value = std::getenv("KYTY_STATIC_WARMUP");
		    m_program_cache->warm_records.empty() && m_program_cache->warm_recipes.empty() &&
		    !(value != nullptr && std::string_view(value) == "0")) {
			std::error_code exists;
			if (StaticShardsDone(m_driver_cache_path, nullptr, nullptr) == UINT32_MAX) {
				PipelineCacheLog("Shader warmup: no recorded play; the driver cache holds every static recipe already "
				                 "(the start menu's precompile)");
			} else if (std::filesystem::exists(StaticInputsPath(), exists) &&
			           m_program_cache->static_warm.Open(StaticInputsPath(), title + device) &&
			           !m_program_cache->static_warm.pipelines.empty()) {
				auto& programs = *m_program_cache;
				programs.warm_records.assign(programs.static_warm.records.begin(), programs.static_warm.records.end());
				programs.warm_recipes = programs.static_warm.pipelines;
				m_warm_cache_only     = true;
				PipelineCacheLog("Shader warmup: no recorded play: the static inputs' {} shader inputs and {} pipeline "
				                 "recipes, into the driver cache beside the game",
				                 programs.warm_records.size(), programs.warm_recipes.size());
			}
		}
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
		// pipelines' video memory cap instead of 1/16 of a small one's.
		const char*            forced = std::getenv("KYTY_PIPELINE_WARMUP");
		const std::string_view force  = forced != nullptr ? forced : "";
		const bool             warm_pipelines = force == "1" || (force != "0" && !low_ram);
		const char*            cap            = std::getenv("KYTY_PIPELINE_WARMUP_VIDEO_MIB");
		const uint64_t         compute_video  = cap != nullptr && *cap != 0 ? std::strtoull(cap, nullptr, 10) << 20u
		                                        : force != "1" && m_graphics.small_video_memory
		                                            ? m_graphics.GetTotalMemoryBudget() / 16u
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
		if (settings.background) {
			m_program_cache->warmup.StartWriter();
			m_program_cache->warming = true;
			ShaderGate::warmup_running.store(true, std::memory_order_release); // (ds-pc-port44)
			m_warmup_thread          = std::thread([this, settings] { RunWarmup(settings); });
		} else {
			RunWarmup(settings);
			// (tiron1, KYTY_TIRON1=1) Under 30 GB of RAM no pipeline is made before play: the compute ones, which the
			// render thread waits for (13-132 ms of a zone's first frames, 0.6-0.75 ms each), beside the game.
			// (tiron6, KYTY_TIRON6=1: also without KYTY_TIRON1 or with enough RAM, when nothing else warms compute)
			// (arranque-ligero, KYTY_ARRANQUE_LIGERO=1; off by default) No compute pipelines made before play: log
			// 20261124-090024 (16 GB): this warm cost +4481 MiB committed / +3710 MiB resident (3631 pipelines, 16.3 s the
			// game waited) before the title screen. Each one is made from the driver's disk cache the first time it is used.
			static const bool arranque_ligero = [] {
				const int  mode = ArranqueLigeroModo();
				const bool on   = mode != 0;
				std::printf("[arranque-ligero] %s (KYTY_ARRANQUE_LIGERO=%d): pipelines de compute %s%s\n", on ? "ON" : "off",
				            mode, on ? "NO se hacen antes de jugar (se hacen al usarse; ~3.7 GB menos de RAM al arrancar)" : "antes de jugar, como siempre",
				            mode == 2 ? "; graficos criticos (semillas) SI antes de jugar y ningun draw se salta" : "");
				std::fflush(stdout);
				return on;
			}();
			// (arranque-ligero 2) The thread runs, but makes only the graphics seeds (Tiron1WarmCompute leaves compute out).
			if ((!arranque_ligero || ArranqueLigeroModo() == 2) && (Tiron1::On() || Tiron6::On()) && (low_ram || !settings.warm_pipelines) && std::string_view(warmup) == "1" &&
			    !m_warm_cache_only &&
			    (only == nullptr || std::string_view(only) != "1") && force != "0")
				m_warmup_thread = std::thread([this, compute_video] { Tiron1WarmCompute(compute_video); });
			// (tiron6 v2) Before the game starts: this thread waits for those compute pipelines (the splash's bar
			// shows them), at most KYTY_TIRON6_MAX_S (60 s); past it they go on beside the game, as v1.
			if (Tiron6::On() && m_warmup_thread.joinable()) Tiron6WaitInFront();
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
	// (esperas-render, KYTY_WARM_ARRANQUE) Por escenas: primero los pipelines que el juego ligo antes de su primer mapa en
	// la sesion anterior (titulo, menus, primera carga), con solo sus shaders traducidos; despues todo como antes.
	if (settings.compile_shaders && settings.background && settings.warm_pipelines && m_scene_warmup && !m_warm_cache_only)
		WarmBoot(settings.compute_video);
	if (settings.compile_shaders) programs.TranslateWarmup(m_mutex, settings.background, m_warmup_stop);
	// (The recording's records the warmup did not translate: the shader prefetch's first.)
	std::vector<std::vector<uint32_t>> recorded_inputs;
	for (size_t i = 0; i < programs.warm_records.size(); ++i)
		if (i >= programs.warm_permutations.size() || programs.warm_permutations[i] == nullptr)
			recorded_inputs.emplace_back(programs.warm_records[i].begin(), programs.warm_records[i].end());
	const auto memory_shaders = LocalPlatform::ProcessMemory();
	// By scene (local/scene-tags.h): the shader prefetch at once, the pipelines once the game loads its first scene (after
	// the title and menus, whose own it makes where needed), those of later scenes as it loads them (SceneLoop).
	const bool by_scene = settings.background && settings.warm_pipelines && m_scene_warmup && !m_warm_cache_only;
	// (ds-pc-port44) Beside the game the shader prefetch starts with the pipelines too, not after them: both on every
	// thread during the PS5 logo and the intro video (the shader gate holds the first world until both are done).
	const bool prefetch_now = by_scene || (settings.background && ShaderGate::Enabled());
	bool       prefetch_started = false;
	if (prefetch_now && !m_warmup_stop.load(std::memory_order_relaxed)) {
		StartShaderPrefetch(std::move(recorded_inputs));
		prefetch_started = true;
	}
	size_t pipelines_loaded = 0;
	const size_t recipes_recorded = programs.warm_recipes.size();
	if (settings.warm_pipelines && !m_warmup_stop.load(std::memory_order_relaxed)) {
		const auto pipelines_begin = std::chrono::steady_clock::now();
		if (by_scene) {
			// (No scene in SceneWaitSeconds: every recorded pipeline, as without scenes.)
			constexpr int64_t SceneWaitSeconds = 300;
			programs.warm_phase.store(0, std::memory_order_release);
			while (SceneTags::Current() == SceneTags::None && !m_warmup_stop.load(std::memory_order_relaxed) &&
			       std::chrono::steady_clock::now() - pipelines_begin < std::chrono::seconds(SceneWaitSeconds))
				std::this_thread::sleep_for(std::chrono::milliseconds(100));
			if (!m_warmup_stop.load(std::memory_order_relaxed))
				WarmScene(SceneTags::Current(), settings.compute_video, true);
		} else {
			{
				Common::LockGuard lock(m_mutex);
				pipelines_loaded = m_graphics_pipelines.size() + m_compute_pipelines.size();
			}
			WarmPipelines(m_warm_cache_only ? UINT64_MAX : settings.compute_video, settings.background);
			{
				Common::LockGuard lock(m_mutex);
				pipelines_loaded = m_graphics_pipelines.size() + m_compute_pipelines.size() - pipelines_loaded;
			}
			if (m_warm_cache_only && !m_warmup_stop.load(std::memory_order_relaxed) && m_driver_cache != nullptr) {
				{
					std::lock_guard save(m_main_cache_mutex);
					(void)SaveDriverCache(m_driver_cache, m_driver_cache_path, m_driver_cache_saved_size);
				}
				NoteStaticShardsDone(m_driver_cache_path, 1, {}, true);
				PipelineCacheLog("Pipeline warmup: the driver cache holds every static recipe now");
			}
		}
		// What the driver had to compile is kept at once: the cache is otherwise written only
		// at a normal exit, so after a crash the next launch compiled it all again (2+ minutes). (Beside the game: by
		// the cache saver, once compiles settle: MainPipelineDone.)
		if (!settings.background && std::chrono::steady_clock::now() - pipelines_begin > std::chrono::seconds(5)) (void)Save();
	}
	programs.warm_permutations = {};
	programs.warm_recipes      = {};
	programs.warm_records      = {};
	if (m_warm_cache_only) {
		Common::LockGuard lock(m_mutex);
		programs.static_warm.records   = {};
		programs.static_warm.pipelines = {};
	}
	// (ds-pc-port44) The warmup's time and what it made (the line the user asked for).
	PipelineCacheLog("Shader warmup: warmup time {} ms, {} pipelines loaded ({} recipes recorded; {})",
	                 std::chrono::duration_cast<std::chrono::milliseconds>(std::chrono::steady_clock::now() - begin).count(),
	                 pipelines_loaded, recipes_recorded, by_scene ? "by scene: the rest as each world loads" : "all at start-up");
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
	ShaderGate::warmup_running.store(false, std::memory_order_release); // (ds-pc-port44)
	if (by_scene) {
		SceneLoop(settings.compute_video);
		return;
	}
	if (!prefetch_started && !m_warmup_stop.load(std::memory_order_relaxed)) StartShaderPrefetch(std::move(recorded_inputs));
}

// (esperas-render, KYTY_WARM_ARRANQUE; local/esperas-render.h) En el hilo de calentado, antes de la traduccion de todo:
// las recetas de la pseudo-escena del arranque (SceneTags::Boot) que estan en la grabacion, solo sus registros traducidos
// (TranslateWarmup con `only`, como Tiron1WarmCompute) y sus pipelines hechos (WarmPipelines con `only`, como WarmScene).
// La traduccion completa de despues vuelve a encontrar esas permutaciones (las mismas: sin cambio de SPIR-V) y las demas
// escenas siguen igual. Lo que el juego haga antes se queda el suyo (WarmPipelines).
void PipelineCache::WarmBoot(uint64_t compute_video) {
	if (!EsperasRender::WarmArranqueOn()) {
		EsperasRender::g_arranque_estado.store(3, std::memory_order_relaxed);
		return;
	}
	auto& programs = *m_program_cache;
	if (!SceneTags::Knows(SceneTags::Boot) || programs.warm_records.empty()) {
		EsperasRender::g_arranque_estado.store(2, std::memory_order_relaxed);
		PipelineCacheLog("[esperas-render] arranque: nada apuntado aun (se apunta en esta sesion; desde la siguiente se "
		                 "calienta antes del titulo)");
		return;
	}
	const auto begin = std::chrono::steady_clock::now();
	auto       only  = SceneTags::Recipes(SceneTags::Boot);
	std::vector<uint8_t>         needed(programs.warm_records.size(), 0);
	std::unordered_set<uint64_t> present;
	for (const auto& words: programs.warm_recipes) {
		const auto key = LocalShaderWarmup::RecipeKey(words);
		if (!only.contains(key)) continue;
		LocalShaderWarmup::PipelineRecord recipe;
		LocalShaderWarmup::Reader         reader {words};
		if (!LocalShaderWarmup::VisitPipeline(reader, recipe)) continue;
		present.insert(key);
		for (const auto index: {recipe.vertex, recipe.pixel, recipe.compute})
			if (index < needed.size()) needed[index] = 1;
	}
	EsperasRender::g_arranque_recetas.store(present.size(), std::memory_order_relaxed);
	if (present.empty()) {
		EsperasRender::g_arranque_estado.store(2, std::memory_order_relaxed);
		PipelineCacheLog("[esperas-render] arranque: {} recetas apuntadas, ninguna en la grabacion", only.size());
		return;
	}
	size_t before = 0;
	{
		Common::LockGuard lock(m_mutex);
		before = m_compute_pipelines.size() + m_graphics_pipelines.size();
	}
	programs.TranslateWarmup(m_mutex, true, m_warmup_stop, &needed);
	if (!m_warmup_stop.load(std::memory_order_relaxed)) WarmPipelines(compute_video, true, &present);
	size_t made = 0;
	{
		Common::LockGuard lock(m_mutex);
		made = m_compute_pipelines.size() + m_graphics_pipelines.size() - std::min(before, m_compute_pipelines.size() + m_graphics_pipelines.size());
	}
	const auto ms = std::chrono::duration_cast<std::chrono::milliseconds>(std::chrono::steady_clock::now() - begin).count();
	EsperasRender::g_arranque_hechos.store(made, std::memory_order_relaxed);
	EsperasRender::g_arranque_ms.store(static_cast<uint64_t>(ms), std::memory_order_relaxed);
	EsperasRender::g_arranque_estado.store(1, std::memory_order_relaxed);
	PipelineCacheLog("[esperas-render] arranque: {} pipelines del titulo/menus/primera carga hechos antes del titulo ({} recetas "
	                 "apuntadas, {} en la grabacion) en {} ms; el render ya no los espera dispatch a dispatch",
	                 made, only.size(), present.size(), ms);
}

void PipelineCache::WarmScene(uint32_t scene, uint64_t compute_video, bool in_memory, bool missing_seeds) {
	auto& programs = *m_program_cache;
	m_scenes_warmed.insert(scene);
	bool known = scene != SceneTags::None && SceneTags::Knows(scene);
	std::unordered_set<uint64_t> only;
	if (known) only = SceneTags::Recipes(scene);
	if (missing_seeds) {
		// (tiron6-zona) Of the scene's pipelines, the seeds the start-up warm left out (not bound in the last sessions):
		// the ones the render thread would otherwise make itself in this scene.
		const size_t tagged = only.size();
		std::erase_if(only, [](uint64_t key) { return !Tiron6::IsSeed(key) || Tiron6::WasUsed(key); });
		PipelineCacheLog("[tiron6-zona] {}: {} ({} pipelines de la zona, {} semillas no precargadas se hacen ahora en "
		                 "hilos de fondo)",
		                 SceneTags::Name(scene), known ? "zona conocida" : "zona nueva: nada (se apunta para la proxima)",
		                 tagged, only.size());
		if (!known || only.empty()) return;
	}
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
		if (present * 2 < only.size() && !missing_seeds) {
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
			seen             = generation;
			const auto scene = SceneTags::Current();
			if (!m_scene_warmed_all && !m_scenes_warmed.contains(scene)) WarmScene(scene, compute_video, false);
		}
	}
}

// KYTY_SHADER_PREFETCH (default on; 0 off): ProgramCache::StartPrefetch, the warmup's programs left out.
void PipelineCache::StartShaderPrefetch(std::vector<std::vector<uint32_t>> recorded_inputs) {
	const char* prefetch = std::getenv("KYTY_SHADER_PREFETCH");
	if ((prefetch != nullptr && std::string_view(prefetch) == "0") || KYTY_BUILD != KYTY_BUILD_RELEASE ||
	    PipelineCacheTitleId().empty())
		return;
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
	if (const auto phase = programs.warm_phase.load(std::memory_order_acquire);
	    phase != 0 && !m_tiron1_quiet.load(std::memory_order_acquire)) {
		const auto total = programs.warm_total.load(std::memory_order_relaxed);
		return {std::min(programs.warm_done.load(std::memory_order_relaxed), total), total,
		        phase == 1 ? "Preparing recorded shaders" : "Preparing recorded pipelines"};
	}
	const auto* prefetch = programs.prefetch_live.load(std::memory_order_acquire);
	if (prefetch == nullptr || !prefetch->ready.load(std::memory_order_acquire)) return {};
	const auto total = prefetch->groups.size();
	return {std::min(prefetch->finished.load(std::memory_order_relaxed), total), total};
}

// (tiron1, KYTY_TIRON1=1; pipelineCache.h, local/tiron1.h) On m_warmup_thread, beside the game, as WarmScene with the
// recording read again: its compute recipes only, newest first up to KYTY_TIRON1_COMPUTE_MAX, their records translated
// (TranslateWarmup, those records only) and their pipelines made (WarmPipelines, the warmup's video memory cap). What the
// game made meanwhile stays the game's.
// (tiron6 v2) The caller's thread (start-up, before the game runs) waits for Tiron1WarmCompute: its progress on the
// splash (the precompile's bar and status line), KYTY_TIRON6_MAX_S at most; then the game starts whatever is left.
void PipelineCache::Tiron6WaitInFront() {
	auto&      programs = *m_program_cache;
	const auto begin    = std::chrono::steady_clock::now();
	const auto limit    = std::chrono::milliseconds(static_cast<int64_t>(Tiron6::MaxSeconds() * 1000.0));
	int        last     = -1;
	while (!Tiron6::g_done.load(std::memory_order_acquire) && std::chrono::steady_clock::now() - begin < limit) {
		const auto phase = programs.warm_phase.load(std::memory_order_acquire);
		const auto total = programs.warm_total.load(std::memory_order_relaxed);
		const auto done  = std::min(programs.warm_done.load(std::memory_order_relaxed), total);
		// (Shaders first, half the bar; then the pipelines, the other half.)
		const float part = total == 0 ? 0.0f : static_cast<float>(done) / static_cast<float>(total);
		const float bar  = phase == 2 ? 0.5f + 0.5f * part : phase == 1 ? 0.5f * part : 0.0f;
		const int   step = static_cast<int>(bar * 100.0f);
		if (step != last) {
			last = step;
			char text[160];
			std::snprintf(text, sizeof(text), "Preparando pipelines de compute: %s %zu/%zu (%d %%)",
			              phase == 2 ? "pipelines" : "shaders", done, total, step);
			Tiron6::Report(text, bar);
		}
		std::this_thread::sleep_for(std::chrono::milliseconds(50));
	}
	const auto ms = std::chrono::duration_cast<std::chrono::milliseconds>(std::chrono::steady_clock::now() - begin).count();
	const bool done = Tiron6::g_done.load(std::memory_order_acquire);
	Tiron6::Report(done ? "Iniciando..." : "Iniciando (el resto de pipelines sigue en segundo plano)...", -1.0f);
	PipelineCacheLog("Tiron6: the game waited {} ms for its compute pipelines ({}; KYTY_TIRON6_MAX_S={})", ms,
	                 done ? "all made" : "time out: the rest beside the game", Tiron6::MaxSeconds());
}

void PipelineCache::Tiron1WarmCompute(uint64_t compute_video) {
	LocalPlatform::SetThreadName("Kyty.Warmup");
	auto& programs = *m_program_cache;
	Tiron1::g_warm_state.store(1, std::memory_order_relaxed);
	// The shader prefetch first (it translates every program of the game on every thread at start-up): at most 180 s.
	const auto begin = std::chrono::steady_clock::now();
	// (tiron6: not waited for. On a 16 GB PC the prefetch stops below 3 GiB free and this wait ran out at 180 s, so these
	// pipelines were made at the end of the session (log 19-11 19:36: done at line 13269 of 14792) instead of before play.)
	if (Tiron6::On()) LocalPlatform::MakeShaderWorkerThread(); // (below normal: never against the game's threads)
	while (!Tiron6::On() && !m_warmup_stop.load(std::memory_order_relaxed) &&
	       std::chrono::steady_clock::now() - begin < std::chrono::seconds(180)) {
		const auto progress = GetPrefetchProgress();
		if (progress.label == nullptr && progress.total != 0 && progress.done >= progress.total) break;
		std::this_thread::sleep_for(std::chrono::milliseconds(200));
	}
	if (m_warmup_stop.load(std::memory_order_relaxed)) { Tiron6::g_done.store(true); return; }
	const auto start = std::chrono::steady_clock::now();
	const auto tiron6_memory = LocalPlatform::ProcessMemory(); // (tiron6: the RAM this costs)
	std::vector<std::vector<uint32_t>> records, recipes;
	if (!LocalShaderWarmup::Cache::ReadInputs(m_warmup_path, records, recipes)) {
		Tiron1::g_warm_state.store(4, std::memory_order_relaxed);
		PipelineCacheLog("Tiron1: compute pipelines before play: the recording could not be read");
		Tiron6::g_done.store(true);
		return;
	}
	// (tiron6: no 1500 cap - every session made the newest 1500 and still 900-1400 more on use; the seeds, the compute
	// pipelines the game used in earlier sessions, first.)
	const auto cap = Tiron6::On() ? SIZE_MAX
	                              : static_cast<size_t>(Tiron1::EnvNumber("KYTY_TIRON1_COMPUTE_MAX", 1500.0, 0.0, 1000000.0));
	if (Tiron6::On()) Tiron6::OrderBySeeds(recipes, [](const std::vector<uint32_t>& words) { return LocalShaderWarmup::RecipeKey(words); });
	std::vector<std::vector<uint32_t>> compute;
	std::vector<uint8_t>               needed(records.size(), 0);
	std::unordered_set<uint64_t>       only;
	// (ram16-t6) 16 GB profile: only the seeds (Tiron6::SeedsOnly, tiron6-seeds.h), when there are enough of them.
	const bool seeds_only    = Tiron6::On() && Tiron6::SeedsOnly() && Tiron6::SeedCount() >= Tiron6::SeedsOnlyMin();
	size_t     seeds_skipped = 0;
	// (solo-usados) Of the seeds, only those bound in the last sessions (tiron6-seeds.h); none known yet: all, as before.
	const bool used_only     = Tiron6::UsedKnown();
	size_t     unused_skipped = 0;
	for (auto recorded = recipes.rbegin(); recorded != recipes.rend() && compute.size() < cap; ++recorded) {
		LocalShaderWarmup::PipelineRecord recipe;
		LocalShaderWarmup::Reader         reader {*recorded};
		if (!LocalShaderWarmup::VisitPipeline(reader, recipe)) continue;
		if (recipe.compute == LocalShaderWarmup::NoShader) {
			// (tiron10) A graphics recipe the game made in an earlier session (a seed): warmed too, its programs translated.
			const auto key = LocalShaderWarmup::RecipeKey(*recorded);
			if (!Tiron6::On() || !Tiron6::GraphicsOn() || !Tiron6::IsSeed(key) || recipe.vertex >= records.size() ||
			    (recipe.pixel != LocalShaderWarmup::NoShader && recipe.pixel >= records.size()))
				continue;
			if (used_only && !Tiron6::WasUsed(key)) { ++unused_skipped; continue; }
			if (!only.insert(key).second) continue;
			needed[recipe.vertex] = 1;
			if (recipe.pixel != LocalShaderWarmup::NoShader) needed[recipe.pixel] = 1;
			compute.push_back(std::move(*recorded));
			continue;
		}
		if (recipe.compute >= records.size()) continue;
		if (ArranqueLigeroModo() == 2) continue; // (arranque-ligero 2: compute made on use, as with 1)
		if (seeds_only && !Tiron6::IsSeed(LocalShaderWarmup::RecipeKey(*recorded))) { ++seeds_skipped; continue; }
		if (used_only && !Tiron6::WasUsed(LocalShaderWarmup::RecipeKey(*recorded))) { ++unused_skipped; continue; }
		if (!only.insert(LocalShaderWarmup::RecipeKey(*recorded)).second) continue;
		needed[recipe.compute] = 1;
		compute.push_back(std::move(*recorded));
	}
	std::reverse(compute.begin(), compute.end()); // (the recording's order: WarmPipelines takes the newest first)
	if (Tiron6::On())
		PipelineCacheLog("[ram16-t6] precarga de pipelines de compute: {} (KYTY_TIRON6_SEEDS_ONLY={}, {} semillas, minimo {}); "
		                 "recetas sin semilla saltadas {} (se hacen al usarse)",
		                 seeds_only ? "solo semillas" : "todas las recetas", Tiron6::SeedsOnly() ? 1 : 0, Tiron6::SeedCount(),
		                 Tiron6::SeedsOnlyMin(), seeds_skipped);
	if (Tiron6::On() && Tiron6::SoloUsados())
		PipelineCacheLog("[solo-usados] precarga: {} ({} pipelines usados en {} sesiones guardadas); no usados saltados {} "
		                 "(se hacen al usarse)",
		                 used_only ? "solo usados" : "todas las semillas (aun sin datos de uso)", Tiron6::UsedCount(),
		                 Tiron6::UsedSessionsKnown(), unused_skipped);
	if (compute.empty()) {
		Tiron1::g_warm_state.store(4, std::memory_order_relaxed);
		PipelineCacheLog("Tiron1: compute pipelines before play: none recorded yet");
		Tiron6::g_done.store(true);
		return;
	}
	Tiron1::g_warm_wanted.store(compute.size(), std::memory_order_relaxed);
	Tiron1::g_warm_state.store(2, std::memory_order_relaxed);
	m_tiron1_quiet.store(true, std::memory_order_release);
	size_t pipelines_before = 0, graphics_before = 0;
	std::unordered_set<const Pipeline*> uso_before;              // (tiron6-uso)
	std::vector<const Pipeline*>        uso_compute, uso_graphics; // (tiron6-uso: the warm's, with a recipe)
	{
		Common::LockGuard lock(m_mutex);
		programs.warming = true;
		programs.warm_records.assign(records.begin(), records.end());
		programs.warm_recipes = std::move(compute);
		pipelines_before      = m_compute_pipelines.size();
		graphics_before       = m_graphics_pipelines.size();
		if (Tiron6Uso::On()) { // (tiron6-uso) what existed before the warm: not counted as precreated
			for (const auto& [key, pipeline]: m_compute_pipelines) uso_before.insert(pipeline.get());
			for (const auto& [key, pipeline]: m_graphics_pipelines) uso_before.insert(pipeline.get());
		}
	}
	programs.TranslateWarmup(m_mutex, true, m_warmup_stop, &needed);
	size_t translated = 0;
	{
		Common::LockGuard lock(m_mutex);
		for (size_t i = 0; i < needed.size() && i < programs.warm_permutations.size(); ++i)
			translated += needed[i] != 0 && programs.warm_permutations[i] != nullptr ? 1 : 0;
	}
	Tiron1::g_warm_programs.store(translated, std::memory_order_relaxed);
	if (!m_warmup_stop.load(std::memory_order_relaxed))
		WarmPipelines(Tiron6::On() ? Tiron6::VideoCap(compute_video, m_graphics.GetTotalMemoryBudget()) : compute_video, true, &only);
	size_t made = 0;
	{
		Common::LockGuard lock(m_mutex);
		made = m_compute_pipelines.size() - std::min(m_compute_pipelines.size(), pipelines_before);
		if (Tiron6Uso::On()) {
			for (const auto& [key, pipeline]: m_compute_pipelines)
				if (pipeline->recipe != 0 && !uso_before.contains(pipeline.get())) uso_compute.push_back(pipeline.get());
			for (const auto& [key, pipeline]: m_graphics_pipelines)
				if (pipeline->recipe != 0 && !uso_before.contains(pipeline.get())) uso_graphics.push_back(pipeline.get());
			uso_before = {};
		}
		if (ArranqueLigeroModo() == 2) {
			const auto graphics = m_graphics_pipelines.size() - std::min(m_graphics_pipelines.size(), graphics_before);
			g_kyty_ligero_precreados.store(graphics, std::memory_order_relaxed);
			std::printf("[arranque-ligero] precreados %llu criticos (graficos semilla de %llu recetas), saltos evitados 0\n",
			            static_cast<unsigned long long>(graphics), static_cast<unsigned long long>(Tiron1::g_warm_wanted.load()));
			std::fflush(stdout);
		}
		programs.warming = false;
		programs.ReleaseRetired();
		programs.warm_phase.store(0, std::memory_order_release);
		programs.warm_permutations = {};
		programs.warm_records      = {};
		programs.warm_recipes      = {};
	}
	// (warmup-soltar) KYTY_WARMUP_SOLTAR (default 1; =0 as before): the recording read above (Cache::ReadInputs: every
	// record's words, ~41 MiB for 9.4K records) goes now. This thread stays in its loop below until the game ends and
	// nothing after this reads them (warm_records, the views into `records`, emptied just above): before, the heap
	// census (log 20261202-094727) kept 42.8 MiB under Cache::Parse the whole session.
	if (const char* soltar = std::getenv("KYTY_WARMUP_SOLTAR"); soltar != nullptr && soltar[0] == '1') { // (mem28) como el 28/11 (99125876c): APAGADO por defecto, =1 lo enciende
		uint64_t bytes = (records.capacity() + recipes.capacity()) * sizeof(std::vector<uint32_t>) + needed.capacity();
		for (const auto& words: records) bytes += words.capacity() * sizeof(uint32_t);
		for (const auto& words: recipes) bytes += words.capacity() * sizeof(uint32_t);
		const size_t record_count = records.size(), recipe_count = recipes.size();
		std::vector<std::vector<uint32_t>>().swap(records);
		std::vector<std::vector<uint32_t>>().swap(recipes);
		std::vector<uint8_t>().swap(needed);
		std::printf("[warmup-soltar] grabacion del warmup soltada tras Tiron1: %.1f MiB (%zu registros, %zu recetas; "
		            "KYTY_WARMUP_SOLTAR=0 la guarda)\n",
		            static_cast<double>(bytes) / 1048576.0, record_count, recipe_count);
		std::fflush(stdout);
	}
	m_tiron1_quiet.store(false, std::memory_order_release);
	const auto ms = std::chrono::duration_cast<std::chrono::milliseconds>(std::chrono::steady_clock::now() - start).count();
	Tiron1::g_warm_compute.store(made, std::memory_order_relaxed);
	Tiron1::g_warm_ms.store(static_cast<uint64_t>(ms), std::memory_order_relaxed);
	Tiron1::g_warm_state.store(3, std::memory_order_relaxed);
	PipelineCacheLog("Tiron1: compute pipelines before play: {} recipes, {} programs translated, {} pipelines made (the "
	                 "game's own meanwhile kept) in {} ms",
	                 Tiron1::g_warm_wanted.load(), translated, made, ms);
	if (Tiron6::On()) {
		const auto memory_after = LocalPlatform::ProcessMemory();
		PipelineCacheLog("Tiron6: compute before play: {} seeds from earlier sessions, {} recipes, {} made in {} ms ({} "
		                 "threads); RAM {:+} MiB committed {:+} MiB resident, {} MiB left free",
		                 Tiron6::SeedCount(), Tiron1::g_warm_wanted.load(), made, ms,
		                 ProgramCache::WarmupThreads(true),
		                 (static_cast<int64_t>(memory_after.private_bytes) - static_cast<int64_t>(tiron6_memory.private_bytes)) >> 20,
		                 (static_cast<int64_t>(memory_after.working_set) - static_cast<int64_t>(tiron6_memory.working_set)) >> 20,
		                 LocalPlatform::AvailablePhysicalMemory() >> 20u);
		Tiron6::g_done.store(true, std::memory_order_release);
		// (tiron6-zona, KYTY_TIRON6_ZONA=1, default off) Logs 20261126-230735: 949 compute pipelines made on the render
		// thread (1266 ms, 55 frames, up to 255 ms) after the map loads (m01, m02, m03_01): seeds solo-usados skipped. Each
		// map the game loads (SceneTags, libAmpr's .arealoadlist) gets, here on the warmup's below-normal workers, the
		// skipped seeds it bound in earlier sessions: only that map's (the RAM stays bounded; the worlds left are evicted
		// as before), the render thread never waits for them (it makes its own if it gets there first).
		static const bool zona = [] {
			const char* value = std::getenv("KYTY_TIRON6_ZONA");
			const bool  on    = value != nullptr && value[0] == '1';
			std::printf("[tiron6-zona] semillas no precargadas hechas al cargar cada zona (de fondo): %s\n",
			            on ? "ON (KYTY_TIRON6_ZONA=1)" : "off");
			std::fflush(stdout);
			return on;
		}();
		const bool zone_warm = zona && m_scene_warmup && Tiron6::SoloUsados() && Tiron6::UsedKnown();
		const auto zone_video = Tiron6::VideoCap(compute_video, m_graphics.GetTotalMemoryBudget());
		uint64_t   zone_seen  = 0;
		uint64_t   picos_seen = 0; // (picos-zona)
		uint32_t   picos_scene = SceneTags::None;
		bool       picos_pending = false;
		std::unordered_set<uint32_t> picos_done;
		auto       zone_saved = std::chrono::steady_clock::now();
		// (tiron6-uso) How many of the pipelines made before play the game bound (use_noted, BindPipelineHandle), 60 s and
		// 180 s after the first map: the precreated ones never bound are RAM spent for nothing (the MiB per pipeline is this
		// session's own measure above). Pipelines stay owned by the cache (eviction keeps the object): the pointers hold.
		const double uso_mib_each = Tiron6Uso::MibEach(memory_after.working_set, tiron6_memory.working_set,
		                                               uso_compute.size() + uso_graphics.size());
		int64_t      uso_first_ms = -1;
		int          uso_reports  = 0;
		// (The seeds this session adds go to the disk every 5 s, from this thread: none from the render thread.)
		while (!m_warmup_stop.load(std::memory_order_relaxed)) {
			for (int i = 0; i < 50 && !m_warmup_stop.load(std::memory_order_relaxed); ++i) {
				std::this_thread::sleep_for(std::chrono::milliseconds(100));
				// (picos-zona) Cada zona cargada: abre la ventana de 10 s de picos y, encendido, sus pipelines de fondo.
				if (const auto generation = SceneTags::Generation(); generation != picos_seen && generation != 0 && m_scene_warmup) {
					picos_seen       = generation;
					picos_scene      = SceneTags::Current();
					picos_pending    = true;
					PicosZona::StartWindow();
					if (PicosZona::On() && picos_scene != SceneTags::None && !picos_done.contains(picos_scene)) {
						picos_done.insert(picos_scene);
						PicosZonaWarm(picos_scene, zone_video);
					}
				}
				if (picos_pending && PicosZona::NowMs() - PicosZona::g_load_ms.load() > 10000) {
					picos_pending = false;
					std::printf("[picos-zona] %s: SLOW Frame >25 ms en los 10 s tras la carga: %u (>33 ms: %u) [%s]\n",
					            SceneTags::Name(picos_scene).c_str(), PicosZona::g_slow25.load(), PicosZona::g_slow33.load(),
					            PicosZona::On() ? "B: ON" : "A: off");
					std::fflush(stdout);
				}
				if (!zone_warm) continue;
				if (const auto generation = SceneTags::Generation(); generation != zone_seen && generation != 0) {
					zone_seen        = generation;
					const auto scene = SceneTags::Current();
					if (scene != SceneTags::None && !m_scenes_warmed.contains(scene)) {
						const auto zone_begin = std::chrono::steady_clock::now();
						WarmScene(scene, zone_video, false, true);
						PipelineCacheLog("[tiron6-zona] {}: hecho en {} ms", SceneTags::Name(scene),
						                 std::chrono::duration_cast<std::chrono::milliseconds>(
						                     std::chrono::steady_clock::now() - zone_begin)
						                     .count());
					}
				}
			}
			Tiron6::Flush();
			Tiron6::UsedFlush(); // (solo-usados)
			if (Tiron6Uso::On() && uso_reports < 2 && !(uso_compute.empty() && uso_graphics.empty())) {
				const int64_t now_ms = std::chrono::duration_cast<std::chrono::milliseconds>(
				                           std::chrono::steady_clock::now().time_since_epoch())
				                           .count();
				if (uso_first_ms < 0 && SceneTags::Generation() != 0) uso_first_ms = now_ms;
				if (uso_first_ms >= 0 && now_ms - uso_first_ms >= (uso_reports == 0 ? 60000 : 180000)) {
					++uso_reports;
					Tiron6Uso::Report(uso_reports == 1 ? 60 : 180, SceneTags::Name(SceneTags::Current()), uso_compute,
					                  uso_graphics, uso_mib_each);
				}
			}
			if (zone_warm && std::chrono::steady_clock::now() - zone_saved >= std::chrono::seconds(15)) {
				(void)SceneTags::Save(); // (a session that ends without Save still teaches its maps)
				zone_saved = std::chrono::steady_clock::now();
			}
		}
	}
}

// (picos-zona, KYTY_PICOS_ZONA=1) Los pipelines de `scene` (graficos y compute, los de su lista de SceneTags) que aun no
// existen: sus programas traducidos (solo esos) y sus pipelines creados por los hilos de fondo del warmup, con la puerta
// de RAM de PicosZona::ShouldStop. Lo que el juego ya creo se queda (WarmPipelines lo quita de la lista). Mide la RAM
// privada antes y despues: MB por pipeline (medida a).
void PipelineCache::PicosZonaWarm(uint32_t scene, uint64_t compute_video) {
	auto&      programs = *m_program_cache;
	const auto begin    = std::chrono::steady_clock::now();
	const auto name     = SceneTags::Name(scene);
	if (!SceneTags::Knows(scene)) {
		std::printf("[picos-zona] %s: zona nueva, sin lista (se apunta para la proxima)\n", name.c_str());
		std::fflush(stdout);
		return;
	}
	const auto avail = LocalPlatform::AvailablePhysicalMemory();
	if (avail < PicosZona::FloorBytes() + (uint64_t {256} << 20u)) {
		std::printf("[picos-zona] %s: no se hace (RAM disponible %llu MiB)\n", name.c_str(),
		            static_cast<unsigned long long>(avail >> 20u));
		std::fflush(stdout);
		return;
	}
	const auto only = SceneTags::Recipes(scene);
	std::vector<std::vector<uint32_t>> records, recipes;
	if (!LocalShaderWarmup::Cache::ReadInputs(m_warmup_path, records, recipes)) {
		std::printf("[picos-zona] %s: la grabacion no se pudo leer\n", name.c_str());
		std::fflush(stdout);
		return;
	}
	std::vector<uint8_t> needed(records.size(), 0);
	std::vector<std::vector<uint32_t>> mine;
	size_t graphics_wanted = 0, compute_wanted = 0;
	for (auto& words: recipes) {
		if (!only.contains(LocalShaderWarmup::RecipeKey(words))) continue;
		LocalShaderWarmup::PipelineRecord recipe;
		LocalShaderWarmup::Reader         reader {words};
		if (!LocalShaderWarmup::VisitPipeline(reader, recipe)) continue;
		if (recipe.compute != LocalShaderWarmup::NoShader) {
			if (recipe.compute >= records.size()) continue;
			needed[recipe.compute] = 1;
			++compute_wanted;
		} else {
			if (recipe.vertex >= records.size() ||
			    (recipe.pixel != LocalShaderWarmup::NoShader && recipe.pixel >= records.size()))
				continue;
			needed[recipe.vertex] = 1;
			if (recipe.pixel != LocalShaderWarmup::NoShader) needed[recipe.pixel] = 1;
			++graphics_wanted;
		}
		mine.push_back(std::move(words));
	}
	const auto mem_before = LocalPlatform::ProcessMemory();
	size_t     graphics_before = 0, compute_before = 0;
	{
		Common::LockGuard lock(m_mutex);
		programs.warming = true;
		programs.warm_records.assign(records.begin(), records.end());
		programs.warm_recipes = std::move(mine);
		graphics_before       = m_graphics_pipelines.size();
		compute_before        = m_compute_pipelines.size();
	}
	PicosZona::g_base_private.store(mem_before.private_bytes);
	PicosZona::g_stopped.store(false);
	PicosZona::g_stop_why.store(0);
	PicosZona::g_gate.store(true, std::memory_order_release);
	programs.TranslateWarmup(m_mutex, true, m_warmup_stop, &needed);
	const auto mem_programs = LocalPlatform::ProcessMemory();
	if (!PicosZona::ShouldStop() && !m_warmup_stop.load(std::memory_order_relaxed))
		WarmPipelines(compute_video, true, &only);
	PicosZona::g_gate.store(false, std::memory_order_release);
	size_t graphics_made = 0, compute_made = 0;
	{
		Common::LockGuard lock(m_mutex);
		graphics_made = m_graphics_pipelines.size() - std::min(m_graphics_pipelines.size(), graphics_before);
		compute_made  = m_compute_pipelines.size() - std::min(m_compute_pipelines.size(), compute_before);
		programs.warming = false;
		programs.ReleaseRetired();
		programs.warm_phase.store(0, std::memory_order_release);
		programs.warm_permutations = {};
		programs.warm_records      = {};
		programs.warm_recipes      = {};
	}
	const auto mem_after = LocalPlatform::ProcessMemory();
	const auto diff      = [](uint64_t a, uint64_t b) { return (static_cast<double>(a) - static_cast<double>(b)) / 1048576.0; };
	const double mb_programs  = diff(mem_programs.private_bytes, mem_before.private_bytes);
	const double mb_pipelines = diff(mem_after.private_bytes, mem_programs.private_bytes);
	const auto   made         = graphics_made + compute_made;
	const int    why          = PicosZona::g_stop_why.load();
	std::printf("[picos-zona] %s: precreados %zu graficos de %zu + %zu compute de %zu en %lld ms; RAM privada %+.0f MB "
	            "(programas %+.0f, pipelines %+.0f = %.3f MB/pipeline); parado por tope: %s; disponible %llu MiB\n",
	            name.c_str(), graphics_made, graphics_wanted, compute_made, compute_wanted,
	            static_cast<long long>(std::chrono::duration_cast<std::chrono::milliseconds>(std::chrono::steady_clock::now() - begin).count()),
	            mb_programs + mb_pipelines, mb_programs, mb_pipelines, made ? mb_pipelines / static_cast<double>(made) : 0.0,
	            why == 1 ? "si (RAM disponible)" : why == 2 ? "si (MB por zona)" : "no",
	            static_cast<unsigned long long>(LocalPlatform::AvailablePhysicalMemory() >> 20u));
	std::fflush(stdout);
}

void PipelineCache::WarmPipelines(uint64_t compute_video, bool background, const std::unordered_set<uint64_t>* only) {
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
	// (port35-1031) KYTY_WARMUP_COMPUTE_FIRST (default 1; 0: recorded order): compute pipelines first, newest first among
	// them. The game makes a missing compute pipeline on the render thread, waiting for it (port logs 10-31: 33-6400 ms
	// each, 88 of them in a session), while a missing graphics pipeline goes to a worker; the warmup ran 137-300 s.
	static const bool compute_first = [] {
		const char* value = std::getenv("KYTY_WARMUP_COMPUTE_FIRST");
		const bool  on    = !(value != nullptr && value[0] == '0');
		std::printf("Shader warmup: compute pipelines first %s (KYTY_WARMUP_COMPUTE_FIRST=0: off)\n", on ? "on" : "off");
		std::fflush(stdout);
		return on;
	}();
	if (compute_first) std::stable_partition(jobs.begin(), jobs.end(), [](const Job& job) { return job.compute != nullptr; });
	if (only != nullptr) {
		// (A later scene's: what an earlier one made, or the game, stays.)
		Common::LockGuard lock(m_mutex);
		std::erase_if(jobs, [&](const Job& job) {
			return job.compute != nullptr ? m_compute_pipelines.contains(job.compute->handle.id) : m_graphics_pipelines.contains(job.key);
		});
	}
	if (background) {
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
			if (PicosZona::ShouldStop()) { ++left; continue; } // (picos-zona: RAM disponible o tope por zona)
			auto& job      = jobs[n];
			auto  pipeline = std::make_unique<Pipeline>();
			if (job.compute) {
				if (compute_full.load(std::memory_order_relaxed)) { ++left; continue; }
				LocalShaderWarmup::Record input;
				if (!decode(job.recipe.compute, input)) { ++skipped; continue; }
				input.compute.stage.program = &job.compute->program;
				CreatePipelineInternal(m_graphics, *pipeline, input.compute, job.compute->handle.module, m_driver_cache);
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
					LocalPlatform::MakeShaderWorkerThread(); // (ds-pc-port47: every CPU)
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
			if (m_warm_cache_only) {
				// (Into the driver cache only: destroyed at once, the game makes its own from that cache when it needs it.)
				for (auto& [n, pipeline]: batch) {
					m_graphics.device.destroyPipeline(pipeline->pipeline, nullptr);
					pipeline = nullptr;
					++compiled;
				}
				// Saved as it goes beside the game (the cache saver waits for compiles to settle, which they do not here).
				if (background && m_driver_cache != nullptr && !m_driver_cache_path.empty() &&
				    compiled / 4000 != (compiled - batch.size()) / 4000) {
					std::lock_guard save(m_main_cache_mutex);
					(void)SaveDriverCache(m_driver_cache, m_driver_cache_path, m_driver_cache_saved_size);
				}
			} else {
				Common::LockGuard lock(m_mutex);
				for (auto& [n, pipeline]: batch) {
					const auto& job   = jobs[n];
					pipeline->recipe  = job.recipe_key;
					// (RECURSOS-JUSTOS) A compute pipeline of the warmup keeps how to make it again (as the game's own:
					// from the main driver cache), its last use now: unbound, idle eviction and the worlds' sweep take
					// it. Before, none had a remake, so all of them (3,746 in 20261125-090852) stayed for the session.
					// (Tiron6) Where the worlds are swept (<= 20 GiB) also those made before the first map (scene
					// generation 0), where KeepsRemake gives none: without it they were never evictable.
					if (VramRecursos::On() && job.compute != nullptr && pipeline->remake == nullptr) {
						LocalShaderWarmup::Record input;
						const bool swept = PipelineEvictSettings().on && SweepsWorldsLeft();
						if (decode(job.recipe.compute, input) && (KeepsRemake(m_graphics, *pipeline, true) || swept)) {
							input.compute.stage.program = &job.compute->program;
							pipeline->remake = std::make_shared<const std::function<void(Pipeline&)>>(
							    [this, info = input.compute, module = job.compute->handle.module](Pipeline& target) {
								    CreatePipelineInternal(m_graphics, target, info, module, m_driver_cache);
							    });
							VramRecursos::g_warm_expulsables.fetch_add(1, std::memory_order_relaxed);
						}
					}
					const bool  added = job.compute != nullptr
					                        ? m_compute_pipelines.try_emplace(job.compute->handle.id, std::move(pipeline)).second
					                        : m_graphics_pipelines.try_emplace(job.key, std::move(pipeline)).second;
					added ? ++compiled : ++present;
				}
			}
			for (auto& [n, pipeline]: batch)
				if (pipeline != nullptr) m_graphics.device.destroyPipeline(pipeline->pipeline, nullptr); // (the game's came first)
			if (const auto done = compiled + present; done / 1000 != (done - batch.size()) / 1000)
				PipelineCacheLog("Pipeline warmup: compiling {}/{}", done, jobs.size());
			if (background) programs.warm_done.store(compiled + present, std::memory_order_relaxed);
			else StartupProgress::Report("Preparing pipelines", compiled + present, jobs.size()); // (the main thread's)
		}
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
		file << features << ' ' << used << '\n';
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

// KYTY_STATIC_BLOBS_FROM_CACHE=1 (the precompile): blobs made of the static pipeline cache's pipelines (loaded as a
// source), compiled only where the driver cannot give them otherwise.
static bool StaticBlobsFromCache() {
	static const bool on = [] {
		const char* value = std::getenv("KYTY_STATIC_BLOBS_FROM_CACHE");
		return value != nullptr && std::string_view(value) == "1";
	}();
	return on;
}

// (up1118, upstream 8fd86d4) As InitializeStaticCache takes them: none of the store's files, all.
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
		return std::filesystem::exists(StaticBlobsPath(), error) || StaticBlobsFromCache() ||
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
		// (niebla2) The features this GPU's translation would use, for the launcher (ds-precompile.cpp CacheCurrent): a store
		// stamped without one is out of date there even when kyty_shader_precompile.exe is older than this exe and
		// does not know it (its --status said "current": 0x40 stayed off and no precompile was offered).
		{
			auto wanted_path = StaticFeaturesPath();
			wanted_path += "-device";
			const auto      wanted = Translate::TranslatorDeviceFeatures();
			std::ifstream   in(wanted_path);
			uint32_t        saved  = 0;
			if (!(in >> saved) || saved != wanted) {
				in.close();
				std::error_code dir_error;
				std::filesystem::create_directories(wanted_path.parent_path(), dir_error);
				std::ofstream(wanted_path, std::ios::trunc) << wanted << '\n';
			}
		}
		// (niebla, chenxiao c3c8c0a7) The loading screen's fog: V_MAD/V_MAC_F32 unfused or not.
		PipelineCacheLog("[niebla] V_MAD_F32 sin fusionar (niebla de la pantalla de carga): {}",
		                 (Translate::TranslatorFeatureSet() & Translate::TranslatorFeatureUnfusedMad) != 0
		                     ? "ACTIVO"
		                     : std::getenv("KYTY_UNFUSED_MAD") != nullptr
		                           ? "apagado (KYTY_UNFUSED_MAD=0)"
		                           : "apagado (cache de shaders anterior: precompila para activarlo)");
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
#ifdef KYTY_STATIC_PRECOMPILE
			// A conversion (StaticBlobsFromCache) takes what the blobs lack from the static pipeline cache too.
			if (!StaticBlobsFromCache()) return;
			create = false;
#else
			return;
#endif
		}
		// None yet: the precompile makes them (and loads no static cache: every shard process would hold one whole,
		// unless it converts one: StaticBlobsFromCache); the emulator takes a static cache from before them.
#ifdef KYTY_STATIC_PRECOMPILE
		if (!StaticBlobsFromCache()) return;
		create = false;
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
	const std::string_view git_hash     = KYTY_GIT_HASH;
	const std::string_view git_revision = KYTY_GIT_REVISION;
	if (const auto* key = std::getenv("KYTY_DRIVER_CACHE_KEY"); key && *key) {
		if (!IsBinaryDriverCacheKey(key)) {
			PipelineCacheLog("Vulkan pipeline cache: disabled (invalid executable fingerprint)");
			return;
		}
		m_driver_cache_key = key;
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
	const uint64_t ram       = LocalPlatform::PhysicalMemory();
	const bool     store     = m_static_binaries != nullptr || m_static_blobs != nullptr;
	// (10-27c) A cache the start menu's precompile warmed with every static recipe is what this PC plays from: kept up
	// to 1/8 of the RAM (2 GiB at most), whatever the store, instead of starting over and compiling them in play again.
	// (Any precompile note, of every recipe or some: a cache the start-up precompile made, never started over.)
	std::error_code noted_error;
	const bool     warmed    = StaticShardsDone(m_driver_cache_path, nullptr, nullptr) == UINT32_MAX ||
	                    std::filesystem::exists(StaticDonePath(m_driver_cache_path), noted_error);
	const auto     ram_limit = [ram, store, warmed](uint64_t limit) {
		constexpr uint64_t StoreLimit = uint64_t {256} << 20u;
		// (10-27c) Never started over: a full precompile of 1.07 is ~2.5 GB on NVIDIA, past the 2 GiB below, and was
		// dropped at the game's start (every pipeline compiled in play again, 7.6 s compute stalls). Up to the file
		// format's 4 GiB.
		if (warmed) return std::numeric_limits<uint64_t>::max(); // (loaded and saved in pieces: no 4 GiB format limit)
		if (ram != 0) limit = std::min(limit, ram >= (uint64_t {24} << 30u) ? ram / 16u : uint64_t {512} << 20u);
		return store ? std::min(limit, StoreLimit) : limit;
	};
	// (ramemu1) KYTY_DRIVER_CACHE_LAZY: on by default up to 20 GB of RAM (=1 any RAM, =0 off) when the static store's
	// binaries make the pipelines (pipeline binaries on, binaries store open) and the main cache is the precompile's
	// (warmed: nothing of it is compiled again in play). Then that file stays on disk and a side cache is used.
	{
		const char* lazy_env = std::getenv("KYTY_DRIVER_CACHE_LAZY");
#ifdef KYTY_STATIC_PRECOMPILE
		const bool lazy_on = false; // (the precompile tool fills the main cache itself)
		(void)lazy_env;
#else
		const bool  lazy_on  = lazy_env != nullptr ? std::string_view(lazy_env) != "0" : (ram != 0 && ram <= (uint64_t {20} << 30u));
#endif
		// (DRV-SIN-CACHE, 11-25) KYTY_DRV_SIN_CACHE (encendido por defecto; =0 como antes): tambien sin la nota de
		// precompilacion (warmed). Log 20261125-195442-560 (16 GB, 8 GB VRAM): la cache principal no tenia nota, se
		// cargo entera (242 MB, 524 ms; el driver la copia en su RAM) y de 4391 pipelines de la sesion solo 6 salieron
		// del driver (4385 de los binarios del almacen estatico; 39 fuera del almacen). Con el almacen de binarios
		// abierto la cache grande se queda en disco y lo nuevo va a la cache lateral (.extra.bin), como KYTY_DRIVER_CACHE_LAZY.
		// (ram-cache1) KYTY_DRIVER_CACHE_LAZY=0 sigue mandando: la principal se carga entera como antes.
		const auto lazy_off_forced = [](const char* e) { return e != nullptr && std::string_view(e) == "0"; };
		static const bool sin_cache = [] {
			const char* v = std::getenv("KYTY_DRV_SIN_CACHE");
			// (ram-cache1, 12-02) Encendido por defecto otra vez (=0 como antes), con cualquier RAM: 16 sesiones del 01-02/12
			// (logs 082557..101710, 205314..020139) cargaron la principal entera (158-159 MiB de archivo, RAM privada
			// +195..+201 MiB cada vez) y de 4500-7000 pipelines por sesion 0-14 no salieron del almacen ni de lo jugado
			// ([variantes] "8 ausentes" en 15 de ellas): solo esas pueden venir de una cache del driver. Con ella en disco
			// (log 20261125-220249) la lateral costo +11 MiB. Lo que falte se compila sin bloquear (rapido sin optimizar
			// primero, optimizado en segundo plano) y queda en la lateral para la siguiente sesion.
			return v != nullptr && v[0] == '1'; // (mem28) como el 28/11 (99125876c): APAGADO por defecto (cache del driver cargada entera), =1 la deja en disco
		}();
#ifdef KYTY_STATIC_PRECOMPILE
		const bool lazy_any = false; // (the precompile tool fills the main cache itself)
		(void)lazy_on;
		(void)sin_cache;
		(void)lazy_off_forced;
#else
		// (ram-cache1) Solo NVIDIA: los datos (16 sesiones, 0-14 pipelines fuera del almacen) son de NVIDIA; en AMD los
		// binarios jugados no se cargan (log 20261130-024829: ~970 compilados cada sesion) y la cache del driver si sirve.
		const bool nvidia   = m_graphics.GetPhysicalDeviceProperties().vendorID == 0x10deu;
		const bool lazy_any = (lazy_on && warmed) || (sin_cache && nvidia && !lazy_off_forced(lazy_env));
#endif
		const auto drv_mem_before = LocalPlatform::ProcessMemory();
		std::error_code drv_size_error;
		const auto      drv_main_size = std::filesystem::file_size(m_driver_cache_path, drv_size_error);
		if (lazy_any && m_static_binaries != nullptr && m_graphics.pipeline_binaries_enabled) {
			auto side = m_driver_cache_path;
			side.replace_extension(".extra.bin");
			std::error_code size_error;
			const auto      main_size = std::filesystem::file_size(m_driver_cache_path, size_error);
			g_main_cache_side         = side;
			PipelineCacheLog("[ramemu1] Vulkan pipeline cache: {} left on disk ({} MiB the driver would copy into RAM; the "
			                 "static store's binaries make the pipelines), side cache {} instead (KYTY_DRIVER_CACHE_LAZY=0: as before)",
			                 Common::PathToString(m_driver_cache_path), size_error ? 0 : static_cast<uint64_t>(main_size >> 20u),
			                 Common::PathToString(side));
			m_driver_cache = LoadDriverCache(side, ram_limit(uint64_t {2} << 30u), m_driver_cache_saved_size);
		} else {
			m_driver_cache = LoadDriverCache(m_driver_cache_path, ram_limit(uint64_t {2} << 30u), m_driver_cache_saved_size);
		}
		// (DRV-SIN-CACHE) Lo que costo en RAM la cache principal del driver (A/B: KYTY_DRV_SIN_CACHE=0 / 1).
		const auto drv_mem_after = LocalPlatform::ProcessMemory();
		std::printf("[drv-cache] KYTY_DRV_SIN_CACHE=%d: cache principal del driver %s (archivo %llu MiB); RAM privada %+lld MiB, "
		            "en RAM %+lld MiB al cargarla; ahorro esperado ~%llu MiB de RAM frente a cargarla (VRAM: 0, el driver la guarda en RAM)\n",
		            sin_cache ? 1 : 0, g_main_cache_side.empty() ? "cargada" : "dejada en disco (cache lateral)",
		            drv_size_error ? 0ull : static_cast<unsigned long long>(drv_main_size >> 20u),
		            (static_cast<long long>(drv_mem_after.private_bytes) - static_cast<long long>(drv_mem_before.private_bytes)) >> 20,
		            (static_cast<long long>(drv_mem_after.working_set) - static_cast<long long>(drv_mem_before.working_set)) >> 20,
		            (g_main_cache_side.empty() || drv_size_error) ? 0ull : static_cast<unsigned long long>(drv_main_size >> 20u));
		std::fflush(stdout);
	}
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
	// (ram-cache1) KYTY_DRV_SIN_CACHE_TABLA (encendido por defecto; =0 como antes): la cache de los pipelines en modo
	// tabla (177 MB de archivo en los logs del 01-02/12) tambien se queda en disco cuando el almacen de binarios hace los
	// pipelines: los de modo tabla salen de el como los demas (pipelines fuera del almacen y de lo jugado: 0-14 por
	// sesion, todos los tipos juntos) y el driver de NVIDIA copiaba el archivo entero en su RAM. Lo nuevo va a la
	// lateral <cache>.table.extra.bin; el archivo grande nunca se sobrescribe (=0 lo vuelve a cargar tal cual).
	{
		static const bool sin_tabla = [] {
			const char* v = std::getenv("KYTY_DRV_SIN_CACHE_TABLA");
			return v != nullptr && v[0] == '1'; // (mem28) como el 28/11 (99125876c): APAGADO por defecto, =1 la deja en disco
		}();
		const auto      mem_before = LocalPlatform::ProcessMemory();
		std::error_code size_error;
		const auto      table_size = std::filesystem::file_size(m_table_cache_path, size_error);
#ifdef KYTY_STATIC_PRECOMPILE
		const bool side = false;
#else
		const bool side = sin_tabla && m_static_binaries != nullptr && m_graphics.pipeline_binaries_enabled &&
		                  m_graphics.GetPhysicalDeviceProperties().vendorID == 0x10deu; // (solo NVIDIA, como la principal)
#endif
		if (side) {
			g_table_cache_side = m_table_cache_path;
			g_table_cache_side.replace_extension(".extra.bin"); // (<cache>.table.extra.bin)
			m_table_cache = LoadDriverCache(g_table_cache_side, ram_limit(uint64_t {2} << 30u), m_table_cache_saved_size);
		} else {
			m_table_cache = LoadDriverCache(m_table_cache_path, ram_limit(uint64_t {2} << 30u), m_table_cache_saved_size);
		}
		const auto mem_after = LocalPlatform::ProcessMemory();
		std::printf("[drv-cache] KYTY_DRV_SIN_CACHE_TABLA=%d: cache de modo tabla %s (archivo %llu MiB); RAM privada %+lld MiB, "
		            "en RAM %+lld MiB al cargarla (con ella cargada entera: ~su tamano o algo mas)\n",
		            sin_tabla ? 1 : 0, side ? "dejada en disco (cache lateral .table.extra.bin)" : "cargada",
		            size_error ? 0ull : static_cast<unsigned long long>(table_size >> 20u),
		            (static_cast<long long>(mem_after.private_bytes) - static_cast<long long>(mem_before.private_bytes)) >> 20,
		            (static_cast<long long>(mem_after.working_set) - static_cast<long long>(mem_before.working_set)) >> 20);
		std::fflush(stdout);
	}
	if (m_table_cache == nullptr) return;
	m_table_cache_saver = std::jthread([this, store_sized = store](std::stop_token stop) {
		LocalPlatform::SetThreadName("Kyty.TableCache");
		LocalPlatform::MakeShaderWorkerThread(); // (ds-pc-port47: every CPU)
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
			// A big main cache (a full precompile's: GBs) is not saved during play, only at the exit (Save): the driver
			// serializes it whole (vkGetPipelineCacheData, ~2x its size in RAM) with the cache locked, and every pipeline
			// the game made from it waited, seconds a save. Its in-play additions are few (the precompile holds the rest).
			constexpr size_t BigCache = size_t {512} << 20u;
			if (const auto done = m_main_pipelines_done.load(std::memory_order_acquire);
			    done != main_saved && m_driver_cache_saved_size < BigCache && settled(m_main_pipeline_last_done, main_at)) {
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
	const auto load_begin   = std::chrono::steady_clock::now();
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
		// Loaded whole only with RAM to spare: the file's bytes and the driver's copy of them (NVIDIA copies a loaded
		// cache whole) are ~2x its size at once. A 4+ GiB cache on a PC short of free RAM held the game on a black
		// screen while Windows paged; then it is not loaded, as before the 4 GiB fix (its pipelines compile in play).
		const uint64_t available = LocalPlatform::AvailablePhysicalMemory();
		if (file_size > (uint64_t {1} << 30u) && available != 0 && available < file_size * 5 / 2 + (uint64_t {2} << 30u)) {
			file.Close();
			PipelineCacheLog("Vulkan pipeline cache: {} not loaded ({} MiB; {} MiB of RAM free, too little to load it)", path,
			                 file_size >> 20u, available >> 20u);
		} else if (file_size > limit) {
			file.Close();
			PipelineCacheLog("Vulkan pipeline cache: starting {} over ({} bytes, limit {})", path, file_size, limit);
			std::error_code done_error;
			std::filesystem::remove(StaticDonePath(file_path), done_error);
		} else if (file_size >= signature.size() + sizeof(uint64_t)) {
			std::string cached_signature(signature.size(), '\0');
			uint64_t    payload_hash = 0;
			initial_data.resize(file_size - signature.size() - sizeof(payload_hash));
			uint32_t signature_read = 0;
			uint32_t hash_read      = 0;
			uint32_t payload_read   = 0;
			file.Read(cached_signature.data(), static_cast<uint32_t>(cached_signature.size()),
			          &signature_read);
			file.Read(&payload_hash, sizeof(payload_hash), &hash_read);
			// In pieces: a full precompile's cache can pass 4 GiB (File::Read takes 32-bit sizes). Past 4 GiB it was
			// "invalid file size": the game started with an empty cache and compiled every pipeline in play, and the
			// precompile's merge started over from nothing.
			uint64_t payload_total = 0;
			for (bool more = true; more && payload_total < initial_data.size();) {
				const auto piece = static_cast<uint32_t>(std::min<uint64_t>(initial_data.size() - payload_total, uint64_t {1} << 30u));
				payload_read     = 0;
				file.Read(initial_data.data() + payload_total, piece, &payload_read);
				payload_total += payload_read;
				more = payload_read == piece;
			}
			file.Close();
			if (signature_read != cached_signature.size() || hash_read != sizeof(payload_hash) ||
			    payload_total != initial_data.size() || cached_signature != signature ||
			    XXH3_64bits(initial_data.data(), initial_data.size()) != payload_hash) {
				initial_data.clear();
				PipelineCacheLog(
				    "Vulkan pipeline cache: invalidating {} (driver, emulator, or data mismatch)",
				    path);
				std::error_code done_error;
				std::filesystem::remove(StaticDonePath(file_path), done_error);
			}
		} else {
			file.Close();
			PipelineCacheLog("Vulkan pipeline cache: invalidating {} (invalid file size)", path);
			// (As the branches above: a cache the game cannot load is not warmed any more. Kept, the launcher took it for
			// complete at every start and never precompiled again, and the game compiled every pipeline in play.)
			std::error_code done_error;
			std::filesystem::remove(StaticDonePath(file_path), done_error);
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
		std::error_code done_error;
		std::filesystem::remove(StaticDonePath(file_path), done_error); // (the launcher precompiles it again)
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
		PipelineCacheLog("Vulkan pipeline cache: loaded {} bytes from {} in {} ms", initial_data.size(), path,
		                 std::chrono::duration_cast<std::chrono::milliseconds>(std::chrono::steady_clock::now() - load_begin).count());
	} else {
		PipelineCacheLog("Vulkan pipeline cache: initialized empty");
	}
	return cache;
}

// Written to a temporary file renamed to `file_path`, unless nothing compiled since it was loaded or saved
// (`saved_size`). The cache stays in use: a save right after the warmup destroyed it, so nothing compiled later
// in that session (native XPR variants, first uses, optimized builds) was cached or saved at the exit.
bool PipelineCache::SaveDriverCache(vk::PipelineCache cache, const std::filesystem::path& requested_path,
                                    size_t& saved_size) {
	// (ramemu1) The main cache left on disk: what this session compiled goes to the side cache, never over it.
	const std::filesystem::path& file_path =
	    (cache == m_driver_cache && !g_main_cache_side.empty())  ? g_main_cache_side
	    : (cache == m_table_cache && !g_table_cache_side.empty()) ? g_table_cache_side // (ram-cache1)
	                                                              : requested_path;
	size_t               size = 0;
	vk::Result           result;
	std::vector<uint8_t> payload;
	for (uint32_t attempt = 0; attempt < 3; attempt++) {
		size   = 0;
		result = m_graphics.device.getPipelineCacheData(cache, &size, nullptr);
		if (result != vk::Result::eSuccess || size == 0) {
			break;
		}
		if (size == saved_size) return true;
		payload.resize(size);
		result = m_graphics.device.getPipelineCacheData(cache, &size, payload.data());
		if (result != vk::Result::eIncomplete) {
			break;
		}
	}
	if (result != vk::Result::eSuccess || size == 0) {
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
	uint64_t     payload_written = 0;
	if (file.Create(temp_path)) {
		file.Write(prefix.data(), static_cast<uint32_t>(prefix.size()), &prefix_written);
		// In pieces (File::Write takes 32-bit sizes): a cache past 4 GiB was "save failed" and never written.
		for (bool more = true; more && payload_written < payload.size();) {
			const auto piece   = static_cast<uint32_t>(std::min<uint64_t>(payload.size() - payload_written, uint64_t {1} << 30u));
			uint32_t   written = 0;
			file.Write(payload.data() + payload_written, piece, &written);
			payload_written += written;
			more = written == piece;
		}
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
	const bool inputs_saved = m_program_cache->warmup.Save();
	if (m_program_cache->table_recording.Enabled()) { // (TABLA-PRECARGA)
		if (m_program_cache->table_recording.Save())
			PipelineCacheLog("[tabla-precarga] guardados {} programas en modo tabla", m_program_cache->table_recording.records.size());
		else PipelineCacheLog("[tabla-precarga] no se pudo guardar");
	}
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
	Tiron6::Flush(); // (tiron6)
	Tiron6::UsedFlush(); // (solo-usados)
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
	return ShaderRecompiler::IR::TraceLinearSrtReads(*found->second.first->resource_plan, runtime, trace);
}

std::shared_ptr<const ShaderRecompiler::IR::LinearSrtPlan> PipelineCache::LinearPlan(
    const ShaderRecompiler::IR::CompiledShaderInfo& program) {
	Common::LockGuard lock(m_mutex);
	auto&             cache = *m_program_cache;
	const auto        found = FindProgramSource(cache, program);
	if (found == cache.by_program.end()) return {};
	cache.EnsurePlan(*found->second.first);
	return found->second.first->resource_plan->linear_srt;
}

ShaderRecompiler::IR::SrtUserDataUse PipelineCache::UserDataUse(const ShaderRecompiler::IR::CompiledShaderInfo& program) {
	Common::LockGuard lock(m_mutex);
	auto&             cache = *m_program_cache;
	const auto        found = FindProgramSource(cache, program);
	if (found == cache.by_program.end()) return {};
	cache.EnsurePlan(*found->second.first);
	return ShaderRecompiler::IR::UserDataUse(*found->second.first->resource_plan);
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
	if (!ShaderRecompiler::IR::MaterializeResources(*source->resource_plan, observed_runtime.Get(),
	                                                resources, specialization, &report,
	                                                &source->specialization_guard, &borrowed)) {
		return false;
	}
	return (borrowed != nullptr ? *borrowed : specialization) == permutation->specialization;
}

// (mh-pipelines) The per-thread results of ProgramCache::Get and of the async graphics/compute pipeline requests.
thread_local bool                                     PipelineCache::ProgramCache::table_pending = false;
thread_local std::shared_ptr<const std::atomic<bool>> PipelineCache::ProgramCache::table_waiting;
thread_local bool                                     PipelineCache::ProgramCache::normal_async = false;
thread_local std::shared_ptr<const std::atomic<bool>> PipelineCache::m_pipeline_waiting;

PipelineCache::GraphicsPrograms PipelineCache::GetGraphicsPrograms(
    const HW::VertexShaderInfo& vertex_regs, const HW::PixelShaderInfo& pixel_regs,
    const HW::ShaderRegisters& sh, const HW::Context& context, const HW::UserConfig& user_config,
    std::span<const Prospero::ColorComponentMapping, 8> target_export_mapping, bool pixel_active,
    ShaderVertexInputInfo& vertex_info, ShaderPixelInputInfo& pixel_info, bool table_mode,
    std::array<uint32_t, 2> table_portable) {
	LiveCensus::Scope census(LiveCensus::GraphicsPrograms, 0);
	m_program_cache->table_pending = false;
	m_program_cache->table_waiting.reset();
	// Reused per thread: every normal-path draw prepares both (their user data were new vectors).
	thread_local ShaderParams vertex_params, pixel_params;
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
	Common::LockGuard lock(m_mutex);
	uint32_t          push_data_cursor =
	    mesh_active ? ShaderRecompiler::IR::PushData::MeshDrawDwordCount : 0;
	GraphicsPrograms  result;
	if (pixel_active) {
		pixel_info.lod_stats_subgroup = m_graphics.fragment_subgroup_reduction;
		result.pixel = m_program_cache->Get(pixel_params, pixel_info, push_data_cursor, table_mode, table_portable[1]);
	}
	result.vertex = m_program_cache->Get(vertex_params, vertex_info, push_data_cursor, table_mode, table_portable[0]);
	return result;
}

// (mt paso 5b.1) T: ver ProgramCache::FindMt.
ShaderProgram PipelineCache::FindProgramMt(const ShaderParams& params, ShaderVertexInputInfo& info, uint32_t& push_cursor,
                                           uint32_t& motivo) const {
	return m_program_cache->FindMt(params, info, push_cursor, motivo);
}
ShaderProgram PipelineCache::FindProgramMt(const ShaderParams& params, ShaderPixelInputInfo& info, uint32_t& push_cursor,
                                           uint32_t& motivo) const {
	return m_program_cache->FindMt(params, info, push_cursor, motivo);
}
ShaderProgram PipelineCache::FindProgramMt(const ShaderParams& params, ShaderComputeInputInfo& info, uint32_t& push_cursor,
                                           uint32_t& motivo) const {
	return m_program_cache->FindMt(params, info, push_cursor, motivo);
}

bool PipelineCache::TakeMaterializationFailure() {
	return std::exchange(g_materialization_failed, false);
}

ShaderProgram PipelineCache::GetComputeProgram(const HW::ComputeShaderInfo& regs,
                                               const HW::ShaderRegisters&   sh,
                                               ShaderComputeInputInfo&      input_info,
                                               std::string* unevaluated, bool table_mode, uint32_t table_portable) {
	input_info.host_subgroup_size = m_graphics.SupportsComputeWave64() ? 64u : 32u;
	// Reused per thread: every dispatch prepares one (its user data was a new vector each time).
	thread_local ShaderParams params;
	PrepareProgramInto(regs, sh, input_info, params);
	// [cara-amd] Demon's Souls: the face of the character is composed at load and compressed to BC3/BC7 by two table-mode
	// compute programs (textureCache.cpp, BlockTexelRefusal). Only AMD GPUs drew it black, and FMT-AMD's simulation of every
	// other AMD-only translation difference on an NVIDIA GPU did not (logs 20261130-030534/030914/041846). What remains is
	// the native wave64 (64-lane subgroups, RDNA3/4) those two run with there: here they get the 32-lane emulation every
	// NVIDIA GPU runs them with (its own key: shader.cpp puts host_subgroup_size in it; shaders.cpp then requires 32).
	// Nothing changes where wave64 is already emulated (NVIDIA, RDNA2). KYTY_CARA_AMD=0: native wave64 as before.
	if (input_info.host_subgroup_size == 64u && (params.hash == 0x55d35da67c9a387aull || params.hash == 0xb59223a986bb112eull)) {
		static const bool cara_amd = [] {
			const char* v = std::getenv("KYTY_CARA_AMD");
			return v == nullptr || v[0] == '\0' || v[0] != '0';
		}();
		static std::atomic<uint32_t> cara_said {0};
		const uint32_t bit = params.hash == 0x55d35da67c9a387aull ? 1u : 2u;
		if (cara_amd) input_info.host_subgroup_size = 32u;
		if ((cara_said.fetch_or(bit, std::memory_order_relaxed) & bit) == 0) {
			std::printf("[cara-amd] cs=%016llx: %s\n", static_cast<unsigned long long>(params.hash),
			            cara_amd ? "wave64 emulado en subgrupos de 32 (como NVIDIA), no nativo"
			                     : "wave64 nativo (KYTY_CARA_AMD=0)");
			LOGF("[cara-amd] cs=%016llx: %s\n", static_cast<unsigned long long>(params.hash),
			     cara_amd ? "wave64 emulated on 32-lane subgroups" : "native wave64 (KYTY_CARA_AMD=0)");
		}
	}
	Common::LockGuard lock(m_mutex);
	// With KYTY_PAINT_LIVE: each compute program's guest address and hash, once (the live groups
	// name addresses; KYTY_SHADER_DUMP_ONLY takes hashes).
	{
		static const bool live = [] {
			const char* v = std::getenv("KYTY_PAINT_LIVE");
			return v != nullptr && v[0] != '\0' && v[0] != '0';
		}();
		static std::unordered_set<uint64_t> said;
		if (live && said.insert(params.Base()).second) {
			std::printf("[cs-hash] %llx = %016llx\n", static_cast<unsigned long long>(params.Base()),
			            static_cast<unsigned long long>(params.hash));
		}
	}
	m_program_cache->table_pending = false;
	m_program_cache->table_waiting.reset();
	uint32_t          push_data_cursor = 0;
	g_unevaluated     = unevaluated;
	m_program_cache->normal_async = !table_mode && CsFondo::t_request; // (cs-fondo)
	CsFondo::t_request            = false;
	const auto program = m_program_cache->Get(params, input_info, push_data_cursor, table_mode, table_portable);
	m_program_cache->normal_async = false;
	g_unevaluated     = nullptr;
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

PipelineCache::Pipeline* PipelineCache::CreateGraphicsPipelineImpl(
    std::span<const RenderColorInfo> colors, const RenderDepthInfo& depth,
    const ShaderVertexInputInfo& vs_input_info, CommandBuffer& command,
    const ShaderPixelInputInfo* ps_input_info, vk::PrimitiveTopology topology,
    bool primitive_restart_enable, const ShaderProgram& vertex_program,
    const ShaderProgram& pixel_program, bool native_bindings, bool async) {
	KYTY_PROFILER_BLOCK("PipelineCache::CreatePipeline(Gfx)", profiler::colors::DeepOrangeA200);

	EXIT_IF(colors.size() > RENDER_COLOR_ATTACHMENTS_MAX);
	EXIT_IF(!vertex_program);
	const bool ps_active = ps_input_info != nullptr;
	EXIT_IF(ps_active && !pixel_program);
	const auto color_count = static_cast<uint32_t>(colors.size());

	// (cache-mt) The key is built before m_mutex (it reads only the command's registers and the inputs), so a hit
	// can be found without it; m_mutex and PromoteOptimized come right after, before any lookup, as before.
	auto& ctx = command.GetRegisters();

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

	// (cache-mt) KYTY_CACHE_MT: a hit without m_mutex (index by the key's 64-bit hash, full key compared).
	const uint64_t mt_hash = CacheMt::Mode() != 0 ? NativeGraphicsPipelineKeyHash {}(key) : 0;
	Pipeline* const fast  = FindGraphicsFast(key, mt_hash);
	if (fast != nullptr && CacheMt::Mode() == 1) return CacheMt::Note(true, CacheMt::GraphicsPipelines), fast;

	Common::LockGuard lock(m_mutex);
	PromoteOptimized();

	const bool indexed = kyty_local_pipeline_index_mode.load(std::memory_order_relaxed) != 0;
	if (indexed) {
		if (auto found = m_native_graphics_pipelines.find(key);
		    found != m_native_graphics_pipelines.end()) {
			if (CacheMt::Mode() != 0) GraphicsLockedHit(key, found->second, mt_hash, fast);
			return found->second;
		}
	}
	if (auto iter = m_graphics_pipelines.find(key); iter != m_graphics_pipelines.end()) {
		if (indexed) {
			m_native_graphics_pipelines.emplace(key, iter->second.get());
		}
		if (CacheMt::Mode() != 0) GraphicsLockedHit(key, iter->second.get(), mt_hash, fast);
		return iter->second.get();
	}
	if (CacheMt::Mode() != 0) GraphicsLockedHit(key, nullptr, mt_hash, fast);

	if (async) {
		if (auto pending = m_pending_graphics_pipelines.find(key);
		    pending != m_pending_graphics_pipelines.end()) {
			if (!pending->second->done.load(std::memory_order_acquire)) {
				m_pipeline_waiting = std::shared_ptr<const std::atomic<bool>>(pending->second, &pending->second->done);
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
		(table ? TableWorkers() : Workers()).Push([this, job, table] {
			// (KYTY_HITCH_LOG_MS: a pipeline no cache held, compiled while its draws took another path.)
			SlowLog::Scope slow([&](double ms) {
				const auto* pixel = job->ps_active ? job->ps_input_info.stage.program : nullptr;
				std::printf("SLOW AsyncGraphicsPipeline %.1f ms %s VS=0x%016llx PS=0x%016llx; %s\n", ms, table ? "table" : "native",
				            static_cast<unsigned long long>(job->vs_input_info.stage.program->shader_hash),
				            static_cast<unsigned long long>(pixel != nullptr ? pixel->shader_hash : 0), LastPipelineStoreOutcome());
			}, SlowLog::HitchThreshold());
			CreatePipelineInternal(m_graphics, *job->pipeline, job->rendering, job->vertex_input,
			                       job->vs_input_info, job->vertex_program,
			                       job->ps_active ? &job->ps_input_info : nullptr, job->pixel_program,
			                       job->static_params, table ? TablePipelineCache() : m_driver_cache,
			                       job->native_bindings);
			CountRuntimePipeline(LastPipelineFromStore());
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
		});
		LiveCounters::Add(LiveCounters::AsyncPipelines);
		m_pipeline_waiting = std::shared_ptr<const std::atomic<bool>>(job, &job->done);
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
		g_render_pipeline_hitches.fetch_add(1, std::memory_order_relaxed);
		std::printf("SLOW CreateGraphicsPipeline %.1f ms VS=%llu PS=%llu VS=0x%016llx PS=0x%016llx; %s\n", ms,
		            static_cast<unsigned long long>(vs_id), static_cast<unsigned long long>(ps_id),
		            static_cast<unsigned long long>(vs != nullptr ? vs->shader_hash : 0),
		            static_cast<unsigned long long>(ps != nullptr ? ps->shader_hash : 0), LastPipelineStoreOutcome());
	}, SlowLog::HitchThreshold());
	LiveCensus::WaitScope compiling(LiveCensus::WaitCompile);
	// (The render thread's own waits: the slow frame lines' translate/pipeline counts.)
	std::optional<LiveCounters::ScopedUs> graphics_timed;
	if (LiveCensus::g_render) {
		LiveCounters::Add(LiveCounters::GraphicsPipelines);
		graphics_timed.emplace(LiveCounters::GraphicsPipelineUs);
	}
	auto cached = std::make_unique<Pipeline>();
	LogPipelineTrace("CreatePipelineInternal begin", vs_id, ps_id);
	const auto create_begin = std::chrono::steady_clock::now();
	CreatePipelineInternal(m_graphics, *cached, rendering, key.vertex_input, vs_input_info,
	                       vertex_program, ps_input_info, pixel_program, static_params,
	                       m_driver_cache, native_bindings, FirstBuild(m_graphics));
	const bool from_store = LastPipelineFromStore();
	CountRuntimePipeline(from_store);
	m_render_pipelines++;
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
		if (Tiron6::On() && Tiron6::GraphicsOn()) Tiron6::Note(iter->second->recipe); // (tiron10: a graphics seed)
	}

	return iter->second.get();
}

PipelineCache::Pipeline&
PipelineCache::CreateComputePipeline(const ShaderComputeInputInfo& input_info,
                                     const ShaderProgram&          compute_program) {
	KYTY_PROFILER_BLOCK("PipelineCache::CreatePipeline(Compute)", profiler::colors::RedA100);

	EXIT_IF(!compute_program);

	Pipeline* const fast = FindComputeFast(compute_program.id); // (cache-mt)
	if (fast != nullptr && CacheMt::Mode() == 1) return CacheMt::Note(true), *fast;

	Common::LockGuard lock(m_mutex);
	PromoteOptimized();

	if (auto* hit = ComputeLockedHit(compute_program.id, fast)) return *hit;

	if (graphics_debug_dump_enabled()) {
		ShaderDbgDumpInputInfo(input_info);
	}

	SlowLog::Scope create_slow([&](double ms) {
		const auto* cs = input_info.stage.program;
		g_render_pipeline_hitches.fetch_add(1, std::memory_order_relaxed);
		std::printf("SLOW CreateComputePipeline %.1f ms CS=%llu CS=0x%016llx; %s\n", ms,
		            static_cast<unsigned long long>(compute_program.id),
		            static_cast<unsigned long long>(cs != nullptr ? cs->shader_hash : 0), LastPipelineStoreOutcome());
	}, SlowLog::HitchThreshold());
	LiveCensus::WaitScope compiling(LiveCensus::WaitCompile);
	// (The render thread's own waits: the slow frame lines' translate/pipeline counts.)
	std::optional<LiveCounters::ScopedUs> compute_timed;
	if (LiveCensus::g_render) {
		LiveCounters::Add(LiveCounters::ComputePipelines);
		compute_timed.emplace(LiveCounters::ComputePipelineUs);
	}
	auto       cached       = std::make_unique<Pipeline>();
	const auto create_begin = std::chrono::steady_clock::now();
	CreatePipelineInternal(m_graphics, *cached, input_info, compute_program.module, m_driver_cache,
	                       FirstBuild(m_graphics));
	const bool from_store = LastPipelineFromStore();
	CountRuntimePipeline(from_store);
	m_render_pipelines++;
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
		Tiron6::Note(iter->second->recipe); // (tiron6: a seed for the next session's warm)
	}

	return *iter->second;
}
bool PipelineCache::TablePending() const {
	return m_program_cache->table_pending;
}

std::shared_ptr<const std::atomic<bool>> PipelineCache::TableWaiting() const {
	return m_program_cache->table_waiting;
}

PipelineCache::Pipeline* PipelineCache::TryCreateComputePipeline(const ShaderComputeInputInfo& input_info,
                                                                 const ShaderProgram&          compute_program) {
	EXIT_IF(!compute_program);
	Pipeline* const fast = FindComputeFast(compute_program.id); // (cache-mt)
	if (fast != nullptr && CacheMt::Mode() == 1) return CacheMt::Note(true), fast;
	Common::LockGuard lock(m_mutex);
	PromoteOptimized();
	if (auto* hit = ComputeLockedHit(compute_program.id, fast)) return hit;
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
	TableWorkers().Push([this, job] { // (table dispatches' pipelines)
		SlowLog::Scope slow([&](double ms) {
			std::printf("SLOW AsyncComputePipeline %.1f ms table CS=0x%016llx; %s\n", ms,
			            static_cast<unsigned long long>(job->input_info.stage.program->shader_hash), LastPipelineStoreOutcome());
		}, SlowLog::HitchThreshold());
		CreatePipelineInternal(m_graphics, *job->pipeline, job->input_info, job->module, TablePipelineCache(),
		                       PipelineBuild::Full, true);
		CountRuntimePipeline(LastPipelineFromStore());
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

// (render2, KYTY_ASYNC_COMPUTE_PIPELINES) See pipelineCache.h. What a worker makes is what CreateComputePipeline makes
// (FirstBuild, the main driver cache, no native bindings); what CreateComputePipeline does after the driver's call
// (the remake, the optimized build, the recording's recipe) is done here, on the GPU thread under m_mutex, when the
// finished pipeline is taken in.
PipelineCache::Pipeline* PipelineCache::TryCreateComputePipelineAsync(const ShaderComputeInputInfo& input_info,
                                                                      const ShaderProgram& compute_program, AsyncCompute how,
                                                                      bool* compiling) {
	EXIT_IF(!compute_program);
	if (compiling != nullptr) *compiling = false;
	std::shared_ptr<PendingComputePipeline> job;
	Pipeline* const fast = FindComputeFast(compute_program.id); // (cache-mt)
	if (fast != nullptr && CacheMt::Mode() == 1) return CacheMt::Note(true), fast;
	{
		Common::LockGuard lock(m_mutex);
		PromoteOptimized();
		if (auto* hit = ComputeLockedHit(compute_program.id, fast)) {
			// (Made meanwhile by CreateComputePipeline: the worker's copy, if any, stays with its job until the end.)
			return hit;
		}
		if (auto pending = m_pending_normal_compute_pipelines.find(compute_program.id);
		    pending != m_pending_normal_compute_pipelines.end()) {
			job = pending->second;
		} else if (how == AsyncCompute::Queue) {
			job             = std::make_shared<PendingComputePipeline>();
			job->input_info = input_info;
			job->module     = compute_program.module;
			m_pending_normal_compute_pipelines.emplace(compute_program.id, job);
			const auto build = FirstBuild(m_graphics);
			Workers().PushFront([this, job, build] {
				const auto begin = std::chrono::steady_clock::now();
				SlowLog::Scope slow([&](double ms) {
					std::printf("SLOW AsyncComputePipeline %.1f ms normal CS=0x%016llx; %s\n", ms,
					            static_cast<unsigned long long>(job->input_info.stage.program->shader_hash),
					            LastPipelineStoreOutcome());
				}, SlowLog::HitchThreshold());
				CreatePipelineInternal(m_graphics, *job->pipeline, job->input_info, job->module, m_driver_cache, build);
				job->from_store = LastPipelineFromStore();
				CountRuntimePipeline(job->from_store);
				MainPipelineDone();
				m_async_compute_us.fetch_add(static_cast<uint64_t>(std::chrono::duration_cast<std::chrono::microseconds>(
				                                                       std::chrono::steady_clock::now() - begin)
				                                                       .count()),
				                             std::memory_order_relaxed);
				m_async_compute_done.fetch_add(1, std::memory_order_relaxed);
				job->done.store(true, std::memory_order_release);
			});
			LiveCounters::Add(LiveCounters::AsyncPipelines);
		}
		if (job != nullptr && !job->done.load(std::memory_order_acquire) && how != AsyncCompute::Block) {
			if (compiling != nullptr) *compiling = true;
			m_pipeline_waiting = std::shared_ptr<const std::atomic<bool>>(job, &job->done);
			return nullptr;
		}
	}
	if (job == nullptr) {
		// (Neither made nor compiling.)
		return how == AsyncCompute::Block ? &CreateComputePipeline(input_info, compute_program) : nullptr;
	}
	// (Block: the worker has it, or will take it ahead of its queue. Not under m_mutex: the workers' other jobs go on.)
	while (!job->done.load(std::memory_order_acquire)) {
		// (The window closes: the workers drop the jobs still queued. The caller skips its dispatch.)
		if (m_stopping.load(std::memory_order_relaxed)) return nullptr;
		std::this_thread::yield();
	}
	Common::LockGuard lock(m_mutex);
	if (auto iter = m_compute_pipelines.find(compute_program.id); iter != m_compute_pipelines.end()) return iter->second.get();
	auto pending = m_pending_normal_compute_pipelines.find(compute_program.id);
	// (Only the GPU thread takes jobs in: the job is still there.)
	EXIT_IF(pending == m_pending_normal_compute_pipelines.end() || pending->second != job || job->pipeline == nullptr);
	auto       finished   = std::move(job->pipeline);
	const bool from_store = job->from_store;
	m_pending_normal_compute_pipelines.erase(pending);
	EXIT_NOT_IMPLEMENTED(finished->pipeline == nullptr || finished->pipeline_layout == nullptr);
	auto [iter, inserted] = m_compute_pipelines.emplace(compute_program.id, std::move(finished));
	EXIT_IF(!inserted);
	m_render_pipelines++;
	// (As CreateComputePipeline, from here on.)
	const auto make = [this, kept_info = job->input_info, module = job->module](PipelineBuild build) {
		return [=, this](Pipeline& target) { CreatePipelineInternal(m_graphics, target, kept_info, module, m_driver_cache, build); };
	};
	if (KeepsRemake(m_graphics, *iter->second, from_store))
		iter->second->remake = std::make_shared<const std::function<void(Pipeline&)>>(make(PipelineBuild::Full));
	BuildOptimized(*iter->second, make(PipelineBuild::Optimize));
	LocalShaderWarmup::PipelineRecord recipe;
	recipe.compute = m_program_cache->RecordedIndex(compute_program);
	if (recipe.compute != LocalShaderWarmup::NoShader) {
		m_program_cache->warmup.AddPipeline(recipe);
		iter->second->recipe = LocalShaderWarmup::RecipeKey(recipe);
		Tiron6::Note(iter->second->recipe); // (tiron6: a seed for the next session's warm)
	}
	return iter->second.get();
}
#ifdef KYTY_STATIC_PRECOMPILE
#include "staticPrecompile.inc"
#endif

} // namespace Libs::Graphics
