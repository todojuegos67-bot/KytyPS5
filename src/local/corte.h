#pragma once
// (corte, 12-13) KYTY_CORTE=1 (apagado por defecto): FASE 0 del "corte seguro" = SOLO MEDIDA. Cuenta, por cada DCB grafica de
// la cola 0 que el juego envia, los puntos donde el estado del procesador queda en un valor CONOCIDO sin depender de lo
// anterior, para decidir con datos si la traduccion paralela sin adivinar estado puede pagar.
// Hechos del codigo (no supuestos):
//   - CLEAR_STATE (CpOpClearState) y R_CONTEXT_STATE Clear/PushClear (CpOpContextState) llaman a
//     CommandProcessor::ApplyContextStateOperation, que hace SOLO m_ctx.Reset(): los registros de CONTEXTO. Los SH
//     (m_sh_ctx: shaders, user data) y UCONFIG (m_ucfg) NO se reinician. Un corte solo es un reinicio completo si antes del
//     primer draw/dispatch del segmento se vuelven a escribir SH (SET_SH_REG*) -> se cuenta aparte ("sh_hereda").
//   - El juego (RENDER-NATIVO-MAPA: ResetQueue 0x1d0b270) emite UN CLEAR_STATE al inicio de cada DCB: los cortes son, en la
//     practica, las fronteras de DCB; dentro de una DCB grande no hay mas -> se mide ("cortes_internos").
//   - El modo 4 YA calcula el estado de registros EXACTO de cada trozo (pasada de estado en orden, speculation.h): los
//     destellos no venian del estado de registros sino del contenido de la memoria (rangos escritos por CPU/GPU leidos por
//     el trabajador antes de tiempo). Cortar en reinicios no arregla eso por si solo.
// Invariantes: solo lee las ordenes del envio (ya copiadas, inmutables) en Enqueue bajo el cerrojo de la cola; atomicos
// relajados; nada cambia en la traduccion. Apagado: una carga de un static.
#include <atomic>
#include <chrono>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <span>

#include "graphics/guest_gpu/pm4.h"

namespace Corte {

[[nodiscard]] inline bool On() {
	static const bool on = [] {
		const char* v = std::getenv("KYTY_CORTE");
		return v != nullptr && v[0] == '1';
	}();
	return on;
}
// Trabajo minimo (draws+dispatches) de un segmento para que un trabajador pague (KYTY_CORTE_MIN, 16-4096, por defecto 256).
[[nodiscard]] inline uint32_t MinWork() {
	static const uint32_t n = [] {
		const char* v = std::getenv("KYTY_CORTE_MIN");
		const long  x = v != nullptr ? std::atol(v) : 0;
		return x >= 16 && x <= 4096 ? static_cast<uint32_t>(x) : 256u;
	}();
	return n;
}

struct Totals {
	std::atomic<uint64_t> dcb {0}, clear_state {0}, ctx_clear {0}, cortes_internos {0}, autocontenidas {0}, sh_hereda {0},
	    segmentos {0}, segmentos_grandes {0}, trabajo {0}, trabajo_grande {0}, esperas {0}, ib {0};
};
inline Totals g;

[[nodiscard]] inline bool IsWork(uint32_t op) {
	using namespace Libs::Graphics::Pm4;
	switch (op) {
		case IT_DRAW_INDEX_2:
		case IT_DRAW_INDEX_OFFSET_2:
		case IT_DRAW_INDEX_AUTO:
		case IT_DRAW_INDIRECT:
		case IT_DRAW_INDEX_INDIRECT:
		case IT_DRAW_INDIRECT_MULTI:
		case IT_DRAW_INDEX_INDIRECT_MULTI:
		case IT_DISPATCH_DIRECT:
		case IT_DISPATCH_INDIRECT: return true;
		default: return false;
	}
}

inline void Report() {
	using Clock = std::chrono::steady_clock;
	static std::atomic<int64_t> last {0};
	const int64_t now  = std::chrono::duration_cast<std::chrono::milliseconds>(Clock::now().time_since_epoch()).count();
	int64_t       prev = last.load(std::memory_order_relaxed);
	if (prev == 0) { last.compare_exchange_strong(prev, now); return; }
	if (now - prev < 5000 || !last.compare_exchange_strong(prev, now)) return;
	auto take = [](std::atomic<uint64_t>& a) { return a.exchange(0, std::memory_order_relaxed); };
	const uint64_t dcb = take(g.dcb), cs = take(g.clear_state), cc = take(g.ctx_clear), ci = take(g.cortes_internos),
	               au = take(g.autocontenidas), sh = take(g.sh_hereda), se = take(g.segmentos), sg = take(g.segmentos_grandes),
	               tr = take(g.trabajo), tg = take(g.trabajo_grande), es = take(g.esperas), ib = take(g.ib);
	std::printf("[corte] 5s: dcb=%llu autocontenidas=%llu clear_state=%llu ctx_clear=%llu cortes_internos=%llu sh_hereda=%llu "
	            "segmentos=%llu (>=%u trabajo: %llu) trabajo=%llu paralelizable=%.1f%% esperas=%llu ib=%llu\n",
	            (unsigned long long)dcb, (unsigned long long)au, (unsigned long long)cs, (unsigned long long)cc,
	            (unsigned long long)ci, (unsigned long long)sh, (unsigned long long)se, MinWork(), (unsigned long long)sg,
	            (unsigned long long)tr, tr != 0 ? 100.0 * static_cast<double>(tg) / static_cast<double>(tr) : 0.0,
	            (unsigned long long)es, (unsigned long long)ib);
	std::fflush(stdout);
}

// Una DCB grafica de la cola 0 (Enqueue). Segmento = desde el inicio o desde un reinicio de contexto hasta el siguiente.
inline void OnDcb(std::span<const uint32_t> cmds, bool reset_processor) {
	using namespace Libs::Graphics::Pm4;
	uint32_t work = 0, seg_work = 0, cuts = 0;
	bool     any_work = false, sh_since_cut = reset_processor, cut_seen = reset_processor, self = reset_processor;
	bool     sh_inherit = false;
	auto     close = [&] {
        g.segmentos.fetch_add(1, std::memory_order_relaxed);
        if (seg_work >= MinWork()) {
            g.segmentos_grandes.fetch_add(1, std::memory_order_relaxed);
            g.trabajo_grande.fetch_add(seg_work, std::memory_order_relaxed);
        }
        seg_work = 0;
	};
	for (size_t at = 0; at < cmds.size();) {
		const uint32_t h = cmds[at];
		if ((h >> 30u) == 2u) { ++at; continue; }
		if ((h >> 30u) != 3u) break;
		const uint32_t op  = (h >> 8u) & 0xffu;
		const size_t   len = ((h >> 16u) & 0x3fffu) + 2u;
		bool           reset = false;
		if (op == IT_CLEAR_STATE) { g.clear_state.fetch_add(1, std::memory_order_relaxed); reset = true; }
		else if (op == IT_NOP && at + 1 < cmds.size() &&
		         ((h >> 16u) & 0x3fffu) >= 1u && ((h >> 2u) & (R_NUM - 1u)) == R_CONTEXT_STATE &&
		         (cmds[at + 1] == 0u || cmds[at + 1] == 3u)) {
			g.ctx_clear.fetch_add(1, std::memory_order_relaxed);
			reset = true;
		} else if (op == IT_SET_SH_REG || op == IT_SET_SH_REG_INDIRECT) sh_since_cut = true;
		else if (op == IT_WAIT_REG_MEM) g.esperas.fetch_add(1, std::memory_order_relaxed);
		else if (op == IT_INDIRECT_BUFFER) g.ib.fetch_add(1, std::memory_order_relaxed);
		else if (IsWork(op)) {
			if (!any_work) self = cut_seen;
			if (!sh_since_cut) sh_inherit = true;
			any_work = true;
			++work, ++seg_work;
		}
		if (reset) {
			if (any_work) ++cuts, close();
			cut_seen = true, sh_since_cut = false;
		}
		at += len;
	}
	close();
	g.dcb.fetch_add(1, std::memory_order_relaxed);
	g.trabajo.fetch_add(work, std::memory_order_relaxed);
	g.cortes_internos.fetch_add(cuts, std::memory_order_relaxed);
	if (self) g.autocontenidas.fetch_add(1, std::memory_order_relaxed);
	if (sh_inherit) g.sh_hereda.fetch_add(1, std::memory_order_relaxed);
	Report();
}

} // namespace Corte
