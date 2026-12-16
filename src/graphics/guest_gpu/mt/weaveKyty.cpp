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
#include "local/local-platform.h"

#include <cstdio>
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
};
Estado*           g_e = nullptr; // (sin liberar tras Para: como g_rep_t; un hilo tardio aun puede leerlo)
std::atomic<bool> g_activo {false};

uint32_t EnvU(const char* n, uint32_t def) {
	const char* v = std::getenv(n);
	return v != nullptr && *v != '\0' ? static_cast<uint32_t>(std::strtoul(v, nullptr, 10)) : def;
}

} // namespace

void Ejecutor::Hace(ParcelaK& p, Weave::Constructor<BytesImagen>& c, Weave::MideWorker& m) {
	if (!nombrado) {
		char nombre[32];
		std::snprintf(nombre, sizeof nombre, "Kyty.Weave%u", indice + 1);
		LocalPlatform::SetThreadName(nombre);
		nombrado = true;
	}
	Lado& l = g_e->lado[p.serie % Ranuras];
	l.notas.Limpia();
	p.r.Empieza(g_e->escrituras_gpu, g_e->liberados); // (relojes ANTES de leer nada)
	(void)c.Abre(p.inicio);
	const uint32_t n = std::min<uint32_t>(p.fin - p.ini, Weave::LlamadasMax);
	for (uint32_t k = 0; k < n; ++k) {
		if (p.pasada.load(std::memory_order_relaxed)) break; // (el render ya paso: lo publicado sigue valiendo)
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
		ex->WeaveNotas(&l.notas, k);
		const bool ok = ex->WeaveTablaDraw(*e.sh, bloques, &escribe);
		ex->WeaveNotas(nullptr, 0);
		if (!ok) {
			l.notas.v.resize(l.notas_de[k][0]);
			c.Descarta();
			(void)c.CierraTramo(Weave::Motivo::Otro);
		} else {
			l.notas_de[k][1] = static_cast<uint32_t>(l.notas.v.size());
			l.bloques[k]     = {bloques[0], bloques[1]};
			if (!c.Abierto()) (void)c.Abre(p.inicio);
			if (!c.Hecho(e.paquete, e.paquete + 1, true, bloques[0])) break;
			m.draws_resueltas.fetch_add(1, std::memory_order_relaxed);
			if (c.DrawsTramo() >= Weave::TramoDraws) (void)c.CierraTramo(Weave::Motivo::Tope);
		}
		m.ns_llamada.fetch_add(Weave::AhoraNs() - t0, std::memory_order_relaxed);
	}
}

uint32_t Arranca(RenderContext& r) {
	if (g_e != nullptr || EnvU("KYTY_MT_WEAVE", 0) == 0) return 0;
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
		e->ex->WeaveHazWorker(e->anillo.get());
		e->pools = std::make_unique<MhSecondaries::Pools>(r.GetGraphics().device, r.GetGraphics().queue_family);
		e->lane  = &e->pools->ForThread(0);
		ptr.push_back(e.get());
		g_e->ej.push_back(std::move(e));
	}
	g_e->hilos = std::make_unique<Weave::Workers<Ejecutor, BytesImagen, Ranuras>>(g_e->rep, ptr, g_e->med);
	g_e->hilos->Arranca();
	g_activo.store(true, std::memory_order_release);
	std::printf("[mt-weave] B2: %u workers (nucleos %u), anillo %llu MiB cada uno (parcelas de %llu MiB), pool propio\n", n,
	            std::thread::hardware_concurrency(), (unsigned long long)(TablaPol::RingBytes >> 20u),
	            (unsigned long long)(TablaPol::SlabBytes >> 20u));
	std::fflush(stdout);
	return n;
}

void Para() {
	if (g_e == nullptr || !g_activo.exchange(false)) return;
	g_e->hilos->Para();
}
bool                                  Activo() noexcept { return g_activo.load(std::memory_order_acquire); }
Weave::Reparto<BytesImagen, Ranuras>* Cola() noexcept { return g_e != nullptr ? &g_e->rep : nullptr; }
Lado*                                 LadoDe(uint64_t serie) noexcept { return g_e != nullptr ? &g_e->lado[serie % Ranuras] : nullptr; }
const Weave::Medidas&                 Medidas() noexcept {
    static const Weave::Medidas vacias;
    return g_e != nullptr ? g_e->med : vacias;
}
int Linea(char* s, size_t n) {
	int k = Medidas().Linea(s, n);
	if (k > 0 && size_t(k) < n)
		k += std::snprintf(s + k, n - k, " | trad1 diferido: anotadas %llu aplicadas %llu rechazadas %llu sin prueba %llu",
		                   (unsigned long long)Trad1Dif::g_anotadas.load(std::memory_order_relaxed),
		                   (unsigned long long)Trad1Dif::g_aplicadas.load(std::memory_order_relaxed),
		                   (unsigned long long)Trad1Dif::g_rechazadas.load(std::memory_order_relaxed),
		                   (unsigned long long)Trad1Dif::g_sin_prueba.load(std::memory_order_relaxed));
	return k;
}

} // namespace Libs::Graphics::Mt::WeaveKyty

#else
namespace Libs::Graphics::Mt::WeaveKyty {
uint32_t                              Arranca(RenderContext&) { return 0; }
void                                  Para() {}
bool                                  Activo() noexcept { return false; }
Weave::Reparto<BytesImagen, Ranuras>* Cola() noexcept { return nullptr; }
Lado*                                 LadoDe(uint64_t) noexcept { return nullptr; }
const Weave::Medidas&                 Medidas() noexcept {
    static const Weave::Medidas vacias;
    return vacias;
}
int Linea(char* s, size_t n) { return n ? (s[0] = '\0', 0) : 0; }
} // namespace Libs::Graphics::Mt::WeaveKyty
#endif
