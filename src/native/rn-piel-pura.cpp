// (piel-pura, 12-09) Pase de SKINNING por GPU del juego (UpdateSkinningGPUData) leido directamente de sus datos.
// KYTY_PIEL_PURA: 0 (por defecto) = juego original, ningun gancho. 1 = LECTURA: gancho en 0xa16a00, recorre las mismas
// listas del juego que el (objetos -> modelo -> mallas -> submallas) y cuenta por fotograma objetos, submallas y
// dispatches de compute que el juego va a emitir, con los ms del pase en el hilo del juego; el juego emite igual.
// =2 (NATIVO): este gancho NO se pone (el juego emite igual: st0/st1, firmas 0x912890/0x9151d0 y espera p[0x22]+0x20
// intactas); el dispatch del CS de skinning cs_4c68b8a405db2693 se hace con un compute propio en el hilo de render, en
// el punto del envio del juego (src/graphics/host_gpu/renderer/pielPura.inc, gpu_piel_pura.comp). Con
// KYTY_PIEL_PURA_VERIFICAR=1 se ejecutan los dos y se comparan (linea [piel-pura-nat]).
//
// Ghidra (01.007.000, eboot base 0x900000000):
//  - 0xa16a00 (thunk de 25 bytes): 48 89 fe / 48 8b 7f 08 / 48 85 ff / 74 05 / e9 -> 0xa18180 (ctx de compute ACB,
//    rdi = p[1], rsi = p) / 48 8b 3e / e9 -> 0xa183f0 (ctx grafico DCB, rdi = p[0], rsi = p). El decompilado de 0xa16a00
//    es el de esos dos cuerpos: ambito "UpdateSkinningGPUData" (0x999220, id 0x13), espera de L2 (VmW0Tdpy420 DCB /
//    htn36gPnBk4 ACB) en p[0x22]+0x20, firma al final (0x912890 DCB / 0x9151d0 ACB) en p[0x24]+0x20.
//  - Listas: objetos en [*(p[2]+0x28), *(p[2]+0x30)) (punteros). Por objeto o != 0: modelo m = *(o+0x28) (si o == 0 se
//    queda el modelo anterior p[3]); mallas en [*(m+0x48), *(m+0x50)) con paso 0x3f8; submallas: punteros en
//    [*(malla+0x2d0), *(malla+0x2d8)). Por submalla s: 0xabeb80 (DCB) / 0xabe8a0 (ACB) (s, cb, p).
//  - 0xabeb80: sale sin emitir si *(*(s+0x150)+8) == 0 y *(*(s+0x150)+0xc) == 0; si no, un dispatch de skinning
//    (0x1d0a900 -> AgcCbDispatch) con los huesos del objeto (p[6] = *(o+0xe8)+0xdc0, p[8..10] = +0xdc8/+0xdd0).
// El gancho sustituye el thunk entero (12 bytes movabs/jmp) y llama a los dos cuerpos como el: sin trampolin.
// Linea "[piel-pura]" cada 600 llamadas.
//
// SHADERS (volcado KYTY_SHADER_DUMP en E:\\dsdump, 12-09; el hash sale del log "Table: CS <dir> (<hash>)"):
//  - CS 0x269d90e00 = cs_4c68b8a405db2693 (7 buffers, 2 escritos). Hilo i = grupo*64 + lane; sale si i >= nverts
//    (dword 0 de la constante en *(ud+0x10)). Indices y pesos: V# en const+0x10 y const+0x20 (S_LOAD_DWORDX8; BUFFER_LOAD_FORMAT_XYZW,
//    formato del V#). 4 influencias: M += w_k * hueso[idx_k], hueso = 3 float4 (filas, paso 0x30) del V# en
//    *(ud+8)+0x20. Posicion: V# en *(ud+0)+0x10 (XYZ) -> fila_r . (p,1) -> BUFFER_STORE_FORMAT_XYZ al V# const+0x50.
//    Marco tangente: V# en *(ud+0)+0x80 (XYZW): v = 2c-1, s = sqrt(2-|v|^2), cuaternion -> matriz 3x3, se gira con la
//    3x3 de M, se reortonormaliza (rsq/cruces), vuelve a cuaternion (rama de traza, omod x0.5) y sale 0.5q+0.5
//    saturado; w de entrada > 0.5 -> signo. BUFFER_STORE_FORMAT_XYZW al V# const+0x70.
//  - CS 0x269d91700 = cs_abf2e4efdcec565c (10 buffers, 2 escritos): misma salida (const+0x50 / +0x70) con dos
//    entradas mas (V# en const+0x30/+0x10 de *(ud+0x10) y una tabla extra en s10+0x10/+0x20): variante con mezcla.
// Modo 2 (12-09): resuelto en el renderer. Formatos: los 7 V# se leen de la RAM del juego en cada dispatch (tabla ud de
// 0x18 bytes en los user SGPR 0-1: [0] = *(ctx+0xb0), [1] = *(ctx+0xd0) (0xabeb80), [2] = *(ctx+0xd8) = la const de
// 0x9f8b30/0x9f8930) y se decodifican con ShaderBufferResource; el shader propio carga con ese formato. Orden: el
// compute propio va donde iba el DISPATCH del juego, en el mismo command buffer, con las barreras del camino normal.
#include "kernel/memory.h"

#include <atomic>
#include <chrono>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>

#if defined(_WIN32)
#include <windows.h>
#endif

#ifndef KYTY_SYSV_ABI
#define KYTY_SYSV_ABI __attribute__((sysv_abi))
#endif

namespace PielPura {
namespace {

constexpr uint64_t kEb       = 0x900000000ull;
constexpr uint64_t kThunk    = 0xa16a00;
constexpr uint64_t kCuerpoAcb = 0xa18180;
constexpr uint64_t kCuerpoDcb = 0xa183f0;
constexpr uint8_t  kThunkCod[25] = {0x48, 0x89, 0xfe, 0x48, 0x8b, 0x7f, 0x08, 0x48, 0x85, 0xff, 0x74, 0x05, 0xe9,
                                    0x6f, 0x17, 0x00, 0x00, 0x48, 0x8b, 0x3e, 0xe9, 0xd7, 0x19, 0x00, 0x00};
// (us por dispatch en el hilo de render, [dispatch-fases] log 20261209-083630-278: total 1.95-2.04)
constexpr double kUsDispatch = 2.0;

using Cuerpo = void(KYTY_SYSV_ABI*)(uint64_t, uint64_t*);

int g_modo = 0;

struct Cuenta {
	std::atomic<uint64_t> llamadas {0}, objetos {0}, submallas {0}, dispatches {0}, ns {0}, lect_ns {0}, fallos {0};
};
Cuenta g_c;

template <class T>
bool Lee(T& out, uint64_t addr) {
	return addr != 0 && Libs::LibKernel::Memory::NativeGuardedRead(&out, reinterpret_cast<const void*>(addr), sizeof(T));
}

// Lectura directa de las listas del juego, igual que el recorrido de 0xa18180 / 0xa183f0.
void Leer(const uint64_t* p) {
	uint64_t b = 0, e = 0, modelo = p[3];
	if (!Lee(b, p[2] + 0x28) || !Lee(e, p[2] + 0x30) || e < b || e - b > (1ull << 20u)) {
		g_c.fallos.fetch_add(1, std::memory_order_relaxed);
		return;
	}
	uint64_t obj = 0, sub = 0, dis = 0;
	for (uint64_t a = b; a < e; a += 8) {
		uint64_t o = 0;
		if (!Lee(o, a)) break;
		if (o != 0 && !Lee(modelo, o + 0x28)) break;
		++obj;
		if (modelo == 0) continue;
		uint64_t mb = 0, me = 0;
		if (!Lee(mb, modelo + 0x48) || !Lee(me, modelo + 0x50) || me < mb || me - mb > 0x3f8ull * 4096u) continue;
		for (uint64_t m = mb; m < me; m += 0x3f8) {
			uint64_t sb = 0, se = 0;
			if (!Lee(sb, m + 0x2d0) || !Lee(se, m + 0x2d8) || se < sb || se - sb > 8ull * 4096u) continue;
			for (uint64_t q = sb; q < se; q += 8) {
				uint64_t s = 0, d = 0;
				int32_t  n8 = 0, nc = 0;
				if (!Lee(s, q) || s == 0) continue;
				++sub;
				if (Lee(d, s + 0x150) && Lee(n8, d + 8) && Lee(nc, d + 0xc) && (n8 != 0 || nc != 0)) ++dis;
			}
		}
	}
	g_c.objetos.fetch_add(obj, std::memory_order_relaxed);
	g_c.submallas.fetch_add(sub, std::memory_order_relaxed);
	g_c.dispatches.fetch_add(dis, std::memory_order_relaxed);
}

void Informe() {
	const double L   = static_cast<double>(g_c.llamadas.load());
	const double dis = static_cast<double>(g_c.dispatches.load()) / L;
	std::printf("[piel-pura] modo %s: pases %llu | por pase: objetos %.1f, submallas %.1f, dispatches de skinning %.1f | "
	            "NATIVOS 0.0, al juego %.1f (lectura; el nativo es KYTY_PIEL_PURA=2) | ms por pase en el hilo del juego %.3f "
	            "(lectura %.3f) | hilo de render estimado %.3f ms/pase (%.1f us/dispatch, dispatch-fases) | lecturas fallidas %llu\n",
	            "LECTURA", static_cast<unsigned long long>(g_c.llamadas.load()),
	            static_cast<double>(g_c.objetos.load()) / L, static_cast<double>(g_c.submallas.load()) / L, dis, dis,
	            static_cast<double>(g_c.ns.load()) / 1e6 / L, static_cast<double>(g_c.lect_ns.load()) / 1e6 / L,
	            dis * kUsDispatch / 1000.0, kUsDispatch, static_cast<unsigned long long>(g_c.fallos.load()));
	std::fflush(stdout);
}

KYTY_SYSV_ABI void Gancho(uint64_t* p) {
	const auto t0 = std::chrono::steady_clock::now();
	Leer(p);
	const auto t1 = std::chrono::steady_clock::now();
	if (p[1] != 0)
		reinterpret_cast<Cuerpo>(kEb + kCuerpoAcb)(p[1], p);
	else
		reinterpret_cast<Cuerpo>(kEb + kCuerpoDcb)(p[0], p);
	const auto t2 = std::chrono::steady_clock::now();
	g_c.lect_ns.fetch_add(static_cast<uint64_t>(std::chrono::duration_cast<std::chrono::nanoseconds>(t1 - t0).count()),
	                      std::memory_order_relaxed);
	g_c.ns.fetch_add(static_cast<uint64_t>(std::chrono::duration_cast<std::chrono::nanoseconds>(t2 - t0).count()),
	                 std::memory_order_relaxed);
	const uint64_t n = g_c.llamadas.fetch_add(1, std::memory_order_relaxed) + 1;
	if (n == 1 || n % 600 == 0) Informe();
}

} // namespace

// Antes de que el juego corra (demonsSoulsCopy.cpp, eboot.bin base 0x900000000). Una sola vez.
void Instalar() {
	static std::atomic<int> hecho {0};
	int                     esperado = 0;
	if (!hecho.compare_exchange_strong(esperado, 1)) return;
	const char* v = std::getenv("KYTY_PIEL_PURA");
	g_modo        = v == nullptr ? 0 : v[0] == '2' ? 2 : v[0] == '1' ? 1 : 0;
	if (g_modo == 0) {
		std::printf("[piel-pura] apagado (KYTY_PIEL_PURA=1 lectura; =2 skinning con compute propio en el renderer)\n");
		return;
	}
	if (g_modo == 2) {
		std::printf("[piel-pura] modo 2: sin gancho en el juego; el CS de skinning va con compute propio en el renderer "
		            "(linea [piel-pura-nat])\n");
		std::fflush(stdout);
		return;
	}
	auto*   at = reinterpret_cast<uint8_t*>(kEb + kThunk);
	uint8_t cur[sizeof(kThunkCod)] {};
	if (!Libs::LibKernel::Memory::NativeGuardedRead(cur, at, sizeof(cur)) || std::memcmp(cur, kThunkCod, sizeof(cur)) != 0) {
		std::printf("[piel-pura] 0xa16a00: bytes distintos (otra version del eboot u otro gancho): gancho NO puesto\n");
		std::fflush(stdout);
		return;
	}
	uint8_t        nuevo[12];
	const uint64_t dest = reinterpret_cast<uint64_t>(&Gancho);
	nuevo[0] = 0x48, nuevo[1] = 0xb8;
	std::memcpy(nuevo + 2, &dest, 8);
	nuevo[10] = 0xff, nuevo[11] = 0xe0; // movabs rax, Gancho; jmp rax (rax libre en la entrada)
	DWORD prev = 0;
	if (VirtualProtect(at, sizeof(nuevo), PAGE_EXECUTE_READWRITE, &prev) == 0) return;
	std::memcpy(at, nuevo, sizeof(nuevo));
	VirtualProtect(at, sizeof(nuevo), prev, &prev);
	FlushInstructionCache(GetCurrentProcess(), at, sizeof(nuevo));
	std::printf("[piel-pura] gancho PUESTO en 0xa16a00 UpdateSkinningGPUData (modo %s)\n",
	            g_modo == 2 ? "DIBUJO pedido, aun no hecho -> LECTURA" : "LECTURA");
	std::fflush(stdout);
}

} // namespace PielPura
