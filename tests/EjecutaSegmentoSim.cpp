// (kyty-base-multihilo, paso 3c-b, docs §31) Modelo de las rutas por las que sale una draw de la serie con
// KYTY_MT_EJECUTA=1, usando mt/ejecuta.h TAL CUAL (Anota / Paso / Salta / EjecutaSegmento con el mismo cableado que
// graphicsRun.cpp y renderDraw.cpp). Por DCB: paquetes de estado, draws por cada ruta y dispatches; la pasada (T) marca
// draws al azar (grabada) y cierra segmentos como FotoMtCierraSegmento; la serie las recorre.
// Comprueba frente a la serie de referencia (misma configuracion de rutas, sin marcas):
//   estado final identico; secuencia de ganchos (AlphaToMask, Materializa = ObservaDraw/NoteDraw/FlipSlot, AfterDraw,
//   TableStore) identica; draws marcadas grabadas 0 veces; no marcadas grabadas tantas veces como en la referencia
//   (1 por ExecutePreparedDraw); EjecutaSegmento exactamente 1 vez por segmento de T, justo antes de los eventos de su
//   primera draw; 0 violaciones / otra ruta / partidos.
// Controles (cada uno debe detectarse): ruta sin cubrir (tablas sin la guardia), gancho saltado (sin AfterDraw), gancho
// duplicado (TableStore dos veces), draw marcada grabada (Salta ignorado), marca colgada (sin Anota), forzada marcada.
// g++ -std=c++20 -O2 -I src tests/EjecutaSegmentoSim.cpp -o /tmp/ejsim && /tmp/ejsim 1000000 3
#include "graphics/guest_gpu/mt/ejecuta.h"

#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <random>
#include <vector>

namespace E = Libs::Graphics::Mt::Ejecuta;

enum Ruta : uint8_t {
	Estado,    // paquete de estado (registros)
	Normal,    // handler -> CommandProcessor::DrawIndex / DrawIndexOffset -> RenderExecutor::DrawIndex -> EPD
	Auto,      // handler -> DrawIndexAuto -> RenderExecutor::DrawAuto -> EPD
	Hud,       // DrawIndexAuto con el HUD partido: DrawAuto k veces -> k EPD
	GpuInd,    // DRAW_INDEX_INDIRECT / DRAW_INDIRECT(_MULTI) -> TryGpuIndirectDraw -> DrawIndex(gpu_args) -> EPD
	Run,       // 0xc0032500 en serie: TryDrawIndirectRun -> TryDrawIndexRun (direct_run) / Port2: varios paquetes
	Tabla,     // tablas / XPR nativas (TryNativeXprDraws, Multi, Auto, Indirect, Direct; Render1Draw, TableDraw)
	Vacia,     // RenderExecutor::DrawIndex/DrawAuto sin EPD (cuenta 0, salto de shader, sin VS, topologia)
	Termina,   // MaterializaDraw termina (mesh vacia, direct_run inseguro, pipeline asincrono)
	Forzada,   // EPD con flip / NativeXpr verify-store / escrituras de shader: solo la serie
	Dispatch,
	NRutas
};

enum Ev : uint8_t { EvAlpha, EvMat, EvGraba, EvAfter, EvTable, EvSeg, EvEstado };
struct Evento {
	Ev       ev;
	uint32_t draw;
	bool operator==(const Evento& o) const { return ev == o.ev && draw == o.draw; }
};

struct Paquete {
	Ruta     r;
	uint32_t id;      // indice del paquete en la DCB
	uint32_t valor;   // estado: lo que escribe
	uint8_t  k;       // Hud: veces; Run: paquetes que toma
	bool     alpha, fg, tabla;
	bool     con_foto = true;
	bool     grabada  = false;
	uint64_t seg      = 0;
};

struct Control {
	bool ruta_sin_cubrir = false, gancho_saltado = false, gancho_duplicado = false, marcada_grabada = false,
	     sin_anota = false, forzada_marcada = false, sin_foto_en_medio = false;
};

struct Salida {
	std::vector<Evento>   ev;
	std::vector<uint32_t> grabas; // por paquete
	uint64_t              estado = 0;
};

// La serie: `ej` = KYTY_MT_EJECUTA activo (marcas, gancho de segmento, salto). Las rutas, como con el modo activo
// (tablas y runs con la guardia de graphicsRun.cpp) salvo el control de ruta sin cubrir.
// `con_mt`: la DCB tiene foto (m_foto_mt); sin ella (CCB) ni FotoMtAnota ni FotoMtPaso: solo FotoMtEmpieza.
static void Serie(const std::vector<Paquete>& dcb, bool ej, const Control& ctl, Salida& o, E::Hilo& h, bool con_mt = true) {
	o.ev.clear();
	o.grabas.assign(dcb.size(), 0);
	o.estado = 0;
	const bool guardia = !ctl.ruta_sin_cubrir;
	// EPD de la draw d (renderDraw.cpp: MaterializaDraw, Salta, GrabaDraw o MtEjecutaGanchos)
	const auto epd = [&](const Paquete& p, bool forzada) {
		o.ev.push_back({EvMat, p.id});
		const bool salta = ej && E::Salta(forzada, h) && !ctl.marcada_grabada;
		if (!salta) {
			o.ev.push_back({EvGraba, p.id});
			++o.grabas[p.id];
		}
		if (p.fg && !(salta && ctl.gancho_saltado)) o.ev.push_back({EvAfter, p.id});
		if (p.tabla) {
			o.ev.push_back({EvTable, p.id});
			if (salta && ctl.gancho_duplicado) o.ev.push_back({EvTable, p.id});
		}
	};
	if (ej && !ctl.sin_anota) E::Anota(h), h.seg = 0; // (FotoMtEmpieza)
	const bool ej_dcb = ej && con_mt;
	for (size_t i = 0; i < dcb.size();) {
		const auto& p = dcb[i];
		if (ej_dcb && !ctl.sin_anota) E::Anota(h); // (FotoMtAnota)
		if (p.r == Estado) {
			o.estado = o.estado * 1000003u + p.valor;
			o.ev.push_back({EvEstado, p.id});
			++i;
			continue;
		}
		if (ej_dcb) { // (FotoMtPaso, la serie)
			const bool es_draw = p.r != Dispatch;
			if (E::Paso(&p.valor, es_draw, p.con_foto, es_draw && p.con_foto && p.grabada, p.seg, h))
				o.ev.push_back({EvSeg, p.id}), E::EjecutaSegmento(&p.valor);
		}
		if (p.r == Dispatch) {
			o.estado = o.estado * 31u + 7u;
			++i;
			continue;
		}
		// Rutas de varios paquetes / fuera de EPD: con la guardia (g_activo) no se toman con el modo activo.
		const bool rutas_rapidas = !ej || !guardia;
		if (p.r == Run && rutas_rapidas) {
			// TryDrawIndirectRun: toma este y los k-1 siguientes Run seguidos de una vez (un EPD con direct_run)
			size_t n = 1;
			while (n < p.k && i + n < dcb.size() && dcb[i + n].r == Run) ++n;
			o.ev.push_back({EvMat, p.id});
			for (size_t j = 0; j < n; ++j) ++o.grabas[dcb[i + j].id], o.ev.push_back({EvGraba, dcb[i + j].id});
			i += n;
			continue;
		}
		if (p.r == Tabla && rutas_rapidas) {
			o.ev.push_back({EvGraba, p.id}); // (la tabla dibuja: Render1Draw / TableDraw / NativeXprDraw)
			++o.grabas[p.id];
			++i;
			continue;
		}
		// handler paquete a paquete
		if (p.alpha) o.ev.push_back({EvAlpha, p.id}); // (RefreshShaders: ShaderAlphaToMaskNoteDraw, antes de EPD)
		switch (p.r) {
			case Normal:
			case Auto:
			case GpuInd:
			case Run:   // (sin la ruta de runs: DRAW_INDEX_INDIRECT uno a uno)
			case Tabla: // (rechazada: la ruta normal)
				epd(p, false);
				break;
			case Hud:
				for (uint32_t k = 0; k < p.k; ++k) epd(p, false);
				break;
			case Forzada: epd(p, true); break;
			case Termina: o.ev.push_back({EvMat, p.id}); break; // (m.termina: ni Salta ni GrabaDraw)
			case Vacia: break;
			default: break;
		}
		++i;
	}
}

// Una DCB al azar y la pasada: T marca (grabada) draws que puede grabar y cierra segmentos (FotoMtCierraSegmento).
static void Genera(std::mt19937_64& rng, std::vector<Paquete>& dcb, uint64_t& orden, const Control& ctl) {
	const size_t n = 1 + rng() % 400;
	dcb.resize(n);
	const uint32_t prob_marca = static_cast<uint32_t>(rng() % 101);
	uint64_t       seg_draws  = 0;
	const size_t   tope       = rng() % 8 == 0 ? rng() % n : n; // (TopeFotos: desde ahi, draws sin foto)
	for (size_t i = 0; i < n; ++i) {
		auto& p = dcb[i];
		p       = {};
		p.id    = static_cast<uint32_t>(i);
		const uint32_t x = static_cast<uint32_t>(rng() % 100);
		p.r = x < 45 ? Estado : x < 60 ? Normal : x < 66 ? Auto : x < 70 ? Hud : x < 78 ? GpuInd : x < 85 ? Run : x < 90 ? Tabla
		    : x < 93 ? Vacia : x < 95 ? Termina : x < 97 ? Forzada : Dispatch;
		p.valor = static_cast<uint32_t>(rng());
		p.k     = static_cast<uint8_t>(2 + rng() % 4);
		p.alpha = rng() % 5 == 0, p.fg = rng() % 3 == 0, p.tabla = rng() % 4 == 0;
		p.con_foto = i < tope && (!ctl.sin_foto_en_medio || rng() % 50 != 0); // (sin foto: por encima del tope)
		if (p.r == Estado || p.r == Dispatch) continue;
		if (!p.con_foto) continue; // (sin foto la pasada no la ve: ni marca ni corta)
		// T no graba lo que corta (Vacia, Termina, Forzada: CopiaEspecial/DrawVacia/SaltoShader, pase de flip, EfectoDraw)
		const bool puede = p.r != Vacia && p.r != Termina && (p.r != Forzada || ctl.forzada_marcada);
		p.grabada = puede && rng() % 100 < prob_marca;
		if (p.grabada) {
			p.seg = orden, ++seg_draws;
		} else if (seg_draws != 0) {
			++orden, seg_draws = 0; // (Cierra y reabre)
		}
	}
	if (seg_draws != 0) ++orden; // (fin de DCB)
}

static bool EsDraw(Ruta r) { return r != Estado && r != Dispatch; }

// Devuelve el numero de fallos de la DCB.
static uint64_t Compara(const std::vector<Paquete>& dcb, const Salida& ref, const Salida& ej, const E::Hilo& h0,
                        const E::Hilo& h1, uint64_t& draws, uint64_t& marcadas, uint64_t& segs_t, char* por) {
	uint64_t f = 0;
	const auto fallo = [&](const char* q) { if (por[0] == 0) std::snprintf(por, 96, "%s", q); ++f; };
	if (ref.estado != ej.estado) fallo("estado");
	// ganchos: todo menos Graba y Seg
	std::vector<Evento> a, b;
	for (const auto& e: ref.ev) if (e.ev != EvGraba && e.ev != EvSeg) a.push_back(e);
	for (const auto& e: ej.ev) if (e.ev != EvGraba && e.ev != EvSeg) b.push_back(e);
	if (a != b) fallo("secuencia de ganchos");
	// grabas
	for (const auto& p: dcb) {
		if (!EsDraw(p.r)) continue;
		++draws;
		const bool m = p.con_foto && p.grabada;
		marcadas += m;
		if (m && ej.grabas[p.id] != 0) fallo("draw marcada grabada");
		if (!m && ej.grabas[p.id] != ref.grabas[p.id]) fallo("draw no marcada mal grabada");
		if (!m && (p.r == Normal || p.r == Auto || p.r == GpuInd || p.r == Forzada) && ej.grabas[p.id] != 1) fallo("no marcada != 1");
	}
	// segmentos de T: draws marcadas seguidas con el mismo seg; Seg justo antes del primer evento de la primera
	uint64_t ult = UINT64_MAX;
	for (const auto& p: dcb) {
		if (!EsDraw(p.r)) continue;
		if (!(p.con_foto && p.grabada)) continue;
		if (p.seg == ult) continue;
		ult = p.seg, ++segs_t;
		size_t k = 0;
		while (k < ej.ev.size() && !(ej.ev[k].ev == EvSeg && ej.ev[k].draw == p.id)) ++k;
		if (k == ej.ev.size()) { fallo("segmento sin EjecutaSegmento"); continue; }
		if (k + 1 < ej.ev.size() && ej.ev[k + 1].draw != p.id) fallo("EjecutaSegmento fuera de sitio");
		if (k > 0 && ej.ev[k - 1].draw == p.id && ej.ev[k - 1].ev != EvEstado) fallo("EjecutaSegmento tras la draw");
	}
	uint64_t nseg = 0;
	for (const auto& e: ej.ev) nseg += e.ev == EvSeg;
	if (nseg != h1.c.segmentos - h0.c.segmentos) fallo("cuenta de segmentos");
	if (h1.c.violacion != h0.c.violacion) fallo("violacion (marcada forzada)");
	if (h1.c.partido != h0.c.partido) fallo("segmento partido");
	return f;
}

static uint64_t Corre(uint64_t dcbs_draws, uint64_t semilla, const Control& ctl, bool quiet) {
	std::mt19937_64      rng(semilla);
	std::vector<Paquete> dcb;
	uint64_t             orden = 0, draws = 0, marcadas = 0, segs_t = 0, fallos = 0, dcbs = 0;
	Salida               ref, ej;
	E::Hilo              href, hej;
	char                 por[96] = "";
	while (draws < dcbs_draws) {
		Genera(rng, dcb, orden, ctl);
		const bool con_mt = rng() % 10 != 0;
		if (!con_mt)
			for (auto& p: dcb) p.grabada = false, p.con_foto = false; // (sin foto: nada marcado)
		// referencia con las rutas como con el modo activo (guardias): misma serie con ej=true y sin marcas
		auto sin_marcas = dcb;
		for (auto& p: sin_marcas) p.grabada = false;
		E::Hilo hx;
		Serie(sin_marcas, true, Control {.ruta_sin_cubrir = ctl.ruta_sin_cubrir}, ref, hx, con_mt);
		const E::Hilo h0 = hej;
		Serie(dcb, true, ctl, ej, hej, con_mt);
		fallos += Compara(dcb, ref, ej, h0, hej, draws, marcadas, segs_t, por);
		++dcbs;
	}
	if (!quiet)
		std::printf("  semilla %llu: %llu DCB, %llu draws, %llu marcadas (%.1f %%), %llu segmentos de T, EjecutaSegmento %llu, "
		            "saltadas %llu, HUD %llu, sin llegar %llu, violaciones %llu, partidos %llu, sin foto %llu, dispatch en seg %llu -> "
		            "FALLOS %llu %s\n",
		            (unsigned long long)semilla, (unsigned long long)dcbs, (unsigned long long)draws, (unsigned long long)marcadas,
		            100.0 * marcadas / draws, (unsigned long long)segs_t, (unsigned long long)hej.c.segmentos,
		            (unsigned long long)hej.c.saltadas, (unsigned long long)hej.c.multi, (unsigned long long)hej.c.sin_salto,
		            (unsigned long long)hej.c.violacion, (unsigned long long)hej.c.partido, (unsigned long long)hej.c.sin_foto,
		            (unsigned long long)hej.c.dispatch_seg, (unsigned long long)fallos, por);
	return fallos;
}

int main(int argc, char** argv) {
	const uint64_t n = argc > 1 ? std::strtoull(argv[1], nullptr, 10) : 1000000;
	const uint64_t s = argc > 2 ? std::strtoull(argv[2], nullptr, 10) : 3;
	bool           ok = true;
	std::printf("EjecutaSegmentoSim: %llu draws x %llu semillas\n", (unsigned long long)n, (unsigned long long)s);
	for (uint64_t k = 1; k <= s; ++k) ok = Corre(n, 0x3cb00 + k, {}, false) == 0 && ok;
	struct {
		const char* nombre;
		Control     c;
	} controles[] = {
	    {"ruta sin cubrir (tablas/runs sin guardia)", {.ruta_sin_cubrir = true}},
	    {"gancho saltado (AfterDraw)", {.gancho_saltado = true}},
	    {"gancho duplicado (TableStore)", {.gancho_duplicado = true}},
	    {"draw marcada grabada (Salta ignorado)", {.marcada_grabada = true}},
	    {"marca colgada (sin Anota)", {.sin_anota = true}},
	    {"draw forzada marcada", {.forzada_marcada = true}},
	    {"draw sin foto en medio de un segmento", {.sin_foto_en_medio = true}},
	};
	for (const auto& c: controles) {
		uint32_t det = 0;
		for (uint64_t k = 1; k <= 20; ++k) det += Corre(20000, 0x77 + k, c.c, true) != 0;
		std::printf("  control %-45s detectado %u/20\n", c.nombre, det);
		ok = ok && det == 20;
	}
	std::printf("%s\n", ok ? "OK" : "FALLO");
	return ok ? 0 : 1;
}
