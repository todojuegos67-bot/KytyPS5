// wolv-weave-b, pieza (b): simulacion de la grabacion por hilo (src/local/vulkan-recording.cpp + el generado
// local-vulkan-recording.inc, los de verdad). Una secuencia de segmentos de llamadas vkCmd* al azar (punteros,
// arreglos, cadenas anidadas: barreras, rendering, push descriptors...) se hace dos veces:
//  - REFERENCIA: un solo hilo, cada llamada directa sobre el command buffer real T.
//  - PARALELO: W hilos graban los segmentos a la vez (productor pasivo, o grabacion aparte), borrando sus argumentos
//    nada mas llamar (copia profunda obligatoria), y el hilo "GPU" los empalma en orden:
//      modo 0 (Wolverine): ReplayList / TakeApartPart+ReplayTakenApartPart en el hilo que llama, sin productor;
//      modo 1 (fork):      ProducerScope en el hilo GPU, Splice / SpliceApartPart y el hilo Kyty.Record los ejecuta.
//    Un segmento que no se puede grabar (vkCmdPushDescriptorSetWithTemplateKHR: sin forma grabada) falla y el hilo GPU
//    lo hace el mismo, directo (como el weave con una parcela desconfiada).
// La secuencia que llega al "driver" (las funciones falsas de abajo: nombre, command buffer y argumentos en
// profundidad) se resume por segmento (llamadas + hash) y tiene que ser identica. Uso: sim [segmentos] [hilos] [modo].
#include "vulkan-recording.h"
#include "graphics/host_gpu/vulkanCommon.h"

#include <atomic>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <memory>
#include <random>
#include <thread>
#include <vector>

VULKAN_HPP_DEFAULT_DISPATCH_LOADER_DYNAMIC_STORAGE
namespace LocalPlatform {
void SetThreadName(const char*) {}
uint32_t ThreadId() { return 0; }
void PinThreadToCpuList(const char*) {}
bool TryPinThreadToCpuList(const char*) { return false; }
bool ProcessCpusIdleTime(uint64_t*, uint64_t*) { return false; }
} // namespace LocalPlatform
extern "C" {
volatile std::atomic<uint32_t> kyty_local_speculate_mode {0};
volatile std::atomic_uint32_t  kyty_local_weave_mode {1};
volatile std::atomic_uint32_t  kyty_local_weave_workers {0};
volatile std::atomic_uint32_t  kyty_local_weave_calls {128};
extern volatile std::atomic<uint32_t> kyty_local_vulkan_recording_mode;
}
namespace Weave {
std::atomic<bool> g_active {false};
}

namespace {
// ---- El "driver": cada llamada que le llega, resumida (FNV-1a de 64 bits sobre sus bytes en profundidad).
VkCommandBuffer const kTarget = reinterpret_cast<VkCommandBuffer>(uintptr_t {0x7a7a0000});
struct Sink {
	uint64_t hash  = 1469598103934665603ull;
	uint64_t calls = 0;
	bool     wrong_target = false;
	void Bytes(const void* p, size_t n) {
		const auto* b = static_cast<const unsigned char*>(p);
		for (size_t i = 0; i < n; ++i) hash = (hash ^ b[i]) * 1099511628211ull;
	}
	template <typename T>
	void Val(const T& v) { Bytes(&v, sizeof(v)); }
	void Begin(uint32_t id, VkCommandBuffer cb) {
		++calls;
		Val(id);
		if (cb != kTarget) wrong_target = true;
	}
};
Sink g_sink;
#define ARR(p, n) do { g_sink.Val(n); if ((n) != 0) g_sink.Bytes((p), sizeof(*(p)) * (n)); } while (0)

VKAPI_ATTR void VKAPI_CALL FDraw(VkCommandBuffer cb, uint32_t a, uint32_t b, uint32_t c, uint32_t d) {
	g_sink.Begin(1, cb); g_sink.Val(a); g_sink.Val(b); g_sink.Val(c); g_sink.Val(d);
}
VKAPI_ATTR void VKAPI_CALL FDispatch(VkCommandBuffer cb, uint32_t x, uint32_t y, uint32_t z) {
	g_sink.Begin(2, cb); g_sink.Val(x); g_sink.Val(y); g_sink.Val(z);
}
VKAPI_ATTR void VKAPI_CALL FViewport(VkCommandBuffer cb, uint32_t first, uint32_t n, const VkViewport* v) {
	g_sink.Begin(3, cb); g_sink.Val(first); ARR(v, n);
}
VKAPI_ATTR void VKAPI_CALL FScissor(VkCommandBuffer cb, uint32_t first, uint32_t n, const VkRect2D* v) {
	g_sink.Begin(4, cb); g_sink.Val(first); ARR(v, n);
}
VKAPI_ATTR void VKAPI_CALL FPush(VkCommandBuffer cb, VkPipelineLayout l, VkShaderStageFlags s, uint32_t off, uint32_t size,
                                 const void* p) {
	g_sink.Begin(5, cb); g_sink.Val(l); g_sink.Val(s); g_sink.Val(off); g_sink.Val(size); g_sink.Bytes(p, size);
}
VKAPI_ATTR void VKAPI_CALL FBarrier2(VkCommandBuffer cb, const VkDependencyInfo* d) {
	g_sink.Begin(6, cb); g_sink.Val(d->sType); g_sink.Val(d->pNext); g_sink.Val(d->dependencyFlags);
	ARR(d->pMemoryBarriers, d->memoryBarrierCount);
	ARR(d->pBufferMemoryBarriers, d->bufferMemoryBarrierCount);
	ARR(d->pImageMemoryBarriers, d->imageMemoryBarrierCount);
}
VKAPI_ATTR void VKAPI_CALL FBeginRendering(VkCommandBuffer cb, const VkRenderingInfo* r) {
	g_sink.Begin(7, cb); g_sink.Val(r->flags); g_sink.Val(r->renderArea); g_sink.Val(r->layerCount); g_sink.Val(r->viewMask);
	ARR(r->pColorAttachments, r->colorAttachmentCount);
	g_sink.Val(r->pDepthAttachment != nullptr);
	if (r->pDepthAttachment) g_sink.Val(*r->pDepthAttachment);
	g_sink.Val(r->pStencilAttachment != nullptr);
	if (r->pStencilAttachment) g_sink.Val(*r->pStencilAttachment);
}
VKAPI_ATTR void VKAPI_CALL FEndRendering(VkCommandBuffer cb) { g_sink.Begin(8, cb); }
VKAPI_ATTR void VKAPI_CALL FBindPipeline(VkCommandBuffer cb, VkPipelineBindPoint bp, VkPipeline p) {
	g_sink.Begin(9, cb); g_sink.Val(bp); g_sink.Val(p);
}
VKAPI_ATTR void VKAPI_CALL FBindSets(VkCommandBuffer cb, VkPipelineBindPoint bp, VkPipelineLayout l, uint32_t first,
                                     uint32_t n, const VkDescriptorSet* sets, uint32_t dn, const uint32_t* dyn) {
	g_sink.Begin(10, cb); g_sink.Val(bp); g_sink.Val(l); g_sink.Val(first); ARR(sets, n); ARR(dyn, dn);
}
VKAPI_ATTR void VKAPI_CALL FCopyBuffer(VkCommandBuffer cb, VkBuffer s, VkBuffer d, uint32_t n, const VkBufferCopy* r) {
	g_sink.Begin(11, cb); g_sink.Val(s); g_sink.Val(d); ARR(r, n);
}
VKAPI_ATTR void VKAPI_CALL FBindVB(VkCommandBuffer cb, uint32_t first, uint32_t n, const VkBuffer* b, const VkDeviceSize* o) {
	g_sink.Begin(12, cb); g_sink.Val(first); ARR(b, n); ARR(o, n);
}
VKAPI_ATTR void VKAPI_CALL FPushSet(VkCommandBuffer cb, VkPipelineBindPoint bp, VkPipelineLayout l, uint32_t set, uint32_t n,
                                    const VkWriteDescriptorSet* w) {
	g_sink.Begin(13, cb); g_sink.Val(bp); g_sink.Val(l); g_sink.Val(set); g_sink.Val(n);
	for (uint32_t i = 0; i < n; ++i) {
		g_sink.Val(w[i].dstBinding); g_sink.Val(w[i].dstArrayElement); g_sink.Val(w[i].descriptorType);
		if (w[i].descriptorType == VK_DESCRIPTOR_TYPE_STORAGE_BUFFER) ARR(w[i].pBufferInfo, w[i].descriptorCount);
		else ARR(w[i].pImageInfo, w[i].descriptorCount);
	}
}
VKAPI_ATTR void VKAPI_CALL FDepthBias(VkCommandBuffer cb, float a, float b, float c) {
	g_sink.Begin(14, cb); g_sink.Val(a); g_sink.Val(b); g_sink.Val(c);
}
VKAPI_ATTR void VKAPI_CALL FTemplate(VkCommandBuffer cb, VkDescriptorUpdateTemplate t, VkPipelineLayout l, uint32_t s,
                                     const void*) {
	g_sink.Begin(15, cb); g_sink.Val(t); g_sink.Val(l); g_sink.Val(s);
}

// ---- Un segmento: sus llamadas, deterministas por semilla, sobre `cb`. Los argumentos viven en la pila y se borran
// nada mas volver cada llamada (lo grabado tiene que ser una copia). `unrecordable`: incluye una llamada sin forma
// grabada (falla el segmento en un hilo que graba).
template <typename T>
static void Scrub(T* p, size_t n) { std::memset(static_cast<void*>(p), 0xcd, sizeof(T) * n); }

// (Todo argumento empieza a cero byte a byte, relleno incluido, y se rellena campo a campo: el "driver" resume los
// bytes en profundidad, y un relleno sin iniciar daria hashes distintos en las dos pasadas sin ser un fallo.)
template <typename T>
static void Zero(T* p, size_t n) { std::memset(static_cast<void*>(p), 0, sizeof(T) * n); }

uint32_t SegmentLength(uint64_t seed) { return 1 + static_cast<uint32_t>((seed * 0x9e3779b97f4a7c15ull) >> 56) % 160u; }

void Emit(uint64_t seed, VkCommandBuffer cb, bool unrecordable) {
	auto& d = VULKAN_HPP_DEFAULT_DISPATCHER;
	std::mt19937_64 rng(seed);
	const uint32_t  n = SegmentLength(seed);
	const uint32_t  bad_at = unrecordable ? static_cast<uint32_t>(rng() % n) : UINT32_MAX;
	for (uint32_t i = 0; i < n; ++i) {
		if (i == bad_at) {
			uint32_t data[4] = {1, 2, 3, 4};
			d.vkCmdPushDescriptorSetWithTemplateKHR(cb, reinterpret_cast<VkDescriptorUpdateTemplate>(uintptr_t {rng() | 1}),
			                                        reinterpret_cast<VkPipelineLayout>(uintptr_t {rng() | 1}), 0, data);
			continue;
		}
		auto u = [&] { return static_cast<uint32_t>(rng()); };
		auto h = [&]<typename H>(H) { return reinterpret_cast<H>(uintptr_t {rng() | 1}); };
		switch (rng() % 14) {
			case 0: d.vkCmdDraw(cb, u(), u(), u(), u()); break;
			case 1: d.vkCmdDispatch(cb, u(), u(), u()); break;
			case 2: {
				VkViewport v[16];
				Zero(v, 16);
				const uint32_t k = 1 + u() % 16;
				for (uint32_t j = 0; j < k; ++j) {
					v[j].x = float(u() % 999); v[j].y = float(u() % 999); v[j].width = 1.0f + float(u() % 99);
					v[j].height = 2.0f; v[j].maxDepth = 1.0f;
				}
				d.vkCmdSetViewport(cb, u() % 4, k, v);
				Scrub(v, 16);
				break;
			}
			case 3: {
				VkRect2D r[8];
				Zero(r, 8);
				const uint32_t k = 1 + u() % 8;
				for (uint32_t j = 0; j < k; ++j) {
					r[j].offset.x = int32_t(u() % 99); r[j].offset.y = int32_t(u() % 99);
					r[j].extent.width = u() % 4096; r[j].extent.height = u() % 4096;
				}
				d.vkCmdSetScissor(cb, 0, k, r);
				Scrub(r, 8);
				break;
			}
			case 4: {
				uint32_t data[32];
				const uint32_t k = 1 + u() % 32;
				for (uint32_t j = 0; j < k; ++j) data[j] = u();
				d.vkCmdPushConstants(cb, h(VkPipelineLayout {}), VK_SHADER_STAGE_ALL, 4 * (u() % 8), 4 * k, data);
				Scrub(data, 32);
				break;
			}
			case 5: {
				VkMemoryBarrier2       m[3];
				VkBufferMemoryBarrier2 b[6];
				VkImageMemoryBarrier2  im[6];
				Zero(m, 3); Zero(b, 6); Zero(im, 6);
				const uint32_t mk = u() % 4, bk = u() % 7, ik = u() % 7;
				for (uint32_t j = 0; j < mk; ++j) {
					m[j].sType = VK_STRUCTURE_TYPE_MEMORY_BARRIER_2;
					m[j].srcStageMask = u(); m[j].srcAccessMask = u(); m[j].dstStageMask = u(); m[j].dstAccessMask = u();
				}
				for (uint32_t j = 0; j < bk; ++j) {
					b[j].sType = VK_STRUCTURE_TYPE_BUFFER_MEMORY_BARRIER_2;
					b[j].srcStageMask = u(); b[j].dstAccessMask = u(); b[j].buffer = h(VkBuffer {}); b[j].offset = u(); b[j].size = u();
				}
				for (uint32_t j = 0; j < ik; ++j) {
					im[j].sType = VK_STRUCTURE_TYPE_IMAGE_MEMORY_BARRIER_2;
					im[j].oldLayout = VkImageLayout(u() % 8); im[j].newLayout = VkImageLayout(u() % 8); im[j].image = h(VkImage {});
					im[j].subresourceRange.aspectMask = VK_IMAGE_ASPECT_COLOR_BIT; im[j].subresourceRange.baseMipLevel = u() % 12;
					im[j].subresourceRange.levelCount = 1 + u() % 3; im[j].subresourceRange.baseArrayLayer = u() % 6;
					im[j].subresourceRange.layerCount = 1;
				}
				VkDependencyInfo info;
				Zero(&info, 1);
				info.sType = VK_STRUCTURE_TYPE_DEPENDENCY_INFO;
				info.dependencyFlags = u() & 1u;
				info.memoryBarrierCount = mk; info.pMemoryBarriers = mk ? m : nullptr;
				info.bufferMemoryBarrierCount = bk; info.pBufferMemoryBarriers = bk ? b : nullptr;
				info.imageMemoryBarrierCount = ik; info.pImageMemoryBarriers = ik ? im : nullptr;
				d.vkCmdPipelineBarrier2(cb, &info);
				Scrub(m, 3); Scrub(b, 6); Scrub(im, 6); Scrub(&info, 1);
				break;
			}
			case 6: {
				VkRenderingAttachmentInfo c[8], depth, stencil;
				Zero(c, 8); Zero(&depth, 1); Zero(&stencil, 1);
				const uint32_t k = u() % 9;
				for (uint32_t j = 0; j < k; ++j) {
					c[j].sType = VK_STRUCTURE_TYPE_RENDERING_ATTACHMENT_INFO;
					c[j].imageView = h(VkImageView {}); c[j].imageLayout = VK_IMAGE_LAYOUT_GENERAL;
					c[j].loadOp = VkAttachmentLoadOp(u() % 3); c[j].clearValue.color.uint32[0] = u(); c[j].clearValue.color.uint32[3] = u();
				}
				depth.sType = VK_STRUCTURE_TYPE_RENDERING_ATTACHMENT_INFO; depth.imageView = h(VkImageView {});
				depth.clearValue.depthStencil.depth = float(u() % 1000) / 1000.0f;
				depth.clearValue.depthStencil.stencil = u() & 255u;
				std::memcpy(&stencil, &depth, sizeof(depth));
				VkRenderingInfo r;
				Zero(&r, 1);
				r.sType = VK_STRUCTURE_TYPE_RENDERING_INFO;
				r.renderArea.extent.width = u() % 4096; r.renderArea.extent.height = u() % 4096; r.layerCount = 1 + u() % 6;
				r.colorAttachmentCount = k; r.pColorAttachments = k ? c : nullptr;
				const uint32_t which = u() % 4;
				r.pDepthAttachment = (which & 1u) ? &depth : nullptr;
				r.pStencilAttachment = (which & 2u) ? &stencil : nullptr;
				d.vkCmdBeginRendering(cb, &r);
				Scrub(c, 8); Scrub(&depth, 1); Scrub(&stencil, 1); Scrub(&r, 1);
				break;
			}
			case 7: d.vkCmdEndRendering(cb); break;
			case 8: d.vkCmdBindPipeline(cb, VkPipelineBindPoint(u() & 1u), h(VkPipeline {})); break;
			case 9: {
				VkDescriptorSet s[8];
				uint32_t        dyn[8];
				const uint32_t  k = 1 + u() % 8, dk = u() % 9;
				for (uint32_t j = 0; j < k; ++j) s[j] = h(VkDescriptorSet {});
				for (uint32_t j = 0; j < dk; ++j) dyn[j] = u();
				d.vkCmdBindDescriptorSets(cb, VK_PIPELINE_BIND_POINT_GRAPHICS, h(VkPipelineLayout {}), u() % 4, k, s, dk,
				                          dk ? dyn : nullptr);
				Scrub(s, 8); Scrub(dyn, 8);
				break;
			}
			case 10: {
				VkBufferCopy r[12];
				Zero(r, 12);
				const uint32_t k = 1 + u() % 12;
				for (uint32_t j = 0; j < k; ++j) { r[j].srcOffset = u(); r[j].dstOffset = u(); r[j].size = 1 + u(); }
				d.vkCmdCopyBuffer(cb, h(VkBuffer {}), h(VkBuffer {}), k, r);
				Scrub(r, 12);
				break;
			}
			case 11: {
				VkBuffer     b[8];
				VkDeviceSize o[8];
				const uint32_t k = 1 + u() % 8;
				for (uint32_t j = 0; j < k; ++j) { b[j] = h(VkBuffer {}); o[j] = u(); }
				d.vkCmdBindVertexBuffers(cb, u() % 4, k, b, o);
				Scrub(b, 8); Scrub(o, 8);
				break;
			}
			case 12: {
				VkDescriptorBufferInfo bi[4][4];
				VkDescriptorImageInfo  ii[4][4];
				VkWriteDescriptorSet   w[4];
				Zero(&bi[0][0], 16); Zero(&ii[0][0], 16); Zero(w, 4);
				const uint32_t k = 1 + u() % 4;
				for (uint32_t j = 0; j < k; ++j) {
					w[j].sType = VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET;
					w[j].dstBinding = u() % 16; w[j].descriptorCount = 1 + u() % 4;
					if (u() & 1u) {
						w[j].descriptorType = VK_DESCRIPTOR_TYPE_STORAGE_BUFFER;
						for (uint32_t q = 0; q < w[j].descriptorCount; ++q) {
							bi[j][q].buffer = h(VkBuffer {}); bi[j][q].offset = u(); bi[j][q].range = 1 + u();
						}
						w[j].pBufferInfo = bi[j];
						w[j].pImageInfo = reinterpret_cast<const VkDescriptorImageInfo*>(uintptr_t {16}); // (basura: no se lee)
					} else {
						w[j].descriptorType = VK_DESCRIPTOR_TYPE_SAMPLED_IMAGE;
						for (uint32_t q = 0; q < w[j].descriptorCount; ++q) {
							ii[j][q].imageView = h(VkImageView {}); ii[j][q].imageLayout = VK_IMAGE_LAYOUT_GENERAL;
						}
						w[j].pImageInfo = ii[j];
					}
				}
				d.vkCmdPushDescriptorSetKHR(cb, VK_PIPELINE_BIND_POINT_COMPUTE, h(VkPipelineLayout {}), u() % 4, k, w);
				Scrub(&bi[0][0], 16); Scrub(&ii[0][0], 16); Scrub(w, 4);
				break;
			}
			default: d.vkCmdSetDepthBias(cb, float(u() % 100), float(u() % 7), float(u() % 3)); break;
		}
	}
}

struct Result {
	std::atomic<int>                                   ready {0};
	bool                                               apart = false, unrecordable = false;
	LocalVulkanRecording::ChunkList                    list;
	std::shared_ptr<LocalVulkanRecording::Apart>       buffer;
	uint64_t                                           calls = 0;
};

int Fail(const char* what, uint64_t seg) {
	std::printf("DIFERENCIAS: %s (segmento %llu)\n", what, static_cast<unsigned long long>(seg));
	std::fflush(stdout);
	std::exit(1);
}
} // namespace

int main(int argc, char** argv) {
	const uint64_t segments = argc > 1 ? std::strtoull(argv[1], nullptr, 10) : 20000;
	const unsigned workers  = argc > 2 ? static_cast<unsigned>(std::strtoul(argv[2], nullptr, 10)) : 6;
	const int      mode     = argc > 3 ? std::atoi(argv[3]) : 0;
	auto& api = VULKAN_HPP_DEFAULT_DISPATCHER;
	api.vkCmdDraw = FDraw; api.vkCmdDispatch = FDispatch; api.vkCmdSetViewport = FViewport; api.vkCmdSetScissor = FScissor;
	api.vkCmdPushConstants = FPush; api.vkCmdPipelineBarrier2 = FBarrier2; api.vkCmdBeginRendering = FBeginRendering;
	api.vkCmdEndRendering = FEndRendering; api.vkCmdBindPipeline = FBindPipeline; api.vkCmdBindDescriptorSets = FBindSets;
	api.vkCmdCopyBuffer = FCopyBuffer; api.vkCmdBindVertexBuffers = FBindVB; api.vkCmdPushDescriptorSetKHR = FPushSet;
	api.vkCmdSetDepthBias = FDepthBias; api.vkCmdPushDescriptorSetWithTemplateKHR = FTemplate;
	LocalVulkanRecording::Install();

	// Que segmentos son aparte / no grabables: deterministas.
	auto is_apart = [](uint64_t s) { return ((s * 0xc2b2ae3d27d4eb4full) >> 61) & 1u; };
	auto is_bad   = [](uint64_t s) { return ((s * 0x165667b19e3779f9ull) >> 58) == 0; }; // ~1/64
	auto seed_of  = [](uint64_t s) { return s * 0x9e3779b97f4a7c15ull + 12345u; };

	// REFERENCIA: todo directo, un hilo.
	std::vector<std::pair<uint64_t, uint64_t>> ref(segments);
	for (uint64_t s = 0; s < segments; ++s) {
		Emit(seed_of(s), kTarget, is_bad(s));
		ref[s] = {g_sink.calls, g_sink.hash};
	}
	if (g_sink.wrong_target) Fail("la referencia llego a otro command buffer", 0);
	const auto ref_calls = g_sink.calls;
	g_sink = {};

	// PARALELO.
	std::vector<Result> results(segments);
	std::atomic<uint64_t> next {0};
	std::vector<std::thread> pool;
	for (unsigned w = 0; w < workers; ++w) {
		pool.emplace_back([&] {
			LocalVulkanRecording::PassiveProducerScope passive;
			for (uint64_t s; (s = next.fetch_add(1)) < segments;) {
				auto& r = results[s];
				r.unrecordable = is_bad(s);
				// (No mas de 512 segmentos por delante del hilo GPU: la memoria de los grabados.)
				while (s >= 512 && results[s - 512].ready.load(std::memory_order_acquire) != 2) std::this_thread::yield();
				if (is_apart(s)) {
					r.apart = true;
					LocalVulkanRecording::BeginApart();
					Emit(seed_of(s), LocalVulkanRecording::ApartMarker(), r.unrecordable);
					r.calls  = LocalVulkanRecording::ApartCalls();
					r.buffer = LocalVulkanRecording::EndApart(true);
				} else {
					LocalVulkanRecording::BeginSegment();
					Emit(seed_of(s), LocalVulkanRecording::PlaceholderCommandBuffer(), r.unrecordable);
					r.list = LocalVulkanRecording::EndSegment();
				}
				r.ready.store(1, std::memory_order_release);
			}
		});
	}
	std::unique_ptr<LocalVulkanRecording::ProducerScope> producer;
	if (mode == 1) {
		producer = std::make_unique<LocalVulkanRecording::ProducerScope>();
		kyty_local_vulkan_recording_mode.store(1);
	}
	std::mt19937_64 rng(99);
	uint64_t fallbacks = 0, parts = 0;
	for (uint64_t s = 0; s < segments; ++s) {
		auto& r = results[s];
		while (r.ready.load(std::memory_order_acquire) != 1) std::this_thread::yield();
		bool done = false;
		if (r.apart) {
			if (r.buffer) {
				if (r.unrecordable) Fail("una grabacion aparte con una llamada no grabable no fallo", s);
				// Partes al azar, en orden, que cubren todas sus llamadas.
				uint64_t at = 0;
				const uint64_t calls = r.calls;
				while (at < calls) {
					const uint64_t end  = std::min<uint64_t>(calls, at + 1 + rng() % 40);
					const bool     last = end == calls;
					if (mode == 0) {
						if (!LocalVulkanRecording::TakeApartPart(r.buffer, at, end, last)) Fail("parte rechazada", s);
						LocalVulkanRecording::ReplayTakenApartPart(r.buffer, kTarget, at, end, last);
					} else if (!LocalVulkanRecording::SpliceApartPart(r.buffer, kTarget, at, end, last)) {
						Fail("parte rechazada", s);
					}
					// Una parte vacia, o que repite llamadas ya tomadas, se rechaza sin grabar nada.
					if (LocalVulkanRecording::TakeApartPart(r.buffer, 0, 0, false)) Fail("parte vacia aceptada", s);
					if (!last && LocalVulkanRecording::TakeApartPart(r.buffer, at, end, false)) Fail("parte repetida aceptada", s);
					at = end;
					++parts;
				}
				r.buffer.reset();
				done = true;
			}
		} else {
			if (r.list.failed != r.unrecordable) Fail("un segmento fallo sin motivo, o no fallo con uno", s);
			done = mode == 0 ? LocalVulkanRecording::ReplayList(r.list, kTarget) : LocalVulkanRecording::Splice(r.list, kTarget);
		}
		if (!done) { // (el hilo GPU lo hace el mismo)
			Emit(seed_of(s), kTarget, r.unrecordable);
			++fallbacks;
		}
		if (mode == 1) LocalVulkanRecording::Drain();
		if (g_sink.calls != ref[s].first || g_sink.hash != ref[s].second) Fail("la secuencia final no es la de un hilo", s);
		r.ready.store(2, std::memory_order_release);
	}
	for (auto& t: pool) t.join();
	producer.reset();
	if (g_sink.wrong_target) Fail("una llamada llego a otro command buffer (marcador o placeholder)", 0);
	std::printf("segmentos %llu, llamadas %llu (iguales a un hilo), hilos %u, modo %d, partes aparte %llu, hechos por el "
	            "hilo GPU %llu, DIFERENCIAS 0\n",
	            static_cast<unsigned long long>(segments), static_cast<unsigned long long>(ref_calls), workers, mode,
	            static_cast<unsigned long long>(parts), static_cast<unsigned long long>(fallbacks));
	return 0;
}
