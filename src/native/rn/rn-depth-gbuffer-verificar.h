#pragma once
// (RENDER-NATIVO F3) VERIFICAR del estado anadido por rn-depth-gbuffer.h (hilo de render, graphicsRun.cpp): cada campo
// que la lista del pase vio poner en su DCB se decodifica con LOS MISMOS decodificadores del emulador
// (pm4Handlers.cpp, RnDec::*) y se compara con el estado del camino PM4 (HW::Context) en ese draw. Solo lee.
#include "graphics/guest_gpu/hardwareContext.h"
#include "native/rn/render-nativo.h"
#include "native/rn/rn-depth-gbuffer.h"

namespace Libs::Graphics::RnDec { // (definidos en pm4Handlers.cpp: los decodificadores del emulador, sin copia)
HW::BlendControl   Blend(uint32_t value);
HW::DepthControl   Depth(uint32_t value);
HW::StencilControl Stencil(uint32_t value);
HW::ModeControl    Mode(uint32_t value);
HW::ColorControl   Color(uint32_t value);
HW::ColorInfo      Info(uint32_t value);
} // namespace Libs::Graphics::RnDec

namespace RnF3 {

namespace HW = Libs::Graphics::HW;

[[nodiscard]] inline float AsFloat(uint32_t v) {
	float f;
	std::memcpy(&f, &v, sizeof(f));
	return f;
}
[[nodiscard]] inline int Coord15(uint32_t v) { return static_cast<int16_t>(static_cast<uint16_t>(v & 0x7fffu)); }

// true si algun campo es distinto. `pass` y `slot` de RenderNativo (el registro de la fase 1 ya encontrado).
[[nodiscard]] inline bool Verify(const HW::Context& ctx, uint32_t pass, const uint32_t* packet) {
	using namespace Libs::Graphics;
	Ext e;
	if (pass >= MaxPasses || !Lookup(RenderNativo::Slot(reinterpret_cast<uint64_t>(packet)), packet, e)) return false;
	bool       diff = false;
	const auto bad  = [&](Field f, uint32_t idx, uint64_t want, uint64_t have) {
        if (g_diff[pass][f].fetch_add(1, std::memory_order_relaxed) == 0)
            RenderNativo::NoteExample(pass, RenderNativo::Fields, f * 100u + idx, want, have); // (campo F3 = slot/100)
        diff = true;
	};
	for (uint32_t f = 0; f < Fields; ++f)
		if ((e.set >> f & 1u) == 0) g_herencia[pass][f].fetch_add(1, std::memory_order_relaxed);
	for (uint32_t i = 1; i < 8; ++i)
		if ((e.rt_set >> i & 1u) != 0 && e.rt[i] != ctx.GetRenderTarget(i).base.addr) {
			bad(FMrt, i, e.rt[i], ctx.GetRenderTarget(i).base.addr);
			break;
		}
	for (uint32_t i = 0; i < 8; ++i)
		if ((e.info_set >> i & 1u) != 0 && !(RnDec::Info(e.info[i]) == ctx.GetRenderTarget(i).info)) {
			bad(FFormato, i, e.info[i], static_cast<uint64_t>(ctx.GetRenderTarget(i).info.format));
			break;
		}
	for (uint32_t i = 0; i < 8; ++i)
		if ((e.blend_set >> i & 1u) != 0 && !(RnDec::Blend(e.blend[i]) == ctx.GetBlendControl(i))) {
			bad(FMezcla, i, e.blend[i], ctx.GetBlendControl(i).enable ? 1u : 0u);
			break;
		}
	if ((e.set >> FMascara & 1u) != 0 && e.mask != ctx.GetRenderTargetMask()) bad(FMascara, 0, e.mask, ctx.GetRenderTargetMask());
	if ((e.set >> FColorCtl & 1u) != 0 && !(RnDec::Color(e.color_ctl) == ctx.GetColorControl()))
		bad(FColorCtl, 0, e.color_ctl, ctx.GetColorControl().mode);
	if ((e.set >> FDepth & 1u) != 0 && !(RnDec::Depth(e.depth) == ctx.GetDepthControl()))
		bad(FDepth, 0, e.depth, ctx.GetDepthControl().zfunc);
	if ((e.set >> FStencil & 1u) != 0 && !(RnDec::Stencil(e.stencil) == ctx.GetStencilControl()))
		bad(FStencil, 0, e.stencil, ctx.GetStencilControl().stencil_fail);
	if ((e.set >> FRaster & 1u) != 0 && !(RnDec::Mode(e.raster) == ctx.GetModeControl()))
		bad(FRaster, 0, e.raster, ctx.GetModeControl().cull_back ? 1u : 0u);
	if ((e.set >> FStencilRef & 1u) != 0) {
		const auto& m = ctx.GetStencilMask();
		if (e.srm != 0xffffffffu) {
			const uint32_t have = uint32_t {m.stencil_testval} | uint32_t {m.stencil_mask} << 8u |
			                      uint32_t {m.stencil_writemask} << 16u | uint32_t {m.stencil_opval} << 24u;
			if (have != e.srm) bad(FStencilRef, 0, e.srm, have);
		}
		if (e.srm_bf != 0xffffffffu) {
			const uint32_t have = uint32_t {m.stencil_testval_bf} | uint32_t {m.stencil_mask_bf} << 8u |
			                      uint32_t {m.stencil_writemask_bf} << 16u | uint32_t {m.stencil_opval_bf} << 24u;
			if (have != e.srm_bf) bad(FStencilRef, 1, e.srm_bf, have);
		}
	}
	const auto& sv = ctx.GetScreenViewport();
	const auto& v  = sv.viewports[0];
	if (e.vp_set != 0) {
		const float have[8] = {v.xscale, v.xoffset, v.yscale, v.yoffset, v.zscale, v.zoffset, v.zmin, v.zmax};
		for (uint32_t i = 0; i < 8; ++i)
			if ((e.vp_set >> i & 1u) != 0) {
				uint32_t h;
				std::memcpy(&h, &have[i], sizeof(h));
				if (h != e.vp[i]) { // (bit a bit: mismo float)
					bad(FViewport, i, e.vp[i], h);
					break;
				}
			}
	}
	if (e.sc_set != 0) {
		const int have[4][2] = {{v.viewport_scissor_left, v.viewport_scissor_top},
		                        {v.viewport_scissor_right, v.viewport_scissor_bottom},
		                        {sv.generic_scissor_left, sv.generic_scissor_top},
		                        {sv.generic_scissor_right, sv.generic_scissor_bottom}};
		for (uint32_t i = 0; i < 4; ++i)
			if ((e.sc_set >> i & 1u) != 0 && (Coord15(e.sc[i]) != have[i][0] || Coord15(e.sc[i] >> 16u) != have[i][1])) {
				bad(FScissor, i, e.sc[i], static_cast<uint64_t>(static_cast<uint32_t>(have[i][0]) & 0xffffu) |
				                              static_cast<uint64_t>(static_cast<uint32_t>(have[i][1]) & 0xffffu) << 16u);
				break;
			}
	}
	return diff;
}

} // namespace RnF3
