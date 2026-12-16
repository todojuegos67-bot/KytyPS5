// (int-weave, docs §39) Simulacion de Reparto::Copia (tal cual) con instantaneas de tablas de registros indirectos (0x63,
// 0x64, 0x9f): la pasada lee la copia (y la instantanea); la serie, en cada tabla, compara la memoria del juego con la
// instantanea (Copia::Igual) y, si difiere, nada de la pasada vale desde ahi.
// Comprobaciones: (1) toda tabla que la pasada lee de la copia apunta a la instantanea (nunca a la memoria del juego);
// (2) para cada tabla que la serie acepta (Igual y ninguna anterior cambiada), lo que leyo la pasada == lo que lee la serie;
// (3) copiable <=> todas las tablas legibles y limpias (sin IB, predicacion...).
// Control 1: la serie no compara (Igual sin comparar) -> debe detectarse (2). Control 2: la copia no se reapunta -> (1).
// g++ -std=c++20 -O2 -I src tests/TablaCopiaSim.cpp -o /tmp/tabla && /tmp/tabla [dcbs] [semilla] [control]
#include "graphics/guest_gpu/mt/reparto.h"

#include <cstdio>
#include <cstdlib>
#include <random>
#include <vector>

using namespace Libs::Graphics::Mt;

namespace {
std::vector<uint32_t>* g_mem   = nullptr; // "memoria del juego": tablas
std::vector<bool>*     g_sucia = nullptr; // por tabla
uint32_t               g_tabla_palabras = 64;
int                    g_control = 0;

bool Copiable(uint64_t dir, uint32_t bytes) {
	const auto* base = reinterpret_cast<uint64_t>(g_mem->data()) <= dir ? g_mem->data() : nullptr;
	if (base == nullptr) return false;
	const uint64_t off = (dir - reinterpret_cast<uint64_t>(g_mem->data())) / 4u;
	if (off + bytes / 4u > g_mem->size()) return false;
	return !(*g_sucia)[off / g_tabla_palabras];
}
} // namespace

int main(int argc, char** argv) {
	const uint64_t dcbs    = argc > 1 ? std::strtoull(argv[1], nullptr, 10) : 100000;
	const uint64_t semilla = argc > 2 ? std::strtoull(argv[2], nullptr, 10) : 1;
	g_control              = argc > 3 ? std::atoi(argv[3]) : 0;
	std::mt19937_64 rng(semilla);
	std::vector<uint32_t> mem(64 * g_tabla_palabras);
	std::vector<bool>     sucia(64);
	g_mem = &mem, g_sucia = &sucia;
	uint64_t fallos = 0, tablas = 0, aceptadas = 0, cambiadas = 0, copiables = 0, paquetes = 0;
	Reparto::Copia c;
	for (uint64_t d = 0; d < dcbs; ++d) {
		for (auto& w: mem) w = static_cast<uint32_t>(rng());
		for (size_t i = 0; i < sucia.size(); ++i) sucia[i] = rng() % 100 < 3;
		// DCB: paquetes de registros (0x69), tablas (0x63/0x64/0x9f, 5 palabras), algun IB (0x3f) raro
		std::vector<uint32_t> dcb;
		struct T { size_t at; uint32_t tabla, pares; };
		std::vector<T> ts;
		bool hay_ib = false, hay_sucia = false;
		const uint32_t n = 4 + static_cast<uint32_t>(rng() % 60);
		for (uint32_t k = 0; k < n; ++k) {
			const uint32_t r = static_cast<uint32_t>(rng() % 100);
			if (r < 40) {
				const uint32_t op = r < 15 ? 0x63u : r < 20 ? 0x64u : 0x9fu;
				const uint32_t tabla = static_cast<uint32_t>(rng() % 64), pares = 1 + static_cast<uint32_t>(rng() % (g_tabla_palabras / 2));
				const uint64_t dir   = reinterpret_cast<uint64_t>(mem.data() + tabla * g_tabla_palabras);
				ts.push_back({dcb.size(), tabla, pares});
				hay_sucia = hay_sucia || sucia[tabla];
				dcb.push_back(0xc0000000u | ((5u - 2u) << 16u) | (op << 8u));
				dcb.push_back(static_cast<uint32_t>(dir & 0xfffffffcu)), dcb.push_back(static_cast<uint32_t>(dir >> 32u)), dcb.push_back(0), dcb.push_back(pares);
			} else if (r < 41) {
				hay_ib = true;
				dcb.push_back(0xc0000000u | ((4u - 2u) << 16u) | (0x3fu << 8u)), dcb.push_back(0), dcb.push_back(0), dcb.push_back(0);
			} else {
				dcb.push_back(0xc0000000u | ((3u - 2u) << 16u) | (0x69u << 8u)), dcb.push_back(static_cast<uint32_t>(rng() % 256)), dcb.push_back(static_cast<uint32_t>(rng()));
			}
		}
		paquetes += n;
		const bool ok = c.Toma(dcb.data(), dcb.size(), nullptr, &Copiable);
		if (ok != (!hay_ib && !hay_sucia)) {
			++fallos;
			if (fallos < 4) std::printf("FALLO copiable %d esperado %d\n", ok ? 1 : 0, !hay_ib && !hay_sucia ? 1 : 0);
		}
		if (!ok) continue;
		++copiables;
		if (g_control == 2) // CONTROL 2: la copia apunta a la memoria del juego
			for (const auto& x: c.inst) c.datos[x.at + 1] = static_cast<uint32_t>(x.dir & 0xfffffffcu), c.datos[x.at + 2] = static_cast<uint32_t>(x.dir >> 32u);
		// La pasada lee sus tablas (de la copia) AHORA; luego el juego/la GPU cambian memoria al azar; la serie llega despues.
		std::vector<std::vector<uint32_t>> leido;
		for (const auto& t: ts) {
			const uint64_t a = (uint64_t {c.datos[t.at + 1]} & 0xfffffffcu) | (uint64_t {c.datos[t.at + 2]} << 32u);
			const auto*    q = reinterpret_cast<const uint32_t*>(a);
			if (q >= mem.data() && q < mem.data() + mem.size()) {
				++fallos;
				if (fallos < 4) std::printf("FALLO: la pasada lee la memoria del juego (dcb %llu)\n", static_cast<unsigned long long>(d));
			}
			leido.emplace_back(q, q + t.pares * 2u);
		}
		// cambios entre la copia y la serie (en algunas DCB), y ademas entre tablas mientras la serie avanza
		if (rng() % 4 == 0) mem[rng() % mem.size()] ^= 1u + static_cast<uint32_t>(rng() % 0xffff);
		bool mal = false;
		for (size_t k = 0; k < ts.size(); ++k) {
			if (rng() % 16 == 0) mem[ts[k].tabla * g_tabla_palabras + rng() % (ts[k].pares * 2u)] ^= 0x10u;
			++tablas;
			const bool igual = c.Igual(dcb.data() + ts[k].at, g_control == 1);
			if (!igual) mal = true, ++cambiadas;
			if (mal) continue;
			++aceptadas;
			const uint32_t* real = mem.data() + ts[k].tabla * g_tabla_palabras;
			for (uint32_t w = 0; w < ts[k].pares * 2u; ++w)
				if (leido[k][w] != real[w]) {
					++fallos;
					if (fallos < 4) std::printf("FALLO: tabla aceptada distinta de la que lee la serie (dcb %llu)\n", static_cast<unsigned long long>(d));
					break;
				}
		}
	}
	std::printf("TablaCopiaSim dcbs %llu control %d: paquetes %llu, copiables %llu, tablas %llu (aceptadas %llu, cambiadas %llu); FALLOS %llu\n",
	            static_cast<unsigned long long>(dcbs), g_control, static_cast<unsigned long long>(paquetes), static_cast<unsigned long long>(copiables),
	            static_cast<unsigned long long>(tablas), static_cast<unsigned long long>(aceptadas), static_cast<unsigned long long>(cambiadas),
	            static_cast<unsigned long long>(fallos));
	return g_control == 0 ? (fallos == 0 ? 0 : 1) : (fallos != 0 ? 0 : 2);
}
