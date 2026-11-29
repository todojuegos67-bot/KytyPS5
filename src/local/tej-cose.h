#pragma once
// (tej-cose) KYTY_TEJ=4, FASE 2 PASO B: el render COSE de verdad los paquetes de 64 draws del trabajador.
// Lo incluye tej.h DENTRO de namespace Tej, despues de RealWhy (usa Packet, Slot, EffAcc, g_eff, RealWhy).
// (B2) El trabajador corta el paquete en el draw siguiente a cualquier trabajo no-draw suyo (vkCmd no-draw, hueco,
// dispatch, marca) y se queda con los draws de antes (>= KeepMin); la cola no-draw la graba el render por su camino
// despues de la lista (mismo orden). VERIFICA y la ventana solo cuentan trabajo antes del primer draw o entre draws.
// En el primer draw de un paquete publicado (GpuDraw) que pasa TODO:
//  - embudo F1d (registros de draws + rangos/epocas), sin huecos de draw ni de otro tipo, sin dispatches, lista completa
//    (sin @hueco ni llamada no capturable), sonda del trabajador sin barreras/copias/dispatch/Begin/EndRendering dentro,
//    sin run de draws indirectos que cruce el borde;
//  - F2p (RealWhy: metadatos, lecturas limpias por valor, sets retirados, cadenas, esperas) contra TODOS los efectos del
//    render desde que el trabajador empezo la DCB (no 1/32 como la medida);
//  - nada de lo que Before haria salvo subir lo actual: sin rangos escritos, BDA, invalidaciones;
//  - cada imagen que usa, en el render con el mismo estado de barrera que el trabajador vio; el render dentro de un
//    rendering compatible con el del trabajador (RenderingWith); todos los sets ligados anotados por la traduccion;
// el render: sube lo actual (EnsureBufferContents de p.cur y de lo escrito en CPU desde entonces sobre sus buffers, como
// Before), REPRODUCE la lista del trabajador en su command buffer real (TejReplayReal: mismo orden que su grabacion),
// toca en el LRU sus imagenes y buffers (After), invalida su estado grabado (InvalidateGraphicsState, native XPR,
// observador) y SALTA los PM4 de draw del paquete (graphicsRun: el cursor avanza sin traducir; el resto de PM4 - estado,
// etiquetas - por su camino normal). Al acabar la ventana comprueba que el render no grabo trabajo dentro (orden).
// Los anillos/objetos del trabajador viven hasta el tick del command buffer del render (TejCoser::HoldPublish).
// VERIFICACION: 1 de cada 16 paquetes que se coserian NO se cose: el render lo traduce por su camino normal y se compara
// con la lista del trabajador (sombra alineada por ID, por contenido; tej-coser). Una diferencia que no sea solo de push
// apagara el cose el resto de la partida ('[tej] VERIFICA: ... cose apagado'); solo push (bloque de anillo sin contenido
// apuntado) se cuenta, y si pasa del 25 % de las verificaciones (>= 8) tambien apaga.
#include <string>
#include <unordered_map>
#include <algorithm>
#include <vector>
#include <cstdio>
#include "graphics/host_gpu/renderer/image/image.h"
#include "local/draw-state-observer.h"
#include "local/tej-gancho.h" // (tej-corte)
#include "local/tej-barrera.h" // (tej-barrera2)
#ifdef KYTY_LOCAL_VULKAN_RECORDING
#include "local/vulkan-recording.h"
#endif

namespace TejCose {

using Libs::Graphics::CommandProcessor;
using Libs::Graphics::RenderContext;

enum M : uint32_t {
	// motivos de no coser (por paquete candidato, en orden)
	MFunnel, MHoles, MHolesOther, MDisp, MNoList, MCap, MCapBad, MProbe, MNoRendering, MRun, MReal, MWrite, MBda, MInv,
	MImgList, MImgState, MCompat, MReplayBad, MSet, MVerify, MBefore, MShort, MHook, MCount,
	// contadores
	CCand = MCount, CPk, CDraws, CReplayTicks, CBeforeTicks, CCheckTicks, CVer, CVerOk, CVerDiff, CVerPush, CVerRender,
	CVerAbandon, CWinWork, CStateEnd, CStateEndOk, CEnsure,
	// (tej-cose B2) paquetes cortados (candidatos y cosidos), draws que dejaron fuera; estado de imagen por campo
	CCut, CCutPk, CCutDraws, CCutLost, CImgSerial, CImgLayout, CImgAccess, CImgStage, CImgGuest, CImgSub,
	// (tej-cheque) desglose de comprobar (ticks) y cuantos van al recorrido completo
	CTkScan, CTkEp, CTkFull, CTkImg, CTkCompat, CTkBuf, CScanN, CEpN, CEpFall, CEpLost, CBufFall, CPreNone,
	// (tej-corte) verificaciones con trabajo dentro SOLO de ganchos solo-render (aprendido, no apaga); F1d por componente
	CVerHook, CF1Gfx, CF1Cs, CF1Buf, CF1Img, CF1Map,
	// (tej-techo) candidatos por draws que se quedan: 1-3, 4-7, 8-15, 16-31, >= 32
	CKb0, CKb1, CKb2, CKb3, CKb4,
	// (tej-vb) candidatos tambien con el cose apagado (antes de Enabled) y su F1d; por que la epoca cae al recorrido completo
	CAll, CAllF1d, CAllKeep, CFallH, CFallG, CFallS, CN
};
inline constexpr const char* MName[MCount] = {
    "embudo F1d", "huecos de draw", "huecos no-draw", "dispatches", "sin listas", "sin captura", "llamada no capturable",
    "sonda (barrera/copia/dispatch/Begin/End dentro)", "trabajador fuera de rendering", "run indirecto en el borde",
    "F2p (efectos del render)", "rangos escritos", "BDA", "invalidaciones", "imagen sin overlay", "estado de imagen distinto",
    "rendering del render distinto", "lista mal formada", "set no anotado", "verificacion (se traduce)",
    "subida rompio el rendering", "corto (menos de KeepMin draws)",
    "rendering con gancho solo-render del port (aprendido)"};
inline uint64_t g_c[CN] {}; // (solo el hilo de render)
inline void     Add(uint32_t k, uint64_t v = 1) { g_c[k] += v; }
inline uint64_t g_why[Tej::RN] {}; // motivos F2p (RealWhy)

inline std::atomic<bool> g_off {false};
// El render esta dentro de un cubo de la cascada de sombras nativa (marcas NATV, ds-nativo-sombras): sus draws los
// resuelve el ejecutor nativo, el trabajador no lo sabe: no se cose.
inline bool g_nat_open = false;
inline bool              g_sewn_dcb = false;

[[nodiscard]] inline uint32_t KeepMinR() { return Tej::KeepMin; }

[[nodiscard]] inline bool Enabled() {
	if (!TejCoser::Wanted4() || g_off.load(std::memory_order_relaxed)) return false;
	return Tej::Mode() == 1 || Tej::g_ab_on.load(std::memory_order_relaxed);
}

// Ventana del paquete cosido (solo el hilo de render).
struct Win {
	bool     on = false, at_end = false;
	uint64_t end_key = 0, work0 = 0, work_end = 0;
	char     why[900] = "";
	uint32_t left = 0;
	const Tej::Slot* slot = nullptr;
	uint32_t next = 0; // indice del paquete siguiente en la ranura
};
inline Win g_win;
inline RenderContext* g_r = nullptr;

// Efectos del render desde que el trabajador empezo la DCB (todo, no muestreado).
struct Eff {
	Tej::EffAcc all;
	uint64_t    from = ~uint64_t {0}, serial = 0;
	bool        lost = false;
};
inline Eff g_e;
inline TejEpoca::State g_ep; // (tej-cheque: tablas de epocas, solo el render)

inline void Kill(const char* what) {
	if (g_off.exchange(true, std::memory_order_relaxed)) return;
	std::printf("[tej] VERIFICA: diferencia %s: cose apagado el resto de la partida\n", what);
	std::fflush(stdout);
}

inline void Forget(RenderContext& r) {
	auto& sch = r.GetCommandScheduler();
	if (Libs::Graphics::CommandScheduler::ThreadRecorder() == nullptr && sch.Active() && !sch.Current().IsInvalid())
		sch.Current().InvalidateGraphicsState();
	r.GetRenderExecutor().NativeXprForgetState();
	Libs::Graphics::DrawStateObserver::Invalidate();
}

inline void Verdict() {
	const int v = std::exchange(TejCoser::g_vres, 0);
	if (v == 0) return;
	if (v == 1) Add(CVerOk);
	else if (v == 3) Add(CVerPush);
	else if (v == 5) Add(CVerAbandon);
	else if (v == 4 && TejCoser::g_vport_only) {
		// (tej-corte) Solo ganchos solo-render del port dentro: su rendering ya esta aprendido (TejGancho::Who), Try no
		// lo cosera mas. El detalle va una vez (diagnostico).
		Add(CVerHook);
		static uint32_t shown = 0;
		if (shown++ < 4) std::printf("[tej] VERIFICA: trabajo de gancho solo-render dentro (aprendido, sigue): %s\n", TejCoser::g_vdetail);
	} else if (v == 4) {
		char m[1100];
		std::snprintf(m, sizeof(m), "el render grabo trabajo no-draw dentro del paquete: %s", TejCoser::g_vdetail);
		Add(CVerRender), Kill(m);
	}
	else Add(CVerDiff), Kill("en draws/args/pipeline/sets/VB-IB/estado dinamico (comparacion alineada por contenido)");
	const uint64_t n = g_c[CVerOk] + g_c[CVerPush] + g_c[CVerDiff] + g_c[CVerRender];
	if (n >= 8 && g_c[CVerPush] * 4 > n) Kill("solo en push, en mas del 25 % de las verificaciones");
}

inline void CloseWin(const CommandProcessor* cp, uint64_t key) {
	auto& w = g_win;
	if (!w.on) return;
	w.on = false;
#ifdef KYTY_LOCAL_VULKAN_RECORDING
	// (tej-cose B2) Solo el trabajo grabado ENTRE los draws saltados (hasta el ultimo): el de despues (cola, PM4 que no
	// son draws tras el ultimo draw del paquete) va despues de la lista, en el mismo orden que por el camino normal.
	if (!w.at_end) {
		const TejCoser::Probe pr = TejCoser::Stop();
		w.work_end               = LocalVulkanRecording::RecordedWork();
		if (pr.nd != 0) TejCoser::Detail(w.why, sizeof(w.why), pr);
	}
	if (w.work_end != w.work0) {
		char m[1100];
		std::snprintf(m, sizeof(m), "el render grabo trabajo Vulkan entre los draws de la ventana cosida (orden): %s", w.why);
		Add(CWinWork), Kill(m);
	}
#endif
	if (g_r != nullptr) Forget(*g_r);
	// El estado del render al acabar = el que el trabajador tenia al empezar el paquete siguiente (diagnostico).
	if (cp != nullptr && w.slot != nullptr && w.next < w.slot->count.load(std::memory_order_acquire)) {
		const auto& n = w.slot->pk[w.next];
		if (n.key == key && n.cp) {
			Add(CStateEnd);
			if (cp->SameGraphicsState(*n.cp)) Add(CStateEndOk);
		}
	}
}

// Primero en cada GpuDraw del render.
inline void Tick(const CommandProcessor& cp, uint64_t key) {
	if (g_win.on && (key >= g_win.end_key || g_win.left == 0)) CloseWin(&cp, key);
	if (TejCoser::g_vres != 0) Verdict();
}
// Despues de GpuDraw: true = este draw PM4 es del paquete cosido (graphicsRun lo salta).
[[nodiscard]] inline bool Skip(uint64_t key) {
	auto& w = g_win;
	if (!w.on || key >= w.end_key || w.left == 0) return false;
	if (--w.left == 0) { // (tej-cose B2) ultimo draw del paquete: lo grabado hasta aqui estaria fuera de orden
		w.at_end = true;
#ifdef KYTY_LOCAL_VULKAN_RECORDING
		const TejCoser::Probe pr = TejCoser::Stop();
		w.work_end               = LocalVulkanRecording::RecordedWork();
		if (pr.nd != 0) TejCoser::Detail(w.why, sizeof(w.why), pr);
#endif
	}
	return true;
}

[[nodiscard]] inline bool SameImg(const Libs::Graphics::VulkanImageState& a, const Libs::Graphics::VulkanImageState& b) {
	return a.layout == b.layout && a.access_mask == b.access_mask && a.pl_stage == b.pl_stage && a.guest == b.guest;
}

inline void ImgWhy(const Libs::Graphics::VulkanImageState& r, const Libs::Graphics::VulkanImageState& w) {
	Add(r.layout != w.layout ? CImgLayout : r.access_mask != w.access_mask ? CImgAccess : r.pl_stage != w.pl_stage ? CImgStage : CImgGuest);
}

// En el punto de cose (render). true = cosido: la ventana queda abierta y los draws del paquete se saltan.
// (tej-f1d, solo KYTY_TECHO=1, hilo de render) Que registros fallan en F1d (DiffState render/trabajador por nombre, cada
// fallo) y por que son cortos los candidatos (< KeepMin): draws del paquete, si se corto y la primera no-draw que lo corto.
struct F1dDiag {
	std::unordered_map<std::string, uint64_t> regs;
	uint64_t                                  fails = 0, names = 0;
	uint64_t                                  short_n = 0, short_cut = 0, short_draws[5] {};
	std::unordered_map<std::string, uint64_t> cut_by;
};
inline F1dDiag g_f1d;
inline void F1dPrint(double f) {
	if (!TejGancho::TechoOn()) return;
	auto& d = g_f1d;
	const auto top = [](const std::unordered_map<std::string, uint64_t>& m, double f) {
		std::vector<std::pair<uint64_t, std::string>> v;
		for (const auto& [k, n]: m) v.emplace_back(n, k);
		std::sort(v.begin(), v.end(), [](const auto& a, const auto& b) { return a.first > b.first; });
		for (size_t i = 0; i < v.size() && i < 10; ++i) std::printf(" [%s] %.2f", v[i].second.c_str(), v[i].first / f);
	};
	std::printf("[tej-f1d] fallos por registros %.1f/fot (%.1f nombres/fallo), top /fot:", d.fails / f,
	            d.fails != 0 ? static_cast<double>(d.names) / d.fails : 0.0);
	top(d.regs, f);
	std::printf(" | cortos %.1f/fot: cortados %.1f, draws del paquete 1 %.1f 2 %.1f 3 %.1f 4+ %.1f (0 %.1f), cortados por:", d.short_n / f,
	            d.short_cut / f, d.short_draws[1] / f, d.short_draws[2] / f, d.short_draws[3] / f, d.short_draws[4] / f,
	            d.short_draws[0] / f);
	top(d.cut_by, f);
	std::printf("\n");
	d = {};
}

inline bool Try(const Tej::Packet& p, uint32_t pk_index, const Tej::Slot& s, const CommandProcessor& cp, RenderContext& r,
                uint32_t f1d_fail, bool no_holes, uint32_t sewn) {
	const bool f1d = f1d_fail == 0;
	g_r = &r;
	if (g_win.on) CloseWin(&cp, p.key);
	// (tej-vb) la medida vale tambien tras apagar VERIFICA (o en la ventana A): candidatos, F1d y tamano
	Add(CAll);
	if (f1d) Add(CAllF1d);
	if (f1d && p.coser.keep >= KeepMinR()) Add(CAllKeep);
	if (!Enabled()) return false;
	const uint64_t t0 = __rdtsc();
	struct T {
		uint64_t t;
		~T() { Add(CCheckTicks, __rdtsc() - t); }
	} timer {t0};
	Add(CCand);
	const auto& c = p.coser;
	(void)no_holes, (void)sewn;
	// (tej-cose B2) Lo que se queda: los `keep` draws de antes del trabajo no-draw (paquete cortado) o todos.
	const uint32_t keep = c.keep;
	if (c.cut) Add(CCut), Add(CCutLost, p.draws - keep);
	Add(keep < 4 ? CKb0 : keep < 8 ? CKb1 : keep < 16 ? CKb2 : keep < 32 ? CKb3 : CKb4);
	if (!f1d && (f1d_fail & 1u) && TejGancho::TechoOn()) { // (tej-f1d)
		++g_f1d.fails;
		cp.DiffState(*p.cp, [](const char* name) { ++g_f1d.regs[name], ++g_f1d.names; });
	}
	if (f1d && keep < KeepMinR() && TejGancho::TechoOn()) { // (tej-f1d)
		++g_f1d.short_n, ++g_f1d.short_draws[p.draws < 4 ? p.draws : 4];
		if (c.cut) ++g_f1d.short_cut, ++g_f1d.cut_by[c.probed ? TejCoser::NdName(c.probe.post_id) : "sin sonda"];
	}
	if (!f1d) {
		// (tej-corte) por componente (el primero que falla): 1 registros de draws, 2 CS, 4 buffers, 8 imagenes, 16 mapeos
		Add(f1d_fail & 1u ? CF1Gfx : f1d_fail & 2u ? CF1Cs : f1d_fail & 4u ? CF1Buf : f1d_fail & 8u ? CF1Img : CF1Map);
		return Add(MFunnel), false;
	}
	if (keep < KeepMinR()) return Add(MShort), false;
	if (c.k_holes != 0) return Add(MHoles), false;
	if (c.k_other != 0) return Add(MHolesOther), false;
	if (c.k_disp != 0) return Add(MDisp), false;
	if (g_nat_open) return Add(MHolesOther), false;
	if (!p.lists) return Add(MNoList), false;
	if (!c.cap_on || c.cap.empty()) return Add(MCap), false;
	if (c.cap_bad) return Add(MCapBad), false;
	if (!c.probed || !c.probe.SecondaryOk() || c.probe.draws == 0) return Add(MProbe), false;
	if (!c.rs_on) return Add(MNoRendering), false;
	if (p.run_open || cp.DrawRunSkip() != 0) return Add(MRun), false;
	// (tej-cheque) F2p por EPOCAS: el render apunta sus efectos nuevos en las tablas de cubos (una vez cada uno, no por
	// paquete) y contrasta los cubos que el trabajador preparo. Solo si algun cubo cambio desde el inicio de la DCB del
	// trabajador: recorrido completo de siempre (efectos acumulados + RealWhy). Sin tocar: RealWhy sin efectos (metadatos,
	// cadenas, esperas: lo que no depende del registro).
	const uint64_t from = s.eff_from.load(std::memory_order_relaxed);
	const uint64_t ser  = s.serial.load(std::memory_order_relaxed);
	const auto     full = [&]() -> Tej::EffAcc& {
		auto& e = g_e;
		if (e.from != from || e.serial != ser) {
			e.from = from, e.serial = ser;
			e.lost = !Tej::t_eff_owner || from < Tej::g_eff.base || from <= Tej::g_ec.gap_end;
			e.all.Reset(from);
		}
		if (Tej::t_eff_owner) e.all.TakeTo(Tej::g_eff, ~uint64_t {0});
		return e.all;
	};
	bool buf_hit = true;
	{
		const bool lost = !Tej::t_eff_owner || from < Tej::g_eff.base || from <= Tej::g_ec.gap_end;
		if (lost) return Add(MReal), ++g_why[1], false;
		uint64_t ts = __rdtsc();
		auto&    st = g_ep;
		{
			const auto& log = Tej::g_eff;
			const uint64_t end = log.End();
			st.Prepare(log.base, end);
			using K = Libs::Graphics::Spec::EffectsLog::Kind;
			for (; st.scan < end; ++st.scan) {
				const auto& x = log.entries[st.scan - log.base];
				st.Feed(st.scan, x.kind == K::GpuWrite ? 0 : x.kind == K::HostWrite ? 1 : 2, x.address, x.size);
				Add(CScanN);
			}
		}
		uint64_t t1 = __rdtsc();
		Add(CTkScan, t1 - ts);
		const auto ck = p.epg.ok ? st.Check(p.epg, from) : TejEpoca::State::R {true, true, true, true, true};
		Add(CEpN);
		buf_hit = ck.hit_b;
		const bool hit = ck.lost || ck.hit_h || ck.hit_g || ck.hit_s;
		uint32_t   why = 0;
		if (!hit) {
			static const Tej::EffAcc none {};
			why = Tej::RealWhy(p, r, none, false);
			Add(CTkEp, __rdtsc() - t1);
		} else {
			Add(CEpFall);
			if (ck.lost) Add(CEpLost);
			else if (ck.hit_g) Add(CFallG);
			else if (ck.hit_h) Add(CFallH);
			else Add(CFallS);
			why = Tej::RealWhy(p, r, full(), g_e.lost);
			Add(CTkFull, __rdtsc() - t1);
		}
		if (why != 0) return Add(MReal), ++g_why[why < Tej::RN ? why : 0], false;
	}
	(void)buf_hit;
	if (!p.wr.empty()) return Add(MWrite), false;
	if (p.n_bda != 0 || p.bda_all) return Add(MBda), false;
	if (p.n_inv != 0) return Add(MInv), false;
	if (!p.ist_ok) return Add(MImgList), false;
	const uint64_t ti = __rdtsc();
	for (const auto& i: p.ist) {
		if (i.image == nullptr || i.image->serial != i.serial) return Add(MImgState), Add(CImgSerial), false;
		const Libs::Graphics::Image::StateLock lock(*i.image);
		const auto&                            b = i.image->backing;
		// (tej-cose B2) El grupo de transito ya no se exige: es el numero de la llamada a CommitBindings que la puso (por
		// hilo) y solo se compara con el grupo ACTUAL (deduplicar dentro de una misma llamada, Image::GetBarriers); el de
		// una llamada pasada nunca es el de una futura, asi que no cambia ninguna barrera despues del paquete.
		if (!SameImg(b.state, i.state)) return Add(MImgState), ImgWhy(b.state, i.state), false;
		if (b.subresource_states.size() != i.sub.size()) return Add(MImgState), Add(CImgSub), false;
		for (size_t k = 0; k < i.sub.size(); ++k)
			if (!SameImg(b.subresource_states[k], i.sub[k]))
				return Add(MImgState), ImgWhy(b.subresource_states[k], i.sub[k]), false;
	}
	// (tej-barrera2) una imagen que el render transiciono dentro de paquetes por la traduccion normal: no se cose
	if (TejBarrera::Full()) return TejBarrera::g_refused.fetch_add(1, std::memory_order_relaxed), Add(MImgState), false;
	for (const auto& i: p.ist)
		if (TejBarrera::Has(reinterpret_cast<uint64_t>(static_cast<VkImage>(i.image->backing.image))))
			return TejBarrera::g_refused.fetch_add(1, std::memory_order_relaxed), Add(MImgState), false;
	const uint64_t tc0 = __rdtsc();
	Add(CTkImg, tc0 - ti);
	auto& sch = r.GetCommandScheduler();
	if (Libs::Graphics::CommandScheduler::ThreadRecorder() != nullptr || !sch.Active() || sch.Current().IsInvalid())
		return Add(MCompat), false;
	auto& cb = sch.Current();
	const bool rw = cb.IsRendering() && cb.RenderingWith(c.rs);
	Add(CTkCompat, __rdtsc() - tc0);
	if (!rw) return Add(MCompat), false;
	// (tej-corte) un gancho solo-render cerro antes este rendering entre draws: al coser no correria.
	for (uint32_t k = 0; k < TejCoser::t_bar_n; ++k) TejGancho::Learn(TejCoser::t_bar_keys[k]); // (tej-barrera)
	TejCoser::t_bar_n = 0;
	if (TejGancho::Full() || TejGancho::Has(TejGancho::Key(cb.CurrentRenderState())))
		return ++TejGancho::g_refused, TejGancho::PosArm(p.coser.end_key, p.draws), Add(MHook), false;
#ifndef KYTY_LOCAL_VULKAN_RECORDING
	return Add(MReplayBad), false;
#else
	// (tej-cheque) Pre-pasada (lista bien formada, sets ligados todos anotados): la hizo el TRABAJADOR al cerrar.
	if (p.pre == 0) return Add(CPreNone), Add(MReplayBad), false;
	if (p.pre == 2) return Add(MReplayBad), false;
	if (p.pre != 1) return Add(MSet), false;
	TejBarrera::t_ver_imgs.clear(); // (tej-barrera2: el paquete verificado antes ya acabo)
	// Verificacion: 1 de cada 16 que se coserian se traduce por el camino normal y se compara.
	static uint32_t vk = 0;
	if ((vk++ & 15u) == 15u) {
		if (TejCoser::g_live.on) TejCoser::Finish(false);
		Verdict();
		TejBarrera::t_ver_imgs.clear(); // (tej-barrera2) imagenes de p.ist del paquete que se verifica
		for (const auto& i: p.ist) TejBarrera::t_ver_imgs.push_back(reinterpret_cast<uint64_t>(static_cast<VkImage>(i.image->backing.image)));
		TejCoser::g_vwant = true;
		TejCoser::RenderOpen(c, keep, true, true, r);
		if (!TejCoser::g_live.on) TejCoser::g_vwant = false;
		else Add(CVer);
		return Add(MVerify), false;
	}
	// Before: lo que la traduccion encontro sucio de CPU y lo que el render escribio en la CPU desde entonces sobre sus
	// buffers, hecho actual (como Speculation::Before). Si eso cerro el rendering, no se cose (el render traduce).
	{
		const uint64_t b0 = __rdtsc();
		auto&          bc = r.GetBufferCache();
		for (const auto& [b, e]: p.cur)
			if (e > b) bc.EnsureBufferContents(b, e - b), Add(CEnsure);
		// (tej-sucio) Buffers del paquete que la CPU del juego ensucio DESPUES de que el trabajador lo tradujera (no estan en
		// p.cur ni en las escrituras del render): la traduccion normal los subiria en medio (log 20261129-204230-786:
		// End+barrera+CopyBuffer+barrera+Begin tras 40 de 57 draws y VERIFICA apagaba). Se suben aqui igual que alli; si
		// eso cierra el rendering, el paquete no se cose (comprobacion de abajo).
		for (const auto& [b, e]: p.bufs)
			if (e > b && bc.IsRegionCpuModified(b, e - b)) bc.EnsureBufferContents(b, e - b), Add(CEnsure);
		// (tej-cheque) solo si algun cubo de sus buffers tiene escritura CPU del render desde 'from' (si no, vacio)
		if (buf_hit) Add(CBufFall);
		const uint64_t tb0 = __rdtsc();
		if (buf_hit && !full().hw.Empty())
			for (const auto& [b, e]: p.bufs)
				if (e > b)
					g_e.all.hw.ForEachIntersection(b, e - b, [&](Libs::Graphics::RangeSet::Range w) {
						bc.EnsureBufferContents(w.address, w.size), Add(CEnsure);
					});
		Add(CTkBuf, __rdtsc() - tb0);
		Add(CBeforeTicks, __rdtsc() - b0);
		if (sch.Current().IsInvalid() || !sch.Current().IsRendering() || !sch.Current().RenderingWith(c.rs))
			return Add(MBefore), false;
	}
	auto&          cur = sch.Current();
	const uint64_t r0  = __rdtsc();
	auto           own = std::make_shared<const std::vector<std::shared_ptr<const void>>>(c.own);
	const bool     ok  = LocalVulkanRecording::TejReplayReal(c.cap.data(), c.cap.size(),
	                                                         static_cast<VkCommandBuffer>(cur.Handle()), std::move(own));
	Add(CReplayTicks, __rdtsc() - r0);
	Forget(r);
	if (!ok) {
		Kill("la lista del trabajador fallo al grabarla en el buffer real (la pre-pasada la acepto)");
		return Add(MReplayBad), false; // (ya grabado en parte: el render traduce el resto; se apaga)
	}
	// After: LRU de lo usado.
	auto& tc = r.GetTextureCache();
	for (const auto& [im, serial]: p.tim) tc.TouchSpeculated(*im, serial);
	auto& bc = r.GetBufferCache();
	for (const auto id: p.tbuf) bc.TouchSpeculated(id);
	auto& w  = g_win;
	w.on     = true;
	w.at_end = false, w.work_end = 0, w.why[0] = 0;
	w.end_key = c.end_key;
	w.left   = keep;
	w.slot   = &s;
	w.next   = pk_index + 1;
	w.work0  = LocalVulkanRecording::RecordedWork();
	if (TejCoser::g_live.on) TejCoser::Finish(false);
	TejCoser::Start(); // (tej-cose B2: detalle de lo que el render grabe entre los draws saltados)
	g_sewn_dcb = true;
	Add(CPk), Add(CDraws, keep);
	if (c.cut) Add(CCutPk), Add(CCutDraws, keep);
	return true;
#endif
}

// Fin de una DCB de la cola 0 en el render: cierra la ventana y publica el tick de retencion.
inline void DcbEnd(uint64_t serial, RenderContext* r) {
	if (!TejCoser::Wanted4()) return;
	CloseWin(nullptr, 0);
	if (TejCoser::g_vres != 0) Verdict();
	uint64_t tick = 0;
	if (g_sewn_dcb && r != nullptr) tick = r->GetCommandScheduler().CurrentTick();
	g_sewn_dcb = false;
	TejCoser::HoldPublish(serial, tick);
}

inline void Print(double frames, double ns_per_tick, bool b_side, double delta) {
	if (!TejCoser::Wanted4() || frames <= 0) return;
	uint64_t v[CN];
	for (uint32_t i = 0; i < CN; ++i) v[i] = std::exchange(g_c[i], 0);
	uint64_t why[Tej::RN];
	for (uint32_t i = 0; i < Tej::RN; ++i) why[i] = std::exchange(g_why[i], 0);
	const double f    = frames;
	const double cand = static_cast<double>(v[CCand]);
	const auto   pc   = [&](uint64_t x) { return cand > 0 ? 100.0 * static_cast<double>(x) / cand : 0.0; };
	const double rep_ms = static_cast<double>(v[CReplayTicks]) * ns_per_tick / 1e6 / f;
	const double rep_us = v[CDraws] ? static_cast<double>(v[CReplayTicks]) * ns_per_tick / 1e3 / static_cast<double>(v[CDraws]) : 0.0;
	std::printf("[tej] F2 COSE (paso B, %s%s) | COSIDOS %.1f pk/fot = %.0f draws/fot (%.1f %% de %.1f candidatos/fot) | delta"
	            " interpolado B-A %+.3f ms/fot | coste en el render: reproducir %.3f ms/fot (%.3f us/draw), subir lo actual %.3f"
	            " ms/fot (%.1f subidas/fot), comprobar %.3f ms/fot | no cosidos (%% de candidatos):",
	            g_off.load(std::memory_order_relaxed) ? "APAGADO por VERIFICA" : b_side ? "ventana B: cose" : "ventana A: no cose",
	            Tej::Mode() == 1 ? ", siempre" : "", v[CPk] / f, v[CDraws] / f, pc(v[CPk]), cand / f, delta, rep_ms, rep_us,
	            static_cast<double>(v[CBeforeTicks]) * ns_per_tick / 1e6 / f, v[CEnsure] / f,
	            static_cast<double>(v[CCheckTicks]) * ns_per_tick / 1e6 / f);
	for (uint32_t i = 0; i < MCount; ++i)
		if (v[i] != 0) std::printf(" %s %.1f,", MName[i], pc(v[i]));
	// (tej-cose B2) paquetes cortados en el trabajo no-draw y estado de imagen distinto por campo
	std::printf(" | CORTADOS (B2): candidatos %.1f/fot (dejan fuera %.1f draws/fot), cosidos %.1f pk/fot = %.0f draws/fot |"
	            " imagen distinta por (/fot): serial %.1f, layout %.1f, acceso %.1f, etapas %.1f, guest %.1f, subrecursos %.1f",
	            v[CCut] / f, v[CCutLost] / f, v[CCutPk] / f, v[CCutDraws] / f, v[CImgSerial] / f, v[CImgLayout] / f,
	            v[CImgAccess] / f, v[CImgStage] / f, v[CImgGuest] / f, v[CImgSub] / f);
	// (tej-cheque) coste de comprobar por paquete candidato, desglosado (us/paquete); 'resto' = embudo, listas, sets,
	// verificacion, apertura de ventana (sin reproducir ni subir, que van aparte)
	{
		const double us  = cand > 0 ? ns_per_tick / 1e3 / cand : 0.0;
		const double tot = static_cast<double>(v[CCheckTicks] - std::min(v[CCheckTicks], v[CReplayTicks] + v[CBeforeTicks]));
		const double prt = static_cast<double>(v[CTkScan] + v[CTkEp] + v[CTkFull] + v[CTkImg] + v[CTkCompat]);
		const double ep  = v[CEpN] ? 100.0 * static_cast<double>(v[CEpFall]) / static_cast<double>(v[CEpN]) : 0.0;
		std::printf(" | COMPROBAR (tej-cheque) %.2f us/paquete (objetivo <= 5): apuntar efectos %.2f (%.0f efectos/fot), epocas"
		            " %.2f, recorrido completo %.2f (%.1f %% de %.1f contrastes/fot, perdidos %.1f/fot), imagenes %.2f, rendering"
		            " %.2f, resto %.2f; subida con efectos CPU encima %.1f/fot (%.2f us/paquete); pre-pasada sin hacer %.1f/fot",
		            tot * us, static_cast<double>(v[CTkScan]) * us, v[CScanN] / f, static_cast<double>(v[CTkEp]) * us,
		            static_cast<double>(v[CTkFull]) * us, ep, v[CEpN] / f, v[CEpLost] / f, static_cast<double>(v[CTkImg]) * us,
		            static_cast<double>(v[CTkCompat]) * us, std::max(0.0, tot - prt) * us, v[CBufFall] / f,
		            static_cast<double>(v[CTkBuf]) * us, v[CPreNone] / f);
	}
	std::printf(" | candidatos por draws que se quedan (/fot): 1-3 %.1f, 4-7 %.1f, 8-15 %.1f, 16-31 %.1f, >=32 %.1f",
	            v[CKb0] / f, v[CKb1] / f, v[CKb2] / f, v[CKb3] / f, v[CKb4] / f);
	std::printf(" | TODOS los candidatos (tambien apagado/ventana A) %.1f/fot: pasan F1d %.1f, y >= KeepMin %.1f | recorrido"
	            " completo por (/fot): escritura GPU en un cubo %.1f, escritura CPU en un cubo %.1f, set retirado %.1f, registro"
	            " perdido %.1f",
	            v[CAll] / f, v[CAllF1d] / f, v[CAllKeep] / f, v[CFallG] / f, v[CFallH] / f, v[CFallS] / f, v[CEpLost] / f);
	std::printf(" | F1d falla por (/fot): registros %.1f, CS %.1f, buffers %.1f, imagenes %.1f, mapeos %.1f | ganchos solo-render:"
	            " renderings aprendidos %u (lleno %llu), verificaciones con solo gancho dentro %.0f",
	            v[CF1Gfx] / f, v[CF1Cs] / f, v[CF1Buf] / f, v[CF1Img] / f, v[CF1Map] / f, TejGancho::g_n,
	            static_cast<unsigned long long>(TejGancho::g_full), static_cast<double>(v[CVerHook]));
	std::printf(" | verificaciones con solo End+Begin al mismo rendering dentro (sin trabajo, no apagan) %llu en total",
	            static_cast<unsigned long long>(TejCoser::g_vpairs));
	std::printf(" | F2p por motivo (/fot):");
	for (uint32_t i = 1; i < Tej::RN; ++i)
		if (why[i] != 0) std::printf(" %s %.1f,", Tej::RNames[i], why[i] / f);
	std::printf(" | VERIFICACIONES %.0f (iguales %.0f, solo push %.0f, distintas %.0f, render con trabajo dentro %.0f,"
	            " abandonadas %.0f) | ventana con trabajo del render %.0f | estado al acabar igual al del trabajador %.0f/%.0f |"
	            " retencion: ticks %.0f, esperas %.0f (%.2f ms), sin tick a tiempo %.0f\n",
	            static_cast<double>(v[CVer]), static_cast<double>(v[CVerOk]), static_cast<double>(v[CVerPush]),
	            static_cast<double>(v[CVerDiff]), static_cast<double>(v[CVerRender]), static_cast<double>(v[CVerAbandon]),
	            static_cast<double>(v[CWinWork]), static_cast<double>(v[CStateEndOk]), static_cast<double>(v[CStateEnd]),
	            static_cast<double>(TejCoser::g_hold_ticks.exchange(0, std::memory_order_relaxed)),
	            static_cast<double>(TejCoser::g_hold_waits.exchange(0, std::memory_order_relaxed)),
	            static_cast<double>(TejCoser::g_hold_wait_ns.exchange(0, std::memory_order_relaxed)) / 1e6,
	            static_cast<double>(TejCoser::g_hold_timeouts.exchange(0, std::memory_order_relaxed)));
	TejGancho::PosPrint(f); // (tej-gancho-pos, solo KYTY_TECHO)
	TejBarrera::Print(); // (tej-barrera2)
	F1dPrint(f); // (tej-f1d)
	if (TejGancho::TechoOn())
		std::printf("[tej-barrera] End+barrera+Begin del mismo rendering por la traduccion normal: %llu en total (renderings aprendidos, ya no se cosen)\n",
		            static_cast<unsigned long long>(TejCoser::g_bar_seen.load(std::memory_order_relaxed)));
}

} // namespace TejCose
