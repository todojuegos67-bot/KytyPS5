#pragma once
// (retardo-ab) KYTY_RETARDO_AB=1 (apagado por defecto) junto a KYTY_CONVAR_AB y KYTY_MEDIR_FASES=1: prueba de causalidad.
// En las ventanas que ponen el interruptor KYTY_RETARDO=<codigo> se mete un retardo CONOCIDO (espera activa con rdtsc) de
// KYTY_RETARDO_US microsegundos por fotograma (200 por defecto) en un sitio; si el fotograma crece lo mismo (pendiente ~1)
// ese sitio esta en el camino critico y quitarle trabajo da fps; si no crece (~0) ahorrar ahi no da nada.
// Codigos (los de draws y dispatches se reparten entre las llamadas muestreadas de medir-fases, 1 de cada 64, en la fase):
//   1..12  draws, fase (codigo-1): 1 busqueda 2 evaluar 3 set 4 buffers 5 BDA 6 bloques 7 args 8 emision 9 begin 10 binds
//          11 draw 12 tras draw
//   21..27 dispatches: 21 entrada 22 evaluar 23 set 24 BDA 25 bloques 26 args 27 emision
//   50     hilo de render, de una vez al final del fotograma (flip)
//   60     hilo del juego, en la lectura del mando (una vez por fotograma del juego; el retardo se reparte si lee mas)
// (causa-juego) Lado del juego, UNA vez por fotograma (el primero que pasa tras cada flip del render se lleva el retardo
// entero; necesita KYTY_RETARDO_AB=1 al arrancar: los ganchos del eboot solo se ponen entonces, loader/demonsSoulsRetardo.inc):
//   61     juego-tick: entrada del tick del fotograma del juego eboot+0xb27ec0 (vtable+0x88 del objeto del juego; el bucle
//          principal lo llama en eboot+0xb27c30)
//   62     juego-fase18: entrada de eboot+0xb0e390 (lo llama el tick en 0xb27ffa / 0xb28023), antes de 0xb0d2e0(mundo, 0x18),
//          que reparte trabajos y espera cada lote con 0x8351b0 en 0xb0d674 ([lote+0x40] == 0, gestor q[0x2ee6550])
//   63     juego-tras-espera: al volver de eboot+0xb0e390 (ya acabada la espera de 0xb0d674), en el mismo hilo
//   64     envio-1: el primer envio grafico del fotograma (GuestGpu::Submit, hilo del juego, antes de su cerrojo)
//   65     suspend: entrada de AgcSuspendPoint (fin del fotograma del juego), antes de GuestGpu::Done
// Linea [retardo-ab] cada 30 s y al cerrar cada ciclo: por codigo, fotogramas, fotograma medio, ocupado medio del render,
// retardo metido de verdad (us/fot) y PENDIENTE = (fotograma - fotograma de las bases KYTY_RETARDO=0) / retardo metido.
// Apagado: una carga estatica por marca (dentro de medir-fases, que ya la paga) y una en la lectura del mando.
#include "local/ab-interruptores.h"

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

namespace RetardoAb {

[[nodiscard]] inline bool On() {
	static const bool on = [] {
		const char* v = std::getenv("KYTY_RETARDO_AB");
		return v != nullptr && v[0] == '1';
	}();
	return on;
}
[[nodiscard]] inline int64_t BudgetNs() {
	static const int64_t ns = [] {
		const char* v  = std::getenv("KYTY_RETARDO_US");
		long        us = v != nullptr ? std::strtol(v, nullptr, 10) : 200;
		if (us < 10 || us > 5000) us = 200;
		return static_cast<int64_t>(us) * 1000;
	}();
	return ns;
}
// ns por tick del TSC (medido una vez, 2 ms).
[[nodiscard]] inline double TicksPerNs() {
	static const double t = [] {
		const auto     c0 = std::chrono::steady_clock::now();
		const uint64_t r0 = __rdtsc();
		while (std::chrono::steady_clock::now() - c0 < std::chrono::milliseconds(2)) _mm_pause();
		const uint64_t r1 = __rdtsc();
		const double   ns = std::chrono::duration<double, std::nano>(std::chrono::steady_clock::now() - c0).count();
		return ns > 0 ? static_cast<double>(r1 - r0) / ns : 3.0;
	}();
	return t;
}
[[nodiscard]] inline int Code() {
	static std::atomic<int>* slot = nullptr;
	if (slot == nullptr) {
		if (!AbInterruptores::g_ready.load(std::memory_order_acquire)) return 0;
		slot = AbInterruptores::Slot("KYTY_RETARDO");
	}
	return slot->load(std::memory_order_relaxed);
}

// Un interruptor de KYTY_CONVAR_AB por nombre (0 si no hay ventanas o ninguna lo nombra). `name` debe ser un literal.
[[nodiscard]] inline int Switch(const char* name) {
	if (!AbInterruptores::g_ready.load(std::memory_order_acquire)) return 0;
	return AbInterruptores::Slot(name)->load(std::memory_order_relaxed);
}

inline std::atomic<uint64_t> g_hits_cur {0}, g_hits_last {0}, g_injected_ns {0};
inline std::atomic<uint64_t> g_epoch {1}; // (causa-juego) flips del render: una vez por fotograma
inline std::atomic<uint64_t> g_once[8] {}; // (causa-juego) la ultima epoca que se llevo el retardo, por codigo 61..68
inline std::atomic<uint64_t> g_game_cur {0}, g_game_last {0};
// Esperas del hilo de render en la cola de flips (videoOut.cpp): WAIT_FLIP_DONE (FlipQueue::Wait) y hueco de envio.
inline std::atomic<uint64_t> g_flip_wait_ns {0}, g_slot_wait_ns {0}, g_pool_wait_ns {0}; // (+ frame preparado libre, swapchain.cpp)

inline void Spin(int64_t ns) {
	if (ns <= 0) return;
	const uint64_t end = __rdtsc() + static_cast<uint64_t>(static_cast<double>(ns) * TicksPerNs());
	while (__rdtsc() < end) _mm_pause();
	g_injected_ns.fetch_add(static_cast<uint64_t>(ns), std::memory_order_relaxed);
}
inline void SpinShare(std::atomic<uint64_t>& cur, std::atomic<uint64_t>& last) {
	cur.fetch_add(1, std::memory_order_relaxed);
	const uint64_t n = last.load(std::memory_order_relaxed);
	Spin(BudgetNs() / static_cast<int64_t>(n == 0 ? 1 : n));
}

// Llamada muestreada de medir-fases entrando en una fase (kind 0 draw, 1 dispatch).
inline void OnPhase(uint32_t kind, uint32_t phase) {
	if (!On()) return;
	const int code = Code();
	if (code == 0) return;
	const int want = kind == 0 ? static_cast<int>(phase) + 1 : static_cast<int>(phase) + 21;
	if (code == want) SpinShare(g_hits_cur, g_hits_last);
}
// Hilo del juego, lectura del mando.
inline void OnGameTick() {
	if (!On() || Code() != 60) return;
	SpinShare(g_game_cur, g_game_last);
}

// (causa-juego) Un sitio del lado del juego (codigo 61..68): si las ventanas lo piden, el primero que pasa tras cada flip
// mete el retardo entero (KYTY_RETARDO_US) en su hilo. Apagado: una carga estatica.
inline void OnceSite(int code) {
	if (!On() || Code() != code) return;
	const int i = code - 61;
	if (i < 0 || i >= 8) return;
	const uint64_t e   = g_epoch.load(std::memory_order_relaxed);
	uint64_t       old = g_once[i].load(std::memory_order_relaxed);
	if (old == e || !g_once[i].compare_exchange_strong(old, e, std::memory_order_relaxed)) return;
	Spin(BudgetNs());
}

struct Acc {
	uint64_t frames = 0;
	double   frame_ms = 0, busy_ms = 0, inj_ms = 0, flipw_ms = 0, slotw_ms = 0, poolw_ms = 0;
};
constexpr int Codes = 64;
inline Acc g_acc[Codes];
inline Acc g_win[16]; // (por ventana de KYTY_CONVAR_AB, para los interruptores KYTY_*_AB sin codigo de retardo)

inline const char* CodeName(int c) {
	static const char* d[] = {"d-busqueda", "d-evaluar", "d-set", "d-buffers", "d-BDA", "d-bloques",
	                          "d-args", "d-emision", "d-begin", "d-binds", "d-draw", "d-tras"};
	static const char* x[] = {"x-entrada", "x-evaluar", "x-set", "x-BDA", "x-bloques", "x-args", "x-emision"};
	if (c == 0) return "BASE";
	if (c >= 1 && c <= 12) return d[c - 1];
	if (c >= 21 && c <= 27) return x[c - 21];
	if (c == 50) return "render-flip";
	if (c == 60) return "juego";
	static const char* j[] = {"juego-tick", "juego-fase18", "juego-tras-espera", "envio-1", "suspend"};
	if (c >= 61 && c <= 65) return j[c - 61];
	return "?";
}

inline void Report(const char* why) {
	const Acc& b = g_acc[0];
	if (b.frames == 0) return;
	const double bf = b.frame_ms / b.frames, bb = b.busy_ms / b.frames;
	std::printf("[retardo-ab] %s: BASE %llu fot fotograma %.3f ms ocupado %.3f ms espera WAIT_FLIP_DONE %.3f ms hueco-flip %.3f ms frame-preparado %.3f ms |", why,
	            static_cast<unsigned long long>(b.frames), bf, bb, b.flipw_ms / b.frames, b.slotw_ms / b.frames, b.poolw_ms / b.frames);
	for (int c = 1; c < Codes; ++c) {
		const Acc& a = g_acc[c];
		if (a.frames == 0) continue;
		const double f = a.frame_ms / a.frames, o = a.busy_ms / a.frames, inj = a.inj_ms / a.frames;
		std::printf(" %s: %llu fot fot %.3f ocup %.3f metido %.0f us PENDIENTE fot %.2f ocup %.2f frame-preparado %.3f |", CodeName(c),
		            static_cast<unsigned long long>(a.frames), f, o, inj * 1000.0, inj > 0 ? (f - bf) / inj : 0.0,
		            inj > 0 ? (o - bb) / inj : 0.0, a.poolw_ms / a.frames);
	}
	std::printf(" por ventana:");
	for (int w = 0; w < 16; ++w) {
		const Acc& a = g_win[w];
		if (a.frames == 0) continue;
		std::printf(" V%d %llu fot fot %.3f ocup %.3f frame-preparado %.3f flip %.3f;", w, static_cast<unsigned long long>(a.frames),
		            a.frame_ms / a.frames, a.busy_ms / a.frames, a.poolw_ms / a.frames, a.flipw_ms / a.frames);
	}
	std::printf("\n");
	std::fflush(stdout);
}

// Cada flip, hilo de render, tras ConvarAb::OnFlip. `side`: MedirFases::g_bda_side (3.. ventana; Asiento no cuenta).
inline void OnFlip(int side, int asiento, int64_t flip_ns, int64_t idle_ns) {
	if (!On()) return;
	static int64_t last_flip = 0, last_idle = 0, last_report = 0;
	static int     last_code = -1;
	g_hits_last.store(g_hits_cur.exchange(0, std::memory_order_relaxed), std::memory_order_relaxed);
	g_game_last.store(g_game_cur.exchange(0, std::memory_order_relaxed), std::memory_order_relaxed);
	g_epoch.fetch_add(1, std::memory_order_relaxed); // (causa-juego)
	const int code = Code();
	if (code == 50) Spin(BudgetNs());
	const uint64_t inj = g_injected_ns.exchange(0, std::memory_order_relaxed);
	const uint64_t fw  = g_flip_wait_ns.exchange(0, std::memory_order_relaxed);
	const uint64_t sw  = g_slot_wait_ns.exchange(0, std::memory_order_relaxed);
	const uint64_t pw  = g_pool_wait_ns.exchange(0, std::memory_order_relaxed);
	const double   frame_ms = last_flip != 0 ? static_cast<double>(flip_ns - last_flip) / 1e6 : 0.0;
	const double   idle_ms  = last_idle != 0 ? static_cast<double>(idle_ns - last_idle) / 1e6 : 0.0;
	last_flip = flip_ns;
	last_idle = idle_ns;
	// Fotograma completo de un mismo codigo (el primero tras un cambio no cuenta) y fuera del asiento.
	const bool count = side >= 3 && side != asiento && code == last_code && frame_ms > 0 && frame_ms < 100;
	last_code        = code;
	if (count && code >= 0 && code < Codes) {
		Acc& a = g_acc[code];
		++a.frames;
		a.frame_ms += frame_ms;
		a.busy_ms += frame_ms - idle_ms;
		a.inj_ms += static_cast<double>(inj) / 1e6;
		a.flipw_ms += static_cast<double>(fw) / 1e6;
		a.slotw_ms += static_cast<double>(sw) / 1e6;
		a.poolw_ms += static_cast<double>(pw) / 1e6;
	}
	if (count && side - 3 < 16) {
		Acc& w = g_win[side - 3];
		++w.frames;
		w.frame_ms += frame_ms;
		w.busy_ms += frame_ms - idle_ms;
		w.poolw_ms += static_cast<double>(pw) / 1e6;
		w.flipw_ms += static_cast<double>(fw) / 1e6;
	}
	if (last_report == 0) last_report = flip_ns;
	if (flip_ns - last_report >= 30'000'000'000ll) {
		last_report = flip_ns;
		Report("acumulado");
	}
}

} // namespace RetardoAb
