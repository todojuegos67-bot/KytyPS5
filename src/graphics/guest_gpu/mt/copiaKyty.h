#ifndef EMULATOR_SRC_GRAPHICS_GUEST_GPU_MT_COPIAKYTY_H_
#define EMULATOR_SRC_GRAPHICS_GUEST_GPU_MT_COPIAKYTY_H_
// (int-cachet, docs §41, arreglo 1 enganchado) La copia propia de T (mt/copiaT.h) con las piezas de Kyty. Solo KYTY_MT=1
// (lo llaman el sondeo T, GrabaUltimaDeFoto y la prevalidacion de EjecutaSegmento).
//  - Sondeo (T): un bufer que no acierta (pagina sin bufer, no lo cubre, paginas sucias) de <= MaxCopia bytes, legible sin
//    falta (Memory::ReadFaults) y no de escritura: acierto-COPIA (sin id ni VkBuffer de la cache).
//  - GrabaUltimaDeFoto (T): copia los bytes del juego al anillo del Hilo (Hilo::Sube, con su valla: no se reutiliza hasta
//    acabar el envio) con la prueba: epoca de observacion de la serie al lanzar la pasada (g_obs_pasada) y las epocas
//    por pagina de 16 KiB (MhRegionEpoch: por pagina con KYTY_MT=1, local/mh-gen-pagina.h) leidas antes y despues de copiar.
//    El VB/IB o el V# pequeno (BindingsT::Pendiente) apuntan a la copia. Esos rangos no van a DatosDraw::rangos.
//  - Prevalidacion del segmento (serie, en orden): Valida = la observacion del hilo de render sigue siendo la de la pasada,
//    las epocas de las paginas no cambiaron y ninguna pagina del rango esta escrita por la GPU (IsRegionGpuModified, bajo
//    su cerrojo). Si no, el segmento vuelve a la serie (motivo Bufer). La serie sigue haciendo en su sitio MaterializaDraw
//    (sube al bufer del juego como siempre): los bytes que lee la draw de T son los mismos (memoria sin cambios).
#include "graphics/guest_gpu/mt/copiaT.h"
#include "graphics/host_gpu/pageManager.h"
#include "graphics/host_gpu/renderer/cache/bufferCache.h"
#include "kernel/memory.h"

#include <atomic>
#include <cstdint>
#include <span>

namespace Libs::Graphics::Mt::CopiaKyty {

inline constexpr uint64_t MaxCopia = 32 * 1024; // (<= 4 paginas de 16 KiB con desalineado: CopiaT::MaxRegiones)
inline constexpr uint64_t Pagina   = uint64_t {1} << 14u;

// Hilo de render, al lanzar la pasada: su epoca de observacion (thread_local del hilo de render).
inline std::atomic<uint64_t> g_obs_pasada {0};
inline void FijaObservacion() noexcept { g_obs_pasada.store(PageManager::ObservationEpoch(), std::memory_order_seq_cst); }

struct Contadores {
	std::atomic<uint64_t> aciertos_copia {0}, copiadas {0}, bytes {0}, copia_fallida {0}, validas {0}, invalidas {0}, gpu {0};
};
inline Contadores& C() {
	static Contadores c;
	return c;
}

using Copia = CopiaT::CopiaHecha;

struct FuenteT {
	BufferCache* b   = nullptr;
	uint64_t     obs = 0;
	[[nodiscard]] uint64_t Observacion() const { return obs; }
	[[nodiscard]] uint64_t TamRegion() const { return Pagina; }
	[[nodiscard]] bool     Region(uint64_t r, uint64_t& e) const { return b->MhEpocaPaginaMt(r * Pagina, e); }
};
struct FuenteSerie {
	BufferCache* b = nullptr;
	[[nodiscard]] uint64_t Observacion() const { return PageManager::ObservationEpoch(); }
	[[nodiscard]] uint64_t TamRegion() const { return Pagina; }
	[[nodiscard]] bool     Region(uint64_t r, uint64_t& e) const { return b->MhEpocaPaginaMt(r * Pagina, e); }
};

// T (sondeo): ¿puede ir por copia? `k`: el motivo del fallo (Mt::CortesDetalle::Buf).
[[nodiscard]] inline bool Elegible(uint64_t dir, uint64_t tam, uint32_t k) {
	if (tam == 0 || tam > MaxCopia || (k != 4 && k != 5 && k != 6)) return false;
	return !Libs::LibKernel::Memory::ReadFaults(dir, tam);
}

// T: copia con prueba (CopiaT::HazConPrueba). `sube(src, tam)`: Hilo::Sube.
template <class Sube>
[[nodiscard]] bool Haz(BufferCache& b, uint64_t dir, uint64_t tam, Sube&& sube, Copia& out) {
	const FuenteT f {&b, g_obs_pasada.load(std::memory_order_seq_cst)};
	const bool    ok = CopiaT::HazConPrueba(f, dir, tam, MaxCopia, [&](uint64_t d, uint64_t n) {
		return !Libs::LibKernel::Memory::ReadFaults(d, n) && sube(reinterpret_cast<const void*>(d), n);
	}, out);
	if (ok) C().copiadas.fetch_add(1, std::memory_order_relaxed), C().bytes.fetch_add(tam, std::memory_order_relaxed);
	else C().copia_fallida.fetch_add(1, std::memory_order_relaxed);
	return ok;
}

// Serie (hilo de render, en orden, antes de ejecutar el segmento): CopiaT::ValidaCopias.
[[nodiscard]] inline bool Valida(BufferCache& b, std::span<const Copia> copias) {
	uint64_t   inv = 0, gpu = 0;
	const bool ok  = CopiaT::ValidaCopias(FuenteSerie {&b}, copias, [&](uint64_t d, uint64_t n) { return b.CopiaGpuModificada(d, n); }, &inv, &gpu);
	C().invalidas.fetch_add(inv, std::memory_order_relaxed), C().gpu.fetch_add(gpu, std::memory_order_relaxed);
	if (ok) C().validas.fetch_add(copias.size(), std::memory_order_relaxed);
	return ok;
}

} // namespace Libs::Graphics::Mt::CopiaKyty

#endif
