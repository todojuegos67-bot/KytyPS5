// (int-weave2-b2, docs §44) Los workers del weave en el emulador (mt/weaveKyty.h).
// Adaptado de DevList1454/KytyPS5 (weave-base, GPL-2): src/local/weave.cpp (Start: numero de workers e hilos;
// WorkerMain: el bucle de tickets), src/local/weave-worker.inc (por llamada: TableBlocks<Weave::Worker>).
#include "graphics/guest_gpu/mt/weaveKyty.h"

#ifdef KYTY_LOCAL_VULKAN_RECORDING
#include "graphics/guest_gpu/mt/tablaParcela.h"
#include "graphics/host_gpu/graphicContext.h"
#include "graphics/host_gpu/renderer/cache/streamBuffer.h"
#include "graphics/host_gpu/renderer/mhSecondaries.h"
#include "graphics/host_gpu/renderer/render.h"
#include "graphics/host_gpu/renderer/renderContext.h"
#include "graphics/guest_gpu/hardwareContext.h"
#include "local/local-platform.h"
#include "local/buffercache-mh.h"
#include "graphics/guest_gpu/mt/safepoint.h"
#include "graphics/guest_gpu/mt/weaveSeh.h"
#include "graphics/guest_gpu/mt/weaveHilo.h"
#include "local/tej-linea.h"

#include <algorithm>
#include <chrono>
#include <cstdio>
#include <utility>
#include <cstdlib>
#include <memory>
#include <thread>
#include <vector>

namespace Libs::Graphics::Mt::WeaveKyty {

namespace {

// Un worker: su executor, su anillo y su pool. Solo su hilo lo usa tras Arranca.
struct Ejecutor {
	std::unique_ptr<RenderExecutor>       ex;
	std::unique_ptr<StreamBuffer>         anillo;
	std::unique_ptr<MhSecondaries::Pools> pools;
	MhSecondaries::Lane*                  lane = nullptr;
	uint32_t                              indice = 0;
	bool                                  nombrado = false;
	std::vector<Trad1Dif::Uso>            usos;
	// (int-weave2-b3) Su vista de CommandBuffer (registros de la foto de cada draw, handle marcador) y sus copias.
	std::unique_ptr<CommandBuffer>        vista;
	std::unique_ptr<HW::Context>          ctx;
	std::unique_ptr<HW::UserConfig>       ucfg;
	std::unique_ptr<HW::Shader>           sh;
	void Hace(ParcelaK& p, Weave::Constructor<BytesImagen>& c, Weave::MideWorker& m);
};

struct Estado {
	Weave::Reparto<BytesImagen, Ranuras>                         rep;
	std::array<Lado, Ranuras>                                    lado;
	Weave::Medidas                                               med;
	std::vector<std::unique_ptr<Ejecutor>>                       ej;
	std::unique_ptr<Weave::Workers<Ejecutor, BytesImagen, Ranuras>> hilos;
	// (Los relojes de C: los escribe el render; aqui solo se leen antes de cada parcela.)
	Weave::Anillo    escrituras_gpu;
	Weave::Liberados liberados;
	Safepoint::Ebr   ebr; // (lector 0 = la serie; 1 + i = worker i)
	// El lector (solo su hilo): las copias de los HW::Shader por ranura y la parcela abierta.
	std::array<std::unique_ptr<HW::Shader[]>, Ranuras> copias;
	// (int-weave2-b3) Copias del lector del estado entero y la draw decodificada; la grabacion aparte y sus tramos por ranura.
	std::array<std::unique_ptr<HW::Context[]>, Ranuras>    ctxs;
	std::array<std::unique_ptr<HW::UserConfig[]>, Ranuras> ucfgs;
	std::array<std::unique_ptr<DrawW[]>, Ranuras>          dws;
	struct B3 {
		RenderExecutor::WeaveGrabacion grab;
		std::vector<TramoW>            tramos;
		int16_t                        tramo_de[Weave::LlamadasMax] {}; // (indice k -> tramo que empieza ahi, -1)
	};
	std::array<B3, Ranuras> b3;
	uint64_t  sig = 0, dcb = 0;
	ParcelaK* abierta = nullptr;
	uint32_t  n_abierta = 0, foto_ini = 0;
	std::atomic<uint64_t> sin_ranura {0}, publicadas_draws {0};
};
Estado*           g_e = nullptr;
std::atomic<bool> g_render_consume {false}; // (sin liberar tras Para: como g_rep_t; un hilo tardio aun puede leerlo)
std::atomic<bool> g_activo {false};

uint32_t EnvU(const char* n, uint32_t def) {
	const char* v = std::getenv(n);
	return v != nullptr && *v != '\0' ? static_cast<uint32_t>(std::strtoul(v, nullptr, 10)) : def;
}

// (int-compila1-fix) Una excepcion en un hilo del weave (worker o lector): al log (hilo, codigo, direccion con la base del
// modulo para el .map, parcela y draw) y el weave APAGADO; el juego sigue por la serie. Una linea por excepcion (16 como
// mucho).
std::atomic<uint32_t> g_excepciones {0};
void Excepcion(const char* quien, const WeaveSeh::Fallo& f, uint64_t parcela, uint32_t draw) {
	const bool estaba = g_activo.exchange(false, std::memory_order_acq_rel);
	if (g_e != nullptr) g_e->rep.Termina(); // (los workers acaban su parcela y salen de su bucle; Para los une)
	if (g_excepciones.fetch_add(1, std::memory_order_relaxed) >= 16) return;
	char d[384];
	(void)WeaveSeh::Describe(f, d, sizeof d);
	std::printf("[mt-weave] EXCEPCION en %s: %s; parcela %llu, draw %u -> la hace la serie; weave %s (el juego sigue)\n", quien, d,
	            static_cast<unsigned long long>(parcela), draw, estaba ? "APAGADO" : "ya apagado");
	std::fflush(stdout);
}

// (int-weave-fix2, docs §48) El render esperando el catalogo (CatalogWrite) a un lector: con el weave, los lectores son sus
// workers (una draw, ~1 us). >= 50 us se cuenta; >= 1 ms es un worker atascado (expropiado por el sistema, o esperando algo
// que no deberia): el weave se apaga (sus workers no vuelven a entrar; el que esta dentro sale al acabar su draw) y el juego
// sigue por la serie. Lo llama TejLinea::BrLock::lock en el hilo de render.
void AvisoCatalogo(uint64_t ns, bool sigue) {
	if (!sigue) {
		WeaveHilo::g_cat_esperas.fetch_add(1, std::memory_order_relaxed), WeaveHilo::g_cat_ns.fetch_add(ns, std::memory_order_relaxed);
		uint64_t m = WeaveHilo::g_cat_max_ns.load(std::memory_order_relaxed);
		while (ns > m && !WeaveHilo::g_cat_max_ns.compare_exchange_weak(m, ns, std::memory_order_relaxed)) {}
		return;
	}
	if (ns < 1'000'000 || !g_activo.exchange(false, std::memory_order_acq_rel)) return;
	WeaveHilo::g_atascos.fetch_add(1, std::memory_order_relaxed);
	if (g_e != nullptr) g_e->rep.Termina();
	std::printf("[mt-weave] ATASCO: el hilo de render lleva %.2f ms esperando el catalogo de tablas a un worker -> weave APAGADO (el juego sigue por la serie)\n",
	            static_cast<double>(ns) / 1e6);
	std::fflush(stdout);
}

} // namespace

void Ejecutor::Hace(ParcelaK& p, Weave::Constructor<BytesImagen>& c, Weave::MideWorker& m) {
	if (!nombrado) {
		char nombre[32];
		std::snprintf(nombre, sizeof nombre, "Kyty.Weave%u", indice + 1);
		LocalPlatform::SetThreadName(nombre);
		nombrado = true;
		WeaveHilo::t_worker = true; // (int-weave-fix2: no lee paginas vigiladas; native-xpr.inc)
	}
	Lado& l = g_e->lado[p.serie % Ranuras];
	auto& b = g_e->b3[p.serie % Ranuras]; // (int-weave2-b3)
	b.grab.Empieza(), b.tramos.clear();
	for (auto& t: b.tramo_de) t = -1;
	ex->WeaveGraba(&b.grab);
	ex->WeaveEmpiezaTramo(*vista);
	int32_t ult_ok = -2;
	l.notas.Limpia();
	l.resueltas = 0;
	p.r.Empieza(g_e->escrituras_gpu, g_e->liberados); // (relojes ANTES de leer nada)
	(void)c.Abre(p.inicio);
	const uint32_t n = std::min<uint32_t>(p.fin - p.ini, Weave::LlamadasMax);
	for (uint32_t k = 0; k < n; ++k) {
		if (p.pasada.load(std::memory_order_relaxed)) break; // (el render ya paso: lo publicado sigue valiendo)
		if (!g_activo.load(std::memory_order_acquire)) break; // (int-compila1-fix: weave apagado tras una excepcion)
		const Entrada& e  = l.e[k];
		const uint64_t t0 = Weave::AhoraNs();
		l.notas_de[k]     = {static_cast<uint32_t>(l.notas.v.size()), static_cast<uint32_t>(l.notas.v.size())};
		m.llamadas.fetch_add(1, std::memory_order_relaxed);
		if (e.sh == nullptr) { // no es una draw de tabla: la hace la serie
			c.Descarta();
			(void)c.CierraTramo(Weave::Motivo::Paquete);
			continue;
		}
		m.draws.fetch_add(1, std::memory_order_relaxed);
		std::array<vk::DeviceAddress, 2> bloques {};
		bool                             escribe = false;
		usos.clear();
		bool ok = false, excepcion = false;
		WeaveHilo::t_vigiladas = 0; // (int-weave-fix2) lecturas vigiladas rechazadas en ESTA draw
		if (!g_e->ebr.Entra(1 + indice)) { // (la serie pidio un punto seguro: esta draw la hace ella)
			TablaPol::Nota(TablaPol::Parada);
		} else {
			// (int-compila1-fix) La draw protegida con SEH: una excepcion no cierra el juego. Se anota (hilo, codigo, direccion
			// con la base del modulo), se sueltan las secciones de este hilo (sus destructores no corrieron), la draw queda como
			// hueco (la hace la serie) y el weave se apaga.
			auto cuerpo = [&] {
				const BcMh::ReadSection seccion; // (ningun Buffer que se vea aqui se destruye hasta salir)
				if (!seccion.ok()) {
					TablaPol::Nota(TablaPol::Concurrente);
				} else {
					ex->WeaveNotas(&l.notas, k);
					ex->WeaveUsos(&usos);
					if (e.dw == nullptr || e.dw->forma == 0 || e.ctx == nullptr || e.ucfg == nullptr) { // (int-weave2-b3)
						Aparte::Nota(Aparte::HForma);
					} else {
						if (ult_ok != static_cast<int32_t>(k) - 1) ex->WeaveEmpiezaTramo(*vista); // (tramo nuevo: nada ligado)
						*ctx = *e.ctx, *ucfg = *e.ucfg, *sh = *e.sh;
						vista->WeaveFija(*ctx, *ucfg, *sh);
						const DrawW& dw   = *e.dw;
						const auto   tipo = dw.tipo == 0 ? vk::IndexType::eUint16 : vk::IndexType::eUint32;
						const RenderExecutor::NativeXprDirectDraw dd {dw.indices, dw.cuenta, dw.instancias};
						ok = dw.forma == 1 ? ex->WeaveDrawTry(*vista, {}, dw.indices, dw.bytes_indices, tipo, &dd)
						                             : ex->WeaveDrawTry(*vista, {dw.args, dw.n_args}, dw.indices, dw.bytes_indices, tipo, nullptr);
					}
					(void)escribe;
					ex->WeaveUsos(nullptr);
					ex->WeaveNotas(nullptr, 0);
				}
			};
			WeaveSeh::Fallo fallo;
			if (!WeaveSeh::LlamaF(cuerpo, fallo)) {
				BcMh::SueltaSeccionesDeEsteHilo();
				ex->WeaveSueltaTrasExcepcion();
				ok = false, excepcion = true;
				char quien[48];
				std::snprintf(quien, sizeof quien, "Kyty.Weave%u (worker %u)", indice + 1, indice);
				Excepcion(quien, fallo, p.serie, k);
			}
			g_e->ebr.Sale(1 + indice);
		}
		if (excepcion) { // (nada de esta parcela va a la serie: sus tramos fuera; ella hace todas sus draws)
			l.notas.v.resize(l.notas_de[k][0]);
			c.Descarta();
			(void)c.CierraTramo(Weave::Motivo::Otro);
			b.tramos.clear();
			for (auto& t: b.tramo_de) t = -1;
			m.ns_llamada.fetch_add(Weave::AhoraNs() - t0, std::memory_order_relaxed);
			break;
		}
		if (ok) { // (int-weave2-b3) el tramo grabado: seguido del anterior, o uno nuevo desde esta foto
			const uint32_t llamada = b.grab.Llamadas() - 1;
			if (ult_ok == static_cast<int32_t>(k) - 1 && !b.tramos.empty()) ++b.tramos.back().n;
			else b.tramo_de[k] = static_cast<int16_t>(b.tramos.size()), b.tramos.push_back({&b.grab, e.paquete, llamada, 1, k});
			ult_ok = static_cast<int32_t>(k);
		}
		if (!ok) {
			l.notas.v.resize(l.notas_de[k][0]);
			c.Descarta();
			(void)c.CierraTramo(Weave::Motivo::Otro);
		} else {
			l.notas_de[k][1] = static_cast<uint32_t>(l.notas.v.size());
			l.bloques[k]     = {bloques[0], bloques[1]};
			if (!c.Abierto()) (void)c.Abre(p.inicio);
			// Las paginas que la draw lee (la prueba de C encuentra una escritura de la GPU posterior) y las que escribe.
			bool sitio = true;
			for (const auto& [dir, tam]: {std::pair {e.ib, e.ib_bytes}, std::pair {e.args, e.args_bytes}}) // IB y argumentos
				for (uint64_t pg = dir >> 12u; tam != 0 && pg <= (dir + tam - 1) >> 12u; ++pg) c.Lee(pg);
			for (const auto& u: usos)
				for (uint64_t pg = u.address >> 12u; pg <= (u.address + u.size - 1) >> 12u && sitio; ++pg) {
					c.Lee(pg);
					if (u.escrito) sitio = c.Escribe(pg, 1);
				}
			if (!sitio || !c.Hecho(e.paquete, e.paquete + 1, true, bloques[0])) break;
			++l.resueltas;
			m.draws_resueltas.fetch_add(1, std::memory_order_relaxed);
			if (c.DrawsTramo() >= Weave::TramoDraws) (void)c.CierraTramo(Weave::Motivo::Tope);
		}
		m.ns_llamada.fetch_add(Weave::AhoraNs() - t0, std::memory_order_relaxed);
	}
	ex->WeaveGraba(nullptr);
	b.grab.Publica(); // (int-weave2-b3) la serie la lee tras el estado Hecha (acquire)
}

bool Pedido() noexcept {
	static const bool pedido = EnvU("KYTY_MT_WEAVE", 0) != 0;
	return pedido;
}

uint32_t Arranca(RenderContext& r, const char* incompatible) {
	if (g_e != nullptr || !Pedido()) return 0;
	if (incompatible == nullptr && !BcMh::IndexOn()) incompatible = "falta KYTY_MT=1 (la EBR de la cache de buferes)";
	if (incompatible != nullptr) {
		static bool dicho = false;
		if (!std::exchange(dicho, true)) {
			std::printf("[mt-weave] KYTY_MT_WEAVE=1 APAGADO: %s esta encendido (comparten el catalogo y los papeles 1-4)\n",
			            incompatible);
			std::fflush(stdout);
		}
		return 0;
	}
	const uint32_t n = Weave::NumWorkers(std::thread::hardware_concurrency(), EnvU("KYTY_MT_WEAVE_WORKERS", 0));
	g_e              = new Estado();
	std::vector<Ejecutor*> ptr;
	for (uint32_t i = 0; i < n; ++i) {
		auto e    = std::make_unique<Ejecutor>();
		e->indice = i;
		e->ex     = std::make_unique<RenderExecutor>(r);
		// Su papel propio del catalogo: 1 + i (como los traductores de la especulacion; no a la vez que el modo 4).
		e->ex->ReadCatalogOf(r.DefaultRenderExecutor(), 1 + i);
		e->anillo = std::make_unique<StreamBuffer>(r.GetGraphics(), r.GetCommandScheduler(), MemoryUsage::Upload,
		                                           TablaPol::RingBytes,
		                                           AllFlags | vk::BufferUsageFlagBits::eShaderDeviceAddress);
		e->ex->WeaveHazWorker(e->anillo.get()); // (int-compila1-fix: crea tambien su cache de emision y su tabla)
		if (!e->ex->WeaveListo()) { // (no deberia: sin ellas el worker desreferenciaria nulo; el weave no arranca)
			std::printf("[mt-weave] KYTY_MT_WEAVE=1 APAGADO: el executor del worker %u quedo sin cache de emision\n", i);
			std::fflush(stdout);
			return 0; // (g_e se queda, sin hilos y apagado: no se reintenta en cada DCB)
		}
		e->vista = CommandBuffer::WeaveVista(r.GetCommandScheduler()); // (int-weave2-b3)
		e->ctx = std::make_unique<HW::Context>(), e->ucfg = std::make_unique<HW::UserConfig>(), e->sh = std::make_unique<HW::Shader>();
		e->pools = std::make_unique<MhSecondaries::Pools>(r.GetGraphics().device, r.GetGraphics().queue_family);
		e->lane  = &e->pools->ForThread(0);
		ptr.push_back(e.get());
		g_e->ej.push_back(std::move(e));
	}
	g_e->hilos = std::make_unique<Weave::Workers<Ejecutor, BytesImagen, Ranuras>>(g_e->rep, ptr, g_e->med);
	g_e->hilos->Arranca();
	TejLinea::g_aviso_espera.store(&AvisoCatalogo, std::memory_order_release); // (int-weave-fix2)
	g_activo.store(true, std::memory_order_release);
	std::printf("[mt-weave] B2: %u workers (nucleos %u), anillo %llu MiB cada uno (parcelas de %llu MiB), pool propio\n", n,
	            std::thread::hardware_concurrency(), (unsigned long long)(TablaPol::RingBytes >> 20u),
	            (unsigned long long)(TablaPol::SlabBytes >> 20u));
	std::fflush(stdout);
	return n;
}

void LectorEmpiezaDcb(uint64_t dcb) {
	if (!Activo()) return;
	LectorCorta();
	g_e->dcb = dcb;
}

void LectorCorta() {
	if (!Activo() || g_e->abierta == nullptr) return;
	auto& p = *g_e->abierta;
	p.fin = p.ini + g_e->n_abierta, p.llamadas = g_e->n_abierta, p.draws = g_e->n_abierta;
	g_e->publicadas_draws.fetch_add(g_e->n_abierta, std::memory_order_relaxed);
	g_e->abierta = nullptr, g_e->n_abierta = 0;
	g_e->rep.Publica(p.serie);
}

void LectorDraw(const HW::Shader& sh, uint32_t foto, uint64_t ib, uint64_t ib_bytes, uint64_t args, uint64_t args_bytes,
                const HW::Context* ctx, const HW::UserConfig* ucfg, const DrawW* dw) {
	if (!Activo()) return;
	auto& e = *g_e;
	if (e.abierta != nullptr && foto != e.foto_ini + e.n_abierta) LectorCorta(); // (no seguidas: otra parcela)
	if (e.abierta == nullptr) {
		const uint64_t k = e.sig;
		if (!e.rep.Libre(k)) { // (workers o render aun con ella: esta draw sin worker; nunca se espera)
			e.sin_ranura.fetch_add(1, std::memory_order_relaxed);
			return;
		}
		++e.sig;
		auto& p = e.rep.Ranura(k);
		p.estado.store(ParcelaK::Llenando, std::memory_order_relaxed);
		p.pasada.store(false, std::memory_order_relaxed);
		p.serie = k, p.ini = foto, p.fin = foto;
		p.r.listos.store(0, std::memory_order_relaxed);
		p.r.acabado.store(false, std::memory_order_relaxed);
		p.refs.store(g_render_consume.load(std::memory_order_relaxed) ? 2 : 1, std::memory_order_relaxed);
		e.lado[k % Ranuras].dcb = e.dcb;
		if (!e.copias[k % Ranuras]) e.copias[k % Ranuras] = std::make_unique<HW::Shader[]>(Weave::LlamadasMax);
		if (!e.ctxs[k % Ranuras]) { // (int-weave2-b3)
			e.ctxs[k % Ranuras]  = std::make_unique<HW::Context[]>(Weave::LlamadasMax);
			e.ucfgs[k % Ranuras] = std::make_unique<HW::UserConfig[]>(Weave::LlamadasMax);
			e.dws[k % Ranuras]   = std::make_unique<DrawW[]>(Weave::LlamadasMax);
		}
		e.abierta = &p, e.n_abierta = 0, e.foto_ini = foto;
	}
	const uint64_t k = e.abierta->serie;
	e.copias[k % Ranuras][e.n_abierta] = sh;
	const uint32_t j = e.n_abierta;
	const bool     b3 = ctx != nullptr && ucfg != nullptr && dw != nullptr && dw->forma != 0; // (int-weave2-b3)
	if (b3) e.ctxs[k % Ranuras][j] = *ctx, e.ucfgs[k % Ranuras][j] = *ucfg, e.dws[k % Ranuras][j] = *dw;
	e.lado[k % Ranuras].e[j] = {&e.copias[k % Ranuras][j], b3 ? &e.ctxs[k % Ranuras][j] : nullptr, b3 ? &e.ucfgs[k % Ranuras][j] : nullptr,
	                            b3 ? &e.dws[k % Ranuras][j] : nullptr, foto, ib, ib_bytes, args, args_bytes};
	if (++e.n_abierta == Weave::LlamadasMax) LectorCorta();
}

void LectorExcepcion(const WeaveSeh::Fallo& f) {
	Excepcion("Kyty.Foto (lector)", f, g_e != nullptr ? g_e->sig : 0, g_e != nullptr ? g_e->n_abierta : 0);
}

bool ParaWorkers() noexcept { return g_e == nullptr || !Activo() || g_e->ebr.Para(0, Safepoint::TopeNs); }
void SigueWorkers() noexcept {
	if (g_e != nullptr) g_e->ebr.Sigue();
}

void      RenderConsume(bool si) noexcept { g_render_consume.store(si, std::memory_order_relaxed); }
ParcelaK* RenderParcela(uint64_t serie) noexcept {
	if (g_e == nullptr || g_e->rep.Publicadas() <= serie) return nullptr;
	auto& p = g_e->rep.Ranura(serie);
	return p.serie == serie ? &p : nullptr;
}
bool RenderTramo(uint64_t serie, uint32_t foto, TramoW& t) noexcept {
	auto* p = RenderParcela(serie);
	if (p == nullptr || p->estado.load(std::memory_order_acquire) != ParcelaK::Hecha || foto < p->ini || foto >= p->fin) return false;
	const auto& b = g_e->b3[serie % Ranuras];
	const int16_t i = b.tramo_de[foto - p->ini];
	if (i < 0 || static_cast<size_t>(i) >= b.tramos.size()) return false;
	t = b.tramos[static_cast<size_t>(i)];
	return t.foto == foto;
}
void RenderSuelta(uint64_t serie) noexcept {
	if (auto* p = RenderParcela(serie); p != nullptr) {
		p->pasada.store(true, std::memory_order_relaxed);
		p->refs.fetch_sub(1, std::memory_order_acq_rel);
	}
}
bool AplicaTrad1Llamada(RenderExecutor& serie, uint64_t parcela, uint32_t llamada) {
	if (g_e == nullptr || llamada >= Weave::LlamadasMax) return false;
	const Lado& l = g_e->lado[parcela % Ranuras];
	for (uint32_t q = l.notas_de[llamada][0]; q < l.notas_de[llamada][1]; ++q) {
		if (serie.WeaveAplicaTrad1(l.notas.v[q])) {
			Trad1Dif::g_aplicadas.fetch_add(1, std::memory_order_relaxed);
		} else {
			Trad1Dif::g_rechazadas.fetch_add(1, std::memory_order_relaxed);
			return false;
		}
	}
	return true;
}

void Para() {
	if (g_e == nullptr) return; // (int-compila1-fix: tambien tras una excepcion, que ya lo apago: une los hilos)
	g_activo.store(false, std::memory_order_release);
	if (g_e->hilos) g_e->hilos->Para();
}
bool                                  Activo() noexcept { return g_activo.load(std::memory_order_acquire); }
Weave::Reparto<BytesImagen, Ranuras>* Cola() noexcept { return g_e != nullptr ? &g_e->rep : nullptr; }
Lado*                                 LadoDe(uint64_t serie) noexcept { return g_e != nullptr ? &g_e->lado[serie % Ranuras] : nullptr; }
const Weave::Medidas&                 Medidas() noexcept {
    static const Weave::Medidas vacias;
    return g_e != nullptr ? g_e->med : vacias;
}
void LogCada5s() {
	static auto ultimo = std::chrono::steady_clock::now();
	const auto  ahora  = std::chrono::steady_clock::now();
	if (ahora - ultimo < std::chrono::seconds(5)) return;
	ultimo = ahora;
	char linea[2048];
	if (Linea(linea, sizeof linea) > 0) std::printf("%s\n", linea), std::fflush(stdout);
}
int Linea(char* s, size_t n) {
	int k = Medidas().Linea(s, n);
	if (g_e != nullptr && k > 0 && size_t(k) < n)
		k += std::snprintf(s + k, n - k, " | lector: draws a parcelas %llu, sin ranura %llu",
		                   (unsigned long long)g_e->publicadas_draws.load(std::memory_order_relaxed),
		                   (unsigned long long)g_e->sin_ranura.load(std::memory_order_relaxed));
	if (k > 0 && size_t(k) < n)
		k += std::snprintf(s + k, n - k, " | trad1 diferido: anotadas %llu aplicadas %llu rechazadas %llu sin prueba %llu",
		                   (unsigned long long)Trad1Dif::g_anotadas.load(std::memory_order_relaxed),
		                   (unsigned long long)Trad1Dif::g_aplicadas.load(std::memory_order_relaxed),
		                   (unsigned long long)Trad1Dif::g_rechazadas.load(std::memory_order_relaxed),
		                   (unsigned long long)Trad1Dif::g_sin_prueba.load(std::memory_order_relaxed));
	if (k > 0 && size_t(k) < n) // (int-weave-fix2)
		k += std::snprintf(s + k, n - k,
		                   " | fix2: V# limpios por el indice MH %llu (sin probar %llu), adjuntos diferidos a la serie %llu (rechazados en orden %llu),"
		                   " draws con pagina vigilada (hueco, sin falta) %llu | ESPERAS DE LA SERIE al catalogo >= 50 us: %llu, %.3f ms en total,"
		                   " la mayor %.1f us, atascos (>= 1 ms, weave apagado) %llu%s",
		                   (unsigned long long)WeaveHilo::g_limpio_mh.load(std::memory_order_relaxed),
		                   (unsigned long long)WeaveHilo::g_limpio_fallos.load(std::memory_order_relaxed),
		                   (unsigned long long)WeaveHilo::g_adjuntos_dif.load(std::memory_order_relaxed),
		                   (unsigned long long)WeaveHilo::g_adjuntos_rech.load(std::memory_order_relaxed),
		                   (unsigned long long)WeaveHilo::g_vigiladas_draws.load(std::memory_order_relaxed),
		                   (unsigned long long)WeaveHilo::g_cat_esperas.load(std::memory_order_relaxed),
		                   static_cast<double>(WeaveHilo::g_cat_ns.load(std::memory_order_relaxed)) / 1e6,
		                   static_cast<double>(WeaveHilo::g_cat_max_ns.load(std::memory_order_relaxed)) / 1e3,
		                   (unsigned long long)WeaveHilo::g_atascos.load(std::memory_order_relaxed), Activo() ? "" : " | weave APAGADO");
	return k;
}

} // namespace Libs::Graphics::Mt::WeaveKyty

#else
namespace Libs::Graphics::Mt::WeaveKyty {
bool                                  Pedido() noexcept { return false; }
uint32_t                              Arranca(RenderContext&, const char*) { return 0; }
void                                  LectorEmpiezaDcb(uint64_t) {}
void                                  LectorDraw(const HW::Shader&, uint32_t, uint64_t, uint64_t, uint64_t, uint64_t) {}
bool                                  ParaWorkers() noexcept { return true; }
void                                  SigueWorkers() noexcept {}
void                                  LectorCorta() {}
void                                  LectorExcepcion(const WeaveSeh::Fallo&) {}
void                                  RenderConsume(bool) noexcept {}
ParcelaK*                             RenderParcela(uint64_t) noexcept { return nullptr; }
void                                  RenderSuelta(uint64_t) noexcept {}
bool                                  AplicaTrad1Llamada(RenderExecutor&, uint64_t, uint32_t) { return false; }
void                                  Para() {}
bool                                  Activo() noexcept { return false; }
Weave::Reparto<BytesImagen, Ranuras>* Cola() noexcept { return nullptr; }
Lado*                                 LadoDe(uint64_t) noexcept { return nullptr; }
const Weave::Medidas&                 Medidas() noexcept {
    static const Weave::Medidas vacias;
    return vacias;
}
int Linea(char* s, size_t n) { return n ? (s[0] = '\0', 0) : 0; }
void LogCada5s() {}
} // namespace Libs::Graphics::Mt::WeaveKyty
#endif
