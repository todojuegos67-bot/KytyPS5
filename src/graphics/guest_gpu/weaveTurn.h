#ifndef EMULATOR_SRC_GRAPHICS_GUEST_GPU_WEAVETURN_H_
#define EMULATOR_SRC_GRAPHICS_GUEST_GPU_WEAVETURN_H_
// wolv-weave-b (2g, 2h, 2j): el lector del weave y el empalme en el hilo GPU (weaveTurn.cpp).
// Copiado/adaptado de DevList1454/KytyPS5 (weave-base 7bc1a47b2, GPL-2): scout.cpp (el lector Kyty.WeaveRead) y
// weave-turn.inc (la apertura y el empalme), reducidos a lo que Wolverine tiene: sin speculation, sin cadenas de
// strands; una parcela se empalma entera o la hace el hilo GPU.
//
// Lector (2g): copia cada envio grafico de la cola 0 (por la vista de respaldo con lectura vigilada del PageManager,
// o la copia de KYTY_COPY_SUBMISSIONS), lleva su propio procesador de comandos con los manejadores de registros, y corta
// parcelas de draws directos seguidos (de ShortestParcel a KYTY_WEAVE_CALLS draws) entre dispatches, barreras y
// cualquier paquete que el worker no toma. Se pone en paso con el hilo GPU (su estado al empezar un envio) al empezar,
// tras un hueco o un reinicio y cuando el hilo GPU vio registros distintos.
//
// Empalme (2h), en el hilo GPU y en orden, en el primer draw de la parcela: comandos iguales, SameDrawState y los
// registros, WeaveProgramReadsStill, cada bufer (GetBufferIfLive, RegisteredSince y la misma busqueda sin crear),
// cada imagen (StillResolved o RefreshAtCommit), y WeavePayImageDebts; entonces reproduce lo grabado (SpliceChunks:
// mueve SpliceSerial), pone used_tick, toca buferes e imagenes, y cada draw de la parcela solo paga CompleteDraw y la
// cuenta de oclusion. Si algo no coincide, la parcela se suelta y el hilo GPU hace sus draws como siempre.
//
// Log (2j): [weave] cada 5 s y [fps-juego].
//
// Solo con KYTY_WEAVE=1 (apagado-identico.sh): sin el weave nadie llama a nada de esto.

#include "common/slotVector.h"
#include "weave-buffer-writes.h"

#include <cstdint>
#include <memory>
#include <span>
#include <vector>

namespace Libs::Graphics {

class CommandProcessor;
class RenderContext;

// Un bufer que tomo un draw del worker: la busqueda (ObtainBuffer de lectura, o FindBuffer: `lookup_only`), su
// respuesta (id, bufer, desplazamiento) para repetirla en el empalme.
struct WeaveBufferUse {
	Common::SlotId id;
	uint64_t       vaddr = 0, size = 0, offset = 0;
	const void*    buffer      = nullptr;
	bool           lookup_only = false;
	// wolv-weave-b (17/12): una lectura pequena CPU-modificada copiada al anillo de la losa, como el atajo del stream
	// buffer de ObtainBuffer (sus bytes en el ReadLog de la parcela; sin bufer de la cache: id vacio).
	bool           streamed    = false;
	// (18/12 c) region modificada (CPU o GPU): el worker no copio nada; el hilo GPU la sincroniza al empalmar, en orden,
	// antes de reproducir (BufferCache::WeavePayBufferDebt), tras comprobar que el bufer y su desplazamiento son los mismos.
	bool           debt        = false;
};
// wolv-weave-c (paso 5): un DISPATCH_DIRECT que un worker tradujo (RenderExecutor::WeaveDispatchDirect). Lo que el hilo
// GPU hace en su sitio y el worker no (GpuTiming::NoteComputeLanes, DrawPrep::NoteGoodPair, caja negra, PickShader) lo
// paga el hilo GPU al pasar por el paquete dentro del tramo empalmado (WeaveTurn::SplicedDispatch), en orden.
struct WeaveDispatchNote {
	uint32_t op              = 0; // su op en la parcela (Ledger::Op)
	uint32_t lanes           = 1; // NoteComputeLanes
	uint64_t hash            = 0; // shader_hash del programa
	uint64_t cs_addr         = 0; // cs_regs.data_addr (NoteGoodPair)
	uint64_t ns              = 0; // lo que tardo el worker en traducirlo (la linea [weave] dispatches)
	uint64_t meta_generation = 0; // TextureCache::MetaGeneration() al mirar los borrados de metadatos
	bool     hudless         = false; // WolverineHudless::Wanted() al traducir (debe seguir igual al empalmar)
};

struct WeaveBufferUses {
	std::vector<WeaveBufferUse> list;
	// wolv-weave-c (paso 3): las escrituras de bufer de la parcela y los accesos por op (deuda en orden).
	Weave::BufferWrites::Ledger writes;
	// wolv-weave-c (paso 5): los dispatches de la parcela, en orden.
	std::vector<WeaveDispatchNote> dispatches;
	void Clear() {
		list.clear();
		writes.Clear();
		dispatches.clear();
	}
};

namespace WeaveTurn {

// --- Worker ---
// La lista del hilo mientras traduce una parcela (null: ninguna; una busqueda sin lista corta el draw).
void BeginBufferUses(WeaveBufferUses* uses) noexcept;
void NoteBufferUse(const WeaveBufferUse& use);
// wolv-weave-c (paso 3): una escritura de bufer de la op actual (solo con Weave::BufferWrites::Allowed()), la op
// siguiente y una barrera grabada por el worker en su sitio.
void NoteBufferWrite(uint64_t id, uint64_t vaddr, uint64_t size, uint64_t written_vaddr, uint64_t written_size);
void NoteNextOp() noexcept;
void NoteWorkerBarrier() noexcept;
// wolv-weave-c (paso 5): el dispatch hecho por el worker (sin lista: Weave::Refuse). La op actual del Ledger.
void NoteDispatch(WeaveDispatchNote note);
[[nodiscard]] uint32_t CurrentOp() noexcept;
// Si el lector mete los DISPATCH_DIRECT en las parcelas: KYTY_WEAVE_DISPATCH distinto de 0, sin KYTY_DISPATCH_RUNS
// (sus barreras saltadas miran paquetes por delante desde el hilo GPU) y con las barreras de dispatch puestas.
[[nodiscard]] bool DispatchesOn() noexcept;
// (18/12 c) Una deuda de subida apuntada (gpu: la region era GPU-modificada), para la linea [weave] subida.
void NoteDebt(bool gpu) noexcept;
// (18/12 g) Worker: la region modificada cuya busqueda como deuda tambien fallo (va a la copia a la losa o a "subida"):
// el motivo de esa segunda busqueda (BufferCache::WeaveBufferMiss), si la region esta GPU-modificada y su tamano.
void NoteSecondMiss(uint32_t miss, bool gpu, uint64_t size) noexcept;
// wolv-weave-b: un SET_CONTEXT/SH/UCONFIG_REG_INDIRECT (0x9F/0x63/0x64) en el procesador del worker, como el lector:
// la lista leida limpia y apuntada en el ReadLog de la parcela (el empalme la comprueba). False: no se pudo (recorta).
[[nodiscard]] bool WorkerRegisterIndirect(CommandProcessor& cp, const uint32_t* p, uint32_t dwords);
// wolv-weave-b (18/12): un EVENT_WRITE de vaciado parcial (Walk::Kind::Flush) en el worker: la misma barrera que
// CommandProcessor::EmitPartialFlushBarrier graba en el hilo GPU con las capas que el weave apaga (EndRendering + barrera
// completa), grabada en su sitio de la parcela. Null si se grabo; si no, el motivo (recorte).
[[nodiscard]] const char* WorkerFlush(CommandProcessor& cp, const uint32_t* p);

// --- GuestGpu::Enqueue (con el candado de la cola) ---
// Un envio grafico de la cola 0: su numero (1, 2, ...) y, si el weave corre, se le da al lector. `reset`: hubo un
// punto de suspension (reinicio del procesador) desde el envio anterior.
[[nodiscard]] uint64_t Feed(std::span<const uint32_t> commands, std::shared_ptr<const std::vector<uint32_t>> owned,
                            bool constant, bool reset);

// --- Hilo GPU ---
// Primer trozo del envio `sequence` de la cola 0, tras BufferInit: arranca el weave la primera vez, da su estado al
// lector si lo espera, y el log cada 5 s.
void AtSubmission(RenderContext& renderer, CommandProcessor& cp, uint64_t sequence, const uint32_t* commands);
// Cada paquete del procesador de la cola 0 (ProcessPm4), antes de su manejador: abre y empalma la parcela que empieza
// aqui. `base`: el bufer que se recorre, `depth`: la pila de buferes (1: el del envio).
void AtPacket(CommandProcessor& cp, const uint32_t* base, size_t depth, const uint32_t* packet);
// wolv-weave-d: tras el manejador del paquete (cola 0, hilo GPU): cierra la muestra de tiempo de un draw/dispatch que
// AtPacket abrio (la linea [weave] balance: cuanto le cuesta al hilo GPU un draw hecho entero frente a uno empalmado).
void AfterPacket() noexcept;
// wolv-weave-d: las esperas del hilo GPU (0 sin trabajo, 1 todas las colas bloqueadas, 2 descarga del SRT), para
// "hilo GPU ocupado" en [weave] balance.
void NoteGpuWait(uint32_t kind, uint64_t ns) noexcept;
// Los draws (DrawIndex, DrawIndexAuto): true si el paquete es de una parcela empalmada (su llamador solo paga la cuenta
// de oclusion y CompleteDraw).
[[nodiscard]] bool SplicedDraw() noexcept;
// (18/12) CommandProcessor::TriggerEvent, vaciado parcial: true si el paquete es de una parcela empalmada (su barrera ya
// va en lo grabado por el worker, en su sitio; el hilo GPU no la graba otra vez).
[[nodiscard]] bool SplicedFlush() noexcept;
// wolv-weave-c (paso 5): CommandProcessor::DispatchDirect en el hilo GPU: true si el paquete es de una parcela
// empalmada; entonces ya ha pagado lo del hilo GPU de ese dispatch (y su llamador solo aplica la ola y SrtEarlyComplete).
[[nodiscard]] bool SplicedDispatch();
// Hilo GPU al parar: el lector y los workers parados, sus traductores liberados.
void Shutdown();

} // namespace WeaveTurn
} // namespace Libs::Graphics

#endif // EMULATOR_SRC_GRAPHICS_GUEST_GPU_WEAVETURN_H_
