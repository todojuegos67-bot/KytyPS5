#pragma once
// wolv-weave-b (18/12 f): el render pass a traves del empalme. Sin esto, cada parcela empalmada partia el render pass del
// hilo GPU dos veces (SpliceChunks cerraba el suyo antes de reproducir y el worker cerraba el suyo al terminar): la GPU
// guardaba y volvia a cargar los adjuntos (y vaciaba las escrituras pendientes de los draws) en sitios donde sin weave no
// lo hace. Las mismas reglas las usa tools/weave-b/sim-pase (sin dependencias de Vulkan).
//
// Worker: su primer BeginRendering, si antes no grabo ningun trabajo (WorkCalls igual que al empezar) ni tiene
// escrituras pendientes, no se graba: queda abierto con ese estado ("cabeza diferida"). Al terminar, un pase abierto no se
// cierra: su estado y sus escrituras pendientes pasan al hilo GPU ("cola abierta").
// Empalme (hilo GPU): con cabeza diferida, si su pase abierto es el mismo estado se continua (ni End ni Begin), salvo
// que tenga escrituras pendientes y el worker cierre el pase dentro (entonces su barrera de cierre seria otra: se
// cierra aqui y se abre el de la cabeza, y eso cuenta como pase y barrera extra). Con otro estado: End + Begin de la
// cabeza, lo mismo que haria BeginRendering sin weave. Sin cabeza diferida: End (el worker empezo con trabajo fuera de
// un pase; sin weave el hilo GPU tambien cerraria ahi). Tras reproducir, la cola abierta queda como pase del hilo GPU.

#include <cstdint>

namespace Weave::Pass {

[[nodiscard]] constexpr bool DeferFirst(bool rendering, uint64_t work_now, uint64_t work_at_begin, bool pending) noexcept {
	return !rendering && work_now == work_at_begin && !pending;
}

struct Decision {
	bool end_gpu       = true;  // cerrar el pase abierto del hilo GPU antes de reproducir
	bool begin_head    = false; // abrir en el hilo GPU el pase de la cabeza diferida
	bool extra_pass    = false; // un corte que sin weave no habria
	bool extra_barrier = false; // y con el, la barrera de escrituras pendientes de mas
};

[[nodiscard]] constexpr Decision AtSplice(bool gpu_rendering, bool same_state, bool gpu_pending, bool head_deferred,
                                          uint32_t worker_ends) noexcept {
	if (!head_deferred) return {};
	const bool same = gpu_rendering && same_state;
	if (same && (!gpu_pending || worker_ends == 0)) return {false, false, false, false};
	return {true, true, same, same && gpu_pending};
}

} // namespace Weave::Pass
