// (kyty-base-multihilo, hito 6 de 3c, docs §36) Simulacion de TODO el camino de EjecutaSegmento con las piezas genericas TAL
// CUAL: mt/ejecutaSeg.h (prevalidar todo / devolver entero / ejecutar), mt/ejecuta.h (Paso, Devuelve, SaltaEjecutada) y
// mt/corteT.h (Decide con XPR/run, PaqueteCorta). Modelo:
//   DCB: paquetes de estado, draws (buferes, imagenes con el layout que necesitan, args indirectos, cabecera XPR/run al
//   azar), dispatches (escriben args) y paquetes con efectos (subida, escritura de la CPU, cambio de layout, retiro de
//   programas, epoca de imagenes, marca del port).
//   Pasada + T: tramos cortados en dispatch, en PaqueteCorta y a 48 draws; T graba cada draw que CorteT no corta con lo que
//   ve EN SU MOMENTO (un punto al azar antes del tramo: lo que cambie despues lo tiene que cazar la prevalidacion); un
//   tramo esta a tiempo con probabilidad (si no, la serie lo graba).
//   Serie: paquete a paquete; XPR toma sus draws antes de Paso (como ProcessPm4); en la primera draw de un segmento,
//   EjecutaSeg::Segmento con la politica del modelo; devuelto -> Ejecuta::Devuelve y la serie graba.
//   GPU: secuencia de comandos (subidas, barreras, transiciones, draws con lo que ven: version de cada bufer, layouts,
//   args visibles, programa). Referencia: la misma DCB en serie pura. Debe ser IDENTICA; ganchos (AfterDraw) en el orden
//   de las draws; ninguna draw dos veces ni perdida; ningun segmento a medias.
// Controles (errores metidos a proposito, cada uno debe detectarse): a_medias, sin_prevalidar, solo_primera,
// gancho_fuera_orden, xpr_grabada_por_T (CorteT y EjecutaSeg sin XPR), programa_sin_comprobar (sin_retiro),
// sin_barrera_indirecta, sin_corte_paquete (la pasada no corta en paquetes con efectos).
// g++ -std=c++20 -O2 -I src tests/EjecutaSegSim.cpp -o /tmp/ejseg && /tmp/ejseg 1000000 3
// TSan: g++ -std=c++20 -O1 -g -fsanitize=thread -I src tests/EjecutaSegSim.cpp -o /tmp/ejseg_t && /tmp/ejseg_t 20000 2 hilos
#include "graphics/guest_gpu/mt/corteT.h"
#include "graphics/guest_gpu/mt/ejecuta.h"
#include "graphics/guest_gpu/mt/ejecutaSeg.h"

#include <array>
#include <atomic>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <random>
#include <thread>
#include <vector>

namespace E  = Libs::Graphics::Mt::Ejecuta;
namespace ES = Libs::Graphics::Mt::EjecutaSeg;
namespace CT = Libs::Graphics::Mt::CorteT;

constexpr int NB = 6, NI = 5;

enum Tipo : uint8_t { Estado, Draw, Dispatch, Efecto };
enum Ef : uint8_t { Subida, EscribeCpu, Layout, Retiro, EpocaImg, Marca, NEf };

struct Paquete {
	Tipo     tipo = Estado;
	uint32_t id   = 0;
	// draw
	uint8_t  nb = 0, ni = 0;
	uint8_t  b[3] {}, img[3] {}, lay[3] {};
	bool     adj[3] {};
	bool     ind = false;
	uint8_t  args = 0;
	uint32_t cab  = 0xc0023600u; // (DRAW_INDEX_AUTO normal: no es XPR/run)
	// efecto / dispatch
	Ef       ef = Subida;
	uint8_t  r = 0, v = 0;
	bool     xpr_toma = false; // (la serie con XPR la toma antes de Paso)
};

struct Recursos {
	std::array<uint32_t, NB> ver {};      // version del contenido en la GPU
	std::array<bool, NB>     pend {};     // la CPU lo escribio: la proxima draw que lo use sube
	std::array<bool, NB>     sucio_args {}; // un dispatch lo escribio: lectura indirecta necesita barrera
	std::array<uint8_t, NI>  lay {};
	uint64_t                 retiro = 1, epoca_img = 1;
};

struct Cmd {
	uint8_t  k; // 0 subida, 1 transicion, 2 barrera ind, 3 draw, 4 dispatch, 5 marca, 6 xpr
	uint32_t a, b;
	bool operator==(const Cmd& o) const { return k == o.k && a == o.a && b == o.b; }
};

struct Ctl {
	ES::Controles es;
	bool          gancho_fuera_orden = false, xpr_t = false, sin_corte_paquete = false;
};

// Los efectos que la serie graba en el primario al llegar a un paquete con efectos / a una draw en serie.
static void AplicaEfecto(const Paquete& p, Recursos& R, std::vector<Cmd>& gpu, std::vector<uint32_t>& ganchos) {
	switch (p.ef) {
		case Subida: R.ver[p.r]++, R.pend[p.r] = false, gpu.push_back({0, p.r, R.ver[p.r]}); break;
		case EscribeCpu: R.pend[p.r] = true; break;
		case Layout: R.lay[p.r % NI] = p.v, gpu.push_back({1, static_cast<uint32_t>(p.r % NI), p.v}); break;
		case Retiro: R.retiro++; break;
		case EpocaImg: R.epoca_img++; break;
		case Marca: gpu.push_back({5, p.id, 0}), ganchos.push_back(0x80000000u | p.id); break;
		default: break;
	}
}
// Una draw en serie (GrabaDraw con lo que hace MaterializaDraw antes): sube, transita, barrera indirecta y la draw con lo que ve.
static void DrawSerie(const Paquete& d, Recursos& R, std::vector<Cmd>& gpu) {
	for (int k = 0; k < d.nb; ++k)
		if (R.pend[d.b[k]]) R.ver[d.b[k]]++, R.pend[d.b[k]] = false, gpu.push_back({0, d.b[k], R.ver[d.b[k]]});
	for (int k = 0; k < d.ni; ++k)
		if (R.lay[d.img[k]] != d.lay[k]) R.lay[d.img[k]] = d.lay[k], gpu.push_back({1, d.img[k], d.lay[k]});
	if (d.ind && R.sucio_args[d.args]) R.sucio_args[d.args] = false, gpu.push_back({2, d.args, 0});
	uint32_t vista = 0;
	for (int k = 0; k < d.nb; ++k) vista = vista * 131u + R.ver[d.b[k]];
	gpu.push_back({3, d.id, vista});
}

struct Gen {
	std::mt19937_64 rng;
	explicit Gen(uint64_t s): rng(s) {}
	uint32_t U(uint32_t n) { return static_cast<uint32_t>(rng() % n); }
	bool     P(double p) { return std::uniform_real_distribution<double>(0, 1)(rng) < p; }
	std::vector<Paquete> Dcb(uint32_t n) {
		std::vector<Paquete> v(n);
		for (uint32_t i = 0; i < n; ++i) {
			auto& p = v[i];
			p.id    = i;
			const uint32_t x = U(100);
			if (x < 30) p.tipo = Estado;
			else if (x < 85) {
				p.tipo = Draw;
				p.nb   = static_cast<uint8_t>(1 + U(3));
				for (int k = 0; k < p.nb; ++k) p.b[k] = static_cast<uint8_t>(U(NB));
				p.ni = static_cast<uint8_t>(U(3));
				for (int k = 0; k < p.ni; ++k) p.img[k] = static_cast<uint8_t>(U(NI)), p.lay[k] = static_cast<uint8_t>(P(0.9) ? 1 : 2), p.adj[k] = P(0.3);
				p.ind  = P(0.15), p.args = static_cast<uint8_t>(U(NB));
				if (P(0.06)) p.cab = P(0.5) ? 0xc0032500u : 0xc0083800u, p.xpr_toma = P(0.8);
			} else if (x < 89) {
				p.tipo = Dispatch, p.r = static_cast<uint8_t>(U(NB));
			} else {
				p.tipo = Efecto, p.ef = static_cast<Ef>(U(NEf)), p.r = static_cast<uint8_t>(U(NB)), p.v = static_cast<uint8_t>(1 + U(2));
			}
		}
		return v;
	}
};

// Lo que T guarda por draw grabada (los "datos propios").
struct DatoT {
	bool     grabada = false;
	uint64_t seg = 0, retiro = 0, epoca_img = 0;
	uint32_t tramo = UINT32_MAX;
};

struct Res {
	uint64_t draws = 0, ejecutadas = 0, segs = 0, ejec = 0, devueltos = 0, fallos = 0, cortes_paq = 0, motivo[16] {};
	char     primero[160] = "";
	void     Falla(const char* m, uint64_t i) {
        if (fallos++ == 0) std::snprintf(primero, sizeof primero, "%s (paquete %llu)", m, static_cast<unsigned long long>(i));
	}
};

// Una DCB entera: referencia en serie pura y la serie con T; compara.
static void Uno(Gen& g, const Ctl& ctl, Res& res, E::Hilo& h) {
	const uint32_t       n   = 40 + g.U(400);
	std::vector<Paquete> dcb = g.Dcb(n);
	Recursos             R0;
	for (auto& l: R0.lay) l = static_cast<uint8_t>(1 + g.U(2));
	for (auto& b: R0.sucio_args) b = g.P(0.2);
	// ---------------------------------------------------------------- referencia (serie pura)
	std::vector<Cmd>      gpu_ref, gpu;
	std::vector<uint32_t> gan_ref, gan;
	{
		Recursos R = R0;
		for (const auto& p: dcb) {
			if (p.tipo == Efecto) AplicaEfecto(p, R, gpu_ref, gan_ref);
			else if (p.tipo == Dispatch) R.sucio_args[p.r] = true, gpu_ref.push_back({4, p.id, 0});
			else if (p.tipo == Draw && p.xpr_toma) gpu_ref.push_back({6, p.id, 0}), gan_ref.push_back(p.id);
			else if (p.tipo == Draw) DrawSerie(p, R, gpu_ref), gan_ref.push_back(p.id);
		}
	}
	// ---------------------------------------------------------------- pasada + T: tramos y grabacion
	std::vector<DatoT> dt(n);
	std::vector<std::pair<uint32_t, uint32_t>> tramos; // (primera, ultima+1) en paquetes
	{
		uint32_t abierto = UINT32_MAX, dn = 0;
		const auto cierra = [&](uint32_t fin) {
			if (abierto != UINT32_MAX) tramos.push_back({abierto, fin});
			abierto = UINT32_MAX, dn = 0;
		};
		for (uint32_t i = 0; i < n; ++i) {
			const auto& p = dcb[i];
			if (p.tipo == Dispatch) { cierra(i); continue; }
			if (p.tipo == Efecto) {
				const bool corta = CT::PaqueteCorta(p.ef == Marca ? 0x10u : 0x37u /*WRITE_DATA*/, p.ef == Marca);
				if (corta && !ctl.sin_corte_paquete) ++res.cortes_paq, cierra(i);
				continue;
			}
			if (p.tipo == Estado) { (void)CT::PaqueteCorta(0x69u, false); continue; }
			if (abierto != UINT32_MAX && dn >= 48) cierra(i);
			if (abierto == UINT32_MAX) abierto = i;
			++dn;
			dt[i].tramo = static_cast<uint32_t>(tramos.size());
		}
		cierra(n);
	}
	// T graba cada tramo con lo que ve en un punto al azar antes de su primera draw (estado de la serie pura en ese punto)
	std::vector<bool> a_tiempo(tramos.size());
	{
		// estado de la serie pura en cada paquete (antes de el), para el "momento" de T
		std::vector<Recursos> antes(n + 1);
		Recursos R = R0;
		std::vector<Cmd> gx;
		std::vector<uint32_t> hx;
		for (uint32_t i = 0; i < n; ++i) {
			antes[i] = R;
			const auto& p = dcb[i];
			if (p.tipo == Efecto) AplicaEfecto(p, R, gx, hx);
			else if (p.tipo == Dispatch) R.sucio_args[p.r] = true;
			else if (p.tipo == Draw && !p.xpr_toma) DrawSerie(p, R, gx);
		}
		for (size_t t = 0; t < tramos.size(); ++t) {
			a_tiempo[t]        = g.P(0.88);
			const uint32_t ini = tramos[t].first;
			const uint32_t vis = ini - std::min<uint32_t>(ini, g.U(30)); // T vio el estado de este punto
			const Recursos& V  = antes[vis];
			uint64_t        local = 0;
			bool            en_seg = false;
			for (uint32_t i = ini; i < tramos[t].second; ++i) {
				const auto& p = dcb[i];
				if (p.tipo != Draw) continue;
				CT::Entrada ce;
				ce.cabecera = p.cab, ce.run_serie = true, ce.xpr_serie = true;
				CT::Controles cc;
				cc.sin_xpr = cc.sin_run = ctl.xpr_t;
				bool graba = CT::Decide(ce, cc) == CT::Razon::Ninguna;
				for (int k = 0; k < p.nb && graba; ++k) graba = !V.pend[p.b[k]] || g.P(0.5); // (T: sondeo; a veces no lo ve)
				graba = graba && g.P(0.93);
				if (!graba) {
					if (en_seg) ++local, en_seg = false;
					continue;
				}
				dt[i].grabada = true, dt[i].seg = (uint64_t {t} << 16u) | local, dt[i].retiro = V.retiro, dt[i].epoca_img = V.epoca_img;
				en_seg = true;
			}
		}
	}
	// ---------------------------------------------------------------- la serie con T
	Recursos R = R0;
	h          = {};
	struct Pol {
		const std::vector<Paquete>& dcb;
		const std::vector<DatoT>&   dt;
		Recursos&                   R;
		std::vector<Cmd>&           gpu;
		std::vector<uint32_t>       d; // paquetes del segmento
		bool                        ejecutado = false;
		uint32_t                    descarte  = 0;
		size_t Draws() const { return d.size(); }
		ES::Motivo Datos(size_t k, bool retiro, bool xpr) {
			const auto& p = dcb[d[k]];
			if (xpr && (CT::XprCandidata(p.cab) || CT::RunCandidata(p.cab))) return ES::Motivo::XprRun;
			if (retiro && dt[d[k]].retiro != R.retiro) return ES::Motivo::Retiro;
			if (dt[d[k]].epoca_img != R.epoca_img) return ES::Motivo::Imagenes;
			return ES::Motivo::Ninguno;
		}
		ES::Motivo Prevalida(size_t k, std::vector<ES::UsoDraw>& usos, bool& ind) {
			const auto& p = dcb[d[k]];
			for (int j = 0; j < p.nb; ++j) {
				if (R.pend[p.b[j]]) return ES::Motivo::Bufer;
				usos.push_back({uint64_t {p.b[j]}, true, false, k});
			}
			if (p.ind) ind = ind || R.sucio_args[p.args], usos.push_back({uint64_t {p.args}, true, false, k});
			for (int j = 0; j < p.ni; ++j) {
				if (R.lay[p.img[j]] != p.lay[j]) return p.adj[j] ? ES::Motivo::Adjunto : ES::Motivo::Textura;
				usos.push_back({0x100u + p.img[j], !p.adj[j], p.adj[j], k});
			}
			return ES::Motivo::Ninguno;
		}
		ES::Motivo Union() { return descarte != 0 ? ES::Motivo::Descarte : ES::Motivo::Ninguno; }
		bool Ejecuta(bool barrera) {
			ejecutado = true;
			if (barrera)
				for (uint32_t i: d)
					if (dcb[i].ind && R.sucio_args[dcb[i].args]) R.sucio_args[dcb[i].args] = false, gpu.push_back({2, dcb[i].args, 0});
			for (uint32_t i: d) { // el secundario: las draws con lo que ven AHORA
				const auto& p = dcb[i];
				uint32_t    vista = 0;
				for (int k = 0; k < p.nb; ++k) vista = vista * 131u + R.ver[p.b[k]];
				bool bien = dt[i].retiro == R.retiro && dt[i].epoca_img == R.epoca_img && !(p.ind && R.sucio_args[p.args]);
				for (int k = 0; k < p.nb; ++k) bien = bien && !R.pend[p.b[k]];
				for (int k = 0; k < p.ni; ++k) bien = bien && R.lay[p.img[k]] == p.lay[k];
				gpu.push_back({3, p.id, bien ? vista : 0xdeadu});
			}
			return true;
		}
	};
	std::vector<uint32_t> ejecutadas_seg; // draws ejecutadas (en orden de ejecucion)
	std::vector<uint8_t>  decision(tramos.size());
	std::vector<uint32_t> veces(n);
	std::vector<uint32_t> gan_seg;
	for (uint32_t i = 0; i < n; ++i) {
		const auto& p = dcb[i];
		E::Anota(h);
		if (p.tipo == Estado) continue;
		if (p.tipo == Efecto) { AplicaEfecto(p, R, gpu, gan); continue; }
		if (p.tipo == Dispatch) {
			(void)E::Paso(nullptr, false, true, false, 0, h);
			R.sucio_args[p.r] = true, gpu.push_back({4, p.id, 0});
			continue;
		}
		if (p.xpr_toma) { // (bloque XPR de ProcessPm4: antes de FotoMtPaso)
			gpu.push_back({6, p.id, 0}), gan.push_back(p.id), ++veces[i];
			continue;
		}
		++res.draws;
		const uint32_t t = dt[i].tramo;
		bool           usa = false;
		if (t != UINT32_MAX) { // (Reclama: el tramo se decide UNA vez, en la primera draw suya que ve la serie: a tiempo solo si es su primera)
			if (decision[t] == 0) decision[t] = (i == tramos[t].first && a_tiempo[t]) ? 1 : 2;
			usa = decision[t] == 1;
		}
		const bool marcada_t = usa && dt[i].grabada;
		const bool datos_ok  = g.P(0.995);
		if (E::Paso(reinterpret_cast<const uint32_t*>(&dcb[i]), true, true, marcada_t, dt[i].seg, h, datos_ok)) {
			++res.segs;
			Pol pol {dcb, dt, R, gpu};
			for (uint32_t j = i; j < n; ++j) {
				if (dcb[j].tipo != Draw) {
					if (dcb[j].tipo == Estado) continue;
					if (dcb[j].tipo == Efecto && !(CT::PaqueteCorta(dcb[j].ef == Marca ? 0x10u : 0x37u, dcb[j].ef == Marca) && !ctl.sin_corte_paquete)) continue;
					break;
				}
				if (dcb[j].xpr_toma) continue; // (no esta en el segmento si T lo corto; si no lo corto: control)
				if (!dt[j].grabada || dt[j].seg != dt[i].seg || dt[j].tramo != t) break;
				pol.d.push_back(j);
			}
			// con xpr_t, una draw XPR grabada por T va en el segmento aunque XPR la tome en la serie
			if (ctl.xpr_t) {
				pol.d.clear();
				for (uint32_t j = i; j < n && (dcb[j].tipo != Draw || (dt[j].grabada && dt[j].seg == dt[i].seg)); ++j)
					if (dcb[j].tipo == Draw) pol.d.push_back(j);
					else if (dcb[j].tipo != Estado) break;
			}
			pol.descarte = g.P(0.01);
			std::vector<ES::UsoDraw> usos;
			size_t                   fallo = 0;
			const ES::Motivo         m     = ES::Segmento(pol, usos, fallo, ctl.es);
			++res.motivo[static_cast<size_t>(m)];
			if (m == ES::Motivo::Ninguno || (pol.ejecutado && ctl.es.a_medias)) {
				if (m == ES::Motivo::Ninguno) ++res.ejec, res.ejecutadas += pol.d.size();
				for (uint32_t j: pol.d) ++veces[j];
				if (m != ES::Motivo::Ninguno) E::Devuelve(h); // (a medias: el llamador devuelve igual)
			} else {
				if (pol.ejecutado) res.Falla("ejecutado y devuelto", i);
				++res.devueltos;
				E::Devuelve(h);
			}
			if (ctl.gancho_fuera_orden && m == ES::Motivo::Ninguno && pol.d.size() > 1) // (control: los ganchos del segmento al ejecutar, al reves)
				for (size_t k = pol.d.size(); k-- > 0;) gan.push_back(pol.d[k]), gan_seg.push_back(pol.d[k]);
		}
		// EPD de la serie
		if (E::SaltaEjecutada(false, h)) {
			bool repetido = false;
			for (uint32_t x: gan_seg) repetido = repetido || x == i;
			if (!repetido) gan.push_back(i); // (MtEjecutaGanchos en su sitio)
			continue;
		}
		DrawSerie(p, R, gpu), gan.push_back(i), ++veces[i];
	}
	E::Anota(h);
	// (la barrera de lectura indirecta del segmento va antes de su primera draw: antes que en serie, mas fuerte; lo que
	// importa, que la draw vea los argumentos, va en lo que ve cada draw)
	std::erase_if(gpu, [](const Cmd& c) { return c.k == 2; });
	std::erase_if(gpu_ref, [](const Cmd& c) { return c.k == 2; });
	if (gpu != gpu_ref) res.Falla("secuencia de la GPU distinta de la serie", 0);
	if (gan != gan_ref) res.Falla("ganchos distintos", 0);
	for (uint32_t i = 0; i < n; ++i)
		if (dcb[i].tipo == Draw && veces[i] != 1) res.Falla("draw no dibujada una vez", i);
}

static bool Corre(uint64_t semilla, uint64_t dcbs, const Ctl& ctl, Res& r) {
	Gen     g(semilla);
	E::Hilo h;
	for (uint64_t k = 0; k < dcbs; ++k) Uno(g, ctl, r, h);
	return r.fallos == 0;
}

int main(int argc, char** argv) {
	const uint64_t dcbs    = argc > 1 ? std::strtoull(argv[1], nullptr, 10) : 20000;
	const uint64_t semillas = argc > 2 ? std::strtoull(argv[2], nullptr, 10) : 3;
	const bool     hilos   = argc > 3 && std::strcmp(argv[3], "hilos") == 0;
	bool           ok      = true;
	if (hilos) { // (TSan: varias simulaciones a la vez; cada una con su Hilo, como cada CommandProcessor)
		std::vector<std::thread> th;
		std::atomic<uint64_t>    fallos {0};
		for (uint64_t s = 0; s < semillas; ++s)
			th.emplace_back([&, s] { Res r; Corre(100 + s, dcbs, {}, r); fallos += r.fallos; });
		for (auto& t: th) t.join();
		std::printf("hilos %llu x %llu DCB: fallos %llu\n", (unsigned long long)semillas, (unsigned long long)dcbs, (unsigned long long)fallos.load());
		return fallos == 0 ? 0 : 1;
	}
	for (uint64_t s = 0; s < semillas; ++s) {
		Res r;
		const bool b = Corre(1 + s, dcbs, {}, r);
		std::printf("semilla %llu: %llu DCB, draws %llu, segmentos %llu, EJECUTADOS %llu (%llu draws, %.1f %%), devueltos %llu, cortes por paquete %llu, fallos %llu %s\n  motivos:",
		            (unsigned long long)(1 + s), (unsigned long long)dcbs, (unsigned long long)r.draws, (unsigned long long)r.segs, (unsigned long long)r.ejec,
		            (unsigned long long)r.ejecutadas, 100.0 * r.ejecutadas / (r.draws ? r.draws : 1), (unsigned long long)r.devueltos, (unsigned long long)r.cortes_paq,
		            (unsigned long long)r.fallos, r.primero);
		for (int k = 0; k < static_cast<int>(ES::Motivo::Num); ++k)
			if (r.motivo[k]) std::printf(" [%s %llu]", ES::Nombre(static_cast<ES::Motivo>(k)), (unsigned long long)r.motivo[k]);
		std::printf("\n");
		ok = ok && b;
	}
	struct C { const char* n; Ctl c; };
	std::vector<C> cs;
	{ Ctl c; c.es.a_medias = true; cs.push_back({"tramo ejecutado a medias", c}); }
	{ Ctl c; c.es.sin_prevalidar = true; cs.push_back({"prevalidacion omitida", c}); }
	{ Ctl c; c.es.solo_primera = true; cs.push_back({"prevalida solo la primera draw", c}); }
	{ Ctl c; c.gancho_fuera_orden = true; cs.push_back({"gancho fuera de orden", c}); }
	{ Ctl c; c.xpr_t = true; c.es.sin_xpr = true; cs.push_back({"draw XPR grabada por T", c}); }
	{ Ctl c; c.es.sin_retiro = true; cs.push_back({"programa cambiado sin comprobar", c}); }
	{ Ctl c; c.es.sin_barrera_indirecta = true; cs.push_back({"barrera indirecta omitida", c}); }
	{ Ctl c; c.sin_corte_paquete = true; cs.push_back({"paquete con efectos dentro del tramo", c}); }
	const uint64_t dc = std::min<uint64_t>(dcbs, 20000);
	for (const auto& c: cs) {
		Res  r;
		Corre(77, dc, c.c, r);
		std::printf("control %-40s: %s (%llu fallos; %s)\n", c.n, r.fallos ? "detectado" : "NO DETECTADO", (unsigned long long)r.fallos, r.primero);
		ok = ok && r.fallos != 0;
	}
	std::printf(ok ? "OK\n" : "FALLO\n");
	return ok ? 0 : 1;
}
