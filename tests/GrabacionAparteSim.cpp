// Adaptado de DevList1454/KytyPS5 (weave-base, GPL-2): la grabacion aparte (weave-recording.inc), su reproduccion por
// partes (SpliceApartPart / Apart::Take / Replay) y ResyncAfterSecondary. Este archivo se distribuye bajo GPL-2.
//
// (int-weave2-b3, docs §44) Simulacion de mt/grabacionAparte.h con la MISMA funcion de draw para las dos politicas
// (el modelo de TableDrawT<Pol>): Serie emite al primario y aplica las acciones en el acto; Worker graba aparte (ordenes
// + acciones: Adjuntos/AcquireRenderTargets, Dinamico, Emitido) y la serie reproduce la parte dentro del primario, en
// orden, con la purga de estado dinamico (mt/purgaDinamico.h) y las caches de emision invalidadas despues.
// Comprobaciones:
//  1. ORDEN A ORDEN: el primario reproducido es identico al que la serie graba con la misma funcion (misma frontera de
//     partes: la serie olvida lo ligado al empezar cada parte y purga al acabarla, como al reproducir).
//  2. GPU: el estado con que se ejecuta cada draw (pasada, dinamico tras el filtro del driver, pipeline, set, push,
//     indices, argumentos) es el de la serie pura sin partes.
// Hilos reales: W workers graban partes (16-128 draws, huecos al 0,5 %: la parte acaba ahi y la serie hace el resto);
// la serie reproduce en orden lo publicado (acquire).
// Controles (errores a proposito; deben DETECTARSE): 1 orden reordenada, 2 estado dinamico sin purgar (cache de la
// serie sin invalidar), 3 accion de render target de la ultima draw perdida.
// uso: GrabacionAparteSim [draws] [workers] [control 0-3] [semilla]
#include "graphics/guest_gpu/mt/grabacionAparte.h"
#include "graphics/guest_gpu/mt/purgaDinamico.h"

#include <array>
#include <atomic>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <random>
#include <thread>
#include <vector>

namespace A = Libs::Graphics::Mt::Aparte;

struct Tipos {
	using Pipeline   = uint32_t;
	using Layout     = uint32_t;
	using Set        = uint32_t;
	using Buffer     = uint32_t;
	using Punto      = uint8_t;
	using Etapas     = uint8_t;
	using TipoIndice = uint8_t;
};

struct Din {
	uint32_t v[4] {}; // (viewport, depth bias, depth compare, stencil ref: lo que la purga toca)
	bool     operator==(const Din& o) const { return std::memcmp(v, o.v, sizeof(v)) == 0; }
};
struct D {
	uint32_t rt = 0, pl = 0, set = 0, idx = 0, kind = 0, n = 0, inst = 1, first = 0, npush = 0;
	int32_t  vo = 0;
	uint32_t push[8] {};
	Din      din;
};

// Lo que queda en el primario, orden a orden.
struct Cmd {
	uint32_t op = 0, a = 0, b = 0, c = 0, d = 0, e = 0;
	bool     operator==(const Cmd& o) const { return std::memcmp(this, &o, sizeof(*this)) == 0; }
};
enum : uint32_t { CPipe = 1, CSet, CPush, CIdx, CDraw, CDrawI, CInd, CIndI, CBegin, CDyn, CPurga };

// El primario + driver + GPU (modelo): el driver se salta los vkCmdSet* iguales a su sombra (lo que AMD hace); la GPU
// apunta el estado de cada draw.
struct Primario {
	std::vector<Cmd>      cmds;
	std::vector<uint64_t> gpu; // firma del estado de cada draw ejecutada
	struct G {
		uint32_t rt = ~0u, pl = ~0u, set = ~0u, idx = ~0u;
		uint32_t din[4] {~0u, ~0u, ~0u, ~0u};
		uint32_t push[8] {};
	} g;
	uint32_t sombra_drv[4] {~0u, ~0u, ~0u, ~0u};
	void     Pon(uint32_t op, uint32_t a = 0, uint32_t b = 0, uint32_t c = 0, uint32_t d = 0, uint32_t e = 0) { cmds.push_back({op, a, b, c, d, e}); }
	void     Ejecuta(uint32_t kind, uint32_t a, uint32_t b, uint32_t c, uint32_t d, uint32_t e) {
        uint64_t h = 1469598103934665603ull;
        auto     m = [&](uint64_t x) { h = (h ^ x) * 1099511628211ull; };
        m(g.rt), m(g.pl), m(g.set), m(g.idx);
        for (auto x: g.din) m(x);
        for (auto x: g.push) m(x);
        m(kind), m(a), m(b), m(c), m(d), m(e);
        gpu.push_back(h);
	}
	// interfaz de vk::CommandBuffer
	void bindPipeline(uint8_t, uint32_t p) { Pon(CPipe, p), g.pl = p; }
	void bindDescriptorSets(uint8_t, uint32_t l, uint32_t, uint32_t, const uint32_t* s, uint32_t, const uint32_t*) { Pon(CSet, l, *s), g.set = *s; }
	void pushConstants(uint32_t l, uint8_t, uint32_t off, uint32_t bytes, const void* p) {
		uint32_t w[8] {};
		std::memcpy(w, p, bytes);
		Pon(CPush, l, off, bytes, w[0], w[bytes / 4 - 1]);
		std::memcpy(g.push + off / 4, p, bytes);
	}
	void bindIndexBuffer(uint32_t b, uint64_t off, uint8_t t) { Pon(CIdx, b, static_cast<uint32_t>(off), t), g.idx = b; }
	void draw(uint32_t n, uint32_t i, uint32_t f, uint32_t fi) { Pon(CDraw, n, i, f, fi), Ejecuta(CDraw, n, i, f, fi, 0); }
	void drawIndexed(uint32_t n, uint32_t i, uint32_t f, int32_t vo, uint32_t fi) {
		Pon(CDrawI, n, i, f, static_cast<uint32_t>(vo), fi), Ejecuta(CDrawI, n, i, f, static_cast<uint32_t>(vo), fi);
	}
	void drawIndirect(uint32_t b, uint64_t o, uint32_t n, uint32_t s) { Pon(CInd, b, static_cast<uint32_t>(o), n, s), Ejecuta(CInd, b, static_cast<uint32_t>(o), n, s, 0); }
	void drawIndexedIndirect(uint32_t b, uint64_t o, uint32_t n, uint32_t s) {
		Pon(CIndI, b, static_cast<uint32_t>(o), n, s), Ejecuta(CIndI, b, static_cast<uint32_t>(o), n, s, 0);
	}
	void Begin(uint32_t rt) { Pon(CBegin, rt), g.rt = rt; }
	void SetDin(uint32_t k, uint32_t v) { // (vkCmdSet*: el driver filtra los redundantes con SU sombra)
		Pon(CDyn, k, v);
		if (sombra_drv[k] == v) return;
		sombra_drv[k] = v, g.din[k] = v;
	}
	// mt/purgaDinamico.h
	void Viewport(float f) { SetDin(0, f == 0.0f ? 0xA0u : 0xA1u); }
	void Scissor(uint32_t) {}
	void LineWidth(float) {}
	void BlendConstants(float) {}
	void DepthTest(bool) {}
	void DepthWrite(bool) {}
	void DepthCompare(uint32_t v) { SetDin(2, 0xC0u + v); }
	void DepthBiasEnable(bool) {}
	void DepthBias(float f) { SetDin(1, f == 0.0f ? 0xB0u : 0xB1u); }
	void StencilCompareMask(uint32_t) {}
	void StencilWriteMask(uint32_t) {}
	void StencilReference(uint32_t v) { SetDin(3, 0xD000u + v); }
	void ColorWrite(uint32_t, bool) {}
};

// Lo que la serie (o un worker) cree ligado en el primario (cache.emit / table.last_* / held de NativeXprEmitDynamic).
struct Sombra {
	bool     valida = false, din_valida = false;
	uint32_t rt = ~0u, pl = ~0u, set = ~0u, idx = ~0u;
	Din      din;
};

// Acciones aplicadas por la serie (en el acto con Serie; al reproducir con Worker).
//  Adjuntos(rt): AcquireRenderTargets + BeginRendering de la draw (no hace nada si la pasada ya es esa), CADA draw: asi la
//    ultima draw de la parte deja los adjuntos sin que la serie la recorra (el control 3 pierde la de la ultima).
//  Dinamico(mascara): los vkCmdSet* que el worker eligio con SU sombra; la serie los graba tal cual (sin su `held`).
struct Serie {
	Primario& p;
	Sombra&   sh;
	void      Adjuntos(uint32_t rt) {
        if (sh.rt != rt) p.Begin(rt), sh.rt = rt, sh.din_valida = false;
	}
	void Dinamico(const Din& d, uint32_t mascara) {
		for (uint32_t k = 0; k < 4; ++k)
			if ((mascara >> k) & 1u) p.SetDin(k, d.v[k]);
	}
};

struct PolSerie {
	static constexpr bool worker = false;
};
struct PolWorker {
	static constexpr bool worker = true;
};

// EL MODELO DE TableDrawT<Pol>. `e`: Primario (Serie) o Grabacion (Worker). `sh`: su sombra. `ultima`: ultima draw de la
// parte. Control 3: la accion de adjuntos de la ultima se pierde.
template <class Pol, class E>
void TableDrawModelo(const D& d, E& e, Sombra& sh, Serie* serie, bool ultima, int control) {
	if constexpr (Pol::worker) {
		if (!(ultima && control == 3)) e.Acciona(A::Accion::Comienza, d.rt);
		if (sh.rt != d.rt) sh.rt = d.rt, sh.din_valida = false;
	} else
		serie->Adjuntos(d.rt);
	uint32_t mascara = 0;
	for (uint32_t k = 0; k < 4; ++k)
		if (!sh.din_valida || sh.din.v[k] != d.din.v[k]) mascara |= 1u << k;
	if (mascara != 0) {
		if constexpr (Pol::worker) e.Acciona(A::Accion::Dinamico, mascara, 0, &d.din);
		else serie->Dinamico(d.din, mascara);
		sh.din = d.din, sh.din_valida = true;
	}
	const bool pl = !sh.valida || sh.pl != d.pl;
	if (pl) e.bindPipeline(0, d.pl);
	if (pl || sh.set != d.set) {
		const uint32_t s = d.set;
		e.bindDescriptorSets(0, d.pl, 0, 1, &s, 0, nullptr);
	}
	if (d.npush != 0) e.pushConstants(d.pl, 3, 0, d.npush * 4, d.push);
	if (d.idx != 0 && (!sh.valida || sh.idx != d.idx)) e.bindIndexBuffer(d.idx, 0, 1);
	switch (d.kind) {
	case 0: e.draw(d.n, d.inst, d.first, 0); break;
	case 1: e.drawIndexed(d.n, d.inst, d.first, d.vo, 0); break;
	case 2: e.drawIndirect(d.idx + 100, d.first * 16u, 1, 16); break;
	default: e.drawIndexedIndirect(d.idx + 100, d.first * 20u, 1, 20); break;
	}
	if (!sh.valida) sh.idx = ~0u;
	sh.valida = true, sh.pl = d.pl, sh.set = d.set, sh.idx = d.idx != 0 ? d.idx : sh.idx;
}

struct Parte {
	uint32_t ini = 0, fin = 0; // draws
	A::Grabacion<Tipos>       g;
	std::atomic<int>          lista {0};
	uint32_t                  hechas = 0; // draws grabadas (prefijo; el resto la serie)
};

int main(int argc, char** argv) {
	const uint64_t N       = argc > 1 ? std::strtoull(argv[1], nullptr, 10) : 2'000'000;
	const uint32_t W       = argc > 2 ? static_cast<uint32_t>(std::atoi(argv[2])) : 3;
	const int      control = argc > 3 ? std::atoi(argv[3]) : 0;
	const uint64_t semilla = argc > 4 ? std::strtoull(argv[4], nullptr, 10) : 1;
	std::mt19937_64 r(semilla);
	std::vector<D>  ds(N);
	{
		D cur;
		for (auto& d: ds) { // (con continuidad: la mayoria de draws repiten pasada/dinamico/pipeline, como el juego)
			if (r() % 40 == 0) cur.rt = static_cast<uint32_t>(r() % 6);
			if (r() % 8 == 0) cur.din.v[r() % 4] = static_cast<uint32_t>(r() % 3);
			if (r() % 4 == 0) cur.pl = static_cast<uint32_t>(r() % 12);
			if (r() % 2 == 0) cur.set = static_cast<uint32_t>(r() % 64);
			if (r() % 6 == 0) cur.idx = static_cast<uint32_t>(r() % 4);
			cur.kind  = static_cast<uint32_t>(r() % 4);
			cur.n     = static_cast<uint32_t>(r() % 3000 + 3);
			cur.inst  = static_cast<uint32_t>(r() % 3 + 1);
			cur.first = static_cast<uint32_t>(r() % 50000);
			cur.vo    = static_cast<int32_t>(r() % 1000) - 500;
			cur.npush = static_cast<uint32_t>(r() % 5);
			for (auto& w: cur.push) w = static_cast<uint32_t>(r());
			d = cur;
		}
	}
	// Partes de 16-128 draws con huecos entre medias (draws que hace la serie: 25 %).
	std::vector<Parte*> partes;
	std::vector<int>    parte_de(N, -1);
	for (uint64_t i = 0; i < N;) {
		const uint32_t len = static_cast<uint32_t>(r() % 113 + 16);
		if (r() % 4 == 0 || i + len > N) {
			i += 1 + r() % 8;
			continue;
		}
		auto* p = new Parte;
		p->ini = static_cast<uint32_t>(i), p->fin = static_cast<uint32_t>(i + len);
		for (uint32_t k = p->ini; k < p->fin; ++k) parte_de[k] = static_cast<int>(partes.size());
		partes.push_back(p);
		i += len;
	}
	// Huecos del worker (0,5 %): la parte acaba antes de esa draw.
	std::vector<uint8_t> hueco(N, 0);
	for (auto& h: hueco) h = r() % 200 == 0;

	// ---- Workers (hilos reales) ----
	std::atomic<size_t> sig {0};
	auto worker = [&] {
		for (;;) {
			const size_t k = sig.fetch_add(1);
			if (k >= partes.size()) return;
			Parte& p = *partes[k];
			p.g.Empieza();
			Sombra ws; // (olvida lo ligado al empezar la parte)
			uint32_t d = p.ini;
			for (; d < p.fin && !hueco[d]; ++d) {
				const bool ultima = d + 1 == p.fin || hueco[d + 1];
				TableDrawModelo<PolWorker>(ds[d], p.g, ws, nullptr, ultima, control);
				p.g.Parte();
			}
			if (d < p.fin) { // (el hueco: TableDrawT<Worker> graba y luego da hueco; sus ordenes fuera con Deshaz)
				TableDrawModelo<PolWorker>(ds[d], p.g, ws, nullptr, false, control);
				p.g.Deshaz();
			}
			p.hechas = d - p.ini;
			if (control == 1 && p.g.Ordenes() > 4) std::swap(p.g.OrdenesMut()[1], p.g.OrdenesMut()[p.g.Ordenes() - 2]);
			p.g.Publica();
			p.lista.store(1, std::memory_order_release);
		}
	};
	std::vector<std::thread> ws;
	for (uint32_t w = 0; w < W; ++w) ws.emplace_back(worker);

	// ---- Serie: reproduce las partes; las demas draws, TableDraw<Serie> ----
	Primario prim;
	Sombra   sh;
	Serie    se {prim, sh};
	uint64_t reproducidas = 0, ordenes = 0, cortadas = 0;
	auto     aplica = [&](const A::Orden<Tipos>& o) {
        switch (o.acc) {
        case A::Accion::Comienza: se.Adjuntos(static_cast<uint32_t>(o.x)); break;
        case A::Accion::Dinamico: se.Dinamico(*static_cast<const Din*>(o.dato), static_cast<uint32_t>(o.x)); break;
        default: break;
        }
	};
	auto purga = [&](Primario& c) {
		if (control == 2) return;
		Libs::Graphics::Mt::PurgaDinamico::Purga(c, 0);
		prim.Pon(CPurga);
		sh.valida = false, sh.din_valida = false; // (GraphicsGeneration: la siguiente draw liga todo otra vez)
	};
	// La referencia ORDEN A ORDEN: la misma funcion con Serie y las mismas fronteras (olvida al empezar, purga al acabar).
	Primario ref;
	Sombra   rsh;
	Serie    rse {ref, rsh};
	auto     rpurga = [&] {
        Libs::Graphics::Mt::PurgaDinamico::Purga(ref, 0);
        ref.Pon(CPurga);
        rsh.valida = false, rsh.din_valida = false;
	};
	// La referencia GPU: la serie pura, sin partes.
	Primario pura;
	Sombra   psh;
	Serie    pse {pura, psh};
	for (uint64_t i = 0; i < N; ++i) TableDrawModelo<PolSerie>(ds[i], pura, psh, &pse, false, 0);

	for (uint64_t i = 0; i < N;) {
		const int pk = parte_de[i];
		if (pk < 0 || partes[pk]->ini != i) {
			TableDrawModelo<PolSerie>(ds[i], prim, sh, &se, false, 0);
			TableDrawModelo<PolSerie>(ds[i], ref, rsh, &rse, false, 0);
			++i;
			continue;
		}
		Parte& p = *partes[pk];
		while (p.lista.load(std::memory_order_acquire) == 0) std::this_thread::yield();
		if (p.hechas != 0) {
			// (la grabo un worker que no sabia lo ligado: la referencia olvida igual; la serie no toca su sombra hasta la purga)
			rsh.valida = false, rsh.din_valida = false; // (rt no: BeginRendering de la misma pasada no hace nada)
			if (!p.g.Toma(0, p.hechas)) {
				std::printf("FALLO: Toma\n");
				return 1;
			}
			// (nota diferida -trad1- que ya no vale en la llamada `falla`, 1 de cada 10 partes: se para ahi y la serie sigue)
			const uint32_t falla = r() % 10 == 0 ? static_cast<uint32_t>(r() % p.hechas) : UINT32_MAX;
			const uint32_t hechas = p.g.Reproduce(0, p.hechas, prim, aplica, purga, [&](uint32_t k) { return k != falla; });
			if (hechas != std::min(p.hechas, falla)) return std::printf("FALLO: parada\n"), 1;
			ordenes += p.g.Ordenes();
			reproducidas += hechas;
			for (uint32_t d = p.ini; d < p.ini + hechas; ++d) TableDrawModelo<PolSerie>(ds[d], ref, rsh, &rse, false, 0);
			rpurga();
			if (hechas < p.hechas) ++cortadas, p.hechas = hechas;
		}
		for (uint32_t d = p.ini + p.hechas; d < p.fin; ++d) {
			TableDrawModelo<PolSerie>(ds[d], prim, sh, &se, false, 0);
			TableDrawModelo<PolSerie>(ds[d], ref, rsh, &rse, false, 0);
		}
		i = p.fin;
	}
	for (auto& t: ws) t.join();

	// 1. orden a orden. Las acciones Dinamico del worker se aplican con la sombra de la serie al reproducir, que en una
	// parte empieza invalida: mismas ordenes que la serie que olvida al empezar la parte.
	uint64_t dif_ordenes = 0, primera = UINT64_MAX;
	if (prim.cmds.size() != ref.cmds.size()) dif_ordenes = 1, primera = std::min(prim.cmds.size(), ref.cmds.size());
	for (size_t k = 0; k < std::min(prim.cmds.size(), ref.cmds.size()); ++k)
		if (!(prim.cmds[k] == ref.cmds[k])) {
			++dif_ordenes;
			if (primera == UINT64_MAX) primera = k;
		}
	// 2. GPU por draw frente a la serie pura.
	uint64_t dif_gpu = prim.gpu.size() != pura.gpu.size() ? 1 : 0;
	for (size_t k = 0; k < std::min(prim.gpu.size(), pura.gpu.size()); ++k) dif_gpu += prim.gpu[k] != pura.gpu[k];
	std::printf("draws %llu W %u control %d: reproducidas %llu (%.1f %%) en %zu partes, %llu ordenes; primario %zu ordenes; "
	            "cortadas por nota %llu; diferencias orden-a-orden %llu (primera %lld), diferencias GPU por draw %llu\n",
	            static_cast<unsigned long long>(N), W, control, static_cast<unsigned long long>(reproducidas), 100.0 * reproducidas / N,
	            partes.size(), static_cast<unsigned long long>(ordenes), prim.cmds.size(), static_cast<unsigned long long>(cortadas),
	            static_cast<unsigned long long>(dif_ordenes),
	            primera == UINT64_MAX ? -1ll : static_cast<long long>(primera), static_cast<unsigned long long>(dif_gpu));
	for (auto* p: partes) delete p;
	const bool limpio = dif_ordenes == 0 && dif_gpu == 0;
	if (control == 0) {
		std::printf(limpio ? "OK\n" : "FALLO\n");
		return limpio ? 0 : 1;
	}
	std::printf(limpio ? "CONTROL %d NO DETECTADO\n" : "CONTROL %d DETECTADO\n", control);
	return limpio ? 1 : 0;
}
