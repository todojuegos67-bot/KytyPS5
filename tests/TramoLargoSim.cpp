// (int-tramos, docs §41) Tramos largos: solo los paquetes de clase (d) cortan el tramo; los de clase (c) los hace la serie en
// su punto exacto y T PARTE el segmento justo antes de la draw siguiente; (a) y (b) no hacen nada. Usa el codigo real:
// mt/corteT.h (Clasifica), mt/reparto.h (Cola con hilos de verdad, Copia::Toma / Igual / IgualEntre), mt/ejecuta.h
// (Paso / Devuelve / Anota) y mt/purgaDinamico.h (Purga sobre un modelo de driver que se salta los vkCmdSet* redundantes).
//
// Modelo: DCB con draws, estado (0x69, 0x7a), tablas de registros indirectos (0x63 con instantanea), paquetes de orden
// (0x37/0x46/0x3c), neutros (NOP, 0x42), cortes (flip "hu" 0x777) y dispatch. La pasada (su hilo) lee la COPIA (tablas de
// la instantanea), hace la foto de estado de cada draw y la agrupa en tramos; 3 hilos T graban (90 % grabables, el resto
// parte el segmento), parten en Foto::parte y cada 12. La serie (hilo principal) recorre la DCB ORIGINAL con la memoria
// real (el "juego" cambia a veces una tabla tras la copia): ejecuta cada segmento en su primera draw (si IgualEntre) y
// apunta en orden lo que sale: draws (con el estado que llevan) y paquetes de orden/corte. Referencia = la serie sola.
// Comprobado: la secuencia final identica (orden y estado de cada draw), y el estado dinamico de cada draw de la serie el
// que fijo ella (modelo de driver AMD tras el secundario).
// Controles (errores metidos a proposito; cada uno DEBE dar diferencias):
//   1 paquete (c) movido un puesto (la particion cae una draw tarde)
//   2 paquete (d) tratado como (a)
//   3 draw de T antes de su paquete previo (el segmento se ejecuta antes del paquete de orden que lo precede)
//   4 sin IgualEntre (tabla cambiada dentro de un segmento)
//   5 sin purgar el estado dinamico tras el secundario
//   6 purga con un solo set en los booleanos (sin centinela posible)
//   7 purga sin los centinelas (solo booleanos y comparacion)
// g++ -std=c++20 -O2 -pthread -I src tests/TramoLargoSim.cpp -o /tmp/tramolargo && /tmp/tramolargo [dcbs] [draws/dcb] [semilla] [control]
#include "graphics/guest_gpu/mt/corteT.h"
#include "graphics/guest_gpu/mt/ejecuta.h"
#include "graphics/guest_gpu/mt/purgaDinamico.h"
#include "graphics/guest_gpu/mt/reparto.h"

#include <array>
#include <atomic>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <map>
#include <memory>
#include <random>
#include <thread>
#include <vector>

namespace CT = Libs::Graphics::Mt::CorteT;
namespace EJ = Libs::Graphics::Mt::Ejecuta;
namespace R  = Libs::Graphics::Mt::Reparto;
namespace PD = Libs::Graphics::Mt::PurgaDinamico;

static int g_control = 0;

constexpr uint32_t Hdr(uint32_t len, uint32_t op) { return 0xC0000000u | ((len - 2u) << 16u) | (op << 8u); }

enum Tipo : uint8_t { Draw, Estado, Tabla, Orden, Neutro, Corte, Dispatch };
struct Paq {
	Tipo     tipo;
	uint32_t at; // palabra en la DCB
};

struct Foto {
	const uint32_t* paquete = nullptr; // (original)
	uint32_t        tramo   = R::Ninguno;
	bool            parte   = false;
	bool            grabada = false;
	uint64_t        seg     = 0;
	uint32_t        reg = 0, treg = 0; // estado que vio la pasada
	uint32_t        id  = 0;           // indice de paquete
	uint8_t         bias = 0;          // estado dinamico de la draw (lo fija la serie o el secundario)
};
struct Segmento {
	uint64_t              seg;
	std::vector<uint32_t> fotos;
};

struct Driver { // modelo: hw = lo que usa la GPU; sombra = lo ultimo que el driver vio en ESTE primario
	std::array<uint32_t, 16> hw {}, sombra {};
	void Set(int k, uint32_t v) {
		if (sombra[k] == v) return; // (se lo salta)
		sombra[k] = v, hw[k] = v;
	}
	void Secundario(std::mt19937_64& rng) { // el secundario cambia el hardware, no la sombra del primario
		for (auto& h: hw) h = static_cast<uint32_t>(rng() & 3u);
	}
	// PurgaDinamico::Purga
	static uint32_t F(float f) { uint32_t u; std::memcpy(&u, &f, 4); return u; }
	void Viewport(float f) { Set(0, F(f)); }
	void Scissor(int32_t k) { Set(1, static_cast<uint32_t>(k)); }
	void LineWidth(float f) { Set(2, F(f)); }
	void BlendConstants(float f) { Set(3, F(f)); }
	void DepthTest(bool b) { Set(4, b); }
	void DepthWrite(bool b) { Set(5, b); }
	void DepthCompare(uint32_t o) { Set(6, o); }
	void DepthBiasEnable(bool b) { Set(7, b); }
	void DepthBias(float f) { Set(8, F(f)); }
	void StencilCompareMask(uint32_t m) { Set(9, m); }
	void StencilWriteMask(uint32_t m) { Set(10, m); }
	void StencilReference(uint32_t m) { Set(11, m); }
	void ColorWrite(uint32_t, bool b) { Set(12, b); }
	struct SoloBool { // (control 7: los centinelas no llegan al driver)
		Driver& d;
		void Viewport(float) {} void Scissor(int32_t) {} void LineWidth(float) {} void BlendConstants(float) {} void DepthBias(float) {}
		void StencilCompareMask(uint32_t) {} void StencilWriteMask(uint32_t) {} void StencilReference(uint32_t) {}
		void DepthTest(bool b) { d.DepthTest(b); } void DepthWrite(bool b) { d.DepthWrite(b); } void DepthCompare(uint32_t o) { d.DepthCompare(o); }
		void DepthBiasEnable(bool b) { d.DepthBiasEnable(b); } void ColorWrite(uint32_t n, bool b) { d.ColorWrite(n, b); }
	};
};

struct Resultado {
	uint64_t draws = 0, dif = 0, dif_dyn = 0, tramos = 0, segs = 0, ejecutadas = 0, devueltos_tabla = 0, paquetes_orden = 0;
	uint64_t cortes_d = 0, evitados = 0, tablas_mal = 0;
};

static Resultado UnaDcb(std::mt19937_64& rng, uint32_t ndraws, uint32_t hilos) {
	Resultado res;
	// ---------- la DCB
	std::vector<uint32_t> cmds;
	std::vector<Paq>      paqs;
	std::vector<uint32_t> tablas_mem(64, 0); // memoria del juego: 32 tablas de 1 par (registro, valor)
	for (uint32_t k = 0; k < 32; ++k) tablas_mem[2 * k] = 0x1234u, tablas_mem[2 * k + 1] = static_cast<uint32_t>(rng() & 0xffu);
	std::uniform_real_distribution<double> U(0, 1);
	const auto pon = [&](Tipo t, std::initializer_list<uint32_t> w) { paqs.push_back({t, static_cast<uint32_t>(cmds.size())}), cmds.insert(cmds.end(), w); };
	const uint32_t d_cambia = static_cast<uint32_t>(rng() % ndraws); // la tabla 31 (la que el juego reescribe) va solo aqui
	for (uint32_t d = 0; d < ndraws; ++d) {
		// lo que va antes de cada draw (proporciones del log 20261216-071328-674 por draw: tablas 1,74; 0x46 0,06; 0x3c 0,036;
		// 0x37 0,025; dispatch y cortes raros)
		if (U(rng) < 0.9) pon(Estado, {Hdr(3, 0x69u), 0x10u, static_cast<uint32_t>(rng() & 0xffu)});
		if (U(rng) < 0.95) pon(Estado, {Hdr(3, 0x7au), 0x20000000u | 0x243u, static_cast<uint32_t>(rng() & 3u)});
		for (int n = U(rng) < 0.74 ? 2 : 1; n > 0; --n) {
			const uint32_t t = d == d_cambia && n == 1 ? 31u : static_cast<uint32_t>(rng() % 31u);
			const auto     a = reinterpret_cast<uint64_t>(tablas_mem.data() + 2 * t);
			pon(Tabla, {Hdr(5, 0x63u), static_cast<uint32_t>(a & 0xfffffffcu), static_cast<uint32_t>(a >> 32u), 0u, 1u});
		}
		const double u = U(rng);
		if (u < 0.06) pon(Orden, {Hdr(4, 0x46u), 0x7u, 0u, 0u});
		else if (u < 0.096) pon(Orden, {Hdr(7, 0x3cu), 0, 0, 0, 0, 0, 0});
		else if (u < 0.121) pon(Orden, {Hdr(5, 0x37u), 0, 0, 0, 1});
		else if (u < 0.15) pon(Neutro, {Hdr(2, 0x42u), 0u});
		else if (u < 0.2) pon(Neutro, {Hdr(3, 0x10u), 0, 0});
		else if (u < 0.205) pon(Corte, {Hdr(3, 0x10u), 0x68750777u, 0});
		else if (u < 0.235) pon(Dispatch, {Hdr(5, 0x15u), 1, 1, 1, 0});
		pon(Draw, {Hdr(3, 0x2du), 3u, 0u});
	}
	R::Copia copia;
	if (!copia.Toma(cmds.data(), cmds.size(), nullptr, [](uint64_t, uint32_t) { return true; })) std::printf("Toma rechazo 0x%x\n", copia.rechazo), std::abort();
	// el juego cambia alguna tabla despues de la copia (la serie lo vera)
	if (U(rng) < 0.5) tablas_mem[2 * 31 + 1] ^= 0x55u;
	const auto clase_de = [&](const Paq& q) -> CT::Clase {
		const uint32_t op = (cmds[q.at] >> 8u) & 0xffu;
		CT::Nop        n;
		if (op == 0x10u && cmds[q.at + 1] >> 16u == 0x6875u) n.hu = static_cast<int32_t>(cmds[q.at + 1] & 0xfffu);
		return CT::Clasifica(op, n, g_control == 2);
	};
	// ---------- pasada + T (hilos)
	std::vector<std::unique_ptr<Foto>> fotos;
	for (const auto& q: paqs)
		if (q.tipo == Draw) fotos.push_back(std::make_unique<Foto>());
	std::atomic<uint32_t>                 publicadas {0};
	auto                                  cola = std::make_unique<R::Cola>();
	std::vector<std::vector<Segmento>>    tseg(R::TopeTramos);
	std::atomic<bool>                     parar {false};
	std::vector<std::thread>              ts;
	std::atomic<uint64_t>                 tseg_tot {0};
	cola->Empieza(hilos);
	for (uint32_t h = 0; h < hilos; ++h)
		ts.emplace_back([&, h] {
			for (uint32_t t; (t = cola->Toma()) != R::Ninguno;) {
				if (!cola->Empieza(t, h)) continue;
				const auto& tr = (*cola)[t];
				auto&       segs = tseg[t];
				segs.clear();
				uint64_t local = 0;
				Segmento cur {0, {}};
				const auto cierra = [&] {
					if (cur.fotos.empty()) return;
					segs.push_back(cur), cur.fotos.clear(), ++local;
				};
				for (uint32_t k = tr.primera; k < tr.primera + tr.n; ++k) {
					auto& f = *fotos[k];
					if (f.parte && k > tr.primera) cierra();
					f.grabada = false;
					const bool grabable = ((f.id * 2654435761u) >> 7u) % 10u != 0u; // 90 %
					if (!grabable) { cierra(); continue; }
					if (cur.fotos.empty()) cur.seg = (uint64_t {t} << 16u) | local;
					f.grabada = true, f.seg = cur.seg;
					cur.fotos.push_back(k);
					if (cur.fotos.size() >= R::SubsegDraws) cierra();
				}
				cierra();
				tseg_tot.fetch_add(segs.size(), std::memory_order_relaxed);
				(void)cola->Termina(t);
			}
		});
	std::thread pasada([&] {
		uint32_t reg = 0, treg = 0, n = 0;
		bool     pend = false, pend2 = false;
		for (const auto& q: paqs) {
			const uint32_t* pc = copia.datos.data() + q.at; // la copia (tablas de la instantanea)
			if (q.tipo == Draw) {
				auto& f   = *fotos[n];
				f.paquete = cmds.data() + q.at, f.id = q.at, f.reg = reg, f.treg = treg, f.grabada = false, f.parte = false;
				f.bias    = static_cast<uint8_t>((q.at * 40503u) >> 5u & 3u);
				f.tramo   = cola->Agrega(n, 0);
				const bool p = g_control == 1 ? pend2 : pend; // (control 1: la particion una draw tarde)
				f.parte      = p && f.tramo != R::Ninguno && (*cola)[f.tramo].primera != n;
				pend2 = pend, pend = false;
				publicadas.store(++n, std::memory_order_release);
				continue;
			}
			if (q.tipo == Dispatch) { cola->Cierra(), pend = pend2 = false; continue; }
			const auto c = clase_de(q);
			if (q.tipo == Estado) reg = pc[2];
			if (q.tipo == Tabla) {
				const auto* t = reinterpret_cast<const uint32_t*>((static_cast<uint64_t>(pc[1]) & 0xfffffffcu) | (uint64_t {pc[2]} << 32u));
				treg = t[1];
			}
			if (c == CT::Clase::Corte) cola->Cierra(), pend = pend2 = false;
			else if (c == CT::Clase::Orden) pend = true;
		}
		cola->Fin();
	});
	// ---------- la serie (hilo principal) con la DCB ORIGINAL y la memoria real
	EJ::Hilo h;
	Driver   drv;
	std::vector<uint64_t> sal, ref; // (tipo << 56) | id << 16 | estado
	const auto estado = [](uint32_t reg, uint32_t treg) { return (uint64_t {reg & 0xffu} << 8u) | (treg & 0xffu); };
	uint32_t reg = 0, treg = 0, n = 0;
	bool     tabla_mal = false;
	uint32_t ult_orden = UINT32_MAX; // posicion en `sal` del ultimo paquete de orden (control 3)
	for (const auto& q: paqs) {
		EJ::Anota(h);
		const uint32_t* po = cmds.data() + q.at;
		if (q.tipo == Draw) {
			const uint32_t i = n++;
			ref.push_back((uint64_t {1} << 56u) | (uint64_t {q.at} << 16u) | estado(reg, treg));
			// la foto si ya esta (la serie nunca espera)
			bool con = i < publicadas.load(std::memory_order_acquire), grab = false;
			Foto* f  = con ? fotos[i].get() : nullptr;
			if (con && f->tramo != R::Ninguno) {
				const auto& tr = (*cola)[f->tramo];
				// (solo la simulacion, para cubrir: la serie espera a que el tramo este grabado; el emulador nunca espera)
				if (tr.primera == i)
					while (cola->EstadoDe(f->tramo) == R::Libre || cola->EstadoDe(f->tramo) == R::EnCurso) std::this_thread::yield();
				const bool  ok = cola->Reclama(f->tramo, tr.primera == i);
				grab           = ok && f->grabada;
				if (tabla_mal && !(grab && h.ult == f->seg + 1 && h.devuelto != f->seg + 1)) grab = false;
			}
			if (EJ::Paso(po, true, con, grab, grab ? f->seg : 0, h)) {
				// EjecutaSegmento: el segmento de T de esta draw (todas sus fotos)
				const Segmento* s = nullptr;
				for (const auto& x: tseg[f->tramo])
					if (x.seg == f->seg) s = &x;
				bool ok = s != nullptr && s->fotos.front() == i;
				if (ok && g_control != 4 && !copia.IgualEntre(f->paquete, fotos[s->fotos.back()]->paquete)) ok = false, ++res.devueltos_tabla;
				if (!ok) EJ::Devuelve(h);
				else {
					std::vector<uint64_t> lote;
					for (uint32_t k: s->fotos) {
						const auto& g = *fotos[k];
						lote.push_back((uint64_t {1} << 56u) | (uint64_t {g.id} << 16u) | estado(g.reg, g.treg));
					}
					// (control 3: el segmento antes del paquete de orden que lo precede)
					if (g_control == 3 && f->parte && ult_orden != UINT32_MAX && ult_orden == sal.size() - 1)
						sal.insert(sal.begin() + ult_orden, lote.begin(), lote.end());
					else sal.insert(sal.end(), lote.begin(), lote.end());
					res.ejecutadas += lote.size(), ++res.segs;
					drv.Secundario(rng);
					if (g_control == 7) { Driver::SoloBool d2 {drv}; PD::Purga(d2, 8u); }
					else if (g_control != 5) PD::Purga(drv, 8u, g_control == 6);
				}
			}
			if (!h.marcada) {
				sal.push_back((uint64_t {1} << 56u) | (uint64_t {q.at} << 16u) | estado(reg, treg));
				// la draw de la serie fija su estado dinamico; con lo que use, comprobado en el "hardware"
				const uint32_t b = (q.at * 40503u) >> 5u & 3u;
				drv.Set(7, b & 1u), drv.Set(4, (b >> 1u) & 1u), drv.Set(6, b);
				for (int k: {0, 1, 3, 8, 9, 10, 11}) drv.Set(k, b); // (estados con centinela: valores reales pequenos)
				if (drv.hw[7] != (b & 1u) || drv.hw[4] != ((b >> 1u) & 1u) || drv.hw[6] != b) ++res.dif_dyn;
				for (int k: {0, 1, 3, 8, 9, 10, 11}) res.dif_dyn += drv.hw[k] != b;
			}
			continue;
		}
		if (q.tipo == Dispatch) {
			(void)EJ::Paso(po, false, false, false, 0, h);
			sal.push_back((uint64_t {2} << 56u) | q.at), ref.push_back((uint64_t {2} << 56u) | q.at);
			continue;
		}
		const auto c = clase_de(q);
		if (q.tipo == Estado) reg = po[2];
		if (q.tipo == Tabla) {
			if (!tabla_mal && !copia.Igual(po)) tabla_mal = true, ++res.tablas_mal;
			treg = reinterpret_cast<const uint32_t*>((static_cast<uint64_t>(po[1]) & 0xfffffffcu) | (uint64_t {po[2]} << 32u))[1];
		}
		if (q.tipo == Orden || q.tipo == Corte) {
			ult_orden = static_cast<uint32_t>(sal.size());
			sal.push_back((uint64_t {3} << 56u) | q.at), ref.push_back((uint64_t {3} << 56u) | q.at), ++res.paquetes_orden;
		}
		if (c == CT::Clase::Corte) ++res.cortes_d;
		else if (q.tipo == Orden || q.tipo == Tabla || q.tipo == Corte) ++res.evitados;
	}
	pasada.join();
	for (auto& t: ts) t.join();
	res.draws  = n;
	res.tramos = cola->Publicados();
	if (sal.size() != ref.size()) res.dif += sal.size() > ref.size() ? sal.size() - ref.size() : ref.size() - sal.size();
	for (size_t k = 0; k < std::min(sal.size(), ref.size()); ++k) res.dif += sal[k] != ref[k];
	return res;
}

int main(int argc, char** argv) {
	const uint32_t dcbs  = argc > 1 ? static_cast<uint32_t>(std::atoi(argv[1])) : 400;
	const uint32_t draws = argc > 2 ? static_cast<uint32_t>(std::atoi(argv[2])) : 3000;
	const uint64_t semilla = argc > 3 ? std::strtoull(argv[3], nullptr, 10) : 1;
	g_control            = argc > 4 ? std::atoi(argv[4]) : 0;
	std::mt19937_64 rng(semilla);
	Resultado       tot;
	for (uint32_t d = 0; d < dcbs; ++d) {
		const auto r = UnaDcb(rng, draws, 3);
		tot.draws += r.draws, tot.dif += r.dif, tot.dif_dyn += r.dif_dyn, tot.tramos += r.tramos, tot.segs += r.segs;
		tot.ejecutadas += r.ejecutadas, tot.devueltos_tabla += r.devueltos_tabla, tot.paquetes_orden += r.paquetes_orden;
		tot.cortes_d += r.cortes_d, tot.evitados += r.evitados, tot.tablas_mal += r.tablas_mal;
	}
	std::printf("TramoLargoSim control %d: %u DCB, draws %llu, tramos %llu (%.2f draws/tramo), segmentos ejecutados %llu (%.2f draws/seg), "
	            "draws desde T %llu (%.1f %%), devueltos por tabla cambiada %llu, paquetes orden/corte %llu, cortes (d) %llu, cortes evitados %llu | "
	            "DCB con tabla cambiada %llu | DIFERENCIAS de orden/estado %llu, estado dinamico mal %llu\n",
	            g_control, dcbs, static_cast<unsigned long long>(tot.draws), static_cast<unsigned long long>(tot.tramos),
	            tot.tramos ? static_cast<double>(tot.draws) / static_cast<double>(tot.tramos) : 0.0, static_cast<unsigned long long>(tot.segs),
	            tot.segs ? static_cast<double>(tot.ejecutadas) / static_cast<double>(tot.segs) : 0.0, static_cast<unsigned long long>(tot.ejecutadas),
	            100.0 * static_cast<double>(tot.ejecutadas) / static_cast<double>(tot.draws ? tot.draws : 1),
	            static_cast<unsigned long long>(tot.devueltos_tabla), static_cast<unsigned long long>(tot.paquetes_orden),
	            static_cast<unsigned long long>(tot.cortes_d), static_cast<unsigned long long>(tot.evitados),
	            static_cast<unsigned long long>(tot.tablas_mal), static_cast<unsigned long long>(tot.dif), static_cast<unsigned long long>(tot.dif_dyn));
	const bool mal = tot.dif + tot.dif_dyn != 0;
	if (g_control == 0) { std::printf(mal ? "FALLO\n" : "OK\n"); return mal ? 1 : 0; }
	std::printf(mal ? "control DETECTADO\n" : "control NO detectado\n");
	return mal ? 0 : 1;
}
