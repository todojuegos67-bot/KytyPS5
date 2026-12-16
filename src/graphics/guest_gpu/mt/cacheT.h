#ifndef EMULATOR_SRC_GRAPHICS_GUEST_GPU_MT_CACHET_H_
#define EMULATOR_SRC_GRAPHICS_GUEST_GPU_MT_CACHET_H_
// (int-weave-t, docs §40) Cache compartida entre la serie y los hilos T con UNA sola ruta de resolucion, templada por
// politica (Politica::Serie / Politica::T). Idea del fork DSW (workers por la misma ruta que la serie + safepoints + EBR),
// reimplementada sin su codigo. Generica: el emulador la instancia con la clave/valor de su cache (texturas: desc + id;
// buferes: rango + id) y tests/CacheTSim.cpp la usa tal cual.
//
// Reglas:
//  - Lectura (las dos politicas): sin cerrojo, dentro de una seccion Ebr (Entra/Sale por draw). Tabla de huecos atomicos
//    (direccionamiento abierto, lapidas al borrar): un lector nunca ve un nodo a medio escribir (se publica con release).
//  - CREAR (fallo): los dos pueden. Un solo escritor estructural a la vez (cerrojo `m_escritura`): la serie lo toma
//    siempre (las secciones de escritura son cortas: un nodo); un T solo con try_lock: si esta ocupado, HUECO (la draw la
//    graba la serie). Asi T crea el mismo objeto que crearia la serie (la funcion `crea` es la MISMA) en vez de exigir que
//    la serie lo haya publicado antes.
//  - BORRAR / LIBERAR: solo la serie (invalidaciones en orden): lapida + Ebr::Retira (nunca se libera en el acto).
//  - REHACER (el contenido cambio: version nueva): solo la serie. En su sitio solo con Safepoint (Para <= 50 us); si Para
//    no lo consigue, nodo nuevo + Retira del viejo (sin parar a nadie). Nunca bloquea mas de 50 us.
//  - CRECER la tabla: la serie, con Safepoint (libera la vieja en el acto) o, si Para no lo consigue, Retira de la vieja.
//    Un T con la tabla casi llena no inserta: HUECO.
//  - Toda draw de T guarda (nodo, version) de cada recurso; la serie, en orden, la PREVALIDA (mismo nodo en la cache y
//    version actual). Si no, la draw (y su segmento) vuelve a la serie.
#include "graphics/guest_gpu/mt/safepoint.h"

#include <atomic>
#include <cstdint>
#include <cstring>
#include <vector>

namespace Libs::Graphics::Mt::CacheT {

enum class Politica : uint8_t { Serie, T };
enum class Res : uint8_t { Acierto, Creado, Hueco, Privado };

inline constexpr uint64_t VivoMagia   = 0x5afe5afe5afe5afeull;
inline constexpr uint64_t MuertoMagia = 0xdeaddeaddeaddeadull;

// Controles de la simulacion (errores a proposito). Apagados en el emulador.
struct Controles {
	bool rehacer_sin_parar = false; // reescribe el nodo en su sitio sin Safepoint
	bool crecer_sin_parar  = false; // libera la tabla vieja en el acto sin Safepoint
};

// V: valor copiable (en el emulador: id de imagen/bufer + desc). `version`: la del contenido con que se creo/rehizo.
template <class K, class V>
struct Nodo {
	uint64_t magia = VivoMagia;
	K        clave {};
	V        valor {};
	uint64_t version = 0;
	uint64_t serial  = 0; // unico por nodo y por rehacer (ABA: un nodo nuevo en la misma direccion no se confunde)
};

template <class K, class V, class Hash>
class Cache {
public:
	using N = Nodo<K, V>;
	struct Tabla {
		uint64_t              magia = VivoMagia;
		uint32_t              cap   = 0;
		uint32_t              usados = 0; // (solo el escritor)
		std::atomic<N*>*      h     = nullptr;
		explicit Tabla(uint32_t c): cap(c), h(new std::atomic<N*>[c]) {
			for (uint32_t i = 0; i < c; ++i) h[i].store(nullptr, std::memory_order_relaxed);
		}
		~Tabla() {
			magia = MuertoMagia;
			delete[] h;
		}
	};
	struct Resultado {
		Res      res     = Res::Hueco;
		N*       nodo    = nullptr;
		uint64_t version = 0;
		uint64_t serial  = 0;
		V        valor {};
	};

	Cache(Safepoint::Ebr& ebr, uint32_t cap, uint32_t serie_id, Controles c = {}): m_ebr(ebr), m_serie(serie_id), m_c(c) {
		m_tabla.store(new Tabla(cap), std::memory_order_release);
	}
	~Cache() {
		Tabla* t = m_tabla.load(std::memory_order_acquire);
		for (uint32_t i = 0; i < t->cap; ++i) {
			N* n = t->h[i].load(std::memory_order_relaxed);
			if (n != nullptr && n != Lapida()) BorraNodo(n);
		}
		delete t;
	}

	// Dentro de una seccion. Lectura pura.
	[[nodiscard]] N* Busca(const K& k) const noexcept {
		const Tabla* t = m_tabla.load(std::memory_order_acquire);
		const uint32_t m = t->cap - 1;
		for (uint32_t i = static_cast<uint32_t>(Hash {}(k)) & m, n = 0; n < t->cap; i = (i + 1) & m, ++n) {
			N* p = t->h[i].load(std::memory_order_acquire);
			if (p == nullptr) return nullptr;
			if (p != Lapida() && p->clave == k) return p;
		}
		return nullptr;
	}

	// LA ruta (las dos politicas). `crea(k, version)` -> V: la misma funcion para la serie y para T. `version`: la del
	// contenido de k vista ahora (la serie: la de su orden; T: la que lee al grabar; la prevalidacion de la serie la compara).
	// La serie nunca espera mas de TopeNs en total (cerrojo + Safepoint): si no lo consigue, usa un nodo PRIVADO (correcto
	// para esta draw, sin entrar en la cache) y deja la clave pendiente de borrar (los T que la tengan no pasan la prevalidacion).
	template <Politica P, class Crea>
	[[nodiscard]] Resultado Resuelve(const K& k, uint64_t version, Crea&& crea) {
		Resultado r;
		uint64_t  t0 = 0;
		if constexpr (P == Politica::Serie) {
			t0 = Safepoint::AhoraNs(), m_espera = 0;
			if (!m_pend.empty()) (void)Vacia(t0);
			if (Pendiente(k)) return Privado(k, version, crea);
		}
		if (N* n = Busca(k); n != nullptr) {
			if constexpr (P == Politica::T) {
				Copia(r, Res::Acierto, n);
				return r;
			} else {
				if (n->version == version) {
					Copia(r, Res::Acierto, n);
					return r;
				}
				return Rehace(n, k, version, crea, t0);
			}
		}
		// Se crea FUERA del cerrojo (en el emulador crear una imagen o un bufer puede tardar): el cerrojo solo cubre insertar.
		N* nuevo = Nuevo(k, version, crea);
		if constexpr (P == Politica::T) {
			if (!m_escritura.try_lock()) { // hueco: otro escribe (nadie mas vio `nuevo`)
				BorraNodo(nuevo);
				return r;
			}
		} else {
			if (!Cierra(t0)) { // (sin esperar mas: la draw usa su nodo privado)
				Copia(r, Res::Privado, nuevo);
				r.nodo = nullptr;
				BorraNodo(nuevo);
				++privados;
				return r;
			}
		}
		if (N* n = Busca(k); n != nullptr) { // otro lo creo entre medias: se usa el suyo
			m_escritura.unlock();
			BorraNodo(nuevo);
			if constexpr (P == Politica::Serie)
				if (n->version != version) return Rehace(n, k, version, crea, t0);
			Copia(r, Res::Acierto, n);
			return r;
		}
		Tabla* t = m_tabla.load(std::memory_order_acquire);
		if (t->usados + 1 > t->cap / 4 * 3) {
			if constexpr (P == Politica::T) {
				m_escritura.unlock();
				BorraNodo(nuevo);
				return r; // hueco: la serie crece la tabla
			} else {
				t = Crece(t, t0);
			}
		}
		Inserta(t, nuevo);
		m_escritura.unlock();
		Copia(r, Res::Creado, nuevo);
		return r;
	}

	// Serie: prevalida lo que grabo T (mismo nodo -serial- en la cache, version actual, clave no pendiente).
	[[nodiscard]] bool Prevalida(const K& k, uint64_t serial_grabado, uint64_t version_grabada, uint64_t version_actual) const noexcept {
		if (Pendiente(k)) return false;
		const N* n = Busca(k);
		return n != nullptr && n->serial == serial_grabado && n->version == version_actual && version_grabada == version_actual;
	}

	// Serie: invalidacion (el recurso deja de existir). Nunca se libera en el acto; sin el cerrojo en TopeNs: pendiente.
	void Borra(const K& k) {
		const uint64_t t0 = Safepoint::AhoraNs();
		m_espera          = 0;
		if (!Cierra(t0)) {
			if (!Pendiente(k)) m_pend.push_back(k);
			++borrados_pendientes;
			return;
		}
		BorraCerrado(k);
		VaciaCerrado();
		m_escritura.unlock();
	}

	// Serie: rehace la tabla (mismo tamano, sin lapidas). Estructural: Safepoint o EBR de la vieja, como Crece.
	void Rehace() {
		const uint64_t t0 = Safepoint::AhoraNs();
		m_espera          = 0;
		if (!Cierra(t0)) return; // (se intentara en la siguiente)
		Tabla* t = m_tabla.load(std::memory_order_acquire);
		(void)Crece(t, t0, 1);
		m_escritura.unlock();
	}

	// Estadisticas (serie).
	uint64_t paradas_ok = 0, paradas_fallidas = 0, espera_ns = 0, espera_max_ns = 0, crecidas = 0, rehechos_sitio = 0,
	         rehechos_nuevo = 0, privados = 0, borrados_pendientes = 0, cerrojo_fallido = 0, bloqueo_max_ns = 0, quitado_ns = 0;

private:
	struct Spin {
		std::atomic<bool> f {false};
		void              lock() noexcept {
            for (;;) {
                if (!f.exchange(true, std::memory_order_acquire)) return;
                while (f.load(std::memory_order_relaxed)) {}
            }
		}
		[[nodiscard]] bool try_lock() noexcept { return !f.load(std::memory_order_relaxed) && !f.exchange(true, std::memory_order_acquire); }
		void unlock() noexcept { f.store(false, std::memory_order_release); }
	};
	static N* Lapida() noexcept { return reinterpret_cast<N*>(uintptr_t {1}); }
	static void BorraNodo(void* p) {
		auto* n  = static_cast<N*>(p);
		n->magia = MuertoMagia;
		delete n;
	}
	static void BorraTabla(void* p) { delete static_cast<Tabla*>(p); }

	void Inserta(Tabla* t, N* n) {
		const uint32_t m = t->cap - 1;
		for (uint32_t i = static_cast<uint32_t>(Hash {}(n->clave)) & m;; i = (i + 1) & m) {
			N* p = t->h[i].load(std::memory_order_relaxed);
			if (p == nullptr || p == Lapida()) {
				if (p == nullptr) ++t->usados;
				t->h[i].store(n, std::memory_order_seq_cst); // (publica el nodo entero)
				return;
			}
		}
	}
	// Serie: el cerrojo. Cuenta solo la ESPERA (no el trabajo propio ni el tiempo que el SO quita al hilo) contra TopeNs por
	// operacion (m_espera, desde el principio de la operacion de la serie).
	bool Cierra(uint64_t /*t0*/) {
		if (m_escritura.try_lock()) return true;
		for (uint64_t prev = Safepoint::AhoraNs();;) {
			if (m_escritura.try_lock()) return Anota(), true;
			const uint64_t t1 = Safepoint::AhoraNs();
			const uint64_t d  = t1 - prev;
			prev              = t1;
			if (d > 10000) quitado_ns += d;
			else m_espera += d;
			if (m_espera >= Safepoint::TopeNs) {
				++cerrojo_fallido;
				Anota();
				return false;
			}
		}
	}
	void Anota() noexcept { bloqueo_max_ns = m_espera > bloqueo_max_ns ? m_espera : bloqueo_max_ns; }
	// Serie: Safepoint con lo que quede de TopeNs de espera.
	bool Para(uint64_t /*t0*/) {
		uint64_t   e = 0, q = 0;
		const bool ok = m_espera < Safepoint::TopeNs && m_ebr.Para(m_serie, Safepoint::TopeNs - m_espera, &e, &q);
		m_espera += e, quitado_ns += q;
		espera_ns += e, espera_max_ns = e > espera_max_ns ? e : espera_max_ns;
		++(ok ? paradas_ok : paradas_fallidas);
		Anota();
		return ok;
	}
	[[nodiscard]] bool Pendiente(const K& k) const noexcept {
		for (const auto& p: m_pend)
			if (p == k) return true;
		return false;
	}
	bool Vacia(uint64_t t0) {
		if (!Cierra(t0)) return false;
		VaciaCerrado();
		m_escritura.unlock();
		return true;
	}
	void VaciaCerrado() {
		for (const auto& k: m_pend) BorraCerrado(k);
		m_pend.clear();
	}
	void BorraCerrado(const K& k) {
		Tabla* t = m_tabla.load(std::memory_order_acquire);
		const uint32_t m = t->cap - 1;
		for (uint32_t i = static_cast<uint32_t>(Hash {}(k)) & m, n = 0; n < t->cap; i = (i + 1) & m, ++n) {
			N* p = t->h[i].load(std::memory_order_acquire);
			if (p == nullptr) return;
			if (p != Lapida() && p->clave == k) {
				t->h[i].store(Lapida(), std::memory_order_seq_cst);
				m_ebr.Retira(p, &BorraNodo);
				return;
			}
		}
	}
	template <class Crea>
	N* Nuevo(const K& k, uint64_t version, Crea& crea) {
		N* n       = new N;
		n->clave   = k;
		n->valor   = crea(k, version);
		n->version = version;
		n->serial  = m_serial.fetch_add(1, std::memory_order_relaxed) + 1;
		return n;
	}
	static void Copia(Resultado& r, Res res, const N* n) {
		r.res = res, r.nodo = const_cast<N*>(n), r.version = n->version, r.serial = n->serial, r.valor = n->valor;
	}
	template <class Crea>
	Resultado Privado(const K& k, uint64_t version, Crea& crea) {
		Resultado r;
		N*        n = Nuevo(k, version, crea);
		Copia(r, Res::Privado, n);
		r.nodo = nullptr;
		BorraNodo(n);
		++privados;
		return r;
	}
	// (con m_escritura) Tabla del doble, sin lapidas. La vieja: libre en el acto si el Safepoint lo consigue; si no, EBR.
	Tabla* Crece(Tabla* vieja, uint64_t t0, uint32_t factor = 2) {
		auto* nueva = new Tabla(vieja->cap * factor);
		for (uint32_t i = 0; i < vieja->cap; ++i) {
			N* p = vieja->h[i].load(std::memory_order_relaxed);
			if (p != nullptr && p != Lapida()) Inserta(nueva, p);
		}
		m_tabla.store(nueva, std::memory_order_seq_cst);
		++crecidas;
		if (m_c.crecer_sin_parar) {
			delete vieja;
		} else if (Para(t0)) { // nadie dentro: nadie puede tener la vieja
			delete vieja;
			m_ebr.Sigue();
		} else {
			m_ebr.Retira(vieja, &BorraTabla);
		}
		return nueva;
	}
	// Serie: el contenido de k cambio (version). En su sitio con Safepoint; si no, nodo nuevo y el viejo retirado; sin el
	// cerrojo a tiempo: nodo privado y la clave pendiente de borrar.
	template <class Crea>
	Resultado Rehace(N* n, const K& k, uint64_t version, Crea& crea, uint64_t t0) {
		Resultado r;
		if (!Cierra(t0)) {
			m_pend.push_back(k);
			return Privado(k, version, crea);
		}
		if (m_c.rehacer_sin_parar || Para(t0)) {
			n->valor   = crea(k, version);
			n->version = version;
			n->serial  = m_serial.fetch_add(1, std::memory_order_relaxed) + 1;
			if (!m_c.rehacer_sin_parar) m_ebr.Sigue();
			m_escritura.unlock();
			++rehechos_sitio;
			Copia(r, Res::Creado, n);
			return r;
		}
		N*     nuevo = Nuevo(k, version, crea);
		Tabla* t     = m_tabla.load(std::memory_order_acquire);
		const uint32_t m = t->cap - 1;
		for (uint32_t i = static_cast<uint32_t>(Hash {}(k)) & m;; i = (i + 1) & m)
			if (t->h[i].load(std::memory_order_relaxed) == n) {
				t->h[i].store(nuevo, std::memory_order_seq_cst);
				break;
			}
		m_escritura.unlock();
		m_ebr.Retira(n, &BorraNodo);
		++rehechos_nuevo;
		Copia(r, Res::Creado, nuevo);
		return r;
	}

	Safepoint::Ebr&     m_ebr;
	uint32_t            m_serie;
	Controles           m_c;
	std::atomic<Tabla*> m_tabla {nullptr};
	std::atomic<uint64_t> m_serial {0};
	Spin                m_escritura;
	uint64_t            m_espera = 0; // (serie) espera de la operacion en curso (cerrojo + Safepoint)
	std::vector<K>      m_pend; // (solo la serie) claves pendientes de borrar
};

} // namespace Libs::Graphics::Mt::CacheT

#endif
