#ifndef EMULATOR_SRC_GRAPHICS_GUEST_GPU_MT_PURGADINAMICO_H_
#define EMULATOR_SRC_GRAPHICS_GUEST_GPU_MT_PURGADINAMICO_H_
// (int-tramos, 16/12) Tras vkCmdExecuteCommands el estado dinamico del primario queda INDEFINIDO (Vulkan). Algun driver
// (AMD en Windows) se salta un vkCmdSet* cuyo valor coincide con el ultimo que vio en ESE primario, sin contar lo que puso
// el secundario: la siguiente draw de la serie heredaria el estado del secundario (p. ej. depth bias de sombras).
// Remedio propio: justo despues del secundario, cada estado dinamico se fija con un centinela o DOS veces (A y
// luego B). Sea cual sea la sombra del driver, al menos una de las dos difiere y se emite, y tras la segunda sombra y
// hardware valen B. La siguiente draw fija su valor real: si es B se lo salta con razon (el hardware ya tiene B); si no,
// lo emite. Ademas el llamador invalida los caches de la serie (GraphicsGeneration y la epoca de la reproduccion) para que
// pipeline, buferes y estado se liguen otra vez. Generico (C = cola de comandos con los vkCmdSet*): lo usa
// grabacionKyty.cpp con vk::CommandBuffer y tests/TramoLargoSim.cpp con un modelo de driver que filtra redundantes.
#include <atomic>
#include <cstdint>

namespace Libs::Graphics::Mt::PurgaDinamico {

// (int-tramos 3) Estados con valor CENTINELA (uno que ninguna draw usa: tamanos no enteros, valores fuera de 8 bits, bias
// imposible): UN set basta: tras el, la sombra del driver es el centinela, distinto de todo valor real, asi que el set real
// de la draw siguiente siempre se emite. Booleanos y la comparacion de profundidad (todos sus valores son reales): dos sets
// (A y luego B). 17 vkCmdSet* en vez de 26. `control_un_set`: (solo la simulacion) booleanos con un solo set.
// (int-tramos 3) Coste medido (ciclos de __rdtsc y llamadas), lo lee [mt-serie].
inline std::atomic<uint64_t> g_ciclos {0}, g_llamadas {0};
inline constexpr float    CentinelaF   = 0.123f;
inline constexpr int32_t  CentinelaI   = 0x7ff0;
inline constexpr uint32_t CentinelaU   = 0x5a5a0000u;
template <class C>
void Purga(C& c, uint32_t colores, bool control_un_set = false) {
	c.Viewport(CentinelaF);
	c.Scissor(CentinelaI);
	c.BlendConstants(-CentinelaF);
	c.DepthBias(-1234.5f);
	c.StencilCompareMask(CentinelaU);
	c.StencilWriteMask(CentinelaU);
	c.StencilReference(CentinelaU);
	for (int pase = control_un_set ? 1 : 0; pase < 2; ++pase) {
		const bool b = pase == 1;
		c.DepthTest(b);
		c.DepthWrite(b);
		c.DepthCompare(b ? 0u : 7u);
		c.DepthBiasEnable(b);
		if (colores != 0) c.ColorWrite(colores, b);
	}
	// (LineWidth: sin wideLines solo vale 1.0, lo que tambien pone el secundario: nada que purgar)
}

} // namespace Libs::Graphics::Mt::PurgaDinamico

#endif
