// (int-weave2-b2, docs §44) Simulacion con hilos reales de la parte B2: mt/weaveWorker.h (lector -> Reparto -> W workers
// -> render en orden), el puente mt/tablaParcela.h (PublicaDraw con Weave::Constructor: Lee/Escribe/Hecho) y trad1 como
// efecto diferido (mt/trad1Diferido.h: el worker anota con la prueba que vio; la serie valida y aplica en orden).
// Draws "reales": V# de tabla de solo lectura (Resuelve<Politica::Worker> de mt/tablaPolitica.h, anillo de parcelas del
// worker) y escritos (la entrada trad1 de la serie; sin entrada = hueco Obtener).
// Oraculo: la MISMA secuencia hecha solo por la serie (W = 0). Comprobacion: la salida de cada draw (tipo, device, bytes
// leidos del anillo, marca) identica, y el estado final de la serie (renotas, buferes) identico.
// Los eventos del juego (CPU escribe constantes, buferes recreados, perdidas de cobertura) los aplica la serie al empezar
// cada envio (D draws): los workers pueden ir por delante con el estado viejo -> la validacion en orden debe cazarlo.
// Control 1 (determinista): el worker reutiliza a proposito la prueba del envio anterior (device de su cache) y anota la
//   entrada actual -> la validacion la acepta y la salida difiere: la prueba DEBE fallar.
// Control 2: la serie aplica las notas sin validarlas.
// uso: WeaveWorkerSim <semilla> <draws> <workers> [control]
#include "graphics/guest_gpu/mt/tablaParcela.h"
#include "graphics/guest_gpu/mt/trad1Diferido.h"
#include "graphics/guest_gpu/mt/weaveWorker.h"

#include <cinttypes>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <memory>
#include <thread>
#include <unordered_map>
#include <vector>

using namespace Libs::Graphics::Mt;
using namespace Libs::Graphics::Mt::TablaPol;
namespace W  = Libs::Graphics::Mt::Weave;
namespace TD = Libs::Graphics::Mt::Trad1Dif;

static constexpr uint64_t Mem = 4ull << 20, Reg = 64 << 10, Pag = 4096, NReg = Mem / Reg, NPag = Mem / Pag;
static constexpr uint32_t MaxVs = 3, D = 480, BI = 64, Ranuras = 32, PorParcela = 128;
static int g_control = 0;

static uint64_t Mezcla(uint64_t x) {
	x ^= x >> 33; x *= 0xff51afd7ed558ccdull; x ^= x >> 33; x *= 0xc4ceb9fe1a85ec53ull; x ^= x >> 33;
	return x;
}
template <class T>
static T Ld(const T& x) { return std::atomic_ref<T>(const_cast<T&>(x)).load(std::memory_order_relaxed); }
template <class T>
static void St(T& x, T v) { std::atomic_ref<T>(x).store(v, std::memory_order_relaxed); }

// Una entrada trad1 de la serie (los campos de TableXpr::Trad1Range).
struct Rango {
	uint64_t    address = 0, size = 0, device = 0;
	uint64_t    owner = 0; // id del bufer
	const void* owner_buffer = nullptr;
	uint64_t    registration = 0, coverage = 0, used = 0;
};
struct IdBits {
	uint64_t operator()(const uint64_t& o) const { return Ld(o); }
};

// Lo que la serie conoce (la cache del emulador). SOLO la serie escribe; los workers leen (atomicos / atomic_ref).
struct Ent {
	std::unique_ptr<std::atomic<uint32_t>[]> w {new std::atomic<uint32_t>[Mem / 4]};
	std::unique_ptr<std::atomic<uint8_t>[]>  sucia {new std::atomic<uint8_t>[NPag]};
	std::atomic<uint64_t>                    obs {2}, ep[NReg], rg[NReg];
	std::atomic<uint32_t>                    id[NReg];
	std::atomic<uint64_t>                    cov_reg[NReg]; // reloj de la ultima perdida de cobertura por region
	uint64_t                                 cov = 1;       // GpuCoverageEpoch
	uint32_t                                 sig_id = 1;
	std::vector<Rango>                       t1 = std::vector<Rango>(8192);
	std::vector<uint8_t>                     ring = std::vector<uint8_t>(1 << 20);
	uint64_t                                 ring_off = 0, renotas = 0, obtenidos = 0;
	Ent() {
		for (uint64_t i = 0; i < Mem / 4; ++i) w[i].store(static_cast<uint32_t>(Mezcla(i)), std::memory_order_relaxed);
		for (uint64_t p = 0; p < NPag; ++p) sucia[p] = p < NPag / 2 ? 1 : 0;
		for (uint64_t r = 0; r < NReg; ++r) ep[r] = 2, rg[r] = 1, cov_reg[r] = 0, id[r] = r >= NReg / 2 ? sig_id++ : 0;
	}
	// --- Entorno de Resuelve (solo lectura para el worker) ---
	uint64_t Observacion() const { return obs.load(std::memory_order_seq_cst); }
	uint64_t TamRegion() const { return Reg; }
	uint64_t EpocaRegion(uint64_t r) const { return ep[r].load(std::memory_order_seq_cst); }
	uint64_t EpocaCpu(uint64_t d, uint64_t) const { return EpocaRegion(d / Reg); }
	uint64_t Registro(uint64_t d, uint64_t) const { return rg[d / Reg].load(std::memory_order_acquire); }
	bool     CpuSucia(uint64_t d, uint64_t t) const {
        for (uint64_t p = d / Pag; p <= (d + t - 1) / Pag; ++p)
            if (sucia[p].load(std::memory_order_acquire)) return true;
        return false;
	}
	bool GpuEscrita(uint64_t, uint64_t) const { return false; }
	bool BuscaBufer(uint64_t d, uint64_t, uint64_t& dev) const {
		const uint32_t i = id[d / Reg].load(std::memory_order_acquire);
		if (i == 0) return false;
		dev = (uint64_t {i} << 24) + d % Reg;
		return true;
	}
	void Lee(uint64_t d, uint8_t* m, uint64_t t) const {
		for (uint64_t i = 0; i < t / 4; ++i) {
			const uint32_t x = w[d / 4 + i].load(std::memory_order_relaxed);
			std::memcpy(m + 4 * i, &x, 4);
		}
	}
	const Held* LeeHeld(uint64_t) const { return nullptr; }
	void        NotaRota(bool) {}
	void        MarcaGpu(uint64_t, uint64_t) {}
	void        GuardaHeld(const Vs&, uint64_t) {}
	uint64_t    Obtiene(uint64_t d, uint64_t t) {
        const uint64_t r = d / Reg;
        if (id[r].load(std::memory_order_relaxed) == 0) {
            id[r].store(sig_id++, std::memory_order_release);
            rg[r].fetch_add(1, std::memory_order_acq_rel);
        }
        for (uint64_t p = d / Pag; p <= (d + t - 1) / Pag; ++p) sucia[p].store(0, std::memory_order_release);
        uint64_t dev = 0;
        (void)BuscaBufer(d, t, dev);
        return dev;
	}
	uint8_t* MapSerie(uint64_t t) {
		if (ring_off + t > ring.size()) ring_off = 0;
		uint8_t* m = ring.data() + ring_off;
		ring_off += (t + 15) & ~uint64_t {15};
		return m;
	}
	uint64_t DeviceSerie(const uint8_t* p) const { return 0x6000'0000'0000ull + static_cast<uint64_t>(p - ring.data()); }
	// --- trad1 ---
	Rango&       Find(uint64_t a, uint64_t s) { return t1[Mezcla(a ^ s * 31) & (t1.size() - 1)]; }
	const Rango* Peek(uint64_t a, uint64_t s) const { return &t1[Mezcla(a ^ s * 31) & (t1.size() - 1)]; }
	bool         CovMovida(uint64_t a, uint64_t s, uint64_t c) const {
        for (uint64_t r = a / Reg; r <= (a + s - 1) / Reg; ++r)
            if (cov_reg[r].load(std::memory_order_relaxed) > c) return true;
        return false;
	}
	const void* Vivo(uint64_t owner, uint64_t a) const {
		return id[a / Reg].load(std::memory_order_relaxed) == owner ? reinterpret_cast<const void*>(owner * 64) : nullptr;
	}
	// Serie: el camino trad1 de TableBlocks (renota si la entrada vale; si no, obtiene y la rehace).
	uint64_t Escrito(uint64_t a, uint64_t s) {
		Rango& r = Find(a, s);
		if (r.address == a && r.size == s && r.registration == rg[a / Reg].load() && Vivo(r.owner, a) == r.owner_buffer &&
		    !CovMovida(a, s, r.coverage)) {
			++renotas;
			St(r.used, r.used + 1);
			return r.device;
		}
		++obtenidos;
		const uint64_t dev = Obtiene(a, s);
		const uint64_t o   = id[a / Reg].load();
		St(r.address, uint64_t {0}); // (escritura entera: el worker puede verla rota; la validacion la rechaza)
		St(r.size, s), St(r.device, dev), St(r.owner, o), St(r.owner_buffer, Vivo(o, a));
		St(r.registration, rg[a / Reg].load()), St(r.coverage, cov), St(r.address, a);
		return dev;
	}
	// Serie, en orden: la nota del worker (WeaveAplicaTrad1).
	bool NotaVale(const TD::Nota& n) {
		Rango& r = Find(n.address, n.size);
		return g_control == 2 ||
		       !(r.address != n.address || r.size != n.size || r.device != n.device || r.owner != n.owner ||
		     r.owner_buffer != n.owner_buffer || r.registration != n.registration || r.coverage != n.coverage ||
		     r.registration != rg[n.address / Reg].load() || Vivo(r.owner, n.address) != r.owner_buffer ||
		     CovMovida(n.address, n.size, r.coverage));
	}
	bool AplicaNota(const TD::Nota& n) {
		if (!NotaVale(n)) return false;
		Rango& r = Find(n.address, n.size);
		++renotas;
		St(r.used, r.used + 1);
		return true;
	}
	// Eventos del juego antes del envio e (los aplica la serie).
	void Eventos(uint64_t sem, uint64_t e) {
		obs.fetch_add(1);
		for (int k = 0; k < 12; ++k) {
			const uint64_t x = Mezcla(sem ^ (e * 64 + k) * 0x9e3779b97f4a7c15ull);
			const uint64_t r = x % NReg;
			switch ((x >> 20) % 8) {
				case 0: // CPU escribe constantes
					if (r < NReg / 2) {
						ep[r].fetch_add(2);
						const uint64_t a = r * Reg + ((x >> 32) % (Reg / 4)) * 4;
						w[a / 4].store(static_cast<uint32_t>(x));
						sucia[a / Pag].store(1);
					}
					break;
				case 1: // bufer recreado (registro)
					if (r >= NReg / 2) id[r].store(sig_id++), rg[r].fetch_add(1);
					break;
				case 2: // perdida de cobertura
					++cov, cov_reg[r].store(cov);
					break;
				default: break;
			}
		}
	}
};

// Una draw: V#s (los de solo lectura en la mitad baja o alta; los escritos en la alta).
struct Draw {
	Vs       v[MaxVs];
	uint32_t n = 0;
};
static std::vector<Draw> Flujo(uint64_t sem, uint32_t n) {
	std::vector<Draw> f(n);
	for (uint32_t i = 0; i < n; ++i) {
		const uint64_t x = Mezcla(sem * 7 + i);
		f[i].n           = 1 + x % MaxVs;
		for (uint32_t j = 0; j < f[i].n; ++j) {
			const uint64_t y = Mezcla(x + j);
			Vs&            v = f[i].v[j];
			v.escrito        = (y & 3) == 0;
			const uint64_t r = v.escrito ? NReg / 2 + (y >> 8) % (NReg / 2) : (y >> 8) % NReg;
			v.dir            = r * Reg + ((y >> 20) % 16) * 1024;
			v.tam            = 256 + ((y >> 40) % 4) * 256;
			v.clave          = Mezcla(v.dir ^ v.tam);
		}
	}
	return f;
}

struct SalidaDraw {
	Slot     s[MaxVs];
	uint8_t  bytes[MaxVs][1024];
	uint32_t n = 0;
	uint64_t Hash() const {
		uint64_t h = n;
		for (uint32_t j = 0; j < n; ++j) {
			h = Mezcla(h ^ uint64_t(s[j].tipo) ^ (s[j].tipo == Tipo::Anillo ? 0 : s[j].device << 3) ^ s[j].marca); // (anillo: los bytes)
			if (s[j].tipo == Tipo::Anillo)
				for (uint64_t k = 0; k < s[j].tam; k += 8) {
					uint64_t q;
					std::memcpy(&q, bytes[j] + k, 8);
					h = Mezcla(h ^ q);
				}
		}
		return h;
	}
};

// Lo que el worker deja por draw (al lado de la parcela: lo lee el render tras `listos`).
struct PorDraw {
	SalidaDraw o;
	Vs         v[MaxVs];
	Prueba     p[MaxVs];
	uint32_t   nota_ini = 0, nota_fin = 0;
};
struct Lado {
	PorDraw    d[PorParcela];
	TD::Notas  notas;
};

struct Sim {
	uint64_t                         sem;
	const std::vector<Draw>&         f;
	Ent                              ent;
	W::Reparto<BI, Ranuras>          rep;
	std::unique_ptr<Lado[]>          lado {new Lado[Ranuras]};
	W::Anillo                        anillo_gpu;
	W::Liberados                     lib;
	W::Medidas                       med;
	std::vector<uint64_t>            salida;
	uint64_t                         validadas = 0, rehechas = 0, notas_ok = 0, notas_no = 0;
	Sim(uint64_t s, const std::vector<Draw>& fl): sem(s), f(fl) {}

	// ---- worker ----
	struct Ej {
		Sim*                                       s;
		AnilloParcelas                             anillo {16, SlabBytes};
		std::atomic<uint64_t>                      gpu_hecho {UINT64_MAX};
		std::unordered_map<uint64_t, TD::Nota>     cache; // control 1: la prueba del envio anterior
		void Hace(W::Parcela<BI>& p, W::Constructor<BI>& c, W::MideWorker& m) {
			Lado& l = s->lado[p.serie % Ranuras];
			l.notas.Limpia();
			p.r.Empieza(s->anillo_gpu, s->lib);
			c.Abre(p.inicio);
			if (!anillo.Toma(p.fin, gpu_hecho)) return (void)Nota(AnilloLleno);
			for (uint32_t i = p.ini; i < p.fin; ++i) {
				if (p.pasada.load(std::memory_order_relaxed)) break;
				const uint64_t t0 = W::AhoraNs();
				PorDraw&       d  = l.d[i - p.ini];
				const Draw&    dr = s->f[i];
				d.o.n = dr.n, d.nota_ini = static_cast<uint32_t>(l.notas.v.size());
				bool ok = true;
				for (uint32_t j = 0; j < dr.n && ok; ++j) {
					d.v[j] = dr.v[j];
					Slot& sl = d.o.s[j];
					if (dr.v[j].escrito) {
						sl = {};
						sl.dir = dr.v[j].dir, sl.tam = dr.v[j].tam, sl.tipo = Tipo::Bufer, sl.marca = true;
						TD::Nota n;
						if (!TD::LeeEntrada(*s->ent.Peek(sl.dir, sl.tam), sl.dir, sl.tam, n, IdBits {})) {
							TD::g_sin_prueba.fetch_add(1, std::memory_order_relaxed);
							Nota(Obtener), ok = false;
							break;
						}
						const uint64_t envio = i / D;
						if (g_control == 1) { // la prueba del envio anterior (reutilizada a proposito)
							auto it = cache.find(dr.v[j].clave);
							if (it != cache.end() && it->second.llamada / D < envio && it->second.device != n.device) {
								sl.device = it->second.device;
							} else
								sl.device = n.device;
							TD::Nota guarda = n;
							guarda.llamada  = i;
							if (it == cache.end() || it->second.llamada / D < envio) cache[dr.v[j].clave] = guarda;
						} else
							sl.device = n.device;
						n.llamada = i;
						l.notas.v.push_back(n);
						TD::g_anotadas.fetch_add(1, std::memory_order_relaxed);
					} else {
						const Motivo mo = Resuelve<Politica::Worker>(s->ent, anillo, dr.v[j], sl, d.p[j]);
						if (mo != Ninguno) Nota(mo), ok = false;
						else if (sl.tipo == Tipo::Anillo) std::memcpy(d.o.bytes[j], sl.host, sl.tam);
					}
				}
				d.nota_fin = static_cast<uint32_t>(l.notas.v.size());
				m.llamadas.fetch_add(1, std::memory_order_relaxed);
				m.draws.fetch_add(1, std::memory_order_relaxed);
				if (!ok) {
					l.notas.v.resize(d.nota_ini);
					d.nota_fin = d.nota_ini;
					c.Descarta();
					(void)c.CierraTramo(W::Motivo::Otro);
				} else {
					if (!c.Abierto()) c.Abre(p.inicio);
					if (!PublicaDraw(c, d.o.s, d.o.n, i, i + 1, d.o.Hash())) break;
					m.draws_resueltas.fetch_add(1, std::memory_order_relaxed);
					if (c.DrawsTramo() >= W::TramoDraws) (void)c.CierraTramo(W::Motivo::Tope);
				}
				m.ns_llamada.fetch_add(W::AhoraNs() - t0, std::memory_order_relaxed);
			}
		}
	};

	// ---- lector (A) ----
	std::atomic<uint32_t> serie_hasta {0}; // draws que la serie ya hizo (release)
	void Lector() {
		uint64_t k = 0;
		for (uint32_t i = 0; i < f.size(); ++k) {
			if (i % D == 0) { // el juego escribe y envia el envio i/D (antes de que A lo lea); la serie acabo el anterior
				while (serie_hasta.load(std::memory_order_acquire) < i) std::this_thread::yield();
				ent.Eventos(sem, i / D);
			}
			while (!rep.Libre(k)) std::this_thread::yield();
			auto& p = rep.Ranura(k);
			p.estado.store(W::Parcela<BI>::Llenando, std::memory_order_relaxed);
			p.pasada.store(false, std::memory_order_relaxed);
			const uint32_t fin = std::min<uint32_t>({i + PorParcela, uint32_t(f.size()), (i / D + 1) * D});
			p.serie = k, p.ini = i, p.fin = fin, p.llamadas = fin - i, p.draws = fin - i;
			p.r.listos.store(0, std::memory_order_relaxed);
			p.r.acabado.store(false, std::memory_order_relaxed);
			p.refs.store(2, std::memory_order_relaxed);
			rep.Publica(k);
			i = fin;
		}
	}

	// ---- serie (render) ----
	SalidaDraw HazSerie(uint32_t i) {
		SalidaDraw          o;
		AnilloSerie<Ent>    an {ent};
		const Draw&         dr = f[i];
		o.n                    = dr.n;
		for (uint32_t j = 0; j < dr.n; ++j) {
			Slot& sl = o.s[j];
			if (dr.v[j].escrito) {
				sl = {};
				sl.dir = dr.v[j].dir, sl.tam = dr.v[j].tam, sl.tipo = Tipo::Bufer, sl.marca = true;
				sl.device = ent.Escrito(sl.dir, sl.tam);
			} else {
				Prueba pr;
				(void)Resuelve<Politica::Serie>(ent, an, dr.v[j], sl, pr);
				if (sl.tipo == Tipo::Anillo) std::memcpy(o.bytes[j], sl.host, sl.tam);
			}
		}
		return o;
	}
	void Render(bool con_workers, std::vector<Ej>* ejs) {
		uint64_t k = 0;
		for (uint32_t i = 0; i < f.size(); ++k) {
			if (!con_workers) {
				if (i % D == 0) ent.Eventos(sem, i / D);
				const uint32_t fin = std::min<uint32_t>({i + PorParcela, uint32_t(f.size()), (i / D + 1) * D});
				for (; i < fin; ++i) salida.push_back(HazSerie(i).Hash());
				continue;
			}
			while (rep.Publicadas() <= k) std::this_thread::yield();
			auto& p = rep.Ranura(k);
			// Espera corta a que el worker acabe (como el render: un tope; luego la hace ella).
			const uint64_t t0 = W::AhoraNs();
			while (!p.r.acabado.load(std::memory_order_acquire) && W::AhoraNs() - t0 < 200000) std::this_thread::yield();
			p.pasada.store(true, std::memory_order_relaxed);
			const bool  acabado = p.r.acabado.load(std::memory_order_acquire);
			Lado&       l       = lado[k % Ranuras];
			std::vector<uint8_t> hecha(p.fin - p.ini, 0);
			if (acabado) {
				const uint32_t nt = p.r.listos.load(std::memory_order_acquire);
				for (uint32_t t = 0; t < nt; ++t) {
					const auto& tr = p.r.tramos[t];
					for (uint32_t h = tr.hecho_ini; h < tr.hecho_fin; ++h) hecha[p.r.hechos[h].seg - p.ini] = 1;
				}
			}
			for (; i < p.fin; ++i) {
				bool usa = false;
				if (hecha[i - p.ini]) {
					PorDraw& d  = l.d[i - p.ini];
					bool     ok = true;
					for (uint32_t j = 0; j < d.o.n && ok; ++j)
						if (!d.v[j].escrito) ok = Valida(ent, d.v[j], d.o.s[j], d.p[j]);
					for (uint32_t q = d.nota_ini; q < d.nota_fin && ok; ++q) ok = ent.NotaVale(l.notas.v[q]);
					if (ok) {
						for (uint32_t q = d.nota_ini; q < d.nota_fin; ++q) {
							const bool a = TD::Aplica(ent, l.notas.v[q]);
							a ? ++notas_ok : ++notas_no;
						}
						salida.push_back(d.o.Hash());
						++validadas;
						usa = true;
					} else
						Nota(Invalida);
				}
				if (!usa) {
					salida.push_back(HazSerie(i).Hash());
					++rehechas;
				}
			}
			serie_hasta.store(i, std::memory_order_release);
			// La GPU consumio hasta aqui: los anillos de los workers pueden reutilizar sus parcelas.
			for (auto& e: *ejs) e.gpu_hecho.store(i, std::memory_order_release);
			while (!acabado && p.estado.load(std::memory_order_acquire) == W::Parcela<BI>::Tomada) std::this_thread::yield();
			p.refs.fetch_sub(1, std::memory_order_acq_rel);
			// (Sin worker: la ranura la suelta la serie por los dos.)
			uint32_t e = W::Parcela<BI>::Cortada;
			if (p.estado.compare_exchange_strong(e, W::Parcela<BI>::Hecha)) p.refs.fetch_sub(1, std::memory_order_acq_rel);
		}
	}
};

int main(int argc, char** argv) {
	if (argc < 4) return std::printf("uso: WeaveWorkerSim <semilla> <draws> <workers> [control]\n"), 2;
	const uint64_t sem = std::strtoull(argv[1], nullptr, 0);
	const uint32_t n = std::strtoul(argv[2], nullptr, 0), nw = std::strtoul(argv[3], nullptr, 0);
	g_control = argc > 4 ? std::atoi(argv[4]) : 0;
	const auto f = Flujo(sem, n);
	// Oraculo: solo la serie.
	Sim o(sem, f);
	std::vector<Sim::Ej> nada;
	o.Render(false, &nada);
	// Con workers.
	Sim s(sem, f);
	std::vector<Sim::Ej> ejs(nw);
	std::vector<Sim::Ej*> ptr;
	for (auto& e: ejs) e.s = &s, e.gpu_hecho.store(0), ptr.push_back(&e);
	W::Workers<Sim::Ej, BI, Ranuras> ws(s.rep, ptr, s.med);
	ws.Arranca();
	std::thread lector([&] { s.Lector(); });
	s.Render(true, &ejs);
	lector.join();
	ws.Para();
	uint64_t dif = 0, primera = UINT64_MAX;
	for (size_t i = 0; i < f.size(); ++i)
		if (o.salida[i] != s.salida[i]) {
			++dif;
			if (primera == UINT64_MAX) primera = i;
		}
	if (o.ent.renotas + o.ent.obtenidos != s.ent.renotas + s.ent.obtenidos || o.ent.sig_id != s.ent.sig_id) ++dif;
	char linea[1024];
	s.med.Linea(linea, sizeof linea);
	std::printf("%s\n", linea);
	std::printf("[mt-weave] trad1 diferido: anotadas %llu, aplicadas %llu, rechazadas %llu, sin prueba %llu\n",
	            (unsigned long long)TD::g_anotadas.load(), (unsigned long long)TD::g_aplicadas.load(),
	            (unsigned long long)TD::g_rechazadas.load(), (unsigned long long)TD::g_sin_prueba.load());
	std::printf("semilla %llu draws %u W %u control %d: validadas %llu (%.1f %%), rehechas %llu, renotas serie %llu/%llu, "
	            "diferencias %llu (primera %lld)\n",
	            (unsigned long long)sem, n, nw, g_control, (unsigned long long)s.validadas,
	            100.0 * double(s.validadas) / double(n), (unsigned long long)s.rehechas, (unsigned long long)s.ent.renotas,
	            (unsigned long long)o.ent.renotas, (unsigned long long)dif, (long long)(primera == UINT64_MAX ? -1 : primera));
	std::printf(dif == 0 ? "OK\n" : "FALLO\n");
	return dif == 0 ? 0 : 1;
}
