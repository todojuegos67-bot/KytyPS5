// (kyty-base-multihilo, hitos 1 y 2 de 3c, docs §34) Modelo de la pasada (T, hilo Kyty.Foto) y de la serie (hilo de
// render) con mt/datosDraw.h, mt/corteT.h y mt/ejecuta.h TAL CUAL, cableados como graphicsRun.cpp / extractorKyty.cpp:
//   T: por paquete, dispatch -> CorteT (cierra el segmento abierto); draw grabable -> CorteT::Decide (flip / AfterDraw /
//      direct_run / XPR) antes de grabar; si sigue: Almacen::Nueva, "graba", llena SUS datos (rangos, usos, bindings,
//      epoca de flips, paquete, segmento) y publica la foto (release). Draw no grabada: cierra el segmento.
//   Serie: espera la foto (acquire), lee los datos de la foto (Almacen::Lee), Ejecuta::Paso con datos_ok (mismo paquete,
//      mismo segmento, misma epoca de flips). Los flips se publican tambien DURANTE la DCB (la pasada va por delante).
// Comprueba (oraculo independiente de CorteT): los datos de cada draw grabada son los de SU paquete (nada pisado); ninguna
// draw grabada con destino de flip, run o XPR posibles en la serie; ningun dispatch entre dos draws del mismo segmento;
// draws marcadas en la serie con epoca de flips cambiada: 0; memoria: entradas reservadas <= Tope y <= Recorte al empezar
// cada DCB; sobre el tope, la draw no se graba.
// Controles (detectados): dato pisado (un solo hueco reutilizado), corte omitido en dispatch / flip / AfterDraw /
// direct_run / XPR, datos sin comprobar la epoca, y con hilos (TSan) publicar la foto antes de escribir sus datos.
// g++ -std=c++20 -O2 -I src tests/CorteDatosSim.cpp -o /tmp/cdsim -lpthread && /tmp/cdsim 1000000 3
// clang++ -std=c++20 -O1 -g -fsanitize=thread -I src tests/CorteDatosSim.cpp -o /tmp/cdtsan && /tmp/cdtsan hilos 20000 3
#include "graphics/guest_gpu/mt/corteT.h"
#include "graphics/guest_gpu/mt/datosDraw.h"
#include "graphics/guest_gpu/mt/ejecuta.h"

#include <atomic>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <random>
#include <thread>
#include <vector>

namespace D = Libs::Graphics::Mt::DatosDraw;
namespace C = Libs::Graphics::Mt::CorteT;
namespace E = Libs::Graphics::Mt::Ejecuta;

struct Bind { // (PreparedBindings de juguete: con memoria propia, como sus vectores)
	std::vector<uint32_t> w;
	bool operator==(const Bind&) const = default;
};
using Dat = D::Datos<Bind>;

struct Paquete {
	uint32_t pal[2] {};   // [0] cabecera; la direccion de pal es el "paquete"
	bool     draw = true;
	bool     grabable = false; // el extractor/sondeo/Graba no cortan
	bool     flip = false;     // un destino de color solapa un flip (en la tabla)
	bool     flip_tarde = false; // el flip se publica en la serie justo antes de esta draw (la pasada no lo vio)
};

struct Foto {
	const uint32_t* paquete = nullptr;
	bool            grabada = false;
	uint64_t        seg     = 0;
	uint32_t        datos   = D::Ninguno;
};

struct Control {
	C::Controles corte;
	bool pisado = false, sin_epoca = false, publica_antes = false;
};

struct Cfg {
	bool captura = false, run_serie = false, xpr_serie = false;
};

static void Esperado(const Paquete& p, uint64_t seg, Dat& d) { // lo que la draw de ESTE paquete deja en sus datos
	const uint64_t k = (reinterpret_cast<uintptr_t>(p.pal) >> 3) * 0x9E3779B97F4A7C15ull + p.pal[1];
	d.Limpia();
	d.paquete = p.pal, d.seg = seg;
	const uint32_t nr = 1 + static_cast<uint32_t>(k % 5), nu = static_cast<uint32_t>((k >> 8) % 4);
	for (uint32_t i = 0; i < nr; ++i) d.rangos.push_back({k + i * 4096, 64 + i, static_cast<D::Clase>(i % 5), false});
	for (uint32_t i = 0; i < nu; ++i) d.usos.push_back({k ^ i, i, static_cast<uint8_t>(i & 3), k >> i});
	d.v.w.assign(1 + (k >> 16) % 7, static_cast<uint32_t>(k));
	d.ps = (k & 1) != 0;
	if (d.ps) d.px.w.assign(1 + (k >> 20) % 5, static_cast<uint32_t>(k >> 32));
}

struct Mundo {
	std::vector<Paquete>     dcb;
	std::vector<Foto>        fotos;
	std::atomic<size_t>      publicadas {0};
	std::atomic<uint64_t>    epoca {0}; // (mt/flips.h: par = estable)
	D::Almacen<Dat>          al;
	uint64_t                 orden = 0;
	Cfg                      cfg;
};

// T (la pasada). Devuelve las draws sobre el tope.
static void Pasada(Mundo& m, const Control& ctl, uint64_t& sobre) {
	m.al.NuevaDcb();
	uint64_t seg_draws = 0;
	const auto cierra = [&] {
		if (seg_draws != 0) ++m.orden, seg_draws = 0;
	};
	Dat tmp; // (el thread_local de GrabaUltimaDeFoto: la draw siguiente lo pisa)
	for (size_t i = 0; i < m.dcb.size(); ++i) {
		const auto& p = m.dcb[i];
		auto&       f = m.fotos[i];
		f = {};
		f.paquete = p.pal;
		if (!p.draw) {
			if (C::Decide({.es_draw = false}, ctl.corte) == C::Razon::Dispatch) cierra();
		} else if (p.grabable) {
			C::Entrada e;
			e.cabecera = p.pal[0], e.destino_flip = p.flip, e.captura_fg = m.cfg.captura;
			e.run_serie = m.cfg.run_serie, e.xpr_serie = m.cfg.xpr_serie;
			if (C::Decide(e, ctl.corte) == C::Razon::Ninguna) {
				uint32_t idx = D::Ninguno;
				Dat*     d   = ctl.pisado ? (m.al.Usadas() == 0 ? m.al.Nueva(idx) : const_cast<Dat*>(m.al.Lee(0))) : m.al.Nueva(idx);
				if (ctl.pisado) idx = 0;
				if (d == nullptr) {
					++sobre;
				} else {
					Esperado(p, m.orden, tmp);
					tmp.epoca_flips = m.epoca.load(std::memory_order_acquire);
					f.grabada = true, f.seg = m.orden, f.datos = idx, ++seg_draws;
					if (ctl.publica_antes) m.publicadas.store(i + 1, std::memory_order_release);
					*d = tmp;
					if (ctl.publica_antes) continue;
				}
			}
		}
		if (p.draw && !f.grabada) cierra();
		m.publicadas.store(i + 1, std::memory_order_release);
	}
	cierra();
}

struct Res {
	uint64_t draws = 0, grabadas = 0, marcadas = 0, fallos = 0, sobre = 0, segs = 0;
	char     por[96] = "";
	void     Fallo(const char* q) {
        if (por[0] == 0) std::snprintf(por, sizeof por, "%s", q);
        ++fallos;
	}
};

// La serie (hilo de render).
static void Serie(Mundo& m, const Control& ctl, E::Hilo& h, Res& r) {
	E::Anota(h), h.seg = 0;
	Dat esp;
	bool     prev_grab = false;
	uint64_t prev_seg = 0;
	bool     disp_entre = false;
	for (size_t i = 0; i < m.dcb.size(); ++i) {
		while (m.publicadas.load(std::memory_order_acquire) <= i) std::this_thread::yield();
		const auto& p = m.dcb[i];
		const auto& f = m.fotos[i];
		E::Anota(h);
		if (!p.draw) {
			(void)E::Paso(p.pal, false, true, false, 0, h);
			disp_entre = true;
			continue;
		}
		if (p.flip_tarde) m.epoca.fetch_add(2, std::memory_order_acq_rel); // (Flips::Publica en la serie: el flip de este fotograma)
		++r.draws;
		const Dat* d  = f.grabada ? m.al.Lee(f.datos) : nullptr;
		const uint64_t ep = m.epoca.load(std::memory_order_acquire);
		const bool ok = d != nullptr && d->paquete == p.pal && d->seg == f.seg && (ctl.sin_epoca || d->epoca_flips == ep);
		const uint64_t dm0 = h.c.datos_mal;
		const bool     empezado = h.ult == f.seg + 1 && h.devuelto != f.seg + 1; // (hito 6: segmento ya ejecutado)
		(void)E::Paso(p.pal, true, true, f.grabada, f.seg, h, ok);
		if (f.grabada) {
			++r.grabadas;
			// oraculo (independiente de CorteT)
			const bool run = m.cfg.run_serie && p.pal[0] == 0xc0032500u;
			const bool xpr = m.cfg.xpr_serie && (p.pal[0] == 0xc0032500u || p.pal[0] == 0xc0083800u || p.pal[0] == 0xc0012d00u ||
			                                     p.pal[0] == 0xc0032400u || p.pal[0] == 0xc0042700u || p.pal[0] == 0xc0033500u);
			if (p.flip && m.cfg.captura) r.Fallo("grabada en el pase de flip (AfterDraw)");
			if (p.flip && !m.cfg.captura) r.Fallo("grabada con destino de flip");
			if (run) r.Fallo("grabada candidata a direct_run");
			if (xpr) r.Fallo("grabada candidata a XPR/tabla");
			if (prev_grab && prev_seg == f.seg && disp_entre) r.Fallo("dispatch dentro de un segmento");
			if (d == nullptr) r.Fallo("grabada sin datos");
			else {
				Esperado(p, f.seg, esp);
				if (!(d->rangos == esp.rangos && d->usos == esp.usos && d->v == esp.v && d->ps == esp.ps && (!esp.ps || d->px == esp.px) &&
				      d->paquete == esp.paquete && d->seg == esp.seg))
					r.Fallo("datos de otra draw (pisados)");
			}
			if (h.marcada) {
				++r.marcadas;
				// (hito 6) salvo en un segmento ya empezado (ejecutado en su primera draw): grabarla otra vez la dibujaria dos veces
				if (d == nullptr || (d->epoca_flips != ep && !empezado)) r.Fallo("marcada con epoca de flips cambiada");
			} else if (h.c.datos_mal == dm0) r.Fallo("grabada sin marcar ni contar");
		}
		prev_grab = f.grabada, prev_seg = f.seg, disp_entre = false;
	}
	if (m.al.Reservadas() > D::Almacen<Dat>::Tope) r.Fallo("memoria sobre el tope");
}

static const uint32_t kCab[] = {0xc0032500u, 0xc0083800u, 0xc0012d00u, 0xc0032400u, 0xc0042700u, 0xc0033500u,
                                0xc0042600u, 0xc0022d00u, 0xc0011100u};

static void Genera(std::mt19937_64& rng, Mundo& m) {
	const bool grande = rng() % 50 == 0; // (DCB sobre el tope de datos)
	const size_t n = grande ? D::Almacen<Dat>::Tope + 1 + rng() % 3000 : 1 + rng() % 600;
	m.dcb.resize(n);
	m.fotos.assign(n, {});
	m.cfg.captura = rng() % 2, m.cfg.run_serie = rng() % 4 == 0, m.cfg.xpr_serie = rng() % 4 == 0;
	const uint32_t pg = grande ? 100 : static_cast<uint32_t>(rng() % 101);
	for (auto& p: m.dcb) {
		p = {};
		const uint32_t x = static_cast<uint32_t>(rng() % 100);
		p.draw = grande || x >= 6;
		p.pal[0] = kCab[rng() % (sizeof kCab / sizeof kCab[0])];
		p.pal[1] = static_cast<uint32_t>(rng());
		p.grabable = p.draw && rng() % 100 < pg;
		p.flip = p.draw && rng() % 25 == 0;
		p.flip_tarde = p.draw && rng() % 20000 == 0; // (Publica solo cambia la epoca con una direccion nueva)
	}
}

static uint64_t Corre(uint64_t n_draws, uint64_t semilla, const Control& ctl, bool hilos, bool quiet) {
	std::mt19937_64 rng(semilla);
	Mundo           m;
	E::Hilo         h;
	Res             r;
	uint64_t        dcbs = 0, max_res = 0;
	while (r.draws < n_draws) {
		Genera(rng, m);
		m.publicadas.store(0, std::memory_order_relaxed);
		const uint64_t mal0 = h.c.datos_mal;
		if (hilos) {
			std::thread t([&] { Pasada(m, ctl, r.sobre); });
			Serie(m, ctl, h, r);
			t.join();
		} else {
			Pasada(m, ctl, r.sobre);
			Serie(m, ctl, h, r);
		}
		(void)mal0;
		if (m.al.Reservadas() > max_res) max_res = m.al.Reservadas();
		++dcbs;
	}
	// memoria tras el recorte: la pasada de una DCB nueva deja <= Recorte reservadas
	m.dcb.clear(), m.fotos.clear(), m.al.NuevaDcb();
	if (m.al.Reservadas() > D::Almacen<Dat>::Recorte) r.Fallo("sin recorte");
	if (!quiet)
		std::printf("  semilla %llu%s: %llu DCB, %llu draws, grabadas %llu (%.1f %%), marcadas %llu, datos no validos (flip tarde) %llu, "
		            "sobre tope %llu, reservadas max %llu, partidos %llu -> FALLOS %llu %s\n",
		            (unsigned long long)semilla, hilos ? " (hilos)" : "", (unsigned long long)dcbs, (unsigned long long)r.draws,
		            (unsigned long long)r.grabadas, 100.0 * r.grabadas / r.draws, (unsigned long long)r.marcadas,
		            (unsigned long long)h.c.datos_mal, (unsigned long long)r.sobre, (unsigned long long)max_res,
		            (unsigned long long)h.c.partido, (unsigned long long)r.fallos, r.por);
	return r.fallos;
}

int main(int argc, char** argv) {
	int a = 1;
	const bool hilos = argc > a && std::strcmp(argv[a], "hilos") == 0;
	if (hilos) ++a;
	const bool tsan_control = argc > a && std::strcmp(argv[a], "control") == 0;
	if (tsan_control) ++a;
	const uint64_t n = argc > a ? std::strtoull(argv[a], nullptr, 10) : 1000000;
	const uint64_t s = argc > a + 1 ? std::strtoull(argv[a + 1], nullptr, 10) : 3;
	std::printf("CorteDatosSim: %llu draws x %llu semillas%s\n", (unsigned long long)n, (unsigned long long)s, hilos ? " con hilos" : "");
	if (tsan_control) { // (solo para TSan: publicar la foto antes de escribir sus datos)
		Control c;
		c.publica_antes = true;
		(void)Corre(n, 0x51, c, true, false);
		return 0;
	}
	bool ok = true;
	for (uint64_t k = 1; k <= s; ++k) ok = Corre(n, 0x3c12 + k, {}, hilos, false) == 0 && ok;
	if (!hilos) {
		struct {
			const char* nombre;
			Control     c;
		} controles[] = {
		    {"dato pisado entre draws (un hueco)", {.pisado = true}},
		    {"corte omitido en dispatch", {.corte = {.sin_dispatch = true}}},
		    {"corte omitido en flip", {.corte = {.sin_flip = true}}},
		    {"corte omitido en AfterDraw", {.corte = {.sin_after = true}}},
		    {"corte omitido en direct_run", {.corte = {.sin_run = true}}},
		    {"corte omitido en XPR/tabla", {.corte = {.sin_xpr = true}}},
		    {"datos sin comprobar la epoca de flips", {.sin_epoca = true}},
		};
		for (const auto& c: controles) {
			uint32_t det = 0;
			for (uint64_t k = 1; k <= 20; ++k) det += Corre(200000, 0x99 + k, c.c, false, true) != 0;
			std::printf("  control %-42s detectado %u/20\n", c.nombre, det);
			ok = ok && det == 20;
		}
	}
	std::printf("%s\n", ok ? "OK" : "FALLO");
	return ok ? 0 : 1;
}
