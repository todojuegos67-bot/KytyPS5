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
class RenderExecutor;
namespace HW {
class Shader;
} // namespace HW
} // namespace Libs::Graphics

namespace Libs::Graphics::Mt::WeaveKyty {

inline constexpr uint32_t BytesImagen = 1024, Ranuras = 16; // (16: cada ranura guarda 128 HW::Shader copiados)
using ParcelaK = Weave::Parcela<BytesImagen>;

// Lo que el lector (A) deja por llamada de la parcela (indice i - ini). sh nulo = la llamada no es una draw de tabla.
struct Entrada {
	const HW::Shader* sh = nullptr;
	uint32_t          paquete = 0; // su paquete en el flujo (Hecho: [paquete, paquete + 1))
	uint64_t          ib = 0, ib_bytes = 0; // el bufer de indices que lee (Hecho: Lee sus paginas)
	uint64_t          args = 0, args_bytes = 0; // argumentos indirectos que lee la GPU
};
// Al lado de cada ranura: las entradas (A) y las notas trad1 y los bloques (B2; la serie los lee tras `listos`).
struct Lado {
	Entrada                                         e[Weave::LlamadasMax];
	std::array<uint64_t, 2>                         bloques[Weave::LlamadasMax] {};
	Trad1Dif::Notas                                 notas;
	std::array<uint32_t, 2>                         notas_de[Weave::LlamadasMax] {}; // [ini, fin) en notas por llamada
	uint64_t                                        dcb = 0; // la DCB (numero del lector) de la parcela
	uint32_t                                        resueltas = 0; // llamadas con Hecho del worker
};

// KYTY_MT_WEAVE=1 pedido (se lee una vez).
[[nodiscard]] bool Pedido() noexcept;
// Hilo de render, una vez: crea los executors worker y arranca los hilos (KYTY_MT_WEAVE=1). `incompatible`: lo que esta
// encendido y no puede ir con el weave (el modo 4, KYTY_CORTE_ACB): entonces el weave se apaga y el log lo dice.
uint32_t Arranca(RenderContext& r, const char* incompatible);

// ---- El lector (A, hilo Kyty.Foto): una parcela por <= 128 draws seguidas de una DCB ----
void LectorEmpiezaDcb(uint64_t dcb);
// Una draw de la pasada: `sh` el estado ANTES de la draw (se copia); `foto` su indice en la DCB.
void LectorDraw(const HW::Shader& sh, uint32_t foto, uint64_t ib, uint64_t ib_bytes, uint64_t args, uint64_t args_bytes);
// Corta la parcela abierta (un dispatch, el final de la DCB) y la publica a los workers.
void LectorCorta();

// ---- Punto seguro (mt/safepoint.h) ----
// Cada worker esta en su seccion (Ebr::Entra/Sale) durante una draw; con una parada pedida deja la draw como hueco
// (Motivo Parada). La serie, antes de una escritura ESTRUCTURAL de algo que el worker lea sin otra proteccion, llama a
// ParaWorkers (<= 40 us; false: no salieron a tiempo -> diferir la escritura) y despues a SigueWorkers.
// Hoy: borrar buferes -> diferido por la EBR de la cache de buferes (BcMh::ReadSection, por draw en el worker);
// catalogo -> CatalogWrite exclusivo contra el CatalogRead del worker; cache de texturas -> el worker no la lee (hueco).
[[nodiscard]] bool ParaWorkers() noexcept;
void               SigueWorkers() noexcept;

// ---- Para el render (C, int-weave2-b3) ----
// Con true, cada parcela espera tambien a que el render la suelte (refs 2); con false (por defecto, sin empalme) solo
// al worker. Llamarla antes de la primera parcela.
void RenderConsume(bool si) noexcept;
// La parcela `serie` (0, 1, 2... en orden) si ya esta publicada y es esa; nullptr si no.
[[nodiscard]] ParcelaK* RenderParcela(uint64_t serie) noexcept;
// El render ya no la usa (solo con RenderConsume(true)).
void RenderSuelta(uint64_t serie) noexcept;
// La serie, EN ORDEN, al reproducir la llamada `llamada` (indice en la parcela) del worker: aplica sus notas trad1
// (RenderExecutor::WeaveAplicaTrad1). false: alguna ya no vale -> la draw la hace la serie (hueco Invalida).
[[nodiscard]] bool AplicaTrad1Llamada(RenderExecutor& serie, uint64_t parcela, uint32_t llamada);
void     Para();
[[nodiscard]] bool                      Activo() noexcept;
[[nodiscard]] Weave::Reparto<BytesImagen, Ranuras>* Cola() noexcept; // la del lector (A)
[[nodiscard]] Lado*                     LadoDe(uint64_t serie) noexcept;
[[nodiscard]] const Weave::Medidas&     Medidas() noexcept;
// Linea [mt-weave] de B2 (parcelas, draws resueltas por worker %, huecos por motivo, ns por llamada, trad1 diferido).
int Linea(char* s, size_t n);
// La linea en el log, cada 5 s como mucho (hilo de render, en el limite de fotograma).
void LogCada5s();

} // namespace Libs::Graphics::Mt::WeaveKyty

#endif // EMULATOR_SRC_GRAPHICS_GUEST_GPU_MT_WEAVEKYTY_H_
