#ifndef EMULATOR_SRC_GRAPHICS_GUEST_GPU_SRTIDLEWORK_H_
#define EMULATOR_SRC_GRAPHICS_GUEST_GPU_SRTIDLEWORK_H_

// KYTY_SRT_HUECO (apagado por defecto). El hilo GPU, cuando todas las colas esperan a que llegue
// una descarga de SRT (Thread::WaitSrtDownload, ~1 ms cada vez, 40-100 veces por segundo en
// Wolverine), estaba parado en MasterSemaphore::WaitFor. Mientras tanto la GPU va terminando los
// ticks anteriores, y las operaciones diferidas de esos ticks (CommandScheduler::
// PopPendingOperations: publicar descargas en la memoria del juego, restaurar protecciones, soltar
// buferes y staging...) se quedaban para el siguiente draw/dispatch, ya en el camino critico
// (X PopPendingOperations 1,6-2,4 ms/f en wolverine.log del 20/12).
//
// Con KYTY_SRT_HUECO=1 la espera se hace a trozos: se espera al tick de la operacion diferida mas
// antigua (si es anterior al de la descarga y esta enviado), se ejecutan las que ya estan libres
// con el mismo PopPendingOperations de siempre, y se vuelve a esperar, hasta que llega la
// descarga o se agota el trozo de 2 ms. Nada cambia de orden: las operaciones son las mismas, en
// el mismo orden FIFO, nunca antes de que su tick termine (lo comprueba PopPendingOperations) y
// solo en un punto en el que el hilo GPU no hace nada mas (entre la espera y el siguiente
// PopPendingOperations no habia otro trabajo que se adelante a ellas, salvo paquetes que ahora ven
// lo ya publicado antes, como en la consola). Solo con un command buffer abierto (Active), como en
// un draw o dispatch. KYTY_SRT_HUECO=2: tambien antes de dormir sin trabajo (Thread::WaitEmpty),
// solo lo que ya esta libre.
//
// Plantilla para que el simulador (tools/wolverine/srt-hueco) use este mismo codigo.

#include <algorithm>
#include <chrono>
#include <cstdint>
#include <cstdlib>

namespace Libs::Graphics::SrtHueco {

inline int Mode() {
	static const int mode = [] {
		const char* value = std::getenv("KYTY_SRT_HUECO");
		if (value == nullptr) return 0;
		return value[0] == '1' ? 1 : (value[0] == '2' ? 2 : 0);
	}();
	return mode;
}

struct Stats {
	uint64_t waits     = 0; // esperas de SRT hechas a trozos
	uint64_t pops      = 0; // PopPendingOperations ejecutados dentro de la espera
	uint64_t pop_ns    = 0; // tiempo de esas operaciones (trabajo sacado del camino critico)
	uint64_t op_waits  = 0; // esperas parciales a un tick de operacion
	uint64_t empty_pops   = 0; // KYTY_SRT_HUECO=2: antes de Thread::WaitEmpty
	uint64_t empty_pop_ns = 0;
};

inline uint64_t NowNs() {
	return static_cast<uint64_t>(std::chrono::duration_cast<std::chrono::nanoseconds>(
	                                 std::chrono::steady_clock::now().time_since_epoch())
	                                 .count());
}

// Scheduler: Active(), IsFree(tick), WaitFor(tick, ns), CurrentTick(), OldestPendingTick() (0: no
// operation), PopPendingOperations(). scope(f): runs f with the renderer held as for a dispatch
// (Active and the operation queue are read there too). Returns whether pending_tick landed within
// budget_ns, as scheduler.WaitFor(pending_tick, budget_ns) did.
template <typename Scheduler, typename Scope, typename Clock = uint64_t (*)()>
bool WaitDoingOperations(Scheduler& scheduler, Scope&& scope, uint64_t pending_tick, uint64_t budget_ns,
                         Stats& stats, Clock clock = &NowNs) {
	const uint64_t begin = clock();
	stats.waits++;
	for (;;) {
		// The oldest operation still waiting for the GPU after running the ones already free.
		uint64_t front = 0;
		scope([&] {
			if (!scheduler.Active()) {
				return; // as in a draw or dispatch: operations may record into the open buffer
			}
			uint64_t oldest = scheduler.OldestPendingTick();
			if (oldest != 0 && scheduler.IsFree(oldest)) {
				// What the next draw or dispatch would run first, now, while there is nothing else to do.
				const uint64_t t0 = clock();
				scheduler.PopPendingOperations();
				stats.pops++;
				stats.pop_ns += clock() - t0;
				oldest = scheduler.Active() ? scheduler.OldestPendingTick() : 0;
			}
			front = oldest;
		});
		if (scheduler.IsFree(pending_tick)) {
			return true;
		}
		const uint64_t elapsed = clock() - begin;
		if (elapsed >= budget_ns) {
			return false;
		}
		// Only a submitted tick can be waited for; the open command buffer's never lands here.
		const uint64_t target =
		    front != 0 && front < pending_tick && front < scheduler.CurrentTick() ? front : pending_tick;
		const bool landed = scheduler.WaitFor(target, budget_ns - elapsed);
		if (target == pending_tick) {
			return landed;
		}
		stats.op_waits++;
	}
}

// KYTY_SRT_HUECO=2, before the GPU thread sleeps for new work (Thread::WaitEmpty): the operations
// already free, nothing waited for. Whether any ran (the caller then looks for work again).
template <typename Scheduler, typename Scope, typename Clock = uint64_t (*)()>
bool RunFreeOperations(Scheduler& scheduler, Scope&& scope, Stats& stats, Clock clock = &NowNs) {
	bool ran = false;
	scope([&] {
		if (!scheduler.Active()) {
			return;
		}
		const uint64_t oldest = scheduler.OldestPendingTick();
		if (oldest == 0 || !scheduler.IsFree(oldest)) {
			return;
		}
		const uint64_t t0 = clock();
		scheduler.PopPendingOperations();
		stats.empty_pops++;
		stats.empty_pop_ns += clock() - t0;
		ran = true;
	});
	return ran;
}

} // namespace Libs::Graphics::SrtHueco

#endif /* EMULATOR_SRC_GRAPHICS_GUEST_GPU_SRTIDLEWORK_H_ */
