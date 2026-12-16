// (int-weave-t, docs §40) Simulacion con hilos reales de mt/safepoint.h + mt/cacheT.h (tal cual): una serie y W hilos T sobre
// la MISMA cache. Los T resuelven y CREAN por la ruta de la serie (Politica::T), la serie borra (invalida), cambia el
// contenido (version: rehacer en su sitio con Safepoint o nodo nuevo + EBR) y crece la tabla, todo concurrente. La serie
// recorre las draws en orden: una draw grabada por T se usa SOLO si su prevalidacion pasa (equivalente a "skip": no se
// resuelve ni se graba otra vez); si no, la resuelve ella.
// Comprobaciones (0 fallos): cada draw ejecutada exactamente una vez; todo valor usado = el del contenido actual en el orden
// de la serie (oraculo); ningun T lee un nodo liberado, de otra clave o a medio escribir; ninguna parada > 50 us (+ margen
// de medida).
// Controles (deben dar fallos): 1 liberar sin diferir, 2 rehacer en su sitio sin Safepoint, 3 crecer sin Safepoint, 4 la
// serie usa una draw de T sin prevalidarla, 5 la serie se salta una draw que T no ejecuto.
// uso: CacheTSim <semilla> <draws> <hilos T> [control 0-4]
#include "graphics/guest_gpu/mt/cacheT.h"

#include <cstdio>
#include <cstdlib>
#include <random>
#include <thread>
#include <vector>

using namespace Libs::Graphics::Mt;

struct V {
	uint64_t a = 0, b = ~uint64_t {0};
};
struct H {
	size_t operator()(uint32_t k) const noexcept { return static_cast<size_t>(k) * 0x9e3779b1u; }
};
using C = CacheT::Cache<uint32_t, V, H>;

static V Crea(uint32_t k, uint64_t ver) {
	V v;
	v.a = (uint64_t {k} << 32u) | (ver & 0xffffffffu);
	v.b = ~v.a;
	return v;
}

struct Uso {
	const void* nodo;
	uint32_t k;
	uint64_t serial, version;
	V        valor;
};
struct Draw {
	uint32_t                 n = 0;
	uint32_t                 k[4] {};
	int                      ev = 0; // 0 nada, 1 cambia el contenido de evk, 2 borra evk (antes de la draw)
	uint32_t                 evk = 0;
	Uso                      uso[4] {};
	std::atomic<bool>        lista {false};
};

int main(int argc, char** argv) {
	const uint64_t semilla = argc > 1 ? std::strtoull(argv[1], nullptr, 10) : 1;
	const uint32_t D       = argc > 2 ? static_cast<uint32_t>(std::strtoul(argv[2], nullptr, 10)) : 1000000;
	const uint32_t W       = argc > 3 ? static_cast<uint32_t>(std::strtoul(argv[3], nullptr, 10)) : 2;
	const int      control = argc > 4 ? std::atoi(argv[4]) : 0;
	constexpr uint32_t NK  = 6000;
	Safepoint::Controles cs;
	cs.liberar_sin_diferir = control == 1;
	CacheT::Controles cc;
	cc.rehacer_sin_parar = control == 2;
	cc.crecer_sin_parar  = control == 3;
	const uint32_t SERIE = 0;
	Safepoint::Ebr ebr(cs);
	C              cache(ebr, 64, SERIE, cc); // pequena: crece muchas veces con T dentro

	std::vector<std::atomic<uint64_t>> ver(NK);
	for (auto& v: ver) v.store(1, std::memory_order_relaxed);
	std::vector<Draw> d(D);
	std::mt19937_64   rng(semilla);
	uint32_t          base = 0;
	for (uint32_t i = 0; i < D; ++i) {
		if (rng() % 3000 == 0) base = static_cast<uint32_t>(rng() % NK); // cambio de escena: claves nuevas
		d[i].n = 1 + static_cast<uint32_t>(rng() % 4);
		for (uint32_t j = 0; j < d[i].n; ++j) d[i].k[j] = (base + static_cast<uint32_t>(rng() % 700)) % NK;
		const uint64_t r = rng() % 1000;
		d[i].ev  = r < 8 ? 1 : r < 12 ? 2 : 0;
		d[i].evk = (base + static_cast<uint32_t>(rng() % 700)) % NK;
	}

	std::atomic<uint32_t> sig {0};
	std::atomic<uint64_t> fallos_t {0}, huecos {0}, grabadas {0};
	std::atomic<uint32_t> pos {0}; // draw por la que va la serie (los T no graban lo ya pasado)
	std::vector<std::thread> ts;
	for (uint32_t w = 0; w < W; ++w)
		ts.emplace_back([&, w] {
			const uint32_t id = 1 + w;
			for (;;) {
				const uint32_t t0 = sig.fetch_add(12, std::memory_order_relaxed);
				if (t0 >= D) break;
				for (uint32_t i = t0; i < t0 + 12 && i < D; ++i) {
					if (pos.load(std::memory_order_relaxed) > i) break;
					if (!ebr.Entra(id)) {
						huecos.fetch_add(1, std::memory_order_relaxed);
						continue;
					}
					bool ok = true;
					for (uint32_t j = 0; j < d[i].n && ok; ++j) {
						const uint32_t k  = d[i].k[j];
						const uint64_t vv = ver[k].load(std::memory_order_acquire);
						auto r = cache.Resuelve<CacheT::Politica::T>(k, vv, [](uint32_t kk, uint64_t v) { return Crea(kk, v); });
						if (r.res == CacheT::Res::Hueco) {
							ok = false;
							break;
						}
						// lo leido: vivo, de esta clave y entero
						if (r.nodo->magia != CacheT::VivoMagia || r.nodo->clave != k || r.valor.b != ~r.valor.a ||
						    (r.valor.a >> 32u) != k)
							fallos_t.fetch_add(1, std::memory_order_relaxed);
						d[i].uso[j] = {r.nodo, k, r.serial, r.version, r.valor};
					}
					// Dentro de la seccion lo leido sigue vivo y sin cambiar (EBR + Safepoint): se vuelve a mirar tras un rato
					// y se busca otra vez (la tabla tampoco puede haberse liberado).
					for (int s = 0; s < 64; ++s) asm volatile("");
					for (uint32_t j = 0; j < d[i].n && ok; ++j) {
						const auto* n = cache.Busca(d[i].uso[j].k);
						(void)n;
						const auto& u = d[i].uso[j];
						const auto* r = reinterpret_cast<const CacheT::Nodo<uint32_t, V>*>(u.nodo);
						if (r->magia != CacheT::VivoMagia || r->clave != u.k || r->serial != u.serial || r->valor.a != u.valor.a)
							fallos_t.fetch_add(1, std::memory_order_relaxed);
					}
					ebr.Sale(id);
					if (!ok) {
						huecos.fetch_add(1, std::memory_order_relaxed);
						continue;
					}
					grabadas.fetch_add(1, std::memory_order_relaxed);
					d[i].lista.store(true, std::memory_order_release);
				}
			}
		});

	uint64_t fallos = 0, de_t = 0, ejec = 0, prev_mal = 0;
	for (uint32_t i = 0; i < D; ++i) {
		pos.store(i, std::memory_order_relaxed);
		auto& x = d[i];
		if (x.ev == 1) ver[x.evk].fetch_add(1, std::memory_order_release);
		if (x.ev == 2) cache.Borra(x.evk);
		ebr.EntraSerie(SERIE);
		bool usa_t = false;
		if (x.lista.load(std::memory_order_acquire)) {
			usa_t = true;
			if (control != 4)
				for (uint32_t j = 0; j < x.n; ++j)
					if (!cache.Prevalida(x.uso[j].k, x.uso[j].serial, x.uso[j].version, ver[x.uso[j].k].load(std::memory_order_relaxed)))
						usa_t = false;
			if (!usa_t) ++prev_mal;
		}
		if (control == 5 && !usa_t && i % 97 == 0) { // (control 5: la serie se salta una draw que T no ejecuto)
			ebr.Sale(SERIE);
			continue;
		}
		for (uint32_t j = 0; j < x.n; ++j) {
			const uint32_t k  = x.k[j];
			const uint64_t vv = ver[k].load(std::memory_order_relaxed);
			V              v;
			if (usa_t) {
				v = x.uso[j].valor; // (skip: la serie no resuelve)
			} else {
				auto r = cache.Resuelve<CacheT::Politica::Serie>(k, vv, [](uint32_t kk, uint64_t q) { return Crea(kk, q); });
				v      = r.valor;
			}
			if (v.a != Crea(k, vv).a || v.b != ~v.a) ++fallos; // oraculo
		}
		++ejec, de_t += usa_t ? 1 : 0;
		ebr.Sale(SERIE);
		if ((i & 63u) == 0) (void)ebr.Recoge();
		if (i % 5000 == 4999) cache.Rehace(); // (estructural: tabla nueva con T dentro)
	}
	pos.store(D, std::memory_order_relaxed);
	for (auto& t: ts) t.join();
	const bool espera_ok = cache.bloqueo_max_ns <= Safepoint::LimiteNs; // (margen de medida del reloj)
	const uint64_t total = fallos + fallos_t.load() + (ejec != D ? 1 : 0) + (espera_ok ? 0 : 1);
	std::printf("CacheTSim semilla %llu draws %u T %u control %d: FALLOS %llu (oraculo %llu, lecturas T %llu) | draws desde T %.1f %% "
	            "(grabadas %llu, huecos %llu, prevalidacion fallida %llu) | paradas ok %llu fallidas %llu, bloqueo max de la serie %.1f us (sin lo que el SO quito al hilo: %.1f ms en total), privadas %llu, borrados pendientes %llu | "
	            "crecidas %llu, rehechos en su sitio %llu / nodo nuevo %llu, liberados %llu, pendientes %zu\n",
	            static_cast<unsigned long long>(semilla), D, W, control, static_cast<unsigned long long>(total),
	            static_cast<unsigned long long>(fallos), static_cast<unsigned long long>(fallos_t.load()),
	            100.0 * static_cast<double>(de_t) / D, static_cast<unsigned long long>(grabadas.load()),
	            static_cast<unsigned long long>(huecos.load()), static_cast<unsigned long long>(prev_mal),
	            static_cast<unsigned long long>(cache.paradas_ok), static_cast<unsigned long long>(cache.paradas_fallidas),
	            static_cast<double>(cache.bloqueo_max_ns) / 1000.0, static_cast<double>(cache.quitado_ns) / 1e6, static_cast<unsigned long long>(cache.privados), static_cast<unsigned long long>(cache.borrados_pendientes), static_cast<unsigned long long>(cache.crecidas),
	            static_cast<unsigned long long>(cache.rehechos_sitio), static_cast<unsigned long long>(cache.rehechos_nuevo),
	            static_cast<unsigned long long>(ebr.Liberados()), ebr.Pendientes());
	return total == 0 ? 0 : 1;
}
