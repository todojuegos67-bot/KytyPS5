#ifndef EMULATOR_SRC_GRAPHICS_GUEST_GPU_MT_ORQUESTADOR_H_
#define EMULATOR_SRC_GRAPHICS_GUEST_GPU_MT_ORQUESTADOR_H_
// (kyty-base-multihilo, Fase 1) Orquestador del render multihilo, sin especulacion (docs/DISENO-MULTIHILO.md §1, §8).
//
// - Solo trabaja con lo ya enviado: la lista de elementos (draws, dispatches, etiquetas, esperas...) es inmutable.
// - Particion: trozos de hasta `tam_trozo` elementos; un elemento "en orden" (espera, lectura de memoria que escribe
//   un efecto anterior, todo lo que no es seguro en paralelo) es un trozo propio que se traduce en la fase serial,
//   tras materializar todo lo anterior.
// - N hilos de traduccion (N>=1; N=1 es el mismo camino: un trabajador, misma union). Un traductor solo hace llamadas T
//   (lectura de cache, sin efectos globales); ante un fallo de cache CORTA su trozo y devuelve la peticion.
// - Union en orden (hilo orquestador): por cada trozo en orden del juego, materializa (M) sus peticiones de corte,
//   re-traduce el resto desde el corte, aplica su salida y sus efectos en orden. Nada se descarta ni se revalida: lo que
//   un trabajador traduce antes de su primer fallo solo uso aciertos, y la cache solo crece durante la union (no se
//   borra nada en mitad de una tanda), asi que esos aciertos siguen valiendo.
//
// Plantilla generica: `Backend` da los tipos y las funciones (ver MtSimBackend en tests/MtOrquestadorSim.cpp, y
// mt/backendKyty.h para el emulador). Requisitos del Backend:
//   using Elemento; using Salida (lo grabado de un trozo: append); using Peticion;
//   bool EnOrden(const Elemento&) const;                         // se traduce solo en la fase serial
//   // T: traduce elems[desde, hasta) en `out`; devuelve el indice alcanzado; si < hasta, `pet` = fallo en ese indice.
//   size_t Traducir(std::span<const Elemento>, size_t desde, size_t hasta, Salida& out, Peticion& pet) const;
//   void Materializar(const Peticion&);                          // M: solo en el hilo orquestador
//   void TraducirEnOrden(const Elemento&, Salida& out);          // M: elemento en orden, con efectos ya visibles
//   void Unir(Salida&& trozo);                                   // M: aplica salida+efectos del trozo en orden
//   // (paso 2) M: materializa en orden cada acierto apuntado en `out` (Materialize*). Si el id materializado difiere del
//   // que vio el traductor, descarta de `out` todo lo grabado desde ese draw (comandos y efectos) y devuelve su indice
//   // de elemento; si todos coinciden, SIZE_MAX. Lo que queda en `out` ya no tiene aciertos pendientes.
//   size_t MaterializarAciertos(Salida& out);
//   // (paso 2, KYTY_MT_VERIFICA=1) M: traduce elems[desde, hasta) por el camino serial y compara con `out` (lista
//   // normalizada de llamadas y efectos). Antes de Unir: los efectos del trozo aun no se han aplicado.
//   ResultadoVerifica Verificar(std::span<const Elemento>, size_t desde, size_t hasta, const Salida& out);
//   // (paso 4, §13) M: un elemento normal por el camino serial (ObtainBuffer: sube y protege) dentro de `out`. Se usa
//   // cuando, tras materializar la peticion de un corte, la re-traduccion vuelve a cortar en ese mismo elemento (la CPU
//   // ensucio otra vez sus paginas entre medias): garantiza el progreso sin esperar a que la CPU pare.
//   void TraducirUnoEnSerie(const Elemento&, Salida& out);
#include <algorithm>
#include <condition_variable>
#include <cstdint>
#include <cstdlib>
#include <deque>
#include <functional>
#include <mutex>
#include <optional>
#include <span>
#include <thread>
#include <vector>

namespace Libs::Graphics::Mt {

struct Config {
	uint32_t hilos     = 1;  // KYTY_MT_HILOS (1..32)
	uint32_t tam_trozo = 128; // KYTY_MT_TROZO (8..4096)
	bool     verifica  = false; // KYTY_MT_VERIFICA=1
	bool     activo    = false; // KYTY_MT=1 (0 por defecto: el hilo de render como siempre)

	static Config DesdeEntorno() {
		Config c;
		auto leer = [](const char* n, long def, long lo, long hi) {
			const char* v = std::getenv(n);
			long        x = v != nullptr ? std::strtol(v, nullptr, 10) : def;
			return std::clamp(x, lo, hi);
		};
		c.hilos     = static_cast<uint32_t>(leer("KYTY_MT_HILOS", 1, 1, 32));
		c.tam_trozo = static_cast<uint32_t>(leer("KYTY_MT_TROZO", 128, 8, 4096));
		c.verifica  = leer("KYTY_MT_VERIFICA", 0, 0, 1) == 1;
		c.activo    = leer("KYTY_MT", 0, 0, 1) == 1;
		return c;
	}
};

struct ResultadoVerifica {
	uint64_t diferencias = 0; // llamadas o efectos distintos del camino serial (debe ser 0)
	bool     omitido     = false; // no comparable (el backend dice por que en su log)
};

struct Trozo {
	size_t desde = 0, hasta = 0;
	bool   en_orden = false;
};

// Particion de lo ya enviado. Determinista: depende solo de los elementos y del tamano.
template <class Backend>
std::vector<Trozo> Particionar(const Backend& be, std::span<const typename Backend::Elemento> e, size_t tam) {
	std::vector<Trozo> t;
	size_t             i = 0;
	while (i < e.size()) {
		if (be.EnOrden(e[i])) {
			t.push_back({i, i + 1, true});
			++i;
			continue;
		}
		size_t j = i;
		while (j < e.size() && j - i < tam && !be.EnOrden(e[j])) ++j;
		t.push_back({i, j, false});
		i = j;
	}
	return t;
}

template <class Backend>
class Orquestador {
public:
	using Elemento = typename Backend::Elemento;
	using Salida   = typename Backend::Salida;
	using Peticion = typename Backend::Peticion;

	Orquestador(Backend& be, Config cfg): m_be(be), m_cfg(cfg) {
		for (uint32_t i = 0; i < m_cfg.hilos; ++i) m_hilos.emplace_back([this] { Trabajador(); });
	}
	~Orquestador() {
		{
			std::lock_guard l(m_mx);
			m_fin = true;
		}
		m_cv.notify_all();
		for (auto& h : m_hilos) h.join();
	}
	// (hilo orquestador, entre envios) Cambia el tamano de trozo o el verificador sin rehacer los hilos.
	void SetTamTrozo(uint32_t tam) noexcept { m_cfg.tam_trozo = std::clamp<uint32_t>(tam, 1, 4096); }
	void SetVerifica(bool v) noexcept { m_cfg.verifica = v; }
	[[nodiscard]] const Config& Cfg() const noexcept { return m_cfg; }
	Orquestador(const Orquestador&)            = delete;
	Orquestador& operator=(const Orquestador&) = delete;

	struct Medida {
		uint64_t trozos = 0, cortes = 0, en_orden = 0, descartes = 0;
		uint64_t verificados = 0, verifica_omitidos = 0, verifica_diferencias = 0;
		uint64_t en_serie = 0; // (§13) elementos traducidos en serie por cortar dos veces seguidas en el mismo
	};

	// Un envio (DCB ya enviada, o la tanda de un fotograma). Vuelve cuando todo esta unido, en orden.
	Medida Procesar(std::span<const Elemento> e) {
		Medida                    m;
		const std::vector<Trozo>  trozos = Particionar(m_be, e, m_cfg.tam_trozo);
		std::vector<Resultado>    res(trozos.size());
		m.trozos = trozos.size();
		{
			std::lock_guard l(m_mx);
			for (size_t k = 0; k < trozos.size(); ++k)
				if (!trozos[k].en_orden) m_cola.push_back({e, trozos[k], &res[k]});
		}
		m_cv.notify_all();
		for (size_t k = 0; k < trozos.size(); ++k) { // union en orden (hilo orquestador)
			const Trozo& t = trozos[k];
			Salida       out {};
			if (t.en_orden) {
				++m.en_orden;
				m_be.TraducirEnOrden(e[t.desde], out);
				m_be.Unir(std::move(out));
				continue;
			}
			Resultado& r = res[k];
			{
				std::unique_lock l(m_mx);
				m_cv_listo.wait(l, [&] { return r.listo; });
			}
			out          = std::move(r.out);
			size_t donde = r.alcanzado;
			Peticion pet = std::move(r.pet);
			bool     hay_pet = donde < t.hasta;
			size_t   ultimo_m = SIZE_MAX; // elemento cuya peticion se acaba de materializar
			size_t   ultimo_d = SIZE_MAX; // elemento del ultimo descarte por id cambiado
			for (;;) {
				// 1. Materialize* de cada acierto, en orden; si un id cambio, se descarta desde ese draw y se re-traduce.
				const size_t cambio = m_be.MaterializarAciertos(out);
				if (cambio != SIZE_MAX && cambio == ultimo_d && cambio >= t.desde && cambio < t.hasta) {
					// 1b. Segundo descarte seguido en el mismo elemento (sus paginas se ensucian otra vez entre T y M):
					// ese elemento por el camino serial, para avanzar siempre.
					++m.descartes;
					++m.en_serie;
					m_be.TraducirUnoEnSerie(e[cambio], out);
					donde    = cambio + 1;
					hay_pet  = false;
					ultimo_d = SIZE_MAX;
					ultimo_m = SIZE_MAX;
					if (donde >= t.hasta) break;
				} else if (cambio != SIZE_MAX) {
					++m.descartes;
					donde    = cambio;
					hay_pet  = false;
					ultimo_d = cambio;
				} else if (hay_pet && donde == ultimo_m) {
					// 2b. Vuelve a cortar en el mismo elemento justo tras su M (p. ej. la CPU lo ensucio otra vez): ese
					// elemento por el camino serial, para avanzar siempre.
					++m.en_serie;
					m_be.TraducirUnoEnSerie(e[donde], out);
					++donde;
					hay_pet  = false;
					ultimo_m = SIZE_MAX;
					ultimo_d = SIZE_MAX;
					if (donde >= t.hasta) break;
					continue;
				} else if (hay_pet) {
					// 2. Corte (fallo de cache): M de la peticion, el resto se traduce desde ahi (mismo traductor T).
					++m.cortes;
					m_be.Materializar(pet);
					hay_pet  = false;
					ultimo_m = donde;
				} else if (donde >= t.hasta) {
					break;
				}
				Peticion siguiente {};
				donde   = m_be.Traducir(e, donde, t.hasta, out, siguiente);
				pet     = std::move(siguiente);
				hay_pet = donde < t.hasta;
			}
			if (m_cfg.verifica) {
				const ResultadoVerifica v = m_be.Verificar(e, t.desde, t.hasta, out);
				if (v.omitido) ++m.verifica_omitidos;
				else ++m.verificados;
				m.verifica_diferencias += v.diferencias;
			}
			// 3. Union: secundario y efectos en el orden del juego (EndRendering / Execute / Invalidate en el backend).
			m_be.Unir(std::move(out));
		}
		return m;
	}

private:
	struct Resultado {
		Salida   out {};
		size_t   alcanzado = 0;
		Peticion pet {};
		bool     listo = false;
	};
	struct Tarea {
		std::span<const Elemento> e;
		Trozo                     t;
		Resultado*                r;
	};

	void Trabajador() {
		for (;;) {
			Tarea tarea;
			{
				std::unique_lock l(m_mx);
				m_cv.wait(l, [&] { return m_fin || !m_cola.empty(); });
				if (m_fin && m_cola.empty()) return;
				tarea = m_cola.front();
				m_cola.pop_front();
			}
			Salida   out {};
			Peticion pet {};
			size_t   a = m_be.Traducir(tarea.e, tarea.t.desde, tarea.t.hasta, out, pet);
			{
				std::lock_guard l(m_mx);
				tarea.r->out       = std::move(out);
				tarea.r->pet       = std::move(pet);
				tarea.r->alcanzado = a;
				tarea.r->listo     = true;
			}
			m_cv_listo.notify_all();
		}
	}

	Backend&                 m_be;
	Config                   m_cfg;
	std::mutex               m_mx;
	std::condition_variable  m_cv, m_cv_listo;
	std::deque<Tarea>        m_cola;
	bool                     m_fin = false;
	std::vector<std::thread> m_hilos;
};

} // namespace Libs::Graphics::Mt

#endif
