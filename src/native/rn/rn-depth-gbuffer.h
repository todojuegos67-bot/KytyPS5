#pragma once
// (RENDER-NATIVO F3, 12-03) PROFUNDIDAD + G-BUFFER en la lista nativa de draws (render-nativo.h, KYTY_RENDER_NATIVO=1,
// APAGADO por defecto). Pases: los ambitos "DepthPrePass" (RenderDepth 1 y 2, bloqueadores de lluvia/particulas, sus
// variantes) y "GBuffer" (RenderGBuffer) se piden con KYTY_RENDER_NATIVO_PASES=...,DepthPrePass,GBuffer (el .cmd A/B).
// Este archivo anade a cada registro de draw de la lista el ESTADO DE COLOR/MEZCLA/MRT/VIEWPORT/PROFUNDIDAD-STENCIL que
// estos pases necesitan (la fase 1 solo llevaba programas, user data, profundidad, RT0, indices y argumentos), y su
// VERIFICAR campo a campo contra el estado del camino PM4 (rn-depth-gbuffer-verificar.h, hilo de render). La imagen no
// cambia: es todo lectura.
//
// Ghidra (projelf_par1, 01.007.000):
//  - 0xa12350 / 0xa090e0 lanzan "RenderDepth" (0xa0a370 listas, 0xa0a630 XPR) y "RenderGBuffer" (0xa05430) con
//    0xa04ed0 flags 0x302 (DCB grafica propia, clase 3) => cada uno con su DCB y su ambito, como las cascadas.
//  - 0xa0a370 / 0xa0a630 / 0xa06a30 / 0xa11e70 / 0xa12860 / 0xa13110: ScopeBegin(0x999220, ctx, 3, "DepthPrePass")
//    (cadena unica 0x24a0b06: un solo pase para los 7), luego SetRenderTargets 0x912080 (tabla de la vista
//    params[7]+0xc08..0xc50, 10 qwords), ctx+0x1d8..0x200 = 3 descriptores de 16 B, SetDepthStencil 0x911ab0(ctx,
//    estado+0x218, 0xff); dibuja 0xab57d0 listas 0..4 (+ VirtualGeo 0xa57af0, particulas 0xa9c7d0) o XPR 0xab6080
//    (0x28, 0x29, 0x2a). 0xa05430: ScopeBegin(.., 6, "GBuffer") (0x24b27d3), SetRenderTargets desde params[7]+0xc58..
//    0xca0, SetDepthStencil(estado+0x298, 0x40), 0xab57d0 listas 6 y 5, VirtualGeo x2, XPR 0xab6080(0x2b), 0x913e80,
//    firma 0x912890(L2+0x2c0). Todo el estado se pone DENTRO del ambito => la captura lo ve en su DCB.
//  - Los setters del ctx (todos via 0x1d182f0 = bloque CX indirecto, cacheados por ctx[+0x8] bit0 "todo sucio" y la
//    mascara ctx[+0xc]): 0x9113a0 SetBlendState = 8 pares (CB_BLEND0..7_CONTROL, cache ctx[0xc..0x13]); 0x911900
//    raster = 1 par (PA_SU_SC_MODE_CNTL, cache ctx[0x1a]) + 2 pares de poly offset; 0x911ab0 SetDepthStencil = par
//    DB_DEPTH_CONTROL (ctx[0x1b]), par DB_STENCIL_CONTROL (ctx[0x1c]), pares DB_STENCILREFMASK/_BF (ctx[0x1d]/[0x1e], ref
//    = arg3 & 0xff); 0x911e70 viewport = 16 pares de 0x1d1f480 (escala/desplazamiento/zmin/zmax/scissor de viewport) +
//    2 pares de scissor (x,y,w,h & 0x7fff); 0x912080 SetRenderTargets = 0x11 pares por RT (CB_COLORn_*) + depth.
//  - Recursos por draw (lista 0xab57d0): 0x9819d0(W, tabla R) copia con 0x1d0cfd0 el puntero de 8 B de la tabla R al
//    hueco de user data (item 1 del layout) de cada etapa activa (W+0x18 bits 0-3 = VS/GS, bit 4 = PS) y 0x1d0dbc0 un
//    dword (0) si el shader lo pide: los V#/T#/S# viven detras de ese puntero => ya los cubre la comparacion de user
//    data GS/PS de la fase 1 (ud_gs / ud_ps).
//  - XPR 0xab6080 / 0xa1f290: la espera del cull se respeta tal cual (este archivo no la toca).
#include <atomic>
#include <cstdint>
#include <cstdio>
#include <cstring>

#include "graphics/guest_gpu/pm4.h"

namespace RnF3 {

namespace Pm4 = Libs::Graphics::Pm4;

// ---- campos anadidos ----
enum Field : uint32_t { FMrt, FFormato, FMascara, FColorCtl, FMezcla, FDepth, FStencil, FStencilRef, FRaster, FViewport, FScissor, Fields };
inline constexpr const char* FieldNames[Fields] = {"mrt1_7",  "formato_rt", "cb_target_mask", "cb_color_control", "mezcla",
                                                   "db_depth", "db_stencil", "stencil_ref",    "raster",           "viewport0",
                                                   "scissor"};

// El registro anadido de un draw (tabla paralela a la de render-nativo.h, mismo hueco, misma clave).
struct Ext {
	std::atomic<uint64_t> key {0};
	std::atomic<uint32_t> gen {0};
	uint32_t              set = 0;                 // bit por Field
	uint8_t               rt_set = 0, info_set = 0, blend_set = 0; // por slot 0..7
	uint8_t               vp_set = 0;              // xscale..zoffset (0..5), zmin (6), zmax (7)
	uint8_t               sc_set = 0;              // vport TL, vport BR, generic TL, generic BR
	uint8_t               op     = 0;              // opcode del draw
	uint64_t              rt[8] {};
	uint32_t              info[8] {}, blend[8] {};
	uint32_t              mask = 0, color_ctl = 0, depth = 0, stencil = 0, srm = 0, srm_bf = 0, raster = 0;
	uint32_t              vp[8] {}, sc[4] {};
};
inline Ext*              g_ext = nullptr;
inline std::atomic<bool> g_ext_ready {false};
[[nodiscard]] inline Ext* Table(uint32_t entries) {
	if (g_ext_ready.load(std::memory_order_acquire)) return g_ext;
	static const bool once = [entries] {
		g_ext = new Ext[entries];
		g_ext_ready.store(true, std::memory_order_release);
		return true;
	}();
	(void)once;
	return g_ext;
}

// ---- contadores por pase ----
constexpr uint32_t           MaxPasses = 32; // (= RenderNativo::MaxPasses)
enum Kind : uint32_t { KOffset, KIndirect, KMulti, KAuto, KOtro, Kinds };
inline constexpr const char* KindNames[Kinds] = {"DrawIndexOffset (listas 0xab57d0)", "DrawIndexIndirect (XPR)", "IndirectMulti",
                                                 "DrawIndexAuto", "otros"};
inline std::atomic<uint64_t> g_kind[MaxPasses][Kinds] {};
inline std::atomic<uint64_t> g_diff[MaxPasses][Fields] {};
inline std::atomic<uint64_t> g_herencia[MaxPasses][Fields] {};
inline std::atomic<uint64_t> g_mrt_max[MaxPasses] {}; // RT de color activos (max visto, mascara)

// ---- captura (hilo del juego): llamada desde RenderNativo::Emit con la sombra de la DCB ya al dia ----
// S = RenderNativo::Shadow (plantilla para no depender del orden de inclusion).
template <class S>
inline void Capture(const S& s, uint32_t pass, uint32_t slot, uint32_t entries, const uint32_t* packet) {
	Ext* const t = Table(entries);
	if (t == nullptr) return;
	Ext&           e  = t[slot];
	const uint32_t g0 = e.gen.load(std::memory_order_relaxed);
	e.gen.store(g0 | 1u, std::memory_order_relaxed);
	std::atomic_thread_fence(std::memory_order_release);
	e.key.store(0, std::memory_order_relaxed);
	const uint32_t op = (packet[0] >> 8u) & 0xffu;
	e.op              = static_cast<uint8_t>(op);
	uint32_t set      = 0;
	e.rt_set = e.info_set = e.blend_set = 0;
	for (uint32_t i = 0; i < 8; ++i) {
		const uint32_t lo = Pm4::CB_COLOR0_BASE + i * 15u, hi = Pm4::CB_COLOR0_BASE_EXT + i;
		if (i > 0 && s.HasCx(lo) && s.HasCx(hi)) {
			e.rt[i] = S::Addr(s.cx[lo], s.cx[hi]);
			e.rt_set |= 1u << i;
		}
		if (s.HasCx(Pm4::CB_COLOR0_INFO + i * 15u)) {
			e.info[i] = s.cx[Pm4::CB_COLOR0_INFO + i * 15u];
			e.info_set |= 1u << i;
		}
		if (s.HasCx(Pm4::CB_BLEND0_CONTROL + i)) {
			e.blend[i] = s.cx[Pm4::CB_BLEND0_CONTROL + i];
			e.blend_set |= 1u << i;
		}
	}
	if (e.rt_set != 0) set |= 1u << FMrt;
	if (e.info_set != 0) set |= 1u << FFormato;
	if (e.blend_set != 0) set |= 1u << FMezcla;
	const auto one = [&](uint32_t reg, Field f, uint32_t& out) {
		if (s.HasCx(reg)) {
			out = s.cx[reg];
			set |= 1u << f;
		}
	};
	one(Pm4::CB_TARGET_MASK, FMascara, e.mask);
	one(Pm4::CB_COLOR_CONTROL, FColorCtl, e.color_ctl);
	one(Pm4::DB_DEPTH_CONTROL, FDepth, e.depth);
	one(Pm4::DB_STENCIL_CONTROL, FStencil, e.stencil);
	one(Pm4::PA_SU_SC_MODE_CNTL, FRaster, e.raster);
	if (s.HasCx(Pm4::DB_STENCILREFMASK) || s.HasCx(Pm4::DB_STENCILREFMASK_BF)) {
		e.srm    = s.HasCx(Pm4::DB_STENCILREFMASK) ? s.cx[Pm4::DB_STENCILREFMASK] : 0xffffffffu;
		e.srm_bf = s.HasCx(Pm4::DB_STENCILREFMASK_BF) ? s.cx[Pm4::DB_STENCILREFMASK_BF] : 0xffffffffu;
		set |= 1u << FStencilRef;
	}
	static constexpr uint32_t VpRegs[8] = {Pm4::PA_CL_VPORT_XSCALE, Pm4::PA_CL_VPORT_XOFFSET, Pm4::PA_CL_VPORT_YSCALE,
	                                       Pm4::PA_CL_VPORT_YOFFSET, Pm4::PA_CL_VPORT_ZSCALE,  Pm4::PA_CL_VPORT_ZOFFSET,
	                                       Pm4::PA_SC_VPORT_ZMIN_0,  Pm4::PA_SC_VPORT_ZMAX_0};
	e.vp_set = 0;
	for (uint32_t i = 0; i < 8; ++i)
		if (s.HasCx(VpRegs[i])) {
			e.vp[i] = s.cx[VpRegs[i]];
			e.vp_set |= 1u << i;
		}
	if (e.vp_set != 0) set |= 1u << FViewport;
	static constexpr uint32_t ScRegs[4] = {Pm4::PA_SC_VPORT_SCISSOR_0_TL, Pm4::PA_SC_VPORT_SCISSOR_0_BR,
	                                       Pm4::PA_SC_GENERIC_SCISSOR_TL, Pm4::PA_SC_GENERIC_SCISSOR_BR};
	e.sc_set = 0;
	for (uint32_t i = 0; i < 4; ++i)
		if (s.HasCx(ScRegs[i])) {
			e.sc[i] = s.cx[ScRegs[i]];
			e.sc_set |= 1u << i;
		}
	if (e.sc_set != 0) set |= 1u << FScissor;
	e.set = set;
	std::atomic_thread_fence(std::memory_order_release);
	e.key.store(reinterpret_cast<uint64_t>(packet), std::memory_order_relaxed);
	e.gen.store((g0 | 1u) + 1u, std::memory_order_release);
	if (pass < MaxPasses) {
		const Kind k = op == Pm4::IT_DRAW_INDEX_OFFSET_2   ? KOffset
		               : op == Pm4::IT_DRAW_INDEX_INDIRECT ? KIndirect
		               : (op == Pm4::IT_DRAW_INDEX_INDIRECT_MULTI || op == Pm4::IT_DRAW_INDIRECT_MULTI) ? KMulti
		               : op == Pm4::IT_DRAW_INDEX_AUTO                                                    ? KAuto
		                                                                                                  : KOtro;
		g_kind[pass][k].fetch_add(1, std::memory_order_relaxed);
		if ((set >> FMascara & 1u) != 0) {
			const uint64_t m = e.mask;
			uint64_t       prev = g_mrt_max[pass].load(std::memory_order_relaxed);
			while ((prev | m) != prev && !g_mrt_max[pass].compare_exchange_weak(prev, prev | m, std::memory_order_relaxed)) {}
		}
	}
}

// Hilo de render: copia coherente del registro anadido del draw `packet` (true si es de ese paquete).
[[nodiscard]] inline bool Lookup(uint32_t slot, const uint32_t* packet, Ext& out) {
	if (!g_ext_ready.load(std::memory_order_acquire)) return false;
	const Ext& e = g_ext[slot];
	for (int tries = 0; tries < 3; ++tries) {
		const uint32_t g0 = e.gen.load(std::memory_order_acquire);
		if ((g0 & 1u) != 0) continue;
		if (e.key.load(std::memory_order_relaxed) != reinterpret_cast<uint64_t>(packet)) return false;
		out.set       = e.set;
		out.rt_set    = e.rt_set;
		out.info_set  = e.info_set;
		out.blend_set = e.blend_set;
		out.vp_set    = e.vp_set;
		out.sc_set    = e.sc_set;
		out.op        = e.op;
		std::memcpy(out.rt, e.rt, sizeof(out.rt));
		std::memcpy(out.info, e.info, sizeof(out.info));
		std::memcpy(out.blend, e.blend, sizeof(out.blend));
		out.mask = e.mask, out.color_ctl = e.color_ctl, out.depth = e.depth, out.stencil = e.stencil, out.srm = e.srm,
		out.srm_bf = e.srm_bf, out.raster = e.raster;
		std::memcpy(out.vp, e.vp, sizeof(out.vp));
		std::memcpy(out.sc, e.sc, sizeof(out.sc));
		std::atomic_thread_fence(std::memory_order_acquire);
		if (e.gen.load(std::memory_order_relaxed) == g0) return true;
	}
	return false;
}

// ---- informe (desde RenderNativo::MaybeReport, por pase con actividad) ----
inline void Report(uint32_t pass, const char* name) {
	if (pass >= MaxPasses) return;
	std::printf("[render-nativo] %s: F3 draws por tipo (acumulado):", name);
	for (uint32_t k = 0; k < Kinds; ++k)
		std::printf(" %s=%llu", KindNames[k], static_cast<unsigned long long>(g_kind[pass][k].load(std::memory_order_relaxed)));
	std::printf(" | CB_TARGET_MASK union 0x%llx\n", static_cast<unsigned long long>(g_mrt_max[pass].load(std::memory_order_relaxed)));
	std::printf("[render-nativo] %s: F3 estado color/mezcla/MRT/viewport/depth-stencil, distintos por campo (acumulado):", name);
	for (uint32_t f = 0; f < Fields; ++f)
		std::printf(" %s=%llu", FieldNames[f], static_cast<unsigned long long>(g_diff[pass][f].load(std::memory_order_relaxed)));
	std::printf(" | heredados:");
	for (uint32_t f = 0; f < Fields; ++f)
		std::printf(" %s=%llu", FieldNames[f], static_cast<unsigned long long>(g_herencia[pass][f].load(std::memory_order_relaxed)));
	std::printf("\n");
}

} // namespace RnF3
