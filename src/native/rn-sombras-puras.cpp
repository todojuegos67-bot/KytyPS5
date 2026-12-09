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
// ESTADO: el dibujo nativo (saltarse el original) NO esta hecho: falta que el hibrido acepte draws de esta fuente.
// Por eso no existe aun el modo 2; lo que no esta mapeado (VG 0xa57af0, mallas con piel, XPR 0xab6080) se cuenta.
#include "kernel/memory.h"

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

struct Cuenta {
	std::atomic<uint64_t> llamadas {0}, entradas {0}, indices {0}, piel {0}, vg {0}, xpr {0}, malas {0};
	std::atomic<uint32_t> ultimo_sesgo_d {0}, ultimo_sesgo_t {0};
	std::atomic<float>    w {0}, h {0};
};
Cuenta g_c[4];

int LeerModo() {
	const char* v = std::getenv("KYTY_SOMBRAS_PURAS");
	return (v != nullptr && v[0] == '1') ? 1 : 0;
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
		std::fflush(stdout);
	}
}

KYTY_SYSV_ABI void Gancho(int64_t* rc) {
	Leer(rc);
	g_original(rc); // (modo 1: el juego dibuja igual)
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
	auto* t = static_cast<uint8_t*>(VirtualAlloc(nullptr, 64, MEM_COMMIT | MEM_RESERVE, PAGE_EXECUTE_READWRITE));
	if (t == nullptr) return;
	std::memcpy(t, kPrologo, 15);
	const uint64_t vuelta = kEb + kVuelta;
	t[15] = 0x48; t[16] = 0xb8; std::memcpy(t + 17, &vuelta, 8); t[25] = 0xff; t[26] = 0xe0; // movabs rax; jmp rax
	g_original = reinterpret_cast<Original>(t);
	uint8_t        nuevo[15];
	const uint64_t dest = reinterpret_cast<uint64_t>(&Gancho);
	nuevo[0] = 0x48; nuevo[1] = 0xb8; std::memcpy(nuevo + 2, &dest, 8); nuevo[10] = 0xff; nuevo[11] = 0xe0;
	nuevo[12] = nuevo[13] = nuevo[14] = 0x90;
	DWORD prev = 0;
	if (VirtualProtect(p, 15, PAGE_EXECUTE_READWRITE, &prev) == 0) return;
	std::memcpy(p, nuevo, 15);
	VirtualProtect(p, 15, prev, &prev);
	FlushInstructionCache(GetCurrentProcess(), p, 15);
	std::printf("[sombras-puras] gancho PUESTO en FUN_00a13e60 (modo LECTURA: lee camara/sesgo/listas y el juego dibuja igual)\n");
	std::fflush(stdout);
}

} // namespace SombrasPuras
