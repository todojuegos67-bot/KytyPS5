#pragma once
// (prep-mt, KYTY_PREP_MT) Las escrituras del emulador a la memoria del juego (las del procesador de comandos, copias,
// lecturas de vuelta de la GPU, escrituras de la GPU anotadas), por pagina de 4 KiB: el hilo de render comprueba con esto
// que nada escribio las paginas que un trabajador leyo para preparar un draw desde que las leyo (src/local/prep-mt.h).
// Apagado: una carga relajada de g_on por escritura anotada.
#include <atomic>
#include <cstdint>

namespace PrepMtNotas {

inline std::atomic<uint32_t> g_on {0};
// Secuencia de escrituras anotadas (sube en cada una) y, por pagina (tabla hash), la de la ultima que la toco.
inline std::atomic<uint64_t> g_seq {0};
// Una escritura de mas de BigPages paginas: invalida todo lo preparado antes de ella.
inline std::atomic<uint64_t> g_big_seq {0};
inline constexpr uint32_t    PageBits = 13; // 8192 entradas (64 KiB)
inline constexpr uint64_t    BigPages = 64;
inline std::atomic<uint64_t> g_page_seq[1u << PageBits] {};

[[nodiscard]] inline uint32_t PageSlot(uint64_t page) noexcept {
	return static_cast<uint32_t>((page * 0x9e3779b97f4a7c15ull) >> (64u - PageBits));
}

inline void NoteWrite(uint64_t address, uint64_t size) noexcept {
	if (g_on.load(std::memory_order_relaxed) == 0 || size == 0) return;
	const uint64_t seq   = g_seq.fetch_add(1, std::memory_order_acq_rel) + 1;
	const uint64_t first = address >> 12u, last = (address + size - 1) >> 12u;
	if (last - first >= BigPages) {
		g_big_seq.store(seq, std::memory_order_release);
		return;
	}
	for (uint64_t page = first; page <= last; ++page) g_page_seq[PageSlot(page)].store(seq, std::memory_order_release);
}

} // namespace PrepMtNotas
