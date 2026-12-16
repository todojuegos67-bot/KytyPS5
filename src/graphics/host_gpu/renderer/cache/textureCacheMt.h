#pragma once
// (mh-texturas) Interfaz multihilo de la cache de texturas para el Kyty base multihilo (rama kyty-base-multihilo):
// varios hilos de traduccion consultan la cache a la vez; todo lo que crea recursos Vulkan, sube datos, cambia layouts,
// liga memoria dispersa o toca el LRU va a la fase serial de materializacion (hilo de render, en orden). Ver
// docs/MH-TEXTURAS.md.
//
// Regla que hace imposible usar una referencia de imagen vieja: un hilo de traduccion NUNCA recibe un ImageId ni un
// Image&; recibe un ImageTicket opaco (la peticion + las epocas que vio). Solo TextureCache::MaterializeImage (hilo de
// render, fuera de un traductor) lo convierte en ImageId, y solo usa el atajo si la epoca de imagenes
// (ImageMtEpoch), la del mapeo (GpuResourceManager::MappingEpoch) y la de metadatos (MetaEpoch) siguen igual y el
// acierto sigue valido bajo m_lock; si cualquiera cambio, se resuelve de cero con FindImage (lo mismo que un solo hilo).
#include <atomic>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <memory>
#include <unordered_map>
#include <utility>
#include <vector>

namespace TexMt {

// Hilo de traduccion: lo marca el orquestador al arrancar cada traductor (ScopedTranslator). El hilo de render que
// materializa no lo lleva.
inline thread_local bool t_translator = false;

[[nodiscard]] inline bool IsTranslator() noexcept { return t_translator; }

struct ScopedTranslator {
	bool prev;
	ScopedTranslator() noexcept: prev(t_translator) { t_translator = true; }
	~ScopedTranslator() { t_translator = prev; }
	ScopedTranslator(const ScopedTranslator&)            = delete;
	ScopedTranslator& operator=(const ScopedTranslator&) = delete;
};

// Un traductor que llega a un camino que modifica la cache es un error de diseno, no un caso a tolerar: se para ahi
// (en vez de saltarse el trabajo en silencio, que es lo que haria un "if (IsGpuThread())" y daria texturas negras).
inline void ForbidOnTranslator(const char* where) {
	if (!t_translator) return;
	std::printf("[mh-texturas] FATAL: %s desde un hilo de traduccion (solo en la materializacion)\n", where);
	std::fflush(stdout);
	std::abort();
}

// ================================================================================================================
// (paso 4, docs/MH-TEXTURAS.md "Vista de solo lectura para grabar") Lo que un traductor necesita para GRABAR una draw
// con una imagen acertada: la VkImageView, el layout esperado y lo minimo para descriptores y render targets. Generico
// (sin tipos de Kyty): la simulacion (tests/TexMtSim.cpp) ejerce este mismo codigo.
//
// Interruptor: KYTY_MT=1 (y KYTY_CACHE_MT != 0, lo mira la cache). Con KYTY_MT=0 no se publica nada, no se abre ninguna
// seccion y ningun borrado espera: el comportamiento actual no cambia.
[[nodiscard]] inline bool VistasMtOn() {
	static const bool on = [] {
		const char* v = std::getenv("KYTY_MT");
		return v != nullptr && std::atoi(v) == 1;
	}();
	return on;
}

// --------------------------------------------------------------------------------------- EBR por trozo (Seccion)
// El mismo protocolo que BcMh::ReadSection (local/buffercache-mh.h), pero la seccion pertenece al TROZO y no al hilo:
// la abre el traductor antes de su primera busqueda y la cierra el orquestador cuando el trozo ya se materializo y unio
// (el trozo sobrevive a la llamada del traductor, que sigue con otro). Mientras este abierta, ninguna imagen cuya vista
// pudo verse en la TablaVistas se destruye (TextureCache::EraseRetired la deja para la siguiente pasada).
//   Escritor: quita la vista de la tabla (Quitar) -> Retirar(): fetch_add seq_cst -> marca.
//   Lector:   e = g_epoca (seq_cst); ranura = e (seq_cst); recarga g_epoca y repite si cambio.
//   Liberable(marca) <=> ninguna ranura con 0 < e < marca (lectura seq_cst). Prueba: como en BcMh (buffercache-mh.h).
inline constexpr uint32_t MaxSecciones = 512; // trozos vivos a la vez; sin ranura -> la seccion no vale (sin vistas)
struct alignas(64) RanuraSeccion {
	std::atomic<uint64_t> epoca {0}; // 0 = libre o fuera de seccion
	std::atomic<bool>     tomada {false};
};
inline RanuraSeccion                       g_secciones[MaxSecciones];
alignas(64) inline std::atomic<uint64_t>   g_epoca {1};
alignas(64) inline std::atomic<uint64_t>   g_abiertas {0}; // secciones abiertas (atajo: 0 -> todo liberable)
inline std::atomic<uint32_t>               g_pista {0};

class Seccion {
public:
	Seccion() = default;
	// Abre una seccion (cualquier hilo). ok() false si no quedan ranuras: tratar como "sin vista" (corte).
	[[nodiscard]] static Seccion Abrir() {
		Seccion        s;
		const uint32_t base = g_pista.fetch_add(1, std::memory_order_relaxed);
		for (uint32_t k = 0; k < MaxSecciones; ++k) {
			const uint32_t i        = (base + k) % MaxSecciones;
			bool           expected = false;
			if (!g_secciones[i].tomada.compare_exchange_strong(expected, true, std::memory_order_acq_rel)) continue;
			s.m_ranura = static_cast<int>(i);
			g_abiertas.fetch_add(1, std::memory_order_seq_cst);
			auto& r = g_secciones[i].epoca;
			for (;;) {
				const uint64_t e = g_epoca.load(std::memory_order_seq_cst);
				r.store(e, std::memory_order_seq_cst);
				if (g_epoca.load(std::memory_order_seq_cst) == e) break;
			}
			return s;
		}
		return s;
	}
	// Cierra (cualquier hilo: el orquestador tras unir el trozo). Idempotente.
	void Cerrar() noexcept {
		if (m_ranura < 0) return;
		g_secciones[m_ranura].epoca.store(0, std::memory_order_seq_cst);
		g_abiertas.fetch_sub(1, std::memory_order_seq_cst);
		g_secciones[m_ranura].tomada.store(false, std::memory_order_release);
		m_ranura = -1;
	}
	~Seccion() { Cerrar(); }
	Seccion(Seccion&& o) noexcept: m_ranura(std::exchange(o.m_ranura, -1)) {}
	Seccion& operator=(Seccion&& o) noexcept {
		if (this != &o) {
			Cerrar();
			m_ranura = std::exchange(o.m_ranura, -1);
		}
		return *this;
	}
	Seccion(const Seccion&)            = delete;
	Seccion& operator=(const Seccion&) = delete;
	[[nodiscard]] bool ok() const noexcept { return m_ranura >= 0; }

private:
	int m_ranura = -1;
};

// Escritor: llamar DESPUES de quitar las vistas de la tabla. Marca del borrado.
[[nodiscard]] inline uint64_t Retirar() { return g_epoca.fetch_add(1, std::memory_order_seq_cst) + 1; }
// Escritor, una vez por pasada: la epoca mas baja de una seccion abierta (UINT64_MAX: ninguna).
[[nodiscard]] inline uint64_t MinimoAbierto() {
	if (g_abiertas.load(std::memory_order_seq_cst) == 0) return UINT64_MAX;
	uint64_t m = UINT64_MAX;
	for (uint32_t i = 0; i < MaxSecciones; ++i) {
		const uint64_t e = g_secciones[i].epoca.load(std::memory_order_seq_cst);
		if (e != 0 && e < m) m = e;
	}
	return m;
}
[[nodiscard]] inline bool Liberable(uint64_t marca, uint64_t minimo_abierto) noexcept {
	return marca == 0 || minimo_abierto >= marca;
}

// --------------------------------------------------------------------------------------- Retirados con EBR
// (paso 5b.2b) Objetos que un traductor pudo ver (p. ej. las entradas de desc-mt) y que el escritor ya quito de donde se
// leen: cada uno con la marca de su retirada; se liberan cuando ninguna Seccion abierta antes de esa marca sigue abierta.
// `activo` false (KYTY_MT=0): marca 0, liberable siempre: lo mismo que liberar sin mirar secciones.
template <class P>
class Retirados {
public:
	explicit Retirados(bool activo): m_activo(activo) {}
	// Escritor: DESPUES de quitarlo de donde los lectores lo encuentran.
	void Retira(P p) { m_v.emplace_back(std::move(p), m_activo ? Retirar() : 0); }
	// Escritor: libera lo que ya no puede verse (y lo que `otro_ok` permita: otra regla de lectores que siga vigente).
	template <class F>
	void Recoge(F&& otro_ok) {
		if (m_v.empty() || !otro_ok()) return;
		const uint64_t minimo = m_activo ? MinimoAbierto() : UINT64_MAX;
		std::erase_if(m_v, [&](const std::pair<P, uint64_t>& e) {
			if (Liberable(e.second, minimo)) return true;
			++m_aplazados;
			return false;
		});
	}
	[[nodiscard]] size_t   size() const noexcept { return m_v.size(); }
	[[nodiscard]] uint64_t Aplazados() const noexcept { return m_aplazados; }

private:
	bool                              m_activo;
	std::vector<std::pair<P, uint64_t>> m_v;
	uint64_t                          m_aplazados = 0;
};

// --------------------------------------------------------------------------------------------- Vista (handle)
// Solo lectura. Valores crudos de Vulkan (VkImageView / VkImage / VkImageLayout / VkFormat) para no depender de
// vulkan.hpp aqui. `serial` = Image::serial (unico por objeto imagen).
struct VistaMt {
	uint64_t vista   = 0; // VkImageView
	uint64_t imagen  = 0; // VkImage
	uint64_t serial  = 0;
	uint32_t layout  = 0; // VkImageLayout esperado para este uso (prediccion: se compara en la materializacion)
	uint32_t formato = 0; // VkFormat de la vista
	uint32_t ancho = 0, alto = 0, capas = 0, muestras = 0;
	[[nodiscard]] bool operator==(const VistaMt& o) const noexcept {
		return vista == o.vista && imagen == o.imagen && serial == o.serial && layout == o.layout && formato == o.formato &&
		       ancho == o.ancho && alto == o.alto && capas == o.capas && muestras == o.muestras;
	}
};

// --------------------------------------------------------------------------------------------- TablaVistas
// (id empaquetado de la imagen, clave de la vista) -> VistaMt. Un escritor (hilo de render, bajo el cerrojo de la cache);
// lectores en cualquier hilo, sin cerrojo (secuencia por entrada, todo atomico: sin carreras para TSan). Direccionamiento
// abierto de capacidad fija; Quitar deja tumbas que Publicar reutiliza. Llena: Publicar no publica (el traductor corta).
// Una colision de clave solo puede dar la vista de OTRA vista viva: la materializacion compara la vista y la tira.
template <uint32_t Bits = 14>
class TablaVistas {
public:
	static constexpr uint32_t kCap = 1u << Bits, kSondeo = 64;
	static constexpr uint64_t kLibre = 0, kTumba = ~uint64_t {0};

	TablaVistas(): m_e(std::make_unique<Entrada[]>(kCap)) {}
	TablaVistas(const TablaVistas&)            = delete;
	TablaVistas& operator=(const TablaVistas&) = delete;

	// Escritor. `id` != 0 y != kTumba.
	bool Publicar(uint64_t id, uint64_t clave, const VistaMt& v) {
		if (id == kLibre || id == kTumba) return false;
		int64_t hueco = -1;
		for (uint32_t k = 0; k < kSondeo; ++k) {
			const uint32_t i = Pos(id, clave, k);
			const uint64_t a = m_e[i].a.load(std::memory_order_relaxed);
			if (a == id && m_e[i].b.load(std::memory_order_relaxed) == clave) {
				if (Igual(i, v)) return true; // (int-weave-c, §40: la misma vista ya publicada: sin escribir ni mover la secuencia) [MT-EJECUTA]
				Escribe(i, id, clave, v);
				return true;
			}
			if (a == kTumba && hueco < 0) hueco = i;
			if (a == kLibre) {
				if (hueco < 0) hueco = i;
				break;
			}
		}
		if (hueco < 0) return ++m_llena, false;
		Escribe(static_cast<uint32_t>(hueco), id, clave, v);
		m_de[id].push_back(static_cast<uint32_t>(hueco));
		return true;
	}
	// Cualquier hilo, sin cerrojo. Llamar dentro de una Seccion abierta: la vista dada vive hasta cerrarla.
	[[nodiscard]] bool Buscar(uint64_t id, uint64_t clave, VistaMt& out) const {
		if (id == kLibre || id == kTumba) return false;
		for (uint32_t k = 0; k < kSondeo; ++k) {
			const uint32_t i = Pos(id, clave, k);
			const Entrada& e = m_e[i];
			for (int intento = 0;; ++intento) {
				const uint32_t s = e.seq.load(std::memory_order_acquire);
				if ((s & 1u) != 0) {
					if (intento < 8) continue;
					return false; // (escritor a mitad: sin vista, corte)
				}
				const uint64_t a = e.a.load(std::memory_order_acquire);
				const uint64_t b = e.b.load(std::memory_order_acquire);
				VistaMt        v;
				v.vista   = e.p[0].load(std::memory_order_acquire);
				v.imagen  = e.p[1].load(std::memory_order_acquire);
				v.serial  = e.p[2].load(std::memory_order_acquire);
				const uint64_t p3 = e.p[3].load(std::memory_order_acquire);
				const uint64_t p4 = e.p[4].load(std::memory_order_acquire);
				const uint64_t p5 = e.p[5].load(std::memory_order_acquire);
				if (e.seq.load(std::memory_order_acquire) != s) {
					if (intento < 8) continue;
					return false;
				}
				if (a == kLibre) return false;
				if (a != id || b != clave) break; // (siguiente sondeo)
				v.layout   = static_cast<uint32_t>(p3);
				v.formato  = static_cast<uint32_t>(p3 >> 32u);
				v.ancho    = static_cast<uint32_t>(p4);
				v.alto     = static_cast<uint32_t>(p4 >> 32u);
				v.capas    = static_cast<uint32_t>(p5);
				v.muestras = static_cast<uint32_t>(p5 >> 32u);
				out        = v;
				return true;
			}
		}
		return false;
	}
	// Escritor: todas las vistas de `id` fuera de la tabla. Si habia alguna, devuelve la marca EBR (Retirar) y la guarda:
	// la imagen no se destruye hasta Liberable. 0: ninguna publicada.
	uint64_t Quitar(uint64_t id) {
		const auto it = m_de.find(id);
		if (it == m_de.end()) return 0;
		for (const uint32_t i: it->second)
			if (m_e[i].a.load(std::memory_order_relaxed) == id) Escribe(i, kTumba, 0, VistaMt {});
		m_de.erase(it);
		const uint64_t marca = Retirar();
		m_marcas[id]         = marca;
		return marca;
	}
	// Escritor: ¿se puede destruir ya la imagen `id` (y sus vistas)? `minimo_abierto`: MinimoAbierto() leido DESPUES de
	// la marca que se compara; por eso, si aun quedaba algo publicado, se quita ahora y se aplaza a la siguiente pasada.
	[[nodiscard]] bool Destruible(uint64_t id, uint64_t minimo_abierto) {
		if (Quitar(id) != 0) return ++m_aplazados, false;
		const auto it = m_marcas.find(id);
		if (it == m_marcas.end()) return true;
		if (!Liberable(it->second, minimo_abierto)) return ++m_aplazados, false;
		m_marcas.erase(it);
		return true;
	}
	[[nodiscard]] uint64_t Aplazados() const noexcept { return m_aplazados; }
	[[nodiscard]] uint64_t Llena() const noexcept { return m_llena; }
	[[nodiscard]] bool     HayMarcas() const noexcept { return !m_marcas.empty(); }

private:
	struct Entrada {
		std::atomic<uint32_t> seq {0};
		std::atomic<uint64_t> a {kLibre}, b {0};
		std::atomic<uint64_t> p[6] {};
	};
	[[nodiscard]] static uint32_t Pos(uint64_t id, uint64_t clave, uint32_t k) noexcept {
		uint64_t h = id * 0x9E3779B97F4A7C15ull ^ (clave + 0x632BE59BD9B4E019ull + (id << 6u) + (id >> 2u));
		h ^= h >> 31u;
		h *= 0xBF58476D1CE4E5B9ull;
		h ^= h >> 29u;
		return static_cast<uint32_t>((h + k) & (kCap - 1));
	}
	// (int-weave-c) Escritor: el contenido de la entrada i (solo el escritor la cambia: lecturas relajadas) es v. [MT-EJECUTA]
	[[nodiscard]] bool Igual(uint32_t i, const VistaMt& v) const noexcept { // [MT-EJECUTA]
		const Entrada& e = m_e[i]; // [MT-EJECUTA]
		return e.p[0].load(std::memory_order_relaxed) == v.vista && e.p[1].load(std::memory_order_relaxed) == v.imagen && // [MT-EJECUTA]
		       e.p[2].load(std::memory_order_relaxed) == v.serial && // [MT-EJECUTA]
		       e.p[3].load(std::memory_order_relaxed) == (uint64_t {v.layout} | (uint64_t {v.formato} << 32u)) && // [MT-EJECUTA]
		       e.p[4].load(std::memory_order_relaxed) == (uint64_t {v.ancho} | (uint64_t {v.alto} << 32u)) && // [MT-EJECUTA]
		       e.p[5].load(std::memory_order_relaxed) == (uint64_t {v.capas} | (uint64_t {v.muestras} << 32u)); // [MT-EJECUTA]
	} // [MT-EJECUTA]
	void Escribe(uint32_t i, uint64_t a, uint64_t b, const VistaMt& v) {
		Entrada&       e = m_e[i];
		const uint32_t s = e.seq.load(std::memory_order_relaxed);
		e.seq.store(s + 1, std::memory_order_relaxed);
		std::atomic_thread_fence(std::memory_order_release);
		e.a.store(a, std::memory_order_release);
		e.b.store(b, std::memory_order_release);
		e.p[0].store(v.vista, std::memory_order_release);
		e.p[1].store(v.imagen, std::memory_order_release);
		e.p[2].store(v.serial, std::memory_order_release);
		e.p[3].store(uint64_t {v.layout} | (uint64_t {v.formato} << 32u), std::memory_order_release);
		e.p[4].store(uint64_t {v.ancho} | (uint64_t {v.alto} << 32u), std::memory_order_release);
		e.p[5].store(uint64_t {v.capas} | (uint64_t {v.muestras} << 32u), std::memory_order_release);
		e.seq.store(s + 2, std::memory_order_release);
	}

	std::unique_ptr<Entrada[]>                          m_e;
	std::unordered_map<uint64_t, std::vector<uint32_t>> m_de;     // (escritor) id -> entradas
	std::unordered_map<uint64_t, uint64_t>              m_marcas; // (escritor) id -> marca EBR pendiente
	uint64_t                                            m_aplazados = 0, m_llena = 0;
};

// --------------------------------------------------------------------------------------- Plan de layouts del trozo
// Un traductor no cambia layouts. Cada uso de imagen pide un layout; el primero de cada imagen en el trozo queda como
// EFECTO "transicion previa" (la fase en orden emite la barrera en el primario, fuera del render pass, antes de ejecutar
// el secundario, desde el estado real que tenga entonces la imagen). Un uso posterior de la MISMA imagen en el trozo con
// OTRO layout necesitaria una barrera dentro del secundario: Requerir da false y el traductor corta en esa draw.
//
// (revision I1) El layout solo no basta: vkCmdExecuteCommands no sincroniza nada, y la serie pone una barrera tambien con
// el MISMO layout si cambia el acceso (adjunto escrito en un segmento y muestreado en el siguiente, en GENERAL o en un
// layout de solo lectura de profundidad). Cada efecto lleva tambien el ROL y el ACCESO (VkAccessFlags2 crudo) del uso
// de la imagen en el segmento; la union llama, antes de cada secundario y para cada efecto, al mismo Transit que la serie
// con ese layout y ese acceso, aunque el layout coincida (Transit decide la barrera como en la serie). El grabador fija
// el acceso del primer uso grabado (FijaAcceso) y corta si otro uso del segmento pide otro (ChocaAcceso: en serie habria
// una barrera dentro del secundario).
class PlanLayouts {
public:
	// Roles (los de Grabacion::Rol, mt/grabacion.h).
	static constexpr uint32_t RolNinguno = 0xFF;
	struct Efecto {
		uint64_t serial = 0; // imagen (Image::serial)
		uint32_t layout = 0; // layout que la fase en orden deja puesto antes del secundario
		size_t   elem   = 0; // primer elemento del trozo que lo usa
		uint32_t rol    = RolNinguno; // rol del uso en el segmento (RolNinguno: sin grabar aun)
		uint64_t acceso = 0;          // VkAccessFlags2 de ese uso (el de la serie)
	};
	[[nodiscard]] bool Requerir(uint64_t serial, uint32_t layout, size_t elem) {
		for (const auto& e: m_efectos)
			if (e.serial == serial) return e.layout == layout;
		m_efectos.push_back({serial, layout, elem});
		return true;
	}
	[[nodiscard]] const Efecto* Busca(uint64_t serial) const noexcept {
		for (const auto& e: m_efectos)
			if (e.serial == serial) return &e;
		return nullptr;
	}
	// ¿Ya hay un uso grabado de `serial` en el segmento con otro rol u otro acceso? (en serie: barrera entre los dos)
	[[nodiscard]] bool ChocaAcceso(uint64_t serial, uint32_t rol, uint64_t acceso) const noexcept {
		const Efecto* e = Busca(serial);
		return e != nullptr && e->rol != RolNinguno && (e->rol != rol || e->acceso != acceso);
	}
	// El primer uso grabado fija rol y acceso (los siguientes deben coincidir: ChocaAcceso antes).
	void FijaAcceso(uint64_t serial, uint32_t rol, uint64_t acceso) noexcept {
		for (auto& e: m_efectos)
			if (e.serial == serial && e.rol == RolNinguno) e.rol = rol, e.acceso = acceso;
	}
	// Al descartar lo grabado desde `elem` (MaterializarAciertos / corte): los efectos de esos elementos se van tambien.
	void DescartarDesde(size_t elem) {
		std::erase_if(m_efectos, [&](const Efecto& e) { return e.elem >= elem; });
	}
	[[nodiscard]] const std::vector<Efecto>& Efectos() const noexcept { return m_efectos; }
	void                                     Limpia() noexcept { m_efectos.clear(); }

private:
	std::vector<Efecto> m_efectos;
};

} // namespace TexMt
