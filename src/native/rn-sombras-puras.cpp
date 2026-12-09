// (sombras-puras F2a) Sombras desde los DATOS del juego, no desde sus PM4. Mapa de Ghidra: docs/sombras-nativas-ghidra.md.
//
// Gancho (aprobado por el usuario el 12-09) en la entrada de FUN_00a13e60 (dibujo de una cascada, llamado solo desde
// RenderShadowCascade 0xa13650 en 0xa136f0, ya con los render targets de la cascada puestos por 0x912080). Prologo
// [Ghidra 0xa13e60..0xa13e6e, 15 bytes, sin direcciones relativas]: 55 / 48 89 e5 / 41 57 / 41 56 / 41 54 / 53 /
// 48 83 ec 40. Se sustituye por "movabs rax, Gancho; jmp rax" (12 bytes) + 3 nop; el trampolin copia esos 15 bytes y
// salta a 0xa13e6f (rax libre ahi: la siguiente instruccion carga r15).
//
// KYTY_SOMBRAS_PURAS: 0 (por defecto) = juego original, el gancho no se pone. 1 = LECTURA: en cada cascada se leen
// camara (bloque 0x1d70 rc[0xa]), sesgo (rc[0x14] x16, 0x902350/0x911900) y las listas 0/1/3 (rc[0x10]+0x178+k*0x28,
// entradas de 0x20) y se cuentan; el juego sigue dibujando (llama al original). La linea [sombras-puras] por cascada
// es la referencia para comparar con las del hibrido ([rn-sombras] instancias/draws por cascada).
// 2 = DIBUJO NATIVO de las listas 0/1/3: segundo gancho en la entrada de FUN_00ab57d0 (el bucle de draws de una lista,
// Ghidra: recorre [cont+0x178+lista*0x28] -> por entrada 0xa84ee0 material, 0xabc4b0 malla (rc[0x1f] = [inst[5]+8]),
// tabla R 0x9819d0 por mat+0x3f4, 0xaba900 draw). Solo actua dentro de 0xa13e60 (rc del pase guardado por el primer
// gancho) y en las listas 0, 1 y 3: las entradas que rn-sombras puede dibujar (RnSombras::PurasInyectar: plantilla
// estable, malla lista, instancia sustituible) NO las emite el juego (en su lugar una marca NOP en la DCB donde se graban
// nativas); las demas las emite el juego, una a una, en su sitio (y de ellas se aprende la plantilla). VG 0xa57af0, piel,
// teselado y XPR 0xab6080 los sigue emitiendo el juego en el mismo orden.
// Prologo de 0xab57d0 [Ghidra 0xab57d0..0xab57e3, 20 bytes, sin direcciones relativas]: 55 / 48 89 e5 / 41 57 / 41 56 /
// 41 55 / 41 54 / 53 / 48 81 ec 28 07 00 00; la siguiente (0xab57e4) carga rax: rax libre en el salto de vuelta.
// KYTY_SOMBRAS_PURAS_COMPARA=1 (solo desarrollo): los 64 primeros emparejamientos juego <-> PM4 al log.
#include "kernel/memory.h"
#include "native/rn/rn-sombras-puras.h"

#include <atomic>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <chrono>
#include <thread>

#if defined(_WIN32)
#include <windows.h>
#endif

#ifndef KYTY_SYSV_ABI
#define KYTY_SYSV_ABI __attribute__((sysv_abi))
#endif

namespace SombrasPuras {
namespace {

constexpr uint64_t kEb      = 0x900000000ull; // base del eboot 01.007.000
constexpr uint64_t kDibujo  = 0xa13e60;       // FUN_00a13e60
constexpr uint64_t kVuelta  = 0xa13e6f;
constexpr uint8_t  kPrologo[15] = {0x55, 0x48, 0x89, 0xe5, 0x41, 0x57, 0x41, 0x56, 0x41, 0x54, 0x53, 0x48, 0x83, 0xec, 0x40};

using Original = void(KYTY_SYSV_ABI*)(int64_t*);
Original g_original = nullptr;

constexpr uint64_t kLista      = 0xab57d0; // FUN_00ab57d0
constexpr uint64_t kListaVuelta = 0xab57e4;
constexpr uint8_t  kPrologoLista[20] = {0x55, 0x48, 0x89, 0xe5, 0x41, 0x57, 0x41, 0x56, 0x41, 0x55,
                                        0x41, 0x54, 0x53, 0x48, 0x81, 0xec, 0x28, 0x07, 0x00, 0x00};
using OriginalLista = uint64_t(KYTY_SYSV_ABI*)(uint64_t, uint64_t, int64_t*, int32_t, int32_t);
OriginalLista g_original_lista = nullptr;
using EstaCargado = char(KYTY_SYSV_ABI*)(uint64_t); // FUN_008b13f0(obj): malla del objeto residente
constexpr uint64_t kCargado = 0x8b13f0;

thread_local int64_t* t_rc = nullptr; // (el pase de 0xa13e60 en curso en este hilo)

struct CuentaLista {
	std::atomic<uint64_t> llamadas {0}, entradas {0}, nativas {0}, al_juego {0}, ns {0};
};
CuentaLista g_l[4];

struct Cuenta {
	std::atomic<uint64_t> llamadas {0}, entradas {0}, indices {0}, piel {0}, vg {0}, xpr {0}, malas {0};
	std::atomic<uint32_t> ultimo_sesgo_d {0}, ultimo_sesgo_t {0};
	std::atomic<float>    w {0}, h {0};
};
Cuenta g_c[4];

int LeerModo() {
	const char* v = std::getenv("KYTY_SOMBRAS_PURAS");
	return (v != nullptr && (v[0] == '1' || v[0] == '2')) ? v[0] - '0' : 0;
}

template <class T>
bool Lee(T& out, uint64_t addr) {
	return addr != 0 && Libs::LibKernel::Memory::NativeGuardedRead(&out, reinterpret_cast<const void*>(addr), sizeof(T));
}

// Lectura de una cascada [Ghidra 0xa11220 / 0xa13e60 / 0xab57d0 / 0xabc100 / 0xac3580].
void Leer(const int64_t* rc) {
	const int c = static_cast<int>(rc[0x15]);
	if (c < 0 || c > 3) return;
	Cuenta& k = g_c[c];
	k.llamadas.fetch_add(1, std::memory_order_relaxed);
	float cam[3] {};
	if (Lee(cam, static_cast<uint64_t>(rc[0xa]))) { k.w.store(cam[0]); k.h.store(cam[1]); }
	k.ultimo_sesgo_d.store(static_cast<uint32_t>(rc[0x14]));
	k.ultimo_sesgo_t.store(static_cast<uint32_t>(static_cast<uint64_t>(rc[0x14]) >> 32u));
	const uint64_t cont = static_cast<uint64_t>(rc[0x10]);
	static constexpr int kListas[3] = {0, 1, 3};
	for (int l: kListas) {
		uint64_t be[2] {};
		if (!Lee(be, cont + 0x178 + static_cast<uint64_t>(l) * 0x28) || be[1] < be[0] || be[1] - be[0] > (1ull << 24u)) {
			k.malas.fetch_add(1, std::memory_order_relaxed);
			continue;
		}
		for (uint64_t e = be[0]; e < be[1]; e += 0x20) {
			uint64_t inst = 0;
			int32_t  idx  = 0;
			uint64_t ip[6] {};
			if (!Lee(inst, e + 8) || !Lee(idx, e + 0x14) || !Lee(ip, inst)) { k.malas.fetch_add(1); continue; }
			// [Ghidra 0xab57d0 -> 0xaba900(inst) -> 0xac3580(inst[4]) -> 0x914360(cuenta [inst[4]+0x38], inicio [+0x3c])]:
			// la cuenta de indices es del registro de draw inst[4], no de la submalla (12-09: el log de lectura daba basura).
			const uint64_t mesh = ip[2];
			uint64_t       mflags = 0;
			uint32_t       cnt    = 0;
			(void)idx;
			if (!Lee(mflags, mesh + 0x198) || !Lee(cnt, ip[4] + 0x38)) {
				k.malas.fetch_add(1);
				continue;
			}
			k.entradas.fetch_add(1, std::memory_order_relaxed);
			k.indices.fetch_add(cnt, std::memory_order_relaxed);
			if ((mflags & 0x10u) != 0) k.piel.fetch_add(1, std::memory_order_relaxed); // (0xabc100: skin 0x9a15a0)
		}
	}
	int32_t nvg = 0; // (0xa13e60: VG 0xa57af0 solo si c < cfg+0xa00, cfg = rc[0xd])
	if (Lee(nvg, static_cast<uint64_t>(rc[0xd]) + 0xa00) && c < nvg) k.vg.fetch_add(1);
	k.xpr.fetch_add(1, std::memory_order_relaxed); // (0xab6080 pases c y c+4: siempre al camino original por ahora)
	const uint64_t n = k.llamadas.load();
	if (c == 0 && (n == 1 || n % 600 == 0)) {
		for (int i = 0; i < 4; i++) {
			const Cuenta& q  = g_c[i];
			const uint64_t L = q.llamadas.load() == 0 ? 1 : q.llamadas.load();
			uint32_t       sd = q.ultimo_sesgo_d.load(), st = q.ultimo_sesgo_t.load();
			float          fd = 0, ft = 0;
			std::memcpy(&fd, &sd, 4);
			std::memcpy(&ft, &st, 4);
			std::printf("[sombras-puras] cascada %d: pases %llu, mapa %.0fx%.0f, sesgo pendiente %.3f (x16 = %.1f) constante %.3f | "
			            "draws de listas 0/1/3 por pase %.1f, indices por pase %.0f | al camino original: piel %.1f/pase, VG %llu pases, "
			            "XPR %llu pases | lecturas malas %llu\n",
			            i, static_cast<unsigned long long>(q.llamadas.load()), q.w.load(), q.h.load(), fd, fd * 16.0f, ft,
			            static_cast<double>(q.entradas.load()) / L, static_cast<double>(q.indices.load()) / L,
			            static_cast<double>(q.piel.load()) / L, static_cast<unsigned long long>(q.vg.load()),
			            static_cast<unsigned long long>(q.xpr.load()), static_cast<unsigned long long>(q.malas.load()));
		}
		if (LeerModo() == 2) {
			for (int i = 0; i < 4; i++) {
				const CuentaLista& q = g_l[i];
				const double       P = g_c[i].llamadas.load() == 0 ? 1.0 : double(g_c[i].llamadas.load());
				std::printf("[sombras-puras] cascada %d (modo 2): listas 0/1/3 por pase: entradas %.1f, NATIVAS %.1f, emitidas por el juego %.1f | "
				            "gancho en el hilo del juego %.3f ms/pase\n",
				            i, double(q.entradas.load()) / P, double(q.nativas.load()) / P, double(q.al_juego.load()) / P,
				            double(q.ns.load()) / 1e6 / P);
			}
			RnSombras::PurasInforme();
		}
		std::fflush(stdout);
	}
}

KYTY_SYSV_ABI void Gancho(int64_t* rc) {
	Leer(rc);
	int64_t* antes = t_rc;
	t_rc           = rc;
	g_original(rc); // (modo 1: el juego dibuja igual; modo 2: el gancho de 0xab57d0 decide entrada a entrada)
	t_rc = antes;
}

uint64_t Ahora() {
	return static_cast<uint64_t>(std::chrono::duration_cast<std::chrono::nanoseconds>(std::chrono::steady_clock::now().time_since_epoch()).count());
}

// (modo 2) FUN_00ab57d0(p1, cont, rc, lista, cascada). Fuera de 0xa13e60 o en otra lista: el original tal cual.
KYTY_SYSV_ABI uint64_t GanchoLista(uint64_t p1, uint64_t cont, int64_t* rc, int32_t lista, int32_t casc) {
	if (rc == nullptr || rc != t_rc || (lista != 0 && lista != 1 && lista != 3)) return g_original_lista(p1, cont, rc, lista, casc);
	const int c = static_cast<int>(rc[0x15]);
	auto*     vec = reinterpret_cast<uint64_t*>(cont + 0x178 + static_cast<uint64_t>(lista) * 0x28); // {begin, end, cap}
	const uint64_t b = vec[0], e = vec[1];
	if (c < 0 || c > 3 || e <= b || (e - b) % 0x20u != 0 || e - b > (1ull << 22u)) return g_original_lista(p1, cont, rc, lista, casc);
	const uint64_t t0 = Ahora();
	const auto     n  = static_cast<uint32_t>((e - b) / 0x20u);
	CuentaLista&   k  = g_l[c];
	k.llamadas.fetch_add(1, std::memory_order_relaxed);
	k.entradas.fetch_add(n, std::memory_order_relaxed);
	uint64_t cbv = 0;
	if (rc[0] == 0 || !Lee(cbv, static_cast<uint64_t>(rc[0])) || cbv == 0) return g_original_lista(p1, cont, rc, lista, casc);
	void* cb = reinterpret_cast<void*>(cbv); // (**ctx = CommandBuffer del Agc {bottom, top, cursor_up, ...}; local/render1.h)
	thread_local std::vector<RnSombras::PurasEnt> ents;
	thread_local std::vector<uint8_t>             nat;
	ents.assign(n, RnSombras::PurasEnt {});
	nat.assign(n, 0);
	static const auto cargado = reinterpret_cast<EstaCargado>(kEb + kCargado);
	for (uint32_t i = 0; i < n; ++i) {
		const uint64_t ent = b + uint64_t {i} * 0x20u;
		RnSombras::PurasEnt& x = ents[i];
		uint64_t ip[6] {}, obj = 0;
		if (!Lee(x.inst, ent + 8) || !Lee(x.sub, ent + 0x14) || !Lee(x.flags, ent + 0x18) || !Lee(ip, x.inst) || !Lee(obj, ip[0]) ||
		    !Lee(x.mat, ip[0] + 0x20)) {
			x.inst = 0;
			continue;
		}
		(void)obj;
		uint64_t ic = 0;
		x.mesh = ip[2];
		x.r1f  = Lee(ic, ip[5] + 8) ? (ic & 0xffffffffffffull) : 0; // (0xabc100 -> 0xa2c160: rc[0x1f])
		x.r17  = static_cast<uint64_t>(rc[0x17]);
		x.lista = static_cast<uint32_t>(lista), x.cascada = static_cast<uint32_t>(c);
		// (0xab57d0) Si la malla del objeto no esta residente el juego pide la carga en el bucle: esa entrada va al juego.
		const uint64_t o = ip[0];
		char           estado6c = 0;
		int32_t        i68      = 0;
		if (!Lee(estado6c, o + 0x6c) || !Lee(i68, o + 0x68) || (estado6c != '\v' && i68 == 0 && cargado(o) == 0)) x.inst = 0;
	}
	static_assert(sizeof(bool) == 1);
	// (las de inst 0 no son candidatas: PurasInyectar no encuentra plantilla para malla 0)
	const uint32_t nn = RnSombras::PurasInyectar(cb, static_cast<uint32_t>(c), ents.data(), n, reinterpret_cast<bool*>(nat.data()));
	// Las nativas: lo que el bucle del juego hace con el objeto aunque no dibuje (0xab57d0: +0x6d = 1, bit 1 de +0xa3 a 0).
	for (uint32_t i = 0; i < n; ++i) {
		if (nat[i] == 0) continue;
		uint64_t o = 0;
		if (!Lee(o, ents[i].inst)) continue;
		*reinterpret_cast<uint8_t*>(o + 0x6d) = 1;
		*reinterpret_cast<uint8_t*>(o + 0xa3) &= 0xfdu;
	}
	// Las demas, el juego en su sitio (detras de la marca), en el mismo orden. 1 pase de cada 8 por cascada, una a una con
	// su rango de DCB (para aprender plantillas); el resto en tandas contiguas (el material no se repite).
	static std::atomic<uint32_t> n_apr[4] {};
	const bool aprende = (n_apr[c].fetch_add(1, std::memory_order_relaxed) & 7u) == 0;
	for (uint32_t i = 0; i < n;) {
		if (nat[i] != 0) {
			++i;
			continue;
		}
		uint32_t j = i + 1;
		if (!aprende)
			while (j < n && nat[j] == 0) ++j;
		vec[0] = b + uint64_t {i} * 0x20u, vec[1] = b + uint64_t {j} * 0x20u;
		const uint32_t* lo = reinterpret_cast<uint32_t* const*>(cb)[2];
		(void)g_original_lista(p1, cont, rc, lista, casc);
		const uint32_t* hi = reinterpret_cast<uint32_t* const*>(cb)[2];
		if (aprende && ents[i].inst != 0) RnSombras::PurasRango(cb, lo, hi, ents[i]);
		i = j;
	}
	vec[0] = b, vec[1] = e;
	k.nativas.fetch_add(nn, std::memory_order_relaxed);
	k.al_juego.fetch_add(n - nn, std::memory_order_relaxed);
	k.ns.fetch_add(Ahora() - t0, std::memory_order_relaxed);
	return n;
}

} // namespace

void Instalar();
namespace {
// (12-09) Independiente de las sombras hibridas: un hilo espera (cada 500 ms, hasta 30 min) a que el eboot este en
// memoria con el prologo esperado de 0xa13e60 y pone el gancho. Con KYTY_SOMBRAS_PURAS=0 no arranca.
struct Arranque {
	Arranque() {
		if (LeerModo() == 0) return;
		std::thread([] {
			for (int i = 0; i < 3600; i++) {
				uint8_t cur[15] {};
				if (Libs::LibKernel::Memory::NativeGuardedRead(cur, reinterpret_cast<const void*>(kEb + kDibujo), 15) &&
				    std::memcmp(cur, kPrologo, 15) == 0) {
					Instalar();
					return;
				}
				std::this_thread::sleep_for(std::chrono::milliseconds(500));
			}
		}).detach();
	}
} g_arranque;
} // namespace

// Pone "movabs rax, destino; jmp rax" en `p` (prologo de `len` bytes, ya comprobado) y devuelve el trampolin (los `len`
// bytes originales + salto a p + len). Nulo si no se pudo.
template <class F>
bool Enganchar(uint8_t* p, const uint8_t* prologo, uint32_t len, uint64_t destino, F& original) {
	auto* t = static_cast<uint8_t*>(VirtualAlloc(nullptr, 64, MEM_COMMIT | MEM_RESERVE, PAGE_EXECUTE_READWRITE));
	if (t == nullptr) return false;
	std::memcpy(t, prologo, len);
	const uint64_t vuelta = reinterpret_cast<uint64_t>(p) + len;
	t[len] = 0x48; t[len + 1] = 0xb8; std::memcpy(t + len + 2, &vuelta, 8); t[len + 10] = 0xff; t[len + 11] = 0xe0; // movabs rax; jmp rax
	original = reinterpret_cast<F>(t); // (antes del parche: el gancho puede entrar en cuanto se escribe)
	uint8_t nuevo[32];
	nuevo[0] = 0x48; nuevo[1] = 0xb8; std::memcpy(nuevo + 2, &destino, 8); nuevo[10] = 0xff; nuevo[11] = 0xe0;
	for (uint32_t i = 12; i < len; ++i) nuevo[i] = 0x90;
	DWORD prev = 0;
	if (VirtualProtect(p, len, PAGE_EXECUTE_READWRITE, &prev) == 0) return original = nullptr, false;
	std::memcpy(p, nuevo, len);
	VirtualProtect(p, len, prev, &prev);
	FlushInstructionCache(GetCurrentProcess(), p, len);
	return true;
}

// Se llama desde el hilo del juego (RnSombras::OnOpen) cuando el juego ya esta cargado. Una sola vez.
void Instalar() {
	static std::atomic<int> hecho {0};
	int esperado = 0;
	if (!hecho.compare_exchange_strong(esperado, 1)) return;
	if (LeerModo() == 0) {
		std::printf("[sombras-puras] apagado (KYTY_SOMBRAS_PURAS=1 lo enciende en modo lectura)\n");
		return;
	}
	auto*   p = reinterpret_cast<uint8_t*>(kEb + kDibujo);
	uint8_t cur[15] {};
	if (!Libs::LibKernel::Memory::NativeGuardedRead(cur, p, 15) || std::memcmp(cur, kPrologo, 15) != 0) {
		std::printf("[sombras-puras] 0xa13e60: bytes distintos (otra version del eboot?): gancho NO puesto\n");
		return;
	}
	const int modo = LeerModo();
	if (modo == 2) { // (primero el de la lista: el de 0xa13e60 es el que la activa)
		auto*   q = reinterpret_cast<uint8_t*>(kEb + kLista);
		uint8_t cl[20] {};
		if (!Libs::LibKernel::Memory::NativeGuardedRead(cl, q, 20) || std::memcmp(cl, kPrologoLista, 20) != 0 ||
		    !Enganchar(q, kPrologoLista, 20, reinterpret_cast<uint64_t>(&GanchoLista), g_original_lista))
			std::printf("[sombras-puras] 0xab57d0: bytes distintos o sin memoria: modo 2 NO puesto (queda el modo LECTURA)\n");
	}
	if (!Enganchar(p, kPrologo, 15, reinterpret_cast<uint64_t>(&Gancho), g_original)) return;
	std::printf("[sombras-puras] gancho PUESTO en FUN_00a13e60 (%s)\n",
	            g_original_lista != nullptr ? "modo 2: listas 0/1/3 NATIVAS donde hay plantilla y malla; lo demas lo emite el juego en su sitio"
	                                        : "modo LECTURA: lee camara/sesgo/listas y el juego dibuja igual");
	std::fflush(stdout);
}

} // namespace SombrasPuras
