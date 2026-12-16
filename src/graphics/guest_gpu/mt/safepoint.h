#ifndef EMULATOR_SRC_GRAPHICS_GUEST_GPU_MT_SAFEPOINT_H_
#define EMULATOR_SRC_GRAPHICS_GUEST_GPU_MT_SAFEPOINT_H_
// (int-weave-t, docs §40) Puntos seguros y liberacion diferida para que los hilos T resuelvan y creen en las caches por la
// MISMA ruta que la serie (idea del fork DSW reimplementada aqui, sin su codigo). Generico (sin tipos de Kyty): lo usan
// mt/cacheT.h y tests/SafepointSim.cpp / tests/CacheTSim.cpp tal cual.
//
//  - Ebr: cada lector (hilo T o la serie) entra en una SECCION (Entra/Sale) antes de leer una cache y sale al acabar la draw.
//    Un objeto quitado de una cache no se libera: se RETIRA con la epoca global de ese momento y se libera solo cuando todos
//    los lectores dentro de una seccion entraron despues (epoca local > epoca del retiro). Nunca se espera: Recoge libera
//    lo que pueda.
//  - Safepoint: antes de una escritura ESTRUCTURAL que un lector no puede tolerar (rehacer la tabla de una cache, reescribir
//    un objeto en su sitio), la serie pide parar (Para): los T no entran en otra seccion y la serie espera a que los que
//    estan dentro salgan, COMO MUCHO `TopeNs` (50 us). Si no salen a tiempo Para devuelve false: la serie no hace la
//    escritura estructural ahora (la difiere al siguiente punto) y nunca bloquea mas de 50 us. Una seccion de T dura una
//    draw (~1-3 us). Un T que encuentra la parada pedida no espera: deja la draw como HUECO (la graba la serie).
#include <atomic>
#include <chrono>
#include <cstdint>
#include <mutex>
#include <utility>
#include <vector>

namespace Libs::Graphics::Mt::Safepoint {

inline constexpr uint32_t MaxLectores = 16;     // hilos T + serie
inline constexpr uint64_t TopeNs      = 40000;  // espera maxima de la serie (cerrojo + Para); 10 us de margen bajo el limite de 50 us
inline constexpr uint64_t LimiteNs    = 50000;  // limite de bloqueo de un punto seguro (sin tirones)
inline constexpr uint64_t Fuera       = 0;      // epoca local de un lector fuera de seccion

[[nodiscard]] inline uint64_t AhoraNs() noexcept {
	return static_cast<uint64_t>(
	    std::chrono::duration_cast<std::chrono::nanoseconds>(std::chrono::steady_clock::now().time_since_epoch()).count());
}

// Controles de las simulaciones (errores metidos a proposito). Apagados en el emulador.
struct Controles {
	bool liberar_sin_diferir = false; // Retira libera en el acto
	bool sin_parar           = false; // Para devuelve true sin parar a nadie
};

struct alignas(64) Lector {
	std::atomic<uint64_t> epoca {Fuera};
};

// Liberacion diferida de objetos de cualquier tipo (nodos y tablas de una cache): puntero + funcion que lo libera.
class Ebr {
public:
	explicit Ebr(Controles c = {}): m_c(c) {}
	~Ebr() {
		for (auto& r: m_retirados) r.borra(r.p);
	}
	Ebr(const Ebr&)            = delete;
	Ebr& operator=(const Ebr&) = delete;

	// Lector `id` (< MaxLectores). Entra: anuncia la epoca global (seq_cst: un retiro posterior se vera despues).
	// Devuelve false si hay una parada pedida (el T deja la draw como hueco; la serie llama EntraSerie).
	[[nodiscard]] bool Entra(uint32_t id) noexcept {
		auto& l = m_l[id];
		l.epoca.store(m_epoca.load(std::memory_order_seq_cst), std::memory_order_seq_cst);
		if (m_parar.load(std::memory_order_seq_cst)) {
			l.epoca.store(Fuera, std::memory_order_seq_cst);
			return false;
		}
		return true;
	}
	void EntraSerie(uint32_t id) noexcept { m_l[id].epoca.store(m_epoca.load(std::memory_order_seq_cst), std::memory_order_seq_cst); }
	void Sale(uint32_t id) noexcept { m_l[id].epoca.store(Fuera, std::memory_order_seq_cst); }

	// Escritor (la serie, o un T con el cerrojo de la cache): el objeto ya no esta en la cache. Se libera mas tarde.
	using Borra = void (*)(void*);
	void Retira(void* p, Borra borra) {
		if (p == nullptr) return;
		if (m_c.liberar_sin_diferir) {
			borra(p);
			m_liberados.fetch_add(1, std::memory_order_relaxed);
			return;
		}
		std::lock_guard<SpinRetiro> g(m_cerrojo);
		m_retirados.push_back({m_epoca.fetch_add(1, std::memory_order_seq_cst) + 1, p, borra});
	}
	// Libera lo retirado que ningun lector puede ver: retiro con epoca e (la global paso a e al retirar; e >= 2). Un lector
	// con epoca local <= e-1 entro antes del retiro y puede tenerlo. Devuelve cuantos libero. Nunca espera.
	size_t Recoge() {
		uint64_t min = UINT64_MAX;
		for (auto& l: m_l) {
			const uint64_t e = l.epoca.load(std::memory_order_seq_cst);
			if (e != Fuera && e < min) min = e;
		}
		std::lock_guard<SpinRetiro> g(m_cerrojo);
		size_t n = 0;
		for (size_t i = 0; i < m_retirados.size();) {
			if (m_retirados[i].e <= min) { // todo lector dentro entro con epoca >= e: despues del retiro
				m_retirados[i].borra(m_retirados[i].p);
				m_retirados[i] = m_retirados.back();
				m_retirados.pop_back();
				++n;
			} else {
				++i;
			}
		}
		m_liberados.fetch_add(n, std::memory_order_relaxed);
		return n;
	}
	[[nodiscard]] size_t Pendientes() {
		std::lock_guard<SpinRetiro> g(m_cerrojo);
		return m_retirados.size();
	}
	[[nodiscard]] uint64_t Liberados() const noexcept { return m_liberados.load(std::memory_order_relaxed); }

	// ---- Safepoint ----
	// Serie (unico que para). true: ningun T esta dentro de una seccion ni puede entrar hasta Sigue(). false: no salieron
	// en `tope_ns` (la parada se retira: la escritura estructural se difiere). `serie` = id del lector de la serie (no cuenta).
	// `quitado` (opcional): ns de huecos del reloj > 10 us entre dos vueltas (el SO quito el hilo: no es espera del algoritmo).
	[[nodiscard]] bool Para(uint32_t serie, uint64_t tope_ns = TopeNs, uint64_t* esperado = nullptr, uint64_t* quitado = nullptr) noexcept {
		if (m_c.sin_parar) return true;
		m_parar.store(true, std::memory_order_seq_cst);
		const uint64_t t0   = AhoraNs();
		uint64_t       prev = t0, fuera = 0;
		for (;;) {
			bool dentro = false;
			for (uint32_t i = 0; i < MaxLectores; ++i)
				if (i != serie && m_l[i].epoca.load(std::memory_order_seq_cst) != Fuera) dentro = true;
			const uint64_t t1 = AhoraNs();
			if (t1 - prev > 10000) fuera += t1 - prev;
			prev = t1;
			if (!dentro || t1 - t0 - fuera >= tope_ns) {
				if (dentro) m_parar.store(false, std::memory_order_seq_cst);
				if (esperado != nullptr) *esperado += t1 - t0 - fuera;
				if (quitado != nullptr) *quitado += fuera;
				return !dentro;
			}
		}
	}
	void Sigue() noexcept { m_parar.store(false, std::memory_order_seq_cst); }

private:
	struct SpinRetiro {
		std::atomic_flag f = ATOMIC_FLAG_INIT;
		void             lock() noexcept {
            while (f.test_and_set(std::memory_order_acquire)) {}
		}
		void unlock() noexcept { f.clear(std::memory_order_release); }
	};
	Controles                        m_c;
	std::atomic<uint64_t>            m_epoca {1};
	std::atomic<bool>                m_parar {false};
	Lector                           m_l[MaxLectores];
	SpinRetiro                       m_cerrojo;
	struct Retirado {
		uint64_t e;
		void*    p;
		Borra    borra;
	};
	std::vector<Retirado>            m_retirados;
	std::atomic<uint64_t>            m_liberados {0};
};

} // namespace Libs::Graphics::Mt::Safepoint

#endif
