#pragma once
// (cache-mt) KYTY_CACHE_MT, fase 1 del reparto del hilo de render en varios hilos: el camino de ACIERTO de una cache
// (una busqueda que no crea ni modifica nada) sin cerrojo, legible desde cualquier hilo; la creacion y la modificacion
// siguen bajo el cerrojo de la cache, como antes.
//
// Fase 1 cubre la cache de pipelines de compute (PipelineCache: CreateComputePipeline, TryCreateComputePipeline,
// TryCreateComputePipelineAsync), la busqueda mas repetida del fotograma (cada dispatch normal y cada dispatch de
// tabla: ~1.600 + ~4.200 por fotograma en Boletaria, logs 20261208-013319). Por que es seguro:
//  - m_compute_pipelines nunca borra una entrada mientras vive la cache (solo emplace/try_emplace; el destructor la
//    destruye entera) y cada Pipeline vive en un unique_ptr: id -> Pipeline* no cambia una vez publicado.
//  - El indice de aqui es de solo insercion, escrito bajo el cerrojo de la cache (un escritor a la vez) y leido sin
//    cerrojo: el valor se publica antes que la clave (release / acquire); al crecer se publica una tabla nueva entera
//    y las viejas no se liberan hasta el destructor (un lector que aun las recorre nunca lee memoria liberada).
//  - El acierto con cerrojo hacia ademas PromoteOptimized(): el atajo solo se toma cuando esa llamada no haria nada
//    (ninguna compilacion optimizada terminada sin promover), asi el comportamiento de un solo hilo es identico.
//
// Modos: 0 (por defecto) apagado, identico a antes. 1 encendido. 2 verificacion: hace las dos busquedas (sin y con
// cerrojo), usa siempre la del cerrojo y cuenta las diferencias ("[cache-mt] ... DIFERENCIAS n", debe ser 0).
// Apagado por defecto: con un solo hilo de render ahorra poco (un cerrojo sin contencion y un find por busqueda);
// lo que permite es la fase 2 (grabar dispatches/draws desde varios hilos sin el cerrojo global en los aciertos).
#include <atomic>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <memory>
#include <vector>

namespace CacheMt {

[[nodiscard]] inline int Mode() {
	static const int mode = [] {
		const char* v = std::getenv("KYTY_CACHE_MT");
		int         m = v != nullptr ? std::atoi(v) : 0;
		if (m != 1 && m != 2) m = 0;
		// (ESCENA NATIVA, KYTY_ESCENA_NATIVA=2/3: el hilo del juego resuelve buferes/texturas/samplers con los aciertos *Mt)
		if (const char* esc = std::getenv("KYTY_ESCENA_NATIVA"); m == 0 && esc != nullptr && (esc[0] == '2' || esc[0] == '3')) m = 1;
		if (const char* mt = std::getenv("KYTY_MT"); m == 0 && v == nullptr && mt != nullptr && mt[0] == '1' && mt[1] == '\0') m = 1; // (16/12) KYTY_MT=1 publica por si solo lo que leen los hilos T // [MT-EJECUTA]
		if (m != 0) {
			std::printf("[cache-mt] KYTY_CACHE_MT=%d (%s)\n", m,
			            m == 1 ? "aciertos sin cerrojo: pipelines de compute y graficos, buferes (FindBufferMt), texturas (FindImageMt)"
			                   : "verificacion: busqueda sin cerrojo comparada con la del cerrojo");
			std::fflush(stdout);
		}
		return m;
	}();
	return mode;
}

// Indice de solo insercion clave (uint64) -> T*. Insert: un solo escritor a la vez (bajo el cerrojo del dueno).
// Find: cualquier hilo, sin cerrojo. Nunca borra.
template <typename T>
class InsertOnlyIndex {
public:
	InsertOnlyIndex() { Publish(NewTable(1024)); }
	InsertOnlyIndex(const InsertOnlyIndex&)            = delete;
	InsertOnlyIndex& operator=(const InsertOnlyIndex&) = delete;

	[[nodiscard]] T* Find(uint64_t key) const {
		const Table* t = m_current.load(std::memory_order_acquire);
		const uint64_t k = Encode(key);
		for (size_t i = Hash(k) & t->mask, n = 0; n <= t->mask; i = (i + 1) & t->mask, n++) {
			const uint64_t stored = t->keys[i].load(std::memory_order_acquire);
			if (stored == k) return t->values[i].load(std::memory_order_acquire);
			if (stored == 0) return nullptr;
		}
		return nullptr;
	}

	// Bajo el cerrojo del dueno. Una clave ya presente conserva su valor (el mapa del dueno tampoco lo cambia).
	void Insert(uint64_t key, T* value) {
		if (value == nullptr) return;
		Table* t = m_current.load(std::memory_order_relaxed);
		if ((m_count + 1) * 2 > t->mask + 1) {
			Table* grown = NewTable((t->mask + 1) * 2);
			for (size_t i = 0; i <= t->mask; i++) {
				const uint64_t k = t->keys[i].load(std::memory_order_relaxed);
				if (k != 0) Put(*grown, k, t->values[i].load(std::memory_order_relaxed));
			}
			Publish(grown); // (la vieja queda en m_tables: un lector puede seguir en ella)
			t = grown;
		}
		if (Put(*t, Encode(key), value)) m_count++;
	}

	[[nodiscard]] size_t Count() const { return m_count; }

private:
	struct Table {
		size_t                                    mask = 0;
		std::unique_ptr<std::atomic<uint64_t>[]> keys;
		std::unique_ptr<std::atomic<T*>[]>        values;
	};

	// (0 marca un hueco libre: la clave se guarda con el bit alto invertido y 1 sumado si diera 0.)
	static uint64_t Encode(uint64_t key) {
		const uint64_t k = key ^ 0x8000000000000000ull;
		return k != 0 ? k : 1;
	}
	static size_t Hash(uint64_t k) {
		k ^= k >> 33u;
		k *= 0xff51afd7ed558ccdull;
		k ^= k >> 33u;
		return static_cast<size_t>(k);
	}
	Table* NewTable(size_t capacity) {
		auto t    = std::make_unique<Table>();
		t->mask   = capacity - 1;
		t->keys   = std::make_unique<std::atomic<uint64_t>[]>(capacity);
		t->values = std::make_unique<std::atomic<T*>[]>(capacity);
		for (size_t i = 0; i < capacity; i++) {
			t->keys[i].store(0, std::memory_order_relaxed);
			t->values[i].store(nullptr, std::memory_order_relaxed);
		}
		m_tables.push_back(std::move(t));
		return m_tables.back().get();
	}
	void Publish(Table* t) { m_current.store(t, std::memory_order_release); }
	// El valor antes que la clave: quien ve la clave (acquire) ve el valor.
	static bool Put(Table& t, uint64_t k, T* value) {
		for (size_t i = Hash(k) & t.mask;; i = (i + 1) & t.mask) {
			const uint64_t stored = t.keys[i].load(std::memory_order_relaxed);
			if (stored == k) return false;
			if (stored == 0) {
				t.values[i].store(value, std::memory_order_release);
				t.keys[i].store(k, std::memory_order_release);
				return true;
			}
		}
	}

	std::atomic<Table*>                 m_current {nullptr};
	std::vector<std::unique_ptr<Table>> m_tables; // (todas las publicadas; solo el escritor la toca)
	size_t                              m_count = 0;
};

// Par (a, b) de un escritor a la vez (bajo el cerrojo del dueno) leido sin cerrojo desde cualquier hilo: contador de
// secuencia (impar mientras se escribe); el lector no reintenta: si el par cambio mientras lo leia, falla (el que
// llama lo resuelve por el camino con cerrojo). Todo atomico (sin carreras de datos para ThreadSanitizer).
class SeqPair {
public:
	void Store(uint64_t a, uint64_t b) {
		const uint32_t s = m_seq.load(std::memory_order_relaxed);
		m_seq.store(s + 1, std::memory_order_relaxed);
		m_a.store(a, std::memory_order_release); // (release: quien lee el valor nuevo ve la secuencia impar)
		m_b.store(b, std::memory_order_release);
		m_seq.store(s + 2, std::memory_order_release);
	}
	[[nodiscard]] bool Load(uint64_t& a, uint64_t& b) const {
		const uint32_t s = m_seq.load(std::memory_order_acquire);
		if ((s & 1u) != 0) return false;
		a = m_a.load(std::memory_order_acquire);
		b = m_b.load(std::memory_order_acquire);
		return m_seq.load(std::memory_order_acquire) == s;
	}

private:
	std::atomic<uint32_t> m_seq {0};
	std::atomic<uint64_t> m_a {0}, m_b {0};
};

// (texturas) Epoca extra de la cache de imagenes: cambios de identidad que no pasan por RegisterImage/UnregisterImage
// (estos ya suben TextureCache::m_resolution_epoch). Hoy: una imagen con memoria compartida que se vuelve "mala"
// (Image::MemAliasBeforeUse, cualquier hilo; FindImage la libera en su proxima busqueda: rt-alias-mem-mala).
inline std::atomic<uint64_t> g_image_extra_epoch {0};

// Que cache cuenta cada linea [cache-mt].
enum Kind : int { ComputePipelines = 0, GraphicsPipelines = 1, Buffers = 2, Images = 3, Descriptors = 4, KindCount = 5 };
inline const char* KindName(int k) {
	static const char* const names[KindCount] = {"pipelines de compute", "pipelines graficos", "buferes", "texturas", "descriptores"};
	return names[k];
}

// Contadores por hilo y cache; cada hilo imprime los de una cache cada 2^18 busquedas suyas.
struct Stats {
	uint64_t fast = 0, locked = 0, checked = 0, diffs = 0;
};
inline thread_local Stats t_stats[KindCount];
inline std::atomic<uint64_t> g_diffs {0};

inline void Note(bool fast, int kind = ComputePipelines) {
	auto& s = t_stats[kind];
	(fast ? s.fast : s.locked)++;
	if (((s.fast + s.locked) & ((1u << 18u) - 1u)) != 0) return;
	const double total = static_cast<double>(s.fast + s.locked);
	std::printf("[cache-mt] %s: %llu busquedas, sin cerrojo %.1f %%, con cerrojo %llu | "
	            "verificadas %llu, DIFERENCIAS %llu (todas %llu)\n",
	            KindName(kind), static_cast<unsigned long long>(s.fast + s.locked),
	            100.0 * static_cast<double>(s.fast) / total, static_cast<unsigned long long>(s.locked),
	            static_cast<unsigned long long>(s.checked), static_cast<unsigned long long>(s.diffs),
	            static_cast<unsigned long long>(g_diffs.load(std::memory_order_relaxed)));
	std::fflush(stdout);
}

// Modo 2: el resultado sin cerrojo (`fast`, null = no estaba) frente al del cerrojo (`locked`). Un acierto sin cerrojo
// debe ser exactamente el puntero que devuelve el camino con cerrojo; un fallo sin cerrojo no es diferencia.
inline void Check(const void* fast, const void* locked, int kind = ComputePipelines) {
	auto& s = t_stats[kind];
	s.checked++;
	if (fast != nullptr && fast != locked) {
		s.diffs++;
		if (g_diffs.fetch_add(1, std::memory_order_relaxed) < 8)
			std::printf("[cache-mt] DIFERENCIA (%s): sin cerrojo %p, con cerrojo %p\n", KindName(kind), fast, locked);
	}
}

} // namespace CacheMt
