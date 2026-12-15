#ifndef EMULATOR_SRC_GRAPHICS_HOST_GPU_RENDERER_CACHE_BUFSINGLE_H_
#define EMULATOR_SRC_GRAPHICS_HOST_GPU_RENDERER_CACHE_BUFSINGLE_H_

// KYTY_BUF_SINGLE=1 ([buf-single], apagado por defecto): fase 2 del censo [buf-censo] (bufCensus.h).
// Cada bufer espejo existe una sola vez:
//  1. Ventanas solo GPU (ventanas de 2 MB de buferes espejo de 16 MB o mas, sin escritura ni lectura de la CPU
//     ni del emulador, sin descargas y sin bytes de GPU pendientes durante KYTY_BUF_SINGLE_QUIET fotogramas,
//     300 por defecto): se copian de la VRAM a un bufer de descarga y, con las paginas ya sin acceso, se comparan
//     byte a byte con la RAM del juego; si coinciden se suelta su RAM (mismo mecanismo que texOffload:
//     TexOffloadDiscard). Desde ahi el bufer vive solo en la VRAM, sin vigilancia de escritura de la CPU.
//     Cualquier acceso (fallo de pagina en cualquier hilo, lectura o escritura del emulador sobre el respaldo,
//     subida desde la RAM, borrado del bufer, desmapeo, mprotect, InvalidateMemory) descarga SOLO la ventana
//     tocada de la GPU, la escribe en el respaldo y le quita la vigilancia de acceso antes de seguir.
//  2. Zonas escritas por la CPU (KYTY_BUF_SINGLE_HOST_RANGES, por defecto el anillo 0x12c0000000+70 MB):
//     solo RAM del host importada con VK_EXT_external_memory_host (zonas [host-zone]), sin copia en VRAM ni
//     vigilancia, si el puntero y el tamano cumplen minImportedHostPointerAlignment. Si no, se queda como hoy.
//     Apagada por defecto: KYTY_BUF_SINGLE_HOST=1 la enciende (importar ese anillo ya colgo una vez, ver bufferCache.cpp;
//     es lo unico de buf-single que actua al arrancar, antes de 300 fotogramas).
// Todo lo que cambia el estado corre en el hilo de la GPU (o con el renderizador tomado), en orden.

#include <atomic>
#include <cstdint>
#include <memory>
#include <mutex>
#include <vector>

namespace Libs::Graphics::BufSingle {

[[nodiscard]] bool Enabled() noexcept;
[[nodiscard]] bool HostEnabled() noexcept; // parte 2 (zonas solo RAM del host)

// Por que vuelve una ventana a la RAM.
enum class Kind : uint8_t {
	CpuFault, // fallo de pagina de la CPU (juego o emulador)
	EmuRead,  // lectura del respaldo por el emulador
	EmuWrite, // escritura del respaldo por el emulador, InvalidateMemory, mprotect
	Upload,   // subida desde la RAM (bufer nuevo sobre el rango)
	Delete,   // el bufer se borra (recolector, union, desmapeo)
	Other,
	Count
};

// Motivos de exclusion (ventanas vistas en 5 s).
enum class Skip : uint8_t {
	Active,    // la CPU o el emulador la tocaron hace poco
	Readback,  // descargas de la GPU hacia la RAM hace poco (lectura de la CPU de lo que escribe la GPU)
	CpuDirty,  // bytes de la CPU sin subir
	GpuDirty,  // bytes escritos por la GPU sin descargar, o descarga en curso
	Shared,    // compartido / zona host / anillo nativo: la GPU lee la RAM directamente
	Texture,   // textura soltada por [tex-offload] en el rango
	Alias,     // otra direccion de la misma memoria directa, o sin un solo respaldo
	Amm,       // mapa AMM encolado
	Apr,       // lectura APR en curso
	Inexact,   // la VRAM no reproduce la RAM
	Changed,   // cambio durante la comprobacion
	Os,        // el sistema no solto las paginas
	Count
};

inline constexpr uint64_t kWinShift = 21u; // ventanas de 2 MB
inline constexpr uint64_t kWinBytes = 1ull << kWinShift;
inline constexpr uint64_t kBase     = 0x1000000000ull;
inline constexpr uint64_t kSpan     = 64ull << 30u;
inline constexpr uint64_t kWins     = kSpan >> kWinShift;

// Reloj de fotogramas (lo avanza el hilo de la GPU) y ultima actividad de CPU/emulador y de descarga por ventana.
inline std::atomic<uint32_t> g_frame {1};
struct Activity {
	std::atomic<uint32_t> cpu {0};
	std::atomic<uint32_t> readback {0};
};
Activity* ActivityTable() noexcept; // nullptr si esta apagado

inline void NoteRange(uint64_t vaddr, uint64_t size, bool readback) noexcept {
	auto* t = ActivityTable();
	if (t == nullptr || size == 0 || vaddr >= kBase + kSpan || vaddr + size <= kBase) {
		return;
	}
	const uint64_t lo  = (vaddr < kBase ? kBase : vaddr) - kBase;
	const uint64_t hi  = (vaddr + size > kBase + kSpan ? kBase + kSpan : vaddr + size) - kBase;
	const uint32_t now = g_frame.load(std::memory_order_relaxed);
	for (uint64_t w = lo >> kWinShift; w <= (hi - 1) >> kWinShift; w++) {
		auto& a = readback ? t[w].readback : t[w].cpu;
		if (a.load(std::memory_order_relaxed) != now) {
			a.store(now, std::memory_order_relaxed);
		}
	}
}
inline void NoteCpu(uint64_t vaddr, uint64_t size) noexcept { NoteRange(vaddr, size, false); }
inline void NoteReadback(uint64_t vaddr, uint64_t size) noexcept { NoteRange(vaddr, size, true); }

// Llamadas de proteccion del host (VirtualProtect / mprotect), para VirtualProtect/s.
inline std::atomic<uint64_t> g_protects {0};

// Estado de una entrada (como texOffload): Arming (vigilada, el trabajador aun no solto), Dropped, Restoring (la GPU
// la descarga), Cancelled (no se solto: la RAM vale). Cambia bajo `mutex`; el trabajador lo toma para hash + soltar.
enum class State : uint8_t { Arming, Dropped, Restoring, Cancelled };
struct EntryState {
	std::mutex         mutex;
	std::atomic<State> state {State::Arming};
};

struct Entry {
	uint64_t begin = 0; // paginas soltadas [begin, end)
	uint64_t end   = 0;
	std::shared_ptr<EntryState> state;
};

// Trabajador (un hilo aparte, nunca el de la GPU): comparaciones y soltar. FIFO. Las lecturas del respaldo, el
// mutex de la memoria fisica (alias) y los de AMM/APR van aqui, no en el hilo de la GPU.
struct CheckJob {
	uint64_t       token   = 0;
	uint64_t       begin   = 0, end = 0;
	const uint8_t* staging = nullptr; // bytes descargados (hueco fijo, valido hasta que se toma el resultado)
};
struct CheckResult {
	uint64_t token   = 0;
	bool     ok      = false;
	Skip     skip    = Skip::Inexact;
	uint64_t hash_lo = 0, hash_hi = 0; // XXH3-128 de la ventana
};
void               PostCheck(const CheckJob& job);
[[nodiscard]] bool TakeCheckResult(CheckResult* out);
// Vigilada ya (proteccion encolada): espera al ayudante, compara el hash de la RAM y suelta, bajo el mutex de la entrada.
void               PostDrop(const Entry& entry, uint64_t hash_lo, uint64_t hash_hi);
// Entradas que el trabajador no solto (Cancelled): el hilo de la GPU les quita la vigilancia.
[[nodiscard]] bool TakeCancelled(uint64_t* begin);

// Cambia con cada alta o baja del registro: las lecturas limpias de los delegados se validan con ella (como
// TexOffload::Generation). Los punteros guardados viven en un TexOffload::CleanReadScope, que el trabajador de
// [buf-single] tambien espera antes de soltar.
[[nodiscard]] uint64_t Generation() noexcept;

// Registro (cualquier hilo).
[[nodiscard]] bool Overlaps(uint64_t vaddr, uint64_t size) noexcept;
void               Add(const Entry& entry);
void               Remove(uint64_t begin);
[[nodiscard]] std::vector<Entry> Find(uint64_t vaddr, uint64_t size);

// Contadores.
void NoteRestore(Kind kind, uint64_t bytes, uint64_t us) noexcept;
void NoteSkip(Skip skip) noexcept;
void NoteDropped(uint64_t bytes) noexcept;
void NoteReleased(uint64_t bytes) noexcept;
void NoteHelperMiss(uint64_t vaddr, uint64_t size) noexcept;
void NoteLost(uint64_t vaddr, uint64_t size) noexcept;
void NoteError(const char* what, uint64_t vaddr, uint64_t size) noexcept;
void NoteVerify(uint64_t bytes) noexcept;
void NoteHostZone(uint64_t bytes, bool imported) noexcept;
void NoteGpuThreadFrame(uint64_t us) noexcept; // trabajo de [buf-single] en el hilo de la GPU en un fotograma
// [buf-single] cada 5 s (hilo de la GPU).
void Report();

} // namespace Libs::Graphics::BufSingle

#endif // EMULATOR_SRC_GRAPHICS_HOST_GPU_RENDERER_CACHE_BUFSINGLE_H_
