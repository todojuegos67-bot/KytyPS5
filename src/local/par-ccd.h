#pragma once
// (par-ccd, 12-13) KYTY_PAR_CCD (apagado por defecto): los trabajadores de la traduccion paralela (modo 4, KYTY_PAR_RENDER,
// "Kyty.Speculation") pasan a las CPU del proceso que NO son las del juego (KYTY_GAME_CPUS; en un Ryzen X3D: el otro CCD,
// CPUs 16-31), y el hilo de render y los hilos del juego se quedan solos en el CCD con V-Cache.
// Por que (log 20261213-195854-823, ventanas A/B): base cpu 15.50 / ocupado 15.55 ms (el render no pierde CPU); con
// KYTY_PAR_RENDER=6 cpu 12.6-12.8 pero ocupado 14.8-15.0: los 2.2 ms de hueco son las esperas del render a los trabajadores
// ("waits" 1.8-2.0 ms/frame en la linea Speculation: main thread), no desalojo. Los trabajadores tardan 30-32 ms de reloj
// por fotograma ('translation kept') para un trabajo que el render hace en ~8-9 ms: van ~3x mas lentos. Todos ellos
// heredan el conjunto por defecto del proceso = las 16 CPU del juego (ApplyGameCpus) y comparten nucleos/SMT con los 13
// 'BPE JobWorkerThread' y el hilo principal del juego (proceso 6.7-7.1 hilos de CPU en esas ventanas, todo en el CCD0).
// La linea [par-ccd] de cada informe dice, de las traducciones de los trabajadores: fraccion del reloj que estuvieron
// corriendo (QueryThreadCycleTime / reloj: < 1 = desalojados o esperando un cerrojo), en que CPU empezaron (juego / otras)
// y cuantas cambiaron de L3 a mitad.
//   KYTY_PAR_CCD=1: siempre. KYTY_PAR_CCD=1 dentro de ventanas de KYTY_CONVAR_AB: solo en esas ventanas (cada trabajador
//   cambia su conjunto de CPU al empezar su siguiente traduccion; nada cambia en lo que traduce).
// Sin KYTY_GAME_CPUS (CPU sin L3 asimetrica, Intel, la mayoria de PCs) o sin CPU fuera de las del juego: no hace nada.
// Sin modo 4 no se llama nunca.
#include <atomic>
#include <cstdint>
#include <cstdio>
#include <cstdlib>

#include "local/ab-interruptores.h"
#include "local/local-platform.h"
#include "local/retardo-ab.h"

namespace ParCcd {

struct Masks {
	uint64_t game  = 0;
	uint64_t other = 0; // 0: nada que hacer
};
[[nodiscard]] inline const Masks& GetMasks() {
	static const Masks m = [] {
		Masks       r;
		const char* list = std::getenv("KYTY_GAME_CPUS");
		if (list == nullptr || *list == '\0') return r;
		const uint64_t process = LocalPlatform::ProcessAffinityCpuMask();
		r.game                 = LocalPlatform::CpuListToMask(list) & process;
		r.other                = r.game != 0 ? process & ~r.game : 0;
		std::printf("[par-ccd] CPU del juego 0x%llx, otras CPU para los trabajadores 0x%llx%s\n",
		            static_cast<unsigned long long>(r.game), static_cast<unsigned long long>(r.other),
		            r.other == 0 ? " (ninguna: KYTY_PAR_CCD no hace nada)" : "");
		std::fflush(stdout);
		return r;
	}();
	return m;
}

[[nodiscard]] inline bool EnvOn() {
	static const bool on = [] {
		const char* v = std::getenv("KYTY_PAR_CCD");
		return v != nullptr && v[0] == '1';
	}();
	return on;
}

// Pedido ahora (env o ventana A/B).
[[nodiscard]] inline bool Wanted() {
	if (EnvOn()) return true;
	static std::atomic<int>* slot = nullptr;
	if (slot == nullptr) {
		if (!AbInterruptores::g_ready.load(std::memory_order_acquire)) return false;
		slot = AbInterruptores::Slot("KYTY_PAR_CCD");
	}
	return slot->load(std::memory_order_relaxed) != 0;
}

inline std::atomic<uint64_t> g_n {0};          // traducciones de los trabajadores
inline std::atomic<uint64_t> g_wall_ns {0};    // su reloj
inline std::atomic<uint64_t> g_cycles {0};     // sus ciclos corriendo (QueryThreadCycleTime)
inline std::atomic<uint64_t> g_on_game {0};    // empezaron en una CPU del juego
inline std::atomic<uint64_t> g_on_other {0};   // empezaron en otra CPU
inline std::atomic<uint64_t> g_l3_moves {0};   // acabaron en otra L3
inline std::atomic<uint64_t> g_applied {0};    // cambios de conjunto hechos
inline std::atomic<uint64_t> g_moved_now {0};  // traducciones con KYTY_PAR_CCD puesto

// Por trabajador (thread_local): el estado de su conjunto de CPU.
inline thread_local bool t_moved = false;

struct Sample {
	uint64_t ns     = 0;
	uint64_t cycles = 0;
	uint32_t cpu    = 0;
};

// Al empezar una traduccion de un trabajador (fuera de cerrojos).
[[nodiscard]] inline Sample Begin(uint64_t now_ns) {
	const auto& m    = GetMasks();
	const bool  want = m.other != 0 && Wanted();
	if (want != t_moved) {
		if (LocalPlatform::SetCurrentThreadCpus(want ? m.other : 0)) {
			t_moved = want;
			g_applied.fetch_add(1, std::memory_order_relaxed);
		}
	}
	Sample s;
	s.ns     = now_ns;
	s.cycles = LocalPlatform::CurrentThreadCycles();
	s.cpu    = LocalPlatform::CurrentCpu();
	return s;
}

inline void End(const Sample& s, uint64_t now_ns) {
	const auto&    m   = GetMasks();
	const uint32_t cpu = LocalPlatform::CurrentCpu();
	g_n.fetch_add(1, std::memory_order_relaxed);
	g_wall_ns.fetch_add(now_ns - s.ns, std::memory_order_relaxed);
	g_cycles.fetch_add(LocalPlatform::CurrentThreadCycles() - s.cycles, std::memory_order_relaxed);
	if (s.cpu < 64 && ((m.game >> s.cpu) & 1u) != 0) g_on_game.fetch_add(1, std::memory_order_relaxed);
	else g_on_other.fetch_add(1, std::memory_order_relaxed);
	if (s.cpu != cpu && s.cpu < 64 && cpu < 64 && (LocalPlatform::L3MaskOfCpu(s.cpu) >> cpu & 1u) == 0)
		g_l3_moves.fetch_add(1, std::memory_order_relaxed);
	if (t_moved) g_moved_now.fetch_add(1, std::memory_order_relaxed);
}

// Una linea por informe de la traduccion paralela (frames: los del informe).
inline void Report(double frames) {
	const uint64_t n      = g_n.exchange(0, std::memory_order_relaxed);
	const uint64_t wall   = g_wall_ns.exchange(0, std::memory_order_relaxed);
	const uint64_t cycles = g_cycles.exchange(0, std::memory_order_relaxed);
	const uint64_t game   = g_on_game.exchange(0, std::memory_order_relaxed);
	const uint64_t other  = g_on_other.exchange(0, std::memory_order_relaxed);
	const uint64_t moves  = g_l3_moves.exchange(0, std::memory_order_relaxed);
	const uint64_t moved  = g_moved_now.exchange(0, std::memory_order_relaxed);
	if (n == 0) return;
	const double run_ms  = static_cast<double>(cycles) / RetardoAb::TicksPerNs() / 1e6;
	const double wall_ms = static_cast<double>(wall) / 1e6;
	std::printf("[par-ccd] KYTY_PAR_CCD %s: trabajadores por fotograma reloj %.2f ms, corriendo %.2f ms (%.0f %%; el resto "
	            "desalojados/cerrojo), %llu traducciones (%.0f %% con el conjunto movido): empezaron en CPU del juego %.0f %%, "
	            "otras %.0f %%, cambiaron de L3 %llu; cambios de conjunto %llu en total\n",
	            Wanted() ? "puesto" : "quitado", wall_ms / frames, run_ms / frames, wall_ms > 0 ? 100.0 * run_ms / wall_ms : 0.0,
	            static_cast<unsigned long long>(n), 100.0 * static_cast<double>(moved) / static_cast<double>(n),
	            100.0 * static_cast<double>(game) / static_cast<double>(n),
	            100.0 * static_cast<double>(other) / static_cast<double>(n), static_cast<unsigned long long>(moves),
	            static_cast<unsigned long long>(g_applied.load(std::memory_order_relaxed)));
}

} // namespace ParCcd
