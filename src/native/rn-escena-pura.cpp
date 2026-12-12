// (escena-pura, 12-09) ESCENARIO desde los DATOS del juego: el pase G-buffer de las listas de geometria (RenderGBuffer).
// Mismo metodo que rn-sombras-puras.cpp. FASE 1 = LECTURA: cuenta lo que podria ir a nativo y por que no, saca los
// programas (VS/PS) mas repetidos con su codigo (para traducirlos a GLSL exacto con llvm-mc gfx1013) y los destinos
// (MRT + profundidad + estado de profundidad). La imagen no cambia: el juego emite todo como siempre.
//
// KYTY_ESCENA_PURA: 0 (por defecto) = nada, ningun gancho. 1 = LECTURA. 2 = DIBUJO NATIVO de la lista 5 (pase 2): los pares
// VS/PS traducidos (tools/rn/escena/gen.py -> rn-escena-pura-tablas.h, shaders gpu_escena_*) se graban en Vulkan propio en el
// hilo del juego y el emulador NO traduce su PM4 (tramo de rn-envio); lo demas lo traduce como siempre. Ver "DIBUJO NATIVO".
// KYTY_ESCENA_PURA_VERIFICAR=N (desarrollo, APAGADO): 1 de cada N pases el emulador dibuja TAMBIEN lo nativo despues y se
// comparan 64 pixeles de cada destino del G-buffer (nativo contra emulador): linea "[escena-pura] VERIFICAR".
//
// GHIDRA (eboot 01.007.000, proyecto ds):
//  0xa05430 RenderGBuffer (llamado desde 0xa090e0 en 0xa097d8 / 0xa09835 / 0xa0984e):
//    ScopeBegin 0x999220(.., 6, "GBuffer"); SetRenderTargets 0x912080(ctx, params[7]+0xc58..+0xca0: 10 qwords);
//    ctx+0x1d8/+0x1e8/+0x1f8 = 3 bloques de rasterizado (de *(0x2f0a5f8)+0x128+k*0x40 si params[0xd]+0xcef == 1, si no
//    +0x188/+0x198/+0x1a8, o +0x168 los tres si params[0xd]+0xd86); SetDepthStencil 0x911ab0(ctx, *(0x2f0a5f8)+0x298, 0x40);
//    rc[0x27] = 3 -> 0xab57d0(ren, cont, rc, 6, -1); rc[0x27] = 2 -> 0xab57d0(ren, cont, rc, 5, -1); VirtualGeo 0xa57af0 x2;
//    particulas 0xa9c7d0; XPR 0xab6080(.., 0x2b) (la mayoria de los ~5.500 draws: argumentos de la GPU, fase aparte);
//    0x913e80(ctx, params[7]+0x1a0) y firma 0x912890(ctx, 2, params[0x24]+0x2c0).
//  0x912080: param_2[0..7] = objetos de RT de color (registros desde +0xdc; +0x15c si param_2[9] & 1), solo si
//    (obj+0x62 | 2) == 3; param_2[8] = profundidad (pares {registro, valor} en +0x1dc, como en las sombras).
//  0xab57d0 / 0xa84de0: igual que en las sombras (rn-sombras-puras.cpp): programa = mat+0x78+rc[0x27]*0x38 ([0] VS,
//    +0x20 PS), entrada de 0x20 B en cont+0x178+lista*0x28. Aqui el pase es 3 (lista 6) y 2 (lista 5).
//
// GANCHO (chained): entrada de 0xab57d0. Si sus bytes son los originales, trampolin propio (12 bytes, como sombras-puras);
// si ya hay un "movabs rax, X; jmp rax" (gancho de sombras-puras puesto antes), se encadena: el original es X. Solo mira
// las llamadas (lista 6, pase 3) y (lista 5, pase 2) con cascada -1; todo lo demas pasa tal cual.
#include "common/guardedCopy.h"
#include "local/ab-interruptores.h"
#include "kernel/memory.h"
#include "local/mallas-puras.h"
#include "local/piel-sombras.h"
#include "native/piel-pura-hecho.h"
#include "native/rn/rn-cola-fuentes.h"
#include "native/rn/rn-envio.h"
#include "native/rn/rn-escena-pura-tablas.h"
#include "native/rn/rn-escena-pura.h"
#include "native/rn/rn-sombras.h"

#include <algorithm>
#include <atomic>
#include <chrono>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <condition_variable>
#include <deque>
#include <memory>
#include <mutex>
#include <thread>
#include <unordered_map>
#include <unordered_set>
#include <vector>

#if defined(_WIN32)
#include <windows.h>
#endif

#ifndef KYTY_SYSV_ABI
#define KYTY_SYSV_ABI __attribute__((sysv_abi))
#endif

namespace EscenaPura {
namespace {

constexpr uint64_t kEb      = 0x900000000ull;
constexpr uint64_t kLista   = 0xab57d0;
constexpr uint8_t  kListaCod[32] = {0x55, 0x48, 0x89, 0xe5, 0x41, 0x57, 0x41, 0x56, 0x41, 0x55, 0x41, 0x54, 0x53, 0x48, 0x81, 0xec,
                                    0x28, 0x07, 0x00, 0x00, 0x48, 0x8b, 0x05, 0xd5, 0xca, 0xc1, 0x01, 0x44, 0x89, 0x85, 0xdc, 0xf8};
constexpr size_t   kListaMov = 12;
constexpr uint64_t kGlob     = 0x2f0a5f8; // _DAT_02f0a5f8 (estado de profundidad en +0x298)
constexpr uint64_t M48       = 0xffffffffffffull;

using OriginalLista = uint64_t(KYTY_SYSV_ABI*)(uint64_t, uint64_t, int64_t*, int32_t, int32_t);
OriginalLista g_original = nullptr;
int           g_modo     = 0;
bool          g_l6       = false; // (KYTY_ESCENA_PURA_L6=1 con =2: la lista 6 (pase 3) por el MISMO camino que la 5; cuentas juntas)

// (coste) Estructuras de CPU del juego (item/obj/mesh/mat...): copia protegida directa (rep movsb, sin ticket ni contador
// compartido); solo si una pagina no se deja leer, la lectura completa. Los datos de las tablas (Describir) van por LeeG.
bool LeeN(void* out, uint64_t addr, uint64_t n) {
	if (addr == 0) return false;
	if (Common::GuardedCopy(out, reinterpret_cast<const void*>(addr), n) == 0) return true;
	return Libs::LibKernel::Memory::NativeGuardedRead(out, reinterpret_cast<const void*>(addr), n);
}
template <class T>
bool Lee(T& out, uint64_t addr) {
	return LeeN(&out, addr, sizeof(T));
}
thread_local uint32_t t_lect_g = 0; // (12-10m) LeeG de la entrada en curso (para el log)
uint64_t AhoraNs() {
	return static_cast<uint64_t>(std::chrono::duration_cast<std::chrono::nanoseconds>(std::chrono::steady_clock::now().time_since_epoch()).count());
}
// (12-12 escena-gd) DESGLOSE de las lecturas del ancla (hilo de render, AnclaPrep): t_ancla marca que la lectura es del
// ancla; t_fila, que es una fila de instancia (V# con fila: la unica que podria venir de la GPU; va SIEMPRE por el camino de
// siempre). Con KYTY_ESCENA_GD=1 (t_rap) las tablas del material (punteros, escalares, V#, T#/S#: las escribe la CPU del
// juego) van primero DIRECTAS por las paginas del juego (Common::GuardedCopy, sin la puerta de NativeGuardedAccess ni el
// billete de raiz11); si alguna pagina no se deja leer, ENTERA por NativeGuardedRead (mismo resultado que hoy). Es el mismo
// arreglo que bajo el ancla de sombras (KYTY_SOMBRAS_LECTURA, 62a15a793).
// g_lg[sitio][camino]: sitio 0 tablas, 1 filas; camino 0 directa, 1 NativeGuardedRead. g_lg_ns: ns del camino de siempre.
thread_local bool     t_ancla = false, t_fila = false, t_rap = false;
std::atomic<uint64_t> g_lg[2][2] {}, g_lg_ns[2] {};
bool LeeG(void* out, uint64_t addr, uint64_t n) {
	++t_lect_g;
	if (addr == 0) return false;
	if (!t_ancla) return Libs::LibKernel::Memory::NativeGuardedRead(out, reinterpret_cast<const void*>(addr), n);
	const int si = t_fila ? 1 : 0;
	if (t_rap && si == 0 && Common::GuardedCopy(out, reinterpret_cast<const void*>(addr), n) == 0) {
		g_lg[0][0].fetch_add(1, std::memory_order_relaxed);
		return true;
	}
	const uint64_t t0 = AhoraNs();
	const bool     r  = Libs::LibKernel::Memory::NativeGuardedRead(out, reinterpret_cast<const void*>(addr), n);
	g_lg[si][1].fetch_add(1, std::memory_order_relaxed);
	g_lg_ns[si].fetch_add(AhoraNs() - t0, std::memory_order_relaxed);
	return r;
}

// ---- motivos por los que una entrada NO podria ir al primer grupo nativo (estatica, sin piel, sin teselado, cargada) ----
enum Motivo : uint32_t { MPiel, MTeselado, MAnimada, MCarga, MPrograma, MOtro, MotivosN };
constexpr const char* kMotivo[MotivosN] = {"piel", "teselado", "animada", "carga", "programa_ilegible", "otro"};

struct Cuenta {
	std::atomic<uint64_t> pases {0}, entradas {0}, candidatas {0}, ns {0};
	std::atomic<uint64_t> motivo[MotivosN] {};
};
Cuenta g_c[2]; // [0] lista 6 (pase 3), [1] lista 5 (pase 2)

// ---- programas por FNV-1a hasta s_endpgm (el mismo hash que rn-sombras-puras.cpp) ----
bool ProgramHash(uint64_t addr, uint64_t& hash, uint32_t& dw) {
	hash = 0xcbf29ce484222325ull;
	dw   = 0;
	uint32_t buf[256];
	uint32_t base = 0, have = 0;
	for (uint32_t k = 0; k < 4096u; ++k) {
		if (k >= base + have) {
			const uint64_t at = addr + 4ull * k;
			base              = k;
			have              = std::min<uint32_t>(256u, static_cast<uint32_t>((0x1000u - (at & 0xfffu)) / 4u));
			if (have == 0 || !LeeN(buf, at, 4ull * have)) return false;
		}
		const uint32_t w = buf[k - base];
		for (uint32_t b = 0; b < 4; ++b) hash = (hash ^ ((w >> (8u * b)) & 0xffu)) * 0x100000001b3ull;
		if (w == 0xbf810000u) {
			dw = k + 1u;
			return true;
		}
	}
	return false;
}
// La ranura del material -> sce::Agc::Shader ("1234", v0x18) -> codigo en +0x10 [Ghidra 0xa84de0 -> 0x914200 -> 0x1d108a0].
bool Programa(uint64_t ranura, uint64_t& hash, uint32_t& dw, uint64_t& code) {
	hash = 0, dw = 0, code = 0;
	if (ranura == 0) return true; // (sin programa: hash 0)
	constexpr uint32_t N = 1024;
	thread_local uint64_t vistos[N] {}, hs[N] {}, cds[N] {};
	thread_local uint32_t dws[N] {};
	const uint32_t        i = static_cast<uint32_t>(((ranura >> 4u) * 0x9E3779B1u) % N);
	if (vistos[i] == ranura) {
		hash = hs[i], dw = dws[i], code = cds[i];
		return true;
	}
	uint32_t cab[2] {};
	uint64_t sh = 0;
	if (!Lee(cab, ranura) || cab[0] != 0x34333231u) {
		if (!Lee(sh, ranura)) return false;
		sh &= M48;
	} else {
		sh = ranura;
	}
	if (!Lee(cab, sh) || cab[0] != 0x34333231u || cab[1] != 0x18u || !Lee(code, sh + 0x10)) return false;
	code &= M48;
	if (!ProgramHash(code, hash, dw)) return false;
	vistos[i] = ranura, hs[i] = hash, dws[i] = dw, cds[i] = code;
	return true;
}

// Tablas de los mas repetidos: {hash} -> draws; el codigo se copia UNA vez (para el log y la traduccion).
constexpr uint32_t kMaxCod = 2048;
struct Prog {
	std::atomic<uint64_t> h {0};
	std::atomic<uint32_t> dw {0};
	std::atomic<uint64_t> n {0};
	std::atomic<uint32_t> listo {0}; // 0 vacio, 1 copiando, 2 listo, 3 escrito
	uint32_t              w[kMaxCod] {};
	// semanticas del sce::Agc::Shader (shader.h: +0x30 entradas, +0x38 salidas, +0x50 n entradas, +0x56 n salidas; 4 B
	// cada una): el enlace PS <- VS de AgcCreateInterpolantMapping (static-seeds.cpp InterpolantMapping)
	uint32_t ne = 0, ns = 0, se[32] {}, ss[32] {};
};
constexpr uint32_t kProgs = 96; // (12-09: 96, la lista 6 entera -animada y piel- vuelca tambien su codigo)
Prog g_vs[kProgs], g_ps[kProgs];
struct Par {
	std::atomic<uint64_t> k {0}; // (vs ^ rotl(ps)) | 1
	std::atomic<uint64_t> vs {0}, ps {0}, n {0}, bits {0};
};
Par g_par[64];
std::atomic<uint64_t> g_par_fuera {0}, g_prog_fuera {0};
std::atomic<bool> g_faltan {false};
// (12-10k) 'textura' desglosado: 0 dimension no 2D, 1 T#/S# no sano, 2 recien pedida, 3 pedida sin resolver, 4 no se puede, 5 tabla llena, 6 lectura del T#/S#
std::atomic<uint64_t> g_tex_por[8] {}; // (12-10g) DIBUJO: hay pares sin traducir apuntados (Informe los vuelca)
// (lista 6) pares de TODAS sus entradas, con su clase: la 6 es casi entera animada/piel, y gen.py necesita su codigo
// aunque no sea candidata (el DIBUJO nativo de la 6 usa el mismo camino que la 5: Anotar decide entrada por entrada).
enum Clase6 : uint32_t { C6Estatica = 0, C6Piel, C6Animada, C6Teselado, C6N };
constexpr const char* kClase6 = "epat";
struct Par6 {
	std::atomic<uint64_t> k {0};
	std::atomic<uint64_t> vs {0}, ps {0}, bits {0}, n[C6N] {};
};
Par6 g_par6[64];
std::atomic<uint64_t> g_par6_fuera {0};
void NotaPar6(uint64_t vs, uint64_t ps, uint32_t bits, uint32_t c) {
	const uint64_t k = (vs ^ ((ps << 17u) | (ps >> 47u))) | 1u;
	for (Par6& p: g_par6) {
		uint64_t cur = p.k.load(std::memory_order_relaxed);
		if (cur == 0 && p.k.compare_exchange_strong(cur, k)) p.vs.store(vs), p.ps.store(ps), p.bits.store(bits), cur = k;
		if (cur == k) {
			p.n[c].fetch_add(1, std::memory_order_relaxed);
			return;
		}
	}
	g_par6_fuera.fetch_add(1, std::memory_order_relaxed);
}


void Semanticas(Prog* p, uint64_t ranura) {
	uint32_t cab[2] {};
	uint64_t sh = 0, pe = 0, pss = 0;
	uint32_t ne = 0;
	uint16_t ns = 0;
	if (ranura == 0 || !Lee(cab, ranura)) return;
	if (cab[0] != 0x34333231u) {
		if (!Lee(sh, ranura)) return;
		sh &= M48;
	} else {
		sh = ranura;
	}
	if (!Lee(pe, sh + 0x30) || !Lee(pss, sh + 0x38) || !Lee(ne, sh + 0x50) || !Lee(ns, sh + 0x56)) return;
	ne = std::min<uint32_t>(ne, 32u), ns = std::min<uint16_t>(ns, 32u);
	if ((ne != 0 && !LeeN(p->se, pe & M48, 4ull * ne)) || (ns != 0 && !LeeN(p->ss, pss & M48, 4ull * ns))) return;
	p->ne = ne, p->ns = ns;
}

void NotaProg(Prog* t, uint64_t h, uint32_t dw, uint64_t code, uint64_t ranura = 0) {
	for (Prog* p = t; p != t + kProgs; ++p) {
		uint64_t cur = p->h.load(std::memory_order_relaxed);
		if (cur == 0 && p->h.compare_exchange_strong(cur, h)) {
			p->dw.store(dw, std::memory_order_relaxed), cur = h;
			uint32_t z = 0;
			if (dw != 0 && dw <= kMaxCod && p->listo.compare_exchange_strong(z, 1u)) {
				Semanticas(p, ranura);
				p->listo.store(LeeN(p->w, code, 4ull * dw) ? 2u : 0u, std::memory_order_release);
			}
		}
		if (cur == h) {
			p->n.fetch_add(1, std::memory_order_relaxed);
			return;
		}
	}
	g_prog_fuera.fetch_add(1, std::memory_order_relaxed);
}
void NotaPar(uint64_t vs, uint64_t ps, uint32_t bits) {
	const uint64_t k = (vs ^ ((ps << 17u) | (ps >> 47u))) | 1u;
	for (Par& p: g_par) {
		uint64_t cur = p.k.load(std::memory_order_relaxed);
		if (cur == 0 && p.k.compare_exchange_strong(cur, k)) {
			p.vs.store(vs), p.ps.store(ps), p.bits.store(bits), cur = k;
		}
		if (cur == k) {
			p.n.fetch_add(1, std::memory_order_relaxed);
			return;
		}
	}
	g_par_fuera.fetch_add(1, std::memory_order_relaxed);
}

// ---- destinos (una vez por partida y cada informe): MRT de params[7]+0xc58, profundidad y su estado ----
std::mutex g_dmx;
char       g_destinos[4096] {};
std::atomic<uint64_t> g_destinos_pase {0};

void LeerDestinos(const int64_t* rc) {
	std::lock_guard lk(g_dmx);
	uint64_t t[10] {};
	if (!LeeN(t, static_cast<uint64_t>(rc[7]) + 0xc58, sizeof(t))) return;
	size_t      at  = 0;
	const auto  put = [&](const char* f, auto... a) {
        if (at < sizeof(g_destinos)) at += static_cast<size_t>(std::snprintf(g_destinos + at, sizeof(g_destinos) - at, f, a...));
	};
	const uint32_t off = (t[9] & 1u) != 0 ? 0x15cu : 0xdcu;
	put("flags %llx;", static_cast<unsigned long long>(t[9]));
	for (uint32_t i = 0; i < 8; ++i) {
		uint8_t b62 = 0;
		if (t[i] == 0 || !Lee(b62, t[i] + 0x62) || (b62 | 2u) != 3u) continue;
		uint32_t r[34] {}; // (pares {registro, valor}: hasta 0x11 por RT, 0x912080)
		if (!LeeN(r, t[i] + off, sizeof(r))) continue;
		put(" RT%u:", i);
		for (uint32_t k = 0; k < 17; ++k)
			if (r[2 * k] != 0) put(" %x=%08x", r[2 * k] & 0xffffu, r[2 * k + 1]);
	}
	if (t[8] != 0) {
		uint32_t r[34] {};
		if (LeeN(r, t[8] + 0x1dc, sizeof(r))) {
			put(" PROF:");
			for (uint32_t k = 0; k < 17; ++k)
				if (r[2 * k] != 0) put(" %x=%08x", r[2 * k] & 0xffffu, r[2 * k + 1]);
		}
	}
	uint64_t glob = 0;
	uint32_t ds[8] {};
	if (Lee(glob, kEb + kGlob) && LeeN(ds, glob + 0x298, sizeof(ds)))
		put(" | estado prof (*(0x2f0a5f8)+0x298, ref 0x40): %08x %08x %08x %08x %08x %08x %08x %08x", ds[0], ds[1], ds[2], ds[3], ds[4], ds[5],
		    ds[6], ds[7]);
}

void Informe() {
	for (int l = 0; l < 2; ++l) {
		const Cuenta& q = g_c[l];
		const double  L = q.pases.load() == 0 ? 1.0 : static_cast<double>(q.pases.load());
		char          mot[400];
		size_t        at = 0;
		for (uint32_t m = 0; m < MotivosN && at < sizeof(mot); ++m)
			at += static_cast<size_t>(std::snprintf(mot + at, sizeof(mot) - at, " %s %.1f", kMotivo[m], static_cast<double>(q.motivo[m].load()) / L));
		std::printf("[escena-pura] LECTURA lista %d (pase %d) pases %llu | draws por pase %.1f: CANDIDATOS a nativo (estatica, sin piel ni "
		            "teselado, cargada) %.1f, al juego por motivo:%s | ms del gancho por pase %.3f\n",
		            l == 0 ? 6 : 5, l == 0 ? 3 : 2, static_cast<unsigned long long>(q.pases.load()), static_cast<double>(q.entradas.load()) / L,
		            static_cast<double>(q.candidatas.load()) / L, mot, static_cast<double>(q.ns.load()) / 1e6 / L);
	}
	// pares VS/PS de los candidatos, ordenados
	struct P { uint64_t vs, ps, n, bits; };
	P      ps[64];
	uint32_t np = 0;
	for (const Par& p: g_par)
		if (p.k.load() != 0) ps[np++] = {p.vs.load(), p.ps.load(), p.n.load(), p.bits.load()};
	std::sort(ps, ps + np, [](const P& a, const P& b) { return a.n > b.n; });
	char   s[2048];
	size_t at = 0;
	for (uint32_t i = 0; i < np && i < 24 && at < sizeof(s) - 64; ++i)
		at += static_cast<size_t>(std::snprintf(s + at, sizeof(s) - at, " %016llx/%016llx(b%03llx)=%llu", static_cast<unsigned long long>(ps[i].vs),
		                                        static_cast<unsigned long long>(ps[i].ps), static_cast<unsigned long long>(ps[i].bits),
		                                        static_cast<unsigned long long>(ps[i].n)));
	std::printf("[escena-pura] pares VS/PS de los CANDIDATOS (acumulado, mas repetidos; b = bits de mat+0x3f4): %s | fuera de tabla %llu\n",
	            at == 0 ? "ninguno" : s, static_cast<unsigned long long>(g_par_fuera.load()));
	{ // (lista 6, todas sus entradas: n = e estatica / p piel / a animada / t teselado; mismo formato que la 5 + clases)
		struct Q { uint64_t vs, ps, bits, n[C6N], t; };
		Q        q6[64];
		uint32_t n6 = 0;
		for (const Par6& p: g_par6) {
			if (p.k.load() == 0) continue;
			Q& q = q6[n6++];
			q    = {p.vs.load(), p.ps.load(), p.bits.load(), {}, 0};
			for (uint32_t c = 0; c < C6N; ++c) q.n[c] = p.n[c].load(), q.t += q.n[c];
		}
		std::sort(q6, q6 + n6, [](const Q& x, const Q& y) { return x.t > y.t; });
		char   s6[4096];
		size_t a6 = 0;
		for (uint32_t i = 0; i < n6 && i < 48 && a6 < sizeof(s6) - 128; ++i) {
			a6 += static_cast<size_t>(std::snprintf(s6 + a6, sizeof(s6) - a6, " %016llx/%016llx(b%03llx)=%llu[", static_cast<unsigned long long>(q6[i].vs),
			                                        static_cast<unsigned long long>(q6[i].ps), static_cast<unsigned long long>(q6[i].bits),
			                                        static_cast<unsigned long long>(q6[i].t)));
			for (uint32_t c = 0; c < C6N; ++c)
				if (q6[i].n[c] != 0) a6 += static_cast<size_t>(std::snprintf(s6 + a6, sizeof(s6) - a6, "%c%llu", kClase6[c], static_cast<unsigned long long>(q6[i].n[c])));
			a6 += static_cast<size_t>(std::snprintf(s6 + a6, sizeof(s6) - a6, "]"));
		}
		std::printf("[escena-pura] pares VS/PS de la LISTA 6 (acumulado, todas las entradas; [e estatica p piel a animada t teselado]): %s | fuera de tabla %llu\n",
		            n6 == 0 ? "ninguno" : s6, static_cast<unsigned long long>(g_par6_fuera.load()));
	}
	for (int e = 0; e < 2; ++e) {
		Prog* t = e == 0 ? g_vs : g_ps;
		for (uint32_t q = 0; q < kProgs; ++q) {
			uint32_t dos = 2;
			if (!t[q].listo.compare_exchange_strong(dos, 3u, std::memory_order_acquire)) continue;
			const uint32_t n = t[q].dw.load();
			std::printf("[escena-pura] %s codigo %016llx (%u dwords):", e == 0 ? "VS" : "PS", static_cast<unsigned long long>(t[q].h.load()), n);
			for (uint32_t j = 0; j < n && j < kMaxCod; ++j) std::printf(" %08x", t[q].w[j]);
			std::printf("\n");
			std::printf("[escena-pura] %s semanticas %016llx entradas %u:", e == 0 ? "VS" : "PS", static_cast<unsigned long long>(t[q].h.load()), t[q].ne);
			for (uint32_t j = 0; j < t[q].ne; ++j) std::printf(" %08x", t[q].se[j]);
			std::printf(" | salidas %u:", t[q].ns);
			for (uint32_t j = 0; j < t[q].ns; ++j) std::printf(" %08x", t[q].ss[j]);
			std::printf("\n");
		}
	}
	{
		std::lock_guard lk(g_dmx);
		std::printf("[escena-pura] destinos del G-buffer (0x912080, params[7]+0xc58; registros CB_COLORn_* / DB_*): %s\n",
		            g_destinos[0] != 0 ? g_destinos : "sin leer");
	}
	std::fflush(stdout);
}

// Una entrada de 0x20 B: candidata o motivo. Solo lecturas de la RAM del juego.
void Clasificar(Cuenta& k, uint64_t e, int32_t pase, bool l6) {
	const auto mal = [&](Motivo m) { k.motivo[m].fetch_add(1, std::memory_order_relaxed); };
	uint64_t   item = 0, it[6] {};
	int32_t    sub_i = 0;
	uint32_t   flags = 0;
	if (!Lee(item, e + 8) || !LeeN(it, item, sizeof(it)) || !Lee(sub_i, e + 0x14) || !Lee(flags, e + 0x18)) return mal(MOtro);
	const uint64_t obj = it[0], mesh = it[2];
	uint64_t       mat = 0, mflags = 0, subs = 0;
	if (!Lee(mat, obj + 0x20) || !Lee(mflags, mesh + 0x198) || !Lee(subs, mesh + 0x130)) return mal(MOtro);
	Motivo   no  = MotivosN; // (MotivosN = candidata)
	uint32_t c6  = C6Estatica;
	uint64_t anim = 0;
	if ((mflags & 0x10u) != 0) no = MPiel, c6 = C6Piel;            // (0xabc100 -> 0x9a15a0)
	else if ((flags & 8u) != 0) no = MTeselado, c6 = C6Teselado;   // (0xaba900 -> 0xa2a150)
	else if (sub_i < 0 || !Lee(anim, subs + static_cast<uint64_t>(sub_i) * 0x48 + 0x38)) return mal(MOtro);
	else if (anim != 0) {
		uint32_t st[2] {};
		if (!LeeN(st, anim + 0x1c, 8)) return mal(MOtro);
		if ((st[0] | st[1]) != 0) no = MAnimada, c6 = C6Animada; // (vertices por fotograma: 0x9f80a0)
	}
	if (no != MotivosN && !l6) return mal(no);
	const uint64_t prog = mat + 0x78 + static_cast<uint64_t>(static_cast<uint32_t>(pase)) * 0x38;
	uint64_t       vs = 0, ps = 0, vh = 0, ph = 0, vc = 0, pc = 0;
	uint32_t       vdw = 0, pdw = 0, bits = 0;
	const bool     prog_ok =
	    Lee(vs, prog) && Lee(ps, prog + 0x20) && Programa(vs, vh, vdw, vc) && Programa(ps, ph, pdw, pc) && Lee(bits, mat + 0x3f4);
	if (l6 && prog_ok) { // (codigo y par de toda entrada de la lista 6, candidata o no)
		NotaProg(g_vs, vh, vdw, vc, vs);
		NotaProg(g_ps, ph, pdw, pc, ps);
		NotaPar6(vh, ph, bits & 0x3ffu, c6);
	}
	if (no != MotivosN) return mal(no);
	uint8_t est6c = 0;
	int32_t est68 = 0;
	if (!Lee(est6c, obj + 0x6c) || !Lee(est68, obj + 0x68)) return mal(MOtro);
	if (est6c != 0x0b && est68 == 0) return mal(MCarga);
	if (!prog_ok) return mal(MPrograma);
	k.candidatas.fetch_add(1, std::memory_order_relaxed);
	if (!l6) NotaProg(g_vs, vh, vdw, vc, vs), NotaProg(g_ps, ph, pdw, pc, ps);
	NotaPar(vh, ph, bits & 0x3ffu);
}

// =====================================================================================================================
// DIBUJO NATIVO (KYTY_ESCENA_PURA=2): la lista 5 (pase 2) del G-buffer.
//
// GHIDRA (eboot 01.007.000) de lo que se usa aqui, ademas de lo de arriba:
//  0xab57d0: por entrada: carga (obj+0x6c/0x68, 0x8b13f0), obj+0x6d = 1, obj+0xa3 &= ~2; material = obj+0x20 ->
//    0xa84ee0 (SOLO si cambia respecto a la entrada anterior de ESTA llamada: partir la lista en tramos no pierde nada, cada
//    llamada vuelve a poner el primero); 0xabc4b0(item[2], rc, e+0x14, e+0x18, item[5]); tabla de usuario EMPAQUETADA
//    (0x7f9cf0(popcount(mat+0x3f4) * 8)): por cada bit b de mat+0x3f4, en orden, rc[0x16 + b] -> 0x9819d0 (los dos dwords de
//    usuario = el puntero a la tabla, a todas las etapas); draw 0xaba900 -> 0xac3580 -> 0x914360(ctx, 4, item[4]+0x38 inicio,
//    item[4]+0x3c cuenta; 12-09m: antes al reves) (DrawIndexOffset).
//  0xa84de0 (material): 0x914200 programas (mat+0x78+pase*0x38: [0] VS, [4] PS); CB: mat+0x3e4 == 7 -> bloque global
//    (*(0x2f0a5f8)+0x28/+0x40), mat+0x3d8 == 7 -> 0x9116d0(*(0x2f0a5f8)+0xfc), si no 0x9113a0(ctx, mat+0x4b8): el valor alto
//    de *(u64)(mat+0x4b8) a los 8 registros de DAT_027832d0+k (CB_BLENDk_CONTROL) y *(u32)(mat+0x4c0) al de DAT_02783000;
//    rasterizado 0x911900(ctx, ctx+0x1d8/+0x1e8/+0x1f8 segun mat+0x3e0) (como rn-sombras-puras.cpp Rasterizado).
//  0xa05430 RenderGBuffer: 0x912080(ctx, params[7]+0xc58: 8 RT + profundidad) y 0x911ab0(ctx, *(0x2f0a5f8)+0x298, 0x40):
//    4 pares {registro, valor}: DB_DEPTH_CONTROL, DB_STENCIL_CONTROL, DB_STENCILREFMASK(_BF) con el byte bajo = 0x40
//    (STENCILTESTVAL) y OPVAL = 1 (0x911ab0: (ref & 0xff) + 0x1000000 + (valor & 0xffff00)). Log 20261209-113849-693:
//    0x200 = 0x007007a3 (stencil on, Z on, Z SIN escritura, ZFUNC EQUAL: la profundidad la puso el prepaso), 0x10b =
//    0x00030030 (ZPASS = REPLACE_TEST en las dos caras), mascaras 0xff.
//  Destinos (log): RT0..3 = la MISMA imagen (CB_COLOR_BASE 0x02858e00) capas 0..3 (CB_COLOR_VIEW), R32_UINT (INFO 0x50410:
//    FORMAT 4 COLOR_32, NUMBER_TYPE 4 UINT); RT4 0x02820b00 R16G16 FLOAT (0x40714); RT5 0x027ce000 R16G16B16A16 FLOAT
//    (0x10040730); 1920x1080 (ATTRIB2 0x01dfc437); profundidad DB_Z_READ_BASE 0x027fab00, Z_32_FLOAT + stencil 8.
// =====================================================================================================================

constexpr uint32_t kRefStencil = 0x40; // (0xa05430 -> 0x911ab0(ctx, *(0x2f0a5f8)+0x298, 0x40))
constexpr uint64_t kDatBlend = 0x27832d0, kDatCbB = 0x2783000;     // (0x9113a0)
constexpr uint64_t kDatPar0  = 0x27834f0, kDatPar1 = 0x27834f8, kDatK = 0x237e4e4; // (0x911900)
// (12-10m) VS hasta 8 flujos (enlaces 2..9); PS hasta kMaxFlujosPs = 6 (26..31): 2 + 8 + 16 + 6 = 32 descriptores empujados
constexpr uint32_t kMaxUbo = 128, kMaxFlujos = 8, kMaxFlujosPs = 6, kMaxTex = 16;
constexpr uint64_t kMaxFlujoBytes = uint64_t {16} << 20u;

struct AgcCommandBuffer { // (sce::Agc::CommandBuffer, como demonsSoulsCopy.cpp)
	uint32_t* bottom;
	uint32_t* top;
	uint32_t* cursor_up;
	uint32_t* cursor_down;
	void*     callback;
	void*     user_data;
	uint32_t  reserved_dw;
};

bool g_verif_on = false;
uint32_t g_verif_n = 0;

// (12-11j) KYTY_NATIVO_LIMPIO=1 (con =2), como rn-sombras-puras.cpp: SIN copias propias (ni MallasPuras ni la cola
// 0xabe120: vertices, indices y animadas son los VkBuffer de la cache del emulador -ObtainBuffer- resueltos en el ANCLA,
// hilo de render, en el sitio del tramo del juego) y TODO lo que el juego escribe por draw (filas de instancia, constantes
// de material / PS, V#, T#/S#, rango y base de indices) RELEIDO en el ancla. Lo que no se pueda alli: el segmento entero
// lo traduce el emulador (el juego lo emitio; contado), nunca un hueco.
bool Limpio() {
	static const bool on = [] { const char* v = std::getenv("KYTY_NATIVO_LIMPIO"); return v != nullptr && v[0] == '1'; }();
	return on;
}
// (12-11j) KYTY_NATIVO_LIMPIO_AB=1 + KYTY_CONVAR_AB="base|KYTY_NATIVO_ON=1": en las ventanas sin KYTY_NATIVO_ON=1 el gancho
// deja pasar todo (el emulador traduce la lista 5 como si estuviera apagado). Mismo interruptor que sombras-puras.
bool AbApagado() {
	static const bool ab = [] { const char* v = std::getenv("KYTY_NATIVO_LIMPIO_AB"); return v != nullptr && v[0] == '1'; }();
	if (!ab || !AbInterruptores::g_ready.load(std::memory_order_acquire)) return false;
	static std::atomic<int>* const slot = AbInterruptores::Slot("KYTY_NATIVO_ON");
	return slot->load(std::memory_order_relaxed) == 0;
}

// ---- motivos de "al juego" en el dibujo nativo ----
enum MotivoN : uint32_t {
	NPiel, NTeselado, NAnimada, NCarga, NPrograma, NPar, NBits, NDatos, NCb, NRas, NVsharp, NMalla, NTextura, NIndices,
	NPipeline, NDestino, NEstado, NSinLista, NOtro, NDistinto, MotivosNN
};
constexpr const char* kMotivoN[MotivosNN] = {"piel", "teselado", "animada", "carga", "programa", "par_sin_traducir", "tabla",
                                             "datos", "cb_mezcla", "rasterizado", "V#", "malla", "textura", "indices", "pipeline",
                                             "destino", "estado_prof", "sin_lista", "otro", "verificado_distinto"};
struct CuentaN {
	std::atomic<uint64_t> pases {0}, entradas {0}, nativos {0}, juego {0}, ns {0}, tramos {0}, tramos_mal {0}, sin_cero {0};
	// (coste por fases, ns: lectura del pase, anotar entradas, grabar listas, asociar/registrar)
	std::atomic<uint64_t> f_pase {0}, f_anotar {0}, f_grabar {0}, f_asociar {0};
	std::atomic<uint64_t> an_ns[2] {}, an_n[2] {}; // (12-10h) anotar: ns y entradas [0] al juego [1] nativas
	std::atomic<uint64_t> f_verif {0}, verif_pases {0}; // (12-10) coste de los pases VERIFICAR (desarrollo), aparte
	std::atomic<uint64_t> listas {0}; // (10) listas de Vulkan (una por pase con varias corridas: un segmento por corrida)
	// ("malla" por que: [0] indices, [1] flujo del VS; por MallaNativa::EstadoRango: 0 fuera de bloque, 1 rango mas largo
	// que el bloque, 2 sin VkBuffer aun, 3 fallido/sin presupuesto, 4 liberado en RAM, 5 listo; [6] ranura sin extern/0 B,
	// [7] flujo de mas de kMaxFlujoBytes)
	std::atomic<uint64_t> malla[2][8] {};
	std::atomic<uint64_t> motivo[MotivosNN] {};
	std::atomic<uint64_t> verif_n {0}, verif_px {0}, verif_mal[7] {};
	std::atomic<uint32_t> cb_reg0 {0}, cb_reg1 {0}, cb_val1 {0};
	// (12-10m, coste por draw) lecturas guardadas (LeeG) de las tablas por entrada nativa; fijaciones de malla pedidas /
	// ahorradas (misma malla ya fijada en el pase); grabar desglosado: abrir+vistas, fijo por segmento (barrera, inicio /
	// fin del render, fin del buffer), bucle de draws; draws grabados
	std::atomic<uint64_t> lect_g {0}, lect_n {0}, fij_pedidas {0}, fij_ahorradas {0};
	std::atomic<uint64_t> g_abrir {0}, g_seg {0}, g_draws_ns {0}, g_draws {0}, g_segs {0};
};
CuentaN g_n;
// (verificacion) Lista negra por par: un tramo cuyas muestras nativas salen distintas de las del emulador manda TODOS sus
// pares al juego durante la sesion (nunca un pixel distinto mas de 1 de cada N pases con la verificacion puesta).
std::atomic<uint64_t> g_negra[4] {};
std::atomic<bool>     g_dif_dicho {false};
char                  g_dif_txt[512] {};

// ---- estado del pase (destinos y profundidad) ----
struct Pase {
	EscenaPuraReg::Imagen rt[3], prof; // [0] RT0..3 (capas 0..3), [1] RT4, [2] RT5
	uint64_t              dir[3] {}, dir_prof = 0;
	uint32_t              ancho = 0, alto = 0;
	// profundidad / stencil (VkCompareOp / VkStencilOp)
	uint32_t zfunc = 0, sten_on = 0, sfunc[2] {}, sfail[2] {}, szpass[2] {}, szfail[2] {}, smask = 0xff, swmask = 0xff;
	uint32_t z_on = 0, z_wr = 0;
	uint64_t clave = 0; // (formatos + estado: los pipelines se crean con esto)
};

uint32_t VkStencilOpDe(uint32_t op, bool& ok) {
	switch (op) {
		case 0: return VK_STENCIL_OP_KEEP;
		case 1: return VK_STENCIL_OP_ZERO;
		case 3: return VK_STENCIL_OP_REPLACE; // (REPLACE_TEST: con STENCILTESTVAL = la referencia)
		case 5: return VK_STENCIL_OP_INCREMENT_AND_CLAMP;
		case 6: return VK_STENCIL_OP_DECREMENT_AND_CLAMP;
		case 7: return VK_STENCIL_OP_INVERT;
		case 8: return VK_STENCIL_OP_INCREMENT_AND_WRAP;
		case 9: return VK_STENCIL_OP_DECREMENT_AND_WRAP;
		default: ok = false; return VK_STENCIL_OP_KEEP; // (ONES, REPLACE_OP con OPVAL, AND/OR/XOR...: no hay equivalente aqui)
	}
}

// Primer fallo por destino (una vez por partida): paso (1 area 0, 2 tamanos distintos, 10 RT0..3, 11 RT4, 12 RT5, 13
// profundidad), lo que se buscaba y lo que hay en la cache en esa direccion. Y la cuenta por paso de busqueda.
std::atomic<uint64_t> g_fallo_paso[16] {};
std::atomic<bool>     g_fallo_dicho {false};
char                  g_fallo_txt[640] {};
void Fallo(MotivoN m, uint32_t paso, uint64_t dir, uint32_t w, uint32_t h, const EscenaPuraReg::Imagen* im) {
	(void)m;
	g_fallo_paso[paso & 15u].fetch_add(1, std::memory_order_relaxed);
	if (g_fallo_dicho.exchange(true, std::memory_order_acq_rel)) return;
	static const char* const kF[] = {"ok", "cache ocupada", "sin imagen que empiece ahi", "ninguna imagen", "sin uso de adjunto",
	                                 "formato", "capas", "tamano"};
	std::snprintf(g_fallo_txt, sizeof(g_fallo_txt), "paso %u: busca dir 0x%llx %s formato %u capas %u area %ux%u -> %s | en la cache: %s", paso,
	              static_cast<unsigned long long>(dir), paso == 13 ? "PROFUNDIDAD (D32/D32S8)" : "color", im != nullptr ? im->pide_formato : 0u,
	              im != nullptr ? im->pide_capas : 0u, w, h, im != nullptr && im->fallo < EscenaPuraReg::BFallosN ? kF[im->fallo] : "registros",
	              im != nullptr && im->diag[0] != 0 ? im->diag : "nada");
}

// (destino) Ultimo destino resuelto por ranura (RT0..3, RT4, RT5, profundidad). Si la cache del emulador esta ocupada
// (try_lock agotado) se reutiliza el del pase anterior con la misma direccion y lo mismo pedido: el hilo de render lo vuelve
// a comprobar antes de ejecutar (EscenaPuraAntes -> NatLimpiezaTransitar: misma VkImage en esa direccion; si no, al
// emulador). Como sombras con Refijar.
struct Ultimo {
	uint64_t              dir = 0;
	EscenaPuraReg::Imagen im;
};
std::mutex& g_ult_mx = *new std::mutex;
Ultimo      g_ult[4];
std::atomic<uint64_t> g_reusados {0};
bool BuscarR(uint32_t slot, uint64_t dir, bool z, EscenaPuraReg::Imagen* im) {
	if (EscenaPuraReg::Buscar(dir, z, im)) {
		std::lock_guard lk(g_ult_mx);
		g_ult[slot].dir = dir, g_ult[slot].im = *im;
		return true;
	}
	if (im->fallo != EscenaPuraReg::BOcupada) return false;
	std::lock_guard lk(g_ult_mx);
	const Ultimo& u = g_ult[slot];
	if (u.dir != dir || u.im.imagen == 0 || u.im.pide_formato != im->pide_formato || u.im.pide_capas != im->pide_capas ||
	    u.im.pide_ancho != im->pide_ancho || u.im.pide_alto != im->pide_alto)
		return false;
	*im = u.im;
	g_reusados.fetch_add(1, std::memory_order_relaxed);
	return true;
}

// Los destinos de params[7]+0xc58 [Ghidra 0xa05430 / 0x912080] y el estado de profundidad [0x911ab0]. false: al juego.
bool LeerPase(const int64_t* rc, Pase& p, MotivoN& m) {
	m = NDestino;
	uint64_t t[10] {};
	if (!LeeN(t, static_cast<uint64_t>(rc[7]) + 0xc58, sizeof(t))) return Fallo(m, 3, 0, 0, 0, nullptr), false;
	const uint32_t off = (t[9] & 1u) != 0 ? 0x15cu : 0xdcu;
	struct Rt { uint64_t dir; uint32_t vista, info, ancho, alto; };
	Rt rt[6] {};
	for (uint32_t i = 0; i < 6; ++i) {
		uint8_t b62 = 0;
		uint32_t r[34] {};
		if (t[i] == 0 || !Lee(b62, t[i] + 0x62) || (b62 | 2u) != 3u || !LeeN(r, t[i] + off, sizeof(r))) return Fallo(m, 4, t[i], i, 0, nullptr), false;
		uint64_t lo = 0, hi = 0;
		for (uint32_t k = 0; k < 17; ++k) {
			const uint32_t g = r[2 * k] & 0xffffu, v = r[2 * k + 1];
			if (g == 0x318) lo = v;
			else if (g == 0x390) hi = v & 0xffu;
			else if (g == 0x31b) rt[i].vista = v;
			else if (g == 0x31c) rt[i].info = v;
			else if (g == 0x3b0) rt[i].ancho = ((v >> 14u) & 0x3fffu) + 1u, rt[i].alto = (v & 0x3fffu) + 1u;
		}
		rt[i].dir = (lo << 8u) | (hi << 40u);
	}
	for (uint32_t i = 6; i < 8; ++i) {
		uint8_t b62 = 0;
		if (t[i] != 0 && Lee(b62, t[i] + 0x62) && (b62 | 2u) == 3u) return Fallo(m, 5, t[i], i, 0, nullptr), false; // (RT6/RT7 puestos: otro G-buffer)
	}
	// RT0..3: una imagen, capas 0..3, COLOR_32 UINT; RT4 16_16 FLOAT; RT5 16_16_16_16 FLOAT (FORMAT [6:2], NUMBER_TYPE [10:8])
	const auto fmt = [](uint32_t info) { return ((info >> 2u) & 0x1fu) | (((info >> 8u) & 7u) << 8u); };
	for (uint32_t i = 0; i < 4; ++i)
		if (rt[i].dir != rt[0].dir || (rt[i].vista & 0x7ffu) != i || fmt(rt[i].info) != (4u | 4u << 8u)) return Fallo(m, 6, rt[i].dir, rt[i].vista, rt[i].info, nullptr), false;
	if (fmt(rt[4].info) != (5u | 7u << 8u) || fmt(rt[5].info) != (0xcu | 7u << 8u)) return Fallo(m, 6, rt[4].dir, rt[4].info, rt[5].info, nullptr), false;
	if (rt[0].dir == 0 || rt[4].dir == 0 || rt[5].dir == 0) return Fallo(m, 6, 0, 0, 0, nullptr), false;
	p.dir[0] = rt[0].dir, p.dir[1] = rt[4].dir, p.dir[2] = rt[5].dir;
	// profundidad: pares {registro, valor} en +0x1dc (Z_INFO 0x10, STENCIL_INFO 0x11, Z_READ_BASE 0x12 / _HI 0x1a)
	if (t[8] == 0) return Fallo(m, 7, 0, 0, 0, nullptr), false;
	uint32_t r[34] {};
	if (!LeeN(r, t[8] + 0x1dc, sizeof(r))) return Fallo(m, 7, t[8], 0, 0, nullptr), false;
	uint64_t zlo = 0, zhi = 0;
	uint32_t zinfo = 0, sinfo = 0;
	for (uint32_t k = 0; k < 17; ++k) {
		const uint32_t g = r[2 * k] & 0x3ffu, v = r[2 * k + 1];
		if (g == 0x12) zlo = v;
		else if (g == 0x1a) zhi = v & 0xffu;
		else if (g == 0x10) zinfo = v;
		else if (g == 0x11) sinfo = v;
	}
	p.dir_prof = (zlo << 8u) | (zhi << 40u);
	if (p.dir_prof == 0 || (zinfo & 3u) != 3u) return Fallo(m, 8, p.dir_prof, zinfo, sinfo, nullptr), false; // (Z_32_FLOAT)
	// imagenes del emulador: lo que pide el pase sale de sus registros (formato de CB_COLORn_INFO, capas de CB_COLORn_VIEW de
	// RT3 -SLICE_MAX 3: las 4 vistas por capa son una imagen array-, area de ATTRIB2 = la resolucion 3D de ese momento)
	p.ancho = rt[0].ancho, p.alto = rt[0].alto;
	if (p.ancho == 0 || p.alto == 0) return Fallo(m, 1, 0, 0, 0, nullptr), false;
	for (uint32_t i = 1; i < 6; ++i)
		if (rt[i].ancho != p.ancho || rt[i].alto != p.alto) return Fallo(m, 2, rt[i].dir, rt[i].ancho, rt[i].alto, nullptr), false;
	const uint32_t pide[3] = {VK_FORMAT_R32_UINT, VK_FORMAT_R16G16_SFLOAT, VK_FORMAT_R16G16B16A16_SFLOAT};
	for (uint32_t i = 0; i < 3; ++i) {
		p.rt[i].pide_formato = pide[i], p.rt[i].pide_capas = i == 0 ? 4u : 1u, p.rt[i].pide_ancho = p.ancho, p.rt[i].pide_alto = p.alto;
		if (!BuscarR(i, p.dir[i], false, &p.rt[i])) return Fallo(m, 10 + i, p.dir[i], p.ancho, p.alto, &p.rt[i]), false;
	}
	p.prof.pide_ancho = p.ancho, p.prof.pide_alto = p.alto;
	if (!BuscarR(3, p.dir_prof, true, &p.prof)) return Fallo(m, 13, p.dir_prof, p.ancho, p.alto, &p.prof), false;
	// estado de profundidad [0x911ab0]
	m = NEstado;
	uint64_t glob = 0;
	uint32_t ds[8] {};
	if (!Lee(glob, kEb + kGlob) || !LeeN(ds, glob + 0x298, sizeof(ds))) return false;
	uint32_t dc = 0, sc = 0, srm = 0;
	bool     hay[3] {};
	for (uint32_t k = 0; k < 4; ++k) {
		const uint32_t g = ds[2 * k] & 0x3ffu, v = ds[2 * k + 1];
		if (g == 0x200) dc = v, hay[0] = true;
		else if (g == 0x10b) sc = v, hay[1] = true;
		else if (g == 0x10c) srm = (kRefStencil & 0xffu) + 0x1000000u + (v & 0xffff00u), hay[2] = true;
	}
	if (!hay[0] || !hay[1] || !hay[2]) return false;
	if (((dc >> 3u) & 1u) != 0) return false; // (DEPTH_BOUNDS)
	p.sten_on = dc & 1u, p.z_on = (dc >> 1u) & 1u, p.z_wr = (dc >> 2u) & 1u, p.zfunc = (dc >> 4u) & 7u;
	const bool bf = ((dc >> 7u) & 1u) != 0;
	p.sfunc[0] = (dc >> 8u) & 7u, p.sfunc[1] = bf ? (dc >> 20u) & 7u : p.sfunc[0];
	bool ok = true;
	p.sfail[0]  = VkStencilOpDe(sc & 0xfu, ok), p.szpass[0] = VkStencilOpDe((sc >> 4u) & 0xfu, ok), p.szfail[0] = VkStencilOpDe((sc >> 8u) & 0xfu, ok);
	p.sfail[1]  = bf ? VkStencilOpDe((sc >> 12u) & 0xfu, ok) : p.sfail[0];
	p.szpass[1] = bf ? VkStencilOpDe((sc >> 16u) & 0xfu, ok) : p.szpass[0];
	p.szfail[1] = bf ? VkStencilOpDe((sc >> 20u) & 0xfu, ok) : p.szfail[0];
	p.smask = (srm >> 8u) & 0xffu, p.swmask = (srm >> 16u) & 0xffu;
	if (!ok) return false;
	if (p.sten_on != 0 && p.prof.formato != VK_FORMAT_D32_SFLOAT_S8_UINT) return false; // (stencil en otra imagen: al juego)
	p.clave = (uint64_t {p.prof.formato} << 48u) ^ (uint64_t {dc} << 16u) ^ (uint64_t {sc} * 0x9E3779B1u) ^ srm;
	m = NOtro;
	return true;
}

// ---- Vulkan propio: layout comun (descriptores empujados) y un pipeline por par, creados en un hilo propio ----
//  0 UBO del VS, 1 UBO del PS, 2..7 flujos del VS (SSBO), 10..25 texturas del PS (imagen + muestreador), 26..31 flujos del PS.
struct Vk {
	std::mutex            mx;
	bool                  hecho = false, ok = false;
	VkDescriptorSetLayout set    = VK_NULL_HANDLE;
	VkPipelineLayout      layout = VK_NULL_HANDLE;
	// pipelines: clave (par, mascara de escritura, estado del pase) -> pipeline (0 pidiendose, 1 fallido)
	std::mutex                              pmx;
	std::unordered_map<uint64_t, uint64_t>  pipes; // (12-10) mapa: busqueda O(1) por draw (antes lineal con 100 pares)
	std::deque<std::pair<uint64_t, Pase>>   cola;
	std::condition_variable                 cv;
	std::thread                             hilo;
	std::atomic<uint64_t>                   creados {0}, fallidos {0};
};
Vk& g_vk = *new Vk;

bool IniciarVk() {
	std::lock_guard lk(g_vk.mx);
	if (g_vk.hecho) return g_vk.ok;
#if defined(ESCENA_PURA_SPV)
	const VkDevice dev = RnEnvio::g_dev.device;
	const auto&    D   = RnEnvio::D();
	if (dev == VK_NULL_HANDLE) return false;
	g_vk.hecho = true;
	const void* const fns[] = {
	    reinterpret_cast<const void*>(D.vkCreateDescriptorSetLayout), reinterpret_cast<const void*>(D.vkCreatePipelineLayout),
	    reinterpret_cast<const void*>(D.vkCreateShaderModule),        reinterpret_cast<const void*>(D.vkDestroyShaderModule),
	    reinterpret_cast<const void*>(D.vkCreateGraphicsPipelines),   reinterpret_cast<const void*>(D.vkCreateImageView),
	    reinterpret_cast<const void*>(D.vkDestroyImageView),          reinterpret_cast<const void*>(D.vkCmdBeginRendering),
	    reinterpret_cast<const void*>(D.vkCmdEndRendering),           reinterpret_cast<const void*>(D.vkCmdBindPipeline),
	    reinterpret_cast<const void*>(D.vkCmdSetViewport),            reinterpret_cast<const void*>(D.vkCmdSetScissor),
	    reinterpret_cast<const void*>(D.vkCmdSetCullMode),            reinterpret_cast<const void*>(D.vkCmdSetFrontFace),
	    reinterpret_cast<const void*>(D.vkCmdSetDepthBiasEnable),     reinterpret_cast<const void*>(D.vkCmdSetDepthBias),
	    reinterpret_cast<const void*>(D.vkCmdPushDescriptorSetKHR),   reinterpret_cast<const void*>(D.vkCmdBindIndexBuffer),
	    reinterpret_cast<const void*>(D.vkCmdDrawIndexed),            reinterpret_cast<const void*>(D.vkCmdPipelineBarrier2),
	    reinterpret_cast<const void*>(D.vkCmdCopyImageToBuffer)};
	for (size_t i = 0; i < sizeof(fns) / sizeof(fns[0]); ++i)
		if (fns[i] == nullptr) {
			std::printf("[escena-pura] funcion de Vulkan %zu sin cargar en el dispatcher: todo al juego\n", i);
			std::fflush(stdout);
			return false;
		}
	std::vector<VkDescriptorSetLayoutBinding> b;
	b.push_back({0, VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER, 1, VK_SHADER_STAGE_VERTEX_BIT, nullptr});
	b.push_back({1, VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER, 1, VK_SHADER_STAGE_FRAGMENT_BIT, nullptr});
	for (uint32_t k = 0; k < kMaxFlujos; ++k) b.push_back({2 + k, VK_DESCRIPTOR_TYPE_STORAGE_BUFFER, 1, VK_SHADER_STAGE_VERTEX_BIT, nullptr});
	for (uint32_t k = 0; k < kMaxTex; ++k)
		b.push_back({10 + k, VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER, 1, VK_SHADER_STAGE_FRAGMENT_BIT, nullptr});
	for (uint32_t k = 0; k < kMaxFlujosPs; ++k) b.push_back({26 + k, VK_DESCRIPTOR_TYPE_STORAGE_BUFFER, 1, VK_SHADER_STAGE_FRAGMENT_BIT, nullptr});
	VkDescriptorSetLayoutCreateInfo si {VK_STRUCTURE_TYPE_DESCRIPTOR_SET_LAYOUT_CREATE_INFO};
	si.flags        = VK_DESCRIPTOR_SET_LAYOUT_CREATE_PUSH_DESCRIPTOR_BIT_KHR;
	si.bindingCount = static_cast<uint32_t>(b.size());
	si.pBindings    = b.data();
	if (D.vkCreateDescriptorSetLayout(dev, &si, nullptr, &g_vk.set) != VK_SUCCESS) return false;
	VkPipelineLayoutCreateInfo li {VK_STRUCTURE_TYPE_PIPELINE_LAYOUT_CREATE_INFO};
	li.setLayoutCount = 1;
	li.pSetLayouts    = &g_vk.set;
	if (D.vkCreatePipelineLayout(dev, &li, nullptr, &g_vk.layout) != VK_SUCCESS) return false;
	g_vk.ok = true;
	std::printf("[escena-pura] Vulkan propio listo (%u programas, %u pares traducidos)\n", EscenaPuraT::ProgsN, EscenaPuraT::ParesN);
	std::fflush(stdout);
	return true;
#else
	g_vk.hecho = true;
	return false;
#endif
}

// Clave de pipeline: par (8 bits), mascara de escritura de los 6 destinos (24 bits), estado del pase (hash).
uint64_t ClavePipe(uint32_t par, uint32_t wmask, uint64_t pase) { return ((pase * 0x9E3779B97F4A7C15ull) & ~0xffffffffull) | (uint64_t {wmask} << 8u) | par; }

VkPipeline CrearPipeline(uint32_t par, uint32_t wmask, const Pase& p) {
	const VkDevice dev = RnEnvio::g_dev.device;
	const auto&    D   = RnEnvio::D();
	const auto&    vs  = EscenaPuraT::kProgs[EscenaPuraT::kPares[par].vi];
	const auto&    ps  = EscenaPuraT::kProgs[EscenaPuraT::kPares[par].pi];
	if (vs.spv == nullptr || ps.spv == nullptr) return VK_NULL_HANDLE;
	VkShaderModule           m[2] {};
	VkShaderModuleCreateInfo mi {VK_STRUCTURE_TYPE_SHADER_MODULE_CREATE_INFO};
	mi.codeSize = vs.spv_bytes;
	mi.pCode    = vs.spv;
	if (D.vkCreateShaderModule(dev, &mi, nullptr, &m[0]) != VK_SUCCESS) return VK_NULL_HANDLE;
	mi.codeSize = ps.spv_bytes;
	mi.pCode    = ps.spv;
	if (D.vkCreateShaderModule(dev, &mi, nullptr, &m[1]) != VK_SUCCESS) {
		D.vkDestroyShaderModule(dev, m[0], nullptr);
		return VK_NULL_HANDLE;
	}
	VkPipelineShaderStageCreateInfo st[2] {};
	for (uint32_t i = 0; i < 2; ++i) {
		st[i].sType  = VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO;
		st[i].stage  = i == 0 ? VK_SHADER_STAGE_VERTEX_BIT : VK_SHADER_STAGE_FRAGMENT_BIT;
		st[i].module = m[i];
		st[i].pName  = "main";
	}
	VkPipelineVertexInputStateCreateInfo   vi {VK_STRUCTURE_TYPE_PIPELINE_VERTEX_INPUT_STATE_CREATE_INFO};
	VkPipelineInputAssemblyStateCreateInfo ia {VK_STRUCTURE_TYPE_PIPELINE_INPUT_ASSEMBLY_STATE_CREATE_INFO};
	ia.topology = VK_PRIMITIVE_TOPOLOGY_TRIANGLE_LIST;
	VkPipelineViewportStateCreateInfo vp {VK_STRUCTURE_TYPE_PIPELINE_VIEWPORT_STATE_CREATE_INFO};
	vp.viewportCount = 1;
	vp.scissorCount  = 1;
	VkPipelineRasterizationStateCreateInfo rs {VK_STRUCTURE_TYPE_PIPELINE_RASTERIZATION_STATE_CREATE_INFO};
	rs.polygonMode = VK_POLYGON_MODE_FILL;
	rs.lineWidth   = 1.0f;
	VkPipelineMultisampleStateCreateInfo ms {VK_STRUCTURE_TYPE_PIPELINE_MULTISAMPLE_STATE_CREATE_INFO};
	ms.rasterizationSamples = VK_SAMPLE_COUNT_1_BIT;
	VkPipelineDepthStencilStateCreateInfo ds {VK_STRUCTURE_TYPE_PIPELINE_DEPTH_STENCIL_STATE_CREATE_INFO};
	ds.depthTestEnable   = p.z_on != 0 ? VK_TRUE : VK_FALSE;
	ds.depthWriteEnable  = p.z_wr != 0 ? VK_TRUE : VK_FALSE;
	ds.depthCompareOp    = static_cast<VkCompareOp>(p.zfunc);
	ds.stencilTestEnable = p.sten_on != 0 ? VK_TRUE : VK_FALSE;
	VkStencilOpState* so[2] = {&ds.front, &ds.back};
	for (uint32_t f = 0; f < 2; ++f) {
		so[f]->failOp      = static_cast<VkStencilOp>(p.sfail[f]);
		so[f]->passOp      = static_cast<VkStencilOp>(p.szpass[f]);
		so[f]->depthFailOp = static_cast<VkStencilOp>(p.szfail[f]);
		so[f]->compareOp   = static_cast<VkCompareOp>(p.sfunc[f]);
		so[f]->compareMask = p.smask;
		so[f]->writeMask   = p.swmask;
		so[f]->reference   = kRefStencil;
	}
	VkPipelineColorBlendAttachmentState at[6] {};
	for (uint32_t i = 0; i < 6; ++i) at[i].colorWriteMask = (wmask >> (4u * i)) & 0xfu;
	VkPipelineColorBlendStateCreateInfo cbs {VK_STRUCTURE_TYPE_PIPELINE_COLOR_BLEND_STATE_CREATE_INFO};
	cbs.attachmentCount = 6;
	cbs.pAttachments    = at;
	const VkDynamicState dyn[] = {VK_DYNAMIC_STATE_VIEWPORT, VK_DYNAMIC_STATE_SCISSOR, VK_DYNAMIC_STATE_DEPTH_BIAS,
	                              VK_DYNAMIC_STATE_DEPTH_BIAS_ENABLE, VK_DYNAMIC_STATE_CULL_MODE, VK_DYNAMIC_STATE_FRONT_FACE};
	VkPipelineDynamicStateCreateInfo dy {VK_STRUCTURE_TYPE_PIPELINE_DYNAMIC_STATE_CREATE_INFO};
	dy.dynamicStateCount = static_cast<uint32_t>(sizeof(dyn) / sizeof(dyn[0]));
	dy.pDynamicStates    = dyn;
	const VkFormat colores[6] = {VK_FORMAT_R32_UINT, VK_FORMAT_R32_UINT, VK_FORMAT_R32_UINT, VK_FORMAT_R32_UINT,
	                             static_cast<VkFormat>(p.rt[1].formato), static_cast<VkFormat>(p.rt[2].formato)};
	VkPipelineRenderingCreateInfo rend {VK_STRUCTURE_TYPE_PIPELINE_RENDERING_CREATE_INFO};
	rend.colorAttachmentCount    = 6;
	rend.pColorAttachmentFormats = colores;
	rend.depthAttachmentFormat   = static_cast<VkFormat>(p.prof.formato);
	rend.stencilAttachmentFormat = p.prof.formato == VK_FORMAT_D32_SFLOAT_S8_UINT ? VK_FORMAT_D32_SFLOAT_S8_UINT : VK_FORMAT_UNDEFINED;
	VkGraphicsPipelineCreateInfo pc {VK_STRUCTURE_TYPE_GRAPHICS_PIPELINE_CREATE_INFO};
	pc.pNext               = &rend;
	pc.stageCount          = 2;
	pc.pStages             = st;
	pc.pVertexInputState   = &vi;
	pc.pInputAssemblyState = &ia;
	pc.pViewportState      = &vp;
	pc.pRasterizationState = &rs;
	pc.pMultisampleState   = &ms;
	pc.pDepthStencilState  = &ds;
	pc.pColorBlendState    = &cbs;
	pc.pDynamicState       = &dy;
	pc.layout              = g_vk.layout;
	VkPipeline     pipe = VK_NULL_HANDLE;
	const VkResult r    = D.vkCreateGraphicsPipelines(dev, VK_NULL_HANDLE, 1, &pc, nullptr, &pipe);
	D.vkDestroyShaderModule(dev, m[0], nullptr);
	D.vkDestroyShaderModule(dev, m[1], nullptr);
	return r == VK_SUCCESS ? pipe : VK_NULL_HANDLE;
}

// Hilo propio de creacion de pipelines (nunca en el hilo del juego: sin tirones). Hasta que esta, ese par va al juego.
void HiloPipes() {
	for (;;) {
		std::pair<uint64_t, Pase> t;
		{
			std::unique_lock lk(g_vk.pmx);
			g_vk.cv.wait(lk, [] { return !g_vk.cola.empty(); });
			t = g_vk.cola.front();
			g_vk.cola.pop_front();
		}
		const VkPipeline pp = CrearPipeline(static_cast<uint32_t>(t.first & 0xffu), static_cast<uint32_t>((t.first >> 8u) & 0xffffffu), t.second);
		(pp != VK_NULL_HANDLE ? g_vk.creados : g_vk.fallidos).fetch_add(1, std::memory_order_relaxed);
		std::lock_guard lk(g_vk.pmx);
		g_vk.pipes[t.first] = pp != VK_NULL_HANDLE ? reinterpret_cast<uint64_t>(pp) : 1u;
	}
}
// El pipeline listo (o nulo: pedido / fallido).
VkPipeline Pipeline(uint32_t par, uint32_t wmask, const Pase& p) {
	const uint64_t k = ClavePipe(par, wmask, p.clave);
	// (12-10m) cache directa del hilo: un pipeline creado no se destruye nunca (g_vk.pipes solo crece), asi que el handle
	// visto una vez vale siempre; sin cerrojo ni unordered_map por draw.
	struct PC {
		uint64_t   k = 0;
		VkPipeline v = VK_NULL_HANDLE;
	};
	thread_local PC pc_[256];
	PC&             c = pc_[(k * 0x9E3779B97F4A7C15ull) >> 56u];
	if (c.k == k && c.v != VK_NULL_HANDLE) return c.v;
	std::lock_guard lk(g_vk.pmx);
	if (const auto it = g_vk.pipes.find(k); it != g_vk.pipes.end()) {
		if (it->second <= 1u) return VK_NULL_HANDLE;
		c = {k, reinterpret_cast<VkPipeline>(it->second)};
		return c.v;
	}
	g_vk.pipes.emplace(k, 0);
	g_vk.cola.push_back({k, p});
	if (!g_vk.hilo.joinable()) {
		g_vk.hilo = std::thread(HiloPipes);
		g_vk.hilo.detach();
	}
	g_vk.cv.notify_one();
	return VK_NULL_HANDLE;
}

// ---- un draw descrito ----
struct Tex {
	VkImageView vista; // (sin inicializar: solo se leen las ntx primeras, escritas en Describir)
	VkSampler   mu;
};
struct Flujo {
	VkBuffer     b = VK_NULL_HANDLE;
	VkDeviceSize o = 0, n = 0;
	uint64_t     src = 0; // (6, animada de CPU) fuente de la cola 0xabe120: se sube al anillo de la lista al grabar (b nulo)
	uint64_t     a   = 0;     // (12-11j, LIMPIO) direccion del juego (V# base): se resuelve en el ancla en la cache del emulador
	bool         anim = false; // (12-11j, LIMPIO) cae en un flujo por fotograma (skinning / copia de CPU): ResolverEnRender
};
struct Dib {
	uint8_t      par = 0;
	VkPipeline   pipe = VK_NULL_HANDLE;
	VkBuffer     ib = VK_NULL_HANDLE;
	VkDeviceSize io = 0;
	uint32_t     cuenta = 0, inicio = 0, isz = 2;
	uint32_t     cull = 0, cara = 0, bias = 0;
	float        cte = 0, pend = 0;
	uint32_t     uv[kMaxUbo], up[kMaxUbo]; // (sin ceros por entrada: Describir escribe las nuv/nup primeras)
	uint16_t     nuv = 0, nup = 0;
	Flujo        fl[kMaxFlujos] {}, flp[kMaxFlujos] {}; // (flujos del VS / del PS)
	uint8_t      nfl = 0, nflp = 0, ntx = 0;
	Tex          tx[kMaxTex];
	uint16_t     txi[kMaxTex]; // (su entrada en RnSombras::g_tex: el hilo de render la vuelve a resolver antes de ejecutar)
	bool         tex_pend   = false; // (12-10l) fallo por textura recien pedida / sin resolver: sin retencion
	uint64_t     dec_k      = 0; // (12-10i) clave de la decision retenida (0: sin material leido)
	uint64_t     anim_clave = 0; // (6) submalla animada seguida por la retencion (0: no)
	uint32_t     anim_fot   = 0;
	// (12-11j, KYTY_NATIVO_LIMPIO) lo que hace falta para RELEER en el ancla lo que el juego escribe por draw: la tabla de
	// usuario empaquetada (son los punteros que el juego deja en la DCB: fijos), el material y sus programas (VS/PS que
	// tienen que seguir siendo los mismos), la CMesh (V# de indices) y el item de dibujo (rango de indices). El UBO del draw
	// se reserva en el anillo al grabar (hilo del juego) y se ESCRIBE en el ancla (hilo de render) con lo releido.
	uint64_t     pk[10] {};
	uint8_t      npk = 0;
	int32_t      pase = 0;
	uint64_t     mat = 0, vsp = 0, psp = 0, cmesh = 0, drw = 0;
	uint64_t     ib_a = 0; // (base de indices leida al anotar: cmesh+8)
	uint32_t     wmask = 0; // (12-11o) mascara de escritura que usa el pipeline nativo (nibble por RT)
	uint64_t     txk[kMaxTex] {}; // (12-11k) TexClave(T#, S#) al anotar: en el ancla se compara el T#/S#, no el hueco de g_tex
	uint32_t     txw[kMaxTex][8] {}; // (12-11k) T# del anotar (diagnostico: que palabra cambia)
	void*        u_cpu = nullptr;
	VkBuffer     u_b   = VK_NULL_HANDLE;
	VkDeviceSize u_o   = 0;
};

// Rasterizado del material (bloque ctx+0x1d8/+0x1e8/+0x1f8 segun mat+0x3e0) [Ghidra 0xa84de0 / 0x911900 / 0x902350]
// (igual que rn-sombras-puras.cpp; la constante y la pendiente del sesgo como renderDraw.cpp para formatos float).
bool RasterizadoLee(const int64_t* rc, uint32_t sel, Dib& d) {
	uint32_t       blk[4] {};
	const uint64_t ctx = static_cast<uint64_t>(rc[0]);
	uint32_t       p0 = 0, p1 = 0;
	float          k  = 0;
	if (!LeeN(blk, ctx + 0x1d8 + 0x10ull * sel, sizeof(blk)) || !Lee(p0, kEb + kDatPar0) || !Lee(p1, kEb + kDatPar1) || !Lee(k, kEb + kDatK))
		return false;
	const uint32_t modo = blk[1];
	float          lo = 0, hi = 0;
	std::memcpy(&lo, &blk[2], 4);
	std::memcpy(&hi, &blk[3], 4);
	float          escala = 0, desp = 0;
	const uint32_t r0 = p0 & 0x3ffu, r1 = p1 & 0x3ffu;
	if (r0 == 0x2e0 && r1 == 0x2e1) escala = hi * k, desp = lo;
	else if (r0 == 0x2e1 && r1 == 0x2e0) desp = hi * k, escala = lo;
	else return false;
	const bool cf = (modo & 1u) != 0, cbk = (modo & 2u) != 0;
	d.bias = ((((modo >> 11u) & 1u) != 0 && !cf) || (((modo >> 12u) & 1u) != 0 && !cbk)) ? 1u : 0u;
	d.cull = (cf ? VK_CULL_MODE_FRONT_BIT : 0u) | (cbk ? VK_CULL_MODE_BACK_BIT : 0u);
	d.cara = (modo & 4u) != 0 ? VK_FRONT_FACE_CLOCKWISE : VK_FRONT_FACE_COUNTER_CLOCKWISE;
	d.cte  = desp;
	d.pend = escala / 16.0f;
	return true;
}

// Formatos de bufer: bytes de un elemento (como RnVs2::FmtBytes).
uint32_t FmtBytes(uint32_t f) {
	if (f == 0 || f > 77) return 0;
	if (f <= 6) return 1;
	if (f <= 19) return 2;
	if (f <= 61) return 4;
	if (f <= 71) return 8;
	if (f <= 74) return 12;
	return 16;
}

// Lo que un programa (VS o PS) lee de memoria por su tabla (rn-escena-pura-tablas.h), con la tabla de usuario LOCAL `pk`
// (lo que 0xab57d0 empaqueta para este draw). s10 = 0 (una instancia; fila = elemento 0, como sombras-puras).
struct Fijadas {
	std::vector<void*> b; // (VkBuffer de MallasPuras fijados)
	// (6) salidas del skinning de GPU fijadas (PielSombras::Soltar) y copias propias de la cola vivas hasta grabar
	std::vector<uint64_t>                              pieles;
	std::vector<std::shared_ptr<std::vector<uint8_t>>> holds;
	void Mover(Fijadas& o) {
		b.insert(b.end(), o.b.begin(), o.b.end()), o.b.clear();
		pieles.insert(pieles.end(), o.pieles.begin(), o.pieles.end()), o.pieles.clear();
		for (auto& h: o.holds) holds.push_back(std::move(h));
		o.holds.clear();
	}
};

// ---- (12-10m) CONTEXTO DEL PASE: lo que es igual para todas las entradas de una llamada a 0xab57d0 ----
// Fijaciones de malla del pase en UN paquete con cuenta de referencias: la misma malla (vertices / indices de una CMesh,
// que comparten todas sus submallas) se busca y fija UNA vez por pase (antes: LeerListo -candado compartido + mapa + candado
// de fijaciones- por flujo y por draw, y un AlReciclar con su candado por fijacion). Cada lista grabada toma una
// referencia (se suelta al reciclarla: la GPU acabo); la del pase se suelta al salir de Dibujar. Las fijaciones de entradas
// que acaban en el juego viven hasta el final del pase (antes se soltaban al momento): sin efecto en la RAM.
struct Pins {
	std::atomic<int>   refs {1};
	std::vector<void*> b;
};
void PinsSoltar(void* p) {
	auto* x = static_cast<Pins*>(p);
	if (x->refs.fetch_sub(1, std::memory_order_acq_rel) > 1) return;
	for (void* b: x->b) MallasPuras::Soltar(b);
	delete x;
}
struct Ctx {
	Pins* pins = new Pins;
	struct M {
		uint64_t a = 0, n = 0, off = 0;
		void*    g = nullptr;
	};
	M m[64];
	struct R {
		uint64_t cmesh = 0, off = 0, bytes = 0;
		void*    g     = nullptr;
	};
	R r[32];
	struct Ras {
		int8_t   st = -1; // (-1 sin leer, 0 no vale, 1 vale)
		uint32_t cull = 0, cara = 0, bias = 0;
		float    cte = 0, pend = 0;
	};
	Ras      ras[3];
	int8_t   cb_st = -1;
	uint32_t rb = 0, rc1 = 0;
	uint32_t pedidas = 0, ahorradas = 0;
	Ctx() { pins->b.reserve(64); }
	~Ctx() { PinsSoltar(pins); }
	Ctx(const Ctx&)            = delete;
	Ctx& operator=(const Ctx&) = delete;
	// MallasPuras::Buscar con la fijacion del pase (una por (base, bytes) distinto)
	MallasPuras::Vista Malla(uint64_t a, uint64_t n) {
		M& e = m[((a >> 4u) * 0x9E3779B97F4A7C15ull ^ n) >> 58u];
		if (e.g != nullptr && e.a == a && e.n == n) return ++ahorradas, MallasPuras::Vista {e.g, e.off};
		const MallasPuras::Vista v = MallasPuras::Buscar(a, n);
		if (!v) return v;
		++pedidas;
		pins->b.push_back(v.buffer);
		e = {a, n, v.offset, v.buffer};
		return v;
	}
	MallasPuras::Vista Ranura0(uint64_t cmesh, uint64_t* bytes) {
		R& e = r[(cmesh * 0x9E3779B97F4A7C15ull) >> 59u];
		if (e.g != nullptr && e.cmesh == cmesh) return *bytes = e.bytes, ++ahorradas, MallasPuras::Vista {e.g, e.off};
		const MallasPuras::Vista v = MallasPuras::BuscarRanura(cmesh, 0, bytes);
		if (!v) return v;
		++pedidas;
		pins->b.push_back(v.buffer);
		e = {cmesh, v.offset, *bytes, v.buffer};
		return v;
	}
};

// Rasterizado del material por pase: ctx+0x1d8.. y los registros DAT_ no cambian entre entradas de la misma llamada (se
// anota antes de que 0xab57d0 emita nada): se lee una vez por seleccion (0..2) en vez de 4 lecturas por entrada.
bool Rasterizado(Ctx& cx, const int64_t* rc, uint32_t sel, Dib& d) {
	Ctx::Ras& r = cx.ras[sel];
	if (r.st < 0) {
		Dib t;
		r.st = RasterizadoLee(rc, sel, t) ? 1 : 0;
		r.cull = t.cull, r.cara = t.cara, r.bias = t.bias, r.cte = t.cte, r.pend = t.pend;
	}
	if (r.st == 0) return false;
	d.cull = r.cull, d.cara = r.cara, d.bias = r.bias, d.cte = r.cte, d.pend = r.pend;
	return true;
}

// (12-10m) LECTURA DE TABLAS POR TRAMO: cada puntero de un programa se lee UNA vez, el tramo [lo, hi) que cubre todo lo que
// el programa lee de el (punteros derivados, datos escalares, V#, T#, S#), unido al del otro programa del par cuando es el
// mismo puntero (VS y PS leen casi siempre las mismas tablas de la tabla de usuario). Antes: una LeeG (lectura guardada
// con ticket de la raiz) por puntero derivado, por tramo de escalares, por V# y por tramo de T#: ~20 por entrada nativa.
// Mismos bytes (misma funcion de lectura); si el tramo no se deja leer, cada campo se lee por separado como antes.
struct Span {
	uint32_t lo = ~0u, hi = 0;
	void     Con(uint32_t a, uint32_t b) { lo = std::min(lo, a), hi = std::max(hi, b); }
};
struct SpansProg {
	Span s[13];
};
const SpansProg& SpansDe(const EscenaPuraT::Prog& pr) {
	static const std::vector<SpansProg> t = [] {
		std::vector<SpansProg> v(EscenaPuraT::ProgsN);
		for (uint32_t i = 0; i < EscenaPuraT::ProgsN; ++i) {
			const auto& q = EscenaPuraT::kProgs[i];
			auto&       x = v[i].s;
			for (uint32_t k = 0; k < q.np && k < 12; ++k)
				if (q.p[k].base < 13) x[q.p[k].base].Con(q.p[k].off, q.p[k].off + 8u);
			for (uint32_t k = 0; k < q.nd; ++k)
				if (q.d[k].ptr < 13) x[q.d[k].ptr].Con(q.d[k].off, q.d[k].off + 4u);
			for (uint32_t k = 0; k < q.nv; ++k)
				if (q.v[k].ptr < 13) x[q.v[k].ptr].Con(q.v[k].off, q.v[k].off + 16u);
			for (uint32_t k = 0; k < q.nt; ++k) {
				if (q.t[k].tptr < 13) x[q.t[k].tptr].Con(q.t[k].toff, q.t[k].toff + 32u);
				if (q.t[k].sptr < 13) x[q.t[k].sptr].Con(q.t[k].soff, q.t[k].soff + 16u);
			}
		}
		return v;
	}();
	const auto i = static_cast<size_t>(&pr - EscenaPuraT::kProgs);
	static const SpansProg vacio {};
	return i < t.size() ? t[i] : vacio;
}
// Tramos leidos de la entrada en curso (VS y PS los comparten). Por hilo y en el monton (no en la TLS estatica de todos
// los hilos); Anotar no vuelve a entrar en el juego, asi que no se pisa.
// (12-10o) Los tramos leidos valen para TODO el pase (antes se tiraban en cada entrada): las tablas del pase (camara, luces:
// punteros de la tabla de usuario b2/b5/b7, iguales en todas las entradas) y las del material compartido se leian otra vez
// en cada entrada nativa ('LeeG por entrada nativa 7.1' del log 20261210-080233-151, cada una con ticket de la raiz). Todas
// las entradas se anotan seguidas ANTES de que el juego emita nada (Dibujar), en microsegundos: mismos bytes que leer otra
// vez. 48 tramos por hilo en anillo (una entrada usa como mucho 26: VS + PS), vaciados al empezar cada pase.
constexpr uint32_t kTramoMax = 4096, kTramosN = 48;
struct TramoLeido {
	uint64_t a = 0;
	uint32_t lo = 0, hi = 0;
	alignas(16) uint8_t d[kTramoMax];
};
struct Lecturas {
	TramoLeido t[kTramosN];
	uint32_t   n = 0, sig = 0; // (n usados; sig: el siguiente a pisar con el anillo lleno)
};
Lecturas& MisLecturas() {
	thread_local Lecturas* l = new Lecturas;
	return *l;
}

// ---- (6) ANIMADAS: vertices por fotograma de la submalla ----
// [Ghidra 0x9f80a0(sub, rc)] la tabla de V# del draw (rc+0xb0 = rc[0x16] = b0 de la tabla de usuario):
//   anim = *(sub+0x38); b = (anim+0x1c < anim+0x20); ult = anim[0x1c + 4b]; ult == 0 -> estatica *(cmesh+0x238+0x58);
//   si no k = b | 2 * (n != 0 && ult == fot && *(i32)(X+0x150+n) != fot && anim[0x1c + 4(b^1)] == fot - 1) con
//   X = *(sub+0x28), n = *(i32)(X+0x120), fot = *(rc[2]+0x78); tabla = *(*(sub+0x30) + k*0x60 + 0x58).
// Sus V# que difieren de la estatica son los flujos por fotograma (posicion en +0x10; con k|2 tambien la "anterior").
// Cada flujo del VS que cae en uno de esos rangos se resuelve SIN el emulador o el draw va al juego:
//  - skinning de GPU (mascara *(mesh+0x150)+8/+0xc o salida conocida): el VkBuffer que escribe el compute de skinning
//    (piel-sombras.h, busqueda por RANGO como skin_gpu en rn-sombras-puras.cpp). Ese compute esta en la DCB ANTES de la
//    lista 5/6 (0xabe120 -> 0xa16a68 antes del G-buffer) y la lista abre con la barrera COMPUTE/SHADER_STORAGE_WRITE ->
//    VERTEX_ATTRIBUTE_READ/SHADER_READ: compute -> barrera -> draw en el mismo fotograma, la misma pose que el juego.
//  - copia por fotograma desde la CPU (0x9f8380, DMA_DATA): la FUENTE de su entrada 0xb de la cola 0xabe120
//    (rn-cola-fuentes.h), subida al anillo de la lista al grabar (los mismos bytes que el DMA deja en el destino).
//  - lo demas (tangentes de skinning, "anterior" de CPU, sin fuente): al juego, con RETENCION continua (sin alternar).
constexpr uint64_t kPielVentana = 120; // (fotogramas de render: solo acota entradas muy viejas; la validez la da Muere)
struct Anim {
	struct R {
		uint64_t base = 0, bytes = 0;
		uint32_t nrec = 0;
		bool     pos  = false;
	};
	uint64_t sub = 0, fr = 0;
	uint32_t sello = 0, fot = 0, n = 0;
	bool     skin = false;
	bool     sin_plazo = false; // (skinning por la seleccion de 0xabbc90: sin recalculo este fotograma, sin plazo)
	R        r[11];
	[[nodiscard]] int Toca(uint64_t b, uint64_t bytes) const {
		for (uint32_t i = 0; i < n; ++i)
			if (b < r[i].base + r[i].bytes && r[i].base < b + bytes) return static_cast<int>(i);
		return -1;
	}
};
struct CuentaAnim {
	std::atomic<uint64_t> skin {0}, cpu {0}, cpu_bytes {0}, sin_skin {0}, sin_fuente {0}, otro_flujo {0}, retenidas {0}, caidas {0},
	    estaticas {0};
};
CuentaAnim g_an;
// (12-10m) MOTIVO EXACTO de cada animada que cae al juego (linea "(12-10m) ANIMADAS por que" del log). Log 065741: 'animada'
// 24.8 por pase pero solo 3406 caidas contadas (sin salida 3091, otro flujo 315) en 9000 pases: el resto era la RETENCION de
// la decision (12-10i: pasajera 2..256 pases por cada caida). Ahora cada salida de Anotar/FlujoAnim con NAnimada suma aqui.
enum AnimPor : uint32_t {
	AFot = 0, ARetPose, ASello, ACopias, AX150, ATablaV, APiel, AFuera, ASinVs, ATablaPos, ATablaOtro, AViejaPos, AViejaOtro,
	ABytes, AAlinea, ANverts, AOff4, ASinFuente, ANoPosCpu, ARetDec, AnimPorN
};
constexpr const char* kAnimPor[AnimPorN] = {"fotograma ilegible", "retenida por pose", "sello de otro contador", "copias k ilegibles",
                                            "x150 ilegible", "tabla de V# k ilegible", "piel ilegible", "flujo fuera del rango k",
                                            "sin VS", "skin: posicion sin salida (pedida)", "skin: otro flujo sin salida (pedido)",
                                            "skin: posicion vieja (pedida)", "skin: otro flujo viejo (pedido)", "skin: salida corta",
                                            "skin: offset desalineado", "skin: dispatch con menos vertices", "skin: offset %4",
                                            "CPU: sin fuente de la cola", "CPU: flujo que no es posicion", "decision retenida (pases)"};
std::atomic<uint64_t> g_anm[AnimPorN] {};
inline MotivoN AnM(AnimPor a) {
	g_anm[a].fetch_add(1, std::memory_order_relaxed);
	return NAnimada;
}
// (6) retencion: una submalla que cae de nativo al juego por la POSE se queda en el juego 8, 16, ... 4096 fotogramas
// (se dobla en cada recaida, como skin_gpu en rn-sombras-puras): nunca alterna fotograma a fotograma.
struct EstAnim {
	uint32_t fot = 0, juego_hasta = 0;
	uint8_t  caidas = 0;
	bool     nat    = false;
};
struct Retencion {
	std::mutex                            mx;
	std::unordered_map<uint64_t, EstAnim> m;
	uint32_t                              poda = 0;
};
Retencion g_ret;
uint64_t  ClaveAnim(uint64_t obj, uint64_t mesh, int32_t sub_i, int32_t lista) {
    uint64_t c = 0xcbf29ce484222325ull;
    for (const uint64_t x: {obj, mesh, static_cast<uint64_t>(static_cast<uint32_t>(sub_i)), static_cast<uint64_t>(static_cast<uint32_t>(lista))})
        c = (c ^ x) * 0x100000001b3ull;
    return c;
}
bool Retenida(uint64_t clave, uint32_t fot) {
	std::lock_guard lk(g_ret.mx);
	if (fot >= g_ret.poda + 600u || fot < g_ret.poda) {
		g_ret.poda = fot;
		for (auto i = g_ret.m.begin(); i != g_ret.m.end();)
			i = (i->second.fot + 600u < fot && i->second.juego_hasta < fot) || i->second.fot > fot ? g_ret.m.erase(i) : std::next(i);
	}
	const auto it = g_ret.m.find(clave);
	if (it == g_ret.m.end() || it->second.juego_hasta <= fot) return false;
	it->second.fot = fot, it->second.nat = false;
	g_an.retenidas.fetch_add(1, std::memory_order_relaxed);
	return true;
}
void NotaAnim(uint64_t clave, uint32_t fot, bool nat, bool por_pose) {
	std::lock_guard lk(g_ret.mx);
	EstAnim&        st = g_ret.m[clave];
	if (!nat && por_pose && st.nat && st.fot + 1u >= fot) {
		st.caidas         = static_cast<uint8_t>(st.caidas < 255 ? st.caidas + 1 : 255);
		st.juego_hasta    = fot + (8u << std::min<uint32_t>(st.caidas - 1u, 9u));
		g_an.caidas.fetch_add(1, std::memory_order_relaxed);
	}
	st.fot = fot, st.nat = nat;
}
// Un flujo [base, base+bytes) dentro del rango por fotograma r[ri]: su VkBuffer (skinning) o su fuente (CPU).
bool FlujoAnim(const Anim& an, int ri, uint64_t base, uint64_t bytes, Flujo& f, Fijadas& fj, AnimPor& por, bool& pend) {
	const Anim::R& r = an.r[ri];
	if (base < r.base || base + bytes > r.base + r.bytes) return por = AFuera, g_an.otro_flujo.fetch_add(1, std::memory_order_relaxed), false;
	if (an.skin) {
		VkBuffer     b = VK_NULL_HANDLE;
		VkDeviceSize o = 0;
		uint64_t     ficha = 0;
		PielSombras::Por pp = PielSombras::Por::Ok;
		// (12-10m) Solo la POSICION la registra el compute (Alta de v[5]); los demas flujos por fotograma de una submalla con
		// skinning (tangente v[6], y lo que la tabla k cambie) entran por la pedida (ResolverPedidas: bufer registrado de la
		// cache que lee el draw del juego) y nadie les renueva el fotograma: con la ventana de 120 caian como "viejos" para
		// siempre. Su validez la da el VkBuffer (Muere / Traspasa), como sin_plazo en sombras-puras: sin plazo. Posicion: igual
		// con la seleccion de 0xabbc90; si no, la ventana.
		const uint64_t ventana = (an.sin_plazo || !r.pos) ? ~uint64_t {0} >> 1u : kPielVentana;
		if (!PielSombras::Buscar(base, an.fr, bytes, b, o, ficha, ventana, &pp)) {
			pend = pp == PielSombras::Por::Tabla || pp == PielSombras::Por::Vieja; // (pedida: el hilo de render la resuelve ya)
			por  = pp == PielSombras::Por::Bytes    ? ABytes
			       : pp == PielSombras::Por::Alinea ? AAlinea
			       : pp == PielSombras::Por::Vieja  ? (r.pos ? AViejaPos : AViejaOtro)
			                                        : (r.pos ? ATablaPos : ATablaOtro);
			return g_an.sin_skin.fetch_add(1, std::memory_order_relaxed), false;
		}
		fj.pieles.push_back(ficha);
		PielPuraHechoInfo pi;
		if (r.pos && PielPuraHecho(r.base, &pi) && pi.fotograma != 0 && pi.nverts != 0 && pi.nverts < r.nrec) // (dispatch con menos vertices)
			return por = ANverts, g_an.sin_skin.fetch_add(1, std::memory_order_relaxed), false;
		if (o % 4 != 0) return por = AOff4, g_an.sin_skin.fetch_add(1, std::memory_order_relaxed), false;
		f.b = b, f.o = o, f.n = bytes, f.src = 0;
		g_an.skin.fetch_add(1, std::memory_order_relaxed);
		return true;
	}
	if (!r.pos) return por = ANoPosCpu, g_an.otro_flujo.fetch_add(1, std::memory_order_relaxed), false;
	std::shared_ptr<std::vector<uint8_t>> hold;
	const uint64_t src = RnColaFuentes::FuenteCola(an.sub, an.sello, an.fot, r.bytes, hold);
	if (src == 0) return por = ASinFuente, g_an.sin_fuente.fetch_add(1, std::memory_order_relaxed), false;
	if (hold) fj.holds.push_back(std::move(hold));
	f.b = VK_NULL_HANDLE, f.o = 0, f.n = bytes, f.src = src + (base - r.base);
	g_an.cpu.fetch_add(1, std::memory_order_relaxed);
	g_an.cpu_bytes.fetch_add(bytes, std::memory_order_relaxed);
	return true;
}
// (12-10) flujos "fuera de bloque" / "sin VkBuffer aun" de la escena: dados de alta como bloque de la malla (ranura o tabla
// de V# de la CMesh) / adelantados en su cola; y el primero que sigue sin resolver, para el log.
std::atomic<uint64_t> g_m_alta {0}, g_m_urgente {0}, g_m_pedido {0};
std::atomic<bool>     g_m_dicho {false};
char                  g_m_txt[200] {};
std::atomic<uint64_t> g_cache_ns_vb {0}; // (12-11k) ns de ObtainBuffer de los flujos en el ancla (lo que solo puede ir en el render)
// (12-11k) diagnostico del T# que cambia entre el anotar y el ancla: palabras distintas (mascara) y la primera vez entera
std::atomic<uint64_t> g_tex_hueco {0}, g_txw_mask[8] {};
std::atomic<bool>     g_txw_dicho {false};
char                  g_txw_txt[256] {};
void NotaTexCambio(const uint32_t* a, const uint32_t* b) {
	for (uint32_t w = 0; w < 8; ++w)
		if (a[w] != b[w]) g_txw_mask[w].fetch_add(1, std::memory_order_relaxed);
	if (!g_txw_dicho.exchange(true))
		std::snprintf(g_txw_txt, sizeof(g_txw_txt), "anotar %08x %08x %08x %08x %08x %08x %08x %08x -> ancla %08x %08x %08x %08x %08x %08x %08x %08x",
		              a[0], a[1], a[2], a[3], a[4], a[5], a[6], a[7], b[0], b[1], b[2], b[3], b[4], b[5], b[6], b[7]);
}
// (12-11l) clave del T#/S# sin los campos de estadisticas de mips (w5 bit 25, w6 0..7)
uint64_t TexClaveSinStats(const uint32_t* tw, const uint32_t* sw) {
	uint32_t t[8];
	std::memcpy(t, tw, sizeof(t));
	t[5] &= ~(1u << 25u), t[6] &= ~0xffu;
	return RnSombras::TexClave(t, sw, 2);
}
std::atomic<uint64_t> g_lod_mal {0}, g_lod_con[2] {}, g_vista_mal {0}, g_lod_compartido {0};
thread_local bool     t_sin_sesgo = false; // (12-11m) VERIFICAR: segmento sin sesgo de LOD (alterna con el sesgo del emulador)
// (12-11l, hilo de render) lod_ok de la imagen del T# como lo decide textureCache (LodBiasImageReason); cache por segmento
struct LodCache {
	uint64_t k[32] {};
	uint8_t  v[32] {};
	uint32_t n = 0;
};
LodCache& MiLod() {
	thread_local LodCache c;
	return c;
}
bool LodOkAncla(const uint32_t* tw, uint64_t k, bool& lod) {
	LodCache& c = MiLod();
	for (uint32_t i = 0; i < c.n; ++i)
		if (c.k[i] == k) return lod = c.v[i] != 0, true;
	SombrasTex::Textura tx;
	uint32_t            fa = 0;
	if (!SombrasTex::Buscar(tw, &tx, &fa)) return false;
	SombrasTex::Soltar(tx.id);
	lod = tx.lod_ok;
	if (c.n < 32) c.k[c.n] = k, c.v[c.n] = lod ? 1 : 0, ++c.n;
	return true;
}
// lm (12-11j): 0 como siempre; 1 = LIMPIO al anotar (flujos solo por direccion, sin MallasPuras ni cola); 2 = LIMPIO en el
// ANCLA (hilo de render): todo releido, flujos resueltos en la cache del emulador (fijados en `fichas`), y cada textura
// tiene que ser la MISMA entrada de g_tex que se anoto (la que EscenaPuraAntes acaba de transitar).
std::atomic<uint64_t> g_ep_tex_ns {0}; // (12-12 escena-gd) ns de la parte T#/S# de Describir en el ancla
// (12-12 escena-gd) partes del ancla: 0 programa+rango+indices (LeeN), 1 Describir VS, 2 Describir PS, 3 comparar+UBO
std::atomic<uint64_t> g_ep_ns[4] {};
static bool EscenaGd() { // KYTY_ESCENA_GD=1 fijo en el entorno o en una ventana de KYTY_CONVAR_AB. Apagado por defecto.
	static const bool env = [] { const char* v = std::getenv("KYTY_ESCENA_GD"); return v != nullptr && v[0] == '1'; }();
	if (env) return true;
	if (!AbInterruptores::g_ready.load(std::memory_order_acquire)) return false;
	static std::atomic<int>* const slot = AbInterruptores::Slot("KYTY_ESCENA_GD");
	return slot->load(std::memory_order_relaxed) == 1;
}
bool Describir(const EscenaPuraT::Prog& pr, const uint64_t* pk, uint32_t npk, uint32_t* ubo, uint16_t& nubo, Dib& d, bool vs,
               Fijadas& fj, MotivoN& m, const Anim* an, uint64_t cmesh, Ctx* cxp, const EscenaPuraT::Prog* otro, int lm = 0,
               std::vector<uint64_t>* fichas = nullptr) {
	if (pr.np > 12 || pr.ubo_dw > kMaxUbo || pr.nt > kMaxTex || pr.flujos > (vs ? kMaxFlujos : kMaxFlujosPs)) return m = NOtro, false;
	uint64_t         ptr[13] {};
	int8_t           tr[13];
	std::memset(tr, -2, sizeof(tr)); // (-2 sin intentar, -1 sin tramo, >= 0 tramo leido)
	const SpansProg& sp = SpansDe(pr);
	Lecturas&        le = MisLecturas();
	const auto tramo = [&](uint32_t p) -> int {
		if (tr[p] != -2) return tr[p];
		tr[p]  = -1;
		Span s = sp.s[p];
		if (s.lo >= s.hi) return -1;
		// (mismo puntero en el otro programa del par: derivado de la tabla de usuario con el mismo desplazamiento)
		if (otro != nullptr && p >= 1 && pr.p[p - 1].base == 0) {
			const SpansProg& so = SpansDe(*otro);
			for (uint32_t q = 0; q < otro->np && q < 12; ++q)
				if (otro->p[q].base == 0 && otro->p[q].off == pr.p[p - 1].off && so.s[q + 1].lo < so.s[q + 1].hi) {
					Span u = s;
					u.Con(so.s[q + 1].lo, so.s[q + 1].hi);
					if (u.hi - u.lo <= kTramoMax) s = u;
				}
		}
		const uint64_t a = ptr[p];
		for (uint32_t i = 0; i < le.n; ++i)
			if (le.t[i].a == a && le.t[i].lo <= s.lo && le.t[i].hi >= s.hi) return tr[p] = static_cast<int8_t>(i);
		if (s.hi - s.lo > kTramoMax) return -1;
		const uint32_t ti = le.n < kTramosN ? le.n : (le.sig++ % kTramosN);
		TramoLeido&    t  = le.t[ti];
		t.a = 0; // (pisado: invalido hasta leerlo entero)
		if (!LeeG(t.d, a + s.lo, s.hi - s.lo)) return -1;
		t.a = a, t.lo = s.lo, t.hi = s.hi;
		if (le.n < kTramosN) ++le.n;
		return tr[p] = static_cast<int8_t>(ti);
	};
	const auto leer = [&](uint32_t p, uint32_t off, void* out, uint32_t n) -> bool {
		if (p == 0) {
			if (off + n > npk * 8u) return false;
			std::memcpy(out, reinterpret_cast<const uint8_t*>(pk) + off, n);
			return true;
		}
		if (const int i = tramo(p); i >= 0) {
			const TramoLeido& t = le.t[i];
			if (off >= t.lo && uint64_t {off} + n <= t.hi) {
				std::memcpy(out, t.d + (off - t.lo), n);
				return true;
			}
		}
		return LeeG(out, ptr[p] + off, n);
	};
	for (uint32_t k = 0; k < pr.np; ++k) {
		uint64_t v = 0;
		if (pr.p[k].base > k || !leer(pr.p[k].base, pr.p[k].off, &v, 8) || (v & M48) == 0) return m = NDatos, false;
		ptr[k + 1] = v & M48;
	}
	nubo = pr.ubo_dw;
	std::memset(ubo, 0, 4u * pr.ubo_dw);
	// datos escalares: un tramo por puntero (como RnVs2::Describir)
	for (uint32_t p = 0; p <= pr.np; ++p) {
		uint32_t lo = ~0u, hi = 0;
		for (uint32_t k = 0; k < pr.nd; ++k)
			if (pr.d[k].ptr == p) lo = std::min<uint32_t>(lo, pr.d[k].off), hi = std::max<uint32_t>(hi, pr.d[k].off + 4u);
		if (lo > hi) continue;
		uint32_t buf[512];
		if (hi - lo > sizeof(buf)) {
			for (uint32_t k = 0; k < pr.nd; ++k)
				if (pr.d[k].ptr == p && !leer(p, pr.d[k].off, &ubo[pr.d[k].ubo], 4)) return m = NDatos, false;
			continue;
		}
		if (!leer(p, lo, buf, hi - lo)) return m = NDatos, false;
		for (uint32_t k = 0; k < pr.nd; ++k)
			if (pr.d[k].ptr == p) std::memcpy(&ubo[pr.d[k].ubo], reinterpret_cast<const uint8_t*>(buf) + (pr.d[k].off - lo), 4);
	}
	// V#: fila de la instancia al UBO; flujo -> VkBuffer de MallasPuras (SSBO) y su registro en el UBO
	for (uint32_t k = 0; k < pr.nv; ++k) {
		const auto& v = pr.v[k];
		uint32_t    w[4];
		if (!leer(v.ptr, v.off, w, sizeof(w))) return m = NVsharp, false;
		const uint64_t base   = (w[0] | uint64_t {w[1] & 0xffffu} << 32u);
		const uint32_t stride = (w[1] >> 16u) & 0x3fffu, nrec = w[2];
		if ((w[3] >> 23u & 1u) != 0 || (w[1] >> 31u & 1u) != 0) return m = NVsharp, false; // (ADD_TID / swizzle)
		if (v.fila != 0) {
			if (v.ubo + (v.bytes + 3u) / 4u > pr.ubo_dw) return m = NOtro, false;
			t_fila = true;
			const bool fr = nrec == 0 || LeeG(&ubo[v.ubo], base, v.bytes);
			t_fila = false;
			if (!fr) return m = NVsharp, false; // (fila 0; fuera del V#: a 0)
			continue;
		}
		if (v.flujo >= kMaxFlujos || (base & 3u) != 0) return m = NVsharp, false;
		uint32_t ext = std::max<uint32_t>(stride, v.bytes);
		if (v.fmt != 0) {
			const uint32_t f = (w[3] >> 12u) & 0x7fu, fb = FmtBytes(f);
			if (fb == 0) return m = NVsharp, false;
			ext = std::max(ext, fb);
			for (uint32_t o = 0; o < 4; ++o) {
				const uint32_t sel = (w[3] >> (3u * o)) & 7u;
				if (sel == 2u || sel == 3u) return m = NVsharp, false;
			}
		}
		const uint64_t bytes = nrec == 0 ? 4u : (stride == 0 ? uint64_t {nrec} : uint64_t {nrec - 1u} * stride + ext);
		if (lm != 0) { // (12-11j) LIMPIO: ni MallasPuras ni cola; la cache del emulador en el ancla
			if (bytes > kMaxFlujoBytes) return m = NMalla, false;
			Flujo&   f  = (vs ? d.fl : d.flp)[v.flujo];
			uint8_t& nf = vs ? d.nfl : d.nflp;
			if (lm == 1) {
				f      = Flujo {};
				f.a    = base, f.n = bytes;
				f.anim = vs && an != nullptr && an->Toca(base, bytes) >= 0;
				ubo[v.ubo + 0] = 0;
			} else {
				uint64_t bb = 0, oo = 0;
				const uint64_t tc = AhoraNs();
				// (12-11l) siempre sin Alta en piel-sombras (EnRender publicaba salidas de skinning que lee sombras-puras: la escena no
				// toca nada de las sombras); el VkBuffer es el mismo (ObtainBuffer)
				const bool r = PielPuraResolverCache(base, bytes, &bb, &oo);
				g_cache_ns_vb.fetch_add(AhoraNs() - tc, std::memory_order_relaxed);
				if (!r || bb == 0) return m = NMalla, false;
				if (fichas != nullptr) fichas->push_back(bb);
				const VkDeviceSize al = oo & ~VkDeviceSize {255};
				f.b = reinterpret_cast<VkBuffer>(bb), f.o = al, f.n = (oo - al) + bytes, f.a = base, f.src = 0;
				ubo[v.ubo + 0] = static_cast<uint32_t>(oo - al);
			}
			nf             = std::max<uint8_t>(nf, static_cast<uint8_t>(v.flujo + 1u));
			ubo[v.ubo + 1] = stride;
			ubo[v.ubo + 2] = nrec;
			ubo[v.ubo + 3] = w[3];
			continue;
		}
		Ctx& cx = *cxp;
		if (const int ri = an != nullptr ? an->Toca(base, bytes) : -1; ri >= 0) { // (6) flujo por fotograma
			Flujo f;
			AnimPor ap   = ASinVs;
			bool    pend = false;
			if (!vs || !FlujoAnim(*an, ri, base, bytes, f, fj, ap, pend)) {
				if (pend) d.tex_pend = true; // (12-10m) salida pedida: se reintenta el pase siguiente, sin retencion
				return m = AnM(ap), false;
			}
			const VkDeviceSize al = f.o & ~VkDeviceSize {255};
			d.fl[v.flujo] = {f.b, al, (f.o - al) + bytes, f.src};
			d.nfl          = std::max<uint8_t>(d.nfl, static_cast<uint8_t>(v.flujo + 1u));
			ubo[v.ubo + 0] = static_cast<uint32_t>(f.o - al); // (fuente de CPU: 0, el anillo va alineado a 256)
			ubo[v.ubo + 1] = stride;
			ubo[v.ubo + 2] = nrec;
			ubo[v.ubo + 3] = w[3];
			continue;
		}
		if (bytes > kMaxFlujoBytes) return g_n.malla[1][7].fetch_add(1, std::memory_order_relaxed), m = NMalla, false;
		const MallasPuras::Vista vv = cx.Malla(base, bytes);
		if (!vv) {
			const uint32_t er = MallaNativa::EstadoRango(base, bytes);
			g_n.malla[1][er].fetch_add(1, std::memory_order_relaxed);
			// (como sombras-puras 12-09n/o) fuera de bloque: alta como bloque de la malla si empieza en una de sus ranuras o
			// en su tabla de V#; sin VkBuffer aun: delante en su cola (en el fotograma siguiente ya esta).
			if (er == 0) {
				if (MallaNativa::RegistrarAlias(cmesh, base, bytes, true)) g_m_alta.fetch_add(1, std::memory_order_relaxed);
				else if (!g_m_dicho.exchange(true))
					std::snprintf(g_m_txt, sizeof(g_m_txt), "%s flujo %u V# %08x %08x %08x %08x -> base 0x%llx bytes %llu (cmesh 0x%llx)",
					              vs ? "VS" : "PS", v.flujo, w[0], w[1], w[2], w[3], static_cast<unsigned long long>(base),
					              static_cast<unsigned long long>(bytes), static_cast<unsigned long long>(cmesh));
			} else if (er == 2 && MallaNativa::Urgente(base)) {
				g_m_urgente.fetch_add(1, std::memory_order_relaxed);
			} else {
				MallasPuras::Pedir(base, bytes);
				g_m_pedido.fetch_add(1, std::memory_order_relaxed);
			}
			return m = NMalla, false;
		}
		const VkDeviceSize al = vv.offset & ~VkDeviceSize {255};
		(vs ? d.fl : d.flp)[v.flujo] = {reinterpret_cast<VkBuffer>(RnSombras::BufferHandle(vv.buffer)), al, (vv.offset - al) + bytes};
		uint8_t& nf = vs ? d.nfl : d.nflp;
		nf          = std::max<uint8_t>(nf, static_cast<uint8_t>(v.flujo + 1u));
		ubo[v.ubo + 0] = static_cast<uint32_t>(vv.offset - al);
		ubo[v.ubo + 1] = stride;
		ubo[v.ubo + 2] = nrec;
		ubo[v.ubo + 3] = w[3];
	}
	ubo[pr.ubo_s10] = 0; // (s10: una instancia, elemento 0)
	// T#/S# -> vista + muestreador de la cache de texturas (servicio de RnSombras::g_tex: el hilo de render las resuelve)
	// (una lectura por puntero: los T#/S# de un material estan juntos en su tabla)
	const uint64_t t_tx0 = t_ancla ? AhoraNs() : 0; // (12-12 escena-gd: parte T#/S#)
	struct TxT {
		uint64_t t0;
		~TxT() { if (t0 != 0) g_ep_tex_ns.fetch_add(AhoraNs() - t0, std::memory_order_relaxed); }
	} txt {t_tx0};
	uint8_t  tb[13][1024];
	uint32_t tlo[13], thi[13];
	for (uint32_t p = 0; p <= pr.np; ++p) tlo[p] = ~0u, thi[p] = 0;
	for (uint32_t k = 0; k < pr.nt; ++k) {
		const auto& t = pr.t[k];
		tlo[t.tptr] = std::min<uint32_t>(tlo[t.tptr], t.toff), thi[t.tptr] = std::max<uint32_t>(thi[t.tptr], t.toff + 32u);
		tlo[t.sptr] = std::min<uint32_t>(tlo[t.sptr], t.soff), thi[t.sptr] = std::max<uint32_t>(thi[t.sptr], t.soff + 16u);
	}
	for (uint32_t p = 0; p <= pr.np; ++p)
		if (tlo[p] < thi[p] && (thi[p] - tlo[p] > sizeof(tb[p]) || !leer(p, tlo[p], tb[p], thi[p] - tlo[p])))
			return g_tex_por[6].fetch_add(1, std::memory_order_relaxed), m = NTextura, false;
	// (12-11n) SESGO DE LOD POR MUESTREADOR, como el emulador (descriptors.cpp LodBiasForSampler): la decision es por S# del
	// programa y vale solo si TODAS las imagenes que se muestrean con el (sampled_pairs) la admiten. El nativo la decidia por
	// textura: un S# compartido (p. ej. +0xb0, comun a casi todos los PS de escena) con una imagen que no la admite daba
	// sesgo a las demas en el nativo y a ninguna en el emulador = otro mip en segmentos de muchos PS distintos.
	bool lod_s[kMaxTex] {};
	if (lm == 2 && !t_sin_sesgo) {
		bool lod_t[kMaxTex] {};
		for (uint32_t k = 0; k < pr.nt && k < kMaxTex; ++k) {
			const auto& t = pr.t[k];
			uint32_t    tw[8], sw[4];
			std::memcpy(tw, tb[t.tptr] + (t.toff - tlo[t.tptr]), sizeof(tw));
			std::memcpy(sw, tb[t.sptr] + (t.soff - tlo[t.sptr]), sizeof(sw));
			if (!LodOkAncla(tw, TexClaveSinStats(tw, sw), lod_t[k])) return g_lod_mal.fetch_add(1, std::memory_order_relaxed), m = NTextura, false;
		}
		for (uint32_t k = 0; k < pr.nt && k < kMaxTex; ++k) {
			lod_s[k] = true;
			for (uint32_t q = 0; q < pr.nt && q < kMaxTex; ++q)
				if (pr.t[q].sptr == pr.t[k].sptr && pr.t[q].soff == pr.t[k].soff && !lod_t[q]) lod_s[k] = false;
			if (lod_s[k] != lod_t[k]) g_lod_compartido.fetch_add(1, std::memory_order_relaxed);
		}
	}
	for (uint32_t k = 0; k < pr.nt; ++k) {
		const auto& t = pr.t[k];
		uint32_t    tw[8], sw[4];
		if (t.dim != 2) return g_tex_por[0].fetch_add(1, std::memory_order_relaxed), m = NTextura, false;
		std::memcpy(tw, tb[t.tptr] + (t.toff - tlo[t.tptr]), sizeof(tw));
		std::memcpy(sw, tb[t.sptr] + (t.soff - tlo[t.sptr]), sizeof(sw));
		uint64_t vista = 0, mu = 0;
		int       por = 0;
		int       i   = lm == 2 ? -1 : RnSombras::BuscarTex(tw, sw, vista, mu, 2, &por);
		if (lm == 2) {
			// (12-11l) log 20261211-130612-348: lo que cambia del T# entre anotar y ancla es w5 bit 25 (MipStatsCntEn) y w6
			// 0..7 (MipStatsCntId) = contadores de estadisticas de mips (shaderBindings.h), sin efecto en el muestreo: fuera
			// de la clave (14657 segmentos al emulador por eso). Y el muestreador: TexAlMomento lo pedia SIN sesgo de LOD
			// (Sampler(s, false)) y el emulador lo pone en las texturas de escena que lo admiten (LodBiasForSampler, sesgo
			// del reescalador): otro mip = diferencia pequena en cada canal (RT0 0xf45c6b79 / 0xee5e6d7a). Aqui, como el
			// emulador: lod_ok de la imagen (SombrasTex::Buscar, como textureCache) y Sampler(s, lod_ok).
			const uint64_t kn = TexClaveSinStats(tw, sw);
			if (static_cast<uint8_t>(k) >= d.ntx || kn != d.txk[k]) {
				if (static_cast<uint8_t>(k) < d.ntx) NotaTexCambio(d.txw[k], tw);
				return g_tex_por[7].fetch_add(1, std::memory_order_relaxed), m = NTextura, false;
			}
			// (12-11m) vista resuelta AHORA del T# releido (tabla sin cerrojo de la cache del emulador), nunca la del anotar
			uint32_t hueco = 0;
			uint64_t seq   = 0;
			vista = SombrasTex::VistaYa(tw, &hueco, &seq);
			if (vista == 0) return g_vista_mal.fetch_add(1, std::memory_order_relaxed), m = NTextura, false;
			i = d.txi[k]; // (solo para la mascara de transito ya registrada: misma clave = misma imagen)
			const bool lod = !t_sin_sesgo && lod_s[k];
			mu = SombrasTex::Sampler(sw, lod);
			if (mu == 0) return g_lod_mal.fetch_add(1, std::memory_order_relaxed), m = NTextura, false;
			g_lod_con[lod ? 1 : 0].fetch_add(1, std::memory_order_relaxed);
		}
		if (i < 0 || vista == 0 || mu == 0) {
			g_tex_por[i < 0 ? por : 4].fetch_add(1, std::memory_order_relaxed);
			d.tex_pend = i < 0 && (por == 2 || por == 3 || por == 5); // (12-10n: tabla llena tambien es pasajera)
			EscenaPuraReg::g_servir.store(1, std::memory_order_release);
			return m = NTextura, false;
		}
		d.tx[k]  = {reinterpret_cast<VkImageView>(vista), reinterpret_cast<VkSampler>(mu)};
		if (lm != 2) {
			d.txi[k] = static_cast<uint16_t>(i);
			d.txk[k] = TexClaveSinStats(tw, sw);
			std::memcpy(d.txw[k], tw, sizeof(tw));
			d.ntx = static_cast<uint8_t>(k + 1u);
		}
	}
	return true;
}

// (12-10i) DECISION POR ENTRADA ESTABLE Y BARATA: (material, malla, submalla, pase) -> "al juego" recordado. Una entrada que
// fue al juego no se vuelve a anotar entera hasta que vence su plazo (estructurales -par sin traducir, piel, teselado, CB,
// lista negra...- 64 pases y se dobla hasta 4096; las pasajeras -textura pedida, malla, animada, pipeline- 2 y se dobla
// hasta 256): coste ~3 lecturas en vez de ~1.5 us, y el reparto nativo/juego no alterna fotograma a fotograma (histeresis:
// una que recae se queda en el juego el doble de tiempo). Un acierto nativo borra su retencion.
struct DecE {
	std::atomic<uint64_t> k {0};
	std::atomic<uint64_t> hasta {0}; // (pase hasta el que va al juego sin anotar)
	std::atomic<uint32_t> mot {0}, plazo {0};
};
constexpr uint32_t kDecN = 1u << 14u;
DecE&               g_dec(uint32_t i) { static DecE* t = new DecE[kDecN]; return t[i]; }
std::atomic<uint64_t> g_dec_saltos {0}, g_dec_pase {0};
inline uint64_t DecClave(uint64_t mat, uint64_t mesh, int32_t sub_i, int32_t pase) {
	uint64_t h = (mat * 0x9E3779B97F4A7C15ull) ^ (mesh + 0x632BE59BD9B4E019ull) * 0xC2B2AE3D27D4EB4Full;
	h ^= (static_cast<uint64_t>(static_cast<uint32_t>(sub_i)) << 8u) ^ static_cast<uint64_t>(static_cast<uint32_t>(pase));
	return (h ^ (h >> 29u)) | 1u;
}
inline bool DecPasajero(uint32_t m) {
	return m == NTextura || m == NMalla || m == NAnimada || m == NPipeline || m == NCarga || m == NOtro || m == NIndices;
}
// (hilo del juego, tras Anotar) acierto: borra la retencion; fallo: al juego `plazo` pases (doblando en cada recaida).
// (12-10l) Video del usuario (db388f4): parpadeo periodico de mallas estaticas = la entrada ALTERNA nativo/juego (la
// retencion pasajera vence cada 2..256 pases). Y el 'textura' 62.4 era casi todo retencion: una textura recien pedida se
// resuelve en el tramo siguiente, pero la entrada quedaba en el juego hasta 256 pases. Ahora:
//  - nunca nativa + textura recien pedida / sin resolver: SIN retencion (se reintenta en el pase siguiente: ya resuelta);
//  - ya fue nativa y cae por cualquier motivo: al juego con plazo estructural (64..4096 pases): como mucho UN cambio, nunca
//    una alternancia periodica visible.
std::atomic<uint64_t> g_dec_alterna {0}, g_dec_tex_pasa {0};
void DecNota(uint64_t k, bool ok, uint32_t m, bool tex_pend) {
	if (k == 0) return;
	DecE&          de  = g_dec(static_cast<uint32_t>(k >> 50u) & (kDecN - 1u));
	const uint64_t now = g_dec_pase.load(std::memory_order_relaxed);
	const bool     mio = de.k.load(std::memory_order_relaxed) == k;
	if (ok) {
		if (!mio) de.k.store(k, std::memory_order_relaxed), de.plazo.store(0, std::memory_order_relaxed);
		de.hasta.store(0, std::memory_order_relaxed);
		de.mot.store(0xffffffffu, std::memory_order_relaxed); // (marca: fue nativa)
		return;
	}
	const bool fue_nativa = mio && de.mot.load(std::memory_order_relaxed) == 0xffffffffu;
	if (!fue_nativa && tex_pend) return;
	if (fue_nativa) g_dec_alterna.fetch_add(1, std::memory_order_relaxed);
	// (12-10n) una nativa que cae por TEXTURA PASAJERA (recien pedida, sin resolver, tabla llena: se resuelve en el pase
	// siguiente) no se queda 64..4096 pases en el juego: plazo pasajero (2, doblando hasta 256 si recae), sin alternancia
	// periodica porque cada recaida dobla el plazo.
	if (fue_nativa && tex_pend) g_dec_tex_pasa.fetch_add(1, std::memory_order_relaxed);
	const bool     pas = DecPasajero(m) && (!fue_nativa || tex_pend);
	const uint32_t lo = pas ? 2u : 64u, hi = pas ? 256u : 4096u;
	uint32_t       pl = mio ? de.plazo.load(std::memory_order_relaxed) : 0u;
	pl                = pl == 0 ? lo : std::min(hi, std::max(lo, pl * 2u));
	de.k.store(k, std::memory_order_relaxed);
	de.mot.store(m, std::memory_order_relaxed);
	de.plazo.store(pl, std::memory_order_relaxed);
	de.hasta.store(now + pl, std::memory_order_relaxed);
}
// Una entrada de la lista 5: true = descrita para el dibujo nativo. Solo lecturas de la RAM del juego.
// Estado que 0xab57d0 arrastra entre entradas de la misma llamada [Ghidra]: rc[0x1a] solo lo escribe 0xa84ee0 si
// mat+0x510 != 0 (*(u48)(mat+0x4e8)); rc[0x1f] solo 0xa2c160 si item[5] != 0 (*(u48)(item[5]+8)). Si no, el draw usa el
// valor de la entrada anterior (o el de rc al entrar). Se sigue en orden para TODAS las entradas (nativas o no).
struct Arrastre {
	uint64_t r1a = 0, r1f = 0;
	bool     ok1a = true, ok1f = true;
	// (12-10m) cabecera de la entrada que acaba de pasar (Anotar la usa en vez de leerla otra vez): e+8 item, e+0x14 sub,
	// e+0x18 flags; item[0..5]; mat = *(obj+0x20)
	uint64_t e_cab[3] {}, e_it[6] {}, e_mat = 0;
	bool     e_ok = false, e_mat_ok = false;
	void Paso(uint64_t e) {
		uint64_t item = 0, mat = 0, x = 0;
		uint64_t (&it)[6] = e_it;
		int32_t  m510 = 0;
		e_ok = e_mat_ok = false;
		if (!LeeN(e_cab, e + 8, 0x14)) return void(ok1a = ok1f = false);
		item = e_cab[0];
		if (!LeeN(it, item, sizeof(it))) return void(ok1a = ok1f = false);
		e_ok = true;
		if (it[5] != 0) {
			if (Lee(x, it[5] + 8)) r1f = x & M48, ok1f = true;
			else ok1f = false;
		}
		if (!Lee(mat, it[0] + 0x20)) return void(ok1a = false);
		e_mat = mat, e_mat_ok = true;
		if (!Lee(m510, mat + 0x510)) return void(ok1a = false);
		if (m510 != 0) {
			if (Lee(x, mat + 0x4e8)) r1a = x & M48, ok1a = true;
			else ok1a = false;
		}
	}
};

// (12-10m) Lecturas en bloque de las estructuras de CPU del juego (los mismos campos, una copia por estructura en vez de
// una por campo): obj [+0x20, +0x70), malla [+0xa8, +0x1a0), submalla [+0x20, +0x48), programas del pase [+0, +0x28),
// material [+0x3d8, +0x4c4). Una estructura que no se deja leer entera -nunca visto- manda la entrada al juego.
template <class T>
T Campo(const uint8_t* b, uint32_t off) {
	T v;
	std::memcpy(&v, b + off, sizeof(T));
	return v;
}
bool Anotar(const int64_t* rc, int32_t pase, int32_t lista, const Pase& ps, uint64_t e, Dib& d, Fijadas& fj, MotivoN& m, const Arrastre& ar,
            Ctx& cx) {
	(void)e;
	m = NOtro;
	if (!ar.e_ok || !ar.e_mat_ok) return false;
	const uint64_t* it    = ar.e_it;
	const int32_t   sub_i = static_cast<int32_t>(static_cast<uint32_t>(ar.e_cab[1] >> 32u)); // (e+0x14)
	const uint32_t  flags = static_cast<uint32_t>(ar.e_cab[2]);                               // (e+0x18)
	const uint64_t obj = it[0], mesh = it[2], drw = it[4];
	const uint64_t mat = ar.e_mat;
	uint8_t        mb[0xf8], ob[0x50];
	if (!LeeN(mb, mesh + 0xa8, sizeof(mb))) return false;
	const uint64_t mflags = Campo<uint64_t>(mb, 0x198 - 0xa8), subs = Campo<uint64_t>(mb, 0x130 - 0xa8);
	if ((mflags & 0x10u) != 0) return m = NPiel, false;
	if ((flags & 8u) != 0) return m = NTeselado, false;
	{ // (12-10i) retenida en el juego: salto inmediato
		const uint64_t k  = DecClave(mat, mesh, sub_i, pase);
		DecE&          de = g_dec(static_cast<uint32_t>(k >> 50u) & (kDecN - 1u));
		if (de.k.load(std::memory_order_relaxed) == k && g_dec_pase.load(std::memory_order_relaxed) < de.hasta.load(std::memory_order_relaxed)) {
			g_dec_saltos.fetch_add(1, std::memory_order_relaxed);
			m = static_cast<MotivoN>(de.mot.load(std::memory_order_relaxed));
			if (m == NAnimada) g_anm[ARetDec].fetch_add(1, std::memory_order_relaxed); // (12-10m)
			return false;
		}
		d.dec_k = k; // (anotada entera: su resultado decide la retencion)
	}
	if (sub_i < 0) return false;
	const uint64_t sub = subs + static_cast<uint64_t>(sub_i) * 0x48;
	uint64_t       sb[5] {}; // (sub+0x20 part, +0x28, +0x30 copias, +0x38 anim, +0x40)
	uint64_t       cmesh = 0;
	if (!LeeN(sb, sub + 0x20, sizeof(sb))) return false;
	const uint64_t anim = sb[3], part = sb[0];
	if (!Lee(cmesh, part + 0x70) || cmesh == 0) return false;
	uint64_t vtab = cmesh + 0x238; // (tabla de V# del draw: 0x9f80a0)
	Anim     an;
	bool     hay_an = false;
	if (anim != 0) {
		uint32_t st[2] {};
		if (!LeeN(st, anim + 0x1c, 8)) return false;
		const uint32_t b = st[0] < st[1] ? 1u : 0u, ult = st[b];
		if (ult != 0) { // (vertices por fotograma: 0x9f80a0)
			uint32_t fot = 0;
			if (!Lee(fot, static_cast<uint64_t>(rc[2]) + 0x78) || fot == 0) return m = AnM(AFot), false;
			const uint64_t clave = ClaveAnim(obj, mesh, sub_i, lista);
			if (Retenida(clave, fot)) return m = AnM(ARetPose), false;
			d.anim_clave = clave, d.anim_fot = fot;
			if (ult > fot) return m = AnM(ASello), false; // (sello de otro contador)
			uint64_t x28 = 0, copias = 0;
			int32_t  n120 = 0;
			if (!Lee(x28, sub + 0x28) || !Lee(n120, x28 + 0x120) || !Lee(copias, sub + 0x30) || copias == 0) return m = AnM(ACopias), false;
			uint32_t k = b;
			if (n120 != 0 && ult == fot) {
				int32_t x150 = 0;
				if (!Lee(x150, x28 + 0x150 + static_cast<uint64_t>(static_cast<int64_t>(n120)))) return m = AnM(AX150), false;
				if (static_cast<uint32_t>(x150) != fot && st[b ^ 1u] == fot - 1u) k |= 2u;
			}
			vtab = copias + uint64_t {k} * 0x60u;
			// flujos por fotograma: V# de la tabla k distintos de los de la estatica
			uint64_t ta = 0, te = 0;
			uint32_t va[44] {}, ve[44] {};
			if (!Lee(ta, vtab + 0x58) || !Lee(te, cmesh + 0x238 + 0x58) || !LeeN(va, ta & M48, sizeof(va)) || !LeeN(ve, te & M48, sizeof(ve)))
				return m = AnM(ATablaV), false;
			an.sub = sub, an.sello = ult, an.fot = fot, an.fr = PielPuraFotogramaRender();
			for (uint32_t i = 0; i < 11; ++i) {
				const uint32_t* x  = va + 4u * i;
				const uint64_t  bx = x[0] | uint64_t {x[1] & 0xffffu} << 32u, be = ve[4u * i] | uint64_t {ve[4u * i + 1u] & 0xffffu} << 32u;
				if (bx == be || bx == 0 || x[2] == 0) continue;
				const uint32_t str = (x[1] >> 16u) & 0x3fffu;
				an.r[an.n++]       = {bx, str == 0 ? uint64_t {x[2]} : uint64_t {x[2]} * str, x[2], i == 1};
			}
			if (an.n == 0) {
				g_an.estaticas.fetch_add(1, std::memory_order_relaxed); // (la tabla k no cambia ningun flujo: como estatica)
			} else {
				hay_an = true;
				uint64_t piel = 0;
				if (!Lee(piel, mesh + 0x150)) return m = AnM(APiel), false;
				if (piel != 0) {
					uint32_t mk[2] {};
					if (!LeeN(mk, piel + 8, 8)) return m = AnM(APiel), false;
					an.skin = (((mk[0] | mk[1]) >> (static_cast<uint32_t>(sub_i) & 31u)) & 1u) != 0;
					// [Ghidra 0xabbbf0 / 0xabbc90, como sombras-puras 12-09p] la mascara solo marca las que se RECALCULAN este
					// fotograma; las de skinning son siempre las de la seleccion (con *(mesh+0x150) != 0). Entre recalculos la
					// copia k solo la escribe ese compute: la pose sigue en el VkBuffer de su ultimo dispatch (sin plazo).
					uint64_t piel0 = 0;
					uint32_t m198  = 0;
					uint8_t  b14b = 0, b17c = 0, b17d = 0;
					float    f174 = 1.0f;
					if (!an.skin && Lee(piel0, piel) && piel0 != 0 && Lee(m198, mesh + 0x198) && Lee(b14b, mesh + 0x14b) &&
					    Lee(b17c, mesh + 0x17c) && Lee(b17d, mesh + 0x17d) && Lee(f174, mesh + 0x174)) {
						const uint32_t sel = ((m198 >> 13u) & 1u) | (1u << (b14b & 31u)) | (1u << (b17c & 31u)) |
						                     (!(f174 == 1.0f) ? (1u << (b17d & 31u)) : 0u); // (!=, o NaN: como 0xabbc90)
						if (((sel >> (static_cast<uint32_t>(sub_i) & 31u)) & 1u) != 0) an.skin = an.sin_plazo = true;
					}
				}
				for (uint32_t i = 0; i < an.n && !an.skin; ++i)
					if (an.r[i].pos) an.skin = PielSombras::Conocida(an.r[i].base, an.r[i].bytes); // (salida de skinning sin bit)
			}
		}
	}
	if (!LeeN(ob, obj + 0x20, sizeof(ob))) return false;
	const uint8_t est6c = Campo<uint8_t>(ob, 0x6c - 0x20);
	const int32_t est68 = Campo<int32_t>(ob, 0x68 - 0x20);
	if (est6c != 0x0b && est68 == 0) return m = NCarga, false;
	// programas -> par traducido
	const uint64_t prog = mat + 0x78 + static_cast<uint64_t>(static_cast<uint32_t>(pase)) * 0x38;
	uint64_t       pg[5] {}, vh = 0, ph = 0, vc = 0, pc = 0;
	uint8_t        tb_mat[0x4c4 - 0x3d8];
	uint32_t       vdw = 0, pdw = 0;
	if (!LeeN(pg, prog, sizeof(pg)) || !LeeN(tb_mat, mat + 0x3d8, sizeof(tb_mat))) return m = NPrograma, false;
	const uint64_t vs = pg[0], psh = pg[4];
	uint32_t       bits = Campo<uint32_t>(tb_mat, 0x3f4 - 0x3d8);
	if (!Programa(vs, vh, vdw, vc) || !Programa(psh, ph, pdw, pc)) return m = NPrograma, false;
	// (12-10h) par por (VS, PS) en una cache directa del hilo (antes: 102 comparaciones por entrada)
	uint32_t par = EscenaPuraT::ParesN;
	{
		struct PC { uint64_t v = 0, p = 0; uint32_t par = 0; };
		thread_local PC pc_[512];
		PC& c = pc_[((vh * 0x9E3779B97F4A7C15ull) ^ ph) >> 55u];
		if (c.v == vh && c.p == ph && (vh | ph) != 0) {
			par = c.par;
		} else {
			for (uint32_t i = 0; i < EscenaPuraT::ParesN; ++i)
				if (EscenaPuraT::kPares[i].vs == vh && EscenaPuraT::kPares[i].ps == ph) par = i;
			c = {vh, ph, par};
		}
	}
	if (par == EscenaPuraT::ParesN) {
		// (12-10g) el DIBUJO apunta los pares que le faltan, con su codigo (como la LECTURA): el log de una partida normal
		// basta para que tools/rn/escena/gen.py los traduzca (linea "pares VS/PS de los CANDIDATOS" + "VS/PS codigo").
		NotaProg(g_vs, vh, vdw, vc, vs);
		NotaProg(g_ps, ph, pdw, pc, psh);
		NotaPar(vh, ph, bits);
		g_faltan.store(true, std::memory_order_relaxed);
		return m = NPar, false;
	}
	const auto& PV = EscenaPuraT::kProgs[EscenaPuraT::kPares[par].vi];
	const auto& PP = EscenaPuraT::kProgs[EscenaPuraT::kPares[par].pi];
	if (PV.dw != vdw || PP.dw != pdw) return m = NPar, false;
	if (((g_negra[par >> 6u].load(std::memory_order_relaxed) >> (par & 63u)) & 1u) != 0) return m = NDistinto, false;
	d.par = static_cast<uint8_t>(par);
	// CB del material [Ghidra 0xa84de0 -> 0x9113a0(ctx, mat+0x4b8)]: sin mezcla y el registro de DAT_02783000 conocido
	const int32_t m3e4 = Campo<int32_t>(tb_mat, 0x3e4 - 0x3d8), m3d8 = Campo<int32_t>(tb_mat, 0x3d8 - 0x3d8), m3e0 = Campo<int32_t>(tb_mat, 0x3e0 - 0x3d8);
	if (m3e4 == 7 || m3d8 == 7) return m = NCb, false;
	const uint64_t cb0 = Campo<uint64_t>(tb_mat, 0x4b8 - 0x3d8);
	const uint32_t cb1 = Campo<uint32_t>(tb_mat, 0x4c0 - 0x3d8);
	if (cx.cb_st < 0) cx.cb_st = Lee(cx.rb, kEb + kDatBlend) && Lee(cx.rc1, kEb + kDatCbB) ? 1 : 0; // (registros DAT_: por pase)
	if (cx.cb_st == 0) return m = NCb, false;
	const uint32_t rb = cx.rb, rc1 = cx.rc1;
	g_n.cb_reg0.store(rb, std::memory_order_relaxed), g_n.cb_reg1.store(rc1, std::memory_order_relaxed), g_n.cb_val1.store(cb1, std::memory_order_relaxed);
	const uint32_t blend = static_cast<uint32_t>(cb0 >> 32u);
	if (((rb & 0x3ffu) < 0x1e0u || (rb & 0x3ffu) > 0x1e7u) || ((blend >> 30u) & 1u) != 0) return m = NCb, false; // (CB_BLENDk_CONTROL.ENABLE)
	uint32_t wmask = 0;
	{
		uint32_t exp = 0; // (lo que exporta el PS: su mascara de MRT en la tabla)
		for (uint32_t t = 0; t < 6; ++t)
			if (((PP.mrt >> t) & 1u) != 0) exp |= (t < 4 ? 0x1u : t == 4 ? 0x3u : 0xfu) << (4u * t);
		const uint32_t r = rc1 & 0x3ffu;
		if (r == 0x8e) { // CB_TARGET_MASK: nibble por destino
			wmask = exp & cb1;
		} else if (r == 0x202) { // CB_COLOR_CONTROL: MODE normal y ROP3 copia
			if (((cb1 >> 4u) & 7u) != 1u || ((cb1 >> 16u) & 0xffu) != 0xccu) return m = NCb, false;
			wmask = exp;
		} else {
			return m = NCb, false;
		}
	}
	if (!Rasterizado(cx, rc, m3e0 == 2 ? 2u : m3e0 == 1 ? 1u : 0u, d)) return m = NRas, false;
	// tabla de usuario empaquetada [Ghidra 0xab57d0 + 0xabc4b0/0x9f80a0/0xa2c160/0xa84ee0 como rn-sombras-puras.cpp]
	uint64_t       pk[10] {};
	uint32_t       npk = 0;
	uint64_t       vt = 0;
	if (!Lee(vt, vtab + 0x58)) return m = NBits, false;
	bits &= 0x3ffu;
	for (uint32_t b = 0; b < 10; ++b) {
		if (((bits >> b) & 1u) == 0) continue;
		uint64_t x = static_cast<uint64_t>(rc[0x16 + b]);
		if (b == 0) x = vt;
		else if (b == 3) {
			x = Campo<uint64_t>(mb, 0);
		} else if (b == 4) {
			if (!ar.ok1a) return m = NBits, false;
			x = ar.r1a; // (mat+0x4e8 si mat+0x510 != 0; si no, el arrastrado: 0xa84ee0)
		} else if (b == 6) {
			uint64_t p40 = sb[4], glob = 0;
			if (p40 == 0 && (!Lee(glob, kEb + kGlob) || !Lee(p40, glob + 0x580))) return m = NBits, false;
			if (!Lee(x, p40 + 8)) return m = NBits, false;
		} else if (b == 9) {
			if (!ar.ok1f) return m = NBits, false;
			x = ar.r1f; // (item[5]+8 si item[5] != 0; si no, el arrastrado: 0xa2c160)
		} else if (b == 2 || b == 5 || b == 7) {
			// (ningun draw los toca: los del pase, ya en rc)
		}
		pk[npk++] = x & M48;
	}
	// indices [Ghidra 0xaba900 -> 0x914360; 0xaa1e20: 32 bits si (dword +4 & 0x3fff0000) == 0x40000]
	uint32_t iv1 = 0, dr[2] {};
	if (!Lee(iv1, cmesh + 8 + 4) || !LeeN(dr, drw + 0x38, 8)) return m = NIndices, false;
	d.inicio = dr[0], d.cuenta = dr[1];
	d.isz = (iv1 & 0x3fff0000u) == 0x40000u ? 4u : 2u;
	const bool lim = Limpio();
	if (lim) { // (12-11j) LIMPIO: nada de MallasPuras; lo necesario para releer y resolver en el ancla
		uint32_t i0 = 0;
		if (!Lee(i0, cmesh + 8)) return m = NIndices, false;
		d.ib_a = uint64_t {i0} | (uint64_t {iv1 & 0xffffu} << 32u);
		if (d.ib_a == 0 && d.cuenta != 0) return m = NIndices, false;
		std::memcpy(d.pk, pk, sizeof(pk));
		d.npk = static_cast<uint8_t>(npk), d.pase = pase, d.mat = mat, d.vsp = vs, d.psp = psh, d.cmesh = cmesh, d.drw = drw;
	}
	if (d.cuenta != 0 && !lim) {
		uint64_t                 ibytes = 0;
		const MallasPuras::Vista vi     = cx.Ranura0(cmesh, &ibytes);
		if (!vi) {
			{
				const uint64_t sl = cmesh + MallaNativa::SlotFirst;
				uint32_t       fl = 0, nb = 0;
				const uint32_t er = Lee(fl, sl + 0x18) && Lee(nb, sl + 0x20) && (fl & MallaNativa::ExternFlag) != 0 && nb != 0
				                        ? MallaNativa::EstadoRango(MallaNativa::VsharpBase(sl), nb) : 6u;
				g_n.malla[0][er].fetch_add(1, std::memory_order_relaxed);
				if (er == 0 && (fl & MallaNativa::ExternFlag) != 0 && MallaNativa::RegistrarAlias(cmesh, MallaNativa::VsharpBase(sl), nb, true))
					g_m_alta.fetch_add(1, std::memory_order_relaxed);
				else if (er == 2 && MallaNativa::Urgente(MallaNativa::VsharpBase(sl)))
					g_m_urgente.fetch_add(1, std::memory_order_relaxed);
			}
			MallasPuras::PedirRanura(cmesh, 0);
			return m = NMalla, false;
		}
		if ((uint64_t {d.inicio} + d.cuenta) * d.isz > ibytes || vi.offset % d.isz != 0) return m = NIndices, false;
		d.ib = reinterpret_cast<VkBuffer>(RnSombras::BufferHandle(vi.buffer));
		d.io = vi.offset;
		if (d.ib == VK_NULL_HANDLE) return m = NMalla, false;
	}
	if (!Describir(PV, pk, npk, d.uv, d.nuv, d, true, fj, m, hay_an ? &an : nullptr, cmesh, &cx, &PP, lim ? 1 : 0)) return false;
	if (!Describir(PP, pk, npk, d.up, d.nup, d, false, fj, m, hay_an ? &an : nullptr, cmesh, &cx, &PV, lim ? 1 : 0)) return false;
	if (lim) { // (12-11j) sin VkBuffer hasta el ancla: lo que tiene que haber es la direccion
		for (uint32_t k = 0; k < d.nfl; ++k)
			if (d.fl[k].a == 0 || d.fl[k].n == 0) return m = NMalla, false;
		for (uint32_t k = 0; k < d.nflp; ++k)
			if (d.flp[k].a == 0 || d.flp[k].n == 0) return m = NMalla, false;
		for (uint32_t k = 0; k < d.ntx; ++k)
			if (d.tx[k].vista == VK_NULL_HANDLE || d.tx[k].mu == VK_NULL_HANDLE) return m = NTextura, false;
		d.wmask = wmask;
		d.pipe = Pipeline(par, wmask, ps);
		if (d.pipe == VK_NULL_HANDLE) return m = NPipeline, false;
		return true;
	}
	// (12-10g, CRASH del log 20261210-053926-396: lectura de 0x1c8 dentro del driver desde GrabarDraws) ningun handle nulo
	// llega a vkCmdPushDescriptorSetKHR: BufferHandle de un bloque sin VkBuffer (o liberado) da 0 y los flujos con hueco
	// (flujo 2 sin flujo 1) dejaban {VK_NULL_HANDLE} en medio. Un draw asi va al juego (malla) en vez de grabarse.
	for (uint32_t k = 0; k < d.nfl; ++k)
		if ((d.fl[k].b == VK_NULL_HANDLE && d.fl[k].src == 0) || d.fl[k].n == 0) return m = NMalla, false;
	for (uint32_t k = 0; k < d.nflp; ++k)
		if (d.flp[k].b == VK_NULL_HANDLE || d.flp[k].n == 0) return m = NMalla, false;
	for (uint32_t k = 0; k < d.ntx; ++k)
		if (d.tx[k].vista == VK_NULL_HANDLE || d.tx[k].mu == VK_NULL_HANDLE) return m = NTextura, false;
	d.pipe = Pipeline(par, wmask, ps);
	if (d.pipe == VK_NULL_HANDLE) return m = NPipeline, false;
	return true;
}

// ---- grabacion de un tramo (lista de rn-envio) ----
void DestruirVista(void* v) {
	if (v != nullptr && RnEnvio::g_dev.device != VK_NULL_HANDLE)
		RnEnvio::D().vkDestroyImageView(RnEnvio::g_dev.device, reinterpret_cast<VkImageView>(v), nullptr);
}
VkImageView Vista(RnEnvio::Lista* l, uint64_t imagen, VkFormat f, uint32_t capa, VkImageAspectFlags asp) {
	VkImageViewCreateInfo ci {VK_STRUCTURE_TYPE_IMAGE_VIEW_CREATE_INFO};
	ci.image            = reinterpret_cast<VkImage>(imagen);
	ci.viewType         = VK_IMAGE_VIEW_TYPE_2D;
	ci.format           = f;
	ci.subresourceRange = {asp, 0, 1, capa, 1};
	VkImageView v       = VK_NULL_HANDLE;
	if (RnEnvio::D().vkCreateImageView(RnEnvio::g_dev.device, &ci, nullptr, &v) != VK_SUCCESS) return VK_NULL_HANDLE;
	RnEnvio::AlReciclar(l, &DestruirVista, reinterpret_cast<void*>(v));
	return v;
}

// (12-10) Cache de vistas de los destinos: antes 7 vkCreateImageView (+ 7 vkDestroyImageView al reciclar) por LISTA, el
// grueso de los 42.7 us por draw nativo del log 20261210-030728-406 (1.2 draws por lista). La clave lleva Image::serial
// del emulador (unico por objeto imagen: un VkImage destruido y otro con el mismo valor tienen serial distinto) y lo que
// define la vista; la imagen esta viva al grabar (la acaba de dar NatEscenaBuscar). Se crean una vez por destino del
// G-buffer (y por recreacion: cambio de resolucion); las expulsadas (LRU, > 48) se destruyen al reciclar esta lista.
struct VistaCache {
	struct E {
		uint64_t    serial = 0, imagen = 0, uso = 0;
		uint32_t    formato = 0, capa = 0, asp = 0, ancho = 0, alto = 0, capas = 0;
		VkImageView v = VK_NULL_HANDLE;
	};
	std::mutex     mx;
	std::vector<E> e;
	uint64_t       reloj = 0;
	std::atomic<uint64_t> creadas {0}, reusadas {0};
	std::atomic<uint64_t> expulsiones {0}; // (12-10n) vistas expulsadas (LRU): invalida el juego de vistas recordado por hilo
	std::atomic<uint64_t> juego_reusado {0};
};
VistaCache& g_vc = *new VistaCache;
VkImageView VistaDe(RnEnvio::Lista* l, const EscenaPuraReg::Imagen& im, VkFormat f, uint32_t capa, VkImageAspectFlags asp) {
	if (im.serial == 0) return Vista(l, im.imagen, f, capa, asp); // (sin serial: por lista, como antes)
	std::lock_guard lk(g_vc.mx);
	++g_vc.reloj;
	for (auto& x: g_vc.e)
		if (x.serial == im.serial && x.imagen == im.imagen && x.formato == static_cast<uint32_t>(f) && x.capa == capa && x.asp == asp &&
		    x.ancho == im.ancho && x.alto == im.alto && x.capas == im.capas) {
			x.uso = g_vc.reloj;
			g_vc.reusadas.fetch_add(1, std::memory_order_relaxed);
			return x.v;
		}
	VkImageViewCreateInfo ci {VK_STRUCTURE_TYPE_IMAGE_VIEW_CREATE_INFO};
	ci.image            = reinterpret_cast<VkImage>(im.imagen);
	ci.viewType         = VK_IMAGE_VIEW_TYPE_2D;
	ci.format           = f;
	ci.subresourceRange = {asp, 0, 1, capa, 1};
	VkImageView v       = VK_NULL_HANDLE;
	if (RnEnvio::D().vkCreateImageView(RnEnvio::g_dev.device, &ci, nullptr, &v) != VK_SUCCESS) return VK_NULL_HANDLE;
	g_vc.creadas.fetch_add(1, std::memory_order_relaxed);
	if (g_vc.e.size() >= 48) {
		size_t viejo = 0;
		for (size_t i = 1; i < g_vc.e.size(); ++i)
			if (g_vc.e[i].uso < g_vc.e[viejo].uso) viejo = i;
		g_vc.expulsiones.fetch_add(1, std::memory_order_release);
		RnEnvio::AlReciclar(l, &DestruirVista, reinterpret_cast<void*>(g_vc.e[viejo].v));
		g_vc.e.erase(g_vc.e.begin() + static_cast<std::ptrdiff_t>(viejo));
	}
	g_vc.e.push_back({im.serial, im.imagen, g_vc.reloj, static_cast<uint32_t>(f), capa, static_cast<uint32_t>(asp), im.ancho, im.alto, im.capas, v});
	return v;
}

// (verificacion de desarrollo) muestras de los 6 destinos: 64 pixeles en rejilla, 4 bytes (RT0..3, RT4) / 8 bytes (RT5)
constexpr uint32_t kMuestras = 64;
struct Verif {
	VkBuffer              b[2] {};
	VmaAllocation         a[2] {};
	void*                 cpu[2] {};
	std::atomic<int>      refs {0};    // (listas que la usan: la ultima en reciclarse compara y la suelta)
	std::atomic<bool>     b_ok {false}; // (la lista B se asocio: hay copia del emulador)
	uint32_t              ancho = 0, alto = 0;
	uint64_t              pares[4] {}; // (pares VS/PS del tramo)
};
constexpr VkDeviceSize kVerifBytes = kMuestras * (5 * 4 + 8);
void CopiarMuestras(VkCommandBuffer cb, const Pase& p, VkBuffer dst) {
	const auto& D = RnEnvio::D();
	VkImageMemoryBarrier2 ib[3] {};
	for (uint32_t i = 0; i < 3; ++i) {
		ib[i].sType               = VK_STRUCTURE_TYPE_IMAGE_MEMORY_BARRIER_2;
		ib[i].srcStageMask        = VK_PIPELINE_STAGE_2_COLOR_ATTACHMENT_OUTPUT_BIT;
		ib[i].srcAccessMask       = VK_ACCESS_2_COLOR_ATTACHMENT_WRITE_BIT;
		ib[i].dstStageMask        = VK_PIPELINE_STAGE_2_TRANSFER_BIT;
		ib[i].dstAccessMask       = VK_ACCESS_2_TRANSFER_READ_BIT;
		ib[i].oldLayout           = VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL;
		ib[i].newLayout           = VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL;
		ib[i].srcQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED;
		ib[i].dstQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED;
		ib[i].image               = reinterpret_cast<VkImage>(p.rt[i].imagen);
		ib[i].subresourceRange    = {VK_IMAGE_ASPECT_COLOR_BIT, 0, 1, 0, i == 0 ? 4u : 1u};
	}
	VkDependencyInfo di {VK_STRUCTURE_TYPE_DEPENDENCY_INFO};
	di.imageMemoryBarrierCount = 3;
	di.pImageMemoryBarriers    = ib;
	D.vkCmdPipelineBarrier2(cb, &di);
	VkBufferImageCopy rg[kMuestras];
	VkDeviceSize      at = 0;
	for (uint32_t i = 0; i < 6; ++i) {
		const uint32_t img = i < 4 ? 0u : i - 3u, bpp = i == 5 ? 8u : 4u;
		for (uint32_t k = 0; k < kMuestras; ++k) {
			VkBufferImageCopy& r = rg[k];
			r                    = {};
			r.bufferOffset       = at;
			r.imageSubresource   = {VK_IMAGE_ASPECT_COLOR_BIT, 0, i < 4 ? i : 0u, 1};
			r.imageOffset        = {static_cast<int32_t>((k % 8u) * p.ancho / 8u + p.ancho / 16u), static_cast<int32_t>((k / 8u) * p.alto / 8u + p.alto / 16u), 0};
			r.imageExtent        = {1, 1, 1};
			at += bpp;
		}
		D.vkCmdCopyImageToBuffer(cb, reinterpret_cast<VkImage>(p.rt[img].imagen), VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL, dst, kMuestras, rg);
	}
	for (uint32_t i = 0; i < 3; ++i) {
		std::swap(ib[i].oldLayout, ib[i].newLayout);
		ib[i].srcStageMask  = VK_PIPELINE_STAGE_2_TRANSFER_BIT;
		ib[i].srcAccessMask = VK_ACCESS_2_NONE;
		ib[i].dstStageMask  = VK_PIPELINE_STAGE_2_COLOR_ATTACHMENT_OUTPUT_BIT;
		ib[i].dstAccessMask = VK_ACCESS_2_COLOR_ATTACHMENT_READ_BIT | VK_ACCESS_2_COLOR_ATTACHMENT_WRITE_BIT;
	}
	D.vkCmdPipelineBarrier2(cb, &di);
}
void VerifComparar(void* p) {
	auto* v = static_cast<Verif*>(p);
	if (v->refs.fetch_sub(1, std::memory_order_acq_rel) > 1) return;
	auto  al = RnEnvio::g_dev.allocator;
	if (v->b_ok.load(std::memory_order_acquire) && v->cpu[0] != nullptr && v->cpu[1] != nullptr) {
		(void)vmaInvalidateAllocation(al, v->a[0], 0, VK_WHOLE_SIZE);
		(void)vmaInvalidateAllocation(al, v->a[1], 0, VK_WHOLE_SIZE);
		const auto* x = static_cast<const uint8_t*>(v->cpu[0]);
		const auto* y = static_cast<const uint8_t*>(v->cpu[1]);
		VkDeviceSize at = 0;
		bool         mal = false;
		for (uint32_t i = 0; i < 6; ++i) {
			const uint32_t bpp = i == 5 ? 8u : 4u;
			for (uint32_t k = 0; k < kMuestras; ++k, at += bpp)
				if (std::memcmp(x + at, y + at, bpp) != 0) {
					g_n.verif_mal[i].fetch_add(1, std::memory_order_relaxed);
					mal = true;
					if (!g_dif_dicho.exchange(true, std::memory_order_acq_rel)) {
						uint64_t a = 0, b = 0;
						std::memcpy(&a, x + at, bpp);
						std::memcpy(&b, y + at, bpp);
						size_t t = static_cast<size_t>(std::snprintf(
						    g_dif_txt, sizeof(g_dif_txt), "RT%u x %u y %u (de %ux%u): nativo 0x%llx, juego 0x%llx | pares del tramo:", i,
						    (k % 8u) * v->ancho / 8u + v->ancho / 16u, (k / 8u) * v->alto / 8u + v->alto / 16u, v->ancho, v->alto,
						    static_cast<unsigned long long>(a), static_cast<unsigned long long>(b)));
						for (uint32_t q = 0; q < EscenaPuraT::ParesN && t < sizeof(g_dif_txt) - 40; ++q)
							if (((v->pares[q >> 6u] >> (q & 63u)) & 1u) != 0)
								t += static_cast<size_t>(std::snprintf(g_dif_txt + t, sizeof(g_dif_txt) - t, " %u(VS %016llx PS %016llx)", q,
								                                       static_cast<unsigned long long>(EscenaPuraT::kPares[q].vs),
								                                       static_cast<unsigned long long>(EscenaPuraT::kPares[q].ps)));
					}
				}
		}
		if (mal)
			for (uint32_t w = 0; w < 4; ++w) g_negra[w].fetch_or(v->pares[w], std::memory_order_relaxed);
		g_n.verif_px.fetch_add(kMuestras, std::memory_order_relaxed);
		g_n.verif_n.fetch_add(1, std::memory_order_relaxed);
	}
	for (uint32_t i = 0; i < 2; ++i)
		if (v->b[i] != VK_NULL_HANDLE) vmaDestroyBuffer(al, v->b[i], v->a[i]);
	delete v;
}
Verif* VerifNueva() {
	auto* v = new Verif;
	for (uint32_t i = 0; i < 2; ++i) {
		VkBufferCreateInfo b {VK_STRUCTURE_TYPE_BUFFER_CREATE_INFO};
		b.size  = kVerifBytes;
		b.usage = VK_BUFFER_USAGE_TRANSFER_DST_BIT;
		VmaAllocationCreateInfo a {};
		a.usage = VMA_MEMORY_USAGE_AUTO_PREFER_HOST;
		a.flags = VMA_ALLOCATION_CREATE_HOST_ACCESS_RANDOM_BIT | VMA_ALLOCATION_CREATE_MAPPED_BIT;
		VmaAllocationInfo info {};
		if (vmaCreateBuffer(RnEnvio::g_dev.allocator, &b, &a, &v->b[i], &v->a[i], &info) != VK_SUCCESS) {
			v->b[i] = VK_NULL_HANDLE;
			v->refs.store(1);
			VerifComparar(v);
			return nullptr;
		}
		v->cpu[i] = info.pMappedData;
	}
	return v;
}

void SoltarMallas(Fijadas& fj) {
	for (void* b: fj.b) MallasPuras::Soltar(b);
	fj.b.clear();
	for (uint64_t c: fj.pieles) PielSombras::Soltar(c);
	fj.pieles.clear();
	fj.holds.clear();
}
void PielSoltarCb(void* p) { PielSombras::Soltar(reinterpret_cast<uint64_t>(p)); }

// Los destinos que la lista deja como adjuntos (el hilo de render los transita antes de ejecutarla, EscenaPuraAntes).
void Destinos(const Pase& p, EscenaPuraReg::Info& in) {
	const uint64_t ac = VK_ACCESS_2_COLOR_ATTACHMENT_READ_BIT | VK_ACCESS_2_COLOR_ATTACHMENT_WRITE_BIT;
	for (uint32_t i = 0; i < 3; ++i) in.dst[in.ndst++] = {p.dir[i], p.rt[i].imagen, VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL, ac};
	in.dst[in.ndst++] = {p.dir_prof, p.prof.imagen, VK_IMAGE_LAYOUT_DEPTH_STENCIL_ATTACHMENT_OPTIMAL,
	                     VK_ACCESS_2_DEPTH_STENCIL_ATTACHMENT_READ_BIT | VK_ACCESS_2_DEPTH_STENCIL_ATTACHMENT_WRITE_BIT};
}

// (lista nueva) Fijaciones de la entrada a la lista: se sueltan cuando la GPU acabo con ella (AlReciclar).
RnEnvio::Lista* AbrirLista(Fijadas& fj, Pins* pins) {
	RnEnvio::Lista* l = RnEnvio::Abrir("escena-pura", true);
	if (l == nullptr) return nullptr;
	for (void* b: fj.b) RnEnvio::AlReciclar(l, &MallasPuras::SoltarCb, b);
	fj.b.clear();
	if (pins != nullptr) { // (12-10m) las fijaciones de malla del pase: UNA referencia por lista (un solo AlReciclar)
		pins->refs.fetch_add(1, std::memory_order_acq_rel);
		RnEnvio::AlReciclar(l, &PinsSoltar, pins);
	}
	for (uint64_t c: fj.pieles) RnEnvio::AlReciclar(l, &PielSoltarCb, reinterpret_cast<void*>(c)); // (cuando la GPU acabo)
	fj.pieles.clear();
	return l;
}
// Las vistas de los destinos del pase (una vez por lista: valen para todos sus segmentos).
struct Vistas {
	VkImageView cv[6] {};
	VkImageView dv   = VK_NULL_HANDLE;
	bool        sten = false;
};
// (12-10n) 'abrir+vistas 9.56 us por lista' (log 20261210-080233-151): 7 VistaDe (cerrojo + busqueda en la cache) por lista,
// con los mismos destinos del G-buffer en todos los pases. El hilo recuerda el ultimo juego de vistas con la identidad de sus
// 4 imagenes (serial del emulador: unico por objeto imagen vivo, imagen, formato, tamano, capas); vale mientras la cache no
// haya expulsado ninguna vista (expulsiones sin cambiar: ninguna de esas vistas se ha destruido ni va a destruirse).
struct VistasRec {
	uint64_t id[4][4] {};
	uint64_t expulsiones = ~0ull;
	Vistas   v;
};
inline void VistasId(const Pase& p, uint64_t id[4][4]) {
	const EscenaPuraReg::Imagen* im[4] = {&p.rt[0], &p.rt[1], &p.rt[2], &p.prof};
	for (uint32_t i = 0; i < 4; ++i)
		id[i][0] = im[i]->serial, id[i][1] = im[i]->imagen, id[i][2] = uint64_t {im[i]->formato} | uint64_t {im[i]->capas} << 32u,
		id[i][3] = uint64_t {im[i]->ancho} | uint64_t {im[i]->alto} << 32u;
}
bool CrearVistasLento(RnEnvio::Lista* l, const Pase& p, Vistas& v);
bool CrearVistas(RnEnvio::Lista* l, const Pase& p, Vistas& v) {
	thread_local VistasRec r;
	uint64_t               id[4][4];
	VistasId(p, id);
	const bool con_serial = id[0][0] != 0 && id[1][0] != 0 && id[2][0] != 0 && id[3][0] != 0;
	const uint64_t ex = g_vc.expulsiones.load(std::memory_order_acquire);
	if (con_serial && r.expulsiones == ex && std::memcmp(r.id, id, sizeof(id)) == 0) {
		v = r.v;
		g_vc.juego_reusado.fetch_add(1, std::memory_order_relaxed);
		return true;
	}
	if (!CrearVistasLento(l, p, v)) return false;
	if (con_serial) std::memcpy(r.id, id, sizeof(id)), r.expulsiones = ex, r.v = v;
	else r.expulsiones = ~0ull;
	return true;
}
bool CrearVistasLento(RnEnvio::Lista* l, const Pase& p, Vistas& v) {
	v.cv[0] = VistaDe(l, p.rt[0], VK_FORMAT_R32_UINT, 0, VK_IMAGE_ASPECT_COLOR_BIT);
	v.cv[1] = VistaDe(l, p.rt[0], VK_FORMAT_R32_UINT, 1, VK_IMAGE_ASPECT_COLOR_BIT);
	v.cv[2] = VistaDe(l, p.rt[0], VK_FORMAT_R32_UINT, 2, VK_IMAGE_ASPECT_COLOR_BIT);
	v.cv[3] = VistaDe(l, p.rt[0], VK_FORMAT_R32_UINT, 3, VK_IMAGE_ASPECT_COLOR_BIT);
	v.cv[4] = VistaDe(l, p.rt[1], static_cast<VkFormat>(p.rt[1].formato), 0, VK_IMAGE_ASPECT_COLOR_BIT);
	v.cv[5] = VistaDe(l, p.rt[2], static_cast<VkFormat>(p.rt[2].formato), 0, VK_IMAGE_ASPECT_COLOR_BIT);
	v.sten  = p.prof.formato == VK_FORMAT_D32_SFLOAT_S8_UINT;
	v.dv    = VistaDe(l, p.prof, static_cast<VkFormat>(p.prof.formato), 0, VK_IMAGE_ASPECT_DEPTH_BIT | (v.sten ? VK_IMAGE_ASPECT_STENCIL_BIT : 0u));
	bool ok = v.dv != VK_NULL_HANDLE;
	for (VkImageView x: v.cv) ok = ok && x != VK_NULL_HANDLE;
	return ok;
}
// Graba los draws [dib, dib + n) en el tramo de comandos en curso de `l` (barrera, BeginRendering ... EndRendering). Cada
// segmento es un buffer propio: estado (pipeline, descriptores, dinamico) desde cero. false: la lista no vale (descartarla).
// (12-11j) cb_in != nulo: grabacion en el ANCLA (Llamada de rn-envio, hilo de render) con el UBO ya escrito por AnclaPrep
// en lo reservado al grabar (d.u_cpu): no se sube nada al anillo desde este hilo.
bool GrabarDraws(RnEnvio::Lista* l, const Pase& p, const Vistas& vs, const Dib* dib, size_t n, VkCommandBuffer cb_in = VK_NULL_HANDLE) {
	const auto&        D    = RnEnvio::D();
	const VkImageView* cv   = vs.cv;
	const VkImageView  dv   = vs.dv;
	const bool         sten = vs.sten;
	const uint64_t        tg0 = AhoraNs();
	const VkCommandBuffer cb = cb_in != VK_NULL_HANDLE ? cb_in : RnEnvio::Comandos(l);
	if (cb == VK_NULL_HANDLE) return false;
	{
		VkMemoryBarrier2 mb {VK_STRUCTURE_TYPE_MEMORY_BARRIER_2};
		mb.srcStageMask  = VK_PIPELINE_STAGE_2_COLOR_ATTACHMENT_OUTPUT_BIT | VK_PIPELINE_STAGE_2_EARLY_FRAGMENT_TESTS_BIT |
		                  VK_PIPELINE_STAGE_2_LATE_FRAGMENT_TESTS_BIT | VK_PIPELINE_STAGE_2_TRANSFER_BIT | VK_PIPELINE_STAGE_2_COMPUTE_SHADER_BIT;
		mb.srcAccessMask = VK_ACCESS_2_COLOR_ATTACHMENT_WRITE_BIT | VK_ACCESS_2_DEPTH_STENCIL_ATTACHMENT_WRITE_BIT |
		                   VK_ACCESS_2_TRANSFER_WRITE_BIT | VK_ACCESS_2_SHADER_STORAGE_WRITE_BIT;
		mb.dstStageMask  = VK_PIPELINE_STAGE_2_COLOR_ATTACHMENT_OUTPUT_BIT | VK_PIPELINE_STAGE_2_EARLY_FRAGMENT_TESTS_BIT |
		                  VK_PIPELINE_STAGE_2_LATE_FRAGMENT_TESTS_BIT | VK_PIPELINE_STAGE_2_VERTEX_SHADER_BIT |
		                  VK_PIPELINE_STAGE_2_FRAGMENT_SHADER_BIT | VK_PIPELINE_STAGE_2_INDEX_INPUT_BIT |
		                  VK_PIPELINE_STAGE_2_VERTEX_ATTRIBUTE_INPUT_BIT; // (6: salida del skinning de este fotograma)
		mb.dstAccessMask = VK_ACCESS_2_COLOR_ATTACHMENT_READ_BIT | VK_ACCESS_2_COLOR_ATTACHMENT_WRITE_BIT |
		                   VK_ACCESS_2_DEPTH_STENCIL_ATTACHMENT_READ_BIT | VK_ACCESS_2_DEPTH_STENCIL_ATTACHMENT_WRITE_BIT |
		                   VK_ACCESS_2_SHADER_READ_BIT | VK_ACCESS_2_INDEX_READ_BIT | VK_ACCESS_2_UNIFORM_READ_BIT |
		                   VK_ACCESS_2_VERTEX_ATTRIBUTE_READ_BIT | VK_ACCESS_2_SHADER_STORAGE_READ_BIT;
		VkDependencyInfo di {VK_STRUCTURE_TYPE_DEPENDENCY_INFO};
		di.memoryBarrierCount = 1;
		di.pMemoryBarriers    = &mb;
		D.vkCmdPipelineBarrier2(cb, &di);
	}
	VkRenderingAttachmentInfo ca[6] {};
	for (uint32_t i = 0; i < 6; ++i) {
		ca[i].sType       = VK_STRUCTURE_TYPE_RENDERING_ATTACHMENT_INFO;
		ca[i].imageView   = cv[i];
		ca[i].imageLayout = VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL;
		ca[i].loadOp      = VK_ATTACHMENT_LOAD_OP_LOAD;
		ca[i].storeOp     = VK_ATTACHMENT_STORE_OP_STORE;
	}
	VkRenderingAttachmentInfo dep {VK_STRUCTURE_TYPE_RENDERING_ATTACHMENT_INFO};
	dep.imageView   = dv;
	dep.imageLayout = VK_IMAGE_LAYOUT_DEPTH_STENCIL_ATTACHMENT_OPTIMAL;
	dep.loadOp      = VK_ATTACHMENT_LOAD_OP_LOAD;
	dep.storeOp     = VK_ATTACHMENT_STORE_OP_STORE;
	VkRenderingInfo ri {VK_STRUCTURE_TYPE_RENDERING_INFO};
	ri.renderArea.extent    = {p.ancho, p.alto};
	ri.layerCount           = 1;
	ri.colorAttachmentCount = 6;
	ri.pColorAttachments    = ca;
	ri.pDepthAttachment     = &dep;
	ri.pStencilAttachment   = sten ? &dep : nullptr;
	D.vkCmdBeginRendering(cb, &ri);
	// (viewport del juego: 0..ancho x 0..alto con la y hacia abajo, como renderDraw.cpp: y = yoffset - yscale, alto = 2 * yscale)
	const VkViewport vp {0.0f, static_cast<float>(p.alto), static_cast<float>(p.ancho), -static_cast<float>(p.alto), 0.0f, 1.0f};
	const VkRect2D   sc {{0, 0}, {p.ancho, p.alto}};
	D.vkCmdSetViewport(cb, 0, 1, &vp);
	D.vkCmdSetScissor(cb, 0, 1, &sc);
	const uint64_t tg1 = AhoraNs();
	uint64_t       ndraws = 0;
	VkPipeline pipe = VK_NULL_HANDLE;
	uint64_t   ras  = ~0ull;
	// lo ultimo empujado por enlace (los descriptores empujados se conservan entre draws: solo se empuja lo que cambia)
	VkDescriptorBufferInfo bi[2 + kMaxFlujos] {}, bp[kMaxFlujos] {};
	VkDescriptorImageInfo  ii[kMaxTex] {};
	VkDescriptorBufferInfo prev_b[2 + kMaxFlujos] {}, prev_p[kMaxFlujos] {};
	VkDescriptorImageInfo  prev_i[kMaxTex] {};
	bool                   hay_prev = false;
	VkBuffer               ib_ult   = VK_NULL_HANDLE;
	VkDeviceSize           io_ult   = 0;
	uint32_t               isz_ult  = 0;
	for (size_t q = 0; q < n; ++q) {
		const Dib& d = dib[q];
		if (d.cuenta == 0) continue; // (DrawIndexOffset de 0 indices: nada que dibujar)
		if (d.pipe == VK_NULL_HANDLE || d.ib == VK_NULL_HANDLE) continue; // (12-10g: nunca un handle nulo al driver)
		if (d.pipe != pipe) {
			D.vkCmdBindPipeline(cb, VK_PIPELINE_BIND_POINT_GRAPHICS, d.pipe);
			pipe     = d.pipe;
			hay_prev = false; // (otro pipeline: se empuja todo otra vez)
		}
		uint32_t ct = 0, pd = 0;
		std::memcpy(&ct, &d.cte, 4);
		std::memcpy(&pd, &d.pend, 4);
		const uint64_t r = (uint64_t {d.cull} | uint64_t {d.cara} << 2u | uint64_t {d.bias} << 3u) ^ (uint64_t {ct} << 4u) ^ (uint64_t {pd} << 32u);
		if (r != ras) {
			ras = r;
			D.vkCmdSetCullMode(cb, d.cull);
			D.vkCmdSetFrontFace(cb, static_cast<VkFrontFace>(d.cara));
			D.vkCmdSetDepthBiasEnable(cb, d.bias != 0 ? VK_TRUE : VK_FALSE);
			D.vkCmdSetDepthBias(cb, d.cte, 0.0f, d.pend);
		}
		const VkDeviceSize ov = (4u * uint64_t {d.nuv} + 255u) & ~VkDeviceSize {255};
		RnEnvio::Subida    su;
		if (d.u_cpu != nullptr) { // (12-11j, LIMPIO) reservado al grabar, escrito en el ancla
			su.cpu = d.u_cpu, su.bufer = d.u_b, su.offset = d.u_o;
		} else {
			su = RnEnvio::Subir(l, 4u * (uint64_t {d.nuv} + 64u + d.nup), 256);
			if (su.cpu == nullptr) {
				D.vkCmdEndRendering(cb);
				return false;
			}
			std::memcpy(su.cpu, d.uv, 4u * d.nuv);
			std::memcpy(static_cast<uint8_t*>(su.cpu) + ov, d.up, 4u * d.nup);
		}
		bi[0] = {su.bufer, su.offset, std::max<VkDeviceSize>(16, 4u * d.nuv)};
		bi[1] = {su.bufer, su.offset + ov, std::max<VkDeviceSize>(16, 4u * d.nup)};
		for (uint32_t k = 0; k < d.nfl; ++k) {
			bi[2 + k] = {d.fl[k].b, d.fl[k].o, d.fl[k].n};
			if (d.fl[k].src == 0) continue;
			// (6) animada de CPU: los bytes de la fuente de la cola de este fotograma al anillo (lo que el DMA deja en el destino)
			const RnEnvio::Subida sv = RnEnvio::Subir(l, d.fl[k].n, 256);
			if (sv.cpu == nullptr || !LeeN(sv.cpu, d.fl[k].src, d.fl[k].n)) {
				D.vkCmdEndRendering(cb);
				return false;
			}
			bi[2 + k] = {sv.bufer, sv.offset, d.fl[k].n};
		}
		for (uint32_t k = 0; k < d.ntx; ++k) ii[k] = {d.tx[k].mu, d.tx[k].vista, VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL};
		for (uint32_t k = 0; k < d.nflp; ++k) bp[k] = {d.flp[k].b, d.flp[k].o, d.flp[k].n};
		VkWriteDescriptorSet w[2 + kMaxFlujos + kMaxTex + kMaxFlujos] {};
		uint32_t             nw = 0;
		for (uint32_t k = 0; k < 2u + d.nfl; ++k) {
			if (hay_prev && k >= 2 && prev_b[k].buffer == bi[k].buffer && prev_b[k].offset == bi[k].offset && prev_b[k].range == bi[k].range) continue;
			w[nw]                 = {VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET};
			w[nw].dstBinding      = k;
			w[nw].descriptorCount = 1;
			w[nw].descriptorType  = k < 2 ? VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER : VK_DESCRIPTOR_TYPE_STORAGE_BUFFER;
			w[nw].pBufferInfo     = &bi[k];
			prev_b[k]             = bi[k];
			++nw;
		}
		for (uint32_t k = 0; k < d.nflp; ++k) {
			if (hay_prev && prev_p[k].buffer == bp[k].buffer && prev_p[k].offset == bp[k].offset && prev_p[k].range == bp[k].range) continue;
			w[nw]                 = {VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET};
			w[nw].dstBinding      = 26 + k;
			w[nw].descriptorCount = 1;
			w[nw].descriptorType  = VK_DESCRIPTOR_TYPE_STORAGE_BUFFER;
			w[nw].pBufferInfo     = &bp[k];
			prev_p[k]             = bp[k];
			++nw;
		}
		for (uint32_t k = 0; k < d.ntx; ++k) {
			if (hay_prev && prev_i[k].imageView == ii[k].imageView && prev_i[k].sampler == ii[k].sampler) continue;
			w[nw]                 = {VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET};
			w[nw].dstBinding      = 10 + k;
			w[nw].descriptorCount = 1;
			w[nw].descriptorType  = VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER;
			w[nw].pImageInfo      = &ii[k];
			prev_i[k]             = ii[k];
			++nw;
		}
		hay_prev = true;
		D.vkCmdPushDescriptorSetKHR(cb, VK_PIPELINE_BIND_POINT_GRAPHICS, g_vk.layout, 0, nw, w);
		if (d.ib != ib_ult || d.io != io_ult || d.isz != isz_ult) { // (12-10m) indices solo si cambian (submallas de una CMesh)
			D.vkCmdBindIndexBuffer(cb, d.ib, d.io, d.isz == 4 ? VK_INDEX_TYPE_UINT32 : VK_INDEX_TYPE_UINT16);
			ib_ult = d.ib, io_ult = d.io, isz_ult = d.isz;
		}
		D.vkCmdDrawIndexed(cb, d.cuenta, 1, d.inicio, 0, 0);
		++ndraws;
	}
	const uint64_t tg2 = AhoraNs();
	D.vkCmdEndRendering(cb);
	g_n.g_seg.fetch_add((tg1 - tg0) + (AhoraNs() - tg2), std::memory_order_relaxed);
	g_n.g_draws_ns.fetch_add(tg2 - tg1, std::memory_order_relaxed);
	g_n.g_draws.fetch_add(ndraws, std::memory_order_relaxed);
	g_n.g_segs.fetch_add(1, std::memory_order_relaxed);
	return true;
}

// Graba los draws [ini, fin) en una lista nueva. nullptr: no se pudo (nada grabado: el emulador traduce su PM4).
RnEnvio::Lista* Grabar(const Pase& p, const Dib* dib, size_t n, Fijadas& fj, Verif* verif, Pins* pins) {
	RnEnvio::Lista* l = AbrirLista(fj, pins);
	if (l == nullptr) return nullptr;
	Vistas vs;
	if (!CrearVistas(l, p, vs)) {
		RnEnvio::Descartar(l);
		return nullptr;
	}
	// (12-10g) con verificacion la lista va DETRAS del tramo que dibujo el emulador: copia lo suyo (b[1]), dibuja lo nativo
	// encima (EQUAL contra el prepaso: los mismos pixeles) y copia lo nativo (b[0]). Lo visible es siempre lo nativo, como en
	// los pases sin verificar: VERIFICAR ya no hace alternar la imagen 1 de cada N pases (parpadeo).
	if (verif != nullptr) CopiarMuestras(RnEnvio::Comandos(l), p, verif->b[1]);
	if (!GrabarDraws(l, p, vs, dib, n)) {
		RnEnvio::Descartar(l);
		return nullptr;
	}
	if (verif != nullptr) {
		CopiarMuestras(RnEnvio::Comandos(l), p, verif->b[0]);
		verif->refs.fetch_add(1, std::memory_order_acq_rel);
		RnEnvio::AlReciclar(l, &VerifComparar, verif);
	}
	RnEnvio::Cerrar(l);
	return l;
}

// (10) VARIOS TRAMOS EN UNA LISTA: las corridas nativas del pase (separadas por entradas que emite el juego) en UNA lista
// con un segmento por corrida (RnEnvio::Segmento), cada uno asociado a su sitio de la DCB (AsociarTramos). Una sola
// Abrir / juego de vistas / pool por pase en vez de uno por corrida. nullptr: no se pudo (todas al emulador, que ya las
// tiene emitidas).
struct Corrida {
	uint64_t  i = 0, j = 0;
	uint32_t* ini = nullptr;
	uint32_t  dw  = 0;
};
RnEnvio::Lista* GrabarVarios(const Pase& p, const Dib* dib, const std::vector<Corrida>& cor, Fijadas& fj, Pins* pins) {
	const uint64_t  t0 = AhoraNs();
	RnEnvio::Lista* l  = AbrirLista(fj, pins);
	if (l == nullptr) return nullptr;
	Vistas vs;
	bool   ok = CrearVistas(l, p, vs);
	g_n.g_abrir.fetch_add(AhoraNs() - t0, std::memory_order_relaxed);
	for (size_t c = 0; ok && c < cor.size(); ++c) {
		ok = GrabarDraws(l, p, vs, dib + cor[c].i, cor[c].j - cor[c].i);
		const uint64_t ts = AhoraNs();
		(void)RnEnvio::Segmento(l);
		g_n.g_seg.fetch_add(AhoraNs() - ts, std::memory_order_relaxed); // (fin del buffer del segmento: fijo por segmento)
	}
	if (!ok) {
		RnEnvio::Descartar(l);
		return nullptr;
	}
	RnEnvio::Cerrar(l);
	return l;
}


// ======================================================================================================================
// (12-11j) ANCLA LIMPIA (KYTY_NATIVO_LIMPIO=1): cada segmento nativo lleva sus draws (copia de los Dib anotados: SOLO
// valores y direcciones, ningun byte de vertices/indices) y una Llamada de rn-envio. En el tramo del juego, el hilo de
// render (RenderExecutor::EscenaPuraAntes, tras transitar texturas y destinos) llama a AnclaPrep: RELEE lo que el juego
// escribe por draw (programas del material, rango de indices item+0x38, V# de indices CMesh+8, y con Describir lm=2 las
// constantes, filas de instancia, V# y T#/S#) y resuelve vertices e indices en la CACHE del emulador (ObtainBuffer: el
// mismo VkBuffer que leeria el draw del juego). Si cualquier cosa falla, el segmento ENTERO lo traduce el emulador (el
// juego lo emitio: nunca un hueco), contado por motivo. Si vale, la Llamada graba los draws en ese mismo punto.
// ======================================================================================================================
struct VerL;
struct AnclaSeg {
	std::vector<Dib>      dib;
	Pase                  ps;
	Vistas                vs;
	std::vector<uint64_t> fichas; // (VkBuffer de la cache fijados en el ancla: PielSombras::Soltar al reciclar)
	std::atomic<int>      grabando {0};
	bool                  listo = false;
	VerL*                 ver   = nullptr;
	const uint32_t*       ini   = nullptr; // (12-11o) tramo del juego que sustituye (PM4: estado real de cada draw)
	uint32_t              dw    = 0;
};
struct CuentaAncla {
	std::atomic<uint64_t> segs {0}, segs_ok {0}, draws_ok {0}, prep_ns {0}, vieja {0}, cache_ns {0}, draws_mal {0};
	std::atomic<uint64_t> mal[MotivosNN] {};
	std::atomic<uint64_t> ubo[2] {}, rango[2] {}, ib[2] {}; // ([0] igual que al anotar, [1] CAMBIADO por el juego)
};
CuentaAncla g_ac;
std::mutex&                   g_anc_mx    = *new std::mutex;
std::unordered_set<void*>&    g_anc_vivas = *new std::unordered_set<void*>;
void AnclaSoltarFichas(AnclaSeg* a) {
	for (uint64_t f: a->fichas) PielSombras::Soltar(f);
	a->fichas.clear();
}
void AnclaSoltarGrabando(AnclaSeg* a) {
	if (a->grabando.exchange(0, std::memory_order_acq_rel) != 0) RnSombras::g_grabando.fetch_sub(1, std::memory_order_acq_rel);
}
void AnclaSoltar(void* p) {
	auto* a = static_cast<AnclaSeg*>(p);
	{
		std::lock_guard lk(g_anc_mx);
		g_anc_vivas.erase(p);
	}
	AnclaSoltarGrabando(a);
	AnclaSoltarFichas(a);
	delete a;
}
// (12-11k) DIAGNOSTICO 'constantes y filas CAMBIADO 116357 de 116357' (log 20261211-122906-742): por dword del UBO que
// cambia entre el anotar (entrada de 0xab57d0, ANTES de que el juego emita) y el ancla: su origen en la tabla del programa
// (dato escalar ptr/off o fila de V#), cuantas veces, y la primera con sus valores. Dice si el juego escribe esas
// constantes DENTRO de 0xab57d0 (el anotar leia las del fotograma anterior) o despues.
struct UboDif {
	std::atomic<uint64_t> n {0};
	std::atomic<uint64_t> prog {0};
	std::atomic<uint32_t> idx {0}, val0 {0}, val1 {0};
	std::atomic<int32_t>  ptr {-9}, off {0};
};
constexpr uint32_t kUboDifN = 16;
UboDif             g_ubo_dif[kUboDifN];
std::atomic<uint64_t> g_ubo_dif_vs {0}, g_ubo_dif_ps {0};
void UboOrigen(const EscenaPuraT::Prog& pr, uint32_t i, int32_t& ptr, int32_t& off) {
	ptr = -1, off = -1;
	for (uint32_t k = 0; k < pr.nd; ++k)
		if (pr.d[k].ubo == i) return ptr = pr.d[k].ptr, off = pr.d[k].off, void();
	for (uint32_t k = 0; k < pr.nv; ++k)
		if (i >= pr.v[k].ubo && i < pr.v[k].ubo + (pr.v[k].fila != 0 ? (pr.v[k].bytes + 3u) / 4u : 4u))
			return ptr = 100 + static_cast<int32_t>(pr.v[k].ptr) + (pr.v[k].fila != 0 ? 0 : 50), off = pr.v[k].off + 4 * static_cast<int32_t>(i - pr.v[k].ubo), void();
}
void NotaUboCambio(const Dib& d, const EscenaPuraT::Prog& PV, const EscenaPuraT::Prog& PP, const uint32_t* uvx, const uint32_t* uv0, uint16_t nuv,
                   const uint32_t* upx, const uint32_t* up0, uint16_t nup) {
	(void)d;
	for (int vs = 1; vs >= 0; --vs) {
		const EscenaPuraT::Prog& pr = vs ? PV : PP;
		const uint32_t*          x  = vs ? uvx : upx;
		const uint32_t*          o  = vs ? uv0 : up0;
		const uint16_t           n  = vs ? nuv : nup;
		bool                     hay = false;
		for (uint32_t i = 0; i < n; ++i) {
			if (x[i] == o[i]) continue;
			hay = true;
			int32_t ptr = 0, off = 0;
			UboOrigen(pr, i, ptr, off);
			const uint64_t clave = (pr.fnv & ~0xffffull) | i;
			for (uint32_t s = 0; s < kUboDifN; ++s) {
				UboDif&  e = g_ubo_dif[s];
				uint64_t c = e.prog.load(std::memory_order_relaxed);
				if (c == 0 && e.prog.compare_exchange_strong(c, clave)) {
					e.idx = i, e.val0 = o[i], e.val1 = x[i], e.ptr = ptr, e.off = off, c = clave;
				}
				if (c == clave) {
					e.n.fetch_add(1, std::memory_order_relaxed);
					break;
				}
			}
		}
		if (hay) (vs ? g_ubo_dif_vs : g_ubo_dif_ps).fetch_add(1, std::memory_order_relaxed);
	}
}
// (12-11k) KYTY_ESCENA_UBO_ANOTAR=1: las constantes del ANOTAR (todo lo demas del ancla). En VERIFICAR LIMPIO se alterna por
// segmento sin env: la linea dice cual de las dos da 0 pixeles distintos.
bool VerUboAnotar(const VerL* v);
bool VerSinSesgo(const VerL* v);
bool UboAnotar(const AnclaSeg* a) {
	static const bool on = [] { const char* v = std::getenv("KYTY_ESCENA_UBO_ANOTAR"); return v != nullptr && v[0] == '1'; }();
	return a->ver != nullptr ? VerUboAnotar(a->ver) : on;
}
// (12-11o) AUDITORIA DEL PM4 DEL JUEGO (con VERIFICAR): el tramo que el nativo sustituye se recorre en el ancla y, draw a
// draw, se compara el estado de color que el JUEGO deja en los registros de contexto con lo que supone el nativo:
// CB_TARGET_MASK (0x8e) frente a la mascara del pipeline nativo, CB_BLENDn_CONTROL (0x1e0..0x1e7) con ENABLE, y
// CB_COLOR_CONTROL (0x202). Tambien la lista de registros de contexto que pone el primer segmento (para leerla a mano).
struct Pm4Aud {
	std::atomic<uint64_t> segs {0}, draws {0}, draws_distinto_n {0}, mask_mal {0}, blend_on[8] {}, colctl_mal {0}, otros_paquetes {0};
	std::atomic<bool>     dicho {false}, regs_dicho {false}, seg_dicho {false};
	std::atomic<uint64_t> rango_mal {0}, base_mal {0};
	char                  seg[1600] {};
	char                  txt[512] {};
	char                  regs[2048] {};
	std::atomic<uint32_t> opc[256] {};
};
Pm4Aud g_pa;
void AuditarPm4(const AnclaSeg* a) {
	if (a->ini == nullptr || a->dw == 0 || a->dw > (1u << 20u)) return;
	g_pa.segs.fetch_add(1, std::memory_order_relaxed);
	uint32_t mask = ~0u, colctl = ~0u, blend[8];
	for (uint32_t& b: blend) b = 0;
	size_t   nreg = 0;
	char     rg[2048];
	const bool listar = !g_pa.regs_dicho.load(std::memory_order_relaxed);
	uint64_t   ibase  = 0;
	char       lbuf[1400];
	size_t     lt = 0;
	uint32_t   lst = 0;
	bool       hay_mal = false;
	lbuf[0] = 0;
	uint32_t   n      = 0;
	for (uint32_t i = 0; i < a->dw;) {
		uint32_t h = 0;
		if (!Lee(h, reinterpret_cast<uint64_t>(a->ini + i))) return;
		const uint32_t tipo = h >> 30u;
		if (tipo != 3u) { ++i; continue; }
		const uint32_t cnt = ((h >> 16u) & 0x3fffu) + 1u, op = (h >> 8u) & 0xffu;
		g_pa.opc[op].fetch_add(1, std::memory_order_relaxed);
		if (op == 0x69u) { // SET_CONTEXT_REG
			uint32_t off = 0;
			if (!Lee(off, reinterpret_cast<uint64_t>(a->ini + i + 1))) return;
			off &= 0xffffu;
			for (uint32_t k = 1; k < cnt; ++k) {
				uint32_t v = 0;
				if (!Lee(v, reinterpret_cast<uint64_t>(a->ini + i + 1 + k))) return;
				const uint32_t r = off + k - 1u;
				if (r == 0x8eu) mask = v;
				else if (r == 0x202u) colctl = v;
				else if (r >= 0x1e0u && r <= 0x1e7u) blend[r - 0x1e0u] = v;
				if (listar && nreg < sizeof(rg) - 24) nreg += static_cast<size_t>(std::snprintf(rg + nreg, sizeof(rg) - nreg, " %x=%08x", r, v));
			}
		} else if (op == 0x26u) { // (12-11p) INDEX_BASE (antes contado como draw por error: 'otro n de draws' falso)
			uint32_t lo = 0, hi = 0;
			if (Lee(lo, reinterpret_cast<uint64_t>(a->ini + i + 1)) && Lee(hi, reinterpret_cast<uint64_t>(a->ini + i + 2)))
				ibase = uint64_t {lo} | (uint64_t {hi & 0xffffu} << 32u);
		} else if (op == 0x35u || op == 0x27u) { // DRAW_INDEX_OFFSET_2 (el que emite el juego aqui) / DRAW_INDEX_2
			g_pa.draws.fetch_add(1, std::memory_order_relaxed);
			uint32_t b[3] {};
			(void)LeeN(b, reinterpret_cast<uint64_t>(a->ini + i + 1), sizeof(b));
			const uint32_t joff = op == 0x35u ? b[1] : 0u, jcnt = op == 0x35u ? b[2] : b[2];
			if (n < a->dib.size()) {
				const Dib& d   = a->dib[n];
				const bool ri  = joff != d.inicio || jcnt != d.cuenta;
				const bool rb  = ibase != 0 && ibase != d.ib_a;
				if (ri) g_pa.rango_mal.fetch_add(1, std::memory_order_relaxed);
				if (rb) g_pa.base_mal.fetch_add(1, std::memory_order_relaxed);
				if (lst < 12) lt += static_cast<size_t>(std::snprintf(lbuf + lt, sizeof(lbuf) - lt, " [%u juego %llx+%u x%u | nativo %llx+%u x%u par %u]", n,
				                                                    static_cast<unsigned long long>(ibase), joff, jcnt,
				                                                    static_cast<unsigned long long>(d.ib_a), d.inicio, d.cuenta, d.par)), ++lst;
				if (ri || rb) hay_mal = true;
				if (mask != ~0u && (mask & 0xffffffu) != (d.wmask & 0xffffffu)) {
					g_pa.mask_mal.fetch_add(1, std::memory_order_relaxed);
					if (!g_pa.dicho.exchange(true))
						std::snprintf(g_pa.txt, sizeof(g_pa.txt), "draw %u par %u: CB_TARGET_MASK del juego %08x, nativo %08x", n, d.par, mask, d.wmask);
				}
				for (uint32_t b = 0; b < 8; ++b)
					if (((blend[b] >> 30u) & 1u) != 0) g_pa.blend_on[b].fetch_add(1, std::memory_order_relaxed);
				if (colctl != ~0u && (((colctl >> 4u) & 7u) != 1u || ((colctl >> 16u) & 0xffu) != 0xccu)) g_pa.colctl_mal.fetch_add(1, std::memory_order_relaxed);
			}
			++n;
		} else {
			g_pa.otros_paquetes.fetch_add(1, std::memory_order_relaxed);
		}
		i += cnt + 1u;
	}
	if (n != a->dib.size()) g_pa.draws_distinto_n.fetch_add(1, std::memory_order_relaxed), hay_mal = true;
	if (hay_mal && !g_pa.seg_dicho.exchange(true))
		std::snprintf(g_pa.seg, sizeof(g_pa.seg), "draws juego %u, nativo %zu:%s", n, a->dib.size(), lbuf);
	if (listar && !g_pa.regs_dicho.exchange(true)) std::memcpy(g_pa.regs, rg, std::min(sizeof(rg), sizeof(g_pa.regs))), g_pa.regs[nreg < sizeof(g_pa.regs) ? nreg : sizeof(g_pa.regs) - 1] = 0;
}
// (hilo de render, EscenaPuraAntes) true: el segmento se ejecuta con lo releido; false: el emulador traduce el PM4.
bool AnclaPrep(void* p) {
	{
		std::lock_guard lk(g_anc_mx);
		if (g_anc_vivas.count(p) == 0) return g_ac.vieja.fetch_add(1, std::memory_order_relaxed), false; // (registro viejo)
	}
	auto*          a  = static_cast<AnclaSeg*>(p);
	const uint64_t t0 = AhoraNs();
	g_ac.segs.fetch_add(1, std::memory_order_relaxed);
	AnclaSoltarFichas(a);
	MiLod().n = 0; // (12-11l: lod_ok por segmento)
	if (g_verif_on) AuditarPm4(a);
	t_sin_sesgo = a->ver != nullptr && VerSinSesgo(a->ver);
	MotivoN m  = NOtro;
	bool    ok = true;
	Fijadas fj;
	t_ancla = true, t_rap = EscenaGd();
	struct FinAncla {
		~FinAncla() { t_ancla = false, t_rap = false, t_fila = false; }
	} fin_ancla;
	uint64_t tp = AhoraNs();
	const auto parte = [&](int i) { const uint64_t t = AhoraNs(); g_ep_ns[i].fetch_add(t - tp, std::memory_order_relaxed); tp = t; };
	for (Dib& d: a->dib) {
		tp = AhoraNs();
		MisLecturas().n = 0, MisLecturas().sig = 0; // (lecturas frescas: nada de lo leido al anotar)
		uint64_t pg[5] {};
		if (!LeeN(pg, d.mat + 0x78 + static_cast<uint64_t>(static_cast<uint32_t>(d.pase)) * 0x38, sizeof(pg)) || pg[0] != d.vsp ||
		    pg[4] != d.psp) {
			m = NPrograma, ok = false;
			break;
		}
		uint32_t dr[2] {}, iv[2] {};
		if (!LeeN(dr, d.drw + 0x38, 8) || !LeeN(iv, d.cmesh + 8, 8)) {
			m = NIndices, ok = false;
			break;
		}
		g_ac.rango[dr[0] != d.inicio || dr[1] != d.cuenta ? 1 : 0].fetch_add(1, std::memory_order_relaxed);
		d.inicio = dr[0], d.cuenta = dr[1];
		const uint64_t ib  = uint64_t {iv[0]} | (uint64_t {iv[1] & 0xffffu} << 32u);
		const uint32_t isz = (iv[1] & 0x3fff0000u) == 0x40000u ? 4u : 2u;
		g_ac.ib[ib != d.ib_a || isz != d.isz ? 1 : 0].fetch_add(1, std::memory_order_relaxed);
		d.ib_a = ib, d.isz = isz;
		if (d.cuenta != 0) {
			uint64_t b = 0, o = 0;
			const uint64_t tc = AhoraNs();
			const bool     rc = ib != 0 && PielPuraResolverCache(ib, (uint64_t {d.inicio} + d.cuenta) * isz, &b, &o);
			g_ac.cache_ns.fetch_add(AhoraNs() - tc, std::memory_order_relaxed);
			if (!rc || b == 0 || o % isz != 0) {
				if (b != 0) a->fichas.push_back(b);
				m = NMalla, ok = false;
				break;
			}
			a->fichas.push_back(b);
			d.ib = reinterpret_cast<VkBuffer>(b), d.io = o;
		}
		const auto& PV = EscenaPuraT::kProgs[EscenaPuraT::kPares[d.par].vi];
		const auto& PP = EscenaPuraT::kProgs[EscenaPuraT::kPares[d.par].pi];
		uint32_t    uv0[kMaxUbo], up0[kMaxUbo];
		std::memcpy(uv0, d.uv, 4u * d.nuv);
		std::memcpy(up0, d.up, 4u * d.nup);
		const uint16_t nuv = d.nuv, nup = d.nup;
		uint16_t       nuv2 = 0, nup2 = 0;
		parte(0); // (programa + rango + indices + ObtainBuffer de indices)
		if (!Describir(PV, d.pk, d.npk, d.uv, nuv2, d, true, fj, m, nullptr, d.cmesh, nullptr, &PP, 2, &a->fichas)) {
			ok = false;
			break;
		}
		parte(1);
		if (!Describir(PP, d.pk, d.npk, d.up, nup2, d, false, fj, m, nullptr, d.cmesh, nullptr, &PV, 2, &a->fichas)) {
			ok = false;
			break;
		}
		parte(2);
		if (nuv2 != nuv || nup2 != nup) {
			m = NOtro, ok = false;
			break;
		}
		for (uint32_t k = 0; k < d.nfl && ok; ++k)
			if (d.fl[k].b == VK_NULL_HANDLE || d.fl[k].n == 0) m = NMalla, ok = false;
		for (uint32_t k = 0; k < d.nflp && ok; ++k)
			if (d.flp[k].b == VK_NULL_HANDLE || d.flp[k].n == 0) m = NMalla, ok = false;
		if (!ok) break;
		{ // (cuenta: constantes/filas iguales o CAMBIADAS desde el anotar, sin el desplazamiento de los flujos)
			uint32_t uvx[kMaxUbo], upx[kMaxUbo];
			std::memcpy(uvx, d.uv, 4u * nuv);
			std::memcpy(upx, d.up, 4u * nup);
			for (uint32_t k = 0; k < PV.nv; ++k)
				if (PV.v[k].fila == 0 && PV.v[k].ubo < nuv) uvx[PV.v[k].ubo] = uv0[PV.v[k].ubo];
			for (uint32_t k = 0; k < PP.nv; ++k)
				if (PP.v[k].fila == 0 && PP.v[k].ubo < nup) upx[PP.v[k].ubo] = up0[PP.v[k].ubo];
			const bool c = std::memcmp(uvx, uv0, 4u * nuv) != 0 || std::memcmp(upx, up0, 4u * nup) != 0;
			g_ac.ubo[c ? 1 : 0].fetch_add(1, std::memory_order_relaxed);
			if (c) NotaUboCambio(d, PV, PP, uvx, uv0, nuv, upx, up0, nup);
			if (UboAnotar(a)) { // (12-11k) constantes del anotar (solo los desplazamientos de los flujos, del ancla)
				std::memcpy(uvx, uv0, 4u * nuv), std::memcpy(upx, up0, 4u * nup);
				for (uint32_t k = 0; k < PV.nv; ++k)
					if (PV.v[k].fila == 0 && PV.v[k].ubo < nuv) uvx[PV.v[k].ubo] = d.uv[PV.v[k].ubo];
				for (uint32_t k = 0; k < PP.nv; ++k)
					if (PP.v[k].fila == 0 && PP.v[k].ubo < nup) upx[PP.v[k].ubo] = d.up[PP.v[k].ubo];
				std::memcpy(d.uv, uvx, 4u * nuv), std::memcpy(d.up, upx, 4u * nup);
			}
		}
		if (d.u_cpu == nullptr) {
			m = NSinLista, ok = false;
			break;
		}
		const VkDeviceSize ov = (4u * uint64_t {d.nuv} + 255u) & ~VkDeviceSize {255};
		std::memcpy(d.u_cpu, d.uv, 4u * d.nuv);
		std::memcpy(static_cast<uint8_t*>(d.u_cpu) + ov, d.up, 4u * d.nup);
		parte(3);
	}
	g_ac.prep_ns.fetch_add(AhoraNs() - t0, std::memory_order_relaxed);
	if (!ok) {
		g_ac.mal[m].fetch_add(1, std::memory_order_relaxed);
		g_ac.draws_mal.fetch_add(a->dib.size(), std::memory_order_relaxed);
		AnclaSoltarFichas(a);
		return false;
	}
	RnSombras::g_grabando.fetch_add(1, std::memory_order_acq_rel); // (12-10j: ~Image espera a que se grabe con estas vistas)
	a->grabando.store(1, std::memory_order_release);
	a->listo = true;
	g_ac.segs_ok.fetch_add(1, std::memory_order_relaxed);
	return true;
}
bool VerPost(AnclaSeg* a, VkCommandBuffer cb);
// (Llamada de rn-envio, hilo de render, justo despues de AnclaPrep) true: hay comandos que ejecutar.
bool AnclaGrabar(void* p, VkCommandBuffer cb) {
	auto* a = static_cast<AnclaSeg*>(p);
	if (!a->listo) return false;
	a->listo = false;
	bool ok  = false;
	if (a->ver != nullptr) ok = VerPost(a, cb);
	else ok = GrabarDraws(nullptr, a->ps, a->vs, a->dib.data(), a->dib.size(), cb);
	if (ok) g_ac.draws_ok.fetch_add(a->dib.size(), std::memory_order_relaxed);
	AnclaSoltarGrabando(a);
	return ok;
}
// (hilo del juego) el segmento de la lista `l` para los draws [i, j): copia de los Dib, UBO reservado en el anillo.
AnclaSeg* AnclaNueva(RnEnvio::Lista* l, const Pase& ps, const Vistas& vs, const Dib* dib, uint64_t i, uint64_t j) {
	auto* a = new AnclaSeg;
	a->dib.assign(dib + i, dib + j);
	a->ps = ps, a->vs = vs;
	for (Dib& d: a->dib) {
		const RnEnvio::Subida su = RnEnvio::Subir(l, 4u * (uint64_t {d.nuv} + 64u + d.nup), 256);
		if (su.cpu == nullptr) {
			delete a;
			return nullptr;
		}
		const VkDeviceSize ov = (4u * uint64_t {d.nuv} + 255u) & ~VkDeviceSize {255};
		d.u_cpu = su.cpu, d.u_b = su.bufer, d.u_o = su.offset;
		std::memcpy(su.cpu, d.uv, 4u * d.nuv);
		std::memcpy(static_cast<uint8_t*>(su.cpu) + ov, d.up, 4u * d.nup);
	}
	{
		std::lock_guard lk(g_anc_mx);
		g_anc_vivas.insert(a);
	}
	RnEnvio::AlReciclar(l, &AnclaSoltar, a);
	return a;
}

// ======================================================================================================================
// (12-11j) VERIFICAR LIMPIO (KYTY_ESCENA_PURA_VERIFICAR=N con LIMPIO; desarrollo): 1 de cada N pases el juego emite TODO
// (la imagen es la del emulador) y UN segmento nativo (rotando) se dibuja en DESTINOS PROPIOS: ancla en el inicio de su
// tramo = copia de los destinos del G-buffer del juego a los propios (mismo punto de partida); ancla al final = el nativo
// dibuja en los propios (con lo releido) y se leen ENTEROS los dos juegos (juego / nativo): pixeles distintos por destino
// (RT0..RT3, RT4, RT5, profundidad). Tiene que ser 0. Linea "[escena-pura] (12-11j) VERIFICAR LIMPIO".
// ======================================================================================================================
uint32_t BppDe(uint32_t f) {
	switch (f) {
	case VK_FORMAT_R8_UNORM: case VK_FORMAT_R8_UINT: return 1;
	case VK_FORMAT_R8G8_UNORM: case VK_FORMAT_R16_SFLOAT: case VK_FORMAT_R16_UNORM: case VK_FORMAT_R16_UINT: return 2;
	case VK_FORMAT_R8G8B8A8_UNORM: case VK_FORMAT_R8G8B8A8_SRGB: case VK_FORMAT_B8G8R8A8_UNORM: case VK_FORMAT_B8G8R8A8_SRGB:
	case VK_FORMAT_R8G8B8A8_SNORM: case VK_FORMAT_R8G8B8A8_UINT: case VK_FORMAT_A2B10G10R10_UNORM_PACK32:
	case VK_FORMAT_A2R10G10B10_UNORM_PACK32: case VK_FORMAT_B10G11R11_UFLOAT_PACK32: case VK_FORMAT_E5B9G9R9_UFLOAT_PACK32:
	case VK_FORMAT_R32_UINT: case VK_FORMAT_R32_SFLOAT: case VK_FORMAT_R16G16_SFLOAT: case VK_FORMAT_R16G16_UNORM:
	case VK_FORMAT_R16G16_SNORM: case VK_FORMAT_R16G16_UINT: case VK_FORMAT_D32_SFLOAT: case VK_FORMAT_D32_SFLOAT_S8_UINT: return 4;
	case VK_FORMAT_R16G16B16A16_SFLOAT: case VK_FORMAT_R16G16B16A16_UNORM: case VK_FORMAT_R16G16B16A16_SNORM:
	case VK_FORMAT_R16G16B16A16_UINT: case VK_FORMAT_R32G32_SFLOAT: case VK_FORMAT_R32G32_UINT: return 8;
	default: return 0;
	}
}
constexpr uint32_t kVerT = 7; // RT0..RT3 (capas de la imagen 0), RT4, RT5, profundidad
constexpr const char* kVerTN[kVerT] = {"RT0", "RT1", "RT2", "RT3", "RT4", "RT5", "prof"};
struct VerL {
	Pase             ps;
	VkImage          im[4] {};  // propios: [0] RT0..3 (4 capas), [1] RT4, [2] RT5, [3] profundidad
	VmaAllocation    ia[4] {};
	VkBuffer         b[2] {};   // [0] nativo, [1] juego
	VmaAllocation    ba[2] {};
	void*            cpu[2] {};
	uint32_t         w[4] {}, h[4] {}, bpp[4] {};
	VkDeviceSize     off[kVerT] {}, tam[kVerT] {}, total = 0;
	std::atomic<int> refs {2};
	std::atomic<bool> pre_ok {false}, post_ok {false};
	uint64_t         pares[4] {};
	bool             ubo_anotar = false; // (12-11k) este segmento con las constantes del ANOTAR (si no, las del ancla)
	bool             sin_sesgo  = false; // (12-11m) este segmento con el muestreador SIN sesgo de LOD
};
bool VerUboAnotar(const VerL* v) { return v->ubo_anotar; }
bool VerSinSesgo(const VerL* v) { return v->sin_sesgo; }
std::atomic<bool>     g_ver_ocupada {false};
std::atomic<uint64_t> g_vl_n {0}, g_vl_px {0}, g_vl_dif[kVerT] {}, g_vl_fallo {0};
// (12-11k) [0] segmentos con constantes del ancla, [1] con las del anotar: comparados y con algun pixel distinto
std::atomic<uint64_t> g_vl_modo_n[2] {}, g_vl_modo_mal[2] {}, g_vl_seq {0};
std::atomic<uint64_t> g_vl_sesgo_n[2] {}, g_vl_sesgo_mal[2] {}, g_vl_par[256][2] {};
std::atomic<bool>     g_vl_dicho {false};
char                  g_vl_txt[768] {};
void VerLiberar(VerL* v) {
	auto al = RnEnvio::g_dev.allocator;
	for (uint32_t i = 0; i < 4; ++i)
		if (v->im[i] != VK_NULL_HANDLE) vmaDestroyImage(al, v->im[i], v->ia[i]);
	for (uint32_t i = 0; i < 2; ++i)
		if (v->b[i] != VK_NULL_HANDLE) vmaDestroyBuffer(al, v->b[i], v->ba[i]);
	delete v;
	g_ver_ocupada.store(false, std::memory_order_release);
}
void VerComparar(VerL* v);
// (12-11k) picos de 44-48 ms del log 20261211-122906-742: la comparacion (decenas de millones de pixeles) y la liberacion
// de ~500 MB se hacian en el hilo que recicla la lista (render). Ahora en un hilo aparte (solo VERIFICAR, desarrollo).
void VerSoltar(void* p) {
	auto* v = static_cast<VerL*>(p);
	if (v->refs.fetch_sub(1, std::memory_order_acq_rel) > 1) return;
	std::thread([v] { VerComparar(v); }).detach();
}
void VerComparar(VerL* v) {
	if (v->pre_ok.load(std::memory_order_acquire) && v->post_ok.load(std::memory_order_acquire)) {
		auto al = RnEnvio::g_dev.allocator;
		(void)vmaInvalidateAllocation(al, v->ba[0], 0, VK_WHOLE_SIZE);
		(void)vmaInvalidateAllocation(al, v->ba[1], 0, VK_WHOLE_SIZE);
		const auto* x   = static_cast<const uint8_t*>(v->cpu[0]);
		const auto* y   = static_cast<const uint8_t*>(v->cpu[1]);
		bool        mal = false;
		uint64_t    px  = 0;
		for (uint32_t t = 0; t < kVerT; ++t) {
			const uint32_t img = t < 4 ? 0u : t - 3u, bpp = v->bpp[img], w = v->w[img];
			const uint64_t n   = v->tam[t] / bpp;
			uint64_t       dif = 0;
			for (uint64_t q = 0; q < n; ++q) {
				const uint8_t* a = x + v->off[t] + q * bpp;
				const uint8_t* b = y + v->off[t] + q * bpp;
				if (std::memcmp(a, b, bpp) == 0) continue;
				++dif;
				if (!g_vl_dicho.exchange(true, std::memory_order_acq_rel)) {
					uint64_t va = 0, vb = 0;
					std::memcpy(&va, a, std::min<uint32_t>(bpp, 8));
					std::memcpy(&vb, b, std::min<uint32_t>(bpp, 8));
					size_t s = static_cast<size_t>(std::snprintf(g_vl_txt, sizeof(g_vl_txt), "%s x %llu y %llu: nativo 0x%llx, juego 0x%llx | pares (VS/PS) del segmento:",
					                                              kVerTN[t], static_cast<unsigned long long>(q % w), static_cast<unsigned long long>(q / w),
					                                              static_cast<unsigned long long>(va), static_cast<unsigned long long>(vb)));
					for (uint32_t r = 0; r < EscenaPuraT::ParesN && s < sizeof(g_vl_txt) - 48; ++r)
						if (((v->pares[r >> 6u] >> (r & 63u)) & 1u) != 0)
							s += static_cast<size_t>(std::snprintf(g_vl_txt + s, sizeof(g_vl_txt) - s, " %u(VS %016llx PS %016llx)", r,
							                                       static_cast<unsigned long long>(EscenaPuraT::kPares[r].vs),
							                                       static_cast<unsigned long long>(EscenaPuraT::kPares[r].ps)));
				}
			}
			px += n;
			if (dif != 0) g_vl_dif[t].fetch_add(dif, std::memory_order_relaxed), mal = true;
		}
		g_vl_modo_n[v->ubo_anotar ? 1 : 0].fetch_add(1, std::memory_order_relaxed);
		{ // (12-11m) por sesgo y por par: en cuantos segmentos verificados aparece y en cuantos de ellos hubo diferencias
			g_vl_sesgo_n[v->sin_sesgo ? 1 : 0].fetch_add(1, std::memory_order_relaxed);
			if (mal) g_vl_sesgo_mal[v->sin_sesgo ? 1 : 0].fetch_add(1, std::memory_order_relaxed);
			for (uint32_t r = 0; r < EscenaPuraT::ParesN && r < 256; ++r)
				if (((v->pares[r >> 6u] >> (r & 63u)) & 1u) != 0) g_vl_par[r][mal ? 1 : 0].fetch_add(1, std::memory_order_relaxed);
		}
		if (mal) g_vl_modo_mal[v->ubo_anotar ? 1 : 0].fetch_add(1, std::memory_order_relaxed);
		if (mal) // (como la verificacion de siempre: sus pares al juego el resto de la sesion)
			for (uint32_t w = 0; w < 4; ++w) g_negra[w].fetch_or(v->pares[w], std::memory_order_relaxed);
		g_vl_px.fetch_add(px, std::memory_order_relaxed);
		g_vl_n.fetch_add(1, std::memory_order_relaxed);
	} else {
		g_vl_fallo.fetch_add(1, std::memory_order_relaxed);
	}
	VerLiberar(v);
}
VerL* VerNueva(const Pase& ps) {
	if (g_ver_ocupada.exchange(true, std::memory_order_acq_rel)) return nullptr; // (una en vuelo)
	auto* v = new VerL;
	v->ps   = ps;
	auto al = RnEnvio::g_dev.allocator;
	const EscenaPuraReg::Imagen* src[4] = {&ps.rt[0], &ps.rt[1], &ps.rt[2], &ps.prof};
	for (uint32_t i = 0; i < 4; ++i) {
		v->w[i] = src[i]->ancho, v->h[i] = src[i]->alto, v->bpp[i] = BppDe(src[i]->formato);
		if (v->bpp[i] == 0 || v->w[i] == 0 || v->h[i] == 0) {
			VerLiberar(v);
			return nullptr;
		}
		VkImageCreateInfo ci {VK_STRUCTURE_TYPE_IMAGE_CREATE_INFO};
		ci.flags       = i == 0 ? VK_IMAGE_CREATE_MUTABLE_FORMAT_BIT : 0u;
		ci.imageType   = VK_IMAGE_TYPE_2D;
		ci.format      = static_cast<VkFormat>(src[i]->formato);
		ci.extent      = {v->w[i], v->h[i], 1};
		ci.mipLevels   = 1;
		ci.arrayLayers = i == 0 ? 4u : 1u;
		ci.samples     = VK_SAMPLE_COUNT_1_BIT;
		ci.tiling      = VK_IMAGE_TILING_OPTIMAL;
		ci.usage       = VK_IMAGE_USAGE_TRANSFER_SRC_BIT | VK_IMAGE_USAGE_TRANSFER_DST_BIT |
		           (i == 3 ? VK_IMAGE_USAGE_DEPTH_STENCIL_ATTACHMENT_BIT : VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT);
		ci.initialLayout = VK_IMAGE_LAYOUT_UNDEFINED;
		VmaAllocationCreateInfo ac {};
		ac.usage = VMA_MEMORY_USAGE_AUTO_PREFER_DEVICE;
		if (vmaCreateImage(al, &ci, &ac, &v->im[i], &v->ia[i], nullptr) != VK_SUCCESS) {
			v->im[i] = VK_NULL_HANDLE;
			VerLiberar(v);
			return nullptr;
		}
	}
	for (uint32_t t = 0; t < kVerT; ++t) {
		const uint32_t img = t < 4 ? 0u : t - 3u;
		v->off[t] = v->total;
		v->tam[t] = uint64_t {v->w[img]} * v->h[img] * v->bpp[img];
		v->total += (v->tam[t] + 255u) & ~VkDeviceSize {255};
	}
	for (uint32_t i = 0; i < 2; ++i) {
		VkBufferCreateInfo b {VK_STRUCTURE_TYPE_BUFFER_CREATE_INFO};
		b.size  = v->total;
		b.usage = VK_BUFFER_USAGE_TRANSFER_DST_BIT;
		VmaAllocationCreateInfo a {};
		a.usage = VMA_MEMORY_USAGE_AUTO_PREFER_HOST;
		a.flags = VMA_ALLOCATION_CREATE_HOST_ACCESS_RANDOM_BIT | VMA_ALLOCATION_CREATE_MAPPED_BIT;
		VmaAllocationInfo info {};
		if (vmaCreateBuffer(al, &b, &a, &v->b[i], &v->ba[i], &info) != VK_SUCCESS) {
			v->b[i] = VK_NULL_HANDLE;
			VerLiberar(v);
			return nullptr;
		}
		v->cpu[i] = info.pMappedData;
	}
	return v;
}
// barreras de los 4 destinos de `im` (del juego o propios) de `de` a `a` (adjunto <-> transferencia)
void VerBarreras(VkCommandBuffer cb, const VkImage im[4], bool sten, bool adj_a_tr, bool dst, bool indef) {
	VkImageMemoryBarrier2 ib[4] {};
	for (uint32_t i = 0; i < 4; ++i) {
		const bool z = i == 3;
		VkImageMemoryBarrier2& b = ib[i];
		b.sType = VK_STRUCTURE_TYPE_IMAGE_MEMORY_BARRIER_2;
		const VkImageLayout la = z ? VK_IMAGE_LAYOUT_DEPTH_STENCIL_ATTACHMENT_OPTIMAL : VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL;
		const VkImageLayout lt = dst ? VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL : VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL;
		const VkPipelineStageFlags2 sa = VK_PIPELINE_STAGE_2_COLOR_ATTACHMENT_OUTPUT_BIT | VK_PIPELINE_STAGE_2_EARLY_FRAGMENT_TESTS_BIT |
		                                 VK_PIPELINE_STAGE_2_LATE_FRAGMENT_TESTS_BIT;
		const VkAccessFlags2 aa = VK_ACCESS_2_COLOR_ATTACHMENT_READ_BIT | VK_ACCESS_2_COLOR_ATTACHMENT_WRITE_BIT |
		                          VK_ACCESS_2_DEPTH_STENCIL_ATTACHMENT_READ_BIT | VK_ACCESS_2_DEPTH_STENCIL_ATTACHMENT_WRITE_BIT;
		const VkAccessFlags2 at = VK_ACCESS_2_TRANSFER_READ_BIT | VK_ACCESS_2_TRANSFER_WRITE_BIT;
		b.oldLayout     = indef ? VK_IMAGE_LAYOUT_UNDEFINED : adj_a_tr ? la : lt;
		b.newLayout     = adj_a_tr ? lt : la;
		b.srcStageMask  = adj_a_tr ? sa : VK_PIPELINE_STAGE_2_TRANSFER_BIT;
		b.srcAccessMask = adj_a_tr ? aa : at;
		b.dstStageMask  = adj_a_tr ? VK_PIPELINE_STAGE_2_TRANSFER_BIT : sa;
		b.dstAccessMask = adj_a_tr ? at : aa;
		b.srcQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED;
		b.dstQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED;
		b.image               = im[i];
		b.subresourceRange    = {z ? static_cast<VkImageAspectFlags>(VK_IMAGE_ASPECT_DEPTH_BIT | (sten ? VK_IMAGE_ASPECT_STENCIL_BIT : 0u))
		                           : static_cast<VkImageAspectFlags>(VK_IMAGE_ASPECT_COLOR_BIT),
		                         0, 1, 0, i == 0 ? 4u : 1u};
	}
	VkDependencyInfo di {VK_STRUCTURE_TYPE_DEPENDENCY_INFO};
	di.imageMemoryBarrierCount = 4;
	di.pImageMemoryBarriers    = ib;
	RnEnvio::D().vkCmdPipelineBarrier2(cb, &di);
}
void VerJuego(const Pase& ps, VkImage g[4]) {
	g[0] = reinterpret_cast<VkImage>(ps.rt[0].imagen), g[1] = reinterpret_cast<VkImage>(ps.rt[1].imagen);
	g[2] = reinterpret_cast<VkImage>(ps.rt[2].imagen), g[3] = reinterpret_cast<VkImage>(ps.prof.imagen);
}
// (ancla al inicio del tramo del juego) destinos del juego -> propios: el nativo parte de lo mismo que el juego
bool VerPre(void* p, VkCommandBuffer cb) {
	auto*      v    = static_cast<VerL*>(p);
	const bool sten = v->ps.prof.formato == VK_FORMAT_D32_SFLOAT_S8_UINT;
	VkImage    g[4];
	VerJuego(v->ps, g);
	VerBarreras(cb, g, sten, true, false, false);
	VerBarreras(cb, v->im, sten, true, true, true);
	for (uint32_t i = 0; i < 4; ++i) {
		VkImageCopy r {};
		const VkImageAspectFlags asp = i == 3 ? static_cast<VkImageAspectFlags>(VK_IMAGE_ASPECT_DEPTH_BIT | (sten ? VK_IMAGE_ASPECT_STENCIL_BIT : 0u))
		                                      : static_cast<VkImageAspectFlags>(VK_IMAGE_ASPECT_COLOR_BIT);
		r.srcSubresource = {asp, 0, 0, i == 0 ? 4u : 1u};
		r.dstSubresource = r.srcSubresource;
		r.extent         = {v->w[i], v->h[i], 1};
		RnEnvio::D().vkCmdCopyImage(cb, g[i], VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL, v->im[i], VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, 1, &r);
	}
	VerBarreras(cb, g, sten, false, false, false);
	VerBarreras(cb, v->im, sten, false, true, false);
	v->pre_ok.store(true, std::memory_order_release);
	return true;
}
void VerLeer(VerL* v, VkCommandBuffer cb, const VkImage im[4], VkBuffer dst) {
	for (uint32_t t = 0; t < kVerT; ++t) {
		const uint32_t    img = t < 4 ? 0u : t - 3u;
		VkBufferImageCopy r {};
		r.bufferOffset     = v->off[t];
		r.imageSubresource = {img == 3 ? static_cast<VkImageAspectFlags>(VK_IMAGE_ASPECT_DEPTH_BIT) : static_cast<VkImageAspectFlags>(VK_IMAGE_ASPECT_COLOR_BIT), 0,
		                      t < 4 ? t : 0u, 1};
		r.imageExtent      = {v->w[img], v->h[img], 1};
		RnEnvio::D().vkCmdCopyImageToBuffer(cb, im[img], VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL, dst, 1, &r);
	}
}
// (ancla al final del tramo, tras AnclaPrep) el nativo en los destinos propios y lectura de los dos juegos
bool VerPost(AnclaSeg* a, VkCommandBuffer cb) {
	VerL* v = a->ver;
	if (!v->pre_ok.load(std::memory_order_acquire)) return false;
	if (!GrabarDraws(nullptr, a->ps, a->vs, a->dib.data(), a->dib.size(), cb)) return false;
	const bool sten = v->ps.prof.formato == VK_FORMAT_D32_SFLOAT_S8_UINT;
	VkImage    g[4];
	VerJuego(v->ps, g);
	VerBarreras(cb, g, sten, true, false, false);
	VerBarreras(cb, v->im, sten, true, false, false);
	VerLeer(v, cb, v->im, v->b[0]);
	VerLeer(v, cb, g, v->b[1]);
	VerBarreras(cb, g, sten, false, false, false);
	VkMemoryBarrier2 mb {VK_STRUCTURE_TYPE_MEMORY_BARRIER_2};
	mb.srcStageMask  = VK_PIPELINE_STAGE_2_TRANSFER_BIT;
	mb.srcAccessMask = VK_ACCESS_2_TRANSFER_WRITE_BIT;
	mb.dstStageMask  = VK_PIPELINE_STAGE_2_HOST_BIT;
	mb.dstAccessMask = VK_ACCESS_2_HOST_READ_BIT;
	VkDependencyInfo di {VK_STRUCTURE_TYPE_DEPENDENCY_INFO};
	di.memoryBarrierCount = 1;
	di.pMemoryBarriers    = &mb;
	RnEnvio::D().vkCmdPipelineBarrier2(cb, &di);
	v->post_ok.store(true, std::memory_order_release);
	return true;
}
// (hilo del juego, pase verificado) el segmento [i, j) del tramo [ini, fin) del juego: ancla de copia en ini, de dibujo y
// lectura en fin. Todo lo emite el juego (nada se sustituye en este pase).
void VerificarLimpio(const Pase& ps, const Dib* dib, uint64_t i, uint64_t j, uint32_t* ini, uint32_t* fin, Pins* pins) {
	VerL* v = VerNueva(ps);
	if (v == nullptr) return g_vl_fallo.fetch_add(1, std::memory_order_relaxed), void();
	for (uint64_t k = i; k < j; ++k) v->pares[dib[k].par >> 6u] |= uint64_t {1} << (dib[k].par & 63u);
	{ // (12-11k/m) alterna por segmento: bit 0 constantes del anotar, bit 1 sin sesgo de LOD
		const uint64_t q = g_vl_seq.fetch_add(1, std::memory_order_relaxed);
		v->ubo_anotar = (q & 1u) != 0, v->sin_sesgo = (q & 2u) != 0;
	}
	RnEnvio::Lista* lp = RnEnvio::Abrir("escena-pura-ver", true);
	RnEnvio::Lista* lq = RnEnvio::Abrir("escena-pura-ver", true);
	if (lp == nullptr || lq == nullptr) {
		if (lp != nullptr) RnEnvio::Descartar(lp);
		if (lq != nullptr) RnEnvio::Descartar(lq);
		g_vl_fallo.fetch_add(1, std::memory_order_relaxed);
		VerLiberar(v);
		return;
	}
	if (pins != nullptr) pins->refs.fetch_add(1, std::memory_order_acq_rel), RnEnvio::AlReciclar(lq, &PinsSoltar, pins);
	Vistas vs;
	vs.cv[0] = Vista(lq, reinterpret_cast<uint64_t>(v->im[0]), VK_FORMAT_R32_UINT, 0, VK_IMAGE_ASPECT_COLOR_BIT);
	vs.cv[1] = Vista(lq, reinterpret_cast<uint64_t>(v->im[0]), VK_FORMAT_R32_UINT, 1, VK_IMAGE_ASPECT_COLOR_BIT);
	vs.cv[2] = Vista(lq, reinterpret_cast<uint64_t>(v->im[0]), VK_FORMAT_R32_UINT, 2, VK_IMAGE_ASPECT_COLOR_BIT);
	vs.cv[3] = Vista(lq, reinterpret_cast<uint64_t>(v->im[0]), VK_FORMAT_R32_UINT, 3, VK_IMAGE_ASPECT_COLOR_BIT);
	vs.cv[4] = Vista(lq, reinterpret_cast<uint64_t>(v->im[1]), static_cast<VkFormat>(ps.rt[1].formato), 0, VK_IMAGE_ASPECT_COLOR_BIT);
	vs.cv[5] = Vista(lq, reinterpret_cast<uint64_t>(v->im[2]), static_cast<VkFormat>(ps.rt[2].formato), 0, VK_IMAGE_ASPECT_COLOR_BIT);
	vs.sten  = ps.prof.formato == VK_FORMAT_D32_SFLOAT_S8_UINT;
	vs.dv    = Vista(lq, reinterpret_cast<uint64_t>(v->im[3]), static_cast<VkFormat>(ps.prof.formato), 0,
	                 VK_IMAGE_ASPECT_DEPTH_BIT | (vs.sten ? VK_IMAGE_ASPECT_STENCIL_BIT : 0u));
	bool ok = vs.dv != VK_NULL_HANDLE;
	for (VkImageView x: vs.cv) ok = ok && x != VK_NULL_HANDLE;
	AnclaSeg* a = ok ? AnclaNueva(lq, ps, vs, dib, i, j) : nullptr;
	// (VerSoltar en las dos listas DESPUES de sus vistas: las imagenes propias se destruyen con la ultima)
	RnEnvio::AlReciclar(lp, &VerSoltar, v);
	RnEnvio::AlReciclar(lq, &VerSoltar, v);
	if (a == nullptr) {
		RnEnvio::Descartar(lp), RnEnvio::Descartar(lq);
		return;
	}
	a->ver = v;
	a->ini = ini, a->dw = static_cast<uint32_t>(fin - ini);
	RnEnvio::Llamada(lp, &VerPre, v);
	RnEnvio::Llamada(lq, &AnclaGrabar, a);
	RnEnvio::Cerrar(lp), RnEnvio::Cerrar(lq);
	auto ip = std::make_unique<EscenaPuraReg::Info>();
	auto iq = std::make_unique<EscenaPuraReg::Info>();
	ip->tex.assign(RnSombras::TexW, 0), iq->tex.assign(RnSombras::TexW, 0);
	for (const Dib& d: a->dib)
		for (uint32_t t = 0; t < d.ntx; ++t) iq->tex[d.txi[t] >> 6u] |= uint64_t {1} << (d.txi[t] & 63u);
	Destinos(ps, *ip), Destinos(ps, *iq);
	iq->prep = &AnclaPrep, iq->prep_arg = a;
	EscenaPuraReg::Registrar(ini, std::move(ip));
	EscenaPuraReg::Registrar(fin, std::move(iq));
	// (AsociarAncla que falla ya descarta su lista; sin la de fin no hay post_ok: VerSoltar no compara)
	const bool okp = RnEnvio::AsociarAncla(lp, ini);
	if (!okp) EscenaPuraReg::Quitar(ini), EscenaPuraReg::Quitar(fin), RnEnvio::Descartar(lq);
	if (okp && !RnEnvio::AsociarAncla(lq, fin)) EscenaPuraReg::Quitar(fin);
}

void InformeN() {
	if (g_faltan.exchange(false, std::memory_order_relaxed)) Informe(); // (12-10g: pares sin traducir + su codigo, para gen.py)
	const CuentaN& q = g_n;
	const double   L = q.pases.load() == 0 ? 1.0 : static_cast<double>(q.pases.load());
	char           mot[900];
	size_t         at = 0;
	for (uint32_t m = 0; m < MotivosNN && at < sizeof(mot); ++m)
		if (q.motivo[m].load() != 0)
			at += static_cast<size_t>(std::snprintf(mot + at, sizeof(mot) - at, " %s %.1f", kMotivoN[m], static_cast<double>(q.motivo[m].load()) / L));
	const auto   MN  = [&q](int a, int c) { return static_cast<unsigned long long>(q.malla[a][c].load()); };
	const double nat = static_cast<double>(q.nativos.load()) / L, us = static_cast<double>(q.ns.load()) / 1e3 / L;
	std::printf("[escena-pura] DIBUJO lista 5 (pase 2) pases %llu | draws por pase %.1f: NATIVOS %.1f, al juego %.1f | motivo:%s | us del "
	            "gancho por pase %.1f (%.2f por nativo) frente al emulador %.1f (nativos x 1.4 us) | tramos %llu, sin tramo (traducidos por "
	            "el emulador) %llu | pipelines %llu (fallidos %llu) | CB regs 0x%x/0x%x val 0x%x | antes: ok %llu, textura %llu, destino %llu, "
	            "ahora no %llu | fases us por pase: pase %.1f anotar %.1f grabar %.1f asociar %.1f (%.2f por tramo) | malla por que "
	            "[fuera de bloque / mas largo / sin VkBuffer aun / fallido / liberado / listo / sin ranura / grande]: indices "
	            "%llu/%llu/%llu/%llu/%llu/%llu/%llu/%llu flujos %llu/%llu/%llu/%llu/%llu/%llu/%llu/%llu\n",
	            static_cast<unsigned long long>(q.pases.load()), static_cast<double>(q.entradas.load()) / L, nat,
	            static_cast<double>(q.juego.load()) / L, at == 0 ? " ninguno" : mot, us, nat > 0 ? us / nat : 0.0, nat * 1.4,
	            static_cast<unsigned long long>(q.tramos.load()), static_cast<unsigned long long>(q.tramos_mal.load()),
	            static_cast<unsigned long long>(g_vk.creados.load()), static_cast<unsigned long long>(g_vk.fallidos.load()),
	            q.cb_reg0.load(), q.cb_reg1.load(), q.cb_val1.load(),
	            static_cast<unsigned long long>(EscenaPuraReg::g_antes_ok.load()), static_cast<unsigned long long>(EscenaPuraReg::g_antes_tex.load()),
	            static_cast<unsigned long long>(EscenaPuraReg::g_antes_dst.load()), static_cast<unsigned long long>(EscenaPuraReg::g_antes_ahora.load()),
	            static_cast<double>(q.f_pase.load()) / 1e3 / L, static_cast<double>(q.f_anotar.load()) / 1e3 / L,
	            static_cast<double>(q.f_grabar.load()) / 1e3 / L, static_cast<double>(q.f_asociar.load()) / 1e3 / L,
	            q.tramos.load() + q.tramos_mal.load() == 0 ? 0.0
	                : static_cast<double>(q.f_grabar.load() + q.f_asociar.load()) / 1e3 / static_cast<double>(q.tramos.load() + q.tramos_mal.load()),
	            MN(0, 0), MN(0, 1), MN(0, 2), MN(0, 3), MN(0, 4), MN(0, 5), MN(0, 6), MN(0, 7), MN(1, 0), MN(1, 1), MN(1, 2), MN(1, 3),
	            MN(1, 4), MN(1, 5), MN(1, 6), MN(1, 7));
	std::printf("[escena-pura] (12-10) MALLA: altas como bloque de la malla %llu (12-10f: bufer por defecto global, dueno 0, total %llu), adelantados en su cola %llu, pedidos %llu | "
	            "VERIFICAR (coste aparte) us por pase verificado %.1f en %llu pases | primero sin resolver: %s\n",
	            static_cast<unsigned long long>(g_m_alta.load()), static_cast<unsigned long long>(MallaNativa::g_alias_global.load()),
	            static_cast<unsigned long long>(g_m_urgente.load()), static_cast<unsigned long long>(g_m_pedido.load()),
	            q.verif_pases.load() == 0 ? 0.0 : static_cast<double>(q.f_verif.load()) / 1e3 / static_cast<double>(q.verif_pases.load()),
	            static_cast<unsigned long long>(q.verif_pases.load()), g_m_dicho.load() ? g_m_txt : "-");
	if (q.motivo[NDestino].load() != 0) {
		char pa[256];
		size_t pt = 0;
		for (uint32_t k = 0; k < 16 && pt < sizeof(pa); ++k)
			if (g_fallo_paso[k].load() != 0)
				pt += static_cast<size_t>(std::snprintf(pa + pt, sizeof(pa) - pt, " %u=%llu", k, static_cast<unsigned long long>(g_fallo_paso[k].load())));
		std::printf("[escena-pura] DESTINO pases fallidos por paso (1-2 area, 3-8 registros, 10 RT0..3, 11 RT4, 12 RT5, 13 profundidad):%s | "
		            "reusados del pase anterior (cache ocupada) %llu | primero: %s\n",
		            pt == 0 ? " ninguno" : pa, static_cast<unsigned long long>(g_reusados.load()), g_fallo_dicho.load() ? g_fallo_txt : "-");
	}
	{
		const auto A = [](const std::atomic<uint64_t>& x) { return static_cast<unsigned long long>(x.load()); };
		const double nn = static_cast<double>(q.nativos.load());
		{
		const auto pe = [&q](int k) { const uint64_t n = q.an_n[k].load(); return n == 0 ? 0.0 : static_cast<double>(q.an_ns[k].load()) / 1e3 / static_cast<double>(n); };
		std::printf("[escena-pura] (12-10k) TEXTURA por que: no 2D %llu, T#/S# no sano %llu, recien pedida %llu, pedida sin resolver %llu, "
		            "no se puede %llu, tabla llena %llu, lectura %llu | vistas muertas (imagen destruida, vueltas a pedir) %llu, espera agotada %llu | "
		            "(12-10n) entradas viejas reutilizadas %llu, nativas con textura pasajera (plazo corto) %llu\n",
		            static_cast<unsigned long long>(g_tex_por[0].load()), static_cast<unsigned long long>(g_tex_por[1].load()),
		            static_cast<unsigned long long>(g_tex_por[2].load()), static_cast<unsigned long long>(g_tex_por[3].load()),
		            static_cast<unsigned long long>(g_tex_por[4].load()), static_cast<unsigned long long>(g_tex_por[5].load()),
		            static_cast<unsigned long long>(g_tex_por[6].load()), static_cast<unsigned long long>(RnSombras::g_vistas_muertas.load()),
		            static_cast<unsigned long long>(RnSombras::g_vistas_espera_agotada.load()),
		            static_cast<unsigned long long>(RnSombras::g_tex_reemplazos.load()), static_cast<unsigned long long>(g_dec_tex_pasa.load()));
		std::printf("[escena-pura] (12-10m) TEXTURAS AL MOMENTO (tabla sin cerrojo de la cache, mismo fotograma): resueltas %llu, "
		            "sin muestreador aun %llu | tabla: publicadas %llu, aciertos %llu, fallos %llu, quitadas (imagen destruida) %llu\n",
		            static_cast<unsigned long long>(RnSombras::g_tex_al_momento.load()), static_cast<unsigned long long>(RnSombras::g_tex_al_momento_no.load()),
		            static_cast<unsigned long long>(SombrasTex::g_vistas_pub.load()), static_cast<unsigned long long>(SombrasTex::g_vistas_ok.load()),
		            static_cast<unsigned long long>(SombrasTex::g_vistas_no.load()), static_cast<unsigned long long>(SombrasTex::g_vistas_quitadas.load()));
		std::printf("[escena-pura] (12-10i) RETENIDAS al juego sin anotar %.1f por pase | (12-10l) nativas que cayeron al juego (cambio unico) %llu\n", static_cast<double>(g_dec_saltos.load()) / L, static_cast<unsigned long long>(g_dec_alterna.load()));
		std::printf("[escena-pura] (12-10h) ANOTAR us por entrada: nativa %.2f, al juego %.2f (el 'por nativo' de DIBUJO reparte el gancho "
		            "ENTERO -tambien las entradas que van al juego- entre los nativos)\n", pe(1), pe(0));
		{
			const auto   U  = [](const std::atomic<uint64_t>& x) { return static_cast<double>(x.load()); };
			const double dn = std::max(1.0, U(q.g_draws)), sn = std::max(1.0, U(q.g_segs)), ln = std::max(1.0, U(q.listas));
			std::printf("[escena-pura] (12-10m) COSTE POR DRAW: anotar nativa %.2f us (LeeG por entrada nativa %.1f, antes ~20) | grabar: "
			            "bucle de draws %.3f us por draw, fijo por segmento %.2f us (%.2f draws por segmento -> %.3f us por draw), abrir+vistas "
			            "%.2f us por lista | fijaciones de malla pedidas %llu, ahorradas (misma malla en el pase) %llu\n",
			            pe(1), q.lect_n.load() == 0 ? 0.0 : U(q.lect_g) / U(q.lect_n), U(q.g_draws_ns) / 1e3 / dn, U(q.g_seg) / 1e3 / sn,
			            dn / sn, U(q.g_seg) / 1e3 / dn, U(q.g_abrir) / 1e3 / ln, A(q.fij_pedidas), A(q.fij_ahorradas));
		}
	}
	std::printf("[escena-pura] (10) VARIOS TRAMOS POR LISTA: listas por pase %.2f, tramos por lista %.2f | grabar+asociar por draw "
		            "nativo %.3f us (objetivo < 1.4) | vistas de destino creadas %llu, reusadas %llu, (12-10n) juego entero reusado %llu\n",
		            static_cast<double>(q.listas.load()) / L,
		            q.listas.load() == 0 ? 0.0 : static_cast<double>(q.tramos.load() + q.tramos_mal.load()) / static_cast<double>(q.listas.load()),
		            nn == 0 ? 0.0 : static_cast<double>(q.f_grabar.load() + q.f_asociar.load()) / 1e3 / nn,
		            A(g_vc.creadas), A(g_vc.reusadas), A(g_vc.juego_reusado));
		std::printf("[escena-pura] (6) ANIMADAS flujos por fotograma: skinning GPU %llu, fuente de la cola %llu (%.1f KB/pase) | al juego: "
		            "skinning sin salida %llu, sin fuente %llu (cola %s), otro flujo %llu | retenidas %llu, caidas %llu | tabla k = "
		            "estatica %llu\n",
		            A(g_an.skin), A(g_an.cpu), static_cast<double>(g_an.cpu_bytes.load()) / 1024.0 / L, A(g_an.sin_skin), A(g_an.sin_fuente),
		            Limpio() ? "sin usar (LIMPIO: cache del emulador en el ancla)" : RnColaFuentes::g_fuente.load() != nullptr ? "viva" : "SIN PUBLICAR", A(g_an.otro_flujo), A(g_an.retenidas),
		            A(g_an.caidas), A(g_an.estaticas));
		std::printf("[escena-pura] (12-10m) ANIMADAS por que (por pase):");
		for (uint32_t i = 0; i < AnimPorN; ++i)
			if (g_anm[i].load(std::memory_order_relaxed) != 0) std::printf(" %s %.2f |", kAnimPor[i], static_cast<double>(g_anm[i].load()) / L);
		std::printf(" piel-sombras pedidas resueltas %llu, sin resolver %llu\n", A(PielSombras::G().resueltas), A(PielSombras::G().no_resueltas));
	}
	{ // (12-11q) regla del usuario: el emulador no traduce NINGUN draw del pase. Tiene que dar 0.
		const double L2 = std::max<double>(1.0, static_cast<double>(g_n.pases.load()));
		std::printf("[escena-pura] (12-11q) DRAWS DEL PASE HECHOS POR EL EMULADOR por pase: %.1f (al juego al anotar %.1f + segmentos "
		            "devueltos en el ancla %.1f) de %.1f | nativos de verdad %.1f (tiene que ser el 100%%)\n",
		            (static_cast<double>(g_n.juego.load()) + static_cast<double>(g_ac.draws_mal.load())) / L2,
		            static_cast<double>(g_n.juego.load()) / L2, static_cast<double>(g_ac.draws_mal.load()) / L2,
		            static_cast<double>(g_n.entradas.load()) / L2, static_cast<double>(g_ac.draws_ok.load()) / L2);
	}
	if (Limpio()) {
		const auto     U  = [](const std::atomic<uint64_t>& x) { return static_cast<unsigned long long>(x.load()); };
		const double   sg = std::max<double>(1.0, static_cast<double>(g_ac.segs.load()));
		std::printf("[escena-pura] (12-11j) LIMPIO ancla: segmentos %llu, ejecutados nativos %llu (draws %llu), al emulador en el "
		            "ancla %llu, registro viejo %llu | prep %.1f us por segmento | releido en el ancla [igual/CAMBIADO]: constantes y "
		            "filas %llu/%llu, rango de indices %llu/%llu, V# de indices %llu/%llu | EscenaPuraAntes: ok %llu, texturas %llu, "
		            "destinos %llu, ahora no %llu, relectura %llu | al emulador en el ancla por:",
		            U(g_ac.segs), U(g_ac.segs_ok), U(g_ac.draws_ok), U(g_ac.segs) - U(g_ac.segs_ok), U(g_ac.vieja),
		            static_cast<double>(g_ac.prep_ns.load()) / 1e3 / sg, U(g_ac.ubo[0]), U(g_ac.ubo[1]), U(g_ac.rango[0]),
		            U(g_ac.rango[1]), U(g_ac.ib[0]), U(g_ac.ib[1]), U(EscenaPuraReg::g_antes_ok), U(EscenaPuraReg::g_antes_tex),
		            U(EscenaPuraReg::g_antes_dst), U(EscenaPuraReg::g_antes_ahora), U(EscenaPuraReg::g_antes_prep));
		for (uint32_t i = 0; i < MotivosNN; ++i)
			if (g_ac.mal[i].load() != 0) std::printf(" %s %llu", kMotivoN[i], U(g_ac.mal[i]));
		std::printf(" | T# cambiado tras anotar %llu (palabras w0..7:", U(g_tex_por[7]));
		for (uint32_t w = 0; w < 8; ++w) std::printf(" %llu", U(g_txw_mask[w]));
		std::printf(") mismo T# en otro hueco de g_tex %llu | (12-11l) muestreador con sesgo de LOD %llu, sin %llu, sin resolver %llu, (12-11m) vista no publicada %llu, (12-11n) sesgo cambiado por S# compartido %llu%s%s\n",
		            U(g_tex_hueco), U(g_lod_con[1]), U(g_lod_con[0]), U(g_lod_mal), U(g_vista_mal), U(g_lod_compartido), g_txw_dicho.load() ? " | primero: " : "", g_txw_dicho.load() ? g_txw_txt : "");
		std::printf("[escena-pura] (12-11k) COSTE del ancla por segmento: total %.1f us = ObtainBuffer (indices %.1f + flujos %.1f, solo hilo de "
		            "render) + relectura/Describir/UBO %.1f | constantes CAMBIADAS: draws con VS %llu, con PS %llu | por dword (prog:dword "
		            "origen[ptr/off] veces primero anotar->ancla):",
		            static_cast<double>(g_ac.prep_ns.load()) / 1e3 / sg, static_cast<double>(g_ac.cache_ns.load()) / 1e3 / sg,
		            static_cast<double>(g_cache_ns_vb.load()) / 1e3 / sg,
		            static_cast<double>(g_ac.prep_ns.load() - g_ac.cache_ns.load() - std::min(g_ac.prep_ns.load(), g_cache_ns_vb.load())) / 1e3 / sg,
		            U(g_ubo_dif_vs), U(g_ubo_dif_ps));
		for (const UboDif& e: g_ubo_dif)
			if (e.prog.load() != 0)
				std::printf(" %012llx:%u [%d/0x%x] %llu %08x->%08x |", static_cast<unsigned long long>(e.prog.load() >> 16u), e.idx.load(), e.ptr.load(),
				            static_cast<unsigned>(e.off.load()), U(e.n), e.val0.load(), e.val1.load());
		std::printf("\n");
		{ // (12-12 escena-gd) desglose del ancla por partes y lecturas (directas / camino de siempre)
			const auto     X  = [&](const std::atomic<uint64_t>& v) { return static_cast<double>(v.load()) / 1e3 / sg; };
			const uint64_t lt = g_lg[0][1].load(), lf = g_lg[1][1].load();
			const double   nt = static_cast<double>(g_lg_ns[0].load()) / 1e3, nf = static_cast<double>(g_lg_ns[1].load()) / 1e3;
			std::printf("[escena-ancla] (12-12) us por segmento, acumulado (%.0f segmentos): programa+rango+indices %.1f, Describir VS %.1f, Describir PS "
			            "%.1f (T#/S# dentro de VS+PS %.1f), comparar+UBO %.1f | lecturas de tablas: directas %llu, camino de siempre %llu (%.1f us cada una, "
			            "%.1f us por segmento) | filas de instancia (siempre camino de siempre) %llu (%.1f us cada una) | KYTY_ESCENA_GD %s\n",
			            sg, X(g_ep_ns[0]), X(g_ep_ns[1]), X(g_ep_ns[2]), X(g_ep_tex_ns), X(g_ep_ns[3]), U(g_lg[0][0]), U(g_lg[0][1]),
			            lt ? nt / static_cast<double>(lt) : 0.0, nt / sg, U(g_lg[1][1]), lf ? nf / static_cast<double>(lf) : 0.0,
			            EscenaGd() ? "ON" : "off");
		}
		if (g_verif_on) {
			std::printf("[escena-pura] (12-11j) VERIFICAR LIMPIO segmentos comparados %llu (%llu pixeles), fallidos %llu: DISTINTOS",
			            U(g_vl_n), U(g_vl_px), U(g_vl_fallo));
			for (uint32_t t = 0; t < kVerT; ++t) std::printf(" %s %llu", kVerTN[t], U(g_vl_dif[t]));
			std::printf(" (tiene que ser 0) | (12-11k) segmentos con constantes del ANCLA %llu (con diferencias %llu), del ANOTAR %llu (con "
			            "diferencias %llu)%s%s\n", U(g_vl_modo_n[0]), U(g_vl_modo_mal[0]), U(g_vl_modo_n[1]), U(g_vl_modo_mal[1]),
			            g_vl_dicho.load() ? " | primera: " : "", g_vl_dicho.load() ? g_vl_txt : "");
			std::printf("[escena-pura] (12-11o) PM4 DEL JUEGO en los tramos: segmentos %llu, draws %llu, segmentos con otro n de draws %llu | "
			            "CB_TARGET_MASK distinto del nativo %llu, CB_COLOR_CONTROL no normal %llu, draws con mezcla encendida por RT:",
			            U(g_pa.segs), U(g_pa.draws), U(g_pa.draws_distinto_n), U(g_pa.mask_mal), U(g_pa.colctl_mal));
			for (uint32_t b = 0; b < 8; ++b) std::printf(" %u:%llu", b, U(g_pa.blend_on[b]));
			std::printf(" | paquetes:");
			for (uint32_t o = 0; o < 256; ++o)
				if (g_pa.opc[o].load() != 0) std::printf(" %02x:%u", o, g_pa.opc[o].load());
			std::printf(" | %s | registros del primer tramo:%s\n", g_pa.dicho.load() ? g_pa.txt : "-", g_pa.regs);
			std::printf("[escena-pura] (12-11p) DRAWS juego/nativo (solo DRAW_INDEX_OFFSET_2/DRAW_INDEX_2; INDEX_BASE aparte): rango de indices "
			            "distinto %llu, base de indices distinta %llu | primer segmento distinto: %s\n",
			            U(g_pa.rango_mal), U(g_pa.base_mal), g_pa.seg_dicho.load() ? g_pa.seg : "-");
			std::printf("[escena-pura] (12-11m) VERIFICAR por sesgo de LOD: con sesgo %llu (con diferencias %llu), sin sesgo %llu (con diferencias %llu) | "
			            "por par [segmentos bien/con diferencias] (solo los que tuvieron alguna diferencia):",
			            U(g_vl_sesgo_n[0]), U(g_vl_sesgo_mal[0]), U(g_vl_sesgo_n[1]), U(g_vl_sesgo_mal[1]));
			for (uint32_t r = 0; r < EscenaPuraT::ParesN && r < 256; ++r)
				if (g_vl_par[r][1].load() != 0)
					std::printf(" %u(VS %016llx PS %016llx) %llu/%llu |", r, static_cast<unsigned long long>(EscenaPuraT::kPares[r].vs),
					            static_cast<unsigned long long>(EscenaPuraT::kPares[r].ps), U(g_vl_par[r][0]), U(g_vl_par[r][1]));
			std::printf("\n");
		}
	}
	if (g_verif_on && !Limpio())
		std::printf("[escena-pura] VERIFICAR comparaciones %llu (%llu pixeles por destino): DISTINTOS RT0 %llu RT1 %llu RT2 %llu RT3 %llu RT4 %llu "
		            "RT5 %llu | lista negra %016llx%016llx | primer distinto: %s\n",
		            static_cast<unsigned long long>(q.verif_n.load()), static_cast<unsigned long long>(q.verif_px.load()),
		            static_cast<unsigned long long>(q.verif_mal[0].load()), static_cast<unsigned long long>(q.verif_mal[1].load()),
		            static_cast<unsigned long long>(q.verif_mal[2].load()), static_cast<unsigned long long>(q.verif_mal[3].load()),
		            static_cast<unsigned long long>(q.verif_mal[4].load()), static_cast<unsigned long long>(q.verif_mal[5].load()),
		            static_cast<unsigned long long>(g_negra[1].load()), static_cast<unsigned long long>(g_negra[0].load()),
		            g_dif_dicho.load() ? g_dif_txt : "-");
	std::fflush(stdout);
}

// La lista 5 en nativo. El juego emite la lista en TRAMOS seguidos (mismo orden de entradas): los de entradas descritas
// tienen su lista de Vulkan asociada a su sitio de la DCB (rn-envio AsociarTramo): el hilo de render la ejecuta ahi y NO
// traduce ese PM4; si en ese momento algo no vale (EscenaPuraAntes) o la lista no se pudo asociar, el emulador traduce el
// PM4 como siempre (el juego lo emitio igual): nunca un hueco ni un fotograma sin esos draws.
uint64_t Dibujar(uint64_t renderer, uint64_t cont, int64_t* rc, int32_t lista, int32_t cascada) {
	const uint64_t t0 = AhoraNs();
	auto* const    be = reinterpret_cast<uint64_t*>(cont + 0x178 + static_cast<uint64_t>(lista) * 0x28);
	const uint64_t b = be[0], e = be[1];
	if (e <= b || (e - b) % 0x20 != 0 || (e - b) > (1ull << 22u) || !IniciarVk()) return g_original(renderer, cont, rc, lista, cascada);
	const uint64_t n  = (e - b) / 0x20;
	const uint64_t np = g_n.pases.fetch_add(1, std::memory_order_relaxed) + 1;
	g_dec_pase.store(np, std::memory_order_relaxed); // (12-10i) reloj de las retenciones
	g_n.entradas.fetch_add(n, std::memory_order_relaxed);
	uint32_t ctxf = 0;
	auto*    cmd  = reinterpret_cast<AgcCommandBuffer*>(*reinterpret_cast<uint64_t*>(rc[0]));
	Pase     ps;
	MotivoN  mp = NOtro;
	const bool pase_ok = Lee(ctxf, static_cast<uint64_t>(rc[0]) + 8) && (ctxf & 4u) == 0 && cmd != nullptr && LeerPase(rc, ps, mp);
	const uint64_t t1 = AhoraNs();
	g_n.f_pase.fetch_add(t1 - t0, std::memory_order_relaxed);
	if (!pase_ok) {
		g_n.motivo[mp].fetch_add(n, std::memory_order_relaxed);
		g_n.juego.fetch_add(n, std::memory_order_relaxed);
		const uint64_t r = g_original(renderer, cont, rc, lista, cascada);
		if (np == 30 || np % 600 == 0) InformeN();
		return r;
	}
	const int32_t pase = static_cast<int32_t>(rc[0x27]);
	// (locales, no thread_local: un job del juego anidado en este hilo -espera de carga dentro de 0xab57d0- puede volver a
	// entrar aqui, como en sombras-puras)
	// (12-10j) desde que se leen vistas de g_tex hasta que se asocia: ~Image espera a que acabe (RnSombras::VistasMuertas)
	struct Grabando {
		uint64_t gen;
		Grabando() : gen(RnSombras::g_tex_gen.load(std::memory_order_acquire)) { RnSombras::g_grabando.fetch_add(1, std::memory_order_acq_rel); }
		~Grabando() { RnSombras::g_grabando.fetch_sub(1, std::memory_order_acq_rel); }
		[[nodiscard]] bool Vale() const { return RnSombras::g_tex_gen.load(std::memory_order_acquire) == gen; }
	} grabando;
	std::vector<Dib>     dib(n);
	std::vector<char>    si(n, 0);
	std::vector<Fijadas> fj(n);
	Ctx                  cx; // (12-10m) fijaciones de malla, rasterizado y registros del pase (una vez por pase)
	uint64_t nat = 0;
	Arrastre ar;
	MisLecturas().n = 0, MisLecturas().sig = 0; // (12-10o) tramos leidos: validos durante este pase
	ar.r1a = static_cast<uint64_t>(rc[0x1a]) & M48, ar.r1f = static_cast<uint64_t>(rc[0x1f]) & M48;
	for (uint64_t i = 0; i < n; ++i) {
		MotivoN m = NOtro;
		fj[i].b.clear();
		ar.Paso(b + i * 0x20);
		const uint64_t ta0 = AhoraNs();
		t_lect_g      = 0;
		const bool ok = Anotar(rc, pase, lista, ps, b + i * 0x20, dib[i], fj[i], m, ar, cx);
		g_n.an_ns[ok ? 1 : 0].fetch_add(AhoraNs() - ta0, std::memory_order_relaxed);
		if (ok) g_n.lect_g.fetch_add(t_lect_g, std::memory_order_relaxed), g_n.lect_n.fetch_add(1, std::memory_order_relaxed);
		g_n.an_n[ok ? 1 : 0].fetch_add(1, std::memory_order_relaxed);
		if (dib[i].anim_clave != 0) NotaAnim(dib[i].anim_clave, dib[i].anim_fot, ok, m == NAnimada);
		// (12-10i) solo lo anotado de verdad cambia la retencion (un salto por retencion no la alarga)
		if (dib[i].dec_k != 0) DecNota(dib[i].dec_k, ok, m, dib[i].tex_pend);
		if (ok) {
			si[i] = 1;
			++nat;
		} else {
			g_n.motivo[m].fetch_add(1, std::memory_order_relaxed);
			SoltarMallas(fj[i]);
		}
	}
	const uint64_t t2 = AhoraNs();
	g_n.f_anotar.fetch_add(t2 - t1, std::memory_order_relaxed);
	uint64_t t_grabar = 0, t_asociar = 0;
	const bool verif = g_verif_on && np % g_verif_n == 0;
	uint64_t   hechos = 0, t_juego = 0; // (ns de la emision del juego: no son coste del gancho)
	std::vector<Corrida> cor;           // (10) corridas nativas de este pase: UNA lista con un segmento por corrida
	for (uint64_t i = 0; i < n;) {
		uint64_t j = i;
		while (j < n && si[j] == si[i]) ++j;
		be[0] = b + i * 0x20, be[1] = b + j * 0x20;
		if (si[i] == 0 || nat == 0) {
			const uint64_t tj = AhoraNs();
			(void)g_original(renderer, cont, rc, lista, cascada);
			t_juego += AhoraNs() - tj;
			i = j;
			continue;
		}
		uint32_t* const ini   = cmd->cursor_up;
		uint32_t* const fondo = cmd->bottom;
		const uint64_t  tj    = AhoraNs();
		(void)g_original(renderer, cont, rc, lista, cascada);
		t_juego += AhoraNs() - tj;
		uint32_t* const fin = cmd->cursor_up;
		// tramo contiguo en el mismo bloque de la DCB (si el juego salto de bloque, lo traduce el emulador)
		const bool cabe = ini != nullptr && fin > ini && cmd->bottom == fondo && static_cast<uint64_t>(fin - ini) < (1ull << 20u);
		if (cabe && (!verif || Limpio())) { // (10) se graba al final, con las demas corridas del pase, en la misma lista
			cor.push_back({i, j, ini, static_cast<uint32_t>(fin - ini)});
			i = j;
			continue;
		}
		bool asociado = false;
		if (cabe) {
			Fijadas todo;
			for (uint64_t k = i; k < j; ++k) todo.Mover(fj[k]);
			Verif* v = VerifNueva();
			if (v != nullptr) {
				v->ancho = ps.ancho, v->alto = ps.alto;
				for (uint64_t k = i; k < j; ++k) v->pares[dib[k].par >> 6u] |= uint64_t {1} << (dib[k].par & 63u);
			}
			const uint64_t tg = AhoraNs();
			RnEnvio::Lista* l = Grabar(ps, dib.data() + i, j - i, todo, v, cx.pins);
			if (l != nullptr && !grabando.Vale()) { // (12-10j: una vista de textura murio mientras se grababa)
				RnEnvio::Descartar(l);
				l = nullptr;
			}
			SoltarMallas(todo);
			const uint64_t ta = AhoraNs();
			t_grabar += ta - tg;
			if (l != nullptr) {
				auto in = std::make_unique<EscenaPuraReg::Info>();
				in->tex.assign(RnSombras::TexW, 0);
				for (uint64_t k = i; k < j; ++k)
					for (uint32_t t = 0; t < dib[k].ntx; ++t) in->tex[dib[k].txi[t] >> 6u] |= uint64_t {1} << (dib[k].txi[t] & 63u);
				Destinos(ps, *in);
				const uint32_t dw = static_cast<uint32_t>(fin - ini);
				if (v == nullptr) {
					EscenaPuraReg::Registrar(ini, std::move(in));
					asociado = RnEnvio::AsociarTramo(l, ini, dw);
					if (!asociado) EscenaPuraReg::Quitar(ini);
				} else {
					// (12-10g, verificacion) la lista en el cursor de DETRAS del tramo (el emulador lo dibuja, despues lo nativo
					// encima): se compara al reciclarla.
					EscenaPuraReg::Registrar(fin, std::move(in));
					if (RnEnvio::AsociarAncla(l, fin)) v->b_ok.store(true, std::memory_order_release);
					else EscenaPuraReg::Quitar(fin);
					asociado = false; // (lo dibuja tambien el emulador)
				}
			} else if (v != nullptr) {
				v->refs.store(1);
				VerifComparar(v);
			}
			t_asociar += AhoraNs() - ta;
		}
		for (uint64_t k = i; k < j; ++k) SoltarMallas(fj[k]);
		if (asociado) {
			g_n.tramos.fetch_add(1, std::memory_order_relaxed);
			hechos += j - i;
		} else {
			g_n.tramos_mal.fetch_add(1, std::memory_order_relaxed);
		}
		i = j;
	}
	if (!cor.empty() && Limpio() && verif) {
		// (12-11j) VERIFICAR LIMPIO: el juego lo emite todo; un segmento (rotando) se dibuja aparte y se compara entero
		const size_t c = static_cast<size_t>((np / std::max<uint32_t>(1u, g_verif_n)) % cor.size());
		VerificarLimpio(ps, dib.data(), cor[c].i, cor[c].j, cor[c].ini, cor[c].ini + cor[c].dw, cx.pins);
	} else if (!cor.empty() && Limpio()) {
		// (12-11j) LIMPIO: UNA lista, un segmento por corrida; cada segmento = AnclaPrep (relectura y cache del emulador en
		// EscenaPuraAntes) + Llamada que graba en ese punto. Sin MallasPuras, sin cola, sin vistas de g_tex grabadas aqui.
		Fijadas todo;
		for (const Corrida& c: cor)
			for (uint64_t k = c.i; k < c.j; ++k) todo.Mover(fj[k]);
		const uint64_t  tg = AhoraNs();
		RnEnvio::Lista* l  = AbrirLista(todo, cx.pins);
		SoltarMallas(todo);
		Vistas                 vs;
		bool                   okl = l != nullptr && CrearVistas(l, ps, vs);
		std::vector<AnclaSeg*> as(cor.size(), nullptr);
		for (size_t c = 0; okl && c < cor.size(); ++c) {
			as[c] = AnclaNueva(l, ps, vs, dib.data(), cor[c].i, cor[c].j);
			okl   = as[c] != nullptr;
			if (okl) RnEnvio::Llamada(l, &AnclaGrabar, as[c]), (void)RnEnvio::Segmento(l);
		}
		if (!okl && l != nullptr) RnEnvio::Descartar(l), l = nullptr;
		if (l != nullptr) RnEnvio::Cerrar(l);
		const uint64_t ta = AhoraNs();
		t_grabar += ta - tg;
		if (l != nullptr) {
			std::vector<RnEnvio::TramoDcb> sd(cor.size());
			std::unique_ptr<bool[]>        ok(new bool[cor.size()]);
			for (size_t c = 0; c < cor.size(); ++c) {
				auto in = std::make_unique<EscenaPuraReg::Info>();
				in->tex.assign(RnSombras::TexW, 0);
				for (uint64_t k = cor[c].i; k < cor[c].j; ++k)
					for (uint32_t t = 0; t < dib[k].ntx; ++t) in->tex[dib[k].txi[t] >> 6u] |= uint64_t {1} << (dib[k].txi[t] & 63u);
				Destinos(ps, *in);
				in->prep = &AnclaPrep, in->prep_arg = as[c];
				as[c]->ini = cor[c].ini, as[c]->dw = cor[c].dw;
				EscenaPuraReg::Registrar(cor[c].ini, std::move(in));
				sd[c].inicio = cor[c].ini, sd[c].dw = cor[c].dw;
			}
			(void)RnEnvio::AsociarTramos(l, sd.data(), static_cast<uint32_t>(cor.size()), ok.get());
			for (size_t c = 0; c < cor.size(); ++c) {
				if (ok[c]) {
					g_n.tramos.fetch_add(1, std::memory_order_relaxed);
					hechos += cor[c].j - cor[c].i;
				} else {
					EscenaPuraReg::Quitar(cor[c].ini);
					g_n.tramos_mal.fetch_add(1, std::memory_order_relaxed);
				}
			}
		} else {
			g_n.tramos_mal.fetch_add(cor.size(), std::memory_order_relaxed);
		}
		g_n.listas.fetch_add(1, std::memory_order_relaxed);
		t_asociar += AhoraNs() - ta;
	} else if (!cor.empty()) {
		// (10) UNA lista para todas las corridas del pase; cada segmento se ejecuta en su sitio de la DCB y salta su tramo,
		// en el orden de la DCB (nada se reordena). Un segmento que no se asocie o que no valga al llegar (EscenaPuraAntes)
		// lo traduce el emulador como siempre: los demas siguen.
		Fijadas todo;
		for (const Corrida& c: cor)
			for (uint64_t k = c.i; k < c.j; ++k) todo.Mover(fj[k]);
		const uint64_t  tg = AhoraNs();
		RnEnvio::Lista* l  = GrabarVarios(ps, dib.data(), cor, todo, cx.pins);
		if (l != nullptr && !grabando.Vale()) { // (12-10j: una vista de textura murio mientras se grababa)
			RnEnvio::Descartar(l);
			l = nullptr;
		}
		SoltarMallas(todo);
		const uint64_t ta = AhoraNs();
		t_grabar += ta - tg;
		if (l != nullptr) {
			std::vector<RnEnvio::TramoDcb> sd(cor.size());
			std::unique_ptr<bool[]>        ok(new bool[cor.size()]);
			for (size_t c = 0; c < cor.size(); ++c) {
				auto in = std::make_unique<EscenaPuraReg::Info>();
				in->tex.assign(RnSombras::TexW, 0);
				for (uint64_t k = cor[c].i; k < cor[c].j; ++k)
					for (uint32_t t = 0; t < dib[k].ntx; ++t) in->tex[dib[k].txi[t] >> 6u] |= uint64_t {1} << (dib[k].txi[t] & 63u);
				Destinos(ps, *in);
				EscenaPuraReg::Registrar(cor[c].ini, std::move(in)); // (antes de asociar: el hilo de render la mira al llegar)
				sd[c].inicio = cor[c].ini, sd[c].dw = cor[c].dw;
			}
			(void)RnEnvio::AsociarTramos(l, sd.data(), static_cast<uint32_t>(cor.size()), ok.get());
			for (size_t c = 0; c < cor.size(); ++c) {
				if (ok[c]) {
					g_n.tramos.fetch_add(1, std::memory_order_relaxed);
					hechos += cor[c].j - cor[c].i;
				} else {
					EscenaPuraReg::Quitar(cor[c].ini);
					g_n.tramos_mal.fetch_add(1, std::memory_order_relaxed);
				}
			}
		} else {
			g_n.tramos_mal.fetch_add(cor.size(), std::memory_order_relaxed);
		}
		g_n.listas.fetch_add(1, std::memory_order_relaxed);
		t_asociar += AhoraNs() - ta;
	}
	be[0] = b, be[1] = e;
	g_n.fij_pedidas.fetch_add(cx.pedidas, std::memory_order_relaxed), g_n.fij_ahorradas.fetch_add(cx.ahorradas, std::memory_order_relaxed);
	g_n.nativos.fetch_add(hechos, std::memory_order_relaxed);
	g_n.juego.fetch_add(n - hechos, std::memory_order_relaxed);
	g_n.ns.fetch_add(AhoraNs() - t0 - t_juego, std::memory_order_relaxed);
	if (verif) { // (12-10) la verificacion (dos listas + copias por tramo) no es coste del dibujo nativo: aparte
		g_n.f_verif.fetch_add(t_grabar + t_asociar, std::memory_order_relaxed);
		g_n.verif_pases.fetch_add(1, std::memory_order_relaxed);
	} else {
		g_n.f_grabar.fetch_add(t_grabar, std::memory_order_relaxed), g_n.f_asociar.fetch_add(t_asociar, std::memory_order_relaxed);
	}
	if (np == 30 || np % 600 == 0) InformeN();
	return n;
}

// ---- PREPASO de profundidad (LECTURA, KYTY_ESCENA_PURA=1) ----
// GHIDRA 0xa0a370 / 0xa0a630 "DepthPrePass" (0x999220(.., 3, "DepthPrePass"); llamados desde 0xa090e0 como "RenderDepth",
// antes de "RenderGBuffer" 0xa05430): 0x912080(ctx, params[7]+0xc08: 10 qwords), rasterizado como el G-buffer,
// 0x911ab0(ctx, *(0x2f0a5f8)+0x218, 0xff); rc[0x27] = 1 -> 0xab57d0(.., 0, -1) y (.., 1, -1); VirtualGeo 0xa57af0;
// rc[0x27] = 1 -> lista 2; rc[0x27] = 9 -> lista 3; VirtualGeo; rc[0x27] = 0xb -> lista 4. Es el pase que pone la
// profundidad contra la que la lista 5 compara con ZFUNC EQUAL: para 0 pixeles distintos su VS (mat+0x78+pase*0x38) tiene
// que dar la MISMA posicion que el VS de la lista 5 (mat+0x78+2*0x38). Aqui se cuenta, por lista, que VS de prepaso va con
// que VS de G-buffer del mismo material, y se vuelca el codigo de esos VS (para traducirlos con tools/rn/escena).
struct PreK {
	std::atomic<uint64_t> k {0}, pre {0}, gb {0}, n {0};
	std::atomic<uint32_t> lista {0};
};
PreK                  g_pre[64];
std::atomic<uint64_t> g_pre_pases[5] {}, g_pre_ent[5] {}, g_pre_fuera {0};
std::mutex            g_pre_mx;
char                  g_pre_dest[2048] {};

void PrepasoNota(uint32_t lista, uint64_t pre, uint64_t gb) {
	const uint64_t k = (pre ^ ((gb << 23u) | (gb >> 41u)) ^ (uint64_t {lista} << 59u)) | 1u;
	for (PreK& p: g_pre) {
		uint64_t cur = p.k.load(std::memory_order_relaxed);
		if (cur == 0 && p.k.compare_exchange_strong(cur, k)) p.pre.store(pre), p.gb.store(gb), p.lista.store(lista), cur = k;
		if (cur == k) {
			p.n.fetch_add(1, std::memory_order_relaxed);
			return;
		}
	}
	g_pre_fuera.fetch_add(1, std::memory_order_relaxed);
}

void PrepasoLeer(uint64_t cont, const int64_t* rc, int32_t lista, int32_t pase) {
	const uint64_t np = g_pre_pases[lista].fetch_add(1, std::memory_order_relaxed) + 1;
	uint64_t       be[2] {};
	if (!Lee(be, cont + 0x178 + static_cast<uint64_t>(lista) * 0x28) || be[1] <= be[0] || (be[1] - be[0]) % 0x20 != 0 ||
	    be[1] - be[0] > (1ull << 22u))
		return;
	g_pre_ent[lista].fetch_add((be[1] - be[0]) / 0x20, std::memory_order_relaxed);
	for (uint64_t e = be[0]; e < be[1]; e += 0x20) {
		uint64_t item = 0, obj = 0, mat = 0, rp = 0, rg = 0;
		if (!Lee(item, e + 8) || !Lee(obj, item) || !Lee(mat, obj + 0x20)) continue;
		const uint64_t base = mat + 0x78;
		if (!Lee(rp, base + static_cast<uint64_t>(static_cast<uint32_t>(pase)) * 0x38) || !Lee(rg, base + 2 * 0x38)) continue;
		uint64_t hp = 0, hg = 0, cp = 0, cg = 0;
		uint32_t dp = 0, dg = 0;
		if (!Programa(rp, hp, dp, cp) || !Programa(rg, hg, dg, cg)) continue;
		if (hp != 0) NotaProg(g_vs, hp, dp, cp, rp);
		PrepasoNota(static_cast<uint32_t>(lista), hp, hg);
	}
	if (lista == 0 && (np == 1 || np % 600 == 0)) {
		std::lock_guard lk(g_pre_mx);
		uint64_t        t[10] {}, glob = 0;
		uint32_t        ds[8] {};
		size_t          at = 0;
		if (LeeN(t, static_cast<uint64_t>(rc[7]) + 0xc08, sizeof(t)))
			for (uint32_t i = 0; i < 10; ++i)
				at += static_cast<size_t>(std::snprintf(g_pre_dest + at, sizeof(g_pre_dest) - at, " %llx", static_cast<unsigned long long>(t[i])));
		if (Lee(glob, kEb + kGlob) && LeeN(ds, glob + 0x218, sizeof(ds)) && at < sizeof(g_pre_dest))
			std::snprintf(g_pre_dest + at, sizeof(g_pre_dest) - at, " | estado prof (*(0x2f0a5f8)+0x218, ref 0xff): %08x %08x %08x %08x %08x %08x %08x %08x",
			              ds[0], ds[1], ds[2], ds[3], ds[4], ds[5], ds[6], ds[7]);
	}
}

void PrepasoInforme() {
	struct P { uint64_t pre, gb, n; uint32_t l; };
	P        v[64];
	uint32_t n = 0;
	for (const PreK& p: g_pre)
		if (p.k.load() != 0) v[n++] = {p.pre.load(), p.gb.load(), p.n.load(), p.lista.load()};
	std::sort(v, v + n, [](const P& a, const P& b) { return a.n > b.n; });
	char   s[3072];
	size_t at = 0;
	for (uint32_t i = 0; i < n && at < sizeof(s) - 80; ++i)
		at += static_cast<size_t>(std::snprintf(s + at, sizeof(s) - at, " L%u %016llx->%016llx=%llu", v[i].l, static_cast<unsigned long long>(v[i].pre),
		                                        static_cast<unsigned long long>(v[i].gb), static_cast<unsigned long long>(v[i].n)));
	const auto L = [](uint32_t l) { return g_pre_pases[l].load() == 0 ? 0.0 : static_cast<double>(g_pre_ent[l].load()) / static_cast<double>(g_pre_pases[l].load()); };
	std::lock_guard lk(g_pre_mx);
	std::printf("[escena-pura] PREPASO (DepthPrePass 0xa0a370) draws por pase L0 %.1f L1 %.1f L2 %.1f L3 %.1f L4 %.1f | VS prepaso -> VS G-buffer "
	            "(mismo material):%s | fuera %llu | destinos params[7]+0xc08:%s\n",
	            L(0), L(1), L(2), L(3), L(4), at == 0 ? " ninguno" : s, static_cast<unsigned long long>(g_pre_fuera.load()),
	            g_pre_dest[0] != 0 ? g_pre_dest : " sin leer");
	std::fflush(stdout);
}

KYTY_SYSV_ABI uint64_t GanchoLista(uint64_t renderer, uint64_t cont, int64_t* rc, int32_t lista, int32_t cascada) {
	if (rc != nullptr && cascada == -1 && g_modo == 1 && lista >= 0 && lista <= 4) {
		const int32_t pp = static_cast<int32_t>(rc[0x27]);
		if (pp == 1 || pp == 9 || pp == 0xb) PrepasoLeer(cont, rc, lista, pp);
		return g_original(renderer, cont, rc, lista, cascada);
	}
	if (rc == nullptr || cascada != -1 || (lista != 5 && lista != 6)) return g_original(renderer, cont, rc, lista, cascada);
	const int32_t pase = static_cast<int32_t>(rc[0x27]);
	if ((lista == 6 && pase != 3) || (lista == 5 && pase != 2)) return g_original(renderer, cont, rc, lista, cascada);
	if (g_modo == 2) { // (DIBUJO NATIVO: la lista 5; la 6 -animada casi entera- la emite el juego sin mirar)
		if (AbApagado()) return g_original(renderer, cont, rc, lista, cascada); // (12-11j, A/B: ventana sin KYTY_NATIVO_ON=1)
		if (lista == 5 || g_l6) return Dibujar(renderer, cont, rc, lista, cascada);
		return g_original(renderer, cont, rc, lista, cascada);
	}
	const uint64_t t0 = AhoraNs();
	Cuenta&        k  = g_c[lista == 6 ? 0 : 1];
	const uint64_t np = k.pases.fetch_add(1, std::memory_order_relaxed) + 1;
	uint64_t       be[2] {};
	if (Lee(be, cont + 0x178 + static_cast<uint64_t>(lista) * 0x28) && be[1] > be[0] && (be[1] - be[0]) % 0x20 == 0 &&
	    be[1] - be[0] <= (1ull << 22u)) {
		k.entradas.fetch_add((be[1] - be[0]) / 0x20, std::memory_order_relaxed);
		for (uint64_t p = be[0]; p < be[1]; p += 0x20) Clasificar(k, p, pase, lista == 6);
	}
	if (lista == 6 && (np == 1 || np % 600 == 0)) LeerDestinos(rc);
	k.ns.fetch_add(AhoraNs() - t0, std::memory_order_relaxed);
	const uint64_t r = g_original(renderer, cont, rc, lista, cascada);
	if (lista == 5 && (np == 30 || np % 600 == 0)) Informe(), PrepasoInforme();
	return r;
}

// Encadenado: bytes originales -> trampolin; "movabs rax, X; jmp rax" (otro gancho puesto antes) -> original = X.
bool Parchear(void* destino) {
	auto*   p = reinterpret_cast<uint8_t*>(kEb + kLista);
	uint8_t cur[32] {};
	if (!Libs::LibKernel::Memory::NativeGuardedRead(cur, p, sizeof(cur))) return false;
	if (std::memcmp(cur, kListaCod, sizeof(kListaCod)) == 0) {
		auto* t = static_cast<uint8_t*>(VirtualAlloc(nullptr, 64, MEM_COMMIT | MEM_RESERVE, PAGE_EXECUTE_READWRITE));
		if (t == nullptr) return false;
		std::memcpy(t, kListaCod, kListaMov);
		const uint64_t vuelta = kEb + kLista + kListaMov;
		t[kListaMov] = 0x48, t[kListaMov + 1] = 0xb8;
		std::memcpy(t + kListaMov + 2, &vuelta, 8);
		t[kListaMov + 10] = 0xff, t[kListaMov + 11] = 0xe0;
		g_original = reinterpret_cast<OriginalLista>(t);
	} else if (cur[0] == 0x48 && cur[1] == 0xb8 && cur[10] == 0xff && cur[11] == 0xe0) {
		uint64_t x = 0;
		std::memcpy(&x, cur + 2, 8);
		g_original = reinterpret_cast<OriginalLista>(x);
	} else {
		return false;
	}
	uint8_t        nuevo[12];
	const uint64_t dest = reinterpret_cast<uint64_t>(destino);
	nuevo[0] = 0x48, nuevo[1] = 0xb8;
	std::memcpy(nuevo + 2, &dest, 8);
	nuevo[10] = 0xff, nuevo[11] = 0xe0;
	DWORD prev = 0;
	if (VirtualProtect(p, sizeof(nuevo), PAGE_EXECUTE_READWRITE, &prev) == 0) return false;
	std::memcpy(p, nuevo, sizeof(nuevo));
	VirtualProtect(p, sizeof(nuevo), prev, &prev);
	FlushInstructionCache(GetCurrentProcess(), p, sizeof(nuevo));
	return true;
}

} // namespace

// Desde demonsSoulsCopy.cpp, DESPUES de SombrasPuras::Instalar (para encadenarse a su gancho de 0xab57d0). Una vez.
void Instalar() {
	static std::atomic<int> hecho {0};
	int                     esperado = 0;
	if (!hecho.compare_exchange_strong(esperado, 1)) return;
	const char* v = std::getenv("KYTY_ESCENA_PURA");
	g_modo        = v == nullptr ? 0 : v[0] == '2' ? 2 : v[0] == '1' ? 1 : 0;
	if (g_modo == 0) return;
	if (!Parchear(reinterpret_cast<void*>(&GanchoLista))) {
		std::printf("[escena-pura] 0xab57d0: bytes desconocidos (otro gancho no encadenable): NO puesto\n");
		std::fflush(stdout);
		return;
	}
	if (const char* l6 = std::getenv("KYTY_ESCENA_PURA_L6"); g_modo == 2 && l6 != nullptr && l6[0] == '1') g_l6 = true;
	if (const char* vv = std::getenv("KYTY_ESCENA_PURA_VERIFICAR"); g_modo == 2 && vv != nullptr && std::atoi(vv) > 0)
		g_verif_on = true, g_verif_n = static_cast<uint32_t>(std::atoi(vv));
	std::printf("[escena-pura] gancho PUESTO en FUN_00ab57d0 (G-buffer listas 6/5, pases 3/2): %s%s%s\n",
	            g_modo == 2 ? "DIBUJO NATIVO de la lista 5 (pares traducidos en Vulkan propio; lo demas lo traduce el emulador)" : "LECTURA",
	            g_l6 ? " + LISTA 6 (pase 3) por el mismo camino (entrada por entrada: piel/animada al juego hasta tener su skinning)" : "",
	            g_verif_on ? "; VERIFICAR (desarrollo): 1 de cada N pases lo dibuja tambien el emulador y se comparan 64 pixeles por destino" : "");
	if (g_modo == 2 && Limpio())
		std::printf("[escena-pura] (12-11j) LIMPIO: sin copias (cache del emulador en el ancla), relectura de todo lo del juego en el ancla, "
		            "segmento que no vale = PM4 del juego%s%s\n",
		            g_verif_on ? "; VERIFICAR LIMPIO: destinos propios, comparacion de pixeles ENTERA por destino" : "",
		            std::getenv("KYTY_NATIVO_LIMPIO_AB") != nullptr ? "; A/B con KYTY_NATIVO_ON" : "");
	std::fflush(stdout);
}

} // namespace EscenaPura
