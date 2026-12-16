#ifndef EMULATOR_SRC_GRAPHICS_GUEST_GPU_MT_PURGADINAMICO_H_
#define EMULATOR_SRC_GRAPHICS_GUEST_GPU_MT_PURGADINAMICO_H_
// (int-tramos, 16/12) Tras vkCmdExecuteCommands el estado dinamico del primario queda INDEFINIDO (Vulkan). Algun driver
// (AMD en Windows) se salta un vkCmdSet* cuyo valor coincide con el ultimo que vio en ESE primario, sin contar lo que puso
// el secundario: la siguiente draw de la serie heredaria el estado del secundario (p. ej. depth bias de sombras).
// Remedio propio: justo despues del secundario, cada estado dinamico se fija DOS veces con dos valores distintos (A y
// luego B). Sea cual sea la sombra del driver, al menos una de las dos difiere y se emite, y tras la segunda sombra y
// hardware valen B. La siguiente draw fija su valor real: si es B se lo salta con razon (el hardware ya tiene B); si no,
// lo emite. Ademas el llamador invalida los caches de la serie (GraphicsGeneration y la epoca de la reproduccion) para que
// pipeline, buferes y estado se liguen otra vez. Generico (C = cola de comandos con los vkCmdSet*): lo usa
// grabacionKyty.cpp con vk::CommandBuffer y tests/TramoLargoSim.cpp con un modelo de driver que filtra redundantes.
#include <cstdint>

namespace Libs::Graphics::Mt::PurgaDinamico {

// Pone A y luego B en cada estado. `colores`: adjuntos de color para colorWriteEnable (0 = no se usa esa extension).
template <class C>
void Purga(C& c, uint32_t colores) {
	for (int pase = 0; pase < 2; ++pase) {
		const bool  b = pase == 1;
		const float f = b ? 0.0f : 1.0f;
		c.Viewport(f);
		c.Scissor(b ? 0 : 1);
		c.LineWidth(1.0f); // (sin wideLines solo vale 1.0: se fija igual, sin alternar)
		c.BlendConstants(f);
		c.DepthTest(b);
		c.DepthWrite(b);
		c.DepthCompare(b ? 0u : 7u);
		c.DepthBiasEnable(b);
		c.DepthBias(f);
		c.StencilCompareMask(b ? 0u : 0xffu);
		c.StencilWriteMask(b ? 0u : 0xffu);
		c.StencilReference(b ? 0u : 0xffu);
		if (colores != 0) c.ColorWrite(colores, b);
	}
}

} // namespace Libs::Graphics::Mt::PurgaDinamico

#endif
