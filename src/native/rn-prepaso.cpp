// (RENDER-NATIVO F3a/F3b) La profundidad previa ("DepthPrePass") descrita y grabada en Vulkan en el hilo del juego. Ver
// native/rn/rn-prepaso.h. Este archivo: la parte del hilo del juego (descripcion por draw -> lista de rn-envio -> puntos de
// inicio y fin) y el inventario de VS/PS de DepthPrePass y GBuffer. La parte del hilo de render (imagenes A/B por ranura,
// pipelines con el formato de la profundidad del juego, comparacion) esta en graphics/host_gpu/renderer/rnPrepaso.inc.
#include "native/rn/rn-prepaso.h"

#include "native/rn/render-nativo.h"
#include "native/rn/rn-envio.h"
#include "native/rn/rn-sombras.h" // (RnSombras::BufferHandle: el VkBuffer de un bloque de MALLA-NATIVA)
#include "local/malla-nativa.h"

#include <algorithm>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <vector>

namespace RnPrepaso {

namespace P = Libs::Graphics::Pm4;
using RenderNativo::Lee;
using RenderNativo::Shadow;

namespace {
std::atomic<int>  g_modo {-1};
std::atomic<int>* g_ab_slot = nullptr;
bool              g_ab      = false;

[[gnu::noinline]] int LeerModo() {
	const char* v  = std::getenv("KYTY_RN_PREPASO");
	const char* ab = std::getenv("KYTY_CONVAR_AB");
	int         m  = (v != nullptr && v[0] == '1') ? 1 : 0;
	g_ab           = ab != nullptr && std::strstr(ab, "KYTY_RN_PREPASO_AB") != nullptr;
	if (m == 0 && g_ab) m = 1;
	if (const char* esc = std::getenv("KYTY_ESCENA_NATIVA"); m == 0 && esc != nullptr && esc[0] >= '1' && esc[0] <= '9') m = 1; // (escena nativa fase 0)
	int esperado = -1;
	if (g_modo.compare_exchange_strong(esperado, m, std::memory_order_relaxed)) {
		if (m != 0) {
			g_copias_on.store(true, std::memory_order_relaxed); // (registro de copias de camara)
			std::printf("[rn-prepaso] KYTY_RN_PREPASO=1: DepthPrePass descrito y grabado en Vulkan en el hilo del juego + VERIFICAR "
			            "contra la profundidad del emulador (la imagen es la de siempre)%s\n",
			            g_ab ? "; solo en las ventanas KYTY_RN_PREPASO_AB de KYTY_CONVAR_AB" : "");
			std::fflush(stdout);
		}
		return m;
	}
	return esperado;
}

// Lo de cada captura abierta (indice de render-nativo; la toca solo el hilo que graba esa DCB).
struct Dibujo {
	const uint32_t* paquete;
	uint64_t        vbase, ibase;
	uint32_t        vbytes, icount, istart, index32, vs, clave;
	float           push[16];
	uint64_t        fila, t3, fundido; // (=RELEER: de donde salieron push[0..11], push[12..15] y el interruptor del PS; 0 = no hay)
};
struct Estado {
	bool                activo = false, gbuffer = false, mezcla_camara = false, mezcla_slot = false;
	uint32_t            slot = Slots, omitidos = 0;
	uint64_t            cam = 0, t0 = 0;
	std::vector<Dibujo> dibujos;
};
Estado g_est[RenderNativo::MaxCaps];

// Programa en `addr`: hash de contenido y dwords (cache por direccion y por hilo: el codigo de un shader no cambia).
struct Prog {
	uint64_t h  = 0;
	uint32_t dw = 0;
	bool     ok = false;
};
[[nodiscard]] Prog ProgDe(uint64_t addr) {
	thread_local uint64_t a[512] {};
	thread_local Prog     p[512] {};
	const uint32_t        i = static_cast<uint32_t>((addr >> 8u) * 0x9E3779B1u) % 512u;
	if (a[i] != addr) {
		a[i] = addr;
		p[i] = {};
		p[i].ok = addr != 0 && RenderNativo::ProgramHash(addr, p[i].h, p[i].dw);
	}
	return p[i];
}
// 1: gpu_ds_sombras.vert (121 dwords), 2: gpu_rn_sombras.vert (instanciados), 0: otro.
[[nodiscard]] int VsConocido(const Prog& v) {
	if (v.h == RenderNativo::ShadowVsFnv && v.dw == RenderNativo::ShadowVsDw) return 1;
	if (g_vs_prueba_dw != 0 && v.h == g_vs_prueba_fnv && v.dw == g_vs_prueba_dw) return 1;
	for (const auto& k: RenderNativo::ShadowVsInst)
		if (v.h == k.fnv && v.dw == k.dw) return 2;
	return 0;
}
[[nodiscard]] uint64_t Addr48(uint32_t lo, uint32_t hi) { return (lo | uint64_t {hi} << 32u) & 0xffffffffffffull; }

// (F3a) La descripcion nativa COMPLETA de un draw de DepthPrePass, o por que no.
[[nodiscard]] Motivo Describir(const Shadow& s, const uint32_t* packet, uint32_t len, const Prog& vsp, Dibujo& d, uint64_t& cam,
                               uint32_t& slot) {
	if (((packet[0] >> 8u) & 0xffu) != P::IT_DRAW_INDEX_OFFSET_2 || len < 5u) return MNoIndexado;
	if (!vsp.ok) return s.HasSh(P::SPI_SHADER_PGM_LO_ES) ? MVsIlegible : MVsOtro;
	const int vs = VsConocido(vsp);
	if (vs == 0) return MVsOtro;
	// Estado de profundidad / raster: en su DCB (no heredado), sin stencil TEST ni poly offset.
	if (!s.HasCx(P::DB_DEPTH_CONTROL) || !s.HasCx(P::PA_SU_SC_MODE_CNTL)) return MEstadoHeredado;
	const uint32_t dc = s.cx[P::DB_DEPTH_CONTROL], mc = s.cx[P::PA_SU_SC_MODE_CNTL];
	if ((dc & 1u) != 0 && (((dc >> 8u) & 7u) != 7u || (((dc >> 7u) & 1u) != 0 && ((dc >> 20u) & 7u) != 7u))) return MStencilTest;
	if (((mc >> 11u) & 3u) != 0) return MPolyOffset;
	if (!s.HasCx(P::DB_Z_WRITE_BASE) || !s.HasCx(P::DB_Z_WRITE_BASE_HI)) return MSinZ;
	slot = SlotDeZ(Shadow::Addr(s.cx[P::DB_Z_WRITE_BASE], s.cx[P::DB_Z_WRITE_BASE_HI]));
	if (slot >= Slots) return MSlotLleno;
	// PS: nulo, o de fundido con su interruptor a 0 (no descarta nada).
	uint32_t ps_clase = RenderNativo::PsNulo;
	if (s.HasSh(P::SPI_SHADER_PGM_LO_PS) && s.HasSh(P::SPI_SHADER_PGM_HI_PS)) {
		const uint64_t ps = Shadow::Addr(s.sh[P::SPI_SHADER_PGM_LO_PS], s.sh[P::SPI_SHADER_PGM_HI_PS]);
		if (ps != 0) {
			const Prog pp = ProgDe(ps);
			ps_clase      = pp.ok ? static_cast<uint32_t>(RenderNativo::ClaseDePs(pp.h, pp.dw)) : 0u;
			if (ps_clase != RenderNativo::PsNulo && ps_clase != RenderNativo::PsFundidoInstancia &&
			    ps_clase != RenderNativo::PsFundidoObjeto && ps_clase != RenderNativo::PsFundidoObjeto2C)
				return MPsDesconocido;
		}
	}
	uint64_t ps_l[4] {};
	if (ps_clase != RenderNativo::PsNulo) {
		if (!s.HasSh(P::SPI_SHADER_USER_DATA_PS_0) || !s.HasSh(P::SPI_SHADER_USER_DATA_PS_0 + 1u)) return MPsSinDatos;
		if (!Lee(Addr48(s.sh[P::SPI_SHADER_USER_DATA_PS_0], s.sh[P::SPI_SHADER_USER_DATA_PS_0 + 1u]), ps_l, sizeof(ps_l)))
			return MPsSinDatos;
		for (auto& x: ps_l) x &= 0xffffffffffffull;
	}
	if (ps_clase == RenderNativo::PsFundidoObjeto || ps_clase == RenderNativo::PsFundidoObjeto2C) {
		uint32_t g = 0;
		if (!Lee(ps_l[3] + (ps_clase == RenderNativo::PsFundidoObjeto ? 0x28u : 0x2cu), &g, 4)) return MPsSinDatos;
		if (g != 0) return MPsFundido;
	}
	if (!s.HasSh(P::SPI_SHADER_USER_DATA_GS_0) || !s.HasSh(P::SPI_SHADER_USER_DATA_GS_0 + 1u)) return MSinTabla;
	if (!s.idx_set) return MSinIndices;
	if (s.index32 < 0) return MSinTipoIndice;
	uint64_t l[4];
	if (!Lee(Addr48(s.sh[P::SPI_SHADER_USER_DATA_GS_0], s.sh[P::SPI_SHADER_USER_DATA_GS_0 + 1u]), l, sizeof(l))) return MTablaIlegible;
	for (auto& x: l) x &= 0xffffffffffffull;
	uint32_t v[4], o[4];
	if (!Lee(l[0] + 0x10, v, sizeof(v)) || !Lee(l[2] + 0x10, o, sizeof(o))) return MTablaIlegible;
	uint64_t obase = o[0] | uint64_t {o[1] & 0xffffu} << 32u;
	float    obj[12] {}, t3[4] {};
	if (vs == 2) {
		// Instanciado (gpu_rn_sombras.vert): fila = V# de lista[2] + ((s10 & 0xffff) + instancia) * stride.
		const uint32_t ostride = (o[1] >> 16u) & 0x3fffu;
		const uint32_t idx = s.HasSh(P::SPI_SHADER_USER_DATA_GS_0 + 2u) ? s.sh[P::SPI_SHADER_USER_DATA_GS_0 + 2u] & 0xffffu : 0u;
		if (ostride < 48u || idx >= o[2]) return MTablaIlegible;
		if (ps_clase == RenderNativo::PsFundidoInstancia) {
			uint32_t pv[4];
			if (!Lee(ps_l[2] + 0x10, pv, sizeof(pv))) return MPsSinDatos;
			const uint64_t pbase   = pv[0] | uint64_t {pv[1] & 0xffffu} << 32u;
			const uint32_t pstride = (pv[1] >> 16u) & 0x3fffu;
			uint32_t       g       = 0;
			if (pstride < 156u || idx >= pv[2] || !Lee(pbase + uint64_t {idx} * pstride + 152u, &g, 4)) return MPsSinDatos;
			if (g != 0) return MPsFundido;
		}
		obase += uint64_t {idx} * ostride;
		if (!Lee(obase, obj, sizeof(obj))) return MTablaIlegible;
		if (ps_clase == RenderNativo::PsFundidoInstancia) {
			uint32_t pv[4];
			if (Lee(ps_l[2] + 0x10, pv, sizeof(pv)))
				d.fundido = (pv[0] | uint64_t {pv[1] & 0xffffu} << 32u) + uint64_t {idx} * ((pv[1] >> 16u) & 0x3fffu) + 152u;
		}
	} else {
		if (ps_clase != RenderNativo::PsNulo) return MPsSinDatos; // (con el VS de 121 dwords solo sin PS, como F2a)
		if (!Lee(obase, obj, sizeof(obj)) || !Lee(l[3] + 0x14, t3, sizeof(t3))) return MTablaIlegible;
		d.t3 = l[3] + 0x14;
	}
	d.fila = obase;
	// La camara: una copia a lista[1] en su DCB (como las cascadas) o, si no, la del registro global (la de la vista).
	cam = 0;
	for (uint32_t k = 0; k < Shadow::Copies && k < s.ncopies; ++k)
		if (s.copy_dst[k] == l[1] && s.copy_bytes[k] >= 0x720u) cam = s.copy_src[k];
	if (cam == 0) {
		uint64_t src = 0;
		uint32_t b   = 0;
		if (BuscarCopia(l[1], src, b) && b >= 0x720u) cam = src;
	}
	if (cam == 0) return MSinCamara;
	d.paquete = packet;
	d.vbase   = v[0] | uint64_t {v[1] & 0xffffu} << 32u;
	d.vbytes  = v[2] * 12u;
	d.index32 = s.index32 > 0 ? 1u : 0u;
	d.istart  = packet[2]; // (AgcDcbDrawIndexOffset: [1] tamano max, [2] inicio, [3] cuenta)
	d.icount  = packet[3];
	d.ibase   = s.idx;
	d.clave   = ClaveRegs(dc, mc);
	if (((v[1] >> 16u) & 0x3fffu) != 12u) return MTablaIlegible; // (posiciones 32_32_32_FLOAT, stride 12)
	if (vs == 2) {
		d.vs = 1;
		std::memcpy(d.push, obj, sizeof(obj)); // (filas r0, r1, r2)
		std::memset(d.push + 12, 0, 16);
	} else {
		d.vs = 0;
		std::memcpy(d.push, obj, sizeof(obj)); // (s24..s31, s48..s51)
		std::memcpy(d.push + 12, t3, sizeof(t3));
	}
	return MOk;
}
} // namespace

int Modo() {
	const int m = g_modo.load(std::memory_order_relaxed);
	return m < 0 ? LeerModo() : m;
}
bool Activo() {
	if (Modo() == 0 || RnEnvio::Modo() == 0 || !RnEnvio::g_listo.load(std::memory_order_acquire) || !RnEnvio::Hibrido()) return false;
	return !g_ab || AbInterruptores::Cached(g_ab_slot, "KYTY_RN_PREPASO_AB") != 0;
}

// (12-08, ESCENA NATIVA fase 0, KYTY_ESCENA_NATIVA=1) censo de los draws del GBuffer por tipo: 0 DrawIndexOffset (listas
// 0xab57d0, indices de la CPU), 1 DrawIndexIndirect (XPR 0xab6080: args e indices escritos por la GPU), 2 otros.
std::atomic<uint64_t> g_esc_kind[3] {};
std::atomic<uint64_t> g_esc_sin_vs {0};

void OnOpen(uint32_t cap, bool gbuffer, const uint32_t* /*cmd_inicio*/) {
	if (cap >= RenderNativo::MaxCaps) return;
	Estado& e = g_est[cap];
	e.activo  = false;
	e.dibujos.clear();
	if (!Activo()) return;
	e.gbuffer       = gbuffer;
	e.slot          = Slots;
	e.cam           = 0;
	e.omitidos      = 0;
	e.mezcla_camara = e.mezcla_slot = false;
	e.t0            = RnEnvio::AhoraNs();
	e.activo        = true;
	if (!gbuffer) {
		e.dibujos.reserve(1024);
		Suma(CInstancias);
	}
}

void OnDraw(uint32_t cap, const Shadow& s, const uint32_t* packet, uint32_t len) {
	if (cap >= RenderNativo::MaxCaps) return;
	Estado& e = g_est[cap];
	if (!e.activo) return;
	const uint32_t op   = (packet[0] >> 8u) & 0xffu;
	const uint32_t kind = op == P::IT_DRAW_INDEX_OFFSET_2 ? 0u : op == P::IT_DRAW_INDEX_INDIRECT ? 1u : 2u;
	Prog           vsp {};
	if (s.HasSh(P::SPI_SHADER_PGM_LO_ES) && s.HasSh(P::SPI_SHADER_PGM_HI_ES)) {
		vsp = ProgDe(Shadow::Addr(s.sh[P::SPI_SHADER_PGM_LO_ES], s.sh[P::SPI_SHADER_PGM_HI_ES]));
		if (vsp.ok) NotaInv(e.gbuffer ? IGbufferVs : IPrepasoVs, vsp.h, vsp.dw, kind);
	}
	if (s.HasSh(P::SPI_SHADER_PGM_LO_PS) && s.HasSh(P::SPI_SHADER_PGM_HI_PS)) {
		const Prog pp = ProgDe(Shadow::Addr(s.sh[P::SPI_SHADER_PGM_LO_PS], s.sh[P::SPI_SHADER_PGM_HI_PS]));
		if (pp.ok) NotaInv(e.gbuffer ? IGbufferPs : IPrepasoPs, pp.h, pp.dw, kind);
	}
	if (e.gbuffer) {
		g_esc_kind[kind].fetch_add(1, std::memory_order_relaxed); // (escena nativa fase 0: censo del GBuffer)
		if (!vsp.ok) g_esc_sin_vs.fetch_add(1, std::memory_order_relaxed);
		return;
	}
	Dibujo         d {};
	uint64_t       cam  = 0;
	uint32_t       slot = Slots;
	const Motivo   m    = Describir(s, packet, len, vsp, d, cam, slot);
	g_motivo[m].fetch_add(1, std::memory_order_relaxed);
	if (m != MOk) {
		++e.omitidos;
		return;
	}
	Suma(CDescritos);
	if (e.slot == Slots) e.slot = slot;
	else if (e.slot != slot) {
		e.mezcla_slot = true; // (otra profundidad en el mismo ambito: este draw no va)
		++e.omitidos;
		return;
	}
	if (e.cam == 0) e.cam = cam;
	else if (e.cam != cam) e.mezcla_camara = true;
	e.dibujos.push_back(d);
}

void OnAbort(uint32_t cap) {
	if (cap >= RenderNativo::MaxCaps) return;
	g_est[cap].activo = false;
	g_est[cap].dibujos.clear();
}

// Al cerrarse el ambito: graba la lista (este hilo, su pool) y la asocia a su punto de fin; un punto de inicio vacio en su
// primer draw descrito (el hilo de render prepara ahi la imagen propia A con la profundidad de antes y publica el estado
// dinamico de sus draws).
void OnClose(uint32_t cap, const uint32_t* cmd_fin) {
	if (cap >= RenderNativo::MaxCaps) return;
	Estado& e = g_est[cap];
	if (!e.activo) return;
	e.activo = false;
	if (e.gbuffer || e.dibujos.empty() || e.slot >= Slots) return;
	const uint32_t slot = e.slot;
	if (Releer()) { // (12-07) filas de objetos escritas despues del paquete: las de ahora, como rn-sombras RELEER=1
		size_t w = 0;
		for (size_t k = 0; k < e.dibujos.size(); ++k) {
			Dibujo&  dr = e.dibujos[k];
			float    f[16];
			uint32_t g = 0;
			if (dr.fundido != 0 && Lee(dr.fundido, &g, 4) && g != 0) {
				g_releer[3].fetch_add(1, std::memory_order_relaxed);
				++e.omitidos;
				continue;
			}
			std::memcpy(f, dr.push, sizeof(f));
			if (dr.fila == 0 || !Lee(dr.fila, f, 48) || (dr.t3 != 0 && !Lee(dr.t3, f + 12, 16))) {
				g_releer[2].fetch_add(1, std::memory_order_relaxed);
				++e.omitidos;
				continue;
			}
			const bool igual = std::memcmp(f, dr.push, sizeof(f)) == 0;
			g_releer[igual ? 0 : 1].fetch_add(1, std::memory_order_relaxed);
			if (!igual) std::memcpy(dr.push, f, sizeof(f));
			e.dibujos[w++] = dr;
		}
		e.dibujos.resize(w);
		if (e.dibujos.empty()) return;
	}
	{ // punto de inicio (lista vacia)
		RnEnvio::Lista* l0 = RnEnvio::Abrir("DepthPrePass (inicio)");
		if (l0 == nullptr) return Suma(CSinLista);
		RnEnvio::Cerrar(l0);
		if (!Registrar(e.dibujos.front().paquete, slot, TInicio, 0, 0)) {
			RnEnvio::Descartar(l0);
			return Suma(CSinLista);
		}
		if (!RnEnvio::AsociarPunto(l0, e.dibujos.front().paquete)) return Suma(CSinLista);
	}
	RnEnvio::Lista* l = RnEnvio::Abrir("DepthPrePass");
	if (l == nullptr) return Suma(CSinLista);
	// Sin grabar: un punto de fin con una lista vacia igual (el hilo de render aprende la imagen y deja de publicar).
	const auto descartar = [&](Cuenta k) {
		Suma(k);
		Suma(CDescartadas);
		RnEnvio::Descartar(l);
		RnEnvio::Lista* l2 = RnEnvio::Abrir("DepthPrePass (aprender)");
		if (l2 == nullptr) return;
		RnEnvio::Cerrar(l2);
		if (!Registrar(cmd_fin, slot, TFin, 0, 0)) {
			RnEnvio::Descartar(l2);
			return;
		}
		(void)RnEnvio::AsociarPunto(l2, cmd_fin);
	};
	if (e.mezcla_camara || e.cam == 0) return descartar(CSinCamara);
	const auto&    V      = g_vk[slot];
	const auto     pipe   = reinterpret_cast<VkPipeline>(V.pipeline.load(std::memory_order_acquire));
	const auto     pipe_i = reinterpret_cast<VkPipeline>(V.pipeline_inst.load(std::memory_order_acquire));
	const auto     layout = reinterpret_cast<VkPipelineLayout>(V.layout.load(std::memory_order_acquire));
	const uint64_t vista  = V.a_view.load(std::memory_order_acquire);
	const uint32_t ancho = V.ancho.load(std::memory_order_relaxed), alto = V.alto.load(std::memory_order_relaxed);
	if (pipe == VK_NULL_HANDLE || layout == VK_NULL_HANDLE || vista == 0 || ancho == 0) return descartar(CSinVk);
	// Vertices e indices: MALLA-NATIVA (VkBuffer ya hecho) o, si no esta, la subida al anillo de este hilo (como rn-sombras).
	struct Enlace {
		VkBuffer     vb = VK_NULL_HANDLE, ib = VK_NULL_HANDLE;
		VkDeviceSize vo = 0, io = 0;
		int32_t      voff  = 0;
		uint32_t     first = 0;
	};
	struct Subido {
		uint64_t vbase, ibase;
		uint32_t istart, icount;
		Enlace   en;
	};
	std::vector<Subido> subidos;
	const auto subir = [&](const Dibujo& dr, Enlace& en) -> bool {
		for (const auto& u: subidos)
			if (u.vbase == dr.vbase && u.ibase == dr.ibase && u.istart == dr.istart && u.icount == dr.icount) {
				en = u.en;
				return true;
			}
		const uint32_t isz = dr.index32 != 0 ? 4u : 2u;
		if (dr.icount == 0 || dr.icount > (1u << 20u)) return false;
		const uint64_t        ibytes = uint64_t {dr.icount} * isz;
		const RnEnvio::Subida si     = RnEnvio::Subir(l, ibytes, 16);
		if (si.cpu == nullptr || !Lee(dr.ibase + uint64_t {dr.istart} * isz, si.cpu, ibytes)) return false;
		uint32_t lo = ~0u, hi = 0;
		for (uint32_t i = 0; i < dr.icount; ++i) {
			const uint32_t x = isz == 4u ? static_cast<const uint32_t*>(si.cpu)[i] : static_cast<const uint16_t*>(si.cpu)[i];
			lo = std::min(lo, x), hi = std::max(hi, x);
		}
		if (lo > hi || uint64_t {hi} * 12u + 12u > uint64_t {dr.vbytes} || uint64_t {hi - lo + 1u} * 12u > (4ull << 20u)) return false;
		const uint64_t        vbytes = uint64_t {hi - lo + 1u} * 12u;
		const RnEnvio::Subida sv     = RnEnvio::Subir(l, vbytes, 16);
		if (sv.cpu == nullptr || !Lee(dr.vbase + uint64_t {lo} * 12u, sv.cpu, vbytes) || sv.bufer != si.bufer) return false;
		en = {sv.bufer, si.bufer, sv.offset, si.offset, -static_cast<int32_t>(lo), 0};
		subidos.push_back({dr.vbase, dr.ibase, dr.istart, dr.icount, en});
		Suma(CSubidas);
		Suma(CSubidaBytes, ibytes + vbytes);
		return true;
	};
	std::vector<Enlace> enl(e.dibujos.size());
	std::vector<Dyn>    dyn(e.dibujos.size());
	uint32_t            listos = 0;
	for (size_t k = 0; k < e.dibujos.size(); ++k) {
		const auto& dr = e.dibujos[k];
		if ((dr.vs == 1 && pipe_i == VK_NULL_HANDLE) || !LeerDyn(slot, dr.clave, dyn[k])) {
			if (!(dr.vs == 1 && pipe_i == VK_NULL_HANDLE)) Suma(CSinDyn);
			continue;
		}
		const uint32_t isz = dr.index32 != 0 ? 4u : 2u;
		uint64_t       vlo = 0, ilo = 0;
		void*          vg = MallaNativa::LeerListo(dr.vbase, dr.vbytes, &vlo);
		void*          ig = MallaNativa::LeerListo(dr.ibase, (uint64_t {dr.istart} + dr.icount) * isz, &ilo);
		// (12-08) LeerListo los deja FIJADOS: la fosa de MALLA-NATIVA no los destruye hasta que el trozo de esta lista se
		// recicle (lista enviada o descartada y GPU pasada de su marca). Se sueltan entonces, se usen o no.
		if (vg != nullptr) RnEnvio::AlReciclar(l, &MallaNativa::SoltarCb, vg);
		if (ig != nullptr) RnEnvio::AlReciclar(l, &MallaNativa::SoltarCb, ig);
		if (vg == nullptr || ig == nullptr || (dr.vbase - vlo) % 4u != 0 || (dr.ibase - ilo) % isz != 0) {
			if (!subir(dr, enl[k])) {
				enl[k] = {};
				Suma(CSinMalla);
				continue;
			}
		} else {
			enl[k] = {reinterpret_cast<VkBuffer>(RnSombras::BufferHandle(vg)), reinterpret_cast<VkBuffer>(RnSombras::BufferHandle(ig)),
			          dr.vbase - vlo, dr.ibase - ilo, 0, dr.istart};
		}
		++listos;
	}
	if (listos == 0) return descartar(CSinDyn);
	const RnEnvio::Subida cam = RnEnvio::Subir(l, 0x720, 256);
	if (cam.cpu == nullptr) return descartar(CSinVk);
	if (!Lee(e.cam, cam.cpu, 0x720)) return descartar(CSinCamara);
	const auto&     D  = RnEnvio::Vk();
	VkCommandBuffer cb = RnEnvio::Comandos(l);
	if (cb == VK_NULL_HANDLE) return descartar(CSinLista);
	VkRenderingAttachmentInfo depth {};
	depth.sType       = VK_STRUCTURE_TYPE_RENDERING_ATTACHMENT_INFO;
	depth.imageView   = reinterpret_cast<VkImageView>(vista);
	depth.imageLayout = VK_IMAGE_LAYOUT_DEPTH_STENCIL_ATTACHMENT_OPTIMAL;
	depth.loadOp      = VK_ATTACHMENT_LOAD_OP_LOAD;
	depth.storeOp     = VK_ATTACHMENT_STORE_OP_STORE;
	VkRenderingInfo ri {};
	ri.sType             = VK_STRUCTURE_TYPE_RENDERING_INFO;
	ri.renderArea.extent = {ancho, alto};
	ri.layerCount        = 1;
	ri.pDepthAttachment  = &depth;
	ri.pStencilAttachment = V.stencil.load(std::memory_order_relaxed) != 0 ? &depth : nullptr;
	D.vkCmdBeginRendering(cb, &ri);
	uint32_t ligado = 0;
	D.vkCmdBindPipeline(cb, VK_PIPELINE_BIND_POINT_GRAPHICS, pipe);
	VkDescriptorBufferInfo cbi {cam.bufer, cam.offset, 0x720};
	VkWriteDescriptorSet   w {};
	w.sType           = VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET;
	w.dstBinding      = 0;
	w.descriptorCount = 1;
	w.descriptorType  = VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER;
	w.pBufferInfo     = &cbi;
	D.vkCmdPushDescriptorSetKHR(cb, VK_PIPELINE_BIND_POINT_GRAPHICS, layout, 0, 1, &w);
	uint32_t clave_puesta = 0;
	uint32_t hechos       = 0;
	for (size_t k = 0; k < e.dibujos.size(); ++k) {
		if (enl[k].vb == VK_NULL_HANDLE) continue;
		const auto& dr = e.dibujos[k];
		if (dr.vs != ligado) {
			ligado = dr.vs;
			D.vkCmdBindPipeline(cb, VK_PIPELINE_BIND_POINT_GRAPHICS, ligado == 1 ? pipe_i : pipe);
		}
		if (dr.clave != clave_puesta) {
			clave_puesta = dr.clave;
			const Dyn&       d = dyn[k];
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
		}
		D.vkCmdBindVertexBuffers(cb, 0, 1, &enl[k].vb, &enl[k].vo);
		D.vkCmdBindIndexBuffer(cb, enl[k].ib, enl[k].io, dr.index32 != 0 ? VK_INDEX_TYPE_UINT32 : VK_INDEX_TYPE_UINT16);
		D.vkCmdPushConstants(cb, layout, VK_SHADER_STAGE_VERTEX_BIT, 0, sizeof(dr.push), dr.push);
		D.vkCmdDrawIndexed(cb, dr.icount, 1, enl[k].first, enl[k].voff, 0);
		++hechos;
	}
	D.vkCmdEndRendering(cb);
	RnEnvio::Cerrar(l);
	Suma(CDraws, hechos);
	Suma(COmitidos, e.omitidos + (e.dibujos.size() - hechos));
	Suma(CGrabNs, RnEnvio::AhoraNs() - e.t0);
	const uint32_t clave0 = e.dibujos.front().clave;
	if (!Registrar(cmd_fin, slot, TFin, hechos, clave0)) {
		RnEnvio::Descartar(l);
		return Suma(CSinLista);
	}
	if (!RnEnvio::AsociarPunto(l, cmd_fin)) return Suma(CDescartadas);
	Suma(CGrabadas);
}

void Informe() {
	const auto v = [](Cuenta k) { return static_cast<unsigned long long>(g_c[k].load(std::memory_order_relaxed)); };
	std::printf("[rn-prepaso] hilo del juego (acumulado): instancias %llu, listas grabadas %llu (%.3f ms de media), draws descritos %llu, "
	            "grabados %llu, omitidos %llu | descartadas %llu: sin_malla %llu sin_estado_dinamico %llu sin_vulkan %llu "
	            "sin_camara %llu sin_lista %llu | mallas subidas %llu (%.1f MB) | copias de camara anotadas %llu\n",
	            v(CInstancias), v(CGrabadas), v(CGrabadas) ? double(v(CGrabNs)) / 1e6 / double(v(CGrabadas)) : 0.0, v(CDescritos),
	            v(CDraws), v(COmitidos), v(CDescartadas), v(CSinMalla), v(CSinDyn), v(CSinVk), v(CSinCamara), v(CSinLista),
	            v(CSubidas), double(v(CSubidaBytes)) / 1e6,
	            static_cast<unsigned long long>(g_copias_notas.load(std::memory_order_relaxed)));
	uint64_t total = 0;
	for (uint32_t m = 0; m < Motivos; ++m) total += g_motivo[m].load(std::memory_order_relaxed);
	std::printf("[rn-prepaso] F3a DepthPrePass por draw (acumulado, %llu):", static_cast<unsigned long long>(total));
	for (uint32_t m = 0; m < Motivos; ++m) {
		const uint64_t n = g_motivo[m].load(std::memory_order_relaxed);
		if (n != 0) std::printf(" %s=%llu (%.1f%%)", MotivoNombres[m], static_cast<unsigned long long>(n), total ? 100.0 * double(n) / double(total) : 0.0);
	}
	std::printf("\n");
	if (Releer())
		std::printf("[rn-prepaso] RELEER al cerrar (acumulado): filas iguales %llu, cambiadas %llu, ilegibles %llu, fundido encendido %llu\n",
		            static_cast<unsigned long long>(g_releer[0].load()), static_cast<unsigned long long>(g_releer[1].load()),
		            static_cast<unsigned long long>(g_releer[2].load()), static_cast<unsigned long long>(g_releer[3].load()));
	if (const uint64_t et = g_esc_kind[0].load() + g_esc_kind[1].load() + g_esc_kind[2].load(); et != 0)
		std::printf("[escena-nativa] fase 0 (censo, imagen igual) GBuffer draws %llu: offset/listas %.1f%%, XPR indirectos %.1f%%, "
		            "otros %.1f%%, sin VS legible %llu | sustituidos 0, ms ahorrados 0.00 (la sustitucion llega en la fase 1)\n",
		            static_cast<unsigned long long>(et), 100.0 * double(g_esc_kind[0].load()) / double(et),
		            100.0 * double(g_esc_kind[1].load()) / double(et), 100.0 * double(g_esc_kind[2].load()) / double(et),
		            static_cast<unsigned long long>(g_esc_sin_vs.load()));
	// Inventario: los programas mas usados, por tipo de draw, y cuantos cubren el 90 % de los draws.
	for (uint32_t t = 0; t < Invs; ++t) {
		uint32_t idx[VistosN], n = 0;
		for (uint32_t i = 0; i < VistosN; ++i) {
			const uint64_t h = g_inv[t][i].hash.load(std::memory_order_acquire);
			if (h != 0 && h != ~uint64_t {0}) idx[n++] = i;
		}
		if (n == 0) continue;
		const auto uso = [&](uint32_t i) {
			return g_inv[t][i].n_offset.load(std::memory_order_relaxed) + g_inv[t][i].n_xpr.load(std::memory_order_relaxed) +
			       g_inv[t][i].n_otro.load(std::memory_order_relaxed);
		};
		std::sort(idx, idx + n, [&](uint32_t a, uint32_t b) { return uso(a) > uso(b); });
		uint64_t tot = 0;
		for (uint32_t k = 0; k < n; ++k) tot += uso(idx[k]);
		uint32_t para90 = 0;
		for (uint64_t acc = 0; para90 < n && acc * 10u < tot * 9u; ++para90) acc += uso(idx[para90]);
		std::printf("[rn-prepaso] INVENTARIO %s: %u distintos por contenido, %u cubren el 90%% de %llu draws (tabla llena %llu) | "
		            "FNV/dwords/offset/xpr/otros:",
		            InvNombres[t], n, para90, static_cast<unsigned long long>(tot),
		            static_cast<unsigned long long>(g_inv_lleno[t].load(std::memory_order_relaxed)));
		for (uint32_t k = 0; k < n && k < 16; ++k) {
			const auto& x = g_inv[t][idx[k]];
			std::printf(" %016llx/%u/%llu/%llu/%llu", static_cast<unsigned long long>(x.hash.load(std::memory_order_relaxed)), x.dw,
			            static_cast<unsigned long long>(x.n_offset.load(std::memory_order_relaxed)),
			            static_cast<unsigned long long>(x.n_xpr.load(std::memory_order_relaxed)),
			            static_cast<unsigned long long>(x.n_otro.load(std::memory_order_relaxed)));
		}
		std::printf("\n");
	}
}

} // namespace RnPrepaso
