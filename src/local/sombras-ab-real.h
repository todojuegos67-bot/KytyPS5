#pragma once
// (12-08f) AHORRO REAL de las sombras nativas en el hilo de render, medido CON y SIN en la misma partida (A/B por ventanas).
// Antes la linea [sombras-cascadas] estimaba el ahorro multiplicando el coste de las listas de CONTROL (que ademas de
// emular comparan con la capa nativa y esperan a la GPU: 4,1 ms por tramo en c3) por los draws nativos: salia 1746 ms/f
// (log 20261208-081312-400), imposible. Ahora no se estima nada: cada cierto tiempo UNA cascada (o las cuatro) se deja
// al emulador durante una ventana corta (SIN) y se compara el hilo de render ocupado por fotograma (fotograma - espera,
// lo mismo que "cpu"/"render" de [fps]) con las ventanas CON de antes y de despues:
//   ahorro(c) = media( ocupado SIN(c) - (ocupado CON antes + ocupado CON despues) / 2 )
// La imagen no cambia en la ventana SIN: es exactamente lo que el emulador dibuja cuando la cascada no se sustituye (las
// listas de control y las cascadas apagadas ya van asi). Se descartan las ventanas con carga o tirones (algun fotograma
// > 40 ms), con pocas muestras, o con las dos CON muy distintas (la escena cambio: > 8 %). Los 4 primeros fotogramas de
// cada ventana no cuentan (el juego graba un fotograma por delante del hilo de render).
// Ritmo: CON 6 s / SIN 1,5 s (ciclo c0, c1, c2, c3, las cuatro); con 8 ventanas validas de cada tipo pasa a CON 30 s
// (el coste de medir queda < 5 % del tiempo). KYTY_SOMBRAS_AB_REAL=0 lo apaga. Solo con las sombras nativas encendidas.
// Hilos: OnFlip (hilo de render, en LiveControl::Flip) cambia la ventana; Sin(c) la lee el hilo del juego al abrir el
// ambito de la cascada (RnSombras::OnOpen). Sin dependencias: lo incluyen live-control.h y rn-sombras.cpp.
#include "local/nativas-on.h"

#include <algorithm>
#include <atomic>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstdlib>

namespace SombrasAbReal {

constexpr uint32_t Tipos = 5; // 0..3 una cascada, 4 las cuatro

[[nodiscard]] inline bool On() {
	static const bool on = [] {
		const char* v = std::getenv("KYTY_SOMBRAS_AB_REAL");
		return NativasOn::Sombras() && !(v != nullptr && v[0] == '0');
	}();
	return on;
}

// Mascara de cascadas que el hilo del juego deja al emulador ahora (bit c). La escribe solo OnFlip.
inline std::atomic<uint32_t> g_sin_mask {0};
[[nodiscard]] inline bool Sin(uint32_t c) { return c < 4 && (g_sin_mask.load(std::memory_order_relaxed) >> c & 1u) != 0; }

// Resultados (acumulado de la partida), por tipo: ventanas validas, suma y suma de cuadrados de la diferencia (ms/f) del
// hilo de render ocupado y del fotograma; descartadas.
struct Acum {
	std::atomic<uint32_t> n {0}, descartadas {0};
	std::atomic<double>   suma {0.0}, suma2 {0.0}, suma_fot {0.0}, con {0.0};
};
inline Acum g_acum[Tipos];

inline void Sumar(std::atomic<double>& a, double x) {
	double v = a.load(std::memory_order_relaxed);
	while (!a.compare_exchange_weak(v, v + x, std::memory_order_relaxed)) {}
}

// Texto para [sombras-cascadas]: "ahorro REAL x.xx ms/f (+-e, n ventanas)" o por que aun no hay dato.
inline void Texto(uint32_t tipo, char* out, size_t len) {
	if (!On()) {
		std::snprintf(out, len, "ahorro REAL n/d (KYTY_SOMBRAS_AB_REAL=0)");
		return;
	}
	const Acum&    a = g_acum[tipo];
	const uint32_t n = a.n.load(std::memory_order_relaxed);
	if (n == 0) {
		std::snprintf(out, len, "ahorro REAL midiendo (0 ventanas validas, %u descartadas)", a.descartadas.load(std::memory_order_relaxed));
		return;
	}
	const double m   = a.suma.load(std::memory_order_relaxed) / n;
	const double var = n > 1 ? std::max(0.0, (a.suma2.load(std::memory_order_relaxed) - double(n) * m * m) / double(n - 1)) : 0.0;
	const double err = n > 1 ? std::sqrt(var / double(n)) : 0.0;
	std::snprintf(out, len, "ahorro REAL %.2f ms/f del hilo de render (+-%.2f; fotograma %.2f ms; con nativas %.2f ms/f ocupado; %u ventanas, %u descartadas)",
	              m, err, a.suma_fot.load(std::memory_order_relaxed) / n, a.con.load(std::memory_order_relaxed) / n, n,
	              a.descartadas.load(std::memory_order_relaxed));
}

struct Ventana {
	uint32_t frames = 0, salto = 0;
	double   ocupado = 0, fot = 0, peor = 0;
	void     Reset() { *this = Ventana {}; }
	[[nodiscard]] bool   Vale() const { return frames >= 20 && peor <= 40.0; }
	[[nodiscard]] double Ocu() const { return ocupado / frames; }
	[[nodiscard]] double Fot() const { return fot / frames; }
};

// Hilo de render, una vez por fotograma (LiveControl::Flip): flip_ns y la espera acumulada del hilo de render.
inline void OnFlip(int64_t flip_ns, int64_t idle_ns) {
	if (!On()) return;
	static int64_t  last_ns = 0, last_idle = 0, inicio = 0;
	static bool     sin = false;    // ventana actual
	static uint32_t tipo = 0;       // tipo de la ventana SIN actual / siguiente
	static Ventana  cur, con_antes, sin_hecha;
	static bool     hay_con_antes = false, hay_sin = false;
	static uint32_t sin_tipo = 0;
	if (last_ns == 0) {
		last_ns = inicio = flip_ns, last_idle = idle_ns;
		return;
	}
	const double ms   = double(flip_ns - last_ns) / 1e6;
	const double idle = double(idle_ns - last_idle) / 1e6;
	last_ns = flip_ns, last_idle = idle_ns;
	if (cur.salto < 4) {
		++cur.salto;
	} else {
		cur.frames++;
		cur.ocupado += std::max(0.0, ms - idle);
		cur.fot += ms;
		cur.peor = std::max(cur.peor, ms);
	}
	bool lento = true;
	for (const auto& a: g_acum) lento = lento && a.n.load(std::memory_order_relaxed) >= 8u;
	const int64_t dur = sin ? 1'500'000'000LL : (lento ? 30'000'000'000LL : 6'000'000'000LL);
	if (flip_ns - inicio < dur) return;
	// fin de ventana
	if (sin) {
		sin_hecha = cur, hay_sin = true, sin_tipo = tipo;
		tipo      = (tipo + 1u) % Tipos;
		sin       = false;
		g_sin_mask.store(0, std::memory_order_relaxed);
	} else {
		if (hay_sin && hay_con_antes) {
			Acum& a = g_acum[sin_tipo];
			if (sin_hecha.Vale() && con_antes.Vale() && cur.Vale()) {
				const double ref = (con_antes.Ocu() + cur.Ocu()) * 0.5;
				if (std::fabs(con_antes.Ocu() - cur.Ocu()) <= 0.08 * ref) {
					const double d = sin_hecha.Ocu() - ref;
					a.n.fetch_add(1, std::memory_order_relaxed);
					Sumar(a.suma, d), Sumar(a.suma2, d * d), Sumar(a.con, ref);
					Sumar(a.suma_fot, sin_hecha.Fot() - (con_antes.Fot() + cur.Fot()) * 0.5);
				} else
					a.descartadas.fetch_add(1, std::memory_order_relaxed);
			} else
				a.descartadas.fetch_add(1, std::memory_order_relaxed);
		}
		hay_sin = false;
		con_antes = cur, hay_con_antes = true;
		sin = true;
		g_sin_mask.store(tipo == 4u ? 0xfu : 1u << tipo, std::memory_order_relaxed);
	}
	cur.Reset();
	inicio = flip_ns;
	// Linea propia cada ~60 s (tambien sale por cascada en [sombras-cascadas]).
	static int64_t prox = 0;
	if (flip_ns >= prox) {
		prox = flip_ns + 60'000'000'000LL;
		char t[256];
		for (uint32_t k = 0; k < Tipos; ++k) {
			Texto(k, t, sizeof(t));
			if (k == 4) std::printf("[sombras-ab-real] las cuatro cascadas (TOTAL): %s\n", t);
			else std::printf("[sombras-ab-real] cascada %u: %s\n", k, t);
		}
		std::fflush(stdout);
	}
}

} // namespace SombrasAbReal
