// (limpieza-pura) Las LIMPIEZAS del juego (clears de RT de color y de profundidad que el Agc hace con un dispatch de
// computo) en Vulkan propio: vkCmdClearDepthStencilImage / vkCmdClearColorImage sobre la VkImage que la cache de texturas
// ya tiene por direccion, en el mismo sitio de la DCB (ancla de rn-envio), sin traducir PM4 ni dispatch del juego, sin
// vigilancia y sin copias. Lo que no se sabe hacer en una llamada concreta lo hace el juego (nunca se quita nada).
//
// INTERRUPTORES (apagados por defecto; cada uno por separado):
//  KYTY_LIMPIEZA_Z_PURA=1      limpieza de profundidad de FUN_009133f0 (mapas de sombra de cascadas y focos, vistas, ...)
//  KYTY_LIMPIEZA_COLOR_PURA=1  limpieza de un RT de color de FUN_00913ab0 (escena principal, desenfoque de movimiento, ...)
// Una linea "[limpieza-pura]" por pase cada 5 s: NATIVOS / al juego por fotograma, motivos, ms del gancho por fotograma.
//
// GHIDRA (eboot 01.007.000):
//  0x9133f0 (ctx rdi, flags esi, stencil edx, color xmm0/xmm1, z xmm2) [desensamblado 0x9133f0..0x91353f]:
//    flags bit1|bit2 y ctx+0xa0 (CxDepthRenderTarget, 0x88 B = 17 pares {registro, valor}) != 0 -> si !(flags & 2)
//    z = DAT_0237e434 (-1.0); stencil = (flags & 4) ? edx : -1; si z < 0 y stencil < 0 nada; si no copia el Cx, pone
//    +0x7c (DB_DEPTH_CLEAR) = DAT_0237e124 (1.0) - z y +0x84 = stencil, y 0x1d25310(*ctx, cx, (z >= 0) | (stencil >= 0
//    ? 2 : 0), 0, 0, 0x1fff, 0, 0xf) = limpieza por computo del Agc; despues bit0 = RT de color ctx[4..0xb] (0x1d237c0)
//    y 0x1d10e00(*ctx, sincro). Llamadores (25): 0xa13730 cascada de sol (0xa13819), 0xa12de0 / 0xa13110 / 0xa13320 focos
//    (0xa12ef4, 0xa131a4, 0xa133c8), 0xa0eb80 x3, 0xa090e0 x5, 0xaad840 HUD, ...; todos con esi = 2, edx = 0, xmm2 = 1.0
//    (o la del pase): SOLO profundidad, valor 0.0 (Z invertida, prueba GREATER_OR_EQUAL).
//  0x913ab0 (ctx rdi, rt rsi, color xmm0 = (c0, c1), xmm1 = (c2, c3)) [Ghidra 0x913ab0]: ctx+0x18 = 0x20 (siempre);
//    color = vcvtps2pd(vunpcklps(xmm0, xmm1)) -> 0x1d14c10 (al formato del RT); 0x1d237c0(*ctx, rt+0xdc (CxRenderTarget,
//    0x80 B = 16 pares), ...) y 0x1d10e00. Llamadores (16): 0xa0eb80 x5 (escena: xmm0 = xmm1 = 0), 0x9eb1d0
//    ApplyMotionBlur (0), 0xa28a30 / 0xa28bb0 x4 (vbroadcastss 1.0), 0x9949d0, 0x9fad80.
//  Registros del Cx (indices de registro de contexto, como 0xa13650 / 0x912080): DB_Z_READ_BASE 0x12 / _HI 0x1a /
//    DB_DEPTH_VIEW 0x2; CB_COLOR0_BASE 0x318 + 15k / CB_COLOR0_BASE_EXT 0x390 + k / CB_COLOR0_VIEW 0x31b + 15k.
//  *ctx = sce::Agc::CommandBuffer (cursor_up = donde el juego escribira su siguiente paquete = el ANCLA).
//
// NATIVO solo si: una capa (SLICE_START == SLICE_MAX), mip 0, imagen viva unica por direccion (D32 de profundidad / RT de
// color de 1 muestra), valor exacto (profundidad: 1 - z; color: los 4 canales iguales a 0, o a 1 en un formato UNORM /
// SRGB / FLOAT), hueco en el bloque de la DCB para el ancla. La transicion la hace el emulador al ejecutar (Image::Transit,
// tambien por subrecurso) y anota la escritura de la GPU (CommitGpuWrite); si la imagen ya no existe el tramo no se
// ejecuta (contado como "sin imagen al ejecutar").
#include "kernel/memory.h"
#include "native/rn/rn-envio.h"
#include "native/rn/rn-limpieza-pura.h"

#include <atomic>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <immintrin.h>

#if defined(_WIN32)
#include <windows.h>
#endif

#ifndef KYTY_SYSV_ABI
#define KYTY_SYSV_ABI __attribute__((sysv_abi))
#endif

namespace LimpiezaPura {
namespace {

constexpr uint64_t kEb     = 0x900000000ull; // base del eboot 01.007.000
constexpr uint64_t kZ      = 0x9133f0;       // FUN_009133f0
constexpr uint8_t  kZCod[15] = {0x55, 0x48, 0x89, 0xe5, 0x41, 0x57, 0x41, 0x56, 0x41, 0x54, 0x53, 0x48, 0x83, 0xe4, 0xe0};
// (se cotejan 22: + sub rsp, 0x120)
constexpr uint8_t  kZCmp[22] = {0x55, 0x48, 0x89, 0xe5, 0x41, 0x57, 0x41, 0x56, 0x41, 0x54, 0x53,
                                0x48, 0x83, 0xe4, 0xe0, 0x48, 0x81, 0xec, 0x20, 0x01, 0x00, 0x00};
constexpr uint64_t kColor   = 0x913ab0; // FUN_00913ab0
constexpr uint8_t  kColorCod[18] = {0x55, 0x48, 0x89, 0xe5, 0x41, 0x57, 0x41, 0x56, 0x41,
                                    0x54, 0x53, 0x48, 0x81, 0xec, 0xd0, 0x00, 0x00, 0x00};

using OrigZ     = void(KYTY_SYSV_ABI*)(int64_t* ctx, uint32_t flags, int32_t stencil, __m128 c0, __m128 c1, float z);
using OrigColor = void(KYTY_SYSV_ABI*)(int64_t* ctx, uint64_t rt, __m128 c0, __m128 c1);
OrigZ     g_orig_z     = nullptr;
OrigColor g_orig_color = nullptr;

bool LeeN(void* out, uint64_t addr, uint64_t n) {
	return addr != 0 && Libs::LibKernel::Memory::NativeGuardedRead(out, reinterpret_cast<const void*>(addr), n);
}

struct AgcCommandBuffer { // (sce::Agc::CommandBuffer, como demonsSoulsCopy.cpp)
	uint32_t* bottom;
	uint32_t* top;
	uint32_t* cursor_up;
	uint32_t* cursor_down;
	void*     callback;
	void*     user_data;
	uint32_t  reserved_dw;
};

enum Motivo : uint32_t { MFlags, MCx, MRegs, MVista, MImagen, MCapa, MValor, MLista, MAncla, MotivosN };
constexpr const char* kMotivo[MotivosN] = {"flags", "sin_cx", "registros", "varias_capas_o_mip", "sin_imagen", "capa",
                                           "valor", "sin_lista", "sin_ancla"};
struct Pase {
	const char*           nombre;
	std::atomic<uint64_t> llamadas {0}, nativos {0}, juego {0}, ns {0}, t_inf {0}, fot_inf {0}, sin_tr_inf {0};
	std::atomic<uint64_t> motivo[MotivosN] {};
	uint64_t              v_ll = 0, v_nat = 0, v_jue = 0, v_ns = 0, v_mot[MotivosN] {};
};
Pase g_z {"profundidad 0x9133f0"}, g_color {"color 0x913ab0"};

void Informe(Pase& p) {
	const uint64_t ahora = RnEnvio::AhoraNs();
	uint64_t       t     = p.t_inf.load(std::memory_order_relaxed);
	if (t == 0) {
		p.t_inf.compare_exchange_strong(t, ahora);
		p.fot_inf.store(RnEnvio::g_fot.load(std::memory_order_relaxed), std::memory_order_relaxed);
		return;
	}
	if (ahora - t < 5'000'000'000ull || !p.t_inf.compare_exchange_strong(t, ahora)) return;
	const uint64_t fot  = RnEnvio::g_fot.load(std::memory_order_relaxed);
	const uint64_t nf   = fot - p.fot_inf.exchange(fot, std::memory_order_relaxed);
	const double   d    = nf != 0 ? static_cast<double>(nf) : 1.0;
	const uint64_t ll = p.llamadas.load(), na = p.nativos.load(), ju = p.juego.load(), ns = p.ns.load();
	const uint64_t st = RnEnvio::g_tramos_sin_transito.load(std::memory_order_relaxed);
	char           mot[256] = "";
	size_t         o        = 0;
	for (uint32_t k = 0; k < MotivosN; ++k) {
		const uint64_t m = p.motivo[k].load(std::memory_order_relaxed);
		if (m != p.v_mot[k] && o < sizeof(mot))
			o += static_cast<size_t>(std::snprintf(mot + o, sizeof(mot) - o, " %s %.1f", kMotivo[k], static_cast<double>(m - p.v_mot[k]) / d));
		p.v_mot[k] = m;
	}
	std::printf("[limpieza-pura] %s: %.1f llamadas/fot -> NATIVOS %.1f/fot, al juego %.1f/fot (motivo:%s) | gancho %.3f ms/fot | "
	            "tramos sin imagen al ejecutar %llu (total, todos los pases) | %llu fot\n",
	            p.nombre, static_cast<double>(ll - p.v_ll) / d, static_cast<double>(na - p.v_nat) / d,
	            static_cast<double>(ju - p.v_jue) / d, o != 0 ? mot : " -", static_cast<double>(ns - p.v_ns) / d / 1e6,
	            static_cast<unsigned long long>(st), static_cast<unsigned long long>(nf));
	std::fflush(stdout);
	p.v_ll = ll, p.v_nat = na, p.v_jue = ju, p.v_ns = ns;
}

// Los pares {registro, valor} del Cx (n pares) [Ghidra: 0x9133f0 copia 0x88 B de ctx+0xa0; 0x913ab0 0x80 B de rt+0xdc].
bool Pares(uint64_t cx, uint32_t n, uint32_t* regs) { return cx != 0 && (cx & 3) == 0 && LeeN(regs, cx, uint64_t {n} * 8u); }

// Formatos donde 1.0 en los 4 canales es "todo a 1" exacto (UNORM / SRGB / FLOAT); en los demas, al juego.
bool UnoValido(uint32_t f) {
	switch (static_cast<VkFormat>(f)) {
		case VK_FORMAT_R8_UNORM:
		case VK_FORMAT_R8G8_UNORM:
		case VK_FORMAT_R8G8B8A8_UNORM:
		case VK_FORMAT_B8G8R8A8_UNORM:
		case VK_FORMAT_R8G8B8A8_SRGB:
		case VK_FORMAT_B8G8R8A8_SRGB:
		case VK_FORMAT_A2B10G10R10_UNORM_PACK32:
		case VK_FORMAT_A2R10G10B10_UNORM_PACK32:
		case VK_FORMAT_R16_UNORM:
		case VK_FORMAT_R16G16_UNORM:
		case VK_FORMAT_R16G16B16A16_UNORM:
		case VK_FORMAT_R16_SFLOAT:
		case VK_FORMAT_R16G16_SFLOAT:
		case VK_FORMAT_R16G16B16A16_SFLOAT:
		case VK_FORMAT_R32_SFLOAT:
		case VK_FORMAT_R32G32_SFLOAT:
		case VK_FORMAT_R32G32B32A32_SFLOAT:
		case VK_FORMAT_B10G11R11_UFLOAT_PACK32: return true;
		default: return false;
	}
}

// Graba la limpieza en una lista propia y la ancla donde el juego escribira su siguiente paquete. true: hecha (el juego
// NO la emite). false (`m`): nada grabado, la hace el juego.
bool Grabar(int64_t* ctx, uint64_t dir, bool z, uint32_t capa, float valor_z, float valor_c, Motivo& m) {
	if (RnEnvio::Modo() == 0 || !RnEnvio::Hibrido() || RnEnvio::g_dev.device == VK_NULL_HANDLE) return m = MLista, false;
	const auto& D = RnEnvio::D();
	if (D.vkCmdClearDepthStencilImage == nullptr || D.vkCmdClearColorImage == nullptr) return m = MLista, false;
	Imagen im;
	if (!Buscar(dir, z, &im) || im.imagen == 0) return m = MImagen, false;
	if (capa >= im.capas || im.mips == 0) return m = MCapa, false;
	if (!z && valor_c != 0.0f && !UnoValido(im.formato)) return m = MValor, false;
	// el hueco del bloque de la DCB: sin el, el juego saltaria a otro bloque y el ancla no se alcanzaria nunca
	auto* const cmd  = reinterpret_cast<AgcCommandBuffer*>(*reinterpret_cast<uint64_t*>(ctx));
	const bool  cabe = cmd != nullptr && cmd->cursor_up != nullptr && cmd->cursor_down > cmd->cursor_up &&
	                  static_cast<uint64_t>(cmd->cursor_down - cmd->cursor_up) > uint64_t {cmd->reserved_dw} + 1024u;
	if (!cabe) return m = MAncla, false;
	RnEnvio::Lista* l = RnEnvio::Abrir(z ? "limpieza-pura Z" : "limpieza-pura color", true);
	if (l == nullptr) return m = MLista, false;
	RnEnvio::Recurso r;
	r.clave        = dir;
	r.imagen       = reinterpret_cast<VkImage>(im.imagen);
	r.rango        = {static_cast<VkImageAspectFlags>(z ? VK_IMAGE_ASPECT_DEPTH_BIT : VK_IMAGE_ASPECT_COLOR_BIT), 0,
	                  VK_REMAINING_MIP_LEVELS, 0, VK_REMAINING_ARRAY_LAYERS};
	r.uso          = {VK_PIPELINE_STAGE_2_TRANSFER_BIT, VK_ACCESS_2_TRANSFER_WRITE_BIT, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, true};
	r.transito_emu = true; // (la transicion, con la maquina de estados del emulador, al ejecutar)
	RnEnvio::Usa(l, r);
	const VkCommandBuffer cb = RnEnvio::Comandos(l);
	if (cb == VK_NULL_HANDLE) {
		RnEnvio::Descartar(l);
		return m = MLista, false;
	}
	const VkImageSubresourceRange una {static_cast<VkImageAspectFlags>(z ? VK_IMAGE_ASPECT_DEPTH_BIT : VK_IMAGE_ASPECT_COLOR_BIT), 0, 1,
	                                   capa, 1};
	if (z) {
		const VkClearDepthStencilValue v {valor_z, 0u};
		D.vkCmdClearDepthStencilImage(cb, r.imagen, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, &v, 1, &una);
	} else {
		VkClearColorValue v {};
		v.float32[0] = v.float32[1] = v.float32[2] = v.float32[3] = valor_c;
		D.vkCmdClearColorImage(cb, r.imagen, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, &v, 1, &una);
	}
	RnEnvio::Cerrar(l);
	if (!RnEnvio::AsociarAncla(l, cmd->cursor_up)) return m = MAncla, false; // (si falla, AsociarTramo ya la descarto)
	return true;
}

KYTY_SYSV_ABI void GanchoZ(int64_t* ctx, uint32_t flags, int32_t stencil, __m128 c0, __m128 c1, float z) {
	const uint64_t t0 = RnEnvio::AhoraNs();
	g_z.llamadas.fetch_add(1, std::memory_order_relaxed);
	Motivo m  = MFlags;
	bool   ok = false;
	// solo profundidad (bit1), sin color (bit0) ni stencil (bit2), z >= 0 [0x91346f..0x9134a2]
	if (ctx != nullptr && flags == 2u && z >= 0.0f) {
		const uint64_t cx = static_cast<uint64_t>(ctx[0x14]);
		uint32_t       regs[34] {};
		if (cx == 0 || !Pares(cx, 17, regs)) {
			m = MCx;
		} else {
			uint64_t lo = 0, hi = 0;
			uint32_t vista = 0;
			bool     hay_lo = false, hay_hi = false, hay_v = false;
			for (uint32_t k = 0; k < 17; ++k) {
				const uint32_t rg = regs[2 * k] & 0x3ffu, v = regs[2 * k + 1];
				if (rg == 0x12) lo = v, hay_lo = true;
				else if (rg == 0x1a) hi = v & 0xffu, hay_hi = true;
				else if (rg == 0x02) vista = v, hay_v = true;
			}
			const uint32_t ini = (vista & 0x7ffu) | (((vista >> 11u) & 3u) << 11u);
			const uint32_t max = ((vista >> 13u) & 0x7ffu) | (((vista >> 30u) & 3u) << 11u);
			if (!hay_lo || !hay_hi || !hay_v || lo == 0) m = MRegs;
			else if (ini != max || ((vista >> 26u) & 0xfu) != 0) m = MVista;
			else ok = Grabar(ctx, (lo << 8u) | (hi << 40u), true, ini, 1.0f - z, 0.0f, m); // [0x9134bd..0x9134e9: 1.0 - z]
		}
	}
	if (ok) {
		g_z.nativos.fetch_add(1, std::memory_order_relaxed);
	} else {
		g_z.juego.fetch_add(1, std::memory_order_relaxed);
		g_z.motivo[m].fetch_add(1, std::memory_order_relaxed);
	}
	g_z.ns.fetch_add(RnEnvio::AhoraNs() - t0, std::memory_order_relaxed);
	Informe(g_z);
	if (!ok) g_orig_z(ctx, flags, stencil, c0, c1, z);
}

KYTY_SYSV_ABI void GanchoColor(int64_t* ctx, uint64_t rt, __m128 c0, __m128 c1) {
	const uint64_t t0 = RnEnvio::AhoraNs();
	g_color.llamadas.fetch_add(1, std::memory_order_relaxed);
	Motivo m  = MValor;
	bool   ok = false;
	// canales = (c0[0], c1[0], c0[1], c1[1]) [vunpcklps 0x913ab0]: los 4 iguales a 0 o a 1 (bit a bit)
	alignas(16) uint32_t a[4], b[4];
	_mm_store_ps(reinterpret_cast<float*>(a), c0);
	_mm_store_ps(reinterpret_cast<float*>(b), c1);
	const uint32_t v = a[0];
	if (ctx != nullptr && rt != 0 && a[1] == v && b[0] == v && b[1] == v && (v == 0u || v == 0x3f800000u)) {
		uint32_t regs[32] {};
		if (!Pares(rt + 0xdc, 16, regs)) {
			m = MCx;
		} else {
			uint32_t base = 0, ext = 0, vista = 0, k_base = 99;
			bool     hay_b = false, hay_e = false, hay_v = false, dos = false;
			for (uint32_t k = 0; k < 16; ++k) {
				const uint32_t rg = regs[2 * k] & 0x3ffu;
				if (rg >= 0x318u && rg < 0x318u + 8u * 15u && (rg - 0x318u) % 15u == 0) {
					dos |= hay_b;
					base = regs[2 * k + 1], hay_b = true, k_base = (rg - 0x318u) / 15u;
				}
			}
			for (uint32_t k = 0; hay_b && k < 16; ++k) {
				const uint32_t rg = regs[2 * k] & 0x3ffu;
				if (rg == 0x390u + k_base) ext = regs[2 * k + 1], hay_e = true;
				else if (rg == 0x31bu + 15u * k_base) vista = regs[2 * k + 1], hay_v = true;
			}
			const uint32_t ini = vista & 0x1fffu, max = (vista >> 13u) & 0x1fffu;
			if (!hay_b || !hay_e || !hay_v || dos || base == 0) m = MRegs;
			else if (ini != max || ((vista >> 26u) & 0xfu) != 0) m = MVista;
			else {
				float vc = 0.0f;
				std::memcpy(&vc, &v, 4);
				ok = Grabar(ctx, (uint64_t {base} << 8u) | (uint64_t {ext & 0xffu} << 40u), false, ini, 0.0f, vc, m);
			}
		}
	}
	if (ok) {
		// lo unico que 0x913ab0 deja fuera del PM4: ctx+0x18 = 0x20 [0x913ab0: siempre queda en 0x20]
		*reinterpret_cast<int32_t*>(reinterpret_cast<uint8_t*>(ctx) + 0x18) = 0x20;
		g_color.nativos.fetch_add(1, std::memory_order_relaxed);
	} else {
		g_color.juego.fetch_add(1, std::memory_order_relaxed);
		g_color.motivo[m].fetch_add(1, std::memory_order_relaxed);
	}
	g_color.ns.fetch_add(RnEnvio::AhoraNs() - t0, std::memory_order_relaxed);
	Informe(g_color);
	if (!ok) g_orig_color(ctx, rt, c0, c1);
}

// movabs rax, destino; jmp rax en la entrada (n_mov bytes de instrucciones enteras, sin direcciones relativas); trampolin
// con esos bytes y vuelta a entrada + n_mov (rax libre ahi en las dos funciones: lo siguiente lo vuelve a cargar).
bool Parchear(uint64_t at, const uint8_t* cmp, size_t n_cmp, const uint8_t* mov, size_t n_mov, void* destino, void** trampolin) {
#if defined(_WIN32)
	auto*   p = reinterpret_cast<uint8_t*>(kEb + at);
	uint8_t cur[32] {};
	if (n_cmp > sizeof(cur) || n_mov < 12 || n_mov > 18 || n_mov > n_cmp) return false;
	if (!Libs::LibKernel::Memory::NativeGuardedRead(cur, p, n_cmp) || std::memcmp(cur, cmp, n_cmp) != 0 ||
	    std::memcmp(cmp, mov, n_mov) != 0)
		return false;
	auto* t = static_cast<uint8_t*>(VirtualAlloc(nullptr, 64, MEM_COMMIT | MEM_RESERVE, PAGE_EXECUTE_READWRITE));
	if (t == nullptr) return false;
	std::memcpy(t, mov, n_mov);
	const uint64_t vuelta = kEb + at + n_mov;
	t[n_mov] = 0x48, t[n_mov + 1] = 0xb8;
	std::memcpy(t + n_mov + 2, &vuelta, 8);
	t[n_mov + 10] = 0xff, t[n_mov + 11] = 0xe0;
	*trampolin = t;
	uint8_t        nuevo[18];
	const uint64_t dest = reinterpret_cast<uint64_t>(destino);
	nuevo[0] = 0x48, nuevo[1] = 0xb8;
	std::memcpy(nuevo + 2, &dest, 8);
	nuevo[10] = 0xff, nuevo[11] = 0xe0;
	for (size_t i = 12; i < n_mov; ++i) nuevo[i] = 0x90;
	DWORD prev = 0;
	if (VirtualProtect(p, n_mov, PAGE_EXECUTE_READWRITE, &prev) == 0) return false;
	std::memcpy(p, nuevo, n_mov);
	VirtualProtect(p, n_mov, prev, &prev);
	FlushInstructionCache(GetCurrentProcess(), p, n_mov);
	return true;
#else
	(void)at, (void)cmp, (void)n_cmp, (void)mov, (void)n_mov, (void)destino, (void)trampolin;
	return false;
#endif
}

bool Encendido(const char* nombre) {
	const char* v = std::getenv(nombre);
	return v != nullptr && v[0] == '1';
}

} // namespace

// Desde la carga del eboot (demonsSoulsCopy.cpp), antes de que el juego corra. Una sola vez.
void Instalar() {
	static std::atomic<int> hecho {0};
	int                     esperado = 0;
	if (!hecho.compare_exchange_strong(esperado, 1)) return;
	const bool z = Encendido("KYTY_LIMPIEZA_Z_PURA"), c = Encendido("KYTY_LIMPIEZA_COLOR_PURA");
	if (!z && !c) return;
	void* t = nullptr;
	if (z) {
		const bool ok = Parchear(kZ, kZCmp, sizeof(kZCmp), kZCod, sizeof(kZCod), reinterpret_cast<void*>(&GanchoZ), &t);
		if (ok) g_orig_z = reinterpret_cast<OrigZ>(t);
		std::printf("[limpieza-pura] KYTY_LIMPIEZA_Z_PURA=1: gancho en FUN_009133f0 %s (limpieza de profundidad en Vulkan propio, "
		            "lo que no se sepa lo hace el juego)\n",
		            ok ? "PUESTO" : "NO puesto (bytes distintos: otra version u otro gancho)");
	}
	t = nullptr;
	if (c) {
		const bool ok = Parchear(kColor, kColorCod, sizeof(kColorCod), kColorCod, sizeof(kColorCod), reinterpret_cast<void*>(&GanchoColor), &t);
		if (ok) g_orig_color = reinterpret_cast<OrigColor>(t);
		std::printf("[limpieza-pura] KYTY_LIMPIEZA_COLOR_PURA=1: gancho en FUN_00913ab0 %s (limpieza de RT de color en Vulkan "
		            "propio, valores 0 / 1; lo demas lo hace el juego)\n",
		            ok ? "PUESTO" : "NO puesto (bytes distintos: otra version u otro gancho)");
	}
	std::fflush(stdout);
}

} // namespace LimpiezaPura
