#pragma once
// (RENDER-NATIVO F6, 12-03) Los DISPATCHES DE COMPUTE en la lista nativa de cada pase (incluido al final de
// render-nativo.h; mismo interruptor KYTY_RENDER_NATIVO / KYTY_RENDER_NATIVO_AB, APAGADO por defecto). Fase A: cada
// DISPATCH_DIRECT / DISPATCH_INDIRECT de un pase capturado (por nombre de ambito, KYTY_RENDER_NATIVO_PASES) se guarda
// ya decodificado en el hilo del juego que graba su DCB o ACB (programa CS, 16 user data de compute, hilos por grupo,
// grupos, base de argumentos indirectos) y el hilo de render, cuando recorre ese mismo paquete como siempre, lo COMPARA
// campo a campo con el estado del emulador (VERIFICAR). Nada cambia en lo que se ejecuta: la GPU hace lo de siempre.
//
// Ghidra (projelf_par1, 01.007.000):
//  - 0x1d0a900 Dispatch (DCB o ACB): si (r8b & 1) salta a la importacion AgcCbDispatch (k3GhuSNmBLU, 0x26d3db8) ->
//    DISPATCH_DIRECT de 5 palabras (libs/agc.cpp, donde ya hay RenderNativo::MarkDraw). 238 llamadas / 201 funciones.
//  - 0x1d10a90 SetShader de compute en ctx grafico: binder etapa 0 (0x1d0edf0 + 0x1d0cbf0), CX 0x1d182f0 si
//    shader+0x5b, SH 0x1d18460 (bloque indirecto: COMPUTE_PGM_*, RSRC, NUM_THREAD); 0x1d134a0 igual en el ctx de compute.
//  - 0x99a080 (lo llama ScopeBegin 0x999220): el RELEASE_MEM del ambito va a la DCB (*ctx) del pase o, si es un job de
//    compute (params[1] != 0), a SU ACB => el ambito y sus dispatches estan en el mismo bufer: la captura por bufer vale
//    para los dos tipos de cola.
//  - 0x9e3240 GPULightCulling: ambito "GPULightCulling"; dos caminos (DCB si params[1]==0, si no ACB params[1]); espera
//    L2+0xe0 (VmW0Tdpy420 / htn36gPnBk4 = WaitRegMem DCB / ACB), tabla de 3 punteros del montón de fotograma
//    (0x7f9cf0) como user data (0x1d0cfd0 etapa 0), 0x1d0a900(cb, 7, 1, 1, modificador de 0x1d10bb0 / 0x1d13530), borra
//    flags 0x1d10870 / 0x1d134d0, firma L2+0x100 (0x912890 / 0x9151d0).
//  - 0xa28a30 SSAO: ambito "SSAO" (0x24d8c8f), limpiezas de depth 0x913ab0 x4, espera L2+0x2a0, cuerpo 0xa28c40 =
//    0x1d0a900(cb, w>>3, h>>3, 1, mod), firma L2+0x300.
//  - 0x9d5120 "RenderSSR": 0x9d54c0 (CreateRays) y 0x9d5880 (Raymarch) anidados (sus ambitos cuentan dentro del de
//    RenderSSR), esperas 0x912ca0 entre ellos.
//  - 0xa16a00 "UpdateSkinningGPUData" (DCB o ACB igual que arriba): por objeto 0xabeb80; 0x994310 "Fog" (0x24cf509).
// Las rutas especiales del emulador (copia lineal 0x912e60, borrados por compute, cull XPR cs_f133d4a008c3259d) no se
// tocan: aqui solo se mira el paquete en el recorrido, antes del ejecutor de compute (renderCompute.cpp).
// Linea "[render-nativo] <pase> compute:" cada 5 s (la escribe el hilo de render que verifica).
#include <algorithm>
#include <atomic>
#include <chrono>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <x86intrin.h>

#include "native/rn/rn-fases.h"

namespace RenderNativo {

enum CsField : uint32_t { KCs, KUd, KHilos, KArgs, CsFields };
inline constexpr const char* CsFieldNames[CsFields] = {"prog_cs", "ud_cs", "hilos_grupo", "args_base"};

struct RecCs {
	std::atomic<uint64_t> key {0};
	std::atomic<uint32_t> gen {0}; // (impar mientras se escribe)
	uint32_t              pass = 0;
	uint32_t              dw[6] {};
	uint32_t              set = 0, ud_set = 0;
	uint64_t              tsc = 0; // (F6b) cuando se capturo: un registro viejo no vale aunque sus palabras coincidan
	uint64_t              cs = 0, args = 0;
	uint32_t              nt[3] {};
	uint32_t              ud[16] {};
};
constexpr uint32_t          CsTableBits = 12; // 4K registros (~0,5 MiB, al primer uso)
inline RecCs*               g_cs_table  = nullptr;
inline std::atomic<bool>    g_cs_ready {false};
[[nodiscard]] inline RecCs* CsTable() {
	if (g_cs_ready.load(std::memory_order_acquire)) return g_cs_table;
	static const bool once = [] {
		g_cs_table = new RecCs[1u << CsTableBits];
		g_cs_ready.store(true, std::memory_order_release);
		return true;
	}();
	(void)once;
	return g_cs_table;
}
[[nodiscard]] inline uint32_t CsSlot(uint64_t a) {
	return static_cast<uint32_t>(((a >> 2u) * 0x9E3779B97F4A7C15ull) >> (64u - CsTableBits));
}

enum CsCount : uint32_t { DCapt, DIndir, DGrupos, DVerif, DIguales, DDistintos, DPerdidos, DViejos, DCiclosRender, DMedidos, CsCounts };
// (F6d) DCiclosRender / DMedidos: ciclos TSC del manejador del paquete en el hilo de render por dispatch del pase
// (graphicsRun, alrededor de handler(); CensoTiempo) = lo que el render nativo de ese pase podria quitar.
inline thread_local const uint32_t* t_rn_paquete = nullptr;
inline thread_local uint32_t t_rn_pase = 0; // (pase + 1 del dispatch del paquete t_censo_paquete; 0 ninguno)
// (F6b, log 20261203-092534-604) Los "distintos" de Fog / skinning / partículas (y los de SSAO) salian SOLO en las
// ventanas sin captura (capturados 0/s, comparados > 0): el registro era de un fotograma anterior en la MISMA direccion
// de la DCB con las MISMAS palabras (p. ej. ParticleUpdate 0xa92710: por emisor una tabla de 8 / 0x28 / popcount*8 B del
// monton de fotograma 0x7f9cf0 -> 0x1d0cfd0 como user data y 0x1d0a900(cb, 1, 1, 1, mod): mismo paquete, otro puntero).
// Ahora un registro se gasta al compararlo (una sola vez) y no vale si tiene mas de ~0,25 s (CsViejoTsc): "viejos".
constexpr uint64_t CsViejoTsc = 750000000ull;
inline std::atomic<uint64_t> g_cs_c[MaxPasses][CsCounts] {};
inline std::atomic<uint64_t> g_cs_diff[MaxPasses][CsFields] {};
inline std::atomic<uint64_t> g_cs_her[MaxPasses][CsFields] {};
// Programas CS distintos por pase (lo que la fase B necesita: un pipeline por programa).
constexpr uint32_t           MaxProgs = 32;
inline std::atomic<uint64_t> g_cs_prog[MaxPasses][MaxProgs] {};
inline std::atomic<uint32_t> g_cs_prog_mas[MaxPasses] {};
inline void NoteProg(uint32_t pass, uint64_t cs) {
	if (cs == 0) return;
	for (auto& p: g_cs_prog[pass]) {
		uint64_t v = p.load(std::memory_order_relaxed);
		if (v == cs) return;
		if (v == 0 && p.compare_exchange_strong(v, cs, std::memory_order_relaxed)) return;
		if (v == cs) return;
	}
	g_cs_prog_mas[pass].fetch_add(1, std::memory_order_relaxed);
}

// Hilo del juego (ScanRange de render-nativo.h): el dispatch `packet` con el estado de la captura en este punto.
inline void EmitDispatch(Cap& c, const uint32_t* packet, uint32_t len) {
	if (c.pass >= MaxPasses) return;
	RecCs* const t = CsTable();
	if (t == nullptr) return;
	const Shadow& s  = c.s;
	RecCs&        r  = t[CsSlot(reinterpret_cast<uint64_t>(packet))];
	const uint32_t g0 = r.gen.load(std::memory_order_relaxed);
	r.gen.store(g0 | 1u, std::memory_order_relaxed);
	std::atomic_thread_fence(std::memory_order_release);
	r.key.store(0, std::memory_order_relaxed);
	r.pass = c.pass;
	r.tsc  = __rdtsc();
	std::memset(r.dw, 0, sizeof(r.dw));
	std::memcpy(r.dw, packet, 4ull * std::min<uint32_t>(len, 6u));
	uint32_t set = 0;
	if (s.HasSh(P::COMPUTE_PGM_LO) && s.HasSh(P::COMPUTE_PGM_HI)) {
		r.cs = Shadow::Addr(s.sh[P::COMPUTE_PGM_LO], s.sh[P::COMPUTE_PGM_HI]);
		set |= 1u << KCs;
	}
	if (s.HasSh(P::COMPUTE_NUM_THREAD_X) && s.HasSh(P::COMPUTE_NUM_THREAD_Y) && s.HasSh(P::COMPUTE_NUM_THREAD_Z)) {
		r.nt[0] = s.sh[P::COMPUTE_NUM_THREAD_X];
		r.nt[1] = s.sh[P::COMPUTE_NUM_THREAD_Y];
		r.nt[2] = s.sh[P::COMPUTE_NUM_THREAD_Z];
		set |= 1u << KHilos;
	}
	r.ud_set = 0;
	for (uint32_t i = 0; i < 16; ++i)
		if (s.HasSh(P::COMPUTE_USER_DATA_0 + i)) {
			r.ud[i] = s.sh[P::COMPUTE_USER_DATA_0 + i];
			r.ud_set |= 1u << i;
		}
	if (r.ud_set != 0) set |= 1u << KUd;
	const uint32_t op = (packet[0] >> 8u) & 0xffu;
	// DISPATCH_INDIRECT de la DCB (3 palabras, offset sobre la base de SET_BASE de compute); el de la ACB (4) lleva la
	// direccion en el paquete (ya comparado con las palabras).
	if (op == P::IT_DISPATCH_INDIRECT && len == 3u && s.dargs_set) {
		r.args = s.dargs;
		set |= 1u << KArgs;
	}
	r.set = set;
	std::atomic_thread_fence(std::memory_order_release);
	r.key.store(reinterpret_cast<uint64_t>(packet), std::memory_order_relaxed);
	r.gen.store((g0 | 1u) + 1u, std::memory_order_release);
	g_cs_c[c.pass][DCapt].fetch_add(1, std::memory_order_relaxed);
	if (op == P::IT_DISPATCH_INDIRECT) {
		g_cs_c[c.pass][DIndir].fetch_add(1, std::memory_order_relaxed);
	} else if (len >= 4u) {
		g_cs_c[c.pass][DGrupos].fetch_add(uint64_t {packet[1]} * packet[2] * packet[3], std::memory_order_relaxed);
	}
	if ((set >> KCs & 1u) != 0) NoteProg(c.pass, r.cs);
}

// 0: no hay; 1: copiado; 2: hay uno de esa direccion pero de otro paquete (otro fotograma / pisado).
[[nodiscard]] inline int LookupCs(const uint32_t* packet, uint32_t len, RecCs& out) {
	if (!g_cs_ready.load(std::memory_order_acquire)) return 0;
	const RecCs& r = g_cs_table[CsSlot(reinterpret_cast<uint64_t>(packet))];
	for (int tries = 0; tries < 3; ++tries) {
		const uint32_t g0 = r.gen.load(std::memory_order_acquire);
		if ((g0 & 1u) != 0) continue;
		if (r.key.load(std::memory_order_relaxed) != reinterpret_cast<uint64_t>(packet)) return 0;
		out.pass = r.pass;
		std::memcpy(out.dw, r.dw, sizeof(out.dw));
		out.set    = r.set;
		out.ud_set = r.ud_set;
		out.cs     = r.cs;
		out.tsc    = r.tsc;
		out.args   = r.args;
		std::memcpy(out.nt, r.nt, sizeof(out.nt));
		std::memcpy(out.ud, r.ud, sizeof(out.ud));
		std::atomic_thread_fence(std::memory_order_acquire);
		if (r.gen.load(std::memory_order_relaxed) != g0) continue;
		if (std::memcmp(out.dw, packet, 4ull * std::min<uint32_t>(len, 6u)) != 0) return 2;
		// (F6b) gastado: el mismo paquete en el fotograma siguiente sin captura no lo vuelve a encontrar.
		auto* rw = const_cast<RecCs*>(&r);
		uint64_t k = reinterpret_cast<uint64_t>(packet);
		rw->key.compare_exchange_strong(k, 0, std::memory_order_relaxed);
		return __rdtsc() - out.tsc > CsViejoTsc ? 3 : 1;
	}
	return 2;
}

struct CsExample {
	uint32_t pass, field, slot;
	uint64_t want, got;
};
inline CsExample             g_cs_ex[8];
inline std::atomic<uint32_t> g_cs_ex_n {0};
inline std::atomic<uint64_t> g_cs_last_ms {0};
inline uint64_t              g_cs_prev[MaxPasses][CsCounts] {};

// (F6f) V# por dispatch de una categoria desde el informe anterior.
[[nodiscard]] inline double VsDelta(uint32_t p, RnFases::Fase f, uint64_t dn) {
	static uint64_t prev[RnFases::MaxPases][RnFases::Fases] {};
	const uint64_t  v = RnFases::g_vsharp[p][f].load(std::memory_order_relaxed);
	const uint64_t  d = v - prev[p][f];
	prev[p][f]        = v;
	return dn ? static_cast<double>(d) / static_cast<double>(dn) : 0.0;
}
[[nodiscard]] inline double CsUs(uint64_t ciclos) {
	static const double tsc_per_us = [] {
		const auto     t0 = std::chrono::steady_clock::now();
		const uint64_t c0 = __rdtsc();
		while (std::chrono::steady_clock::now() - t0 < std::chrono::milliseconds(20)) {}
		return static_cast<double>(__rdtsc() - c0) / 20000.0;
	}();
	return static_cast<double>(ciclos) / tsc_per_us;
}
inline void ReportCs() {
	const uint64_t now  = static_cast<uint64_t>(std::chrono::duration_cast<std::chrono::milliseconds>(
                                                   std::chrono::steady_clock::now().time_since_epoch())
                                                   .count());
	uint64_t       last = g_cs_last_ms.load(std::memory_order_relaxed);
	if (last == 0) {
		g_cs_last_ms.compare_exchange_strong(last, now, std::memory_order_relaxed);
		return;
	}
	if (now - last < 5000 || !g_cs_last_ms.compare_exchange_strong(last, now, std::memory_order_relaxed)) return;
	const double   secs = static_cast<double>(now - last) / 1000.0;
	const uint32_t n    = g_pass_n.load(std::memory_order_acquire);
	for (uint32_t p = 0; p < n && p < MaxPasses; ++p) {
		uint64_t d[CsCounts];
		for (uint32_t k = 0; k < CsCounts; ++k) {
			const uint64_t v = g_cs_c[p][k].load(std::memory_order_relaxed);
			d[k]             = v - g_cs_prev[p][k];
			g_cs_prev[p][k]  = v;
		}
		if (d[DCapt] == 0 && d[DVerif] == 0 && d[DPerdidos] == 0) continue;
		uint32_t progs = 0;
		for (auto& q: g_cs_prog[p]) progs += q.load(std::memory_order_relaxed) != 0 ? 1u : 0u;
		std::printf("[render-nativo] %s compute: hilo de render %.3f ms/s (%.2f us/dispatch, %llu medidos) | "
		            "dispatches capturados %.0f/s (indirectos %.0f/s), grupos %.0f/s, programas CS "
		            "%u%s | VERIFICAR: comparados %llu, IGUALES %llu, DISTINTOS %llu, perdidos %llu, viejos %llu, sin verificar %lld | "
		            "distintos por campo (acum.):",
		            g_pass_name[p], CsUs(d[DCiclosRender]) / 1000.0 / secs,
		            d[DMedidos] ? CsUs(d[DCiclosRender]) / static_cast<double>(d[DMedidos]) : 0.0,
		            static_cast<unsigned long long>(d[DMedidos]), static_cast<double>(d[DCapt]) / secs, static_cast<double>(d[DIndir]) / secs,
		            static_cast<double>(d[DGrupos]) / secs, progs,
		            g_cs_prog_mas[p].load(std::memory_order_relaxed) != 0 ? "+" : "",
		            static_cast<unsigned long long>(d[DVerif]), static_cast<unsigned long long>(d[DIguales]),
		            static_cast<unsigned long long>(d[DDistintos]), static_cast<unsigned long long>(d[DPerdidos]),
		            static_cast<unsigned long long>(d[DViejos]),
		            static_cast<long long>(d[DCapt]) - static_cast<long long>(d[DVerif] + d[DPerdidos] + d[DViejos]));
		for (uint32_t f = 0; f < CsFields; ++f)
			std::printf(" %s=%llu", CsFieldNames[f], static_cast<unsigned long long>(g_cs_diff[p][f].load(std::memory_order_relaxed)));
		std::printf(" | heredados (acum.):");
		for (uint32_t f = 0; f < CsFields; ++f)
			std::printf(" %s=%llu", CsFieldNames[f], static_cast<unsigned long long>(g_cs_her[p][f].load(std::memory_order_relaxed)));
		std::printf("\n");
		// (F6e) Fases de cada dispatch del pase en el hilo de render (rn-fases.h), us por dispatch.
		if (p < RnFases::MaxPases) {
			static uint64_t prev_f[RnFases::MaxPases][RnFases::Fases] {}, prev_n[RnFases::MaxPases] {}, prev_t[RnFases::MaxPases] {};
			const uint64_t  n  = RnFases::g_n[p].load(std::memory_order_relaxed);
			const uint64_t  t  = RnFases::g_tabla[p].load(std::memory_order_relaxed);
			const uint64_t  dn = n - prev_n[p], dt = t - prev_t[p];
			prev_n[p] = n, prev_t[p] = t;
			if (dn != 0) {
				std::printf("[render-nativo] %s fases (us/dispatch, %llu medidos, por TableDispatch %.1f%%):", g_pass_name[p],
				            static_cast<unsigned long long>(dn), 100.0 * static_cast<double>(dt) / static_cast<double>(dn));
				double tot = 0.0;
				for (uint32_t f = 0; f < RnFases::Fases; ++f) {
					const uint64_t c = RnFases::g_ciclos[p][f].load(std::memory_order_relaxed);
					const double   us = CsUs(c - prev_f[p][f]) / static_cast<double>(dn);
					prev_f[p][f]     = c;
					tot += us;
					std::printf(" %s %.3f", RnFases::Nombres[f], us);
				}
				std::printf(" | total %.3f | V#/dispatch: escritos %.2f leidos %.2f resueltos de nuevo %.2f\n", tot,
				            VsDelta(p, RnFases::BloqEscrito, dn), VsDelta(p, RnFases::BloqLeido, dn),
				            VsDelta(p, RnFases::BloqResolver, dn));
			}
		}
	}
	static uint32_t printed = 0;
	const uint32_t  ex      = g_cs_ex_n.load(std::memory_order_relaxed);
	for (; printed < ex; ++printed) {
		const auto& e = g_cs_ex[printed];
		std::printf("[render-nativo] DIFERENCIA compute %s: %s[%u] lista 0x%llx, PM4 0x%llx\n",
		            e.pass < MaxPasses ? g_pass_name[e.pass] : "?", CsFieldNames[e.field], e.slot,
		            static_cast<unsigned long long>(e.want), static_cast<unsigned long long>(e.got));
	}
	std::fflush(stdout);
}

// Hilo de render (graphicsRun.cpp, en el recorrido, antes de ejecutar el paquete): VERIFICAR el dispatch `packet`
// contra el estado del emulador. `ud` = los 16 user data de compute del emulador; `dispatch_base` = base de SET_BASE.
// Devuelve lo de LookupCs (0: el dispatch no es de un pase capturado).
inline int VerifyDispatch(const uint32_t* packet, uint32_t len, uint64_t cs_addr, const uint32_t* ud, uint32_t nt_x,
                          uint32_t nt_y, uint32_t nt_z, uint64_t dispatch_base) {
	RecCs     r;
	const int got = LookupCs(packet, len, r);
	if (got == 0) return 0;
	const uint32_t pass = r.pass < MaxPasses ? r.pass : 0;
	if (got == 2 || got == 3) {
		g_cs_c[pass][got == 2 ? DPerdidos : DViejos].fetch_add(1, std::memory_order_relaxed);
		ReportCs();
		return got;
	}
	bool       diff = false;
	const auto cmp  = [&](CsField f, uint64_t want, uint64_t have, uint32_t slot = 0) {
        if (want == have) return;
        if (g_cs_diff[pass][f].load(std::memory_order_relaxed) == 0) {
            const uint32_t i = g_cs_ex_n.load(std::memory_order_relaxed);
            if (i < 8) {
                g_cs_ex[i] = {pass, f, slot, want, have};
                g_cs_ex_n.store(i + 1, std::memory_order_relaxed);
            }
        }
        g_cs_diff[pass][f].fetch_add(1, std::memory_order_relaxed);
        diff = true;
	};
	const uint32_t op = (packet[0] >> 8u) & 0xffu;
	for (uint32_t f = 0; f < CsFields; ++f) {
		if (f == KArgs && !(op == P::IT_DISPATCH_INDIRECT && len == 3u)) continue;
		if ((r.set >> f & 1u) == 0) g_cs_her[pass][f].fetch_add(1, std::memory_order_relaxed);
	}
	if ((r.set >> KCs & 1u) != 0) cmp(KCs, r.cs, cs_addr);
	if ((r.set >> KHilos & 1u) != 0) {
		cmp(KHilos, r.nt[0], nt_x, 0);
		cmp(KHilos, r.nt[1], nt_y, 1);
		cmp(KHilos, r.nt[2], nt_z, 2);
	}
	if ((r.set >> KArgs & 1u) != 0) cmp(KArgs, r.args, dispatch_base);
	for (uint32_t i = 0; i < 16; ++i)
		if ((r.ud_set >> i & 1u) != 0) cmp(KUd, r.ud[i], ud[i], i);
	g_cs_c[pass][DVerif].fetch_add(1, std::memory_order_relaxed);
	g_cs_c[pass][diff ? DDistintos : DIguales].fetch_add(1, std::memory_order_relaxed);
	t_rn_pase = pass + 1u; // (F6d: su tiempo en el hilo de render, CensoTiempo)
	t_rn_paquete = packet;
	ReportCs();
	return got;
}

// ---- (F6c) CENSO de los dispatches FUERA de los pases capturados (hilo de render; con KYTY_RENDER_NATIVO y solo en
// las ventanas de captura). Para saber QUE son los ~770 dispatches/fotograma de la cola de compute 7 que [f5] pone
// "fuera" de todo ambito (1,87 ms/fot, log 20261203-092534-604) antes de hacer nada nativo con ellos: por programa CS y
// cola (grafica / compute), dispatches por fotograma, grupos, indirectos, si tiene forma de COPIA LINEAL (cs_memset32:
// 0x912e60 en la DCB, ya anunciada y hecha por el gancho KYTY_DS_LINEAR_COPY_HOOK; 0x914e10 en la ACB, sin anuncio:
// pasa por DispatchDirect) y us del manejador del paquete en el hilo de render. Linea "[render-nativo] fuera" cada 5 s.
struct CensoE {
	std::atomic<uint64_t> key {0}; // cs | cola << 63
	std::atomic<uint64_t> n {0}, grupos {0}, indir {0}, ciclos {0}, medidos {0};
	std::atomic<uint32_t> copia_si {0}, copia_no {0};
	uint64_t              prev_n = 0, prev_ciclos = 0, prev_medidos = 0, prev_grupos = 0, prev_indir = 0;
};
constexpr uint32_t           CensoN = 512;
inline CensoE                g_censo[CensoN];
inline std::atomic<uint64_t> g_censo_lleno {0};
inline thread_local CensoE*  t_censo_e      = nullptr; // (el dispatch del paquete t_censo_paquete, para su tiempo)
inline thread_local const uint32_t* t_censo_paquete = nullptr;
inline std::atomic<uint64_t> g_censo_fot0 {0}, g_censo_fot {0};

[[nodiscard]] inline CensoE* CensoBuscar(uint64_t key) {
	uint32_t i = static_cast<uint32_t>((key * 0x9E3779B97F4A7C15ull) >> 55u) & (CensoN - 1u);
	for (uint32_t k = 0; k < 32; ++k, i = (i + 1u) & (CensoN - 1u)) {
		uint64_t v = g_censo[i].key.load(std::memory_order_relaxed);
		if (v == key) return &g_censo[i];
		if (v == 0 && g_censo[i].key.compare_exchange_strong(v, key, std::memory_order_relaxed)) return &g_censo[i];
		if (v == key) return &g_censo[i];
	}
	g_censo_lleno.fetch_add(1, std::memory_order_relaxed);
	return nullptr;
}
// `es_copia`: se llama solo para las primeras pruebas de cada programa (devuelve si tiene forma de copia lineal).
template <class EsCopia>
inline void CensoFuera(const uint32_t* packet, uint64_t cs, bool cola_compute, uint32_t frame, EsCopia&& es_copia) {
	if (!Capturing()) return;
	g_censo_fot.store(frame, std::memory_order_relaxed);
	uint64_t f0 = g_censo_fot0.load(std::memory_order_relaxed);
	if (f0 == 0) g_censo_fot0.compare_exchange_strong(f0, frame, std::memory_order_relaxed);
	CensoE* e = CensoBuscar((cs & 0x7fffffffffffffffull) | (cola_compute ? 1ull << 63u : 0ull));
	if (e == nullptr) return;
	e->n.fetch_add(1, std::memory_order_relaxed);
	const uint32_t op = (packet[0] >> 8u) & 0xffu;
	if (op == P::IT_DISPATCH_INDIRECT) {
		e->indir.fetch_add(1, std::memory_order_relaxed);
	} else {
		e->grupos.fetch_add(uint64_t {packet[1]} * packet[2] * packet[3], std::memory_order_relaxed);
		if (e->copia_si.load(std::memory_order_relaxed) + e->copia_no.load(std::memory_order_relaxed) < 8)
			(es_copia() ? e->copia_si : e->copia_no).fetch_add(1, std::memory_order_relaxed);
	}
	t_censo_e       = e;
	t_censo_paquete = packet;
}
// Tiempo del manejador del paquete (graphicsRun, alrededor de handler()).
inline void CensoTiempo(const uint32_t* packet, uint64_t ciclos) {
	if (t_rn_pase != 0 && t_rn_paquete == packet && t_rn_pase <= MaxPasses) { // (F6d: un dispatch de un pase capturado)
		g_cs_c[t_rn_pase - 1u][DCiclosRender].fetch_add(ciclos, std::memory_order_relaxed);
		g_cs_c[t_rn_pase - 1u][DMedidos].fetch_add(1, std::memory_order_relaxed);
	}
	t_rn_pase    = 0;
	t_rn_paquete = nullptr;
	if (t_censo_e != nullptr && t_censo_paquete == packet) {
		t_censo_e->ciclos.fetch_add(ciclos, std::memory_order_relaxed);
		t_censo_e->medidos.fetch_add(1, std::memory_order_relaxed);
	}
	t_censo_e       = nullptr;
	t_censo_paquete = nullptr;
}
inline std::atomic<uint64_t> g_censo_last_ms {0};
inline void ReportCenso() {
	const uint64_t now = static_cast<uint64_t>(std::chrono::duration_cast<std::chrono::milliseconds>(
	                                               std::chrono::steady_clock::now().time_since_epoch())
	                                               .count());
	uint64_t last = g_censo_last_ms.load(std::memory_order_relaxed);
	if (last == 0) {
		g_censo_last_ms.compare_exchange_strong(last, now, std::memory_order_relaxed);
		return;
	}
	if (now - last < 5000 || !g_censo_last_ms.compare_exchange_strong(last, now, std::memory_order_relaxed)) return;
	static double tsc_per_us = [] {
		const auto     t0 = std::chrono::steady_clock::now();
		const uint64_t c0 = __rdtsc();
		while (std::chrono::steady_clock::now() - t0 < std::chrono::milliseconds(20)) {}
		return static_cast<double>(__rdtsc() - c0) / 20000.0;
	}();
	const uint64_t f1   = g_censo_fot.load(std::memory_order_relaxed);
	const uint64_t f0   = g_censo_fot0.exchange(f1, std::memory_order_relaxed);
	const double   fots = f1 > f0 ? static_cast<double>(f1 - f0) : 0.0;
	if (fots <= 0.0) return;
	struct Fila {
		CensoE*  e;
		uint64_t n, ciclos, medidos, grupos, indir;
	};
	Fila     filas[CensoN];
	uint32_t nf    = 0;
	uint64_t tot_n[2] {}, tot_c[2] {}, cop_n[2] {}, cop_c[2] {};
	for (auto& e: g_censo) {
		if (e.key.load(std::memory_order_relaxed) == 0) continue;
		const uint64_t n = e.n.load(std::memory_order_relaxed), c = e.ciclos.load(std::memory_order_relaxed),
		               m = e.medidos.load(std::memory_order_relaxed), g = e.grupos.load(std::memory_order_relaxed),
		               ind = e.indir.load(std::memory_order_relaxed);
		Fila f {&e, n - e.prev_n, c - e.prev_ciclos, m - e.prev_medidos, g - e.prev_grupos, ind - e.prev_indir};
		e.prev_n = n, e.prev_ciclos = c, e.prev_medidos = m, e.prev_grupos = g, e.prev_indir = ind;
		if (f.n == 0) continue;
		const uint32_t q = (e.key.load(std::memory_order_relaxed) >> 63u) != 0 ? 1u : 0u;
		tot_n[q] += f.n, tot_c[q] += f.ciclos;
		if (e.copia_si.load(std::memory_order_relaxed) > e.copia_no.load(std::memory_order_relaxed)) cop_n[q] += f.n, cop_c[q] += f.ciclos;
		filas[nf++] = f;
	}
	std::sort(filas, filas + nf, [](const Fila& a, const Fila& b) { return a.ciclos > b.ciclos; });
	const auto ms = [&](uint64_t c) { return static_cast<double>(c) / tsc_per_us / 1000.0 / fots; };
	std::printf("[render-nativo] fuera (dispatches sin pase capturado, %.0f fot): cola grafica %.1f/fot %.3f ms/fot (copia lineal "
	            "%.1f/fot %.3f ms) | cola compute %.1f/fot %.3f ms/fot (copia lineal %.1f/fot %.3f ms) | programas %u, "
	            "tabla llena %llu\n",
	            fots, static_cast<double>(tot_n[0]) / fots, ms(tot_c[0]), static_cast<double>(cop_n[0]) / fots, ms(cop_c[0]),
	            static_cast<double>(tot_n[1]) / fots, ms(tot_c[1]), static_cast<double>(cop_n[1]) / fots, ms(cop_c[1]), nf,
	            static_cast<unsigned long long>(g_censo_lleno.load(std::memory_order_relaxed)));
	for (uint32_t i = 0; i < nf && i < 14; ++i) {
		const auto&    f   = filas[i];
		const uint64_t key = f.e->key.load(std::memory_order_relaxed);
		std::printf("[render-nativo] fuera  cs 0x%llx %s: %.1f/fot (indirectos %.1f), grupos/dispatch %.1f, %.3f ms/fot "
		            "(%.2f us/dispatch), copia lineal %s\n",
		            static_cast<unsigned long long>(key & 0x7fffffffffffffffull), (key >> 63u) != 0 ? "compute" : "grafica",
		            static_cast<double>(f.n) / fots, static_cast<double>(f.indir) / fots,
		            f.n > f.indir ? static_cast<double>(f.grupos) / static_cast<double>(f.n - f.indir) : 0.0, ms(f.ciclos),
		            f.medidos ? static_cast<double>(f.ciclos) / tsc_per_us / static_cast<double>(f.medidos) : 0.0,
		            f.e->copia_si.load(std::memory_order_relaxed) > f.e->copia_no.load(std::memory_order_relaxed) ? "SI" : "no");
	}
	std::fflush(stdout);
}

} // namespace RenderNativo
