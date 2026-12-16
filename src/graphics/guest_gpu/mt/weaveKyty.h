#ifndef EMULATOR_SRC_GRAPHICS_GUEST_GPU_MT_WEAVEKYTY_H_
#define EMULATOR_SRC_GRAPHICS_GUEST_GPU_MT_WEAVEKYTY_H_
// (int-weave2-b2, docs §44) Los workers del weave en el emulador: 2-4 hilos (mt/weaveWorker.h NumWorkers, sin reservar
// ningun nucleo), cada uno con su RenderExecutor "worker" (lee el catalogo de la serie: ReadCatalogOf), su anillo
// m_weave_ring (StreamBuffer de 16 MiB = 16 parcelas de 1 MiB, con direccion de dispositivo) y su propio pool de
// command buffers (MhSecondaries::Pools, su Lane). Bucle de parcelas: Weave::Workers sobre Weave::Reparto.
// Por llamada: TableBlocksT<Worker> (RenderExecutor::WeaveTablaDraw) con el estado de la draw que deja el lector (A)
// en la Entrada de la llamada; trad1 como efecto diferido (Notas por parcela, la serie las aplica con WeaveAplicaTrad1).
// Encendido: KYTY_MT_WEAVE=1 (apagado por defecto). KYTY_MT_WEAVE_WORKERS fija el numero (1-4).
// Adaptado de DevList1454/KytyPS5 (weave-base, GPL-2): src/local/weave.cpp (Start, WorkerMain), weave-worker.inc.
#include "graphics/guest_gpu/mt/trad1Diferido.h"
#include "graphics/guest_gpu/mt/weaveWorker.h"

#include <cstdint>

namespace Libs::Graphics {
class RenderContext;
namespace HW {
class Shader;
} // namespace HW
} // namespace Libs::Graphics

namespace Libs::Graphics::Mt::WeaveKyty {

inline constexpr uint32_t BytesImagen = 1024, Ranuras = 64;
using ParcelaK = Weave::Parcela<BytesImagen>;

// Lo que el lector (A) deja por llamada de la parcela (indice i - ini). sh nulo = la llamada no es una draw de tabla.
struct Entrada {
	const HW::Shader* sh = nullptr;
	uint32_t          paquete = 0; // su paquete en el flujo (Hecho: [paquete, paquete + 1))
};
// Al lado de cada ranura: las entradas (A) y las notas trad1 y los bloques (B2; la serie los lee tras `listos`).
struct Lado {
	Entrada                                         e[Weave::LlamadasMax];
	std::array<uint64_t, 2>                         bloques[Weave::LlamadasMax] {};
	Trad1Dif::Notas                                 notas;
	std::array<uint32_t, 2>                         notas_de[Weave::LlamadasMax] {}; // [ini, fin) en notas por llamada
};

// Hilo de render, una vez: crea los executors worker y arranca los hilos (KYTY_MT_WEAVE=1). Devuelve cuantos.
uint32_t Arranca(RenderContext& r);
void     Para();
[[nodiscard]] bool                      Activo() noexcept;
[[nodiscard]] Weave::Reparto<BytesImagen, Ranuras>* Cola() noexcept; // la del lector (A)
[[nodiscard]] Lado*                     LadoDe(uint64_t serie) noexcept;
[[nodiscard]] const Weave::Medidas&     Medidas() noexcept;
// Linea [mt-weave] de B2 (parcelas, draws resueltas por worker %, huecos por motivo, ns por llamada, trad1 diferido).
int Linea(char* s, size_t n);

} // namespace Libs::Graphics::Mt::WeaveKyty

#endif // EMULATOR_SRC_GRAPHICS_GUEST_GPU_MT_WEAVEKYTY_H_
