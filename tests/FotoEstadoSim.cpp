// (kyty-base-multihilo, paso 6b, docs §28) Simulacion del METODO de la foto de estado por draw (mt/fotoEstado.h): una
// pasada de estado sobre la DCB (los mismos manejadores, escrituras a memoria a un registro propio, IB seguidos) que apunta
// el estado antes de cada draw, y la serie que empareja cada draw con su foto (mt/fotoBusca.h, el codigo REAL) y compara.
// El interprete es un modelo (SET de registros, SET indirecto desde memoria, base de indices, instancias, WRITE_DATA, IB,
// push/pop/clear de contexto, COND_EXEC, draws directos e indirectos); los manejadores reales de ProcessPm4 no se pueden
// enlazar aqui: la prueba del emulador real es KYTY_MT_VERIFICA=1 en el juego.
// Comprueba: 0 diferencias y 0 draws sin foto con IB repetidos (misma direccion dos veces) y tramos que la serie salta;
// controles (deben detectarse): paquete omitido en la pasada, IB no seguido, orden cambiado, memoria escrita por la GPU
// durante la DCB (lo que la pasada no puede ver: el riesgo real que mide el verificador), pasada antes del reseteo de la DCB
// (Reset/ResetDeCe) y ventana sin resincronizar. Ademas: tramos de mas de 256 draws saltados (resincroniza) y el tope.
//   g++ -std=c++20 -O2 -pthread -I src tests/FotoEstadoSim.cpp -o foto && ./foto 3000000 3
//   TSan: -O1 -g -fsanitize=thread; controles (avisos de TSan): FOTO_CONTROL_TSAN=1 publica la foto antes de escribirla,
//   FOTO_CONTROL=liberada reescribe la DCB sin esperar a la pasada, FOTO_CONTROL=cierre libera las fotos a mitad de pasada.
#include "graphics/guest_gpu/mt/fotoBusca.h"

#include <array>
#include <atomic>
#include <chrono>
#include <thread>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <map>
#include <memory>
#include <random>
#include <vector>

namespace {
enum Op : uint32_t { SET = 1, SETIND, IBASE, NINST, WRITE, IB, DRAW, DRAWIND, PUSH, POP, CLEAR, CONDEXEC, NOP, SALTA, INCDE, MARCA, ETIQUETA, DISP };
// (log 20261215-220559) Registros 48..63: los de compute; un dispatch lee 48..51 (sus "SGPR usadas"). La serie del
// modelo los deja a 0 tras cada dispatch (como la serie del emulador, que no conserva el estado de compute que leeria un
// draw): un draw no lee compute ni un dispatch el grafico; la comparacion es por clase (FotoMtIgualClase).
constexpr uint32_t RegCompute = 48, UsadasCompute = 4;
constexpr uint32_t NReg = 64, NMem = 256;
uint32_t H(Op op, uint32_t len) { return (op << 8u) | len; }

struct Estado {
	std::array<uint32_t, NReg> r {}, guardado {}, tipo {};
	uint32_t                   marcador = 0; // (NOP de marcador de user data: el tipo de las SET siguientes)
	bool     pushed = false;
	uint32_t ibase = 0, ninst = 1, de = 0;
	uint32_t cuenta = 0; // (log 20261216-004900: cs_user_sgpr.count, marca maxima id+1 de los SET de compute; el dispatch no la lee)
	bool operator==(const Estado&) const = default;
};
struct Foto {
	const uint32_t* paquete = nullptr;
	Estado          e;
};
struct Opc {
	bool omite_setind = false, ib_no_seguido = false, orden_cambiado = false, gpu_escribe = false;
	bool pasada_antes_del_reseteo = false, sin_resync = false, omite_marcador = false;
	bool tabla_sin_registro = false;
	bool con_count = false; // (control: compara tambien cs_user_sgpr.count en el dispatch)
	bool comparar_todo = false; // (control: compara todo el estado en cada draw/dispatch, como antes)
	bool con_sucias = false; // (tablas con datos de la GPU sin descargar: la pasada para; solo la serie base) // (log 20261215-203731: la pasada lee un bloque indirecto sin ver sus escrituras pendientes) // (revision: Reset/ResetDeCe; ventana sin resincronizar)
	size_t tope = Libs::Graphics::Mt::Foto::TopeFotos;
};
struct Res {
	uint64_t draws = 0, fotos = 0, comparadas = 0, dif = 0, sin_foto = 0, no_usadas = 0, resync = 0, sobre_tope = 0, paradas = 0;
};

struct Proc {
	Estado                                   s;
	std::vector<uint32_t>*                   mem = nullptr;
	std::map<uint32_t, uint32_t>*            record = nullptr; // (pasada: escrituras a su registro)
	const std::vector<std::vector<uint32_t>>* ibs = nullptr;
	bool                                     pasada = false;
	const Opc*                               o = nullptr;
	std::vector<std::unique_ptr<Foto>>*      fotos = nullptr;
	size_t                                   n = 0, cursor = 0;
	Res*                                     res = nullptr;
	std::vector<uint8_t>* gpu_sucia = nullptr; // (tablas que la GPU escribio: la serie las descarga; la pasada para)
	// (con hilo: el protocolo del emulador, graphicsRun.cpp FotoMtPaso/FotoMtEmpieza) publicadas en orden, lista al acabar.
	std::atomic<size_t>* publicadas = nullptr;
	std::atomic<bool>*   lista      = nullptr;
	bool                  parada    = false;
	uint32_t Lee(uint32_t a) const {
		if (record != nullptr && !o->tabla_sin_registro)
			if (auto it = record->find(a % NMem); it != record->end()) return it->second;
		return (*mem)[a % NMem];
	}
	void Escribe(uint32_t a, uint32_t v) {
		if (record != nullptr) (*record)[a % NMem] = v;
		else (*mem)[a % NMem] = v;
	}
	void Hook(const uint32_t* p) {
		if (pasada) {
			if (n >= o->tope) return void(++res->sobre_tope);
			if (publicadas != nullptr) {
				static const bool control_tsan = std::getenv("FOTO_CONTROL_TSAN") != nullptr; // (publica ANTES de escribir)
				static const bool retrasada    = std::getenv("FOTO_PASADA_LENTA") != nullptr; // (la pasada va detras de la serie)
				if (retrasada && (n & 7u) == 0) std::this_thread::sleep_for(std::chrono::microseconds(20));
				if (!(*fotos)[n]) (*fotos)[n] = std::make_unique<Foto>();
				auto& f = *(*fotos)[n];
				if (control_tsan) publicadas->store(n + 1, std::memory_order_release);
				f.paquete = p, f.e = s;
				publicadas->store(++n, std::memory_order_release);
				return;
			}
			if (n == fotos->size()) fotos->push_back(std::make_unique<Foto>());
			auto& f = *(*fotos)[n++];
			f.paquete = p, f.e = s;
			return;
		}
		++res->draws;
		bool   rs = false;
		size_t i  = SIZE_MAX;
		if (publicadas != nullptr) {
			i = Libs::Graphics::Mt::Foto::Busca(*fotos, publicadas->load(std::memory_order_acquire), cursor, p, rs, o->sin_resync);
			for (uint32_t k = 0; i == SIZE_MAX; ++k) {
				const bool acabada = lista->load(std::memory_order_acquire);
				i = Libs::Graphics::Mt::Foto::Busca(*fotos, publicadas->load(std::memory_order_acquire), cursor, p, rs, o->sin_resync);
				if (acabada) break;
				if (k > 64) std::this_thread::yield();
			}
		} else {
			i = Libs::Graphics::Mt::Foto::Busca(*fotos, n, cursor, p, rs, o->sin_resync);
		}
		res->resync += rs;
		if (i == SIZE_MAX) return void(++res->sin_foto);
		++res->comparadas;
		const Estado& f = (*fotos)[i]->e;
		bool          igual;
		if (o->comparar_todo) {
			Estado m_cs = s; // (lo que la serie deja en m_cs: los SET del dispatch no llegan)
			for (uint32_t k = RegCompute; k < NReg; ++k) m_cs.r[k] = 0, m_cs.tipo[k] = 0;
			igual = f == m_cs;
		} else if (((p[0] >> 8u) == DISP)) {
			igual = true;
			for (uint32_t k = RegCompute; k < RegCompute + UsadasCompute; ++k) igual = igual && f.r[k] == s.r[k] && f.tipo[k] == s.tipo[k];
			if (o->con_count) igual = igual && f.cuenta == s.cuenta;
		} else {
			igual = f.pushed == s.pushed && f.ibase == s.ibase && f.ninst == s.ninst && f.de == s.de && f.marcador == s.marcador;
			for (uint32_t k = 0; k < RegCompute; ++k)
				igual = igual && f.r[k] == s.r[k] && f.tipo[k] == s.tipo[k] && f.guardado[k] == s.guardado[k];
		}
		if (!igual) {
			++res->dif;
			if (std::getenv("FOTO_DBG") != nullptr && res->dif < 4) {
				std::printf("dif en op %u:", p[0] >> 8u);
				for (uint32_t k = 0; k < NReg; ++k) if (f.r[k] != s.r[k] || f.tipo[k] != s.tipo[k]) std::printf(" r%u %x/%x t%u/%u", k, f.r[k], s.r[k], f.tipo[k], s.tipo[k]);
				std::printf(" pushed %d/%d ninst %u/%u de %u/%u marc %u/%u ibase %u/%u\n", f.pushed, s.pushed, f.ninst, s.ninst, f.de, s.de, f.marcador, s.marcador, f.ibase, s.ibase);
			}
		}
	}
	void Run(const std::vector<uint32_t>& l, bool salta_tramos) {
		for (size_t at = 0; at < l.size() && !parada;) {
			const uint32_t* p   = l.data() + at;
			const Op        op  = static_cast<Op>(p[0] >> 8u);
			const uint32_t  len = p[0] & 0xffu;
			at += len;
			if (op == DRAW || op == DRAWIND || op == DISP) Hook(p);
			// (control: orden cambiado) la pasada aplica el SET siguiente antes que este
			if (pasada && o->orden_cambiado && op == SET && at < l.size() && (l[at] >> 8u) == SET) {
				const uint32_t* q = l.data() + at;
				s.r[q[1] % NReg] = q[2];
				s.r[p[1] % NReg] = p[2];
				at += l[at] & 0xffu;
				continue;
			}
			switch (op) {
				case SET:
					if (p[1] % NReg >= RegCompute) {
						// (log 20261216-004900: la pasada aplica el SET_SH_REG de 12 SGPR; la serie ejecuta con count 2/8 tras el
						// SET_SH_REG_INDIRECT: las SGPR que el shader no usa no llegan a la serie, y su count queda menor)
						if (!pasada && p[1] % NReg >= RegCompute + UsadasCompute) { s.marcador = 0; break; }
						s.cuenta = std::max(s.cuenta, p[1] % NReg - RegCompute + 1);
					}
					s.r[p[1] % NReg] = p[2], s.tipo[p[1] % NReg] = s.marcador, s.marcador = 0;
					break;
				case ETIQUETA: // (una etiqueta que la CPU ve: el juego puede reutilizar lo ya ejecutado de la DCB)
					if (!pasada && lista != nullptr && salta_tramos) {
						static const bool sin_esperar = [] { const char* v = std::getenv("FOTO_CONTROL"); return v != nullptr && std::strcmp(v, "etiqueta") == 0; }();
						if (!sin_esperar) // (FotoMtTermina al principio de WriteAtEndOfPipe / WriteData / Flip...)
							while (!lista->load(std::memory_order_acquire)) std::this_thread::yield();
						for (size_t k = 0; k + len < at; ++k) const_cast<uint32_t&>(l[k]) = H(NOP, 1); // (reescrito)
					}
					break;
				case DISP:
					// (la serie ejecuta con los valores de sus SET: ese es el estado efectivo; lo que no guarda es m_cs, ver Hook)
					break;
				case MARCA:
					if (!(pasada && o->omite_marcador)) s.marcador = p[1];
					break;
				case SETIND:
					if (pasada && o->omite_setind) break;
					if (pasada && gpu_sucia != nullptr) {
						bool sucia = false;
						for (uint32_t k = 0; k < p[2]; ++k) sucia = sucia || (*gpu_sucia)[(p[3] + k) % NMem] != 0;
						if (sucia) return void(parada = true); // (la pasada para: lo de despues, sin foto)
					}
					for (uint32_t k = 0; k < p[2]; ++k) s.r[(p[1] + k) % NReg] = Lee(p[3] + k);
					break;
				case IBASE: s.ibase = p[1]; break;
				case NINST: s.ninst = p[1]; break;
				case WRITE: Escribe(p[1], p[2]); break;
				case IB:
					if (pasada && o->ib_no_seguido) break;
					Run((*ibs)[p[1]], salta_tramos);
					break;
				case DRAW:
					if (!pasada && o->gpu_escribe && (p[1] & 7u) == 0) (*mem)[p[1] % NMem] ^= 0x5a5a; // (un shader escribe)
					break;
				case DRAWIND: s.ninst = Lee(p[1]); break; // (los argumentos indirectos dejan las instancias: estado)
				case PUSH: s.guardado = s.r, s.pushed = true; break;
				case POP:
					if (s.pushed) s.r = s.guardado, s.pushed = false;
					break;
				case CLEAR: s.r = {}, s.ibase = 0, s.ninst = 1, s.cuenta = 0; break;
				case INCDE: ++s.de; break;
				case CONDEXEC:
					if (Lee(p[1]) == 0) { // salta los `p[2]` paquetes siguientes
						for (uint32_t k = 0; k < p[2] && at < l.size(); ++k) at += l[at] & 0xffu;
					}
					break;
				case SALTA: // (un tramo que la serie hace por otro camino: lista nativa; la pasada lo recorre)
					if (!pasada && salta_tramos) {
						for (uint32_t k = 0; k < p[1] && at < l.size(); ++k) {
							const uint32_t* q = l.data() + at;
							if ((q[0] >> 8u) == DRAW) ++res->no_usadas;
							at += q[0] & 0xffu;
						}
					}
					break;
				default: break;
			}
		}
	}
};

std::vector<uint32_t> Lista(std::mt19937_64& r, size_t n, uint32_t nib, bool con_ib, bool con_salta) {
	std::vector<uint32_t> l;
	for (size_t i = 0; i < n; ++i) {
		const uint32_t k = static_cast<uint32_t>(r() % 100);
		if (k < 30) l.insert(l.end(), {H(SET, 3), static_cast<uint32_t>(r() % NReg), static_cast<uint32_t>(r())});
		else if (k < 36) l.insert(l.end(), {H(SETIND, 4), static_cast<uint32_t>(r() % NReg), 1 + static_cast<uint32_t>(r() % 6), static_cast<uint32_t>(r() % NMem)});
		else if (k < 39) l.insert(l.end(), {H(IBASE, 2), static_cast<uint32_t>(r())});
		else if (k < 42) l.insert(l.end(), {H(NINST, 2), 1 + static_cast<uint32_t>(r() % 4)});
		else if (k < 48) l.insert(l.end(), {H(WRITE, 3), static_cast<uint32_t>(r() % NMem), static_cast<uint32_t>(r() % 3)});
		else if (k < 52 && con_ib && nib != 0) l.insert(l.end(), {H(IB, 2), static_cast<uint32_t>(r() % nib)});
		else if (k < 74) l.insert(l.end(), {H(DRAW, 2), static_cast<uint32_t>(r() % NMem)});
		else if (k < 79) l.insert(l.end(), {H(DRAWIND, 2), static_cast<uint32_t>(r() % NMem)});
		else if (k < 81) l.insert(l.end(), {H(PUSH, 1)});
		else if (k < 83) l.insert(l.end(), {H(POP, 1)});
		else if (k < 84) l.insert(l.end(), {H(CLEAR, 1)});
		else if (k < 85) l.insert(l.end(), {H(INCDE, 1)});
		else if (k < 86 && con_ib) l.insert(l.end(), {H(MARCA, 2), 1 + static_cast<uint32_t>(r() % 2)});
		else if (k < 87 && con_ib && r() % 8 == 0) l.insert(l.end(), {H(ETIQUETA, 1)});
		else if (k >= 95 && con_ib) { // un dispatch con sus SGPR usadas escritas antes (y a veces otra de compute no usada)
			for (uint32_t j = 0; j < UsadasCompute; ++j) l.insert(l.end(), {H(SET, 3), RegCompute + j, static_cast<uint32_t>(r())});
			if (r() % 2 == 0) l.insert(l.end(), {H(SET, 3), RegCompute + UsadasCompute + static_cast<uint32_t>(r() % 12), static_cast<uint32_t>(r())});
			l.insert(l.end(), {H(DISP, 1)});
		}
		else if (k < 87) l.insert(l.end(), {H(CONDEXEC, 3), static_cast<uint32_t>(r() % NMem), 1 + static_cast<uint32_t>(r() % 3)});
		else if (k < 89 && con_salta) { // un tramo de draws solos (sin estado) que la serie salta
			const uint32_t m = r() % 50 == 0 ? 300 + static_cast<uint32_t>(r() % 300) : 1 + static_cast<uint32_t>(r() % 4); // (a veces > ventana)
			l.insert(l.end(), {H(SALTA, 2), m});
			for (uint32_t j = 0; j < m; ++j) l.insert(l.end(), {H(DRAW, 2), 1});
		} else l.insert(l.end(), {H(NOP, 1)});
	}
	return l;
}

Res Caso(uint64_t semilla, size_t paquetes, const Opc& o, bool hilo = false) {
	std::mt19937_64 r(semilla);
	std::vector<std::vector<uint32_t>> ibs;
	for (uint32_t i = 0; i < 6; ++i) ibs.push_back(Lista(r, 5 + r() % 40, 0, false, false)); // (IB sin IB dentro)
	const auto dcb = Lista(r, paquetes, static_cast<uint32_t>(ibs.size()), true, true);
	std::vector<uint32_t> mem(NMem);
	for (auto& x: mem) x = static_cast<uint32_t>(r() % 3);
	std::vector<uint8_t> gpu_sucia(NMem);
	for (auto& x: gpu_sucia) x = o.con_sucias && r() % 512 == 0; // (unas pocas palabras con datos de la GPU sin descargar)
	Estado inicio;
	for (auto& x: inicio.r) x = static_cast<uint32_t>(r());
	inicio.de = static_cast<uint32_t>(r() % 9), inicio.pushed = (r() % 2) == 0;
	// Lo que la serie hace al empezar la DCB (Reset si reset_processor, siempre ResetDeCe/SetFlip); la pasada parte de AQUI.
	Estado serie0 = inicio;
	if (r() % 3 == 0) serie0 = Estado {};
	serie0.de = 0;
	const Estado pasada0 = o.pasada_antes_del_reseteo ? inicio : serie0;
	Res                                res;
	std::vector<std::unique_ptr<Foto>> fotos;
	std::map<uint32_t, uint32_t>       record;
	Proc pasada;
	pasada.s = pasada0, pasada.mem = &mem, pasada.record = &record, pasada.ibs = &ibs, pasada.pasada = true, pasada.o = &o;
	pasada.fotos = &fotos, pasada.res = &res, pasada.gpu_sucia = &gpu_sucia;
	const auto mem0 = mem;
	if (hilo) { // la pasada en su hilo, a la vez que la serie (sobre una copia de la memoria: ver la cabecera)
		std::vector<uint32_t> mem_pasada = mem;
		Res                   res_pasada;
		std::atomic<size_t>   publicadas {0};
		std::atomic<bool>     lista {false};
		fotos.resize(o.tope < 100000 ? o.tope : 100000);
		pasada.mem = &mem_pasada, pasada.res = &res_pasada, pasada.publicadas = &publicadas;
		std::thread t([&] {
			pasada.Run(dcb, false);
			lista.store(true, std::memory_order_release);
		});
		static const char* control = std::getenv("FOTO_CONTROL");
		if (control != nullptr && std::strcmp(control, "cierre") == 0) { // (cierre a mitad de pasada sin pararla)
			for (auto& f: fotos) f.reset();
			t.join();
			return res;
		}
		Proc serie;
		serie.s = serie0, serie.mem = &mem, serie.ibs = &ibs, serie.o = &o, serie.fotos = &fotos, serie.res = &res;
		serie.publicadas = &publicadas, serie.lista = &lista;
		serie.Run(dcb, true);
		// (revision bd82e0f5f) Antes de dar la DCB por completa y reescribir su memoria, esperar a la pasada (`lista`), y al
		// cerrar, pararla antes de liberar sus fotos. Controles (con TSan): FOTO_CONTROL=liberada / cierre no esperan.
		if (control != nullptr && std::strcmp(control, "liberada") == 0) {
			for (auto& w: const_cast<std::vector<uint32_t>&>(dcb)) w = H(NOP, 1); // (la DCB reescrita tras completar)
		} else {
			while (!lista.load(std::memory_order_acquire)) std::this_thread::yield();
		}
		t.join();
		res.fotos = pasada.n, res.paradas = pasada.parada, res.sobre_tope = res_pasada.sobre_tope;
		return res;
	}
	pasada.Run(dcb, false);
	res.fotos = pasada.n;
	res.paradas = pasada.parada;
	if (mem != mem0) std::abort(); // (la pasada no escribe la memoria del juego)
	Proc serie;
	serie.s = serie0, serie.mem = &mem, serie.ibs = &ibs, serie.o = &o, serie.fotos = &fotos, serie.n = pasada.n, serie.res = &res;
	serie.Run(dcb, true);
	return res;
}
} // namespace

int main(int argc, char** argv) {
	const uint64_t total = argc > 1 ? std::strtoull(argv[1], nullptr, 10) : 1000000;
	const uint32_t sem   = argc > 2 ? static_cast<uint32_t>(std::strtoul(argv[2], nullptr, 10)) : 3;
	bool           ok    = true;
	for (uint32_t s = 0; s < sem; ++s) {
		Res acc;
		std::mt19937_64 r(1000 + s);
		for (uint64_t hechos = 0; hechos < total;) {
			const size_t n = 50 + r() % 4000;
			const Res    x = Caso(r(), n, Opc {.con_sucias = true});
			acc.draws += x.draws, acc.fotos += x.fotos, acc.comparadas += x.comparadas, acc.dif += x.dif;
			acc.sin_foto += x.sin_foto, acc.no_usadas += x.no_usadas, acc.resync += x.resync, acc.paradas += x.paradas;
			hechos += n;
		}
		std::printf("semilla %u: %llu paquetes, draws en serie %llu, fotos %llu, comparadas %llu, diferencias %llu, sin foto %llu, "
		            "fotos de tramos saltados (sin usar) %llu, resincronizados %llu, pasadas paradas en tabla de la GPU %llu\n",
		            s, static_cast<unsigned long long>(total), static_cast<unsigned long long>(acc.draws),
		            static_cast<unsigned long long>(acc.fotos), static_cast<unsigned long long>(acc.comparadas),
		            static_cast<unsigned long long>(acc.dif), static_cast<unsigned long long>(acc.sin_foto),
		            static_cast<unsigned long long>(acc.no_usadas), static_cast<unsigned long long>(acc.resync),
		            static_cast<unsigned long long>(acc.paradas));
		ok = ok && acc.dif == 0 && acc.comparadas + acc.sin_foto == acc.draws &&
		     acc.resync != 0 && acc.paradas != 0 && (acc.sin_foto != 0) == (acc.paradas != 0);
	}
	{ // La pasada en su hilo (el protocolo del emulador): mismos resultados que en serie; con TSan, 0 avisos.
		std::mt19937_64 r(99);
		uint64_t        dif_hilo = 0, dif_ref = 0, comp_hilo = 0, comp_ref = 0;
		for (uint64_t hechos = 0; hechos < total / 3 + 1000;) {
			const size_t   n  = 50 + r() % 4000;
			const uint64_t sm = r();
			const Res      a  = Caso(sm, n, Opc {.con_sucias = true}, true);
			const Res      b  = Caso(sm, n, Opc {.con_sucias = true}, false);
			dif_hilo += a.dif, dif_ref += b.dif, comp_hilo += a.comparadas, comp_ref += b.comparadas;
			hechos += n;
		}
		const bool bien = dif_hilo == 0 && comp_hilo == comp_ref && dif_ref == 0;
		std::printf("pasada en su hilo: comparadas %llu (sin hilo %llu), diferencias %llu -> %s\n",
		            static_cast<unsigned long long>(comp_hilo), static_cast<unsigned long long>(comp_ref),
		            static_cast<unsigned long long>(dif_hilo), bien ? "OK" : "FALLO");
		ok = ok && bien;
	}
	{ // Tope de fotos por DCB (pequeno a proposito): sin diferencias; los draws sobre el tope, sin foto.
		Res acc;
		std::mt19937_64 r(55);
		Opc             o;
		o.tope = 100;
		for (uint64_t hechos = 0; hechos < total / 3 + 1000;) {
			const size_t n = 50 + r() % 4000;
			const Res    x = Caso(r(), n, o);
			acc.dif += x.dif, acc.sin_foto += x.sin_foto, acc.sobre_tope += x.sobre_tope, acc.draws += x.draws;
			hechos += n;
		}
		const bool bien = acc.dif == 0 && acc.sobre_tope != 0 && acc.sin_foto != 0;
		std::printf("tope de fotos por DCB = 100: diferencias %llu, sin foto %llu (sobre el tope %llu) -> %s\n",
		            static_cast<unsigned long long>(acc.dif), static_cast<unsigned long long>(acc.sin_foto),
		            static_cast<unsigned long long>(acc.sobre_tope), bien ? "OK" : "FALLO");
		ok = ok && bien;
	}
	const struct {
		const char* n;
		Opc         o;
	} ctl[] = {{"control: paquete omitido en la pasada (SET indirecto)", {.omite_setind = true}},
	           {"control: IB no seguido en la pasada", {.ib_no_seguido = true}},
	           {"control: orden cambiado (dos SET seguidos al reves)", {.orden_cambiado = true}},
	           {"control: memoria escrita por la GPU durante la DCB", {.gpu_escribe = true}},
	           {"control: pasada antes de Reset/ResetDeCe (la revision de ddb814323)", {.pasada_antes_del_reseteo = true}},
	           {"control: ventana sin resincronizar (la serie salta mas de 256 draws)", {.sin_resync = true}},
	           {"control: la pasada no aplica los NOP de marcador de user data (log 20261215-202444)", {.omite_marcador = true}},
	           {"control: la pasada lee el bloque indirecto sin su registro (log 20261215-203731)", {.tabla_sin_registro = true}},
	           {"control: comparar todo el estado en cada paquete (log 20261215-220559)", {.comparar_todo = true}},
	           {"control: comparar cs_user_sgpr.count en el dispatch (log 20261216-004900)", {.con_count = true}}};
	for (const auto& c: ctl) {
		Res acc;
		std::mt19937_64 r(77);
		for (uint64_t hechos = 0; hechos < total / 3 + 1000;) {
			const size_t n = 50 + r() % 4000;
			const Res    x = Caso(r(), n, c.o);
			acc.dif += x.dif, acc.sin_foto += x.sin_foto;
			hechos += n;
		}
		const bool det = acc.dif + acc.sin_foto != 0;
		std::printf("%s: diferencias %llu, sin foto %llu -> %s\n", c.n, static_cast<unsigned long long>(acc.dif),
		            static_cast<unsigned long long>(acc.sin_foto), det ? "DETECTADO" : "NO DETECTADO");
		ok = ok && det;
	}
	std::printf("%s\n", ok ? "RESULTADO: OK" : "RESULTADO: FALLO");
	return ok ? 0 : 1;
}
