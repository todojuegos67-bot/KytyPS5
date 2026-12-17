// (fork-weave-rt2, trozo 1) Ver hwrt-scene.h. Portado de kyty-base-multihilo (src/local/hwrt-scene.cpp): la captura, el
// gather a mundo, los BLAS / refits y el TLAS, tal cual; fuera quedan el material (KYTY_HWRT_REFL_MATERIAL), el agua,
// la vista de depuracion, BB_PATHTRACING (sus ambitos del frame map no existen en este fork) y los efectos.
#include "local/hwrt-scene.h"

#include "graphics/host_gpu/renderer/pipeline/moduleStore.h"
#include "local/frame-gen.h"
#include "local/hwrt-puro.h"
#include "local/rt-weave.h"
#if defined(KYTY_LOCAL_VULKAN_RECORDING)
#include "local/vulkan-recording.h"
#endif
#include "gpu_tiler_shaders/hwrt_gather_spv.h"

#include <algorithm>
#include <array>
#include <atomic>
#include <chrono>
#include <cmath>
#include <cstddef>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <deque>
#include <functional>
#include <memory>
#include <mutex>
#include <string>
#include <unordered_map>

namespace Libs::Graphics::HwScene {
static_assert(CursorDword == Puro::CursorDwordPuro);
namespace {

using Puro::Invert4;
using Puro::Mix;
using Puro::SpirvPatcher;

constexpr uint32_t Slots        = 4;     // ranuras de fotograma de los anillos que escribe la CPU
constexpr uint32_t MaxRecords   = 16384; // por ranura (los registros 0..63 de una ranura no capturan nada)
constexpr uint32_t NullRecords  = 64;
constexpr uint32_t MaxEntries   = 24576;
constexpr uint32_t MaxInstances = 32768; // TLAS
constexpr uint32_t MaxChecks    = 256;   // comparaciones por ranura

uint32_t EnvU32(const char* name, uint32_t fallback) {
	const char* value = std::getenv(name);
	if (value == nullptr || *value == '\0') return fallback;
	return static_cast<uint32_t>(std::strtoul(value, nullptr, 10));
}
// Vertices capturados por fotograma (16 B cada uno): KYTY_HWRT_VERTICES (6 Mi = 96 MiB).
uint32_t MaxCaptureVertices() {
	static const uint32_t v = std::clamp(EnvU32("KYTY_HWRT_VERTICES", 6u << 20u), 1u << 18u, 16u << 20u);
	return v;
}
// KYTY_HWRT_BUILDS (48): mallas nuevas por fotograma como mucho; KYTY_HWRT_BUILD_TRIS (400000): sus triangulos.
uint32_t BuildsPerFrame() { static const uint32_t v = std::max(1u, EnvU32("KYTY_HWRT_BUILDS", 48)); return v; }
uint32_t BuildTrisPerFrame() { static const uint32_t v = std::max(1000u, EnvU32("KYTY_HWRT_BUILD_TRIS", 400000)); return v; }
// KYTY_HWRT_KEEP (600): fotogramas que una malla no dibujada sigue en el TLAS; 4 veces eso: su BLAS se libera.
uint32_t KeepFrames() { static const uint32_t v = std::max(1u, EnvU32("KYTY_HWRT_KEEP", 600)); return v; }
// KYTY_HWRT_REFIT_EVERY (4): una malla que se mueve se reajusta cuando sus posiciones tienen esa edad.
uint32_t RefitInterval() { static const uint32_t v = std::max(1u, EnvU32("KYTY_HWRT_REFIT_EVERY", 4)); return v; }
// KYTY_HWRT_REFITS (192): refits por fotograma como mucho, las posiciones mas viejas primero.
uint32_t RefitsPerFrame() { static const uint32_t v = EnvU32("KYTY_HWRT_REFITS", 192); return v; }
// KYTY_HWRT_STALE (16): edad maxima de una dinamica para la mascara 0x02 ("actual"); mas vieja: 0x04.
// KYTY_HWRT_DYN_VOTES (2): comparaciones seguidas que la ven moverse antes de pasar a dinamica.
uint32_t StaleFrames() { static const uint32_t v = std::max(1u, EnvU32("KYTY_HWRT_STALE", 16)); return v; }
uint32_t DynVotes() { static const uint32_t v = std::max(1u, EnvU32("KYTY_HWRT_DYN_VOTES", 2)); return v; }

struct Buffer {
	VkBuffer          buffer  = VK_NULL_HANDLE;
	VmaAllocation     memory  = nullptr;
	void*             mapped  = nullptr;
	vk::DeviceAddress address = 0;
	vk::DeviceSize    size    = 0;
};

bool g_host_readback = false; // (MakeBuffer: el siguiente buffer de host lo lee la CPU)

bool MakeBuffer(GraphicContext& graphics, Buffer& out, vk::DeviceSize size, VkBufferUsageFlags usage, bool host) {
	VkBufferCreateInfo create {VK_STRUCTURE_TYPE_BUFFER_CREATE_INFO};
	create.size  = std::max<vk::DeviceSize>(size, 16);
	create.usage = usage | VK_BUFFER_USAGE_SHADER_DEVICE_ADDRESS_BIT;
	VmaAllocationCreateInfo allocate {};
	allocate.usage = host ? VMA_MEMORY_USAGE_AUTO_PREFER_HOST : VMA_MEMORY_USAGE_AUTO_PREFER_DEVICE;
	if (host) {
		// (Escrito por la CPU, leido por la GPU: memoria de video visible desde el host (ReBAR) primero; los registros en
		// memoria de sistema, leidos por cada vertice del G-buffer por PCIe, dejaron el juego a 6 fps en el port viejo.)
		allocate.usage         = g_host_readback ? VMA_MEMORY_USAGE_AUTO_PREFER_HOST : VMA_MEMORY_USAGE_AUTO_PREFER_DEVICE;
		allocate.flags         = (g_host_readback ? VMA_ALLOCATION_CREATE_HOST_ACCESS_RANDOM_BIT
		                                          : VMA_ALLOCATION_CREATE_HOST_ACCESS_SEQUENTIAL_WRITE_BIT) |
		                 VMA_ALLOCATION_CREATE_MAPPED_BIT;
		allocate.requiredFlags = VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT | VK_MEMORY_PROPERTY_HOST_COHERENT_BIT;
	}
	VmaAllocationInfo info {};
	if (vmaCreateBuffer(graphics.allocator, &create, &allocate, &out.buffer, &out.memory, &info) != VK_SUCCESS) {
		out = {};
		return false;
	}
	out.mapped = info.pMappedData;
	out.size   = create.size;
	vk::BufferDeviceAddressInfo address {};
	address.buffer = vk::Buffer(out.buffer);
	out.address    = graphics.device.getBufferAddress(address);
	if (host && out.mapped == nullptr) {
		vmaDestroyBuffer(graphics.allocator, out.buffer, out.memory);
		out = {};
		return false;
	}
	return true;
}
void FreeBuffer(GraphicContext& graphics, Buffer& b) {
	if (b.buffer != VK_NULL_HANDLE) vmaDestroyBuffer(graphics.allocator, b.buffer, b.memory);
	b = {};
}

struct Record {
	uint32_t base = 0, window = 0, instances = 0, pad = 0;
};
static_assert(sizeof(Record) == 16); // (el shader parcheado lee base, window, instances en +0, +4, +8 de records + d * 16)

enum class Mode : uint32_t { Write = 0, Compare = 1 };

struct Entry {
	uint64_t key = 0;
	uint32_t id  = 0;
	uint64_t vs = 0, ps = 0;
	uint32_t window = 0, instances = 0, indices = 0; // indices: por instancia
	uint32_t tris = 0;
	Buffer   vb, ib, as_buf;
	vk::AccelerationStructureKHR blas         = nullptr;
	vk::DeviceAddress            blas_address = 0;
	bool     created = false; // sus buffers existen
	bool     built = false, dynamic = false, updatable = false;
	uint64_t last_seen = 0, next_check = 0, capture_frame = UINT64_MAX;
	uint32_t built_count = 0;
	uint64_t write_frame = 0; // el fotograma en que se escribieron sus vertices por ultima vez (build o refit)
	uint32_t dyn_votes   = 0; // comparaciones seguidas que la vieron moverse
	uint8_t  last_mask   = 0; // su mascara en el TLAS del fotograma anterior
	uint64_t bytes       = 0; // sus buffers de vertices + indices + BLAS
};

struct Job {
	Entry*   entry  = nullptr;
	uint32_t src    = 0; // primer vertice capturado
	Mode     mode   = Mode::Write;
	uint32_t result = 0;
	bool     build = false, refit = false;
};

// Lo que leeran los efectos de la escena del fotograma (std430, binding de los shaders de hwrt2 del port viejo).
struct RayInfo {
	float    inv[16];      // filas clip -> mundo
	float    vp[16];       // filas mundo -> clip (clip = M * mundo)
	float    cam[4];       // la posicion de la camara
	float    info[4];      // 1 valido, instancias del TLAS
	uint32_t materials[4]; // direccion de los materiales (8 palabras por instancia: PS, VS, id, vertices, indices); zw: 0
};

struct Pending {
	vk::AccelerationStructureKHR as = nullptr;
	Buffer                       a, b, c;
	uint64_t                     frame = 0;
};

struct State {
	std::mutex mutex;
	bool       init_tried = false, ready = false;
	Buffer     capture, records, instances[Slots], materials[Slots], results[Slots], scratch, tlas_buf, tlas_scratch;
	Buffer     rayinfo[Slots];
	int        ray_slot = -1; // la ultima ranura con TLAS y RayInfo completos
	vk::AccelerationStructureKHR tlas         = nullptr;
	bool                         tlas_built   = false;
	vk::DeviceSize               scratch_align = 256;
	vk::Pipeline                 gather        = nullptr;
	vk::PipelineLayout           gather_layout = nullptr;
	vk::QueryPool                pool          = nullptr;
	double                       period_ns     = 1.0;
	bool                         pending_query[Slots] {};
	std::unordered_map<VkShaderModule, VkShaderModule> modules;
	// El fotograma que se graba.
	uint64_t frame        = 1;
	uint32_t refits_frame = 0;
	uint32_t slot = 0, next_record = NullRecords, captured = 0, builds = 0, build_tris = 0, checks = 0;
	std::vector<Job>                           jobs;
	std::vector<std::pair<uint64_t, uint32_t>> check_keys[Slots]; // (clave, indice de resultado) por ranura
	bool                                       have_camera = false;
	std::array<float, 16>                      view_proj {};
	// Mallas.
	std::unordered_map<uint64_t, Entry> entries;
	uint32_t                            next_id = 1;
	std::deque<Pending>                 graveyard;
	std::unordered_map<uint32_t, vk::DeviceAddress> prev_instances;
	// El log de 5 s.
	uint64_t draws_seen = 0, draws_captured = 0, draws_reused = 0, frames = 0, frames_no_camera = 0;
	uint64_t skips[static_cast<uint32_t>(Skip::Count)] {};
	uint64_t scene_states = 0, scene_states_capturable = 0, new_meshes = 0, rebuilt = 0, refits = 0, compares = 0, became_dynamic = 0;
	uint64_t build_calls = 0, notes = 0, evicted = 0, captured_vertices = 0, tlas_instances_sum = 0, patched = 0, patch_failed = 0;
	double   build_ms = 0.0, cpu_note_ms = 0.0, cpu_after_ms = 0.0, gpu_ms_max = 0.0;
	uint32_t timed = 0;
	uint64_t mesh_bytes = 0, fixed_bytes = 0;
	std::chrono::steady_clock::time_point last_log = std::chrono::steady_clock::now();
} g;
std::atomic<uint64_t> g_weave_draws {0}, g_spec_draws {0};
std::atomic<bool>     g_disabled {false}; // (lo leen tambien los workers y las especulaciones: Active)
GraphicContext*       g_graphics = nullptr;

void Say(const char* text) {
	std::printf("[rt] %s\n", text);
	std::fflush(stdout);
}

bool MakeCompute(GraphicContext& graphics, const uint32_t* code, size_t bytes, vk::PipelineLayout layout, vk::Pipeline& out) {
	vk::ShaderModuleCreateInfo module_info {};
	module_info.codeSize    = bytes;
	module_info.pCode       = code;
	vk::ShaderModule module = nullptr;
	if (graphics.device.createShaderModule(&module_info, nullptr, &module) != vk::Result::eSuccess) return false;
	vk::ComputePipelineCreateInfo info {};
	info.stage.stage   = vk::ShaderStageFlagBits::eCompute;
	info.stage.module  = module;
	info.stage.pName   = "main";
	info.layout        = layout;
	const auto created = graphics.device.createComputePipelines(nullptr, 1, &info, nullptr, &out);
	graphics.device.destroyShaderModule(module, nullptr);
	if (created != vk::Result::eSuccess) out = nullptr;
	return out != nullptr;
}

bool Init(GraphicContext& graphics) {
	if (g.init_tried) return g.ready;
	g.init_tried = true;
	const VkBufferUsageFlags as_input = VK_BUFFER_USAGE_ACCELERATION_STRUCTURE_BUILD_INPUT_READ_ONLY_BIT_KHR;
	bool ok = MakeBuffer(graphics, g.capture, vk::DeviceSize {MaxCaptureVertices()} * 16, VK_BUFFER_USAGE_STORAGE_BUFFER_BIT, false);
	ok      = ok && MakeBuffer(graphics, g.records, vk::DeviceSize {MaxRecords} * Slots * sizeof(Record), VK_BUFFER_USAGE_STORAGE_BUFFER_BIT, true);
	for (uint32_t s = 0; s < Slots && ok; ++s) {
		ok = ok && MakeBuffer(graphics, g.instances[s], vk::DeviceSize {MaxInstances} * sizeof(VkAccelerationStructureInstanceKHR), as_input, true);
		ok = ok && MakeBuffer(graphics, g.materials[s], vk::DeviceSize {MaxInstances} * 32, VK_BUFFER_USAGE_STORAGE_BUFFER_BIT, true);
		ok = ok && MakeBuffer(graphics, g.rayinfo[s], sizeof(RayInfo), VK_BUFFER_USAGE_STORAGE_BUFFER_BIT, true);
		g_host_readback = true;
		ok              = ok && MakeBuffer(graphics, g.results[s], vk::DeviceSize {MaxChecks} * 4, VK_BUFFER_USAGE_STORAGE_BUFFER_BIT, true);
		g_host_readback = false;
	}
	if (ok) {
		std::memset(g.records.mapped, 0, static_cast<size_t>(g.records.size));
		vk::PhysicalDeviceAccelerationStructurePropertiesKHR as_props {};
		vk::PhysicalDeviceProperties2                        props {};
		props.pNext = &as_props;
		graphics.physical_device.getProperties2(&props);
		g.scratch_align = std::max<vk::DeviceSize>(as_props.minAccelerationStructureScratchOffsetAlignment, 256);
		g.period_ns     = props.properties.limits.timestampPeriod;
		vk::QueryPoolCreateInfo query {};
		query.queryType  = vk::QueryType::eTimestamp;
		query.queryCount = Slots * 2;
		if (graphics.device.createQueryPool(&query, nullptr, &g.pool) != vk::Result::eSuccess) g.pool = nullptr;
		// El gather (solo push constants: direcciones de buffers).
		const vk::PushConstantRange  gather_push {vk::ShaderStageFlagBits::eCompute, 0, 128};
		vk::PipelineLayoutCreateInfo gather_info {};
		gather_info.pushConstantRangeCount = 1;
		gather_info.pPushConstantRanges    = &gather_push;
		ok = graphics.device.createPipelineLayout(&gather_info, nullptr, &g.gather_layout) == vk::Result::eSuccess &&
		     MakeCompute(graphics, HWRT_GATHER_SPV, sizeof(HWRT_GATHER_SPV), g.gather_layout, g.gather);
	}
	if (!ok) {
		g_disabled.store(true, std::memory_order_relaxed);
		Say("no se pudieron crear los buffers de captura o la pipeline del gather: captura apagada");
		return false;
	}
	g.ready       = true;
	g.fixed_bytes = g.capture.size + g.records.size;
	for (uint32_t s = 0; s < Slots; ++s) g.fixed_bytes += g.instances[s].size + g.materials[s].size + g.rayinfo[s].size + g.results[s].size;
	std::printf("[rt] captura lista: %u vertices/fotograma en 0x%llx, registros en 0x%llx; mallas nuevas/fotograma %u, triangulos "
	            "nuevos/fotograma %u, se conservan %u fotogramas; buffers fijos %.1f MiB\n",
	            MaxCaptureVertices(), static_cast<unsigned long long>(g.capture.address), static_cast<unsigned long long>(g.records.address),
	            BuildsPerFrame(), BuildTrisPerFrame(), KeepFrames(), static_cast<double>(g.fixed_bytes) / 1048576.0);
	std::fflush(stdout);
	return true;
}

void Barrier(vk::CommandBuffer command, const vk::detail::DispatchLoaderDynamic& d, vk::PipelineStageFlags2 src_stage,
             vk::AccessFlags2 src, vk::PipelineStageFlags2 dst_stage, vk::AccessFlags2 dst) {
	vk::MemoryBarrier2 barrier {};
	barrier.srcStageMask  = src_stage;
	barrier.srcAccessMask = src;
	barrier.dstStageMask  = dst_stage;
	barrier.dstAccessMask = dst;
	vk::DependencyInfo dependency {};
	dependency.memoryBarrierCount = 1;
	dependency.pMemoryBarriers    = &barrier;
	command.pipelineBarrier2(&dependency, d);
}

bool MakeAs(GraphicContext& graphics, Buffer& buf, vk::AccelerationStructureKHR& as, vk::DeviceSize size,
            vk::AccelerationStructureTypeKHR type) {
	if (!MakeBuffer(graphics, buf, size, VK_BUFFER_USAGE_ACCELERATION_STRUCTURE_STORAGE_BIT_KHR, false)) return false;
	vk::AccelerationStructureCreateInfoKHR create {};
	create.buffer = vk::Buffer(buf.buffer);
	create.size   = size;
	create.type   = type;
	if (graphics.device.createAccelerationStructureKHR(&create, nullptr, &as) != vk::Result::eSuccess) {
		as = nullptr;
		FreeBuffer(graphics, buf);
		return false;
	}
	return true;
}

void Bury(Entry& e) {
	g.mesh_bytes -= std::min(g.mesh_bytes, e.bytes);
	e.bytes = 0;
	Pending p;
	p.as    = e.blas;
	p.a     = e.vb;
	p.b     = e.ib;
	p.c     = e.as_buf;
	p.frame = g.frame;
	g.graveyard.push_back(p);
	e.blas = nullptr;
	e.vb = e.ib = e.as_buf = {};
	e.built = e.created = false;
}

// (Lo enterrado se destruye cuando ningun fotograma en vuelo lo puede leer: Slots + 2 fotogramas despues.)
void Collect(GraphicContext& graphics) {
	while (!g.graveyard.empty() && g.graveyard.front().frame + Slots + 2 <= g.frame) {
		auto& p = g.graveyard.front();
		if (p.as != nullptr) graphics.device.destroyAccelerationStructureKHR(p.as);
		FreeBuffer(graphics, p.a);
		FreeBuffer(graphics, p.b);
		FreeBuffer(graphics, p.c);
		g.graveyard.pop_front();
	}
}

double Ms(std::chrono::steady_clock::time_point since) {
	return std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - since).count();
}

void ReadTiming(GraphicContext& graphics) {
	if (g.pool == nullptr) return;
	for (uint32_t s = 0; s < Slots; ++s) {
		if (!g.pending_query[s] || s == g.slot) continue;
		std::array<uint64_t, 4> r {};
		if (graphics.device.getQueryPoolResults(g.pool, s * 2, 2, sizeof(r), r.data(), 2 * sizeof(uint64_t),
		                                        vk::QueryResultFlagBits::e64 | vk::QueryResultFlagBits::eWithAvailability) !=
		    vk::Result::eSuccess)
			continue;
		if (r[1] == 0 || r[3] == 0) continue;
		g.pending_query[s] = false;
		const double ms    = static_cast<double>(r[2] - r[0]) * g.period_ns / 1e6;
		g.build_ms += ms;
		g.gpu_ms_max = std::max(g.gpu_ms_max, ms);
		++g.timed;
	}
}

// La linea [rt] cada 5 s (hilo de GPU).
void MaybeLog() {
	const auto now = std::chrono::steady_clock::now();
	if (now - g.last_log < std::chrono::seconds(5)) return;
	const double frames = static_cast<double>(std::max<uint64_t>(g.frames, 1));
	uint64_t     blas_bytes = 0, vertex_bytes = 0, built = 0, dynamic = 0, tris = 0;
	for (const auto& [key, e]: g.entries) {
		if (!e.built) continue;
		++built;
		dynamic += e.dynamic ? 1 : 0;
		tris += e.tris;
		blas_bytes += e.as_buf.size;
		vertex_bytes += e.vb.size + e.ib.size;
	}
	const auto sk     = [&](Skip s) { return static_cast<unsigned long long>(g.skips[static_cast<uint32_t>(s)]); };
	const auto weave  = g_weave_draws.exchange(0, std::memory_order_relaxed);
	g.skips[static_cast<uint32_t>(Skip::Speculation)] += g_spec_draws.exchange(0, std::memory_order_relaxed);
	const double fixed = static_cast<double>(g.fixed_bytes + g.tlas_buf.size + g.tlas_scratch.size + g.scratch.size);
	std::printf("[rt] 5s escena: %llu fotogramas (%llu sin camara), TLAS construidos %llu; draws G-buffer vistos %llu (%.0f/fot), "
	            "capturados %llu, en cache %llu, en el weave %llu; no capturados: sin variante %llu, especulacion %llu, push %llu, "
	            "anillo %llu, topologia %llu, presupuesto %llu, tabla %llu, escritos por GPU %llu; estados G-buffer %llu "
	            "(capturables %llu); shaders parcheados %llu, fallidos %llu\n",
	            static_cast<unsigned long long>(g.frames), static_cast<unsigned long long>(g.frames_no_camera),
	            static_cast<unsigned long long>(g.build_calls), static_cast<unsigned long long>(g.draws_seen),
	            static_cast<double>(g.draws_seen) / frames, static_cast<unsigned long long>(g.draws_captured),
	            static_cast<unsigned long long>(g.draws_reused), static_cast<unsigned long long>(weave), sk(Skip::NoVariant),
	            sk(Skip::Speculation), sk(Skip::PushData), sk(Skip::Records), sk(Skip::Topology), sk(Skip::Budget), sk(Skip::Entries),
	            sk(Skip::GpuWritten), static_cast<unsigned long long>(g.scene_states),
	            static_cast<unsigned long long>(g.scene_states_capturable), static_cast<unsigned long long>(g.patched),
	            static_cast<unsigned long long>(g.patch_failed));
	std::printf("[rt] 5s BVH: %llu BLAS (%llu dinamicos, %zu mallas conocidas), %llu triangulos, TLAS %.0f instancias/fot; "
	            "nuevos %llu, reconstruidos %llu, refits %llu, comparaciones %llu (pasan a dinamica %llu), liberados %llu; "
	            "VRAM BVH %.1f MiB (BLAS %.1f + vertices/indices %.1f + fijos %.1f); construccion GPU %.3f ms media, %.3f max "
	            "(%u medidos); CPU hilo de GPU %.3f ms/fot\n",
	            static_cast<unsigned long long>(built), static_cast<unsigned long long>(dynamic), g.entries.size(),
	            static_cast<unsigned long long>(tris), static_cast<double>(g.tlas_instances_sum) / frames,
	            static_cast<unsigned long long>(g.new_meshes), static_cast<unsigned long long>(g.rebuilt),
	            static_cast<unsigned long long>(g.refits), static_cast<unsigned long long>(g.compares),
	            static_cast<unsigned long long>(g.became_dynamic), static_cast<unsigned long long>(g.evicted),
	            (static_cast<double>(blas_bytes + vertex_bytes) + fixed) / 1048576.0, static_cast<double>(blas_bytes) / 1048576.0,
	            static_cast<double>(vertex_bytes) / 1048576.0, fixed / 1048576.0, g.timed > 0 ? g.build_ms / g.timed : 0.0,
	            g.gpu_ms_max, g.timed, (g.cpu_note_ms + g.cpu_after_ms) / frames);
	if (g.build_calls == 0 && g.draws_seen > 0)
		Say("5s: AVISO: ningun TLAS construido (el dispatch del TAA no paso por el camino normal en estos 5 s)");
	std::fflush(stdout);
	g.draws_seen = g.draws_captured = g.draws_reused = g.frames = g.frames_no_camera = 0;
	std::fill(std::begin(g.skips), std::end(g.skips), 0);
	g.scene_states = g.scene_states_capturable = g.new_meshes = g.rebuilt = g.refits = g.compares = g.became_dynamic = 0;
	g.evicted = g.captured_vertices = g.tlas_instances_sum = 0;
	g.build_calls = 0;
	g.build_ms = g.cpu_note_ms = g.cpu_after_ms = g.gpu_ms_max = 0.0;
	g.timed    = 0;
	g.last_log = now;
}

// Los buffers de una malla nueva: sus indices (de la memoria del guest) para todas las instancias, sus vertices en mundo
// (los escribe el gather), en el hilo de GPU. False: no se puede capturar (topologia).
bool CreateEntry(GraphicContext& graphics, Entry& e, const Draw& d) {
	const auto*     src = reinterpret_cast<const void*>(d.index_address);
	Puro::MeshShape shape;
	if (!Puro::ShapeOf(src, d.index_size, d.index_count, d.instance_count, shape)) return false;
	e.window    = shape.window;
	e.instances = d.instance_count;
	e.indices   = shape.indices;
	e.tris      = shape.tris;
	if (e.tris == 0) return false;
	const VkBufferUsageFlags as_input = VK_BUFFER_USAGE_ACCELERATION_STRUCTURE_BUILD_INPUT_READ_ONLY_BIT_KHR;
	if (!MakeBuffer(graphics, e.ib, vk::DeviceSize {shape.indices} * d.instance_count * 4, as_input, true)) return false;
	if (!MakeBuffer(graphics, e.vb, vk::DeviceSize {e.window} * d.instance_count * 16, as_input | VK_BUFFER_USAGE_STORAGE_BUFFER_BIT, false)) {
		FreeBuffer(graphics, e.ib);
		return false;
	}
	e.bytes = e.ib.size + e.vb.size; // (el BLAS se suma al hacerlo)
	g.mesh_bytes += e.bytes;
	Puro::FillIndices(src, d.index_size, shape, d.instance_count, static_cast<uint32_t*>(e.ib.mapped));
	vmaFlushAllocation(graphics.allocator, e.ib.memory, 0, VK_WHOLE_SIZE);
	e.created = true;
	return true;
}

using Dispatch = vk::detail::DispatchLoaderDynamic;

// Comandos grabados en orden con los del renderer (KYTY_VULKAN_RECORDING: un paquete que reproduce el worker de
// grabacion; sin ella, ahora). El payload es dueno de todo lo que los comandos apuntan.
struct Work {
	vk::CommandBuffer                                       command;
	std::function<void(vk::CommandBuffer, const Dispatch&)> record;
};
#if defined(KYTY_LOCAL_VULKAN_RECORDING)
void ReplayWork(std::span<const LocalVulkanRecording::Segment> segments, const Dispatch& dispatch) {
	const Work* work = nullptr;
	std::memcpy(static_cast<void*>(&work), segments[0].data, sizeof(work));
	work->record(work->command, dispatch);
	LocalVulkanRecording::InvalidateReplayState(); // (nuestras pipelines y descriptores)
}
#endif
void Submit(vk::CommandBuffer command, std::function<void(vk::CommandBuffer, const Dispatch&)> record) {
	auto work     = std::make_shared<Work>();
	work->command = command;
	work->record  = std::move(record);
#if defined(KYTY_LOCAL_VULKAN_RECORDING)
	const Work*                         pointer = work.get();
	const LocalVulkanRecording::Segment segment {&pointer, sizeof(pointer)};
	if (!LocalVulkanRecording::EnqueuePacket(ReplayWork, {&segment, 1}, work)) LocalVulkanRecording::ReplayInline(ReplayWork, {&segment, 1});
#else
	work->record(work->command, VULKAN_HPP_DEFAULT_DISPATCHER);
#endif
}

struct GatherPush {
	float    inv[16];
	float    cam[4];
	uint32_t src_base, count, mode, result;
	uint64_t src, dst, results;
	uint64_t uv; // (hwrt-gather.comp: las coordenadas de textura capturadas; 0 en este trozo: w = 1)
};
static_assert(sizeof(GatherPush) <= 128);
static_assert(offsetof(GatherPush, src_base) == 80 && offsetof(GatherPush, src) == 96 && offsetof(GatherPush, uv) == 120);

// Lo que graba la construccion de un fotograma (dueno: su paquete).
struct FramePayload {
	std::vector<GatherPush>                                        gathers;
	std::vector<vk::AccelerationStructureGeometryKHR>              geometries;
	std::vector<vk::AccelerationStructureBuildGeometryInfoKHR>     infos;
	std::vector<vk::AccelerationStructureBuildRangeInfoKHR>        ranges;
	std::vector<const vk::AccelerationStructureBuildRangeInfoKHR*> range_ptrs;
	vk::AccelerationStructureGeometryKHR                           tlas_geometry {};
	vk::AccelerationStructureBuildGeometryInfoKHR                  tlas_info {};
	vk::AccelerationStructureBuildRangeInfoKHR                     tlas_range {};
	bool                                                           tlas = false;
	uint32_t                                                       slot = 0;
};

std::array<float, 16> g_inv {};
std::array<float, 4>  g_cam {};
// (fork-weave-rt3) La view-projection del ultimo fotograma con camara (SceneCamera: el hibrido de los Reflejos RT).
std::array<float, 16> g_scene_vp {};
bool                  g_scene_vp_valid = false;

void EndFrame(GraphicContext& graphics, vk::CommandBuffer command) {
	const auto start = std::chrono::steady_clock::now();
	++g.build_calls;
	static bool said_where = false;
	if (!said_where) {
		said_where = true;
		Say("la escena se construye tras el dispatch del TAA (camino normal, hilo de GPU)");
	}
	ReadTiming(graphics);
	Collect(graphics);
	const uint32_t slot = g.slot;
	// Los resultados de comparar del fotograma que uso la ranura siguiente por ultima vez (hace Slots - 1 fotogramas).
	for (const auto& [key, index]: g.check_keys[(slot + 1) % Slots]) {
		const auto found = g.entries.find(key);
		if (found == g.entries.end()) continue;
		float delta = 0.0f;
		std::memcpy(&delta, static_cast<const uint32_t*>(g.results[(slot + 1) % Slots].mapped) + index, 4);
		auto& fe = found->second;
		if (fe.dynamic) continue;
		// Histeresis: DynVotes() comparaciones seguidas tienen que verla moverse; una quieta borra los votos.
		if (delta > 1.0f) {
			if (++fe.dyn_votes >= DynVotes()) {
				fe.dynamic = true;
				++g.became_dynamic;
			} else {
				fe.next_check = g.frame + 8; // (confirmar pronto)
			}
		} else {
			fe.dyn_votes = 0;
		}
	}
	g.check_keys[(slot + 1) % Slots].clear();
	++g.frames;
	std::array<double, 16> vp {}, inv {};
	for (int i = 0; i < 16; ++i) vp[i] = g.view_proj[i];
	const bool camera = g.have_camera && Invert4(vp, inv);
	for (int i = 0; i < 16; ++i) g_inv[i] = static_cast<float>(inv[i]);
	g_cam = {};
	if (camera && std::abs(inv[14]) > 1e-20)
		for (int i = 0; i < 3; ++i) g_cam[i] = static_cast<float>(inv[i * 4 + 2] / inv[14]);
	if (!camera) ++g.frames_no_camera;

	auto payload  = std::make_shared<FramePayload>();
	payload->slot = slot;
	std::vector<Job> jobs;
	jobs.swap(g.jobs);
	if (camera && !jobs.empty()) {
		auto*      results = static_cast<uint32_t*>(g.results[slot].mapped);
		GatherPush push {};
		std::memcpy(push.inv, g_inv.data(), sizeof(push.inv));
		std::memcpy(push.cam, g_cam.data(), sizeof(push.cam));
		push.src     = g.capture.address;
		push.results = g.results[slot].address;
		for (const auto& job: jobs) {
			auto& e = *job.entry;
			if (!e.created) continue;
			push.src_base = job.src;
			push.count    = e.window * e.instances;
			push.mode     = static_cast<uint32_t>(job.mode);
			push.result   = job.result;
			push.dst      = e.vb.address;
			push.uv       = 0;
			if (job.mode == Mode::Compare) {
				results[job.result] = 0;
				g.check_keys[slot].emplace_back(e.key, job.result);
				++g.compares;
			}
			payload->gathers.push_back(push);
			g.captured_vertices += push.count;
		}
		// (Reservado de antemano: pGeometries apunta dentro del vector, que no puede crecer luego.)
		payload->geometries.reserve(jobs.size());
		std::vector<vk::DeviceSize> scratch_sizes;
		vk::DeviceSize              scratch_total = 0;
		for (const auto& job: jobs) {
			auto& e = *job.entry;
			if (!e.created || job.mode == Mode::Compare || !(job.build || job.refit)) continue;
			const bool update = job.refit && e.built && e.updatable;
			vk::AccelerationStructureGeometryTrianglesDataKHR tri {};
			tri.vertexFormat             = vk::Format::eR32G32B32Sfloat;
			tri.vertexData.deviceAddress = e.vb.address;
			tri.vertexStride             = 16;
			tri.maxVertex                = e.window * e.instances - 1;
			tri.indexType                = vk::IndexType::eUint32;
			tri.indexData.deviceAddress  = e.ib.address;
			vk::AccelerationStructureGeometryKHR geometry {};
			geometry.geometryType       = vk::GeometryTypeKHR::eTriangles;
			geometry.geometry.triangles = tri;
			geometry.flags              = vk::GeometryFlagBitsKHR::eOpaque;
			payload->geometries.push_back(geometry);
			vk::AccelerationStructureBuildGeometryInfoKHR info {};
			info.type  = vk::AccelerationStructureTypeKHR::eBottomLevel;
			info.flags = e.dynamic ? vk::BuildAccelerationStructureFlagsKHR(vk::BuildAccelerationStructureFlagBitsKHR::ePreferFastBuild |
			                                                                vk::BuildAccelerationStructureFlagBitsKHR::eAllowUpdate)
			                       : vk::BuildAccelerationStructureFlagsKHR(vk::BuildAccelerationStructureFlagBitsKHR::ePreferFastTrace);
			info.mode          = update ? vk::BuildAccelerationStructureModeKHR::eUpdate : vk::BuildAccelerationStructureModeKHR::eBuild;
			info.geometryCount = 1;
			info.pGeometries   = &payload->geometries.back();
			const uint32_t prims = e.tris;
			vk::AccelerationStructureBuildSizesInfoKHR sizes {};
			graphics.device.getAccelerationStructureBuildSizesKHR(vk::AccelerationStructureBuildTypeKHR::eDevice, &info, &prims, &sizes);
			if (!update) {
				if (e.blas != nullptr) {
					Pending p;
					p.as    = e.blas;
					p.c     = e.as_buf;
					p.frame = g.frame;
					g.graveyard.push_back(p);
					const uint64_t old_bytes = std::min(e.bytes, uint64_t {e.as_buf.size});
					e.bytes -= old_bytes;
					g.mesh_bytes -= std::min(g.mesh_bytes, old_bytes);
					e.blas   = nullptr;
					e.as_buf = {};
					++g.rebuilt;
				}
				if (!MakeAs(graphics, e.as_buf, e.blas, sizes.accelerationStructureSize, vk::AccelerationStructureTypeKHR::eBottomLevel)) {
					payload->geometries.pop_back();
					e.built = false;
					continue;
				}
				vk::AccelerationStructureDeviceAddressInfoKHR address {};
				address.accelerationStructure = e.blas;
				e.blas_address                = graphics.device.getAccelerationStructureAddressKHR(address);
				e.updatable                   = e.dynamic;
				e.bytes += e.as_buf.size;
				g.mesh_bytes += e.as_buf.size;
				if (job.build && !e.dynamic) ++g.new_meshes;
			} else {
				++g.refits;
			}
			info.srcAccelerationStructure = update ? e.blas : nullptr;
			info.dstAccelerationStructure = e.blas;
			const auto need = (std::max(update ? sizes.updateScratchSize : sizes.buildScratchSize, vk::DeviceSize {1}) + g.scratch_align - 1) /
			                  g.scratch_align * g.scratch_align;
			scratch_sizes.push_back(need);
			scratch_total += need;
			payload->infos.push_back(info);
			vk::AccelerationStructureBuildRangeInfoKHR range {};
			range.primitiveCount = prims;
			payload->ranges.push_back(range);
			e.built = true;
			++e.built_count;
		}
		if (!payload->infos.empty()) {
			if (g.scratch.size < scratch_total + g.scratch_align) {
				if (g.scratch.buffer != VK_NULL_HANDLE) {
					Pending p;
					p.a     = g.scratch;
					p.frame = g.frame;
					g.graveyard.push_back(p);
					g.scratch = {};
				}
				if (!MakeBuffer(graphics, g.scratch, (scratch_total + g.scratch_align) * 3 / 2, VK_BUFFER_USAGE_STORAGE_BUFFER_BIT, false)) {
					// (Sin scratch: nada se construye este fotograma; las mallas quedan sin BLAS y se reintentan.)
					for (const auto& job: jobs)
						if (job.build && job.entry->built && job.entry->built_count == 1) job.entry->built = false;
					payload->infos.clear();
					payload->ranges.clear();
				}
			}
			vk::DeviceAddress at = (g.scratch.address + g.scratch_align - 1) / g.scratch_align * g.scratch_align;
			for (size_t i = 0; i < payload->infos.size(); ++i) {
				payload->infos[i].scratchData.deviceAddress = at;
				at += scratch_sizes[i];
			}
			for (size_t i = 0; i < payload->ranges.size(); ++i) payload->range_ptrs.push_back(&payload->ranges[i]);
		}
	}
	// El TLAS: toda malla construida vista en los ultimos KeepFrames() fotogramas; las no vistas en 4 veces eso se liberan.
	uint32_t instance_count = 0;
	{
		auto* instances = static_cast<VkAccelerationStructureInstanceKHR*>(g.instances[slot].mapped);
		auto* materials = static_cast<uint32_t*>(g.materials[slot].mapped);
		// Primero lo que se libera (nunca una malla vista en KeepFrames(): esas estan en este TLAS), luego las instancias en
		// orden de id, para que una instancia conserve su indice de un fotograma a otro mientras el conjunto no cambie.
		static std::vector<Entry*> order;
		order.clear();
		for (auto it = g.entries.begin(); it != g.entries.end();) {
			auto& e = it->second;
			if (e.last_seen + uint64_t {KeepFrames()} * 4 < g.frame) {
				Bury(e);
				++g.evicted;
				it = g.entries.erase(it);
				continue;
			}
			if (e.built && e.blas_address != 0 && e.last_seen + KeepFrames() >= g.frame) order.push_back(&e);
			++it;
		}
		std::sort(order.begin(), order.end(), [](const Entry* a, const Entry* b) { return a->id < b->id; });
		std::unordered_map<uint32_t, vk::DeviceAddress> now_instances;
		now_instances.reserve(order.size() * 2);
		for (Entry* ep: order) {
			auto& e = *ep;
			if (instance_count >= MaxInstances) break;
			VkAccelerationStructureInstanceKHR instance {};
			instance.transform.matrix[0][0] = instance.transform.matrix[1][1] = instance.transform.matrix[2][2] = 1.0f;
			instance.instanceCustomIndex = e.id;
			// 0x01 estatica, 0x02 dinamica con posiciones recientes, 0x04 dinamica con posiciones viejas, 0x08 mallas
			// diminutas (<= 24 triangulos: ceniza, hojas, restos).
			const uint32_t age = static_cast<uint32_t>(std::min<uint64_t>(g.frame - std::min(e.write_frame, g.frame), 1u << 20u));
			instance.mask = e.tris <= 24 ? 0x08 : !e.dynamic ? 0x01 : age <= StaleFrames() ? 0x02 : 0x04;
			e.last_mask   = static_cast<uint8_t>(instance.mask);
			now_instances.emplace(e.id, e.blas_address);
			instance.flags                          = VK_GEOMETRY_INSTANCE_TRIANGLE_FACING_CULL_DISABLE_BIT_KHR;
			instance.accelerationStructureReference = e.blas_address;
			instances[instance_count]               = instance;
			// (El enganche de materiales de los efectos: PS y VS del draw, y sus vertices en mundo e indices.)
			materials[instance_count * 8 + 0] = static_cast<uint32_t>(e.ps);
			materials[instance_count * 8 + 1] = static_cast<uint32_t>(e.ps >> 32u);
			materials[instance_count * 8 + 2] = static_cast<uint32_t>(e.vs);
			materials[instance_count * 8 + 3] = e.id;
			materials[instance_count * 8 + 4] = static_cast<uint32_t>(e.vb.address);
			materials[instance_count * 8 + 5] = static_cast<uint32_t>(e.vb.address >> 32u);
			materials[instance_count * 8 + 6] = static_cast<uint32_t>(e.ib.address);
			materials[instance_count * 8 + 7] = static_cast<uint32_t>(e.ib.address >> 32u);
			++instance_count;
		}
		g.prev_instances.swap(now_instances);
	}
	g.tlas_instances_sum += instance_count;
	if (instance_count > 0) {
		vk::AccelerationStructureGeometryInstancesDataKHR instances_data {};
		instances_data.arrayOfPointers            = VK_FALSE;
		instances_data.data.deviceAddress         = g.instances[slot].address;
		payload->tlas_geometry.geometryType       = vk::GeometryTypeKHR::eInstances;
		payload->tlas_geometry.geometry.instances = instances_data;
		auto& tlas_info                           = payload->tlas_info;
		tlas_info.type                            = vk::AccelerationStructureTypeKHR::eTopLevel;
		tlas_info.flags                           = vk::BuildAccelerationStructureFlagBitsKHR::ePreferFastBuild;
		tlas_info.mode                            = vk::BuildAccelerationStructureModeKHR::eBuild;
		tlas_info.geometryCount                   = 1;
		tlas_info.pGeometries                     = &payload->tlas_geometry;
		const uint32_t                             max_instances = MaxInstances;
		vk::AccelerationStructureBuildSizesInfoKHR tlas_sizes {};
		graphics.device.getAccelerationStructureBuildSizesKHR(vk::AccelerationStructureBuildTypeKHR::eDevice, &tlas_info, &max_instances,
		                                                      &tlas_sizes);
		bool ok = g.tlas != nullptr ||
		          MakeAs(graphics, g.tlas_buf, g.tlas, tlas_sizes.accelerationStructureSize, vk::AccelerationStructureTypeKHR::eTopLevel);
		if (ok && g.tlas_scratch.buffer == VK_NULL_HANDLE)
			ok = MakeBuffer(graphics, g.tlas_scratch, tlas_sizes.buildScratchSize + g.scratch_align, VK_BUFFER_USAGE_STORAGE_BUFFER_BIT, false);
		if (ok) {
			tlas_info.dstAccelerationStructure  = g.tlas;
			tlas_info.scratchData.deviceAddress = (g.tlas_scratch.address + g.scratch_align - 1) / g.scratch_align * g.scratch_align;
			payload->tlas_range.primitiveCount  = instance_count;
			payload->tlas                       = true;
		}
	}
	g.tlas_built = payload->tlas;
	// La escena del fotograma para los efectos (trozos siguientes): clip <-> mundo, la camara, los materiales.
	g.ray_slot = -1;
	if (g.tlas_built && camera) {
		auto& ri = *static_cast<RayInfo*>(g.rayinfo[slot].mapped);
		std::memcpy(ri.inv, g_inv.data(), sizeof(ri.inv));
		for (int i = 0; i < 16; ++i) ri.vp[i] = g.view_proj[i];
		std::memcpy(ri.cam, g_cam.data(), sizeof(ri.cam));
		ri.info[0]      = 1.0f;
		ri.info[1]      = static_cast<float>(instance_count);
		ri.info[2]      = ri.info[3] = 0.0f;
		ri.materials[0] = static_cast<uint32_t>(g.materials[slot].address);
		ri.materials[1] = static_cast<uint32_t>(g.materials[slot].address >> 32u);
		ri.materials[2] = ri.materials[3] = 0;
		g.ray_slot      = static_cast<int>(slot);
	}
	// La parte de GPU, en orden con los comandos del fotograma.
	const bool timed  = g.pool != nullptr;
	const auto pool   = g.pool;
	const auto gather = g.gather;
	const auto layout = g.gather_layout;
	if (timed) g.pending_query[slot] = true;
	Submit(command, [payload, timed, pool, gather, layout](vk::CommandBuffer cmd, const Dispatch& d) {
		const uint32_t s = payload->slot;
		if (timed) {
			cmd.resetQueryPool(pool, s * 2, 2, d);
			cmd.writeTimestamp2(vk::PipelineStageFlagBits2::eAllCommands, pool, s * 2, d);
		}
		if (!payload->gathers.empty()) {
			// Las escrituras del vertex shader de los draws -> las lecturas del gather.
			Barrier(cmd, d, vk::PipelineStageFlagBits2::eAllCommands, vk::AccessFlagBits2::eMemoryWrite, vk::PipelineStageFlagBits2::eComputeShader,
			        vk::AccessFlagBits2::eShaderRead | vk::AccessFlagBits2::eShaderWrite);
			cmd.bindPipeline(vk::PipelineBindPoint::eCompute, gather, d);
			for (const auto& push: payload->gathers) {
				cmd.pushConstants(layout, vk::ShaderStageFlagBits::eCompute, 0, sizeof(push), &push, d);
				cmd.dispatch((push.count + 255) / 256, 1, 1, d);
			}
			Barrier(cmd, d, vk::PipelineStageFlagBits2::eComputeShader, vk::AccessFlagBits2::eShaderWrite,
			        vk::PipelineStageFlagBits2::eAccelerationStructureBuildKHR | vk::PipelineStageFlagBits2::eVertexShader |
			            vk::PipelineStageFlagBits2::eHost,
			        vk::AccessFlagBits2::eShaderRead | vk::AccessFlagBits2::eShaderWrite | vk::AccessFlagBits2::eHostRead);
		}
		if (!payload->infos.empty())
			cmd.buildAccelerationStructuresKHR(static_cast<uint32_t>(payload->infos.size()), payload->infos.data(), payload->range_ptrs.data(), d);
		if (payload->tlas) {
			Barrier(cmd, d, vk::PipelineStageFlagBits2::eAccelerationStructureBuildKHR | vk::PipelineStageFlagBits2::eComputeShader,
			        vk::AccessFlagBits2::eAccelerationStructureWriteKHR | vk::AccessFlagBits2::eAccelerationStructureReadKHR,
			        vk::PipelineStageFlagBits2::eAccelerationStructureBuildKHR,
			        vk::AccessFlagBits2::eAccelerationStructureReadKHR | vk::AccessFlagBits2::eAccelerationStructureWriteKHR);
			const vk::AccelerationStructureBuildRangeInfoKHR* tlas_ranges = &payload->tlas_range;
			cmd.buildAccelerationStructuresKHR(1, &payload->tlas_info, &tlas_ranges, d);
			// La construccion del TLAS -> toda consulta de rayos del fotograma (compute o fragment).
			Barrier(cmd, d, vk::PipelineStageFlagBits2::eAccelerationStructureBuildKHR, vk::AccessFlagBits2::eAccelerationStructureWriteKHR,
			        vk::PipelineStageFlagBits2::eComputeShader | vk::PipelineStageFlagBits2::eFragmentShader |
			            vk::PipelineStageFlagBits2::eAccelerationStructureBuildKHR,
			        vk::AccessFlagBits2::eAccelerationStructureReadKHR | vk::AccessFlagBits2::eShaderRead);
		}
		if (timed) cmd.writeTimestamp2(vk::PipelineStageFlagBits2::eAllCommands, pool, s * 2 + 1, d);
	});
	static bool said = false;
	if (!said && g.tlas_built) {
		said = true;
		std::printf("[rt] primer TLAS: %u instancias (%zu mallas conocidas)\n", instance_count, g.entries.size());
		std::fflush(stdout);
	}
	++g.frame;
	g.slot        = (g.slot + 1) % Slots;
	g.next_record = NullRecords;
	g.captured = g.builds = g.build_tris = g.checks = g.refits_frame = 0;
	if (g.have_camera) g_scene_vp = g.view_proj, g_scene_vp_valid = true; // (fork-weave-rt3: SceneCamera)
	g.have_camera = false;
	g.cpu_after_ms += Ms(start);
	MaybeLog();
}

} // namespace

bool Active() { return RtWeave::CapturaGbuffer() && !g_disabled.load(std::memory_order_relaxed); }

vk::ShaderModule CaptureModule(GraphicContext& graphics, vk::ShaderModule original) {
	if (!Active() || original == nullptr) return nullptr;
	std::lock_guard lock(g.mutex);
	g_graphics = &graphics;
	if (!Init(graphics)) return nullptr;
	const auto key = static_cast<VkShaderModule>(original);
	if (auto found = g.modules.find(key); found != g.modules.end()) return vk::ShaderModule(found->second);
	VkShaderModule made  = VK_NULL_HANDLE;
	const auto     spirv = ModuleStore::Holds(original) ? ModuleStore::Load(original) : nullptr;
	if (spirv == nullptr) {
		++g.patch_failed;
		static bool said = false;
		if (!said) said = true, Say("el SPIR-V de un vertex shader de G-buffer no se puede leer (module store apagado): no se captura");
	} else {
		std::vector<uint32_t> patched;
		SpirvPatcher          patcher(*spirv);
		if (!patcher.Run(patched, g.capture.address, g.records.address, MaxRecords * Slots, MaxCaptureVertices(), 0)) {
			++g.patch_failed;
			static int said = 0;
			if (said++ < 8) {
				std::printf("[rt] un vertex shader de G-buffer no se pudo parchear (%s): no se captura\n", patcher.error.c_str());
				std::fflush(stdout);
			}
		} else {
			vk::ShaderModule module = ModuleStore::Enabled() ? ModuleStore::Add(patched) : vk::ShaderModule {};
			if (module == nullptr) {
				vk::ShaderModuleCreateInfo create {};
				create.codeSize = patched.size() * sizeof(uint32_t);
				create.pCode    = patched.data();
				if (graphics.device.createShaderModule(&create, nullptr, &module) != vk::Result::eSuccess) module = nullptr;
			}
			made = static_cast<VkShaderModule>(module);
			if (made != VK_NULL_HANDLE) ++g.patched;
			static bool said = false;
			if (!said && made != VK_NULL_HANDLE) said = true, Say("primer vertex shader de G-buffer parcheado (captura de gl_Position)");
		}
	}
	g.modules[key] = made;
	return vk::ShaderModule(made);
}

uint64_t VariantId(uint64_t program_id) {
	uint64_t h = Mix(program_id ^ 0x48575254ULL, g.capture.address);
	h          = Mix(h, g.records.address);
	h          = Mix(h, uint64_t {MaxRecords * Slots} << 32u | MaxCaptureVertices());
	return h | (uint64_t {1} << 63u);
}

void NoteSkip(Skip why, uint32_t draws) {
	if (!Active() || why >= Skip::Count) return;
	if ((++g.notes & 255u) == 0) MaybeLog(); // (las cifras salen aunque no se construya ningun fotograma)
	g.skips[static_cast<uint32_t>(why)] += draws;
	g.draws_seen += draws;
}

void NoteSceneState(bool capturable) {
	if (!Active()) return;
	++g.scene_states;
	if (capturable) ++g.scene_states_capturable;
}

void NoteOffThread(bool weave, uint32_t draws) { (weave ? g_weave_draws : g_spec_draws).fetch_add(draws, std::memory_order_relaxed); }

uint32_t Reserve(uint32_t count) {
	// (Fallo: un cursor mas alla de todo registro - la comprobacion del shader parcheado - y nada de la llamada se captura.)
	if (!g.ready || count == 0 || g.next_record + count > MaxRecords) return MaxRecords * Slots;
	const uint32_t slot_base = g.slot * MaxRecords;
	const uint32_t first     = g.next_record;
	g.next_record += count;
	auto* recs = static_cast<Record*>(g.records.mapped) + slot_base;
	for (uint32_t i = 0; i < count; ++i) recs[first + i] = {};
	return slot_base + first;
}

bool Note(uint32_t record, const Draw& d) {
	if (!g.ready || g_graphics == nullptr) return false;
	const auto start = std::chrono::steady_clock::now();
	if ((++g.notes & 255u) == 0) MaybeLog();
	++g.draws_seen;
	const uint32_t slot_base = g.slot * MaxRecords;
	if (record >= MaxRecords * Slots || record < slot_base + NullRecords || record >= slot_base + MaxRecords) {
		++g.skips[static_cast<uint32_t>(Skip::Records)];
		g.cpu_note_ms += Ms(start);
		return false;
	}
	auto&          rec = static_cast<Record*>(g.records.mapped)[record];
	if (d.index_count < 3 || d.instance_count == 0 || d.index_address == 0) {
		++g.skips[static_cast<uint32_t>(Skip::Topology)];
		g.cpu_note_ms += Ms(start);
		return false;
	}
	const uint64_t key   = Puro::MeshKey(d.vs, d.index_address, d.index_count, d.instance_count, d.vertex_offset, d.index_size);
	auto           found = g.entries.find(key);
	if (found == g.entries.end()) {
		if (g.entries.size() >= MaxEntries) {
			++g.skips[static_cast<uint32_t>(Skip::Entries)];
			g.cpu_note_ms += Ms(start);
			return false;
		}
		found        = g.entries.emplace(key, Entry {}).first;
		auto& e      = found->second;
		e.key        = key;
		e.id         = g.next_id++ & 0xffffffu;
		e.vs         = d.vs;
		e.ps         = d.ps;
		e.next_check = g.frame + 32 + (e.id & 31u);
	}
	auto& e     = found->second;
	e.last_seen = g.frame;
	if (e.capture_frame == g.frame) { // (dibujada dos veces este fotograma: sirve la captura del primero)
		++g.draws_reused;
		g.cpu_note_ms += Ms(start);
		return false;
	}
	Job job;
	job.entry = &e;
	if (!e.built) {
		// Una malla nueva: solo dentro del presupuesto de construccion del fotograma.
		const uint32_t tris = d.index_count / 3 * d.instance_count;
		if (g.builds >= BuildsPerFrame() || g.build_tris + tris > BuildTrisPerFrame()) {
			++g.skips[static_cast<uint32_t>(Skip::Budget)];
			g.cpu_note_ms += Ms(start);
			return false;
		}
		if (!e.created && !CreateEntry(*g_graphics, e, d)) {
			++g.skips[static_cast<uint32_t>(Skip::Topology)];
			g.entries.erase(found);
			g.cpu_note_ms += Ms(start);
			return false;
		}
		++g.builds;
		g.build_tris += e.tris;
		job.build = true;
	} else if (e.dynamic && g.frame >= e.write_frame + RefitInterval() && g.refits_frame < RefitsPerFrame()) {
		job.refit = true;
		++g.refits_frame;
	} else if (e.dynamic && g.frame >= e.write_frame + RefitInterval()) {
		++g.draws_reused; // (el tope de refits: el fotograma siguiente que se dibuje)
		g.cpu_note_ms += Ms(start);
		return false;
	} else if (!e.dynamic && g.frame >= e.next_check && g.checks < MaxChecks) {
		job.mode     = Mode::Compare;
		job.result   = g.checks++;
		e.next_check = g.frame + 32 + (e.id & 31u);
	} else {
		++g.draws_reused;
		g.cpu_note_ms += Ms(start);
		return false;
	}
	const uint32_t need = e.window * e.instances;
	if (g.captured + need > MaxCaptureVertices()) {
		if (job.build) --g.builds, g.build_tris -= e.tris;
		if (job.mode == Mode::Compare) --g.checks;
		++g.skips[static_cast<uint32_t>(Skip::Records)];
		g.cpu_note_ms += Ms(start);
		return false;
	}
	rec.base        = g.captured;
	rec.window      = e.window;
	rec.instances   = e.instances;
	rec.pad         = 0;
	job.src         = g.captured;
	g.captured += need;
	e.capture_frame = g.frame;
	if (job.mode == Mode::Write) e.write_frame = g.frame;
	g.jobs.push_back(job);
	++g.draws_captured;
	g.cpu_note_ms += Ms(start);
	return true;
}

void NoteCamera(uint64_t vs_hash, std::span<const uint32_t> srt) {
	if (!g.ready || g.have_camera || !FrameGen::IsGbufferVertexShader(vs_hash) || srt.size() < FrameGen::SrtViewProj + 16) return;
	for (uint32_t i = 0; i < 16; ++i) std::memcpy(&g.view_proj[i], &srt[FrameGen::SrtViewProj + i], 4);
	g.have_camera = std::all_of(g.view_proj.begin(), g.view_proj.end(), [](float f) { return std::isfinite(f); });
}

void AfterTaa(GraphicContext& graphics, vk::CommandBuffer command) {
	if (!Active()) return;
	std::lock_guard lock(g.mutex);
	g_graphics = &graphics;
	if (!g.ready) return; // (sin ningun estado de G-buffer aun: nada que construir)
	EndFrame(graphics, command);
}

bool CurrentRayScene(RayScene& out) {
	out = {};
	if (!Active()) return false;
	std::lock_guard lock(g.mutex);
	if (!g.ready || g.ray_slot < 0 || g.tlas == nullptr) return false;
	out.tlas = reinterpret_cast<uint64_t>(static_cast<VkAccelerationStructureKHR>(g.tlas));
	out.info = vk::Buffer(g.rayinfo[g.ray_slot].buffer);
	out.size = sizeof(RayInfo);
	return true;
}

bool SceneCamera(std::array<float, 16>& vp) {
	if (!Active()) return false;
	std::lock_guard lock(g.mutex);
	if (!g_scene_vp_valid) return false;
	vp = g_scene_vp;
	return true;
}

vk::AccelerationStructureKHR SceneTlas(bool* built_now) {
	if (built_now != nullptr) *built_now = false;
	if (!Active()) return nullptr;
	std::lock_guard lock(g.mutex);
	if (!g.ready || g.tlas == nullptr) return nullptr;
	if (built_now != nullptr) *built_now = g.tlas_built;
	return g.tlas;
}

} // namespace Libs::Graphics::HwScene
