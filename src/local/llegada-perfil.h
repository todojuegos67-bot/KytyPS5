#pragma once
// (llegada-plana, 12-03) Linea "[llegada-perfil]" por llegada a un mapa (con KYTY_MAPA_DIAG=1 o KYTY_PREPARA_MAPA=1, como
// [mapa-diag]): en que se van los fotogramas de mas de 25 ms del hilo de render alrededor de cada carga, por tramos:
//  - ANTES/DURANTE la carga: los fotogramas con el mundo dibujandose antes del ultimo fotograma de carga (ocio > mitad):
//    el fundido del Boss Rush y lo que el juego dibuja mientras carga;
//  - LLEGADA 1,5 s: los primeros 1,5 s tras el ultimo fotograma de carga (el trabajo de primera vez: draws nuevos por la
//    via normal, stores de tabla, pipelines nuevos, imagenes nuevas);
//  - DESPUES: hasta el final de la ventana (25 s desde la carga y al menos 20 s tras el ultimo fotograma de carga).
// Por tramo: ms/fot del hilo de render en los de mas de 25 ms partidos en ocio, dispatches, draws de tabla, draws por la
// via normal (de ello la espera de pipelines que se compilan), fuera de draws/dispatches (PM4, registros, barreras,
// envios), y las esperas medidas dentro (subidas, GPU, compilar, iniciar imagenes); draws de tabla por fotograma (en los
// lentos y en los de menos de 17 ms), stores, draws nuevos y pipelines nuevos; y la causa de cada fotograma lento:
//  vista pesada  = sin la primera vez ni las subidas seguiria >= 25 ms (coste por draw x draws: ningun precalentado lo
//                  quita),
//  primera vez   = lo empujan sobre 25 ms los draws por la via normal + iniciar imagenes,
//  subidas       = lo empuja la espera a las subidas,
//  ocio/otros    = el resto.
// Logs 20261203-105318-531 / 112607-328 / I:094151-938 (analisis hecho a mano con los SLOW Frame, la misma cuenta): de los
// 144 / 81 / 153 fotogramas lentos con el mundo, vista pesada 59 / 40 / 60, primera vez 18 / 10 / 40, subidas 26 / 12 / 10;
// tras la llegada 9.000-13.000 draws de tabla por fotograma (unos 5.000 jugando normal). Los datos de fases (dispatches,
// draws) salen del censo del hilo de render: con KYTY_TECHO=1 (o KYTY_RENDER_STATS=1); sin el, van a "fuera".
// Coste: unas restas por flip en el hilo de render, solo con KYTY_MAPA_DIAG/KYTY_PREPARA_MAPA; nada si apagado.
//
// KYTY_LLEGADA_PLANA=1 (APAGADO por defecto): el hilo de render deja de girar hasta 3 ms por fotograma esperando a un
// pipeline que se compila en otro hilo (KYTY_BIND_NOSPIN, renderDraw.cpp). En los fotogramas de llegada medidos la espera
// agota casi siempre los 3 ms enteros (async_draw_wait_us = 3000, I:094151: 70 fotogramas lentos, 168 ms) y el draw se
// salta igual (async_draw_skips): con el, tras una espera agotada no se vuelve a esperar hasta que acabe la ultima
// compilacion pedida; esos draws salen uno o dos fotogramas despues, como ya salian.

#include <atomic>
#include <cstdint>
#include <cstdio>
#include <cstdlib>

#include "local/subida-carga.h"

namespace LlegadaPerfil {

// KYTY_LLEGADA_PLANA=1: sin la espera de pipelines (renderDraw.cpp lo lee tambien; aqui solo para la linea).
[[nodiscard]] inline bool PlanaOn() {
	static const bool on = [] {
		const char* v = std::getenv("KYTY_LLEGADA_PLANA");
		return v != nullptr && v[0] == '1';
	}();
	return on;
}

// Un fotograma del hilo de render (live-control.h, en cada flip): ms y lo medido en el.
struct Frame {
	double   ms = 0, idle = 0;
	double   dispatch = 0, xpr = 0, draw = 0;               // censo (KYTY_TECHO): dispatches, draws de tabla, draws normales
	double   draw_us = 0, spin = 0, image_init = 0;          // contadores: ExecutePreparedDraw, espera de pipelines, imagenes
	double   upload_wait = 0, gpu_waits = 0, compile = 0;    // esperas
	uint64_t table_draws = 0, stores = 0, unseen = 0, pipelines = 0;
	bool     census = false;
};

struct Bucket {
	uint32_t frames = 0, slow = 0, slow33 = 0, fast = 0;
	double   peor = 0;
	double   ms = 0, idle = 0, dispatch = 0, xpr = 0, draw = 0, spin = 0, image_init = 0, upload = 0, gpu = 0, compile = 0;
	double   resto = 0;
	uint64_t td_slow = 0, td_fast = 0, stores = 0, unseen = 0, pipelines = 0;
	uint32_t c_base = 0, c_first = 0, c_up = 0, c_other = 0;
	uint32_t spin_frames = 0, spin_cross = 0;
	double   spin_total = 0;
	bool     census = false;

	void Add(const Frame& f) {
		frames++;
		if (f.ms < 17.0) {
			fast++;
			td_fast += f.table_draws;
		}
		if (f.spin > 0.0) {
			spin_frames++;
			spin_total += f.spin;
			if (f.ms > 25.0 && f.ms - f.spin < 25.0) spin_cross++;
		}
		if (f.ms <= 25.0) return;
		slow++;
		if (f.ms > 33.0) slow33++;
		if (f.ms > peor) peor = f.ms;
		census = census || f.census;
		ms += f.ms;
		idle += f.idle;
		dispatch += f.dispatch;
		xpr += f.xpr;
		draw += f.census ? f.draw : f.draw_us;
		spin += f.spin;
		image_init += f.image_init;
		upload += f.upload_wait;
		gpu += f.gpu_waits;
		compile += f.compile;
		const double fuera = f.ms - f.idle - f.dispatch - f.xpr - (f.census ? f.draw : f.draw_us);
		resto += fuera > 0.0 ? fuera : 0.0;
		td_slow += f.table_draws;
		stores += f.stores;
		unseen += f.unseen;
		pipelines += f.pipelines;
		const double first = f.draw_us + f.image_init;
		const double base  = f.ms - f.idle - first - f.upload_wait;
		if (base >= 25.0) c_base++;
		else if (base + first >= 25.0 && first >= f.upload_wait) c_first++;
		else if (base + f.upload_wait >= 25.0) c_up++;
		else c_other++;
	}
	void Merge(const Bucket& o) {
		frames += o.frames;
		slow += o.slow;
		slow33 += o.slow33;
		fast += o.fast;
		if (o.peor > peor) peor = o.peor;
		ms += o.ms;
		idle += o.idle;
		dispatch += o.dispatch;
		xpr += o.xpr;
		draw += o.draw;
		spin += o.spin;
		image_init += o.image_init;
		upload += o.upload;
		gpu += o.gpu;
		compile += o.compile;
		resto += o.resto;
		td_slow += o.td_slow;
		td_fast += o.td_fast;
		stores += o.stores;
		unseen += o.unseen;
		pipelines += o.pipelines;
		c_base += o.c_base;
		c_first += o.c_first;
		c_up += o.c_up;
		c_other += o.c_other;
		spin_frames += o.spin_frames;
		spin_cross += o.spin_cross;
		spin_total += o.spin_total;
		census = census || o.census;
	}
	void Print(const char* name) const {
		const double n = slow != 0 ? static_cast<double>(slow) : 1.0;
		std::printf("[llegada-perfil]   %s: %u fot, %u de mas de 25 ms (%u de mas de 33), el peor %.1f ms", name, frames, slow,
		            slow33, peor);
		if (slow != 0) {
			std::printf(" | en los de mas de 25 ms, ms/fot: total %.1f = ocio %.1f + dispatches %.1f + draws de tabla %.1f + "
			            "draws por la via normal %.1f (de ello espera de pipelines %.1f) + fuera de draws/dispatches %.1f%s | "
			            "esperas dentro: subidas %.1f, GPU %.1f, compilar %.1f, iniciar imagenes %.1f | draws de tabla/fot %.0f "
			            "(en los de menos de 17 ms %.0f) | primera vez/fot: stores %.1f, draws nuevos %.1f, pipelines nuevos %.1f "
			            "| causa: vista pesada %u, primera vez %u, subidas %u, ocio/otros %u",
			            ms / n, idle / n, dispatch / n, xpr / n, draw / n, spin / n, resto / n,
			            census ? "" : " (censo apagado: sin KYTY_TECHO=1 las fases van a fuera)", upload / n, gpu / n,
			            compile / n, image_init / n, static_cast<double>(td_slow) / n,
			            fast != 0 ? static_cast<double>(td_fast) / fast : 0.0, static_cast<double>(stores) / n,
			            static_cast<double>(unseen) / n, static_cast<double>(pipelines) / n, c_base, c_first, c_up, c_other);
		}
		std::printf(" | espera de pipelines: %.1f ms en %u fot (sin ella bajarian de 25 ms: %u)\n", spin_total, spin_frames,
		            spin_cross);
	}
};

// Hilo de render, en cada flip (live-control.h), solo con SubidaCarga::MapaDiag().
inline void OnFrame(const Frame& f, int64_t now_ns) {
	static uint32_t visto = 0, n = 0, escena = 0, cargas = 0;
	static bool     activa = false, vista_carga = false, por_ocio = false;
	static int64_t  inicio = 0, ultima_carga = 0, ultimo_inicio = 0;
	static Bucket   antes, b1, b2;
	const auto      imprimir = [&] {
        const double s = static_cast<double>(now_ns - inicio) / 1e9;
        std::printf("[llegada-perfil] llegada %u a m%02x_%02x (%s): %.0f s, %u fotogramas de carga (ocio > mitad); "
                    "KYTY_LLEGADA_PLANA=%d (espera de pipelines %s)\n",
                    n, (escena >> 24u) & 0xffu, (escena >> 16u) & 0xffu,
                    por_ocio ? "por el ocio de la carga, sin .arealoadlist" : "desde la .arealoadlist", s, cargas,
                    PlanaOn() ? 1 : 0, PlanaOn() ? "QUITADA" : "como antes");
        antes.Print(vista_carga ? "ANTES/DURANTE la carga (fundido, el juego cargando)" : "sin fotograma de carga (todo)");
        if (vista_carga) {
            b1.Print("LLEGADA, primeros 1,5 s");
            b2.Print("DESPUES, hasta el final");
        }
        std::fflush(stdout);
	};
	const uint32_t nueva    = SubidaCarga::g_diag_nueva.load(std::memory_order_acquire);
	const bool     es_carga = f.idle > f.ms * 0.5 || f.ms > 200.0;
	const auto     empezar  = [&](bool ocio) {
        if (activa) imprimir();
        activa = true;
        por_ocio = ocio;
        vista_carga = false;
        inicio = ultimo_inicio = now_ns;
        ultima_carga = 0;
        escena = SubidaCarga::g_diag_escena.load(std::memory_order_relaxed);
        n++;
        cargas = 0;
        antes = b1 = b2 = Bucket {};
	};
	if (nueva != visto) {
		visto = nueva;
		empezar(false);
		return;
	}
	// (Una carga sin .arealoadlist: un viaje dentro del mismo mapa, p. ej. el Boss Rush al Penetrador m02_02. Un fotograma
	// de 30 ms ociosos o mas, la mitad o mas del fotograma, sin ventana desde hace 30 s.)
	if (!activa && es_carga && f.idle >= 30.0 && now_ns - ultimo_inicio > 30'000'000'000LL) empezar(true);
	if (!activa) return;
	if (es_carga) {
		cargas++;
		antes.Merge(b1);
		antes.Merge(b2);
		b1 = b2 = Bucket {};
		vista_carga  = true;
		ultima_carga = now_ns;
	} else if (!vista_carga) {
		antes.Add(f);
	} else if (now_ns - ultima_carga <= 1'500'000'000LL) {
		b1.Add(f);
	} else {
		b2.Add(f);
	}
	// (Fin: 25 s desde el inicio y 20 s desde el ultimo fotograma de carga; como mucho 90 s.)
	const int64_t desde = now_ns - inicio;
	if ((desde >= 25'000'000'000LL && (!vista_carga || now_ns - ultima_carga >= 20'000'000'000LL)) ||
	    desde >= 90'000'000'000LL) {
		imprimir();
		activa = false;
	}
}

} // namespace LlegadaPerfil
