// (kyty-base-multihilo, hitos 3 y 4 de 3c, docs §35) Simulacion de mt/reparto.h (tal cual): la pasada (fotos y tramos),
// W hilos T que graban tramos en su anillo propio, y la serie del hilo de render que NUNCA espera: usa un tramo solo si
// estaba Hecho cuando llego a su primera draw; si no, graba esas draws ella misma. La DCB se copia al empezar; al acabar la
// serie (EOP) el juego reescribe la original.
// Comprobaciones: la salida (lo que llega a la GPU) es exactamente la secuencia de draws de la DCB, en orden, cada una una
// vez; ningun segmento usado tiene el anillo pisado; la pasada nunca lee la DCB original despues de reescrita; la serie no
// espera nunca.
// Modos: paso a paso (determinista, millones de draws, velocidades al azar) e hilos de verdad (TSan).
// Controles (errores metidos a proposito, deben detectarse): 1 ejecutar tramo no cerrado (Reclama sin mirar estado),
// 2 leer DCB reescrita (sin copia), 3 orden de publicacion roto (Hecho publicado antes de escribir las fotos), 4 anillo
// compartido entre hilos T.
// g++ -std=c++20 -O2 -I src tests/RepartoSim.cpp -o /tmp/reparto && /tmp/reparto [draws] [semilla] [control] [hilos]
#include "graphics/guest_gpu/mt/reparto.h"

#include <atomic>
#include <chrono>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <random>
#include <thread>
#include <vector>

using namespace Libs::Graphics::Mt;

namespace {

struct Item {
	bool     draw     = true;
	bool     pasada_t = true; // la pasada la manda a T (si no, cierra el tramo: va a la serie)
	bool     t_falla  = false; // T no la puede grabar (parte el segmento)
	uint32_t id       = 0;
};
struct Foto {
	uint32_t              tramo   = Reparto::Ninguno;
	uint32_t              valor   = 0; // lo que la pasada leyo del paquete
	bool                  grabada = false; // (lo escribe el hilo T antes de Termina)
	uint32_t              seg     = 0;
};
struct Segmento {
	std::vector<uint32_t> draws; // ids
	uint32_t              anillo = 0, off = 0, len = 0, suma = 0;
};
struct Anillo {
	std::vector<uint32_t> mem = std::vector<uint32_t>(1u << 16);
	uint32_t              off = 0;
};

struct Mundo {
	int                                control = 0;
	uint32_t                           W       = 2;
	std::vector<Item>                  dcb;
	std::vector<uint32_t>              orig; // la DCB en la memoria del juego
	std::atomic<uint32_t>              epoca_orig {0};
	Reparto::Copia                     copia;
	Reparto::Cola                      cola;
	std::vector<Foto>                  fotos;
	std::atomic<uint32_t>              publicadas {0};
	std::atomic<bool>                  abortar {false};
	std::vector<std::vector<Segmento>> segs_tramo = std::vector<std::vector<Segmento>>(Reparto::TopeTramos);
	std::vector<Anillo>                anillos;
	uint64_t                           fallos = 0, lee_reescrita = 0, a_tiempo = 0, tarde = 0, draws_t = 0, draws_serie = 0;
	uint64_t                           anillo_pisado = 0;
	std::vector<uint32_t>              salida;
};

// Trabajo simulado (solo el modo con hilos): ns por draw de la serie, de la pasada y de cada hilo T (proporciones del log
// del juego: serie ~1,2 us/draw; foto ~0,4; grabar ~1,3).
uint32_t g_ns_serie = 0, g_ns_pasada = 0, g_ns_t = 0;
void Gira(uint32_t ns) {
	if (ns == 0) return;
	const auto t0 = std::chrono::steady_clock::now();
	while (std::chrono::steady_clock::now() - t0 < std::chrono::nanoseconds(ns)) {}
}

uint32_t Suma(const uint32_t* p, uint32_t n) {
	uint32_t s = 2166136261u;
	for (uint32_t i = 0; i < n; ++i) s = (s ^ p[i]) * 16777619u;
	return s;
}

// ------------------------------------------------------------------------------------------------ pasada (paso a paso)
struct Pasada {
	Mundo&   m;
	uint32_t k = 0, epoca0 = 0;
	bool     hecha = false;
	bool     hilos_de_verdad = false;
	void Empieza() {
		k = 0, hecha = false, epoca0 = m.epoca_orig.load();
		if (!hilos_de_verdad) {
			m.copia.ok = false;
			if (m.control != 2) (void)m.copia.Toma(m.orig.data(), m.orig.size());
		}
		m.cola.Empieza(m.W);
	}
	// Un paquete. true: acabo la DCB.
	bool Paso() {
		if (hecha) return true;
		if (k == m.dcb.size()) {
			m.cola.Fin();
			return hecha = true;
		}
		const Item& it = m.dcb[k];
		Foto&       f  = m.fotos[k];
		const bool  abortada = m.abortar.load(std::memory_order_acquire); // (la serie acabo la DCB: sigue el estado, sin fotos)
		// lee el paquete: de la copia (hito 3) o, en el control 2, de la memoria del juego
		uint32_t v;
		if (m.copia.ok) v = m.copia.datos[2 * k + 1];
		else {
			if (m.epoca_orig.load(std::memory_order_acquire) != epoca0) ++m.lee_reescrita;
			v = m.orig[2 * k + 1];
		}
		if (abortada) {
			m.cola.Cierra();
			++k;
			return false;
		}
		Gira(g_ns_pasada);
		f.valor = v, f.grabada = false, f.seg = 0, f.tramo = Reparto::Ninguno;
		if (!it.draw || !it.pasada_t) m.cola.Cierra();
		else f.tramo = m.cola.Agrega(k, k);
		m.publicadas.store(k + 1, std::memory_order_release);
		++k;
		return false;
	}
};

// ------------------------------------------------------------------------------------------------ hilo T (paso a paso)
struct HiloT {
	Mundo&   m;
	uint32_t yo;
	uint32_t tramo = Reparto::Ninguno, i = 0, nseg = 0;
	bool     dcb_acabada = false, abierto = false;
	Segmento seg;

	uint32_t pend_off = 0; bool pend = false; // (control 4: reserva en dos pasos)
	void Empieza() { tramo = Reparto::Ninguno, dcb_acabada = false, abierto = false, pend = false; }
	Anillo& MiAnillo() { return m.anillos[m.control == 4 ? 0 : yo]; }
	void CierraSeg() {
		if (!abierto) return;
		abierto = false;
		if (!seg.draws.empty()) m.segs_tramo[tramo].push_back(seg);
	}
	// true: nada mas que hacer en esta DCB
	bool Paso() {
		if (dcb_acabada) return true;
		if (tramo == Reparto::Ninguno) {
			const uint32_t t = m.cola.Toma(false);
			if (t == Reparto::Ninguno) return dcb_acabada = true;
			if (t == Reparto::Cola::Vacio) return false;
			if (!m.cola.Empieza(t, yo)) return false; // tarde: ni se graba
			tramo = t, i = 0, nseg = 0;
			m.segs_tramo[t].clear();
			if (m.control == 3) (void)m.cola.Termina(tramo, true); // (control: Hecho antes de escribir)
			return false;
		}
		const auto&    tr = m.cola[tramo];
		if (i == tr.n) {
			CierraSeg();
			if (m.control != 3) (void)m.cola.Termina(tramo);
			tramo = Reparto::Ninguno;
			return false;
		}
		const uint32_t k  = tr.primera + i++;
		const Item&    it = m.dcb[k];
		Foto&          f  = m.fotos[k];
		if (it.t_falla) {
			CierraSeg();
			return false;
		}
		Gira(g_ns_t);
		Anillo& a = MiAnillo();
		if (m.control == 4 && !pend) { // reserva en dos pasos (otro hilo T puede meterse en medio)
			pend_off = a.off, pend = true, --i;
			return false;
		}
		const uint32_t off = m.control == 4 ? pend_off : a.off;
		pend = false;
		if (off + 4 > a.mem.size()) { CierraSeg(); return false; } // anillo lleno: parte
		for (uint32_t w = 0; w < 4; ++w) a.mem[off + w] = f.valor * 4u + w + yo * 977u;
		a.off = off + 4;
		if (!abierto) seg = {}, seg.anillo = m.control == 4 ? 0 : yo, seg.off = off, seg.len = 0, abierto = true, ++nseg;
		seg.draws.push_back(it.id);
		if (off != seg.off + seg.len && seg.len != 0) { // (no contiguo: otro hilo T reservo en medio)
			++m.anillo_pisado;
			seg.off = off, seg.len = 0;
		}
		seg.len = off + 4 - seg.off;
		seg.suma = Suma(&a.mem[seg.off], seg.len);
		f.grabada = true, f.seg = nseg;
		return false;
	}
};

// ------------------------------------------------------------------------------------------------ serie
struct Serie {
	Mundo&   m;
	uint32_t k = 0;
	uint32_t tramo_act = Reparto::Ninguno, seg_act = 0;
	bool     tomado = false;
	void Empieza() { k = 0, tramo_act = Reparto::Ninguno, seg_act = 0, tomado = false, m.cola.EmpiezaSerie(); }
	void Ejecuta(const Segmento& s) {
		const Anillo& a = m.anillos[s.anillo];
		if (s.off + s.len > a.mem.size() || Suma(&a.mem[s.off], s.len) != s.suma) ++m.anillo_pisado;
		for (uint32_t id: s.draws) m.salida.push_back(id);
		m.draws_t += s.draws.size();
	}
	bool Paso(bool con_fotos) { // true: acabo la DCB
		if (k == m.dcb.size()) return true;
		const Item& it = m.dcb[k];
		if (!it.draw) { ++k; return false; }
		bool marcada = false;
		if (con_fotos && k < m.publicadas.load(std::memory_order_acquire)) { // sin esperar nunca
			const Foto& f = m.fotos[k];
			if (f.tramo != Reparto::Ninguno) {
				bool nuevo = false;
				const bool ok = m.cola.Reclama(f.tramo, m.cola[f.tramo].primera == k, &nuevo, m.control == 1);
				if (nuevo) {
					tramo_act = f.tramo, seg_act = 0, tomado = ok;
					(ok ? m.a_tiempo : m.tarde)++;
				}
				if (ok && f.tramo == tramo_act && f.grabada) {
					marcada = true;
					if (f.seg != seg_act) { // primera draw de un segmento: se ejecuta entero aqui
						seg_act = f.seg;
						const auto& ss = m.segs_tramo[f.tramo];
						if (f.seg - 1 < ss.size()) Ejecuta(ss[f.seg - 1]);
						else ++m.fallos;
					}
				}
			}
		}
		if (!marcada) m.salida.push_back(it.id), ++m.draws_serie, Gira(g_ns_serie);
		++k;
		return false;
	}
};

void NuevaDcb(Mundo& m, std::mt19937_64& r, uint32_t n) {
	m.dcb.resize(n);
	m.orig.resize(2 * n);
	const bool con_ib = (r() % 100) < 3; // (no copiable: esa DCB espera a la pasada al acabar, como antes)
	static uint32_t sig = 0;
	const double pd = std::uniform_real_distribution<double>(0.0, 0.08)(r);
	for (uint32_t i = 0; i < n; ++i) {
		auto& it = m.dcb[i];
		it.draw = (r() % 1000) >= pd * 1000, it.pasada_t = (r() % 100) >= 5, it.t_falla = (r() % 100) < 3, it.id = ++sig;
		m.orig[2 * i]     = 0xc0002a00u; // (PM4 tipo 3, 2 palabras)
		m.orig[2 * i + 1] = it.id * 2654435761u;
		if (con_ib && i == n / 2) m.orig[2 * i] = 0xc0003f00u;
	}
	m.fotos.assign(n, Foto {});
	m.publicadas.store(0);
	for (auto& a: m.anillos) a.off = 0;
}

bool Comprueba(Mundo& m) {
	std::vector<uint32_t> esperada;
	for (const auto& it: m.dcb)
		if (it.draw) esperada.push_back(it.id);
	const bool bien = m.salida == esperada;
	if (!bien) ++m.fallos;
	m.salida.clear();
	return bien;
}

// Paso a paso: velocidades al azar por DCB (la serie a veces mucho mas rapida que T: tramos tarde).
int PasoAPaso(uint64_t total, uint64_t semilla, int control, uint32_t W) {
	std::mt19937_64 r(semilla);
	Mundo           m;
	m.control = control, m.W = W, m.anillos.resize(W);
	Pasada            pa {m};
	std::vector<HiloT> ts;
	for (uint32_t i = 0; i < W; ++i) ts.push_back(HiloT {m, i});
	Serie se {m};
	uint64_t hechas = 0, dcbs = 0, espera_serie = 0;
	while (hechas < total) {
		const uint32_t n = 1 + static_cast<uint32_t>(r() % 3000);
		NuevaDcb(m, r, n);
		pa.Empieza();
		for (auto& t: ts) t.Empieza();
		se.Empieza();
		m.abortar.store(false);
		// pesos: pasada, cada T, serie
		std::vector<uint32_t> peso(W + 2);
		for (auto& p: peso) p = 1 + static_cast<uint32_t>(r() % 10);
		bool serie_ok = false;
		uint32_t sum = 0;
		for (auto p: peso) sum += p;
		while (!serie_ok) {
			uint32_t x = static_cast<uint32_t>(r() % sum), a = 0;
			for (; a < peso.size() && x >= peso[a]; ++a) x -= peso[a];
			if (a == 0) (void)pa.Paso();
			else if (a <= W) (void)ts[a - 1].Paso();
			else serie_ok = se.Paso(true);
		}
		// fin de la DCB en la serie (EOP): no espera a la pasada si la DCB se copio; si no, como antes (FotoMtTermina)
		if (!m.copia.ok && control != 2) {
			++espera_serie;
			for (bool todo = false; !todo;) {
				todo = pa.Paso();
				for (auto& t: ts) todo = t.Paso() && todo;
			}
		}
		m.abortar.store(true);
		m.epoca_orig.fetch_add(1);
		for (auto& w: m.orig) w ^= 0x5a5a5a5au;
		// lo que queda de la pasada y de los T corre "despues" (la siguiente DCB no empieza hasta que acaben: en el emulador
		// la siguiente se hace sin fotos si siguen ocupados)
		for (bool todo = false; !todo;) {
			todo = pa.Paso();
			for (auto& t: ts) todo = t.Paso() && todo;
		}
		m.cola.EsperaHilos();
		Comprueba(m);
		hechas += n, ++dcbs;
	}
	std::printf("paso a paso: draws %llu dcbs %llu W %u control %d | fallos %llu, lee reescrita %llu, anillo pisado %llu | tramos a tiempo %llu tarde %llu | draws por T %llu (%.1f %%) serie %llu | espera serie %llu\n",
	            (unsigned long long)hechas, (unsigned long long)dcbs, W, control, (unsigned long long)m.fallos, (unsigned long long)m.lee_reescrita,
	            (unsigned long long)m.anillo_pisado, (unsigned long long)m.a_tiempo, (unsigned long long)m.tarde, (unsigned long long)m.draws_t,
	            100.0 * (double)m.draws_t / (double)(m.draws_t + m.draws_serie + 1), (unsigned long long)m.draws_serie, (unsigned long long)espera_serie);
	return (m.fallos != 0 || m.lee_reescrita != 0 || m.anillo_pisado != 0) ? 1 : 0;
}

// Hilos de verdad (TSan): pasada, W hilos T y la serie, cada uno con su bucle; mismas comprobaciones.
int Hilos(uint64_t total, uint64_t semilla, int control, uint32_t W) {
	std::mt19937_64 r(semilla);
	Mundo           m;
	m.control = control, m.W = W, m.anillos.resize(W);
	std::atomic<bool> parar {false};
	std::atomic<uint64_t> pedido {0}, hecho_pasada {0};
	Pasada pa {m};
	pa.hilos_de_verdad = true;
	std::thread tp([&] {
		uint64_t visto = 0;
		for (;;) {
			pedido.wait(visto);
			visto = pedido.load();
			if (parar.load()) break;
			while (!pa.Paso()) {}
			m.cola.EsperaHilos();
			hecho_pasada.store(visto, std::memory_order_release);
			hecho_pasada.notify_all();
		}
	});
	std::vector<std::thread> tt;
	for (uint32_t i = 0; i < W; ++i)
		tt.emplace_back([&, i] {
			HiloT    h {m, i};
			uint64_t visto = 0;
			for (;;) {
				visto = m.cola.EsperaDcb(visto, parar);
				if (visto == 0) break;
				h.Empieza();
				while (!h.Paso()) {}
			}
		});
	Serie    se {m};
	uint64_t hechas = 0, dcb = 0;
	while (hechas < total) {
		const uint32_t n = 1 + static_cast<uint32_t>(r() % 2000);
		NuevaDcb(m, r, n);
		se.Empieza();
		m.abortar.store(false);
		m.copia.ok = false;
		if (control != 2) (void)m.copia.Toma(m.orig.data(), m.orig.size()); // (render, antes de `pedido`)
		pa.Empieza(); // (en el hilo de render, antes de `pedido`: como FotoMtEmpieza; la pasada anterior acabo)
		pedido.fetch_add(1, std::memory_order_release), pedido.notify_one(), ++dcb;
		while (!se.Paso(true)) {}
		if (!m.copia.ok && control != 2) // (no copiable: como antes, la serie espera a la pasada al acabar)
			while (hecho_pasada.load(std::memory_order_acquire) != dcb) hecho_pasada.wait(hecho_pasada.load());
		m.abortar.store(true);
		m.epoca_orig.fetch_add(1, std::memory_order_release);
		if (control == 2) {
			// (sin copia la pasada lee `orig`: reescribirla de verdad seria una carrera; la epoca basta para detectarlo)
		} else if (m.copia.ok) {
			for (auto& w: m.orig) w ^= 0x5a5a5a5au; // la pasada solo lee su copia: sin carrera
		}
		while (hecho_pasada.load(std::memory_order_acquire) != dcb) hecho_pasada.wait(hecho_pasada.load());
		Comprueba(m);
		hechas += n;
	}
	parar.store(true);
	pedido.fetch_add(1), pedido.notify_one();
	m.cola.Despierta();
	tp.join();
	for (auto& t: tt) t.join();
	std::printf("hilos: draws %llu W %u control %d | fallos %llu, lee reescrita %llu, anillo pisado %llu | tramos a tiempo %llu tarde %llu | draws por T %llu (%.1f %%)\n",
	            (unsigned long long)hechas, W, control, (unsigned long long)m.fallos, (unsigned long long)m.lee_reescrita,
	            (unsigned long long)m.anillo_pisado, (unsigned long long)m.a_tiempo, (unsigned long long)m.tarde, (unsigned long long)m.draws_t,
	            100.0 * (double)m.draws_t / (double)(m.draws_t + m.draws_serie + 1));
	return (m.fallos != 0 || m.lee_reescrita != 0 || m.anillo_pisado != 0) ? 1 : 0;
}

} // namespace

int main(int argc, char** argv) {
	const uint64_t total   = argc > 1 ? std::strtoull(argv[1], nullptr, 10) : 1000000;
	const uint64_t semilla = argc > 2 ? std::strtoull(argv[2], nullptr, 10) : 1;
	const int      control = argc > 3 ? std::atoi(argv[3]) : 0;
	const uint32_t W       = argc > 4 ? static_cast<uint32_t>(std::atoi(argv[4])) : 2;
	const bool     hilos   = argc > 5 && argv[5][0] == 'h';
	if (hilos && argc > 6) g_ns_serie = 1200, g_ns_pasada = 400, g_ns_t = 1300; // ('t': con tiempos del juego)
	const int      e       = hilos ? Hilos(total, semilla, control, W) : PasoAPaso(total, semilla, control, W);
	std::printf("%s\n", e == 0 ? "OK" : "FALLO (detectado)");
	return e;
}
