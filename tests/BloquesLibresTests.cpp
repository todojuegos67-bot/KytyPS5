// (ram-23) local/bloques-libres.h: la devolucion de los bloques libres del asignador del juego, con un asignador y un Windows de
// mentira. g++ -std=c++20 -O2 -I src tests/BloquesLibresTests.cpp && ./a.out
// -DFALLO=<n> mete un error a proposito (run.sh comprueba que esta prueba lo caza):
//  1 no se sigue por donde se iba   2 los lentos no van al final   3 lo vigilado se devuelve antes de tiempo
// Los demas errores los mete tools/local/ram-23/prueba-bloques.sh en una copia de la cabecera.
#include "local/bloques-libres.h"

#include <cstdio>
#include <random>
#include <set>

#ifndef FALLO
#define FALLO 0
#endif
using namespace BloquesLibres;
static uint64_t g_casos = 0, g_mal = 0;
static void Mira(bool bien, const char* que) {
	g_casos++;
	if (!bien && g_mal++ < 12) std::printf("  mal: %s\n", que);
}
constexpr uint64_t K64 = 65536, Presupuesto = 128 * MiB, Cerrojo = 50'000'000;

struct Real { // un bloque del motor
	uint64_t tam = 0, libre_desde = 0;
	bool     libre = false, lento = false, vigilado = false;
	std::vector<bool> en_ram; // por trozo de 64 KiB
	[[nodiscard]] uint64_t Ram() const { uint64_t n = 0; for (bool b: en_ram) n += b; return n * K64; }
};
struct Mundo {
	std::map<uint64_t, Real> b;
	uint64_t                 pasada = 0, pronto_soltado = 0, cerrojo_ns = 0;
	[[nodiscard]] uint64_t   LibreEnRam() const { uint64_t n = 0; for (auto& [d, r]: b) if (r.libre) n += r.Ram(); return n; }
};
// El bucle de WalkerThread con sus presupuestos.
static void Pasada(Mundo& m, Cuaderno& c, bool aprieta) {
	m.pasada++;
	std::vector<Bloque> v;
	for (auto& [d, r]: m.b) if (r.libre) v.push_back({d, r.tam});
	c.Pasada(v, aprieta, m.pasada);
	uint64_t cupo = Presupuesto, ns = 0;
	auto     orden = c.Candidatos();
#if FALLO == 2
	std::sort(orden.begin(), orden.end(), [&](size_t a, size_t b) { return v[a].tam > v[b].tam; });
#endif
	for (size_t i: orden) {
		if (cupo == 0 || ns >= Cerrojo) break;
		auto&      r      = m.b.at(v[i].dir);
		auto&      e      = c.De(i);
		const bool pronto = c.Pronto(e);
		Mira(r.libre && r.tam == v[i].tam, "solo bloques libres");
		Mira(m.pasada >= r.libre_desde + (aprieta && !c.Apagado() ? EdadPresion : EdadNormal), "la edad minima");
#if FALLO != 3
		if (pronto && r.vigilado) { e.otra = e.primera + EdadNormal; continue; }
#endif
		uint64_t bns = 0, n = 0;
		bool     entero = true;
		uint64_t desde  = c.Desde(i);
#if FALLO == 1
		desde = 0;
#endif
		for (uint64_t at = desde; at < r.tam; at += K64) {
			if (cupo == 0 || ns >= Cerrojo) { entero = false; break; }
			const uint64_t t = r.lento ? 590'000 : 20'000, bytes = std::min(K64, r.tam - at);
			if (pronto && r.lento) { entero = false; e.otra = e.primera + EdadNormal; ns += t; break; } // (la vista del juego lo rechaza)
			Mira(!(pronto && r.vigilado), "antes de tiempo, nada vigilado");
			r.en_ram[at / K64] = false;
			ns += t; bns += t; n++;
			cupo -= std::min(cupo, bytes);
			if (pronto) m.pronto_soltado += bytes;
			c.Trozo(i, at + bytes);
		}
		c.Fin(i, bns, n);
		if (entero) e.dado = true;
		Mira(e.hecho <= r.tam, "el progreso no pasa del bloque");
		if (e.dado) Mira(r.Ram() == 0, "devuelto: nada en RAM");
	}
	m.cerrojo_ns += ns;
}
static void Suelta(Mundo& m, uint64_t dir, uint64_t tam, bool lento, bool vigilado) {
	auto& r = m.b[dir];
	r = {tam, m.pasada + 1, true, lento, vigilado, std::vector<bool>((tam + K64 - 1) / K64, true)};
}

int main() {
	std::mt19937_64 az(23);
	const auto      en = [&](uint64_t a, uint64_t b) { return a + az() % (b - a + 1); };
	// 1. El caso del log: un viaje deja libres ~2,2 GB, uno de ellos grande y lento. Antes: atascado. Ahora: todo devuelto.
	for (const bool sigue: {false, true}) {
		Mundo    m;
		Cuaderno c(sigue, false);
		uint64_t dir = uint64_t {1} << 40u, total = 0;
		Suelta(m, dir, 180 * MiB, true, false); dir += 256 * MiB; total += 180 * MiB;
		while (total < 2176 * MiB) { const uint64_t t = en(1, 24) * MiB; Suelta(m, dir, t, false, false); dir += 64 * MiB; total += t; }
		uint64_t a_los_60 = 0;
		for (int i = 0; i < 390; i++) { Pasada(m, c, false); if (i == 60) a_los_60 = m.LibreEnRam(); }
		std::printf("viaje, %s: en RAM a los 2 min %llu MiB, a los 13 min %llu; cerrojo %.1f s\n", sigue ? "ahora" : "antes",
		            (unsigned long long)(a_los_60 / MiB), (unsigned long long)(m.LibreEnRam() / MiB), m.cerrojo_ns / 1e9);
		if (sigue) Mira(a_los_60 <= 180 * MiB && m.LibreEnRam() == 0, "el viaje: todo devuelto");
		else Mira(m.LibreEnRam() > 1900 * MiB, "sin seguir se atasca como en el log");
	}
	// 2. Al azar: juegos enteros. El motor coge y suelta; al final, quieto, todo lo libre sale de la RAM en un tiempo acotado.
	for (int juego = 0; juego < 1500; juego++) {
		Mundo          m;
		const bool     presion = az() % 2 != 0;
		Cuaderno       c(true, presion);
		const uint64_t N = en(5, 60);
		const int      vuelve = static_cast<int>(en(0, 60)); // % de libres que coge en cada pasada
		std::set<std::pair<uint64_t, uint64_t>> tocados;
		for (int p = 0; p < 120; p++) {
			for (uint64_t k = 0; k < N; k++) {
				const uint64_t dir = (uint64_t {1} << 40u) + k * 1024 * MiB;
				auto           it  = m.b.find(dir);
				if (it != m.b.end() && it->second.libre) {
					if (static_cast<int>(az() % 1000) < vuelve) { // cogido y escrito
						it->second.libre = false;
					}
				} else if (az() % 100 < 10) {
					const uint64_t t = az() % 20 == 0 ? en(100, 300) * MiB : en(1, 160) * K64;
					Suelta(m, dir, t, az() % 10 == 0, az() % 3 == 0);
				}
			}
			Pasada(m, c, presion && (p / 30) % 2 == 0);
		}
		uint64_t lento = 0, rapido = 0;
		for (auto& [d, r]: m.b) if (r.libre) (r.lento ? lento : rapido) += r.Ram();
		const uint64_t cota = EdadNormal + 2 + rapido / (100 * MiB) + lento / (4 * MiB) + 8;
		for (uint64_t i = 0; i < cota; i++) Pasada(m, c, false);
		Mira(m.LibreEnRam() == 0, "quieto: todo lo libre sale de la RAM en un tiempo acotado");
		Mira(c.Vuelto() <= c.Adelantado(), "no vuelve mas de lo adelantado");
	}
	// 3. Con poca RAM: lo rapido y sin vigilar sale a las 5 pasadas; lo demas, a las 14.
	{
		Mundo m; Cuaderno c(true, true);
		Suelta(m, 1ull << 40u, 8 * MiB, false, false); Suelta(m, 2ull << 40u, 8 * MiB, false, true); Suelta(m, 3ull << 40u, 8 * MiB, true, false);
		int uno = 0, dos = 0;
		for (int i = 1; i <= 20; i++) {
			Pasada(m, c, true);
			if (uno == 0 && m.b[1ull << 40u].Ram() == 0) uno = i;
			if (dos == 0 && m.b[2ull << 40u].Ram() == 0) dos = i;
			if (i < 15) Mira(m.b[2ull << 40u].Ram() == 8 * MiB && m.b[3ull << 40u].Ram() == 8 * MiB, "lo vigilado o lento, no antes");
		}
		Mira(uno == 6 && dos == 15, "las edades");
	}
	// 4. Si lo adelantado vuelve, se apaga; si el asignador lo junta con el vecino, no cuenta como vuelto.
	for (int t = 0; t < 400; t++) {
		Cuaderno            c(true, true);
		const uint64_t      tam = en(1, 32) * MiB, n = 600 * MiB / tam + 1;
		const uint64_t      pct = en(0, 100);
		std::vector<Bloque> v;
		for (uint64_t k = 0; k < n; k++) v.push_back({(1ull << 40u) + k * 64 * MiB, tam});
		uint64_t p = 0;
		for (; p < 7; p++) c.Pasada(v, true, p + 1);
		for (size_t i: c.Candidatos()) { c.Trozo(i, tam); c.Fin(i, 1000, 1); }
		const uint64_t dado = c.Adelantado();
		Mira(dado == n * tam, "todo adelantado");
		std::vector<Bloque> q;
		uint64_t            cogidos = 0;
		const bool          junta = t % 2 == 0;
		for (const auto& b: v) {
			if (az() % 100 < pct) { cogidos += b.tam; if (junta) q.push_back({b.dir - MiB, b.tam + 2 * MiB}); }
			else q.push_back(b);
		}
		c.Pasada(q, true, ++p);
		if (junta) Mira(c.Vuelto() == 0 && !c.Apagado(), "juntado no es vuelto");
		else {
			Mira(c.Vuelto() == cogidos, "lo vuelto, contado");
			Mira(c.Apagado() == (cogidos * 4 >= dado), "se apaga si vuelve la cuarta parte");
			std::vector<Bloque> w {{9ull << 40u, MiB}};
			for (int k = 0; k < 8; k++) c.Pasada(w, true, ++p);
			if (c.Apagado()) Mira(c.Candidatos().empty(), "apagado: la edad de siempre");
			else Mira(c.Candidatos().size() == 1, "encendido: antes");
		}
	}
	// 5. Un bloque de otro tamano en la misma direccion empieza de cero.
	for (int t = 0; t < 200000; t++) {
		Cuaderno c(true, false);
		Bloque   a {(1ull << 40u) + en(0, 1000) * K64, en(2, 400) * K64};
		for (uint64_t p = 1; p <= 15; p++) c.Pasada({&a, 1}, false, p);
		const uint64_t h = en(1, a.tam / K64) * K64;
		c.Trozo(0, h); c.Fin(0, 1000, 1);
		Mira(c.De(0).dado == (h == a.tam) && (c.De(0).dado || c.Desde(0) == h), "se sigue por donde se iba");
		Bloque b {a.dir, a.tam + K64};
		c.Pasada({&b, 1}, false, 16);
		Mira(!c.De(0).dado && c.Desde(0) == 0 && !c.Toca(c.De(0)), "otro bloque, de cero");
		// Repaso: devuelto y otra vez en RAM, como mucho dos veces.
		c.Trozo(0, b.tam); c.Fin(0, 1000, 1);
		const uint32_t miradas = static_cast<uint32_t>(en(0, 20)), ram = static_cast<uint32_t>(miradas ? en(0, miradas) : 0);
		const bool     r1 = c.Repasa(0, ram, miradas);
		Mira(r1 == (miradas != 0 && ram * 4 >= miradas) && c.De(0).dado == !r1, "repaso");
		if (r1) {
			c.De(0).dado = true; Mira(c.Repasa(0, 1, 1), "segundo repaso");
			c.De(0).dado = true; Mira(!c.Repasa(0, 1, 1), "no hay tercero");
		}
	}
	// 6. Presion: con histeresis, y sin dato no aprieta.
	bool ap = false;
	for (int t = 0; t < 1000000; t++) {
		const uint64_t q = az() % 50 == 0 ? 0 : en(1, 6000) * MiB;
		const bool     n = Aprieta(ap, q);
		Mira(q == 0 ? !n : (q < PresionEntra ? n : q >= PresionSale ? !n : n == ap), "presion");
		ap = n;
	}
	std::printf("fallo %d: %llu casos, %llu mal\n", FALLO, (unsigned long long)g_casos, (unsigned long long)g_mal);
	return g_mal != 0;
}
