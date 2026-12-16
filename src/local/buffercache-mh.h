#pragma once
// (mh-buffers) KYTY_MH_BUFFERS: BufferCache consultable SIN CERROJOS desde varios hilos de traduccion a la vez
// (orquestador multihilo, docs/DISENO-MULTIHILO.md §8; contrato en docs/MH-BUFFERS.md).
//
// Dos piezas, independientes de BufferCache (test de concurrencia: tests/BufferCacheMhTests.cpp):
//
// 1) Index: espejo sin cerrojo de la tabla de paginas de BufferCache (pagina de 16 KiB -> BufferId empaquetado en 64
//    bits). Un solo escritor (el hilo de render, en ChangeRegister, a la vez que m_page_table) y lectores en cualquier
//    hilo. Los cubos se publican con un CAS de puntero atomico y no se liberan hasta el destructor; cada entrada es un
//    std::atomic<uint64_t> (sin lectura partida index/generation, que era lo que obligaba a BcPar a usar 64 cerrojos).
//    La entrada se publica con release despues de construir el Buffer: el lector (acquire) ve sus campos inmutables
//    (CpuAddress, Size, Handle).
//
// 2) Epocas de lectura (EBR): un hilo de traduccion abre una ReadSection; mientras este abierta ningun Buffer que haya
//    visto en el indice se destruye (EraseRetired lo deja para la siguiente pasada). Retire() da la marca de un borrado;
//    Reclaimable(marca) dice si ya no queda ningun lector que pudiera tenerlo.
//    Prueba: el escritor quita el id del indice (hb) -> Retire: fetch_add seq_cst -> Reclaimable: lee las ranuras
//    seq_cst. El lector: e = carga seq_cst de g_epoch; ranura = e (seq_cst); vuelve a cargar g_epoch y repite si cambio.
//    - Si Reclaimable ve la ranura a 0 (o >= marca), el store del lector va despues en el orden total, su recarga ve
//      g_epoch >= marca, y como el borrado del indice es anterior al fetch_add, ese lector ya no puede ver el id.
//    - Si la ve con e < marca, no se libera.
//
// Modos: 0 (por defecto) apagado: nada cambia (ni RAM ni camino). 1 encendido. 2 verificacion: FindBuffer del hilo de
// render compara cada busqueda con la del espejo y cuenta diferencias ([mh-buffers] ... diferencias, debe ser 0).
#include <atomic>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <memory>

namespace BcMh {

[[nodiscard]] inline int Mode() {
	static const int mode = [] {
		const char* v = std::getenv("KYTY_MH_BUFFERS");
		int         m = v != nullptr ? std::atoi(v) : 0;
		if (m != 1 && m != 2) m = 0;
		if (m != 0) {
			std::printf("[mh-buffers] KYTY_MH_BUFFERS=%d (%s)\n", m,
			            m == 1 ? "busquedas de buferes sin cerrojo desde hilos de traduccion" : "verificacion contra la tabla del render");
			std::fflush(stdout);
		}
		return m;
	}();
	return mode;
}
[[nodiscard]] inline bool On() { return Mode() != 0; }
// (16/12, multihilo) Indice sin cerrojo y sellos §13 tambien con KYTY_MT=1 (los hilos T buscan con LookupBufferMh). Solo // [MT-EJECUTA]
// publica: Mode() sigue en 0 (ni la verificacion =2 ni las busquedas de mh-buffers de la serie cambian). // [MT-EJECUTA]
[[nodiscard]] inline bool IndexOn() { // [MT-EJECUTA]
	static const bool on = [] { // [MT-EJECUTA]
		const char* v = std::getenv("KYTY_MT"); // [MT-EJECUTA]
		const char* w = std::getenv("KYTY_WEAVE"); // [MT-WEAVE] (int-traslado-worker: el worker del weave busca buferes con LookupBufferMh)
		if (w != nullptr && w[0] == '1' && w[1] == '\0') return true; // [MT-WEAVE]
		return On() || (v != nullptr && v[0] == '1' && v[1] == '\0'); // [MT-EJECUTA]
	}(); // [MT-EJECUTA]
	return on; // [MT-EJECUTA]
} // [MT-EJECUTA]

// ---------------------------------------------------------------------------------------------------------------- Index
// PageBits/AddressBits como la PageTable de BufferCache (14 / 40); FirstBits 16 -> cubos de 1024 entradas (8 KiB).
template <uint32_t PageBits = 14, uint32_t AddressBits = 40, uint32_t FirstBits = 16>
class Index {
public:
	static constexpr uint32_t kSecondBits = AddressBits - PageBits - FirstBits;
	static constexpr uint64_t kFirst = uint64_t {1} << FirstBits, kBucket = uint64_t {1} << kSecondBits;
	static constexpr uint64_t kPages = uint64_t {1} << (AddressBits - PageBits);

	Index(): m_first(std::make_unique<std::atomic<std::atomic<uint64_t>*>[]>(kFirst)) {}
	~Index() {
		for (uint64_t i = 0; i < kFirst; ++i) delete[] m_first[i].load(std::memory_order_relaxed);
	}
	Index(const Index&)            = delete;
	Index& operator=(const Index&) = delete;

	// Cualquier hilo, sin cerrojo. 0 = ninguna.
	[[nodiscard]] uint64_t Load(uint64_t page) const noexcept {
		if (page >= kPages) return 0;
		const auto* bucket = m_first[page >> kSecondBits].load(std::memory_order_acquire);
		return bucket == nullptr ? 0 : bucket[page & (kBucket - 1)].load(std::memory_order_acquire);
	}
	// Solo el escritor (hilo de render). Quitar (0) nunca crea cubo.
	void Store(uint64_t page, uint64_t value) {
		if (page >= kPages) return;
		auto& slot   = m_first[page >> kSecondBits];
		auto* bucket = slot.load(std::memory_order_acquire);
		if (bucket == nullptr) {
			if (value == 0) return;
			auto* fresh = new std::atomic<uint64_t>[kBucket];
			for (uint64_t i = 0; i < kBucket; ++i) fresh[i].store(0, std::memory_order_relaxed);
			slot.store(fresh, std::memory_order_release); // (un solo escritor: no hace falta CAS)
			bucket = fresh;
			m_buckets.fetch_add(1, std::memory_order_relaxed);
		}
		bucket[page & (kBucket - 1)].store(value, std::memory_order_release);
	}
	[[nodiscard]] uint64_t Buckets() const noexcept { return m_buckets.load(std::memory_order_relaxed); }

private:
	std::unique_ptr<std::atomic<std::atomic<uint64_t>*>[]> m_first;
	std::atomic<uint64_t>                                  m_buckets {0};
};

// Empaquetado de un SlotId (index, generation): generation >= 1 en todo id valido, asi el 0 es "ninguno".
[[nodiscard]] inline uint64_t Pack(uint32_t index, uint32_t generation) noexcept {
	return (static_cast<uint64_t>(generation) << 32u) | index;
}
[[nodiscard]] inline uint32_t IndexOf(uint64_t packed) noexcept { return static_cast<uint32_t>(packed); }
[[nodiscard]] inline uint32_t GenerationOf(uint64_t packed) noexcept { return static_cast<uint32_t>(packed >> 32u); }

// ------------------------------------------------------------------------------------------------------ Epocas (EBR)
inline constexpr uint32_t MaxReaders = 64;
// (§13) Rango maximo (paginas de 16 KiB) que se comprueba pagina a pagina; mas largo: miss (4 MiB).
inline constexpr uint64_t MaxCleanPages = 256;
// (int-weave-c, §40) MhPublishClean: la pagina ya tiene el sello de la epoca actual de su region (leida sin cerrojo y sin // [MT-EJECUTA]
// efectos): volver a certificarla bajo el cerrojo de la region guardaria el mismo sello o, si ya no esta limpia, nada. // [MT-EJECUTA]
[[nodiscard]] inline bool YaSellada(uint64_t sello, bool epoca_ok, uint64_t epoca) noexcept { return epoca_ok && sello != 0 && sello == epoca + 1; } // [MT-EJECUTA]
struct alignas(64) ReaderSlot {
	std::atomic<uint64_t> epoch {0}; // 0 = fuera de seccion
	std::atomic<bool>     taken {false};
};
inline ReaderSlot            g_readers[MaxReaders];
alignas(64) inline std::atomic<uint64_t> g_epoch {1};
// Ranura del hilo: se toma en la primera seccion y se devuelve al terminar el hilo (destructor thread_local), asi un
// hilo que nace y muere (p. ej. al rehacer el orquestador) no agota las 64. Un hilo no puede terminar con una seccion
// abierta (ReadSection es RAII de pila), asi que al devolverla su epoca ya es 0.
struct ReaderSlotOwner {
	int slot = -1;
	ReaderSlotOwner() = default;
	~ReaderSlotOwner() {
		if (slot < 0) return;
		g_readers[slot].epoch.store(0, std::memory_order_seq_cst);
		g_readers[slot].taken.store(false, std::memory_order_release);
	}
	ReaderSlotOwner(const ReaderSlotOwner&)            = delete;
	ReaderSlotOwner& operator=(const ReaderSlotOwner&) = delete;
};
inline thread_local ReaderSlotOwner t_reader_slot;
inline thread_local uint32_t  t_depth = 0;
// Ranuras ocupadas ahora (informe y test).
[[nodiscard]] inline uint32_t SlotsTaken() noexcept {
	uint32_t n = 0;
	for (uint32_t i = 0; i < MaxReaders; ++i) n += g_readers[i].taken.load(std::memory_order_acquire) ? 1u : 0u;
	return n;
}

// -1: no quedan (el hilo no puede leer: LookupBufferMh da miss).
[[nodiscard]] inline int SlotOfThisThread() {
	if (t_reader_slot.slot >= 0) return t_reader_slot.slot;
	for (uint32_t i = 0; i < MaxReaders; ++i) {
		bool expected = false;
		if (g_readers[i].taken.compare_exchange_strong(expected, true, std::memory_order_acq_rel))
			return t_reader_slot.slot = static_cast<int>(i);
	}
	return -1;
}

// RAII: anidable. Mientras exista, ningun Buffer visto en el indice se destruye. ok() false: sin ranura (tratar como miss).
class ReadSection {
public:
	ReadSection() {
		const int s = SlotOfThisThread();
		if (s < 0) return;
		m_ok = true;
		if (t_depth++ != 0) return;
		auto& slot = g_readers[s].epoch;
		for (;;) {
			const uint64_t e = g_epoch.load(std::memory_order_seq_cst);
			slot.store(e, std::memory_order_seq_cst);
			if (g_epoch.load(std::memory_order_seq_cst) == e) break;
		}
	}
	~ReadSection() {
		if (!m_ok) return;
		if (--t_depth == 0) g_readers[t_reader_slot.slot].epoch.store(0, std::memory_order_release);
	}
	[[nodiscard]] bool ok() const noexcept { return m_ok; }
	ReadSection(const ReadSection&)            = delete;
	ReadSection& operator=(const ReadSection&) = delete;

private:
	bool m_ok = false;
};

// (int-compila1-fix) Tras una excepcion SEH del hilo con secciones abiertas (sus destructores no corrieron): cerradas todas. // [MT-WEAVE]
inline void SueltaSeccionesDeEsteHilo() noexcept { if (t_reader_slot.slot >= 0) t_depth = 0, g_readers[t_reader_slot.slot].epoch.store(0, std::memory_order_release); } // [MT-WEAVE]
// Escritor: llamar DESPUES de quitar el id del indice. Marca del borrado.
[[nodiscard]] inline uint64_t Retire() { return g_epoch.fetch_add(1, std::memory_order_seq_cst) + 1; }
// Escritor: ningun lector abierto antes de la marca. Marca 0 (apagado): siempre.
[[nodiscard]] inline bool Reclaimable(uint64_t mark) {
	if (mark == 0) return true;
	for (uint32_t i = 0; i < MaxReaders; ++i) {
		const uint64_t e = g_readers[i].epoch.load(std::memory_order_seq_cst);
		if (e != 0 && e < mark) return false;
	}
	return true;
}

// -------------------------------------------------------------------------------- Sellos de pagina limpia (§13)
// El hilo de render certifica una pagina de 16 KiB cuando, bajo el cerrojo de su region del MemoryTracker, todas sus
// paginas estan limpias de CPU y protegidas contra escritura y no hay protecciones en cola: guarda sello = epoca de CPU
// de la region + 1 (en un Index aparte). La epoca de la region sube ANTES de que una pagina pase a sucia o se deje
// escribir, asi que una escritura de la CPU sin subir siempre deja el sello distinto de epoca + 1. Las epocas solo
// crecen: la suma de los sellos de un rango cambia con cualquier ensuciado + recertificacion posterior.
// `epoch_of(page, e)`: false si la pagina no se puede probar (sin region, protecciones en cola...).
// T: epoch_of = carga atomica sin efectos. M: epoch_of = estado real bajo el cerrojo de la region.
template <class Idx, class EpochOf>
[[nodiscard]] bool StampsClean(const Idx& stamps, uint64_t first, uint64_t last, EpochOf&& epoch_of, uint64_t& sello) {
	sello = 0;
	if (last < first || last - first >= MaxCleanPages) return false;
	for (uint64_t page = first; page <= last; ++page) {
		const uint64_t stamp = stamps.Load(page); // (acquire: la epoca leida despues es >= la que certifico el render)
		if (stamp == 0) return false;
		uint64_t e = 0;
		if (!epoch_of(page, e) || stamp != e + 1) return false;
		sello += stamp;
	}
	return true;
}

// Contadores (por ventana de [mh-buffers]).
alignas(64) inline std::atomic<uint64_t> g_hits {0};
inline std::atomic<uint64_t>             g_misses {0}, g_revalidated {0}, g_deferred_erase {0}, g_diffs {0}, g_checks {0};
// (§13) Fallos por paginas sin certificar limpias (T) y aciertos rechazados en la materializacion por ensuciado (M).
inline std::atomic<uint64_t> g_dirty_misses {0}, g_dirty_rejects {0};


// Ventana de 5 s de [techo] (hilo del informe).
inline void Window(double frames) {
	if (!On() || frames <= 0) return;
	const auto per = [&](std::atomic<uint64_t>& a) { return static_cast<double>(a.exchange(0, std::memory_order_relaxed)) / frames; };
	const double h = per(g_hits), m = per(g_misses), r = per(g_revalidated), d = per(g_deferred_erase);
	const double dm = per(g_dirty_misses), dr = per(g_dirty_rejects);
	const uint64_t diffs = g_diffs.load(std::memory_order_relaxed), checks = g_checks.load(std::memory_order_relaxed);
	std::printf("[mh-buffers] por fot: aciertos sin cerrojo %.0f, fallos (a la materializacion) %.1f, aciertos revalidados %.1f,"
	            " borrados aplazados por lectores %.1f, fallos por paginas sin subir %.1f, aciertos ensuciados antes de materializar %.1f",
	            h, m, r, d, dm, dr);
	if (Mode() == 2) std::printf(" | verificacion: %llu busquedas, diferencias %llu (debe ser 0)", static_cast<unsigned long long>(checks),
	                             static_cast<unsigned long long>(diffs));
	std::printf("\n");
	std::fflush(stdout);
}

} // namespace BcMh
