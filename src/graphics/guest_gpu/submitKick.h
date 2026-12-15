#ifndef GRAPHICS_GUEST_GPU_SUBMIT_KICK_H_
#define GRAPHICS_GUEST_GPU_SUBMIT_KICK_H_

// KYTY_SUBMIT_KICK=<K> (apagado por defecto; recomendado 32): envia el cmdbuf abierto antes de un
// draw/dispatch cuando la GPU ya termino todo lo enviado (esta ociosa), como mucho una comprobacion
// cada K draws/dispatches. Perfil 15-12 (presentacion, RTX 5080): "idle between cmdbufs" 2,92 ms/f
// y MasterSemaphore::WaitFor 3,07 ms/f (x2, esperas SRT): la GPU espera a que el hilo de render
// llegue al final del envio del juego (46 cmdbufs/f) y despues el hilo espera a la GPU. Un envio
// mas es solo un limite de cmdbuf mas en la misma cola: mismo orden, mismas barreras.
// Puro (sin Vulkan) para la simulacion de tests/submit_kick_sim.

#include <cstdint>
#include <cstdlib>

namespace Libs::Graphics::SubmitKick {

// 0 = apagado.
inline uint32_t ParseEvery(const char* value) {
	if (value == nullptr || value[0] < '0' || value[0] > '9') { // tambien "-3" (strtoul lo aceptaria)
		return 0;
	}
	char*               end = nullptr;
	const unsigned long v   = std::strtoul(value, &end, 10);
	if (end == value || *end != '\0' || v == 0) {
		return 0;
	}
	return v > 4096 ? 4096u : static_cast<uint32_t>(v);
}

inline uint32_t Every() {
	static const uint32_t every = ParseEvery(std::getenv("KYTY_SUBMIT_KICK"));
	return every;
}

// Donde se permite: hilo de graficos, sin hilo async configurado (planificador compartido sin el
// mutex) y sin KYTY_DRAW_PIPE.
inline bool Allowed(bool gpu_thread, bool async_thread, bool async_configured, bool draw_pipe) {
	return gpu_thread && !async_thread && !async_configured && !draw_pipe;
}

struct State {
	uint32_t since = 0;
};

// Un paquete antes de procesarlo. true: enviar ahora el cmdbuf abierto (antes de este paquete).
// gpu_idle solo se llama cuando toca comprobar (una vez cada `every` draws/dispatches).
template <class GpuIdle>
inline bool Step(State& state, uint32_t every, bool draw_or_dispatch, GpuIdle&& gpu_idle) {
	if (every == 0 || !draw_or_dispatch) {
		return false;
	}
	if (++state.since < every) {
		return false;
	}
	state.since = 0;
	return gpu_idle();
}

} // namespace Libs::Graphics::SubmitKick

#endif
