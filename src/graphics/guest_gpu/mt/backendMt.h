#ifndef EMULATOR_SRC_GRAPHICS_GUEST_GPU_MT_BACKENDMT_H_
#define EMULATOR_SRC_GRAPHICS_GUEST_GPU_MT_BACKENDMT_H_
// (kyty-base-multihilo, paso 5c) Backend del orquestador (mt/orquestador.h) sobre las piezas T reales: el Hilo de
// grabacionKyty (uno por hilo traductor, creados UNA vez con el backend), su secundario del Lane, y la union real
// (GrabacionKyty::Ejecuta). Docs: docs/DISENO-MULTIHILO.md §22.
//
// Un trozo (KYTY_MT_TROZO elementos de una DCB ya enviada):
//   T (un hilo traductor, Traducir): abre la TexMt::Seccion del trozo (I-c: queda en la Salida y se cierra en Unir, despues
//     de la union y el Execute de todos sus segmentos); para cada draw, la cadena T de la politica (sondeo ->
//     extractorKyty -> ConstruyeDrawT -> anillo y escrituras -> plan de layouts -> Hilo::Graba) en el segmento abierto
//     (un secundario). Un corte cierra el segmento y apunta el elemento con su motivo; el trozo SIGUE en otro segmento (no
//     se para: los cortes van en serie en la fase en orden). Nunca devuelve una Peticion: la M de un corte ES el camino
//     de siempre de ese elemento, en orden.
//   En orden (hilo de render, MaterializarAciertos; el orquestador lo llama una vez por trozo, en el orden del juego): por
//     cada elemento apuntado: corte -> camino de siempre (Serie); segmento ->
//       1. PROHIBIDO GRABAR (docs §24): cada draw se PREVALIDA (P::Prevalida = MaterializaDraw en modo prohibido) dentro
//          de un Mt::Prohibido::Ambito contra el estado actual, sin efectos. Si algun punto pide grabar en el primario
//          (barrera, EndRendering, subida, copia, Flush, limpieza), si la misma imagen o bufer aparece en dos draws con un
//          uso que la consulta no asegura (lo que materializa una cambia lo que la otra consulto) o si alguna draw
//          termina (m.termina): el SEGMENTO ENTERO va a serie ANTES de materializar nada (el secundario se suelta);
//       2. SeDescartaria (sin efectos salvo la promocion): descartado -> serie, tampoco se materializa nada;
//       3. CompruebaUnion (I-a, I-b: prevalidado, I-c) y, KYTY_MT_VERIFICA=0: P::Materializa de cada draw en orden (las
//          transiciones de AcquireRenderTargets y de texturas de CommitBindings; no graba nada, lo aseguro 1) y GrabacionKyty::Ejecuta (EndRendering,
//          efectos en orden, Execute, valla, Invalidate, reanudacion; sin transiciones). Si la materializacion real
//          termina una draw (incoherente con 1: Viola, el emulador sale) las ya materializadas se graban en serie
//          (P::GrabaMaterializada) y el resto va por Serie: nunca se materializa dos veces;
//       - KYTY_MT_VERIFICA=1: el juego usa SIEMPRE la salida serial. Si la union no lo descartaria, se compara la lista
//         normalizada de llamadas Vulkan del secundario y sus efectos/ganchos con la serie de esas draws en un command
//         buffer descartado (la politica: SerieDescartada) y cada diferencia sale como [mt-verifica] con su causa; luego
//         el secundario se suelta (nunca llega a la GPU) y las draws van por el camino de siempre.
//   Los elementos "en orden" (EnOrden) son trozos propios: camino de siempre.
// Contadores en Enganche::G() (log [mt] cada 5 s).
//
// Politica P (el emulador: backendKyty; la prueba: tests/GrabacionKytyEnlace.cpp):
//   using Elemento;
//   bool EnOrden(const Elemento&) const;  bool EsDraw(const Elemento&) const;
//   std::unique_ptr<GrabacionKyty::Hilo> CreaHilo(uint32_t indice);              // M (hilo de render, una vez)
//   uint64_t Completado() const;                                                // ultimo tick terminado (cualquier hilo)
//   Trad::Motivo Traduce(uint32_t hilo, GrabacionKyty::Hilo&, const Elemento&, size_t elem, TexMt::PlanLayouts&,
//                        const TexMt::Seccion&) const;                           // T: la cadena entera de una draw
//   void Serie(const Elemento&);                                                // M: camino de siempre de un elemento
//   auto AmbitoUnion();          // lo que el hilo de render tiene que tener mientras une un elemento (RAII; puede ser vacio)
//   CommandBuffer& Primario();  GrabacionKyty::Union Union();
//   void AntesDeUnir(GrabacionKyty::SegmentoKyty&, GrabacionKyty::Union&);       // (la prueba: carreras y controles)
//   uint64_t TickEntrega();
//   void Ejecutado(uint64_t tick, const GrabacionKyty::SegmentoKyty&, std::span<const size_t> draws,
//                  std::span<const Elemento>);
//   void NormalizaSecundario(const GrabacionKyty::SegmentoKyty&, std::vector<uint64_t>& llamadas,
//                            std::vector<uint64_t>& ganchos);
//   void SerieDescartada(const GrabacionKyty::SegmentoKyty&, std::span<const Elemento>, std::span<const size_t> draws,
//                        std::vector<uint64_t>& llamadas, std::vector<uint64_t>& ganchos);
//   std::string Diferencia(const std::vector<uint64_t>& s, const std::vector<uint64_t>& r) const; // causa legible
//   void Informa(const char* linea);         // una linea [mt-verifica] (el emulador: printf)
//   void Viola(GrabacionKyty::FalloUnion);  // I-a/I-b/I-c incumplida: el emulador sale (EXIT); la prueba lo cuenta
//   (PROHIBIDO GRABAR)
//   void Prevalida(const Elemento&, size_t elem, Prevalidacion&);  // M, dentro de un Prohibido::Ambito: SIN efectos.
//        Una CONSULTA PROPIA (Kyty: mt/prevalidaKyty.h), NUNCA MaterializaDraw: ObservaDraw/FrameGen, capturas, la espera
//        del pipeline asincrono y RnEscenaIniciar pasan UNA vez por draw, al materializar.
//   bool Materializa(const Elemento&, size_t elem);                // M: MaterializaDraw real y, si no termina, los Transit
//        de texturas de CommitBindings (RenderExecutor::TransitaTexturasCommit, apunta = true; el secundario no
//        transita); modo apagado; true = m.termina
//   void GrabaMaterializada(const Elemento&, size_t elem);         // M: GrabaDraw de una ya materializada (incoherencia)
#include "graphics/guest_gpu/mt/enganche.h"
#include "graphics/guest_gpu/mt/grabacionKyty.h"
#include "graphics/guest_gpu/mt/mtTrad.h"
#include "graphics/guest_gpu/mt/orquestador.h"
#include "graphics/guest_gpu/mt/prohibidoGrabar.h"
#include "graphics/host_gpu/renderer/cache/textureCacheMt.h"

#include "common/assert.h"

#include <atomic>
#include <chrono>
#include <cstdint>
#include <cstdio>
#include <memory>
#include <optional>
#include <span>
#include <string>
#include <algorithm>
#include <utility>
#include <vector>

namespace Libs::Graphics::Mt::BackendMt {

[[nodiscard]] inline uint64_t AhoraNs() noexcept {
	return static_cast<uint64_t>(
	    std::chrono::duration_cast<std::chrono::nanoseconds>(std::chrono::steady_clock::now().time_since_epoch()).count());
}

// (PROHIBIDO GRABAR) Lo que la prevalidacion de una draw devuelve: si termina (m.termina: la serie no la grabaria) y los
// recursos (imagenes y buferes, con un id unico entre los dos) que su materializacion toca. `asegurado`: la consulta sabe
// que materializar ese uso no cambia nada que otra draw del segmento consulte (lectura sin subida, adjunto ya en su
// layout y acceso); si no, el recurso no puede repetirse en otra draw del segmento.
struct UsoRecurso {
	uint64_t id        = 0;
	bool     asegurado = false;
};
struct Prevalidacion {
	bool                    termina = false;
	std::vector<UsoRecurso> usos;
	void                    Limpia() {
                           termina = false;
                           usos.clear();
	}
};

// Solo controles de la prueba (error metido a proposito; en el emulador todo false).
struct Controles {
	bool union_en_cerrojo  = false; // la union dentro de un cerrojo de la cache (I-a)
	bool sin_prevalidar    = false; // la union sin marcar el segmento prevalidado (I-b)
	bool seccion_cerrada   = false; // la Seccion del trozo cerrada antes de su union (I-c)
	bool particion_mala    = false; // materializar la mitad del segmento y luego mandarlo entero a serie
	bool sin_repetidos     = false; // sin la regla de recursos repetidos entre draws del segmento
	bool sin_ambito        = false; // prevalidar sin Prohibido::Ambito (los puntos graban y nadie avisa)
};

template <class P>
class Backend {
public:
	using Elemento = typename P::Elemento;
	struct Peticion {}; // (nunca se usa: un corte va en serie en la fase en orden)
	struct Item {
		bool                       corte  = false;
		size_t                     elem   = 0; // (corte)
		Trad::Motivo               motivo = Trad::Motivo::Ninguno;
		GrabacionKyty::SegmentoKyty seg {};
		std::vector<size_t>        draws; // (segmento) elementos grabados, en orden
	};
	struct Salida {
		TexMt::Seccion    sec; // (I-c) abierta desde la traduccion hasta Unir
		std::vector<Item> items;
		size_t            hecho = 0; // items ya unidos
		uint64_t          t_ns  = 0; // T de este trozo en su traductor
		uint64_t          trozo = 0;
		Salida()                         = default;
		Salida(Salida&&) noexcept        = default;
		Salida& operator=(Salida&&) noexcept = default;
	};

	Backend(P& p, MhSecondaries::Pools& pools, uint32_t hilos, bool verifica): m_p(p), m_pools(pools), m_verifica(verifica) {
		for (uint32_t i = 0; i < hilos; ++i) m_hilos.push_back(m_p.CreaHilo(i)); // (M: aqui, una vez)
		m_estado = std::make_unique<std::vector<Estado>>(hilos);
	}
	Backend(const Backend&)            = delete;
	Backend& operator=(const Backend&) = delete;

	void SetControles(const Controles& c) noexcept { m_ctl = c; }
	void SetVerifica(bool v) noexcept { m_verifica = v; }

	// ---------------------------------------------------------------- contrato del orquestador
	[[nodiscard]] bool EnOrden(const Elemento& e) const { return m_p.EnOrden(e); }

	// T (hilo traductor). Traduce [desde, hasta) entero: los cortes quedan apuntados (en serie en la fase en orden).
	size_t Traducir(std::span<const Elemento> e, size_t desde, size_t hasta, Salida& out, Peticion&) const {
		const uint64_t t0 = AhoraNs();
		const uint32_t h  = Slot();
		auto&          x  = *m_hilos[h];
		auto&          st = (*m_estado)[h];
		out.trozo         = m_trozos.fetch_add(1, std::memory_order_relaxed);
		out.sec           = TexMt::Seccion::Abrir();
		if (!out.sec.ok()) { // (sin ranuras EBR: todo en serie)
			for (size_t i = desde; i < hasta; ++i) out.items.push_back(Corte(i, Trad::Motivo::GrabacionNoCubierta));
			out.t_ns = AhoraNs() - t0;
			return hasta;
		}
		Item cur;
		const auto abre = [&] {
			cur = Item {};
			st.plan.Limpia();
			x.Abre(&st.plan, m_p.Completado());
		};
		const auto cierra = [&] {
			cur.seg = x.Cierra(out.trozo);
			out.items.push_back(std::move(cur));
		};
		abre();
		for (size_t i = desde; i < hasta; ++i) {
			Trad::Motivo m = Trad::Motivo::PaseEspecial; // (no es una draw: en serie, en orden)
			if (m_p.EsDraw(e[i])) m = m_p.Traduce(h, x, e[i], i, st.plan, out.sec);
			if (m == Trad::Motivo::Ninguno) {
				cur.draws.push_back(i);
				continue;
			}
			cierra();
			out.items.push_back(Corte(i, m));
			abre();
		}
		cierra();
		out.t_ns = AhoraNs() - t0;
		return hasta;
	}

	void Materializar(const Peticion&) { EXIT("[mt] backendMt: Materializar sin peticion\n"); }

	void TraducirEnOrden(const Elemento& e, Salida&) {
		auto& g = Enganche::G();
		++g.en_orden;
		SerieMedida(e);
	}
	void TraducirUnoEnSerie(const Elemento& e, Salida&) { SerieMedida(e); }

	// Hilo de render, en orden: une todo el trozo (ver la cabecera). Nunca pide re-traducir: SIZE_MAX.
	size_t MaterializarAciertos(Salida& out) {
		auto& g = Enganche::G();
		if (m_e == nullptr) EXIT("[mt] backendMt: MaterializarAciertos sin Procesar\n");
		if (m_ctl.seccion_cerrada) out.sec.Cerrar(); // (control I-c)
		g.t_ns += out.t_ns;
		out.t_ns = 0;
		for (; out.hecho < out.items.size(); ++out.hecho) {
			Item& it = out.items[out.hecho];
			[[maybe_unused]] auto ambito = m_p.AmbitoUnion();
			if (it.corte) {
				++g.cortes[static_cast<size_t>(it.motivo)];
				SerieMedida((*m_e)[it.elem]);
				continue;
			}
			if (!it.seg.seg.draws) {
				GrabacionKyty::Suelta(it.seg);
				continue;
			}
			const uint64_t t0 = AhoraNs();
			// 1. PROHIBIDO GRABAR: prevalidar todas las draws sin efectos; si algo pide grabar, el segmento entero a serie
			// antes de materializar nada.
			if (!Prevalida(it)) {
				GrabacionKyty::Suelta(it.seg);
				g.union_ns += AhoraNs() - t0;
				for (const size_t d: it.draws) SerieMedida((*m_e)[d]);
				continue;
			}
			GrabacionKyty::Union u = m_p.Union();
			u.seccion               = &out.sec;
			u.prevalidado           = !m_ctl.sin_prevalidar;
			m_p.AntesDeUnir(it.seg, u);
			std::optional<PipelineMt::CuentaCerrojo> cerrojo; // (control I-a: un cerrojo de la cache tomado)
			if (m_ctl.union_en_cerrojo) cerrojo.emplace();
			const auto fallo = GrabacionKyty::CompruebaUnion(u, true);
			if (fallo != GrabacionKyty::FalloUnion::Ninguno) {
				cerrojo.reset();
				++m_violaciones;
				m_p.Viola(fallo); // (el emulador sale aqui)
				GrabacionKyty::Suelta(it.seg);
				g.union_ns += AhoraNs() - t0;
				for (const size_t d: it.draws) SerieMedida((*m_e)[d]);
				continue;
			}
			if (m_verifica) {
				Verifica(out, it, u);
				cerrojo.reset();
				GrabacionKyty::Suelta(it.seg); // (el juego usa la salida serial)
				g.union_ns += AhoraNs() - t0;
				for (const size_t d: it.draws) SerieMedida((*m_e)[d]);
				continue;
			}
			// 2. Descartes de la union (sin efectos salvo la promocion): ANTES de materializar, para que sus draws vayan
			// enteras por la serie.
			if (GrabacionKyty::SeDescartaria(m_p.Primario(), it.seg, u)) {
				cerrojo.reset();
				++g.descartes;
				GrabacionKyty::Suelta(it.seg);
				g.union_ns += AhoraNs() - t0;
				for (const size_t d: it.draws) SerieMedida((*m_e)[d]);
				continue;
			}
			// 3. Materializar en orden (transiciones de AcquireRenderTargets y de texturas: ninguna graba, lo aseguro la prevalidacion).
			size_t hechas = 0;
			bool   termino = false;
			const size_t tope = m_ctl.particion_mala ? (it.draws.size() + 1) / 2 : it.draws.size();
			for (; hechas < tope && !termino; ++hechas) termino = m_p.Materializa((*m_e)[it.draws[hechas]], it.draws[hechas]);
			if (m_ctl.particion_mala && !termino) { // (control: media materializada y luego TODO a serie)
				cerrojo.reset();
				GrabacionKyty::Suelta(it.seg);
				g.union_ns += AhoraNs() - t0;
				for (const size_t d: it.draws) SerieMedida((*m_e)[d]);
				continue;
			}
			if (termino) { // (incoherente con la prevalidacion: no deberia pasar nunca)
				cerrojo.reset();
				++g.incoherentes;
				++m_violaciones;
				m_p.Viola(GrabacionKyty::FalloUnion::PrevalidaIncoherente); // (el emulador sale aqui)
				GrabacionKyty::Suelta(it.seg);
				g.union_ns += AhoraNs() - t0;
				for (size_t k = 0; k + 1 < hechas; ++k) GrabaMaterializadaMedida((*m_e)[it.draws[k]], it.draws[k]);
				if (m_p.EsDraw((*m_e)[it.draws[hechas - 1]])) ++g.draws_serie, ++g.draws_total; // (la que termino)
				for (size_t k = hechas; k < it.draws.size(); ++k) SerieMedida((*m_e)[it.draws[k]]);
				continue;
			}
			u.materializado     = true;
			const uint64_t tick = m_p.TickEntrega();
			const bool     ok   = GrabacionKyty::Ejecuta(m_p.Primario(), m_pools, it.seg, tick, u);
			cerrojo.reset();
			g.union_ns += AhoraNs() - t0;
			if (!ok) { // (no deberia: SeDescartaria ya dio false y nada cambio; las draws ya estan materializadas)
				++g.descartes;
				++g.incoherentes;
				for (const size_t d: it.draws) GrabaMaterializadaMedida((*m_e)[d], d);
				continue;
			}
			m_p.Ejecutado(tick, it.seg, it.draws, *m_e);
			++g.segmentos;
			g.draws_orq += it.draws.size();
			g.draws_total += it.draws.size();
		}
		return SIZE_MAX;
	}

	ResultadoVerifica Verificar(std::span<const Elemento>, size_t, size_t, const Salida&) {
		ResultadoVerifica r;
		r.diferencias = std::exchange(m_dif_trozo, 0);
		return r;
	}

	void Unir(Salida&& out) {
		if (out.hecho != out.items.size()) EXIT("[mt] backendMt: Unir con segmentos sin unir\n");
		out.sec.Cerrar(); // (I-c: aqui, despues de la union y el Execute de todos sus segmentos)
	}

	// ---------------------------------------------------------------- hilo de render
	// Un envio: Procesar del orquestador con este backend. `e` vive hasta que vuelve.
	template <class Orq>
	void Procesa(Orq& orq, std::span<const Elemento> e) {
		auto&          g  = Enganche::G();
		const uint64_t t0 = AhoraNs();
		const uint64_t u0 = g.union_ns, s0 = g.serie_ns;
		m_e               = &e;
		const auto m      = orq.Procesar(e);
		m_e               = nullptr;
		g.trozos += m.trozos;
		g.verificados += m.verificados;
		g.diferencias += m.verifica_diferencias;
		const uint64_t total = AhoraNs() - t0, propio = (g.union_ns - u0) + (g.serie_ns - s0);
		g.espera_ns += total > propio ? total - propio : 0;
	}

	[[nodiscard]] uint64_t Violaciones() const noexcept { return m_violaciones; }

private:
	struct Estado {
		TexMt::PlanLayouts plan;
	};

	static uint64_t NuevoId() {
		static std::atomic<uint64_t> n {0};
		return n.fetch_add(1, std::memory_order_relaxed) + 1;
	}
	static Item Corte(size_t i, Trad::Motivo m) {
		Item c;
		c.corte  = true;
		c.elem   = i;
		c.motivo = m;
		return c;
	}

	// Indice del hilo traductor (cada hilo del orquestador toma uno la primera vez; nunca se comparte).
	[[nodiscard]] uint32_t Slot() const {
		thread_local uint64_t dueno = 0; // (id del backend, no su direccion: otro backend puede ocupar la misma)
		thread_local uint32_t slot  = 0;
		if (dueno != m_id) {
			slot  = m_siguiente.fetch_add(1, std::memory_order_relaxed);
			dueno = m_id;
			if (slot >= m_hilos.size()) EXIT("[mt] backendMt: mas hilos traductores que Hilos (%u)\n", slot);
		}
		return slot;
	}

	void SerieMedida(const Elemento& e) {
		auto&          g  = Enganche::G();
		const uint64_t t0 = AhoraNs();
		m_p.Serie(e);
		g.serie_ns += AhoraNs() - t0;
		if (m_p.EsDraw(e)) {
			++g.draws_serie;
			++g.draws_total;
		}
	}

	// (PROHIBIDO GRABAR) Prevalida las draws del segmento contra el estado actual, sin efectos. true: se puede materializar
	// y ejecutar; false: el segmento entero a serie (y por que, en los contadores).
	bool Prevalida(const Item& it) {
		auto& g = Enganche::G();
		m_usos.clear();
		for (const size_t d: it.draws) {
			m_pv.Limpia();
			bool         pidio = false;
			Prohibido::Punto punto = Prohibido::Punto::Otro;
			if (m_ctl.sin_ambito) {
				m_p.Prevalida((*m_e)[d], d, m_pv);
			} else {
				Prohibido::Ambito a;
				m_p.Prevalida((*m_e)[d], d, m_pv);
				pidio = a.necesita();
				punto = a.primero();
			}
			if (pidio) {
				++g.prohibido_seg;
				++g.prohibido_punto[std::min<size_t>(static_cast<size_t>(punto), g.prohibido_punto.size() - 1)];
				return false;
			}
			if (m_pv.termina) {
				++g.termina_seg;
				return false;
			}
			for (const auto& x: m_pv.usos) m_usos.push_back({x.id, x.asegurado, d});
		}
		if (m_ctl.sin_repetidos || m_usos.size() < 2) return true;
		std::sort(m_usos.begin(), m_usos.end(), [](const UsoD& a, const UsoD& b) { return a.id != b.id ? a.id < b.id : a.draw < b.draw; });
		for (size_t i = 0; i < m_usos.size();) {
			size_t j = i + 1;
			bool   todos = m_usos[i].asegurado, dos = false;
			for (; j < m_usos.size() && m_usos[j].id == m_usos[i].id; ++j) {
				todos = todos && m_usos[j].asegurado;
				dos   = dos || m_usos[j].draw != m_usos[i].draw;
			}
			if (dos && !todos) {
				++g.repetido_seg;
				return false;
			}
			i = j;
		}
		return true;
	}

	void GrabaMaterializadaMedida(const Elemento& e, size_t elem) {
		auto&          g  = Enganche::G();
		const uint64_t t0 = AhoraNs();
		m_p.GrabaMaterializada(e, elem);
		g.serie_ns += AhoraNs() - t0;
		++g.draws_serie;
		++g.draws_total;
	}

	void Verifica(const Salida& out, Item& it, const GrabacionKyty::Union& u) {
		if (GrabacionKyty::SeDescartaria(m_p.Primario(), it.seg, u)) { // (la union no lo ejecutaria: nada que comparar)
			++Enganche::G().descartes;
			return;
		}
		m_s.clear(), m_r.clear(), m_gs.clear(), m_gr.clear();
		m_p.NormalizaSecundario(it.seg, m_s, m_gs);
		m_p.SerieDescartada(it.seg, *m_e, it.draws, m_r, m_gr);
		const bool dl = m_s != m_r, dg = m_gs != m_gr;
		if (!dl && !dg) return;
		++m_dif_trozo;
		const std::string causa = dl ? m_p.Diferencia(m_s, m_r) : std::string("ganchos/efectos en otro orden o distintos");
		char linea[512];
		std::snprintf(linea, sizeof linea, "[mt-verifica] trozo %llu, elementos %zu-%zu del envio (%zu draws): %s: %s\n",
		              static_cast<unsigned long long>(out.trozo), it.draws.front(), it.draws.back(), it.draws.size(),
		              dl ? "llamadas Vulkan distintas" : "efectos/ganchos distintos", causa.c_str());
		m_p.Informa(linea);
	}

	P&                                                 m_p;
	MhSecondaries::Pools&                              m_pools;
	bool                                               m_verifica;
	Controles                                          m_ctl {};
	std::vector<std::unique_ptr<GrabacionKyty::Hilo>>  m_hilos;
	std::unique_ptr<std::vector<Estado>>               m_estado;
	mutable std::atomic<uint32_t>                      m_siguiente {0};
	const uint64_t                                     m_id = NuevoId();
	mutable std::atomic<uint64_t>                      m_trozos {0};
	const std::span<const Elemento>*                   m_e = nullptr;
	uint64_t                                           m_dif_trozo = 0, m_violaciones = 0;
	std::vector<uint64_t>                              m_s, m_r, m_gs, m_gr;
	struct UsoD {
		uint64_t id;
		bool     asegurado;
		size_t   draw;
	};
	Prevalidacion     m_pv;
	std::vector<UsoD> m_usos;
};

} // namespace Libs::Graphics::Mt::BackendMt

#endif
