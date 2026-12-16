// (int-compila1-fix) El arranque del weave como en el juego (KYTY_MT_WEAVE=1, 902789ec9 se cerraba en la carga): los 4
// workers (Weave::Workers sobre Weave::Reparto<1024, 16>, como mt/weaveKyty.cpp), el lector (Kyty.Foto) y el render en
// hilos reales, con DCBs de la carga: vacias, solo compute (sin draws: el lector corta en cada dispatch), flips sin draws,
// y despues draws. El executor del worker es un modelo con el MISMO contrato que RenderExecutor: su cache de emision
// (m_native_xpr) la crea solo NativeXprState (el camino normal de la serie); WeaveEmpiezaTramo y TableTry la desreferencian.
// Cerrojos y secciones REALES: BcMh::ReadSection (local/buffercache-mh.h), TejLinea::BrLock del catalogo (local/tej-linea.h)
// y Safepoint::Ebr (mt/safepoint.h).
// La excepcion: un acceso a memoria de verdad (SIGSEGV) recogido como el __except de mt/weaveSeh.cpp (siglongjmp: sin
// deshacer la pila ni correr destructores, como SEH con /EHsc). Tras ella, la limpieza real (SueltaSeccionesDeEsteHilo,
// SueltaLecturaDeEsteHilo, Ebr::Sale) y el weave apagado; el render sigue por la serie.
// Comprobaciones: 0 accesos nulos con el arreglo; todas las parcelas sueltas al final (refs 0, sin cuelgue); con excepciones
// metidas: cada una recogida, el weave apagado, el escritor del catalogo entra (< 1 s), la cache de buferes puede liberar y
// Para de la EBR para a los workers.
// Controles (la prueba DEBE dar FALLO): sin-arreglo (Arranca como 902789ec9: el worker sin cache de emision), sin-limpieza (tras la
// excepcion no se sueltan las secciones del hilo).
// uso: WeaveArranqueSim <semilla> <dcbs> [excepciones] [control: sin-arreglo | sin-limpieza]
#include "graphics/guest_gpu/mt/safepoint.h"
#include "graphics/guest_gpu/mt/weaveWorker.h"
#include "local/buffercache-mh.h"
#include "local/tej-linea.h"

#include <algorithm>
#include <atomic>
#include <chrono>
#include <csetjmp>
#include <csignal>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <memory>
#include <mutex>
#include <shared_mutex>
#include <string>
#include <thread>
#include <vector>

#include <unistd.h>

using namespace Libs::Graphics::Mt;
namespace W = Libs::Graphics::Mt::Weave;

static constexpr uint32_t BI = 1024, Ranuras = 16, Max = W::LlamadasMax;
static std::string g_control;

static uint64_t Mezcla(uint64_t x) {
	x ^= x >> 33; x *= 0xff51afd7ed558ccdull; x ^= x >> 33; x *= 0xc4ceb9fe1a85ec53ull; x ^= x >> 33;
	return x;
}

// ---- El __except de mt/weaveSeh.cpp en Linux: SIGSEGV -> siglongjmp (la pila no se deshace) ----
static thread_local sigjmp_buf          t_salto;
static thread_local volatile int        t_dentro = 0;
static thread_local volatile uintptr_t  t_dir    = 0;
static std::atomic<uint64_t>            g_segv_fuera {0};
static void Segv(int, siginfo_t* si, void*) {
	if (t_dentro == 0) { // (fuera de una llamada protegida: el juego se habria cerrado)
		g_segv_fuera.fetch_add(1);
		static const char m[] = "SIGSEGV fuera de una llamada protegida: el juego se cerraria\n";
		(void)!write(2, m, sizeof m - 1);
		_exit(3);
	}
	t_dir = reinterpret_cast<uintptr_t>(si->si_addr);
	siglongjmp(t_salto, 1);
}
template <class F>
static bool Llama(F& f) { // true: acabo; false: excepcion recogida (t_dir)
	t_dentro = 1;
	if (sigsetjmp(t_salto, 1) != 0) {
		t_dentro = 0;
		return false;
	}
	f();
	t_dentro = 0;
	return true;
}

// ---- El executor del worker: el contrato de RenderExecutor ----
static std::vector<uint64_t> g_falla_en; // (numeros de draw de los workers que lanzan la excepcion metida)
static std::atomic<uint64_t> g_draw_worker {0};
struct CacheEmision {
	uint64_t emit = 0;
};
static TejLinea::BrLock g_catalogo; // (el m_catalog_mutex de la serie: el worker lo lee compartido en TableTry)
struct Ex {
	std::unique_ptr<CacheEmision> native; // m_native_xpr: nulo hasta NativeXprState
	uint64_t                      dibujadas = 0;
	void HazWorker() { // WeaveHazWorker
		if (g_control != "sin-arreglo") native = std::make_unique<CacheEmision>(); // (int-compila1-fix: NativeXprState)
	}
	void EmpiezaTramo() { // WeaveEmpiezaTramo, como en 902789ec9 (sin la comprobacion nueva: si es nulo, acceso nulo)
		native->emit = 0;
	}
	bool DrawTry(uint64_t id, bool falla) { // WeaveDrawTry -> TableTry: lectura del catalogo y la cache de emision
		std::shared_lock<TejLinea::BrLock> l(g_catalogo);
		auto& c = *native;
		if (falla) *reinterpret_cast<volatile uint64_t*>(static_cast<uintptr_t>(0x40 + (id & 0xff))) = id; // la excepcion metida
		c.emit = id;
		++dibujadas;
		return (Mezcla(id) & 7u) != 0; // 1/8 huecos
	}
	void SueltaTrasExcepcion() { g_catalogo.SueltaLecturaDeEsteHilo(); } // WeaveSueltaTrasExcepcion
};

struct Entrada {
	uint64_t id = 0; // 0: no es draw de tabla
	bool     falla = false;
};
struct Lado {
	Entrada e[Max];
};
struct Tramos {
	std::vector<std::pair<uint32_t, uint32_t>> t; // (foto, n)
	int16_t                                     de[Max] {};
};
struct Estado;
struct Ejecutor {
	Ex       ex;
	uint32_t indice = 0;
	void     Hace(W::Parcela<BI>& p, W::Constructor<BI>& c, W::MideWorker& m);
};
struct Estado {
	W::Reparto<BI, Ranuras>                         rep;
	std::array<Lado, Ranuras>                       lado;
	std::array<Tramos, Ranuras>                     b3;
	W::Medidas                                      med;
	std::vector<std::unique_ptr<Ejecutor>>          ej;
	std::unique_ptr<W::Workers<Ejecutor, BI, Ranuras>> hilos;
	W::Anillo                                       esc;
	W::Liberados                                    lib;
	Safepoint::Ebr                                  ebr;
	uint64_t                                        sig = 0, dcb = 0;
	W::Parcela<BI>*                                 abierta = nullptr;
	uint32_t                                        n_abierta = 0, foto_ini = 0;
	std::atomic<bool>                               activo {false};
	std::atomic<uint64_t>                           excepciones {0}, sin_ranura {0}, parcelas {0}, draws_lector {0};
};
static Estado* g_e = nullptr;

void Ejecutor::Hace(W::Parcela<BI>& p, W::Constructor<BI>& c, W::MideWorker& m) {
	Lado&   l = g_e->lado[p.serie % Ranuras];
	Tramos& b = g_e->b3[p.serie % Ranuras];
	b.t.clear();
	for (auto& t: b.de) t = -1;
	// (el arranque de la parcela: con 902789ec9 este acceso era el nulo; protegido aqui como el resto)
	bool empezo = true;
	{
		auto ini = [&] { ex.EmpiezaTramo(); };
		if (!Llama(ini)) empezo = false, g_e->excepciones.fetch_add(1), g_e->activo.store(false), g_e->rep.Termina();
	}
	p.r.Empieza(g_e->esc, g_e->lib);
	(void)c.Abre(p.inicio);
	const uint32_t n = std::min<uint32_t>(p.fin - p.ini, Max);
	int32_t        ult = -2;
	for (uint32_t k = 0; empezo && k < n; ++k) {
		if (p.pasada.load(std::memory_order_relaxed) || !g_e->activo.load(std::memory_order_acquire)) break;
		const Entrada& e = l.e[k];
		m.llamadas.fetch_add(1, std::memory_order_relaxed);
		if (e.id == 0) {
			c.Descarta();
			(void)c.CierraTramo(W::Motivo::Paquete);
			continue;
		}
		bool ok = false, excepcion = false;
		if (g_e->ebr.Entra(1 + indice)) {
			auto cuerpo = [&] {
				const BcMh::ReadSection seccion;
				const uint64_t nd = g_draw_worker.fetch_add(1) + 1;
				bool falla = e.falla;
				for (const auto f: g_falla_en) falla |= f == nd;
				if (seccion.ok()) ok = ex.DrawTry(e.id, falla);
			};
			if (!Llama(cuerpo)) {
				if (g_control != "sin-limpieza") BcMh::SueltaSeccionesDeEsteHilo(), ex.SueltaTrasExcepcion();
				excepcion = true;
				g_e->excepciones.fetch_add(1);
				g_e->activo.store(false, std::memory_order_release);
				g_e->rep.Termina();
			}
			g_e->ebr.Sale(1 + indice);
		}
		if (excepcion) {
			c.Descarta();
			(void)c.CierraTramo(W::Motivo::Otro);
			b.t.clear();
			for (auto& t: b.de) t = -1;
			break;
		}
		if (ok) {
			if (ult == static_cast<int32_t>(k) - 1 && !b.t.empty()) ++b.t.back().second;
			else b.de[k] = static_cast<int16_t>(b.t.size()), b.t.push_back({p.ini + k, 1});
			ult = static_cast<int32_t>(k);
			if (!c.Abierto()) (void)c.Abre(p.inicio);
			(void)c.Hecho(k, k + 1, true, e.id);
		} else {
			c.Descarta();
			(void)c.CierraTramo(W::Motivo::Otro);
		}
	}
}

// ---- El lector (Kyty.Foto): LectorEmpiezaDcb / LectorDraw / LectorCorta de mt/weaveKyty.cpp ----
static void LectorCorta() {
	if (!g_e->activo.load() || g_e->abierta == nullptr) return;
	auto& p = *g_e->abierta;
	p.fin = p.ini + g_e->n_abierta, p.llamadas = g_e->n_abierta, p.draws = g_e->n_abierta;
	g_e->abierta = nullptr, g_e->n_abierta = 0;
	g_e->rep.Publica(p.serie);
}
static void LectorEmpiezaDcb(uint64_t dcb) {
	if (!g_e->activo.load()) return;
	LectorCorta();
	g_e->dcb = dcb;
}
static void LectorDraw(uint32_t foto, uint64_t id, bool falla) {
	if (!g_e->activo.load()) return;
	auto& e = *g_e;
	if (e.abierta != nullptr && foto != e.foto_ini + e.n_abierta) LectorCorta();
	if (e.abierta == nullptr) {
		const uint64_t k = e.sig;
		if (!e.rep.Libre(k)) return (void)e.sin_ranura.fetch_add(1);
		++e.sig;
		auto& p = e.rep.Ranura(k);
		p.estado.store(W::Parcela<BI>::Llenando, std::memory_order_relaxed);
		p.pasada.store(false, std::memory_order_relaxed);
		p.serie = k, p.ini = foto, p.fin = foto;
		p.r.listos.store(0, std::memory_order_relaxed);
		p.r.acabado.store(false, std::memory_order_relaxed);
		p.refs.store(2, std::memory_order_relaxed); // (RenderConsume(true))
		e.abierta = &p, e.n_abierta = 0, e.foto_ini = foto;
		e.parcelas.fetch_add(1);
	}
	e.lado[e.abierta->serie % Ranuras].e[e.n_abierta] = {id, falla};
	e.draws_lector.fetch_add(1);
	if (++e.n_abierta == Max) LectorCorta();
}

// ---- El render (serie): RenderParcela / RenderSuelta / FotoMtWeaveSueltaTodas ----
static uint64_t g_weave_sig = 0;
static W::Parcela<BI>* RenderParcela(uint64_t s) {
	if (g_e->rep.Publicadas() <= s) return nullptr;
	auto& p = g_e->rep.Ranura(s);
	return p.serie == s ? &p : nullptr;
}
static void RenderSuelta(uint64_t s) {
	if (auto* p = RenderParcela(s); p != nullptr) p->pasada.store(true), p->refs.fetch_sub(1, std::memory_order_acq_rel);
}
static void SueltaTodas() {
	while (RenderParcela(g_weave_sig) != nullptr) RenderSuelta(g_weave_sig++);
}

// Un DCB de la carga o del juego: la lista de paquetes (0 compute, 1 draw, 2 flip).
struct Dcb {
	std::vector<uint8_t>  paq;
	std::vector<uint64_t> id;
	std::vector<uint8_t>  falla;
};

int main(int argc, char** argv) {
	if (argc < 3) return std::printf("uso: WeaveArranqueSim <semilla> <dcbs> [excepciones] [control]\n"), 2;
	const uint64_t semilla = std::strtoull(argv[1], nullptr, 10);
	const uint32_t ndcb    = static_cast<uint32_t>(std::strtoul(argv[2], nullptr, 10));
	const uint32_t nexc    = argc > 3 ? static_cast<uint32_t>(std::strtoul(argv[3], nullptr, 10)) : 0;
	g_control              = argc > 4 ? argv[4] : "";
	struct sigaction sa {};
	sa.sa_sigaction = Segv;
	sa.sa_flags     = SA_SIGINFO | SA_NODEFER;
	sigaction(SIGSEGV, &sa, nullptr);
	sigaction(SIGBUS, &sa, nullptr);

	// DCBs: primero la carga (vacias, solo compute, flips sin draws), despues draws (parcelas de 1..300 draws, cortes).
	std::vector<Dcb> dcbs(ndcb);
	uint64_t         x = semilla * 0x9e3779b97f4a7c15ull + 1, id = 1;
	uint32_t         draws_tot = 0;
	for (uint32_t d = 0; d < ndcb; ++d) {
		auto&          dc   = dcbs[d];
		const uint32_t tipo = d < ndcb / 4 ? static_cast<uint32_t>(Mezcla(x++) % 3) : 3; // 0 vacia, 1 compute, 2 flip, 3 juego
		const uint32_t n    = tipo == 0 ? 0 : tipo == 1 ? 1 + Mezcla(x++) % 40 : tipo == 2 ? 1 : 1 + Mezcla(x++) % 300;
		for (uint32_t i = 0; i < n; ++i) {
			uint8_t t = tipo == 1 ? 0 : tipo == 2 ? 2 : Mezcla(x++) % 10 == 0 ? 0 : 1;
			dc.paq.push_back(t), dc.id.push_back(t == 1 && Mezcla(x++) % 16 != 0 ? id++ : 0), dc.falla.push_back(0);
			draws_tot += t == 1;
		}
	}
	// Excepciones metidas a proposito: en la draw numero N que hacen los workers (N al azar en las primeras 64), para que
	// se llegue siempre a ellas; tras la primera el weave se apaga.
	for (uint32_t e = 0; e < nexc; ++e) g_falla_en.push_back(1 + Mezcla(x++) % 64);

	// Arranca (mt/weaveKyty.cpp): 4 workers, cada uno su executor con WeaveHazWorker.
	g_e = new Estado();
	std::vector<Ejecutor*> ptr;
	for (uint32_t i = 0; i < 4; ++i) {
		auto e = std::make_unique<Ejecutor>();
		e->indice = i;
		e->ex.HazWorker();
		ptr.push_back(e.get());
		g_e->ej.push_back(std::move(e));
	}
	g_e->hilos = std::make_unique<W::Workers<Ejecutor, BI, Ranuras>>(g_e->rep, ptr, g_e->med);
	g_e->hilos->Arranca();
	g_e->activo.store(true);

	// Lector y render en hilos reales; el render nunca espera a una parcela (si no esta Hecha, la serie hace la draw).
	std::atomic<uint32_t> leidas {0}, dcb_leida {0}, dcb_lanzada {0};
	std::atomic<bool>     fin_lector {false};
	uint64_t              serie = 0, reproducidas = 0;
	std::thread           lector([&] {
        for (uint32_t d = 0; d < ndcb; ++d) {
            while (dcb_lanzada.load(std::memory_order_acquire) <= d) std::this_thread::yield(); // (la pasada la lanza el render)
            LectorEmpiezaDcb(d);
            const auto& dc = dcbs[d];
            for (uint32_t i = 0; i < dc.paq.size(); ++i) {
                if (dc.paq[i] == 1 && dc.id[i] != 0) LectorDraw(i, dc.id[i], dc.falla[i] != 0);
                else LectorCorta(); // (dispatch, flip, draw que no es de tabla)
                leidas.store(i + 1, std::memory_order_release);
            }
            LectorCorta();
            dcb_leida.store(d + 1, std::memory_order_release);
        }
        fin_lector.store(true);
    });
	for (uint32_t d = 0; d < ndcb; ++d) {
		while (dcb_leida.load(std::memory_order_acquire) < d) std::this_thread::yield(); // (la pasada de la DCB lanzada)
		SueltaTodas();
		dcb_lanzada.store(d + 1, std::memory_order_release);
		const auto& dc = dcbs[d];
		for (uint32_t i = 0; i < dc.paq.size(); ++i) {
			if (dc.paq[i] != 1) continue;
			if (!g_e->activo.load(std::memory_order_acquire)) { ++serie; continue; }
			for (auto* pc = RenderParcela(g_weave_sig); pc != nullptr && pc->fin <= i && pc->ini <= i; pc = RenderParcela(g_weave_sig)) RenderSuelta(g_weave_sig++);
			auto* pc = RenderParcela(g_weave_sig);
			if (pc != nullptr && pc->estado.load(std::memory_order_acquire) == W::Parcela<BI>::Hecha && i >= pc->ini && i < pc->fin &&
			    g_e->b3[pc->serie % Ranuras].de[i - pc->ini] >= 0)
				++reproducidas;
			else {
				++serie;
				const auto t0 = std::chrono::steady_clock::now(); // (lo que cuesta una draw en la serie: unos us)
				while (std::chrono::steady_clock::now() - t0 < std::chrono::microseconds(3)) {}
			}
		}
	}
	lector.join();
	SueltaTodas();
	// Al cerrar: los workers acaban (sin cuelgue) y todas las ranuras quedan libres.
	g_e->rep.Termina();
	std::atomic<bool> unidos {false};
	std::thread       union_([&] { g_e->hilos->Para(); unidos.store(true); });
	for (int t = 0; t < 2000 && !unidos.load(); ++t) std::this_thread::sleep_for(std::chrono::milliseconds(1));
	bool fallo = false;
	if (!unidos.load()) std::printf("FALLO: los workers no acaban (cuelgue)\n"), fallo = true, union_.detach();
	else union_.join();
	uint32_t ocupadas = 0;
	for (uint64_t k = 0; k < Ranuras; ++k) ocupadas += g_e->rep.Libre(k) ? 0 : 1;
	if (std::getenv("DEPURA") != nullptr)
		for (uint64_t k = 0; k < Ranuras; ++k)
			std::printf("ranura %llu: serie %llu estado %u refs %u ini %u fin %u\n", (unsigned long long)k, (unsigned long long)g_e->rep.Ranura(k).serie,
			            g_e->rep.Ranura(k).estado.load(), g_e->rep.Ranura(k).refs.load(), g_e->rep.Ranura(k).ini, g_e->rep.Ranura(k).fin);
	// Con el weave apagado por una excepcion, las parcelas que ya no se reparten se quedan (como en el juego: nadie las usa).
	if (g_e->excepciones.load() == 0 && ocupadas != 0) std::printf("FALLO: %u ranuras sin soltar\n", ocupadas), fallo = true;

	// Tras las excepciones: el escritor del catalogo entra, la cache de buferes libera y Para detiene a los workers.
	std::atomic<bool> escritor {false};
	std::thread       w([&] { g_catalogo.lock(); g_catalogo.unlock(); escritor.store(true); });
	for (int t = 0; t < 1000 && !escritor.load(); ++t) std::this_thread::sleep_for(std::chrono::milliseconds(1));
	const bool ok_escritor = escritor.load();
	if (ok_escritor) w.join(); else w.detach();
	const bool ok_buferes = BcMh::Reclaimable(BcMh::Retire());
	const bool ok_para    = g_e->ebr.Para(0, 2'000'000);
	g_e->ebr.Sigue();
	uint64_t dibujadas = 0;
	for (auto& e: g_e->ej) dibujadas += e->ex.dibujadas;
	const uint64_t exc = g_e->excepciones.load();
	std::printf("semilla %llu: dcbs %u (carga %u), draws %u, del lector %llu en %llu parcelas (sin ranura %llu); workers "
	            "dibujaron %llu; render: reproducidas %llu, serie %llu; excepciones metidas %u, recogidas %llu; weave %s; "
	            "escritor del catalogo %s, buferes %s, Para %s; SIGSEGV fuera %llu\n",
	            (unsigned long long)semilla, ndcb, ndcb / 4, draws_tot, (unsigned long long)g_e->draws_lector.load(),
	            (unsigned long long)g_e->parcelas.load(), (unsigned long long)g_e->sin_ranura.load(), (unsigned long long)dibujadas,
	            (unsigned long long)reproducidas, (unsigned long long)serie, nexc, (unsigned long long)exc,
	            g_e->activo.load() ? "encendido" : "APAGADO", ok_escritor ? "entra" : "BLOQUEADO", ok_buferes ? "liberables" : "RETENIDOS",
	            ok_para ? "para" : "NO PARA", (unsigned long long)g_segv_fuera.load());
	if (reproducidas + serie != draws_tot) std::printf("FALLO: draws del render %llu != %u\n", (unsigned long long)(reproducidas + serie), draws_tot), fallo = true;
	if (g_control.empty() || g_control == "sin-limpieza") {
		uint64_t primera = UINT64_MAX;
		for (const auto f: g_falla_en) primera = std::min(primera, f);
		// (tras la primera el weave se apaga: el resto no se llega a ejecutar; con 2 nucleos el render puede ir tan deprisa que
		// los workers no llegan a la draw metida: entonces no hay nada que comprobar)
		const bool metidas_vistas = nexc == 0 ? exc == 0 : g_draw_worker.load() < primera || exc >= 1;
		if (!metidas_vistas) std::printf("FALLO: excepciones recogidas %llu con %u metidas\n", (unsigned long long)exc, nexc), fallo = true;
		if (exc != 0 && g_e->activo.load()) std::printf("FALLO: weave encendido tras una excepcion\n"), fallo = true;
		if (!ok_escritor || !ok_buferes || !ok_para) std::printf("FALLO: cerrojos o secciones del hilo sin soltar\n"), fallo = true;
		if (nexc == 0 && dibujadas == 0 && draws_tot > 1000) std::printf("FALLO: ninguna draw del worker\n"), fallo = true;
	} else if (g_control == "sin-arreglo") { // (con 902789ec9 cada una de estas era el cierre del juego)
		if (exc != 0) std::printf("FALLO: el worker sin cache de emision desreferencia nulo en su primera parcela (%llu)\n", (unsigned long long)exc), fallo = true;
	}
	std::printf("%s\n", fallo ? "FALLO" : "OK");
	std::fflush(stdout);
	std::_Exit(fallo ? 1 : 0); // (hilos sueltos de los controles)
}
