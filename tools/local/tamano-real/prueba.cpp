// (parpadeo-23) El codigo DE VERDAD del juego (eboot 01.007.000 descifrado, del usuario: no va en el repositorio) ejecutado en
// Linux: el constructor de la pantalla (FUN_0090ad80), CTexture::Create (FUN_008ffed0), CreateLowerResolutionAlias
// (FUN_008ff080), FUN_0090a600 y RegisterFlip (FUN_0090a8b0), con el sistema (memoria, sceVideoOut) de mentira. Compara lo
// que registra en la salida de video la resolucion en vivo (buferes de 3840x2160 y un alias del tamano de la salida) con lo
// que registraba el juego con los buferes ya de ese tamano (KYTY_MENU_VIVO=0).
//   clang++ -std=c++20 -O1 -mavx2 prueba.cpp -o prueba && ./prueba eboot.elf
#include <sys/mman.h>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>

static constexpr uint64_t Base = 0x900000000ull;
static uint8_t*           B    = reinterpret_cast<uint8_t*>(Base);
static uint64_t           g_canary = 0x1122334455667788ull;
static uint8_t*           g_arena = nullptr;
static uint64_t           g_used = 0;
static int                g_asserts = 0;

struct Registro {
	uint64_t dir[2][4] {};
	uint64_t attr[4] {};
	int      categoria = -1, veces = 0;
	uint32_t ancho = 0, alto = 0;
};
static Registro g_reg;

static void* Reserva(uint64_t size, void*, uint64_t align, int) {
	align  = align < 16 ? 16 : align;
	g_used = (g_used + align - 1) / align * align;
	void* p = g_arena + g_used;
	g_used += size;
	if (g_used > (1ull << 30)) std::abort();
	return p;
}
static int  Cero() { return 0; }
static int  Assert_() { return ++g_asserts, 0; }
static void Canario() { std::puts("canario"); std::abort(); }
static uint8_t g_cero_byte = 0;
static void*   PunteroCero() { return &g_cero_byte; }
static int  Estado(int, uint32_t* s) { return std::memset(s, 0, 16), 0; }
static int  Atributo(void*, uint64_t formato, uint32_t tiling, uint32_t w, uint32_t h, uint64_t opcion, uint32_t dcc, uint64_t) {
	g_reg.ancho = w, g_reg.alto = h;
	g_reg.attr[0] = formato, g_reg.attr[1] = tiling, g_reg.attr[2] = opcion, g_reg.attr[3] = dcc;
	return 0;
}
static int Registra(int, int, int, const uint64_t (*dirs)[4], int n, const void*, int categoria, void*) {
	if (n != 2) std::abort();
	std::memcpy(g_reg.dir, dirs, sizeof(g_reg.dir));
	g_reg.categoria = categoria;
	return ++g_reg.veces, 0;
}

static void SaltaP(uint64_t rva, const void* fn) {
	uint8_t c[12] {0x48, 0xb8, 0, 0, 0, 0, 0, 0, 0, 0, 0xff, 0xe0};
	std::memcpy(c + 2, &fn, 8);
	std::memcpy(B + rva, c, sizeof(c));
}
#define SALTA(ghidra, fn) SaltaP((ghidra) - 0x100000, reinterpret_cast<const void*>(fn))

static void Carga(const char* path) {
	FILE* f = std::fopen(path, "rb");
	if (f == nullptr) std::perror(path), std::exit(2);
	uint8_t eh[64];
	if (std::fread(eh, 1, 64, f) != 64) std::exit(2);
	uint64_t phoff;
	uint16_t n;
	std::memcpy(&phoff, eh + 32, 8), std::memcpy(&n, eh + 56, 2);
	if (mmap(B, 0x4000000, PROT_READ | PROT_WRITE | PROT_EXEC, MAP_PRIVATE | MAP_ANONYMOUS | MAP_FIXED, -1, 0) == MAP_FAILED) std::exit(2);
	for (int i = 0; i < n; ++i) {
		uint64_t ph[7];
		std::fseek(f, static_cast<long>(phoff + 56 * i), SEEK_SET);
		if (std::fread(ph, 1, 56, f) != 56) std::exit(2);
		if (static_cast<uint32_t>(ph[0]) != 1) continue;
		std::fseek(f, static_cast<long>(ph[1]), SEEK_SET);
		if (std::fread(B + ph[2], 1, ph[4], f) != ph[4]) std::exit(2);
	}
	std::fclose(f);
	// (DT_RELA de esta version: solo las relativas; las importadas, abajo.)
	for (uint64_t r = 0x33844b8; r < 0x33844b8 + 0x3e78d0; r += 24) {
		uint64_t e[3];
		std::memcpy(e, B + r, 24);
		if (static_cast<uint32_t>(e[1]) != 8) continue;
		const uint64_t v = Base + e[2];
		std::memcpy(B + e[0], &v, 8);
	}
}

static void Prepara(const char* path) {
	Carga(path);
	std::memset(g_arena, 0, g_used);
	g_used = 0, g_asserts = 0, g_reg = {};
	*reinterpret_cast<uint64_t**>(B + 0x26d22c0) = &g_canary;
	SALTA(0x8f9cf0, Reserva);
	SALTA(0x9420e0, Assert_);
	SALTA(0x9469c0, PunteroCero);
	for (const uint64_t f: {0x8fbff0, 0x8fb7c0, 0xa0c320, 0xa1ca20, 0xa1c680, 0xa0c430, 0xa0a730}) SALTA(f, Cero);
	// Lo importado de otras bibliotecas: 0, menos estas.
	for (uint64_t f = 0x1f73bf0; f + 16 <= 0x1f77000; f += 16)
		if (B[f - 0x100000] == 0xff && B[f - 0x100000 + 1] == 0x25) SALTA(f, Cero);
	SALTA(0x1f73c40, Canario);
	SALTA(0x1f73ce0, static_cast<void* (*)(void*, int, size_t)>(std::memset));
	SALTA(0x1f73d00, static_cast<void* (*)(void*, const void*, size_t)>(std::memcpy));
	SALTA(0x1f75cc0, Estado);
	SALTA(0x1f75c90, Atributo);
	SALTA(0x1f75cb0, Registra);
}
static void BuferesDe(uint32_t w, uint32_t h) { // (DemonsSoulsHdOutput::DisplayBuffer: los dos sitios del constructor)
	for (const uint64_t at: {0xa0af74, 0xa0b061}) std::memcpy(B + at - 0x100000 + 1, &w, 4), std::memcpy(B + at - 0x100000 + 6, &h, 4);
}

using Ctor  = void (*)(void*);
using Modo  = void (*)(void*, int);
using Vista = int (*)(uint64_t, uint64_t, int, int); // (FUN_00d1ca60, como CTexture::Create: el T# de la textura desde su RT)
using Alias = uint64_t (*)(uint64_t, uint32_t, uint32_t, uint32_t, uint64_t);

int main(int argc, char** argv) {
	if (argc < 2) return 2;
	g_arena = static_cast<uint8_t*>(mmap(reinterpret_cast<void*>(0x2000000000ull), 1ull << 30, PROT_READ | PROT_WRITE, MAP_PRIVATE | MAP_ANONYMOUS | MAP_FIXED, -1, 0));
	const bool completo = argc < 3 || std::string(argv[2]) != "sin-vista"; // (error metido: el alias sin su T#, como estaba)
	int        malas     = 0;
	for (const uint32_t alto: {1080u, 1270u, 1440u, 1600u, 1800u, 2160u}) {
		const uint32_t ancho = (alto * 16 + 9) / 18 * 2;
		alignas(16) static uint8_t antes_obj[0x100], obj[0x100];
		// 1. Como la version anterior: los buferes ya del tamano de la salida.
		Prepara(argv[1]);
		BuferesDe(ancho, alto);
		std::memset(antes_obj, 0, sizeof(antes_obj));
		reinterpret_cast<Ctor>(Base + 0x90ad80)(antes_obj);
		reinterpret_cast<Modo>(Base + 0x90a600)(antes_obj, 5);
		const Registro antes = g_reg;
		uint8_t        antes_tex[0x288];
		std::memcpy(antes_tex, *reinterpret_cast<uint8_t**>(antes_obj + 0x18), 0x288);
		const int antes_asserts = g_asserts;
		// 2. En vivo: buferes de 3840x2160 y lo que hace el gancho a la entrada de FUN_0090a600.
		Prepara(argv[1]);
		std::memset(obj, 0, sizeof(obj));
		reinterpret_cast<Ctor>(Base + 0x90ad80)(obj);
		uint64_t dos[2], alias[2];
		std::memcpy(dos, obj + 0x18, 16);
		for (int i = 0; i < 2; ++i) alias[i] = reinterpret_cast<Alias>(Base + 0x8ff080)(dos[i], 0, ancho, alto, 1);
		for (int i = 0; completo && i < 2; ++i) {
			std::memcpy(reinterpret_cast<void*>(alias[i] + 0x98), reinterpret_cast<void*>(dos[i] + 0x98), 32);
			if (reinterpret_cast<Vista>(Base + 0x1d1ca60)(alias[i] + 0xbc, alias[i] + 0xdc, 0, 0) != 0) ++malas;
		}
		std::memcpy(obj + 0x18, alias, 16);
		std::memset(obj + 0x3c, 0, 4);
		reinterpret_cast<Modo>(Base + 0x90a600)(obj, 5);
		const Registro ahora = g_reg;
		const auto     linea = [](const char* que, const Registro& r, int asserts) {
            std::printf("  %s: %ux%u categoria %d, datos %llx %llx, meta %llx %llx, attr %llx %llx %llx %llx, %d registros, %d asserts\n", que, r.ancho, r.alto,
			                r.categoria, (unsigned long long)r.dir[0][0], (unsigned long long)r.dir[1][0], (unsigned long long)r.dir[0][1],
			                (unsigned long long)r.dir[1][1], (unsigned long long)r.attr[0], (unsigned long long)r.attr[1], (unsigned long long)r.attr[2],
			                (unsigned long long)r.attr[3], r.veces, asserts);
		};
		std::printf("%ux%u\n", ancho, alto);
		linea("antes  ", antes, antes_asserts), linea("en vivo", ahora, g_asserts);
		const bool igual = antes.ancho == ancho && antes.alto == alto && ahora.ancho == ancho && ahora.alto == alto && antes.categoria == ahora.categoria &&
		                   std::memcmp(antes.attr, ahora.attr, sizeof(antes.attr)) == 0 && g_asserts == antes_asserts && ahora.dir[0][0] == dos[0] * 0 + *reinterpret_cast<uint64_t*>(dos[0] + 0x98) &&
		                   ahora.dir[1][0] == *reinterpret_cast<uint64_t*>(dos[1] + 0x98) && (antes.dir[0][1] != 0) == (ahora.dir[0][1] != 0);
		if (!igual) ++malas;
		for (int o = 0; o < 0x288; o += 4) {
			uint32_t a, b;
			std::memcpy(&a, antes_tex + o, 4), std::memcpy(&b, reinterpret_cast<uint8_t*>(alias[0]) + o, 4);
			// (+0x10 y +0x18: enlaces de la lista de texturas; +0x278 y +0x27c: su cuenta de memoria.)
			if (a != b && o != 0x10 && o != 0x18 && o != 0x278 && o != 0x27c) ++malas, std::printf("   textura +0x%03x: antes %08x, alias %08x\n", o, a, b);
		}
	}
	std::printf("%s\n", malas == 0 ? "IGUAL en todos los tamanos" : "DISTINTO");
	return malas != 0;
}
