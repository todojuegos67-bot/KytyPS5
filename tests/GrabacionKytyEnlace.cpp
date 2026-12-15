// (kyty-base-multihilo, revision I2; ampliada en el paso 5c: el camino B va por el Orquestador real y BackendMt, con el
// verificador KYTY_MT_VERIFICA=1 y los controles I-a/I-b/I-c: docs/DISENO-MULTIHILO.md §22)
// Prueba de ENLACE de la grabacion T con el codigo real de Kyty:
//   ENLAZADO (objetos compilados del emulador, sin copiar):
//     src/graphics/guest_gpu/mt/grabacionKyty.cpp  -> ConstruyeDrawT, Hilo (Abre, IniciaDraw, Sube, Escrituras, Graba,
//                                                     Cierra), Ejecuta (la union: descartes, promocion, generaciones,
//                                                     globales, transiciones, efectos, Pools::Execute, valla, reanudacion)
//     src/graphics/host_gpu/renderer/mhSecondaries.cpp -> Lane/Pools reales (secundarios por hilo, Execute en orden)
//     src/graphics/host_gpu/renderer/context.cpp       -> CommandBuffer real (BeginRendering/EndRendering/
//                                                         ResumeRendering/SameRendering/DepthStoreOp...): la union y la
//                                                         REFERENCIA SERIAL abren y cierran los pases con este codigo
//     src/graphics/host_gpu/renderer/image/imageView.cpp -> ImageViewOps::DepthAspectMask
//   y las cabeceras reales: mt/grabacion.h (Grabador, DescHilo, Anillo, Vallas), pipeline/pipelineMt.h (seqlock de la
//   generacion y Retirados con la EBR de TexMt::Seccion), textureCacheMt.h (Seccion, PlanLayouts), LeePipelineMt /
//   EscribePipelineMt (pipelineCache.h).
//   Vulkan: un DOBLE detras del cargador dinamico de vulkan.hpp (VULKAN_HPP_DEFAULT_DISPATCHER): cada vkCmd* anota la
//   llamada con todos sus argumentos; vkCreate/Destroy de pipelines, pools, sets y command buffers con su estado.
//
// MANTENIDO A MANO (no se puede enlazar: cada uno arrastra la cache entera, VMA o el ejecutor del emulador). Cada sitio
// es una copia del original citado; si el original cambia, hay que cambiar la copia:
//   [M1] BindPipelineHandle (pipelineCache.cpp): solo la parte que importa aqui (rehacer con EscribePipelineMt).
//   [M2] PipelineCache::PromoteOptimized (pipelineCache.cpp): m_replaced + EscribePipelineMt(build.pipeline).
//   [M3] PipelineCache::EvictIdlePipelines / RamDiet: EscribePipelineMt(nullptr) + Retirados::Retira (el mismo
//        PipelineMt::Retirados que la cache; solo la decision de cuando desalojar es de la prueba: al azar).
//   [M4] DescriptorSetBuilderMt::BuildWrites + AppendNativeWrites (descriptors.cpp): las escrituras de la draw (EscriturasDe)
//        y los globales (generacion BDA antes, punteros despues).
//   [M5] ResuelveDinamicoMt / ResolveGraphicsDynamicParams (renderDraw.cpp): el estado dinamico ya resuelto de la draw.
//   [M6] Referencia serial (renderDraw.cpp ExecutePreparedDraw: CommitVertexBuffers, CommitBindings, CommitIndexBuffer,
//        EmitGraphicsDynamicParams, CommitGraphicsState, EmitDrawPrimitives; AcquireRenderTargets: el RenderState).
//        Los pases (BeginRendering...) son los REALES de context.cpp.
//   [M7] Image::Transit (image.cpp): si cambia layout o acceso, EndRendering + barrera de esa imagen.
//   [M8] FindGraphicsFast (pipelineCache.cpp): sin acierto con una promocion pendiente (m_optimized_builds !=
//        m_promoted_pub).
//   Ademas (sin efecto aqui): FrameGen::OnBeginRendering (apunta), PublicacionDinamicaActiva (false), Buffer::Flush (no
//   se llama: anillo coherente), ShaderAccessBarrier / SombrasXprMedirAlCerrar (no se llaman).
//
// Que comprueba, con N traductores a la vez que un hilo de "rotacion" que desaloja, rehace, promueve, retira (RamDiet) y
// hace crecer la tabla BDA (todo lo que hace el hilo de render, con su mismo cerrojo que la union: un solo escritor):
//   - por segmento ejecutado: S (el secundario, normalizado al ejecutarlo) == R (la ruta serial de esas draws desde ese
//     estado, con el pipeline que la serie ligaria AHORA: promocion + BindPipelineHandle), con el OBJETO de pipeline (no
//     el valor del handle) y los sets por contenido; R sin barreras;
//   - ningun pipeline destruido grabado ni ejecutado (vkCmdBindPipeline y vkCmdExecuteCommands miran el objeto);
//   - de punta a punta: la firma de cada draw (lo grabado para ella, su pase, las limpiezas antes) igual que la serie
//     entera sin rotacion (pipelines por indice, tabla BDA por clase).
// Controles (deben detectarse): sin EBR; comparar el handle en vez de la generacion (ABA, con EBR quitada para que el
// valor se reutilice); union sin promover; union sin mirar los globales; union que transita solo si cambia el layout.
// Ademas: un build optimizado que termina entre la traduccion y la union (1 de cada 32 segmentos), y KYTY_MT=0
// (Retirados inactivo destruye en el acto, sin marcas EBR). Modo 'a': control para TSan (escritura sin atomic_ref).
//   F="-std=c++20 -O2 -DFMT_HEADER_ONLY -DNOMINMAX -DKYTY_PLATFORM_LINUX -DTRACY_ENABLE <las -I del emulador>"
//   for f in src/graphics/guest_gpu/mt/grabacionKyty.cpp src/graphics/host_gpu/renderer/mhSecondaries.cpp \
//            src/graphics/host_gpu/renderer/context.cpp src/graphics/host_gpu/renderer/image/imageView.cpp \
//            src/common/threads.cpp tests/GrabacionKytyEnlace.cpp; do clang++ $F -c $f -o o/$(basename $f .cpp).o; done
//   clang++ -pthread o/*.o -o enlace && ./enlace 1000000 3      (TSan: -O1 -g -fsanitize=thread; enlazar con g++)
#include "graphics/guest_gpu/hardwareContext.h"
#include "graphics/guest_gpu/mt/backendMt.h"
#include "graphics/guest_gpu/mt/grabacionKyty.h"
#include "graphics/guest_gpu/mt/orquestador.h"
#include "graphics/host_gpu/graphicContext.h"
#include "graphics/host_gpu/renderer/cache/streamBuffer.h"
#include "graphics/host_gpu/renderer/commandScheduler.h"
#include "graphics/host_gpu/renderer/image/imageView.h"
#include "graphics/host_gpu/renderer/pipeline/pipelineCache.h"
#include "graphics/host_gpu/renderer/render.h"

#include <algorithm>
#include <atomic>
#include <chrono>
#include <cinttypes>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <deque>
#include <functional>
#include <mutex>
#include <random>
#include <thread>
#include <unordered_map>
#include <vector>

VULKAN_HPP_DEFAULT_DISPATCH_LOADER_DYNAMIC_STORAGE

using namespace Libs::Graphics;
namespace G  = Mt::Grabacion;
namespace GK = Mt::GrabacionKyty;
using Mt::Trad::Motivo;

// ======================================================================= acceso a miembros privados (instanciacion explicita)
template <class Tag, typename Tag::type M>
struct Robo {
	friend typename Tag::type Miembro(Tag) { return M; }
};
struct TagCbBuf {
	using type = vk::CommandBuffer CommandBuffer::*;
	friend type Miembro(TagCbBuf);
};
template struct Robo<TagCbBuf, &CommandBuffer::m_buffer>;
struct TagBufBuf {
	using type = vk::Buffer Buffer::*;
	friend type Miembro(TagBufBuf);
};
template struct Robo<TagBufBuf, &Buffer::m_buffer>;
struct TagHiloG { // (pg6, I-1: apagar el Peligro de T del grabador del Hilo)
	using type = Mt::Grabacion::Grabador<vk::CommandBuffer, Mt::GrabacionKyty::Dev> Mt::GrabacionKyty::Hilo::*;
	friend type Miembro(TagHiloG);
};
template struct Robo<TagHiloG, &Mt::GrabacionKyty::Hilo::m_g>;

namespace {

uint64_t Mezcla(uint64_t a, uint64_t b) {
	a ^= b + 0x9e3779b97f4a7c15ull + (a << 6) + (a >> 2);
	a ^= a >> 31;
	a *= 0xbf58476d1ce4e5b9ull;
	return a ^ (a >> 29);
}
uint64_t Fnv(const void* p, size_t n, uint64_t h = 1469598103934665603ull) {
	const auto* b = static_cast<const uint8_t*>(p);
	for (size_t i = 0; i < n; ++i) h = (h ^ b[i]) * 1099511628211ull;
	return h;
}
template <class H>
uint64_t Id(H h) {
	return static_cast<uint64_t>(reinterpret_cast<uintptr_t>(static_cast<typename H::CType>(h)));
}
template <class H>
H Hd(uint64_t id) {
	return H(reinterpret_cast<typename H::CType>(static_cast<uintptr_t>(id)));
}
constexpr uint64_t IdVista0 = 0x20000, IdLayout0 = 0x40000, IdSetLayout0 = 0x50000, IdSampler0 = 0x60000,
                   IdBufer0 = 0x10000, IdAnillo0 = 0xA0000, IdAnilloRender = 0xAFFFF, IdBda0 = 0xB00000, IdFallo = 0xC0000,
                   IdLod = 0xC0001, IdPipe0 = 0x1000000;

// ======================================================================================== el doble de Vulkan
enum Op : uint64_t {
	BVB = 1, PC, PDS, BDS, BIB, VP, SC, LW, BC, DTE, DWE, DCO, DBE, DB, SCM, SWM, SR, CWE, FL, BP, BR, ER, DR, DI, BAR2, EXEC,
	SUB, FLU, EFZ // (PROHIBIDO GRABAR) subida/copia de una cache, Flush, EndRendering forzado del planificador (marcas)
};
using Traza = std::vector<uint64_t>;
struct Cmd {
	Traza t;
	bool  secundario = false;
};

struct Doble {
	std::mutex m;
	// pipelines: valor del handle -> objeto vivo (el valor se reutiliza: ABA posible si alguien destruye antes de tiempo)
	std::unordered_map<uint64_t, uint64_t> handle_obj; // handle -> objeto (vivo)
	std::unordered_map<uint64_t, uint32_t> obj_pipe;   // objeto -> indice de Pipeline (para la comparacion de punta a punta)
	std::unordered_map<uint64_t, bool>     obj_vivo;
	std::vector<uint64_t>                  libres; // valores de handle liberados (se reutilizan primero: LIFO)
	uint64_t                               sig_handle = IdPipe0, sig_obj = 0;
	// descriptores
	std::unordered_map<uint64_t, std::vector<uint64_t>> sets;     // set -> escrituras codificadas
	std::unordered_map<uint64_t, std::vector<uint64_t>> pool_sets; // pool -> sets
	std::unordered_map<uint64_t, uint32_t>              pool_cap;
	uint64_t                                            sig_set = 1, sig_pool = 0x70000;
	// anillos: handle -> memoria (registrados antes de lanzar hilos)
	std::unordered_map<uint64_t, std::vector<uint8_t>*> anillos;
	std::atomic<uint64_t>                               bind_muerto {0}, exec_muerto {0};
	std::deque<Cmd>                                     cmds;
	std::vector<uint64_t>*                              ultimo_exec = nullptr; // (S normalizado del ultimo Execute)
};
Doble g_d;

vk::Pipeline NuevoHandle(uint32_t pipe) {
	std::lock_guard l(g_d.m);
	uint64_t h;
	if (!g_d.libres.empty()) {
		h = g_d.libres.back();
		g_d.libres.pop_back();
	} else {
		h = g_d.sig_handle++;
	}
	const uint64_t o   = ++g_d.sig_obj;
	g_d.handle_obj[h]  = o;
	g_d.obj_pipe[o]    = pipe;
	g_d.obj_vivo[o]    = true;
	return Hd<vk::Pipeline>(h);
}

void CodificaEscritura(const VkWriteDescriptorSet& w, std::vector<uint64_t>& out) {
	out.push_back(0xE5C);
	out.push_back(w.dstBinding);
	out.push_back(w.dstArrayElement);
	out.push_back(static_cast<uint64_t>(w.descriptorType));
	out.push_back(w.descriptorCount);
	out.push_back(w.pBufferInfo != nullptr ? 0 : (w.pImageInfo != nullptr ? 1 : 2));
	for (uint32_t i = 0; i < w.descriptorCount; ++i) {
		if (w.pBufferInfo != nullptr) {
			out.push_back(reinterpret_cast<uintptr_t>(w.pBufferInfo[i].buffer));
			out.push_back(w.pBufferInfo[i].offset);
			out.push_back(w.pBufferInfo[i].range);
		} else if (w.pImageInfo != nullptr) {
			out.push_back(reinterpret_cast<uintptr_t>(w.pImageInfo[i].sampler));
			out.push_back(reinterpret_cast<uintptr_t>(w.pImageInfo[i].imageView));
			out.push_back(static_cast<uint64_t>(w.pImageInfo[i].imageLayout));
		}
	}
}

const char* NombreOp(uint64_t op) {
	static const char* const n[] = {"?", "vkCmdBindVertexBuffers", "vkCmdPushConstants", "vkCmdPushDescriptorSetKHR",
	                                "vkCmdBindDescriptorSets", "vkCmdBindIndexBuffer", "vkCmdSetViewportWithCount",
	                                "vkCmdSetScissorWithCount", "vkCmdSetLineWidth", "vkCmdSetBlendConstants",
	                                "vkCmdSetDepthTestEnable", "vkCmdSetDepthWriteEnable", "vkCmdSetDepthCompareOp",
	                                "vkCmdSetDepthBiasEnable", "vkCmdSetDepthBias", "vkCmdSetStencilCompareMask",
	                                "vkCmdSetStencilWriteMask", "vkCmdSetStencilReference", "vkCmdSetColorWriteEnableEXT",
	                                "vkCmdSetAttachmentFeedbackLoopEnableEXT", "vkCmdBindPipeline", "vkCmdBeginRendering",
	                                "vkCmdEndRendering", "vkCmdDraw", "vkCmdDrawIndexed", "vkCmdPipelineBarrier2",
	                                "vkCmdExecuteCommands", "subida", "Flush", "EndRendering forzado"};
	return op < std::size(n) ? n[op] : "?";
}
Traza& T(VkCommandBuffer cb) { return reinterpret_cast<Cmd*>(cb)->t; }
void   Rec(VkCommandBuffer cb, Op op, std::initializer_list<uint64_t> a) {
    auto& t = T(cb);
    t.push_back(op);
    t.push_back(a.size());
    t.insert(t.end(), a.begin(), a.end());
}
size_t Abre(VkCommandBuffer cb, Op op) {
	auto& t = T(cb);
	t.push_back(op);
	t.push_back(0);
	return t.size();
}
void Cierra(VkCommandBuffer cb, size_t at) { T(cb)[at - 1] = T(cb).size() - at; }
uint64_t F(float f) { return std::bit_cast<uint32_t>(f); }
void Adj(const VkRenderingAttachmentInfo* a, Traza& t) {
	if (a == nullptr) return t.push_back(0);
	t.push_back(1);
	t.push_back(reinterpret_cast<uintptr_t>(a->imageView));
	t.push_back(static_cast<uint64_t>(a->imageLayout));
	t.push_back(static_cast<uint64_t>(a->loadOp));
	t.push_back(static_cast<uint64_t>(a->storeOp));
	t.push_back(Fnv(&a->clearValue, sizeof(a->clearValue)));
}

// Normaliza: sets -> contenido; infos de bufer en un anillo -> bytes; BP -> objeto (y su indice de pipeline si
// `por_indice`); bufer BDA -> su clase si `por_indice`.
void NormEscrituras(const uint64_t*& p, uint64_t n_esc, std::vector<uint64_t>& out, bool por_indice) {
	for (uint64_t k = 0; k < n_esc; ++k) {
		out.push_back(*p++);
		const uint64_t b = *p++, e = *p++, ty = *p++, n = *p++, cl = *p++;
		out.insert(out.end(), {b, e, ty, n, cl});
		for (uint64_t i = 0; i < n; ++i) {
			if (cl == 0) {
				const uint64_t buf = *p++, off = *p++, rango = *p++;
				const auto     it  = g_d.anillos.find(buf);
				if (it != g_d.anillos.end()) {
					const auto& m = *it->second;
					out.push_back(0xA1);
					out.push_back(off + rango <= m.size() ? Fnv(m.data() + off, rango) : 0xBAD);
					out.push_back(rango);
				} else {
					out.insert(out.end(), {0xB0, por_indice && buf >= IdBda0 && buf < IdBda0 + 0x100000 ? IdBda0 : buf, off, rango});
				}
			} else if (cl == 1) {
				out.insert(out.end(), {p[0], p[1], p[2]});
				p += 3;
			}
		}
	}
}
void Normaliza(const Traza& t, std::vector<uint64_t>& out, bool por_indice) {
	for (size_t i = 0; i < t.size();) {
		const uint64_t  op = t[i], n = t[i + 1];
		const uint64_t* a  = t.data() + i + 2;
		std::vector<uint64_t> x;
		if (op == PDS) {
			x.insert(x.end(), a, a + 4);
			const uint64_t* p = a + 4;
			NormEscrituras(p, a[3], x, por_indice);
		} else if (op == BDS) {
			x.insert(x.end(), a, a + 4);
			for (uint64_t k = 0; k < a[3]; ++k) {
				std::lock_guard l(g_d.m);
				const auto it = g_d.sets.find(a[4 + k]);
				if (it == g_d.sets.end()) {
					x.push_back(0xDEAD);
					continue;
				}
				const uint64_t* p   = it->second.data();
				const uint64_t* fin = p + it->second.size();
				while (p < fin) NormEscrituras(p, 1, x, por_indice);
			}
			x.insert(x.end(), a + 4 + a[3], a + n);
		} else if (op == BP) {
			x = {a[0], a[2]}; // (bind point, objeto)
			if (por_indice) {
				std::lock_guard l(g_d.m);
				x[1] = g_d.obj_pipe.count(a[2]) ? g_d.obj_pipe[a[2]] : 0xDEAD;
			}
		} else {
			x.assign(a, a + n);
		}
		out.push_back(op);
		out.push_back(x.size());
		out.insert(out.end(), x.begin(), x.end());
		i += 2 + n;
	}
}

// ---- funciones del doble (las que llama vulkan.hpp por el cargador dinamico)
VKAPI_ATTR void VKAPI_CALL CmdBindVertexBuffers(VkCommandBuffer cb, uint32_t first, uint32_t n, const VkBuffer* b,
                                                 const VkDeviceSize* o) {
	const auto at = Abre(cb, BVB);
	T(cb).push_back(first);
	T(cb).push_back(n);
	for (uint32_t i = 0; i < n; ++i) T(cb).push_back(reinterpret_cast<uintptr_t>(b[i])), T(cb).push_back(o[i]);
	Cierra(cb, at);
}
VKAPI_ATTR void VKAPI_CALL CmdPushConstants(VkCommandBuffer cb, VkPipelineLayout l, VkShaderStageFlags st, uint32_t off,
                                             uint32_t size, const void* d) {
	const auto at = Abre(cb, PC);
	T(cb).insert(T(cb).end(), {reinterpret_cast<uintptr_t>(l), st, off, size});
	for (uint32_t i = 0; i < size / 4; ++i) {
		uint32_t w;
		std::memcpy(&w, static_cast<const uint8_t*>(d) + i * 4, 4);
		T(cb).push_back(w);
	}
	Cierra(cb, at);
}
VKAPI_ATTR void VKAPI_CALL CmdPushDescriptorSet(VkCommandBuffer cb, VkPipelineBindPoint bp, VkPipelineLayout l, uint32_t set,
                                                 uint32_t n, const VkWriteDescriptorSet* w) {
	const auto at = Abre(cb, PDS);
	T(cb).insert(T(cb).end(), {static_cast<uint64_t>(bp), reinterpret_cast<uintptr_t>(l), set, n});
	for (uint32_t i = 0; i < n; ++i) CodificaEscritura(w[i], T(cb));
	Cierra(cb, at);
}
VKAPI_ATTR void VKAPI_CALL CmdBindDescriptorSets(VkCommandBuffer cb, VkPipelineBindPoint bp, VkPipelineLayout l,
                                                  uint32_t first, uint32_t n, const VkDescriptorSet* s, uint32_t dc,
                                                  const uint32_t* dyn) {
	const auto at = Abre(cb, BDS);
	T(cb).insert(T(cb).end(), {static_cast<uint64_t>(bp), reinterpret_cast<uintptr_t>(l), first, n});
	for (uint32_t i = 0; i < n; ++i) T(cb).push_back(reinterpret_cast<uintptr_t>(s[i]));
	T(cb).push_back(dc);
	for (uint32_t i = 0; i < dc; ++i) T(cb).push_back(dyn[i]);
	Cierra(cb, at);
}
VKAPI_ATTR void VKAPI_CALL CmdBindIndexBuffer(VkCommandBuffer cb, VkBuffer b, VkDeviceSize o, VkIndexType ty) {
	Rec(cb, BIB, {reinterpret_cast<uintptr_t>(b), o, static_cast<uint64_t>(ty)});
}
VKAPI_ATTR void VKAPI_CALL CmdSetViewportWithCount(VkCommandBuffer cb, uint32_t n, const VkViewport* v) {
	const auto at = Abre(cb, VP);
	T(cb).push_back(n);
	for (uint32_t i = 0; i < n; ++i) T(cb).push_back(Fnv(&v[i], sizeof(VkViewport)));
	Cierra(cb, at);
}
VKAPI_ATTR void VKAPI_CALL CmdSetScissorWithCount(VkCommandBuffer cb, uint32_t n, const VkRect2D* v) {
	const auto at = Abre(cb, SC);
	T(cb).push_back(n);
	for (uint32_t i = 0; i < n; ++i) T(cb).push_back(Fnv(&v[i], sizeof(VkRect2D)));
	Cierra(cb, at);
}
VKAPI_ATTR void VKAPI_CALL CmdSetLineWidth(VkCommandBuffer cb, float w) { Rec(cb, LW, {F(w)}); }
VKAPI_ATTR void VKAPI_CALL CmdSetBlendConstants(VkCommandBuffer cb, const float c[4]) {
	Rec(cb, BC, {F(c[0]), F(c[1]), F(c[2]), F(c[3])});
}
VKAPI_ATTR void VKAPI_CALL CmdSetDepthTestEnable(VkCommandBuffer cb, VkBool32 b) { Rec(cb, DTE, {b}); }
VKAPI_ATTR void VKAPI_CALL CmdSetDepthWriteEnable(VkCommandBuffer cb, VkBool32 b) { Rec(cb, DWE, {b}); }
VKAPI_ATTR void VKAPI_CALL CmdSetDepthCompareOp(VkCommandBuffer cb, VkCompareOp o) { Rec(cb, DCO, {static_cast<uint64_t>(o)}); }
VKAPI_ATTR void VKAPI_CALL CmdSetDepthBiasEnable(VkCommandBuffer cb, VkBool32 b) { Rec(cb, DBE, {b}); }
VKAPI_ATTR void VKAPI_CALL CmdSetDepthBias(VkCommandBuffer cb, float a, float b, float c) { Rec(cb, DB, {F(a), F(b), F(c)}); }
VKAPI_ATTR void VKAPI_CALL CmdSetStencilCompareMask(VkCommandBuffer cb, VkStencilFaceFlags f, uint32_t v) { Rec(cb, SCM, {f, v}); }
VKAPI_ATTR void VKAPI_CALL CmdSetStencilWriteMask(VkCommandBuffer cb, VkStencilFaceFlags f, uint32_t v) { Rec(cb, SWM, {f, v}); }
VKAPI_ATTR void VKAPI_CALL CmdSetStencilReference(VkCommandBuffer cb, VkStencilFaceFlags f, uint32_t v) { Rec(cb, SR, {f, v}); }
VKAPI_ATTR void VKAPI_CALL CmdSetColorWriteEnable(VkCommandBuffer cb, uint32_t n, const VkBool32* v) {
	const auto at = Abre(cb, CWE);
	T(cb).push_back(n);
	for (uint32_t i = 0; i < n; ++i) T(cb).push_back(v[i]);
	Cierra(cb, at);
}
VKAPI_ATTR void VKAPI_CALL CmdSetFeedbackLoop(VkCommandBuffer cb, VkImageAspectFlags a) { Rec(cb, FL, {a}); }
VKAPI_ATTR void VKAPI_CALL CmdBindPipeline(VkCommandBuffer cb, VkPipelineBindPoint bp, VkPipeline p) {
	const uint64_t h = reinterpret_cast<uintptr_t>(p);
	uint64_t       o = 0;
	{
		std::lock_guard l(g_d.m);
		const auto      it = g_d.handle_obj.find(h);
		if (it != g_d.handle_obj.end()) o = it->second;
	}
	if (o == 0) g_d.bind_muerto.fetch_add(1, std::memory_order_relaxed); // (handle destruido: uso tras liberar)
	Rec(cb, BP, {static_cast<uint64_t>(bp), h, o});
}
VKAPI_ATTR void VKAPI_CALL CmdBeginRendering(VkCommandBuffer cb, const VkRenderingInfo* r) {
	const auto at = Abre(cb, BR);
	auto&      t  = T(cb);
	t.push_back(r->flags);
	t.push_back(Fnv(&r->renderArea, sizeof(r->renderArea)));
	t.push_back(r->layerCount);
	t.push_back(r->viewMask);
	t.push_back(r->colorAttachmentCount);
	for (uint32_t i = 0; i < r->colorAttachmentCount; ++i) Adj(&r->pColorAttachments[i], t);
	Adj(r->pDepthAttachment, t);
	Adj(r->pStencilAttachment, t);
	Cierra(cb, at);
}
VKAPI_ATTR void VKAPI_CALL CmdEndRendering(VkCommandBuffer cb) { Rec(cb, ER, {}); }
VKAPI_ATTR void VKAPI_CALL CmdDraw(VkCommandBuffer cb, uint32_t a, uint32_t b, uint32_t c, uint32_t d) { Rec(cb, DR, {a, b, c, d}); }
VKAPI_ATTR void VKAPI_CALL CmdDrawIndexed(VkCommandBuffer cb, uint32_t a, uint32_t b, uint32_t c, int32_t d, uint32_t e) {
	Rec(cb, DI, {a, b, c, static_cast<uint32_t>(d), e});
}
VKAPI_ATTR void VKAPI_CALL CmdPipelineBarrier2(VkCommandBuffer cb, const VkDependencyInfo* d) {
	const auto at = Abre(cb, BAR2);
	for (uint32_t i = 0; i < d->imageMemoryBarrierCount; ++i)
		T(cb).push_back(reinterpret_cast<uintptr_t>(d->pImageMemoryBarriers[i].image));
	Cierra(cb, at);
}
VKAPI_ATTR void VKAPI_CALL CmdExecuteCommands(VkCommandBuffer cb, uint32_t n, const VkCommandBuffer* s) {
	for (uint32_t k = 0; k < n; ++k) {
		const auto& st = T(s[k]);
		// Cada pipeline ligado en el secundario: su objeto vivo al ejecutar.
		for (size_t i = 0; i < st.size(); i += 2 + st[i + 1])
			if (st[i] == BP) {
				std::lock_guard l(g_d.m);
				if (st[i + 4] == 0 || !g_d.obj_vivo[st[i + 4]]) g_d.exec_muerto.fetch_add(1, std::memory_order_relaxed);
			}
		std::vector<uint64_t> norm;
		if (g_d.ultimo_exec != nullptr) Normaliza(st, *g_d.ultimo_exec, false); // (S: por objeto)
		Normaliza(st, norm, true); // (de punta a punta: por indice de pipeline)
		// (en el primario: el contenido ya normalizado, como un bloque)
		auto& t = T(cb);
		t.push_back(EXEC);
		t.push_back(norm.size());
		t.insert(t.end(), norm.begin(), norm.end());
	}
}
// device
VKAPI_ATTR VkResult VKAPI_CALL CreateCommandPool(VkDevice, const VkCommandPoolCreateInfo*, const VkAllocationCallbacks*,
                                                 VkCommandPool* out) {
	std::lock_guard l(g_d.m);
	*out = reinterpret_cast<VkCommandPool>(static_cast<uintptr_t>(++g_d.sig_pool));
	return VK_SUCCESS;
}
VKAPI_ATTR void VKAPI_CALL DestroyCommandPool(VkDevice, VkCommandPool, const VkAllocationCallbacks*) {}
VKAPI_ATTR VkResult VKAPI_CALL AllocateCommandBuffers(VkDevice, const VkCommandBufferAllocateInfo* a, VkCommandBuffer* out) {
	std::lock_guard l(g_d.m);
	for (uint32_t i = 0; i < a->commandBufferCount; ++i) {
		auto& c      = g_d.cmds.emplace_back();
		c.secundario = a->level == VK_COMMAND_BUFFER_LEVEL_SECONDARY;
		out[i]       = reinterpret_cast<VkCommandBuffer>(&c);
	}
	return VK_SUCCESS;
}
VKAPI_ATTR void VKAPI_CALL FreeCommandBuffers(VkDevice, VkCommandPool, uint32_t, const VkCommandBuffer*) {}
VKAPI_ATTR VkResult VKAPI_CALL BeginCommandBuffer(VkCommandBuffer cb, const VkCommandBufferBeginInfo*) {
	T(cb).clear();
	return VK_SUCCESS;
}
VKAPI_ATTR VkResult VKAPI_CALL EndCommandBuffer(VkCommandBuffer) { return VK_SUCCESS; }
VKAPI_ATTR VkResult VKAPI_CALL ResetCommandBuffer(VkCommandBuffer cb, VkCommandBufferResetFlags) {
	T(cb).clear();
	return VK_SUCCESS;
}
VKAPI_ATTR VkResult VKAPI_CALL CreateDescriptorPool(VkDevice, const VkDescriptorPoolCreateInfo* c, const VkAllocationCallbacks*,
                                                    VkDescriptorPool* out) {
	std::lock_guard l(g_d.m);
	const uint64_t  id = ++g_d.sig_pool;
	g_d.pool_cap[id]   = c->maxSets;
	*out               = reinterpret_cast<VkDescriptorPool>(static_cast<uintptr_t>(id));
	return VK_SUCCESS;
}
VKAPI_ATTR VkResult VKAPI_CALL AllocateDescriptorSets(VkDevice, const VkDescriptorSetAllocateInfo* a, VkDescriptorSet* out) {
	std::lock_guard l(g_d.m);
	const uint64_t  pool = reinterpret_cast<uintptr_t>(a->descriptorPool);
	auto&           v    = g_d.pool_sets[pool];
	if (v.size() >= g_d.pool_cap[pool]) return VK_ERROR_OUT_OF_POOL_MEMORY;
	const uint64_t id = (uint64_t {1} << 48) | g_d.sig_set++;
	v.push_back(id);
	g_d.sets[id].clear();
	*out = reinterpret_cast<VkDescriptorSet>(static_cast<uintptr_t>(id));
	return VK_SUCCESS;
}
VKAPI_ATTR VkResult VKAPI_CALL ResetDescriptorPool(VkDevice, VkDescriptorPool p, VkDescriptorPoolResetFlags) {
	std::lock_guard l(g_d.m);
	for (const auto id: g_d.pool_sets[reinterpret_cast<uintptr_t>(p)]) g_d.sets.erase(id);
	g_d.pool_sets[reinterpret_cast<uintptr_t>(p)].clear();
	return VK_SUCCESS;
}
VKAPI_ATTR void VKAPI_CALL UpdateDescriptorSets(VkDevice, uint32_t n, const VkWriteDescriptorSet* w, uint32_t, const VkCopyDescriptorSet*) {
	std::lock_guard l(g_d.m);
	for (uint32_t i = 0; i < n; ++i) CodificaEscritura(w[i], g_d.sets[reinterpret_cast<uintptr_t>(w[i].dstSet)]);
}
VKAPI_ATTR void VKAPI_CALL DestroyPipeline(VkDevice, VkPipeline p, const VkAllocationCallbacks*) {
	std::lock_guard l(g_d.m);
	const uint64_t  h  = reinterpret_cast<uintptr_t>(p);
	const auto      it = g_d.handle_obj.find(h);
	if (it == g_d.handle_obj.end()) std::abort(); // (doble destruccion)
	g_d.obj_vivo[it->second] = false;
	g_d.handle_obj.erase(it);
	g_d.libres.push_back(h);
}

void InstalaDoble() {
	auto& d                              = VULKAN_HPP_DEFAULT_DISPATCHER;
	d.vkCmdBindVertexBuffers             = CmdBindVertexBuffers;
	d.vkCmdPushConstants                 = CmdPushConstants;
	d.vkCmdPushDescriptorSetKHR          = CmdPushDescriptorSet;
	d.vkCmdPushDescriptorSet             = CmdPushDescriptorSet;
	d.vkCmdBindDescriptorSets            = CmdBindDescriptorSets;
	d.vkCmdBindIndexBuffer               = CmdBindIndexBuffer;
	d.vkCmdSetViewportWithCount          = CmdSetViewportWithCount;
	d.vkCmdSetViewportWithCountEXT       = CmdSetViewportWithCount;
	d.vkCmdSetScissorWithCount           = CmdSetScissorWithCount;
	d.vkCmdSetScissorWithCountEXT        = CmdSetScissorWithCount;
	d.vkCmdSetLineWidth                  = CmdSetLineWidth;
	d.vkCmdSetBlendConstants             = CmdSetBlendConstants;
	d.vkCmdSetDepthTestEnable            = CmdSetDepthTestEnable;
	d.vkCmdSetDepthTestEnableEXT         = CmdSetDepthTestEnable;
	d.vkCmdSetDepthWriteEnable           = CmdSetDepthWriteEnable;
	d.vkCmdSetDepthWriteEnableEXT        = CmdSetDepthWriteEnable;
	d.vkCmdSetDepthCompareOp             = CmdSetDepthCompareOp;
	d.vkCmdSetDepthCompareOpEXT          = CmdSetDepthCompareOp;
	d.vkCmdSetDepthBiasEnable            = CmdSetDepthBiasEnable;
	d.vkCmdSetDepthBiasEnableEXT         = CmdSetDepthBiasEnable;
	d.vkCmdSetDepthBias                  = CmdSetDepthBias;
	d.vkCmdSetStencilCompareMask         = CmdSetStencilCompareMask;
	d.vkCmdSetStencilWriteMask           = CmdSetStencilWriteMask;
	d.vkCmdSetStencilReference           = CmdSetStencilReference;
	d.vkCmdSetColorWriteEnableEXT        = CmdSetColorWriteEnable;
	d.vkCmdSetAttachmentFeedbackLoopEnableEXT = CmdSetFeedbackLoop;
	d.vkCmdBindPipeline                  = CmdBindPipeline;
	d.vkCmdBeginRendering                = CmdBeginRendering;
	d.vkCmdBeginRenderingKHR             = CmdBeginRendering;
	d.vkCmdEndRendering                  = CmdEndRendering;
	d.vkCmdEndRenderingKHR               = CmdEndRendering;
	d.vkCmdDraw                          = CmdDraw;
	d.vkCmdDrawIndexed                   = CmdDrawIndexed;
	d.vkCmdPipelineBarrier2              = CmdPipelineBarrier2;
	d.vkCmdPipelineBarrier2KHR           = CmdPipelineBarrier2;
	d.vkCmdExecuteCommands               = CmdExecuteCommands;
	d.vkCreateCommandPool                = CreateCommandPool;
	d.vkDestroyCommandPool               = DestroyCommandPool;
	d.vkAllocateCommandBuffers           = AllocateCommandBuffers;
	d.vkFreeCommandBuffers               = FreeCommandBuffers;
	d.vkBeginCommandBuffer               = BeginCommandBuffer;
	d.vkEndCommandBuffer                 = EndCommandBuffer;
	d.vkResetCommandBuffer               = ResetCommandBuffer;
	d.vkCreateDescriptorPool             = CreateDescriptorPool;
	d.vkAllocateDescriptorSets           = AllocateDescriptorSets;
	d.vkResetDescriptorPool              = ResetDescriptorPool;
	d.vkUpdateDescriptorSets             = UpdateDescriptorSets;
	d.vkDestroyPipeline                  = DestroyPipeline;
}

// ======================================================================================== el mundo
constexpr uint32_t NColor = 14, NProf = 6, NImg = NColor + NProf, NPipe = 20, NBufer = 32, NLayout = 5;
bool EsProf(uint32_t img) { return img > NColor; }

struct Opciones {
	bool sin_ebr = false, compara_handle = false, sin_promover = false, sin_globales = false;
	bool consulta_solo_layout = false; // (I1 con PROHIBIDO GRABAR) la consulta de barrera mira el layout y no el acceso
	bool rotacion = true;
	bool escribe_sin_atomico = false; // (control para TSan: el fallo B1 original, escritura del handle sin atomic_ref)
	// (5c) KYTY_MT_VERIFICA=1 y controles nuevos de la union (I-a, I-b, I-c) y del verificador.
	bool verifica = false, control_t_dato = false, control_ganchos = false;
	bool union_en_cerrojo = false, sin_prevalidar = false, seccion_cerrada = false;
	// (PROHIBIDO GRABAR) controles: un punto sin comprobacion (el Flush no llama a Necesita), una consulta que cambia
	// estado (la prevalidacion transita de verdad), una particion mal hecha (media materializada y luego todo a serie),
	// sin la regla de recursos repetidos.
	bool punto_sin_comprobar = false, consulta_cambia = false, particion_mala = false, sin_repetidos = false;
	// (pg5) B1: prevalidar pasando por MaterializaDraw (ObservaDraw dos veces, espera del asincrono al prevalidar);
	// B2: materializar sin las transiciones de texturas de CommitBindings (el estado de imagen acaba distinto).
	bool prevalida_por_materializa = false, materializa_sin_texturas = false;
	// (pg6) I-1: adjunto asegurado (roto) y el Peligro de T (BarreraEnSegmento) apagado; I-2: textura escrita asegurada.
	bool adjunto_asegurado = false, sin_peligro_t = false, escritura_asegurada = false;
};
// (5c) Un elemento de la DCB: una draw (`i`: indice en draws) o un elemento "en orden" (etiqueta, espera: `i` su numero).
struct ElemD {
	uint32_t i     = 0;
	bool     orden = false;
};

struct DescW {
	uint8_t                 clase = 0; // 0 bufer, 1 SRT al anillo, 2 textura, 3 sampler, 4 tabla BDA, 5 fallos, 6 LOD
	uint32_t                binding = 0, cuenta = 1;
	std::array<uint32_t, 2> ref {}, off {}, rango {};
};
struct DrawD {
	uint32_t                    nc = 0;
	std::array<uint32_t, 4>     col {};
	uint32_t                    prof = 0, lay_prof = 0;
	bool                        stencil = false, dclear = false, sclear = false;
	uint32_t                    dclear_val = 0, sclear_val = 0;
	uint32_t                    ancho = 64, alto = 64, capas = 1;
	std::vector<uint32_t>       tex;
	uint32_t                    nvb = 0;
	std::array<uint32_t, 4>     vb_buf {}, vb_off {}, vb_num {};
	bool                        indexada = false, ib32 = false;
	uint32_t                    ib_buf = 0, ib_off = 0;
	uint32_t                    pipe = 0;
	std::vector<DescW>          desc;
	std::vector<uint8_t>        srt;
	bool                        hay_push = false;
	std::array<uint32_t, 8>     push {};
	G::EstadoDinamico           din {};
	Prospero::PrimitiveType     prim = Prospero::PrimitiveType::kTriList;
	uint32_t                    cuenta = 3, instancias = 1, first_vertex = 0, first_instance = 0;
	int32_t                     vertex_offset = 0;
	// (PROHIBIDO GRABAR) lo que la materializacion de esta draw hace ademas de las transiciones de AcquireRenderTargets:
	// termina (pipeline asincrono saltado: m.Termina), subida forzada (bufer+1), Flush, EndRendering del planificador,
	// Transit forzado de una imagen (img), y una invalidacion de un bufer (bufer+1: MarkGpuWritten/proteccion; sin
	// comandos, pero la siguiente draw que lo lea lo sube).
	bool     termina = false, ev_flush = false, ev_endrend = false;
	uint32_t ev_subida = 0, ev_transit = 0, invalida = 0;
	uint32_t escribe = 0;       // (pg6, I-2) bit k: la textura k es Storage/shader_write (General, lectura y escritura)
	bool     asincrono = false; // (pg5, B1) su pipeline se compila aparte: MaterializaDraw ESPERA (efecto que no puede
	                            // pasar en la prevalidacion)
};
// (pg5, B1) Efectos de MaterializaDraw que no son comandos ni estado de imagen/bufer: ObservaDraw / ganchos de FrameGen,
// CaptureFrameDraw / CaptureXprTargets, RnEscenaIniciar (por draw, exactamente UNA vez) y la espera del pipeline asincrono.
struct EfectosM {
	std::vector<uint32_t> observa;
	uint64_t              esperas = 0;
};
thread_local EfectosM* t_ef = nullptr; // (solo la serie de verdad: A y el primario de B; R y el verificador no)

struct Mundo {
	std::array<bool, NImg + 1>                             general {};
	bool                                                   feedback_ext = false;
	std::vector<std::unique_ptr<PipelineCache::Pipeline>>  pipes;
	std::vector<std::unique_ptr<std::array<uint8_t, 4096>>> bufs; // (almacenamiento de Buffer sin construir)
	std::vector<Buffer*>                                   buf;
	// rotacion (el "hilo de render": un escritor; mismo cerrojo que la union)
	std::mutex                                             render;
	std::array<vk::Pipeline, NPipe>                        opt {};    // build optimizado terminado (sin promover)
	std::atomic<uint32_t>                                  builds {0}, promovidos {0};
	std::vector<std::pair<vk::Pipeline, uint64_t>>         reemplazados; // (RamDiet) con el paso de la rotacion
	std::unique_ptr<PipelineMt::Retirados<vk::Pipeline>>   retirados;
	std::atomic<uint64_t>                                  bda_gen {1}, bda_ptr {IdBda0};
	uint64_t                                               paso = 0;
};

vk::ImageLayout LayoutColor(const Mundo& w, uint32_t img) {
	return w.general[img] ? vk::ImageLayout::eGeneral : vk::ImageLayout::eColorAttachmentOptimal;
}
vk::ImageLayout LayoutMuestreo(const Mundo& w, uint32_t img) {
	if (!EsProf(img) && w.general[img]) return vk::ImageLayout::eGeneral;
	return EsProf(img) ? vk::ImageLayout::eDepthStencilReadOnlyOptimal : vk::ImageLayout::eShaderReadOnlyOptimal;
}
constexpr vk::ImageLayout LaysProf[] = {
    vk::ImageLayout::eDepthStencilAttachmentOptimal, vk::ImageLayout::eDepthStencilAttachmentOptimal,
    vk::ImageLayout::eDepthStencilReadOnlyOptimal, vk::ImageLayout::eDepthReadOnlyStencilAttachmentOptimal,
    vk::ImageLayout::eGeneral, vk::ImageLayout::eAttachmentFeedbackLoopOptimalEXT};
constexpr vk::AccessFlags2 AccColor = vk::AccessFlagBits2::eColorAttachmentRead | vk::AccessFlagBits2::eColorAttachmentWrite;
constexpr vk::AccessFlags2 AccProf =
    vk::AccessFlagBits2::eDepthStencilAttachmentRead | vk::AccessFlagBits2::eDepthStencilAttachmentWrite;

// [M1] BindPipelineHandle (pipelineCache.cpp): rehacer el desalojado (el resto: notas de escena, sin efecto aqui).
// [M2] PromoteOptimized. [M3] desalojo / RamDiet. Hilo de render (con w.render tomado).
Mundo* g_w = nullptr;
bool   g_sin_atomico = false;
void   Escribe(const PipelineCache::Pipeline& p, vk::Pipeline h) {
    if (!g_sin_atomico) return EscribePipelineMt(p, h);
    const_cast<PipelineCache::Pipeline&>(p).pipeline = h; // (control: como antes de la revision B1)
    p.mt_generacion += 2;
}
void Promueve(Mundo& w) {
	const uint32_t fin = w.builds.load(std::memory_order_acquire);
	if (fin == w.promovidos.load(std::memory_order_relaxed)) return;
	for (uint32_t i = 0; i < NPipe; ++i)
		if (w.opt[i]) {
			auto& p = *w.pipes[i];
			if (p.pipeline) w.reemplazados.emplace_back(p.pipeline, w.paso);
			Escribe(p, w.opt[i]);
			w.opt[i] = nullptr;
		}
	w.promovidos.store(fin, std::memory_order_release);
}
void Destruye(vk::Pipeline p) { DestroyPipeline(nullptr, static_cast<VkPipeline>(p), nullptr); }

} // namespace

// ======================================================================================== stubs (enlace)
namespace Common {
void DbgExit(int) { std::abort(); }
int  DbgExitHandler(const char* f, int l, std::string_view m) {
    std::printf("EXIT %s:%d %.*s\n", f, l, static_cast<int>(m.size()), m.data());
    std::abort();
}
int DbgExitIfHandler(const char* c, const char* f, int l) {
	std::printf("EXIT_IF %s:%d %s\n", f, l, c);
	std::abort();
}
int DbgNotImplementedHandler(const char* c, const char* f, int l) {
	std::printf("NOT_IMPLEMENTED %s:%d %s\n", f, l, c);
	std::abort();
}
} // namespace Common
namespace Libs::Graphics {
// (5c, verificador) Los ganchos de la serie R en un buffer descartado: inicio de pase (FrameGen::OnBeginRendering) y uso de
// pipeline (BindPipelineHandle), en orden; los del secundario salen de sus efectos (mismo codigo).
thread_local std::vector<uint64_t>* t_ganchos_r = nullptr;
uint64_t                            g_informes  = 0; // ([mt-verifica] impresas en la serie de casos actual)
void CodificaPase(const RenderState& s, std::vector<uint64_t>& out) {
	out.push_back(1);
	out.push_back((uint64_t {s.width} << 32) | s.height);
	out.push_back((uint64_t {s.num_layers} << 32) | s.num_color_attachments);
	const auto adj = [&](const RenderAttachment& a) {
		out.push_back(reinterpret_cast<uint64_t>(static_cast<VkImageView>(a.image_view)));
		out.push_back(static_cast<uint64_t>(a.image_layout));
		out.push_back((uint64_t {a.clear_value[0]} << 32) | a.clear_value[1]);
		out.push_back(uint64_t {a.has_depth} | uint64_t {a.depth_clear} << 1 | uint64_t {a.has_stencil} << 2 |
		              uint64_t {a.stencil_clear} << 3 | uint64_t {a.is_clear} << 4);
	};
	for (uint32_t i = 0; i < s.num_color_attachments; ++i) adj(s.color_attachments[i]);
	adj(s.depth_stencil_attachment);
}
namespace FrameGen {
void OnBeginRendering(CommandBuffer&, const RenderState& s) {
	if (t_ganchos_r != nullptr) CodificaPase(s, *t_ganchos_r);
}
} // namespace FrameGen
void ShaderAccessBarrier(vk::CommandBuffer, vk::PipelineStageFlags) { std::abort(); }
void SombrasXprMedirAlCerrar(CommandBuffer&) { std::abort(); }
vk::ImageAspectFlags Image::FullAspectMask(vk::Format) noexcept { std::abort(); }
void Image::Transit(vk::ImageLayout, vk::AccessFlags2, std::optional<ImageSubresourceRange>, vk::CommandBuffer) { std::abort(); }
void Buffer::Flush(uint64_t, uint64_t) { std::abort(); }
vk::Pipeline BindPipelineHandle(const PipelineCache::Pipeline& pipeline) { // [M1]
	if (pipeline.pipeline != nullptr || pipeline.remake == nullptr) return pipeline.pipeline;
	PipelineCache::Pipeline made;
	(*pipeline.remake)(made);
	EscribePipelineMt(pipeline, made.pipeline);
	return pipeline.pipeline;
}
namespace {
thread_local const DrawD*         t_draw = nullptr;
thread_local vk::DescriptorBufferInfo t_srt {};
} // namespace
// [M4] AppendNativeWrites: las escrituras de la draw (mismo orden y disposicion que la serie de la prueba).
void EscriturasDe(const DrawD& d, const vk::DescriptorBufferInfo& srt, uint64_t bda, std::vector<vk::DescriptorBufferInfo>& bufs,
                  std::vector<vk::DescriptorImageInfo>& imgs, std::vector<vk::WriteDescriptorSet>& esc, const Mundo& w) {
	bufs.clear(), imgs.clear(), esc.clear();
	bufs.reserve(64), imgs.reserve(64);
	for (const auto& e: d.desc) {
		vk::WriteDescriptorSet x {};
		x.dstBinding      = e.binding;
		x.descriptorCount = e.cuenta;
		const auto b0 = bufs.size(), i0 = imgs.size();
		for (uint32_t k = 0; k < e.cuenta; ++k) {
			switch (e.clase) {
				case 0: bufs.push_back({Hd<vk::Buffer>(IdBufer0 + e.ref[k]), e.off[k], e.rango[k]}); break;
				case 1: bufs.push_back(srt); break;
				case 4: bufs.push_back({Hd<vk::Buffer>(bda), 0, 4096}); break;
				case 5: bufs.push_back({Hd<vk::Buffer>(IdFallo), 0, 256}); break;
				case 6: bufs.push_back({Hd<vk::Buffer>(IdLod), 0, 4096}); break;
				case 2: {
					const uint32_t img = d.tex[e.ref[k]];
					imgs.push_back({nullptr, Hd<vk::ImageView>(IdVista0 + img), LayoutMuestreo(w, img)});
					break;
				}
				default: imgs.push_back({Hd<vk::Sampler>(IdSampler0 + e.ref[k]), nullptr, vk::ImageLayout::eUndefined});
			}
		}
		x.descriptorType = e.clase == 2 ? vk::DescriptorType::eSampledImage
		                   : e.clase == 3 ? vk::DescriptorType::eSampler
		                                  : vk::DescriptorType::eStorageBuffer;
		if (bufs.size() != b0) x.pBufferInfo = bufs.data() + b0;
		if (imgs.size() != i0) x.pImageInfo = imgs.data() + i0;
		esc.push_back(x);
	}
}
DescriptorSetBuilderMt::DescriptorSetBuilderMt(RenderContext& c): m_context(c) {}
DescriptorSetBuilderMt::~DescriptorSetBuilderMt() = default;
bool DescriptorSetBuilderMt::BuildWrites(vk::PipelineBindPoint, std::span<const PreparedBindings* const> prepared,
                                         Output& out) { // [M4]
	out             = Output {};
	out.globales[0] = g_w->bda_gen.load(std::memory_order_acquire); // (generacion ANTES, como descriptors.cpp)
	const DrawD& d  = *reinterpret_cast<const DrawD*>(prepared[0]);
	EscriturasDe(d, t_srt, g_w->bda_ptr.load(std::memory_order_acquire), m_buffers, m_images, m_writes, *g_w);
	out.writes        = m_writes;
	out.has_push_data = d.hay_push;
	out.push_stages   = vk::ShaderStageFlagBits::eVertex | vk::ShaderStageFlagBits::eFragment;
	std::copy(d.push.begin(), d.push.end(), out.push_data.dwords.begin());
	out.globales[1] = g_w->bda_ptr.load(std::memory_order_acquire);
	out.globales[2] = IdFallo;
	out.globales[3] = IdLod;
	return true;
}
namespace Mt::GrabacionKyty {
bool ResuelveDinamicoMt(const HW::Context&, const GraphicContext&, const ShaderVertexInputInfo&, const RenderColorInfo*,
                        uint32_t, const RenderDepthInfo&, bool, Grabacion::EstadoDinamico& out) { // [M5]
	out = t_draw->din;
	return true;
}
bool PublicacionDinamicaActiva() noexcept { return false; }
} // namespace Mt::GrabacionKyty
} // namespace Libs::Graphics

namespace {

// ======================================================================================== generador
struct Generador {
	std::mt19937_64 r;
	Mundo&          w;
	DrawD           pase;
	bool            hay = false;
	bool            repetidos = false; // (control M1: mas invalidaciones, para que la regla de repetidos se note siempre)
	bool            escrituras = false; // (control I-2: mas texturas escritas)
	Generador(uint64_t s, Mundo& m, bool rep = false, bool esc = false): r(s), w(m), repetidos(rep), escrituras(esc) {}
	uint32_t U(uint32_t n) { return static_cast<uint32_t>(r() % n); }
	bool     P(uint32_t pct) { return U(100) < pct; }
	void NuevoPase() {
		pase    = DrawD {};
		pase.nc = U(4);
		std::array<bool, NImg + 1> usado {};
		for (uint32_t i = 0; i < pase.nc; ++i) {
			uint32_t img = 1 + U(NColor);
			while (usado[img]) img = 1 + U(NColor);
			usado[img] = true, pase.col[i] = img;
		}
		pase.prof = (pase.nc == 0 || P(60)) ? NColor + 1 + U(NProf) : 0;
		if (pase.prof != 0) {
			pase.lay_prof   = U(w.feedback_ext ? 6 : 5);
			pase.stencil    = P(50);
			pase.dclear     = P(25);
			pase.sclear     = pase.stencil && P(10);
			pase.dclear_val = U(4), pase.sclear_val = U(256);
		}
		pase.ancho = 64 + U(4) * 64, pase.alto = 64 + U(4) * 64, pase.capas = 1 + U(2);
		hay        = true;
	}
	DrawD Draw() {
		if (!hay || P(10)) NuevoPase();
		else if (P(35)) pase.dclear = pase.sclear = false;
		DrawD d = pase;
		for (uint32_t i = 0, nt = U(4); i < nt; ++i) {
			uint32_t img = 1 + U(NImg);
			if (P(4) && d.nc > 0) img = d.col[U(d.nc)];
			if (P(3) && d.prof != 0) img = d.prof;
			if (std::find(d.tex.begin(), d.tex.end(), img) != d.tex.end()) continue;
			if (img == d.prof && LaysProf[d.lay_prof] != vk::ImageLayout::eDepthStencilReadOnlyOptimal &&
			    LaysProf[d.lay_prof] != vk::ImageLayout::eGeneral && LaysProf[d.lay_prof] != vk::ImageLayout::eAttachmentFeedbackLoopOptimalEXT)
				continue;
			d.tex.push_back(img);
		}
		d.nvb = U(4);
		for (uint32_t i = 0; i < d.nvb; ++i) d.vb_buf[i] = U(NBufer), d.vb_off[i] = U(16) * 256, d.vb_num[i] = 1 + U(100);
		d.indexada = P(60);
		if (d.indexada) d.ib_buf = U(NBufer), d.ib_off = U(16) * 64, d.ib32 = P(50);
		d.pipe = U(NPipe);
		uint32_t b = 0;
		for (uint32_t i = 0, n = U(3); i < n; ++i) {
			DescW e;
			e.clase = 0, e.binding = b++, e.cuenta = 1 + U(2);
			for (uint32_t k = 0; k < e.cuenta; ++k) e.ref[k] = 1 + U(NBufer), e.off[k] = U(64) * 256, e.rango[k] = 16 + U(64) * 16;
			d.desc.push_back(e);
		}
		if (P(50)) {
			d.srt.resize(16 * (1 + U(32)));
			for (auto& x: d.srt) x = static_cast<uint8_t>(r());
			DescW e;
			e.clase = 1, e.binding = b++;
			d.desc.push_back(e);
		}
		for (uint32_t i = 0; i < d.tex.size();) {
			DescW e;
			e.clase = 2, e.binding = b++, e.cuenta = (i + 1 < d.tex.size() && P(50)) ? 2 : 1;
			for (uint32_t k = 0; k < e.cuenta; ++k) e.ref[k] = i + k;
			i += e.cuenta;
			d.desc.push_back(e);
		}
		if (P(50)) {
			DescW e;
			e.clase = 3, e.binding = b++, e.ref[0] = 1 + U(8);
			d.desc.push_back(e);
		}
		if (P(25)) d.desc.push_back({static_cast<uint8_t>(4 + U(3)), b++});
		d.hay_push = P(50);
		for (auto& x: d.push) x = static_cast<uint32_t>(r());
		auto& s          = d.din;
		s.viewport_count = P(80) ? 1 : 16;
		for (uint32_t i = 0; i < s.viewport_count; ++i) {
			s.viewports[i] = vk::Viewport {0, 0, static_cast<float>(1 + U(4) * 64), static_cast<float>(1 + U(4) * 64), 0, 1};
			s.scissors[i]  = vk::Rect2D {{0, 0}, {U(512), U(512)}};
		}
		s.blend_constants   = {static_cast<float>(U(3)), 0.5f, 0, 1};
		s.depth_test        = P(60), s.depth_write = P(40), s.depth_compare = static_cast<vk::CompareOp>(U(8));
		s.depth_bias_enable = P(20);
		if (s.depth_bias_enable) s.bias_constant = static_cast<float>(U(100)), s.bias_slope = 1.5f;
		s.stencil = P(25);
		if (s.stencil) s.stencil_front = {U(256), U(256), U(256)}, s.stencil_back = {U(256), U(256), U(256)};
		s.color_count = d.nc;
		for (uint32_t i = 0; i < d.nc; ++i) s.color_write[i] = P(90);
		const uint32_t pk = U(100);
		if (pk < 4 && !d.indexada) d.prim = Prospero::PrimitiveType::kRectListLegacy, d.cuenta = 3, d.nvb = 0;
		else if (pk < 8) d.prim = Prospero::PrimitiveType::kQuadListLegacy, d.cuenta = 4 * (1 + U(4));
		else d.cuenta = 1 + U(3000);
		d.instancias = 1 + U(3), d.vertex_offset = static_cast<int32_t>(U(1000)) - 100, d.first_vertex = U(100),
		d.first_instance = U(4);
		d.termina    = U(150) == 0;
		d.ev_flush   = U(60) == 0;
		d.ev_endrend = U(120) == 0;
		if (U(120) == 0) d.ev_subida = 1 + U(NBufer);
		if (U(120) == 0) d.ev_transit = 1 + U(NImg);
		if (repetidos || U(6) == 0) d.invalida = 1 + U(repetidos ? NBufer / 4 : NBufer); // (M1: siempre, sobre pocos buferes)
		d.asincrono = U(40) == 0;
		for (uint32_t k = 0; k < d.tex.size(); ++k) { // (pg6, I-2) texturas que el shader escribe (color en General)
			const uint32_t t = d.tex[k];
			const bool target = std::find(d.col.begin(), d.col.begin() + d.nc, t) != d.col.begin() + d.nc || t == d.prof;
			if (!EsProf(t) && w.general[t] && !target && U(escrituras ? 2 : 6) == 0) d.escribe |= 1u << k;
		}
		return d;
	}
};

ShaderRecompiler::IR::PushData PushDe(const DrawD& d) {
	DescriptorSetBuilderMt::Output o {};
	std::copy(d.push.begin(), d.push.end(), o.push_data.dwords.begin());
	return o.push_data;
}

// ======================================================================================== serie (referencia) [M6] [M7]
struct Img {
	vk::ImageLayout  layout = vk::ImageLayout::eUndefined;
	vk::AccessFlags2 access {};
	uint64_t         vista = 0;
	// (pg5, B2) Efectos de Image::Transit que NO graban y se hacen en cada llamada (modo apagado), haya barrera o no:
	// LaneSync::Note, M7 PushSharedState, transit_writes (aqui: cuenta de llamadas y huella de lo pedido); P7 (primer uso
	// de una imagen sin definir que lee).
	uint64_t llamadas = 0, huella = 0, p7 = 0;
	// (pg6) `pendiente`: una draw escribio la imagen por el shader (Storage / shader_write); la siguiente que la lea tras
	// escribirla espera esa escritura (KYTY_DRAW_READ_AFTER_WRITE de GetBarriers): barrera aunque layout y acceso coincidan.
	// `is_target`: image.binding.is_target (lo deja AcquireRenderTargets de la ultima draw que la materializo).
	bool pendiente = false, is_target = false;
	[[nodiscard]] bool Pide(vk::ImageLayout l, vk::AccessFlags2 a, bool raw) const {
		return layout != l || access != a || (raw && pendiente);
	}
	void Transit(vk::ImageLayout l, vk::AccessFlags2 a, const CommandBuffer& cb, bool raw = false) { // [M7] image.cpp
		++llamadas;
		huella = Mezcla(huella, (static_cast<uint64_t>(l) << 40) ^ static_cast<uint64_t>(static_cast<VkAccessFlags2>(a)));
		if (layout == vk::ImageLayout::eUndefined && (a & vk::AccessFlagBits2::eShaderRead)) ++p7;
		const bool pide = Pide(l, a, raw);
		if (a & vk::AccessFlagBits2::eShaderWrite) pendiente = true;
		if (!pide) return;
		cb.EndRendering();
		vk::ImageMemoryBarrier2 b {};
		b.image = Hd<vk::Image>(vista);
		vk::DependencyInfo dep {};
		dep.imageMemoryBarrierCount = 1, dep.pImageMemoryBarriers = &b;
		cb.Handle().pipelineBarrier2(dep);
		layout = l, access = a;
	}
};
struct Heap { // DescriptorHeap + anillo de subida del hilo de render
	std::vector<uint8_t>* anillo = nullptr;
	uint64_t              cabeza = 0;
	uint64_t              pool   = 0;
	uint64_t              handle = IdAnilloRender;
};
RenderState EstadoPase(const Mundo&, const DrawD& d) { // [M6] AcquireRenderTargets
	RenderState st;
	st.width = st.height = st.num_layers = UINT32_MAX;
	st.num_color_attachments             = d.nc;
	for (uint32_t i = 0; i < d.nc; ++i) {
		auto& a        = st.color_attachments[i];
		a.image_view   = Hd<vk::ImageView>(IdVista0 + d.col[i]);
		a.image_layout = LayoutColor(*g_w, d.col[i]);
		st.width = std::min(st.width, d.ancho), st.height = std::min(st.height, d.alto), st.num_layers = std::min(st.num_layers, d.capas);
	}
	if (d.prof != 0) {
		auto& a          = st.depth_stencil_attachment;
		a.image_view     = Hd<vk::ImageView>(IdVista0 + d.prof);
		a.image_layout   = LaysProf[d.lay_prof];
		a.clear_value[0] = std::bit_cast<uint32_t>(static_cast<float>(d.dclear_val));
		a.clear_value[1] = d.sclear_val;
		a.has_depth = true, a.depth_clear = d.dclear, a.has_stencil = d.stencil, a.stencil_clear = d.sclear;
		st.width = std::min(st.width, d.ancho), st.height = std::min(st.height, d.alto), st.num_layers = std::min(st.num_layers, d.capas);
	}
	return st;
}
// (PROHIBIDO GRABAR) El estado que materializar cambia: imagenes (layout, acceso) y buferes sucios (pendientes de subir).
struct EstadoM {
	std::vector<Img>     imgs;
	std::vector<uint8_t> sucio;
	EstadoM(): imgs(NImg + 1), sucio(NBufer, 0) {
		for (uint32_t i = 0; i <= NImg; ++i) imgs[i].vista = IdVista0 + i;
	}
	[[nodiscard]] bool operator==(const EstadoM& o) const {
		for (size_t i = 0; i < imgs.size(); ++i)
			if (imgs[i].layout != o.imgs[i].layout || imgs[i].access != o.imgs[i].access || imgs[i].llamadas != o.imgs[i].llamadas ||
			    imgs[i].huella != o.imgs[i].huella || imgs[i].p7 != o.imgs[i].p7 || imgs[i].pendiente != o.imgs[i].pendiente ||
			    imgs[i].is_target != o.imgs[i].is_target)
				return false;
		return sucio == o.sucio;
	}
};
VkCommandBuffer Vk(const CommandBuffer& cb) { return static_cast<VkCommandBuffer>(cb.Handle()); }
constexpr vk::AccessFlags2 AccForzado = vk::AccessFlagBits2::eTransferWrite;
// Las transiciones de la serie para la draw, en su orden: adjuntos (AcquireRenderTargets) y texturas (CommitBindings) con
// layout y acceso. Las de texturas dependen del estado tras las de adjuntos (`imgs` ya transitado; en la prevalidacion
// todas las de adjuntos son nulas, asi que el estado actual vale).
template <class F>
void TransitsAdjuntos(const Mundo& w, const DrawD& d, F&& f) {
	for (uint32_t i = 0; i < d.nc; ++i) f(d.col[i], LayoutColor(w, d.col[i]), AccColor, false);
	if (d.prof != 0) f(d.prof, LaysProf[d.lay_prof], AccProf, false);
}
template <class F>
void TransitsTexturas(const Mundo& w, const DrawD& d, const std::vector<Img>& imgs, F&& f) {
	for (uint32_t k = 0; k < d.tex.size(); ++k) {
		const uint32_t t         = d.tex[k];
		const bool     is_target = std::find(d.col.begin(), d.col.begin() + d.nc, t) != d.col.begin() + d.nc || t == d.prof;
		if (is_target) f(t, imgs[t].layout, (EsProf(t) ? AccProf : AccColor) | vk::AccessFlagBits2::eShaderRead, false);
		else if ((d.escribe >> k) & 1u) // (force_general + shader_write: SetDrawReadAfterWrite)
			f(t, vk::ImageLayout::eGeneral, vk::AccessFlagBits2::eShaderRead | vk::AccessFlagBits2::eShaderWrite, true);
		else if (w.general[t] && !EsProf(t)) f(t, vk::ImageLayout::eGeneral, vk::AccessFlags2(vk::AccessFlagBits2::eShaderRead), false);
		else
			f(t, EsProf(t) ? vk::ImageLayout::eDepthStencilReadOnlyOptimal : vk::ImageLayout::eShaderReadOnlyOptimal,
			  vk::AccessFlags2(vk::AccessFlagBits2::eShaderRead), false);
	}
}
template <class F>
void BuferesLeidos(const DrawD& d, F&& f) {
	for (uint32_t i = 0; i < d.nvb; ++i) f(d.vb_buf[i]);
	if (d.indexada) f(d.ib_buf);
}
// MaterializaDraw [M6]: lo que la serie hace antes de grabar (eventos forzados del planificador/caches, subidas de buferes
// sucios, invalidaciones, AcquireRenderTargets). true = termina (no se graba).
bool MaterializaD(Mundo& w, const DrawD& d, CommandBuffer& cb, EstadoM& e, uint32_t idx = UINT32_MAX) {
	if (t_ef != nullptr && idx != UINT32_MAX) { // ObservaDraw/captura/RnEscena (una vez) y espera del asincrono
		++t_ef->observa[idx];
		if (d.asincrono) ++t_ef->esperas;
	}
	if (d.termina) return true;
	if (d.ev_flush) Rec(Vk(cb), FLU, {1});
	if (d.ev_subida != 0) Rec(Vk(cb), SUB, {d.ev_subida - 1});
	if (d.ev_endrend) {
		cb.EndRendering();
		Rec(Vk(cb), EFZ, {});
	}
	if (d.ev_transit != 0) e.imgs[d.ev_transit].Transit(vk::ImageLayout::eTransferDstOptimal, AccForzado, cb);
	BuferesLeidos(d, [&](uint32_t b) {
		if (e.sucio[b] != 0) Rec(Vk(cb), SUB, {b}), e.sucio[b] = 0;
	});
	if (d.invalida != 0) e.sucio[d.invalida - 1] = 1;
	for (auto& im: e.imgs) im.is_target = false; // (AcquireRenderTargets: los adjuntos de ESTA draw)
	TransitsAdjuntos(w, d, [&](uint32_t i, vk::ImageLayout l, vk::AccessFlags2 a, bool) {
		e.imgs[i].is_target = true;
		e.imgs[i].Transit(l, a, cb);
	});
	return false;
}
void GrabaD(Mundo& w, const DrawD& d, CommandBuffer& cb, std::vector<Img>& imgs, Heap& heap, bool texturas = true);
void SerialDraw(Mundo& w, const DrawD& d, CommandBuffer& cb, EstadoM& e, Heap& heap, uint32_t idx = UINT32_MAX) {
	if (MaterializaD(w, d, cb, e, idx)) return;
	GrabaD(w, d, cb, e.imgs, heap);
}
// GrabaDraw [M6]: el resto (las transiciones de texturas de CommitBindings van aqui, como en renderDraw.cpp; con
// `texturas = false` ya las hizo la materializacion MT: RenderExecutor::TransitaTexturasCommit).
void GrabaD(Mundo& w, const DrawD& d, CommandBuffer& cb, std::vector<Img>& imgs, Heap& heap, bool texturas) {
	const auto st = EstadoPase(w, d);
	// PrepareBindingsInto: SRT al anillo del hilo de render (NativeUpload)
	vk::DescriptorBufferInfo srt {};
	if (!d.srt.empty()) {
		uint64_t off = (heap.cabeza + 255) & ~uint64_t {255};
		if (off + d.srt.size() > heap.anillo->size()) off = 0;
		std::memcpy(heap.anillo->data() + off, d.srt.data(), d.srt.size());
		heap.cabeza = off + d.srt.size();
		srt         = vk::DescriptorBufferInfo(Hd<vk::Buffer>(heap.handle), off, d.srt.size());
	}
	const auto vk_buffer = cb.Handle();
	// CommitVertexBuffers
	if (d.nvb != 0) {
		std::array<vk::Buffer, 4>     b {};
		std::array<vk::DeviceSize, 4> o {};
		for (uint32_t i = 0; i < d.nvb; ++i) b[i] = Hd<vk::Buffer>(IdBufer0 + d.vb_buf[i]), o[i] = d.vb_off[i];
		vk_buffer.bindVertexBuffers(0, d.nvb, b.data(), o.data());
	}
	// CommitBindings: transiciones de las texturas, push, descriptores
	if (texturas)
		TransitsTexturas(w, d, imgs, [&](uint32_t t, vk::ImageLayout l, vk::AccessFlags2 a, bool raw) { imgs[t].Transit(l, a, cb, raw); });
	std::vector<vk::DescriptorBufferInfo> bufs;
	std::vector<vk::DescriptorImageInfo>  ims;
	std::vector<vk::WriteDescriptorSet>   esc;
	EscriturasDe(d, srt, w.bda_ptr.load(), bufs, ims, esc, w);
	const auto& p      = *w.pipes[d.pipe];
	const auto  layout = p.pipeline_layout;
	if (d.hay_push)
		vk_buffer.pushConstants(layout, vk::ShaderStageFlagBits::eVertex | vk::ShaderStageFlagBits::eFragment, 0,
		                        sizeof(ShaderRecompiler::IR::PushData), PushDe(d).dwords.data());
	if (!esc.empty()) {
		if (p.uses_push_descriptors) {
			vk_buffer.pushDescriptorSetKHR(vk::PipelineBindPoint::eGraphics, layout, 0, static_cast<uint32_t>(esc.size()), esc.data());
		} else {
			VkDescriptorSet            set;
			VkDescriptorSetAllocateInfo a {};
			a.descriptorPool = reinterpret_cast<VkDescriptorPool>(static_cast<uintptr_t>(heap.pool));
			if (AllocateDescriptorSets(nullptr, &a, &set) != VK_SUCCESS) std::abort();
			for (auto& x: esc) x.dstSet = set;
			UpdateDescriptorSets(nullptr, static_cast<uint32_t>(esc.size()), reinterpret_cast<const VkWriteDescriptorSet*>(esc.data()),
			                     0, nullptr);
			const vk::DescriptorSet s(set);
			vk_buffer.bindDescriptorSets(vk::PipelineBindPoint::eGraphics, layout, 0, 1, &s, 0, nullptr);
		}
	}
	// CommitIndexBuffer
	if (d.indexada)
		vk_buffer.bindIndexBuffer(Hd<vk::Buffer>(IdBufer0 + d.ib_buf), d.ib_off, d.ib32 ? vk::IndexType::eUint32 : vk::IndexType::eUint16);
	// CommitGraphicsState: EmitGraphicsDynamicParams (todo), feedback loop, pipeline (FindGraphics: promocion; Bind)
	const auto& s = d.din;
	vk_buffer.setViewportWithCount(s.viewport_count, s.viewports.data());
	vk_buffer.setScissorWithCount(s.viewport_count, s.scissors.data());
	vk_buffer.setLineWidth(s.line_width);
	vk_buffer.setBlendConstants(s.blend_constants.data());
	vk_buffer.setDepthTestEnable(s.depth_test);
	vk_buffer.setDepthWriteEnable(s.depth_write);
	vk_buffer.setDepthCompareOp(s.depth_compare);
	vk_buffer.setDepthBiasEnable(s.depth_bias_enable);
	if (s.depth_bias_enable) vk_buffer.setDepthBias(s.bias_constant, s.bias_clamp, s.bias_slope);
	if (s.stencil) {
		vk_buffer.setStencilCompareMask(vk::StencilFaceFlagBits::eFront, s.stencil_front.compareMask);
		vk_buffer.setStencilWriteMask(vk::StencilFaceFlagBits::eFront, s.stencil_front.writeMask);
		vk_buffer.setStencilReference(vk::StencilFaceFlagBits::eFront, s.stencil_front.reference);
		vk_buffer.setStencilCompareMask(vk::StencilFaceFlagBits::eBack, s.stencil_back.compareMask);
		vk_buffer.setStencilWriteMask(vk::StencilFaceFlagBits::eBack, s.stencil_back.writeMask);
		vk_buffer.setStencilReference(vk::StencilFaceFlagBits::eBack, s.stencil_back.reference);
	}
	if (s.color_count != 0) vk_buffer.setColorWriteEnableEXT(s.color_count, s.color_write.data());
	if (w.feedback_ext)
		vk_buffer.setAttachmentFeedbackLoopEnableEXT(d.prof != 0 && LaysProf[d.lay_prof] == vk::ImageLayout::eAttachmentFeedbackLoopOptimalEXT
		                                                 ? vk::ImageAspectFlags {vk::ImageAspectFlagBits::eDepth}
		                                                 : vk::ImageAspectFlags {});
	Promueve(w); // [M8] la busqueda con cerrojo de la serie promueve antes
	if (t_ganchos_r != nullptr) t_ganchos_r->push_back(2), t_ganchos_r->push_back(d.pipe); // (verificador)
	vk_buffer.bindPipeline(vk::PipelineBindPoint::eGraphics, BindPipelineHandle(p));
	cb.BeginRendering(st); // (REAL: context.cpp)
	// EmitDrawPrimitives
	switch (d.prim) {
		case Prospero::PrimitiveType::kRectListLegacy: vk_buffer.draw(4, d.instancias, d.first_vertex, d.first_instance); break;
		case Prospero::PrimitiveType::kQuadListLegacy:
			for (uint32_t i = 0; i < d.cuenta; i += 4) {
				if (d.indexada) vk_buffer.drawIndexed(4, d.instancias, i, d.vertex_offset, d.first_instance);
				else vk_buffer.draw(4, d.instancias, i + d.first_vertex, d.first_instance);
			}
			break;
		default:
			if (d.indexada) vk_buffer.drawIndexed(d.cuenta, d.instancias, 0, d.vertex_offset, d.first_instance);
			else vk_buffer.draw(d.cuenta, d.instancias, d.first_vertex, d.first_instance);
	}
}

} // namespace

namespace {

// ======================================================================================== firma de punta a punta
// Por draw: lo grabado desde la draw anterior (sin pases ni barreras), su pase (sin loadOp) y las limpiezas desde la draw
// anterior (un pase que se vuelve a empezar con LOAD no cambia nada; uno que limpia, si). Los EXEC se recorren por dentro.
void Firmas(const std::vector<uint64_t>& n, std::vector<uint64_t>& out, uint64_t& h, uint64_t& pase, uint64_t& limp) {
	for (size_t i = 0; i < n.size();) {
		const uint64_t  op = n[i], k = n[i + 1];
		const uint64_t* a  = n.data() + i + 2;
		if (op == EXEC) {
			Firmas(std::vector<uint64_t>(a, a + k), out, h, pase, limp);
		} else if (op == BR) {
			// flags, area, capas, viewmask, ncol, [1, vista, layout, load, store, clear]...
			pase = Mezcla(Fnv(a, 5 * 8), 0);
			for (size_t j = 5; j < k;) {
				if (a[j] == 0) {
					pase = Mezcla(pase, 0), ++j;
					continue;
				}
				pase = Mezcla(pase, Mezcla(a[j + 1], Mezcla(a[j + 2], a[j + 4])));
				if (a[j + 3] == static_cast<uint64_t>(vk::AttachmentLoadOp::eClear)) limp = Mezcla(limp, Mezcla(a[j + 1], a[j + 5]));
				j += 6;
			}
		} else if (op == ER || op == BAR2) {
		} else if (op == DR || op == DI) {
			out.push_back(Mezcla(Mezcla(h, Fnv(a, k * 8) ^ op), Mezcla(pase, limp)));
			h = limp = 0;
		} else {
			h = Mezcla(h, Fnv(a, k * 8) ^ (op << 56));
		}
		i += 2 + k;
	}
}

// (PROHIBIDO GRABAR) El ORDEN de punta a punta: cada comando que no es de pase (barreras, subidas, Flush, EndRendering
// forzado, draws) en su orden, con sus argumentos, recorriendo los EXEC por dentro. Tiene que ser IGUAL al de la serie
// entera: una subida, barrera o Flush grabado en el primario a mitad de un segmento sale antes de draws que en serie iban
// antes que el.
void Orden(const std::vector<uint64_t>& n, std::vector<uint64_t>& out) {
	for (size_t i = 0; i < n.size();) {
		const uint64_t  op = n[i], k = n[i + 1];
		const uint64_t* a  = n.data() + i + 2;
		if (op == EXEC) Orden(std::vector<uint64_t>(a, a + k), out);
		else if (op == BAR2 || op == SUB || op == FLU || op == EFZ || op == DR || op == DI) out.push_back(Mezcla(op, Fnv(a, k * 8)));
		i += 2 + k;
	}
}
uint64_t FueraDeOrden(const std::vector<uint64_t>& a, const std::vector<uint64_t>& b) {
	uint64_t n = a.size() > b.size() ? a.size() - b.size() : b.size() - a.size();
	for (size_t i = 0; i < a.size() && i < b.size(); ++i) n += a[i] != b[i];
	return n;
}

// ======================================================================================== traductores y union
struct Item {
	bool                 corte = false;
	size_t               elem  = 0;
	Motivo               motivo = Motivo::Ninguno;
	GK::SegmentoKyty     seg;
	std::vector<size_t>  draws;
};
struct Trozo {
	size_t              a = 0, b = 0;
	std::vector<Item>   items;
	TexMt::Seccion      sec;
	std::atomic<bool>   hecho {false};
};
struct Resultado {
	uint64_t draws = 0, compuestas = 0, segmentos = 0, descartes = 0, cortes = 0, rotaciones = 0;
	uint64_t dif_seg = 0, barreras_ref = 0, bind_muerto = 0, exec_muerto = 0, dif_firmas = 0, retirados_al_final = 0;
	uint64_t violaciones = 0, verificados = 0, verif_dif = 0, draws_serie = 0, en_orden = 0, cuenta_mal = 0; // (5c)
	// (PROHIBIDO GRABAR) fallos: comandos fuera de orden frente a la serie, cambios de estado durante una prevalidacion,
	// draws materializadas 0 o 2+ veces, comandos grabados al materializar una draw prevalidada; e informacion: segmentos a
	// serie por punto, por recurso repetido y por draw que termina, draws prevalidadas.
	uint64_t fuera_orden = 0, cambios_prevalida = 0, mat_mal = 0, graba_mat = 0;
	uint64_t observa_mal = 0, esperas_mal = 0, estado_mal = 0, efectos_prevalida = 0; // (pg5)
	uint64_t peligro_ejecutado = 0; // (pg6) segmento ejecutado con un recurso repetido que la regla no deja
	uint64_t prohibido_seg = 0, repetido_seg = 0, termina_seg = 0, prevalidadas = 0;
	std::array<uint64_t, 8> puntos {};
	std::array<uint64_t, static_cast<size_t>(Motivo::Num)> motivos {};
	void Suma(const Resultado& o) {
		observa_mal += o.observa_mal, esperas_mal += o.esperas_mal, estado_mal += o.estado_mal;
		efectos_prevalida += o.efectos_prevalida, peligro_ejecutado += o.peligro_ejecutado;
		fuera_orden += o.fuera_orden, cambios_prevalida += o.cambios_prevalida, mat_mal += o.mat_mal, graba_mat += o.graba_mat;
		prohibido_seg += o.prohibido_seg, repetido_seg += o.repetido_seg, termina_seg += o.termina_seg;
		prevalidadas += o.prevalidadas;
		for (size_t i = 0; i < puntos.size(); ++i) puntos[i] += o.puntos[i];
		violaciones += o.violaciones, verificados += o.verificados, verif_dif += o.verif_dif, draws_serie += o.draws_serie;
		en_orden += o.en_orden, cuenta_mal += o.cuenta_mal;
		draws += o.draws, compuestas += o.compuestas, segmentos += o.segmentos, descartes += o.descartes, cortes += o.cortes;
		rotaciones += o.rotaciones, dif_seg += o.dif_seg, barreras_ref += o.barreras_ref, bind_muerto += o.bind_muerto;
		exec_muerto += o.exec_muerto, dif_firmas += o.dif_firmas, retirados_al_final += o.retirados_al_final;
		for (size_t i = 0; i < motivos.size(); ++i) motivos[i] += o.motivos[i];
	}
	[[nodiscard]] uint64_t Fallos() const {
		return dif_seg + barreras_ref + bind_muerto + exec_muerto + dif_firmas + violaciones + verif_dif + cuenta_mal + fuera_orden +
		       cambios_prevalida + mat_mal + graba_mat + observa_mal + esperas_mal + estado_mal + efectos_prevalida +
		       peligro_ejecutado;
	}
};

Resultado Caso(uint64_t semilla, size_t n_draws, uint32_t hilos, const Opciones& op) {
	Resultado       res;
	std::mt19937_64 r(semilla);
	Mundo           w;
	g_w = &w;
	for (uint32_t i = 1; i <= NImg; ++i) w.general[i] = (r() % 4) == 0;
	w.feedback_ext = (r() % 2) == 0;
	w.retirados    = std::make_unique<PipelineMt::Retirados<vk::Pipeline>>(!op.sin_ebr);
	g_sin_atomico  = op.escribe_sin_atomico;
	for (uint32_t i = 0; i < NPipe; ++i) {
		auto p                   = std::make_unique<PipelineCache::Pipeline>();
		p->pipeline_layout       = Hd<vk::PipelineLayout>(IdLayout0 + i % NLayout);
		p->descriptor_set_layout = Hd<vk::DescriptorSetLayout>(IdSetLayout0 + i % NLayout);
		p->uses_push_descriptors = (i % 3) == 0;
		p->pipeline              = NuevoHandle(i);
		p->remake = std::make_shared<const std::function<void(PipelineCache::Pipeline&)>>([i](PipelineCache::Pipeline& m) {
			m.pipeline = NuevoHandle(i);
		});
		w.pipes.push_back(std::move(p));
	}
	for (uint32_t i = 0; i < NBufer; ++i) {
		w.bufs.push_back(std::make_unique<std::array<uint8_t, 4096>>());
		w.bufs.back()->fill(0);
		auto* b = reinterpret_cast<Buffer*>(w.bufs.back()->data());
		static_assert(sizeof(Buffer) <= 4096 && alignof(Buffer) <= 16);
		b->*Miembro(TagBufBuf {}) = Hd<vk::Buffer>(IdBufer0 + i);
		w.buf.push_back(b);
	}
	Generador          gen(r(), w, op.sin_repetidos, op.escritura_asegurada);
	std::vector<DrawD> draws(n_draws);
	for (auto& d: draws) d = gen.Draw();
	res.draws = n_draws;
	std::vector<ElemD> elems;
	for (uint32_t k = 0, marca = 0; k < n_draws; ++k) {
		if (r() % 64 == 0) elems.push_back({marca++, true});
		elems.push_back({k, false});
	}
	GraphicContext graphics {};
	graphics.attachment_feedback_loop_enabled = w.feedback_ext;
	graphics.device                           = Hd<vk::Device>(0xDE1);

	// CommandBuffer real sin CommandScheduler (constructor privado): memoria a cero y su m_buffer (el doble).
	struct CbMem {
		alignas(alignof(CommandBuffer)) uint8_t m[sizeof(CommandBuffer)] {};
		Cmd                                      c;
		CommandBuffer& Cb() {
			auto& cb                        = *reinterpret_cast<CommandBuffer*>(m);
			cb.*Miembro(TagCbBuf {})        = vk::CommandBuffer(reinterpret_cast<VkCommandBuffer>(&c));
			return cb;
		}
	};
	const auto pool_render = [] {
		VkDescriptorPoolCreateInfo c {};
		c.maxSets = 1u << 30;
		VkDescriptorPool p;
		(void)CreateDescriptorPool(nullptr, &c, nullptr, &p);
		return static_cast<uint64_t>(reinterpret_cast<uintptr_t>(p));
	};

	// ---------- A: la serie entera (sin rotacion)
	std::vector<uint8_t> anillo_a(1u << 20), anillo_b(1u << 20), anillo_r(1u << 20);
	g_d.anillos[IdAnilloRender] = &anillo_a;
	std::vector<uint64_t> firmas_a, firmas_b, orden_a, orden_b;
	EfectosM              ef_a, ef_b;
	ef_a.observa.assign(n_draws, 0), ef_b.observa.assign(n_draws, 0);
	EstadoM               fin_a;
	{
		auto             mem = std::make_unique<CbMem>();
		CommandBuffer&   cb  = mem->Cb();
		EstadoM          imgs;
		t_ef = &ef_a;
		Heap                  heap {&anillo_a, 0, pool_render()};
		std::vector<uint64_t> norm;
		uint64_t              h = 0, pase = 0, limp = 0;
		for (const auto& el: elems) {
			if (el.orden) cb.Handle().setLineWidth(static_cast<float>(1000 + el.i));
			else SerialDraw(w, draws[el.i], cb, imgs, heap, el.i);
			norm.clear();
			Normaliza(mem->c.t, norm, true);
			Firmas(norm, firmas_a, h, pase, limp);
			Orden(norm, orden_a);
			mem->c.t.clear();
		}
		cb.EndRendering();
		t_ef  = nullptr;
		fin_a = imgs;
	}

	// ---------- B: el camino entero de un trozo con el codigo real: Orquestador (mt/orquestador.h) + BackendMt
	// (mt/backendMt.h) + Hilo/ConstruyeDrawT/Graba/Ejecuta (grabacionKyty.cpp) + la union en orden, con la rotacion.
	g_d.anillos[IdAnilloRender] = &anillo_b;
	g_d.anillos[IdAnilloRender + 1] = &anillo_r;
	MhSecondaries::Pools pools(graphics.device, 0);
	const bool     pequeno    = (r() % 2) == 0;
	const uint64_t cap_anillo = pequeno ? (uint64_t {16} + r() % 48) << 10 : uint64_t {2} << 20;
	std::vector<std::vector<uint8_t>> mem_h(hilos);
	for (uint32_t h = 0; h < hilos; ++h) {
		mem_h[h].resize(cap_anillo);
		g_d.anillos[IdAnillo0 + h] = &mem_h[h];
	}
	alignas(16) static uint8_t ctx_falso[64] {};
	std::atomic<uint64_t> completado {0};
	std::atomic<bool>     fin_rotacion {false};
	auto                  mem_p = std::make_unique<CbMem>();
	CommandBuffer&        prim  = mem_p->Cb();
	EstadoM               imgs_b;
	std::vector<uint32_t> mat(n_draws, 0); // (PROHIBIDO GRABAR) veces que se materializo cada draw (tiene que ser 1)
	Heap                  heap_b {&anillo_b, 0, pool_render()}, heap_r {&anillo_r, 0, pool_render(), IdAnilloRender + 1};
	std::vector<uint64_t> norm, norm_s, norm_r;
	uint64_t              fh = 0, fpase = 0, flimp = 0, tick = 0;
	const uint64_t        retraso = r() % 6;
	g_d.ultimo_exec               = &norm_s;
	const auto vacia = [&] {
		norm.clear();
		Normaliza(mem_p->c.t, norm, true);
		Firmas(norm, firmas_b, fh, fpase, flimp);
		Orden(norm, orden_b);
		mem_p->c.t.clear();
	};
	// La politica de la prueba (la del emulador: el backend Kyty, docs §22).
	struct Scratch {
		HW::Context                                 regs;
		HW::UserConfig                              ucfg;
		Mt::Extractor::Entrada                      e;
		Mt::ExtractorKyty::Plan                     plan_e;
		Mt::Sondeo::PlanDraw<Mt::SondeoKyty::Cache> son;
		GK::DrawT                                   dt;
		Mt::Trad::Ctx<int, int>                     ctx;
	};
	struct Pol {
		using Elemento = ElemD;
		Mundo*                                  w;
		const Opciones*                         op;
		const std::vector<DrawD>*               draws;
		GraphicContext*                         graphics;
		MhSecondaries::Pools*                   pools;
		std::vector<std::vector<uint8_t>>*      mem_h;
		bool                                    pequeno;
		std::mt19937_64*                        r;
		std::atomic<uint64_t>*                  completado;
		CommandBuffer*                          prim;
		EstadoM*                                imgs_b;
		std::vector<uint32_t>*                  mat;
		Cmd*                                    traza_p;
		Heap*                                   heap_b;
		Heap*                                   heap_r;
		std::vector<uint8_t>*                   anillo_r;
		std::vector<uint64_t>*                  norm_s;
		std::vector<uint64_t>*                  norm_r;
		uint64_t*                               tick;
		uint64_t                                retraso;
		std::function<void()>                   vacia;
		Resultado*                              res;
		std::vector<std::unique_ptr<Scratch>>   sc;
		std::array<uint64_t, 8>                 violaciones {}; // (por FalloUnion: 6 valores)

		[[nodiscard]] bool EnOrden(const ElemD& x) const { return x.orden; }
		[[nodiscard]] bool EsDraw(const ElemD& x) const { return !x.orden; }
		std::unique_ptr<GK::Hilo> CreaHilo(uint32_t h) {
			GK::PiezasHilo pz;
			pz.device        = graphics->device;
			pz.nulo          = Hd<vk::Buffer>(IdBufer0 + 0xFFF);
			pz.anillo_handle = Hd<vk::Buffer>(IdAnillo0 + h);
			pz.anillo_mem    = std::span<uint8_t>((*mem_h)[h]);
			pz.escrituras    = std::make_unique<DescriptorSetBuilderMt>(*reinterpret_cast<RenderContext*>(ctx_falso));
			sc.push_back(std::make_unique<Scratch>());
			auto x = std::make_unique<GK::Hilo>(std::move(pz), *pools, h, pequeno ? 2 + static_cast<uint32_t>((*r)() % 3) : 8);
			if (op->sin_peligro_t) ((*x).*Miembro(TagHiloG {})).control_sin_peligros = true; // (I-1)
			return x;
		}
		[[nodiscard]] uint64_t Completado() const { return completado->load(std::memory_order_acquire); }
		// T: lo que la prueba de enlace hacia en su traductor (extractor + sondeo dados por la draw sintetica, ConstruyeDrawT,
		// Sube, Escrituras, plan de layouts y Graba REALES).
		[[nodiscard]] Motivo Traduce(uint32_t h, GK::Hilo& x, const ElemD& el, size_t i, TexMt::PlanLayouts& plan,
		                             const TexMt::Seccion&) const {
			auto&        s = *sc[h];
			const DrawD& d = (*draws)[el.i];
			t_draw         = &d;
			Motivo m       = Motivo::Ninguno;
			// [M8] FindGraphicsFast: sin acierto con una promocion pendiente
			if (w->builds.load(std::memory_order_acquire) != w->promovidos.load(std::memory_order_acquire)) return Motivo::FalloPipeline;
			s.e              = {};
			s.e.indexada     = d.indexada;
			s.e.cuenta       = d.cuenta;
			s.e.instancias   = d.instancias;
			auto& plan_e     = s.plan_e;
			auto& son        = s.son;
			plan_e.num_colores = d.nc;
			plan_e.con_prof    = d.prof != 0;
			son.Limpia();
			for (uint32_t c = 0; c < d.nc; ++c) {
				auto& ci                      = plan_e.colores[c];
				ci.desc.info.extent           = vk::Extent3D {d.ancho, d.alto, 1};
				ci.desc.view_info.layer_count = d.capas;
				ci.guest_mip_level            = 0;
				son.vistas.push_back({IdVista0 + d.col[c], 0, d.col[c], static_cast<uint32_t>(LayoutColor(*w, d.col[c]))});
			}
			if (d.prof != 0) {
				auto& pi                      = plan_e.prof;
				pi.desc.info.extent           = vk::Extent3D {d.ancho, d.alto, 1};
				pi.desc.view_info.layer_count = d.capas;
				pi.desc.view_info.format      = d.stencil ? vk::Format::eD32SfloatS8Uint : vk::Format::eD32Sfloat;
				pi.depth_clear_value          = static_cast<float>(d.dclear_val);
				pi.stencil_clear_value        = d.sclear_val;
				pi.depth_clear_enable         = d.dclear;
				pi.stencil_clear_enable       = d.sclear;
				son.vistas.push_back({IdVista0 + d.prof, 0, d.prof, static_cast<uint32_t>(LaysProf[d.lay_prof])});
			}
			for (const uint32_t t: d.tex) son.vistas.push_back({IdVista0 + t, 0, t, static_cast<uint32_t>(LayoutMuestreo(*w, t))});
			plan_e.buferes[0].clear(), plan_e.buferes[1].clear();
			plan_e.vertices.clear();
			auto& vs       = plan_e.prog.vs;
			vs.buffers_num = static_cast<int>(d.nvb);
			for (uint32_t v = 0; v < d.nvb; ++v) {
				vs.buffers[v]             = {};
				vs.buffers[v].addr        = (uint64_t {v + 1} << 32) + 0x1000;
				vs.buffers[v].stride      = 16;
				vs.buffers[v].num_records = d.vb_num[v];
				plan_e.vertices.push_back({vs.buffers[v].addr, 16ull * d.vb_num[v]});
				son.buferes.push_back({{}, w->buf[d.vb_buf[v]], d.vb_off[v]});
			}
			plan_e.indices = {};
			if (d.indexada) {
				plan_e.indices = {0x9000, uint64_t {d.cuenta} * (d.ib32 ? 4 : 2)};
				son.buferes.push_back({{}, w->buf[d.ib_buf], d.ib_off});
			}
			plan_e.emision = {d.indexada, false, d.vertex_offset, d.first_vertex, d.first_instance};
			son.pipe       = w->pipes[d.pipe].get();
			s.ucfg.SetPrimitiveType(d.prim);
			const GK::EntradaDraw in {&s.e, &plan_e, &son, &s.regs, &s.ucfg, graphics, x.BuferNulo()};
			x.IniciaDraw();
			m = GK::ConstruyeDrawT(in, s.dt); // (REAL)
			if (m == Motivo::Ninguno) {
				t_srt = vk::DescriptorBufferInfo();
				if (!d.srt.empty() && !x.Sube(d.srt.data(), d.srt.size(), 256, t_srt)) m = Motivo::AnilloLleno;
			}
			if (m == Motivo::Ninguno) {
				const PreparedBindings* pb[] {reinterpret_cast<const PreparedBindings*>(&d)};
				if (!x.Escrituras(pb, s.dt)) m = Motivo::GrabacionNoCubierta;
			}
			if (m == Motivo::Ninguno && op->control_t_dato && s.dt.hay_push && !s.dt.push.empty() && el.i % 41 == 0)
				s.dt.push[0] ^= 1; // (control del verificador: T graba otro dato)
			if (m == Motivo::Ninguno) {
				auto& dt = s.dt;
				for (size_t a = 0; a < dt.usos.size() && m == Motivo::Ninguno; ++a) {
					if (Mt::Sondeo::ChocaConPlan(plan, dt.usos[a].serial, dt.usos[a].layout)) m = Motivo::TransicionLayout;
					for (size_t b = 0; b < a; ++b)
						if (dt.usos[b].serial == dt.usos[a].serial && dt.usos[b].layout != dt.usos[a].layout)
							m = Motivo::TransicionLayout;
				}
				if (m == Motivo::Ninguno) {
					for (const auto& u: dt.usos) (void)plan.Requerir(u.serial, u.layout, i);
					m = x.Graba(dt, i, plan, s.ctx);
				}
			}
			return m;
		}
		// Un elemento por el camino de siempre (la serie de la prueba) en el primario.
		void Serie(const ElemD& el) {
			if (el.orden) prim->Handle().setLineWidth(static_cast<float>(1000 + el.i)); // (marca de un elemento en orden)
			else ++(*mat)[el.i], SerialDraw(*w, (*draws)[el.i], *prim, *imgs_b, *heap_b, el.i);
			vacia();
		}
		// ---- PROHIBIDO GRABAR
		// Prevalidacion (dentro del Prohibido::Ambito del backend): la consulta pura de lo que MaterializaD haria, contra el
		// estado actual; cada punto que grabaria llama a Necesita y sale sin efectos. Se comprueba que no cambia NADA.
		void Prevalida(const ElemD& el, size_t, Mt::BackendMt::Prevalidacion& pv) {
			namespace P          = Mt::Prohibido;
			const DrawD&  d      = (*draws)[el.i];
			const EstadoM antes  = *imgs_b;
			const size_t  t0     = traza_p->t.size();
			const uint64_t cab0  = heap_b->cabeza;
			const bool     pase0 = prim->IsRendering();
			const uint32_t obs0  = t_ef->observa[el.i];
			const uint64_t esp0  = t_ef->esperas;
			++res->prevalidadas;
			if (op->prevalida_por_materializa) { // (control B1: lo que MaterializaDraw haria ademas de consultar)
				++t_ef->observa[el.i];
				if (d.asincrono) ++t_ef->esperas;
			}
			PrevalidaImpl(d, pv);
			if (!(antes == *imgs_b) || traza_p->t.size() != t0 || heap_b->cabeza != cab0 || prim->IsRendering() != pase0)
				++res->cambios_prevalida;
			if (t_ef->observa[el.i] != obs0 || t_ef->esperas != esp0) ++res->efectos_prevalida; // (B1)
		}
		// (pg6, M-2) La prevalidacion de la prueba es el NUCLEO REAL (mt/prevalida.h, el mismo que mt/prevalidaKyty.h) con
		// una fuente sobre el modelo: las consultas puras de cada punto, sin efectos.
		struct FuenteP {
			Pol&                         p;
			const DrawD&                 d;
			std::vector<uint32_t>        bufs; // (leidos y, al final, el invalidado: escrito)
			std::vector<uint8_t>         esc;
			std::vector<std::tuple<uint32_t, vk::ImageLayout, vk::AccessFlags2>> adj;
			FuenteP(Pol& pp, const DrawD& dd): p(pp), d(dd) {
				BuferesLeidos(d, [&](uint32_t b) { bufs.push_back(b), esc.push_back(0); });
				if (d.invalida != 0) bufs.push_back(d.invalida - 1), esc.push_back(1);
				TransitsAdjuntos(*p.w, d, [&](uint32_t i, vk::ImageLayout l, vk::AccessFlags2 a, bool) { adj.emplace_back(i, l, a); });
			}
			std::vector<Img>& Im() { return p.imgs_b->imgs; }
			// (la decision de barrera pura de Image::Transit: layout, acceso y lectura tras escritura; el control I1 solo
			// mira el layout; el de "consulta que cambia estado" transita de verdad)
			bool Barrera(uint32_t i, vk::ImageLayout l, vk::AccessFlags2 a, bool raw) {
				auto&      im = Im()[i];
				const bool b  = p.op->consulta_solo_layout ? im.layout != l : im.Pide(l, a, raw);
				if (b && p.op->consulta_cambia) im.Transit(l, a, *p.prim, raw);
				return b;
			}
			bool TerminaPrevisto() const { return d.termina; }
			bool Eventos() {
				namespace P = Mt::Prohibido;
				if (d.ev_flush && !p.op->punto_sin_comprobar && P::Necesita(P::Punto::Flush)) return true;
				if (d.ev_subida != 0 && P::Necesita(P::Punto::Subida)) return true;
				if (d.ev_endrend) {
					p.prim->EndRendering(); // (REAL, context.cpp: con el modo activo y un pase abierto pide y sale sin efectos)
					if (P::Necesita(P::Punto::EndRendering)) return true;
				}
				return d.ev_transit != 0 && Barrera(d.ev_transit, vk::ImageLayout::eTransferDstOptimal, AccForzado, false) &&
				       P::Necesita(P::Punto::Barrera);
			}
			size_t NumBuferes() const { return bufs.size(); }
			bool   Bufer(size_t i, uint64_t& id) {
				id = (uint64_t {2} << 32) | bufs[i];
				return esc[i] == 0 && p.imgs_b->sucio[bufs[i]] != 0 && Mt::Prohibido::Necesita(Mt::Prohibido::Punto::Subida);
			}
			bool     BuferEscribe(size_t i) const { return esc[i] != 0; }
			size_t   NumAdjuntos() const { return adj.size(); }
			bool     AdjuntoPide(size_t i) {
				const auto [img, l, a] = adj[i];
				return Barrera(img, l, a, false) && Mt::Prohibido::Necesita(Mt::Prohibido::Punto::Barrera);
			}
			uint64_t AdjuntoId(size_t i) const { return (uint64_t {1} << 32) | std::get<0>(adj[i]); }
			size_t   NumTexturas() const { return d.tex.size(); }
			bool     TexturaEsAdjunto(size_t k) {
				const uint32_t t = d.tex[k];
				bool r = Im()[t].is_target;
				for (const auto& x: adj) r = r || std::get<0>(x) == t;
				return r;
			}
			bool TexturaPide(size_t k) {
				bool pide = false;
				size_t n  = 0;
				::TransitsTexturas(*p.w, d, Im(), [&](uint32_t i, vk::ImageLayout l, vk::AccessFlags2 a, bool raw) {
					if (n++ == k) pide = Barrera(i, l, a, raw);
				});
				return pide && Mt::Prohibido::Necesita(Mt::Prohibido::Punto::Barrera);
			}
			uint64_t TexturaId(size_t k) const { return (uint64_t {1} << 32) | d.tex[k]; }
			bool     TexturaEscribe(size_t k) const { return ((d.escribe >> k) & 1u) != 0; }
			bool     TransitsTexturas() { return false; } // (cada una ya consultada en TexturaPide)
		};
		void PrevalidaImpl(const DrawD& d, Mt::BackendMt::Prevalidacion& pv) {
			FuenteP f(*this, d);
			Mt::PrevalidaNucleo::Controles c;
			c.adjunto_asegurado   = op->adjunto_asegurado;
			c.escritura_asegurada = op->escritura_asegurada;
			Mt::PrevalidaNucleo::Prevalida(f, pv, c);
		}
		bool Materializa(const ElemD& el, size_t) {
			++(*mat)[el.i];
			const size_t t0 = traza_p->t.size();
			const DrawD& d  = (*draws)[el.i];
			const bool   t  = MaterializaD(*w, d, *prim, *imgs_b, el.i);
			// (B2) RenderExecutor::TransitaTexturasCommit: los Transit de texturas de CommitBindings, en el primario, la
			// misma llamada que la serie (modo apagado); prevalidados: ninguno pone barrera.
			if (!t && !op->materializa_sin_texturas)
				TransitsTexturas(*w, d, imgs_b->imgs, [&](uint32_t i, vk::ImageLayout l, vk::AccessFlags2 a, bool raw) {
					imgs_b->imgs[i].Transit(l, a, *prim, raw);
				});
			if (traza_p->t.size() != t0) ++res->graba_mat; // (prevalidada: no podia grabar nada)
			return t;
		}
		void GrabaMaterializada(const ElemD& el, size_t) {
			GrabaD(*w, (*draws)[el.i], *prim, imgs_b->imgs, *heap_b, op->materializa_sin_texturas);
			vacia();
		}
		[[nodiscard]] std::unique_lock<std::mutex> AmbitoUnion() { return std::unique_lock<std::mutex>(w->render); }
		CommandBuffer&                             Primario() { return *prim; }
		GK::Union Union() {
			// Un build optimizado que termina justo entre la traduccion y la union (la carrera de FindGraphicsFast, B1).
			GK::Union u;
			u.promueve = [this] { Promueve(*w); };
			u.globales.v = {w->bda_gen.load(), w->bda_ptr.load(), IdFallo, IdLod};
			u.control_compara_handle = op->compara_handle;
			u.control_sin_promover   = op->sin_promover;
			return u;
		}
		void AntesDeUnir(GK::SegmentoKyty& s, GK::Union& u) {
			if ((*r)() % 32 == 0)
				for (const auto& ef: s.seg.efectos) {
					if (ef.tipo != G::Efecto::Tipo::UsoPipeline) continue;
					for (uint32_t i = 0; i < NPipe; ++i)
						if (w->pipes[i].get() == ef.pipeline_obj && !w->opt[i]) {
							w->opt[i] = NuevoHandle(i);
							w->builds.fetch_add(1, std::memory_order_release);
						}
					break;
				}
			if (op->sin_globales) u.globales = s.seg.globales;
			norm_s->clear();
		}
		[[nodiscard]] uint64_t TickEntrega() const { return *tick + 1; }
		// Tras un Execute: S (el secundario normalizado al ejecutarlo) == R (la serie de esas draws desde aqui).
		void Ejecutado(uint64_t t, const GK::SegmentoKyty&, std::span<const size_t> elems, std::span<const ElemD> e) {
			*tick = t;
			// (pg6) Comprobacion INDEPENDIENTE de la regla de repetidos sobre el segmento ejecutado, desde los datos de las
			// draws: ningun bufer invalidado por una draw y usado por otra posterior, ninguna imagen adjunto en una y textura
			// en otra, ninguna textura escrita en una y usada en otra.
			{
				std::array<bool, NBufer> inval {};
				std::array<uint8_t, NImg + 1> uso {}; // bit 0 adjunto, 1 textura leida, 2 textura escrita
				for (const size_t k: elems) {
					const DrawD& d = (*draws)[e[k].i];
					bool          mal = false;
					BuferesLeidos(d, [&](uint32_t b) { mal = mal || inval[b]; });
					if (d.invalida != 0) mal = mal || inval[d.invalida - 1];
					std::array<uint8_t, NImg + 1> mio {};
					TransitsAdjuntos(*w, d, [&](uint32_t i, vk::ImageLayout, vk::AccessFlags2, bool) { mio[i] |= 1; });
					for (uint32_t q = 0; q < d.tex.size(); ++q) mio[d.tex[q]] |= ((d.escribe >> q) & 1u) ? 4 : 2;
					for (uint32_t i = 0; i <= NImg; ++i) {
						if (mio[i] == 0 || uso[i] == 0) continue;
						if (!(mio[i] == 1 && uso[i] == 1) && !(mio[i] == 2 && uso[i] == 2)) mal = true;
					}
					for (uint32_t i = 0; i <= NImg; ++i) uso[i] |= mio[i];
					if (d.invalida != 0) inval[d.invalida - 1] = true;
					res->peligro_ejecutado += mal;
				}
			}
			Serie(e, elems, *norm_r, nullptr, nullptr, true);
			if (*norm_s != *norm_r) ++res->dif_seg;
			vacia();
			if (*tick > retraso) completado->store(*tick - retraso, std::memory_order_release);
		}
		// R: la serie de esas draws desde el estado de ahora (tras las transiciones), pase cerrado al empezar y al acabar.
		// `ya_materializadas`: tras un Execute, R es solo la GRABACION (GrabaD) de esas draws: su materializacion ya se hizo
		// en el primario (rehacerla desde el estado de despues daria, p. ej., la subida de un bufer que la propia draw
		// invalida despues de leerlo).
		void Serie(std::span<const ElemD> e, std::span<const size_t> elems, std::vector<uint64_t>& out,
		           std::vector<Img>* imgs = nullptr, std::vector<uint64_t>* ganchos = nullptr, bool ya_materializadas = false) {
			auto           mem_r  = std::make_unique<CbMem>();
			CommandBuffer& cr     = mem_r->Cb();
			EstadoM        imgs_r = *imgs_b;
			if (imgs != nullptr) imgs_r.imgs = *imgs;
			Heap           hr {anillo_r, heap_r->cabeza, heap_r->pool, IdAnilloRender + 1};
			t_ganchos_r = ganchos;
			for (const size_t k: elems) {
				if (ya_materializadas) GrabaD(*w, (*draws)[e[k].i], cr, imgs_r.imgs, hr);
				else SerialDraw(*w, (*draws)[e[k].i], cr, imgs_r, hr);
			}
			t_ganchos_r = nullptr;
			cr.EndRendering();
			for (size_t i = 0; i < mem_r->c.t.size(); i += 2 + mem_r->c.t[i + 1]) res->barreras_ref += mem_r->c.t[i] == BAR2;
			out.clear();
			Normaliza(mem_r->c.t, out, false); // (anillos por bytes: el de R tiene otro handle)
		}
		// ---- verificador (KYTY_MT_VERIFICA=1)
		void NormalizaSecundario(const GK::SegmentoKyty& s, std::vector<uint64_t>& llamadas, std::vector<uint64_t>& ganchos) {
			Normaliza(T(static_cast<VkCommandBuffer>(s.sec.handle)), llamadas, false);
			for (const auto& ef: s.seg.efectos) {
				if (ef.tipo == G::Efecto::Tipo::UsoPipeline) {
					uint64_t idx = 0xDEAD;
					for (uint32_t i = 0; i < NPipe; ++i)
						if (w->pipes[i].get() == ef.pipeline_obj) idx = i;
					ganchos.push_back(2), ganchos.push_back(idx);
				} else {
					CodificaPase(ef.pase, ganchos);
				}
			}
			if (op->control_ganchos && !ganchos.empty() && (*r)() % 8 == 0) ganchos.back() ^= 1; // (control: un gancho distinto)
		}
		void SerieDescartada(const GK::SegmentoKyty& s, std::span<const ElemD> e, std::span<const size_t> elems,
		                     std::vector<uint64_t>& llamadas, std::vector<uint64_t>& ganchos) {
			// Desde el estado de ahora (prevalidado: ninguna transicion ni subida pendiente), en un buffer descartado.
			(void)s;
			Serie(e, elems, llamadas, nullptr, &ganchos);
		}
		[[nodiscard]] std::string Diferencia(const std::vector<uint64_t>& s, const std::vector<uint64_t>& rr) const {
			size_t i = 0, k = 0;
			for (; i < s.size() && i < rr.size(); i += 2 + s[i + 1], ++k)
				if (s[i] != rr[i] || s[i + 1] != rr[i + 1] || !std::equal(s.begin() + i + 2, s.begin() + i + 2 + s[i + 1], rr.begin() + i + 2))
					break;
			char b[160];
			if (i >= s.size() || i >= rr.size())
				std::snprintf(b, sizeof b, "llamada %zu: una lista acaba antes (secundario %zu, serie %zu palabras)", k, s.size(), rr.size());
			else
				std::snprintf(b, sizeof b, "llamada %zu: secundario %s, serie %s", k, NombreOp(s[i]), NombreOp(rr[i]));
			return b;
		}
		void Informa(const char* linea) { // (la prueba: las 3 primeras de cada serie de casos)
			if (++g_informes <= 3) std::fputs(linea, stdout);
		}
		void Viola(GK::FalloUnion f) { ++violaciones[static_cast<size_t>(f)]; }
	};
	// Los elementos: las draws y, a veces, un elemento "en orden" (etiqueta, espera: trozo propio, camino de siempre).
	Pol pol {&w, &op, &draws, &graphics, &pools, &mem_h, pequeno, &r, &completado, &prim, &imgs_b, &mat, &mem_p->c, &heap_b, &heap_r,
	         &anillo_r, &norm_s, &norm_r, &tick, retraso, vacia, &res, {}, {}};
	auto& g = Mt::Enganche::G();
	g     = Mt::Enganche::Estado {g.cfg};
	t_ef  = &ef_b; // (el hilo de render: la serie, la prevalidacion y la materializacion de B)
	std::thread rot;
	{
		Mt::Config cfg;
		cfg.hilos     = hilos;
		cfg.tam_trozo = 8 + static_cast<uint32_t>(r() % 300);
		cfg.verifica  = op.verifica;
		cfg.activo    = true;
		Mt::BackendMt::Backend<Pol> be(pol, pools, hilos, op.verifica);
		Mt::BackendMt::Controles    ctl;
		ctl.union_en_cerrojo = op.union_en_cerrojo;
		ctl.sin_prevalidar   = op.sin_prevalidar;
		ctl.particion_mala   = op.particion_mala;
		ctl.sin_repetidos    = op.sin_repetidos;
		ctl.seccion_cerrada  = op.seccion_cerrada;
		be.SetControles(ctl);
		Mt::Orquestador<Mt::BackendMt::Backend<Pol>> orq(be, cfg);
		// La rotacion: lo que hace el hilo de render con los pipelines (un escritor: el cerrojo de la union).
		const auto rotacion = [&](uint64_t s) {
			std::mt19937_64 rr(s);
			while (!fin_rotacion.load(std::memory_order_acquire)) {
				const uint32_t i = static_cast<uint32_t>(rr() % NPipe);
				const uint32_t a = static_cast<uint32_t>(rr() % 100);
				if (a < (op.sin_promover ? 40u : 15u)) {
					std::lock_guard l(w.render);
					if (!w.opt[i]) {
						w.opt[i] = NuevoHandle(i);
						w.builds.fetch_add(1, std::memory_order_release);
					}
				} else {
					std::lock_guard l(w.render);
					++w.paso;
					if (a < 45) { // [M3] desalojo
						auto& p = *w.pipes[i];
						if (p.pipeline && !w.opt[i]) {
							const vk::Pipeline h = p.pipeline;
							Escribe(p, nullptr);
							w.retirados->Retira(h, Destruye);
						}
					} else if (a < 65) { // rehacer (BindPipelineHandle de una draw serial)
						(void)BindPipelineHandle(*w.pipes[i]);
					} else if (a < 80) { // [M2] promocion
						Promueve(w);
					} else if (a < 90) { // [M3] RamDiet
						while (!w.reemplazados.empty() && w.reemplazados.front().second + 8 < w.paso) {
							w.retirados->Retira(w.reemplazados.front().first, Destruye);
							w.reemplazados.erase(w.reemplazados.begin());
						}
					} else if (a < 93) { // GrowBdaTable
						w.bda_ptr.fetch_add(1, std::memory_order_release);
						w.bda_gen.fetch_add(1, std::memory_order_acq_rel);
					}
					w.retirados->Recoge(Destruye);
					++res.rotaciones;
				}
				std::this_thread::sleep_for(std::chrono::microseconds(rr() % 40));
			}
		};
		if (op.rotacion && std::getenv("ENLACE_SIN_ROT") == nullptr) rot = std::thread(rotacion, r());
		// Los envios (DCB): rangos de elementos, cada uno por Procesar.
		for (size_t a = 0; a < elems.size();) {
			const size_t b = std::min(elems.size(), a + 1 + static_cast<size_t>(r() % 1500));
			be.Procesa(orq, std::span<const ElemD>(elems.data() + a, b - a));
			a = b;
		}
		fin_rotacion.store(true, std::memory_order_release);
		if (rot.joinable()) rot.join();
		res.violaciones = be.Violaciones();
	}
	res.compuestas = g.draws_orq;
	res.segmentos  = g.segmentos;
	res.descartes  = g.descartes;
	for (size_t i = 0; i < res.motivos.size(); ++i) res.motivos[i] = g.cortes[i], res.cortes += g.cortes[i];
	res.verificados = g.verificados;
	res.verif_dif   = g.diferencias;
	res.draws_serie = g.draws_serie;
	res.en_orden    = g.en_orden;
	res.cuenta_mal  = g.draws_total != n_draws;
	res.prohibido_seg = g.prohibido_seg, res.repetido_seg = g.repetido_seg, res.termina_seg = g.termina_seg;
	for (size_t i = 0; i < res.puntos.size(); ++i) res.puntos[i] = g.prohibido_punto[i];
	for (const auto m: mat) res.mat_mal += m != 1;
	if (std::getenv("ENLACE_LOG") != nullptr) Mt::Enganche::Log(true);
	prim.EndRendering();
	vacia();
	t_ef            = nullptr;
	res.fuera_orden = FueraDeOrden(orden_a, orden_b);
	for (const auto o: ef_b.observa) res.observa_mal += o != 1; // (B1: ObservaDraw y demas, una vez por draw)
	res.esperas_mal = ef_a.esperas != ef_b.esperas;
	res.estado_mal  = !(fin_a == imgs_b); // (B2: layout, acceso, LaneSync/M7/transit_writes y P7 iguales a la serie)
	if (res.fuera_orden != 0 && std::getenv("ENLACE_DBG") != nullptr) {
		size_t k = 0;
		while (k < orden_a.size() && k < orden_b.size() && orden_a[k] == orden_b[k]) ++k;
		std::printf("  orden: %zu/%zu, primero distinto %zu\n", orden_a.size(), orden_b.size(), k);
	}
	if (firmas_a != firmas_b) {
		++res.dif_firmas;
		if (std::getenv("ENLACE_DBG") != nullptr) {
			size_t k = 0;
			while (k < firmas_a.size() && k < firmas_b.size() && firmas_a[k] == firmas_b[k]) ++k;
			std::printf("  firmas: %zu/%zu, primera distinta %zu\n", firmas_a.size(), firmas_b.size(), k);
		}
	}
	{
		std::lock_guard l(w.render);
		w.retirados->Recoge(Destruye);
		res.retirados_al_final = w.retirados->size(); // (todas las secciones cerradas: 0)
	}
	res.bind_muerto = g_d.bind_muerto.exchange(0);
	res.exec_muerto = g_d.exec_muerto.exchange(0);
	g_d.ultimo_exec = nullptr;
	g_d.anillos.clear();
	g_w = nullptr;
	// (memoria del doble entre casos: los hilos ya terminaron; los Lanes y Pools se destruyen al salir y no tocan esto)
	{
		std::lock_guard l(g_d.m);
		g_d.sets.clear(), g_d.pool_sets.clear(), g_d.pool_cap.clear(), g_d.handle_obj.clear(), g_d.obj_pipe.clear();
		g_d.obj_vivo.clear(), g_d.libres.clear(), g_d.cmds.clear();
	}
	return res;
}

void Imprime(const char* t, const Resultado& r, double s) {
	std::printf("%s: draws %" PRIu64 ", en secundario %" PRIu64 " (%.1f %%), segmentos %" PRIu64 ", descartes %" PRIu64
	            ", cortes %" PRIu64 ", operaciones de rotacion %" PRIu64 " [%.1f s]\n",
	            t, r.draws, r.compuestas, r.draws ? 100.0 * r.compuestas / r.draws : 0.0, r.segmentos, r.descartes, r.cortes,
	            r.rotaciones, s);
	std::printf("  segmento S!=R %" PRIu64 ", barreras en R %" PRIu64 ", pipeline destruido grabado %" PRIu64
	            ", ejecutado %" PRIu64 ", firmas de punta a punta distintas %" PRIu64 ", retirados sin destruir al final %" PRIu64
	            "\n",
	            r.dif_seg, r.barreras_ref, r.bind_muerto, r.exec_muerto, r.dif_firmas, r.retirados_al_final);
	std::printf("  (5c) en serie %" PRIu64 ", en orden %" PRIu64 ", violaciones I-a/I-b/I-c %" PRIu64 ", verificados %" PRIu64
	            ", diferencias del verificador %" PRIu64 ", recuento de draws distinto %" PRIu64 "\n",
	            r.draws_serie, r.en_orden, r.violaciones, r.verificados, r.verif_dif, r.cuenta_mal);
	std::printf("  (prohibido grabar) fuera de orden %" PRIu64 ", cambios de estado al prevalidar %" PRIu64
	            ", materializadas 0 o 2+ veces %" PRIu64 ", comandos al materializar %" PRIu64 "; prevalidadas %" PRIu64
	            ", segmentos a serie: por punto %" PRIu64 " (barrera %" PRIu64 ", EndRendering %" PRIu64 ", subida %" PRIu64
	            ", copia %" PRIu64 ", Flush %" PRIu64 ", limpieza %" PRIu64 ", otro %" PRIu64 "), por recurso repetido %" PRIu64
	            ", por draw que termina %" PRIu64 "\n",
	            r.fuera_orden, r.cambios_prevalida, r.mat_mal, r.graba_mat, r.prevalidadas, r.prohibido_seg, r.puntos[0],
	            r.puntos[1], r.puntos[2], r.puntos[3], r.puntos[4], r.puntos[5], r.puntos[6], r.repetido_seg, r.termina_seg);
	std::printf("  (pg5) ObservaDraw/capturas != 1 vez %" PRIu64 ", esperas distintas %" PRIu64 ", efectos en la prevalidacion %" PRIu64
	            ", estado de imagen final distinto de la serie %" PRIu64 "; (pg6) draws en segmento ejecutado con recurso repetido "
	            "prohibido %" PRIu64 "\n  cortes:",
	            r.observa_mal, r.esperas_mal, r.efectos_prevalida, r.estado_mal, r.peligro_ejecutado);
	for (size_t i = 1; i < r.motivos.size(); ++i)
		if (r.motivos[i] != 0) std::printf(" [%s] %" PRIu64, Mt::Trad::Nombre(static_cast<Motivo>(i)), r.motivos[i]);
	std::printf("\n");
}

Resultado Serie(uint64_t semilla, uint64_t total, bool varios, const Opciones& op) {
	Resultado       acc;
	g_informes = 0;
	std::mt19937_64 r(semilla);
	for (uint64_t hechos = 0; hechos < total;) {
		const size_t   n     = std::min<uint64_t>(total - hechos, 300 + r() % 2500);
		const uint32_t hilos = varios ? 1 + static_cast<uint32_t>(r() % 8) : 1;
		acc.Suma(Caso(r(), n, hilos, op));
		hechos += n;
	}
	return acc;
}

} // namespace

int main(int argc, char** argv) {
	InstalaDoble();
	const uint64_t total    = argc > 1 ? std::strtoull(argv[1], nullptr, 10) : 100000;
	const uint32_t semillas = argc > 2 ? static_cast<uint32_t>(std::strtoul(argv[2], nullptr, 10)) : 3;
	const uint64_t base     = argc > 3 ? std::strtoull(argv[3], nullptr, 10) : 0xE1ACE;
	const char     modo     = argc > 4 ? argv[4][0] : 't'; // t: todo, n: sin controles, c: solo controles
	bool           ok       = true;
	{ // KYTY_MT=0 (Retirados inactivo): destruye en el acto, sin marca EBR ni MinimoAbierto (lo mismo que antes de B1)
		const uint64_t                      e0 = TexMt::g_epoca.load();
		PipelineMt::Retirados<vk::Pipeline> r0(false);
		std::vector<uint64_t>               destruidos;
		const auto d = [&](vk::Pipeline p) { destruidos.push_back(Id(p)); };
		r0.Retira(Hd<vk::Pipeline>(0x77), d);
		r0.Retira(Hd<vk::Pipeline>(0x78), d);
		r0.Recoge(d);
		const bool igual = destruidos == std::vector<uint64_t> {0x77, 0x78} && r0.size() == 0 && TexMt::g_epoca.load() == e0;
		std::printf("KYTY_MT=0: Retirados destruye en el acto, en orden, sin marcas: %s\n", igual ? "SI" : "NO");
		ok = ok && igual;
	}
	if (modo != 'c')
		for (uint32_t s = 0; s < semillas; ++s)
			for (const bool varios: {false, true}) {
				const auto t0 = std::chrono::steady_clock::now();
				const auto r  = Serie(base + s * 7919, total, varios, {});
				char       t[64];
				std::snprintf(t, sizeof t, "semilla %u, N=%s", s, varios ? "1-8" : "1");
				Imprime(t, r, std::chrono::duration<double>(std::chrono::steady_clock::now() - t0).count());
				std::fflush(stdout);
				if (r.Fallos() != 0 || r.compuestas == 0 || r.retirados_al_final != 0) ok = false;
			}
	// (pg6, I-1/I-2) La regla de repetidos sobre lo que da el NUCLEO (mt/prevalida.h) con una fuente minima: adjunto en j y
	// textura en k, textura escrita en j y leida en k -> serie; adjunto en j y en k, lecturas -> se materializa. Controles:
	// adjunto asegurado (I-1 roto) y escritura asegurada (I-2 roto) dejan pasar los dos primeros (detectados).
	// (En el modelo de la prueba esos casos los caza ademas la consulta de barrera: acceso de adjunto != de muestreo, y la
	// lectura tras escritura; la regla es la red por si una consulta real no lo ve.)
	{
		struct Fm {
			int      adj = -1, tex = -1; // id del adjunto / textura (o -1)
			bool     esc = false;
			bool     TerminaPrevisto() const { return false; }
			bool     Eventos() const { return false; }
			size_t   NumBuferes() const { return 0; }
			bool     Bufer(size_t, uint64_t&) const { return false; }
			bool     BuferEscribe(size_t) const { return false; }
			size_t   NumAdjuntos() const { return adj >= 0 ? 1 : 0; }
			bool     AdjuntoPide(size_t) const { return false; }
			uint64_t AdjuntoId(size_t) const { return static_cast<uint64_t>(adj); }
			size_t   NumTexturas() const { return tex >= 0 ? 1 : 0; }
			bool     TexturaPide(size_t) const { return false; }
			uint64_t TexturaId(size_t) const { return static_cast<uint64_t>(tex); }
			bool     TexturaEsAdjunto(size_t) const { return false; }
			bool     TexturaEscribe(size_t) const { return esc; }
			bool     TransitsTexturas() const { return false; }
		};
		const auto segmento = [](Fm a, Fm b, Mt::PrevalidaNucleo::Controles c) {
			std::vector<Mt::BackendMt::UsoDraw> u;
			size_t               draw = 0;
			for (Fm* f: {&a, &b}) {
				Mt::BackendMt::Prevalidacion pv;
				Mt::Prohibido::Ambito        amb;
				Mt::PrevalidaNucleo::Prevalida(*f, pv, c);
				for (const auto& x: pv.usos) u.push_back({x.id, x.asegurado, x.adjunto, draw});
				++draw;
			}
			return Mt::BackendMt::ReglaRepetidos(u);
		};
		const Mt::PrevalidaNucleo::Controles bien {}, i1 {.adjunto_asegurado = true}, i2 {.escritura_asegurada = true};
		const bool r1 = !segmento({.adj = 7}, {.tex = 7}, bien), r2 = !segmento({.tex = 7, .esc = true}, {.tex = 7}, bien);
		const bool r3 = segmento({.adj = 7}, {.adj = 7}, bien), r4 = segmento({.tex = 7}, {.tex = 7}, bien);
		const bool c1 = segmento({.adj = 7}, {.tex = 7}, i1), c2 = segmento({.tex = 7, .esc = true}, {.tex = 7}, i2);
		std::printf("regla de repetidos (nucleo): adjunto-j/textura-k a serie %s, escrita-j/leida-k a serie %s, adjunto-j/adjunto-k "
		            "se materializa %s, lecturas se materializa %s; control I-1 (adjunto asegurado) %s, control I-2 (escritura "
		            "asegurada) %s\n",
		            r1 ? "SI" : "NO", r2 ? "SI" : "NO", r3 ? "SI" : "NO", r4 ? "SI" : "NO", c1 ? "DETECTADO" : "NO DETECTADO",
		            c2 ? "DETECTADO" : "NO DETECTADO");
		ok = ok && r1 && r2 && r3 && r4 && c1 && c2;
	}
	// (pg6, I-1) Sin el Peligro de T (BarreraEnSegmento): la regla de repetidos con los adjuntos no asegurados tiene que
	// bastar: 0 fallos.
	if (modo != 'c')
		for (const bool varios: {false, true}) {
			const auto t0 = std::chrono::steady_clock::now();
			Opciones   o;
			o.sin_peligro_t = true;
			const auto r    = Serie(base + 57, std::max<uint64_t>(total / 4, 20000), varios, o);
			char       t[96];
			std::snprintf(t, sizeof t, "Peligro de T apagado (I-1), N=%s", varios ? "1-8" : "1");
			Imprime(t, r, std::chrono::duration<double>(std::chrono::steady_clock::now() - t0).count());
			std::fflush(stdout);
			if (r.Fallos() != 0 || r.compuestas == 0) ok = false;
		}
	// (5c) KYTY_MT_VERIFICA=1: todo en serie, y cada segmento comparado con la serie en un buffer descartado (0 diferencias).
	if (modo != 'c')
		for (uint32_t s = 0; s < semillas; ++s)
			for (const bool varios: {false, true}) {
				const auto t0 = std::chrono::steady_clock::now();
				Opciones   o;
				o.verifica   = true;
				const auto r = Serie(base + 31 + s * 7919, std::max<uint64_t>(total / 4, 20000), varios, o);
				char       t[80];
				std::snprintf(t, sizeof t, "verificador, semilla %u, N=%s", s, varios ? "1-8" : "1");
				Imprime(t, r, std::chrono::duration<double>(std::chrono::steady_clock::now() - t0).count());
				std::fflush(stdout);
				if (r.Fallos() != 0 || r.verificados == 0 || r.compuestas != 0) ok = false;
			}
	struct C {
		const char* nombre;
		Opciones    op;
	};
	const C controles[] = {
	    {"control: sin EBR (el handle se destruye al retirarlo)", {.sin_ebr = true}},
	    {"control: la union compara el handle (ABA), sin EBR para que el valor se reutilice", {.sin_ebr = true, .compara_handle = true}},
	    {"control: la union no promueve antes de comparar", {.sin_promover = true}},
	    {"control: la union no mira los globales del BufferCache (tabla BDA)", {.sin_globales = true}},
	    {"control I1: la consulta de barrera mira el layout y no el acceso", {.consulta_solo_layout = true}},
	    {"control 5c: union dentro de un cerrojo de la cache (I-a, simulado)", {.union_en_cerrojo = true}},
	    {"control I-b: union sin prevalidar", {.sin_prevalidar = true}},
	    {"control prohibido: un punto sin comprobacion (Flush)", {.punto_sin_comprobar = true}},
	    {"control prohibido: una consulta que cambia estado (transita al prevalidar)", {.consulta_cambia = true}},
	    {"control prohibido: particion mal hecha (media materializada y luego todo a serie)", {.particion_mala = true}},
	    {"control prohibido: sin la regla de recursos repetidos", {.sin_repetidos = true}},
	    {"control pg5 B1: prevalidar pasando por MaterializaDraw", {.prevalida_por_materializa = true}},
	    {"control pg5 B2: materializar sin los Transit de texturas de CommitBindings", {.materializa_sin_texturas = true}},
	    {"control 5c: Seccion del trozo cerrada antes de la union (I-c)", {.seccion_cerrada = true}},
	    {"control 5c: el verificador con un traductor que graba otro dato", {.verifica = true, .control_t_dato = true}},
	    {"control 5c: el verificador con un gancho/efecto distinto", {.verifica = true, .control_ganchos = true}}};
	// (modo 'a': solo el control de TSan; se detecta con -fsanitize=thread, no por las comparaciones)
	if (modo == 'a') {
		Opciones o;
		o.escribe_sin_atomico = true;
		const auto r          = Serie(base + 23, total, true, o);
		Imprime("control TSan: escritura del handle sin atomico (B1 original)", r, 0);
		return 0;
	}
	if (modo != 'n')
		for (const auto& c: controles) {
			const auto t0 = std::chrono::steady_clock::now();
			const auto r  = Serie(base + 17, std::max<uint64_t>(total * 3 / 5, 60000), true, c.op);
			Imprime(c.nombre, r, std::chrono::duration<double>(std::chrono::steady_clock::now() - t0).count());
			const bool det = r.Fallos() != 0;
			std::printf("  -> %s\n", det ? "DETECTADO" : "NO DETECTADO");
			std::fflush(stdout);
			ok = ok && det;
		}
	std::printf("%s\n", ok ? "RESULTADO: OK" : "RESULTADO: FALLO");
	return ok ? 0 : 1;
}
