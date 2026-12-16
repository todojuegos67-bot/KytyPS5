// (int-weave2-a, docs §42.2) Simulacion del salto de partes empalmadas (mt/salto.h, adaptado de DevList1454/KytyPS5
// weave-base, GPL-2) y del hilo lector que copia la DCB y lanza la pasada fuera del hilo de render.
//
// Modelo: imagen de estado de 6928 B (Mt::Foto::Estado con MSVC). Una DCB = paquetes de registros (escrituras de 1..8
// palabras en bloques realistas: pocos bloques calientes), draws y "orden" (cortes de parte). Hilos:
//  - render: encola el puntero de la DCB al lector (nada mas) y la recorre como la serie;
//  - lector (Kyty.Foto): copia la DCB, publica `copiada`, hace las fotos (estado ANTES de cada draw) y el registro de
//    registros, publicando foto a foto (release);
//  - la serie, en la primera draw de una parte "hecha" (todas sus fotos publicadas), SALTA hasta despues del ultimo draw:
//    aplica solo la ultima escritura de cada bloque, el efecto del draw (start-instance, run_skip) y suma las cuentas.
// Referencia: la misma DCB paquete a paquete (MT=0). Se compara el estado byte a byte tras cada salto y al final, y las
// cuentas (paquetes, draws). Draws TRADUCIDOS por la serie dentro de partes saltadas: deben ser 0.
// Controles (deben DETECTARSE): 1 salta sin aplicar un bloque, 2 aplica una escritura vieja (la primera de cada bloque),
// 3 cuentas mal sumadas, 4 salta sin esperar a que la foto L este publicada (TSan / estado distinto).
// uso: SaltoSim [draws_total] [control 0..4] [semilla]
#include "graphics/guest_gpu/mt/salto.h"

#include <atomic>
#include <chrono>
#include <cstdio>
#include <cstdlib>
#include <algorithm>
#include <cstring>
#include <random>
#include <thread>
#include <vector>

using namespace Libs::Graphics::Mt;

constexpr uint32_t Bytes = 6928, Palabras = Bytes / 4, TopeF = 4096, TopeB = 1u << 17;
using Reg = Salto::Registro<Bytes, TopeF, TopeB>;
enum Op : uint32_t { Escribe = 1, Draw = 2, Orden = 3 };
constexpr uint32_t PalSgpr = 1500, PalRunSkip = 1600; // (lo que fija el draw mismo)

struct Img { uint32_t w[Palabras]; };

// Paquete: cabecera (op<<16 | len) y cuerpo. Escribe: n pares (palabra, valor). Draw: [sgpr]. Orden: nada.
static void Ejecuta(const uint32_t* p, Img& s, uint32_t& paquetes, uint32_t& draws) {
	const uint32_t op = p[0] >> 16, len = p[0] & 0xffffu;
	++paquetes;
	if (op == Escribe)
		for (uint32_t k = 1; k + 1 < len; k += 2) s.w[p[k]] = p[k + 1];
	else if (op == Draw) s.w[PalSgpr] = p[1], s.w[PalRunSkip] = 0, ++draws;
	else if (op == Orden) s.w[PalRunSkip] += 1; // (un paquete de orden: la serie lo hace siempre, nunca se salta)
}

struct Dcb {
	std::vector<uint32_t> w;
	uint32_t              draws = 0;
};
static Dcb Genera(std::mt19937_64& r, uint32_t draws) {
	Dcb d;
	std::vector<uint32_t> calientes;
	for (int k = 0; k < 24; ++k) calientes.push_back(static_cast<uint32_t>(r() % (Palabras / 16)) * 16);
	for (uint32_t n = 0; n < draws;) {
		const uint32_t q = static_cast<uint32_t>(r() % 100);
		if (q < 55) {
			const uint32_t m = 1 + static_cast<uint32_t>(r() % 8);
			d.w.push_back(Escribe << 16 | (1 + 2 * m));
			for (uint32_t k = 0; k < m; ++k) {
				const uint32_t pal = (r() % 4 == 0 ? static_cast<uint32_t>(r() % Palabras) : calientes[r() % calientes.size()] + static_cast<uint32_t>(r() % 16)) % Palabras;
				d.w.push_back(pal == PalSgpr || pal == PalRunSkip ? pal + 1 : pal), d.w.push_back(static_cast<uint32_t>(r()));
			}
		} else if (q < 97) {
			d.w.push_back(Draw << 16 | 2), d.w.push_back(static_cast<uint32_t>(r() % 16)), ++n;
		} else {
			d.w.push_back(Orden << 16 | 1);
		}
	}
	d.draws = draws;
	return d;
}

struct Lector { // (Kyty.Foto con el trabajo del lector: copia + fotos + registro)
	std::atomic<uint64_t>        pedido {0};
	std::atomic<bool>            copiada {false}, lista {true}, parar {false};
	std::atomic<uint32_t>        publicadas {0};
	const uint32_t*              cmds = nullptr; size_t ncmds = 0;
	Img                          inicial {};
	std::vector<uint32_t>        copia;
	std::vector<Salto::Ind>      ind = std::vector<Salto::Ind>(TopeF);
	std::vector<uint8_t>         parte_corta = std::vector<uint8_t>(TopeF); // (hubo Orden antes de esta draw)
	Reg                          reg;
	void Bucle() {
		uint64_t visto = 0;
		for (;;) {
			pedido.wait(visto, std::memory_order_acquire);
			visto = pedido.load(std::memory_order_acquire);
			if (parar.load(std::memory_order_acquire)) return;
			copia.assign(cmds, cmds + ncmds); // (la copia de la DCB: aqui, no en el render)
			copiada.store(true, std::memory_order_release);
			Img      s = inicial;
			uint32_t paq = 0, dr = 0, i = 0;
			bool     orden = false;
			reg.Empieza(&s);
			for (size_t at = 0; at < copia.size();) {
				const uint32_t* p = copia.data() + at;
				const uint32_t  op = p[0] >> 16, len = p[0] & 0xffffu;
				if (op == Draw) {
					reg.Apunta(i, &s, nullptr, paq + 1); // (foto: estado ANTES del draw; paquetes contando este)
					ind[i] = Salto::Ind {cmds + at, 0, static_cast<uint16_t>(len), 0}, parte_corta[i] = orden, orden = false;
					publicadas.store(++i, std::memory_order_release);
				}
				if (op == Orden) orden = true;
				Ejecuta(p, s, paq, dr);
				at += len;
			}
			lista.store(true, std::memory_order_release), lista.notify_all();
		}
	}
};

int main(int argc, char** argv) {
	const uint64_t total = argc > 1 ? std::strtoull(argv[1], nullptr, 10) : 1000000;
	const int      ctrl  = argc > 2 ? std::atoi(argv[2]) : 0;
	const bool     al_ultimo = argc > 4 && std::atoi(argv[4]) == 1; // (modo del emulador: al paquete de la ULTIMA draw, que la serie recorre marcada)
	std::mt19937_64 r(argc > 3 ? std::strtoull(argv[3], nullptr, 10) : 1234);
	auto lec = std::make_unique<Lector>();
	std::thread th([&] { lec->Bucle(); });
	uint64_t traducidas_ultima = 0, draws = 0, saltos = 0, saltadas = 0, traducidas_en_saltos = 0, difs = 0, difs_cuenta = 0, bloques_ap = 0, bloques_reg = 0;
	Img      serie {}, ref {};
	for (auto& x: serie.w) x = static_cast<uint32_t>(r());
	ref = serie;
	double ns_salto = 0;
	while (draws < total) {
		Dcb d = Genera(r, 1 + static_cast<uint32_t>(r() % 1200));
		// (render) Lanzar la pasada: solo el estado al empezar y el puntero. Nada de copiar ni recorrer.
		lec->lista.wait(false, std::memory_order_acquire);
		lec->inicial = serie, lec->cmds = d.w.data(), lec->ncmds = d.w.size();
		lec->copiada.store(false, std::memory_order_relaxed), lec->publicadas.store(0, std::memory_order_relaxed);
		lec->lista.store(false, std::memory_order_relaxed);
		lec->pedido.fetch_add(1, std::memory_order_release), lec->pedido.notify_one();
		uint32_t paq_s = 0, dr_s = 0, paq_r = 0, dr_r = 0, k = 0;
		if (r() % 2 == 0) while (!lec->lista.load(std::memory_order_acquire)) std::this_thread::yield(); // (la mitad: T ya acabo al llegar la serie)
		// referencia MT=0
		for (size_t at = 0; at < d.w.size(); at += d.w[at] & 0xffffu) Ejecuta(d.w.data() + at, ref, paq_r, dr_r);
		// la serie
		for (size_t at = 0; at < d.w.size();) {
			const uint32_t* p  = d.w.data() + at;
			const uint32_t  op = p[0] >> 16;
			if (op == Draw) {
				const uint32_t pub = lec->publicadas.load(std::memory_order_acquire);
				const uint32_t i   = k < pub && lec->ind[k].paquete == p ? k : Salto::Busca(lec->ind.data(), pub, k, p);
				// parte hecha: la "de T", de 1..64 draws seguidas sin Orden, todas publicadas (en el emulador: segmento ejecutado)
				uint32_t L = i;
				if (i != Salto::Ninguno && (r() % 3) != 0) {
					const uint32_t quiere = i + static_cast<uint32_t>(r() % 64);
					const uint32_t lim    = ctrl == 4 ? std::min(d.draws, pub + 8) : pub; // (control 4: sin mirar lo publicado)
					while (L + 1 <= quiere && L + 1 < lim && !lec->parte_corta[L + 1]) ++L;
				}
				if (i != Salto::Ninguno && L > i) {
					const auto t0 = std::chrono::steady_clock::now();
					// SALTO: estado de la foto i (= el de la serie aqui) -> bloques (i, L] -> efecto del ultimo draw
					uint32_t ap = 0, nb = 0;
					const uint32_t Lr = al_ultimo ? L : L; (void)Lr;
					const bool ok = lec->reg.Aplica(i, L, [&](uint32_t off, const uint8_t* b, uint32_t n) {
						if (ctrl == 1 && nb++ == 3) return; // control 1: un bloque sin aplicar
						std::memcpy(reinterpret_cast<uint8_t*>(serie.w) + off, b, n);
					}, &ap);
					if (ctrl == 2 && L > i) // control 2: la escritura VIEJA (la primera de cada bloque) en vez de la ultima
						(void)lec->reg.Aplica(i, i + 1 <= L ? i + 1 : L, [&](uint32_t off, const uint8_t* b, uint32_t n) { std::memcpy(reinterpret_cast<uint8_t*>(serie.w) + off, b, n); });
					if (ok) {
						const auto& last = lec->ind[L];
						uint32_t cp = 0, cd = 0;
						lec->reg.Cuentas(i, L, cp, cd);
						if (ctrl == 3) ++cp; // control 3: cuentas mal sumadas
						if (al_ultimo) paq_s += cp, dr_s += cd; // (draws i..L-1 y sus paquetes; la L la recorre la serie)
						else serie.w[PalSgpr] = last.paquete[1], serie.w[PalRunSkip] = 0, paq_s += cp + 1, dr_s += cd + 1; // (+1: el paquete del primer draw i)
						bloques_ap += ap, ++saltos, saltadas += L - i + 1;
						at = static_cast<size_t>(last.paquete - d.w.data()) + (al_ultimo ? 0u : last.len);
						k = al_ultimo ? L : L + 1;
						if (al_ultimo) Ejecuta(last.paquete, serie, paq_s, dr_s), at += last.len, k = L + 1, ++traducidas_ultima;
						ns_salto += std::chrono::duration<double, std::nano>(std::chrono::steady_clock::now() - t0).count();
						// comprobacion: el estado tras el salto == referencia en el mismo punto
						Img chk = lec->inicial; uint32_t a = 0, b = 0;
						for (size_t q = 0; q < at; q += d.w[q] & 0xffffu) Ejecuta(d.w.data() + q, chk, a, b);
						if (std::memcmp(&chk, &serie, sizeof chk) != 0) ++difs;
						if (a != paq_s || b != dr_s) ++difs_cuenta;
						continue;
					}
				}
				if (i != Salto::Ninguno) k = i + 1;
			}
			Ejecuta(p, serie, paq_s, dr_s); // (ruta MT=0: el draw lo traduce la serie)
			at += p[0] & 0xffffu;
		}
		// fin de DCB (FotoMtTermina): la copia tiene que estar hecha antes de que el juego reescriba la DCB
		while (!lec->copiada.load(std::memory_order_acquire)) std::this_thread::yield();
		lec->lista.wait(false, std::memory_order_acquire);
		bloques_reg += lec->reg.Bloques();
		if (std::memcmp(&serie, &ref, sizeof ref) != 0) ++difs;
		if (paq_s != paq_r || dr_s != dr_r) ++difs_cuenta;
		serie = ref; // (sigue desde el estado correcto: los controles cuentan cada fallo)
		draws += d.draws;
		std::fill(d.w.begin(), d.w.end(), 0xdeadbeefu); // (el juego reescribe la DCB: el lector no puede estar leyendola)
	}
	lec->parar.store(true), lec->pedido.fetch_add(1), lec->pedido.notify_one();
	th.join();
	if (al_ultimo) std::printf("(modo emulador: la ultima draw de cada parte la recorre la serie marcada: %llu = 1 por salto; las de en medio, 0)\n", (unsigned long long)traducidas_ultima);
	std::printf("SaltoSim control %d: draws %llu, saltos %llu, draws en partes saltadas %llu (%.1f %%), draws TRADUCIDOS por la serie en partes saltadas %llu, "
	            "bloques aplicados por salto %.1f, salto %.0f ns de media; DIFERENCIAS de estado %llu, de cuentas %llu\n",
	            ctrl, (unsigned long long)draws, (unsigned long long)saltos, (unsigned long long)saltadas, 100.0 * saltadas / draws,
	            (unsigned long long)traducidas_en_saltos, saltos ? (double)bloques_ap / saltos : 0.0, saltos ? ns_salto / saltos : 0.0,
	            (unsigned long long)difs, (unsigned long long)difs_cuenta);
	const bool mal = difs != 0 || difs_cuenta != 0;
	if (ctrl == 0) return mal ? 1 : 0;
	std::printf("  control %d %s\n", ctrl, mal ? "DETECTADO" : "NO DETECTADO");
	return mal ? 0 : 1;
}
