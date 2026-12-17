// Traído de todojuegos67-bot/kytyps5 (GPL-2): memoria nativa (KYTY_NATIVE_MEMORY / raiz), adaptada al weave del fork.
#ifndef EMULATOR_SRC_LOCAL_NATIVE_MEMORY_H_
#define EMULATOR_SRC_LOCAL_NATIVE_MEMORY_H_
// Memoria nativa del port sobre el almacén de respaldo (GuestBackingStore) del fork.
//
// Nuestra memoria nativa (raiz) quitaba la vista de respaldo; el weave del fork la necesita (TryGetBackingPointer,
// TryWriteCpuBacking, TryReadBacking*, BackingPieces: punteros estables a la vista de escritura del emulador, válidos
// incluso tras liberar mientras el reloj de liberados / EBR no los da por libres). Aquí se conserva esa vista única
// (una sola copia física: la sección; vista del juego y vista del emulador son el mismo dato) y se trae lo que bajaba la
// RAM y la carga de memoria comprometida: la sección ya no se compromete entera al arrancar (12,5-13,5 GiB de carga de
// paginación aunque el juego no los use, lo que en un PC de 16 GB hacía paginar), sino por bloques de 64 KiB cuando el
// juego los proyecta (o los borra a cero). Una página comprometida no se descompromete nunca (una sección no lo
// permite): los punteros que el weave tenga guardados siguen siendo legibles siempre, igual que ahora.
// Red de seguridad: un acceso a la vista del emulador en un bloque aún no comprometido (un camino que no pase por
// proyectar) se compromete en el fallo (manejador de excepciones vectorizado, primero de la cadena) y continúa.
//
// KYTY_NATIVE_MEMORY=0 apagado (sección comprometida entera, como el fork), 1 encendido. Por defecto: ver Default().
#include <atomic>
#include <cstdint>
#include <cstdlib>
#include <cstring>
#include <memory>

namespace NativeMemory {

// Commit on demand of a reserved region, by 64 KiB granules. `commit` must be idempotent (committing committed pages
// succeeds) and thread safe; the bit of a granule is set only after its commit succeeded.
class Committer {
public:
	static constexpr uint64_t Granule = uint64_t {64} << 10u;
	using CommitFn                    = bool (*)(void* address, uint64_t size);

	Committer() = default;
	void Init(uint8_t* base, uint64_t size, CommitFn commit) {
		m_base   = base;
		m_size   = size;
		m_commit = commit;
		m_words  = (size + Granule * 64 - 1) / (Granule * 64);
		m_bits.reset(new std::atomic<uint64_t>[m_words]);
		for (uint64_t i = 0; i < m_words; i++) m_bits[i].store(0, std::memory_order_relaxed);
	}
	[[nodiscard]] bool Active() const { return m_commit != nullptr; }

	// [offset, offset + size) of the region committed. False when the OS refused (out of commit).
	bool Ensure(uint64_t offset, uint64_t size) {
		if (m_commit == nullptr || size == 0) return true;
		if (offset >= m_size) return false;
		if (size > m_size - offset) size = m_size - offset;
		uint64_t g   = offset / Granule;
		uint64_t end = (offset + size + Granule - 1) / Granule;
		while (g < end) {
			if (IsSet(g)) {
				g++;
				continue;
			}
			// A run of uncommitted granules: one call.
			uint64_t run_end = g + 1;
			while (run_end < end && !IsSet(run_end)) run_end++;
			const uint64_t begin_b = g * Granule;
			const uint64_t end_b   = run_end * Granule < m_size ? run_end * Granule : m_size;
			if (!m_commit(m_base + begin_b, end_b - begin_b)) return false;
			for (uint64_t i = g; i < run_end; i++) {
				const uint64_t mask = uint64_t {1} << (i % 64);
				if ((m_bits[i / 64].fetch_or(mask, std::memory_order_acq_rel) & mask) == 0)
					m_committed.fetch_add(Granule, std::memory_order_relaxed);
			}
			g = run_end;
		}
		return true;
	}
	// A fault at `address`: its granule committed when it is ours. True: retry the access.
	bool OnFault(uint64_t address) {
		if (m_commit == nullptr) return false;
		const auto base = reinterpret_cast<uint64_t>(m_base);
		if (address < base || address - base >= m_size) return false;
		const uint64_t g = (address - base) / Granule;
		if (IsSet(g)) return false; // committed: not a commit fault (a protection one, someone else's)
		m_faults.fetch_add(1, std::memory_order_relaxed);
		return Ensure(g * Granule, Granule);
	}
	[[nodiscard]] bool     IsSet(uint64_t g) const { return (m_bits[g / 64].load(std::memory_order_acquire) >> (g % 64)) & 1u; }
	[[nodiscard]] uint64_t CommittedBytes() const { return m_committed.load(std::memory_order_relaxed); }
	[[nodiscard]] uint64_t Faults() const { return m_faults.load(std::memory_order_relaxed); }
	[[nodiscard]] uint64_t Size() const { return m_size; }
	[[nodiscard]] uint8_t* Base() const { return m_base; }

private:
	uint8_t*                               m_base   = nullptr;
	uint64_t                               m_size   = 0;
	CommitFn                               m_commit = nullptr;
	uint64_t                               m_words  = 0;
	std::unique_ptr<std::atomic<uint64_t>[]> m_bits;
	std::atomic<uint64_t>                  m_committed {0};
	std::atomic<uint64_t>                  m_faults {0};
};

// Encendida por defecto (ver el informe del test tests/native_memory_weave_test.cpp); KYTY_NATIVE_MEMORY=0 la apaga.
inline bool Default() { return true; }
inline bool Requested() {
	static const bool on = [] {
		const char* v = std::getenv("KYTY_NATIVE_MEMORY");
		if (v == nullptr || *v == '\0') return Default();
		return std::strcmp(v, "0") != 0;
	}();
	return on;
}

// The store's committer (memoryAddressSpace.inc sets it; nullptr when off or not Windows).
inline std::atomic<Committer*>& Store() {
	static std::atomic<Committer*> store {nullptr};
	return store;
}
inline uint64_t CommittedBytes() {
	auto* c = Store().load(std::memory_order_acquire);
	return c != nullptr ? c->CommittedBytes() : 0;
}

} // namespace NativeMemory

#endif // EMULATOR_SRC_LOCAL_NATIVE_MEMORY_H_
