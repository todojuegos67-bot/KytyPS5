#pragma once
// (medir-fases) KYTY_MEDIR_FASES=1 (apagado por defecto): el coste REAL de cada fase de los draws y dispatches de tabla,
// sin KYTY_TECHO (TECHO pone un reloj en cada pieza y las infla ~10x: SITIO quito ~6000 operaciones/fot sin ganar nada).
// Solo 1 de cada 64 llamadas del hilo de render lleva reloj (rdtsc en cada cambio de fase); el resto paga una carga.
// Fases de un draw: busqueda (par, variante, estado), evaluar (SRT), set, buffers, BDA, bloques, args/indices, emision.
// De un dispatch: entrada, evaluar, set, BDA, bloques, args, emision.
// Linea [medir-fases] por ventana: con un modo ALTERNA (KYTY_PRECARGA_ALTERNA=1), una por ventana (ENCENDIDO / APAGADO, al
// cambiar); sin el, cada 300 flips. Por fase: ms/fot (muestras x64) y ns por llamada.
// Apagado: una carga estatica por llamada y por marca.
#include "local/diag-barato.h"
#include "local/retardo-ab.h"

#include <atomic>
#include <chrono>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#ifdef _MSC_VER
#include <intrin.h>
#else
#include <x86intrin.h>
#endif

namespace MedirFases {

// (diag-barato) La bandera en la linea de solo lectura de DiagBarato (antes un estatico con guarda en la linea de cache de
// atomicos que escriben otros hilos: 493 muestras de Mark con todo apagado); se lee igual, en el primer uso.
[[gnu::noinline]] inline bool LeerOn() {
	const char* v        = std::getenv("KYTY_MEDIR_FASES");
	const bool  is       = v != nullptr && v[0] == '1';
	int8_t      esperado = -1;
	if (DiagBarato::g_flags.medir_fases.compare_exchange_strong(esperado, is ? 1 : 0, std::memory_order_relaxed)) {
		if (is) {
			std::printf("[medir-fases] KYTY_MEDIR_FASES=1: coste real por fase de draws y dispatches de tabla (1 de cada 64)\n");
			std::fflush(stdout);
		}
		return is;
	}
	return esperado > 0;
}
[[nodiscard, gnu::always_inline]] inline bool On() {
	const int8_t v = DiagBarato::g_flags.medir_fases.load(std::memory_order_relaxed);
	if (v >= 0) [[likely]]
		return v != 0;
	return LeerOn();
}

enum Kind : uint32_t { KDraw, KDispatch, Kinds };
// Fases (compartidas; cada clase usa las suyas).
enum Phase : uint32_t { PEntry, PEval, PSet, PBufs, PBda, PBlocks, PArgs, PEmit, PBegin, PBinds, PDraw, PAfter, PXprTargets, PXprTransit, Phases };
// (emision: de un draw, "emision" = targets/transitos/en sitio; luego BeginRendering+estado dinamico, binds+push, las
// llamadas de draw y lo de despues; de un dispatch, todo en "emision")
inline constexpr const char* kNames[Phases] = {"busqueda/entrada", "evaluar", "set", "buffers", "BDA", "bloques", "args/indices",
                                               "emision", "begin+dinamico", "binds+push", "draw", "tras draw",
                                               "xpr-targets", "xpr-transit"};
// (xpr-medida, 12-11) PXprTargets / PXprTransit: NativeXprEmitTargets y TableTransit (table-xpr.inc, dentro de "emision")
// medidos aparte, ~2.400 llamadas/fot, para decidir si merece la pena tocarlos. Solo con KYTY_MEDIR_FASES=1 (camino
// normal, sin KYTY_TECHO); su tiempo sale de "emision".
constexpr uint32_t Sample = 64;

// Lado del modo ALTERNA en curso en el que cae la muestra: 0 APAGADO, 1 ENCENDIDO, 2 sin alterna (lo pone el modulo ALTERNA que se este midiendo).
// (convar-ab: 3.. = ventana 0.. de KYTY_CONVAR_AB, hasta 16 ventanas; Asiento = los primeros segundos de cada ventana,
// mientras el juego aplica sus convars: no se cuentan ni se imprimen)
inline std::atomic<int> g_bda_side {2};
constexpr int Sides   = 20;
constexpr int Asiento = 19;
// (render-ab) draws / dispatches de tabla muestreados desde el arranque (x Sample = llamadas): convar-ab saca de aqui los
// draws por fotograma de cada ventana, para ver si la escena cambio (si no esta quieto, la comparacion no vale).
inline std::atomic<uint64_t> g_calls_total[Kinds] {};
[[nodiscard]] inline int SideIndex(int side) { return side < 0 || side >= Sides ? 2 : side; }

struct alignas(64) Side {
	std::atomic<uint64_t> ticks[Kinds][Phases] {};
	std::atomic<uint64_t> calls[Kinds] {}, frames {0};
};
inline Side g_side[Sides];

// (diag-barato) Sin inicializadores: Scope la rellena solo en la llamada muestreada (antes se ponian a cero 112 bytes en
// cada draw y dispatch de tabla aunque estuviera apagado).
struct Probe {
	uint32_t kind, phase;
	uint64_t last;
	uint64_t ticks[Phases];
};
inline thread_local Probe*   t_probe = nullptr;
inline thread_local uint32_t t_count[Kinds] {};

// Al empezar un draw (TableTry / TableContinue) o un dispatch (TableDispatch). `render`: LiveCensus::g_render.
class Scope {
public:
	Scope(uint32_t kind, bool render) {
		if (!On() || !render || t_probe != nullptr || (++t_count[kind] % Sample) != 0) return;
		for (uint32_t p = 0; p < Phases; ++p) m_probe.ticks[p] = 0;
		m_probe.kind  = kind;
		m_probe.phase = PEntry;
		m_probe.last  = __rdtsc();
		t_probe       = &m_probe;
		m_on          = true;
		RetardoAb::OnPhase(kind, PEntry); // (retardo-ab, KYTY_RETARDO_AB)
	}
	~Scope() {
		if (!m_on) return;
		m_probe.ticks[m_probe.phase] += __rdtsc() - m_probe.last;
		t_probe    = nullptr;
		const int side = g_bda_side.load(std::memory_order_relaxed);
		auto& s    = g_side[SideIndex(side)];
		s.calls[m_probe.kind].fetch_add(1, std::memory_order_relaxed);
		g_calls_total[m_probe.kind].fetch_add(1, std::memory_order_relaxed);
		for (uint32_t p = 0; p < Phases; ++p)
			if (m_probe.ticks[p] != 0) s.ticks[m_probe.kind][p].fetch_add(m_probe.ticks[p], std::memory_order_relaxed);
	}
	Scope(const Scope&)            = delete;
	Scope& operator=(const Scope&) = delete;

private:
	Probe m_probe;
	bool  m_on = false;
};

// Cambio de fase de la llamada muestreada (si la hay). (diag-barato) Apagado: una carga en linea.
[[gnu::noinline]] inline void MarkMuestra(uint32_t phase) {
	if (Probe* p = t_probe; p != nullptr) {
		const uint64_t now = __rdtsc();
		p->ticks[p->phase] += now - p->last;
		p->last  = now;
		p->phase = phase;
		RetardoAb::OnPhase(p->kind, phase); // (retardo-ab, KYTY_RETARDO_AB)
	}
}
// (medir-lotes) La llamada de este hilo lleva reloj ahora; y quitar de su reloj un trabajo de medida (no cuenta en la fase).
[[nodiscard, gnu::always_inline]] inline bool Sampled() { return t_probe != nullptr; }
inline void Excluir(uint64_t ticks) {
	if (Probe* p = t_probe; p != nullptr) p->last += ticks;
}
[[gnu::always_inline]] inline void Mark(uint32_t phase) {
	if (!On()) [[likely]]
		return;
	MarkMuestra(phase);
}

// Cada flip, hilo de render (LiveControl::Flip). Apagado: una carga.
inline void OnFlip() {
	if (!On()) return;
	using Clock = std::chrono::steady_clock;
	static const Clock::time_point t0 = Clock::now();
	static Clock::time_point       w0 = t0;
	static uint64_t                c0 = __rdtsc();
	static int                     shown = -1;
	static uint32_t                flips = 0;
	const int                      side  = g_bda_side.load(std::memory_order_relaxed);
	if (shown < 0) shown = side;
	const bool change = side != shown;
	if (!change) {
		g_side[SideIndex(side)].frames.fetch_add(1, std::memory_order_relaxed);
		++flips;
	}
	if (!change && !(side == 2 && flips >= 300)) return;
	if (shown == Asiento) { // (render-ab) el asiento de una ventana: se tira
		auto& a = g_side[Asiento];
		a.frames.store(0, std::memory_order_relaxed);
		for (uint32_t k = 0; k < Kinds; ++k) {
			a.calls[k].store(0, std::memory_order_relaxed);
			for (uint32_t p = 0; p < Phases; ++p) a.ticks[k][p].store(0, std::memory_order_relaxed);
		}
		shown = side;
		flips = 0;
		w0    = Clock::now();
		c0    = __rdtsc();
		g_side[SideIndex(side)].frames.fetch_add(1, std::memory_order_relaxed);
		++flips;
		return;
	}
	// La ventana que termina: la del lado `shown`.
	const auto     now     = Clock::now();
	const uint64_t c1      = __rdtsc();
	const double   ns_tick = c1 > c0 ? std::chrono::duration<double, std::nano>(now - w0).count() / static_cast<double>(c1 - c0) : 0.0;
	auto&          s       = g_side[SideIndex(shown)];
	const double   frames  = static_cast<double>(s.frames.exchange(0, std::memory_order_relaxed));
	const auto     secs    = std::chrono::duration_cast<std::chrono::seconds>(now - t0).count();
	if (shown >= 3 && shown < Asiento)
		std::printf("[medir-fases] ventana %d, hasta el segundo %lld, %.0f fot:", shown - 3, static_cast<long long>(secs), frames);
	else
		std::printf("[medir-fases] ALTERNA %s, hasta el segundo %lld, %.0f fot:", shown == 1 ? "ENCENDIDO" : shown == 0 ? "APAGADO" : "-",
		            static_cast<long long>(secs), frames);
	for (uint32_t k = 0; k < Kinds; ++k) {
		const double calls = static_cast<double>(s.calls[k].exchange(0, std::memory_order_relaxed));
		double       sum   = 0;
		double       ms[Phases] {};
		for (uint32_t p = 0; p < Phases; ++p) {
			ms[p] = frames > 0 ? static_cast<double>(s.ticks[k][p].exchange(0, std::memory_order_relaxed)) * Sample * ns_tick / 1e6 / frames
			                   : 0.0;
			sum += ms[p];
		}
		const double per_frame = frames > 0 ? calls * Sample / frames : 0.0;
		std::printf(" | %s %.0f/fot %.2f ms/fot (%.0f ns/llamada):", k == KDraw ? "draws" : "dispatches", per_frame, sum,
		            per_frame > 0 ? sum * 1e6 / per_frame : 0.0);
		for (uint32_t p = 0; p < Phases; ++p)
			if (ms[p] > 0) std::printf(" %s %.2f", kNames[p], ms[p]);
	}
	std::printf("\n");
	std::fflush(stdout);
	shown = side;
	flips = 0;
	w0    = now;
	c0    = c1;
	if (change) {
		g_side[SideIndex(side)].frames.fetch_add(1, std::memory_order_relaxed);
		++flips;
	}
}

} // namespace MedirFases
