#ifndef KYTY_LOCAL_WRITE_GUARD_H_
#define KYTY_LOCAL_WRITE_GUARD_H_

// (Copiado/adaptado de DevList1454/KytyPS5-DSW, src/local/write-guard.h, GPL-2.)
//
// Traslado del weave, parte 4: solo el lado de lectura del guard de escrituras de DSW (KYTY_WRITE_GUARD), lo que el
// weave usa (weave-reader.inc, weave-draw.inc): GuardedBacking y g_count. Nuestro emulador no tiene el guard (ningun
// WriteGuestMemory arma paginas: no hay Arm/OnFault/lift), asi que kyty_local_write_guard_mode vale 0 siempre, g_count
// es 0 y GuardedBacking devuelve null: los lectores del weave leen como sin guard (log.on, la copia normal). Si algun
// dia se traslada el guard entero, Arm/Lift/Drop van aqui y mantienen g_count/g_pages como en DSW.
//
// DSW: "The GPU thread's own reads of the bytes it wrote (GuardedBacking) take the guest backing view, the same bytes
// through the second mapping, without waiting."

#include <atomic>
#include <cstdint>
#include <shared_mutex>
#include <unordered_map>

// KYTY_WRITE_GUARD (DSW: 1 on, 0 off, 2 auto). Aqui siempre 0: no existe el guard.
extern "C" {
inline volatile std::atomic_uint32_t kyty_local_write_guard_mode {0};
}

namespace Libs::LibKernel::Memory {
const uint8_t* TryGetBackingPointer(uint64_t vaddr, uint64_t size); // (kernel/memory.h)
} // namespace Libs::LibKernel::Memory

namespace WriteGuard {

inline constexpr uint64_t Page = 4096;

inline std::shared_mutex                      g_lock;
inline std::unordered_map<uint64_t, uint64_t> g_pages;   // under g_lock (DSW: page -> Entry; vacio aqui)
inline std::atomic<uint32_t>                  g_count {0}; // g_pages.size(), for the readers' fast path

// (Under g_lock.) Whether a page of [vaddr, vaddr + size) is guarded.
[[nodiscard]] inline bool AnyIn(uint64_t vaddr, uint64_t size) {
	if (g_pages.empty() || size == 0) return false;
	const uint64_t first = vaddr & ~(Page - 1), end = vaddr + size;
	for (uint64_t page = first; page < end; page += Page)
		if (g_pages.count(page) != 0) return true;
	return false;
}

// The guest backing view of [vaddr, vaddr + size) when a page of it is guarded, else null (the GPU thread's own reads:
// the bytes it wrote are there).
[[nodiscard]] inline const void* GuardedBacking(uint64_t vaddr, uint64_t size) {
	if (g_count.load(std::memory_order_acquire) == 0) return nullptr;
	{
		std::shared_lock lock(g_lock);
		if (!AnyIn(vaddr, size)) return nullptr;
	}
	return Libs::LibKernel::Memory::TryGetBackingPointer(vaddr, size);
}

} // namespace WriteGuard

#endif // KYTY_LOCAL_WRITE_GUARD_H_
