#pragma once
// wolv-weave-b (2f): los workers del weave traducen sus parcelas y graban con el Recorder (weave-draw.cpp).
// Copiado/adaptado de DevList1454/KytyPS5 (weave-base 7bc1a47b2, GPL-2): weave-worker.inc y weave-draw.inc (el cuerpo
// del worker por parcela y por draw), sobre lo que Wolverine ya tiene: los executors por hilo (e), el Recorder (b), el
// estado del procesador (a), las busquedas sin crear (2a-2d) y las puertas (2e, 2f).
//
// Por parcela, en su worker: un CommandProcessor propio restaurado del estado del hilo GPU en el primer draw
// (Parcel::cp_state), los executors del worker (olvidan lo de la parcela anterior), el Recorder del worker con un
// segmento abierto en el productor pasivo del hilo, y el recorrido de los paquetes (weave-walk.h). Cada draw va
// dentro de un Weave::DrawScope; una busqueda que crearia (Weave::Refused), una llamada que el Recorder no graba
// (RecorderRefusal) o un sitio desconfiado (Weave::TakeDistrust) dejan la parcela desconfiada con su motivo
// (Result::spoiled, Result::reason) y sin grabacion. Hecha entera: Result::chunks (lo grabado, para el empalme 2h),
// Result::reads (lo que leyeron los programas) y Result::made (un registro por draw).
//
// Lo que un draw del worker NO hace y debe el empalme (2h) por cada draw aceptado, en orden: CompleteDraw y
// Occlusion::NoteGuestDraw (graphicsRun.cpp), el uso de buferes e imagenes (TouchBuffer/last_use_tick,
// TouchSpeculated) y CpuCost::NoteProgram. (2f-b) Y, antes de reproducir lo grabado, Result::debts con
// WeavePayImageDebts (weaveImageDebts.h: objetivos, texturas, transiciones y notas de bindless, en orden), y poner
// Result::used_tick (CurrentTick del envio en el que empalma).
//
// Solo con KYTY_WEAVE (apagado-identico.sh): sin el weave nadie llama a nada de esto.

#include "weave.h"

#include <cstdint>

namespace Libs::Graphics {
class RenderContext;
class DescriptorHeap;
class StreamBuffer;
} // namespace Libs::Graphics

namespace Weave {

struct Parcel;

namespace DrawBodies {

// Hilo GPU, antes de Weave::Start: los traductores de Workers() workers (executors, Recorder y procesador propios).
// `interrupt_event_id`: el del procesador de la cola 0 (un worker nunca lanza interrupciones: no toma esos paquetes).
void Prepare(Libs::Graphics::RenderContext& renderer, int interrupt_event_id);
// Hilo GPU, tras Weave::StopAll: los traductores liberados.
void Destroy();
// Bodies::make y Bodies::release (weave.h); Fill los pone en `bodies` (el lector, Bodies::read, es de 2g).
void Make(uint32_t worker, Parcel& parcel);
void Release(Parcel& parcel);
void Fill(Bodies& bodies) noexcept;

// wolv-weave-b (2f-b): cada parcela de un worker toma una losa entera (SlabsPerWorker por worker, de SlabRingBytes de
// anillo): RenderContext::GetDescriptorHeap y BufferCache::GetUtilityBuffer(Stream) dan en un worker las de su losa
// (si no hay, el draw se corta). La losa vuelve al liberar la parcela con Result::used_tick (el tick del envio en el
// que la empalmo el hilo GPU; 0 si no se empalmo) y se reusa cuando la GPU ha pasado ese tick.
// (32 losas de 256 KiB: un worker hace 8-16 parcelas por fotograma y la GPU va 2-3 fotogramas por detras.)
inline constexpr uint32_t SlabsPerWorker = 32;
inline constexpr uint64_t SlabRingBytes  = uint64_t {256} << 10u;
[[nodiscard]] Libs::Graphics::DescriptorHeap& SlabHeap();
[[nodiscard]] Libs::Graphics::StreamBuffer&   SlabRing();
// wolv-weave-b (17/12): en que draw de la parcela falla la primera vuelta del worker (0, 1-3, 4-15, 16+), vaciado al
// leerlo (la linea [weave] fallo en el draw).
void TakeFailDraws(uint64_t (&out)[4]) noexcept;

} // namespace DrawBodies
} // namespace Weave
