#pragma once
// (veto-origen) KYTY_VETO_ORIGEN (encendido por defecto; =0 apagado). Diagnostico barato, solo lineas.
// Pregunta: las escrituras "VETADA antes" (0xab4939 FUN_00ab46f0 obj+0x174..0x193 y las demas) caen en paginas que un uso
// de la GPU veto antes (MemoryTracker::ClearNoWatch con block). Que uso fue: rango (base, tamano), por que (lectura sin
// regla / escritura de la GPU / BDA), y que tipo de rango registrado lo cubre (cbuf-datos, tex-..., etc.).
// Coste: al vetar, como mucho 512 paginas por llamada escritas en una tabla de 8192 huecos (solo cuando veta algo);
// al rechazar, un contador; 1 de cada 256 rechazos busca el origen y, una sola vez por escritor (rip), imprime
// "[veto-origen] ..." (max 64 lineas en toda la partida).
#include <atomic>
#include <cstdint>
#include <cstdlib>

namespace VetoOrigen {

inline bool On() noexcept {
	static const bool on = [] {
		const char* v = std::getenv("KYTY_VETO_ORIGEN");
		return v == nullptr || v[0] != '0';
	}();
	return on;
}

struct Slot {
	std::atomic<uint64_t> page {0}; // page + 1
	std::atomic<uint64_t> base {0}, size {0};
	std::atomic<uint32_t> why {0xffu};
};
constexpr uint64_t Slots = 8192;
inline Slot g_slots[Slots];
inline thread_local uint64_t t_last_vaddr = 0, t_last_size = 0;

inline uint64_t Idx(uint64_t page) noexcept {
	return ((page >> 12u) * 0x9E3779B97F4A7C15ull >> 51u) & (Slots - 1);
}

// MemoryTracker::ClearNoWatch(block): [vaddr, vaddr + size) vetada (pages > 0).
inline void NotaVeto(uint64_t vaddr, uint64_t size) noexcept {
	t_last_vaddr = vaddr;
	t_last_size  = size;
	const uint64_t first = vaddr & ~uint64_t {0xfff};
	const uint64_t last  = (vaddr + (size == 0 ? 1 : size) - 1) & ~uint64_t {0xfff};
	uint64_t       n     = 0;
	for (uint64_t p = first; p <= last && n < 512; p += 0x1000, ++n) {
		Slot& s = g_slots[Idx(p)];
		s.page.store(p + 1, std::memory_order_relaxed);
		s.base.store(vaddr, std::memory_order_relaxed);
		s.size.store(size, std::memory_order_relaxed);
		s.why.store(0xffu, std::memory_order_relaxed);
	}
}

// DemonsSoulsWriteAudit::NoteReverted (mismo hilo, justo despues): el porque.
inline void NotaPorque(uint64_t vaddr, int why) noexcept {
	if (vaddr != t_last_vaddr) return;
	const uint64_t first = vaddr & ~uint64_t {0xfff};
	const uint64_t last  = (vaddr + (t_last_size == 0 ? 1 : t_last_size) - 1) & ~uint64_t {0xfff};
	uint64_t       n     = 0;
	for (uint64_t p = first; p <= last && n < 512; p += 0x1000, ++n) {
		Slot& s = g_slots[Idx(p)];
		if (s.page.load(std::memory_order_relaxed) == p + 1 && s.base.load(std::memory_order_relaxed) == vaddr)
			s.why.store(static_cast<uint32_t>(why), std::memory_order_relaxed);
	}
}

inline bool Busca(uint64_t page, uint64_t* base, uint64_t* size, uint32_t* why) noexcept {
	const Slot& s = g_slots[Idx(page)];
	if (s.page.load(std::memory_order_relaxed) != page + 1) return false;
	*base = s.base.load(std::memory_order_relaxed);
	*size = s.size.load(std::memory_order_relaxed);
	*why  = s.why.load(std::memory_order_relaxed);
	return true;
}

inline std::atomic<uint64_t> g_rechazos {0};
inline std::atomic<uint64_t> g_rips[64];
inline std::atomic<uint32_t> g_lineas {0};
// true: este rechazo toca imprimirlo (1/256 y escritor nuevo).
inline bool TocaImprimir(uint64_t rip) noexcept {
	if ((g_rechazos.fetch_add(1, std::memory_order_relaxed) & 255u) != 0) return false;
	for (auto& r: g_rips) {
		uint64_t v = r.load(std::memory_order_relaxed);
		if (v == rip + 1) return false;
		if (v == 0 && r.compare_exchange_strong(v, rip + 1, std::memory_order_relaxed)) return true;
		if (v == rip + 1) return false;
	}
	return false;
}

} // namespace VetoOrigen
