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
#include <algorithm>
#include <atomic>
#include <cstdint>
#include <cstdlib>
#include <cstring>
#include <memory>

namespace NativeMemory {

class LazyCommit;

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
		if (m_lazy != nullptr) return LazyEnsure(g, end); // (KYTY_COMMIT_PEREZOSO: by its granules' states)
		while (g < end) {
			if (IsSet(g)) {
				g++;
				continue;
			}
			// A run of uncommitted granules: one call.
			uint64_t run_end = g + 1;
			while (run_end < end && !IsSet(run_end)) run_end++;
			if (!CommitRun(g, run_end)) return false;
			for (uint64_t i = g; i < run_end; i++) MarkCommitted(i);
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
		if (m_lazy != nullptr) return LazyEnsure(g, g + 1);
		return Ensure(g * Granule, Granule);
	}
	// [g, g_end) committed by the OS through the emulator's view (read-write), no bit set.
	bool CommitRun(uint64_t g, uint64_t g_end) {
		const uint64_t begin_b = g * Granule;
		const uint64_t end_b   = g_end * Granule < m_size ? g_end * Granule : m_size;
		return m_commit(m_base + begin_b, end_b - begin_b);
	}
	// Granule g's bit set (after its commit succeeded), counted once.
	void MarkCommitted(uint64_t g) {
		const uint64_t mask = uint64_t {1} << (g % 64);
		if ((m_bits[g / 64].fetch_or(mask, std::memory_order_acq_rel) & mask) == 0)
			m_committed.fetch_add(Granule, std::memory_order_relaxed);
	}
	void                     SetLazy(LazyCommit* lazy) { m_lazy = lazy; }
	[[nodiscard]] LazyCommit* Lazy() const { return m_lazy; }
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
	LazyCommit*                            m_lazy = nullptr; // (KYTY_COMMIT_PEREZOSO; null: as before)

	bool LazyEnsure(uint64_t g, uint64_t end); // (after LazyCommit)
};

// ---- Commit perezoso (KYTY_COMMIT_PEREZOSO, idea de VODKA: xmem.rs alias_pool_pages) ----
//
// Con mem-nativa, cada bloque de 64 KiB se compromete en cuanto el juego lo proyecta. Demon's Souls proyecta toda su
// memoria de GPU con la CPU y la GPU leyendo y escribiendo (Ghidra: PlatformPageAllocator, FUN_0090d9a0 encola cada
// página de 64 KiB para sceKernelBatchMap con protección 0xf3), así que la protección no dice qué es solo de GPU; los
// logs sí: de lo proyectado, ~2,7-3,3 GB nunca los escribe la CPU (render targets, búferes de pasada: solo los escribe
// la GPU, en sus propias imágenes). Encendido, un bloque nunca comprometido de una proyección de memoria de GPU
// (memory.cpp: KernelMapDirectMemory con GPU_READ/GPU_WRITE, LazyHint) se queda RESERVADO en la sección: la vista del
// juego lo muestra sin compromiso ni RAM. El primer acceso de quien sea lo compromete:
//  - el juego (su vista): el fallo de acceso llega aquí primero (manejador vectorizado, el primero de la cadena) y el
//    bloque se compromete por esa vista con la protección que los vigilantes de la GPU le pidieron mientras estaba
//    reservado (guardada aquí, Protect), en ese mismo fallo; el acceso se repite y sigue como siempre (si es una
//    escritura en una página vigilada, ahora falla por protección y la atiende el gestor de la GPU, como antes);
//  - el emulador (su vista única, la del weave): Committer::OnFault / Ensure, por la vista del juego si la tiene (con su
//    protección guardada) o por la del emulador;
//  - un cambio de protección (vigilantes, mprotect del juego, guardas): no hace llamada al sistema sobre un bloque
//    reservado (fallaría: no se puede proteger memoria no comprometida); se guarda y se aplica al comprometerlo. Un
//    bloque reservado falla en cualquier acceso: más estricto que cualquier protección, nunca se cuela una escritura.
// Sin lecturas de basura: un bloque reservado no tiene datos; comprometido, se lee a ceros, que es lo que tenía.
// Lecciones de VODKA aplicadas: el manejador no toma ningún cerrojo del emulador (un fallo con ese cerrojo cogido por el
// mismo hilo mataría el proceso): solo estados atómicos por bloque, y espera a otro hilo solo mientras éste hace las
// llamadas al sistema de un compromiso; un bloque solo se compromete una vez y por un solo hilo (estado Committing);
// sin VirtualQuery en el camino normal.
// KYTY_COMMIT_PEREZOSO=1 encendido, 0 apagado (por defecto: LazyDefault). Apagado = idéntico (m_lazy nulo: el mismo
// código de antes).
inline bool LazyDefault() { return false; }
inline bool LazyRequested() {
	static const bool on = [] {
		const char* v = std::getenv("KYTY_COMMIT_PEREZOSO");
		if (v == nullptr || *v == '\0') return LazyDefault();
		return std::strcmp(v, "0") != 0;
	}();
	return on;
}

// A map of GPU memory under way on this thread (memory.cpp): its never-committed granules may stay reserved.
inline thread_local int t_lazy_hint = 0;
struct LazyHint {
	bool on;
	explicit LazyHint(bool o): on(o) {
		if (on) ++t_lazy_hint;
	}
	~LazyHint() {
		if (on) --t_lazy_hint;
	}
	LazyHint(const LazyHint&)            = delete;
	LazyHint& operator=(const LazyHint&) = delete;
};

class LazyCommit {
public:
	static constexpr uint64_t Granule    = Committer::Granule;
	static constexpr uint64_t Page       = 4096;
	static constexpr uint32_t Pages      = static_cast<uint32_t>(Granule / Page);
	static constexpr uint64_t GuestLimit = uint64_t {1} << 40u; // (memory.cpp IsGpuAddressRange)
	static constexpr uint64_t ChunkBits  = 10;
	static constexpr uint64_t ChunkSize  = uint64_t {1} << ChunkBits;
	static constexpr uint64_t TopSize    = (GuestLimit / Granule) >> ChunkBits;
	static constexpr uint32_t RingSize   = 64;
	// A granule: Idle (not committed, no guest view of it reserved), Armed (reserved in the guest view at alias), Locked
	// (its record changing), Committing (one thread committing it), Committed (for good: a section's page is never
	// decommitted).
	enum : uint32_t { Idle = 0, Armed = 1, Locked = 2, Committing = 3, Committed = 4 };
	enum Why : int { WhyGuest = 0, WhyEmulator = 1, WhyReuse = 2, WhyCount = 3 };

	struct Os {
		// Commits [address, address + size) of a guest view (a reserved part of a view of the section) with `protection`.
		bool (*commit_view)(uint64_t address, uint64_t size, uint32_t protection) = nullptr;
		// Changes the protection of committed pages of a guest view.
		bool (*protect_view)(uint64_t address, uint64_t size, uint32_t protection) = nullptr;
		// One step of a wait for another thread's commit (a pause, then yields).
		void (*pause)(uint32_t spins) = nullptr;
	};

	void Init(Committer* committer, Os os) {
		m_c        = committer;
		m_os       = os;
		m_granules = (committer->Size() + Granule - 1) / Granule;
		m_state.reset(new std::atomic<uint32_t>[m_granules]);
		m_alias.reset(new uint32_t[m_granules]);
		m_base.reset(new uint16_t[m_granules]);
		m_prot.reset(new uint16_t[m_granules * Pages]);
		m_ever.reset(new std::atomic<uint8_t>[m_granules]);
		for (uint64_t g = 0; g < m_granules; g++) {
			m_state[g].store(committer->IsSet(g) ? Committed : Idle, std::memory_order_relaxed);
			m_alias[g] = 0;
			m_base[g]  = 0;
			m_ever[g].store(0, std::memory_order_relaxed);
		}
		std::memset(m_prot.get(), 0, m_granules * Pages * sizeof(uint16_t));
		m_top.reset(new std::atomic<std::atomic<uint32_t>*>[TopSize]);
		for (uint64_t i = 0; i < TopSize; i++) m_top[i].store(nullptr, std::memory_order_relaxed);
		for (auto& r: m_ring) r.store(0, std::memory_order_relaxed);
	}
	~LazyCommit() {
		if (m_top)
			for (uint64_t i = 0; i < TopSize; i++) delete[] m_top[i].load(std::memory_order_relaxed);
	}

	// Granule g, about to be shown at guest address `guest` (64 KiB aligned) by a new view whose protection is `base`,
	// left reserved: true. False: commit it as before (committed or being committed, shown elsewhere, out of range).
	// Call before the view is made (a commit racing the view's creation goes through the emulator's view).
	bool Defer(uint64_t g, uint64_t guest, uint32_t base) {
		if (g >= m_granules || (guest % Granule) != 0 || guest == 0 || guest >= GuestLimit || m_c->IsSet(g)) return false;
		const uint64_t page = guest / Granule;
		auto*          slot = Slot(page, true); // (its chunk made before the lock: nothing but plain stores under it)
		uint32_t       s    = Idle;
		if (slot == nullptr || !m_state[g].compare_exchange_strong(s, Locked, std::memory_order_acq_rel)) return false;
		if (slot->load(std::memory_order_acquire) != 0 || m_c->IsSet(g)) {
			m_state[g].store(m_c->IsSet(g) ? Committed : Idle, std::memory_order_release);
			return false;
		}
		m_alias[g] = static_cast<uint32_t>(page);
		m_base[g]  = static_cast<uint16_t>(base);
		std::memset(&m_prot[g * Pages], 0, Pages * sizeof(uint16_t));
		m_ever[g].store(1, std::memory_order_relaxed);
		slot->store(static_cast<uint32_t>(g + 1), std::memory_order_release);
		m_armed.fetch_add(Granule, std::memory_order_relaxed);
		m_deferred.fetch_add(Granule, std::memory_order_relaxed);
		m_state[g].store(Armed, std::memory_order_release);
		return true;
	}

	// Guest views of [vaddr, vaddr + size) gone (unmapped): their reserved granules shown nowhere now (Idle; still never
	// committed, still zeros). Call right after the view's unmap.
	void Forget(uint64_t vaddr, uint64_t size) {
		if (size == 0 || vaddr >= GuestLimit) return;
		const uint64_t last = (std::min(vaddr + size, GuestLimit) - 1) / Granule;
		for (uint64_t page = vaddr / Granule; page <= last; page++) {
			auto* slot = Slot(page, false);
			if (slot == nullptr) {
				page |= ChunkSize - 1; // (a chunk never written: none of its pages)
				continue;
			}
			uint32_t e = slot->load(std::memory_order_acquire);
			if (e == 0) continue;
			const uint64_t g = e - 1;
			if (LockArmed(g)) {
				if (m_alias[g] == page) {
					(void)slot->compare_exchange_strong(e, 0, std::memory_order_acq_rel);
					m_alias[g] = 0;
					m_armed.fetch_sub(Granule, std::memory_order_relaxed);
					m_state[g].store(Idle, std::memory_order_release);
				} else {
					m_state[g].store(Armed, std::memory_order_release);
				}
			} else {
				(void)slot->compare_exchange_strong(e, 0, std::memory_order_acq_rel); // (committed meanwhile)
			}
		}
	}

	// Granule g committed (true; false: the OS refused, out of commit). Through its guest view, with the protection asked
	// for while it was reserved, when it is Armed; through the emulator's view otherwise. Waits while another thread
	// commits it (no lock: that thread only makes system calls).
	bool Commit(uint64_t g, Why why) {
		if (g >= m_granules) return false;
		uint32_t s      = 0;
		uint32_t spins  = 0;
		for (;;) {
			s = m_state[g].load(std::memory_order_acquire);
			if (s == Committed) return true;
			if (s == Locked || s == Committing) {
				m_os.pause(spins++);
				continue;
			}
			if (m_state[g].compare_exchange_weak(s, Committing, std::memory_order_acq_rel)) break;
		}
		if (m_c->IsSet(g)) {
			m_state[g].store(Committed, std::memory_order_release);
			return true;
		}
		const uint64_t page = s == Armed ? m_alias[g] : 0;
		bool           ok   = false;
		if (page != 0) {
			ok = true;
			for (uint32_t i = 0; i < Pages && ok;) {
				const uint32_t p = Effective(g, i);
				uint32_t       j = i + 1;
				while (j < Pages && Effective(g, j) == p) j++;
				ok = m_os.commit_view(page * Granule + i * Page, (j - i) * Page, p);
				i  = j;
			}
		}
		if (!ok) {
			ok = m_c->CommitRun(g, g + 1);
			if (ok && page != 0) {
				// (The guest view refused: committed through the emulator's; the guest view's pages then get the
				// protection asked for, all of them, as a page the view half committed may have another.)
				m_fallbacks.fetch_add(1, std::memory_order_relaxed);
				for (uint32_t i = 0; i < Pages;) {
					const uint32_t p = Effective(g, i);
					uint32_t       j = i + 1;
					while (j < Pages && Effective(g, j) == p) j++;
					(void)m_os.protect_view(page * Granule + i * Page, (j - i) * Page, p);
					i = j;
				}
			}
		}
		if (!ok) {
			m_failures.fetch_add(1, std::memory_order_relaxed);
			m_state[g].store(s, std::memory_order_release);
			return false;
		}
		m_c->MarkCommitted(g);
		if (page != 0) {
			if (auto* slot = Slot(page, false)) {
				uint32_t e = static_cast<uint32_t>(g + 1);
				(void)slot->compare_exchange_strong(e, 0, std::memory_order_acq_rel);
			}
			m_alias[g] = 0;
			m_armed.fetch_sub(Granule, std::memory_order_relaxed);
			m_ring[m_ring_at.fetch_add(1, std::memory_order_relaxed) % RingSize].store(static_cast<uint32_t>(page),
			                                                                           std::memory_order_release);
			m_by[why].fetch_add(Granule, std::memory_order_relaxed); // (a reserved granule's commit, by cause)
		}
		m_state[g].store(Committed, std::memory_order_release);
		return true;
	}

	// (Committer::Ensure) An Idle granule taken for a commit of a run through the emulator's view (true), then given
	// back Committed (its bit set first) or Idle.
	bool ClaimIdle(uint64_t g) {
		uint32_t s = Idle;
		return g < m_granules && m_state[g].compare_exchange_strong(s, Committing, std::memory_order_acq_rel);
	}
	void Release(uint64_t g, bool committed) {
		m_state[g].store(committed ? Committed : Idle, std::memory_order_release);
	}

	// A protection change of guest pages [vaddr, vaddr + size) (4 KiB aligned) to `protection`: on reserved granules
	// recorded (applied when committed), on the others made by `real(address, size)` in as few runs as possible.
	template <typename Real>
	bool Protect(uint64_t vaddr, uint64_t size, uint32_t protection, Real&& real) {
		if (size == 0) return true;
		if (m_armed.load(std::memory_order_acquire) == 0 || vaddr >= GuestLimit) return real(vaddr, size);
		const uint64_t end       = vaddr + size;
		uint64_t       run_begin = vaddr;
		bool           ok        = true;
		for (uint64_t at = vaddr; at < end;) {
			const uint64_t page = at / Granule;
			const uint64_t next = std::min(end, (page + 1) * Granule);
			bool           kept = false;
			if (auto* slot = page < GuestLimit / Granule ? Slot(page, false) : nullptr) {
				if (const uint32_t e = slot->load(std::memory_order_acquire); e != 0) {
					const uint64_t g = e - 1;
					if (LockArmed(g)) {
						if (m_alias[g] == page) {
							for (uint64_t a = at & ~(Page - 1); a < next; a += Page)
								m_prot[g * Pages + ((a / Page) % Pages)] = static_cast<uint16_t>(protection);
							kept = true;
							m_recorded.fetch_add(1, std::memory_order_relaxed);
						}
						m_state[g].store(Armed, std::memory_order_release);
					}
				}
			}
			if (kept) {
				if (at > run_begin) ok = real(run_begin, at - run_begin) && ok;
				run_begin = next;
			}
			at = next;
		}
		if (end > run_begin) ok = real(run_begin, end - run_begin) && ok;
		return ok;
	}

	// Every reserved granule a guest view shows in [vaddr, vaddr + size) committed (a system call on those pages follows:
	// one a reserved page would refuse). False: out of commit.
	bool CommitGuest(uint64_t vaddr, uint64_t size, Why why) {
		if (size == 0 || vaddr >= GuestLimit || m_armed.load(std::memory_order_acquire) == 0) return true;
		const uint64_t last = (std::min(vaddr + size, GuestLimit) - 1) / Granule;
		bool           ok   = true;
		for (uint64_t page = vaddr / Granule; page <= last; page++) {
			auto* slot = Slot(page, false);
			if (slot == nullptr) {
				page |= ChunkSize - 1;
				continue;
			}
			if (const uint32_t e = slot->load(std::memory_order_acquire); e != 0) ok = Commit(e - 1, why) && ok;
		}
		return ok;
	}

	// A guest access fault at `address`: 1 its reserved granule committed (run the access again), -1 it could not be
	// (out of commit), 2 a granule committed lately shows it (the caller checks the page's protection: the fault may be
	// one taken while it was reserved), 0 not ours. No lock, no allocation.
	int OnGuestFault(uint64_t address) {
		if (address >= GuestLimit) return 0;
		const uint64_t page = address / Granule;
		if (auto* slot = Slot(page, false)) {
			if (const uint32_t e = slot->load(std::memory_order_acquire); e != 0) return Commit(e - 1, WhyGuest) ? 1 : -1;
		}
		for (const auto& r: m_ring)
			if (r.load(std::memory_order_acquire) == page) return 2;
		return 0;
	}

	// Never committed and shown reserved nowhere: its bytes are zeros (GuestBackingStore::ZeroRange skips it).
	[[nodiscard]] bool IdleZero(uint64_t g) const {
		return g < m_granules && !m_c->IsSet(g) && m_state[g].load(std::memory_order_acquire) == Idle;
	}
	// Reserved by a GPU map once (a view of it mapped again, a split, keeps it reserved without the map's hint).
	[[nodiscard]] bool Ever(uint64_t g) const { return g < m_granules && m_ever[g].load(std::memory_order_relaxed) != 0; }
	[[nodiscard]] uint32_t State(uint64_t g) const { return m_state[g].load(std::memory_order_acquire); }
	[[nodiscard]] uint64_t Granules() const { return m_granules; }

	// Counters (bytes unless said): reserved now, ever left reserved at a map, committed later by the game's access /
	// the emulator / a reuse, protection changes kept, guest-view commits refused (emulator's view used), refusals.
	[[nodiscard]] uint64_t ArmedBytes() const { return m_armed.load(std::memory_order_relaxed); }
	[[nodiscard]] uint64_t DeferredBytes() const { return m_deferred.load(std::memory_order_relaxed); }
	[[nodiscard]] uint64_t CommittedBy(Why why) const { return m_by[why].load(std::memory_order_relaxed); }
	[[nodiscard]] uint64_t Recorded() const { return m_recorded.load(std::memory_order_relaxed); }
	[[nodiscard]] uint64_t Fallbacks() const { return m_fallbacks.load(std::memory_order_relaxed); }
	[[nodiscard]] uint64_t Failures() const { return m_failures.load(std::memory_order_relaxed); }
	void                   NoteRetry() { m_retries.fetch_add(1, std::memory_order_relaxed); }
	[[nodiscard]] uint64_t Retries() const { return m_retries.load(std::memory_order_relaxed); }

private:
	[[nodiscard]] uint32_t Effective(uint64_t g, uint32_t i) const {
		const uint16_t p = m_prot[g * Pages + i];
		return p != 0 ? p : m_base[g];
	}
	// Locks g's record when it is Armed (true); waits out Locked and Committing; false when Idle or Committed.
	bool LockArmed(uint64_t g) {
		uint32_t spins = 0;
		for (;;) {
			uint32_t s = m_state[g].load(std::memory_order_acquire);
			if (s == Armed) {
				if (m_state[g].compare_exchange_weak(s, Locked, std::memory_order_acq_rel)) return true;
				continue;
			}
			if (s == Locked || s == Committing) {
				m_os.pause(spins++);
				continue;
			}
			return false;
		}
	}
	// The table entry of guest 64 KiB page `page` (granule + 1; 0 none); `make`: its chunk made if missing (not in a
	// fault handler: allocates).
	std::atomic<uint32_t>* Slot(uint64_t page, bool make) {
		if (page >= GuestLimit / Granule) return nullptr;
		auto& top   = m_top[page >> ChunkBits];
		auto* chunk = top.load(std::memory_order_acquire);
		if (chunk == nullptr) {
			if (!make) return nullptr;
			auto* fresh = new std::atomic<uint32_t>[ChunkSize];
			for (uint64_t i = 0; i < ChunkSize; i++) fresh[i].store(0, std::memory_order_relaxed);
			std::atomic<uint32_t>* expected = nullptr;
			if (top.compare_exchange_strong(expected, fresh, std::memory_order_acq_rel)) {
				chunk = fresh;
			} else {
				delete[] fresh;
				chunk = expected;
			}
		}
		return &chunk[page & (ChunkSize - 1)];
	}

	Committer*                                              m_c = nullptr;
	Os                                                      m_os {};
	uint64_t                                                m_granules = 0;
	std::unique_ptr<std::atomic<uint32_t>[]>                m_state;
	std::unique_ptr<uint32_t[]>                             m_alias; // (guest 64 KiB page; under the state's lock)
	std::unique_ptr<uint16_t[]>                             m_base;  // (the view's protection)
	std::unique_ptr<uint16_t[]>                             m_prot;  // (asked for while reserved, a 4 KiB page; 0 base)
	std::unique_ptr<std::atomic<uint8_t>[]>                 m_ever;
	std::unique_ptr<std::atomic<std::atomic<uint32_t>*>[]>  m_top;
	std::atomic<uint32_t>                                   m_ring[RingSize];
	std::atomic<uint32_t>                                   m_ring_at {0};
	std::atomic<uint64_t>                                   m_armed {0}, m_deferred {0}, m_recorded {0}, m_fallbacks {0},
	    m_failures {0}, m_retries {0};
	std::atomic<uint64_t>                                   m_by[WhyCount] {};
};

inline bool Committer::LazyEnsure(uint64_t g, uint64_t end) {
	while (g < end) {
		if (IsSet(g)) {
			g++;
			continue;
		}
		// A run of Idle granules taken for one call through the emulator's view; an Armed one alone, through its guest
		// view (its protection asked for while reserved).
		uint64_t run_end = g;
		while (run_end < end && !IsSet(run_end) && m_lazy->ClaimIdle(run_end)) run_end++;
		if (run_end > g) {
			const bool ok = CommitRun(g, run_end);
			for (uint64_t i = g; i < run_end; i++) {
				if (ok) MarkCommitted(i);
				m_lazy->Release(i, ok);
			}
			if (!ok) return false;
			g = run_end;
			continue;
		}
		if (!m_lazy->Commit(g, LazyCommit::WhyEmulator)) return false;
		g++;
	}
	return true;
}

inline LazyCommit* Lazy(); // (after Store)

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
inline LazyCommit* Lazy() {
	auto* c = Store().load(std::memory_order_acquire);
	return c != nullptr ? c->Lazy() : nullptr;
}
// (KYTY_COMMIT_PEREZOSO) The system is about to read or write guest bytes [address, address + size) itself (a file or
// socket call, a stack it pushes on): in kernel mode a reserved page does not fault, the call fails (or, a stack, the
// process ends: the exception frame goes on that stack). Every granule a guest view shows reserved there committed
// first, with its kept protection. Nothing when off or nothing is reserved (one load). As the old fork's
// GuestLazyCommit::Prefault (KYTY_GUEST_LAZY_COMMIT).
inline void CommitForSystem(const void* address, uint64_t size) {
	if (auto* lazy = Lazy(); lazy != nullptr && address != nullptr && size != 0)
		(void)lazy->CommitGuest(reinterpret_cast<uint64_t>(address), size, LazyCommit::WhyEmulator);
}
inline uint64_t CommittedBytes() {
	auto* c = Store().load(std::memory_order_acquire);
	return c != nullptr ? c->CommittedBytes() : 0;
}

} // namespace NativeMemory

#endif // EMULATOR_SRC_LOCAL_NATIVE_MEMORY_H_
