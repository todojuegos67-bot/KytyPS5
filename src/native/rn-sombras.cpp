// (RENDER-NATIVO F2b) Las cascadas de sombras grabadas en Vulkan en el hilo del juego. Ver native/rn/rn-sombras.h.
// Este archivo: la parte del hilo del juego (captura -> lista de rn-envio -> punto o tramo) y la linea [rn-sombras]
// de la grabacion. La parte del hilo de render (imagenes A/B, comparacion, sustitucion) esta en
// graphics/host_gpu/renderer/dsSombrasNativas.inc (reutiliza DsNatInit: pipeline de gpu_ds_sombras.vert y compute de
// comparacion).
#include "native/rn/rn-sombras.h"

#include "native/rn/render-nativo.h"
#include "native/rn/rn-envio.h"
#include "local/malla-nativa.h"

#include <algorithm>
#include <chrono>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <vector>

namespace RnSombras {

namespace {
std::atomic<int>  g_modo {-1};
std::atomic<int>* g_ab_slot = nullptr;
bool              g_ab      = false;

[[gnu::noinline]] int LeerModo() {
	const char* v  = std::getenv("KYTY_RN_SOMBRAS");
	const char* ab = std::getenv("KYTY_CONVAR_AB");
	int         m  = (v != nullptr && (v[0] == '1' || v[0] == '2')) ? v[0] - '0' : 0;
	g_ab           = ab != nullptr && std::strstr(ab, "KYTY_RN_SOMBRAS_AB") != nullptr;
	if (m == 0 && g_ab) m = 1;
	int esperado = -1;
	if (g_modo.compare_exchange_strong(esperado, m, std::memory_order_relaxed)) {
		if (m != 0) {
			std::printf("[rn-sombras] KYTY_RN_SOMBRAS=%d: cascadas de sombras grabadas en Vulkan en el hilo del juego (rn-envio) "
			            "%s%s\n",
			            m, m == 1 ? "+ VERIFICAR contra la capa del emulador (la imagen es la de siempre)"
			                      : "+ SUSTITUIR el tramo en las cascadas validadas (experimental)",
			            g_ab ? "; solo en las ventanas KYTY_RN_SOMBRAS_AB de KYTY_CONVAR_AB" : "");
			std::fflush(stdout);
		}
		return m;
	}
	return esperado;
}

// Lo de cada captura abierta (indice de render-nativo; la toca solo el hilo que graba esa DCB).
struct Dibujo {
	const uint32_t* paquete; // (su paquete en la DCB: en =2 solo van en la lista los del tramo)
	uint64_t vbase, ibase;
	uint32_t vbytes, icount, istart, index32, vs;
	float    push[16];
};
struct Estado {
	bool                 activo = false, sustituir = false, mezcla_camara = false;
	uint32_t             cascada = 0, omitidos = 0;
	const uint32_t*      ultimo_omitido = nullptr;
	uint64_t             cam = 0;
	const uint32_t*      inicio = nullptr; // (primer paquete tras el RELEASE_MEM de inicio del ambito)
	RnEnvio::Lista*      lista  = nullptr;
	uint64_t             t0     = 0;
	std::vector<Dibujo>  dibujos;
};
Estado g_est[RenderNativo::MaxCaps];

[[nodiscard]] uint32_t CascadaDe(const char* nombre) {
	// "RenderShadowCascade N": el ultimo digito del nombre del perfilador.
	uint32_t c = 0xFFu;
	for (const char* p = nombre; p != nullptr && *p != '\0'; ++p)
		if (*p >= '0' && *p <= '9') c = static_cast<uint32_t>(*p - '0');
	return c;
}
} // namespace

int Modo() {
	const int m = g_modo.load(std::memory_order_relaxed);
	return m < 0 ? LeerModo() : m;
}
bool Activo() {
	const int m = Modo();
	if (m == 0 || RnEnvio::Modo() == 0 || !RnEnvio::g_listo.load(std::memory_order_acquire) || !RnEnvio::Hibrido())
		return false;
	return !g_ab || AbInterruptores::Cached(g_ab_slot, "KYTY_RN_SOMBRAS_AB") != 0;
}

void OnOpen(uint32_t cap, const char* nombre, const uint32_t* cmd_inicio) {
	if (cap >= RenderNativo::MaxCaps) return;
	Estado& e = g_est[cap];
	if (e.lista != nullptr) RnEnvio::Descartar(e.lista); // (una captura anterior sin cierre)
	e = Estado {};
	e.dibujos.reserve(512);
	if (!Activo()) return;
	const uint32_t c = CascadaDe(nombre);
	if (c >= 4) return;
	e.cascada = c;
	Suma(c, CInstancias);
	e.sustituir = Modo() == 2 && g_proven[c].load(std::memory_order_acquire);
	if (!e.sustituir) {
		// VERIFICAR: un punto vacio al inicio del ambito (el hilo de render prepara ahi la imagen propia A[c]).
		RnEnvio::Lista* l0 = RnEnvio::Abrir(nombre);
		if (l0 == nullptr) return Suma(c, CSinLista);
		RnEnvio::Cerrar(l0);
		if (!RnSombras::Registrar(cmd_inicio, c, TInicio, 0)) {
			RnEnvio::Descartar(l0);
			return Suma(c, CSinLista);
		}
		if (!RnEnvio::AsociarPunto(l0, cmd_inicio)) return Suma(c, CSinLista);
	}
	e.lista = RnEnvio::Abrir(nombre); // (la lista del pase, abierta al abrirse su ambito: rn-envio)
	if (e.lista == nullptr) return Suma(c, CSinLista);
	e.inicio = cmd_inicio + 8;
	e.t0     = RnEnvio::AhoraNs();
	e.activo = true;
}

void OnDraw(uint32_t cap, const RenderNativo::Rec& r, const uint32_t* packet) {
	if (cap >= RenderNativo::MaxCaps) return;
	Estado& e = g_est[cap];
	if (!e.activo) return;
	if (r.desc != RenderNativo::DOk || r.vstride != 12u) {
		++e.omitidos;
		e.ultimo_omitido = packet;
		return;
	}
	if (e.cam == 0) e.cam = r.cam_src;
	else if (e.cam != r.cam_src) e.mezcla_camara = true;
	Dibujo d {};
	d.paquete = packet;
	d.vbase   = r.vbase;
	d.ibase   = r.ibase;
	d.vbytes  = r.vrecords * 12u;
	d.icount  = r.icount;
	d.istart  = r.istart;
	d.index32 = r.index32;
	d.vs      = r.vs;
	std::memcpy(d.push, r.obj, sizeof(r.obj));
	std::memcpy(d.push + 12, r.t3, sizeof(r.t3));
	e.dibujos.push_back(d);
}

void OnAbort(uint32_t cap) {
	if (cap >= RenderNativo::MaxCaps) return;
	Estado& e = g_est[cap];
	if (e.lista != nullptr) RnEnvio::Descartar(e.lista);
	e.lista  = nullptr;
	e.activo = false;
}

// Al cerrarse el ambito: graba la lista (este hilo, su pool) y la asocia a su punto de fin (=1) o a su tramo (=2).
void OnClose(uint32_t cap, const uint32_t* cmd_fin, uint32_t raros, const uint32_t* tras_raro) {
	if (cap >= RenderNativo::MaxCaps) return;
	Estado& e = g_est[cap];
	if (!e.activo || e.lista == nullptr) return;
	const uint32_t c       = e.cascada;
	RnEnvio::Lista* l      = e.lista;
	e.lista                = nullptr;
	e.activo               = false;
	const auto descartar = [&](Cuenta k) {
		Suma(c, k);
		Suma(c, CDescartadas);
		RnEnvio::Descartar(l);
		// (12-03, log 20261203-120006-237: F2b no grabo nada) Aunque esta instancia no se grabe, en VERIFICAR el hilo de
		// render tiene que pasar por el FIN del ambito: alli aprende la imagen de la cascada (para el punto de inicio del
		// fotograma siguiente) y deja de publicar su estado dinamico. Sin esto: sin imagen -> sin punto de inicio -> sin
		// estado dinamico -> todas las listas descartadas (sin_estado_dinamico) para siempre. Un punto de fin con una lista
		// vacia (0 draws: no se compara nada).
		if (e.sustituir) return;
		RnEnvio::Lista* l2 = RnEnvio::Abrir("RenderShadowCascade (aprender)");
		if (l2 == nullptr) return;
		RnEnvio::Cerrar(l2);
		if (!Registrar(cmd_fin, c, TFin, 0)) {
			RnEnvio::Descartar(l2);
			return;
		}
		(void)RnEnvio::AsociarPunto(l2, cmd_fin);
	};
	if (e.dibujos.empty()) return descartar(COmitidos);
	if (e.mezcla_camara || e.cam == 0) return descartar(CSinCamara);
	Dyn d {};
	if (!LeerDyn(c, d)) return descartar(CSinDyn);
	const auto pipe   = static_cast<VkPipeline>(reinterpret_cast<void*>(g_vk.pipeline.load(std::memory_order_acquire)));
	const auto pipe_i = static_cast<VkPipeline>(reinterpret_cast<void*>(g_vk.pipeline_inst.load(std::memory_order_acquire)));
	const auto layout = static_cast<VkPipelineLayout>(reinterpret_cast<void*>(g_vk.layout.load(std::memory_order_acquire)));
	const uint32_t ancho = g_vk.ancho.load(std::memory_order_relaxed), alto = g_vk.alto.load(std::memory_order_relaxed);
	// Sustituir solo si el tramo es entero nuestro: empieza tras lo ultimo que la lista no reproduce (la copia de la
	// camara de 0xa00eb0, etiquetas, ...), todos sus draws descritos, mismo bloque. Los draws de antes: el PM4.
	if (tras_raro != nullptr && tras_raro > e.inicio && tras_raro <= cmd_fin) e.inicio = tras_raro;
	bool sustituir = e.sustituir && raros == 0 && cmd_fin > e.inicio &&
	                 (e.ultimo_omitido == nullptr || e.ultimo_omitido < e.inicio);
	if (sustituir) // (en la lista solo los draws del tramo)
		e.dibujos.erase(std::remove_if(e.dibujos.begin(), e.dibujos.end(),
		                               [&](const Dibujo& dr) { return dr.paquete < e.inicio || dr.paquete >= cmd_fin; }),
		                e.dibujos.end());
	if (sustituir && e.dibujos.empty()) sustituir = false;
	const uint64_t vista = sustituir ? g_emu_view[c].load(std::memory_order_acquire)
	                                 : g_vk.a_view[c].load(std::memory_order_acquire);
	if (pipe == VK_NULL_HANDLE || layout == VK_NULL_HANDLE || vista == 0 || ancho == 0) return descartar(CSinVk);
	// Vertices e indices: MALLA-NATIVA (VkBuffer ya hecho); lo que no este, omitido (y entonces no se sustituye).
	struct Enlace {
		VkBuffer     vb, ib;
		VkDeviceSize vo, io;
		int32_t      voff  = 0; // (subida: vertexOffset = -indice minimo)
		uint32_t     first = 0; // (primer indice: istart con MALLA-NATIVA, 0 con la subida)
	};
	// (12-03, log 20261203-193606-127: sin_malla 43570, listas grabadas 0) MALLA-NATIVA solo tiene VkBuffer de los bloques
	// que el hilo de render ya envolvio (y nada si esta apagada). Lo que no tenga: los indices del draw y SOLO los vertices
	// que usan ([min, max] de sus indices) se copian de la memoria del juego (Lee: copia del backing) al anillo de subida de
	// este hilo (rn-envio), una vez por malla y lista; el draw usa vertexOffset = -min. Lo que no quepa: omitido.
	struct Subido {
		uint64_t     vbase, ibase;
		uint32_t     istart, icount;
		VkBuffer     buf;
		VkDeviceSize vo, io;
		int32_t      voff;
	};
	std::vector<Subido> subidos;
	const auto subir = [&](const Dibujo& dr, Enlace& en) -> bool {
		for (const auto& u: subidos)
			if (u.vbase == dr.vbase && u.ibase == dr.ibase && u.istart == dr.istart && u.icount == dr.icount) {
				en = {u.buf, u.buf, u.vo, u.io, u.voff, 0};
				return true;
			}
		const uint32_t isz = dr.index32 != 0 ? 4u : 2u;
		if (dr.icount == 0 || dr.icount > (1u << 20u)) return false;
		const uint64_t ibytes = uint64_t {dr.icount} * isz;
		const RnEnvio::Subida si = RnEnvio::Subir(l, ibytes, 16);
		if (si.cpu == nullptr || !RenderNativo::Lee(dr.ibase + uint64_t {dr.istart} * isz, si.cpu, ibytes)) return false;
		uint32_t lo = ~0u, hi = 0;
		for (uint32_t i = 0; i < dr.icount; ++i) {
			const uint32_t v = isz == 4u ? static_cast<const uint32_t*>(si.cpu)[i] : static_cast<const uint16_t*>(si.cpu)[i];
			lo = std::min(lo, v), hi = std::max(hi, v);
		}
		if (lo > hi || uint64_t {hi} * 12u + 12u > uint64_t {dr.vbytes} || uint64_t {hi - lo + 1u} * 12u > (4ull << 20u))
			return false;
		const uint64_t vbytes = uint64_t {hi - lo + 1u} * 12u;
		const RnEnvio::Subida sv = RnEnvio::Subir(l, vbytes, 16);
		if (sv.cpu == nullptr || !RenderNativo::Lee(dr.vbase + uint64_t {lo} * 12u, sv.cpu, vbytes)) return false;
		if (sv.bufer != si.bufer) return false;
		en = {sv.bufer, si.bufer, sv.offset, si.offset, -static_cast<int32_t>(lo), 0};
		subidos.push_back({dr.vbase, dr.ibase, dr.istart, dr.icount, sv.bufer, sv.offset, si.offset, en.voff});
		Suma(c, CSubidas);
		Suma(c, CSubidaBytes, ibytes + vbytes);
		return true;
	};
	std::vector<Enlace> enl(e.dibujos.size());
	uint32_t            listos = 0;
	for (size_t k = 0; k < e.dibujos.size(); ++k) {
		const auto& dr = e.dibujos[k];
		if (dr.vs == 1 && pipe_i == VK_NULL_HANDLE) { // (sin el pipeline de los VS instanciados)
			enl[k] = {};
			continue;
		}
		uint64_t    vlo = 0, ilo = 0;
		const uint32_t isz = dr.index32 != 0 ? 4u : 2u;
		void* vg = MallaNativa::LeerListo(dr.vbase, dr.vbytes, &vlo);
		void* ig = MallaNativa::LeerListo(dr.ibase, (uint64_t {dr.istart} + dr.icount) * isz, &ilo);
		enl[k]   = {};
		if (vg == nullptr || ig == nullptr || (dr.vbase - vlo) % 4u != 0 || (dr.ibase - ilo) % isz != 0) {
			if (!subir(dr, enl[k])) {
				enl[k] = {};
				Suma(c, CSinMalla);
				continue;
			}
			++listos;
			continue;
		}
		enl[k] = {reinterpret_cast<VkBuffer>(BufferHandle(vg)), reinterpret_cast<VkBuffer>(BufferHandle(ig)),
		          dr.vbase - vlo, dr.ibase - ilo, 0, dr.istart};
		++listos;
	}
	if (listos == 0) return descartar(CSinMalla);
	if (listos != e.dibujos.size()) sustituir = false;
	if (e.sustituir && !sustituir) return descartar(COmitidos); // (en =2 la cascada validada: o entera o como siempre)
	// La camara de la cascada (0x720 bytes de la vista en la memoria del juego) al anillo de este hilo.
	const RnEnvio::Subida cam = RnEnvio::Subir(l, 0x720, 256);
	if (cam.cpu == nullptr) return descartar(CSinVk);
	// (lectura segura del backing, como la descripcion: la vista de la cascada la escribio la CPU del juego)
	if (!RenderNativo::Lee(e.cam, cam.cpu, 0x720)) return descartar(CSinCamara);
	const auto&     D  = RnEnvio::Vk();
	VkCommandBuffer cb = RnEnvio::Comandos(l);
	if (cb == VK_NULL_HANDLE) return descartar(CSinLista);
	VkRenderingAttachmentInfo depth {};
	depth.sType       = VK_STRUCTURE_TYPE_RENDERING_ATTACHMENT_INFO;
	depth.imageView   = reinterpret_cast<VkImageView>(vista);
	depth.imageLayout = VK_IMAGE_LAYOUT_DEPTH_ATTACHMENT_OPTIMAL;
	depth.loadOp      = VK_ATTACHMENT_LOAD_OP_LOAD;
	depth.storeOp     = VK_ATTACHMENT_STORE_OP_STORE;
	VkRenderingInfo ri {};
	ri.sType             = VK_STRUCTURE_TYPE_RENDERING_INFO;
	ri.renderArea.extent = {ancho, alto};
	ri.layerCount        = 1;
	ri.pDepthAttachment  = &depth;
	D.vkCmdBeginRendering(cb, &ri);
	D.vkCmdBindPipeline(cb, VK_PIPELINE_BIND_POINT_GRAPHICS, pipe);
	uint32_t ligado = 0; // (0: gpu_ds_sombras.vert; 1: gpu_rn_sombras.vert; mismo layout: el descriptor empujado vale)
	VkDescriptorBufferInfo cbi {cam.bufer, cam.offset, 0x720};
	VkWriteDescriptorSet   w {};
	w.sType           = VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET;
	w.dstBinding      = 0;
	w.descriptorCount = 1;
	w.descriptorType  = VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER;
	w.pBufferInfo     = &cbi;
	D.vkCmdPushDescriptorSetKHR(cb, VK_PIPELINE_BIND_POINT_GRAPHICS, layout, 0, 1, &w);
	const VkViewport vp {d.vp[0], d.vp[1], d.vp[2], d.vp[3], d.vp[4], d.vp[5]};
	const VkRect2D   sc {{d.sc[0], d.sc[1]}, {static_cast<uint32_t>(d.sc[2]), static_cast<uint32_t>(d.sc[3])}};
	D.vkCmdSetViewport(cb, 0, 1, &vp);
	D.vkCmdSetScissor(cb, 0, 1, &sc);
	D.vkCmdSetDepthTestEnable(cb, d.depth_test);
	D.vkCmdSetDepthWriteEnable(cb, d.depth_write);
	D.vkCmdSetDepthCompareOp(cb, static_cast<VkCompareOp>(d.depth_compare));
	D.vkCmdSetDepthBiasEnable(cb, d.bias_enable);
	D.vkCmdSetDepthBias(cb, d.bias_constant, d.bias_clamp, d.bias_slope);
	D.vkCmdSetCullMode(cb, d.cull);
	D.vkCmdSetFrontFace(cb, static_cast<VkFrontFace>(d.face));
	uint32_t hechos = 0;
	for (size_t k = 0; k < e.dibujos.size(); ++k) {
		if (enl[k].vb == VK_NULL_HANDLE) continue;
		const auto& dr = e.dibujos[k];
		if (dr.vs != ligado) {
			ligado = dr.vs;
			D.vkCmdBindPipeline(cb, VK_PIPELINE_BIND_POINT_GRAPHICS, ligado == 1 ? pipe_i : pipe);
		}
		D.vkCmdBindVertexBuffers(cb, 0, 1, &enl[k].vb, &enl[k].vo);
		D.vkCmdBindIndexBuffer(cb, enl[k].ib, enl[k].io, dr.index32 != 0 ? VK_INDEX_TYPE_UINT32 : VK_INDEX_TYPE_UINT16);
		D.vkCmdPushConstants(cb, layout, VK_SHADER_STAGE_VERTEX_BIT, 0, sizeof(dr.push), dr.push);
		D.vkCmdDrawIndexed(cb, dr.icount, 1, enl[k].first, enl[k].voff, 0);
		++hechos;
	}
	D.vkCmdEndRendering(cb);
	RnEnvio::Cerrar(l);
	Suma(c, CDraws, hechos);
	Suma(c, COmitidos, e.omitidos + (e.dibujos.size() - listos));
	Suma(c, CGrabNs, RnEnvio::AhoraNs() - e.t0);
	if (sustituir) {
		Suma(c, CSustituibles);
		const auto dw = static_cast<uint32_t>(cmd_fin - e.inicio);
		if (!Registrar(e.inicio, c, TSustituir, hechos)) return descartar(CSinLista);
		if (!RnEnvio::AsociarTramo(l, e.inicio, dw)) return Suma(c, CDescartadas);
		Suma(c, CTramos);
	} else {
		if (!Registrar(cmd_fin, c, TFin, hechos)) return descartar(CSinLista);
		if (!RnEnvio::AsociarPunto(l, cmd_fin)) return Suma(c, CDescartadas);
	}
	Suma(c, CGrabadas);
}

} // namespace RnSombras
