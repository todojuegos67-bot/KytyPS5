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
#include <algorithm>
#include <atomic>
#include <chrono>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <span>
#include <vector>

#include "graphics/guest_gpu/pm4.h"
#include "local/ab-interruptores.h"

namespace Corte {

[[nodiscard]] inline bool On() {
	static const bool on = [] {
		const char* v = std::getenv("KYTY_CORTE");
		return v != nullptr && v[0] == '1';
	}();
	return on;
}
[[nodiscard]] inline bool ParOn();
[[nodiscard]] inline bool Par2On();
[[nodiscard]] inline uint32_t Par2Min();
// Trabajo minimo (draws+dispatches) de un segmento para que un trabajador pague (KYTY_CORTE_MIN, 16-4096, por defecto 256).
// (corte-lote) En vivo: "KYTY_CORTE_MIN_AB=64" en una ventana de KYTY_CONVAR_AB lo cambia en esa ventana (16-4096; 0 o
// fuera de rango = KYTY_CORTE_MIN). Solo decide que va a los trabajadores; la correccion no depende de el (Enqueue y la
// pasada pueden ver valores distintos al cambiar de ventana: una DCB empujada sin segmento grande va entera al render).
[[nodiscard]] inline uint32_t MinWork() {
	static const uint32_t n = [] {
		const char* v = std::getenv("KYTY_CORTE_MIN");
		const long  x = v != nullptr ? std::atol(v) : 0;
		return x >= 16 && x <= 4096 ? static_cast<uint32_t>(x) : 256u;
	}();
	static std::atomic<int>* slot = nullptr;
	if (ParOn()) {
		const int ab = AbInterruptores::Cached(slot, "KYTY_CORTE_MIN_AB");
		if (ab >= 16 && ab <= 4096) return static_cast<uint32_t>(ab);
		if (Par2On()) return std::min(n, Par2Min()); // (corte-par2)
	}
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

// ===================================================================================================================
// (corte-par, 12-14) KYTY_CORTE_PAR=1 (apagado por defecto): FASE 1 = traduccion paralela por CORTES SEGUROS.
// Medida de partida (log 20261214-012933-282, KYTY_CORTE=1): zona pesada 94.3 % del trabajo en segmentos >= 256 que
// empiezan en un reinicio sin herencia de SH (sh_hereda=0), ~9 cortes internos por fotograma; zona ligera 61.8 %.
// Diseno (sobre la infraestructura del modo 4, speculation.h; nada de su especulacion "adivinada"):
//   - La pasada de estado corta cada DCB en los cortes seguros (Plan: reinicio de contexto con SH reescrito antes del
//     primer draw/dispatch). Un segmento seguro con >= MinWork() de trabajo va a los trabajadores (troceado en
//     ChunkWorkSize para no esperar al primero); los demas (pequenos, o que heredan SH / estado previo) los traduce el
//     hilo de render por el camino normal en su posicion. Decidido por segmento al pasar la pasada, al instante.
//   - Una DCB sin ningun segmento grande no se empuja si no hay nada en vuelo (par-ligero 2): su trozo va SIN ARMAR,
//     con todos los atajos de la base: fotograma ligero = base exacta.
//   - Memoria: el trabajador no escribe memoria del juego; todo lo que lee en la CPU queda en sus lecturas limpias y se
//     re-valida en la entrega en orden (EffectsLog del modo 4: escrituras del hilo de render desde que empezo; chain
//     reads por valor; H1_SUBIR: rangos que la CPU del juego ensucio despues -> subida delante del segmento; esperas =
//     huecos ejecutados en orden; par-efectos: draw indirecto tras dispatch de su DCB = hueco). Lo que no valida -> el
//     resto del trozo lo traduce el hilo de render (re-traduccion), nunca se entrega viejo.
//   - Un unico secuenciador (hilo de render) aplica etiquetas/escrituras visibles y hace vkQueueSubmit en orden.
// INVARIANTES:
//   C1 un trozo nunca cruza un corte seguro (SetChunkCuts); asi un trozo de trabajador pertenece a UN segmento seguro.
//   C2 el estado de inicio de cada trozo es el de la pasada de estado en orden (exacto); en un corte seguro no depende
//      de lo anterior salvo UCONFIG, que la pasada tambien lleva.
//   C3 worker=false -> el hilo de render traduce ese trozo por el camino normal (CommitReady None); nada cambia.
//   C4 los trabajadores no escriben memoria del juego ni estado global visible; solo el secuenciador.
// Apagado: una carga de un static por gancho.
[[nodiscard]] inline bool ParOn() {
	static const bool on = [] {
		const char* v = std::getenv("KYTY_CORTE_PAR");
		return v != nullptr && v[0] == '1';
	}();
	return on;
}
// KYTY_CONVAR_AB nombra KYTY_CORTE_PAR_AB: en vivo por ventanas (B = se empuja).
[[nodiscard]] inline bool ParAbConfigured() {
	static const bool on = [] {
		const char* v = std::getenv("KYTY_CONVAR_AB");
		return ParOn() && v != nullptr && std::strstr(v, "KYTY_CORTE_PAR_AB") != nullptr;
	}();
	return on;
}
// KYTY_CORTE_VERIFICA=1 (en entorno o en una ventana de KYTY_CONVAR_AB): par-verifica del modo 4 (re-traduce N segmentos
// de trabajador por fotograma en el hilo de render y compara por contenido; debe dar 0 diferencias).
[[nodiscard]] inline bool VerificaEnv() {
	static const bool on = [] {
		const char* v = std::getenv("KYTY_CORTE_VERIFICA");
		return v != nullptr && v[0] == '1';
	}();
	return on;
}
[[nodiscard]] inline bool VerificaAb() {
	static const bool on = [] {
		const char* v = std::getenv("KYTY_CONVAR_AB");
		return v != nullptr && std::strstr(v, "KYTY_CORTE_VERIFICA=1") != nullptr;
	}();
	return on;
}
// Trabajadores por defecto con KYTY_CORTE_PAR sin KYTY_PAR_RENDER (KYTY_CORTE_HILOS, 1-8; por defecto 4: con 12 hilos
// simulados deja sitio a la CPU del juego).
[[nodiscard]] inline uint32_t Hilos() {
	static const uint32_t n = [] {
		const char* v = std::getenv("KYTY_CORTE_HILOS");
		const long  x = v != nullptr ? std::atol(v) : 0;
		return x >= 1 && x <= 8 ? static_cast<uint32_t>(x) : 4u;
	}();
	return n;
}

// (corte-lote, 12-14) KYTY_CORTE_LOTE=1 (o "KYTY_CORTE_LOTE=1" en una ventana de KYTY_CONVAR_AB; solo con KYTY_CORTE_PAR):
// los segmentos de trabajador comprometidos seguidos no van cada uno en su vkQueueSubmit: mientras la GPU tiene cola
// (regla de DeferrableFlush) se llevan, cerrados y en orden, a la siguiente entrega del planificador
// (CommandScheduler::SubmitRecorded con carry). Medida que lo motiva (log 20261214-014811-513, zona pesada, A frente a B):
// entregas 88 -> 134 por fotograma y hueco de GPU "ya en la GPU y sin empezar, sin semaforo" 0.79 -> 2.61 ms/fot, que se
// come lo que gana el hilo de render (sin traducir 5.1 -> 3.4 ms/fot). Mismo orden, mismo tick (nada cambia en lo que la
// GPU ejecuta ni en las vallas); el hilo de render entrega lo llevado antes de esperar a un trabajador (CommitReady) y en
// cualquier punto de entrega (FlushedDeferred / FlushDeferred antes de esperar trabajo / Submit).
[[nodiscard]] inline bool LoteOn() {
	static const bool env = [] {
		const char* v = std::getenv("KYTY_CORTE_LOTE");
		return v != nullptr && v[0] == '1';
	}();
	if (!ParOn()) return false;
	if (env) return true;
	static std::atomic<int>* slot = nullptr;
	return AbInterruptores::Cached(slot, "KYTY_CORTE_LOTE") != 0;
}

// Plan de una DCB: los segmentos (por indice de draw/dispatch acumulado donde empiezan), su trabajo y si son seguros.
struct Segment {
	uint32_t first = 0, work = 0;
	bool     safe  = false;
};
struct PlanOut {
	std::vector<uint32_t> cuts; // first de cada segmento salvo el 0 (para SetChunkCuts; creciente)
	std::vector<Segment>  segs;
	bool                  big = false; // algun segmento seguro con >= MinWork
	bool                  opaque = false; // (corte-acb, medida) un IB o paquete desconocido: nada seguro desde ahi
	void Clear() { cuts.clear(), segs.clear(), big = false, opaque = false; }
};
// Misma lectura que OnDcb (cabeceras PM4 de las ordenes ya copiadas, inmutables). Un paquete desconocido (tipo 0/1) o un
// INDIRECT_BUFFER (ordenes fuera de la DCB) -> nada seguro desde ahi (lo que queda es un segmento no seguro).
inline void Plan(std::span<const uint32_t> cmds, bool reset_processor, PlanOut& out) {
	using namespace Libs::Graphics::Pm4;
	out.Clear();
	Segment seg;
	seg.safe          = reset_processor; // (una DCB que empieza con el procesador reiniciado: reinicio)
	bool sh_since_cut = reset_processor, opaque = false;
	uint32_t total    = 0;
	auto close = [&] {
		if (seg.work >= MinWork() && seg.safe) out.big = true;
		out.segs.push_back(seg);
	};
	for (size_t at = 0; at < cmds.size();) {
		const uint32_t h = cmds[at];
		if ((h >> 30u) == 2u) { ++at; continue; }
		if ((h >> 30u) != 3u) { opaque = true; break; }
		const uint32_t op  = (h >> 8u) & 0xffu;
		const size_t   len = ((h >> 16u) & 0x3fffu) + 2u;
		const bool reset = op == IT_CLEAR_STATE ||
		                   (op == IT_NOP && at + 1 < cmds.size() && ((h >> 16u) & 0x3fffu) >= 1u &&
		                    ((h >> 2u) & (R_NUM - 1u)) == R_CONTEXT_STATE && (cmds[at + 1] == 0u || cmds[at + 1] == 3u));
		if (op == IT_INDIRECT_BUFFER) opaque = true;
		if (op == IT_SET_SH_REG || op == IT_SET_SH_REG_INDIRECT) sh_since_cut = true;
		else if (IsWork(op)) {
			if (seg.work == 0 && !sh_since_cut) seg.safe = false; // hereda SH de antes del reinicio
			if (opaque) seg.safe = false;
			++seg.work, ++total;
		}
		if (reset && !opaque) {
			if (seg.work != 0) {
				close();
				seg = Segment {};
				seg.first = total;
				out.cuts.push_back(total);
			}
			seg.safe = true, sh_since_cut = false;
		}
		at += len;
	}
	if (opaque) seg.safe = false;
	out.opaque = opaque;
	close();
}
// La DCB tiene algun segmento seguro grande (Enqueue: se empuja aunque no haya nada en vuelo).
[[nodiscard]] inline bool HasBig(std::span<const uint32_t> cmds, bool reset_processor) {
	thread_local PlanOut p;
	Plan(cmds, reset_processor, p);
	return p.big;
}

// (corte-par2, 12-14) KYTY_CORTE_PAR2=1 (solo con KYTY_CORTE_PAR; o en vivo "KYTY_CORTE_PAR2_AB" en KYTY_CONVAR_AB: B =
// puesto). Medida que lo motiva (log 20261214-024958-726, zona pesada, KYTY_CORTE_PAR solo): al render van 5 segmentos
// con 15 draws en total (nada que ganar dentro de las DCB empujadas); lo que queda en el hilo de render son las DCB que
// NO se empujan porque ningun segmento seguro llega a 256 (~2.4 ms/fot medidos antes) y la cola ACB (~3.3 ms, otro
// hilo/camino: no se toca aqui). PAR2 baja el umbral de "segmento grande" a KYTY_CORTE_PAR2_MIN (16-4096, por
// defecto 64): esas DCB pasan a empujarse y sus segmentos seguros de 64-255 draws van a los trabajadores.
// Correccion: identica a KYTY_CORTE_PAR (mismo Plan de cortes seguros C1-C4, misma re-validacion en la entrega en orden:
// EffectsLog, lecturas por valor, subida H1 de lo que la CPU ensucio, re-traduccion si algo no valida; KYTY_CORTE_VERIFICA
// sigue valiendo). No depende de KYTY_CORTE_LOTE. Contadores aparte en [corte-par] ("PAR2": lo que solo PAR2 empuja).
[[nodiscard]] inline bool Par2Env() {
	static const bool on = [] {
		const char* v = std::getenv("KYTY_CORTE_PAR2");
		return v != nullptr && v[0] == '1';
	}();
	return on;
}
[[nodiscard]] inline bool Par2AbConfigured() {
	static const bool on = [] {
		const char* v = std::getenv("KYTY_CONVAR_AB");
		return v != nullptr && std::strstr(v, "KYTY_CORTE_PAR2_AB") != nullptr;
	}();
	return on;
}
[[nodiscard]] inline bool Par2On() {
	if (!ParOn()) return false;
	if (Par2AbConfigured()) {
		static std::atomic<int>* slot = nullptr;
		return AbInterruptores::Cached(slot, "KYTY_CORTE_PAR2_AB") != 0;
	}
	return Par2Env();
}
[[nodiscard]] inline uint32_t Par2Min() {
	static const uint32_t n = [] {
		const char* v = std::getenv("KYTY_CORTE_PAR2_MIN");
		const long  x = v != nullptr ? std::atol(v) : 0;
		return x >= 16 && x <= 4096 ? static_cast<uint32_t>(x) : 64u;
	}();
	return n;
}
// Umbral de KYTY_CORTE_PAR sin PAR2 (para separar en el informe lo que solo PAR2 lleva a los trabajadores).
[[nodiscard]] inline uint32_t Par1Min() {
	static const uint32_t n = [] {
		const char* v = std::getenv("KYTY_CORTE_MIN");
		const long  x = v != nullptr ? std::atol(v) : 0;
		return x >= 16 && x <= 4096 ? static_cast<uint32_t>(x) : 256u;
	}();
	return n;
}

// Contadores [corte-par] (atomicos relajados; los escribe la pasada de estado y el hilo de render).
struct ParTotals {
	std::atomic<uint64_t> seg_worker {0}, seg_render {0}, trozos_worker {0}, trozos_render {0}, work_worker {0},
	    work_render {0}, dcb_big {0}, dcb_small {0},
	    p2_seg {0}, p2_work {0}, p2_dcb {0}, p2_trozos {0}, kept_p1_ns {0}, kept_p2_ns {0}, lost_p1_ns {0}, lost_p2_ns {0},
	    p2_frames {0};
};
inline ParTotals gp;

} // namespace Corte
