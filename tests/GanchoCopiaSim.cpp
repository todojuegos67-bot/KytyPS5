// (16/12, tarea 1: KYTY_MT_EJECUTA=1 con KYTY_DS_LINEAR_COPY_HOOK=1) Modelo de la DCB de Demon's Souls con los anuncios
// del gancho de copia lineal (NOP de 12 palabras + 0x63 + user data 0x76 + dispatch 0x15 del juego), draws, dispatches,
// estado y paquetes con efectos. Usa TAL CUAL mt/corteT.h, mt/reparto.h (Copia::Toma con `opaco`), mt/ejecuta.h
// (Paso / Gancho) y local/ds-linear-copy-hook.h (IsSealed, SpanHash). La pasada y la serie estan cableadas como
// graphicsRun.cpp: FotoMtPasadaCorta (gancho -> corte Gancho; otro paquete que no es de estado -> corte Paquete),
// rama del gancho (la pasada salta el tramo sellado como la serie; la serie lo hace 63/64 veces o corre los paquetes del
// juego y llama a Ejecuta::Gancho).
// Comprueba (oraculo independiente: posiciones en la serie): ningun segmento de T tiene una draw despues de un gancho,
// copia o paquete con efectos posterior a su ejecucion (EjecutaSegmento en su primera draw); gancho_seg de Ejecuta = 0;
// la pasada nunca lee un 0x63 de la copia; una DCB es copiable SI Y SOLO SI todos sus 0x63 estan dentro de un anuncio
// sellado.
// Controles (deben detectarse): 1 la pasada salta el tramo SIN cortar; 2 Toma sin `opaco` (ninguna DCB copiable);
// 3 la pasada no salta el tramo (lee el 0x63 del juego); 4 la pasada corta solo en el NOP de 12 palabras pero no en
// dispatch (sin corte de dispatch del tramo saltado en la serie que se niega).
// g++ -std=c++20 -O2 -I src -I <xxHash> tests/GanchoCopiaSim.cpp -o /tmp/gcsim -lpthread && /tmp/gcsim 1000000 3
// TSan: g++ -std=c++20 -O1 -g -fsanitize=thread ... && /tmp/gcsim hilos 20000 3
#define XXH_INLINE_ALL
#include "graphics/guest_gpu/mt/corteT.h"
#include "graphics/guest_gpu/mt/ejecuta.h"
#include "graphics/guest_gpu/mt/reparto.h"
#include "local/ds-linear-copy-hook.h"

#include <algorithm>
#include <atomic>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <random>
#include <thread>
#include <vector>

namespace C = Libs::Graphics::Mt::CorteT;
namespace E = Libs::Graphics::Mt::Ejecuta;
namespace R = Libs::Graphics::Mt::Reparto;
namespace H = DsLinearCopyHook;

static constexpr uint32_t Pm4(uint32_t len, uint32_t op) { return 0xC0000000u | ((len - 2u) << 16u) | (op << 8u); }

struct Control { bool sin_corte = false, sin_opaco = false, sin_saltar = false, sin_dispatch = false; };

// FotoMtGanchoOpaco de graphicsRun.cpp (modo 1).
static uint32_t Opaco(const uint32_t* p, size_t quedan) {
	if (quedan < H::PacketDwords || p[0] != H::Header || p[1] != H::Magic0 || p[2] != H::Magic1) return 0;
	const auto q = static_cast<uint32_t>(std::min<size_t>(quedan, 0xffffffffu));
	return H::IsSealed(p, q) ? H::PacketDwords + p[H::SpanWord] : 0;
}
static bool EsGancho(const uint32_t* p) { return p[0] == H::Header && p[1] == H::Magic0 && p[2] == H::Magic1; }

struct Dcb {
	std::vector<uint32_t> w;
	bool                  copiable_esperada = true; // todos los 0x63 dentro de un anuncio sellado
};

static void Genera(std::mt19937_64& r, Dcb& d) {
	d.w.clear(), d.copiable_esperada = true;
	const int n = 40 + static_cast<int>(r() % 200);
	for (int i = 0; i < n; ++i) {
		const uint32_t k = static_cast<uint32_t>(r() % 100);
		if (k < 45) { // draw (DRAW_INDEX_AUTO)
			d.w.insert(d.w.end(), {Pm4(3, 0x2d), 3, 2});
		} else if (k < 70) { // estado
			d.w.insert(d.w.end(), {Pm4(3, 0x69), static_cast<uint32_t>(r() % 300), static_cast<uint32_t>(r())});
		} else if (k < 75) { // dispatch del juego
			d.w.insert(d.w.end(), {Pm4(5, 0x15), 4, 1, 1, 0x41});
		} else if (k < 78) { // paquete con efectos (EVENT_WRITE)
			d.w.insert(d.w.end(), {Pm4(2, 0x46), 0x14});
		} else if (k < 79) { // un 0x63 suelto del juego (no copiable)
			d.w.insert(d.w.end(), {Pm4(4, 0x63), 0x1000, 0, 2}), d.copiable_esperada = false;
		} else { // anuncio del gancho + paquetes del juego
			const size_t at = d.w.size();
			d.w.resize(at + H::PacketDwords);
			d.w.insert(d.w.end(), {Pm4(4, 0x63), 0x2000, 0, 8});
			d.w.push_back(Pm4(14, 0x76)), d.w.push_back(0x240u);
			for (int j = 0; j < 12; ++j) d.w.push_back(static_cast<uint32_t>(r()));
			d.w.insert(d.w.end(), {Pm4(5, 0x15), 3, 1, 1, 0x41});
			const uint32_t span = static_cast<uint32_t>(d.w.size() - at - H::PacketDwords);
			uint32_t* p = d.w.data() + at;
			p[0] = H::Header, p[1] = H::Magic0, p[2] = H::Magic1;
			const uint32_t sello = static_cast<uint32_t>(r() % 50);
			if (sello == 0) { // sin sellar (el gancho lo rechazo): span 0; el 0x63 del juego queda
				p[H::SpanWord] = 0, d.copiable_esperada = false;
			} else {
				p[H::SpanWord] = span;
				const uint64_t h = H::SpanHash(p + H::PacketDwords, span);
				p[H::HashWord] = static_cast<uint32_t>(h), p[H::HashWord + 1] = static_cast<uint32_t>(h >> 32u);
				if (sello == 1) p[H::HashWord] ^= 1u, d.copiable_esperada = false; // reescrito despues: el sello no vale
			}
		}
	}
}

struct FotoS { bool grabada = false; uint64_t seg = 0; };

struct Res { uint64_t draws = 0, marcadas = 0, violaciones = 0, lee63 = 0, copiables = 0, copia_mal = 0, segs = 0; };

// La pasada (hilo Kyty.Foto) sobre `cmds` (la copia o la original): fotos por desplazamiento.
static void Pasada(const uint32_t* cmds, size_t n, std::vector<FotoS>& fotos, std::mt19937_64& r, const Control& c, Res& res,
                   uint64_t& tramo_sig, bool en_copia) {
	bool     abierto = false;
	uint32_t en_tramo = 0;
	uint64_t tramo    = 0;
	const auto cierra = [&] { abierto = false, en_tramo = 0; };
	for (size_t at = 0; at < n;) {
		const uint32_t* p   = cmds + at;
		const uint32_t  op  = (p[0] >> 8u) & 0xffu;
		const uint32_t  len = ((p[0] >> 16u) & 0x3fffu) + 2u;
		// FotoMtPasadaCorta
		if (op == 0x10u && EsGancho(p)) {
			if (!c.sin_corte) cierra();
		} else if (op != 0x2du && op != 0x15u && C::PaqueteCorta(op, false)) {
			cierra();
		}
		if (op == 0x63u && en_copia) ++res.lee63;
		if (op == 0x10u && EsGancho(p)) { // rama del gancho en la pasada
			uint32_t adv = H::PacketDwords;
			if (!c.sin_saltar) adv = std::max(adv, Opaco(p, n - at));
			at += adv;
			continue;
		}
		if (op == 0x2du) { // draw
			FotoS& f = fotos[at];
			if (r() % 20 == 0) { f.grabada = false, cierra(); } // T no la graba: parte
			else {
				if (!abierto) abierto = true, tramo = tramo_sig++, en_tramo = 0;
				f.grabada = true, f.seg = tramo;
				if (++en_tramo == 48) cierra();
			}
		} else if (op == 0x15u) {
			if (!c.sin_dispatch) cierra();
		}
		at += len;
	}
}

// La serie (hilo de render) sobre la original: oraculo por eventos.
static void Serie(const Dcb& d, const std::vector<FotoS>& fotos, bool con_fotos, std::mt19937_64& r, Res& res, E::Hilo& h) {
	// por segmento: evento de su ejecucion y ultimo evento con efecto visto
	struct Ev { uint64_t efecto_desde_ejecucion = 0; };
	uint64_t ultimo_efecto = 0, ev = 0;
	std::vector<std::pair<uint64_t, uint64_t>> ejec; // (seg, evento de ejecucion)
	const auto evento_ejec = [&](uint64_t seg) -> uint64_t {
		for (auto it = ejec.rbegin(); it != ejec.rend(); ++it) if (it->first == seg) return it->second;
		return ~0ull;
	};
	const uint32_t* w = d.w.data();
	const size_t    n = d.w.size();
	for (size_t at = 0; at < n;) {
		const uint32_t* p   = w + at;
		const uint32_t  op  = (p[0] >> 8u) & 0xffu;
		const uint32_t  len = ((p[0] >> 16u) & 0x3fffu) + 2u;
		E::Anota(h);
		++ev;
		if (op == 0x10u && EsGancho(p)) {
			uint32_t adv = H::PacketDwords;
			if (H::IsSealed(p, static_cast<uint32_t>(n - at)) && r() % 64 != 0) adv += p[H::SpanWord]; // la copia la hace la serie
			ultimo_efecto = ev; // la copia (o los paquetes del juego que siguen) va AQUI en el primario
			E::Gancho(h);
			at += adv;
			continue;
		}
		if (op == 0x2du) {
			++res.draws;
			const FotoS& f = fotos[at];
			const bool ini = E::Paso(p, true, con_fotos, con_fotos && f.grabada, f.seg, h);
			if (ini) ejec.emplace_back(f.seg, ev), ++res.segs;
			if (h.marcada) {
				++res.marcadas;
				const uint64_t e0 = evento_ejec(f.seg);
				if (e0 == ~0ull || ultimo_efecto > e0) ++res.violaciones; // algo con efecto entre su ejecucion y esta draw
			}
		} else if (op == 0x15u) {
			(void)E::Paso(p, false, false, false, 0, h);
			ultimo_efecto = ev;
		} else if (C::PaqueteCorta(op, false)) {
			ultimo_efecto = ev;
		}
		at += len;
	}
	E::Anota(h);
}

static int Corre(uint64_t dcbs, uint64_t semilla, const Control& c, Res& res, uint64_t& gancho_seg) {
	std::mt19937_64 r(semilla);
	Dcb             d;
	R::Copia        copia;
	E::Hilo         h;
	uint64_t        tramo_sig = 0;
	std::vector<FotoS> fotos;
	for (uint64_t k = 0; k < dcbs; ++k) {
		Genera(r, d);
		const bool ok = copia.Toma(d.w.data(), d.w.size(), c.sin_opaco ? nullptr : &Opaco);
		if (ok != d.copiable_esperada) ++res.copia_mal;
		if (ok) ++res.copiables;
		fotos.assign(d.w.size(), FotoS {});
		const uint32_t* src = ok ? copia.datos.data() : d.w.data();
		Pasada(src, d.w.size(), fotos, r, c, res, tramo_sig, ok);
		Serie(d, fotos, true, r, res, h);
	}
	gancho_seg = h.c.gancho_seg;
	return 0;
}

// Con hilos (TSan): la pasada en otro hilo sobre la copia, publica por DCB (release/acquire); la serie espera.
static void CorreHilos(uint64_t dcbs, uint64_t semilla, Res& res) {
	std::mt19937_64 rg(semilla);
	std::vector<Dcb> ds(dcbs);
	for (auto& d: ds) Genera(rg, d);
	std::vector<std::vector<FotoS>> fotos(dcbs);
	std::vector<R::Copia> copias(dcbs);
	std::atomic<uint64_t> listas {0};
	Res rp;
	std::thread t([&] {
		std::mt19937_64 r(semilla ^ 0x55);
		uint64_t ts = 0;
		for (uint64_t k = 0; k < dcbs; ++k) {
			const bool ok = copias[k].Toma(ds[k].w.data(), ds[k].w.size(), &Opaco);
			fotos[k].assign(ds[k].w.size(), FotoS {});
			Pasada(ok ? copias[k].datos.data() : ds[k].w.data(), ds[k].w.size(), fotos[k], r, Control {}, rp, ts, ok);
			listas.store(k + 1, std::memory_order_release);
		}
	});
	std::mt19937_64 r(semilla ^ 0xaa);
	E::Hilo h;
	for (uint64_t k = 0; k < dcbs; ++k) {
		while (listas.load(std::memory_order_acquire) <= k) std::this_thread::yield();
		Serie(ds[k], fotos[k], true, r, res, h);
	}
	t.join();
	res.lee63 += rp.lee63;
	res.violaciones += h.c.gancho_seg;
}

int main(int argc, char** argv) {
	if (argc > 1 && std::strcmp(argv[1], "hilos") == 0) {
		const uint64_t n = argc > 2 ? std::strtoull(argv[2], nullptr, 10) : 20000, rep = argc > 3 ? std::strtoull(argv[3], nullptr, 10) : 3;
		bool ok = true;
		for (uint64_t s = 0; s < rep; ++s) {
			Res res;
			CorreHilos(n, 1000 + s, res);
			std::printf("hilos semilla %llu: draws %llu, marcadas %llu, violaciones %llu, lee63 %llu\n", (unsigned long long)s,
			            (unsigned long long)res.draws, (unsigned long long)res.marcadas, (unsigned long long)res.violaciones, (unsigned long long)res.lee63);
			ok = ok && res.violaciones == 0 && res.lee63 == 0 && res.marcadas > 0;
		}
		std::printf(ok ? "OK\n" : "FALLO\n");
		return ok ? 0 : 1;
	}
	const uint64_t n = argc > 1 ? std::strtoull(argv[1], nullptr, 10) : 100000, rep = argc > 2 ? std::strtoull(argv[2], nullptr, 10) : 3;
	bool ok = true;
	for (uint64_t s = 0; s < rep; ++s) {
		Res res;
		uint64_t gs = 0;
		Corre(n, 7 + s, Control {}, res, gs);
		std::printf("semilla %llu: DCB %llu (copiables %llu, copia mal %llu), draws %llu, marcadas %llu (%.1f %%), segmentos %llu, "
		            "violaciones %llu, gancho_seg %llu, lee63 %llu\n", (unsigned long long)s, (unsigned long long)n, (unsigned long long)res.copiables,
		            (unsigned long long)res.copia_mal, (unsigned long long)res.draws, (unsigned long long)res.marcadas,
		            100.0 * (double)res.marcadas / (double)std::max<uint64_t>(res.draws, 1), (unsigned long long)res.segs,
		            (unsigned long long)res.violaciones, (unsigned long long)gs, (unsigned long long)res.lee63);
		ok = ok && res.violaciones == 0 && gs == 0 && res.lee63 == 0 && res.copia_mal == 0 && res.marcadas > res.draws / 2;
	}
	// Controles
	const uint64_t nc = std::min<uint64_t>(n, 20000);
	struct { const char* nombre; Control c; } ctl[] = {
	    {"1 salta el tramo sin cortar", {true, false, false, false}},
	    {"2 Toma sin opaco", {false, true, false, false}},
	    {"3 la pasada no salta el tramo", {false, false, true, false}},
	    {"4 sin corte en dispatch (gancho sin cortar)", {true, false, true, true}},
	};
	for (auto& k: ctl) {
		Res res;
		uint64_t gs = 0;
		Corre(nc, 99, k.c, res, gs);
		const bool det = res.violaciones != 0 || res.copia_mal != 0 || res.lee63 != 0;
		std::printf("control %s: violaciones %llu (gancho_seg %llu), copia mal %llu, lee63 %llu -> %s\n", k.nombre,
		            (unsigned long long)res.violaciones, (unsigned long long)gs, (unsigned long long)res.copia_mal, (unsigned long long)res.lee63,
		            det ? "detectado" : "NO detectado");
		ok = ok && det;
	}
	std::printf(ok ? "OK\n" : "FALLO\n");
	return ok ? 0 : 1;
}
