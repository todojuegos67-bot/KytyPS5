#pragma once
// (pm4-ops, 12-07) Desglose del HILO DE RENDER por tipo de paquete PM4: ciclos TSC dentro de cada manejador (handler)
// en el recorrido normal de las DCB, por opcode, y cuantos por fotograma. Linea "[pm4-ops]" cada 5 s.
//
// Por que: en el log 20261207-094949-834 el hilo de render gasta ~13.9 ms/fot (cpu-hilos 945 ms/s a 68 fps) y lo que
// los contadores ya existentes reparten es ~4 ms (dispatches fuera de pases 1.97 [render-nativo fuera], vigilancia
// 0.90 [prot-lote], buffer/region sync + draw 0.71 [giro5s], trad1 ~0.3); las lineas SLOW Frame no muestran tiempo por
// tipo porque KYTY_CENSUS_LIGHT=1 no toma esos ambitos. Sin este reparto no se puede elegir con datos la siguiente capa.
//
// Coste: dos rdtsc y dos sumas por paquete, solo en el hilo de render (thread_local, sin atomicos en el camino). El
// informe lo hace el mismo hilo cada 5 s. KYTY_PM4_OPS=0 lo apaga (encendido por defecto: no cambia nada de lo que se
// dibuja, solo cuenta).
#include <x86intrin.h>

#include <algorithm>
#include <chrono>
#include <cstdint>
#include <cstdio>
#include <cstdlib>

namespace Pm4Ops {

// 0x00-0xff: opcode; 0x100: carreras de DRAW_INDEX_INDIRECT (TryDrawIndirectRun).
constexpr uint32_t N        = 0x101;
constexpr uint32_t DrawRun  = 0x100;

struct Estado {
	uint64_t ciclos[N] {};
	uint64_t n[N] {};
	uint64_t prev_ciclos[N] {};
	uint64_t prev_n[N] {};
	uint64_t fot = 0, prev_fot = 0;
	uint64_t t0_tsc = 0;
	std::chrono::steady_clock::time_point t0 {};
};
// Sumas: solo el hilo de render (LiveCensus::g_render en el llamador); el informe lo lee una vez por fotograma desde
// el hilo del flip (lecturas de uint64 alineados: como mucho un paquete de desfase, sin importancia para una media).
inline Estado* t_e = nullptr;
inline int8_t               g_on = -1;

[[gnu::noinline]] inline bool Leer() {
	const char* v = std::getenv("KYTY_PM4_OPS");
	g_on          = (v != nullptr && v[0] == '1') ? 1 : 0; // (medidas-off 12-07) apagado por defecto
	if (g_on != 0) {
		std::printf("[pm4-ops] KYTY_PM4_OPS=1: desglose del hilo de render por paquete PM4 cada 5 s (=0 lo apaga)\n");
		std::fflush(stdout);
	}
	return g_on != 0;
}
[[nodiscard]] inline bool On() { return g_on < 0 ? Leer() : g_on != 0; }

[[nodiscard]] inline Estado* E() {
	if (t_e == nullptr) t_e = new Estado; // (lo crea el primer uso; Leer/On ya paso antes en el mismo hilo de render)
	return t_e;
}
inline void Sumar(uint32_t op, uint64_t ciclos) {
	Estado* e = E();
	e->ciclos[op] += ciclos;
	e->n[op]++;
}

inline const char* Nombre(uint32_t op) {
	switch (op) {
		case 0x10: return "NOP";
		case 0x15: return "DISPATCH_DIRECT";
		case 0x16: return "DISPATCH_INDIRECT";
		case 0x22: return "COND_EXEC";
		case 0x25: return "DRAW_INDEX_INDIRECT";
		case 0x26: return "INDEX_BASE";
		case 0x27: return "DRAW_INDEX_2";
		case 0x2a: return "INDEX_TYPE";
		case 0x2d: return "DRAW_INDEX_AUTO";
		case 0x35: return "DRAW_INDEX_OFFSET_2";
		case 0x37: return "WRITE_DATA";
		case 0x38: return "DRAW_INDEX_INDIRECT_MULTI";
		case 0x3c: return "WAIT_REG_MEM";
		case 0x3f: return "INDIRECT_BUFFER";
		case 0x40: return "COPY_DATA";
		case 0x46: return "EVENT_WRITE";
		case 0x47: return "EVENT_WRITE_EOP";
		case 0x49: return "RELEASE_MEM";
		case 0x50: return "DMA_DATA";
		case 0x58: return "ACQUIRE_MEM";
		case 0x68: return "SET_CONFIG_REG";
		case 0x69: return "SET_CONTEXT_REG";
		case 0x76: return "SET_SH_REG";
		case 0x79: return "SET_UCONFIG_REG";
		case DrawRun: return "carreras DRAW_INDEX_INDIRECT";
		default: return nullptr;
	}
}

// Una vez por fotograma (flip); solo informa si el hilo de render ya sumo algo.
inline void Fotograma() {
	if (g_on != 1 || t_e == nullptr) return;
	Estado*    e   = t_e;
	const auto now = std::chrono::steady_clock::now();
	e->fot++;
	if (e->t0_tsc == 0) {
		e->t0_tsc = __rdtsc();
		e->t0     = now;
		return;
	}
	if (now - e->t0 < std::chrono::seconds(5)) return;
	const double us      = std::chrono::duration<double, std::micro>(now - e->t0).count();
	const double tsc_us  = static_cast<double>(__rdtsc() - e->t0_tsc) / us;
	const double fots    = static_cast<double>(e->fot - e->prev_fot);
	e->t0_tsc            = __rdtsc();
	e->t0                = now;
	e->prev_fot          = e->fot;
	if (fots <= 0.0 || tsc_us <= 0.0) return;
	uint32_t idx[N];
	uint64_t dc[N], dn[N];
	uint64_t tot = 0;
	for (uint32_t i = 0; i < N; ++i) {
		idx[i] = i;
		dc[i]  = e->ciclos[i] - e->prev_ciclos[i];
		dn[i]  = e->n[i] - e->prev_n[i];
		e->prev_ciclos[i] = e->ciclos[i];
		e->prev_n[i]      = e->n[i];
		tot += dc[i];
	}
	std::sort(idx, idx + N, [&](uint32_t a, uint32_t b) { return dc[a] > dc[b]; });
	const auto ms = [&](uint64_t c) { return static_cast<double>(c) / tsc_us / 1000.0 / fots; };
	std::printf("[pm4-ops] %.0f fot (%.1f ms/fot de reloj): dentro de manejadores PM4 %.3f ms/fot | por paquete (ms/fot, "
	            "paquetes/fot, us/paquete):",
	            fots, us / 1000.0 / fots, ms(tot));
	for (uint32_t k = 0; k < 12 && dc[idx[k]] != 0; ++k) {
		const uint32_t op = idx[k];
		const char*    nm = Nombre(op);
		if (nm != nullptr) std::printf(" %s", nm);
		else std::printf(" op0x%02x", op);
		std::printf("=%.3f/%.1f/%.2f", ms(dc[op]), static_cast<double>(dn[op]) / fots,
		            dn[op] ? static_cast<double>(dc[op]) / tsc_us / static_cast<double>(dn[op]) : 0.0);
	}
	std::printf("\n");
	std::fflush(stdout);
}

} // namespace Pm4Ops
