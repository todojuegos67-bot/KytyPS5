// (fork-weave-rt2, fase 2) Opcion B: con el RT encendido (KYTY_HWRT=1, la grafica lo soporta y algun efecto RT
// elegido), los draws del G-buffer los hace el hilo de GPU por su camino normal (el de la captura), no el weave.
// Con el RT apagado nada de esto se usa: CapturaGbuffer() es false y los sitios que lo llaman quedan como antes.
#pragma once
#include <cstdint>

namespace RtWeave {
// Activo() del dispositivo y algun efecto RT pedido (KYTY_HWRT_REFL / KYTY_HWRT_SHADOW / KYTY_HWRT_LIGHTS /
// KYTY_RT_REFLECTIONS_HYBRID != "0").
// Se fija la primera vez que se pregunta con el dispositivo ya creado.
[[nodiscard]] bool CapturaGbuffer();

// El corte del turno (WeaveTest): el primer draw del G-buffer en [first, end), o end si no hay. Plantilla para
// probarla en Linux sin el renderer: `gbuffer(i)` dice si el draw hecho i es del G-buffer.
template <typename F>
[[nodiscard]] constexpr uint32_t PrimerGbuffer(uint32_t first, uint32_t end, F&& gbuffer) {
	for (uint32_t i = first; i < end; ++i)
		if (gbuffer(i)) return i;
	return end;
}

// Contadores para la linea [rt] (hilo de GPU): strands cortados por el RT y draws que salen del weave por ello.
void NotarCorte(uint32_t draws_fuera);
struct Corte {
	uint64_t strands = 0, draws = 0;
};
// Lee y pone a cero.
[[nodiscard]] Corte TomarCortes();
// Solo con CapturaGbuffer(): cada 5 s la linea [rt] (draws del G-buffer fuera del weave; efectos aun sin encender).
void Informe();
} // namespace RtWeave
