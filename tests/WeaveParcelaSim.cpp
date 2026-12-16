// (int-weave2-c, docs §43) Simulacion de mt/weaveParcela.h (tal cual) con hilos reales: lector (A), W workers (B) y el
// hilo de render (C) que empalma por prefijo, con espera <= 20 us y empalme tardio. Adaptado de DevList1454/KytyPS5
// (weave-base, GPL-2): mismo esquema que su weave (parcel/strand/prefix_end/late/free log/write clock).
// El flujo sale de las frecuencias de los logs 20261216-071328-674 y 080339-390 (por draw: ~1 tabla indirecta
// 0x63/0x64/0x9f, 0,09 dispatch, 0x46 0,035, 0x3c 0,021, gancho de copia 0,055, flips 2/fot, 10 900 draws/fot).
// Comprobacion: salida de cada llamada, memoria, objetos y registros finales == ejecucion en serie. 0 fallos.
// Controles: 1 prefijo que incluye el draw fallido, 2 empalme tardio sin volver a probar, 3 sin registro de liberados,
//            4 sin comparar registros.
// g++ -std=c++20 -O2 -pthread -I src tests/WeaveParcelaSim.cpp -o /tmp/wps
// /tmp/wps [fotogramas] [semilla] [control] [W] [modelo: 0 tiempo real, 1 sin limite de espera] [gancho: 0 hueco, 1 accion]
//          [sin_mem: 1 = sin lecturas de memoria que escribe la GPU] [coste ns por llamada (render propio y worker)]
#include "graphics/guest_gpu/mt/weaveParcela.h"

#include <cstdio>
#include <cstdlib>
#include <random>
#include <thread>
#include <vector>

using namespace Libs::Graphics::Mt;
using Weave::Clase;

namespace {
uint64_t g_coste_ns = 0; // coste simulado de una llamada (render propio y worker): 0 = sin coste
void Gasta() {
	if (g_coste_ns == 0) return;
	const uint64_t t = Weave::AhoraNs();
	while (Weave::AhoraNs() - t < g_coste_ns) {}
}
constexpr uint32_t BI = 1024, NREG = BI / 4, NPAG = 4096, NOBJ = 2048, SLOTS = 64;
using Imagen = Weave::Resultado<BI>::Imagen;
enum Tipo : uint8_t { TEstado, TTabla, TLlamada, TAccion, THueco, TSolo, TEspera };
struct Paq {
	Tipo     t    = TEstado;
	bool     draw = false;
	uint16_t w = 0;
	uint32_t v = 0, pag = 0, obj = Weave::Ninguno, wpag = Weave::Ninguno, libera = Weave::Ninguno;
	bool     falla_worker = false;
};
[[nodiscard]] Clase ClaseDe(const Paq& p) {
	switch (p.t) {
		case TEstado:
		case TTabla: return Clase::Estado;
		case TLlamada: return Clase::Llamada;
		case TAccion: return Clase::Accion;
		case THueco: return Clase::Hueco;
		case TEspera: return Clase::Espera;
		default: return Clase::SoloRender;
	}
}
inline uint64_t Mezcla(uint64_t x) {
	x ^= x >> 33, x *= 0xff51afd7ed558ccdull, x ^= x >> 33, x *= 0xc4ceb9fe1a85ec53ull, x ^= x >> 33;
	return x;
}
uint64_t HashRegs(const uint32_t* r) {
	uint64_t h = 1469598103934665603ull;
	for (uint32_t i = 0; i < NREG; i += 2) h = (h ^ (uint64_t(r[i]) | uint64_t(r[i + 1]) << 32)) * 1099511628211ull;
	return h;
}
struct Mundo {
	std::vector<std::atomic<uint64_t>> mem, gen;
	uint32_t                           regs[NREG] {};
	Mundo() : mem(NPAG), gen(NOBJ) {
		for (uint32_t i = 0; i < NPAG; ++i) mem[i].store(Mezcla(i + 7));
	}
};
// Efecto de una llamada: salida (y valor escrito si escribe). Igual en serie, worker y render.
uint64_t Salida(uint32_t idx, const uint32_t* regs, uint64_t vmem, uint64_t vobj) {
	return Mezcla(HashRegs(regs) ^ Mezcla(vmem + 0x9e37) ^ Mezcla(vobj * 31 + 5) ^ idx);
}
// El render (o la serie) ejecuta un paquete. Escrituras/liberaciones notadas (si an != nullptr).
void Ejecuta(const Paq& p, uint32_t i, Mundo& m, std::vector<uint64_t>& out, Weave::Anillo* an, Weave::Liberados* li) {
	auto escribe = [&](uint32_t pag, uint64_t v) {
		m.mem[pag].store(v, std::memory_order_relaxed);
		if (an) an->Nota(pag);
	};
	auto libera = [&](uint32_t o) {
		m.gen[o].fetch_add(1, std::memory_order_relaxed);
		if (li) li->Nota(o);
	};
	switch (p.t) {
		case TEstado: m.regs[p.w] = p.v; break;
		case TTabla: m.regs[p.w] = uint32_t(m.mem[p.pag].load(std::memory_order_relaxed)); break;
		case TSolo:
			if (p.v) m.regs[p.w] = uint32_t(m.mem[p.pag].load(std::memory_order_relaxed));
			break;
		case THueco:
			m.regs[p.w] = p.v;
			if (p.wpag != Weave::Ninguno) escribe(p.wpag, Mezcla(p.v + i));
			break;
		case TAccion: escribe(p.wpag, Mezcla(m.regs[p.w] + i)); break;
		case TEspera: out[i] = m.mem[p.pag].load(std::memory_order_relaxed); break; // lo que ve al acabar de esperar
		case TLlamada: {
			const uint64_t o = Salida(i, m.regs, m.mem[p.pag].load(std::memory_order_relaxed),
			                          p.obj == Weave::Ninguno ? 0 : m.gen[p.obj].load(std::memory_order_relaxed));
			out[i] = o;
			if (p.wpag != Weave::Ninguno) escribe(p.wpag, o);
			break;
		}
	}
	if ((p.t == THueco || p.t == TSolo) && p.libera != Weave::Ninguno) libera(p.libera);
}

// ---- Flujo con las frecuencias de los logs ----
std::vector<Paq> Genera(uint32_t fot, uint32_t semilla, bool gancho_accion, bool sin_mem) {
	const double pm = sin_mem ? 0.0 : 1.0; // sin_mem: ninguna lectura de memoria que escribe la GPU (criterio de la parte C)
	std::mt19937_64                  g(semilla);
	std::uniform_real_distribution<> u(0, 1);
	std::vector<Paq>                 f;
	uint32_t                         rt = 0; // paginas de render targets recientes
	// Paginas: [0, 64) render targets; [64, 512) buferes que escribe la GPU (acciones, ganchos de copia); [512, NPAG)
	// tablas y buferes de la CPU (estables). Una tabla de cada 400 cae en memoria que escribe la GPU (para probar).
	auto Tabla = [pm](std::mt19937_64& g, std::uniform_real_distribution<>& u) {
		return u(g) < 0.0025 * pm ? uint32_t(64 + g() % 448) : uint32_t(512 + g() % (NPAG - 512));
	};
	auto Gpu = [](std::mt19937_64& g) { return uint32_t(64 + g() % 448); };
	for (uint32_t k = 0; k < fot; ++k) {
		for (uint32_t d = 0; d < 10900; ++d) {
			const uint32_t ne = 1 + uint32_t(g() % 3);
			for (uint32_t e = 0; e < ne; ++e) f.push_back({TEstado, false, uint16_t(g() % NREG), uint32_t(g())});
			if (u(g) < 1.0) f.push_back({TTabla, false, uint16_t(g() % NREG), 0, Tabla(g, u)});
			auto accion = [&] { f.push_back({TAccion, false, uint16_t(g() % NREG), 0, 0, Weave::Ninguno, Gpu(g)}); };
			if (u(g) < 0.035 + 0.015) accion();
			if (u(g) < 0.055) {
				if (gancho_accion) accion();
				else f.push_back({THueco, false, uint16_t(g() % NREG), uint32_t(g()), 0, Weave::Ninguno, Gpu(g)});
			}
			if (u(g) < 0.021) f.push_back({TEspera, false, 0, 0, Gpu(g)}); // 0x3c
			if (u(g) < 0.003) { // dispatch fuera de tabla, borrado de imagen...; a veces libera un objeto
				Paq h {THueco, false, uint16_t(g() % NREG), uint32_t(g())};
				if (u(g) < 0.15) h.libera = uint32_t(g() % NOBJ); // ~5 liberados por fotograma (sets/estados/pipelines)
				f.push_back(h);
			}
			Paq c {TLlamada, true};
			// lecturas: casi siempre buferes/tablas estables; a veces un render target reciente (escrito por la GPU)
			c.pag = u(g) < 0.08 * pm ? uint32_t(rt % 64) : u(g) < 0.03 * pm ? Gpu(g) : uint32_t(512 + g() % (NPAG - 512));
			c.obj = uint32_t(g() % NOBJ);
			if (u(g) < 0.03) c.wpag = uint32_t(++rt % 64);
			c.falla_worker = u(g) < 0.002;
			f.push_back(c);
			if (u(g) < 0.09) { // dispatch de tabla: llamada que no es draw
				Paq ds {TLlamada, false};
				ds.pag = u(g) < 0.03 * pm ? Gpu(g) : uint32_t(512 + g() % (NPAG - 512)), ds.obj = uint32_t(g() % NOBJ);
				f.push_back(ds);
			}
			if (d == 5000 || d == 10899) { // flips / marcas: solo el render
				Paq s {TSolo, false, uint16_t(g() % NREG), 0, uint32_t(g() % 64)};
				s.v = u(g) < 0.1 ? 1u : 0u; // 1 de cada 10: fija un registro que el lector no puede saber
				s.libera = uint32_t(g() % NOBJ);
				f.push_back(s);
			}
		}
	}
	return f;
}

struct Sim {
	const std::vector<Paq>&        f;
	int                            control = 0, W = 2;
	bool                           modelo  = false;
	Mundo                          m;
	Weave::Anillo                  anillo;
	Weave::Liberados               lib, lib_vacio;
	std::vector<uint64_t>          out;
	Weave::Parcela<BI>             slot[SLOTS];
	std::atomic<uint64_t>          publicadas {0}, siguiente {0};
	std::atomic<bool>              lector_fin {false}, fin {false};
	std::atomic<uint32_t>          pos_render {0};
	Weave::Contadores              c;
	std::atomic<uint64_t>          ns_lector {0}, ns_worker {0}, cortas {0};
	explicit Sim(const std::vector<Paq>& fl) : f(fl), out(fl.size(), 0) {}

	// ---- A: lector ----
	void Lector() {
		uint32_t regs[NREG] {};
		uint64_t k = 0;
		size_t   i = 0;
		while (i < f.size()) {
			const uint64_t t0 = Weave::AhoraNs();
			// abre en i: avanza hasta 128 llamadas o un SoloRender
			const size_t ini = i;
			uint32_t     llam = 0, draws = 0;
			uint32_t     inicio[NREG];
			std::memcpy(inicio, regs, sizeof regs);
			while (i < f.size()) {
				const Paq& p = f[i];
				if (Weave::CortaParcela(ClaseDe(p))) break;
				if (p.t == TLlamada && llam == Weave::LlamadasMax) break;
				if (p.t == TEstado || p.t == THueco) regs[p.w] = p.v;
				else if (p.t == TTabla) regs[p.w] = uint32_t(m.mem[p.pag].load(std::memory_order_relaxed)); // puede ser vieja
				if (p.t == TLlamada) ++llam, draws += p.draw;
				++i;
			}
			const size_t fin_p = i;
			if (i < f.size() && f[i].t == TSolo) {
				if (f[i].v) regs[f[i].w] = uint32_t(m.mem[f[i].pag].load(std::memory_order_relaxed)); // adivina: el render lo sabra
				++i;
			}
			if (llam < Weave::LlamadasMin) {
				cortas.fetch_add(1, std::memory_order_relaxed);
				continue;
			}
			auto& s = slot[k % SLOTS];
			while (s.refs.load(std::memory_order_acquire) != 0) std::this_thread::yield();
			s.estado.store(Weave::Parcela<BI>::Llenando, std::memory_order_relaxed);
			s.pasada.store(false, std::memory_order_relaxed);
			s.serie = k, s.ini = uint32_t(ini), s.fin = uint32_t(fin_p), s.llamadas = llam, s.draws = draws;
			std::memcpy(s.inicio.data(), inicio, BI);
			s.r.listos.store(0, std::memory_order_relaxed);
			s.r.acabado.store(false, std::memory_order_relaxed);
			s.refs.store(2, std::memory_order_relaxed);
			s.estado.store(Weave::Parcela<BI>::Cortada, std::memory_order_release);
			ns_lector.fetch_add(Weave::AhoraNs() - t0, std::memory_order_relaxed);
			publicadas.store(++k, std::memory_order_release);
		}
		lector_fin.store(true, std::memory_order_release);
	}

	static void Suelta(Weave::Parcela<BI>& s) { s.refs.fetch_sub(1, std::memory_order_acq_rel); }

	// ---- B: worker ----
	void Worker() {
		for (;;) {
			const uint64_t k = siguiente.fetch_add(1);
			for (;;) {
				if (publicadas.load(std::memory_order_acquire) > k) break;
				if (lector_fin.load(std::memory_order_acquire) && publicadas.load(std::memory_order_acquire) <= k) return;
				std::this_thread::yield();
			}
			auto& s = slot[k % SLOTS];
			uint32_t e = Weave::Parcela<BI>::Cortada;
			if (s.estado.compare_exchange_strong(e, Weave::Parcela<BI>::Tomada, std::memory_order_acq_rel)) Hace(s);
			s.r.acabado.store(true, std::memory_order_release);
			Suelta(s);
		}
	}
	void Hace(Weave::Parcela<BI>& s) {
		const uint64_t t0 = Weave::AhoraNs();
		auto&          r  = s.r;
		r.Empieza(anillo, lib);
		Weave::Constructor<BI> b(r);
		uint32_t               regs[NREG];
		std::memcpy(regs, s.inicio.data(), BI);
		uint32_t              sucio[NREG / 16] {}; // bloque cambiado en el segmento
		std::vector<uint32_t> pendientes;          // paginas escritas por hechos de la parcela
		auto pendiente = [&](uint32_t p) { return std::find(pendientes.begin(), pendientes.end(), p) != pendientes.end(); };
		uint32_t seg = s.ini;
		bool     roto = false; // el segmento en curso no se puede hacer
		Weave::Motivo motivo = Weave::Motivo::Otro;
		auto abre = [&] {
			if (!b.Abierto()) b.Abre(*reinterpret_cast<const Imagen*>(regs));
		};
		auto cierra_hecho = [&](uint32_t i, bool draw, uint64_t o) {
			if (roto) {
				b.Descarta();
				b.CierraTramo(motivo);
				roto = false;
			} else {
				for (uint32_t k = 0; k < NREG / 16; ++k)
					if (sucio[k]) b.Registra(k, reinterpret_cast<const uint8_t*>(regs + k * 16));
				b.Hecho(seg, i + 1, draw, o);
				if (b.DrawsTramo() >= Weave::TramoDraws) b.CierraTramo(Weave::Motivo::Tope);
			}
			std::memset(sucio, 0, sizeof sucio);
			seg = i + 1;
		};
		for (uint32_t i = s.ini; i < s.fin; ++i) {
			if (s.pasada.load(std::memory_order_relaxed)) break;
			const Paq& p = f[i];
			if (p.t != THueco) abre();
			switch (p.t) {
				case TEstado: regs[p.w] = p.v, sucio[p.w / 16] = 1; break;
				case TTabla:
					if (pendiente(p.pag)) roto = true, motivo = Weave::Motivo::Memoria;
					b.Lee(p.pag);
					regs[p.w] = uint32_t(m.mem[p.pag].load(std::memory_order_relaxed)), sucio[p.w / 16] = 1;
					break;
				case TEspera: b.Espera({p.pag, i, 0}); break;
				case TAccion: {
					const uint64_t v = Mezcla(regs[p.w] + i);
					b.Escribe(p.wpag, v);
					if (!roto) pendientes.push_back(p.wpag);
					cierra_hecho(i, false, 0);
					break;
				}
				case TLlamada: {
					Gasta();
					if (pendiente(p.pag)) roto = true, motivo = Weave::Motivo::Memoria;
					if (p.falla_worker) roto = true, motivo = Weave::Motivo::Otro;
					b.Lee(p.pag);
					uint64_t vo = 0;
					if (p.obj != Weave::Ninguno) b.Usa(p.obj), vo = m.gen[p.obj].load(std::memory_order_relaxed);
					const uint64_t o = Salida(i, regs, m.mem[p.pag].load(std::memory_order_relaxed), vo);
					if (p.wpag != Weave::Ninguno) {
						b.Escribe(p.wpag, o);
						if (!roto) pendientes.push_back(p.wpag);
					}
					cierra_hecho(i, p.draw, o);
					break;
				}
				case THueco:
					if (roto) b.Descarta(), roto = false;
					b.CierraTramo(Weave::Motivo::Paquete);
					regs[p.w] = p.v;
					std::memset(sucio, 0, sizeof sucio);
					seg = i + 1;
					break;
				default: break;
			}
		}
		if (roto) b.Descarta();
		b.CierraTramo(Weave::Motivo::Fin);
		ns_worker.fetch_add(Weave::AhoraNs() - t0, std::memory_order_relaxed);
	}

	// ---- C: render ----
	void Render() {
		uint64_t g = 0; // parcela en curso
		uint32_t ct = 0, ci = 0, esperado = Weave::Ninguno;
		std::vector<uint8_t> probado; // tramo ya visitado (para contar tardios)
		Imagen   img;
		uint32_t pos = 0;
		while (pos < f.size()) {
			// parcelas ya pasadas
			while (publicadas.load(std::memory_order_acquire) > g && slot[g % SLOTS].fin <= pos) {
				auto& s = slot[g % SLOTS];
				s.pasada.store(true, std::memory_order_relaxed);
				++c.parcelas;
				Suelta(s);
				++g, ct = 0, ci = 0, esperado = Weave::Ninguno;
				probado.clear();
			}
			// modelo: el lector (A) siempre por delante (en tiempo real el render nunca le espera)
			if (modelo)
				while (publicadas.load(std::memory_order_acquire) <= g && !lector_fin.load(std::memory_order_acquire))
					std::this_thread::yield();
			bool hecho = false;
			if (publicadas.load(std::memory_order_acquire) > g && slot[g % SLOTS].ini <= pos) {
				auto&    s = slot[g % SLOTS];
				auto&    r = s.r;
				bool     tomada = s.estado.load(std::memory_order_acquire) >= Weave::Parcela<BI>::Tomada;
				uint32_t listos = tomada ? r.listos.load(std::memory_order_acquire) : 0;
				auto avanza = [&] {
					while (ct < listos) {
						const auto& t = r.tramos[ct];
						if (ci < t.hecho_ini) ci = t.hecho_ini;
						while (ci < t.hecho_fin && r.hechos[ci].seg < pos) ++ci;
						if (ci < t.hecho_fin) break;
						++ct;
					}
				};
				avanza();
				if (ct >= listos && esperado != ct && !(tomada && r.acabado.load(std::memory_order_acquire))) {
					// espera <= 20 us (modelo: sin limite) a que se publique el tramo
					esperado = ct;
					const uint64_t t0 = Weave::AhoraNs();
					++c.esperas;
					for (;;) {
						tomada = s.estado.load(std::memory_order_acquire) >= Weave::Parcela<BI>::Tomada;
						listos = tomada ? r.listos.load(std::memory_order_acquire) : 0;
						if (listos > ct) break;
						if (tomada && r.acabado.load(std::memory_order_acquire)) {
							listos = r.listos.load(std::memory_order_acquire);
							break;
						}
						if (!modelo && Weave::AhoraNs() - t0 > Weave::EsperaNs) break;
						std::this_thread::yield();
					}
					c.espera_ns += Weave::AhoraNs() - t0;
					if (listos <= ct) ++c.esperas_vanas;
					avanza();
				}
				if (ct < listos && ci < r.tramos[ct].hecho_fin && r.hechos[ci].seg == pos) hecho = Parte(r, ct, ci, pos, probado, img);
			}
			if (!hecho) {
				if (f[pos].t == TLlamada) Gasta();
				Ejecuta(f[pos], pos, m, out, &anillo, &lib);
				if (f[pos].draw) ++c.draws;
				++pos;
			}
			pos_render.store(pos, std::memory_order_relaxed);
		}
		while (publicadas.load(std::memory_order_acquire) > g || !lector_fin.load(std::memory_order_acquire)) {
			if (publicadas.load(std::memory_order_acquire) > g) {
				slot[g % SLOTS].pasada.store(true, std::memory_order_relaxed);
				++c.parcelas;
				Suelta(slot[g % SLOTS]);
				++g;
			} else std::this_thread::yield();
		}
	}
	// Intenta una parte desde el hecho ci del tramo ct. true: empalmada (pos avanzado).
	bool Parte(Weave::Resultado<BI>& r, uint32_t ct, uint32_t& ci, uint32_t& pos, std::vector<uint8_t>& probado, Imagen& img) {
		const uint64_t t0 = Weave::AhoraNs();
		const auto&    t  = r.tramos[ct];
		if (probado.size() <= ct) probado.resize(ct + 1, 0);
		const bool tardio = probado[ct] != 0 || ci != t.hecho_ini;
		if (!probado[ct]) ++c.tramos, ++c.huecos[static_cast<int>(t.motivo)];
		probado[ct] = 1;
		Weave::ImagenEn(r, t, ci, img);
		if (control != 4 && std::memcmp(img.data(), m.regs, BI) != 0) {
			++c.registros_distintos;
			c.ns_prueba += Weave::AhoraNs() - t0;
			return false;
		}
		Weave::Prueba pr;
		if (control == 2 && tardio) pr.fin = t.hecho_fin; // CONTROL: tardio sin volver a probar
		else pr = Weave::PruebaTramo(r, t, ci, anillo, control == 3 ? lib_vacio : lib);
		if (control == 1 && pr.fin < t.hecho_fin) ++pr.fin; // CONTROL: prefijo con el draw fallido
		c.desbordes += pr.desborde;
		const uint64_t t1 = Weave::AhoraNs();
		c.ns_prueba += t1 - t0;
		if (pr.fin < t.hecho_fin) {
			++c.prefijos;
			for (uint32_t h = pr.fin; h < t.hecho_fin; ++h) c.draws_tras_prefijo += r.hechos[h].draw;
		}
		if (pr.fin <= ci) return false;
		uint64_t nd = 0;
		for (uint32_t h = ci; h < pr.fin; ++h) {
			const auto& he = r.hechos[h];
			// esperas 0x3c del hecho, en orden: cumplida (la condicion del modelo: (valor & 7) != 0) o el prefijo acaba
			bool cumple = true;
			for (uint32_t e = he.esp_ini; e < he.esp_fin && cumple; ++e)
				cumple = (m.mem[r.esperas[e].direccion].load(std::memory_order_relaxed) & 7u) != 0;
			if (!cumple) {
				++c.esperas_no_cumplidas;
				pr.fin = h;
				break;
			}
			for (uint32_t e = he.esp_ini; e < he.esp_fin; ++e)
				out[r.esperas[e].paquete] = m.mem[r.esperas[e].direccion].load(std::memory_order_relaxed);
			const Paq&  p  = f[he.fin - 1];
			if (p.t == TLlamada) out[he.fin - 1] = he.salida;
			for (uint32_t e = he.esc_ini; e < he.esc_fin; ++e) {
				m.mem[r.escrituras[e].pagina].store(r.escrituras[e].valor, std::memory_order_relaxed);
				anillo.Nota(r.escrituras[e].pagina);
			}
			nd += he.draw;
		}
		if (pr.fin <= ci) {
			c.ns_empalme += Weave::AhoraNs() - t1;
			return false;
		}
		Weave::AplicaLog(r, t, ci, pr.fin, reinterpret_cast<uint8_t*>(m.regs));
		pos = r.hechos[pr.fin - 1].fin; // el salto
		ci  = pr.fin;
		++c.partes, c.draws += nd, c.draws_empalmadas += nd;
		if (tardio) ++c.tardios, c.draws_tardias += nd;
		c.ns_empalme += Weave::AhoraNs() - t1;
		return true;
	}
};
} // namespace

int main(int argc, char** argv) {
	const uint32_t fot     = argc > 1 ? uint32_t(atoi(argv[1])) : 20;
	const uint32_t semilla = argc > 2 ? uint32_t(atoi(argv[2])) : 1;
	const int      control = argc > 3 ? atoi(argv[3]) : 0;
	const int      W       = argc > 4 ? atoi(argv[4]) : 2;
	const bool     modelo  = argc > 5 && atoi(argv[5]) != 0;
	const bool     gancho  = argc > 6 && atoi(argv[6]) != 0;
	const bool     sin_mem = argc > 7 && atoi(argv[7]) != 0;
	g_coste_ns             = argc > 8 ? uint64_t(atoi(argv[8])) : 0;
	const auto     f       = Genera(fot, semilla, gancho, sin_mem);
	// serie
	auto ref = std::make_unique<Mundo>();
	std::vector<uint64_t> ref_out(f.size(), 0);
	for (uint32_t i = 0; i < f.size(); ++i) Ejecuta(f[i], i, *ref, ref_out, nullptr, nullptr);
	auto s = std::make_unique<Sim>(f);
	s->control = control, s->W = W, s->modelo = modelo;
	std::thread              lector([&] { s->Lector(); });
	std::vector<std::thread> ws;
	for (int i = 0; i < W; ++i) ws.emplace_back([&] { s->Worker(); });
	s->Render();
	lector.join();
	for (auto& w: ws) w.join();
	uint64_t fallos = 0, primer = UINT64_MAX;
	for (size_t i = 0; i < f.size(); ++i)
		if (s->out[i] != ref_out[i]) {
			++fallos;
			if (primer == UINT64_MAX) primer = i;
		}
	uint64_t fmem = 0;
	for (uint32_t i = 0; i < NPAG; ++i) fmem += s->m.mem[i].load() != ref->mem[i].load();
	for (uint32_t i = 0; i < NOBJ; ++i) fmem += s->m.gen[i].load() != ref->gen[i].load();
	const bool fregs = std::memcmp(s->m.regs, ref->regs, BI) != 0;
	s->c.ns_lector = s->ns_lector.load(), s->c.ns_worker = s->ns_worker.load(), s->c.parcelas_cortas = s->cortas.load();
	char linea[2048];
	s->c.Linea(linea, sizeof linea);
	std::printf("%s\n", linea);
	uint64_t draws = 0;
	for (const auto& p: f) draws += p.draw;
	std::printf("paquetes %zu draws %llu | control %d W %d modelo %d gancho=%s | FALLOS salida %llu (primero %lld) memoria/objetos %llu registros %d\n",
	            f.size(), (unsigned long long)draws, control, W, int(modelo), gancho ? "accion" : "hueco",
	            (unsigned long long)fallos, primer == UINT64_MAX ? -1ll : (long long)primer, (unsigned long long)fmem, int(fregs));
	return (fallos || fmem || fregs) ? 1 : 0;
}
