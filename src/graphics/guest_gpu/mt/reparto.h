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
#include <vector>

namespace Libs::Graphics::Mt::Reparto {

enum Estado : uint8_t { Libre = 0, EnCurso = 1, Hecho = 2, Tomado = 3, Tarde = 4 };

inline constexpr uint32_t Ninguno     = UINT32_MAX;
inline constexpr uint32_t TopeTramos  = 8192; // por DCB (por encima: sin tramo, la serie graba)
inline constexpr uint32_t DrawsTramo  = 48;   // tope de draws por tramo (cuanto antes se cierra, antes puede estar a tiempo)

// KYTY_MT_HILOS: por defecto 2 con <= 12 hilos logicos, 3 con <= 16, 4 con mas.
[[nodiscard]] inline uint32_t HilosPorDefecto(uint32_t logicos) { return logicos <= 12 ? 2u : logicos <= 16 ? 3u : 4u; }

struct Tramo {
	uint32_t             primera = 0; // indice de su primera foto (orden de la serie)
	uint32_t             n       = 0; // draws
	uint32_t             trabajo = 0; // indice de su primer trabajo (el del llamador)
	std::atomic<uint8_t> estado {Libre};
	uint32_t             hilo    = Ninguno; // hilo T que lo grabo (informativo)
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
	// Hilo de render, al lanzar la pasada de una DCB (antes de darsela): nada reclamado.
	void EmpiezaSerie() noexcept { m_reclamado = Ninguno; }
	// Hilo de render: la serie llega a una draw del tramo `t`; `es_primera` = es la primera draw del tramo. true: a tiempo
	// (Tomado; sus fotos ya escritas). Un tramo se decide UNA vez; despues devuelve lo decidido.
	// `control_sin_estado`: (solo la simulacion) toma el tramo sin mirar si esta Hecho.
	[[nodiscard]] bool Reclama(uint32_t t, bool es_primera, bool* nuevo = nullptr, bool control_sin_estado = false) noexcept {
		if (nuevo != nullptr) *nuevo = false;
		if (t >= TopeTramos) return false;
		auto& e = m_t[t].estado;
		if (m_reclamado != Ninguno && t <= m_reclamado) return e.load(std::memory_order_acquire) == Tomado;
		m_reclamado = t;
		if (nuevo != nullptr) *nuevo = true;
		if (control_sin_estado) return e.store(Tomado, std::memory_order_relaxed), true;
		uint8_t v = e.load(std::memory_order_acquire);
		for (;;) {
			const uint8_t a = (v == Hecho && es_primera) ? Tomado : Tarde;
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
	std::atomic<bool>     m_fin {false};
};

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
	bool Toma(const uint32_t* cmds, size_t n, Opaco opaco = nullptr) {
		ok = false, orig = cmds, rechazo = 0;
		for (size_t at = 0; at < n;) {
			const uint32_t h = cmds[at];
			if (h == 0x80000000u) { ++at; continue; }
			const uint32_t len = ((h >> 16u) & 0x3fffu) + 2u;
			if ((h >> 30u) != 3u || len > n - at) return rechazo = 0x100u, false;
			if (opaco != nullptr) {
				const uint32_t salta = opaco(cmds + at, n - at);
				if (salta != 0 && salta <= n - at) { at += salta; continue; }
			}
			const uint32_t op = (h >> 8u) & 0xffu;
			if (op == 0x3fu || op == 0x63u || op == 0x64u || op == 0x9fu || op == 0x20u || op == 0x22u) return rechazo = op, false;
			at += len;
		}
		datos.assign(cmds, cmds + n);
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
