// (kyty-base-multihilo, paso 5-2) Grabacion T de una draw en el secundario del Lane del hilo (mt/grabacion.h, codigo
// real) frente a la grabacion SERIAL de hoy (copia literal de renderDraw.cpp / context.cpp / descriptors.cpp, abajo),
// las dos sobre el MISMO doble de Vulkan, que anota cada llamada con todos sus argumentos.
//
// Normalizacion (lo unico que no se compara tal cual): un set de descriptores se compara por su CONTENIDO (lo escrito
// con vkUpdateDescriptorSets), y un DescriptorBufferInfo que apunta a un anillo de subida por los BYTES que hay alli
// (el serial sube al anillo del hilo de render; T, al de su hilo). Todo lo demas (handles, desplazamientos, estados,
// pases, la draw) se compara tal cual.
//
// Por segmento (secundario): la union aplica los efectos previos (transiciones de los usos, con su acceso) en el
// primario; la referencia R es la ruta serial de esas mismas draws desde ese estado, con el pase cerrado al empezar y al
// acabar (el orquestador cierra el pase del primario antes de Pools::Execute). Se exige: R sin ninguna barrera (todo lo
// que en serie pediria una barrera dentro del segmento lo corta T) y S == R. Ademas, de punta a punta: un modelo de GPU
// (contenido de cada imagen: limpiezas, cargas y cada draw con lo que muestrea) da lo mismo en el primario multihilo
// (efectos + secundarios + draws cortadas en serie) que en la ruta serial entera; mismos layouts finales; misma secuencia
// de ganchos de inicio de pase. Al completar la GPU cada entrega, el secundario se vuelve a normalizar: el anillo y los
// sets en vuelo no pueden haber cambiado (ni pools reiniciados).
// (revision I1) El plan de layouts lleva rol y acceso; la union transita cada uso con layout + acceso (como
// GrabacionKyty::Ejecuta con Union::transita), aunque el layout coincida. El modelo de GPU apunta los RIESGOS (una draw
// que muestrea una vista escrita sin una barrera de su imagen despues): la lista tiene que ser la de la serie. Las
// imagenes de color con `general` se muestrean en GENERAL (force_general), el mismo layout que como adjunto.
// Controles (error metido a proposito; todos deben detectarse): una barrera grabada en el secundario; el set de otra
// draw ligado; el anillo compartido entre hilos; (extra) sin las reglas de peligros ni de rol/acceso; (extra) sin la
// regla de limpieza de la union; (extra) seguir un pase con limpieza; (I1) la union transita solo si cambia el layout
// (escritura en un segmento y muestreo en el siguiente sin barrera).
//   g++ -std=c++20 -O2 -pthread -DFMT_HEADER_ONLY -DKYTY_PLATFORM_LINUX -I src -I <gen> -I <3rd>/fmt/include
//       -I <3rd>/Vulkan-Headers/include tests/GrabacionMtSim.cpp -o /tmp/grabsim && /tmp/grabsim 1000000 3
#include "graphics/guest_gpu/mt/grabacion.h"
#include "graphics/guest_gpu/mt/sondeo.h"

#include <algorithm>
#include <array>
#include <atomic>
#include <chrono>
#include <cinttypes>
#include <condition_variable>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <deque>
#include <memory>
#include <mutex>
#include <random>
#include <thread>
#include <unordered_map>
#include <vector>

using namespace Libs::Graphics;
namespace G = Mt::Grabacion;
using Mt::Trad::Motivo;

namespace {

// ================================================================================== handles del doble
template <class H>
H Hd(uint64_t id) {
	return H(reinterpret_cast<typename H::CType>(static_cast<uintptr_t>(id)));
}
template <class H>
uint64_t Id(H h) {
	return static_cast<uint64_t>(reinterpret_cast<uintptr_t>(static_cast<typename H::CType>(h)));
}
constexpr uint64_t IdVista0 = 0x20000, IdPipe0 = 0x30000, IdLayout0 = 0x40000, IdSetLayout0 = 0x50000,
                   IdSampler0 = 0x60000, IdBufer0 = 0x10000, IdAnillo0 = 0xA0000, IdAnilloRender = 0xAFFFF;
constexpr uint64_t IdPool0 = 0x70000;

uint64_t Fnv(const void* p, size_t n, uint64_t h = 1469598103934665603ull) {
	const auto* b = static_cast<const uint8_t*>(p);
	for (size_t i = 0; i < n; ++i) h = (h ^ b[i]) * 1099511628211ull;
	return h;
}
uint64_t Mezcla(uint64_t a, uint64_t b) {
	a ^= b + 0x9e3779b97f4a7c15ull + (a << 6) + (a >> 2);
	a ^= a >> 31;
	a *= 0xbf58476d1ce4e5b9ull;
	return a ^ (a >> 29);
}

// ================================================================================== anillos (memoria)
struct MemAnillo {
	std::vector<uint8_t> mem;
};
// handle -> memoria (se registran antes de lanzar hilos; solo se leen despues)
std::unordered_map<uint64_t, MemAnillo*> g_anillos;
bool g_dbg = std::getenv("GRAB_DBG") != nullptr;

// ================================================================================== almacen de sets (doble de device)
enum Op : uint64_t {
	BVB = 1, PC, PDS, BDS, BIB, VP, SC, LW, BC, DTE, DWE, DCO, DBE, DB, SCM, SWM, SR, CWE, FL, BP, BR, ER, DR, DI, BAR,
	BAR2
};

void CodificaEscritura(const vk::WriteDescriptorSet& w, std::vector<uint64_t>& out) {
	out.push_back(w.dstBinding);
	out.push_back(w.dstArrayElement);
	out.push_back(static_cast<uint64_t>(w.descriptorType));
	out.push_back(w.descriptorCount);
	out.push_back(w.pBufferInfo != nullptr ? 0 : (w.pImageInfo != nullptr ? 1 : 2));
	for (uint32_t i = 0; i < w.descriptorCount; ++i) {
		if (w.pBufferInfo != nullptr) {
			out.push_back(Id(w.pBufferInfo[i].buffer));
			out.push_back(w.pBufferInfo[i].offset);
			out.push_back(w.pBufferInfo[i].range);
		} else if (w.pImageInfo != nullptr) {
			out.push_back(Id(w.pImageInfo[i].sampler));
			out.push_back(Id(w.pImageInfo[i].imageView));
			out.push_back(static_cast<uint64_t>(w.pImageInfo[i].imageLayout));
		}
	}
}

struct Almacen {
	std::mutex                                              m;
	std::unordered_map<uint64_t, std::vector<uint64_t>>     sets; // set -> escrituras codificadas
	void Nuevo(uint64_t id) {
		std::lock_guard l(m);
		sets[id].clear();
	}
	void Libera(uint64_t id) {
		std::lock_guard l(m);
		sets.erase(id);
	}
	void Escribe(uint64_t id, const vk::WriteDescriptorSet& w) {
		std::lock_guard l(m);
		auto& v = sets[id];
		v.push_back(0xE5C);
		CodificaEscritura(w, v);
	}
	bool Lee(uint64_t id, std::vector<uint64_t>& out) {
		std::lock_guard l(m);
		const auto it = sets.find(id);
		if (it == sets.end()) return false;
		out = it->second;
		return true;
	}
};
Almacen g_almacen;

// ================================================================================== el doble de vk::CommandBuffer
using Traza = std::vector<uint64_t>; // [op, n, args...]*

struct FakeCmd {
	Traza* t = nullptr;
	void   Rec(Op op, std::initializer_list<uint64_t> a) const {
		t->push_back(op);
		t->push_back(a.size());
		t->insert(t->end(), a.begin(), a.end());
	}
	size_t Abre(Op op) const {
		t->push_back(op);
		t->push_back(0);
		return t->size();
	}
	void Cierra(size_t at) const { (*t)[at - 1] = t->size() - at; }
	template <class... D>
	void bindVertexBuffers(uint32_t first, uint32_t n, const vk::Buffer* b, const vk::DeviceSize* o, const D&...) const {
		const auto at = Abre(BVB);
		t->push_back(first);
		t->push_back(n);
		for (uint32_t i = 0; i < n; ++i) t->push_back(Id(b[i])), t->push_back(o[i]);
		Cierra(at);
	}
	template <class... D>
	void pushConstants(vk::PipelineLayout l, vk::ShaderStageFlags st, uint32_t off, uint32_t size, const void* d,
	                   const D&...) const {
		const auto at = Abre(PC);
		t->push_back(Id(l));
		t->push_back(static_cast<uint32_t>(st));
		t->push_back(off);
		t->push_back(size);
		for (uint32_t i = 0; i < size / 4; ++i) {
			uint32_t w;
			std::memcpy(&w, static_cast<const uint8_t*>(d) + i * 4, 4);
			t->push_back(w);
		}
		Cierra(at);
	}
	template <class... D>
	void pushDescriptorSetKHR(vk::PipelineBindPoint bp, vk::PipelineLayout l, uint32_t set, uint32_t n,
	                          const vk::WriteDescriptorSet* w, const D&...) const {
		const auto at = Abre(PDS);
		t->push_back(static_cast<uint64_t>(bp));
		t->push_back(Id(l));
		t->push_back(set);
		t->push_back(n);
		for (uint32_t i = 0; i < n; ++i) {
			t->push_back(0xE5C);
			CodificaEscritura(w[i], *t);
		}
		Cierra(at);
	}
	template <class... D>
	void bindDescriptorSets(vk::PipelineBindPoint bp, vk::PipelineLayout l, uint32_t first, uint32_t n,
	                        const vk::DescriptorSet* s, uint32_t dc, const uint32_t* dyn, const D&...) const {
		const auto at = Abre(BDS);
		t->push_back(static_cast<uint64_t>(bp));
		t->push_back(Id(l));
		t->push_back(first);
		t->push_back(n);
		for (uint32_t i = 0; i < n; ++i) t->push_back(Id(s[i]));
		t->push_back(dc);
		for (uint32_t i = 0; i < dc; ++i) t->push_back(dyn[i]);
		Cierra(at);
	}
	template <class... D>
	void bindIndexBuffer(vk::Buffer b, vk::DeviceSize o, vk::IndexType ty, const D&...) const {
		Rec(BIB, {Id(b), o, static_cast<uint64_t>(ty)});
	}
	template <class... D>
	void setViewportWithCount(uint32_t n, const vk::Viewport* v, const D&...) const {
		const auto at = Abre(VP);
		t->push_back(n);
		for (uint32_t i = 0; i < n; ++i) t->push_back(Fnv(&v[i], sizeof(vk::Viewport)));
		Cierra(at);
	}
	template <class... D>
	void setScissorWithCount(uint32_t n, const vk::Rect2D* v, const D&...) const {
		const auto at = Abre(SC);
		t->push_back(n);
		for (uint32_t i = 0; i < n; ++i) t->push_back(Fnv(&v[i], sizeof(vk::Rect2D)));
		Cierra(at);
	}
	static uint64_t F(float f) { return std::bit_cast<uint32_t>(f); }
	template <class... D>
	void setLineWidth(float w, const D&...) const { Rec(LW, {F(w)}); }
	template <class... D>
	void setBlendConstants(const float* c, const D&...) const { Rec(BC, {F(c[0]), F(c[1]), F(c[2]), F(c[3])}); }
	template <class... D>
	void setDepthTestEnable(vk::Bool32 b, const D&...) const { Rec(DTE, {b}); }
	template <class... D>
	void setDepthWriteEnable(vk::Bool32 b, const D&...) const { Rec(DWE, {b}); }
	template <class... D>
	void setDepthCompareOp(vk::CompareOp op, const D&...) const { Rec(DCO, {static_cast<uint64_t>(op)}); }
	template <class... D>
	void setDepthBiasEnable(vk::Bool32 b, const D&...) const { Rec(DBE, {b}); }
	template <class... D>
	void setDepthBias(float a, float b, float c, const D&...) const { Rec(DB, {F(a), F(b), F(c)}); }
	template <class... D>
	void setStencilCompareMask(vk::StencilFaceFlags f, uint32_t v, const D&...) const {
		Rec(SCM, {static_cast<uint32_t>(f), v});
	}
	template <class... D>
	void setStencilWriteMask(vk::StencilFaceFlags f, uint32_t v, const D&...) const {
		Rec(SWM, {static_cast<uint32_t>(f), v});
	}
	template <class... D>
	void setStencilReference(vk::StencilFaceFlags f, uint32_t v, const D&...) const {
		Rec(SR, {static_cast<uint32_t>(f), v});
	}
	template <class... D>
	void setColorWriteEnableEXT(uint32_t n, const vk::Bool32* v, const D&...) const {
		const auto at = Abre(CWE);
		t->push_back(n);
		for (uint32_t i = 0; i < n; ++i) t->push_back(v[i]);
		Cierra(at);
	}
	template <class... D>
	void setAttachmentFeedbackLoopEnableEXT(vk::ImageAspectFlags a, const D&...) const {
		Rec(FL, {static_cast<uint32_t>(a)});
	}
	template <class... D>
	void bindPipeline(vk::PipelineBindPoint bp, vk::Pipeline p, const D&...) const {
		Rec(BP, {static_cast<uint64_t>(bp), Id(p)});
	}
	static void Adj(const vk::RenderingAttachmentInfo* a, Traza& t) {
		if (a == nullptr) {
			t.push_back(0);
			return;
		}
		t.push_back(1);
		t.push_back(Id(a->imageView));
		t.push_back(static_cast<uint64_t>(a->imageLayout));
		t.push_back(static_cast<uint64_t>(a->resolveMode));
		t.push_back(static_cast<uint64_t>(a->loadOp));
		t.push_back(static_cast<uint64_t>(a->storeOp));
		t.push_back(Fnv(&a->clearValue, sizeof(a->clearValue)));
	}
	template <class... D>
	void beginRendering(const vk::RenderingInfo& r, const D&...) const {
		const auto at = Abre(BR);
		t->push_back(static_cast<uint32_t>(r.flags));
		t->push_back(Fnv(&r.renderArea, sizeof(r.renderArea)));
		t->push_back(r.layerCount);
		t->push_back(r.viewMask);
		t->push_back(r.colorAttachmentCount);
		for (uint32_t i = 0; i < r.colorAttachmentCount; ++i) Adj(&r.pColorAttachments[i], *t);
		Adj(r.pDepthAttachment, *t);
		Adj(r.pStencilAttachment, *t);
		t->push_back(r.pNext == nullptr ? 0 : 1);
		Cierra(at);
	}
	template <class... D>
	void endRendering(const D&...) const { Rec(ER, {}); }
	template <class... D>
	void draw(uint32_t a, uint32_t b, uint32_t c, uint32_t d, const D&...) const { Rec(DR, {a, b, c, d}); }
	template <class... D>
	void drawIndexed(uint32_t a, uint32_t b, uint32_t c, int32_t d, uint32_t e, const D&...) const {
		Rec(DI, {a, b, c, static_cast<uint64_t>(static_cast<uint32_t>(d)), e});
	}
	template <class... D>
	void drawIndirect(vk::Buffer b, uint64_t off, uint32_t n, uint32_t paso, const D&...) const {
		Rec(DR, {reinterpret_cast<uint64_t>(static_cast<VkBuffer>(b)), off, n, paso, 1});
	}
	template <class... D>
	void drawIndexedIndirect(vk::Buffer b, uint64_t off, uint32_t n, uint32_t paso, const D&...) const {
		Rec(DI, {reinterpret_cast<uint64_t>(static_cast<VkBuffer>(b)), off, n, paso, 1, 1});
	}
	template <class... A>
	void pipelineBarrier(const A&...) const { Rec(BAR, {}); }
	template <class... A>
	void pipelineBarrier2(const A&...) const { Rec(BAR2, {}); }
	// (revision I1) La barrera de Image::Transit: con las imagenes que cubre (el modelo de GPU mira la sincronizacion).
	void pipelineBarrier2(const vk::DependencyInfo& d) const {
		const auto at = Abre(BAR2);
		for (uint32_t i = 0; i < d.imageMemoryBarrierCount; ++i) t->push_back(Id(d.pImageMemoryBarriers[i].image));
		Cierra(at);
	}
};

// Normaliza una traza: sets -> contenido; infos de bufer en un anillo -> bytes. `vivo`: false si algun set ya no existe.
void NormEscrituras(const uint64_t*& p, uint64_t n_esc, std::vector<uint64_t>& out, bool& vivo) {
	for (uint64_t k = 0; k < n_esc; ++k) {
		out.push_back(*p++); // 0xE5C
		const uint64_t binding = *p++, elem = *p++, tipo = *p++, cuenta = *p++, clase = *p++;
		out.insert(out.end(), {binding, elem, tipo, cuenta, clase});
		for (uint64_t i = 0; i < cuenta; ++i) {
			if (clase == 0) {
				const uint64_t b = *p++, off = *p++, rango = *p++;
				const auto     it = g_anillos.find(b);
				if (it != g_anillos.end()) {
					const auto& m = it->second->mem;
					if (off + rango > m.size()) {
						vivo = false;
						out.push_back(0xBAD);
					} else {
						out.push_back(0xA1);
						out.push_back(Fnv(m.data() + off, rango));
						out.push_back(rango);
					}
				} else {
					out.insert(out.end(), {0xB0, b, off, rango});
				}
			} else if (clase == 1) {
				out.push_back(*p++);
				out.push_back(*p++);
				out.push_back(*p++);
			}
		}
	}
}
void NormSet(uint64_t set, std::vector<uint64_t>& out, bool& vivo) {
	std::vector<uint64_t> raw;
	if (!g_almacen.Lee(set, raw)) {
		vivo = false;
		out.push_back(0xDEAD);
		return;
	}
	const uint64_t* p   = raw.data();
	const uint64_t* end = raw.data() + raw.size();
	while (p < end) NormEscrituras(p, 1, out, vivo);
}
bool Normaliza(const Traza& t, std::vector<uint64_t>& out) {
	out.clear();
	bool vivo = true;
	for (size_t i = 0; i < t.size();) {
		const uint64_t op = t[i], n = t[i + 1];
		const uint64_t* a = t.data() + i + 2;
		out.push_back(op);
		if (op == PDS) {
			out.insert(out.end(), a, a + 4);
			const uint64_t* p = a + 4;
			NormEscrituras(p, a[3], out, vivo);
		} else if (op == BDS) {
			out.insert(out.end(), a, a + 4);
			for (uint64_t k = 0; k < a[3]; ++k) NormSet(a[4 + k], out, vivo);
			out.insert(out.end(), a + 4 + a[3], a + n);
		} else {
			out.insert(out.end(), a, a + n);
		}
		out.push_back(0xFFFF0000ull | op);
		i += 2 + n;
	}
	return vivo;
}
size_t Cuenta(const Traza& t, Op op) {
	size_t c = 0;
	for (size_t i = 0; i < t.size(); i += 2 + t[i + 1]) c += t[i] == op;
	return c;
}

// ================================================================================== doble de device de un hilo
struct FakeDev {
	using Pool      = vk::DescriptorPool;
	using Set       = vk::DescriptorSet;
	using SetLayout = vk::DescriptorSetLayout;
	uint32_t hilo = 0, cap = 64;
	struct PoolSt {
		uint32_t              usados = 0;
		std::vector<uint64_t> sets;
	};
	std::vector<PoolSt> pools;
	uint64_t            siguiente = 0;
	vk::Buffer          anillo    = nullptr;
	Pool                CreaPool() {
		pools.emplace_back();
		return Hd<Pool>(IdPool0 + (uint64_t {hilo} << 12) + pools.size());
	}
	PoolSt& De(Pool p) { return pools[Id(p) - IdPool0 - (uint64_t {hilo} << 12) - 1]; }
	bool    Asigna(Pool p, SetLayout, Set& out) {
		auto& s = De(p);
		if (s.usados >= cap) return false;
		++s.usados;
		const uint64_t id = (uint64_t {hilo + 1} << 40) | ++siguiente;
		s.sets.push_back(id);
		g_almacen.Nuevo(id);
		out = Hd<Set>(id);
		return true;
	}
	void Reinicia(Pool p) {
		auto& s = De(p);
		for (const auto id: s.sets) g_almacen.Libera(id);
		s.sets.clear();
		s.usados = 0;
	}
	void Escribe(uint32_t n, const vk::WriteDescriptorSet* w) {
		for (uint32_t i = 0; i < n; ++i) g_almacen.Escribe(Id(w[i].dstSet), w[i]);
	}
	[[nodiscard]] vk::Buffer AnilloHandle() const { return anillo; }
	void                     AnilloFlush(uint64_t, uint64_t) {}
};

// ================================================================================== COPIA LITERAL de la ruta serial
// (renderDraw.cpp: ResolvedDynamicState, EmitGraphicsDynamicParams, CommitVertexBuffers, CommitIndexBuffer,
// CommitGraphicsState, EmitDrawPrimitives; context.cpp: CommandBuffer::BeginRendering/EndRendering/ResumeRendering,
// DepthStoreOp/StencilStoreOp, SameRendering; descriptors.cpp: CommitBindings (transiciones + grabacion);
// image.cpp: Transit (EndRendering + barrera). Cambios: el doble en vez de vk::CommandBuffer; los ganchos de diagnostico
// (Tej*, LiveCounters, FrameGen) como un apunte del gancho; tipos de Kyty por sus campos usados.)
namespace Serial {

struct ResolvedDynamicState {
	static constexpr uint32_t ViewportSlots = 16; // std::size(HW::ScreenViewport {}.viewports)
	uint32_t                                viewport_count = 0;
	std::array<vk::Viewport, ViewportSlots> viewports {};
	std::array<vk::Rect2D, ViewportSlots>   scissors {};
	float                                   line_width = 1.0f;
	std::array<float, 4>                    blend_constants {};
	vk::Bool32                              depth_test = VK_FALSE, depth_write = VK_FALSE;
	vk::CompareOp                           depth_compare = vk::CompareOp::eNever;
	vk::Bool32                              depth_bias_enable = VK_FALSE;
	float                                   bias_constant = 0.0f, bias_clamp = 0.0f, bias_slope = 0.0f;
	bool                                    stencil = false;
	PipelineStencilDynamicState             stencil_front {}, stencil_back {};
	uint32_t                                color_count = 0;
	std::array<vk::Bool32, RENDER_COLOR_ATTACHMENTS_MAX> color_write {};
};

template<typename Dispatch>
static void EmitGraphicsDynamicParams(FakeCmd vk_buffer, const ResolvedDynamicState& state,
                                      ResolvedDynamicState* held, const Dispatch& dispatch) {
	const auto same = [](const auto& a, const auto& b) { return std::memcmp(&a, &b, sizeof(a)) == 0; };
	const bool all  = held == nullptr;
	const auto count = state.viewport_count;
	if (all || held->viewport_count != count ||
	    std::memcmp(held->viewports.data(), state.viewports.data(), count * sizeof(vk::Viewport)) != 0)
		vk_buffer.setViewportWithCount(count, state.viewports.data(), dispatch);
	if (all || held->viewport_count != count ||
	    std::memcmp(held->scissors.data(), state.scissors.data(), count * sizeof(vk::Rect2D)) != 0)
		vk_buffer.setScissorWithCount(count, state.scissors.data(), dispatch);
	if (all || !same(held->line_width, state.line_width)) vk_buffer.setLineWidth(state.line_width, dispatch);
	if (all || !same(held->blend_constants, state.blend_constants))
		vk_buffer.setBlendConstants(state.blend_constants.data(), dispatch);
	if (all || held->depth_test != state.depth_test) vk_buffer.setDepthTestEnable(state.depth_test, dispatch);
	if (all || held->depth_write != state.depth_write) vk_buffer.setDepthWriteEnable(state.depth_write, dispatch);
	if (all || held->depth_compare != state.depth_compare) vk_buffer.setDepthCompareOp(state.depth_compare, dispatch);
	if (all || held->depth_bias_enable != state.depth_bias_enable)
		vk_buffer.setDepthBiasEnable(state.depth_bias_enable, dispatch);
	// (The bias and the stencil values are recorded only where they apply: the held ones are the last recorded.)
	if (state.depth_bias_enable &&
	    (all || !held->depth_bias_enable || !same(held->bias_constant, state.bias_constant) ||
	     !same(held->bias_clamp, state.bias_clamp) || !same(held->bias_slope, state.bias_slope)))
		vk_buffer.setDepthBias(state.bias_constant, state.bias_clamp, state.bias_slope, dispatch);
	if (state.stencil) {
		const bool known = !all && held->stencil;
		const auto face  = [&](vk::StencilFaceFlagBits bits, const PipelineStencilDynamicState& value,
		                      const PipelineStencilDynamicState& before) {
			if (!known || before.compareMask != value.compareMask)
				vk_buffer.setStencilCompareMask(bits, value.compareMask, dispatch);
			if (!known || before.writeMask != value.writeMask) vk_buffer.setStencilWriteMask(bits, value.writeMask, dispatch);
			if (!known || before.reference != value.reference) vk_buffer.setStencilReference(bits, value.reference, dispatch);
		};
		face(vk::StencilFaceFlagBits::eFront, state.stencil_front, all ? state.stencil_front : held->stencil_front);
		face(vk::StencilFaceFlagBits::eBack, state.stencil_back, all ? state.stencil_back : held->stencil_back);
	}
#if defined(__APPLE__)
	// MoltenVK has no VK_EXT_color_write_enable; the pipeline is created without the
	// eColorWriteEnableEXT dynamic state and relies on the static colorWriteMask instead.
#else
	if (state.color_count != 0 &&
	    (all || held->color_count != state.color_count ||
	     std::memcmp(held->color_write.data(), state.color_write.data(), state.color_count * sizeof(vk::Bool32)) != 0))
		vk_buffer.setColorWriteEnableEXT(state.color_count, state.color_write.data(), dispatch);
#endif
	if (held == nullptr) return;
	// What the buffer holds now: the values recorded, the earlier ones of what this state does not record.
	const auto before = *held;
	*held             = state;
	if (!state.depth_bias_enable) {
		held->bias_constant = before.bias_constant;
		held->bias_clamp    = before.bias_clamp;
		held->bias_slope    = before.bias_slope;
		// (The bias values are known only once a state with the bias enabled recorded them.)
		held->depth_bias_enable = VK_FALSE;
	}
	if (!state.stencil) {
		held->stencil       = before.stencil;
		held->stencil_front = before.stencil_front;
		held->stencil_back  = before.stencil_back;
	}
	if (state.color_count == 0) {
		held->color_count = before.color_count;
		held->color_write = before.color_write;
	}
}

[[gnu::noinline]] static vk::AttachmentStoreOp DepthStoreOp(vk::ImageLayout layout) {
	switch (layout) {
		case vk::ImageLayout::eDepthStencilReadOnlyOptimal:
		case vk::ImageLayout::eDepthReadOnlyStencilAttachmentOptimal:
		case vk::ImageLayout::eDepthReadOnlyOptimal: return vk::AttachmentStoreOp::eNone;
		default: return vk::AttachmentStoreOp::eStore;
	}
}
[[gnu::noinline]] static vk::AttachmentStoreOp StencilStoreOp(vk::ImageLayout layout) {
	switch (layout) {
		case vk::ImageLayout::eDepthStencilReadOnlyOptimal:
		case vk::ImageLayout::eDepthAttachmentStencilReadOnlyOptimal:
		case vk::ImageLayout::eStencilReadOnlyOptimal: return vk::AttachmentStoreOp::eNone;
		default: return vk::AttachmentStoreOp::eStore;
	}
}

static bool SameRendering(const RenderState& a, const RenderState& b) {
	if (a.num_color_attachments != b.num_color_attachments || a.width != b.width || a.height != b.height ||
	    a.num_layers != b.num_layers || !(a.depth_stencil_attachment == b.depth_stencil_attachment))
		return false;
	for (uint32_t i = 0; i < a.num_color_attachments; i++)
		if (!(a.color_attachments[i] == b.color_attachments[i])) return false;
	return true;
}

// CommandBuffer (solo el estado del pase) y CommandScheduler.
struct CommandBuffer {
	FakeCmd                    m_buffer;
	mutable bool               m_rendering = false;
	mutable RenderState        m_render_state {};
	std::vector<RenderState>*  ganchos = nullptr; // FrameGen::OnBeginRendering(state)
	[[nodiscard]] FakeCmd Handle() const { return m_buffer; }

	void BeginRendering(const RenderState& state) const {
		if (state.width == 0 || state.height == 0 || state.num_layers == 0 ||
		    state.num_color_attachments > RENDER_COLOR_ATTACHMENTS_MAX)
			std::abort();
		if (m_rendering && SameRendering(m_render_state, state)) {
			return;
		}
		EndRendering();
		// FSR 3 frame generation: the image before the HUD (a pass into the flip image, frame-gen.h).
		if (ganchos != nullptr) ganchos->push_back(state); // FrameGen::OnBeginRendering(const_cast<CommandBuffer&>(*this), state);

		std::array<vk::RenderingAttachmentInfo, RENDER_COLOR_ATTACHMENTS_MAX> colors {};
		for (uint32_t i = 0; i < state.num_color_attachments; i++) {
			const auto& attachment = state.color_attachments[i];
			colors[i].imageView    = attachment.image_view;
			colors[i].imageLayout  = attachment.image_layout;
			colors[i].loadOp =
			    attachment.is_clear ? vk::AttachmentLoadOp::eClear : vk::AttachmentLoadOp::eLoad;
			colors[i].storeOp                 = vk::AttachmentStoreOp::eStore;
			colors[i].clearValue.color.uint32 = attachment.clear_value;
		}

		const auto&                 depth_stencil = state.depth_stencil_attachment;
		vk::RenderingAttachmentInfo depth {};
		depth.imageView   = depth_stencil.image_view;
		depth.imageLayout = depth_stencil.image_layout;
		depth.loadOp =
		    depth_stencil.depth_clear ? vk::AttachmentLoadOp::eClear : vk::AttachmentLoadOp::eLoad;
		depth.storeOp                       = DepthStoreOp(depth_stencil.image_layout);
		depth.clearValue.depthStencil.depth = std::bit_cast<float>(depth_stencil.clear_value[0]);

		vk::RenderingAttachmentInfo stencil {};
		stencil.imageView   = depth_stencil.image_view;
		stencil.imageLayout = depth_stencil.image_layout;
		stencil.loadOp =
		    depth_stencil.stencil_clear ? vk::AttachmentLoadOp::eClear : vk::AttachmentLoadOp::eLoad;
		stencil.storeOp                         = StencilStoreOp(depth_stencil.image_layout);
		stencil.clearValue.depthStencil.stencil = depth_stencil.clear_value[1];

		vk::RenderingInfo rendering {};
		rendering.renderArea.extent    = vk::Extent2D {state.width, state.height};
		rendering.layerCount           = state.num_layers;
		rendering.colorAttachmentCount = state.num_color_attachments;
		rendering.pColorAttachments    = colors.data();
		rendering.pDepthAttachment     = depth_stencil.has_depth ? &depth : nullptr;
		rendering.pStencilAttachment   = depth_stencil.has_stencil ? &stencil : nullptr;
		Handle().beginRendering(rendering);
		m_render_state = state;
		m_rendering    = true;
	}
	void EndRendering() const {
		if (!m_rendering) {
			return;
		}
		Handle().endRendering();
		m_rendering    = false;
		m_render_state = {};
	}
	void ResumeRendering(const RenderState& state) const {
		RenderState load = state;
		for (uint32_t i = 0; i < load.num_color_attachments; i++) {
			load.color_attachments[i].is_clear = false;
		}
		load.depth_stencil_attachment.depth_clear   = false;
		load.depth_stencil_attachment.stencil_clear = false;
		BeginRendering(load);
		m_render_state = state;
	}
};

// Image (su estado de barreras) e Image::Transit (image.cpp: si cambia algo, EndRendering y la barrera).
struct Image {
	vk::ImageLayout  layout = vk::ImageLayout::eUndefined;
	vk::AccessFlags2 access {};
	bool             depth = false;
	uint64_t         vista = 0; // (el doble: la barrera de imagen lleva su VkImage = su vista)
	void Transit(vk::ImageLayout destination_layout, vk::AccessFlags2 destination_access, const CommandBuffer& scheduler) {
		if (layout == destination_layout && access == destination_access) return;
		scheduler.EndRendering();
		vk::ImageMemoryBarrier2 barrier {}; // (GetBarriers: una barrera de ESTA imagen)
		barrier.image = Hd<vk::Image>(vista);
		vk::DependencyInfo dependency {};
		dependency.imageMemoryBarrierCount = 1;
		dependency.pImageMemoryBarriers    = &barrier;
		scheduler.Handle().pipelineBarrier2(dependency);
		layout = destination_layout;
		access = destination_access;
	}
};

struct PreparedVertexBuffers {
	static constexpr uint32_t MaxBuffers = 32;
	std::array<vk::Buffer, MaxBuffers>     buffers {};
	std::array<vk::DeviceSize, MaxBuffers> offsets {};
	uint32_t                               count = 0;
};
struct PreparedIndexBuffer {
	vk::Buffer     buffer = nullptr;
	vk::DeviceSize offset = 0;
	vk::IndexType  type   = vk::IndexType::eUint16;
};
static void CommitVertexBuffers(FakeCmd            vk_buffer,
                                const PreparedVertexBuffers& prepared) {
	for (uint32_t i = 0; i < prepared.count; i++) {
		if (prepared.buffers[i] == nullptr) std::abort(); // EXIT_IF
	}
	if (prepared.count != 0) {
		vk_buffer.bindVertexBuffers(0, prepared.count, prepared.buffers.data(),
		                            prepared.offsets.data());
	}
}
static void CommitIndexBuffer(FakeCmd vk_buffer, const PreparedIndexBuffer& prepared) {
	if (prepared.buffer == nullptr) {
		return;
	}
	vk_buffer.bindIndexBuffer(prepared.buffer, prepared.offset, prepared.type);
}

enum class PrimitiveType { kTriList, kRectListLegacy, kQuadListLegacy };
struct DrawCallInfo {
	uint32_t index_count = 0, instance_count = 0;
};
struct DrawEmitInfo {
	bool     indexed       = false;
	int32_t  vertex_offset = 0;
	uint32_t first_vertex = 0, first_instance = 0;
	// (paso 3b-2) TryGpuIndirectDraw: los argumentos los lee la GPU (renderDraw.cpp emit_draw)
	uint64_t gpu_args = 0, args_buf = 0, args_off = 0;
	uint32_t gpu_args_count = 0, gpu_args_stride = 0;
};
static void EmitDrawPrimitives(PrimitiveType prim, FakeCmd vk_buffer,
                               int buffers_num, const DrawCallInfo& draw,
                               const DrawEmitInfo& emit) {
	if (emit.gpu_args != 0) { // (emit_draw: antes que el tipo de primitiva)
		if (emit.indexed)
			vk_buffer.drawIndexedIndirect(vk::Buffer(reinterpret_cast<VkBuffer>(emit.args_buf)), emit.args_off, emit.gpu_args_count, emit.gpu_args_stride);
		else
			vk_buffer.drawIndirect(vk::Buffer(reinterpret_cast<VkBuffer>(emit.args_buf)), emit.args_off, emit.gpu_args_count, emit.gpu_args_stride);
		return;
	}
	switch (prim) {
		case PrimitiveType::kTriList:
			if (emit.indexed) {
				vk_buffer.drawIndexed(draw.index_count, draw.instance_count, 0, emit.vertex_offset,
				                      emit.first_instance);
			} else {
				vk_buffer.draw(draw.index_count, draw.instance_count, emit.first_vertex,
				               emit.first_instance);
			}
			break;
		case PrimitiveType::kRectListLegacy:
			if (emit.indexed) {
				std::abort(); // EXIT("unknown primitive type")
			}
			// Sarah
			if (!(draw.index_count == 3 && buffers_num == 0)) std::abort(); // EXIT_NOT_IMPLEMENTED
			vk_buffer.draw(4, draw.instance_count, emit.first_vertex, emit.first_instance);
			break;
		case PrimitiveType::kQuadListLegacy:
			if ((draw.index_count & 0x3u) != 0) std::abort(); // EXIT_NOT_IMPLEMENTED
			for (uint32_t i = 0; i < draw.index_count; i += 4) {
				if (emit.indexed) {
					vk_buffer.drawIndexed(4, draw.instance_count, i, emit.vertex_offset,
					                      emit.first_instance);
				} else {
					vk_buffer.draw(4, draw.instance_count, i + emit.first_vertex,
					               emit.first_instance);
				}
			}
			break;
	}
}

} // namespace Serial

// ================================================================================== mundo y draws
constexpr uint32_t NColor = 24, NProf = 8, NImg = NColor + NProf, NBufer = 64, NPipe = 48, NLayout = 6, NSampler = 8;

struct Mundo {
	std::array<bool, NImg + 1>       general {}; // color con is_bound -> GENERAL
	bool                             feedback_ext = false;
};

struct DescW {
	uint8_t                 clase   = 0; // 0 bufer estatico, 1 copia al anillo, 2 imagen, 3 sampler
	uint32_t                binding = 0;
	uint32_t                cuenta  = 1;
	std::array<uint32_t, 2> ref {};      // bufer / indice de copia / indice de textura / sampler
	std::array<uint32_t, 2> off {}, rango {};
};

struct DrawS {
	RenderState                        pase {};
	std::array<uint32_t, 8>            col_img {};
	uint32_t                           prof_img = 0;
	std::vector<uint32_t>              tex; // imagenes muestreadas (program.info.images)
	Serial::PreparedVertexBuffers      vb;
	Serial::PreparedIndexBuffer        ib;
	bool                               push_desc = false;
	uint32_t                           layout = 0, pipe = 0;
	std::vector<DescW>                 desc;
	std::vector<std::vector<uint8_t>>  copias;
	bool                               hay_push = false;
	vk::ShaderStageFlags               push_stages {};
	std::array<uint32_t, 32>           push {};
	Serial::ResolvedDynamicState       din {};
	Serial::PrimitiveType              prim = Serial::PrimitiveType::kTriList;
	Serial::DrawCallInfo               dc {};
	Serial::DrawEmitInfo               em {};
	int                                buffers_num = 0;
};

vk::ImageLayout LayoutColor(const Mundo& w, uint32_t img) {
	return w.general[img] ? vk::ImageLayout::eGeneral : vk::ImageLayout::eColorAttachmentOptimal;
}
bool EsProf(uint32_t img) { return img > NColor; }
// (revision I1) Una imagen de color con force_general (aqui: las de `general`) se muestrea en GENERAL, el MISMO layout que
// como adjunto (descriptors.cpp: force_general && !IsDepth -> Transit(GENERAL, eShaderRead)): adjunto escrito en un
// segmento y muestreado en el siguiente con el mismo layout; la serie pone la barrera por el cambio de acceso.
vk::ImageLayout LayoutMuestreo(const Mundo& w, uint32_t img) {
	if (!EsProf(img) && w.general[img]) return vk::ImageLayout::eGeneral;
	return EsProf(img) ? vk::ImageLayout::eDepthStencilReadOnlyOptimal : vk::ImageLayout::eShaderReadOnlyOptimal;
}
constexpr vk::AccessFlags2 AccColor = vk::AccessFlagBits2::eColorAttachmentRead | vk::AccessFlagBits2::eColorAttachmentWrite;
constexpr vk::AccessFlags2 AccProf =
    vk::AccessFlagBits2::eDepthStencilAttachmentRead | vk::AccessFlagBits2::eDepthStencilAttachmentWrite;
constexpr vk::AccessFlags2 AccMuestreo = vk::AccessFlagBits2::eShaderRead;

// Genera los draws de un caso.
struct Generador {
	std::mt19937_64 r;
	Mundo&          w;
	RenderState     pase {};
	std::array<uint32_t, 8> col {};
	uint32_t        prof = 0;
	bool            hay_pase = false;
	explicit Generador(uint64_t s, Mundo& m): r(s), w(m) {}
	uint32_t U(uint32_t n) { return static_cast<uint32_t>(r() % n); }
	bool     P(uint32_t pct) { return U(100) < pct; }

	void NuevoPase() {
		pase              = RenderState {};
		const uint32_t nc = U(4); // 0..3 colores
		std::array<bool, NImg + 1> usado {};
		for (uint32_t i = 0; i < nc; ++i) {
			uint32_t img = 1 + U(NColor);
			while (usado[img]) img = 1 + U(NColor);
			usado[img]                        = true;
			col[i]                            = img;
			auto& a                           = pase.color_attachments[i];
			a.image_view                      = Hd<vk::ImageView>(IdVista0 + img);
			a.image_layout                    = LayoutColor(w, img);
			a.is_clear                        = P(8);
			a.clear_value                     = {U(4), U(4), 0, 1};
		}
		pase.num_color_attachments = nc;
		prof                       = (nc == 0 || P(60)) ? NColor + 1 + U(NProf) : 0;
		if (prof != 0) {
			auto&                    d = pase.depth_stencil_attachment;
			static constexpr vk::ImageLayout lays[] = {
			    vk::ImageLayout::eDepthStencilAttachmentOptimal, vk::ImageLayout::eDepthStencilAttachmentOptimal,
			    vk::ImageLayout::eDepthStencilReadOnlyOptimal, vk::ImageLayout::eDepthReadOnlyStencilAttachmentOptimal,
			    vk::ImageLayout::eGeneral, vk::ImageLayout::eAttachmentFeedbackLoopOptimalEXT};
			d.image_view   = Hd<vk::ImageView>(IdVista0 + prof);
			d.image_layout = lays[U(w.feedback_ext ? 6 : 5)];
			d.has_depth    = true;
			d.has_stencil  = P(50);
			d.depth_clear  = P(25);
			d.stencil_clear = d.has_stencil && P(10);
			d.clear_value  = {std::bit_cast<uint32_t>(1.0f), U(256), 0, 0};
		}
		pase.width      = 64 + U(4) * 64;
		pase.height     = 64 + U(4) * 64;
		pase.num_layers = 1 + U(2);
		hay_pase        = true;
	}

	DrawS Draw() {
		DrawS d;
		if (!hay_pase || P(10)) NuevoPase();
		else if (P(35)) { // el mismo pase sin limpiezas (lo normal tras la draw que limpia)
			for (uint32_t i = 0; i < pase.num_color_attachments; ++i) pase.color_attachments[i].is_clear = false;
			pase.depth_stencil_attachment.depth_clear   = false;
			pase.depth_stencil_attachment.stencil_clear = false;
		}
		d.pase     = pase;
		d.col_img  = col;
		d.prof_img = prof;
		// texturas: normalmente ajenas al pase; a veces la del pase (peligro) o una reciente
		const uint32_t nt = U(4);
		for (uint32_t i = 0; i < nt; ++i) {
			uint32_t img = 1 + U(NImg);
			if (P(4) && pase.num_color_attachments > 0) img = col[U(pase.num_color_attachments)];
			if (P(3) && prof != 0) img = prof;
			if (std::find(d.tex.begin(), d.tex.end(), img) != d.tex.end()) continue;
			// (la ruta serial sale con EXIT si se muestrea un aspecto escribible del propio destino de profundidad)
			if (img == prof) {
				const auto l = pase.depth_stencil_attachment.image_layout;
				if (l != vk::ImageLayout::eDepthStencilReadOnlyOptimal && l != vk::ImageLayout::eGeneral &&
				    l != vk::ImageLayout::eAttachmentFeedbackLoopOptimalEXT)
					continue;
			}
			d.tex.push_back(img);
		}
		// vertices / indices
		d.vb.count = U(5);
		for (uint32_t i = 0; i < d.vb.count; ++i) {
			d.vb.buffers[i] = Hd<vk::Buffer>(IdBufer0 + 1 + U(NBufer));
			d.vb.offsets[i] = U(16) * 256;
		}
		const bool indexada = P(60);
		if (indexada) d.ib = {Hd<vk::Buffer>(IdBufer0 + 1 + U(NBufer)), U(16) * 64, P(50) ? vk::IndexType::eUint16 : vk::IndexType::eUint32};
		// pipeline y descriptores
		d.pipe      = U(NPipe);
		d.layout    = d.pipe % NLayout;
		d.push_desc = (d.pipe % 3) == 0;
		uint32_t b  = 0;
		const uint32_t nbuf = U(3), ncop = U(3), nsamp = U(2);
		for (uint32_t i = 0; i < nbuf; ++i) {
			DescW e;
			e.clase = 0, e.binding = b++, e.cuenta = 1 + U(2);
			for (uint32_t k = 0; k < e.cuenta; ++k) e.ref[k] = 1 + U(NBufer), e.off[k] = U(64) * 256, e.rango[k] = 16 + U(64) * 16;
			d.desc.push_back(e);
		}
		for (uint32_t i = 0; i < ncop; ++i) {
			DescW e;
			e.clase = 1, e.binding = b++, e.cuenta = 1;
			e.ref[0] = static_cast<uint32_t>(d.copias.size());
			std::vector<uint8_t> bytes(16 * (1 + U(48)));
			for (auto& x: bytes) x = static_cast<uint8_t>(r());
			d.copias.push_back(std::move(bytes));
			d.desc.push_back(e);
		}
		for (uint32_t i = 0; i < d.tex.size();) { // cada textura en una escritura (1 o 2 por escritura)
			DescW e;
			e.clase = 2, e.binding = b++;
			e.cuenta = (i + 1 < d.tex.size() && P(50)) ? 2 : 1;
			for (uint32_t k = 0; k < e.cuenta; ++k) e.ref[k] = i + k;
			i += e.cuenta;
			d.desc.push_back(e);
		}
		for (uint32_t i = 0; i < nsamp; ++i) {
			DescW e;
			e.clase = 3, e.binding = b++, e.cuenta = 1, e.ref[0] = 1 + U(NSampler);
			d.desc.push_back(e);
		}
		d.hay_push = P(50);
		if (d.hay_push) {
			d.push_stages = vk::ShaderStageFlagBits::eVertex | vk::ShaderStageFlagBits::eFragment;
			for (auto& x: d.push) x = static_cast<uint32_t>(r());
		}
		// estado dinamico
		auto& s          = d.din;
		s.viewport_count = P(80) ? 1 : 16;
		for (uint32_t i = 0; i < s.viewport_count; ++i) {
			s.viewports[i] = vk::Viewport {0.0f, 0.0f, static_cast<float>(1 + U(4) * 64), static_cast<float>(1 + U(4) * 64), 0.0f, 1.0f};
			s.scissors[i]  = vk::Rect2D {vk::Offset2D {0, 0}, vk::Extent2D {U(512), U(512)}};
		}
		s.blend_constants   = {static_cast<float>(U(3)), 0.5f, 0.0f, 1.0f};
		s.depth_test        = P(60);
		s.depth_write       = P(40);
		s.depth_compare     = static_cast<vk::CompareOp>(U(8));
		s.depth_bias_enable = P(20);
		if (s.depth_bias_enable) s.bias_constant = static_cast<float>(U(100)), s.bias_slope = 1.5f;
		s.stencil = P(25);
		if (s.stencil) s.stencil_front = {U(256), U(256), U(256)}, s.stencil_back = {U(256), U(256), U(256)};
		s.color_count = pase.num_color_attachments;
		for (uint32_t i = 0; i < s.color_count; ++i) s.color_write[i] = P(90);
		// emision
		const uint32_t pk = U(100);
		if (pk < 4 && !indexada) {
			d.prim = Serial::PrimitiveType::kRectListLegacy, d.dc.index_count = 3, d.buffers_num = 0, d.vb.count = 0;
		} else if (pk < 8) {
			d.prim = Serial::PrimitiveType::kQuadListLegacy, d.dc.index_count = 4 * (1 + U(4));
		} else {
			d.dc.index_count = 1 + U(3000);
			if (U(4) == 0) { // (indirecta con argumentos en la GPU)
				d.em.gpu_args        = 0x10000 + U(4096) * 4;
				d.em.args_buf        = 0x5000 + U(16);
				d.em.args_off        = U(64) * 4;
				d.em.gpu_args_count  = 1 + U(4);
				d.em.gpu_args_stride = (indexada ? 20 : 16) + U(3) * 4;
			}
		}
		d.dc.instance_count = 1 + U(3);
		d.em.indexed        = indexada;
		d.em.vertex_offset  = static_cast<int32_t>(U(1000)) - 100;
		d.em.first_vertex   = U(100);
		d.em.first_instance = U(4);
		if (!indexada) d.ib = {};
		return d;
	}
};

// ---------------------------------------------------------------------------------- ruta serial de una draw
struct HeapSerial { // DescriptorHeap + anillo de subida del hilo de render (NativeUpload)
	uint64_t   siguiente = 0;
	MemAnillo* anillo    = nullptr;
	uint64_t   cabeza    = 0;
	std::vector<uint64_t> sets; // (para liberarlos del almacen al acabar)
};

void SerialDraw(const Mundo& w, const DrawS& d, Serial::CommandBuffer& buffer, std::vector<Serial::Image>& imgs,
                HeapSerial& heap) {
	using namespace Serial;
	const auto vk_buffer = buffer.Handle();
	// AcquireRenderTargets: las transiciones de los destinos.
	for (uint32_t i = 0; i < d.pase.num_color_attachments; ++i)
		imgs[d.col_img[i]].Transit(d.pase.color_attachments[i].image_layout, AccColor, buffer);
	if (d.prof_img != 0) imgs[d.prof_img].Transit(d.pase.depth_stencil_attachment.image_layout, AccProf, buffer);
	// (PrepareBindingsInto: NativeUpload al anillo del hilo de render)
	std::vector<vk::DescriptorBufferInfo> subidas;
	for (const auto& c: d.copias) {
		uint64_t off = (heap.cabeza + 255) & ~uint64_t {255};
		if (off + c.size() > heap.anillo->mem.size()) off = 0;
		std::memcpy(heap.anillo->mem.data() + off, c.data(), c.size());
		heap.cabeza = off + c.size();
		subidas.push_back({Hd<vk::Buffer>(IdAnilloRender), off, c.size()});
	}
	CommitVertexBuffers(vk_buffer, d.vb);
	// CommitBindings: transiciones de las texturas (binding.layout = la del estado), luego push/descriptores.
	std::vector<vk::ImageLayout> layout_tex(d.tex.size());
	for (size_t i = 0; i < d.tex.size(); ++i) {
		auto&      image     = imgs[d.tex[i]];
		const bool is_target = std::find(d.col_img.begin(), d.col_img.begin() + d.pase.num_color_attachments, d.tex[i]) !=
		                           d.col_img.begin() + d.pase.num_color_attachments ||
		                       d.tex[i] == d.prof_img;
		if (is_target) {
			const auto layout = image.layout; // attachment_layout
			image.Transit(layout, (EsProf(d.tex[i]) ? AccProf : AccColor) | vk::AccessFlagBits2::eShaderRead, buffer);
		} else if (w.general[d.tex[i]] && !EsProf(d.tex[i])) { // (force_general && !IsDepth)
			image.Transit(vk::ImageLayout::eGeneral, vk::AccessFlagBits2::eShaderRead, buffer);
		} else {
			image.Transit(EsProf(d.tex[i]) ? vk::ImageLayout::eDepthStencilReadOnlyOptimal
			                               : vk::ImageLayout::eShaderReadOnlyOptimal,
			              vk::AccessFlagBits2::eShaderRead, buffer);
		}
		layout_tex[i] = image.layout;
	}
	std::vector<vk::DescriptorBufferInfo> m_descriptor_buffers;
	std::vector<vk::DescriptorImageInfo>  m_descriptor_images;
	std::vector<vk::WriteDescriptorSet>   m_descriptor_writes;
	m_descriptor_buffers.reserve(256);
	m_descriptor_images.reserve(256);
	for (const auto& e: d.desc) { // (AppendNativeWrites)
		vk::WriteDescriptorSet write {};
		write.dstBinding        = e.binding;
		write.descriptorCount   = e.cuenta;
		const auto buffer_start = m_descriptor_buffers.size();
		const auto image_start  = m_descriptor_images.size();
		for (uint32_t k = 0; k < e.cuenta; ++k) {
			if (e.clase == 0) {
				write.descriptorType = vk::DescriptorType::eStorageBuffer;
				m_descriptor_buffers.push_back({Hd<vk::Buffer>(IdBufer0 + e.ref[k]), e.off[k], e.rango[k]});
			} else if (e.clase == 1) {
				write.descriptorType = vk::DescriptorType::eStorageBuffer;
				m_descriptor_buffers.push_back(subidas[e.ref[k]]);
			} else if (e.clase == 2) {
				write.descriptorType = vk::DescriptorType::eSampledImage;
				m_descriptor_images.push_back({nullptr, Hd<vk::ImageView>(IdVista0 + d.tex[e.ref[k]]), layout_tex[e.ref[k]]});
			} else {
				write.descriptorType = vk::DescriptorType::eSampler;
				m_descriptor_images.push_back({Hd<vk::Sampler>(IdSampler0 + e.ref[k]), nullptr, vk::ImageLayout::eUndefined});
			}
		}
		if (m_descriptor_buffers.size() != buffer_start) write.pBufferInfo = m_descriptor_buffers.data() + buffer_start;
		if (m_descriptor_images.size() != image_start) write.pImageInfo = m_descriptor_images.data() + image_start;
		m_descriptor_writes.push_back(write);
	}
	const auto pipeline_layout = Hd<vk::PipelineLayout>(IdLayout0 + d.layout);
	if (d.hay_push) {
		vk_buffer.pushConstants(pipeline_layout, d.push_stages, 0, sizeof(d.push), d.push.data());
	}
	if (!m_descriptor_writes.empty()) {
		if (d.push_desc) {
			vk_buffer.pushDescriptorSetKHR(vk::PipelineBindPoint::eGraphics, pipeline_layout, 0,
			                               static_cast<uint32_t>(m_descriptor_writes.size()), m_descriptor_writes.data());
		} else {
			const uint64_t sid = (uint64_t {0xFF} << 40) | ++heap.siguiente; // GetDescriptorHeap().Commit(layout)
			g_almacen.Nuevo(sid);
			heap.sets.push_back(sid);
			const auto set = Hd<vk::DescriptorSet>(sid);
			for (auto& write: m_descriptor_writes) {
				write.dstSet = set;
			}
			for (const auto& write: m_descriptor_writes) g_almacen.Escribe(sid, write); // device.updateDescriptorSets
			vk_buffer.bindDescriptorSets(vk::PipelineBindPoint::eGraphics, pipeline_layout, 0, 1, &set, 0, nullptr);
		}
	}
	CommitIndexBuffer(vk_buffer, d.ib);
	// CommitGraphicsState
	const auto feedback_aspects = d.prof_img != 0 && d.pase.depth_stencil_attachment.image_layout ==
	                                                     vk::ImageLayout::eAttachmentFeedbackLoopOptimalEXT
	                                  ? vk::ImageAspectFlags {vk::ImageAspectFlagBits::eDepth}
	                                  : vk::ImageAspectFlags {};
	struct NoDispatch {
	} dispatch;
	EmitGraphicsDynamicParams(vk_buffer, d.din, nullptr, dispatch);
	if (w.feedback_ext) {
		vk_buffer.setAttachmentFeedbackLoopEnableEXT(feedback_aspects);
	}
	vk_buffer.bindPipeline(vk::PipelineBindPoint::eGraphics, Hd<vk::Pipeline>(IdPipe0 + d.pipe));
	buffer.BeginRendering(d.pase);
	EmitDrawPrimitives(d.prim, vk_buffer, d.buffers_num, d.dc, d.em);
}

// ---------------------------------------------------------------------------------- la draw para T (lo que hace T)
using DrawT = G::DrawT<vk::DescriptorSet>;
static bool g_control_indirecta = false; // (3b-2: control)
void ATiempoT(const Mundo& w, const DrawS& d, DrawT& t) {
	t.Limpia();
	t.pase         = d.pase;
	t.feedback_ext = w.feedback_ext;
	t.feedback     = d.prof_img != 0 && d.pase.depth_stencil_attachment.image_layout ==
	                                    vk::ImageLayout::eAttachmentFeedbackLoopOptimalEXT
	                     ? vk::ImageAspectFlags {vk::ImageAspectFlagBits::eDepth}
	                     : vk::ImageAspectFlags {};
	t.num_vb = d.vb.count;
	std::copy(d.vb.buffers.begin(), d.vb.buffers.begin() + d.vb.count, t.vb.begin());
	std::copy(d.vb.offsets.begin(), d.vb.offsets.begin() + d.vb.count, t.vb_off.begin());
	t.ib         = d.ib.buffer;
	t.ib_off     = d.ib.offset;
	t.ib_tipo    = d.ib.type;
	t.layout     = Hd<vk::PipelineLayout>(IdLayout0 + d.layout);
	t.set_layout = Hd<vk::DescriptorSetLayout>(IdSetLayout0 + d.layout);
	t.push_desc  = d.push_desc;
	for (const auto& e: d.desc) {
		G::Escritura x;
		x.w.dstBinding      = e.binding;
		x.w.descriptorCount = e.cuenta;
		for (uint32_t k = 0; k < e.cuenta; ++k) {
			if (e.clase == 0 || e.clase == 1) {
				x.w.descriptorType = vk::DescriptorType::eStorageBuffer;
				if (x.bufer0 < 0) x.bufer0 = static_cast<int32_t>(t.buferes.size());
				if (e.clase == 0) {
					t.buferes.push_back({Hd<vk::Buffer>(IdBufer0 + e.ref[k]), e.off[k], e.rango[k]});
				} else {
					t.copias.push_back({d.copias[e.ref[k]].data(), d.copias[e.ref[k]].size(), 256,
					                    static_cast<uint32_t>(t.buferes.size())});
					t.buferes.push_back({});
				}
			} else {
				if (x.imagen0 < 0) x.imagen0 = static_cast<int32_t>(t.imagenes.size());
				if (e.clase == 2) {
					x.w.descriptorType = vk::DescriptorType::eSampledImage;
					const uint32_t img = d.tex[e.ref[k]];
					t.imagenes.push_back({nullptr, Hd<vk::ImageView>(IdVista0 + img), LayoutMuestreo(w, img)});
				} else {
					x.w.descriptorType = vk::DescriptorType::eSampler;
					t.imagenes.push_back({Hd<vk::Sampler>(IdSampler0 + e.ref[k]), nullptr, vk::ImageLayout::eUndefined});
				}
			}
		}
		t.escrituras.push_back(x);
	}
	t.hay_push    = d.hay_push;
	t.push_etapas = d.push_stages;
	if (d.hay_push) t.push.assign(d.push.begin(), d.push.end());
	auto& s           = t.din;
	s.viewport_count  = d.din.viewport_count;
	s.viewports       = d.din.viewports;
	s.scissors        = d.din.scissors;
	s.line_width      = d.din.line_width;
	s.blend_constants = d.din.blend_constants;
	s.depth_test = d.din.depth_test, s.depth_write = d.din.depth_write, s.depth_compare = d.din.depth_compare;
	s.depth_bias_enable = d.din.depth_bias_enable;
	s.bias_constant = d.din.bias_constant, s.bias_clamp = d.din.bias_clamp, s.bias_slope = d.din.bias_slope;
	s.stencil = d.din.stencil, s.stencil_front = d.din.stencil_front, s.stencil_back = d.din.stencil_back;
	s.color_count = d.din.color_count, s.color_write = d.din.color_write;
	t.pipeline     = Hd<vk::Pipeline>(IdPipe0 + d.pipe);
	t.pipeline_obj = reinterpret_cast<const void*>(static_cast<uintptr_t>(d.pipe + 1));
	t.em.prim = d.prim == Serial::PrimitiveType::kTriList          ? G::Primitiva::Normal
	            : d.prim == Serial::PrimitiveType::kRectListLegacy ? G::Primitiva::RectListLegacy
	                                                               : G::Primitiva::QuadListLegacy;
	t.em.indexada = d.em.indexed, t.em.cuenta = d.dc.index_count, t.em.instancias = d.dc.instance_count;
	t.em.vertex_offset = d.em.vertex_offset, t.em.first_vertex = d.em.first_vertex, t.em.first_instance = d.em.first_instance;
	t.em.buffers_num = d.buffers_num;
	if (d.em.gpu_args != 0) {
		t.em.indirecta = true, t.em.args_buffer = d.em.args_buf, t.em.args_off = d.em.args_off;
		t.em.args_count = d.em.gpu_args_count, t.em.args_stride = d.em.gpu_args_stride;
		if (g_control_indirecta) std::swap(t.em.args_count, t.em.args_stride); // (control: cuenta y paso cruzados)
	}
	// (I1) rol y acceso de cada uso: los de la serie (AcquireRenderTargets / CommitBindings).
	const auto acc = [](vk::AccessFlags2 a) { return static_cast<uint64_t>(static_cast<VkAccessFlags2>(a)); };
	for (uint32_t i = 0; i < d.pase.num_color_attachments; ++i)
		t.usos.push_back({d.col_img[i], static_cast<uint32_t>(d.pase.color_attachments[i].image_layout), G::Rol::Adjunto,
		                  acc(AccColor)});
	if (d.prof_img != 0)
		t.usos.push_back({d.prof_img, static_cast<uint32_t>(d.pase.depth_stencil_attachment.image_layout),
		                  G::Rol::AdjuntoProf, acc(AccProf)});
	for (const uint32_t img: d.tex)
		t.usos.push_back({img, static_cast<uint32_t>(LayoutMuestreo(w, img)), G::Rol::Muestreo, acc(AccMuestreo)});
}

// ---------------------------------------------------------------------------------- modelo de GPU (contenido)
struct Gpu {
	std::unordered_map<uint64_t, uint64_t> contenido; // vista -> hash
	std::vector<uint64_t>                  pase;      // vistas del pase abierto
	uint64_t                               ligado = 0; // lo ligado desde la ultima draw
	uint64_t                               draws  = 0;
	std::vector<uint64_t>*                 registro = nullptr; // (depuracion: firma+pase de cada draw)
	// (revision I1) Sincronizacion: vistas escritas (adjunto que guarda, o limpiado) sin una barrera de su imagen despues.
	// Una draw que muestrea una de ellas es un riesgo (lectura tras escritura sin barrera). Se apunta (draw, vista): la
	// lista tiene que ser la misma que la de la serie entera.
	std::unordered_map<uint64_t, bool>     sucio;
	std::vector<uint64_t>                  pase_escribe;
	std::vector<std::pair<uint64_t, uint64_t>> riesgos;
	void Ejecuta(const std::vector<uint64_t>& n) {
		// (formato normalizado: op, args..., 0xFFFF0000|op)
		size_t i = 0;
		while (i < n.size()) {
			const uint64_t op = n[i];
			size_t         j  = i + 1;
			while (n[j] != (0xFFFF0000ull | op)) ++j;
			const uint64_t* a  = n.data() + i + 1;
			const size_t    na = j - i - 1;
			if (op == BR) {
				pase.clear();
				pase_escribe.clear();
				// flags, area, capas, viewmask, ncol, [adj: 1, vista, layout, resolve, load, store, clear]...
				size_t k = 5;
				const uint64_t ncol = a[4];
				for (uint64_t c = 0; c < ncol + 2; ++c) {
					if (a[k] == 0) {
						++k;
						continue;
					}
					const uint64_t vista = a[k + 1], load = a[k + 4], store = a[k + 5], clear = a[k + 6];
					if (load == static_cast<uint64_t>(vk::AttachmentLoadOp::eClear)) {
						contenido[vista] = Mezcla(clear, c >= ncol ? c : 99);
						sucio[vista]     = true;
					}
					if (std::find(pase.begin(), pase.end(), vista) == pase.end()) pase.push_back(vista);
					if (store == static_cast<uint64_t>(vk::AttachmentStoreOp::eStore)) pase_escribe.push_back(vista);
					k += 7;
				}
			} else if (op == ER) {
				pase.clear();
				pase_escribe.clear();
			} else if (op == DR || op == DI) {
				uint64_t firma = Mezcla(ligado, Fnv(a, na * 8));
				// lo que muestrea: las vistas de las imagenes de los descriptores (en `ligado` ya va su identidad)
				for (const uint64_t v: muestreo) firma = Mezcla(firma, contenido[v]);
				for (const uint64_t v: muestreo)
					if (sucio[v]) riesgos.emplace_back(draws, v);
				for (const uint64_t v: pase) contenido[v] = Mezcla(contenido[v], firma);
				for (const uint64_t v: pase_escribe) sucio[v] = true;
				if (registro != nullptr) {
					uint64_t pc = firma;
					for (const uint64_t v: pase) pc = Mezcla(pc, Mezcla(v, contenido[v]));
					registro->push_back(pc);
				}
				ligado = 0;
				muestreo.clear();
				++draws;
			} else if (op == BAR) {
				sucio.clear(); // (barrera de memoria entera)
			} else if (op == BAR2) {
				if (na == 0) sucio.clear();
				for (size_t k = 0; k < na; ++k) sucio[a[k]] = false; // (barrera de esas imagenes)
			} else {
				ligado = Mezcla(ligado, Fnv(a, na * 8) ^ op);
				if (op == PDS || op == BDS) Muestreo(a, na);
			}
			i = j + 1;
		}
	}
	std::vector<uint64_t> muestreo;
	void Muestreo(const uint64_t* a, size_t na) {
		// busca entradas de imagen (clase 1: sampler, vista, layout) tras cada 0xE5C
		for (size_t k = 0; k + 6 < na; ++k) {
			if (a[k] != 0xE5C) continue;
			const uint64_t cuenta = a[k + 4], clase = a[k + 5];
			if (clase != 1) continue;
			for (uint64_t e = 0; e < cuenta; ++e) {
				const uint64_t vista = a[k + 6 + e * 3 + 1];
				if (vista != 0) muestreo.push_back(vista);
			}
		}
	}
};

// ================================================================================== traductores y union
struct Opciones {
	bool control_barrera = false, control_set = false, control_anillo = false, control_peligros = false,
	     control_limpieza = false, control_pase_limpieza = false;
	bool control_indirecta = false; // (3b-2) la emision indirecta de T con cuenta y paso cruzados
	bool control_transita_si_cambia = false; // (I1) la union transita solo si cambia el layout (sin acceso)
	bool control_sin_acceso         = false; // (I1) el grabador no mira rol/acceso del plan
};

struct Item {
	bool                 corte = false;
	size_t               elem  = 0;
	Motivo               motivo = Motivo::Ninguno;
	G::Segmento          seg;
	Traza                traza;
	std::vector<size_t>  draws; // elementos grabados en el segmento
	TexMt::PlanLayouts   plan;  // (I1) el plan del segmento al cerrarlo (layout + rol + acceso por imagen)
};
struct Trozo {
	size_t                  a = 0, b = 0;
	std::vector<Item>       items;
	std::atomic<bool>       hecho {false};
};

struct Hilo {
	FakeDev                   dev;
	G::DescHilo<FakeDev>      desc;
	G::Anillo                 anillo;
	G::Vallas                 vallas;
	MemAnillo                 mem;
	std::unique_ptr<G::Grabador<FakeCmd, FakeDev>> g;
};

struct Resultado {
	uint64_t draws = 0, compuestas = 0, segmentos = 0, cortes = 0, descartes_limpieza = 0, reanudaciones = 0;
	uint64_t dif_segmento = 0, barreras_ref = 0, barreras_sec = 0, dif_gpu = 0, dif_layouts = 0, dif_ganchos = 0;
	uint64_t en_vuelo_cambiado = 0, sets_muertos = 0, dif_riesgos = 0, riesgos = 0, plan_distinto = 0;
	std::array<uint64_t, static_cast<size_t>(Motivo::Num)> motivos {};
	void Suma(const Resultado& o) {
		draws += o.draws, compuestas += o.compuestas, segmentos += o.segmentos, cortes += o.cortes;
		descartes_limpieza += o.descartes_limpieza, reanudaciones += o.reanudaciones;
		dif_segmento += o.dif_segmento, barreras_ref += o.barreras_ref, barreras_sec += o.barreras_sec;
		dif_gpu += o.dif_gpu, dif_layouts += o.dif_layouts, dif_ganchos += o.dif_ganchos;
		en_vuelo_cambiado += o.en_vuelo_cambiado, sets_muertos += o.sets_muertos;
		dif_riesgos += o.dif_riesgos, riesgos += o.riesgos, plan_distinto += o.plan_distinto;
		for (size_t i = 0; i < motivos.size(); ++i) motivos[i] += o.motivos[i];
	}
	[[nodiscard]] uint64_t Fallos() const {
		return dif_segmento + barreras_ref + barreras_sec + dif_gpu + dif_layouts + dif_ganchos + en_vuelo_cambiado +
		       sets_muertos + dif_riesgos + plan_distinto;
	}
};

// FrameGen::OnBeginRendering solo mira las vistas de color (si alguna es de una imagen de flip): se compara eso, sin
// repeticiones seguidas (la union reanuda el pase con LOAD: la misma llamada otra vez, sin efecto distinto).
std::vector<std::vector<uint64_t>> Colapsa(const std::vector<RenderState>& v) {
	std::vector<std::vector<uint64_t>> o;
	for (const auto& s: v) {
		std::vector<uint64_t> x {s.num_color_attachments};
		for (uint32_t i = 0; i < s.num_color_attachments; ++i) x.push_back(Id(s.color_attachments[i].image_view));
		if (o.empty() || o.back() != x) o.push_back(std::move(x));
	}
	return o;
}

Resultado Caso(uint64_t semilla, size_t n_draws, uint32_t hilos, const Opciones& op) {
	g_control_indirecta = op.control_indirecta;
	Resultado res;
	std::mt19937_64 r(semilla);
	Mundo           w;
	for (uint32_t i = 1; i <= NImg; ++i) w.general[i] = (r() % 4) == 0;
	w.feedback_ext = (r() % 2) == 0;
	Generador          gen(r(), w);
	std::vector<DrawS> draws(n_draws);
	for (auto& d: draws) d = gen.Draw();
	res.draws = n_draws;

	// ---------- 1. Referencia: la ruta serial entera.
	MemAnillo  anillo_render;
	anillo_render.mem.resize(1u << 20);
	g_anillos[IdAnilloRender] = &anillo_render; // (un caso a la vez: los registra el hilo principal antes de lanzar hilos)
	HeapSerial heap_a {0, &anillo_render, 0, {}};
	Gpu        gpu_a;
	std::vector<uint64_t> reg_a, reg_b;
	gpu_a.registro = &reg_a;
	std::vector<RenderState> ganchos_a, ganchos_b;
	std::vector<Serial::Image> imgs_a(NImg + 1);
	for (uint32_t i = 0; i <= NImg; ++i) imgs_a[i].vista = IdVista0 + i;
	{
		Traza                 t;
		std::vector<uint64_t> norm;
		Serial::CommandBuffer cb {FakeCmd {&t}, false, {}, &ganchos_a};
		for (const auto& d: draws) {
			SerialDraw(w, d, cb, imgs_a, heap_a);
			Normaliza(t, norm);
			gpu_a.Ejecuta(norm);
			t.clear();
		}
		cb.EndRendering();
		Normaliza(t, norm);
		gpu_a.Ejecuta(norm);
	}
	for (const auto id: heap_a.sets) g_almacen.Libera(id);

	// ---------- 2. Multihilo: traductores graban trozos; el hilo principal une en orden.
	std::vector<std::unique_ptr<Hilo>> hs(hilos);
	// la mitad de los casos con anillo y pools pequenos (se llenan a menudo: cortes AnilloLleno), la otra mitad grandes
	const bool     pequeno    = (r() % 2) == 0;
	const uint64_t cap_anillo = pequeno ? (uint64_t {16} + r() % 48) << 10 : uint64_t {2} << 20;
	for (uint32_t h = 0; h < hilos; ++h) {
		hs[h]           = std::make_unique<Hilo>();
		auto& x         = *hs[h];
		x.dev.hilo      = h;
		x.dev.cap       = pequeno ? 16 + static_cast<uint32_t>(r() % 48) : 512;
		x.mem.mem.resize(cap_anillo);
		x.dev.anillo = Hd<vk::Buffer>(IdAnillo0 + h);
		g_anillos[IdAnillo0 + h] = &x.mem;
		x.anillo.Configura(x.mem.mem.data(), cap_anillo);
		x.desc.Crea(x.dev, pequeno ? 2 + static_cast<uint32_t>(r() % 3) : 8);
	}
	// (control: la MEMORIA del anillo compartida entre todos los hilos: cada uno reparte la misma memoria con su
	// contabilidad, como si dos traductores usaran el mismo StreamBuffer)
	for (uint32_t h = 0; h < hilos; ++h) {
		auto& x = *hs[h];
		if (op.control_anillo) {
			x.dev.anillo = hs[0]->dev.anillo;
			x.anillo.Configura(hs[0]->mem.mem.data(), cap_anillo);
		}
		x.g = std::make_unique<G::Grabador<FakeCmd, FakeDev>>(x.dev, x.desc, x.anillo, x.vallas);
		x.g->control_set_anterior = op.control_set;
		x.g->control_sin_peligros = op.control_peligros;
		x.g->control_sin_pase_limpieza = op.control_pase_limpieza;
		x.g->control_sin_acceso        = op.control_sin_acceso;
	}
	// trozos
	std::deque<Trozo> trozos;
	for (size_t a = 0; a < n_draws;) {
		const size_t b = std::min(n_draws, a + 8 + static_cast<size_t>(r() % 400));
		auto&        t = trozos.emplace_back();
		t.a = a, t.b = b;
		a = b;
	}
	std::atomic<uint64_t> completado {0};
	std::atomic<size_t>   siguiente {0};
	const uint64_t        semilla_ctrl = r();
	auto                  traductor    = [&](uint32_t h) {
        auto&           x = *hs[h];
        DrawT           dt;
        TexMt::PlanLayouts plan;
        std::mt19937_64 rc(semilla_ctrl + h);
        for (;;) {
            const size_t k = siguiente.fetch_add(1);
            if (k >= trozos.size()) return;
            auto& tz = trozos[k];
            Item  cur;
            auto  abre = [&] {
                cur = Item {};
                plan.Limpia();
                x.g->Abre(FakeCmd {&cur.traza}, &plan, completado.load(std::memory_order_acquire));
            };
            auto cierra = [&] {
                cur.seg  = x.g->Cierra();
                cur.plan = plan;
                tz.items.push_back(std::move(cur));
            };
            abre();
            for (size_t e = tz.a; e < tz.b; ++e) {
                ATiempoT(w, draws[e], dt);
                // el sondeo: layouts contra el plan del segmento (transaccional), luego se apuntan
                Motivo m = Motivo::Ninguno;
                for (size_t i = 0; i < dt.usos.size() && m == Motivo::Ninguno; ++i) {
                    if (Mt::Sondeo::ChocaConPlan(plan, dt.usos[i].serial, dt.usos[i].layout)) m = Motivo::TransicionLayout;
                    for (size_t j = 0; j < i; ++j)
                        if (dt.usos[j].serial == dt.usos[i].serial && dt.usos[j].layout != dt.usos[i].layout)
                            m = Motivo::TransicionLayout;
                }
                if (m == Motivo::Ninguno) {
                    for (const auto& u: dt.usos) (void)plan.Requerir(u.serial, u.layout, e);
                    m = x.g->Graba(dt, e);
                    if (m != Motivo::Ninguno) plan.DescartarDesde(e);
                }
                if (m == Motivo::Ninguno) {
                    cur.draws.push_back(e);
                    if (op.control_barrera && rc() % 64 == 0) x.g->ControlBarrera();
                    continue;
                }
                cierra();
                Item c;
                c.corte  = true;
                c.elem   = e;
                c.motivo = m;
                tz.items.push_back(std::move(c));
                abre();
            }
            cierra();
            tz.hecho.store(true, std::memory_order_release);
        }
	};
	// union (hilo principal; su anillo se registra antes de lanzar los hilos)
	MemAnillo anillo_render_b;
	anillo_render_b.mem.resize(1u << 20);
	g_anillos[IdAnilloRender] = &anillo_render_b;
	std::vector<std::thread> th;
	for (uint32_t h = 0; h < hilos; ++h) th.emplace_back(traductor, h);

	HeapSerial heap_b {0, &anillo_render_b, 0, {}};
	HeapSerial heap_r {0, &anillo_render_b, 0, {}}; // (R: comparte anillo con heap_b, contenido leido al momento)
	Gpu        gpu_b;
	gpu_b.registro = &reg_b;
	std::vector<Serial::Image> imgs_b(NImg + 1);
	for (uint32_t i = 0; i <= NImg; ++i) imgs_b[i].vista = IdVista0 + i;
	Traza                      tp;
	Serial::CommandBuffer      prim {FakeCmd {&tp}, false, {}, &ganchos_b};
	std::vector<uint64_t>      norm, norm_r;
	uint64_t                   tick = 0;
	const uint64_t             retraso = r() % 6;
	struct Vuelo {
		uint64_t              tick = 0;
		Traza                 traza;
		std::vector<uint64_t> norm;
	};
	std::deque<Vuelo> vuelo;
	const auto        vacia_primario = [&] {
        Normaliza(tp, norm);
        gpu_b.Ejecuta(norm);
        tp.clear();
	};
	const auto completa = [&](uint64_t hasta) {
		while (!vuelo.empty() && vuelo.front().tick <= hasta) {
			std::vector<uint64_t> n2;
			const bool            vivo = Normaliza(vuelo.front().traza, n2);
			if (!vivo) ++res.sets_muertos;
			if (n2 != vuelo.front().norm) ++res.en_vuelo_cambiado;
			vuelo.pop_front();
		}
		completado.store(hasta, std::memory_order_release);
	};
	const auto serial_b = [&](size_t e) {
		SerialDraw(w, draws[e], prim, imgs_b, heap_b);
		vacia_primario();
	};
	for (auto& tz: trozos) {
		while (!tz.hecho.load(std::memory_order_acquire)) std::this_thread::yield();
		for (auto& it: tz.items) {
			if (g_dbg) {
				if (it.corte) std::printf("corte %zu motivo %s\n", it.elem, Mt::Trad::Nombre(it.motivo));
				else {
					std::printf("segmento draws=%d:", (int)it.seg.draws);
					for (auto e: it.draws) std::printf(" %zu", e);
					std::printf(" | prim abierto %d\n", (int)prim.m_rendering);
				}
			}
			if (it.corte) {
				++res.cortes;
				++res.motivos[static_cast<size_t>(it.motivo)];
				serial_b(it.elem);
				continue;
			}
			if (!it.seg.draws) {
				it.seg.valla->Marcar(G::Libre);
				continue;
			}
			// regla de la union: el primer pase del secundario ya abierto en el primario y con limpieza
			if (!op.control_limpieza && G::ReabreConLimpieza(prim.m_rendering, prim.m_render_state, it.seg.primer_pase)) {
				++res.descartes_limpieza;
				it.seg.valla->Marcar(G::Libre);
				for (const size_t e: it.draws) serial_b(e);
				continue;
			}
			// efectos previos (I1): el Transit de la serie para CADA uso del segmento (layout + acceso del plan), aunque el
			// layout ya coincida (= GrabacionKyty::Ejecuta con Union::transita). El plan del segmento lo lleva: se comprueba.
			for (const auto& u: it.seg.usos) {
				const auto* e = it.plan.Busca(u.serial);
				if (e == nullptr || e->layout != u.layout || e->rol != static_cast<uint32_t>(u.rol) || e->acceso != u.acceso)
					++res.plan_distinto;
				auto& img = imgs_b[u.serial];
				if (op.control_transita_si_cambia && img.layout == static_cast<vk::ImageLayout>(u.layout)) continue;
				img.Transit(static_cast<vk::ImageLayout>(u.layout), vk::AccessFlags2(static_cast<VkAccessFlags2>(u.acceso)), prim);
			}
			// referencia R: la ruta serial de estas draws desde aqui, pase cerrado al empezar y al acabar
			{
				Traza                      tr;
				auto                       imgs_r = imgs_b;
				Serial::CommandBuffer      cr {FakeCmd {&tr}, false, {}, nullptr};
				for (const size_t e: it.draws) SerialDraw(w, draws[e], cr, imgs_r, heap_r);
				cr.EndRendering();
				res.barreras_ref += Cuenta(tr, BAR) + Cuenta(tr, BAR2);
				Normaliza(tr, norm_r);
				for (const auto id: heap_r.sets) g_almacen.Libera(id);
				heap_r.sets.clear();
			}
			res.barreras_sec += Cuenta(it.traza, BAR) + Cuenta(it.traza, BAR2);
			// ejecucion: EndRendering del primario, el secundario, marcar la valla
			prim.EndRendering();
			vacia_primario();
			for (const auto& ef: it.seg.efectos)
				if (ef.tipo == G::Efecto::Tipo::InicioPase) ganchos_b.push_back(ef.pase);
			const bool vivo = Normaliza(it.traza, norm);
			if (!vivo) ++res.sets_muertos;
			if (norm != norm_r) {
				if (res.dif_segmento < 3 && std::getenv("GRAB_VERBOSE") != nullptr)
					std::printf("  dif segmento: %zu vs %zu palabras\n", norm.size(), norm_r.size());
				++res.dif_segmento;
			}
			gpu_b.Ejecuta(norm);
			++tick;
			it.seg.valla->Marcar(tick);
			vuelo.push_back({tick, std::move(it.traza), norm});
			// tras el secundario: imagenes en el estado que dejan sus draws (el mismo de los efectos: un rol por imagen)
			if (!op.control_limpieza && G::DejaPaseConLimpieza(it.seg.ultimo_pase)) {
				++res.reanudaciones;
				prim.ResumeRendering(it.seg.ultimo_pase);
				vacia_primario();
			}
			++res.segmentos;
			res.compuestas += it.draws.size();
			if (tick > retraso) completa(tick - retraso);
		}
	}
	for (auto& t: th) t.join();
	prim.EndRendering();
	vacia_primario();
	completa(UINT64_MAX - 1);
	for (const auto id: heap_b.sets) g_almacen.Libera(id);
	// comparaciones de punta a punta
	if (gpu_a.contenido != gpu_b.contenido || gpu_a.draws != gpu_b.draws) {
		++res.dif_gpu;
		if (std::getenv("GRAB_VERBOSE") != nullptr) {
			size_t k = 0;
			while (k < reg_a.size() && k < reg_b.size() && reg_a[k] == reg_b[k]) ++k;
			std::printf("  GPU distinta: semilla %" PRIu64 " hilos %u, primera draw distinta %zu de %zu/%zu\n", semilla, hilos, k,
			            reg_a.size(), reg_b.size());
		}
	}
	for (uint32_t i = 1; i <= NImg; ++i)
		if (imgs_a[i].layout != imgs_b[i].layout) ++res.dif_layouts;
	if (Colapsa(ganchos_a) != Colapsa(ganchos_b)) ++res.dif_ganchos;
	// (I1) sincronizacion: los mismos riesgos (lectura tras escritura sin barrera) que la serie entera
	if (gpu_a.riesgos != gpu_b.riesgos) ++res.dif_riesgos;
	res.riesgos += gpu_b.riesgos.size();
	// limpieza del almacen (sets de los hilos)
	for (auto& x: hs)
		for (auto& p: x->dev.pools)
			for (const auto id: p.sets) g_almacen.Libera(id);
	g_anillos.clear();
	return res;
}

void Imprime(const char* titulo, const Resultado& r, double s) {
	std::printf("%s: draws %" PRIu64 ", compuestas en secundario %" PRIu64 " (%.1f %%), segmentos %" PRIu64
	            ", cortes %" PRIu64 ", descartes por limpieza %" PRIu64 ", reanudaciones %" PRIu64 " [%.1f s]\n",
	            titulo, r.draws, r.compuestas, r.draws ? 100.0 * r.compuestas / r.draws : 0.0, r.segmentos, r.cortes,
	            r.descartes_limpieza, r.reanudaciones, s);
	std::printf("  diferencias segmento %" PRIu64 ", barreras en la referencia %" PRIu64 ", barreras en secundarios %" PRIu64
	            ", GPU %" PRIu64 ", layouts %" PRIu64 ", ganchos %" PRIu64 ", en vuelo cambiado %" PRIu64
	            ", sets liberados en vuelo %" PRIu64 ", sincronizacion distinta %" PRIu64 " (riesgos %" PRIu64
	            "), plan sin rol/acceso %" PRIu64 "\n",
	            r.dif_segmento, r.barreras_ref, r.barreras_sec, r.dif_gpu, r.dif_layouts, r.dif_ganchos,
	            r.en_vuelo_cambiado, r.sets_muertos, r.dif_riesgos, r.riesgos, r.plan_distinto);
	std::printf("  cortes:");
	for (size_t i = 0; i < r.motivos.size(); ++i)
		if (r.motivos[i] != 0) std::printf(" [%s] %" PRIu64, Mt::Trad::Nombre(static_cast<Motivo>(i)), r.motivos[i]);
	std::printf("\n");
}

Resultado Serie(uint64_t semilla, uint64_t total, bool varios, const Opciones& op) {
	Resultado       acc;
	std::mt19937_64 r(semilla);
	uint64_t        hechos = 0;
	while (hechos < total) {
		const size_t   n     = std::min<uint64_t>(total - hechos, 500 + r() % 4000);
		const uint32_t hilos = varios ? 1 + static_cast<uint32_t>(r() % 8) : 1;
		acc.Suma(Caso(r(), n, hilos, op));
		hechos += n;
	}
	return acc;
}

} // namespace

int main(int argc, char** argv) {
	if (argc > 4 && argv[4][0] == 'd') { // depuracion: un caso (semilla, draws, hilos)
		const auto r = Caso(std::strtoull(argv[1], nullptr, 10), std::strtoull(argv[2], nullptr, 10),
		                    static_cast<uint32_t>(std::strtoul(argv[3], nullptr, 10)), {});
		Imprime("caso", r, 0);
		return 0;
	}
	const uint64_t total   = argc > 1 ? std::strtoull(argv[1], nullptr, 10) : 200000;
	const uint32_t semillas = argc > 2 ? static_cast<uint32_t>(std::strtoul(argv[2], nullptr, 10)) : 3;
	const uint64_t base     = argc > 3 ? std::strtoull(argv[3], nullptr, 10) : 0x5EED;
	const bool     solo_controles = argc > 4 && argv[4][0] == 'c';
	bool           ok = true;
	if (!solo_controles) {
		for (uint32_t s = 0; s < semillas; ++s)
			for (const bool varios: {false, true}) {
				const auto t0 = std::chrono::steady_clock::now();
				const auto r  = Serie(base + s * 7919, total, varios, {});
				const double sec = std::chrono::duration<double>(std::chrono::steady_clock::now() - t0).count();
				char titulo[64];
				std::snprintf(titulo, sizeof(titulo), "semilla %u, N=%s", s, varios ? "1-8" : "1");
				Imprime(titulo, r, sec);
				std::fflush(stdout);
				if (r.Fallos() != 0 || r.compuestas == 0) ok = false;
			}
	}
	// controles: cada uno debe dar fallos
	struct C {
		const char* nombre;
		Opciones    op;
	};
	const C controles[] = {{"control (3b-2): emision indirecta con cuenta y paso cruzados", {.control_indirecta = true}},
	                       {"control: barrera grabada en el secundario", {.control_barrera = true}},
	                       {"control: set de descriptores de otra draw", {.control_set = true}},
	                       {"control: anillo compartido entre hilos", {.control_anillo = true}},
	                       // (I1: la regla de peligros y la de rol/acceso del plan cubren lo mismo por separado; el control
	                       // las quita las dos.)
	                       {"control (extra): sin las reglas de peligros de barrera ni de rol/acceso",
	                        {.control_peligros = true, .control_sin_acceso = true}},
	                       {"control (extra): sin la regla de limpieza de la union", {.control_limpieza = true}},
	                       {"control (extra): seguir un pase con limpieza en el segmento", {.control_pase_limpieza = true}},
	                       {"control (I1): union que transita solo si cambia el layout (escritura -> muestreo sin barrera)",
	                        {.control_transita_si_cambia = true}}};
	const uint64_t tc = std::max<uint64_t>(total / 10, 20000);
	const bool     sin_controles = argc > 4 && argv[4][0] == 'n';
	for (const auto& c: controles) {
		if (sin_controles) break;
		const auto t0 = std::chrono::steady_clock::now();
		const auto r  = Serie(base + 17, tc, true, c.op);
		const double sec = std::chrono::duration<double>(std::chrono::steady_clock::now() - t0).count();
		Imprime(c.nombre, r, sec);
		std::fflush(stdout);
		const bool detectado = r.Fallos() != 0;
		std::printf("  -> %s\n", detectado ? "DETECTADO" : "NO DETECTADO");
		if (!detectado) ok = false;
	}
	std::printf("%s\n", ok ? "RESULTADO: OK" : "RESULTADO: FALLO");
	std::fflush(stdout);
	return ok ? 0 : 1;
}
