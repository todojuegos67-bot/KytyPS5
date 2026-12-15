#ifndef EMULATOR_SRC_GRAPHICS_HOST_GPU_RENDERER_CACHE_TEXOFFLOAD_H_
#define EMULATOR_SRC_GRAPHICS_HOST_GPU_RENDERER_CACHE_TEXOFFLOAD_H_

// KYTY_TEX_OFFLOAD=1 ([tex-offload], apagado por defecto): las texturas viven solo en la VRAM.
// Portado del ram15 de Demon's Souls (KYTY_NATIVE_TEXTURE_OFFLOAD / KYTY_TEXNATIVO: NativeOffloadDrop /
// NativeOffloadWrite / NativeOffloadOpen y TextureOffload::OnFault), rehecho sobre las estructuras de este
// arbol (PageManager, TextureCache, BufferCache, GuestBackingStore):
//  1. Comprobacion: una imagen quieta (sin escrituras de CPU ni de GPU en 60 fotogramas) se descarga de la GPU a
//     un bufer puesto a cero y se compara byte a byte con la RAM del juego. Solo si coincide entera, la
//     re-descarga posterior devolvera exactamente los mismos bytes (formatos con conversion, relleno no nulo,
//     iconos cambiados por el port, etc. no coinciden y se quedan en RAM: "no-exacta").
//  2. Soltar: las paginas enteras de su rango quedan sin acceso (PageManager, vigilancia de acceso, un
//     VirtualProtect por tramo, agrupado por el ayudante de proteccion), se compara otra vez y se sueltan
//     (DiscardVirtualMemory / MEM_RESET + fuera del working set en Windows; MADV_REMOVE en Linux).
//  3. Volver: cualquier acceso de la CPU (fallo de pagina en cualquier hilo), cualquier lectura o escritura del
//     emulador sobre el respaldo (TryReadBacking/FindBacking/WriteBacking...), y cualquier cambio de la imagen
//     (escritura de GPU, render target, copia, limpieza, borrado, desmapeo, AMM) descarga la imagen de la GPU,
//     escribe los bytes en el respaldo y quita la vigilancia ANTES de seguir: el acceso ve los bytes correctos.
// Todo lo que cambia el estado corre en el hilo de la GPU (o con el renderizador tomado), en orden.

#include "common/common.h"

#include <atomic>
#include <cstdint>
#include <memory>
#include <mutex>
#include <vector>

namespace Libs {
// libAmpr.cpp: un mapa AMM encolado o una lectura APR en curso toca [vaddr, vaddr + size).
// why: 1 = AMM, 2 = APR.
bool TexOffloadAmprBusy(uint64_t vaddr, uint64_t size, int* why);
} // namespace Libs

namespace Libs::Graphics::TexOffload {

[[nodiscard]] bool Enabled() noexcept;

// Por que vuelve una textura a la RAM.
enum class Kind : uint8_t {
	CpuFault,   // fallo de pagina de la CPU (juego o emulador)
	EmuRead,    // lectura del respaldo por el emulador
	EmuWrite,   // escritura del respaldo por el emulador (descargas de la GPU, etc.)
	GpuWrite,   // la GPU va a escribir la imagen o su memoria (RT, storage, copia, limpieza, bufer)
	Delete,     // la imagen se borra (recolector, expansion, desmapeo, AMM)
	Other,
	Count
};

// Motivos de exclusion (cada imagen cuenta una vez por cambio de contenido).
enum class Skip : uint8_t {
	Sparse,      // imagen dispersa: niveles con y sin memoria, sin un respaldo contiguo fiable
	DepthStencil,// profundidad/estencil: planos convertidos (D16/D32 + estencil aparte), HTILE
	NoDownload,  // sin camino de descarga (MSAA, comprimida con metadatos DCC/CMask)
	Overlap,     // otra imagen comparte sus paginas: una descarga no puede representar a las dos
	Alias,       // memoria directa mapeada en otra direccion, o sin un solo respaldo
	Shared,      // bufer compartido / zona host / anillo nativo: la GPU lee la RAM del juego directamente
	GpuDirty,    // el BufferCache tiene bytes escritos por la GPU o descargas en curso en el rango
	Amm,         // mapa AMM encolado sobre el rango (se reintenta al acabar el lote)
	Apr,         // lectura APR en curso sobre el rango (se reintenta)
	Inexact,     // la descarga de la GPU no reproduce los bytes de la RAM
	Changed,     // cambio la imagen o la RAM durante la comprobacion
	Os,          // el sistema no solto las paginas
	NoPage,      // ninguna pagina entera dentro del rango
	Helper,      // un hilo ayudante (que el hilo de la GPU espera) lee o escribe esa memoria: no podria pedir la vuelta
	TooBig,      // mayor que el anillo de comprobacion (64 MB): pediria una reserva de memoria en el hilo de la GPU
	Count
};

inline thread_local bool t_restoring = false; // escribe la propia vuelta: sin ganchos
// Hilos que el hilo de la GPU espera (prioritarias, envio, grabacion, lectores paralelos): no pueden pedir una
// vuelta (se bloquearia). Sus rangos se devuelven antes desde el hilo de la GPU; si aun asi tocan uno, se cuenta.
inline thread_local bool t_helper = false;
// Hilos que el hilo de la GPU espera con el renderizador tomado (StagePrep, KYTY_STAGE_PREP_PARALLEL): nunca piden
// una vuelta. Toda lectura o escritura suya del respaldo que toque una textura soltada FALLA (TryReadBacking y
// compania devuelven false / nullptr) y su recorrido se repite en el hilo de la GPU, que si restaura.
inline thread_local bool t_no_restore = false;
struct HelperScope {
	bool previous;
	HelperScope() noexcept: previous(t_helper) { t_helper = true; }
	~HelperScope() { t_helper = previous; }
	HelperScope(const HelperScope&)            = delete;
	HelperScope& operator=(const HelperScope&) = delete;
};

// Estado de una entrada: Arming (vigilada, el trabajador aun no solto), Dropped, Restoring (la GPU la descarga),
// Cancelled (no se solto: la RAM vale). Cambia bajo `mutex`; el trabajador lo toma solo para su hash + soltar.
enum class State : uint8_t { Arming, Dropped, Restoring, Cancelled };
struct EntryState {
	std::mutex         mutex;
	std::atomic<State> state {State::Arming};
};

struct Entry {
	uint64_t begin = 0; // paginas soltadas [begin, end)
	uint64_t end   = 0;
	uint32_t image = 0; // ImageId.index
	std::shared_ptr<EntryState> state;
};

// Trabajador (un hilo aparte, nunca el de la GPU): comparaciones y soltar. FIFO.
struct CheckJob {
	uint64_t       token = 0; // lo elige el que encola (FIFO: vuelve en el mismo orden)
	uint64_t       addr = 0, size = 0, begin = 0, end = 0;
	const uint8_t* staging = nullptr; // bytes descargados (anillo, valido hasta que se toma el resultado)
};
struct CheckResult {
	uint64_t token = 0;
	bool     ok    = false;
	Skip     skip  = Skip::Inexact;
	uint64_t hash_lo = 0, hash_hi = 0; // XXH3-128 de las paginas enteras
	uint64_t us = 0;
};
void PostCheck(const CheckJob& job);
[[nodiscard]] bool TakeCheckResult(CheckResult* out);
// Vigiladas ya (proteccion encolada): espera al ayudante, compara el hash y suelta, todo bajo el mutex de la entrada.
void PostDrop(const Entry& entry, uint64_t hash_lo, uint64_t hash_hi);
// Entradas que el trabajador no solto (Cancelled): el hilo de la GPU les quita la vigilancia.
[[nodiscard]] bool TakeCancelled(uint64_t* begin);
// Tiempos del hilo de la GPU (comprobar = grabar descargas y leer resultados; armar = vigilar) por fotograma.
void NoteGpuThreadFrame(uint64_t check_us, uint64_t arm_us) noexcept;

// Hilos ayudantes (t_helper) y delegados de lectura: no pueden pedir una vuelta (el hilo de la GPU los espera).
// Lo que tocan se apunta (granulos de 64 KB, en un mapa de bits con hash: un falso positivo solo excluye de mas)
// y ninguna textura que lo solape se suelta. Lo que ya estaba soltado lo devuelve antes el hilo de la GPU
// (UploadCopies, ObtainBuffer, ObtainBufferForImage); si aun asi llegan a una, se cuenta (ayudante=).
void               NoteHelperRange(uint64_t vaddr, uint64_t size) noexcept;
[[nodiscard]] bool HelperTouched(uint64_t vaddr, uint64_t size) noexcept;

// Lecturas "limpias" de hilos delegados (DrawPrepScanner, StagePrep, recorridos SRT): no piden vueltas; un rango
// soltado les falla (y repiten por el camino exacto del hilo de la GPU). Un puntero al respaldo que un recorrido
// guarda (GuestPageReadCache) vive dentro de un CleanReadScope: el trabajador no suelta nada hasta que los
// recorridos empezados antes de la entrada han terminado (dos contadores por paridad, como un RCU).
[[nodiscard]] uint64_t Generation() noexcept; // cambia con cada alta o baja del registro
class CleanReadScope {
public:
	CleanReadScope() noexcept;
	~CleanReadScope();
	CleanReadScope(const CleanReadScope&)            = delete;
	CleanReadScope& operator=(const CleanReadScope&) = delete;

private:
	uint32_t m_parity = 0;
	bool     m_on     = false;
};
void WaitCleanReaders(); // (trabajador) espera a los recorridos empezados antes de la llamada

// Registro (cualquier hilo).
[[nodiscard]] bool Overlaps(uint64_t vaddr, uint64_t size) noexcept;
void               Add(const Entry& entry);
void               Remove(uint64_t begin);
[[nodiscard]] std::vector<Entry> Find(uint64_t vaddr, uint64_t size);

// Contadores.
void NoteRestore(Kind kind, uint64_t bytes, uint64_t us) noexcept;
void NoteSkip(Skip skip) noexcept;
void NoteDropped(uint64_t bytes) noexcept;
void NoteReleased(uint64_t bytes) noexcept; // vuelta o anulada: ya no esta soltada
void NoteHelperMiss(uint64_t vaddr, uint64_t size) noexcept;
void NoteLost(uint64_t vaddr, uint64_t size) noexcept;
void NoteVerify(uint64_t bytes) noexcept;
// [tex-offload] cada 5 s (hilo de la GPU).
void Report();

} // namespace Libs::Graphics::TexOffload

#endif // EMULATOR_SRC_GRAPHICS_HOST_GPU_RENDERER_CACHE_TEXOFFLOAD_H_
