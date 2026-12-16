// (kyty-base-multihilo, paso 3a, docs §30) Prueba mt/entradaPm4.h::Decodifica (el MISMO codigo del hilo de la foto) contra
// una referencia escrita desde pm4Handlers.cpp + CommandProcessor::DrawIndex/DrawIndexOffset/DrawIndexAuto: paquetes
// aleatorios de cada forma, con estado aleatorio. Y los contadores de Medida con un hilo que suma (la foto) y otro que lee
// (el log del render), para TSan.
// Controles (deben dar diferencias): instancias del paquete ignoradas, tamano de indice de DRAW_INDEX_OFFSET mal, palabras
// de la direccion de indices al reves, base indirecta olvidada; TSan: contador sin atomico.
// uso: g++ -std=c++20 -O2 -pthread -I src tests/Medida3aSim.cpp -o /tmp/m3a && /tmp/m3a 1000000 3
#include "graphics/guest_gpu/mt/entradaPm4.h"

#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <random>
#include <thread>
#include <vector>

namespace {
using namespace Libs::Graphics::Mt;

struct Ref { // lo que la serie pasaria al ejecutor (DrawIndexArgs / DrawAutoArgs) en los campos de Entrada
	bool     indexada = false, indirecta = false;
	uint32_t cuenta = 0, instancias = 0, tipo = 0;
	uint64_t dir = 0, gpu_args = 0;
	uint32_t paso = 0;
};
struct Opc {
	bool sin_instancias = false, tam_mal = false, dir_al_reves = false, sin_base = false;
};

// Genera un paquete de draw con su referencia (como pm4Handlers.cpp + CommandProcessor).
void Genera(std::mt19937_64& r, const EntradaPm4::Estado& s, std::vector<uint32_t>& p, Ref& ref) {
	p.assign(10, 0);
	const uint32_t forma = static_cast<uint32_t>(r() % 7);
	const uint64_t dir   = (r() & 0xffffffffffull) & ~uint64_t {1};
	const uint32_t n     = static_cast<uint32_t>(r() % 100000);
	ref                  = {};
	switch (forma) {
		case 0: // 0xc0042700: max, dir lo, dir hi, count, flags
			p[0] = 0xc0042700u, p[1] = n + 5, p[2] = static_cast<uint32_t>(dir), p[3] = static_cast<uint32_t>(dir >> 32u), p[4] = n;
			ref  = {true, false, n, s.num_instances, s.index_type_and_size, dir, 0};
			break;
		case 1: { // 0xc0073a00: count, dir lo, dir hi, max_inst, -, -, inst, flags
			const uint32_t inst = static_cast<uint32_t>(r() % 4);
			p[0] = 0xc0073a00u, p[1] = n, p[2] = static_cast<uint32_t>(dir), p[3] = static_cast<uint32_t>(dir >> 32u), p[4] = 8, p[7] = inst;
			ref  = {true, false, n, inst != 0 ? inst : s.num_instances, s.index_type_and_size, dir, 0};
			break;
		}
		case 2: { // 0xc0033500: max, offset, count, flags (DrawIndexOffset)
			const uint32_t off = static_cast<uint32_t>(r() % 50000);
			p[0] = 0xc0033500u, p[1] = n + 1, p[2] = off, p[3] = n;
			const uint32_t t = s.index_type_and_size;
			const uint64_t tam = t == 0 ? 2 : t == 1 ? 4 : 1;
			ref = {true, false, n, s.num_instances, t, s.index_base_addr + off * tam, 0};
			break;
		}
		case 3: // 0xc0012d00: count, flags
			p[0] = 0xc0012d00u, p[1] = n;
			ref  = {false, false, n, s.num_instances, 0, 0, 0};
			break;
		case 4:
		case 5: { // 0xc0032400 / 0xc0032500: data_offset, -, -, initiator
			const uint32_t off = static_cast<uint32_t>(r() % 4096) * 4;
			p[0] = forma == 4 ? 0xc0032400u : 0xc0032500u, p[1] = off, p[4] = 2;
			ref  = {forma == 5, true, 1, 1, forma == 5 ? s.index_type_and_size : 0, forma == 5 ? s.index_base_addr : 0, s.draw_indirect_args_base_addr + off};
			break;
		}
		default: { // 0xc0082c00 / 0xc0083800
			const bool     ix  = r() % 2 == 0;
			const uint32_t off = static_cast<uint32_t>(r() % 4096) * 4;
			p[0] = ix ? 0xc0083800u : 0xc0082c00u, p[1] = off;
			p[8] = 20 + static_cast<uint32_t>(r() % 4) * 4;
			ref  = {ix, true, 1, 1, ix ? s.index_type_and_size : 0, ix ? s.index_base_addr : 0, s.draw_indirect_args_base_addr + off};
			ref.paso = p[8];
			break;
		}
	}
}

bool Igual(const Extractor::Entrada& e, const Ref& r, const Opc& o, const uint32_t* p, const EntradaPm4::Estado& s) {
	Extractor::Entrada x = e;
	// (controles: la decodificacion "mala" se simula alterando lo decodificado como lo haria el fallo)
	if (o.sin_instancias && ((p[0] >> 8u) & 0xffu) == 0x3a) x.instancias = s.num_instances;
	if (o.tam_mal && ((p[0] >> 8u) & 0xffu) == 0x35 && s.index_type_and_size != 0)
		x.dir_indices = s.index_base_addr + (x.dir_indices - s.index_base_addr) / (s.index_type_and_size == 1 ? 4u : 1u) * 2u;
	if (o.dir_al_reves && x.indexada && !x.indirecta && ((p[0] >> 8u) & 0xffu) != 0x35)
		x.dir_indices = (x.dir_indices >> 32u) | (x.dir_indices << 32u);
	if (o.sin_base && x.indirecta) x.gpu_args -= s.draw_indirect_args_base_addr;
	const uint32_t tipo = x.indexada ? x.tipo_indice : 0;
	return x.indexada == r.indexada && x.indirecta == r.indirecta && x.cuenta == r.cuenta && x.instancias == r.instancias &&
	       tipo == r.tipo && (x.indexada ? x.dir_indices == r.dir : true) && (r.paso == 0 || EntradaPm4::PasoIndirecto(p) == r.paso) && x.gpu_args == r.gpu_args;
}

uint64_t Corre(uint64_t semilla, uint64_t n, const Opc& o, uint64_t& raros) {
	std::mt19937_64       r(semilla);
	std::vector<uint32_t> p;
	Ref                   ref;
	uint64_t              dif = 0;
	raros                 = 0;
	for (uint64_t k = 0; k < n; ++k) {
		EntradaPm4::Estado s;
		s.index_type_and_size          = static_cast<uint32_t>(r() % 3);
		s.num_instances                = 1 + static_cast<uint32_t>(r() % 3);
		s.index_base_addr              = r() & 0xffffffffffull;
		s.draw_indirect_args_base_addr = r() & 0xffffffffffull;
		Genera(r, s, p, ref);
		Extractor::Entrada e;
		if (EntradaPm4::Decodifica(p.data(), s, e) != EntradaPm4::Bien) {
			++raros;
			continue;
		}
		dif += !Igual(e, ref, o, p.data(), s);
	}
	// Paquetes que no son draw o de forma rara: nunca Bien.
	const uint32_t no_draw[] = {0xc0017600u, 0xc0002700u, 0xc0013500u, 0xc0002d00u};
	for (const auto c: no_draw) {
		uint32_t q[12] = {c};
		Extractor::Entrada e;
		if (EntradaPm4::Decodifica(q, {}, e) == EntradaPm4::Bien) ++dif;
	}
	return dif;
}

// Hilo que suma y hilo que lee (como Kyty.Foto y el log del render).
uint64_t Contadores(uint64_t n, bool plano) {
	auto&    m = EntradaPm4::M();
	uint64_t plano_c = 0;
	std::thread t([&] {
		for (uint64_t k = 0; k < n; ++k) {
			m.Suma(m.draws), m.Suma(m.motivo[k % 7]);
			if (plano) ++plano_c;
		}
	});
	uint64_t visto = 0;
	for (uint64_t k = 0; k < n / 64; ++k) visto += m.draws.load(std::memory_order_relaxed) + (plano ? plano_c : 0);
	t.join();
	if (plano) std::printf("(leido %llu)\n", static_cast<unsigned long long>(visto));
	return m.draws.load(std::memory_order_relaxed);
}
} // namespace

int main(int argc, char** argv) {
	const uint64_t n = argc > 1 ? std::strtoull(argv[1], nullptr, 10) : 1000000;
	const uint32_t semillas = argc > 2 ? static_cast<uint32_t>(std::atoi(argv[2])) : 3;
	if (const char* c = std::getenv("M3A_CONTROL"); c != nullptr && std::strcmp(c, "plano") == 0) {
		std::printf("control contador plano: %llu\n", static_cast<unsigned long long>(Contadores(200000, true)));
		return 0;
	}
	bool ok = true;
	for (uint32_t k = 0; k < semillas; ++k) {
		uint64_t   raros = 0;
		const auto d     = Corre(k, n, {}, raros);
		std::printf("semilla %u: %llu draws, diferencias %llu, paquete raro %llu\n", k, (unsigned long long)n, (unsigned long long)d,
		            (unsigned long long)raros);
		ok = ok && d == 0 && raros == 0;
	}
	const uint64_t c = Contadores(n / 4 + 1000, false);
	std::printf("contadores con dos hilos: %llu -> %s\n", (unsigned long long)c, c == n / 4 + 1000 ? "OK" : "FALLO");
	ok = ok && c == n / 4 + 1000;
	struct {
		const char* nombre;
		Opc         o;
	} ctl[] = {{"control: instancias del paquete 0x3a ignoradas", {.sin_instancias = true}},
	           {"control: tamano de indice de DRAW_INDEX_OFFSET_2 mal", {.tam_mal = true}},
	           {"control: palabras de la direccion de indices al reves", {.dir_al_reves = true}},
	           {"control: base de los argumentos indirectos olvidada", {.sin_base = true}}};
	for (const auto& x: ctl) {
		uint64_t   raros = 0;
		const auto d     = Corre(99, n / 3 + 1000, x.o, raros);
		std::printf("%s: diferencias %llu -> %s\n", x.nombre, (unsigned long long)d, d != 0 ? "DETECTADO" : "NO DETECTADO");
		ok = ok && d != 0;
	}
	std::printf("RESULTADO: %s\n", ok ? "OK" : "FALLO");
	return ok ? 0 : 1;
}
