// (escena-pura, 12-09) ESCENARIO desde los DATOS del juego: el pase G-buffer de las listas de geometria (RenderGBuffer).
// Mismo metodo que rn-sombras-puras.cpp. FASE 1 = LECTURA: cuenta lo que podria ir a nativo y por que no, saca los
// programas (VS/PS) mas repetidos con su codigo (para traducirlos a GLSL exacto con llvm-mc gfx1013) y los destinos
// (MRT + profundidad + estado de profundidad). La imagen no cambia: el juego emite todo como siempre.
//
// KYTY_ESCENA_PURA: 0 (por defecto) = nada, ningun gancho. 1 = LECTURA. 2 = (aun sin dibujo nativo: se queda en LECTURA y
// lo dice en el log; el dibujo llega cuando esten traducidos los PS del G-buffer con los datos de esta lectura).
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
#include "kernel/memory.h"

#include <algorithm>
#include <atomic>
#include <chrono>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <mutex>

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

template <class T>
bool Lee(T& out, uint64_t addr) {
	return addr != 0 && Libs::LibKernel::Memory::NativeGuardedRead(&out, reinterpret_cast<const void*>(addr), sizeof(T));
}
bool LeeN(void* out, uint64_t addr, uint64_t n) {
	return addr != 0 && Libs::LibKernel::Memory::NativeGuardedRead(out, reinterpret_cast<const void*>(addr), n);
}
uint64_t AhoraNs() {
	return static_cast<uint64_t>(std::chrono::duration_cast<std::chrono::nanoseconds>(std::chrono::steady_clock::now().time_since_epoch()).count());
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
};
constexpr uint32_t kProgs = 48;
Prog g_vs[kProgs], g_ps[kProgs];
struct Par {
	std::atomic<uint64_t> k {0}; // (vs ^ rotl(ps)) | 1
	std::atomic<uint64_t> vs {0}, ps {0}, n {0}, bits {0};
};
Par g_par[64];
std::atomic<uint64_t> g_par_fuera {0}, g_prog_fuera {0};

void NotaProg(Prog* t, uint64_t h, uint32_t dw, uint64_t code) {
	for (Prog* p = t; p != t + kProgs; ++p) {
		uint64_t cur = p->h.load(std::memory_order_relaxed);
		if (cur == 0 && p->h.compare_exchange_strong(cur, h)) {
			p->dw.store(dw, std::memory_order_relaxed), cur = h;
			uint32_t z = 0;
			if (dw != 0 && dw <= kMaxCod && p->listo.compare_exchange_strong(z, 1u))
				p->listo.store(LeeN(p->w, code, 4ull * dw) ? 2u : 0u, std::memory_order_release);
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
	for (int e = 0; e < 2; ++e) {
		Prog* t = e == 0 ? g_vs : g_ps;
		for (uint32_t q = 0; q < kProgs; ++q) {
			uint32_t dos = 2;
			if (!t[q].listo.compare_exchange_strong(dos, 3u, std::memory_order_acquire)) continue;
			const uint32_t n = t[q].dw.load();
			std::printf("[escena-pura] %s codigo %016llx (%u dwords):", e == 0 ? "VS" : "PS", static_cast<unsigned long long>(t[q].h.load()), n);
			for (uint32_t j = 0; j < n && j < kMaxCod; ++j) std::printf(" %08x", t[q].w[j]);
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
void Clasificar(Cuenta& k, uint64_t e, int32_t pase) {
	const auto mal = [&](Motivo m) { k.motivo[m].fetch_add(1, std::memory_order_relaxed); };
	uint64_t   item = 0, it[6] {};
	int32_t    sub_i = 0;
	uint32_t   flags = 0;
	if (!Lee(item, e + 8) || !LeeN(it, item, sizeof(it)) || !Lee(sub_i, e + 0x14) || !Lee(flags, e + 0x18)) return mal(MOtro);
	const uint64_t obj = it[0], mesh = it[2];
	uint64_t       mat = 0, mflags = 0, subs = 0;
	if (!Lee(mat, obj + 0x20) || !Lee(mflags, mesh + 0x198) || !Lee(subs, mesh + 0x130)) return mal(MOtro);
	if ((mflags & 0x10u) != 0) return mal(MPiel);  // (0xabc100 -> 0x9a15a0)
	if ((flags & 8u) != 0) return mal(MTeselado);  // (0xaba900 -> 0xa2a150)
	uint64_t anim = 0;
	if (sub_i < 0 || !Lee(anim, subs + static_cast<uint64_t>(sub_i) * 0x48 + 0x38)) return mal(MOtro);
	if (anim != 0) {
		uint32_t st[2] {};
		if (!LeeN(st, anim + 0x1c, 8)) return mal(MOtro);
		if ((st[0] | st[1]) != 0) return mal(MAnimada); // (vertices por fotograma: 0x9f80a0)
	}
	uint8_t est6c = 0;
	int32_t est68 = 0;
	if (!Lee(est6c, obj + 0x6c) || !Lee(est68, obj + 0x68)) return mal(MOtro);
	if (est6c != 0x0b && est68 == 0) return mal(MCarga);
	const uint64_t prog = mat + 0x78 + static_cast<uint64_t>(static_cast<uint32_t>(pase)) * 0x38;
	uint64_t       vs = 0, ps = 0, vh = 0, ph = 0, vc = 0, pc = 0;
	uint32_t       vdw = 0, pdw = 0, bits = 0;
	if (!Lee(vs, prog) || !Lee(ps, prog + 0x20) || !Programa(vs, vh, vdw, vc) || !Programa(ps, ph, pdw, pc) || !Lee(bits, mat + 0x3f4))
		return mal(MPrograma);
	k.candidatas.fetch_add(1, std::memory_order_relaxed);
	NotaProg(g_vs, vh, vdw, vc);
	NotaProg(g_ps, ph, pdw, pc);
	NotaPar(vh, ph, bits & 0x3ffu);
}

KYTY_SYSV_ABI uint64_t GanchoLista(uint64_t renderer, uint64_t cont, int64_t* rc, int32_t lista, int32_t cascada) {
	if (rc == nullptr || cascada != -1 || (lista != 5 && lista != 6)) return g_original(renderer, cont, rc, lista, cascada);
	const int32_t pase = static_cast<int32_t>(rc[0x27]);
	if ((lista == 6 && pase != 3) || (lista == 5 && pase != 2)) return g_original(renderer, cont, rc, lista, cascada);
	const uint64_t t0 = AhoraNs();
	Cuenta&        k  = g_c[lista == 6 ? 0 : 1];
	const uint64_t np = k.pases.fetch_add(1, std::memory_order_relaxed) + 1;
	uint64_t       be[2] {};
	if (Lee(be, cont + 0x178 + static_cast<uint64_t>(lista) * 0x28) && be[1] > be[0] && (be[1] - be[0]) % 0x20 == 0 &&
	    be[1] - be[0] <= (1ull << 22u)) {
		k.entradas.fetch_add((be[1] - be[0]) / 0x20, std::memory_order_relaxed);
		for (uint64_t p = be[0]; p < be[1]; p += 0x20) Clasificar(k, p, pase);
	}
	if (lista == 6 && (np == 1 || np % 600 == 0)) LeerDestinos(rc);
	k.ns.fetch_add(AhoraNs() - t0, std::memory_order_relaxed);
	const uint64_t r = g_original(renderer, cont, rc, lista, cascada);
	if (lista == 5 && (np == 30 || np % 600 == 0)) Informe();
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
	std::printf("[escena-pura] gancho PUESTO en FUN_00ab57d0 (G-buffer listas 6/5, pases 3/2): LECTURA%s\n",
	            g_modo == 2 ? " (=2 aun sin dibujo nativo: queda en lectura)" : "");
	std::fflush(stdout);
}

} // namespace EscenaPura
