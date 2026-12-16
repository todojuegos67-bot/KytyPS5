#ifndef EMULATOR_SRC_GRAPHICS_GUEST_GPU_MT_REPARTO_H_
#define EMULATOR_SRC_GRAPHICS_GUEST_GPU_MT_REPARTO_H_
// (kyty-base-multihilo, hitos 3 y 4 de 3c, docs §35) Reparto de la grabacion de una DCB entre varios hilos T y regla de
// "a tiempo" del hilo de render. Generico (sin tipos de Kyty): lo usa tests/RepartoSim.cpp tal cual.
//
// La pasada (Kyty.Foto, secuencial, una por DCB) hace las fotos y las agrupa en TRAMOS de draws seguidas (corta en
// dispatch, en el tope de draws por tramo y al acabar la DCB). Cada tramo cerrado se publica (Publica, release) y lo toma
// el primer hilo T libre (Toma); los tramos son disjuntos. El hilo T graba sus draws (uno o varios segmentos: una draw que
// no se graba parte el segmento) y escribe en cada foto si quedo grabada; luego Termina (release).
//
// Regla del hilo de render (hito 3): un tramo se usa SOLO si, cuando la serie llega a su PRIMERA draw, ya esta Hecho
// (todos sus segmentos cerrados y publicados por su hilo T). Reclama es la unica decision, atomica (CAS):
//   Hecho    -> Tomado (a tiempo: sus fotos ya son legibles, acquire);
//   Libre / EnCurso -> Tarde (la serie graba esas draws; el hilo T no lo empieza o, si ya esta, sus segmentos se sueltan).
// La serie nunca espera a T. Una draw de un tramo cuya primera draw la serie no vio con foto: Tarde.
// Orden: la serie reclama los tramos en su orden (indice creciente); un tramo Tomado no se vuelve a reclamar.
#include <atomic>
#include <cstddef>
#include <cstdint>
#include <cstring>
#include <vector>

namespace Libs::Graphics::Mt::Reparto {

enum Estado : uint8_t { Libre = 0, EnCurso = 1, Hecho = 2, Tomado = 3, Tarde = 4, Empalme = 5 };
// (int-weave, docs §39) Corte por prefijo y empalme tardio (idea del "weave" de DSW reimplementada aqui, sin su codigo):
//  - el hilo T cierra un SUBSEGMENTO cada `SubsegDraws` draws grabadas (ademas de en cada draw que no graba): cada
//    subsegmento se prevalida y ejecuta solo (todo o nada a su nivel); un fallo solo devuelve ese subsegmento.
//  - `Listas`: el hilo T publica (seq_cst) cuantas draws del tramo, desde su primera, estan YA en subsegmentos cerrados o
//    no grabadas. Fotos por debajo de `listas` no se vuelven a escribir.
//  - la serie, en la primera draw del tramo, si esta EnCurso espera como mucho `EsperaNs` (20 us) a que este Hecho; si
//    sigue EnCurso lo pasa a Empalme: el T sigue grabando y la serie usa cada subsegmento cuya primera draw este por
//    debajo de `listas` cuando llega a ella (empalme tardio). La serie publica su posicion (Pos) y el T deja el tramo en
//    cuanto la serie le adelanta (lo que grabase ya no se usaria).

inline constexpr uint32_t Ninguno     = UINT32_MAX;
inline constexpr uint32_t TopeTramos  = 8192; // por DCB (por encima: sin tramo, la serie graba)
inline constexpr uint32_t DrawsTramo  = 48;   // tope de draws por tramo (cuanto antes se cierra, antes puede estar a tiempo)
inline constexpr uint32_t SubsegDraws = 12;   // (§39) draws grabadas por subsegmento (KYTY_MT_SUBSEG, 1-48; 48 = como antes)
inline constexpr uint64_t EsperaNs    = 20000; // (§39) espera maxima de la serie en la primera draw de un tramo EnCurso

// KYTY_MT_HILOS: por defecto 2 con <= 12 hilos logicos, 3 con <= 16, 4 con mas.
[[nodiscard]] inline uint32_t HilosPorDefecto(uint32_t logicos) { return logicos <= 12 ? 2u : logicos <= 16 ? 3u : 4u; }

struct Tramo {
	uint32_t             primera = 0; // indice de su primera foto (orden de la serie)
	uint32_t             n       = 0; // draws
	uint32_t             trabajo = 0; // indice de su primer trabajo (el del llamador)
	std::atomic<uint8_t> estado {Libre};
	uint32_t             hilo    = Ninguno; // hilo T que lo grabo (informativo)
	std::atomic<uint32_t> listas {0};       // (§39) draws (desde `primera`) ya definitivas: en subsegmentos cerrados o no grabadas
	std::atomic<uint32_t> nsegs {0};        // (§39) subsegmentos cerrados (los escribe el T antes de `listas`)
};

class Cola {
public:
	Cola() : m_t(TopeTramos) {}

	// Pasada, al empezar la DCB (los hilos T acabaron la anterior: EsperaHilos). Despierta a los `hilos` T.
	void Empieza(uint32_t hilos) noexcept {
		m_abierto = false, m_n = 0, m_hilos = hilos;
		m_publicados.store(0, std::memory_order_relaxed);
		m_siguiente.store(0, std::memory_order_relaxed);
		m_fin.store(false, std::memory_order_relaxed);
		m_acabados.store(0, std::memory_order_relaxed);
		m_dcb.fetch_add(1, std::memory_order_release); // (publica lo de arriba a los hilos T)
		m_dcb.notify_all();
	}
	// Pasada: una draw que T puede grabar. Devuelve su tramo (Ninguno: tope).
	[[nodiscard]] uint32_t Agrega(uint32_t foto, uint32_t trabajo) noexcept {
		if (m_abierto && m_t[m_n].n >= DrawsTramo) Cierra();
		if (!m_abierto) {
			if (m_n >= TopeTramos) return Ninguno;
			auto& t = m_t[m_n];
			t.primera = foto, t.n = 0, t.trabajo = trabajo, t.hilo = Ninguno;
			t.estado.store(Libre, std::memory_order_relaxed);
			t.listas.store(0, std::memory_order_relaxed), t.nsegs.store(0, std::memory_order_relaxed);
			m_abierto = true;
		}
		++m_t[m_n].n;
		return m_n;
	}
	// Pasada: corta el tramo abierto (dispatch, draw que no va a T, fin de DCB) y lo publica a los hilos T.
	void Cierra() noexcept {
		if (!m_abierto) return;
		m_abierto = false;
		++m_n;
		m_publicados.store(m_n, std::memory_order_release);
		m_senal.fetch_add(1, std::memory_order_release);
		m_senal.notify_all();
	}
	// Pasada, al acabar la DCB: no habra mas tramos.
	void Fin() noexcept {
		Cierra();
		m_fin.store(true, std::memory_order_release);
		m_senal.fetch_add(1, std::memory_order_release);
		m_senal.notify_all();
	}
	// Pasada (tras Fin): espera a que todos los hilos T hayan acabado con esta DCB (Toma les dio Ninguno).
	void EsperaHilos() noexcept {
		for (uint32_t a = m_acabados.load(std::memory_order_acquire); a < m_hilos; a = m_acabados.load(std::memory_order_acquire))
			m_acabados.wait(a, std::memory_order_acquire);
	}
	// Hilo T: espera una DCB nueva (`visto`: la ultima que trato). Devuelve la nueva (0: `parar`).
	[[nodiscard]] uint64_t EsperaDcb(uint64_t visto, const std::atomic<bool>& parar) noexcept {
		for (;;) {
			const uint64_t d = m_dcb.load(std::memory_order_acquire);
			if (parar.load(std::memory_order_acquire)) return 0;
			if (d != visto) return d;
			m_dcb.wait(d, std::memory_order_acquire);
		}
	}
	// Cierre del juego: despierta a los hilos T (tras poner `parar`).
	void Despierta() noexcept { m_dcb.fetch_add(1, std::memory_order_release), m_dcb.notify_all(); }

	// Hilo T: el siguiente tramo publicado de la DCB actual; Ninguno: la DCB acabo y no quedan (el hilo ya no la toca).
	// `espera` = false (la simulacion paso a paso): sin tramo y sin acabar devuelve Vacio.
	static constexpr uint32_t Vacio = UINT32_MAX - 1;
	[[nodiscard]] uint32_t Toma(bool espera = true) noexcept {
		for (;;) {
			const uint32_t sn = m_senal.load(std::memory_order_acquire);
			uint32_t       s  = m_siguiente.load(std::memory_order_acquire);
			const uint32_t p  = m_publicados.load(std::memory_order_acquire);
			if (s < p) {
				if (m_siguiente.compare_exchange_strong(s, s + 1, std::memory_order_acq_rel)) return s;
				continue;
			}
			if (m_fin.load(std::memory_order_acquire) && m_siguiente.load(std::memory_order_acquire) >= m_publicados.load(std::memory_order_acquire)) {
				m_acabados.fetch_add(1, std::memory_order_acq_rel);
				m_acabados.notify_all();
				return Ninguno;
			}
			if (!espera) return Vacio;
			m_senal.wait(sn, std::memory_order_acquire);
		}
	}
	// Hilo T: antes de grabar. false: la serie ya lo dio por tarde (no se graba).
	[[nodiscard]] bool Empieza(uint32_t t, uint32_t hilo) noexcept {
		m_t[t].hilo = hilo;
		uint8_t e   = Libre;
		return m_t[t].estado.compare_exchange_strong(e, EnCurso, std::memory_order_acq_rel);
	}
	// Hilo T: fotos y segmentos del tramo escritos. false: llego tarde (sus segmentos no se usaran).
	[[nodiscard]] bool Termina(uint32_t t, bool control_sin_release = false) noexcept {
		uint8_t e = EnCurso;
		return m_t[t].estado.compare_exchange_strong(e, Hecho, control_sin_release ? std::memory_order_relaxed : std::memory_order_acq_rel);
	}
	// (§39) Hilo T: las draws [primera, primera + n) ya son definitivas (fotos escritas, subsegmentos cerrados: `nsegs`).
	// `control_antes`: (solo la simulacion) publica sin el orden seq_cst (relaxed).
	void Listas(uint32_t t, uint32_t n, uint32_t nsegs, bool control_relaxed = false) noexcept {
		const auto o = control_relaxed ? std::memory_order_relaxed : std::memory_order_seq_cst;
		m_t[t].nsegs.store(nsegs, o);
		m_t[t].listas.store(n, o);
	}
	// (§39) Hilo T, antes de cada draw `k` (indice de foto): false = la serie ya llego a ella o la paso (dejar el tramo).
	[[nodiscard]] bool Sigue(uint32_t t, uint32_t k) const noexcept {
		const uint8_t e = m_t[t].estado.load(std::memory_order_acquire);
		if (e == Tarde) return false;
		// (int-tramos) Etiqueta a mitad de la DCB (Pasa): ningun T empieza una draw que la serie ya paso (k < m_etiqueta), sea
		// cual sea el estado del tramo (uno sin reclamar tambien). Sin Pasa (0): como antes.
		if (k < m_etiqueta.load(std::memory_order_seq_cst)) return false;
		return e != Empalme || m_pos.load(std::memory_order_seq_cst) < k;
	}
	// (§39) Hilo de render: la serie llega a la draw de foto `i` de un tramo en Empalme. Devuelve cuantas draws del tramo
	// eran definitivas al llegar (Dekker con Listas: posicion seq_cst y luego listas seq_cst).
	[[nodiscard]] uint32_t Llega(uint32_t t, uint32_t i) noexcept {
		m_pos.store(i, std::memory_order_seq_cst);
		return m_t[t].listas.load(std::memory_order_seq_cst);
	}
	// (int-tramos) Hilo de render: la serie esta en la foto `i` (etiqueta a mitad de la DCB). Solo sube.
	// `i` = indice de la foto siguiente (las de debajo ya pasaron).
	void Pasa(uint32_t i) noexcept {
		if (m_etiqueta.load(std::memory_order_relaxed) < i) m_etiqueta.store(i, std::memory_order_seq_cst);
	}
	[[nodiscard]] uint32_t Nsegs(uint32_t t) const noexcept { return m_t[t].nsegs.load(std::memory_order_acquire); }
	// Hilo de render, al lanzar la pasada de una DCB (antes de darsela): nada reclamado.
	void EmpiezaSerie() noexcept { m_reclamado = Ninguno, m_pos.store(0, std::memory_order_relaxed), m_etiqueta.store(0, std::memory_order_relaxed); }
	// Hilo de render: la serie llega a una draw del tramo `t`; `es_primera` = es la primera draw del tramo. true: a tiempo
	// (Tomado; sus fotos ya escritas). Un tramo se decide UNA vez; despues devuelve lo decidido.
	// `control_sin_estado`: (solo la simulacion) toma el tramo sin mirar si esta Hecho.
	// (§39) `espera`: (int-weave) espera hasta EsperaNs a un tramo EnCurso y, si no acaba, lo deja en Empalme (devuelve
	// false; la serie mira cada subsegmento con Llega). `ahora` = reloj en ns (la simulacion pasa el suyo). Sin `espera`:
	// la regla de antes (EnCurso -> Tarde).
	using Reloj = uint64_t (*)();
	[[nodiscard]] bool Reclama(uint32_t t, bool es_primera, bool* nuevo = nullptr, bool control_sin_estado = false, bool espera = false,
	                           Reloj ahora = nullptr, uint64_t* esperado_ns = nullptr) noexcept {
		if (nuevo != nullptr) *nuevo = false;
		if (t >= TopeTramos) return false;
		auto& e = m_t[t].estado;
		if (m_reclamado != Ninguno && t <= m_reclamado) return e.load(std::memory_order_acquire) == Tomado;
		m_reclamado = t;
		if (nuevo != nullptr) *nuevo = true;
		if (control_sin_estado) return e.store(Tomado, std::memory_order_relaxed), true;
		uint8_t v = e.load(std::memory_order_acquire);
		if (espera && es_primera && v == EnCurso && ahora != nullptr) {
			const uint64_t t0 = ahora();
			uint64_t       t1 = t0;
			while ((v = e.load(std::memory_order_acquire)) == EnCurso && (t1 = ahora()) - t0 < EsperaNs) {}
			if (esperado_ns != nullptr) *esperado_ns += t1 - t0;
		}
		for (;;) {
			const uint8_t a = (v == Hecho && es_primera) ? Tomado : (espera && es_primera && v == EnCurso) ? Empalme : Tarde;
			if (e.compare_exchange_weak(v, a, std::memory_order_acq_rel)) return a == Tomado;
		}
	}
	// Hilo de render: estado de un tramo (para contar y para las comprobaciones).
	[[nodiscard]] uint8_t EstadoDe(uint32_t t) const noexcept { return t < TopeTramos ? m_t[t].estado.load(std::memory_order_acquire) : static_cast<uint8_t>(Tarde); }
	[[nodiscard]] const Tramo& operator[](uint32_t t) const noexcept { return m_t[t]; }
	[[nodiscard]] uint32_t Publicados() const noexcept { return m_publicados.load(std::memory_order_acquire); }

private:
	std::vector<Tramo>    m_t;
	uint32_t              m_n       = 0; // (pasada)
	bool                  m_abierto = false; // (pasada)
	uint32_t              m_hilos   = 0; // (pasada)
	uint32_t              m_reclamado = Ninguno; // (hilo de render)
	std::atomic<uint32_t> m_publicados {0}, m_siguiente {0}, m_acabados {0}, m_senal {0};
	std::atomic<uint64_t> m_dcb {0};
	std::atomic<uint32_t> m_etiqueta {0}; // (int-tramos) foto siguiente de la serie en su ultima etiqueta a mitad de DCB (Pasa)
	std::atomic<uint32_t> m_pos {0}; // (§39) foto en la que esta la serie (para que el T deje un tramo en Empalme)
	std::atomic<bool>     m_fin {false};
};

// (int-weave-t, docs §40) Regla de la serie para una draw de un tramo en Empalme (la usan graphicsRun.cpp y
// tests/CacheTSim.cpp tal cual). `L` = Llega(t, i); `rel` = i - primera. Solo se usa lo definitivo al llegar (rel < L: foto
// escrita y su subsegmento cerrado) y solo segmentos ENTEROS: la draw es la primera de su segmento (`primera_seg`: la foto
// anterior no es del mismo segmento) o la anterior del mismo segmento ya se acepto (si no, el secundario ejecutado en una
// draw posterior contendria una draw que la serie ya grabo: dos veces). `ult` = seg + 1 de la ultima aceptada (por DCB).
// `control_sin_entero`: (solo la simulacion) acepta sin la regla de segmento entero.
[[nodiscard]] inline bool AceptaEmpalme(uint32_t L, uint32_t rel, bool grabada, uint64_t seg, bool primera_seg, uint64_t& ult,
                                        bool control_sin_entero = false) noexcept {
	if (rel >= L || !grabada) return false;
	if (!primera_seg && ult != seg + 1 && !control_sin_entero) return false;
	ult = seg + 1;
	return true;
}

// Copia de la DCB (hito 3): la pasada lee SOLO la copia; las fotos guardan la direccion ORIGINAL (la serie busca por ella).
// Copiable: sin IB anidados ni bloques de registros indirectos (la pasada los leeria de la memoria del juego); si no, esa
// DCB espera a la pasada al acabar (como antes).
struct Copia {
	std::vector<uint32_t> datos;
	const uint32_t*       orig = nullptr;
	bool                  ok   = false;
	// Hace la copia de `cmds` si es copiable. No copiable (la pasada leeria memoria del juego fuera de la DCB): 0x3f
	// INDIRECT_BUFFER, 0x63/0x64/0x9f registros indirectos (SH/UCONFIG/CONTEXT), 0x20 SET_PREDICATION, 0x22 COND_EXEC.
	// `opaco` (16/12, gancho de copia lineal de Demon's Souls): palabras de un tramo que la pasada NO lee (lo salta entero,
	// como la serie), 0 = ninguno. Lo que haya dentro (p. ej. el 0x63 del cs_memset32 del juego) no impide copiar.
	// `rechazo`: opcode del primer paquete que la hizo no copiable (0x100: paquete no tipo 3 o cortado).
	uint32_t rechazo = 0;
	using Opaco      = uint32_t (*)(const uint32_t* p, size_t quedan);
	// (int-weave, docs §39) Tablas de registros indirectos (0x63 SH, 0x64 UCONFIG, 0x9f CONTEXT, 5 palabras: direccion de
	// pares (registro, valor) y su numero). Con `tabla` (devuelve los bytes legibles y limpios de esa direccion; 0 = no)
	// la copia guarda una INSTANTANEA de cada tabla y apunta el paquete de la copia a ella: la pasada lee la instantanea.
	// La serie, al llegar al paquete real, compara la memoria del juego con la instantanea (`Igual`); si difiere, nada de
	// lo que la pasada hizo despues vale (el llamador descarta el resto de la DCB). Sin `tabla`: como antes (no copiable).
	struct Instantanea {
		size_t   at    = 0; // palabra del paquete en la DCB
		uint64_t dir   = 0;
		uint32_t bytes = 0;
		size_t   desde = 0; // en `tablas` (palabras)
	};
	using Tabla = bool (*)(uint64_t dir, uint32_t bytes);
	std::vector<Instantanea> inst;
	mutable size_t           m_sig = 0; // (int-tramos 3) pista de Igual (solo la serie la usa: un hilo)
	std::vector<uint32_t>    tablas;
	// La serie en el paquete `en_orig` (direccion en la DCB original): true si no es una tabla con instantanea o si la
	// memoria sigue igual. `control_sin_comparar`: (solo la simulacion) no compara.
	[[nodiscard]] bool Igual(const uint32_t* en_orig, bool control_sin_comparar = false) const noexcept {
		if (!ok || orig == nullptr || en_orig < orig || en_orig >= orig + datos.size() || inst.empty()) return true;
		const size_t at = static_cast<size_t>(en_orig - orig);
		size_t lo = m_sig; // (int-tramos 3) la serie las recorre en orden: primero la siguiente a la ultima; si no, busqueda
		if (lo >= inst.size() || inst[lo].at != at) {
			size_t hi = inst.size();
			lo        = 0;
			while (lo < hi) { const size_t m = (lo + hi) / 2; if (inst[m].at < at) lo = m + 1; else hi = m; }
		}
		if (lo == inst.size() || inst[lo].at != at || control_sin_comparar) return true;
		m_sig = lo + 1;
		const auto& x = inst[lo];
		// (la direccion del paquete original tambien: el juego podria reescribirlo apuntando a otra tabla)
		const uint64_t d = (static_cast<uint64_t>(en_orig[1]) & 0xfffffffcu) | (static_cast<uint64_t>(en_orig[2]) << 32u);
		if (d != x.dir || uint64_t {en_orig[4] & 0x3fffu} * 8u != x.bytes) return false;
		return std::memcmp(reinterpret_cast<const void*>(x.dir), tablas.data() + x.desde, x.bytes) == 0;
	}
	// (int-weave-fix2, docs §48) Como Igual, con lo que la serie leyo de la tabla ANTES de que la copia estuviera hecha (la serie
	// no espera al lector: guarda dir, bytes y los bytes de la tabla al pasar por el paquete y compara aqui despues, con la
	// copia ya hecha). Mismo resultado que Igual en ese momento: la tabla de entonces contra la instantanea.
	[[nodiscard]] bool IgualCon(const uint32_t* en_orig, uint64_t dir, uint32_t bytes, const uint32_t* vistos) const noexcept {
		if (!ok || orig == nullptr || en_orig < orig || en_orig >= orig + datos.size() || inst.empty()) return true;
		const size_t at = static_cast<size_t>(en_orig - orig);
		size_t       lo = 0, hi = inst.size();
		while (lo < hi) { const size_t m = (lo + hi) / 2; if (inst[m].at < at) lo = m + 1; else hi = m; }
		if (lo == inst.size() || inst[lo].at != at) return true;
		const auto& x = inst[lo];
		return dir == x.dir && bytes == x.bytes && std::memcmp(vistos, tablas.data() + x.desde, bytes) == 0;
	}
	// (int-tramos) Todas las tablas fotografiadas cuyo paquete esta en (desde, hasta) (direcciones de la DCB original) siguen
	// iguales. EjecutaSegmento lo pide ANTES de ejecutar un segmento que abarca tablas (clase Estado: no parten el segmento):
	// lo que la serie compararia al llegar a cada tabla se compara ya, y si algo cambio el segmento entero vuelve a la serie.
	[[nodiscard]] bool IgualEntre(const uint32_t* desde, const uint32_t* hasta, bool control_sin_comparar = false) const noexcept {
		if (!ok || orig == nullptr || inst.empty() || hasta <= desde) return true;
		const size_t a = desde < orig ? 0 : static_cast<size_t>(desde - orig);
		size_t       lo = 0, hi = inst.size();
		while (lo < hi) { const size_t m = (lo + hi) / 2; if (inst[m].at <= a) lo = m + 1; else hi = m; }
		if (control_sin_comparar) return true;
		for (; lo < inst.size() && orig + inst[lo].at < hasta; ++lo) { // (lo mismo que Igual, sin volver a buscar: van en orden)
			const auto&     x = inst[lo];
			const uint32_t* p = orig + x.at;
			const uint64_t  d = (static_cast<uint64_t>(p[1]) & 0xfffffffcu) | (static_cast<uint64_t>(p[2]) << 32u);
			if (d != x.dir || uint64_t {p[4] & 0x3fffu} * 8u != x.bytes) return false;
			if (std::memcmp(reinterpret_cast<const void*>(x.dir), tablas.data() + x.desde, x.bytes) != 0) return false;
		}
		return true;
	}
	// (int-weave-fix2) `abortar`: la serie no puede esperar mas (etiqueta o fin de la DCB): la copia se deja (rechazo 0x101) en
	// el paquete siguiente, sin leer mas la DCB del juego.
	bool Toma(const uint32_t* cmds, size_t n, Opaco opaco = nullptr, Tabla tabla = nullptr, const std::atomic<bool>* abortar = nullptr) {
		ok = false, orig = cmds, rechazo = 0, m_sig = 0;
		inst.clear(), tablas.clear();
		for (size_t at = 0; at < n;) {
			if (abortar != nullptr && abortar->load(std::memory_order_acquire)) return rechazo = 0x101u, false;
			const uint32_t h = cmds[at];
			if (h == 0x80000000u) { ++at; continue; }
			const uint32_t len = ((h >> 16u) & 0x3fffu) + 2u;
			if ((h >> 30u) != 3u || len > n - at) return rechazo = 0x100u, false;
			if (opaco != nullptr) {
				const uint32_t salta = opaco(cmds + at, n - at);
				if (salta != 0 && salta <= n - at) { at += salta; continue; }
			}
			const uint32_t op = (h >> 8u) & 0xffu;
			if (tabla != nullptr && (op == 0x63u || op == 0x64u || op == 0x9fu) && len == 5u) {
				const uint64_t dir   = (static_cast<uint64_t>(cmds[at + 1]) & 0xfffffffcu) | (static_cast<uint64_t>(cmds[at + 2]) << 32u);
				const uint32_t bytes = (cmds[at + 4] & 0x3fffu) * 8u;
				if (dir != 0 && bytes != 0 && tabla(dir, bytes)) {
					inst.push_back({at, dir, bytes, tablas.size()});
					const size_t base = tablas.size();
					tablas.resize(base + bytes / 4u);
					std::memcpy(tablas.data() + base, reinterpret_cast<const void*>(dir), bytes);
					at += len;
					continue;
				}
			}
			if (op == 0x3fu || op == 0x63u || op == 0x64u || op == 0x9fu || op == 0x20u || op == 0x22u) return rechazo = op, false;
			at += len;
		}
		if (abortar != nullptr && abortar->load(std::memory_order_acquire)) return rechazo = 0x101u, false;
		datos.assign(cmds, cmds + n);
		for (const auto& x: inst) { // (tablas ya no se mueve: la copia apunta a la instantanea)
			const auto a = reinterpret_cast<uint64_t>(tablas.data() + x.desde);
			datos[x.at + 1] = (datos[x.at + 1] & 0x3u) | static_cast<uint32_t>(a & 0xfffffffcu);
			datos[x.at + 2] = static_cast<uint32_t>(a >> 32u);
		}
		return ok = true;
	}
	// Direccion original de un paquete de la copia.
	[[nodiscard]] const uint32_t* Original(const uint32_t* en_copia) const noexcept {
		if (!ok || datos.empty() || en_copia < datos.data() || en_copia >= datos.data() + datos.size()) return en_copia;
		return orig + (en_copia - datos.data());
	}
};

} // namespace Libs::Graphics::Mt::Reparto

#endif
