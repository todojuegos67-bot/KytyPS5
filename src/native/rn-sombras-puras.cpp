// (sombras-puras) Sombras desde los DATOS del juego, no desde sus PM4. Mapa de Ghidra: docs/sombras-nativas-ghidra.md.
//
// KYTY_SOMBRAS_PURAS: 0 (por defecto) = juego original, ningun gancho. 1 = LECTURA (cuenta, el juego dibuja igual).
// 2 = DIBUJO NATIVO: las entradas de las listas 0/1/3 de cada cascada que se saben dibujar se graban en una lista de
// Vulkan propia (shader propio gpu_rn_sombras.vert, mallas de MallasPuras, camara y filas leidas de la RAM del juego)
// y el juego NO las emite; lo demas lo emite el juego en su sitio (contado por motivo). Sin comparaciones ni vigilancia.
// KYTY_SOMBRAS_PURAS_DOBLE=1 (solo desarrollo, apagado): el juego emite tambien lo grabado (para ver si lo nativo sobra).
// (12-09b, log 20261209-095037-774: NATIVOS 0 en las 4 cascadas) Lo que las tumbaba: las viejas pasaban del sello al PS y
// caian en "PS" (fundido por distancia, casi siempre APAGADO: sin descarte); las recientes salian en "animada" antes de nada.
// Ahora: PS de fundido con su interruptor a 0 = solo profundidad (lista del PS = la del VS, Ghidra 0x9819d0), y las
// recientes desde la FUENTE de su entrada 0xb de la cola 0xabe120 (anillo propio; ver AnilloDe).
//
// GANCHOS (aprobados por el usuario el 12-09):
//  - entrada de FUN_00a13e60 (dibujo de una cascada; RenderShadowCascade 0xa13650 en 0xa136f0, ya con el RT de la cascada
//    puesto por 0x912080). Prologo [Ghidra 0xa13e60..0xa13e6e, 15 bytes]: 55 / 48 89 e5 / 41 57 / 41 56 / 41 54 / 53 /
//    48 83 ec 40 -> "movabs rax, Gancho; jmp rax" + 3 nop; trampolin con esos 15 bytes y salto a 0xa13e6f.
//  - (=2) entrada de FUN_00ab57d0 (renderer, contenedor, rc, lista, cascada) [Ghidra]: 55 48 89 e5 41 57 41 56 41 55 41 54
//    (12 bytes sin direcciones relativas; se cotejan 32). Si otro gancho (KYTY_NATIVO_PASE_SOMBRAS, PORT_R) ya esta ahi,
//    los bytes no coinciden y =2 se queda en lectura.
//  - ANCLA de envio: al volver de 0xa13e60, la direccion cursor_up de la DCB (donde el juego escribira su siguiente
//    paquete) como punto de rn-envio: el hilo de render ejecuta la lista ahi (tras el clear de 0xa13650 y lo que el juego
//    emitio de la cascada; antes de HTILE 0x913e80 y ResolveSunShadows 0xa0a800). Nada se escribe en la DCB.
//
// GHIDRA (eboot 01.007.000) de lo que se lee por entrada (e = entrada de 0x20 B de cont+0x178+lista*0x28):
//  0xab57d0: item = *(e+8); obj = item[0]; carga si (obj+0x6c != 0xb && !0x8b13f0(obj) && obj+0x68 == 0); obj+0x6d = 1;
//            obj+0xa3 &= ~2; material = obj+0x20 (0xa84ee0 solo si cambia respecto a la entrada anterior: quitar entradas
//            no rompe nada); 0xabc4b0(item[2], rc, e+0x14, e+0x18, item[5]); tabla de usuario por bits de mat+0x3f4 (bit0
//            rc[0x16], bit1 rc[0x17], ..., bit9 rc[0x1f]) -> 0x9819d0; draw 0xaba900(item, rc, e+0x18).
//  0xabc100: mesh+0x198 bit 4 -> piel 0x9a15a0; sub = *(mesh+0x130) + idx*0x48; 0x9f80a0(sub, rc); si !(ctx+8 & 4):
//            item[5] != 0 -> 0xa2c160: rc[0x1f] = *(u48*)(item[5]+8); (flags & 8) == 0 -> 0xaa1e20(CMesh) = 0x9142c0(ctx,
//            CMesh+8): indices base 48 bits, 32 bits si (dword +4 & 0x3fff0000) == 0x40000.
//  0x9f80a0: anim = sub+0x38; si anim y max(anim+0x1c, +0x20) != 0 -> vertices por fotograma (sub+0x30 + k*0x60); si no,
//            CMesh+0x238 (CMesh = *(*(sub+0x20)+0x70)); rc[0x16] = *(eso+0x58) (tabla: V# de posicion en +0x10).
//  0xaba900: (flags & 8) && !(ctx+8 & 4) -> teselado 0xa2a150; si no 0xac3580(item[4]) -> 0x914360(ctx, 4, cuenta
//            item[4]+0x3c, inicio item[4]+0x38) (DrawIndexOffset(cb, offset, count); 12-09m: antes al reves).
//  0xa84de0: programa = mat+0x78+rc[0x27]*0x38: [0] VS (sce::Agc::Shader: "1234", v0x18, codigo en +0x10), [4] PS
//            (0x914200 -> 0x1d108a0); rasterizado 0x911900(ctx, ctx+0x1d8 / +0x1e8 / +0x1f8 segun mat+0x3e0 0 / 1 / 2).
//  0xa13e60: esos tres bloques los hace 0x902350(sesgo rc[0x14], .., k = 0 / 1 / 2): {registro, modo} (bits 0/1 cull
//            frente/detras, 2 cara, 11/12 desplazamiento frente/detras) + dos float; 0x911900 escribe (registro de DAT
//            0x27834f0, alto * [0x237e4e4]) y (registro de DAT 0x27834f8, bajo).
//  0xa00eb0 (al empezar 0xa13e60): la vista de la cascada en un bloque NUEVO del monton del fotograma (0x9098d0 sobre
//            *(0x2f0a5f8)+0x650), rellenado por la CPU (+0xc0..+0xff, +0x1c0, ...); al final 0x9131c0 (0xa047de) lo copia
//            al bufer fijo de la GPU y deja rc[0x20] = el bloque (0xa04801) y rc[0x17] = el bufer fijo (0xa0481f). La camara
//            se lee de rc[0x20] (0x720 B, lo que gpu_rn_sombras.vert lee de lista[1]).
//  0xa13650: el RT de la cascada = rc[7]+0x758+(c+0x29)*0x50; su [8] = objeto de profundidad, registros en +0x1dc..+0x264
//            (0x912080; pares {registro, valor}: DB_Z_READ_BASE 0x12, DB_Z_READ_BASE_HI 0x1a, DB_DEPTH_VIEW 0x2).
// HIPOTESIS (sin escritor en este camino; el hibrido lo valido): fila de instancia = elemento 0 (s10 = 0, 1 instancia);
// prueba y escritura de profundidad con GREATER_OR_EQUAL y viewport (0, alto, ancho, -alto) [0, 1] (log
// 20261209-060417-412, [rn-sombras-px] "op 6 ... viewport 0 1024 1024 -1024"); pares {registro, valor} del objeto de
// profundidad (si no estan, "sin destino": todo al juego).
#include "kernel/memory.h"
#include "common/guardedCopy.h" // (12-12 lectura-rapida)
#include "local/ab-interruptores.h"
#include "local/ab-mem-gpu.h"
#include "local/censo-sombras-xpr.h" // (12-12 censo-xpr)
#include "local/mallas-puras.h"
#include "local/parpadeo6.h"
#include "local/piel-sombras.h"
#include "native/piel-pura-hecho.h"
#include "native/rn/rn-cola-fuentes.h"
#include "native/rn/rn-envio.h"
#include "native/rn/rn-sombras-puras.h"
#include "native/rn/rn-sombras-tex.h"
#include "native/rn/rn-vs2.h"
#include "graphics/shader/recompiler/frontend/translate/Translate.h" // (12-11c: TranslatorFeatureSet)

#if __has_include("gpu_blit_shaders/gpu_rn_sombras_spv.h")
#include "gpu_blit_shaders/gpu_rn_sombras_spv.h"
#define SOMBRAS_PURAS_SPV 1
#endif
#if __has_include("gpu_blit_shaders/gpu_rn_sombras_gd_spv.h")
#include "gpu_blit_shaders/gpu_rn_sombras_gd_spv.h" // (12-12 F1 GPU-driven: entrada por direccion)
#define SOMBRAS_PURAS_GD_SPV 1
#endif
#if __has_include("gpu_blit_shaders/gpu_rn_sombras_gd_uv_spv.h") && __has_include("gpu_blit_shaders/gpu_rn_sombras_gd_ps_spv.h")
#include "gpu_blit_shaders/gpu_rn_sombras_gd_ps_spv.h" // (12-12 F1b: los de recorte por direccion)
#include "gpu_blit_shaders/gpu_rn_sombras_gd_uv_spv.h"
#define SOMBRAS_PURAS_GDT_SPV 1
#endif
// (12-09h) los PS de sombra que muestrean: el VS con mundo - camara y UV y el PS de fundido / LOD / alfa (los mismos SPV
// del hibrido F2c, dsSombrasNativas.inc)
#if __has_include("gpu_blit_shaders/gpu_rn_sombras_uv_spv.h") && __has_include("gpu_blit_shaders/gpu_rn_sombras_ps_spv.h")
#include "gpu_blit_shaders/gpu_rn_sombras_ps_spv.h"
#include "gpu_blit_shaders/gpu_rn_sombras_uv_spv.h"
#define SOMBRAS_PURAS_TEX_SPV 1
#endif
// (12-09k) VS2 de sombras-puras (tools/rn/vs2/gen.py: gpu_rn_vs2p_*.vert, un SSBO por flujo)
#if __has_include("gpu_blit_shaders/gpu_rn_vs2p_fd43f583_spv.h") && __has_include("gpu_blit_shaders/gpu_rn_vs2p_4e6c93ac_spv.h") && \
    __has_include("gpu_blit_shaders/gpu_rn_vs2p_01e5b430_spv.h") && __has_include("gpu_blit_shaders/gpu_rn_vs2p_51962496_spv.h")
#include "gpu_blit_shaders/gpu_rn_vs2p_01e5b430_spv.h"
#include "gpu_blit_shaders/gpu_rn_vs2p_4e6c93ac_spv.h"
#include "gpu_blit_shaders/gpu_rn_vs2p_51962496_spv.h"
#include "gpu_blit_shaders/gpu_rn_vs2p_fd43f583_spv.h"
#define SOMBRAS_PURAS_VS2_SPV 1
#endif

#include <algorithm>
#include <bit>
#include <cstddef>
#include <tuple>
#include <atomic>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <deque>
#include <memory>
#include <mutex>
#include <thread>
#include <unordered_map>
#include <vector>

#if defined(_WIN32)
#include <windows.h>
// (psapi despues de windows.h)
#include <psapi.h>
#endif

#ifndef KYTY_SYSV_ABI
#define KYTY_SYSV_ABI __attribute__((sysv_abi))
#endif

// (12-10zc) PielPuraObtenerSalida desde el hilo del juego: APAGADO por defecto (crash 20261210-100838-930: ObtainBuffer ->
// CreateBuffer -> Buffer::CopyFrom graba en el command buffer del render desde otro hilo). KYTY_SOMBRAS_OBTENER=1 lo enciende.
// (12-10ze) Diferidas al hilo de render (12-10zd): KYTY_SOMBRAS_TARDE=0 las apaga (vuelve a fijar al juego) sin compilar.
static bool SombrasTardeOn() {
	static const bool on = [] { const char* v = std::getenv("KYTY_SOMBRAS_TARDE"); return v == nullptr || v[0] != '0'; }();
	return on;
}
[[maybe_unused]] static bool SombrasObtenerOn() {
	static const bool on = [] { const char* v = std::getenv("KYTY_SOMBRAS_OBTENER"); return v != nullptr && v[0] == '1'; }();
	return on;
}

// (12-11) KYTY_NATIVO_LIMPIO=1 (con =2): las animadas/recientes y las de skinning NO usan Copia propia (CopiaDe) ni
// salidas de fotogramas anteriores: todas van DIFERIDAS y se resuelven en el ancla de la DCB con ObtainBuffer del
// BufferCache (el MISMO VkBuffer que lee el draw del juego, ya escrito por CopyLinear de 0xabe120 [Ghidra 0xa16a20] y por
// el compute de skinning de ESTE fotograma). Si no se resuelve: perdida contada (no se dibuja vieja).
static bool NativoLimpio() {
	static const bool on = [] { const char* v = std::getenv("KYTY_NATIVO_LIMPIO"); return v != nullptr && v[0] == '1'; }();
	return on;
}
static std::atomic<uint64_t> g_limpio_skin {0}, g_limpio_anim {0};
static std::atomic<uint64_t> g_tex_ancla[2][2] {}; // (12-11l) [ruido, recorte][igual, CAMBIADO]
static std::atomic<bool>     g_tex_ancla_dicho {false};
static std::atomic<uint64_t> g_rec_ancla[3] {};
static std::atomic<uint64_t> g_cam_ancla[2] {}; // (12-11o) camara de la cascada releida en el ancla: igual / CAMBIADA // (12-11m) recorte cambiado: misma textura / vista de AHORA puesta / sin vista
static std::atomic<uint64_t> g_filas_ancla[2] {}, g_ps_ancla[2] {}, g_est_cache[2] {};
// (12-11f) KYTY_SOMBRAS_ESTATICA_CACHE (con LIMPIO; 1 por defecto): estaticas con vertices/indices de la cache del emulador
static std::atomic<uint64_t> g_9c5f_al_juego {0}, g_fade_al_juego {0}, g_ilegible_ancla {0}, g_fade_ancla[2] {}, g_rango_ancla[2] {}, g_ib_ancla[2] {};
// (12-11g) true si el fundido del PS esta ENCENDIDO ahora (el juego descarta / trama: el nativo de solo profundidad no vale)
static bool FadeAhora(uint8_t k, uint64_t a, bool& ok);
static bool EstaticaCache() {
	static const bool on = [] { const char* v = std::getenv("KYTY_SOMBRAS_ESTATICA_CACHE"); return NativoLimpio() && (v == nullptr || v[0] != '0'); }();
	return on;
} // (12-11d) filas releidas en el ancla: [0] iguales, [1] CAMBIADAS desde el gancho
// (12-11) KYTY_NATIVO_LIMPIO_AB=1: A/B en la MISMA partida con KYTY_CONVAR_AB (p. ej. "base|KYTY_NATIVO_ON=1"): en las
// ventanas sin KYTY_NATIVO_ON=1 el gancho deja pasar todo (= juego/emulador, como apagado); [convar-ab] + [ab-mem-gpu]
// dan ms del render (media, p99, max), GPU (KYTY_TECHO=1), RAM y VRAM de cada ventana.
static bool AbApagado() {
	static const bool ab = [] { const char* v = std::getenv("KYTY_NATIVO_LIMPIO_AB"); return v != nullptr && v[0] == '1'; }();
	if (!ab || !AbInterruptores::g_ready.load(std::memory_order_acquire)) return false;
	static std::atomic<int>* const slot = AbInterruptores::Slot("KYTY_NATIVO_ON");
	return slot->load(std::memory_order_relaxed) == 0;
}
// (12-11) KYTY_SOMBRAS_VERIFICA=1 (con =2): el juego emite TODO (como DOBLE) y la lista nativa se graba igual en su ancla,
// SIN escribir profundidad: cada draw nativo con prueba GREATER (mas cerca que lo del juego) y sesgo de -2 (tolerancia ~2
// ULP de D32), dentro de una consulta de oclusion PRECISA. Muestras > 0 = el nativo pone sombra donde el juego no (arcos,
// vertices estirados). La imagen sigue siendo la del juego. Resultados leidos sin esperar (WITH_AVAILABILITY).
static bool Verifica() {
	static const bool on = [] { const char* v = std::getenv("KYTY_SOMBRAS_VERIFICA"); return v != nullptr && v[0] == '1'; }();
	return on;
}
namespace Libs::Graphics {
uint64_t AbMemVramBytes(); // vma.cpp
}
static void MuestraMem(uint64_t* ram_mib, uint64_t* vram_mib) {
	*ram_mib = 0, *vram_mib = 0;
#if defined(_WIN32)
	PROCESS_MEMORY_COUNTERS_EX pmc {};
	pmc.cb = sizeof(pmc);
	if (K32GetProcessMemoryInfo(GetCurrentProcess(), reinterpret_cast<PROCESS_MEMORY_COUNTERS*>(&pmc), sizeof(pmc)) != 0)
		*ram_mib = static_cast<uint64_t>(pmc.PrivateUsage) >> 20u;
#endif
	// (gpu-ligera) Primero el asignador del emulador (siempre existe); el de sombras nativas solo si aquel no da dato.
	if (const uint64_t emu = Libs::Graphics::AbMemVramBytes(); emu != 0) {
		*vram_mib = emu >> 20u;
		return;
	}
	if (RnEnvio::g_dev.allocator == nullptr) return;
	const VkPhysicalDeviceMemoryProperties* mp = nullptr;
	vmaGetMemoryProperties(RnEnvio::g_dev.allocator, &mp);
	if (mp == nullptr) return;
	VmaBudget b[VK_MAX_MEMORY_HEAPS] {};
	vmaGetHeapBudgets(RnEnvio::g_dev.allocator, b);
	uint64_t v = 0;
	for (uint32_t h = 0; h < mp->memoryHeapCount; ++h)
		if ((mp->memoryHeaps[h].flags & VK_MEMORY_HEAP_DEVICE_LOCAL_BIT) != 0) v += b[h].usage;
	*vram_mib = v >> 20u;
}

namespace RnSombras {
[[nodiscard]] uint64_t BufferHandle(void* gpu); // (dsSombrasNativas.inc: Buffer::Handle)
}

namespace SombrasPuras {
namespace {

constexpr uint64_t kEb      = 0x900000000ull; // base del eboot 01.007.000
constexpr uint64_t kDibujo  = 0xa13e60;       // FUN_00a13e60
constexpr uint8_t  kPrologo[15] = {0x55, 0x48, 0x89, 0xe5, 0x41, 0x57, 0x41, 0x56, 0x41, 0x54, 0x53, 0x48, 0x83, 0xec, 0x40};
constexpr uint64_t kLista   = 0xab57d0; // FUN_00ab57d0
constexpr uint8_t  kListaCod[32] = {0x55, 0x48, 0x89, 0xe5, 0x41, 0x57, 0x41, 0x56, 0x41, 0x55, 0x41, 0x54, 0x53, 0x48, 0x81, 0xec,
                                    0x28, 0x07, 0x00, 0x00, 0x48, 0x8b, 0x05, 0xd5, 0xca, 0xc1, 0x01, 0x44, 0x89, 0x85, 0xdc, 0xf8};
constexpr size_t   kListaMov = 12;
constexpr uint64_t kCarga    = 0x8b13f0;  // FUN_008b13f0 (obj): != 0 -> no hace falta cargar (0xab57d0)
constexpr uint64_t kRenderer = 0x2f662a8; // _DAT_02f662a8: primer argumento de 0xab57d0 en 0xa13e60
constexpr uint64_t kDatPar0  = 0x27834f0, kDatPar1 = 0x27834f8, kDatK = 0x237e4e4; // (0x911900)

using Original      = void(KYTY_SYSV_ABI*)(int64_t*);
using OriginalLista = uint64_t(KYTY_SYSV_ABI*)(uint64_t, uint64_t, int64_t*, int32_t, int32_t);
using FnCarga       = bool(KYTY_SYSV_ABI*)(uint64_t);
Original      g_original       = nullptr;
OriginalLista g_original_lista = nullptr;
int           g_modo           = 0;
bool          g_doble          = false;
// (12-09m) RESPALDO: algun draw que el juego no emitio no llego a dibujarse en nativo (RnEnvio::g_draws_perdidos). Desde ese
// momento todas las cascadas las dibuja el juego entero (lectura), para que ninguna sombra vuelva a faltar.
std::atomic<bool> g_respaldo {false};
inline bool Respaldo() {
	if (g_respaldo.load(std::memory_order_relaxed)) return true;
	if (RnEnvio::g_draws_perdidos.load(std::memory_order_relaxed) == 0) return false;
	if (!g_respaldo.exchange(true)) {
		std::printf("[sombras-puras] (12-09m) DRAWS PERDIDOS %llu (listas %llu): RESPALDO AUTOMATICO, todas las sombras las dibuja el juego\n",
		            static_cast<unsigned long long>(RnEnvio::g_draws_perdidos.load()),
		            static_cast<unsigned long long>(RnEnvio::g_listas_perdidas.load()));
		std::fflush(stdout);
	}
	return true;
}

// (12-12 lectura-rapida, KYTY_SOMBRAS_LECTURA=1 en vivo) Con t_rapida, la lectura va primero DIRECTA por las paginas del
// juego (Common::GuardedCopy: rep movsb; para en la primera pagina sin acceso), sin la puerta de NativeGuardedAccess ni
// el billete de raiz11. Si alguna pagina no se puede leer (protegida porque la GPU tiene bytes nuevos, o no
// comprometida), se repite ENTERA por NativeGuardedRead: mismo resultado que hoy. Solo para lo que escribe la CPU del
// juego (parametros del PS, rango e indices del draw).
inline thread_local bool     t_rapida = false;
std::atomic<uint64_t>        g_lr_directas {0}, g_lr_lentas {0};
// (12-12 sitios) cada lectura del ancla por sitio: veces, lentas (pagina sin acceso: falta + camino de siempre) y ns
constexpr int                kSitios = 12;
constexpr const char*        kSitioNom[kSitios] = {"otro", "PS g (fundido)", "PS centro/rango/uv", "PS V# [2]+0x10 (inst)", "PS fila+152",
                                                   "PS fila+128/uv", "PS V# [2]+0x10 (LOD)", "PS camara+0x6ac", "PS umbral b2",
                                                   "PS c0 pbase (fila)", "rango/indices", "T#"};
inline thread_local int      t_sitio = 0;
inline thread_local bool     t_ligero = false; // (12-12 ancla2) sin cronometro ni contadores por lectura (solo cuenta las lentas)
inline thread_local uint64_t t_lentas_loc = 0;
inline thread_local bool     t_um_omitir = false; // (12-12 umbral-gpu) PsParams no lee el umbral: deja su direccion
inline thread_local uint64_t t_um_dir = 0, t_um_b2 = 0, t_um_bytes = 0;
inline thread_local uint32_t  t_si_muestra = 0;
std::atomic<uint64_t>        g_um_anota[2] {}; // (12-12 anota-umbral) umbral no leido al anotar: [0] lo relee el ancla, [1] releido al anotar (sin ancla)
std::atomic<uint64_t>        g_si_n[kSitios] {}, g_si_lentas[kSitios] {}, g_si_ns[kSitios] {}, g_si_ns_lentas[kSitios] {};
inline bool LeeBytes(void* out, uint64_t addr, uint64_t n) {
	if (addr == 0) return false;
	if (t_ligero) { // (12-12 ancla2) mismo resultado: directa y, si alguna pagina no se puede leer, la de siempre
		if (t_rapida && Common::GuardedCopy(out, reinterpret_cast<const void*>(addr), n) == 0) return true;
		if (t_rapida) ++t_lentas_loc;
		return Libs::LibKernel::Memory::NativeGuardedRead(out, reinterpret_cast<const void*>(addr), n);
	}
	const int      si = t_sitio;
	// (12-12) cronometro 1 de cada 16 lecturas (x16) salvo en el ancla con lectura rapida: con ~4700 lecturas por ancla
	// en el gancho, dos relojes por lectura eran ya buena parte de lo medido
	const bool     cr = t_rapida || ((++t_si_muestra & 15u) == 0u);
	const uint64_t q0 = cr ? RnEnvio::AhoraNs() : 0;
	bool           ok = true, lenta = false;
	if (t_rapida && Common::GuardedCopy(out, reinterpret_cast<const void*>(addr), n) == 0) {
		g_lr_directas.fetch_add(1, std::memory_order_relaxed);
	} else {
		if (t_rapida) g_lr_lentas.fetch_add(1, std::memory_order_relaxed);
		lenta = t_rapida; // (solo cuenta como lenta la que intento la directa y no pudo; fuera del ancla no se intenta)
		ok    = Libs::LibKernel::Memory::NativeGuardedRead(out, reinterpret_cast<const void*>(addr), n);
	}
	const uint64_t dq = cr ? (RnEnvio::AhoraNs() - q0) * (t_rapida ? 1u : 16u) : 0;
	g_si_n[si].fetch_add(1, std::memory_order_relaxed);
	g_si_ns[si].fetch_add(dq, std::memory_order_relaxed);
	if (lenta) g_si_lentas[si].fetch_add(1, std::memory_order_relaxed), g_si_ns_lentas[si].fetch_add(dq, std::memory_order_relaxed);
	return ok;
}
template <class T>
bool Lee(T& out, uint64_t addr) {
	return LeeBytes(&out, addr, sizeof(T));
}
bool LeeN(void* out, uint64_t addr, uint64_t n) {
	return LeeBytes(out, addr, n);
}
constexpr uint64_t M48 = 0xffffffffffffull;

// ---- contadores por cascada ----
enum Parpadeo : uint32_t { PVieja, PSinSitio, PNP };
enum Motivo : uint32_t { MPiel, MTeselado, MAnimada, MSkinGpu, MReciente, MCarga, MBits, MSinInst, MVs, MPs, MMalla, MVert, MInst, MIndice, MRas, MOtro, MotivosN };
constexpr const char* kMotivo[MotivosN] = {"piel", "teselado", "animada", "skin_gpu", "reciente", "carga", "tabla", "sin_instancia", "VS", "PS", "sin_malla",
                                           "vertices", "instancia", "indices", "rasterizado", "otro"};
struct Cuenta {
	std::atomic<uint64_t> llamadas {0}, entradas {0}, nativos {0}, juego {0}, grab_ns {0}, listas {0}, sin_lista {0},
	    anclas {0}, anclas_mal {0}, sin_destino {0};
	// desglose del tiempo del gancho entero (grab_ns): clasificar (Anotar), emision del juego de las listas 0/1/3
	// (0xab57d0 original), grabado Vulkan, devolver al juego; el resto es el resto de 0xa13e60 (vista, clear, otras listas)
	std::atomic<uint64_t> anot_ns {0}, lista_ns {0}, vk_ns {0}, devolver_ns {0};
	// (cpu-sombras 12-10) de ese tiempo, el que el hilo paso esperando la lectura de vuelta de los bits del XPR de la GPU
	// (0xab6080 -> 0xa1f290, asentado de parpadeo6): Ghidra, 0xa13e60 llama a 0xab6080 dos veces (listas +0 / +4); cada una
	// espera la etiqueta del culling (0x8351b0, ayudando con otros jobs) y lee los bits que la GPU escribio
	std::atomic<uint64_t> espera_gpu_us {0};
	std::atomic<uint64_t> anim_vieja {0}, anim_vieja_nat {0}; // vertices por fotograma NO reescritos este fotograma ni el anterior
	std::atomic<uint64_t> anim_rec {0}, anim_rec_nat {0};     // (12-09b) reescritos por la cola 0xabe120 hace < kMargen fotogramas
	std::atomic<uint64_t> anim_sin_fuente {0};                // (12-09b) recientes sin su entrada 0xb en la cola (o fuera de tope)
	std::atomic<uint64_t> ps_fundido_activo {0}, ps_sin_datos {0}, ps_desconocido {0}, ps_sin_fundido {0};
	std::atomic<uint64_t> indices_rango {0}, indices_vb {0}, indices_cuenta {0}, indices_cero {0}, malla_ib {0}, malla_vb {0};
	std::atomic<uint64_t> parpadeo[4] {}; // (12-09c) posibles parpadeos evitados por motivo (ver kParpadeo) // (12-09b) motivo indices: fuera del IB nativo / V# no alineado
	std::atomic<uint64_t> bit_extra[10] {}; // (motivo tabla: bits de mat+0x3f4 fuera de 0x203)
	std::atomic<uint64_t> motivo[MotivosN] {};
	std::atomic<float>    slope {0}, cte {0};
};
Cuenta g_c[4];
// (12-09j) skin_gpu: desglose de por que una submalla con skinning de GPU va al juego (todas las cascadas, draws acumulados)
enum SkinMot : uint32_t { SkSelloOtro, SkTabla, SkBytes, SkNverts, SkAlinea, SkVieja, SkinMotN };
constexpr const char* kSkinMot[SkinMotN] = {"sello de otro contador", "sin salida en piel-sombras", "salida corta", "menos vertices",
                                            "sin alinear", "salida vieja"};
std::atomic<uint64_t> g_skin_mot[SkinMotN] {};
std::atomic<uint64_t> g_skin_nat_sello_viejo {0}, g_skin_nat_por_tabla {0}; // (nativas: sin dispatch este fotograma / sin bit de mascara)
// (12-10n) SITIO exacto de cada caida animada / skin_gpu que ALTERNA (desde nativo): para ver el motivo en el log
enum ASitio : uint32_t { AsSello, AsVs2, AsSinFuente, AsSinSitio, AsSkin0, AsN = AsSkin0 + SkinMotN };
thread_local uint32_t t_asitio = AsN;
std::atomic<uint64_t> g_alt_sitio[AsN + 1] {};
std::atomic<uint64_t> g_skin_por_sel {0}; // (12-09p) animadas que son submallas de skinning por la seleccion de 0xabbc90
constexpr uint64_t    kPielVentana = 120; // (fotogramas de render: solo acota entradas muy viejas; la validez la da Muere)
// (12-09j) animada: por que FuenteDe no tiene la fuente (todas las cascadas)
std::atomic<uint64_t> g_fu_nunca {0}, g_fu_otro_fot {0}, g_fu_bytes {0};

// ---- clasificacion de programas por direccion del sce::Agc::Shader (cabecera leida una vez por direccion) ----
// (12-09b) PS de fundido por distancia (render-nativo.h ClaseDePs, desensamblados llvm-mc gfx1013): con su interruptor a 0
// el PS no descarta nada (s_cbranch_scc0 / v_cmpx_ne_u32 + s_cbranch_execz al final: exp null sin kill) = solo profundidad.
enum Clase : int8_t { CNo = 0, CMatriz = 1, CCuat = 2, CPsNulo = 3, CPsFObj28 = 4, CPsFObj2C = 5, CPsFTope = 6, CPsFInst = 7, CPsFTope2 = 8 };

// ---- (12-09h) PS de sombra que MUESTREAN (llvm-mc --triple=amdgcn --mcpu=gfx1013 del codigo volcado en los logs
// 20261209-111926-104 / 113849-693, lineas "PS codigo"). Lista del PS = la empaquetada del VS [Ghidra 0x9819d0]: [1] =
// rc[0x17] (bufer de camara de la GPU), [2] = filas de la instancia / malla, [3] = constantes del material (mat+0x4e8), [5] =
// el 6.o bit (S#). Lo que lee cada uno (y como lo replica gpu_rn_sombras_ps.frag):
//  TA  (134 dwords, misma estructura que b8807462, solo cambian 2 desplazamientos): s_load_dword [3]+0x28 ; s_cmp_lg_u32 0 ;
//      s_cbranch_scc0 75 (a 0: solo el recorte). Fundido: rel = attr0.x lo/hi, attr0.y lo (+ camara 0x2d0/0x2d4/0x2d8),
//      centro [3]+0x10/0x14/0x18, lo/hi [3]+0x2c/0x30 (v_sub_sdwa ; v_rcp), uvf = [3]+0x3c * uv + camara[0x300] * [3]+0x40,
//      ruido image_sample(T# [1]+0xa00, S# [5]+0xb0).x ; v_cmp_gt ruido, t -> descarta. Recorte: uv = attr0.y hi, attr0.z lo ;
//      a = image_sample(T# [3]+tex, S# [5]+0x170, uv).x ; v_cmp_ge [3]+umbral, a -> descarta.
//      b8807462 0x280/0x54, 91cb6489 0x260/0x54, df28393c 0x180/0x64, 0e7b26b5 0x1c0/0x54, e31decc3 0x1c0/0x64,
//      90c6d0d1 0x210/0x54, 4fb5b63d 0x260/0x5c, 66c88302 0x190/0x68.
//  TAm 4161e213 (137): TA con T# [3]+0x2c0 y v_mul_f32 0.5, [3]+0x5c ; v_cmp_le a, eso (= v_cmp_ge 0.5*umbral, a).
//  TS  (49): solo recorte, uv = attr0.x: 8e5cee2c 0x50/0x24, 81857665 0x90/0x18, 1ee6d470 0x40/0x14, 1082e110 0xa0/0x24
//      (render-nativo.h); TSg ead6f248 (44) 0x40/0x10 v_cmp_gt (estricto).
//  TL  3d203392 (73) / 9697a2ad (79): solo tramado de LOD: instancia attr1.x, filas V# [2]+0x10 (+0, +16, +32: e =
//      sqrt((x0^2 + x1^2) + x2^2)), umbral V# [2]+0x20 elemento de la instancia, dword camara[0x6ac] (v_lshlrev 2 ; offen),
//      ruido(T# [1]+0xa00, S# [5]+0xb0) en ((e*u)*2, (e*v)*2) con uv = attr0.y ; v_cmp_ge ruido, umbral -> descarta.
//  TLA 18cd27fb (87): TL + recorte [3]+0x40 / [3]+0x14 (S# [5]+0x170) combinados: v_cmp_lt ruido, umbral_lod ; v_cndmask
//      a2 = vcc ? a : 0 ; v_cmp_ge [3]+0x14, a2 -> descarta.
// Lo que exporta cada VS conocido en param0 (render-nativo.h LayDeVs): e4c165dc / 616745d3 = rel y UV (TA, TAm), 256bc396 /
// 801ac7ec = (instancia, UV) (TL, TLA), 6eae0a36 / bdce6da3 = UV (TS). Otro par: al juego (motivo PS, "par VS/PS").
// No van (su VS no es ninguno de estos: attr0.z/.w + attr1): bb2e200a / 3ceb3e22 / 5595b3bc (153-154), bf67d4b0 / bb5cc62f
// (156), 70b66f5b / a749e7ae / 572e972a (168), 8b353840 (136): esperan las variantes de VS (lineas "VS codigo").
// (12-09k) TAi = 8b353840aabdbc0b (136, llvm-mc gfx1013 del "PS codigo" del log 20261209-130829-348): fundido por INSTANCIA +
// recorte. inst = attr1.x (flat); buffer_load_dword [2]+0x10 V#, +152 ; v_cmpx_ne_u32 0 (a 0: sin fundido, solo recorte).
// Fundido: rel = attr0.y lo/hi, attr0.z lo (+ camara 0x2d0/0x2d4/0x2d8); lo/hi = +128/+132, centro +136/+140/+144 de la
// fila (dwordx4 +128 y dword +144); uvf = [3]+0x28 * uv + camara[0x300] * [3]+0x2c (v_mul_f32_sdwa ; v_mad / v_mac) con
// uv = (attr0.z hi, attr0.w lo); ruido image_sample(T# [1]+0xa00, S# [5]+0xb0).x ; v_cmp_gt ruido, t -> descarta. Recorte:
// a = image_sample(T# [3]+0x140, S# [5]+0x170, uv).x ; v_cmp_ge [3]+0x34, a -> descarta. = TA con los datos del fundido
// en la fila de la instancia (como 8db9a746): gpu_rn_sombras_ps.frag bits 1 y 4, sin cambios.
// LIRelUv: param0 = (instancia, pk(rel x, rel y), pk(rel z, u), pk(v, u2.x)) (+ param1 = pk(u2.y, 0)) de 4898d9a2e7a51604
// (llvm-mc del log 130829: v_subrev camara 0x2d0/0x2d4/0x2d8, UV buffer_load_format_xy de lista[0]+0x40). El PS mapea por
// semantica (AgcCreateInterpolantMapping): attr0.yzw y attr1.x (la instancia, flat) salen los dos de param0.
enum LayVs : uint8_t { LNada = 0, LRelUv = 1, LIdxUv = 2, LUv = 3, LIRelUv = 4 };
// (12-10) TAiL: fundido por instancia (TAi) + tramado de LOD (TL), sin alfa; `umbral` = desplazamiento de la UV del
// fundido en [3] (+0x28 / +0x2c). TAL: fundido por objeto (TA) + tramado de LOD, sin alfa. [ISA llvm-mc gfx1013 de los
// .csdr: bb2e200a / 3ceb3e22 / 5595b3bc (orden LOD primero, mismo resultado: OR de los dos descartes), bf67d4b0]
// (12-10m) TF: SOLO el fundido por objeto (c490792e / 7273dd4b / a6f0b136 / 7b39ef45, 118 dwords) con el interruptor
// ENCENDIDO (antes "fundido activo" -> al juego, 0.8 por pase en c0 y c1 y 71 alternancias): el bloque 1 de TA sin recorte,
// mismo VS (LRelUv) que render-nativo.h PsFundidoObjeto. TALA: fundido por objeto (TA) + tramado de LOD y recorte
// COMBINADOS (TLA, bit 16), layout de instancia (attr0.y/.z/.w + attr1.x): 70b66f5b / 572e972a / a749e7ae (168, llvm-mc
// gfx1013 del "PS codigo" del log 20261210-070015-658: interruptor [3]+0x28, centro +0x10, lo/hi +0x2c, s/o +0x3c,
// ruido [1]+0xa00 / [5]+0xb0; luego attr1.x, filas [2]+0x10, umbral [2]+0x20 por camara[0x6ac], T# [3]+0x280 / 0x1c0 /
// 0x210, S# [5]+0x170, v_cmp_lt ruido, umbral ; v_cndmask ; v_cmp_ge [3]+0x54, a2). TAiLA: lo mismo con el fundido por
// INSTANCIA (TAi: +152 de la fila, v_cmpx_ne_u32) y la UV del fundido en [3]+0x28: 1268716f (164, T# [3]+0x140, [3]+0x34).
enum TipoTex : uint8_t { TA, TAm, TS, TSg, TL, TLA, TAi, TAiL, TAL, TF, TALA, TAiLA };
struct PsTex {
	uint64_t    h;
	uint32_t    dw;
	TipoTex     tipo;
	uint16_t    tex, umbral;
	const char* nombre;
	// (12-10f) fundido por objeto (TA / TAm / TAL): interruptor, lo/hi y desplazamiento de la UV en [3] (centro siempre +0x10)
	uint16_t og = 0x28, orango = 0x2c, ouv = 0x3c;
};
constexpr PsTex kPsTex[] = {
    {0xb88074623c07e164ull, 134, TA, 0x280, 0x54, "b8807462"}, {0x91cb6489222a7504ull, 134, TA, 0x260, 0x54, "91cb6489"},
    {0xdf28393c0f2dee25ull, 134, TA, 0x180, 0x64, "df28393c"}, {0x0e7b26b54e5f59f5ull, 134, TA, 0x1c0, 0x54, "0e7b26b5"},
    {0xe31decc35c889fe5ull, 134, TA, 0x1c0, 0x64, "e31decc3"}, {0x90c6d0d10ce36ff4ull, 134, TA, 0x210, 0x54, "90c6d0d1"},
    {0x4fb5b63da2f19bfcull, 134, TA, 0x260, 0x5c, "4fb5b63d"}, {0x66c883024a4abe91ull, 134, TA, 0x190, 0x68, "66c88302"},
    {0x4161e213be7a0cd2ull, 137, TAm, 0x2c0, 0x5c, "4161e213"}, {0x8e5cee2c8510450full, 49, TS, 0x50, 0x24, "8e5cee2c"},
    {0x81857665af3942b3ull, 49, TS, 0x90, 0x18, "81857665"},   {0x1ee6d4706d3426cfull, 49, TS, 0x40, 0x14, "1ee6d470"},
    {0x1082e1105cacffbfull, 49, TS, 0xa0, 0x24, "1082e110"},   {0xead6f2482701774cull, 44, TSg, 0x40, 0x10, "ead6f248"},
    {0x3d2033921df47dc2ull, 73, TL, 0, 0, "3d203392"},         {0x9697a2ad0e9761beull, 79, TL, 0, 0, "9697a2ad"},
    {0x18cd27fb87462cf1ull, 87, TLA, 0x40, 0x14, "18cd27fb"}, {0x8b353840aabdbc0bull, 136, TAi, 0x140, 0x34, "8b353840"},
    {0xbb2e200a70a8bb34ull, 153, TAiL, 0, 0x28, "bb2e200a"}, {0x3ceb3e22e196de60ull, 153, TAiL, 0, 0x2c, "3ceb3e22"},
    {0x5595b3bc28256940ull, 154, TAiL, 0, 0x2c, "5595b3bc"}, {0xbf67d4b0dccdde7aull, 156, TAL, 0, 0, "bf67d4b0"},
    // (12-10f) PS desconocidos mas vistos del log 20261210-054430-611 (aa8408a0 34917, 4129b836 9244 draws): llvm-mc gfx1013
    // de su "PS codigo" = 4161e213 (TAm) instruccion por instruccion; solo cambian 5 desplazamientos de [3] (s[12:13]):
    // interruptor, UV del fundido (dwordx2), lo/hi (dwordx2), T# del recorte (dwordx8) y umbral. Centro +0x10/+0x18 igual.
    {0xaa8408a0028232a9ull, 137, TAm, 0x310, 0xa0, "aa8408a0", 0x30, 0x34, 0x44},
    {0x4129b8361ac486cdull, 137, TAm, 0x330, 0xc0, "4129b836", 0x40, 0x44, 0x60},
    // (12-10m) ver TF / TALA / TAiLA arriba. bb5cc62f (156) = bf67d4b0 (TAL) con interruptor [3]+0x2c, lo/hi +0x30, s/o +0x40.
    {0xc490792e53f3dbacull, 118, TF, 0, 0, "c490792e"}, {0x7273dd4b0a1a7aacull, 118, TF, 0, 0, "7273dd4b"},
    {0xa6f0b1369dcd5a88ull, 118, TF, 0, 0, "a6f0b136", 0x2c, 0x30, 0x40}, {0x7b39ef45baff6cf8ull, 118, TF, 0, 0, "7b39ef45", 0x2c, 0x34, 0x44},
    {0x70b66f5b0f295363ull, 168, TALA, 0x280, 0x54, "70b66f5b"}, {0x572e972a592e866eull, 168, TALA, 0x1c0, 0x54, "572e972a"},
    {0xa749e7ae7f7735f3ull, 168, TALA, 0x210, 0x54, "a749e7ae"}, {0x1268716f49cff6abull, 164, TAiLA, 0x140, 0x34, "1268716f"},
    {0xbb5cc62fbe696e1eull, 156, TAL, 0, 0, "bb5cc62f", 0x2c, 0x30, 0x40}};
constexpr uint32_t kPsTexN = sizeof(kPsTex) / sizeof(kPsTex[0]);
int TexDe(uint64_t h, uint32_t dw) {
	for (uint32_t i = 0; i < kPsTexN; ++i)
		if (kPsTex[i].h == h && kPsTex[i].dw == dw) return static_cast<int>(i);
	return -1;
}
LayVs LayDe(uint64_t vh) {
	switch (vh) {
		case 0xe4c165dcd83b4abcull:
		case 0x616745d3501f6db6ull:
		case 0x0e82b5e2d42d908bull: return LRelUv; // (12-09k: 0e82b5e2 param0 = pk(rel x,y), pk(rel z, u), pk(v, u2.x), pk(u2.y, 0), UV +0x40)
		case 0x4898d9a2e7a51604ull: return LIRelUv;
		case 0x256bc396593a5d4dull:
		case 0x801ac7ec765c979aull:
		case 0xb25135658f777dccull: return LIdxUv; // (12-09k: b2513565 param0 = (instancia, pk(UV +0x40), pk(UV +0x50)))
		case 0x6eae0a36b904060bull:
		case 0xbdce6da36e0d4c87ull: return LUv;
		default: return LNada; // (12-09h) variantes de VS: aqui su export cuando haya su codigo ("VS codigo" del log)
	}
}
LayVs LayDeTipo(TipoTex t) { return t == TA || t == TAm || t == TF ? LRelUv : t == TAi || t == TAiL || t == TAL || t == TALA || t == TAiLA ? LIRelUv : t == TL || t == TLA ? LIdxUv : LUv; }
// (12-10f) e4c165dcd83b4abc con los PS de instancia (TAi / TAiL / TAL): su ISA real (pbr/20c30948/_ps5/
// bundledshaders_275440366.csdr, dword 82, 93 dwords, llvm-mc gfx1013) termina en `exp param0 v17, v1, v0, v2` con
// v17 = (s10 & 0xffff) + instance_id (v_add_nc_u32_sdwa, el mismo indice de las filas de lista[2]+0x10), v1 = pk(rel x,
// rel y), v0 = pk(rel z, u), v2 = pk(v, 0): el param0 de LIRelUv. El mapeo de interpolantes real del log
// 20261210-054430-611 (12-10e) da attr0 <- param0 y attr1 (flat) <- param0: attr1.x = v17 = la instancia de las filas
// del VS (0 aqui, como la posicion), attr0.y/.z/.w = rel y UV. Es lo que replica la rama TAi/TAiL/TAL. (Los TA leen
// attr0.x como rel: con ellos se queda como estaba.)
bool ParCompatible(uint64_t vh, TipoTex t) {
	const LayVs l = LayDe(vh);
	if (l == LayDeTipo(t)) return true;
	return vh == 0xe4c165dcd83b4abcull && LayDeTipo(t) == LIRelUv;
}
// Contadores globales (12-09h): NATIVOS por clase de PS (0 nulo / fundido apagado, 1 .. kPsTexN los que muestrean) y fallos.
std::atomic<uint64_t> g_nat_clase[1 + kPsTexN] {};
std::atomic<uint64_t> g_tex_fallo[SombrasTex::FallosN] {};
std::atomic<uint64_t> g_tex_par {0}, g_tex_datos {0}, g_tex_uv {0}, g_tex_lod_sin {0}; // (par VS/PS, datos, UV, LOD > 1)
// (12-09o) "par VS/PS distinto" en detalle: {VS, PS, via} -> draws (via 0: VS2 traducido + PS que muestrea; 1: VS conocido
// cuyo param0 no es el que lee el PS). Al log, para hacer la variante de VS que falte o el enlace por semantica.
struct ParDet {
	std::atomic<uint64_t> k {0}, vh {0}, ph {0}, n {0};
	std::atomic<uint32_t> via {0};
};
ParDet g_pardet[32];
std::atomic<uint64_t> g_pardet_fuera {0};
void NotaPar(uint64_t vh, uint64_t ph, uint32_t via) {
	const uint64_t k = (vh ^ (ph * 0x9E3779B97F4A7C15ull) ^ via) | 1ull;
	for (ParDet& p: g_pardet) {
		uint64_t cur = p.k.load(std::memory_order_acquire);
		if (cur == 0) {
			uint64_t z = 0;
			if (p.k.compare_exchange_strong(z, k)) {
				p.vh.store(vh, std::memory_order_relaxed), p.ph.store(ph, std::memory_order_relaxed);
				p.via.store(via, std::memory_order_relaxed);
				cur = k;
			} else cur = z;
		}
		if (cur == k) {
			p.n.fetch_add(1, std::memory_order_relaxed);
			return;
		}
	}
	g_pardet_fuera.fetch_add(1, std::memory_order_relaxed);
}
bool ProgramHash(uint64_t addr, uint64_t& hash, uint32_t& dw) { // (FNV-1a hasta s_endpgm, como render-nativo.h)
	hash = 0xcbf29ce484222325ull;
	dw   = 0;
	uint32_t buf[256];
	uint32_t base = 0, have = 0;
	for (uint32_t k = 0; k < 2048u; ++k) {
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
// VS desconocidos (motivo "VS"): {FNV, dwords} -> draws, para la linea del log (buscar el .csdr / E:\\dsdump)
struct VsDesc {
	std::atomic<uint64_t> h {0};
	std::atomic<uint32_t> dw {0};
	std::atomic<uint64_t> n {0};
};
VsDesc g_vsd[16];
VsDesc g_psd[16]; // (12-09b) PS desconocidos (motivo PS): {FNV, dwords} -> draws
// (12-09e) Codigo de cada PS desconocido, copiado UNA vez de la RAM del juego al verlo (el hash del volcado E:\dsdump es el
// XXH3 del emulador, no este FNV: no casan). Se escribe al log una vez por hash para desensamblarlo (llvm-mc gfx1013).
struct PsCod {
	uint32_t              w[1024] {}; // (12-09g: 1024 para los VS de hasta ~613 dwords)
	std::atomic<uint32_t> listo {0}; // 0 vacio, 1 copiando, 2 listo, 3 escrito al log
};
PsCod g_psc[16];
PsCod g_vsc[16]; // (12-09g) lo mismo para los VS desconocidos: sin su codigo no hay variante que hacer
void NotaDesc(VsDesc* t, uint64_t h, uint32_t dw, uint64_t code = 0) {
	for (VsDesc* p = t; p != t + 16; ++p) {
		uint64_t cur = p->h.load(std::memory_order_relaxed);
		if (cur == 0 && p->h.compare_exchange_strong(cur, h)) {
			p->dw.store(dw, std::memory_order_relaxed), cur = h;
			if (code != 0 && dw != 0 && dw <= 1024u) {
				PsCod& c = (t == g_psd ? g_psc : g_vsc)[p - t];
				uint32_t z = 0;
				if (c.listo.compare_exchange_strong(z, 1u)) c.listo.store(LeeN(c.w, code, 4ull * dw) ? 2u : 0u, std::memory_order_release);
			}
		}
		if (cur == h) {
			p->n.fetch_add(1, std::memory_order_relaxed);
			return;
		}
	}
}
void NotaVsDesc(uint64_t h, uint32_t dw, uint64_t code) { NotaDesc(g_vsd, h, dw, code); }
void NotaPsDesc(uint64_t h, uint32_t dw, uint64_t code) { NotaDesc(g_psd, h, dw, code); }
Clase ClaseDe(uint64_t shader, bool ps, uint64_t* hash_out = nullptr, uint32_t* dw_out = nullptr, uint64_t* code_out = nullptr) {
	if (shader == 0) return ps ? CPsNulo : CNo;
	constexpr uint32_t N = 512;
	thread_local uint64_t vistos[N] {};
	thread_local int8_t   res[N] {};
	thread_local uint64_t hs[N] {};
	thread_local uint32_t dws[N] {};
	thread_local uint64_t cds[N] {};
	const uint32_t i = (static_cast<uint32_t>(((shader >> 4u) * 0x9E3779B1u) % (N / 2)) << 1u) | (ps ? 1u : 0u);
	if (vistos[i] == shader) {
		if (hash_out != nullptr) *hash_out = hs[i], *dw_out = dws[i];
		if (code_out != nullptr) *code_out = cds[i];
		return static_cast<Clase>(res[i]);
	}
	Clase    r = CNo;
	uint32_t cab[2] {};
	uint64_t code = 0, h = 0;
	uint32_t dw = 0;
	// [Ghidra 0xa84de0 -> 0x914200] la ranura del material (mat+0x78+rc[0x27]*0x38, [0] VS / [4] PS) NO es el
	// sce::Agc::Shader: 0x914200 recibe esa ranura y pasa *ranura a 0x1d108a0 (ctx+0x1d0 = *ranura). Se lee una vez mas.
	// (si la ranura ya apuntara a la cabecera "1234", se usa tal cual)
	uint64_t sh = 0;
	if (!Lee(cab, shader) || cab[0] != 0x34333231u) {
		if (!Lee(sh, shader)) sh = 0;
		sh &= M48;
	} else {
		sh = shader;
	}
	// cabecera Agc: "1234", version 0x18; codigo en +0x10 (graphics/shader/shader.h Shader)
	if (Lee(cab, sh) && cab[0] == 0x34333231u && cab[1] == 0x18u && Lee(code, sh + 0x10) && ProgramHash(code & M48, h, dw)) {
		if (!ps) {
			// (render-nativo.h ShadowVsInst / ShadowVsQuat: la misma posicion que gpu_rn_sombras.vert)
			static constexpr struct { uint64_t h; uint32_t dw; } kMat[] = {
			    {0xe4c165dcd83b4abcull, 93}, {0x616745d3501f6db6ull, 95}, {0x9c5f1fe2d67ef309ull, 75},
			    {0x256bc396593a5d4dull, 83}, {0x6eae0a36b904060bull, 82}, {0x801ac7ec765c979aull, 91},
			    // (12-09j) variantes de los "VS codigo" del log 20261209-130829-348 (llvm-mc gfx1013): misma posicion que
			    // gpu_rn_sombras.vert operacion por operacion (instancia (s10 & 0xffff) + instance_id en el V# de lista[2]+0x10,
			    // filas +0/+16/+32, posicion lista[0]+0x10 xyz; mundo ((w + z*c) + y*b) + x*a; camara +0xc0 y +0x1c0 con v_mad/
			    // v_mac sin fusionar). Solo cambia lo que exportan en param0/param1 (UV de +0x40/+0x50), que el PS nulo o de
			    // fundido apagado no lee; con un PS que muestrea, LayDe = LNada -> al juego por "par VS/PS".
			    {0x0e82b5e2d42d908bull, 98}, {0x4898d9a2e7a51604ull, 100}, {0xb25135658f777dccull, 88}};
			for (const auto& k: kMat)
				if (h == k.h && dw == k.dw) r = CMatriz;
			if (h == 0xbdce6da36e0d4c87ull && dw == 142) r = CCuat;
		} else if (h == 0x8c3e2137be9ee141ull && dw == 3) {
			r = CPsNulo; // (PS que no descarta: solo profundidad)
		} else if ((h == 0xc490792e53f3dbacull || h == 0x7273dd4b0a1a7aacull) && dw == 118) {
			// (fundido por OBJETO: interruptor (lista PS)[3]+0x28). (12-09g) 7273dd4b (log 20261209-113849-693, llvm-mc gfx1013):
			// dw 9 s_cmp_lg_u32 0, [3]+0x28 ; dw 10 s_cbranch_scc0 103 -> dw 114 s_mov_b64 exec, s[14:15] (exec de entrada) ;
			// exp null ... done vm: con el interruptor a 0 no mata nada = solo profundidad, como c490792e.
			r = CPsFObj28;
		} else if ((h == 0xa6f0b1369dcd5a88ull && dw == 118) || (h == 0x7b39ef45baff6cf8ull && dw == 118)) {
			r = CPsFObj2C; // (a6f0b136 / 7b39ef45: interruptor [3]+0x2c)
		} else if (h == 0x35152e90bfc69c06ull && dw == 130) {
			r = CPsFTope; // (interruptor [3]+0x28 y ademas mata TODO el draw si [3]+0x54 >= 1.0)
		} else if (h == 0xf9d6f59c2700e099ull && dw == 130) {
			// (12-09g) f9d6f59c (llvm-mc gfx1013): interruptor [3]+0x28 (dw 9/10: a 0 salta a dw 114) y ahi s_load_dword
			// [3]+0x5c ; v_cmp_ge_f32 vcc, x, 2.0 ; s_andn2 exec -> mata TODO el draw si [3]+0x5c >= 2.0; si no, exp null sin matar.
			r = CPsFTope2;
		} else if ((h == 0x8db9a74651efd128ull || h == 0xf792fc4fcf3ba99cull) && dw == 121) {
			r = CPsFInst; // (fundido por INSTANCIA: dword +152 del elemento de (lista PS)[2]+0x10)
		}
	}
	vistos[i] = shader, res[i] = r, hs[i] = h, dws[i] = dw, cds[i] = code & M48;
	if (hash_out != nullptr) *hash_out = h, *dw_out = dw;
	if (code_out != nullptr) *code_out = code & M48;
	return r;
}

// (12-10e) MAPEO DE INTERPOLANTES REAL de un par VS/PS (para attr1.x de e4c165dc + PS de instancia): las semanticas
// (sce::Agc::Shader +0x30 entradas / +0x38 salidas, +0x50 / +0x56 cuantas; ShaderSemantic de 32 bits) leidas de la
// cabecera "1234" que usa el juego, y por cada entrada del PS lo que hace AgcCreateInterpolantMapping2: la salida del VS
// con la misma semantica (hardware_mapping = paramN) o, sin ella, DEFAULT_VAL (bits 28..29: 0 = (0,0,0,0), 1 =
// (0,0,0,1), 2 = (1,1,1,0), 3 = (1,1,1,1)). Una vez por par, al log. Solo lecturas.
uint64_t CabeceraAgc(uint64_t shader) {
	uint32_t cab[2] {};
	uint64_t sh = 0;
	if (shader == 0) return 0;
	if (!Lee(cab, shader) || cab[0] != 0x34333231u) {
		if (!Lee(sh, shader)) return 0;
		sh &= M48;
	} else sh = shader;
	return Lee(cab, sh) && cab[0] == 0x34333231u && cab[1] == 0x18u ? sh : 0;
}
std::atomic<uint64_t> g_sem_vistos[32] {};
void NotaSemanticas(uint64_t vs, uint64_t ps, uint64_t vh, uint64_t ph) {
	const uint64_t k = (vh ^ (ph * 0x9E3779B97F4A7C15ull)) | 1ull;
	bool nuevo = false;
	for (auto& v: g_sem_vistos) {
		uint64_t cur = v.load(std::memory_order_acquire);
		if (cur == k) return;
		if (cur == 0) {
			if (v.compare_exchange_strong(cur, k)) {
				nuevo = true;
				break;
			}
			if (cur == k) return;
		}
	}
	if (!nuevo) return;
	const uint64_t sv = CabeceraAgc(vs), sp = CabeceraAgc(ps);
	uint64_t       pin = 0, vout = 0;
	uint32_t       nin = 0;
	uint16_t       nout = 0;
	if (sv == 0 || sp == 0 || !Lee(pin, sp + 0x30) || !Lee(nin, sp + 0x50) || !Lee(vout, sv + 0x38) || !Lee(nout, sv + 0x56)) {
		std::printf("[sombras-puras] (12-10e) semanticas VS %016llx PS %016llx: cabecera no legible\n", static_cast<unsigned long long>(vh),
		            static_cast<unsigned long long>(ph));
		return;
	}
	uint32_t pw[32] {}, vw[32] {};
	nin = std::min<uint32_t>(nin, 32u), nout = static_cast<uint16_t>(std::min<uint32_t>(nout, 32u));
	if ((nin != 0 && !LeeN(pw, pin & M48, nin * 4u)) || (nout != 0 && !LeeN(vw, vout & M48, nout * 4u))) return;
	char     b[1536];
	size_t   a = 0;
	a += static_cast<size_t>(std::snprintf(b + a, sizeof(b) - a, "VS salidas %u:", nout));
	for (uint32_t j = 0; j < nout && a < sizeof(b) - 64; ++j)
		a += static_cast<size_t>(std::snprintf(b + a, sizeof(b) - a, " [%u sem %u param%u n%u w%08x]", j, vw[j] & 0xffu, (vw[j] >> 8u) & 0xffu,
		                                       (vw[j] >> 16u) & 0xfu, vw[j]));
	a += static_cast<size_t>(std::snprintf(b + a, sizeof(b) - a, " | PS entradas %u:", nin));
	for (uint32_t i = 0; i < nin && a < sizeof(b) - 96; ++i) {
		int m = -1;
		for (uint32_t j = 0; j < nout; ++j)
			if ((vw[j] & 0xffu) == (pw[i] & 0xffu)) {
				m = static_cast<int>(j);
				break;
			}
		if (m >= 0)
			a += static_cast<size_t>(std::snprintf(b + a, sizeof(b) - a, " [attr%u sem %u n%u flat %u f16 %u w%08x <- VS param%u]", i, pw[i] & 0xffu,
			                                       (pw[i] >> 16u) & 0xfu, (pw[i] >> 22u) & 1u, (pw[i] >> 20u) & 3u, pw[i], (vw[m] >> 8u) & 0xffu));
		else
			a += static_cast<size_t>(std::snprintf(b + a, sizeof(b) - a, " [attr%u sem %u n%u flat %u f16 %u w%08x <- SIN SALIDA: DEFAULT_VAL %u]", i,
			                                       pw[i] & 0xffu, (pw[i] >> 16u) & 0xfu, (pw[i] >> 22u) & 1u, (pw[i] >> 20u) & 3u, pw[i],
			                                       (pw[i] >> 28u) & 3u));
	}
	std::printf("[sombras-puras] (12-10e) mapeo de interpolantes real VS %016llx PS %016llx: %s\n", static_cast<unsigned long long>(vh),
	            static_cast<unsigned long long>(ph), b);
}

float HalfAFloat(uint32_t w) {
	const uint32_t hh = w & 0xffffu, sg = (hh & 0x8000u) << 16u, e = (hh >> 10u) & 0x1fu, m = hh & 0x3ffu;
	uint32_t       b = 0;
	if (e == 0) {
		if (m == 0) b = sg;
		else {
			float f = static_cast<float>(m) * (1.0f / 16777216.0f);
			std::memcpy(&b, &f, 4);
			b |= sg;
		}
	} else if (e == 31) b = sg | 0x7f800000u | (m << 13u);
	else b = sg | ((e + 112u) << 23u) | (m << 13u);
	float f;
	std::memcpy(&f, &b, 4);
	return f;
}

// ---- Vulkan propio: pipeline de gpu_rn_sombras.vert (mismo estado que DsNatInit), creado una vez en el hilo del juego ----
struct Vk {
	std::mutex            mx;
	bool                  hecho = false;
	VkPipelineLayout      layout = VK_NULL_HANDLE;
	VkDescriptorSetLayout set    = VK_NULL_HANDLE;
	VkPipeline            pipe   = VK_NULL_HANDLE;
	// (12-09h) PS que muestrean: gpu_rn_sombras_uv.vert + gpu_rn_sombras_ps.frag; UBO de camara (VS+FS) + ruido + alfa
	// (combined image sampler, empujados), 112 B de empuje (VS+FS); UV en el enlace 1 con su formato (uno por pipeline:
	// R16G16 SFLOAT / UNORM / SNORM, R32G32 SFLOAT) y su paso dinamico (vkCmdBindVertexBuffers2).
	VkPipelineLayout      layout_t = VK_NULL_HANDLE;
	VkDescriptorSetLayout set_t    = VK_NULL_HANDLE;
	VkPipeline            pipe_t[4] {};
	// (12-09k) VS2: camara (0) + UBO por draw (3) + un SSBO por flujo (4..4+MaxV-1), solo VS; un pipeline por programa
	VkPipelineLayout      layout_v2 = VK_NULL_HANDLE;
	VkDescriptorSetLayout set_v2    = VK_NULL_HANDLE;
	VkPipeline            pipe_v2[RnVs2::ProgsN] {};
	// (12-12 F1 GPU-driven) gpu_rn_sombras_gd.vert: mismo estado que pipe, sin entrada de vertices; empuje = 8 B (direccion
	// de los registros de la lista)
	VkPipelineLayout      layout_gd = VK_NULL_HANDLE;
	VkPipeline            pipe_gd   = VK_NULL_HANDLE;
	// (12-12 F1b) los PS de recorte por direccion: gd_uv.vert (UV por formato, constante 1) + gd_ps.frag; set_t; empuje 8 B
	VkPipelineLayout      layout_gdt = VK_NULL_HANDLE;
	VkPipeline            pipe_gdt[4] {};
};
Vk g_vk;
// (formato del V# de la UV -> pipeline; como UvFormato de rn-sombras.cpp: DST_SEL x = X, y = Y) -1: no se sabe
int UvPipe(uint32_t word3, uint32_t& bytes) {
	if ((word3 & 0x3fu) != (4u | 5u << 3u)) return -1;
	switch ((word3 >> 12u) & 0x7fu) {
		case 29: bytes = 4; return 0;  // 16_16 Float
		case 71: bytes = 8; return 0;  // 16_16_16_16 Float (x, y)
		case 23: bytes = 4; return 1;  // 16_16 UNorm
		case 24: bytes = 4; return 2;  // 16_16 SNorm
		case 64: bytes = 8; return 3;  // 32_32 Float
		case 74: bytes = 12; return 3; // 32_32_32 Float (x, y)
		case 77: bytes = 16; return 3; // 32_32_32_32 Float (x, y)
		default: return -1;
	}
}
constexpr VkFormat kUvFmt[4] = {VK_FORMAT_R16G16_SFLOAT, VK_FORMAT_R16G16_UNORM, VK_FORMAT_R16G16_SNORM, VK_FORMAT_R32G32_SFLOAT};

// (12-12 zclip-9c5f, KYTY_SOMBRAS_9C5F=1) Cada pipeline propio tiene su gemelo SIN recorte en Z (depthClipEnable =
// VK_FALSE por VK_EXT_depth_clip_enable, depthClampEnable = VK_FALSE): lo mismo que hace el emulador cuando el draw de la
// cascada trae PA_CL_CLIP_CNTL ZCLIP_NEAR/FAR_DISABLE (pipelineCache.cpp: depth_clip_enable = IsZClipEnabled();
// shaders.cpp: clip_ext.depthClipEnable). El nativo creaba SIEMPRE con recorte (sin la estructura = recorte encendido):
// objetos enteros fuera del near/far de la cascada desaparecian en el nativo y el emulador los dibujaba (aplastados).
// Sin la variable no se crea nada y todo queda igual que antes. Tabla base -> gemelo (solo se escribe dentro de IniciarVk
// con g_vk.mx; se lee despues de g_vk.hecho).
struct ParNc {
	VkPipeline base = VK_NULL_HANDLE, nc = VK_NULL_HANDLE;
};
constexpr uint32_t kParNcMax = 32;
ParNc              g_par_nc[kParNcMax] {};
std::atomic<uint32_t> g_par_nc_n {0};
std::atomic<uint64_t> g_nc_listas[4] {}, g_nc_sin_gemelo {0}; // (listas grabadas sin recorte Z por cascada; binds sin gemelo)
VkResult CreaPipe(VkDevice dev, const VkGraphicsPipelineCreateInfo& ci, VkPipeline* out) {
	const auto&    D = RnEnvio::D();
	const VkResult r = D.vkCreateGraphicsPipelines(dev, VK_NULL_HANDLE, 1, &ci, nullptr, out);
	if (r != VK_SUCCESS || !SombrasPurasSesgo::On() || ci.pRasterizationState == nullptr) return r;
	const uint32_t n = g_par_nc_n.load(std::memory_order_relaxed);
	if (n >= kParNcMax) return r;
	VkPipelineRasterizationDepthClipStateCreateInfoEXT clip {VK_STRUCTURE_TYPE_PIPELINE_RASTERIZATION_DEPTH_CLIP_STATE_CREATE_INFO_EXT};
	clip.depthClipEnable                       = VK_FALSE;
	VkPipelineRasterizationStateCreateInfo rs = *ci.pRasterizationState;
	clip.pNext                                 = rs.pNext;
	rs.pNext                                   = &clip;
	VkGraphicsPipelineCreateInfo c2            = ci;
	c2.pRasterizationState                     = &rs;
	VkPipeline nc                              = VK_NULL_HANDLE;
	if (D.vkCreateGraphicsPipelines(dev, VK_NULL_HANDLE, 1, &c2, nullptr, &nc) == VK_SUCCESS && nc != VK_NULL_HANDLE) {
		g_par_nc[n] = {*out, nc};
		g_par_nc_n.store(n + 1, std::memory_order_release);
	}
	return r;
}
// El pipeline a enlazar: el gemelo sin recorte Z si `nc` (cascada con ZCLIP desactivado en el emulador), si existe.
VkPipeline Pz(VkPipeline base, bool nc) {
	if (!nc || base == VK_NULL_HANDLE) return base;
	const uint32_t n = g_par_nc_n.load(std::memory_order_acquire);
	for (uint32_t i = 0; i < n; ++i)
		if (g_par_nc[i].base == base) return g_par_nc[i].nc;
	g_nc_sin_gemelo.fetch_add(1, std::memory_order_relaxed);
	return base;
}
// (12-12 zclip-9c5f) La cascada c, segun lo ultimo que el hilo de render leyo del contexto en sus draws (graphicsRun.cpp,
// SombrasPurasSesgo::Anotar), va SIN recorte en Z en el emulador.
bool SinZclip(int c) {
	if (!SombrasPurasSesgo::On() || c < 0 || c > 3) return false;
	const uint64_t pof = SombrasPurasSesgo::g_pof[c].load(std::memory_order_relaxed);
	return (pof >> 63u) != 0 && ((pof >> 62u) & 1u) != 0;
}

bool IniciarVk() {
	std::lock_guard lk(g_vk.mx);
	if (g_vk.hecho) return g_vk.pipe != VK_NULL_HANDLE;
#if defined(SOMBRAS_PURAS_SPV)
	const VkDevice dev = RnEnvio::g_dev.device;
	const auto&    D   = RnEnvio::D();
	if (dev == VK_NULL_HANDLE) return false; // (rn-envio aun sin iniciar: otra vez en el siguiente pase)
	g_vk.hecho = true;
	// Cada funcion de Vulkan que se usa, por el MISMO dispatcher con que se graba (RnEnvio::D()): si falta una (extension
	// no cargada), nada nativo: todo al juego.
	const void* const fns[] = {
	    reinterpret_cast<const void*>(D.vkCreateDescriptorSetLayout), reinterpret_cast<const void*>(D.vkCreatePipelineLayout),
	    reinterpret_cast<const void*>(D.vkCreateShaderModule),        reinterpret_cast<const void*>(D.vkDestroyShaderModule),
	    reinterpret_cast<const void*>(D.vkCreateGraphicsPipelines),   reinterpret_cast<const void*>(D.vkCreateImageView),
	    reinterpret_cast<const void*>(D.vkDestroyImageView),          reinterpret_cast<const void*>(D.vkCmdBeginRendering),
	    reinterpret_cast<const void*>(D.vkCmdEndRendering),           reinterpret_cast<const void*>(D.vkCmdBindPipeline),
	    reinterpret_cast<const void*>(D.vkCmdSetViewport),            reinterpret_cast<const void*>(D.vkCmdSetScissor),
	    reinterpret_cast<const void*>(D.vkCmdSetDepthTestEnable),     reinterpret_cast<const void*>(D.vkCmdSetDepthWriteEnable),
	    reinterpret_cast<const void*>(D.vkCmdSetDepthCompareOp),      reinterpret_cast<const void*>(D.vkCmdSetCullMode),
	    reinterpret_cast<const void*>(D.vkCmdSetFrontFace),           reinterpret_cast<const void*>(D.vkCmdSetDepthBiasEnable),
	    reinterpret_cast<const void*>(D.vkCmdSetDepthBias),           reinterpret_cast<const void*>(D.vkCmdPushDescriptorSetKHR),
	    reinterpret_cast<const void*>(D.vkCmdBindVertexBuffers),     reinterpret_cast<const void*>(D.vkCmdBindIndexBuffer),
	    reinterpret_cast<const void*>(D.vkCmdPushConstants),          reinterpret_cast<const void*>(D.vkCmdDrawIndexed),
	    reinterpret_cast<const void*>(D.vkCmdPipelineBarrier2)};
	for (size_t i = 0; i < sizeof(fns) / sizeof(fns[0]); ++i)
		if (fns[i] == nullptr) {
			std::printf("[sombras-puras] funcion de Vulkan %zu sin cargar en el dispatcher: todo al juego\n", i);
			std::fflush(stdout);
			return false;
		}
	VkDescriptorSetLayoutBinding b {0, VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER, 1, VK_SHADER_STAGE_VERTEX_BIT, nullptr};
	VkDescriptorSetLayoutCreateInfo si {VK_STRUCTURE_TYPE_DESCRIPTOR_SET_LAYOUT_CREATE_INFO};
	si.flags        = VK_DESCRIPTOR_SET_LAYOUT_CREATE_PUSH_DESCRIPTOR_BIT_KHR;
	si.bindingCount = 1;
	si.pBindings    = &b;
	if (D.vkCreateDescriptorSetLayout(dev, &si, nullptr, &g_vk.set) != VK_SUCCESS) return false;
	VkPushConstantRange        pr {VK_SHADER_STAGE_VERTEX_BIT, 0, 64};
	VkPipelineLayoutCreateInfo li {VK_STRUCTURE_TYPE_PIPELINE_LAYOUT_CREATE_INFO};
	li.setLayoutCount         = 1;
	li.pSetLayouts            = &g_vk.set;
	li.pushConstantRangeCount = 1;
	li.pPushConstantRanges    = &pr;
	if (D.vkCreatePipelineLayout(dev, &li, nullptr, &g_vk.layout) != VK_SUCCESS) return false;
	VkShaderModuleCreateInfo mi {VK_STRUCTURE_TYPE_SHADER_MODULE_CREATE_INFO};
	mi.codeSize = sizeof(GPU_RN_SOMBRAS_SPV);
	mi.pCode    = GPU_RN_SOMBRAS_SPV;
	VkShaderModule vs = VK_NULL_HANDLE;
	if (D.vkCreateShaderModule(dev, &mi, nullptr, &vs) != VK_SUCCESS) return false;
	VkPipelineShaderStageCreateInfo st {VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO};
	st.stage  = VK_SHADER_STAGE_VERTEX_BIT;
	st.module = vs;
	st.pName  = "main";
	// (12-11c) v_mad/v_mac como los traduce el emulador (spec 0 FUSED de gpu_rn_sombras*.vert): misma posicion bit a bit
	static VkBool32 fused = 0;
	fused = (Libs::Graphics::ShaderRecompiler::Frontend::TranslatorFeatureSet() &
	         Libs::Graphics::ShaderRecompiler::Frontend::TranslatorFeatureUnfusedMad) == 0 ? VK_TRUE : VK_FALSE;
	static const VkSpecializationMapEntry kSpecFused {0, 0, sizeof(VkBool32)};
	static VkSpecializationInfo           spec_fused {1, &kSpecFused, sizeof(VkBool32), &fused};
	st.pSpecializationInfo = &spec_fused;
	std::printf("[sombras-puras] VS nativo con v_mad/v_mac %s (como la traduccion del emulador)\n", fused ? "FUSIONADOS (fma)" : "SIN FUSIONAR");
	VkVertexInputBindingDescription      vb {0, 12, VK_VERTEX_INPUT_RATE_VERTEX};
	VkVertexInputAttributeDescription    va {0, 0, VK_FORMAT_R32G32B32_SFLOAT, 0};
	VkPipelineVertexInputStateCreateInfo vi {VK_STRUCTURE_TYPE_PIPELINE_VERTEX_INPUT_STATE_CREATE_INFO};
	vi.vertexBindingDescriptionCount   = 1;
	vi.pVertexBindingDescriptions      = &vb;
	vi.vertexAttributeDescriptionCount = 1;
	vi.pVertexAttributeDescriptions    = &va;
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
	VkPipelineColorBlendStateCreateInfo   cbs {VK_STRUCTURE_TYPE_PIPELINE_COLOR_BLEND_STATE_CREATE_INFO};
	const VkDynamicState dyn[] = {VK_DYNAMIC_STATE_VIEWPORT,         VK_DYNAMIC_STATE_SCISSOR,           VK_DYNAMIC_STATE_DEPTH_BIAS,
	                              VK_DYNAMIC_STATE_DEPTH_BIAS_ENABLE, VK_DYNAMIC_STATE_DEPTH_TEST_ENABLE, VK_DYNAMIC_STATE_DEPTH_WRITE_ENABLE,
	                              VK_DYNAMIC_STATE_DEPTH_COMPARE_OP,  VK_DYNAMIC_STATE_CULL_MODE,         VK_DYNAMIC_STATE_FRONT_FACE};
	VkPipelineDynamicStateCreateInfo dy {VK_STRUCTURE_TYPE_PIPELINE_DYNAMIC_STATE_CREATE_INFO};
	dy.dynamicStateCount = static_cast<uint32_t>(sizeof(dyn) / sizeof(dyn[0]));
	dy.pDynamicStates    = dyn;
	VkPipelineRenderingCreateInfo rend {VK_STRUCTURE_TYPE_PIPELINE_RENDERING_CREATE_INFO};
	rend.depthAttachmentFormat = VK_FORMAT_D32_SFLOAT;
	VkGraphicsPipelineCreateInfo pc {VK_STRUCTURE_TYPE_GRAPHICS_PIPELINE_CREATE_INFO};
	pc.pNext               = &rend;
	pc.stageCount          = 1;
	pc.pStages             = &st;
	pc.pVertexInputState   = &vi;
	pc.pInputAssemblyState = &ia;
	pc.pViewportState      = &vp;
	pc.pRasterizationState = &rs;
	pc.pMultisampleState   = &ms;
	pc.pDepthStencilState  = &ds;
	pc.pColorBlendState    = &cbs;
	pc.pDynamicState       = &dy;
	pc.layout              = g_vk.layout;
	const VkResult r = CreaPipe(dev, pc, &g_vk.pipe);
	D.vkDestroyShaderModule(dev, vs, nullptr);
	if (r != VK_SUCCESS) g_vk.pipe = VK_NULL_HANDLE;
#if defined(SOMBRAS_PURAS_GD_SPV)
	// (12-12 F1 GPU-driven) el mismo VS con la entrada por direccion: mismo estado, mismo spec FUSED, sin vertex input
	if (g_vk.pipe != VK_NULL_HANDLE && D.vkCmdDrawIndirect != nullptr) {
		VkPushConstantRange        prg {VK_SHADER_STAGE_VERTEX_BIT, 0, 8};
		VkPipelineLayoutCreateInfo lig = li;
		lig.pPushConstantRanges = &prg;
		VkShaderModuleCreateInfo mg {VK_STRUCTURE_TYPE_SHADER_MODULE_CREATE_INFO};
		mg.codeSize = sizeof(GPU_RN_SOMBRAS_GD_SPV);
		mg.pCode    = GPU_RN_SOMBRAS_GD_SPV;
		VkShaderModule vsg = VK_NULL_HANDLE;
		if (D.vkCreatePipelineLayout(dev, &lig, nullptr, &g_vk.layout_gd) == VK_SUCCESS &&
		    D.vkCreateShaderModule(dev, &mg, nullptr, &vsg) == VK_SUCCESS) {
			VkPipelineShaderStageCreateInfo stg = st;
			stg.module                          = vsg;
			VkPipelineVertexInputStateCreateInfo vig {VK_STRUCTURE_TYPE_PIPELINE_VERTEX_INPUT_STATE_CREATE_INFO};
			VkGraphicsPipelineCreateInfo         pg = pc;
			pg.pStages           = &stg;
			pg.pVertexInputState = &vig;
			pg.layout            = g_vk.layout_gd;
			if (CreaPipe(dev, pg, &g_vk.pipe_gd) != VK_SUCCESS) g_vk.pipe_gd = VK_NULL_HANDLE;
		}
		if (vsg != VK_NULL_HANDLE) D.vkDestroyShaderModule(dev, vsg, nullptr);
		std::printf("[sombras-gd] (12-12 F1) pipeline GPU-driven %s\n", g_vk.pipe_gd != VK_NULL_HANDLE ? "listo" : "NO creado (todo como hoy)");
	}
#endif
#if defined(SOMBRAS_PURAS_TEX_SPV)
	// (12-09h) los de los PS que muestrean: mismo estado, + PS, + la UV (enlace 1, paso dinamico)
	if (g_vk.pipe != VK_NULL_HANDLE && D.vkCmdBindVertexBuffers2 != nullptr) {
		const VkDescriptorSetLayoutBinding bt[3] = {
		    {0, VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER, 1, VK_SHADER_STAGE_VERTEX_BIT | VK_SHADER_STAGE_FRAGMENT_BIT, nullptr},
		    {1, VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER, 1, VK_SHADER_STAGE_FRAGMENT_BIT, nullptr},
		    {2, VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER, 1, VK_SHADER_STAGE_FRAGMENT_BIT, nullptr}};
		VkDescriptorSetLayoutCreateInfo st_i {VK_STRUCTURE_TYPE_DESCRIPTOR_SET_LAYOUT_CREATE_INFO};
		st_i.flags        = VK_DESCRIPTOR_SET_LAYOUT_CREATE_PUSH_DESCRIPTOR_BIT_KHR;
		st_i.bindingCount = 3;
		st_i.pBindings    = bt;
		VkPushConstantRange        prt {VK_SHADER_STAGE_VERTEX_BIT | VK_SHADER_STAGE_FRAGMENT_BIT, 0, 112};
		VkPipelineLayoutCreateInfo lit {VK_STRUCTURE_TYPE_PIPELINE_LAYOUT_CREATE_INFO};
		lit.setLayoutCount         = 1;
		lit.pSetLayouts            = &g_vk.set_t;
		lit.pushConstantRangeCount = 1;
		lit.pPushConstantRanges    = &prt;
		VkShaderModule           vsu = VK_NULL_HANDLE, fsp = VK_NULL_HANDLE;
		VkShaderModuleCreateInfo mu {VK_STRUCTURE_TYPE_SHADER_MODULE_CREATE_INFO};
		mu.codeSize = sizeof(GPU_RN_SOMBRAS_UV_SPV);
		mu.pCode    = GPU_RN_SOMBRAS_UV_SPV;
		VkShaderModuleCreateInfo mp {VK_STRUCTURE_TYPE_SHADER_MODULE_CREATE_INFO};
		mp.codeSize = sizeof(GPU_RN_SOMBRAS_PS_SPV);
		mp.pCode    = GPU_RN_SOMBRAS_PS_SPV;
		if (D.vkCreateDescriptorSetLayout(dev, &st_i, nullptr, &g_vk.set_t) == VK_SUCCESS &&
		    D.vkCreatePipelineLayout(dev, &lit, nullptr, &g_vk.layout_t) == VK_SUCCESS &&
		    D.vkCreateShaderModule(dev, &mu, nullptr, &vsu) == VK_SUCCESS && D.vkCreateShaderModule(dev, &mp, nullptr, &fsp) == VK_SUCCESS) {
			VkPipelineShaderStageCreateInfo sts[2] {};
			sts[0]        = st;
			sts[0].module = vsu;
			sts[1]        = st;
			sts[1].stage  = VK_SHADER_STAGE_FRAGMENT_BIT;
			sts[1].module = fsp;
			sts[1].pSpecializationInfo = nullptr;
			const VkVertexInputBindingDescription vbt[2] = {{0, 12, VK_VERTEX_INPUT_RATE_VERTEX}, {1, 4, VK_VERTEX_INPUT_RATE_VERTEX}};
			VkVertexInputAttributeDescription     vat[2] = {{0, 0, VK_FORMAT_R32G32B32_SFLOAT, 0}, {1, 1, VK_FORMAT_R16G16_SFLOAT, 0}};
			VkPipelineVertexInputStateCreateInfo  vit {VK_STRUCTURE_TYPE_PIPELINE_VERTEX_INPUT_STATE_CREATE_INFO};
			vit.vertexBindingDescriptionCount   = 2;
			vit.pVertexBindingDescriptions      = vbt;
			vit.vertexAttributeDescriptionCount = 2;
			vit.pVertexAttributeDescriptions    = vat;
			const VkDynamicState dyt[] = {VK_DYNAMIC_STATE_VIEWPORT,          VK_DYNAMIC_STATE_SCISSOR,          VK_DYNAMIC_STATE_DEPTH_BIAS,
			                              VK_DYNAMIC_STATE_DEPTH_BIAS_ENABLE,  VK_DYNAMIC_STATE_DEPTH_TEST_ENABLE, VK_DYNAMIC_STATE_DEPTH_WRITE_ENABLE,
			                              VK_DYNAMIC_STATE_DEPTH_COMPARE_OP,   VK_DYNAMIC_STATE_CULL_MODE,         VK_DYNAMIC_STATE_FRONT_FACE,
			                              VK_DYNAMIC_STATE_VERTEX_INPUT_BINDING_STRIDE};
			VkPipelineDynamicStateCreateInfo dyi {VK_STRUCTURE_TYPE_PIPELINE_DYNAMIC_STATE_CREATE_INFO};
			dyi.dynamicStateCount = static_cast<uint32_t>(sizeof(dyt) / sizeof(dyt[0]));
			dyi.pDynamicStates    = dyt;
			VkGraphicsPipelineCreateInfo pt = pc;
			pt.stageCount        = 2;
			pt.pStages           = sts;
			pt.pVertexInputState = &vit;
			pt.pDynamicState     = &dyi;
			pt.layout            = g_vk.layout_t;
			for (uint32_t f = 0; f < 4; ++f) {
				vat[1].format = kUvFmt[f];
				if (CreaPipe(dev, pt, &g_vk.pipe_t[f]) != VK_SUCCESS)
					g_vk.pipe_t[f] = VK_NULL_HANDLE;
			}
		}
		if (vsu != VK_NULL_HANDLE) D.vkDestroyShaderModule(dev, vsu, nullptr);
		if (fsp != VK_NULL_HANDLE) D.vkDestroyShaderModule(dev, fsp, nullptr);
#if defined(SOMBRAS_PURAS_GDT_SPV)
		if (g_vk.set_t != VK_NULL_HANDLE && D.vkCmdDrawIndirect != nullptr) {
			VkPushConstantRange        prg {VK_SHADER_STAGE_VERTEX_BIT | VK_SHADER_STAGE_FRAGMENT_BIT, 0, 8};
			VkPipelineLayoutCreateInfo lig {VK_STRUCTURE_TYPE_PIPELINE_LAYOUT_CREATE_INFO};
			lig.setLayoutCount         = 1;
			lig.pSetLayouts            = &g_vk.set_t;
			lig.pushConstantRangeCount = 1;
			lig.pPushConstantRanges    = &prg;
			VkShaderModule           gv = VK_NULL_HANDLE, gp = VK_NULL_HANDLE;
			VkShaderModuleCreateInfo m1 {VK_STRUCTURE_TYPE_SHADER_MODULE_CREATE_INFO};
			m1.codeSize = sizeof(GPU_RN_SOMBRAS_GD_UV_SPV);
			m1.pCode    = GPU_RN_SOMBRAS_GD_UV_SPV;
			VkShaderModuleCreateInfo m2 {VK_STRUCTURE_TYPE_SHADER_MODULE_CREATE_INFO};
			m2.codeSize = sizeof(GPU_RN_SOMBRAS_GD_PS_SPV);
			m2.pCode    = GPU_RN_SOMBRAS_GD_PS_SPV;
			if (D.vkCreatePipelineLayout(dev, &lig, nullptr, &g_vk.layout_gdt) == VK_SUCCESS &&
			    D.vkCreateShaderModule(dev, &m1, nullptr, &gv) == VK_SUCCESS && D.vkCreateShaderModule(dev, &m2, nullptr, &gp) == VK_SUCCESS) {
				struct Spec {
					VkBool32 fused;
					int32_t  fmt;
				};
				static Spec                           spec[4];
				static const VkSpecializationMapEntry ent[2] = {{0, 0, sizeof(VkBool32)}, {1, offsetof(Spec, fmt), sizeof(int32_t)}};
				static VkSpecializationInfo           si4[4];
				VkPipelineShaderStageCreateInfo       sg[2] {};
				VkPipelineVertexInputStateCreateInfo  vig {VK_STRUCTURE_TYPE_PIPELINE_VERTEX_INPUT_STATE_CREATE_INFO};
				VkGraphicsPipelineCreateInfo          pg = pc;
				pg.stageCount        = 2;
				pg.pStages           = sg;
				pg.pVertexInputState = &vig;
				pg.layout            = g_vk.layout_gdt;
				for (uint32_t f = 0; f < 4; ++f) {
					spec[f] = {fused, static_cast<int32_t>(f)};
					si4[f]  = {2, ent, sizeof(Spec), &spec[f]};
					sg[0]   = st;
					sg[0].module              = gv;
					sg[0].pSpecializationInfo = &si4[f];
					sg[1]                     = st;
					sg[1].stage               = VK_SHADER_STAGE_FRAGMENT_BIT;
					sg[1].module              = gp;
					sg[1].pSpecializationInfo = nullptr;
					if (CreaPipe(dev, pg, &g_vk.pipe_gdt[f]) != VK_SUCCESS)
						g_vk.pipe_gdt[f] = VK_NULL_HANDLE;
				}
			}
			if (gv != VK_NULL_HANDLE) D.vkDestroyShaderModule(dev, gv, nullptr);
			if (gp != VK_NULL_HANDLE) D.vkDestroyShaderModule(dev, gp, nullptr);
			std::printf("[sombras-gd] (12-12 F1b) pipelines GPU-driven de recorte: %s %s %s %s\n", g_vk.pipe_gdt[0] ? "SI" : "NO",
			            g_vk.pipe_gdt[1] ? "SI" : "NO", g_vk.pipe_gdt[2] ? "SI" : "NO", g_vk.pipe_gdt[3] ? "SI" : "NO");
		}
#endif
	}
	std::printf("[sombras-puras] (12-09h) pipelines de los PS que muestrean (uv.vert + ps.frag, UV f16/un16/sn16/f32): %s %s %s %s\n",
	            g_vk.pipe_t[0] != VK_NULL_HANDLE ? "SI" : "NO", g_vk.pipe_t[1] != VK_NULL_HANDLE ? "SI" : "NO",
	            g_vk.pipe_t[2] != VK_NULL_HANDLE ? "SI" : "NO", g_vk.pipe_t[3] != VK_NULL_HANDLE ? "SI" : "NO");
#endif
#if defined(SOMBRAS_PURAS_VS2_SPV)
	// (12-09k) VS2: el mismo estado que el de solo profundidad, sin entrada de vertices (el VS lee sus flujos de los SSBO)
	if (g_vk.pipe != VK_NULL_HANDLE && RnVs2::On()) {
		// (12-09p) texturas del VS (3D del viento de 01e5b430 / 51962496) en 4 + MaxV = 12.. (gen.py: texdp)
		static_assert(4 + RnVs2::MaxV == 12, "gpu_rn_vs2p_*.vert: texturas del VS en 12 + k");
		VkDescriptorSetLayoutBinding bv[2 + RnVs2::MaxV + RnVs2::MaxT] {};
		bv[0] = {0, VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER, 1, VK_SHADER_STAGE_VERTEX_BIT, nullptr};
		bv[1] = {3, VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER, 1, VK_SHADER_STAGE_VERTEX_BIT, nullptr};
		for (uint32_t q = 0; q < RnVs2::MaxV; ++q) bv[2 + q] = {4 + q, VK_DESCRIPTOR_TYPE_STORAGE_BUFFER, 1, VK_SHADER_STAGE_VERTEX_BIT, nullptr};
		for (uint32_t q = 0; q < RnVs2::MaxT; ++q)
			bv[2 + RnVs2::MaxV + q] = {12 + q, VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER, 1, VK_SHADER_STAGE_VERTEX_BIT, nullptr};
		VkDescriptorSetLayoutCreateInfo sv {VK_STRUCTURE_TYPE_DESCRIPTOR_SET_LAYOUT_CREATE_INFO};
		sv.flags        = VK_DESCRIPTOR_SET_LAYOUT_CREATE_PUSH_DESCRIPTOR_BIT_KHR;
		sv.bindingCount = 2 + RnVs2::MaxV + RnVs2::MaxT;
		sv.pBindings    = bv;
		VkPipelineLayoutCreateInfo lv {VK_STRUCTURE_TYPE_PIPELINE_LAYOUT_CREATE_INFO};
		lv.setLayoutCount = 1;
		lv.pSetLayouts    = &g_vk.set_v2;
		if (D.vkCreateDescriptorSetLayout(dev, &sv, nullptr, &g_vk.set_v2) == VK_SUCCESS &&
		    D.vkCreatePipelineLayout(dev, &lv, nullptr, &g_vk.layout_v2) == VK_SUCCESS) {
			struct Spv {
				uint64_t        fnv;
				const uint32_t* code;
				size_t          bytes;
			};
			const Spv spvs[] = {{0xfd43f5833e2ec699ull, GPU_RN_VS2P_FD43F583_SPV, sizeof(GPU_RN_VS2P_FD43F583_SPV)},
			                    {0x4e6c93aca34d7bbfull, GPU_RN_VS2P_4E6C93AC_SPV, sizeof(GPU_RN_VS2P_4E6C93AC_SPV)},
			                    {0x01e5b430ffd4ec1dull, GPU_RN_VS2P_01E5B430_SPV, sizeof(GPU_RN_VS2P_01E5B430_SPV)},
			                    {0x51962496351ceb3eull, GPU_RN_VS2P_51962496_SPV, sizeof(GPU_RN_VS2P_51962496_SPV)}};
			VkPipelineVertexInputStateCreateInfo vin {VK_STRUCTURE_TYPE_PIPELINE_VERTEX_INPUT_STATE_CREATE_INFO};
			for (uint32_t pi = 0; pi < RnVs2::ProgsN; ++pi) {
				for (const Spv& x: spvs) {
					// (12-09p) tambien los de texturas 3D en el VS (01e5b430 / 51962496): enlaces 12 + k, SombrasTex da el 3D
					if (x.fnv != RnVs2::kProgs[pi].fnv) continue;
					VkShaderModuleCreateInfo mv {VK_STRUCTURE_TYPE_SHADER_MODULE_CREATE_INFO};
					mv.codeSize       = x.bytes;
					mv.pCode          = x.code;
					VkShaderModule m2 = VK_NULL_HANDLE;
					if (D.vkCreateShaderModule(dev, &mv, nullptr, &m2) != VK_SUCCESS) continue;
					VkPipelineShaderStageCreateInfo s2 = st;
					s2.module                          = m2;
					VkGraphicsPipelineCreateInfo p2    = pc;
					p2.pStages                         = &s2;
					p2.pVertexInputState               = &vin;
					p2.layout                          = g_vk.layout_v2;
					if (CreaPipe(dev, p2, &g_vk.pipe_v2[pi]) != VK_SUCCESS)
						g_vk.pipe_v2[pi] = VK_NULL_HANDLE;
					D.vkDestroyShaderModule(dev, m2, nullptr);
				}
			}
		}
	}
	{
		char   pl[256] {};
		size_t a = 0;
		for (uint32_t pi = 0; pi < RnVs2::ProgsN && a < sizeof(pl) - 32; ++pi)
			a += static_cast<size_t>(std::snprintf(pl + a, sizeof(pl) - a, " %016llx %s", static_cast<unsigned long long>(RnVs2::kProgs[pi].fnv),
			                                       g_vk.pipe_v2[pi] != VK_NULL_HANDLE ? "SI" : "NO"));
		std::printf("[sombras-puras] (12-09k) pipelines VS2 (gpu_rn_vs2p_*.vert):%s\n", pl);
	}
#endif
	std::printf("[sombras-puras] pipeline propio (gpu_rn_sombras.vert, D32, estado dinamico): %s\n", g_vk.pipe != VK_NULL_HANDLE ? "SI" : "NO");
	std::fflush(stdout);
	return g_vk.pipe != VK_NULL_HANDLE;
#else
	g_vk.hecho = true;
	return false;
#endif
}

// La vista de la capa `capa` de la imagen del juego: UNA POR LISTA, destruida cuando la GPU acaba con esa lista
// (AlReciclar). Antes se guardaban por VkImage: al cruzar la niebla la cache de texturas destruye el mapa y crea otro que
// puede reutilizar el mismo handle -> vista de una imagen destruida -> el driver leia un objeto nulo (+0x130) al cerrar
// el renderizado (log 20261209-070739-372, Gancho+0x44f).
void DestruirVista(void* v) {
	if (v != nullptr && RnEnvio::g_dev.device != VK_NULL_HANDLE)
		RnEnvio::D().vkDestroyImageView(RnEnvio::g_dev.device, reinterpret_cast<VkImageView>(v), nullptr);
}
VkImageView VistaDe(RnEnvio::Lista* l, uint64_t imagen, uint32_t capa) {
	if (l == nullptr || imagen == 0 || RnEnvio::g_dev.device == VK_NULL_HANDLE) return VK_NULL_HANDLE;
	VkImageViewCreateInfo ci {VK_STRUCTURE_TYPE_IMAGE_VIEW_CREATE_INFO};
	ci.image            = reinterpret_cast<VkImage>(imagen);
	ci.viewType         = VK_IMAGE_VIEW_TYPE_2D;
	ci.format           = VK_FORMAT_D32_SFLOAT;
	ci.subresourceRange = {VK_IMAGE_ASPECT_DEPTH_BIT, 0, 1, capa, 1};
	VkImageView vista   = VK_NULL_HANDLE;
	if (RnEnvio::D().vkCreateImageView(RnEnvio::g_dev.device, &ci, nullptr, &vista) != VK_SUCCESS) return VK_NULL_HANDLE;
	RnEnvio::AlReciclar(l, &DestruirVista, reinterpret_cast<void*>(vista));
	return vista;
}

// ---- copias de vertices por fotograma (DynamicVertexData) como vertex buffer propio ----
// [Ghidra 0x9f70a0 DynamicVertexData::Init(CMesh, mascara, ObjectAllocatorHelper, BufferInfoStruct, char* mem)] Por cada
// bit de la mascara un CBuffer (0x909460, flags 0x804) sobre `mem` (memoria del objeto de render, 0x9d8cc3), cuenta =
// vertices de la CMesh (*CMesh), stride del BufferInfoStruct, alineado a 16. Solo hay DOS bufferes de posicion (A = el
// del bit 1, B = el del bit 9); las 4 tablas de 0x60 B (DVD+0x28 + k*0x60: 11 punteros a CBuffer + en +0x58 la tabla de
// V# de 0xb0 B) los cruzan: k=0 pos A, k=1 pos B, k=2 pos A / prev B, k=3 pos B / prev A. Viven lo que vive el objeto.
// Escriben la posicion:
//  - 0x9f8380 (cola de 0xabe120, tipo DMA): sube el sello de la copia vieja (+0x1c/+0x20 = fotograma) y 0x914b90 ->
//    0x912e60 = DMA_DATA desde memoria de la CPU. En el emulador (CommandProcessor::DmaData -> BufferCache::CopyBuffer)
//    una copia entre memoria que la GPU no escribio se hace EN LA RAM del juego (CopyGuestMemory): los bytes estan ahi.
//  - 0x9f8930 / 0x9f8b30 (compute de skinning, desde 0xabe910 / 0xabebf0): solo los subs con su bit en la mascara
//    *(mesh+0x150)+8 o +0xc (bt ecx, idx en 0xabeb43 / 0xabee43). Esos bytes solo existen en la GPU: siempre al juego.
// Aqui: una copia "vieja" (su sello <= fotograma - kMargen, ya traducida por el hilo de render) y NO de compute se sube
// UNA vez (RAM del juego -> VkBuffer propio, sin cache del emulador ni vigilancia) y se reusa mientras su sello no cambie.
// El sello lo pone el propio juego al reescribir (0x9f8380): no hace falta comparar bytes.
struct Copia {
	uint64_t      base = 0, bytes = 0, dvd = 0, uso = 0;
	uint32_t      sello = 0, fijas = 0;
	bool          muerta = false;
	VkBuffer      buf = VK_NULL_HANDLE;
	VmaAllocation mem = nullptr;
};
struct Copias {
	std::mutex                           mx;
	std::unordered_map<uint64_t, Copia*> por_base;
	uint64_t                             vivos = 0, fot = 0, fot_bytes = 0;
	uint32_t                             fot_altas = 0;
	std::atomic<uint64_t>                altas {0}, altas_bytes {0}, altas_ns {0}, aciertos {0}, sin_sitio {0}, fallos {0}, bajas {0};
};
Copias             g_cp;
constexpr uint32_t kMargen     = 4;                      // (fotogramas: K=3 en vuelo + 1; el DMA ya esta en la RAM)
constexpr uint64_t kCpTope     = uint64_t {192} << 20u;  // VRAM total de copias
constexpr uint64_t kCpFotBytes = uint64_t {12} << 20u;    // subida maxima por fotograma (sin tirones)
constexpr uint32_t kCpFotAltas = 128;
constexpr uint64_t kCpEdad     = 600;                    // fotogramas sin usar -> fuera

void CopiaDestruir(Copia* c) {
	if (c->buf != VK_NULL_HANDLE && RnEnvio::g_dev.allocator != nullptr) vmaDestroyBuffer(RnEnvio::g_dev.allocator, c->buf, c->mem);
	g_cp.bajas.fetch_add(1, std::memory_order_relaxed);
	delete c;
}
void CopiaRetirar(Copia* c) { // (con g_cp.mx)
	c->muerta = true;
	g_cp.vivos -= c->bytes;
	if (c->fijas == 0) CopiaDestruir(c);
}
void CopiaSoltar(void* p) { // (RnEnvio::AlReciclar: la GPU ya no la usa por esa lista)
	auto* c = static_cast<Copia*>(p);
	bool  fuera = false;
	{
		std::lock_guard lk(g_cp.mx);
		fuera = --c->fijas == 0 && c->muerta;
	}
	if (fuera) CopiaDestruir(c);
}
// Fijada (soltar con CopiaSoltar) o nullptr (al juego).
// (12-09c, PARPADEO) El destino de la copia en la RAM del juego NO es fiable: 0x9f8380 graba una copia lineal que el
// emulador hace por la GPU (BufferCache::CopyLinear: rama GPU / directa con el destino escrito por la GPU) y sin
// KYTY_COPY_FEEDBACK (0 por defecto) esos bytes nunca vuelven a la RAM: la copia "vieja" leida de ahi era una pose
// antigua (sombra que salta entre la pose vieja nativa y la buena del juego). Ahora solo se sube desde la FUENTE (`src`,
// la entrada 0xb de la cola de ESTE fotograma) y se reusa por (destino, sello) mientras el juego no la reescriba; sin
// fuente y sin copia hecha: al juego. La Copia vive hasta que ninguna lista en vuelo la usa (fijas / AlReciclar).
// (12-09g) src_propia: `src` es memoria propia (copia hecha en GanchoCola), no del juego: memcpy en vez de LeeN.
Copia* CopiaDe(uint64_t base, uint64_t bytes, uint64_t dvd, uint32_t sello, uint64_t fot, uint64_t src, bool src_propia = false) {
	{
		std::lock_guard lk(g_cp.mx);
		if (fot != g_cp.fot) {
			g_cp.fot = fot, g_cp.fot_bytes = 0, g_cp.fot_altas = 0;
			for (auto it = g_cp.por_base.begin(); it != g_cp.por_base.end();) {
				if (it->second->uso + kCpEdad < fot) {
					CopiaRetirar(it->second);
					it = g_cp.por_base.erase(it);
				} else {
					++it;
				}
			}
		}
		if (auto it = g_cp.por_base.find(base); it != g_cp.por_base.end()) {
			Copia* c = it->second;
			if (c->bytes == bytes && c->dvd == dvd && c->sello == sello) {
				++c->fijas, c->uso = fot;
				g_cp.aciertos.fetch_add(1, std::memory_order_relaxed);
				return c;
			}
			if (src == 0) return nullptr; // (sin fuente: se conserva la que hay; este draw al juego)
			CopiaRetirar(c); // (reescrita por el juego u otro objeto en esa memoria)
			g_cp.por_base.erase(it);
		}
		if (src == 0) return nullptr;
		if (RnEnvio::g_dev.allocator == nullptr || g_cp.vivos + bytes > kCpTope || g_cp.fot_bytes + bytes > kCpFotBytes ||
		    g_cp.fot_altas >= kCpFotAltas) {
			g_cp.sin_sitio.fetch_add(1, std::memory_order_relaxed);
			return nullptr;
		}
		g_cp.vivos += bytes, g_cp.fot_bytes += bytes, ++g_cp.fot_altas;
	}
	const uint64_t t0 = RnEnvio::AhoraNs();
	auto*          c  = new Copia;
	c->base = base, c->bytes = bytes, c->dvd = dvd, c->sello = sello, c->uso = fot, c->fijas = 1;
	VkBufferCreateInfo b {VK_STRUCTURE_TYPE_BUFFER_CREATE_INFO};
	b.size        = bytes;
	b.usage       = VK_BUFFER_USAGE_VERTEX_BUFFER_BIT;
	b.sharingMode = VK_SHARING_MODE_EXCLUSIVE;
	VmaAllocationCreateInfo a {};
	a.usage = VMA_MEMORY_USAGE_AUTO; // (VRAM visible si hay ReBAR; si no, RAM del sistema)
	a.flags = VMA_ALLOCATION_CREATE_HOST_ACCESS_SEQUENTIAL_WRITE_BIT | VMA_ALLOCATION_CREATE_MAPPED_BIT;
	VmaAllocationInfo info {};
	bool ok = vmaCreateBuffer(RnEnvio::g_dev.allocator, &b, &a, &c->buf, &c->mem, &info) == VK_SUCCESS && info.pMappedData != nullptr &&
	          (src_propia ? (std::memcpy(info.pMappedData, reinterpret_cast<const void*>(src), bytes), true) : LeeN(info.pMappedData, src, bytes)) &&
	          vmaFlushAllocation(RnEnvio::g_dev.allocator, c->mem, 0, VK_WHOLE_SIZE) == VK_SUCCESS;
	std::lock_guard lk(g_cp.mx);
	if (ok && g_cp.por_base.contains(base)) ok = false; // (otro hilo la subio a la vez: esta fuera, ese draw al juego)
	if (!ok) {
		g_cp.vivos -= bytes;
		g_cp.fallos.fetch_add(1, std::memory_order_relaxed);
		c->fijas = 0;
		if (c->buf != VK_NULL_HANDLE) vmaDestroyBuffer(RnEnvio::g_dev.allocator, c->buf, c->mem);
		delete c;
		return nullptr;
	}
	g_cp.por_base.emplace(base, c);
	g_cp.altas.fetch_add(1, std::memory_order_relaxed);
	g_cp.altas_bytes.fetch_add(bytes, std::memory_order_relaxed);
	g_cp.altas_ns.fetch_add(RnEnvio::AhoraNs() - t0, std::memory_order_relaxed);
	return c;
}

// ---- (12-09g) FUENTES de los vertices por fotograma: anotadas en la ENTRADA de 0xabe120, cuando la cola esta viva ----
// [Ghidra 0xabe120 (bytes del eboot 01.007.000)] 55 / 48 89 e5 / 41 57 / 41 56 / 41 55 / 41 54 / 53 / 48 83 ec 28 /
// 48 8d 05 <rel32> (lea rax, 0x2f662a8) / 4c 8b 28 (r13 = renderer) / 49 8b 9d f8 8e 22 00 (rbx = ren+0x228ef8) /
// 4d 8b 9d 00 8f 22 00 (r11 = ren+0x228f00). UN argumento: rdi = contexto; *(rdi+0x10)+0x78 = fotograma (0xabe152..
// 0xabe16f: [rbp-0x2c], el mismo sello que 0x9f8380 pone en anim+0x1c/+0x20). Llamada unica desde 0xa16a68 (dentro de
// 0xa16a20, antes de las cascadas del mismo fotograma). Recorre punteros de 8 B; entrada tipo 0xb [0xabe1fc]: +8 malla,
// +0x10 FUENTE, +0x1c bytes, +0x20 submalla, +0x21 ranura (1 = posicion).
// Antes (12-09b..f) se leia la cola desde las cascadas: para entonces 0x9fe5b0 -> 0xaad610 ya la habia rotado (vistas 0).
// Ahora el gancho la lee en su sitio (12 bytes de prologo, sin direcciones relativas; el trampolin vuelve a 0xabe12c) y
// anota por submalla {fotograma, fuente, bytes}. Para las submallas que una cascada pidio y no tenia (QuiereFuente), los
// bytes se copian AQUI a memoria propia: la fuente del juego solo vive su fotograma, y una copia "vieja" (sello de hace
// >= kMargen fotogramas) necesita los bytes del fotograma en que se escribio. Asi ninguna sombra lee el destino.
constexpr uint64_t kCola        = 0xabe120;
constexpr uint8_t  kColaCod[34] = {0x55, 0x48, 0x89, 0xe5, 0x41, 0x57, 0x41, 0x56, 0x41, 0x55, 0x41, 0x54, 0x53, 0x48, 0x83, 0xec, 0x28,
                                   0x48, 0x8d, 0x05, 0x70, 0x81, 0x4a, 0x02, 0x4c, 0x8b, 0x28, 0x49, 0x8b, 0x9d, 0xf8, 0x8e, 0x22, 0x00};
constexpr size_t   kColaMov     = 12;
using OriginalCola              = uint64_t(KYTY_SYSV_ABI*)(uint64_t);
OriginalCola g_original_cola    = nullptr;

struct Fuente {
	uint32_t                              fot = 0, bytes = 0;
	uint64_t                              src = 0;
	std::shared_ptr<std::vector<uint8_t>> copia; // (solo si alguien la quiso: bytes del fotograma `fot`)
};
struct Fuentes {
	std::mutex                             mx;
	std::unordered_map<uint64_t, Fuente>   por_sub;
	std::unordered_map<uint64_t, uint32_t> quiero; // submalla -> fotograma en que se pidio
	uint64_t                               copia_vivos = 0;
	std::atomic<uint64_t>                  vistas {0}, copiadas {0}, copiadas_bytes {0}, sin_sitio {0}, servidas_copia {0}, servidas_vivas {0},
	    faltan {0};
};
Fuentes            g_fu;
constexpr uint64_t kFuFotBytes  = uint64_t {8} << 20u;  // copia maxima por fotograma en el gancho
constexpr uint64_t kFuTope      = uint64_t {96} << 20u; // copias propias vivas
constexpr uint32_t kFuQuieroFot = 600;                  // una peticion caduca a los 600 fotogramas

uint64_t KYTY_SYSV_ABI GanchoCola(uint64_t ctx) {
	uint64_t rc2 = 0, ren = 0, be[2] {};
	uint32_t fot = 0;
	if (Lee(rc2, ctx + 0x10) && Lee(fot, rc2 + 0x78) && Lee(ren, kEb + kRenderer) && ren != 0 && LeeN(be, ren + 0x228ef8, sizeof(be)) &&
	    be[1] > be[0] && (be[1] - be[0]) % 8 == 0 && be[1] - be[0] <= (uint64_t {1} << 20u)) {
		std::vector<uint64_t> ps((be[1] - be[0]) / 8);
		if (LeeN(ps.data(), be[0], be[1] - be[0])) {
			std::lock_guard lk(g_fu.mx);
			uint64_t        fot_bytes = 0;
			for (uint64_t q: ps) {
				uint8_t en[0x28] {};
				if (q == 0 || !LeeN(en, q, sizeof(en))) continue;
				uint32_t tipo = 0, bytes = 0;
				uint64_t malla = 0, src = 0, subs = 0;
				std::memcpy(&tipo, en, 4);
				if (tipo != 0xb || en[0x21] != 1) continue;
				std::memcpy(&malla, en + 8, 8);
				std::memcpy(&src, en + 0x10, 8);
				std::memcpy(&bytes, en + 0x1c, 4);
				if (malla == 0 || src == 0 || bytes == 0 || !Lee(subs, malla + 0x130) || subs == 0) continue;
				const uint64_t sub = subs + uint64_t {en[0x20]} * 0x48;
				Fuente&        f   = g_fu.por_sub[sub];
				if (f.copia) g_fu.copia_vivos -= f.copia->size(), f.copia.reset();
				f.fot = fot, f.bytes = bytes, f.src = src;
				g_fu.vistas.fetch_add(1, std::memory_order_relaxed);
				const auto w = g_fu.quiero.find(sub);
				if (w == g_fu.quiero.end()) continue;
				if (w->second + kFuQuieroFot < fot) {
					g_fu.quiero.erase(w);
					continue;
				}
				if (fot_bytes + bytes > kFuFotBytes || g_fu.copia_vivos + bytes > kFuTope) {
					g_fu.sin_sitio.fetch_add(1, std::memory_order_relaxed);
					continue;
				}
				auto c = std::make_shared<std::vector<uint8_t>>(bytes);
				if (!LeeN(c->data(), src, bytes)) continue;
				f.copia = std::move(c);
				fot_bytes += bytes, g_fu.copia_vivos += bytes;
				g_fu.copiadas.fetch_add(1, std::memory_order_relaxed);
				g_fu.copiadas_bytes.fetch_add(bytes, std::memory_order_relaxed);
			}
		}
	}
	return g_original_cola(ctx);
}

// La fuente de la posicion de `sub` escrita en el fotograma `sello` (0 si no se tiene: se pide para la proxima vez que
// el juego la escriba). `hold` mantiene viva la copia propia mientras CopiaDe la lee. `fot` = fotograma de la cascada:
// la fuente del juego solo se usa en su propio fotograma (despues puede estar reutilizada).
uint64_t FuenteDe(uint64_t sub, uint32_t sello, uint32_t fot, uint64_t vbytes, std::shared_ptr<std::vector<uint8_t>>& hold) {
	if (g_original_cola == nullptr || sello == 0) return 0;
	std::lock_guard lk(g_fu.mx);
	const auto      it = g_fu.por_sub.find(sub);
	if (it != g_fu.por_sub.end() && it->second.fot == sello && it->second.bytes >= vbytes && it->second.bytes - vbytes < 16) {
		if (it->second.copia) {
			hold = it->second.copia;
			g_fu.servidas_copia.fetch_add(1, std::memory_order_relaxed);
			return reinterpret_cast<uint64_t>(hold->data());
		}
		if (sello == fot) {
			g_fu.servidas_vivas.fetch_add(1, std::memory_order_relaxed);
			return it->second.src;
		}
	}
	if (it == g_fu.por_sub.end()) g_fu_nunca.fetch_add(1, std::memory_order_relaxed); // (12-09j) nunca vista en la cola
	else if (it->second.fot != sello) g_fu_otro_fot.fetch_add(1, std::memory_order_relaxed);
	else g_fu_bytes.fetch_add(1, std::memory_order_relaxed);
	g_fu.quiero[sub] = fot;
	g_fu.faltan.fetch_add(1, std::memory_order_relaxed);
	return 0;
}

// ---- estado de la cascada en curso ----
// (12-09, cierre en la niebla x3: logs 070739 / 071705 / 082244) ANTES: el estado era un thread_local que cada Gancho
// ponia a cero, y la lista de Vulkan quedaba ABIERTA (BeginRendering) desde la primera entrada hasta la vuelta de
// 0xa13e60, con codigo del juego en medio. El juego corre sus jobs en hilos BPE JobWorkerThread que, al esperar (carga
// de un objeto en 0xab57d0, esperas de jobs), ejecutan OTROS jobs en el mismo hilo: otra cascada entraba en Gancho en el
// mismo hilo, ponia el estado a cero / cerraba su lista, y al volver el primero hacia vkCmdEndRendering sobre un command
// buffer que ya no estaba grabando -> el driver lee nulo+0x130 (pasa aunque no haya ningun draw: el BeginRendering ya se
// habia grabado al abrir). El hibrido no falla porque graba TODO de una vez en OnClose (Comandos, BeginRendering, draws,
// EndRendering y Cerrar seguidos, sin codigo del juego en medio) y su estado es por captura (g_est[cap]), no un
// thread_local reiniciado. Ahora igual: el gancho de 0xab57d0 solo DECIDE y anota (ninguna llamada de Vulkan), el estado
// es de cada llamada (en la pila, con una pila de punteros por hilo para las llamadas anidadas) y la lista se graba
// entera al final de 0xa13e60, de un tiron; sin entradas nativas no se abre nada.
struct Dib {
	VkBuffer     vb = VK_NULL_HANDLE, ib = VK_NULL_HANDLE;
	VkDeviceSize vo = 0, io = 0;
	uint32_t     cuenta = 0, inicio = 0, isz = 2;
	uint32_t     cull = 0, cara = 0, bias = 0;
	float        cte = 0, pend = 0;
	float        clamp = 0; // (12-12 sesgo-9c5f: solo 9c5f con KYTY_SOMBRAS_9C5F=1; el resto 0, como antes)
	float        push[28] {}; // (r0, r1, r2, pad; con PS que muestrea ademas f0, f1, f2: gpu_rn_sombras_ps.frag)
	// (12-09h) PS que muestrea: pipeline por formato de la UV (-1: el de solo profundidad), la UV (enlace 1) y las dos
	// texturas (indices en Cas::tex: ruido en el enlace 1, alfa en el 2; sin una, la otra en los dos)
	int          pipe_t = -1;
	VkBuffer     uvb    = VK_NULL_HANDLE;
	VkDeviceSize uvo = 0, uvs = 0;
	int          t_ruido = -1, t_alfa = -1;
	uint32_t     clase   = 0; // (0 nulo / fundido apagado; 1 + indice de kPsTex)
	// (12-09k) VS2: programa (-1: no), UBO por draw y un SSBO por flujo (VkBuffer de MallasPuras o la camara si no se lee)
	int          v2 = -1;
	uint8_t      v2n = 0;
	uint32_t     v2ubo[RnVs2::MaxUbo] {};
	VkBuffer     v2b[RnVs2::MaxV] {};
	VkDeviceSize v2o[RnVs2::MaxV] {};
	int          v2t[RnVs2::MaxT] {-1, -1, -1, -1}; // (12-09p) texturas del VS: indices en Cas::tex (enlace 12 + k)
	// (12-10zd) salida de skinning aun no publicada: el VkBuffer lo resuelve el HILO DE RENDER al ejecutar la lista en su
	// ancla (PielPuraResolverEnRender), no el juego. vb queda nulo hasta entonces.
	bool         tarde = false;
	uint64_t     t_base = 0, t_bytes = 0;
	uint64_t     vh    = 0; // (12-11, KYTY_SOMBRAS_VERIFICA) shader del juego de este draw y su via (0 estatica, 1 vieja,
	uint8_t      via   = 0; //  2 reciente, 3 skinning): para decir cual es el primero que difiere
	uint64_t     fila  = 0; // (12-11d) direccion de la fila de instancia (lista[2] elemento 0): con LIMPIO se RELEE en el
	bool         cuat  = false; // ancla (hilo de render), cuando el emulador ya leyo la suya para el draw del juego
	int          ps_tx = -1;    // (12-11e) PS de recorte: tipo (kPsTex), punteros de su lista y bloque de camara para releer
	uint64_t     ps_pk[6] {};   //  f[0..11] en el ancla (PsParams)
	uint64_t     ps_cam = 0;
	uint64_t     e_vb = 0, e_vbytes = 0, e_ib = 0, e_ibytes = 0; // (12-11f) estatica: vertices e indices en la RAM del juego
	uint8_t      fade = 0;    // (12-11g) PS de fundido APAGADO al anotar (solo profundidad): 1 instancia +152, 2 [3]+0x28,
	uint64_t     fade_a = 0;  //  3 [3]+0x2c, 4 +0x28 o tope +0x54 >= 1, 5 +0x28 o tope +0x5c >= 2; se mira OTRA VEZ en el ancla
	uint64_t     drw = 0, cmesh = 0; // (12-11g) para releer inicio/cuenta e indices en el ancla
	uint32_t     t_ru[8] {}, t_al[8] {}; // (12-11l) T# del ruido (camara+0xa00) y del recorte leidos al anotar
	uint64_t     gd_va = 0, gd_ia = 0;    // (12-12 F1 GPU-driven) direcciones de dispositivo de vertices / indices (0: no)
	uint64_t     um_guest = 0, um_dev = 0; // (12-12 umbral-gpu) umbral del LOD: direccion en la RAM del juego y en la GPU
};
// (12-09h) Una textura (T# + S#) que muestrea algun draw de la cascada: buscada una vez por cascada, FIJADA en la cache
// (SombrasTex::Buscar) hasta que la lista se recicla; su vista se crea al grabar.
struct TexCas {
	uint32_t            t[8] {}, smp[4] {};
	SombrasTex::Textura x;
	uint64_t            sampler = 0;
	VkImageView         vista   = VK_NULL_HANDLE;
};
struct Cas {
	int64_t*             rc = nullptr;
	int                  c  = -1;
	bool                 no = false; // (algo no esta listo: nada nativo en esta cascada)
	uint64_t             t0 = 0;
	std::vector<Dib>     dib;
	std::vector<void*>   fijadas;     // (VkBuffer de MallasPuras fijados: se sueltan al reciclar la lista o ya si no hay lista)
	std::vector<void*>   copias;      // (Copia fijadas: igual, con CopiaSoltar)
	std::vector<uint64_t> pieles;     // (salidas del skinning nativo fijadas: PielSombras::Soltar)
	std::vector<TexCas>  tex;         // (12-09h) texturas fijadas de los PS que muestrean (SombrasTex::Soltar)
	bool                 tex_en_lista = false; // (las fijaciones ya pasaron a la lista: las suelta al reciclarse)
	std::vector<std::pair<uint64_t, uint32_t>> tex_mal; // (T# + S# que no se pudieron: hash -> motivo)
	std::vector<uint8_t> grabadas[2]; // (copias de las entradas grabadas: [0] listas 0/1 (pase 0), [1] lista 3 (pase 0xc))
	Cas*                 prev = nullptr;
};
thread_local Cas* t_cas = nullptr; // (la cascada en curso de este hilo; las anidadas se apilan por prev)

// Destino de la cascada desde el RT que 0xa13650 pasa a 0x912080 [Ghidra 0xa13650 / 0x912080].
std::atomic<uint64_t> g_dst_mot[5] {}; // (12-10zf) Destino fallido: objeto, registros, sin 0x12, imagen no registrada, capa/formato
bool Destino(const Cas& s, SombrasPurasDestino::Destino& d, uint32_t& capa) {
	uint64_t       robj = 0;
	const uint64_t rt   = static_cast<uint64_t>(s.rc[7]) + 0x758 + static_cast<uint64_t>(s.c + 0x29) * 0x50;
	if (!Lee(robj, rt + 8 * 8) || robj == 0) return g_dst_mot[0].fetch_add(1, std::memory_order_relaxed), false;
	uint32_t regs[34] {};
	if (!LeeN(regs, robj + 0x1dc, sizeof(regs))) return g_dst_mot[1].fetch_add(1, std::memory_order_relaxed), false;
	uint64_t lo = 0, hi = 0;
	uint32_t vista = 0;
	bool     hay_lo = false;
	for (uint32_t k = 0; k < 17; ++k) {
		const uint32_t r = regs[2 * k] & 0x3ffu, v = regs[2 * k + 1];
		if (r == 0x12) lo = v, hay_lo = true;
		else if (r == 0x1a) hi = v & 0xffu;
		else if (r == 0x02) vista = v;
	}
	if (!hay_lo) return g_dst_mot[2].fetch_add(1, std::memory_order_relaxed), false;
	const uint64_t dir = (lo << 8u) | (hi << 40u);
	capa               = (vista & 0x7ffu) + (((vista >> 11u) & 3u) << 11u);
	if (!SombrasPurasDestino::Buscar(dir, &d)) return g_dst_mot[3].fetch_add(1, std::memory_order_relaxed), false;
	const bool ok = capa < d.capas && d.formato == static_cast<uint32_t>(VK_FORMAT_D32_SFLOAT) && d.ancho != 0 && d.alto != 0 && d.imagen != 0;
	if (!ok) g_dst_mot[4].fetch_add(1, std::memory_order_relaxed);
	else CensoSombrasXpr::Publicar(s.c, dir, capa), SombrasPurasSesgo::PublicarDestino(s.c, dir, capa); // (12-12 censo-xpr / sesgo-9c5f)
	return ok;
}

// Rasterizado del material (bloque ctx+0x1d8/+0x1e8/+0x1f8 segun mat+0x3e0) [Ghidra 0xa84de0 / 0x911900 / 0x902350].
// exacto (12-12 sesgo-9c5f): la MISMA cuenta que renderDraw.cpp 593-605 (cara delante/detras, DB_IS_FLOAT_FMT /
// NEG_NUM_DB_BITS con KYTY_SHADOW_FIX sobre el destino D32_SFLOAT comprobado en Destino(), escala / 16, clamp); si falta
// algo (registros no anotados, o el sesgo saldria de la cara de detras, que el bloque no trae) false: ese draw al juego.
std::atomic<uint64_t> g_sesgo9[3] {}; // [0] exacto, [1] sin anotar (al juego), [2] cara de detras (al juego)
bool Rasterizado(const Cas& s, uint32_t sel, Dib& d, bool exacto = false) {
	uint32_t       blk[4] {};
	const uint64_t ctx = static_cast<uint64_t>(s.rc[0]);
	uint32_t       p0 = 0, p1 = 0;
	float          k  = 0;
	if (!LeeN(blk, ctx + 0x1d8 + 0x10ull * sel, sizeof(blk)) || !Lee(p0, kEb + kDatPar0) || !Lee(p1, kEb + kDatPar1) ||
	    !Lee(k, kEb + kDatK))
		return false;
	const uint32_t modo = blk[1];
	float          lo = 0, hi = 0;
	std::memcpy(&lo, &blk[2], 4);
	std::memcpy(&hi, &blk[3], 4);
	float          escala = 0, desp = 0;
	const uint32_t r0 = p0 & 0x3ffu, r1 = p1 & 0x3ffu; // (PA_SU_POLY_OFFSET_FRONT_SCALE 0x2e0 / _OFFSET 0x2e1, pm4.h)
	if (r0 == 0x2e0 && r1 == 0x2e1) escala = hi * k, desp = lo;
	else if (r0 == 0x2e1 && r1 == 0x2e0) desp = hi * k, escala = lo;
	else return false;
	const bool cf = (modo & 1u) != 0, cbk = (modo & 2u) != 0;
	d.bias = ((((modo >> 11u) & 1u) != 0 && !cf) || (((modo >> 12u) & 1u) != 0 && !cbk)) ? 1u : 0u;
	d.cull = (cf ? VK_CULL_MODE_FRONT_BIT : 0u) | (cbk ? VK_CULL_MODE_BACK_BIT : 0u);
	d.cara = (modo & 4u) != 0 ? VK_FRONT_FACE_CLOCKWISE : VK_FRONT_FACE_COUNTER_CLOCKWISE;
	d.cte  = desp;
	d.pend = escala / 16.0f; // (D32 float: constante tal cual y escala / 16, como renderDraw.cpp)
	d.clamp = 0.0f;
	if (exacto && d.bias != 0) {
		const uint64_t pof = s.c >= 0 && s.c < 4 ? SombrasPurasSesgo::g_pof[s.c].load(std::memory_order_relaxed) : 0;
		if ((pof >> 63u) == 0) return g_sesgo9[1].fetch_add(1, std::memory_order_relaxed), false;
		if (!(((modo >> 11u) & 1u) != 0 && !cf)) return g_sesgo9[2].fetch_add(1, std::memory_order_relaxed), false; // (usaria back_*)
		const int8_t neg  = static_cast<int8_t>(pof & 0xffu);
		const bool   flot = ((pof >> 8u) & 1u) != 0;
		static const bool fix = [] { const char* e = std::getenv("KYTY_SHADOW_FIX"); return e == nullptr || e[0] != '0'; }();
		d.cte   = flot || !fix ? desp : std::ldexp(desp, 24 + neg);
		d.clamp = std::bit_cast<float>(static_cast<uint32_t>((pof >> 16u) & 0xffffffffull));
		g_sesgo9[0].fetch_add(1, std::memory_order_relaxed);
		return true; // (sin tocar g_c[].slope/cte: el informe sigue mostrando la del resto)
	}
	g_c[s.c].slope.store(d.pend, std::memory_order_relaxed);
	g_c[s.c].cte.store(desp, std::memory_order_relaxed);
	return true;
}

// (12-09h) Los pipelines hechos (una vez, en el primer pase que los pide); true si el de solo profundidad existe.
std::atomic<bool> g_vk_listo {false};
bool VkListo() {
	if (!g_vk_listo.load(std::memory_order_acquire)) {
		(void)IniciarVk();
		std::lock_guard lk(g_vk.mx);
		if (!g_vk.hecho) return false;
		g_vk_listo.store(true, std::memory_order_release);
	}
	return g_vk.pipe != VK_NULL_HANDLE;
}
// (12-09i) La ultima imagen resuelta por T# + S# (hash), para reusarla si m_lock esta ocupado (ver TexCasDe).
struct TexUlt {
	SombrasTex::Textura x;
	uint64_t            sampler = 0;
	uint32_t            fot     = 0;
	uint32_t            res     = 0; // (12-09k) fotograma de la ultima busqueda real que la encontro
};
struct TexUlts {
	std::mutex                           mx;
	std::unordered_map<uint64_t, TexUlt> m;
};
TexUlts               g_tex_ult;
thread_local bool t_era_nat = false; // (12-10z) el draw en curso fue nativo en el fotograma anterior (espera acotada)
// (12-10za) ESPERA CORTA para motivos PASAJEROS (skin_gpu sin salida aun publicada, malla aun subiendose) de un draw que
// ya era nativo: en vez de fijarlo al juego para siempre se reintenta la busqueda hasta kEspNs (yield, sin candados
// tomados), como la espera del cerrojo y la de la textura ocupada. Cupo por fotograma (kEspCupo esperas, todas las
// cascadas) para que nunca sume mas de ~2 ms al hilo del juego: sin tirones.
thread_local uint32_t t_fot = 0;
constexpr uint32_t    kEspCupo = 4;
constexpr uint64_t    kEspNs   = 500000u;
std::atomic<uint64_t> g_esp_cupo {0};      // (fotograma << 8) | esperas usadas
std::atomic<uint64_t> g_esp_skin[2] {};
// (12-10zd) skin_gpu DIFERIDAS: anotadas (hilo del juego), dibujadas con el bufer resuelto en el render, y PERDIDAS (no se
// pudo resolver en el render: el juego ya no las emite; tiene que ser 0)
std::atomic<uint64_t> g_tarde_anot {0}, g_tarde_ok {0}, g_tarde_perdidas {0};    // [0] conseguida, [1] no
std::atomic<uint64_t> g_esp_malla[2] {};
std::atomic<uint64_t> g_esp_sin_cupo {0};
std::atomic<uint64_t> g_malla_era_nat[6] {}; // (diagnostico) sin_malla de un draw que era nativo, por MallaNativa::EstadoRango
bool TomaCupo() {
	uint64_t v = g_esp_cupo.load(std::memory_order_relaxed);
	for (;;) {
		const bool mismo = (v >> 8u) == t_fot;
		if (mismo && (v & 0xffu) >= kEspCupo) {
			g_esp_sin_cupo.fetch_add(1, std::memory_order_relaxed);
			return false;
		}
		const uint64_t nv = mismo ? v + 1u : (uint64_t {t_fot} << 8u) | 1u;
		if (g_esp_cupo.compare_exchange_weak(v, nv, std::memory_order_relaxed)) return true;
	}
}
template <class F>
auto Reintenta(F f, std::atomic<uint64_t>* cuenta) -> decltype(f()) {
	auto r = f();
	if (static_cast<bool>(r) || !t_era_nat || !TomaCupo()) return r;
	const uint64_t fin = RnEnvio::AhoraNs() + kEspNs;
	do {
		std::this_thread::yield();
		r = f();
	} while (!static_cast<bool>(r) && RnEnvio::AhoraNs() < fin);
	cuenta[static_cast<bool>(r) ? 0 : 1].fetch_add(1, std::memory_order_relaxed);
	return r;
}
constexpr uint32_t    kTexUltFot = 4; // (K=3 en vuelo + 1: aun fijada por alguna lista)
constexpr uint32_t    kTexBusca  = 30; // (12-09k) cada cuantos fotogramas se rehace la busqueda aunque la ultima siga viva
std::atomic<uint64_t> g_tex_reusada {0};
std::atomic<uint64_t> g_anim_por_cache {0}; // (12-10z) animadas sin fuente servidas con el bufer de la cache (destino)
std::atomic<uint64_t> g_tex_espera[2] {}; // (12-10z) textura ocupada para un draw nativo: resuelta esperando / no
// (12-09h) La textura (T# + S#) de un PS que muestrea: la ya fijada en esta cascada, o buscada y fijada ahora. -1: no se
// puede (cada draw que la pide cuenta su motivo y va al juego).
int TexCasDe(Cas& s, const uint32_t* t, const uint32_t* smp, bool vol = false) {
	// (12-09p) la dimension la decide el que muestrea (PS: 2D; VS de viento: 3D): un T# de otro tipo no entra
	if (((t[3] >> 28u) & 0xFu) != (vol ? 10u : 9u)) {
		g_tex_fallo[SombrasTex::FTipo].fetch_add(1, std::memory_order_relaxed);
		return -1;
	}
	for (size_t i = 0; i < s.tex.size(); ++i)
		if (std::memcmp(s.tex[i].t, t, 32) == 0 && std::memcmp(s.tex[i].smp, smp, 16) == 0) return static_cast<int>(i);
	uint64_t hm = 0xcbf29ce484222325ull;
	for (uint32_t i = 0; i < 12; ++i) hm = (hm ^ (i < 8 ? t[i] : smp[i - 8])) * 0x100000001b3ull;
	for (const auto& m: s.tex_mal)
		if (m.first == hm) {
			g_tex_fallo[m.second].fetch_add(1, std::memory_order_relaxed);
			return -1;
		}
	TexCas tc;
	std::memcpy(tc.t, t, 32);
	std::memcpy(tc.smp, smp, 16);
	uint32_t f = SombrasTex::FOcupada;
	uint32_t fot = 0;
	(void)Lee(fot, static_cast<uint64_t>(s.rc[2]) + 0x78);
	// (12-09k, PARPADEO) decision ESTABLE: si este T# + S# ya se resolvio hace <= kTexUltFot fotogramas y su imagen sigue
	// fijada (viva), se usa esa SIEMPRE, sin volver a buscar (antes: solo si m_lock estaba ocupado; una busqueda que fallaba
	// por no-casa / sin-imagen / ambigua a ratos mandaba el draw al juego un fotograma y volvia: parpadeo).
	if (fot != 0) {
		TexUlt u;
		bool   hay = false;
		{
			std::lock_guard lk(g_tex_ult.mx);
			if (const auto it = g_tex_ult.m.find(hm); it != g_tex_ult.m.end() && it->second.fot + kTexUltFot >= fot && it->second.fot <= fot &&
			    it->second.res + kTexBusca > fot) // (cada kTexBusca fotogramas se vuelve a buscar: imagen nueva en esa direccion)
				u = it->second, hay = true;
		}
		if (hay && SombrasTex::Refijar(u.x.id)) {
			tc.x       = u.x;
			tc.sampler = u.sampler;
			{
				std::lock_guard lk(g_tex_ult.mx);
				g_tex_ult.m[hm].fot = fot; // (sigue viva: el plazo corre desde este uso)
			}
			s.tex.push_back(tc);
			g_tex_reusada.fetch_add(1, std::memory_order_relaxed);
			return static_cast<int>(s.tex.size() - 1);
		}
	}
	bool hallada = SombrasTex::Buscar(t, &tc.x, &f);
	if (!hallada && f == SombrasTex::FOcupada && t_era_nat) {
		// (12-10z) BuscarTex SINCRONO para un draw que ya era nativo: m_lock solo estaba ocupado; se reintenta hasta 1 ms
		// (sin bloquear: try_lock + yield) para no mandarlo al juego un fotograma por una espera ajena (PS 'ocupada' 103-108
		// en el log 20261210-080628-220, todas alternancias de PS por 'textura').
		const uint64_t t_fin = RnEnvio::AhoraNs() + 1000000u;
		do {
			std::this_thread::yield();
			hallada = SombrasTex::Buscar(t, &tc.x, &f);
		} while (!hallada && f == SombrasTex::FOcupada && RnEnvio::AhoraNs() < t_fin);
		g_tex_espera[hallada ? 0 : 1].fetch_add(1, std::memory_order_relaxed);
	}
	if (hallada) {
		tc.sampler = SombrasTex::Sampler(smp, tc.x.lod_ok);
		if (tc.sampler != 0) {
			{
				std::lock_guard lk(g_tex_ult.mx);
				g_tex_ult.m[hm] = TexUlt {tc.x, tc.sampler, fot, fot};
			}
			s.tex.push_back(tc);
			return static_cast<int>(s.tex.size() - 1);
		}
		SombrasTex::Soltar(tc.x.id);
		f = SombrasTex::FSampler;
	}
	if (fot != 0 && f != SombrasTex::FNulo && f != SombrasTex::FTipo) {
		// (12-09k) cualquier fallo pasajero de la busqueda (ocupada, sin-imagen, no-casa, ambigua...), no solo ocupada
		// (12-09i, PARPADEO) m_lock ocupado: la MISMA imagen ya resuelta para este T# + S# hace <= kTexUltFot fotogramas,
		// si sigue fijada por una lista en vuelo (su VkImage vive; Transitar comprueba al ejecutar que es la misma). Asi
		// un draw que iba en nativo no salta al juego un fotograma por una espera ajena.
		TexUlt u;
		bool   hay = false;
		{
			std::lock_guard lk(g_tex_ult.mx);
			if (const auto it = g_tex_ult.m.find(hm); it != g_tex_ult.m.end() && it->second.fot + kTexUltFot >= fot) u = it->second, hay = true;
		}
		if (hay && SombrasTex::Refijar(u.x.id)) {
			tc.x       = u.x;
			tc.sampler = u.sampler;
			s.tex.push_back(tc);
			{
				std::lock_guard lk(g_tex_ult.mx);
				g_tex_ult.m[hm].fot = fot;
			}
			g_tex_reusada.fetch_add(1, std::memory_order_relaxed);
			return static_cast<int>(s.tex.size() - 1);
		}
	}
	if (f >= SombrasTex::FallosN) f = SombrasTex::FOcupada;
	g_tex_fallo[f].fetch_add(1, std::memory_order_relaxed);
	if (f != SombrasTex::FOcupada) s.tex_mal.emplace_back(hm, f); // (ocupada: el siguiente draw lo vuelve a intentar)
	return -1;
}

// ---- (12-09k) VS2 en sombras-puras: los VS "complejos" traducidos operacion por operacion (tools/rn/vs2/tr.py, llvm-mc
// gfx1013 de las lineas "VS codigo" del log 20261209-130829-348) con su pipeline propio (gpu_rn_vs2p_*.vert):
//  fd43f5833e2ec699 (234): v5 < 0 -> triangulo interpolado de la tabla lista[1]+0xc50 (dwordx3 por v5 & 0x7fffffff: tres
//    indices + pesos de 16 bits); si no, a lo largo de la normal (lista[0]+0x70) con [4]+0x20/0x24/0x38/0x3c/0x78/0x7c; filas
//    de la instancia lista[2]+0x10 (s10 & 0xffff) + instancia; camara +0xc0 / +0x1c0. 4e6c93aca34d7bbf (231): lo mismo
//    sin el flujo +0x70 (desplazamiento con lista[0]+0x80 y [4]+0x30/0x34/0x40/0x44).
//  01e5b430ffd4ec1d (613) / 51962496351ceb3e (610): viento (v_exp, 3D [3]+0xc00 / +0xbe0, S# [4]+0xc0): (12-09p) probados
//    bit a bit con casos realistas (0 NaN) y nativos; sus texturas 3D las da SombrasTex (vista 3D, enlaces 12 + k).
// La lista del draw no existe en memoria en este camino: se arma con los valores de la tabla empaquetada de 0xab57d0 (mismas
// reglas que la del PS) y Describir (native/rn/rn-vs2.h) la lee de ahi; la camara (< 0x720) de la vista de la cascada.
enum V2Mot : uint32_t { V2Desc, V2Flujo, V2Malla, V2Tex3d, V2PsTex, V2Negativos, V2MotN };
constexpr const char* kV2Mot[V2MotN] = {"descripcion", "flujo grande / sin alinear", "flujo sin VkBuffer", "texturas 3D en el VS",
                                        "PS que muestrea", "indices negativos (tabla de la camara)"};
std::atomic<uint64_t> g_v2_mot[V2MotN] {};
std::atomic<uint64_t> g_v2_desc_mot[RnVs2::MotivosN] {};
VsDesc                g_nat_vs[16]; // (12-09k) NATIVOS por VS nuevo (hash -> draws)
constexpr uint64_t    kListaFalsa = 0x7ff0'0000'0000ull; // (direccion que no es de la RAM del juego: la lista armada)

// indices de 32 bits: ninguno con el bit 31 (v5 < 0) en [inicio, inicio + cuenta) de la ranura 0 de la CMesh. Resultado
// guardado por (cmesh, inicio, cuenta): los indices de una CMesh estatica no cambian.
bool SinNegativos(uint64_t cmesh, uint32_t inicio, uint32_t cuenta) {
	static std::mutex                             mx;
	static std::unordered_map<uint64_t, uint8_t> memo;
	uint64_t                                      k = 0xcbf29ce484222325ull;
	for (const uint64_t x: {cmesh, uint64_t {inicio}, uint64_t {cuenta}}) k = (k ^ x) * 0x100000001b3ull;
	{
		std::lock_guard lk(mx);
		if (const auto it = memo.find(k); it != memo.end()) return it->second != 0;
	}
	const uint64_t sl = cmesh + MallaNativa::SlotFirst; // (ranura 0: V# en +0, como BuscarRanura)
	const uint64_t ib = MallaNativa::VsharpBase(sl);
	bool           ok = ib != 0 && cuenta <= (1u << 22u);
	std::vector<uint32_t> buf;
	if (ok) {
		buf.resize(cuenta);
		ok = LeeN(buf.data(), ib + uint64_t {inicio} * 4u, uint64_t {cuenta} * 4u);
		for (uint32_t i = 0; ok && i < cuenta; ++i) ok = (buf[i] & 0x80000000u) == 0;
	}
	std::lock_guard lk(mx);
	if (memo.size() > 65536) memo.clear();
	memo[k] = ok ? 1u : 0u;
	return ok;
}

// (12-09l) "flujo sin VkBuffer" por flujo (0..3) y por estado de MallaNativa::EstadoRango (0 fuera de bloque, 1 mas
// largo, 2 sin VkBuffer aun, 3 fallido, 4 liberado, 5 listo)
std::atomic<uint64_t> g_v2_sinbuf[4][6] {};
std::atomic<uint64_t> g_v2_urgente {0}; // (12-09o) bloques "sin VkBuffer aun" adelantados en su cola
std::atomic<uint64_t> g_v2_alias {0}; // (12-09n) flujos de ranura alias (0x400) dados de alta como bloque
bool Vs2Draw(Cas& s, int pi, uint32_t bits, uint64_t vt, uint64_t cmesh, uint64_t mesh, uint64_t mat, uint64_t sub, uint64_t itab, Dib& d) {
	// la tabla empaquetada: por cada bit de mat+0x3f4 su valor (las mismas reglas que la lista del PS, [Ghidra 0xab57d0])
	uint64_t pk[10] {};
	uint32_t np = 0;
	for (uint32_t b = 0; b < 10; ++b) {
		if (((bits >> b) & 1u) == 0) continue;
		uint64_t x = static_cast<uint64_t>(s.rc[0x16 + b]);
		if (b == 0) x = vt;
		else if (b == 3) {
			if (!Lee(x, mesh + 0xa8)) return false;
		} else if (b == 4) {
			int32_t m510 = 0;
			if (!Lee(m510, mat + 0x510) || m510 == 0 || !Lee(x, mat + 0x4e8)) return false;
		} else if (b == 6) {
			uint64_t p40 = 0, glob = 0;
			if (!Lee(p40, sub + 0x40)) return false;
			if (p40 == 0 && (!Lee(glob, kEb + 0x2f0a5f8) || !Lee(p40, glob + 0x580))) return false;
			if (!Lee(x, p40 + 8)) return false;
		} else if (b == 9) {
			x = itab;
		}
		pk[np++] = x & M48;
	}
	const auto lee = [&](uint64_t a, void* o, uint64_t n) -> bool {
		if (a >= kListaFalsa && a < kListaFalsa + 8u * 10u) {
			const uint64_t off = a - kListaFalsa;
			if (off + n > 8u * np) return false;
			std::memcpy(o, reinterpret_cast<const uint8_t*>(pk) + off, n);
			return true;
		}
		return LeeN(o, a, n);
	};
	RnVs2::Desc& dv  = *[] { thread_local auto* x = new RnVs2::Desc; return x; }();
	uint32_t     mot = 0;
	const uint64_t cam_src = static_cast<uint64_t>(s.rc[0x20]) & M48; // [Ghidra 0xa04801: la vista de esta cascada]
	if (!RnVs2::Describir(static_cast<uint32_t>(pi), lee, kListaFalsa, cam_src, 0x720u, 0u, dv, mot)) {
		g_v2_mot[V2Desc].fetch_add(1, std::memory_order_relaxed);
		g_v2_desc_mot[mot < RnVs2::MotivosN ? mot : 0].fetch_add(1, std::memory_order_relaxed);
		return false;
	}
	d.v2  = pi;
	d.v2n = dv.nv;
	for (uint32_t f = 0; f < dv.nv; ++f) {
		const uint32_t rec = RnVs2::FlujoUbo(dv, f);
		if (dv.vol[f] != 0) { // (tabla de la camara: no se liga; registros 0 = fuera, solo sin indices negativos)
			dv.ubo[rec + 0] = 0, dv.ubo[rec + 2] = 0;
			d.v2b[f] = VK_NULL_HANDLE; // (al grabar: el UBO de la camara en su sitio)
			continue;
		}
		const uint64_t fb = RnVs2::FlujoBytes(dv, f), base = RnVs2::FlujoBase(dv, f);
		if (dv.grande[f] != 0 || fb == 0 || fb > RnVs2::MaxFlujo) {
			g_v2_mot[V2Flujo].fetch_add(1, std::memory_order_relaxed);
			return false;
		}
		const MallasPuras::Vista vv = MallasPuras::Buscar(base, fb);
		if (!vv) {
			const uint32_t er = MallaNativa::EstadoRango(base, fb);
			// (12-09n) "fuera de bloque" (f3+, 38.850 en el log 204827): [Ghidra 0xaa06a0] la tabla de V# cmesh+0x290 copia
			// las ranuras 0..10 de la malla (entrada k = ranura k; +0x70 / +0x80 = ranuras 7 / 8) y las ranuras sin datos
			// propios llevan el V# de otro CBuffer con flags |= 0x400, que OnBuild no registra. Se da de alta como bloque
			// de la malla (va al Preparer ya; con VkBuffer en los fotogramas siguientes, como cualquier malla).
			if (er == 0 && MallaNativa::RegistrarAlias(cmesh, base, fb)) g_v2_alias.fetch_add(1, std::memory_order_relaxed);
			else if (er == 2) { // (12-09o) ya en cola (Preparer o Adoptar): delante de los demas, para el fotograma siguiente
				if (MallaNativa::Urgente(base)) g_v2_urgente.fetch_add(1, std::memory_order_relaxed);
				else MallasPuras::Pedir(base, fb);
			} else MallasPuras::Pedir(base, fb);
			g_v2_mot[V2Malla].fetch_add(1, std::memory_order_relaxed);
			g_v2_sinbuf[f < 4 ? f : 3][er].fetch_add(1, std::memory_order_relaxed);
			return false;
		}
		s.fijadas.push_back(vv.buffer);
		if (vv.offset % 4 != 0) {
			g_v2_mot[V2Flujo].fetch_add(1, std::memory_order_relaxed);
			return false;
		}
		// (el SSBO se liga en un desplazamiento alineado a 256 -minStorageBufferOffsetAlignment <= 256-; el resto, en bytes,
		// es el desplazamiento del flujo en su registro, como el del bufer de mallas del hibrido)
		d.v2b[f]        = reinterpret_cast<VkBuffer>(RnSombras::BufferHandle(vv.buffer));
		d.v2o[f]        = vv.offset & ~VkDeviceSize {255};
		dv.ubo[rec + 0] = static_cast<uint32_t>(vv.offset - d.v2o[f]);
		if (d.v2b[f] == VK_NULL_HANDLE) return false;
	}
	// (12-09p) texturas del VS (viento 01e5b430 / 51962496: 3D [3]+0xc00 / +0xbe0, S# [4]+0xc0): las mismas que lee el
	// juego (T# / S# de la tabla del draw), fijadas en esta cascada como las de los PS; decision estable (TexCasDe reusa
	// la ultima imagen viva). Sin ella, el draw entero al juego.
	for (uint32_t k = 0; k < dv.nt && k < RnVs2::MaxT; ++k) {
		const int ti = TexCasDe(s, dv.tsh[k], dv.ssh[k], RnVs2::kProgs[pi].t[k].dim == 3);
		if (ti < 0) {
			g_v2_mot[V2Tex3d].fetch_add(1, std::memory_order_relaxed);
			return false;
		}
		d.v2t[k] = ti;
	}
	std::memcpy(d.v2ubo, dv.ubo, sizeof(d.v2ubo));
	return true;
}

thread_local Motivo t_mot = MOtro; // (12-09i) motivo del ultimo "al juego" de AnotarDraw en este hilo
// (12-09k) PS: por que cae al juego (para las ALTERNANCIAS de PS por hash y por motivo)
enum PsMot : uint32_t { PmFundido, PmDatos, PmDesconocido, PmPar, PmTextura, PmUv, PmOtro, PsMotN };
constexpr const char* kPsMot[PsMotN] = {"fundido activo", "sin datos", "desconocido", "par VS/PS", "textura", "UV", "otro"};
thread_local PsMot    t_psmot = PmOtro;
thread_local uint64_t t_psh   = 0;
std::atomic<uint64_t> g_alt_ps[PsMotN] {};
VsDesc                g_alt_psh[16]; // (hash del PS -> alternancias)
// (12-09l, diagnostico de la CLAVE) Las primeras 24 sombras skin_gpu sin salida: la base que busca la sombra (V# de la
// tabla del draw, Ghidra 0x9f80a0), las bases que escribe el compute para k y k^1 (V# de *(anim+0x30+k*0x60), Ghidra
// 0x9f8930: lo que registra Alta) y las salidas registradas mas cercanas. Para ver el desfase en el log.
std::atomic<uint32_t> g_muestra_clave {0};
std::atomic<uint64_t> g_skin_nat_ok {0};
void MuestraClave(uint64_t vbase, uint64_t vbytes, uint64_t anim, uint32_t k, uint64_t fr) {
	// (12-10) solo con la tabla ya poblada (las 24 del arranque salian todas con "registradas 0": no decian nada)
	if (g_muestra_clave.load(std::memory_order_relaxed) >= 24) return;
	uint64_t lo = 0, lob = 0, lof = 0, hi = 0, hif = 0;
	size_t   n = 0;
	PielSombras::Cercanas(vbase, lo, lob, lof, hi, hif, n);
	if (n == 0 || g_muestra_clave.fetch_add(1, std::memory_order_relaxed) >= 24) return;
	uint64_t ck[2] {};
	for (uint32_t i = 0; i < 2; ++i) {
		uint64_t pv = 0;
		uint32_t vv[2] {};
		if (anim != 0 && Lee(pv, anim + 0x30 + uint64_t {k ^ i} * 0x60u) && pv != 0 && LeeN(vv, pv & M48, sizeof(vv)))
			ck[i] = vv[0] | (uint64_t {vv[1] & 0xffffu} << 32u);
	}
	std::printf("[sombras-puras] (12-09l) clave skin_gpu: busca %012llx (%llu B) k=%u | compute k %012llx k^1 %012llx | registradas %zu: "
	            "debajo %012llx (%llu B, fot %llu, desfase %lld) encima %012llx (fot %llu) | fot render %llu\n",
	            static_cast<unsigned long long>(vbase), static_cast<unsigned long long>(vbytes), k, static_cast<unsigned long long>(ck[0]),
	            static_cast<unsigned long long>(ck[1]), n, static_cast<unsigned long long>(lo), static_cast<unsigned long long>(lob),
	            static_cast<unsigned long long>(lof), lo != 0 ? static_cast<long long>(vbase - lo) : 0LL, static_cast<unsigned long long>(hi),
	            static_cast<unsigned long long>(hif), static_cast<unsigned long long>(fr));
}
// Una entrada: true = anotada para el dibujo nativo (el juego no la emite). Solo lecturas de la RAM del juego.
// (12-11e) Parametros del PS de recorte (f[0..9] + flags en f[10]) leidos de la fila de instancia / material / camara.
// Se leen al anotar (para decidir) y OTRA VEZ en el ancla (hilo de render), como las filas del VS: el fundido por
// instancia (+152), el tramado de LOD (umbral por camara[0x6ac]) y su centro cambian entre el job del juego y su draw.
// false: faltan datos.
bool PsParams(const PsTex& pt, const uint64_t* pk, uint64_t camblk, float* f, uint32_t& flags, bool& ruido, bool& alfa) {
	for (int i = 0; i < 12; ++i) f[i] = 0.0f;
	flags = 0, ruido = false, alfa = false;
	if (pt.tipo == TA || pt.tipo == TAm || pt.tipo == TAL || pt.tipo == TF || pt.tipo == TALA) {
		uint32_t g = 0;
		t_sitio = 1;
		if (!Lee(g, pk[3] + pt.og)) return t_sitio = 0, false;
		t_sitio = 2;
		if (g != 0) { // (fundido por objeto encendido)
			float centro[3] {}, rango[2] {}, uvp[2] {};
			if (!LeeN(centro, pk[3] + 0x10, sizeof(centro)) || !LeeN(rango, pk[3] + pt.orango, sizeof(rango)) ||
			    !LeeN(uvp, pk[3] + pt.ouv, sizeof(uvp)))
				return t_sitio = 0, false;
			flags |= 1u;
			f[0] = rango[0], f[1] = rango[1], f[2] = centro[0], f[3] = centro[1], f[4] = centro[2], f[5] = uvp[0], f[6] = uvp[1];
			ruido = true;
		}
		t_sitio = 0; // (12-12) antes se quedaba en 2: TODO lo que leia despues este hilo contaba como "PS centro/rango/uv"
	}
	if (pt.tipo == TAi || pt.tipo == TAiL || pt.tipo == TAiLA) {
		// (12-09k) fila de la instancia 0 (s10 = 0, como las filas del VS): V# de [2]+0x10, +128..+152
		uint32_t pv[4] {}, g = 0;
		t_sitio = 3;
		if (!LeeN(pv, pk[2] + 0x10, sizeof(pv)) || ((pv[1] >> 16u) & 0x3fffu) < 156u || pv[2] == 0) return t_sitio = 0, false;
		const uint64_t fila = pv[0] | (uint64_t {pv[1] & 0xffffu} << 32u);
		t_sitio = 4;
		if (!Lee(g, fila + 152u)) return t_sitio = 0, false;
		t_sitio = 5;
		if (g != 0) {
			float r5[5] {}, uvp[2] {};
			if (!LeeN(r5, fila + 128u, sizeof(r5)) || !LeeN(uvp, pk[3] + (pt.tipo == TAiL ? pt.umbral : 0x28u), sizeof(uvp))) return t_sitio = 0, false; // (TAiLA: +0x28)
			flags |= 1u;
			f[0] = r5[0], f[1] = r5[1], f[2] = r5[2], f[3] = r5[3], f[4] = r5[4], f[5] = uvp[0], f[6] = uvp[1];
			ruido = true;
		}
		t_sitio = 0; // (12-12) idem (se quedaba en 5)
	}
	if (pt.tipo == TL || pt.tipo == TLA || pt.tipo == TAiL || pt.tipo == TAL || pt.tipo == TALA || pt.tipo == TAiLA) {
		uint32_t pv[8] {}, sel = 0;
		float    umbral = 0.0f, c0[3] {};
		t_sitio = 6;
		if (!LeeN(pv, pk[2] + 0x10, sizeof(pv))) return t_sitio = 0, false;
		const uint64_t pbase = pv[0] | (uint64_t {pv[1] & 0xffffu} << 32u), b2 = pv[4] | (uint64_t {pv[5] & 0xffffu} << 32u);
		const uint32_t pstride = (pv[1] >> 16u) & 0x3fffu, st2 = (pv[5] >> 16u) & 0x3fffu;
		const bool omite = t_um_omitir;
		if (pstride < 36u || pv[2] == 0 || st2 == 0 || pv[6] == 0 || (t_sitio = 7, !Lee(sel, (camblk & M48) + 0x6ac)) ||
		    4ull * sel + 4u > st2 || (t_sitio = 8, !omite && !Lee(umbral, b2 + 4ull * sel)) || (t_sitio = 9, !Lee(c0[0], pbase)) ||
		    !Lee(c0[1], pbase + 16u) || !Lee(c0[2], pbase + 32u))
			return t_sitio = 0, false;
		t_sitio = 0;
		volatile float e2 = c0[0] * c0[0]; // (v_mul ; v_mac ; v_mac sin fusionar ; v_sqrt)
		const float    e1 = c0[1] * c0[1];
		e2                = e2 + e1;
		const float e3    = c0[2] * c0[2];
		e2                = e2 + e3;
		f[7]              = umbral;
		f[8]              = std::sqrt(static_cast<float>(e2));
		if (omite) t_um_dir = b2 + 4ull * sel, t_um_b2 = b2, t_um_bytes = st2;
		if (pt.tipo == TLA || pt.tipo == TALA || pt.tipo == TAiLA) {
			flags |= 16u, ruido = alfa = true;
		} else if (omite) {
			flags |= 2u | 64u, ruido = true; // (12-12 umbral-gpu: el PS decide !(umbral > 1) con el umbral leido en la GPU)
		} else if (umbral > 1.0f) {
			g_tex_lod_sin.fetch_add(1, std::memory_order_relaxed); // (ruido UNORM <= 1 < umbral: no descarta nada)
		} else {
			flags |= 2u, ruido = true;
		}
	}
	if (pt.tipo == TA || pt.tipo == TAm || pt.tipo == TAi || pt.tipo == TS || pt.tipo == TSg) {
		flags |= pt.tipo == TSg ? 12u : 4u;
		alfa = true;
	}
	if (alfa) {
		float u = 0.0f;
		if (!Lee(u, pk[3] + pt.umbral)) return false;
		f[9] = pt.tipo == TAm ? 0.5f * u : u; // (4161e213: v_mul_f32 0.5 ; v_cmp_le a, eso)
	}
	std::memcpy(&f[10], &flags, 4);
	return true;
}
// (12-11e) el ruido hace falta si el tipo PUEDE encender fundido o tramado (aunque al anotar este apagado): asi el ancla
// puede encenderlo con el dato de ese momento sin cambiar de pipeline ni de texturas.
bool PsPuedeRuido(const PsTex& pt) {
	return pt.tipo == TA || pt.tipo == TAm || pt.tipo == TAL || pt.tipo == TF || pt.tipo == TALA || pt.tipo == TAi ||
	       pt.tipo == TAiL || pt.tipo == TAiLA || pt.tipo == TL || pt.tipo == TLA;
}

static bool Gd2(); // (12-12 anota-umbral)
bool AnotarDraw(Cas& s, uint64_t e) {
	uint8_t  fade_k = 0; // (12-11g) fundido del PS apagado al anotar (ver Dib::fade)
	uint64_t fade_a = 0;
	Cuenta&    k   = g_c[s.c];
	const auto mal = [&](Motivo m) {
		t_mot = m;
		k.motivo[m].fetch_add(1, std::memory_order_relaxed);
		return false;
	};
	const auto malps = [&](PsMot pm) {
		t_psmot = pm;
		return mal(MPs);
	};
	t_psmot = PmOtro, t_psh = 0;
	uint64_t item = 0, it[6] {};
	int32_t  sub_i = 0;
	uint32_t flags = 0;
	if (!Lee(item, e + 8) || !LeeN(it, item, sizeof(it)) || !Lee(sub_i, e + 0x14) || !Lee(flags, e + 0x18)) return mal(MOtro);
	const uint64_t obj = it[0], mesh = it[2], drw = it[4], ins = it[5];
	uint64_t       mat = 0, mflags = 0, subs = 0;
	if (!Lee(mat, obj + 0x20) || !Lee(mflags, mesh + 0x198) || !Lee(subs, mesh + 0x130)) return mal(MOtro);
	// (12-09g) mesh+0x198 bit 4 ya NO manda al juego: [Ghidra 0xabc136..0xabc14a -> 0x9a15a0] solo hace
	// rc[0x1d] = rc[0x21] (mov rax, [rsi+0x108]; mov [rsi+0xe8], rax; ret): ni vertices ni indices ni programa. rc[0x1d]
	// es el bit 7 de mat+0x3f4 en la tabla de usuario; si el material lo usa, va al juego abajo (MPiel).
	if ((flags & 8u) != 0) return mal(MTeselado);   // (0xaba900: 0xa2a150; 0xabc100: sin indices propios)
	const uint64_t sub = subs + static_cast<uint64_t>(sub_i) * 0x48;
	uint64_t       anim = 0, part = 0, cmesh = 0;
	if (sub_i < 0 || !Lee(anim, sub + 0x38) || !Lee(part, sub + 0x20) || !Lee(cmesh, part + 0x70) || cmesh == 0) return mal(MOtro);
	// [Ghidra 0x9f80a0 / 0x9f8380] anim+0x1c / +0x20 = fotograma (rc[2]+0x78) de la ultima escritura de cada copia de los
	// vertices por fotograma. El juego usa la copia mas reciente: k = (+0x1c < +0x20), tabla en *(sub+0x30) + k*0x60 (+0x58;
	// el bit 2 de k solo cambia "prev", la posicion de k|2 es la de k). (12-09b) ORDEN de comprobaciones: antes "reescrita
	// en 2 fotogramas" salia ANTES de mirar el skinning, el VS y el PS, y las viejas llegaban al PS (fundido) y caian ahi;
	// ahora: skinning de GPU (solo existe en la GPU) -> al juego; vieja (ult + kMargen <= fot: el emulador ya hizo la copia
	// en la RAM) -> CopiaDe; reciente -> la FUENTE de su entrada 0xb de la cola (AnilloDe). Y despues todo lo demas.
	uint64_t vtab = cmesh + 0x238;
	bool     piel_sel = false; // (12-09p) submalla de skinning por la seleccion de 0xabbc90 (sin recalculo este fotograma)
	int      modo_v = 0; // 0 estatica (MallasPuras), 1 vieja (CopiaDe del destino), 2 reciente (anillo desde la fuente),
	                     // 3 skinning de GPU hecho en NATIVO este fotograma (salida de piel-sombras.h)
	uint32_t sello = 0, fot = 0, kcop = 0;
	if (anim != 0) {
		uint32_t st[2] {};
		if (!LeeN(st, anim + 0x1c, 8)) return mal(MOtro);
		const uint32_t ult = st[0] < st[1] ? st[1] : st[0];
		if (ult != 0) {
			if (!Lee(fot, static_cast<uint64_t>(s.rc[2]) + 0x78)) return mal(MOtro);
			// [Ghidra 0xabe8a0/0xabe910, 0xabeb80/0xabebf0] compute de skinning (0x9f8930 / 0x9f8b30) solo para los subs con
			// su bit en *(mesh+0x150)+8 / +0xc: esos vertices solo existen en la GPU -> al juego.
			uint64_t piel = 0;
			if (!Lee(piel, mesh + 0x150)) return mal(MOtro);
			if (piel != 0) {
				uint32_t mk[2] {};
				if (!LeeN(mk, piel + 8, 8)) return mal(MOtro);
				if ((((mk[0] | mk[1]) >> (static_cast<uint32_t>(sub_i) & 31u)) & 1u) != 0) modo_v = 3;
				// (12-09p) [Ghidra 0xabbbf0 / 0xabbc90] La mascara +8 / +0xc solo marca las submallas que se RECALCULAN en este
				// fotograma (0xabbc90 pone el bit solo si el sello < objetivo). Las de skinning son siempre las mismas:
				// sel = (mesh+0x198 >> 13 & 1) | 1 << mesh+0x14b | 1 << mesh+0x17c | (mesh+0x174 != 1.0f ? 1 << mesh+0x17d : 0)
				// (solo con *(mesh+0x150) != 0, 0xabbbf0). Su copia k la escribe UNICAMENTE el compute 0x9f8930 / 0x9f8b30
				// (0x9f8380 / DMA de la cola solo para las submallas con entrada 0xb; 0x9f8500 / entrada 0xc escribe la ranura
				// +0x40, no la posicion): entre dos recalculos el sello no cambia y la pose sigue en el VkBuffer de su ultimo
				// dispatch. Eran las animadas sin fuente, nunca vistas en la cola (436.356 draws): al camino de skinning.
				uint64_t piel0 = 0;
				uint32_t m198 = 0;
				uint8_t  b14b = 0, b17c = 0, b17d = 0;
				float    f174 = 1.0f;
				if (modo_v != 3 && Lee(piel0, piel) && piel0 != 0 && Lee(m198, mesh + 0x198) && Lee(b14b, mesh + 0x14b) &&
				    Lee(b17c, mesh + 0x17c) && Lee(b17d, mesh + 0x17d) && Lee(f174, mesh + 0x174)) {
					const uint32_t sel = ((m198 >> 13u) & 1u) | (1u << (b14b & 31u)) | (1u << (b17c & 31u)) |
					                     (!(f174 == 1.0f) ? (1u << (b17d & 31u)) : 0u); // (!=, o NaN: como 0xabbc90)
					if (((sel >> (static_cast<uint32_t>(sub_i) & 31u)) & 1u) != 0) {
						modo_v   = 3;
						piel_sel = true;
						g_skin_por_sel.fetch_add(1, std::memory_order_relaxed);
					}
				}
			}
			if (ult > fot) { // (sello de otro contador: al juego)
				if (modo_v == 3) g_skin_mot[SkSelloOtro].fetch_add(1, std::memory_order_relaxed);
				t_asitio = AsSello;
				return mal(modo_v == 3 ? MSkinGpu : MAnimada);
			}
			uint64_t copias = 0;
			if (!Lee(copias, sub + 0x30) || copias == 0) return mal(MOtro);
			kcop   = st[0] < st[1] ? 1u : 0u;
			vtab   = copias + kcop * 0x60u;
			sello  = ult;
			if (modo_v == 3) {
				// (12-09j) ult < fot: este fotograma NO se encolo el compute de esta submalla; la copia k mas reciente (la que
				// tambien lee el draw del juego: mismo k de arriba) tiene la pose de `ult`, en el MISMO VkBuffer de la cache que
				// escribio su ultimo dispatch. Leerla da exactamente lo que dibuja el juego: nativo (antes al juego = alternaba).
				if (ult != fot) g_skin_nat_sello_viejo.fetch_add(1, std::memory_order_relaxed);
			} else if (ult + kMargen <= fot) {
				modo_v = 1;
				k.anim_vieja.fetch_add(1, std::memory_order_relaxed);
			} else {
				modo_v = 2;
				k.anim_rec.fetch_add(1, std::memory_order_relaxed);
			}
		}
	}
	uint8_t est6c = 0;
	int32_t est68 = 0;
	if (!Lee(est6c, obj + 0x6c) || !Lee(est68, obj + 0x68)) return mal(MOtro);
	// (sin llamar a codigo del juego: 0x8b13f0 podria esperar / correr otros jobs; si no se sabe ya cargado, al juego)
	if (est6c != 0x0b && est68 == 0) return mal(MCarga);
	uint32_t bits = 0;
	// [Ghidra 0xab57d0] tabla de usuario = rc[0x16 + bit] EMPAQUETADA por cada bit de mat+0x3f4 (0x7f9cf0 popcount*8). Los
	// VS conocidos leen lista[0] (vertices, rc[0x16]), lista[1] (camara, rc[0x17]) y lista[2]+0x10 (filas de la
	// transformacion). lista[2] es el TERCER bit puesto: con 0x203 es b9 = rc[0x1f] (0xa2c160: *(item[5]+8), instancia); con
	// los materiales de "tabla" (b0 b1 b3 b4 b6 b8 [b9]) es b3 = rc[0x19] = *(mesh+0xa8) ([Ghidra 0xabc4b0: R9 = mesh+0xa8 ->
	// 0xabc100: rc[0x19] = *param_6]; 0xabc210 rellena ahi la matriz 3x4 de la malla desde mesh+0x38..+0x64). b4 = rc[0x1a]
	// (0xa84ee0: mat+0x4e8, constantes del material), b6 = rc[0x1c] (0x9f80a0 -> 0x9f6c10: *(sub+0x40)+8), b8 = rc[0x1e]: no
	// los lee el VS de posicion (el VS lo decide su hash abajo: si no es uno de los conocidos, al juego por "VS").
	if (!Lee(bits, mat + 0x3f4)) return mal(MOtro);
	bits &= 0x3ffu;
	if ((mflags & 0x10u) != 0 && (bits & 0x80u) != 0) return mal(MPiel); // (rc[0x1d] sustituido por 0x9a15a0)
	uint32_t ter = 0, n = 0;
	for (uint32_t b = 0; b < 10 && n < 3; ++b)
		if (((bits >> b) & 1u) != 0) ter = b, ++n;
	if ((bits & 3u) != 3u || n < 3 || (ter != 3u && ter != 9u)) {
		for (uint32_t b = 0; b < 10; ++b)
			if ((((bits ^ 0x203u) >> b) & 1u) != 0) k.bit_extra[b].fetch_add(1, std::memory_order_relaxed);
		return mal(MBits);
	}
	uint64_t itab = 0;
	if (ter == 9u) {
		if (ins == 0) return mal(MSinInst);
		if (!Lee(itab, ins + 8)) return mal(MInst);
	} else {
		uint64_t r19 = 0;
		if (!Lee(r19, mesh + 0xa8)) return mal(MInst);
		itab = r19 & 0xffffffffffffull; // (uint6 como 0xabc100)
	}
	if ((itab & M48) == 0) return mal(MInst);
	const uint64_t prog = mat + 0x78 + static_cast<uint64_t>(static_cast<uint32_t>(s.rc[0x27])) * 0x38;
	uint64_t       vs = 0, ps = 0;
	if (!Lee(vs, prog) || !Lee(ps, prog + 0x20)) return mal(MOtro);
	uint64_t    vh = 0, vcode = 0;
	uint32_t    vdw = 0;
	const Clase cv = ClaseDe(vs, false, &vh, &vdw, &vcode);
	const bool es9c5f = vh == 0x9c5f1fe2d67ef309ull;
	if (NativoLimpio() && es9c5f && !SombrasPurasSesgo::On()) { // (12-12 sesgo-9c5f: KYTY_SOMBRAS_9C5F=1 lo intenta nativo con el sesgo exacto) // (12-11i) zonas grandes sin causa hallada (log 112741): siempre al juego
		g_9c5f_al_juego.fetch_add(1, std::memory_order_relaxed);
		return mal(MVs);
	}
	int         v2 = -1; // (12-09k) VS2: programa traducido (rn-vs2-tablas.h) con su pipeline propio, sin texturas en el VS
	if (cv != CMatriz && cv != CCuat) {
		// (12-09n) gpu_rn_vs2p_* + Vs2Draw PROBADOS bit a bit contra el interprete del frente de onda (tools/rn/vs2/probar.sh,
		// MODO=P: un SSBO por flujo con el resto de desplazamiento de Vs2Draw, camara con registros 0, negativos y flujos
		// grandes al juego): fd43f583 y 4e6c93ac, 0 carriles distintos. Encendidos por defecto; KYTY_SOMBRAS_PURAS_VS2=0 los apaga.
		// (12-09p) 01e5b430 / 51962496 tambien: casos realistas (filas = matriz 3x4 + la anterior, pivote, viento) sin NaN,
		// 0 carriles distintos; texturas 3D por SombrasTex. "texturas 3D en el VS" = la textura aun no resuelta.
		static const bool vs2_ok = [] {
			const char* e = std::getenv("KYTY_SOMBRAS_PURAS_VS2");
			return e == nullptr || e[0] != '0';
		}();
		v2 = vs2_ok && RnVs2::On() ? RnVs2::ProgDe(vh, vdw) : -1;
		if (v2 >= 0 && (!VkListo() || g_vk.pipe_v2[v2] == VK_NULL_HANDLE)) v2 = -1;
		if (v2 < 0) {
			NotaVsDesc(vh, vdw, vcode);
			return mal(MVs);
		}
	}
	uint64_t vt = 0;
	uint32_t v[4] {};
	if (!Lee(vt, vtab + 0x58) || !LeeN(v, (vt & M48) + 0x10, sizeof(v))) return mal(MVert);
	uint64_t    ph = 0, pcode = 0;
	uint32_t    pdw = 0;
	const Clase cp = ClaseDe(ps, true, &ph, &pdw, &pcode);
	t_psh          = ph;
	int         tx = -1; // (12-09h) PS que muestrea: indice en kPsTex
	uint64_t    pk[10] {};
	uint32_t    np = 0;
	if (cp != CPsNulo) {
		if (cp < CPsFObj28) {
			tx = TexDe(ph, pdw);
			if (v2 >= 0 && tx >= 0) { // (12-09k) el VS2 de sombras-puras solo da la posicion: con un PS que muestrea, al juego
				g_v2_mot[V2PsTex].fetch_add(1, std::memory_order_relaxed);
				NotaPar(vh, ph, 0);
				return malps(PmPar);
			}
			if (tx < 0) {
				NotaPsDesc(ph, pdw, pcode);
				k.ps_desconocido.fetch_add(1, std::memory_order_relaxed);
				return malps(PmDesconocido);
			}
			if (!ParCompatible(vh, kPsTex[tx].tipo)) { // (lo que el PS lee de param0 no es lo que exporta este VS)
				g_tex_par.fetch_add(1, std::memory_order_relaxed);
				NotaPar(vh, ph, 1);
				NotaSemanticas(vs, ps, vh, ph);
				return malps(PmPar);
			}
		}
		// [Ghidra 0x9819d0] la MISMA tabla empaquetada va a todas las etapas (FUN_01d0cfd0 por etapa, param_2 igual): la
		// "lista del PS" es la del VS. Por cada bit de mat+0x3f4 su valor de rc, como lo deja 0xab57d0 para este draw:
		// b0 = la tabla de vertices (0x9f80a0: *(vtab+0x58)), b3 = *(mesh+0xa8) (0xabc100), b4 = *(u48)(mat+0x4e8) si
		// mat+0x510 != 0 (0xa84ee0; si es 0, rc[0x1a] es el de otro draw: al juego), b6 = *(u48)(*(sub+0x40 o
		// *(0x2f0a5f8)+0x580)+8) (0x9f80a0 -> 0x9f6c10), b9 = *(item[5]+8) (0xa2c160); b1 b2 b5 b7 b8 no los toca ningun
		// draw (0xab57d0/0xabc4b0/0xa84ee0): los del pase, ya en rc.
		const uint32_t np_max = tx >= 0 || cp == CPsFObj28 || cp == CPsFObj2C ? 6u : 4u; // (12-09h: los que muestrean leen hasta [5], el S#; 12-10m: TF)
		for (uint32_t b = 0; b < 10 && np < np_max; ++b) {
			if (((bits >> b) & 1u) == 0) continue;
			uint64_t x = static_cast<uint64_t>(s.rc[0x16 + b]);
			if (b == 0) x = vt;
			else if (b == 3) {
				if (!Lee(x, mesh + 0xa8)) return mal(MPs);
			} else if (b == 4) {
				int32_t m510 = 0;
				if (!Lee(m510, mat + 0x510) || m510 == 0 || !Lee(x, mat + 0x4e8)) {
					k.ps_sin_datos.fetch_add(1, std::memory_order_relaxed);
					return malps(PmDatos);
				}
			} else if (b == 6) {
				uint64_t p40 = 0, glob = 0;
				if (!Lee(p40, sub + 0x40)) return mal(MPs);
				if (p40 == 0 && (!Lee(glob, kEb + 0x2f0a5f8) || !Lee(p40, glob + 0x580))) return mal(MPs);
				if (!Lee(x, p40 + 8)) return mal(MPs);
			} else if (b == 9) {
				x = itab;
			}
			pk[np++] = x & M48;
		}
		bool activo = tx < 0;
		fade_k = 0, fade_a = 0;
		if (tx >= 0) {
			// (12-09h) PS que muestrea: sus datos al final (con la malla ya resuelta: lo que fija va a la lista)
		} else if (cp == CPsFInst) {
			// (render-nativo.h, 8db9a746: v_cmpx_ne_u32 0, +152 del elemento de la instancia en el V# de (lista PS)[2]+0x10;
			// instancia = s10 + instance_id = 0, como las filas del VS aqui)
			uint32_t pv[4] {}, g = 0;
			if (np < 3 || !LeeN(pv, pk[2] + 0x10, sizeof(pv)) || ((pv[1] >> 16u) & 0x3fffu) < 156u || pv[2] == 0 ||
			    !Lee(g, (pv[0] | (uint64_t {pv[1] & 0xffffu} << 32u)) + 152u)) {
				k.ps_sin_datos.fetch_add(1, std::memory_order_relaxed);
				return malps(PmDatos);
			}
			activo = g != 0;
			fade_k = 1, fade_a = (pv[0] | (uint64_t {pv[1] & 0xffffu} << 32u)) + 152u;
		} else {
			// (c490792e / 35152e90: s_cmp_lg_u32 0, [3]+0x28; a6f0b136 / 7b39ef45: [3]+0x2c; 35152e90 ademas v_cmp_le 1.0, [3]+0x54)
			uint32_t g = 0;
			float    tope = 0.0f;
			const bool con_tope = cp == CPsFTope || cp == CPsFTope2;
			if (np < 4 || !Lee(g, pk[3] + (cp == CPsFObj2C ? 0x2cu : 0x28u)) ||
			    (con_tope && !Lee(tope, pk[3] + (cp == CPsFTope2 ? 0x5cu : 0x54u)))) {
				k.ps_sin_datos.fetch_add(1, std::memory_order_relaxed);
				return malps(PmDatos);
			}
			activo = g != 0 || (cp == CPsFTope && 1.0f <= tope) || (cp == CPsFTope2 && tope >= 2.0f); // (todo muerto: al juego)
			fade_k   = cp == CPsFTope ? 4 : cp == CPsFTope2 ? 5 : cp == CPsFObj2C ? 3 : 2;
			fade_a   = pk[3];
		}
		if ((activo || NativoLimpio()) && tx < 0 && v2 < 0 && (cp == CPsFObj28 || cp == CPsFObj2C)) { // (12-11h: con LIMPIO siempre)
			// (12-10m) fundido por objeto ENCENDIDO: gpu_rn_sombras_ps.frag bit 1 (TF), con su VS de rel y UV; si no, al juego
			const int tf = TexDe(ph, pdw);
			if (tf >= 0 && np >= 6 && ParCompatible(vh, kPsTex[tf].tipo)) tx = tf, activo = false, fade_k = 0; // (TF: lo relee PsParams)
		}
		if (activo) {
			k.ps_fundido_activo.fetch_add(1, std::memory_order_relaxed);
			return malps(PmFundido);
		}
		if (NativoLimpio() && tx < 0 && fade_k != 0) {
			// (12-11h) fundido que se puede ENCENDER entre el job y el draw y que el nativo no sabe tramar (por instancia
			// 8db9a746/f792fc4f, o por objeto sin par VS compatible, p. ej. VS 9c5f1fe2 sin param0): lo dibuja SIEMPRE el
			// juego (tramado como debe). Nunca se salta ni aparece de golpe.
			g_fade_al_juego.fetch_add(1, std::memory_order_relaxed);
			return malps(PmFundido);
		}
		if (tx < 0) k.ps_sin_fundido.fetch_add(1, std::memory_order_relaxed);
	}
	const uint64_t vbase   = v[0] | (uint64_t {v[1] & 0xffffu} << 32u);
	const uint32_t vstride = (v[1] >> 16u) & 0x3fffu;
	Dib d;
	if (v2 >= 0) {
		// (12-09k) VS2: sus flujos (lista[0] = la tabla de vertices ESTATICA, la camara, la fila de la instancia) los describe
		// la tabla del traductor; solo la malla estatica (las animadas leen otra tabla: al juego como antes, por su motivo)
		if (modo_v != 0) {
			t_asitio = AsVs2;
			return mal(modo_v == 3 ? MSkinGpu : MAnimada);
		}
		if (!Vs2Draw(s, v2, bits, vt, cmesh, mesh, mat, sub, itab, d)) return mal(MVs);
	} else if (vstride != 12 || ((v[3] >> 12u) & 0x7fu) != 74u || (v[3] & 0x1ffu) != (4u | 5u << 3u | 6u << 6u) || v[2] == 0) return mal(MVert);
	uint32_t o[4] {};
	if (v2 >= 0) {
		// (VS2: las filas de la instancia ya van en su UBO por draw)
	} else if (!LeeN(o, (itab & M48) + (cv == CCuat ? 0x30u : 0x10u), sizeof(o))) {
		return mal(MInst);
	}
	const uint64_t obase = o[0] | (uint64_t {o[1] & 0xffffu} << 32u);
	if (v2 < 0 && (((o[1] >> 16u) & 0x3fffu) < (cv == CCuat ? 44u : 48u) || o[2] == 0)) return mal(MInst);
	if (v2 >= 0) {
	} else if (cv == CCuat) {
		uint32_t raw[11];
		d.fila = obase, d.cuat = true;
		if (!LeeN(raw, obase, sizeof(raw))) return mal(MInst);
		std::memcpy(&d.push[0], &raw[0], 12);
		for (uint32_t q = 0; q < 3; ++q) d.push[4 + q] = HalfAFloat(raw[4 + q]), d.push[8 + q] = HalfAFloat(raw[8 + q]);
		const uint32_t uno = 1; // (pad.x = 1: modo cuaternion de gpu_rn_sombras.vert)
		std::memcpy(&d.push[12], &uno, 4);
	} else if (d.fila = obase, !LeeN(d.push, obase, 48)) {
		return mal(MInst);
	}
	uint32_t iv1 = 0, m3e0 = 0;
	// (12-09m) ORDEN CORREGIDO: [Ghidra 0x914360] esi = +0x38 -> 0x1d0b070 (stub de sceAgcDcbDrawIndexOffset, ranura
	// 0x26d4008) segundo argumento = index_offset, edx = +0x3c tercero = index_count (agc.cpp: PM4 [2] offset, [3] count).
	// Antes se leia al reves: las submallas con inicio 0 salian como "cuenta 0" (sin dibujar: SOMBRA QUE FALTA) y las
	// demas dibujaban otro rango de indices (SOMBRA MAL).
	d.drw = drw, d.cmesh = cmesh, d.fade = fade_k, d.fade_a = fade_a;
	if (!Lee(iv1, cmesh + 8 + 4) || !Lee(d.inicio, drw + 0x38) || !Lee(d.cuenta, drw + 0x3c)) {
		g_c[s.c].indices_cuenta.fetch_add(1, std::memory_order_relaxed);
		return mal(MIndice);
	}
	if (d.cuenta == 0) {
		// [Ghidra 0xaba900 -> 0xac3580 -> 0x914360(ctx, 4, inicio *(item[4]+0x38), cuenta *(item[4]+0x3c))]: con cuenta 0 el juego
		// emite un DrawIndexOffset de 0 indices (nada en la profundidad). Nativo = no dibujar nada; lo demas de la
		// entrada (estado del material) no deja rastro en la cascada. Lo que 0xab57d0 hace con el objeto, igual.
		k.indices_cero.fetch_add(1, std::memory_order_relaxed);
		*reinterpret_cast<volatile uint8_t*>(obj + 0x6d) = 1;
		*reinterpret_cast<volatile uint8_t*>(obj + 0xa3) &= 0xfdu;
		return true;
	}
	d.isz = (iv1 & 0x3fff0000u) == 0x40000u ? 4u : 2u;
	if (!Lee(m3e0, mat + 0x3e0)) return mal(MOtro);
	if (!Rasterizado(s, m3e0 == 2 ? 2u : m3e0 == 1 ? 1u : 0u, d, es9c5f && SombrasPurasSesgo::On())) return mal(MRas);
	uint64_t                 ibytes = 0;
	const MallasPuras::Vista vi     = Reintenta([&] { return MallasPuras::BuscarRanura(cmesh, 0, &ibytes); }, g_esp_malla);
	if (!vi) {
		if (t_era_nat) g_malla_era_nat[5].fetch_add(1, std::memory_order_relaxed);
		// (12-09e) el bloque existe (alta en 0xaa06a0) pero con KYTY_MALLAS_PURAS=1 solo va al Preparer en el primer Lookup
		// del emulador: se pide ya desde aqui (lectura de la RAM del juego a su VkBuffer propio, en el Preparer).
		MallasPuras::PedirRanura(cmesh, 0);
		k.malla_ib.fetch_add(1, std::memory_order_relaxed);
		return mal(MMalla);
	}
	s.fijadas.push_back(vi.buffer);
	if ((uint64_t {d.inicio} + d.cuenta) * d.isz > ibytes || vi.offset % d.isz != 0) {
		g_c[s.c].indices_rango.fetch_add(1, std::memory_order_relaxed);
		return mal(MIndice);
	}
	d.ib = reinterpret_cast<VkBuffer>(RnSombras::BufferHandle(vi.buffer));
	d.io = vi.offset;
	{ // (12-11f) direccion de los indices del juego (0x9142c0(ctx, CMesh+8): base de 48 bits)
		uint32_t i0 = 0;
		if (Lee(i0, cmesh + 8)) d.e_ib = uint64_t {i0} | (uint64_t {iv1 & 0xffffu} << 32u), d.e_ibytes = ibytes;
	}
	const uint64_t vbytes = uint64_t {v[2]} * 12u;
	if ((modo_v == 1 || modo_v == 2) && PielSombras::Conocida(vbase, uint64_t {v[2]} * 12u)) {
		// (12-09j) "animada" cuya posicion es la SALIDA de un compute de skinning (piel-sombras la conoce por su base): sus
		// vertices solo existen en la GPU (0xabe120 no tiene entrada 0xb para ella: por eso FuenteDe nunca la tenia, log
		// 130829: copias 0, servidas 0, pedidas 267467). La mascara *(mesh+0x150)+8/+0xc no la marca; se trata como skinning.
		modo_v = 3;
		g_skin_nat_por_tabla.fetch_add(1, std::memory_order_relaxed);
	}
	if (v2 >= 0) {
		// (12-09k) VS2: sin vertex buffer; indices negativos (32 bits) leen la tabla de la camara, que no se liga: al juego
		if (RnVs2::kProgs[v2].cam != 0xff && d.isz == 4 && !SinNegativos(cmesh, d.inicio, d.cuenta)) {
			g_v2_mot[V2Negativos].fetch_add(1, std::memory_order_relaxed);
			return mal(MVs);
		}
		for (uint32_t f = 0; f < d.v2n; ++f) // (un VkBuffer no nulo solo para el control de abajo: el VS2 no liga vertex buffer)
			if (d.v2b[f] != VK_NULL_HANDLE) d.vb = d.v2b[f];
		if (d.vb == VK_NULL_HANDLE) return mal(MMalla);
	} else if (modo_v == 0) {
		const MallasPuras::Vista vv = Reintenta([&] { return MallasPuras::Buscar(vbase, vbytes); }, g_esp_malla); // (posicion estatica de la CMesh)
		if (!vv) {
			if (t_era_nat) g_malla_era_nat[std::min<uint32_t>(MallaNativa::EstadoRango(vbase, vbytes), 4u)].fetch_add(1, std::memory_order_relaxed);
			MallasPuras::Pedir(vbase, vbytes); // (12-09e) al Preparer ya, sin esperar al draw del emulador
			k.malla_vb.fetch_add(1, std::memory_order_relaxed);
			return mal(MMalla);
		}
		s.fijadas.push_back(vv.buffer);
		if (vv.offset % 4 != 0) {
			g_c[s.c].indices_vb.fetch_add(1, std::memory_order_relaxed);
			return mal(MIndice);
		}
		d.vb = reinterpret_cast<VkBuffer>(RnSombras::BufferHandle(vv.buffer));
		d.vo = vv.offset;
		d.e_vb = vbase, d.e_vbytes = vbytes;
	} else if (modo_v == 3) { // (skinning nativo de este fotograma: piel-sombras.h; si no hubo Alta, al juego)
		// Gate 1 (native/piel-pura-hecho.h, 71a30a437): la submalla (clave = base48 del V# de posicion de salida = vbase)
		// tuvo su skinning en el compute PROPIO en el ultimo fotograma del render o en el actual. Gate 2 (local/piel-sombras.h):
		// el skinning publico en ESTE fotograma del juego el VkBuffer estable que su dispatch escribe; ese dispatch va en la
		// DCB antes del ancla de la cascada (0xabe120 antes de 0xa13e60) y la barrera compute -> vertex esta al abrir la
		// lista. Sin los dos: al juego (nunca la pose de otro fotograma: sin parpadeo).
		// (12-09j) PUERTA NUEVA. Antes: PielPuraHecho(vbase).fotograma + 1 >= fr y Buscar con el mismo plazo. Fallaba por el
		// k: la base es la de la copia k (0x9f8380: k alterna 0/1 cada fotograma), asi que su ultimo dispatch fue hace DOS
		// fotogramas del juego, y el hilo de render va 0..2 fotogramas por detras del hilo del juego que graba la sombra:
		// fot_alta + 1 < fr casi la mitad de las veces -> al juego un fotograma si y otro no (las 311 alternancias skin_gpu).
		// Lo que de verdad asegura el resultado del juego: la sombra lee como vertex buffer el MISMO VkBuffer de la cache en
		// el que el compute de ESTE fotograma (en la DCB antes del ancla; barrera compute -> vertex al abrir la lista)
		// escribe la pose; mientras la cache no lo sustituya (Muere lo saca de la tabla), sea nativo o del emulador el
		// dispatch, la sombra ve la misma pose que el draw del juego. El plazo solo acota entradas muy viejas (kPielVentana).
		const uint64_t   fr    = PielPuraFotogramaRender();
		uint64_t         clave = 0;
		PielSombras::Por por   = PielSombras::Por::Ok;
		// (12-09p) piel_sel: la copia k no se reescribe hasta el proximo recalculo; el ultimo Alta de esa base es el de su
		// ultimo dispatch y el VkBuffer vale mientras no Muera: sin plazo (si no, al juego tras 120 fotogramas quieta = alterna)
		// (12-10m) SIN PLAZO tambien por la mascara: "salida vieja" era el 98 % de skin_gpu al juego (24899 de 25448 en el log
		// 20261210-070015-658, ~1 draw por pase en c0 y c1, 223 alternancias). El ultimo Alta de la base tiene mas de
		// kPielVentana fotogramas cuando el dispatch de este fotograma no pasa por Alta, pero escribe el MISMO rango de la GPU:
		// mientras Muere no lo saque, el VkBuffer de la tabla es el que lee el draw del juego (misma pose, 12-09j).
		(void)piel_sel;
		// (12-10za) era nativa y su salida murio (Muere -> re-pedida): espera corta a que el hilo de render la publique
		// (ResolverPedidas, ahora con ObtainBuffer como el draw del juego), en vez de fijarla al juego para siempre.
		// (12-10zb) la espera corta no conseguia NUNCA la salida (0 de 12 en el log 20261210-094952-537): ResolverPedidas
		// solo corre en el hilo de render al llegar al siguiente dispatch de skinning, que va DETRAS del juego. Ahora el
		// propio hilo del juego hace lo mismo que ResolverPedidas kObtener (ObtainBuffer + bufer registrado que cubre el
		// rango = el que leera el draw del juego, y donde el compute de este fotograma escribira la pose antes del ancla),
		// con el cerrojo del render acotado a 200 us. Sin esto la clave quedaba fija al juego para siempre (122 claves,
		// ~13 draws por pase en c2).
		// (12-10zd) Sin salida publicada (Por::Tabla): ya NO se espera ni se cae al juego, ni se toca la cache desde este hilo
		// (25e18b28e lo hacia con ObtainBuffer y colgo: 20261210-100838-930). El draw va a la lista como DIFERIDO: el hilo de
		// render, al ejecutar la lista en su ancla de la DCB (despues del compute de skinning de ESTE fotograma, sea nativo o
		// del emulador), resuelve el rango con ObtainBuffer + bufer registrado = lo que leeria ahi el draw del juego (misma
		// pose, mismo fotograma) y lo graba en un secundario propio tras la lista (profundidad GREATER_OR_EQUAL con escritura:
		// el orden no cambia el resultado). Asi un draw nativo nunca cae por skin_gpu 'sin salida'.
		if (NativoLimpio()) { // (12-11) sin tabla ni ventana: solo la salida de ESTE fotograma, en el ancla
			if (!PielPuraRenderListo()) return mal(MSkinGpu);
			d.vb = VK_NULL_HANDLE, d.vo = 0;
			d.tarde = true, d.t_base = vbase, d.t_bytes = vbytes;
			g_tarde_anot.fetch_add(1, std::memory_order_relaxed);
			g_limpio_skin.fetch_add(1, std::memory_order_relaxed);
		} else if (!PielSombras::Buscar(vbase, fr, vbytes, d.vb, d.vo, clave, ~uint64_t {0} >> 1u, &por)) {
			if (por == PielSombras::Por::Tabla && PielPuraRenderListo() && SombrasTardeOn()) {
				d.vb = VK_NULL_HANDLE, d.vo = 0;
				d.tarde = true, d.t_base = vbase, d.t_bytes = vbytes;
				g_tarde_anot.fetch_add(1, std::memory_order_relaxed);
			} else {
				const SkinMot sm = por == PielSombras::Por::Bytes ? SkBytes : por == PielSombras::Por::Vieja ? SkVieja : por == PielSombras::Por::Alinea ? SkAlinea : SkTabla;
				g_skin_mot[sm].fetch_add(1, std::memory_order_relaxed);
				t_asitio = AsSkin0 + static_cast<uint32_t>(sm);
				if (sm == SkTabla) MuestraClave(vbase, vbytes, anim, kcop, fr);
				return mal(MSkinGpu);
			}
		} else {
			s.pieles.push_back(clave);
		}
		g_skin_nat_ok.fetch_add(1, std::memory_order_relaxed);
		PielPuraHechoInfo pi;
		if (PielPuraHecho(vbase, &pi) && pi.fotograma != 0 && pi.nverts != 0 && pi.nverts < v[2]) { // (dispatch con menos vertices)
			g_skin_mot[SkNverts].fetch_add(1, std::memory_order_relaxed);
			t_asitio = AsSkin0 + SkNverts;
			return mal(MSkinGpu);
		}
	} else if (NativoLimpio()) { // (12-11) vieja o reciente SIN Copia propia: diferida al ancla (ObtainBuffer)
		if (!PielPuraRenderListo()) return mal(MAnimada);
		d.vb = VK_NULL_HANDLE, d.vo = 0;
		d.tarde = true, d.t_base = vbase, d.t_bytes = vbytes;
		g_tarde_anot.fetch_add(1, std::memory_order_relaxed);
		g_limpio_anim.fetch_add(1, std::memory_order_relaxed);
	} else { // (12-09c) vieja o reciente: Copia propia subida desde la FUENTE de la cola (nunca del destino en la RAM)
		// (12-09g) la fuente del fotograma `sello` anotada en GanchoCola (viva si es de este fotograma, o la copia propia
		// hecha entonces si una cascada la habia pedido); nunca el destino
		std::shared_ptr<std::vector<uint8_t>> hold;
		const uint64_t src = FuenteDe(sub, sello, fot, vbytes, hold);
		Copia* const   cp2 = CopiaDe(vbase, vbytes, anim, sello, fot, src, hold != nullptr);
		if (cp2 == nullptr) {
			// (12-10z) SIN FUENTE de ESTE fotograma (bytes distintos 3438 en el log 20261210-080628-220 = las 377
			// alternancias 'animada', 'sin sitio', otro hilo a la vez): el draw del juego lee el DESTINO de la copia de la
			// cola (vbase) en el bufer REGISTRADO de la cache, escrito por la GPU (CopyLinear, entrada 0xb de 0xabe120
			// [Ghidra 0xa16a20: 0xabe120 se llama antes de los jobs de las cascadas]) en la DCB ANTES del ancla de la
			// cascada: ese mismo VkBuffer, en el mismo punto, tiene la MISMA pose que dibuja el juego. Lo publica
			// ResolverPedidas (pielPura.inc) en piel-sombras; Asegurar (abajo, en cada animada nativa) lo deja pedido
			// desde el primer fotograma, asi que cuando falta la fuente ya esta en la tabla (sin plazo: vale mientras
			// la cache no Muera / Traspase el VkBuffer).
			uint64_t clave = 0;
			PielSombras::Asegurar(vbase, vbytes); // (si no esta: pedida con kSoloGpu, que Buscar no pisa)
			if (PielSombras::Buscar(vbase, PielPuraFotogramaRender(), vbytes, d.vb, d.vo, clave, ~uint64_t {0} >> 1u)) {
				s.pieles.push_back(clave);
				g_anim_por_cache.fetch_add(1, std::memory_order_relaxed);
			} else {
				if (src != 0) k.parpadeo[PSinSitio].fetch_add(1, std::memory_order_relaxed);
				k.anim_sin_fuente.fetch_add(1, std::memory_order_relaxed);
				if (src == 0) k.parpadeo[PVieja].fetch_add(1, std::memory_order_relaxed);
				t_asitio = src == 0 ? AsSinFuente : AsSinSitio;
				return mal(MAnimada);
			}
		} else {
			s.copias.push_back(cp2);
			d.vb = cp2->buf;
			d.vo = 0;
			PielSombras::Asegurar(vbase, vbytes); // (12-10z) la via de la cache lista para el fotograma en que falte la fuente
		}
	}
	if ((d.vb == VK_NULL_HANDLE && !d.tarde) || d.ib == VK_NULL_HANDLE) return mal(MMalla);
	bool um_releer = false; // (12-12 anota-umbral)
	if (tx >= 0) {
		// (12-09h) Lo que el PS lee, como cada uno lo lee (ver kPsTex): [1] = pk[1] (bufer de camara de la GPU: el T# del
		// ruido en +0xa00 lo escribe la CPU ahi), [2] = pk[2], [3] = pk[3], [5] = pk[5]; camara[0x6ac] del bloque de la
		// vista (rc[0x20]: lo que la DCB copia a [1] antes de esta cascada). Instancia 0 (s10 = 0, como las filas del VS).
		const PsTex& pt = kPsTex[tx];
		const auto   sin_datos = [&]() {
            g_tex_datos.fetch_add(1, std::memory_order_relaxed);
            return malps(PmDatos);
		};
		if (np < 6) return sin_datos();
		float    f[12] {};
		uint32_t flags = 0;
		bool     ruido = false, alfa = false;
		// (12-12 anota-umbral) Con LIMPIO y un PS que puede encender el ruido, el ancla RELEE todos los parametros del PS
		// (y con GD2 el umbral lo lee la GPU por direccion): el umbral del LOD leido aqui no se usa. Esa tabla esta en
		// paginas vigiladas por la GPU -> lectura por ventana (~20 us cada una, log 115743: 386.6 us por ancla en este
		// gancho). No se lee al anotar; si el draw acaba sin ancla (no tarde), se relee entero abajo como antes.
		t_um_omitir = NativoLimpio() && PsPuedeRuido(pt) && Gd2(); // (solo con KYTY_SOMBRAS_GD2, en vivo en el A/B)
		t_um_dir    = 0;
		const bool ps_ok = PsParams(pt, pk, static_cast<uint64_t>(s.rc[0x20]) & M48, f, flags, ruido, alfa);
		t_um_omitir = false;
		um_releer   = t_um_dir != 0;
		t_um_dir    = 0;
		if (!ps_ok) return sin_datos();
		const bool ruido_dato = ruido; // (12-11e)
		if (NativoLimpio() && PsPuedeRuido(pt)) ruido = true;
		uint32_t tn[8] {}, sn[4] {}, ta[8] {}, sa[4] {};
		if (alfa) {
			if (!LeeN(ta, pk[3] + pt.tex, sizeof(ta)) || !LeeN(sa, pk[5] + 0x170, sizeof(sa))) return sin_datos();
		}
		if (ruido && (!LeeN(tn, pk[1] + 0xa00, sizeof(tn)) || !LeeN(sn, pk[5] + 0xb0, sizeof(sn)))) return sin_datos();
		(void)ruido_dato;
		if (flags != 0 || ruido) { // (12-11e: con LIMPIO tambien si solo PUEDE encenderse en el ancla)
			uint32_t uvv[4] {}, eb = 0;
			// (la transicion de la textura la hace el emulador en su primario: solo en hibrido)
			if (!RnEnvio::Hibrido() || !VkListo() || !LeeN(uvv, (vt & M48) + 0x40, sizeof(uvv))) return sin_datos();
			const int      pu  = UvPipe(uvv[3], eb);
			const uint64_t uvb = uvv[0] | (uint64_t {uvv[1] & 0xffffu} << 32u);
			const uint32_t uvs = (uvv[1] >> 16u) & 0x3fffu;
			if (pu < 0 || g_vk.pipe_t[pu] == VK_NULL_HANDLE || uvs < eb || uvv[2] < v[2] || uvb == 0) {
				g_tex_uv.fetch_add(1, std::memory_order_relaxed);
				return malps(PmUv);
			}
			const uint64_t           uvbytes = uint64_t {uvv[2] - 1u} * uvs + eb;
			const MallasPuras::Vista vu      = Reintenta([&] { return MallasPuras::Buscar(uvb, uvbytes); }, g_esp_malla);
			if (!vu) {
				MallasPuras::Pedir(uvb, uvbytes);
				k.malla_vb.fetch_add(1, std::memory_order_relaxed);
				return mal(MMalla);
			}
			s.fijadas.push_back(vu.buffer);
			if (vu.offset % 4 != 0) return mal(MIndice);
			d.uvb = reinterpret_cast<VkBuffer>(RnSombras::BufferHandle(vu.buffer));
			d.uvo = vu.offset;
			d.uvs = uvs;
			if (d.uvb == VK_NULL_HANDLE) return mal(MMalla);
			if (ruido && (d.t_ruido = TexCasDe(s, tn, sn)) < 0) return malps(PmTextura);
			if (ruido) std::memcpy(d.t_ru, tn, 32);
			if (alfa) std::memcpy(d.t_al, ta, 32);
			if (alfa && (d.t_alfa = TexCasDe(s, ta, sa)) < 0) return malps(PmTextura);
			d.pipe_t = pu;
			std::memcpy(&d.push[16], f, sizeof(f));
			d.clase = 1u + static_cast<uint32_t>(tx);
			d.ps_tx = tx;
			for (int q = 0; q < 6; ++q) d.ps_pk[q] = pk[q];
			d.ps_cam = static_cast<uint64_t>(s.rc[0x20]) & M48;
		}
	}
	if (d.tarde && d.v2 >= 0) { // (12-10zd: el VS2 no se graba diferido; no pasa con skin_gpu, por si acaso)
		g_skin_mot[SkTabla].fetch_add(1, std::memory_order_relaxed);
		t_asitio = AsSkin0 + SkTabla;
		return mal(MSkinGpu);
	}
	g_nat_clase[d.clase].fetch_add(1, std::memory_order_relaxed);
	if (v2 >= 0 || vh == 0x0e82b5e2d42d908bull || vh == 0x4898d9a2e7a51604ull || vh == 0xb25135658f777dccull) NotaDesc(g_nat_vs, vh, vdw); // (12-09k)
	d.vh  = vh;
	d.via = static_cast<uint8_t>(modo_v);
	if (NativoLimpio() && d.v2 < 0 && PielPuraRenderListo()) d.tarde = true; // (12-11d) todo al ancla: filas leidas alli
	if (um_releer && !d.tarde && d.ps_tx >= 0) { // (12-12 anota-umbral) sin ancla: los parametros de siempre (con el umbral)
		float    f2[12] {};
		uint32_t fl2 = 0;
		bool     ru2 = false, al2 = false;
		if (!PsParams(kPsTex[d.ps_tx], d.ps_pk, d.ps_cam, f2, fl2, ru2, al2)) {
			g_tex_datos.fetch_add(1, std::memory_order_relaxed);
			return malps(PmDatos);
		}
		std::memcpy(&d.push[16], f2, sizeof(f2));
		g_um_anota[1].fetch_add(1, std::memory_order_relaxed);
	} else if (um_releer) {
		g_um_anota[0].fetch_add(1, std::memory_order_relaxed);
	}
	s.dib.push_back(d);
	if (modo_v == 1) k.anim_vieja_nat.fetch_add(1, std::memory_order_relaxed);
	if (modo_v == 2) k.anim_rec_nat.fetch_add(1, std::memory_order_relaxed);
	// lo que 0xab57d0 hace con el objeto de una entrada que dibuja (sin carga: decidido arriba)
	*reinterpret_cast<volatile uint8_t*>(obj + 0x6d) = 1;
	*reinterpret_cast<volatile uint8_t*>(obj + 0xa3) &= 0xfdu;
	return true;
}

// ---- (12-09i, PARPADEO) decision ESTABLE por draw entre fotogramas ----
// Un mismo draw (objeto, malla, submalla, cascada) que un fotograma va en nativo y el siguiente al juego (o al reves)
// parpadea: los dos caminos no dan exactamente los mismos texeles de profundidad. Si un draw que iba en nativo cae al
// juego, se queda en el juego kPegajoso fotogramas seguidos (el doble en cada recaida, hasta kPegajosoMax), en vez de
// alternar a saltos. Contador de ALTERNANCIAS por motivo (cambios respecto al fotograma anterior) para el log.
struct Estab {
	uint32_t fot = 0, juego_hasta = 0;
	uint8_t  caidas = 0, cambios = 0; // (12-10z) cambios nativo <-> juego en fotogramas seguidos (vida de la clave)
	uint8_t  listos = 0;              // (12-10za) fotogramas SEGUIDOS en que el nativo estaba listo sin ser aun nativo
	bool     nat    = false;
	bool     promo  = false; // (12-10za) ya paso juego -> nativo una vez (la promocion unica)
};
struct Estabs {
	std::mutex                          mx;
	std::unordered_map<uint64_t, Estab> m;
	uint32_t                            poda = 0;
	std::atomic<uint64_t>               alt[MotivosN + 1] {}; // ([MotivosN] = de juego a nativo)
	std::atomic<uint64_t>               retenidos {0}, caidas {0};
	std::atomic<uint64_t>               fijadas[MotivosN + 1] {}; // (12-10z) claves fijadas al juego por su motivo
	std::atomic<uint64_t>               vueltas {0};
	std::atomic<uint64_t>               estable {0}; // (12-10z) tercer cambio o mas de una misma clave (tiene que ser 0)              // (12-10z) vuelta a nativo de una clave que cayo (0)
	std::atomic<uint64_t>               cascada_draws {0}, cascada_n {0}; // (12-10z) devueltas enteras al juego
	std::atomic<uint64_t>               promos {0}, aplazados {0}; // (12-10za) promociones unicas juego -> nativo; draws listos aplazados
	std::atomic<uint32_t>               muestras {0};               // (12-10za) muestras de ALTERNANCIA EN ESTADO ESTABLE
	std::atomic<uint64_t>               tras_hueco {0};             // (12-10zg) caidas tras hueco fijadas al juego
	std::atomic<uint32_t>               muestras_h {0};
};
// (12-10za) PROMOCION UNICA: una clave que aun no fue nativa empieza en el juego y pasa a nativo solo tras kListos
// fotogramas SEGUIDOS con el nativo listo (salida de skinning publicada, malla subida, textura...). Asi lo que esta a medio
// llegar (primera vez de una malla, skinning aun sin publicar) no entra en nativo para caer al fotograma siguiente.
constexpr uint8_t kListos = 2;
Estabs             g_es;
// (12-09j) RETENCION CORTA y solo donde el resultado puede ser distinto. Log 130829: 30..960 fotogramas doblando en cada
// recaida dejaban 269.856 draws retenidos en el juego. El parpadeo venia de alternar con resultados DISTINTOS (pose de otro
// fotograma); si el nativo da lo mismo que el juego (posicion exacta, mismo PS), alternar no se ve. Retienen solo las caidas
// cuya causa es la POSE (animada: fuente de otro fotograma; skin_gpu: salida no localizable), 8 fotogramas fijos, sin
// doblar. Las caidas transitorias (textura ocupada, malla aun subiendose, PS/VS, carga...) no retienen.

bool Anotar(Cas& s, uint64_t e) {
	uint64_t item = 0, it[3] {};
	int32_t  sub_i = 0;
	uint32_t fot   = 0;
	if (!Lee(item, e + 8) || !LeeN(it, item, sizeof(it)) || !Lee(sub_i, e + 0x14) || !Lee(fot, static_cast<uint64_t>(s.rc[2]) + 0x78) || fot == 0)
		return AnotarDraw(s, e);
	uint64_t clave = 0xcbf29ce484222325ull;
	for (const uint64_t x: {it[0], it[2], static_cast<uint64_t>(static_cast<uint32_t>(sub_i)), static_cast<uint64_t>(s.c)})
		clave = (clave ^ x) * 0x100000001b3ull;
	Estab ant;
	{
		std::lock_guard lk(g_es.mx);
		if (fot >= g_es.poda + 600u || fot < g_es.poda) {
			g_es.poda = fot;
			for (auto i = g_es.m.begin(); i != g_es.m.end();) i = (i->second.fot + 600u < fot || i->second.fot > fot) ? g_es.m.erase(i) : std::next(i);
		}
		auto& st = g_es.m[clave];
		ant      = st;
		if (st.juego_hasta > fot) { // (retenido en el juego: sin alternar)
			st.fot = fot, st.nat = false;
			g_es.retenidos.fetch_add(1, std::memory_order_relaxed);
			return false;
		}
	}
	t_mot          = MOtro;
	t_asitio       = AsN;
	t_era_nat          = ant.nat && ant.fot != 0 && ant.fot != fot && ant.fot + 1u >= fot;
	t_fot              = fot;
	const size_t n_dib = s.dib.size();
	bool         nat   = AnotarDraw(s, e);
	t_era_nat          = false;
	const bool seguido = ant.fot != 0 && ant.fot != fot && ant.fot + 1u >= fot;
	std::lock_guard lk(g_es.mx);
	Estab&          st = g_es.m[clave];
	if (ant.fot == fot) { // (la misma clave otra vez en este fotograma: lo que ya se decidio)
		if (nat && !ant.nat && s.dib.size() > n_dib) s.dib.resize(n_dib), nat = false;
		return nat;
	}
	if (!ant.nat && !ant.promo) { // (12-10za) aun sin promocionar: al juego hasta kListos fotogramas seguidos listos
		st.listos = nat ? static_cast<uint8_t>(seguido && ant.listos != 0 ? std::min<uint32_t>(ant.listos + 1u, 255u) : 1u) : 0u;
		if (nat && st.listos < kListos) {
			if (s.dib.size() > n_dib) s.dib.resize(n_dib); // (lo fijado va a la lista y se suelta al reciclarla: sin coste)
			g_es.aplazados.fetch_add(1, std::memory_order_relaxed);
			nat = false;
		} else if (nat) {
			st.promo = true;
			g_es.promos.fetch_add(1, std::memory_order_relaxed);
		}
	}
	if (seguido && ant.nat != nat) {
		st.cambios = static_cast<uint8_t>(st.cambios < 255 ? st.cambios + 1 : 255);
		if (st.cambios > 2) {
			g_es.estable.fetch_add(1, std::memory_order_relaxed); // (juego -> nativo al cargar, nativo -> juego fijo: 2)
			if (g_es.muestras.fetch_add(1, std::memory_order_relaxed) < 8u) // (12-10za) diagnostico de las que quedan
				std::printf("[sombras-puras] (12-10za) ALTERNANCIA ESTABLE: clave %016llx cascada %d cambios %u a %s motivo %s | ant fot %u "
				            "nat %d caidas %u promo %d | fot %u\n", static_cast<unsigned long long>(clave), s.c, st.cambios,
				            nat ? "nativo" : "juego", nat ? "-" : kMotivo[t_mot], ant.fot, ant.nat ? 1 : 0, ant.caidas, ant.promo ? 1 : 0, fot);
		}
		g_es.alt[nat ? MotivosN : t_mot].fetch_add(1, std::memory_order_relaxed);
		if (!nat && (t_mot == MAnimada || t_mot == MSkinGpu)) g_alt_sitio[t_asitio < AsN ? t_asitio : AsN].fetch_add(1, std::memory_order_relaxed);
		if (!nat && t_mot == MPs) { // (12-09k) alternancias de PS por motivo y por hash
			g_alt_ps[t_psmot].fetch_add(1, std::memory_order_relaxed);
			NotaDesc(g_alt_psh, t_psh, 0);
		}
	}
	// (12-10zg) Tambien la caida TRAS UN HUECO (la clave no se dibujo uno o mas fotogramas y reaparece en el juego): antes
	// no se fijaba (exigia fotograma seguido), volvia a nativo al siguiente y la caida seguida despues contaba como 3.er
	// cambio (log 20261210-215814-622 l. 74229-74230: claves 1781dbd707e2254f c1 y 253dfda6eea9b522 c2, motivo VS, caidas 0).
	const bool fue_nat = ant.nat || ant.promo;
	if (!nat && fue_nat && st.juego_hasta != ~uint32_t {0} && !(ant.nat && seguido)) {
		g_es.tras_hueco.fetch_add(1, std::memory_order_relaxed);
		if (g_es.muestras_h.fetch_add(1, std::memory_order_relaxed) < 8u)
			std::printf("[sombras-puras] (12-10zg) CAIDA TRAS HUECO fijada al juego: clave %016llx cascada %d motivo %s | ant fot %u nat %d "
			            "promo %d cambios %u | fot %u\n", static_cast<unsigned long long>(clave), s.c, kMotivo[t_mot], ant.fot,
			            ant.nat ? 1 : 0, ant.promo ? 1 : 0, st.cambios, fot);
		st.caidas      = static_cast<uint8_t>(st.caidas < 255 ? st.caidas + 1 : 255);
		st.juego_hasta = ~uint32_t {0};
		g_es.caidas.fetch_add(1, std::memory_order_relaxed);
		g_es.fijadas[t_mot].fetch_add(1, std::memory_order_relaxed);
	} else if (!nat && st.nat && st.fot + 1u >= fot) {
		// (12-10z, PARPADEO = 0) REGLA: un draw que ya fue nativo SE QUEDA nativo; si aun asi cae (todos los caminos de abajo
		// tienen ya su via de ESTE fotograma: bufer de la cache que lee el draw del juego, espera acotada del cerrojo, ...),
		// el caso es imposible en nativo para ESTE draw y queda en el juego DE FORMA PERMANENTE (mientras la clave viva; la
		// poda la quita tras 600 fotogramas sin dibujarse). Antes: retencion de 8..4096 fotogramas y vuelta a nativo = una
		// alternancia por cada reintento (log 20261210-080628-220: animada 377, skin_gpu 214, PS 107, sin_malla 63, VS 8).
		// Asi cada draw cambia como mucho UNA vez en toda su vida: 0 alternancias en estado estable.
		st.caidas      = static_cast<uint8_t>(st.caidas < 255 ? st.caidas + 1 : 255);
		st.juego_hasta = ~uint32_t {0};
		g_es.caidas.fetch_add(1, std::memory_order_relaxed);
		g_es.fijadas[t_mot].fetch_add(1, std::memory_order_relaxed);
	}
	if (nat && !ant.nat && ant.caidas != 0) g_es.vueltas.fetch_add(1, std::memory_order_relaxed); // (tiene que ser 0)
	st.fot = fot, st.nat = nat;
	return nat;
}

void SoltarTodas(Cas& s) {
	for (void* b: s.fijadas) MallasPuras::Soltar(b);
	s.fijadas.clear();
	for (void* c: s.copias) CopiaSoltar(c);
	s.copias.clear();
	for (uint64_t c: s.pieles) PielSombras::Soltar(c);
	s.pieles.clear();
	if (!s.tex_en_lista)
		for (const TexCas& t: s.tex) SombrasTex::Soltar(t.x.id);
	s.tex.clear();
}
void PielSoltar(void* p) { PielSombras::Soltar(reinterpret_cast<uint64_t>(p)); }
void TexSoltar(void* p) { SombrasTex::Soltar(static_cast<uint32_t>(reinterpret_cast<uintptr_t>(p))); }

// (12-10zd) Draws de skin_gpu cuya salida resuelve el HILO DE RENDER al ejecutar la lista (RnEnvio::Llamada).
// ---- (12-11) KYTY_SOMBRAS_VERIFICA: consultas de oclusion por draw (ver Verifica()) ----
namespace Ver {
constexpr uint32_t kN = 32768;
struct Info {
	uint64_t vh;
	uint8_t  via, clase, tarde, bias;
};
// (12-11b) desglose: por via (estatica/vieja/reciente/skinning) x (en la lista / diferido al ancla), por VS, y cuantas
// muestras da cada draw distinto (pocas = bordes de triangulo por redondeo; miles = geometria de otra pose)
struct Est {
	uint64_t comp = 0, dist = 0, mues = 0, max = 0, dist_bias = 0;
};
Est                                g_via[4][2];
std::unordered_map<uint64_t, Est>  g_vs;
uint64_t                           g_hist[5] {}; // muestras por draw distinto: 1-4, 5-32, 33-256, 257-4096, >4096
inline int Cubo(uint64_t m) { return m <= 4 ? 0 : m <= 32 ? 1 : m <= 256 ? 2 : m <= 4096 ? 3 : 4; }
struct Pend {
	uint32_t          base = 0, n = 0;
	int               c    = 0;
	uint64_t          edad = 0;
	std::vector<bool> usado;
	std::vector<Info> info;
};
struct Estado {
	std::mutex       mx;
	bool             hecho = false;
	VkQueryPool      pool  = VK_NULL_HANDLE;
	uint32_t         next  = 0;
	std::deque<Pend> pend;
	uint64_t         vueltas = 0;
};
Estado                g_v;
std::atomic<uint64_t> g_comp[4] {}, g_dist[4] {}, g_muestras[4] {}, g_perdidas {0}, g_primero_vh {0};
std::atomic<uint32_t> g_primero_via {0}, g_primero_c {9}, g_primero_clase {0}, g_primero_tarde {0};
std::atomic<uint64_t> g_primero_muestras {0};
std::atomic<int64_t>  g_ult_ns {0};

bool Pool() { // (con g_v.mx)
	if (g_v.hecho) return g_v.pool != VK_NULL_HANDLE;
	g_v.hecho     = true;
	const auto& D = RnEnvio::D();
	if (D.vkCreateQueryPool == nullptr || D.vkCmdBeginQuery == nullptr || D.vkCmdEndQuery == nullptr || D.vkCmdResetQueryPool == nullptr ||
	    D.vkGetQueryPoolResults == nullptr) {
		std::printf("[sombras-verifica] sin funciones de consultas en el dispatcher: verificacion APAGADA\n");
		return false;
	}
	VkQueryPoolCreateInfo qi {VK_STRUCTURE_TYPE_QUERY_POOL_CREATE_INFO};
	qi.queryType  = VK_QUERY_TYPE_OCCLUSION;
	qi.queryCount = kN;
	if (D.vkCreateQueryPool(RnEnvio::g_dev.device, &qi, nullptr, &g_v.pool) != VK_SUCCESS) g_v.pool = VK_NULL_HANDLE;
	std::printf("[sombras-verifica] pool de %u consultas de oclusion: %s\n", kN, g_v.pool != VK_NULL_HANDLE ? "SI" : "NO");
	return g_v.pool != VK_NULL_HANDLE;
}
// Reserva n consultas seguidas y graba su reset (FUERA del render pass). UINT32_MAX: sin verificacion para esta lista.
uint32_t Reservar(VkCommandBuffer cb, const Dib* dib, size_t n, bool solo_tarde, int c) {
	if (n == 0 || n > kN / 4) return UINT32_MAX;
	std::lock_guard lk(g_v.mx);
	if (!Pool()) return UINT32_MAX;
	if (g_v.next + n > kN) g_v.next = 0, ++g_v.vueltas;
	const uint32_t base = g_v.next;
	g_v.next += static_cast<uint32_t>(n);
	for (auto it = g_v.pend.begin(); it != g_v.pend.end();) // (pisadas sin leer: perdidas, nunca se leen mal)
		if (it->base < base + n && base < it->base + it->n) {
			g_perdidas.fetch_add(1, std::memory_order_relaxed);
			it = g_v.pend.erase(it);
		} else
			++it;
	Pend p;
	p.base = base, p.n = static_cast<uint32_t>(n), p.c = c, p.edad = 0;
	p.usado.assign(n, false);
	p.info.resize(n);
	for (size_t i = 0; i < n; ++i) {
		p.info[i] = {dib[i].vh, dib[i].via, static_cast<uint8_t>(dib[i].clase), static_cast<uint8_t>(dib[i].tarde ? 1 : 0),
		             static_cast<uint8_t>(dib[i].bias != 0 ? 1 : 0)};
		p.usado[i] = (solo_tarde ? dib[i].tarde : !dib[i].tarde) && dib[i].vb != VK_NULL_HANDLE; // (los tarde los mide GrabarTarde, en su propio rango)
	}
	g_v.pend.push_back(std::move(p));
	RnEnvio::D().vkCmdResetQueryPool(cb, g_v.pool, base, static_cast<uint32_t>(n));
	return base;
}
// Alrededor de cada draw nativo en verificacion: sin escritura, GREATER y sesgo -2 (tolerancia), consulta PRECISA.
void Antes(VkCommandBuffer cb, const Dib& d, uint32_t q) {
	const auto& D = RnEnvio::D();
	D.vkCmdSetDepthWriteEnable(cb, VK_FALSE);
	D.vkCmdSetDepthCompareOp(cb, VK_COMPARE_OP_GREATER);
	D.vkCmdSetDepthBiasEnable(cb, VK_TRUE);
	D.vkCmdSetDepthBias(cb, (d.bias != 0 ? d.cte : 0.0f) - 2.0f, d.bias != 0 ? d.clamp : 0.0f, d.bias != 0 ? d.pend : 0.0f);
	D.vkCmdBeginQuery(cb, g_v.pool, q, VK_QUERY_CONTROL_PRECISE_BIT);
}
void Despues(VkCommandBuffer cb, uint32_t q) { RnEnvio::D().vkCmdEndQuery(cb, g_v.pool, q); }
// Hilo del juego, una vez por fotograma (cascada 0): lee lo disponible sin esperar; linea cada 5 s.
void Leer() {
	{
		std::lock_guard lk(g_v.mx);
		if (g_v.pool == VK_NULL_HANDLE) return;
		const auto& D = RnEnvio::D();
		std::vector<uint64_t> r;
		for (auto it = g_v.pend.begin(); it != g_v.pend.end();) {
			Pend& p = *it;
			r.assign(size_t {p.n} * 2u, 0);
			(void)D.vkGetQueryPoolResults(RnEnvio::g_dev.device, g_v.pool, p.base, p.n, r.size() * 8u, r.data(), 16,
			                              VK_QUERY_RESULT_64_BIT | VK_QUERY_RESULT_WITH_AVAILABILITY_BIT);
			bool listo = true;
			for (uint32_t i = 0; i < p.n && listo; ++i)
				if (p.usado[i] && r[2 * i + 1] == 0) listo = false;
			if (!listo) {
				if (++p.edad > 120) { // (lista descartada o draw sin vb: nunca disponible)
					g_perdidas.fetch_add(1, std::memory_order_relaxed);
					it = g_v.pend.erase(it);
				} else
					++it;
				continue;
			}
			for (uint32_t i = 0; i < p.n; ++i) {
				if (!p.usado[i]) continue;
				g_comp[p.c & 3].fetch_add(1, std::memory_order_relaxed);
				Est& ev = g_via[p.info[i].via & 3][p.info[i].tarde & 1];
				Est& es = g_vs[p.info[i].vh];
				++ev.comp, ++es.comp;
				if (r[2 * i] == 0) continue;
				for (Est* e: {&ev, &es}) {
					++e->dist, e->mues += r[2 * i], e->max = std::max<uint64_t>(e->max, r[2 * i]);
					if (p.info[i].bias != 0) ++e->dist_bias;
				}
				++g_hist[Cubo(r[2 * i])];
				g_dist[p.c & 3].fetch_add(1, std::memory_order_relaxed);
				g_muestras[p.c & 3].fetch_add(r[2 * i], std::memory_order_relaxed);
				if (g_primero_c.load(std::memory_order_relaxed) == 9) {
					g_primero_c.store(static_cast<uint32_t>(p.c), std::memory_order_relaxed);
					g_primero_vh.store(p.info[i].vh, std::memory_order_relaxed);
					g_primero_via.store(p.info[i].via, std::memory_order_relaxed);
					g_primero_clase.store(p.info[i].clase, std::memory_order_relaxed);
					g_primero_tarde.store(p.info[i].tarde, std::memory_order_relaxed);
					g_primero_muestras.store(r[2 * i], std::memory_order_relaxed);
				}
			}
			it = g_v.pend.erase(it);
		}
	}
	const int64_t ahora = static_cast<int64_t>(RnEnvio::AhoraNs());
	if (ahora - g_ult_ns.load(std::memory_order_relaxed) < 5'000'000'000ll) return;
	g_ult_ns.store(ahora, std::memory_order_relaxed);
	static const char* const kVia[4] = {"estatica", "vieja", "reciente", "skinning"};
	for (int c = 0; c < 4; ++c)
		std::printf("[sombras-verifica] cascada %d: draws comprobados %llu, con pixeles distintos %llu (tiene que ser 0), muestras "
		            "distintas %llu\n",
		            c, static_cast<unsigned long long>(g_comp[c].load()), static_cast<unsigned long long>(g_dist[c].load()),
		            static_cast<unsigned long long>(g_muestras[c].load()));
	if (g_primero_c.load() != 9)
		std::printf("[sombras-verifica] PRIMERO que difiere: cascada %u, VS 0x%016llx, via %s%s, clase PS %u, %llu muestras\n",
		            g_primero_c.load(), static_cast<unsigned long long>(g_primero_vh.load()), kVia[g_primero_via.load() & 3],
		            g_primero_tarde.load() != 0 ? " (diferido al ancla)" : "", g_primero_clase.load(),
		            static_cast<unsigned long long>(g_primero_muestras.load()));
	std::printf("[sombras-verifica] rangos perdidos sin leer %llu (no cuentan como iguales)\n", static_cast<unsigned long long>(g_perdidas.load()));
	{
		std::lock_guard lk(g_v.mx);
		static const char* const kV[4] = {"estatica", "vieja", "reciente", "skinning"};
		std::printf("[sombras-verifica] por via (comprobados / distintos / muestras / max por draw / distintos con sesgo):");
		for (int v = 0; v < 4; ++v)
			for (int t = 0; t < 2; ++t) {
				const Est& e = g_via[v][t];
				if (e.comp == 0) continue;
				std::printf(" %s%s %llu/%llu/%llu/%llu/%llu |", kV[v], t != 0 ? "(ancla)" : "", static_cast<unsigned long long>(e.comp),
				            static_cast<unsigned long long>(e.dist), static_cast<unsigned long long>(e.mues),
				            static_cast<unsigned long long>(e.max), static_cast<unsigned long long>(e.dist_bias));
			}
		std::printf("\n[sombras-verifica] muestras por draw distinto: 1-4 %llu, 5-32 %llu, 33-256 %llu, 257-4096 %llu, >4096 %llu "
		            "(pocas = bordes por redondeo del VS; muchas = otra pose / otra matriz)\n",
		            static_cast<unsigned long long>(g_hist[0]), static_cast<unsigned long long>(g_hist[1]),
		            static_cast<unsigned long long>(g_hist[2]), static_cast<unsigned long long>(g_hist[3]),
		            static_cast<unsigned long long>(g_hist[4]));
		std::vector<std::pair<uint64_t, Est>> top(g_vs.begin(), g_vs.end());
		std::sort(top.begin(), top.end(), [](const auto& a, const auto& b) { return a.second.dist > b.second.dist; });
		std::printf("[sombras-verifica] por VS (los 12 con mas distintos; comprobados/distintos/muestras/max/con sesgo):");
		for (size_t k = 0; k < top.size() && k < 12 && top[k].second.dist != 0; ++k)
			std::printf(" 0x%016llx %llu/%llu/%llu/%llu/%llu |", static_cast<unsigned long long>(top[k].first),
			            static_cast<unsigned long long>(top[k].second.comp), static_cast<unsigned long long>(top[k].second.dist),
			            static_cast<unsigned long long>(top[k].second.mues), static_cast<unsigned long long>(top[k].second.max),
			            static_cast<unsigned long long>(top[k].second.dist_bias));
		std::printf("\n");
	}
	std::fflush(stdout);
}
} // namespace Ver

static bool FadeAhora(uint8_t k, uint64_t a, bool& ok) {
	uint32_t g = 0;
	float    tope = 0.0f;
	ok = true;
	if (k == 1) return (ok = Lee(g, a)) && g != 0;
	if (!Lee(g, a + (k == 3 ? 0x2cu : 0x28u))) return ok = false, false;
	if (k == 4) return g != 0 || ((ok = Lee(tope, a + 0x54u)) && 1.0f <= tope);
	if (k == 5) return g != 0 || ((ok = Lee(tope, a + 0x5cu)) && tope >= 2.0f);
	return g != 0;
}
struct Tarde {
	std::vector<Dib>                   dib;
	std::vector<VkDescriptorImageInfo> ii; // (2 por draw: ruido y alfa, si muestrea)
	std::vector<uint64_t>              fichas; // (VkBuffer fijados en el render: Soltar al reciclar)
	VkDescriptorBufferInfo             cbi {};
	VkImageView                        vista = VK_NULL_HANDLE;
	uint32_t                           ancho = 0, alto = 0;
	int                                c     = 0;
	void*                              cam_cpu = nullptr; // (12-11o) la camara subida al grabar (anillo de rn-envio, mapeado)
	uint64_t                           cam_src = 0;       //  y su bloque en la RAM del juego (rc[0x20]): se relee en el ancla
	// (12-11k, KYTY_SOMBRAS_HILO=1) lo que el ancla relee, fotografiado al ENVIAR la DCB (hilo del juego)
	struct Foto {
		bool     fila = false, ps = false, rango = false, ib = false;
		float    f[12] {}, p[12] {};
		uint32_t ini = 0, cue = 0;
		uint64_t ibase = 0;
	};
	std::vector<Foto>                  fotos;
	const uint32_t*                    ancla = nullptr;
	std::atomic<bool>                  foto_hecha {false};
	uint64_t                           foto_ns = 0;
	// (12-12 F1 GPU-driven) reservado al grabar la lista (hilo del juego, anillo de rn-envio): registros (96 B) y
	// argumentos indirectos (16 B) de las estaticas sin PS; el ancla solo los rellena y graba 1 draw indirecto por grupo
	RnEnvio::Subida                    gd_regs {}, gd_args {};
	uint32_t                           gd_cap = 0;
};
// (12-11k) KYTY_SOMBRAS_HILO=1 (apagado): PASO 1, medir. Al enviar la DCB se fotografia lo que el ancla relee; en el
// ancla se compara (igual / cambiado). Si es definitivo al enviar, el PASO 2 (un hilo de ayuda que lo prepara y graba
// entre el envio y el ancla) tiene sentido; si no, no.
static bool HiloOn() {
	static const bool on = [] { const char* v = std::getenv("KYTY_SOMBRAS_HILO"); return v != nullptr && v[0] == '1'; }();
	return on;
}
std::mutex               g_hilo_mx;
std::vector<Tarde*>      g_hilo_pend; // (con ancla, aun sin fotografiar; se quitan al fotografiar o al soltar la Tarde)
std::atomic<uint64_t>    g_hilo_c[4][2] {}; // [fila, ps, rango, ib][igual, cambiado] envio -> ancla
std::atomic<uint64_t>    g_hilo_sin_envio {0}, g_hilo_con_envio {0}, g_hilo_us_envio_ancla {0};
std::atomic<uint64_t>    g_hilo_ns_lectura {0};
void LeerFoto(const Dib& d, Tarde::Foto& o) {
	if (d.fila != 0) {
		uint32_t raw[11] {};
		if (d.cuat) {
			if ((o.fila = LeeN(raw, d.fila, sizeof(raw)))) {
				std::memcpy(&o.f[0], &raw[0], 12);
				for (uint32_t q = 0; q < 3; ++q) o.f[4 + q] = HalfAFloat(raw[4 + q]), o.f[8 + q] = HalfAFloat(raw[8 + q]);
			}
		} else {
			o.fila = LeeN(o.f, d.fila, 48);
		}
	}
	if (d.ps_tx >= 0 && d.pipe_t >= 0) {
		uint32_t fl = 0;
		bool     ru = false, al = false;
		o.ps = PsParams(kPsTex[d.ps_tx], d.ps_pk, d.ps_cam, o.p, fl, ru, al);
	}
	if (d.drw != 0) o.rango = Lee(o.ini, d.drw + 0x38) && Lee(o.cue, d.drw + 0x3c);
	if (d.cmesh != 0 && d.e_ib != 0) {
		uint32_t i0 = 0, i1 = 0;
		if ((o.ib = Lee(i0, d.cmesh + 8) && Lee(i1, d.cmesh + 12))) o.ibase = uint64_t {i0} | (uint64_t {i1 & 0xffffu} << 32u);
	}
}
void AlEnviarDcb(uint64_t addr, uint32_t dw) {
	const uint64_t       fin = addr + uint64_t {dw} * 4u;
	std::vector<Tarde*>  mias;
	{
		std::lock_guard lk(g_hilo_mx);
		for (size_t i = 0; i < g_hilo_pend.size();) {
			const uint64_t a = reinterpret_cast<uint64_t>(g_hilo_pend[i]->ancla);
			if (a >= addr && a <= fin) {
				mias.push_back(g_hilo_pend[i]);
				g_hilo_pend[i] = g_hilo_pend.back();
				g_hilo_pend.pop_back();
			} else
				++i;
		}
		const uint64_t t0 = RnEnvio::AhoraNs();
		for (Tarde* t: mias) { // (bajo el cerrojo: TardeSoltar no la puede borrar mientras)
			t->fotos.assign(t->dib.size(), {});
			for (size_t i = 0; i < t->dib.size(); ++i) LeerFoto(t->dib[i], t->fotos[i]);
			t->foto_ns = RnEnvio::AhoraNs();
			t->foto_hecha.store(true, std::memory_order_release);
		}
		g_hilo_ns_lectura.fetch_add(RnEnvio::AhoraNs() - t0, std::memory_order_relaxed);
	}
}
// En el ancla, ANTES de releer: compara lo de ahora con la foto del envio.
void CompararFoto(Tarde* t) {
	if (!t->foto_hecha.load(std::memory_order_acquire)) {
		g_hilo_sin_envio.fetch_add(1, std::memory_order_relaxed);
		return;
	}
	g_hilo_con_envio.fetch_add(1, std::memory_order_relaxed);
	g_hilo_us_envio_ancla.fetch_add((RnEnvio::AhoraNs() - t->foto_ns) / 1000u, std::memory_order_relaxed);
	for (size_t i = 0; i < t->dib.size() && i < t->fotos.size(); ++i) {
		Tarde::Foto a;
		LeerFoto(t->dib[i], a);
		const Tarde::Foto& e = t->fotos[i];
		if (a.fila && e.fila) g_hilo_c[0][std::memcmp(a.f, e.f, sizeof(a.f)) != 0 ? 1 : 0].fetch_add(1, std::memory_order_relaxed);
		if (a.ps && e.ps) g_hilo_c[1][std::memcmp(a.p, e.p, sizeof(a.p)) != 0 ? 1 : 0].fetch_add(1, std::memory_order_relaxed);
		if (a.rango && e.rango) g_hilo_c[2][(a.ini != e.ini || a.cue != e.cue) ? 1 : 0].fetch_add(1, std::memory_order_relaxed);
		if (a.ib && e.ib) g_hilo_c[3][a.ibase != e.ibase ? 1 : 0].fetch_add(1, std::memory_order_relaxed);
	}
}
void TardeSoltar(void* p) {
	auto* t = static_cast<Tarde*>(p);
	if (HiloOn()) {
		std::lock_guard lk(g_hilo_mx);
		g_hilo_pend.erase(std::remove(g_hilo_pend.begin(), g_hilo_pend.end(), t), g_hilo_pend.end());
	}
	for (uint64_t f: t->fichas) PielSombras::Soltar(f);
	delete t;
}
// Hilo de render, en el ancla de la lista (tras el compute de skinning de este fotograma en la DCB). true: grabo draws.
// ---- (12-12 F1 GPU-driven) KYTY_SOMBRAS_GD ----
// En vivo con KYTY_CONVAR_AB (p. ej. "base|KYTY_SOMBRAS_GD=1"); KYTY_SOMBRAS_GD=1 en el entorno lo deja siempre encendido.
// Apagado por defecto. Solo cambia COMO se graban en el ancla las estaticas sin PS de la Tarde (sombras puras): en vez de
// bind + push + vkCmdDrawIndexed por draw, un registro y un VkDrawIndirectCommand en el anillo y UN vkCmdDrawIndirect por
// grupo de estado de rasterizado (cull, cara, sesgo). Profundidad sola con GREATER_OR_EQUAL y escritura: el resultado es
// el maximo, igual en cualquier orden. Todo lo demas, igual que hoy.
// (12-12 GD2) KYTY_SOMBRAS_GD2=1 (en vivo con KYTY_CONVAR_AB o fijo en el entorno): GD + LECTURA + UMBRAL + ANCLA2 y
// ademas: sin releer la camara de la cascada en el ancla (log 092214: igual 40788 / CAMBIADA 0; con KYTY_SOMBRAS_VERIFICA
// se sigue releyendo y contando), parametros del PS reutilizados por lo que el PS LEE (antes la clave tenia pk[0]/pk[1]/
// pk[5], distintos en cada dibujo: 0 reutilizados), direccion de los bufers de UV con memo de 8 por ancla, contadores del
// grabado sumados una vez por ancla y desglose del ancla aparte para GD2 (con el grabado por subpartes). Apagado por defecto.
static bool Gd2Entorno() {
	static const bool on = [] { const char* v = std::getenv("KYTY_SOMBRAS_GD2"); return v != nullptr && v[0] == '1'; }();
	return on;
}
static bool Gd2() {
	if (Gd2Entorno()) return true;
	if (!AbInterruptores::g_ready.load(std::memory_order_acquire)) return false;
	static std::atomic<int>* const slot = AbInterruptores::Slot("KYTY_SOMBRAS_GD2");
	return slot->load(std::memory_order_relaxed) == 1;
}
static bool Gd2Posible() {
	if (Gd2Entorno()) return true;
	if (!AbInterruptores::g_ready.load(std::memory_order_acquire)) return false;
	static std::atomic<int>* const slot = AbInterruptores::Slot("KYTY_SOMBRAS_GD2");
	return slot != &AbInterruptores::g_zero;
}
static bool GdEntorno() {
	static const bool on = [] { const char* v = std::getenv("KYTY_SOMBRAS_GD"); return v != nullptr && v[0] == '1'; }();
	return on || Gd2Entorno();
}
static bool GdPosible() { // (reservar sitio: con el entorno o si alguna ventana A/B nombra el interruptor)
	if (GdEntorno() || Gd2Posible()) return true;
	if (!AbInterruptores::g_ready.load(std::memory_order_acquire)) return false;
	static std::atomic<int>* const slot = AbInterruptores::Slot("KYTY_SOMBRAS_GD");
	return slot != &AbInterruptores::g_zero;
}
std::atomic<uint64_t> g_um[3] {}; // (12-12 umbral-gpu) 0 por la GPU, 1 leido en el ancla (sin direccion), 2 leido al grabar (sin GD)
static bool UmbralGpu() { // (12-12) KYTY_SOMBRAS_UMBRAL=1 en una ventana de KYTY_CONVAR_AB (o fijo en el entorno)
	static const bool env = [] { const char* v = std::getenv("KYTY_SOMBRAS_UMBRAL"); return v != nullptr && v[0] == '1'; }();
	if (env || Gd2()) return true;
	if (!AbInterruptores::g_ready.load(std::memory_order_acquire)) return false;
	static std::atomic<int>* const slot = AbInterruptores::Slot("KYTY_SOMBRAS_UMBRAL");
	return slot->load(std::memory_order_relaxed) == 1;
}
static bool LecturaRapida() { // (12-12) KYTY_SOMBRAS_LECTURA=1 en una ventana de KYTY_CONVAR_AB (o fijo en el entorno)
	static const bool env = [] { const char* v = std::getenv("KYTY_SOMBRAS_LECTURA"); return v != nullptr && v[0] == '1'; }();
	if (env || Gd2()) return true;
	if (!AbInterruptores::g_ready.load(std::memory_order_acquire)) return false;
	static std::atomic<int>* const slot = AbInterruptores::Slot("KYTY_SOMBRAS_LECTURA");
	return slot->load(std::memory_order_relaxed) == 1;
}
// (12-12 ancla2) KYTY_SOMBRAS_ANCLA2=1 en una ventana de KYTY_CONVAR_AB (o fijo en el entorno). Apagado por defecto.
// Mismo resultado, menos trabajo en el ancla: camara por lectura directa, sin el T# del ruido ni el fundido (solo se
// contaban), lecturas sin cronometro por lectura, partes sumadas una vez por ancla, direccion del bufer de UV por ancla.
static bool Ancla2() {
	static const bool env = [] { const char* v = std::getenv("KYTY_SOMBRAS_ANCLA2"); return v != nullptr && v[0] == '1'; }();
	if (env || Gd2()) return true;
	if (!AbInterruptores::g_ready.load(std::memory_order_acquire)) return false;
	static std::atomic<int>* const slot = AbInterruptores::Slot("KYTY_SOMBRAS_ANCLA2");
	return slot->load(std::memory_order_relaxed) == 1;
}
std::atomic<uint64_t> g_a2_anclas {0}, g_a2_ns {0}, g_a2_bda_llamadas {0}, g_a2_bda_cache {0}, g_a2_ps_memo[2] {}, g_a2_piel_memo[2] {};
static bool GdOn() {
	if (GdEntorno() || Gd2()) return true;
	if (!AbInterruptores::g_ready.load(std::memory_order_acquire)) return false;
	static std::atomic<int>* const slot = AbInterruptores::Slot("KYTY_SOMBRAS_GD");
	return slot->load(std::memory_order_relaxed) == 1;
}
std::atomic<uint64_t> g_gd_ns {0}, g_gd_ns_viejo {0}, g_gd_anclas {0}, g_gd_anclas_viejo {0};      // ns de GrabarTarde (con / sin GD)
std::atomic<uint64_t> g_gd_dib {0}, g_gd_grupos {0}, g_gd_sin_bda {0}, g_gd_sin_sitio {0};
std::atomic<uint64_t> g_gd_cand {0}, g_gd_sin_anillo {0}, g_gd_ps {0};
std::atomic<uint64_t> g_ta2[8] {}, g_tg2[4] {}, g_a2b_anclas {0}, g_cam_saltada {0}; // (12-12 GD2) desglose solo de las anclas GD2 + grabado por subpartes
std::atomic<uint64_t> g_ta[8] {}; // (12-12) ns del ancla por parte: 0 camara, 1 fila+T#, 2 PS+rango+ib, 3 estaticas, 4 piel, 5 grabado, 7 bucle          // draws hechos por la GPU, grupos
std::atomic<uint64_t> g_f0_pipes[4] {}, g_f0_listas[4] {};                                          // F0: pipelines distintos por cascada
std::atomic<uint64_t> g_f0_arena {0}, g_f0_est {0}, g_f0_recrea {0}, g_f0_mismo {0};                // F0: DefaultTagg, recreaciones
static bool EnArenaDefaultTagg(uint64_t a) {
	constexpr uint64_t kBase[4] = {0x200b80000ull, 0x261700000ull, 0x375800000ull, 0x3fad00000ull};
	for (uint64_t b: kBase)
		if (a >= b && a < b + (120ull << 20u)) return true;
	return false;
}
static void InformeGd() {
	static uint64_t ultimo = 0;
	const uint64_t  ahora  = RnEnvio::AhoraNs();
	if (ahora - ultimo < 30'000'000'000ull) return;
	ultimo = ahora;
	const double a  = static_cast<double>(g_gd_anclas.exchange(0)), av = static_cast<double>(g_gd_anclas_viejo.exchange(0));
	const double ns = static_cast<double>(g_gd_ns.exchange(0)), nv = static_cast<double>(g_gd_ns_viejo.exchange(0));
	std::printf("[sombras-gd] (12-12 F1) ancla CON GPU-driven: %.0f anclas, %.2f us/ancla | SIN: %.0f anclas, %.2f us/ancla | dibujos "
	            "hechos por la GPU %llu en %llu draws indirectos (grupos); sin direccion de dispositivo %llu, sin sitio %llu | F0: "
	            "pipelines distintos por lista c0 %.1f c1 %.1f c2 %.1f c3 %.1f; estaticas %llu con datos en arenas DefaultTagg %llu; "
	            "VkBuffer de la cache RECREADO para el mismo rango %llu / igual %llu | (F1b) candidatos al grabar %llu, de ellos con PS de recorte "
	            "por GPU %llu, listas sin sitio en el anillo %llu\n",
	            a, a > 0 ? ns / a / 1000.0 : 0.0, av, av > 0 ? nv / av / 1000.0 : 0.0,
	            static_cast<unsigned long long>(g_gd_dib.exchange(0)), static_cast<unsigned long long>(g_gd_grupos.exchange(0)),
	            static_cast<unsigned long long>(g_gd_sin_bda.exchange(0)), static_cast<unsigned long long>(g_gd_sin_sitio.exchange(0)),
	            [](int c) { const double l = static_cast<double>(g_f0_listas[c].load()); return l > 0 ? static_cast<double>(g_f0_pipes[c].load()) / l : 0.0; }(0),
	            [](int c) { const double l = static_cast<double>(g_f0_listas[c].load()); return l > 0 ? static_cast<double>(g_f0_pipes[c].load()) / l : 0.0; }(1),
	            [](int c) { const double l = static_cast<double>(g_f0_listas[c].load()); return l > 0 ? static_cast<double>(g_f0_pipes[c].load()) / l : 0.0; }(2),
	            [](int c) { const double l = static_cast<double>(g_f0_listas[c].load()); return l > 0 ? static_cast<double>(g_f0_pipes[c].load()) / l : 0.0; }(3),
	            static_cast<unsigned long long>(g_f0_est.exchange(0)), static_cast<unsigned long long>(g_f0_arena.exchange(0)),
	            static_cast<unsigned long long>(g_f0_recrea.exchange(0)), static_cast<unsigned long long>(g_f0_mismo.exchange(0)),
	            static_cast<unsigned long long>(g_gd_cand.exchange(0)), static_cast<unsigned long long>(g_gd_ps.exchange(0)),
	            static_cast<unsigned long long>(g_gd_sin_anillo.exchange(0)));
	{ // (12-12 F3) sello: acumulados desde el arranque
		uint64_t m[10];
		for (int i = 0; i < 10; ++i) m[i] = PielPuraSelloMotivo(i);
		const double tot = static_cast<double>(m[0] + m[1] + m[2] + m[3] + m[4] + m[8]);
		std::printf("[sombras-gd] (12-12 F3) sello (sin ObtainBuffer): ACIERTOS %llu (%.1f %%) | fallos: nuevo %llu, registro/borrado %llu, CPU "
		            "escribio %llu, bufer muerto/distinto %llu, malla con la epoca movida %llu | selladas de malla %llu | no sellado: bufer no registrado %llu, "
		            "epoca de CPU no probable %llu, CPU sucia %llu\n",
		            (unsigned long long) m[0], tot > 0 ? 100.0 * static_cast<double>(m[0]) / tot : 0.0, (unsigned long long) m[1],
		            (unsigned long long) m[2], (unsigned long long) m[3], (unsigned long long) m[4], (unsigned long long) m[8],
		            (unsigned long long) m[9], (unsigned long long) m[5], (unsigned long long) m[6], (unsigned long long) m[7]);
	}
	{ // (12-12) desglose del ancla en us por ancla (todas las anclas, con o sin GD) + lo que hace rn-envio alrededor
		const double an = a + av;
		auto         U  = [an](uint64_t ns) { return an > 0 ? static_cast<double>(ns) / an / 1000.0 : 0.0; };
		uint64_t     t[8], e[RnEnvio::kAnclaPartes];
		for (int i = 0; i < 8; ++i) t[i] = g_ta[i].exchange(0);
		for (int i = 0; i < RnEnvio::kAnclaPartes; ++i) e[i] = RnEnvio::g_ancla_ns[i].exchange(0);
		std::printf("[sombras-ancla] (12-12) us por ancla (%.0f anclas): DENTRO camara %.1f, fila+T# %.1f, parametros PS %.1f, fundido+rango+indices %.1f, estaticas "
		            "(sello/ObtainBuffer) %.1f, piel diferida %.1f, grabado %.1f, bucle %.1f | ALREDEDOR (rn-envio): cb nuevo %.1f, fin de cb "
		            "%.1f, EndRendering del emulador %.1f, vkCmdExecuteCommands %.1f, InvalidateGraphicsState %.1f | lectura rapida: directas %llu, "
		            "por el camino de siempre %llu\n",
		            an, U(t[0]), U(t[1]), U(t[2]), U(t[6]), U(t[3]), U(t[4]), U(t[5]), U(t[7]), U(e[0]), U(e[1]), U(e[2]), U(e[3]), U(e[4]),
		            static_cast<unsigned long long>(g_lr_directas.exchange(0)), static_cast<unsigned long long>(g_lr_lentas.exchange(0)));
	}
	{ // (12-12 GD2) desglose SOLO de las anclas con GD2
		const double n = static_cast<double>(g_a2b_anclas.exchange(0));
		auto         U = [n](uint64_t ns) { return n > 0 ? static_cast<double>(ns) / n / 1000.0 : 0.0; };
		uint64_t     t[8], g[4];
		for (int i = 0; i < 8; ++i) t[i] = g_ta2[i].exchange(0);
		for (int i = 0; i < 4; ++i) g[i] = g_tg2[i].exchange(0);
		std::printf("[sombras-ancla] (12-12 GD2) us por ancla GD2 (%.0f anclas): camara %.1f (saltadas %llu), fila+T# %.1f, parametros PS %.1f, "
		            "fundido+rango+indices %.1f, estaticas %.1f, piel %.1f, grabado %.1f (barrera+inicio+F0 %.1f, dibujos %.1f, grupos %.1f), "
		            "bucle %.1f | TOTAL dentro %.1f\n",
		            n, U(t[0]), (unsigned long long) g_cam_saltada.exchange(0), U(t[1]), U(t[2]), U(t[6]), U(t[3]), U(t[4]), U(t[5]), U(g[0]),
		            U(g[1]), U(g[2]), U(t[7]), U(t[0] + t[1] + t[2] + t[3] + t[4] + t[5] + t[6] + t[7]));
	}
	{ // (12-12 ancla2)
		const double n2 = static_cast<double>(g_a2_anclas.exchange(0)), ns2 = static_cast<double>(g_a2_ns.exchange(0));
		std::printf("[sombras-ancla] (12-12 ancla2) anclas con ANCLA2 %.0f, %.2f us/ancla | direccion del bufer de UV: llamadas %llu, reutilizadas %llu | "
		            "parametros del PS: reutilizados %llu / leidos %llu | piel: reutilizada %llu / resuelta %llu\n",
		            n2, n2 > 0 ? ns2 / n2 / 1000.0 : 0.0, (unsigned long long) g_a2_bda_llamadas.exchange(0),
		            (unsigned long long) g_a2_bda_cache.exchange(0), (unsigned long long) g_a2_ps_memo[0].exchange(0),
		            (unsigned long long) g_a2_ps_memo[1].exchange(0), (unsigned long long) g_a2_piel_memo[0].exchange(0),
		            (unsigned long long) g_a2_piel_memo[1].exchange(0));
	}
	{ // (12-12 sitios) lecturas del ancla por sitio: us por ancla, veces por ancla, lentas
		const double an = a + av;
		std::printf("[sombras-ancla] (12-12) umbral del LOD: por la GPU %llu, leido en el ancla (sin direccion) %llu, leido al grabar (sin GD) %llu | "
		            "al anotar: no leido (lo relee el ancla) %llu, releido (sin ancla) %llu\n",
		            (unsigned long long) g_um[0].exchange(0), (unsigned long long) g_um[1].exchange(0), (unsigned long long) g_um[2].exchange(0),
		            (unsigned long long) g_um_anota[0].exchange(0), (unsigned long long) g_um_anota[1].exchange(0));
		std::printf("[sombras-ancla] (12-12) lecturas por sitio, FUERA del ancla (gancho 0xab57d0 al anotar + ancla sin ANCLA2; las del ancla ANCLA2 "
		            "estan en 'parametros PS' de la linea GD2) (us por ancla / lecturas por ancla / lentas por ancla / us de las lentas por ancla):");
		for (int i = 0; i < kSitios; ++i) {
			const uint64_t n = g_si_n[i].exchange(0), l = g_si_lentas[i].exchange(0), ns = g_si_ns[i].exchange(0), nl = g_si_ns_lentas[i].exchange(0);
			if (n == 0 || an <= 0) continue;
			std::printf(" %s %.1f/%.1f/%.1f/%.1f |", kSitioNom[i], static_cast<double>(ns) / an / 1000.0, static_cast<double>(n) / an,
			            static_cast<double>(l) / an, static_cast<double>(nl) / an / 1000.0);
		}
		std::printf("\n");
	}
	for (int c = 0; c < 4; ++c) g_f0_pipes[c].store(0), g_f0_listas[c].store(0);
	std::fflush(stdout);
}
bool GrabarTardeCuerpo(Tarde* t, VkCommandBuffer cb, bool gd);
thread_local bool t_a2_ultima = false;
bool GrabarTarde(void* p, VkCommandBuffer cb) {
	auto*          t  = static_cast<Tarde*>(p);
	const bool     gd = t->gd_cap != 0 && g_vk.pipe_gd != VK_NULL_HANDLE && GdOn();
	const uint64_t t0 = RnEnvio::AhoraNs();
	const bool     r  = GrabarTardeCuerpo(t, cb, gd);
	const uint64_t dt = RnEnvio::AhoraNs() - t0;
	if (t_a2_ultima) g_a2_anclas.fetch_add(1, std::memory_order_relaxed), g_a2_ns.fetch_add(dt, std::memory_order_relaxed);
	(gd ? g_gd_ns : g_gd_ns_viejo).fetch_add(dt, std::memory_order_relaxed);
	(gd ? g_gd_anclas : g_gd_anclas_viejo).fetch_add(1, std::memory_order_relaxed);
	InformeGd();
	return r;
}
bool GrabarTardeCuerpo(Tarde* t, VkCommandBuffer cb, bool gd) {
	const bool  nc  = SinZclip(t->c); // (12-12 zclip-9c5f, KYTY_SOMBRAS_9C5F=1: cascada sin recorte Z en el emulador -> gemelos)
	const auto& D = RnEnvio::D();
	bool        hay = false;
	uint64_t    tq  = RnEnvio::AhoraNs(); // (12-12 desglose del ancla: g_ta[], ver InformeGd)
	const bool  a2  = Ancla2();
	const bool  g2  = Gd2(); // (12-12 GD2)
	t_a2_ultima     = a2;
	uint64_t    tloc[8] {}; // (12-12 ancla2: partes sumadas aqui y volcadas una vez al final)
	auto        Parte = [&tq, &tloc](int k) { const uint64_t n = RnEnvio::AhoraNs(); tloc[k] += n - tq; tq = n; };
	if (g2) g_a2b_anclas.fetch_add(1, std::memory_order_relaxed);
	struct Volcar {
		uint64_t* tl;
		bool      g2;
		~Volcar() {
			for (int k = 0; k < 8; ++k)
				if (tl[k] != 0) (g2 ? g_ta2 : g_ta)[k].fetch_add(tl[k], std::memory_order_relaxed);
			if (t_lentas_loc != 0) g_lr_lentas.fetch_add(t_lentas_loc, std::memory_order_relaxed), t_lentas_loc = 0;
			t_ligero = false, t_rapida = false;
		}
	} volcar {tloc, g2};
	t_ligero = a2;
	struct PsMemo {
		int      tx;
		bool     om, ok;
		uint64_t pk[6], cam, ud, ub, uy, k3[3];
		float    f[12];
	};
	constexpr uint32_t kPsMemoN = 32;
	PsMemo             ps_memo[kPsMemoN];
	uint32_t           ps_memo_n = 0;
	uint64_t           ps_memo_si = 0, ps_memo_no = 0;
	struct PielMemo {
		uint64_t base, bytes, b, o;
	};
	PielMemo piel_memo[16];
	uint32_t piel_memo_n = 0;
	uint64_t piel_si = 0, piel_no = 0;
	if (HiloOn()) {
		{
			std::lock_guard lk(g_hilo_mx); // (si no se envio, ya no se espera la foto)
			g_hilo_pend.erase(std::remove(g_hilo_pend.begin(), g_hilo_pend.end(), t), g_hilo_pend.end());
		}
		CompararFoto(t);
	}
	if (g2 && !Verifica()) g_cam_saltada.fetch_add(1, std::memory_order_relaxed); // (12-12 GD2: 0 cambios en 40788 relecturas)
	else if (t->cam_cpu != nullptr && t->cam_src != 0) {
		// (12-11o) la vista de la cascada de AHORA: el DMA del juego (0x9131c0 en 0xa047de) la copia al bufer fijo de la GPU
		// al ejecutarse la DCB, antes de este ancla; el nativo la habia copiado al anotar (hilo del juego)
		alignas(16) uint8_t cam[0x720];
		t_rapida = a2; // (12-12 ancla2: bloque que escribe la CPU del juego; pagina sin acceso -> la de siempre)
		const bool cok = LeeN(cam, t->cam_src, sizeof(cam));
		t_rapida = false;
		if (cok) {
			const bool c = std::memcmp(cam, t->cam_cpu, sizeof(cam)) != 0;
			g_cam_ancla[c ? 1 : 0].fetch_add(1, std::memory_order_relaxed);
			if (c) std::memcpy(t->cam_cpu, cam, sizeof(cam));
		}
	}
	Parte(0); // camara releida
	for (Dib& d: t->dib) {
		uint64_t b = 0, o = 0;
		Parte(7); // (vueltas del bucle: lo que no cae en otra parte)
		t_rapida = a2; // (12-12 ancla2: fila y T# por lectura directa)
		if (d.fila != 0) { // (12-11d) la fila de instancia de AHORA (la que el emulador acaba de usar en el draw del juego)
			float    f[12] {};
			uint32_t raw[11] {};
			bool     ok = false;
			if (d.cuat) {
				if ((ok = LeeN(raw, d.fila, sizeof(raw)))) {
					std::memcpy(&f[0], &raw[0], 12);
					for (uint32_t q = 0; q < 3; ++q) f[4 + q] = HalfAFloat(raw[4 + q]), f[8 + q] = HalfAFloat(raw[8 + q]);
				}
			} else {
				ok = LeeN(f, d.fila, 48);
			}
			if (ok) {
				bool cambio = false;
				for (uint32_t q = 0; q < 12; ++q) {
					if (d.cuat && (q == 3 || q == 7 || q == 11)) continue;
					if (std::memcmp(&f[q], &d.push[q], 4) != 0) cambio = true, d.push[q] = f[q];
				}
				g_filas_ancla[cambio ? 1 : 0].fetch_add(1, std::memory_order_relaxed);
			}
		}
		if (d.ps_tx >= 0 && d.pipe_t >= 0) { // (12-11l) T# del ruido / recorte de AHORA frente a los del anotar (solo cuenta)
			const PsTex& pt = kPsTex[d.ps_tx];
			uint32_t     t8[8] {};
			if (!a2 && d.t_ru[3] != 0 && LeeN(t8, d.ps_pk[1] + 0xa00, 32)) { // (12-12 ancla2: solo se contaba)
				const bool c = std::memcmp(t8, d.t_ru, 32) != 0;
				g_tex_ancla[0][c ? 1 : 0].fetch_add(1, std::memory_order_relaxed);
				if (c && !g_tex_ancla_dicho.exchange(true))
					std::printf("[sombras-puras] (12-11l) primer T# del RUIDO cambiado anotar -> ancla: %08x %08x %08x %08x %08x %08x %08x %08x -> "
					            "%08x %08x %08x %08x %08x %08x %08x %08x\n",
					            d.t_ru[0], d.t_ru[1], d.t_ru[2], d.t_ru[3], d.t_ru[4], d.t_ru[5], d.t_ru[6], d.t_ru[7], t8[0], t8[1], t8[2],
					            t8[3], t8[4], t8[5], t8[6], t8[7]);
			}
			if (d.t_al[3] != 0 && LeeN(t8, d.ps_pk[3] + pt.tex, 32)) {
				const bool c = std::memcmp(t8, d.t_al, 32) != 0;
				g_tex_ancla[1][c ? 1 : 0].fetch_add(1, std::memory_order_relaxed);
				if (c) {
					// (12-11m) T# del recorte cambiado entre anotar y ancla: si es OTRA textura (otra clave de la cache), la
					// vista de AHORA, la que el emulador publico al muestrearla (SombrasTex::VistaLeer, sin cerrojo); si es la
					// misma (solo cambian palabras que no eligen imagen), nada.
					const SombrasTex::FnClave fc = SombrasTex::g_clave.load(std::memory_order_acquire);
					uint64_t                  k0 = 0, k1 = 0;
					if (fc != nullptr && fc(d.t_al, &k0) && fc(t8, &k1) && k0 == k1) {
						g_rec_ancla[0].fetch_add(1, std::memory_order_relaxed);
					} else {
						uint32_t       hu = 0;
						uint64_t       sq = 0;
						const uint64_t v  = (fc != nullptr && k1 != 0) ? SombrasTex::VistaLeer(k1, &hu, &sq) : 0;
						const size_t   i  = static_cast<size_t>(&d - t->dib.data());
						if (v != 0 && 2 * i + 1 < t->ii.size()) {
							t->ii[2 * i + 1].imageView = reinterpret_cast<VkImageView>(v);
							if (d.t_ruido < 0 || d.t_ruido == d.t_alfa) t->ii[2 * i].imageView = reinterpret_cast<VkImageView>(v); // (sin ruido: el recorte en los dos)
							std::memcpy(d.t_al, t8, 32);
							g_rec_ancla[1].fetch_add(1, std::memory_order_relaxed);
						} else {
							g_rec_ancla[2].fetch_add(1, std::memory_order_relaxed);
						}
					}
				}
			}
		}
		Parte(1); // fila + T# releidos
		t_sitio = 0;
		t_rapida = a2 || LecturaRapida();
		if (d.ps_tx >= 0 && d.pipe_t >= 0) { // (12-11e) parametros del PS de AHORA (fundido / tramado de LOD)
			float    f[12] {};
			uint32_t fl = 0;
			bool     ru = false, al = false;
			t_um_omitir = gd && UmbralGpu() && d.t_base == 0 && d.v2 < 0 && d.pipe_t < 4 && g_vk.pipe_gdt[d.pipe_t] != VK_NULL_HANDLE;
			t_um_dir    = 0;
			bool pok = false;
			// (12-12 GD2) clave = solo lo que PsParams LEE: pk[3] siempre, pk[2] (fila / V# de la instancia) y la camara
			// (0x6ac) solo en los tipos que los leen. pk[0]/pk[1]/pk[5] no los lee y cambian en cada dibujo.
			const TipoTex tt  = kPsTex[d.ps_tx].tipo;
			const bool    u2  = tt == TAi || tt == TAiL || tt == TAiLA || tt == TL || tt == TLA || tt == TAL || tt == TALA;
			const bool    uc  = tt == TL || tt == TLA || tt == TAiL || tt == TAL || tt == TALA || tt == TAiLA;
			const uint64_t k3[3] = {u2 ? d.ps_pk[2] : 0, d.ps_pk[3], uc ? d.ps_cam : 0};
			if (a2) { // (12-12 ancla2) mismo PS + mismos punteros en esta ancla -> mismo resultado (nada corre entre dos dibujos del ancla)
				PsMemo* m = nullptr;
				for (uint32_t q = 0; q < ps_memo_n; ++q)
					if (ps_memo[q].tx == d.ps_tx && ps_memo[q].om == t_um_omitir &&
					    (g2 ? std::memcmp(ps_memo[q].k3, k3, sizeof(k3)) == 0
					        : ps_memo[q].cam == d.ps_cam && std::memcmp(ps_memo[q].pk, d.ps_pk, sizeof(d.ps_pk)) == 0)) {
						m = &ps_memo[q];
						break;
					}
				if (m != nullptr) {
					pok = m->ok, std::memcpy(f, m->f, sizeof(f)), t_um_dir = m->ud, t_um_b2 = m->ub, t_um_bytes = m->uy;
					++ps_memo_si;
				} else {
					pok = PsParams(kPsTex[d.ps_tx], d.ps_pk, d.ps_cam, f, fl, ru, al);
					++ps_memo_no;
					if (ps_memo_n < kPsMemoN) {
						PsMemo& n = ps_memo[ps_memo_n++];
						n.tx = d.ps_tx, n.om = t_um_omitir, n.cam = d.ps_cam, n.ok = pok;
						std::memcpy(n.pk, d.ps_pk, sizeof(d.ps_pk));
						std::memcpy(n.k3, k3, sizeof(k3));
						std::memcpy(n.f, f, sizeof(f));
						n.ud = t_um_dir, n.ub = t_um_b2, n.uy = t_um_bytes;
					}
				}
			} else {
				pok = PsParams(kPsTex[d.ps_tx], d.ps_pk, d.ps_cam, f, fl, ru, al);
			}
			t_um_omitir = false;
			if (pok && t_um_dir != 0) {
				// (12-12 umbral-gpu) la tabla del umbral por la cache del emulador (sello F3, sin ObtainBuffer si coincide):
				// el PS nativo lo lee por direccion, como el PS traducido del juego. Sin direccion: se lee aqui (como antes).
				uint64_t bb = 0, oo = 0, bda = 0;
				if (PielPuraResolverCacheBda(t_um_b2, t_um_bytes, &bb, &oo, &bda, true) && bda != 0) {
					t->fichas.push_back(bb);
					d.um_guest = t_um_dir, d.um_dev = bda + (t_um_dir - t_um_b2);
					g_um[0].fetch_add(1, std::memory_order_relaxed);
				} else {
					float u = 0.0f;
					t_sitio = 8;
					if (!Lee(u, t_um_dir)) {
						g_ilegible_ancla.fetch_add(1, std::memory_order_relaxed);
						d.vb = VK_NULL_HANDLE;
						continue;
					}
					f[7] = u;
					uint32_t fb = 0;
					std::memcpy(&fb, &f[10], 4);
					fb &= ~(2u | 64u);
					if (!(u > 1.0f)) fb |= 2u;
					std::memcpy(&f[10], &fb, 4);
					g_um[1].fetch_add(1, std::memory_order_relaxed);
				}
			}
			if (pok) {
				const bool cambio = std::memcmp(f, &d.push[16], sizeof(f)) != 0;
				g_ps_ancla[cambio ? 1 : 0].fetch_add(1, std::memory_order_relaxed);
				std::memcpy(&d.push[16], f, sizeof(f));
			} else { // (ultimo recurso: datos ilegibles en el ancla; tiene que ser ~0)
				g_ilegible_ancla.fetch_add(1, std::memory_order_relaxed);
				d.vb = VK_NULL_HANDLE;
				continue;
			}
		}
		t_sitio = 10;
		Parte(2); // parametros del PS releidos
		if (d.fade != 0 && !a2) { // (12-12 ancla2: solo se contaba) (12-11h) con LIMPIO no llega ninguno (van al juego al anotar); sin LIMPIO no se graba en el ancla
			bool       ok = false;
			const bool on = FadeAhora(d.fade, d.fade_a, ok);
			g_fade_ancla[on || !ok ? 1 : 0].fetch_add(1, std::memory_order_relaxed);
		}
		if (d.drw != 0) { // (12-11g) rango de indices de AHORA
			uint32_t ini = 0, cue = 0;
			if (Lee(ini, d.drw + 0x38) && Lee(cue, d.drw + 0x3c)) {
				const bool cambio = ini != d.inicio || cue != d.cuenta;
				g_rango_ancla[cambio ? 1 : 0].fetch_add(1, std::memory_order_relaxed);
				if (cambio && (uint64_t {ini} + cue) * d.isz > d.e_ibytes && d.e_ibytes != 0) {
					g_ilegible_ancla.fetch_add(1, std::memory_order_relaxed);
					d.vb = VK_NULL_HANDLE; // (fuera del bloque de indices conocido: ultimo recurso, contado)
					continue;
				}
				d.inicio = ini, d.cuenta = cue;
			}
		}
		if (d.cmesh != 0 && d.e_ib != 0) { // (12-11g) base de indices de AHORA
			uint32_t i0 = 0, i1 = 0;
			if (Lee(i0, d.cmesh + 8) && Lee(i1, d.cmesh + 12)) {
				const uint64_t ib = uint64_t {i0} | (uint64_t {i1 & 0xffffu} << 32u);
				g_ib_ancla[ib != d.e_ib ? 1 : 0].fetch_add(1, std::memory_order_relaxed);
				d.e_ib = ib;
			}
		}
		t_rapida = false;
		Parte(6); // fundido + rango + base de indices releidos
		t_sitio = 0;
		if (d.t_base == 0 && d.e_vb != 0 && d.e_ib != 0 && EstaticaCache()) {
			// (12-11f) estatica: vertices e indices de la CACHE del emulador en este punto (lo mismo que lee el draw del
			// juego), no de MallasPuras (log 105917: solo 9c5f en la cascada 2, zonas grandes = bloque nativo viejo)
			uint64_t vb2 = 0, vo2 = 0, ib2 = 0, io2 = 0, va = 0, ia = 0;
			g_f0_est.fetch_add(1, std::memory_order_relaxed);
			if (EnArenaDefaultTagg(d.e_vb) || EnArenaDefaultTagg(d.e_ib) || (d.fila != 0 && EnArenaDefaultTagg(d.fila)))
				g_f0_arena.fetch_add(1, std::memory_order_relaxed);
			if (PielPuraResolverCacheBda(d.e_vb, d.e_vbytes, &vb2, &vo2, &va, gd) && vo2 % 4 == 0) {
				t->fichas.push_back(vb2);
				{ // (F0) el VkBuffer de la cache para el mismo rango de vertices cambio desde la ultima vez (solo hilo de render)
					static std::unordered_map<uint64_t, uint64_t> visto;
					auto [it, nuevo] = visto.try_emplace(d.e_vb, vb2);
					if (!nuevo) {
						(it->second != vb2 ? g_f0_recrea : g_f0_mismo).fetch_add(1, std::memory_order_relaxed);
						it->second = vb2;
					}
					if (visto.size() > 65536u) visto.clear();
				}
				if (PielPuraResolverCacheBda(d.e_ib, d.e_ibytes, &ib2, &io2, &ia, gd) && io2 % d.isz == 0) {
					t->fichas.push_back(ib2);
					d.vb = reinterpret_cast<VkBuffer>(vb2), d.vo = vo2, d.ib = reinterpret_cast<VkBuffer>(ib2), d.io = io2;
					d.gd_va = va, d.gd_ia = ia; // (12-12 F1: 0 si ese bufer no tiene direccion de dispositivo)
					g_est_cache[0].fetch_add(1, std::memory_order_relaxed);
				} else
					g_est_cache[1].fetch_add(1, std::memory_order_relaxed);
			} else
				g_est_cache[1].fetch_add(1, std::memory_order_relaxed);
		}
		Parte(3); // estaticas: vertices/indices (sello u ObtainBuffer)
		if (d.t_base == 0) { // (estatica: su VkBuffer de MallasPuras ya fijado)
			hay = hay || d.vb != VK_NULL_HANDLE;
			continue;
		}
		bool rp = false, fijo = false;
		if (a2) { // (12-12 ancla2) mismo rango de piel en esta ancla: el mismo VkBuffer que dio ObtainBuffer (ya fijado en la lista)
			for (uint32_t q = 0; q < piel_memo_n; ++q)
				if (piel_memo[q].base == d.t_base && piel_memo[q].bytes == d.t_bytes) {
					b = piel_memo[q].b, o = piel_memo[q].o, rp = fijo = true;
					++piel_si;
					break;
				}
		}
		if (!rp) {
			rp = PielPuraResolverEnRender(d.t_base, d.t_bytes, &b, &o);
			if (a2) {
				++piel_no;
				if (rp && piel_memo_n < 16) piel_memo[piel_memo_n++] = {d.t_base, d.t_bytes, b, o};
			}
		}
		Parte(4); // diferidas de piel (PielPuraResolverEnRender)
		if (!rp) {
			d.vb = VK_NULL_HANDLE;
			g_tarde_perdidas.fetch_add(1, std::memory_order_relaxed);
			continue;
		}
		if (!fijo) t->fichas.push_back(b);
		d.vb = reinterpret_cast<VkBuffer>(b), d.vo = o;
		hay  = true;
	}
	Parte(7);
	if (a2) {
		if (ps_memo_si + ps_memo_no) g_a2_ps_memo[0].fetch_add(ps_memo_si, std::memory_order_relaxed), g_a2_ps_memo[1].fetch_add(ps_memo_no, std::memory_order_relaxed);
		if (piel_si + piel_no) g_a2_piel_memo[0].fetch_add(piel_si, std::memory_order_relaxed), g_a2_piel_memo[1].fetch_add(piel_no, std::memory_order_relaxed);
	}
	if (!hay) return false;
	{
		VkMemoryBarrier2 mb {VK_STRUCTURE_TYPE_MEMORY_BARRIER_2};
		mb.srcStageMask  = VK_PIPELINE_STAGE_2_EARLY_FRAGMENT_TESTS_BIT | VK_PIPELINE_STAGE_2_LATE_FRAGMENT_TESTS_BIT | VK_PIPELINE_STAGE_2_TRANSFER_BIT |
		                  VK_PIPELINE_STAGE_2_COMPUTE_SHADER_BIT;
		mb.srcAccessMask = VK_ACCESS_2_DEPTH_STENCIL_ATTACHMENT_WRITE_BIT | VK_ACCESS_2_TRANSFER_WRITE_BIT | VK_ACCESS_2_SHADER_STORAGE_WRITE_BIT;
		mb.dstStageMask  = VK_PIPELINE_STAGE_2_EARLY_FRAGMENT_TESTS_BIT | VK_PIPELINE_STAGE_2_LATE_FRAGMENT_TESTS_BIT | VK_PIPELINE_STAGE_2_VERTEX_ATTRIBUTE_INPUT_BIT;
		mb.dstAccessMask = VK_ACCESS_2_DEPTH_STENCIL_ATTACHMENT_READ_BIT | VK_ACCESS_2_DEPTH_STENCIL_ATTACHMENT_WRITE_BIT | VK_ACCESS_2_VERTEX_ATTRIBUTE_READ_BIT;
		VkDependencyInfo di {VK_STRUCTURE_TYPE_DEPENDENCY_INFO};
		di.memoryBarrierCount = 1;
		di.pMemoryBarriers    = &mb;
		D.vkCmdPipelineBarrier2(cb, &di);
	}
	VkRenderingAttachmentInfo dep {VK_STRUCTURE_TYPE_RENDERING_ATTACHMENT_INFO};
	dep.imageView   = t->vista;
	dep.imageLayout = VK_IMAGE_LAYOUT_DEPTH_STENCIL_ATTACHMENT_OPTIMAL;
	dep.loadOp      = VK_ATTACHMENT_LOAD_OP_LOAD;
	dep.storeOp     = VK_ATTACHMENT_STORE_OP_STORE;
	VkRenderingInfo ri {VK_STRUCTURE_TYPE_RENDERING_INFO};
	ri.renderArea.extent = {t->ancho, t->alto};
	ri.layerCount        = 1;
	ri.pDepthAttachment  = &dep;
	const uint32_t vq = Verifica() ? Ver::Reservar(cb, t->dib.data(), t->dib.size(), true, t->c) : UINT32_MAX;
	uint64_t       tg[4] {}, tgq = g2 ? RnEnvio::AhoraNs() : 0; // (12-12 GD2) grabado: 0 barrera+inicio, 1 bucle, 2 grupos, 3 F0
	auto           SubG = [&tg, &tgq, g2](int k) { if (!g2) return; const uint64_t n = RnEnvio::AhoraNs(); tg[k] += n - tgq; tgq = n; };
	uint64_t       n_ps = 0, n_dib = 0, n_grp = 0, n_ok = 0; // (contadores del grabado: una suma por ancla)
	D.vkCmdBeginRendering(cb, &ri);
	const VkViewport vp {0.0f, static_cast<float>(t->alto), static_cast<float>(t->ancho), -static_cast<float>(t->alto), 0.0f, 1.0f};
	const VkRect2D   sc {{0, 0}, {t->ancho, t->alto}};
	D.vkCmdSetViewport(cb, 0, 1, &vp);
	D.vkCmdSetScissor(cb, 0, 1, &sc);
	D.vkCmdSetDepthTestEnable(cb, VK_TRUE);
	D.vkCmdSetDepthWriteEnable(cb, VK_TRUE);
	D.vkCmdSetDepthCompareOp(cb, VK_COMPARE_OP_GREATER_OR_EQUAL);
	VkWriteDescriptorSet w {VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET};
	w.dstBinding      = 0;
	w.descriptorCount = 1;
	w.descriptorType  = VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER;
	w.pBufferInfo     = &t->cbi;
	{ // (F0) pipelines distintos en esta lista (-1 = solo profundidad, 0..3 con PS)
		uint32_t m = 0;
		for (const Dib& d: t->dib)
			if (d.vb != VK_NULL_HANDLE) m |= 1u << static_cast<uint32_t>(d.pipe_t + 1);
		const int c = t->c & 3;
		g_f0_pipes[c].fetch_add(static_cast<uint64_t>(std::popcount(m)), std::memory_order_relaxed);
		g_f0_listas[c].fetch_add(1, std::memory_order_relaxed);
	}
	SubG(0);
	// (12-12 F1/F1b GPU-driven) estaticas (sin PS y con PS de recorte) con direcciones: registro de 144 B + argumentos en
	// el anillo; se dibujan juntas al final (agrupadas por pipeline, texturas y estado de rasterizado, comparados enteros)
	// o, con verificacion, una a una en su sitio con su consulta
	struct GdReg {
		uint64_t ia, va, uva;
		uint32_t isz, uvs;
		float    r[16];
		float    f[12];
	};
	static_assert(sizeof(GdReg) == 144);
	struct GdPend {
		uint32_t    cull, cara, bias, ct, pd, cl;
		int32_t     pipe;
		VkImageView v0, v1;
		VkSampler   s0, s1;
		uint32_t    reg, dib;
		auto        Tupla() const { return std::tie(pipe, v0, v1, s0, s1, cull, cara, bias, ct, pd, cl); }
	};
	static thread_local std::vector<GdPend> gd_pend; // (12-12 ancla2: sin reservar memoria en cada ancla)
	gd_pend.clear();
	VkBuffer uv_buf = VK_NULL_HANDLE;
	uint64_t uv_bda = 0, bda_cache = 0, bda_llam = 0;
	VkBuffer uv_mb[8] {}; // (12-12 GD2) memo de 8 bufers de UV por ancla (fijados en esta lista: misma direccion)
	uint64_t uv_md[8] {};
	uint32_t uv_mn = 0;
	uint32_t            gd_n   = 0;
	const bool          ver_gd = gd && vq != UINT32_MAX;
	auto GdEstado = [&](const Dib& d) {
		D.vkCmdSetCullMode(cb, d.cull);
		D.vkCmdSetFrontFace(cb, static_cast<VkFrontFace>(d.cara));
		D.vkCmdSetDepthBiasEnable(cb, d.bias != 0 ? VK_TRUE : VK_FALSE);
		D.vkCmdSetDepthBias(cb, d.cte, d.clamp, d.pend);
	};
	const uint64_t regs = t->gd_regs.bda;
	auto GdBind = [&](int pipe, size_t i) {
		if (pipe < 0) {
			D.vkCmdBindPipeline(cb, VK_PIPELINE_BIND_POINT_GRAPHICS, Pz(g_vk.pipe_gd, nc));
			D.vkCmdPushDescriptorSetKHR(cb, VK_PIPELINE_BIND_POINT_GRAPHICS, g_vk.layout_gd, 0, 1, &w);
			D.vkCmdPushConstants(cb, g_vk.layout_gd, VK_SHADER_STAGE_VERTEX_BIT, 0, 8, &regs);
			return;
		}
		D.vkCmdBindPipeline(cb, VK_PIPELINE_BIND_POINT_GRAPHICS, Pz(g_vk.pipe_gdt[pipe], nc));
		VkWriteDescriptorSet wt[3] {};
		wt[0] = w;
		for (uint32_t q = 1; q < 3; ++q) {
			wt[q].sType           = VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET;
			wt[q].dstBinding      = q;
			wt[q].descriptorCount = 1;
			wt[q].descriptorType  = VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER;
			wt[q].pImageInfo      = &t->ii[2 * i + (q - 1)];
		}
		D.vkCmdPushDescriptorSetKHR(cb, VK_PIPELINE_BIND_POINT_GRAPHICS, g_vk.layout_gdt, 0, 3, wt);
		D.vkCmdPushConstants(cb, g_vk.layout_gdt, VK_SHADER_STAGE_VERTEX_BIT | VK_SHADER_STAGE_FRAGMENT_BIT, 0, 8, &regs);
	};
	for (size_t i = 0; i < t->dib.size(); ++i) {
		const Dib& d = t->dib[i];
		if (d.vb == VK_NULL_HANDLE) continue;
		const bool gd_pipe = d.pipe_t < 0 ? g_vk.pipe_gd != VK_NULL_HANDLE : (d.pipe_t < 4 && g_vk.pipe_gdt[d.pipe_t] != VK_NULL_HANDLE);
		if (gd && d.t_base == 0 && d.v2 < 0 && gd_pipe) {
			uint64_t uva = 0;
			if (d.pipe_t >= 0 && d.uvb != VK_NULL_HANDLE && d.uvo % 4 == 0 && d.uvs % 4 == 0) {
				uint64_t b0 = 0;
				int mq = -1;
				if (g2)
					for (uint32_t q = 0; q < uv_mn; ++q)
						if (uv_mb[q] == d.uvb) { mq = static_cast<int>(q); break; }
				if (mq >= 0) {
					b0 = uv_md[mq];
					++bda_cache;
				} else if (a2 && d.uvb == uv_buf) { // (12-12 ancla2: mismo VkBuffer fijado en esta lista -> misma direccion)
					b0 = uv_bda;
					++bda_cache;
				} else {
					VkBufferDeviceAddressInfo bi {VK_STRUCTURE_TYPE_BUFFER_DEVICE_ADDRESS_INFO};
					bi.buffer = d.uvb; // (VkBuffer de MallasPuras: creado con SHADER_DEVICE_ADDRESS)
					b0        = D.vkGetBufferDeviceAddress(RnEnvio::g_dev.device, &bi);
					uv_buf = d.uvb, uv_bda = b0;
					if (g2) uv_mb[uv_mn & 7u] = d.uvb, uv_md[uv_mn & 7u] = b0, uv_mn = uv_mn < 8 ? uv_mn + 1 : 8;
					++bda_llam;
				}
				uva               = b0 != 0 ? b0 + d.uvo : 0;
			}
			if (d.gd_va == 0 || d.gd_ia == 0 || (d.pipe_t >= 0 && uva == 0)) {
				g_gd_sin_bda.fetch_add(1, std::memory_order_relaxed);
			} else if (gd_n >= t->gd_cap) {
				g_gd_sin_sitio.fetch_add(1, std::memory_order_relaxed);
			} else {
				const uint32_t k = gd_n++;
				GdReg          r {};
				r.ia = d.gd_ia, r.va = d.gd_va, r.uva = uva, r.isz = d.isz, r.uvs = static_cast<uint32_t>(d.uvs);
				std::memcpy(r.r, d.push, sizeof(r.r));
				if (d.pipe_t >= 0) std::memcpy(r.f, &d.push[16], sizeof(r.f)), ++n_ps;
				if (d.um_dev != 0) { // (12-12 umbral-gpu) direccion del umbral en pad.zw y bit 32
					const uint32_t lo = static_cast<uint32_t>(d.um_dev), hi = static_cast<uint32_t>(d.um_dev >> 32u);
					std::memcpy(&r.r[14], &lo, 4);
					std::memcpy(&r.r[15], &hi, 4);
					uint32_t fb = 0;
					std::memcpy(&fb, &r.f[10], 4);
					fb |= 32u;
					std::memcpy(&r.f[10], &fb, 4);
				}
				std::memcpy(static_cast<uint8_t*>(t->gd_regs.cpu) + uint64_t {k} * 144u, &r, sizeof(r));
				if (ver_gd) { // (verificacion: uno a uno, en su sitio, con su consulta; argumentos en la ranura k)
					const VkDrawIndirectCommand a {d.cuenta, 1, d.inicio, k};
					std::memcpy(static_cast<uint8_t*>(t->gd_args.cpu) + uint64_t {k} * 16u, &a, 16);
					GdEstado(d);
					GdBind(d.pipe_t, i);
					Ver::Antes(cb, d, vq + static_cast<uint32_t>(i));
					D.vkCmdDrawIndirect(cb, t->gd_args.bufer, t->gd_args.offset + uint64_t {k} * 16u, 1, 16);
					Ver::Despues(cb, vq + static_cast<uint32_t>(i));
					++n_dib, ++n_grp, ++n_ok;
				} else {
					GdPend g {};
					g.cull = d.cull, g.cara = d.cara, g.bias = d.bias != 0 ? 1u : 0u;
					std::memcpy(&g.ct, &d.cte, 4);
					std::memcpy(&g.pd, &d.pend, 4);
					std::memcpy(&g.cl, &d.clamp, 4);
					g.pipe = d.pipe_t;
					if (d.pipe_t >= 0) {
						g.v0 = t->ii[2 * i].imageView, g.s0 = t->ii[2 * i].sampler;
						g.v1 = t->ii[2 * i + 1].imageView, g.s1 = t->ii[2 * i + 1].sampler;
					}
					g.reg = k, g.dib = static_cast<uint32_t>(i);
					gd_pend.push_back(g);
				}
				continue;
			}
		}
		D.vkCmdSetCullMode(cb, d.cull);
		D.vkCmdSetFrontFace(cb, static_cast<VkFrontFace>(d.cara));
		D.vkCmdSetDepthBiasEnable(cb, d.bias != 0 ? VK_TRUE : VK_FALSE);
		D.vkCmdSetDepthBias(cb, d.cte, d.clamp, d.pend);
		if (d.pipe_t < 0) {
			D.vkCmdBindPipeline(cb, VK_PIPELINE_BIND_POINT_GRAPHICS, Pz(g_vk.pipe, nc));
			D.vkCmdPushDescriptorSetKHR(cb, VK_PIPELINE_BIND_POINT_GRAPHICS, g_vk.layout, 0, 1, &w);
			D.vkCmdBindVertexBuffers(cb, 0, 1, &d.vb, &d.vo);
			D.vkCmdBindIndexBuffer(cb, d.ib, d.io, d.isz == 4 ? VK_INDEX_TYPE_UINT32 : VK_INDEX_TYPE_UINT16);
			D.vkCmdPushConstants(cb, g_vk.layout, VK_SHADER_STAGE_VERTEX_BIT, 0, 64, d.push);
		} else {
			D.vkCmdBindPipeline(cb, VK_PIPELINE_BIND_POINT_GRAPHICS, Pz(g_vk.pipe_t[d.pipe_t], nc));
			VkWriteDescriptorSet wt[3] {};
			wt[0] = w;
			for (uint32_t q = 1; q < 3; ++q) {
				wt[q].sType           = VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET;
				wt[q].dstBinding      = q;
				wt[q].descriptorCount = 1;
				wt[q].descriptorType  = VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER;
				wt[q].pImageInfo      = &t->ii[2 * i + (q - 1)];
			}
			D.vkCmdPushDescriptorSetKHR(cb, VK_PIPELINE_BIND_POINT_GRAPHICS, g_vk.layout_t, 0, 3, wt);
			const VkBuffer     bufs[2] = {d.vb, d.uvb};
			const VkDeviceSize offs[2] = {d.vo, d.uvo}, pasos[2] = {12, d.uvs};
			D.vkCmdBindVertexBuffers2(cb, 0, 2, bufs, offs, nullptr, pasos);
			D.vkCmdBindIndexBuffer(cb, d.ib, d.io, d.isz == 4 ? VK_INDEX_TYPE_UINT32 : VK_INDEX_TYPE_UINT16);
			if (d.um_dev != 0) { // (12-12 umbral-gpu) no fue por GD: el umbral se lee aqui y se decide como antes (CPU)
				float    pu[28];
				std::memcpy(pu, d.push, sizeof(pu));
				float    u  = 0.0f;
				uint32_t fb = 0;
				(void)Lee(u, d.um_guest);
				std::memcpy(&fb, &pu[26], 4);
				fb &= ~(2u | 64u);
				if (!(u > 1.0f)) fb |= 2u;
				std::memcpy(&pu[26], &fb, 4);
				pu[23] = u;
				g_um[2].fetch_add(1, std::memory_order_relaxed);
				D.vkCmdPushConstants(cb, g_vk.layout_t, VK_SHADER_STAGE_VERTEX_BIT | VK_SHADER_STAGE_FRAGMENT_BIT, 0, 112, pu);
			} else {
				D.vkCmdPushConstants(cb, g_vk.layout_t, VK_SHADER_STAGE_VERTEX_BIT | VK_SHADER_STAGE_FRAGMENT_BIT, 0, 112, d.push);
			}
		}
		if (vq != UINT32_MAX) Ver::Antes(cb, d, vq + static_cast<uint32_t>(i));
		D.vkCmdDrawIndexed(cb, d.cuenta, 1, d.inicio, 0, 0);
		if (vq != UINT32_MAX) Ver::Despues(cb, vq + static_cast<uint32_t>(i));
		++n_ok;
	}
	SubG(1);
	if (!gd_pend.empty()) {
		// (12-12 F1/F1b) un vkCmdDrawIndirect por grupo (pipeline + texturas + estado); argumentos contiguos por grupo
		std::stable_sort(gd_pend.begin(), gd_pend.end(), [](const GdPend& a, const GdPend& b) { return a.Tupla() < b.Tupla(); });
		uint8_t* const args = static_cast<uint8_t*>(t->gd_args.cpu);
		size_t         j    = 0;
		while (j < gd_pend.size()) {
			size_t e = j;
			while (e < gd_pend.size() && gd_pend[e].Tupla() == gd_pend[j].Tupla()) ++e;
			for (size_t q = j; q < e; ++q) {
				const Dib&                  d = t->dib[gd_pend[q].dib];
				const VkDrawIndirectCommand a {d.cuenta, 1, d.inicio, gd_pend[q].reg};
				std::memcpy(args + q * 16u, &a, 16);
			}
			if (j == 0 || gd_pend[j].pipe != gd_pend[j - 1].pipe || gd_pend[j].v0 != gd_pend[j - 1].v0 || gd_pend[j].v1 != gd_pend[j - 1].v1 ||
			    gd_pend[j].s0 != gd_pend[j - 1].s0 || gd_pend[j].s1 != gd_pend[j - 1].s1)
				GdBind(gd_pend[j].pipe, gd_pend[j].dib);
			GdEstado(t->dib[gd_pend[j].dib]);
			D.vkCmdDrawIndirect(cb, t->gd_args.bufer, t->gd_args.offset + j * 16u, static_cast<uint32_t>(e - j), 16);
			++n_grp, n_dib += e - j, n_ok += e - j;
			j = e;
		}
	}
	SubG(2);
	if (n_ps != 0) g_gd_ps.fetch_add(n_ps, std::memory_order_relaxed);
	if (n_dib != 0) g_gd_dib.fetch_add(n_dib, std::memory_order_relaxed);
	if (n_grp != 0) g_gd_grupos.fetch_add(n_grp, std::memory_order_relaxed);
	if (n_ok != 0) g_tarde_ok.fetch_add(n_ok, std::memory_order_relaxed);
	if (g2)
		for (int k = 0; k < 3; ++k) g_tg2[k].fetch_add(tg[k], std::memory_order_relaxed);
	Parte(5); // grabado Vulkan (barrera, render pass, dibujos)
	if (bda_llam != 0) g_a2_bda_llamadas.fetch_add(bda_llam, std::memory_order_relaxed);
	if (bda_cache != 0) g_a2_bda_cache.fetch_add(bda_cache, std::memory_order_relaxed);
	D.vkCmdEndRendering(cb);
	return true;
}

// Graba la lista ENTERA de un tiron (como el hibrido en OnClose). nullptr: no se pudo (nada grabado; lo dibuja el juego).
thread_local Tarde* t_ultima_tarde = nullptr; // (12-11k) la Tarde de la ultima lista grabada en este hilo
RnEnvio::Lista* GrabarLista(Cas& s) {
	t_ultima_tarde = nullptr;
	if (s.dib.empty() || !IniciarVk() || g_vk.pipe == VK_NULL_HANDLE || g_vk.layout == VK_NULL_HANDLE) return nullptr;
	const bool nc = SinZclip(s.c); // (12-12 zclip-9c5f, KYTY_SOMBRAS_9C5F=1: cascada sin recorte Z en el emulador -> gemelos)
	if (nc) g_nc_listas[s.c & 3].fetch_add(1, std::memory_order_relaxed);
	SombrasPurasDestino::Destino dst;
	uint32_t                     capa = 0;
	if (!Destino(s, dst, capa)) {
		g_c[s.c].sin_destino.fetch_add(1, std::memory_order_relaxed);
		return nullptr;
	}
	RnEnvio::Lista* l = RnEnvio::Abrir("sombras-puras", true); // (sin esperar nunca a un trozo ocupado)
	if (l == nullptr) {
		g_c[s.c].sin_lista.fetch_add(1, std::memory_order_relaxed);
		return nullptr;
	}
	// desde aqui lo fijado se suelta al reciclar la lista (tambien si se descarta)
	for (void* b: s.fijadas) RnEnvio::AlReciclar(l, &MallasPuras::SoltarCb, b);
	s.fijadas.clear();
	for (void* c: s.copias) RnEnvio::AlReciclar(l, &CopiaSoltar, c);
	s.copias.clear();
	for (uint64_t c: s.pieles) RnEnvio::AlReciclar(l, &PielSoltar, reinterpret_cast<void*>(c));
	s.pieles.clear();
	// (12-09h) texturas de los PS que muestrean: su vista (como TextureViewInfo: 2D, capa 0, niveles del T#, mapeo del
	// DST_SEL; destruida al reciclar la lista), su fijacion pasa a la lista y la transicion a SHADER_READ_ONLY la hace el
	// emulador al ejecutar el tramo (Recurso::transito_emu, emu_tipo 1: la imagen fijada existe siempre).
	for (TexCas& t: s.tex) {
		VkImageViewCreateInfo ci {VK_STRUCTURE_TYPE_IMAGE_VIEW_CREATE_INFO};
		ci.image            = reinterpret_cast<VkImage>(t.x.imagen);
		ci.viewType         = t.x.vol ? VK_IMAGE_VIEW_TYPE_3D : VK_IMAGE_VIEW_TYPE_2D; // (12-09p: 3D del viento en el VS)
		ci.format           = static_cast<VkFormat>(t.x.formato);
		ci.components       = {static_cast<VkComponentSwizzle>(t.x.mapeo[0]), static_cast<VkComponentSwizzle>(t.x.mapeo[1]),
		                       static_cast<VkComponentSwizzle>(t.x.mapeo[2]), static_cast<VkComponentSwizzle>(t.x.mapeo[3])};
		ci.subresourceRange = {VK_IMAGE_ASPECT_COLOR_BIT, t.x.nivel, t.x.niveles, 0, 1};
		if (RnEnvio::D().vkCreateImageView(RnEnvio::g_dev.device, &ci, nullptr, &t.vista) != VK_SUCCESS) {
			t.vista = VK_NULL_HANDLE;
			RnEnvio::Descartar(l); // (las vistas hechas se destruyen al reciclarla; las fijaciones las suelta SoltarTodas)
			return nullptr;
		}
		RnEnvio::AlReciclar(l, &DestruirVista, reinterpret_cast<void*>(t.vista));
	}
	for (size_t i = 0; i < s.tex.size(); ++i) {
		const TexCas& t = s.tex[i];
		RnEnvio::AlReciclar(l, &TexSoltar, reinterpret_cast<void*>(static_cast<uintptr_t>(t.x.id)));
		bool repetida = false; // (la misma imagen con otro sampler: una transicion)
		for (size_t j = 0; j < i && !repetida; ++j) repetida = s.tex[j].x.id == t.x.id;
		if (repetida) continue;
		RnEnvio::Recurso r;
		r.clave        = uint64_t {t.x.id} | (uint64_t {t.x.gen} << 32u);
		r.imagen       = reinterpret_cast<VkImage>(t.x.imagen);
		r.rango        = {VK_IMAGE_ASPECT_COLOR_BIT, 0, VK_REMAINING_MIP_LEVELS, 0, VK_REMAINING_ARRAY_LAYERS};
		r.uso          = RnEnvio::UsoMuestreo();
		r.transito_emu = true;
		r.emu_tipo     = 1;
		RnEnvio::Usa(l, r);
	}
	s.tex_en_lista = true;
	const VkImageView vista = VistaDe(l, dst.imagen, capa); // (VkResult comprobado dentro; destruida al reciclar la lista)
	const RnEnvio::Subida cam = RnEnvio::Subir(l, 0x720, 256);
	const uint64_t bloque = static_cast<uint64_t>(s.rc[0x20]) & M48; // [Ghidra 0xa04801: la vista de esta cascada]
	if (vista == VK_NULL_HANDLE || cam.cpu == nullptr || !LeeN(cam.cpu, bloque, 0x720)) {
		RnEnvio::Descartar(l);
		return nullptr;
	}
	// (12-09k) los UBO por draw de los VS2, antes de grabar nada: sin sitio, la lista entera se descarta (todo al juego;
	// nunca un draw que el juego no emite sin dibujar)
	thread_local std::vector<RnEnvio::Subida> v2s;
	v2s.clear();
	for (const Dib& d: s.dib) {
		if (d.v2 < 0) continue;
		const uint32_t        ub = (uint32_t {RnVs2::kProgs[d.v2].ubo_dw} * 4u + 15u) & ~15u;
		const RnEnvio::Subida su = RnEnvio::Subir(l, ub, 256);
		if (su.cpu == nullptr) {
			RnEnvio::Descartar(l);
			return nullptr;
		}
		std::memcpy(su.cpu, d.v2ubo, ub);
		v2s.push_back(su);
	}
	const VkCommandBuffer cb = RnEnvio::Comandos(l); // (vkBeginCommandBuffer comprobado en NuevoCb: nulo si fallo)
	if (cb == VK_NULL_HANDLE) {
		RnEnvio::Descartar(l);
		return nullptr;
	}
	const auto& D = RnEnvio::D();
	{
		VkMemoryBarrier2 mb {VK_STRUCTURE_TYPE_MEMORY_BARRIER_2};
		// (+ compute de skinning nativo -> lectura de vertices: piel-sombras.h)
		mb.srcStageMask  = VK_PIPELINE_STAGE_2_EARLY_FRAGMENT_TESTS_BIT | VK_PIPELINE_STAGE_2_LATE_FRAGMENT_TESTS_BIT | VK_PIPELINE_STAGE_2_TRANSFER_BIT |
		                  VK_PIPELINE_STAGE_2_COMPUTE_SHADER_BIT;
		mb.srcAccessMask = VK_ACCESS_2_DEPTH_STENCIL_ATTACHMENT_WRITE_BIT | VK_ACCESS_2_TRANSFER_WRITE_BIT | VK_ACCESS_2_SHADER_STORAGE_WRITE_BIT;
		mb.dstStageMask  = VK_PIPELINE_STAGE_2_EARLY_FRAGMENT_TESTS_BIT | VK_PIPELINE_STAGE_2_LATE_FRAGMENT_TESTS_BIT | VK_PIPELINE_STAGE_2_VERTEX_ATTRIBUTE_INPUT_BIT;
		mb.dstAccessMask = VK_ACCESS_2_DEPTH_STENCIL_ATTACHMENT_READ_BIT | VK_ACCESS_2_DEPTH_STENCIL_ATTACHMENT_WRITE_BIT | VK_ACCESS_2_VERTEX_ATTRIBUTE_READ_BIT;
		VkDependencyInfo di {VK_STRUCTURE_TYPE_DEPENDENCY_INFO};
		di.memoryBarrierCount = 1;
		di.pMemoryBarriers    = &mb;
		D.vkCmdPipelineBarrier2(cb, &di);
	}
	// (como rn-sombras.cpp 3071..3100: adjunto LOAD/STORE en DEPTH_ATTACHMENT, renderArea del mapa, 1 capa)
	VkRenderingAttachmentInfo dep {VK_STRUCTURE_TYPE_RENDERING_ATTACHMENT_INFO};
	dep.imageView   = vista;
	dep.imageLayout = VK_IMAGE_LAYOUT_DEPTH_STENCIL_ATTACHMENT_OPTIMAL;
	dep.loadOp      = VK_ATTACHMENT_LOAD_OP_LOAD;
	dep.storeOp     = VK_ATTACHMENT_STORE_OP_STORE;
	VkRenderingInfo ri {VK_STRUCTURE_TYPE_RENDERING_INFO};
	ri.renderArea.extent = {dst.ancho, dst.alto};
	ri.layerCount        = 1;
	ri.pDepthAttachment  = &dep;
	const uint32_t vq = Verifica() ? Ver::Reservar(cb, s.dib.data(), s.dib.size(), false, s.c) : UINT32_MAX;
	D.vkCmdBeginRendering(cb, &ri);
	D.vkCmdBindPipeline(cb, VK_PIPELINE_BIND_POINT_GRAPHICS, Pz(g_vk.pipe, nc));
	const VkViewport vp {0.0f, static_cast<float>(dst.alto), static_cast<float>(dst.ancho), -static_cast<float>(dst.alto), 0.0f, 1.0f};
	const VkRect2D   sc {{0, 0}, {dst.ancho, dst.alto}};
	D.vkCmdSetViewport(cb, 0, 1, &vp);
	D.vkCmdSetScissor(cb, 0, 1, &sc);
	D.vkCmdSetDepthTestEnable(cb, VK_TRUE);
	D.vkCmdSetDepthWriteEnable(cb, VK_TRUE);
	D.vkCmdSetDepthCompareOp(cb, VK_COMPARE_OP_GREATER_OR_EQUAL);
	VkDescriptorBufferInfo cbi {cam.bufer, cam.offset, 0x720};
	VkWriteDescriptorSet   w {VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET};
	w.dstBinding      = 0;
	w.descriptorCount = 1;
	w.descriptorType  = VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER;
	w.pBufferInfo     = &cbi;
	D.vkCmdPushDescriptorSetKHR(cb, VK_PIPELINE_BIND_POINT_GRAPHICS, g_vk.layout, 0, 1, &w);
	uint64_t ras = ~0ull;
	for (const Dib& d: s.dib) {
		if (d.pipe_t >= 0 || d.v2 >= 0 || d.tarde) continue; // (12-09h: los que muestrean, despues: solo profundidad, el orden no cambia el resultado)
		uint32_t ct = 0, pd = 0;
		std::memcpy(&ct, &d.cte, 4);
		std::memcpy(&pd, &d.pend, 4);
		const uint64_t r = (uint64_t {d.cull} | uint64_t {d.cara} << 2u | uint64_t {d.bias} << 3u) ^ (uint64_t {ct} << 4u) ^ (uint64_t {pd} << 32u) ^ (uint64_t {std::bit_cast<uint32_t>(d.clamp)} * 0x9e3779b97f4a7c15ull);
		if (r != ras) {
			ras = r;
			D.vkCmdSetCullMode(cb, d.cull);
			D.vkCmdSetFrontFace(cb, static_cast<VkFrontFace>(d.cara));
			D.vkCmdSetDepthBiasEnable(cb, d.bias != 0 ? VK_TRUE : VK_FALSE);
			D.vkCmdSetDepthBias(cb, d.cte, d.clamp, d.pend);
		}
		D.vkCmdBindVertexBuffers(cb, 0, 1, &d.vb, &d.vo);
		D.vkCmdBindIndexBuffer(cb, d.ib, d.io, d.isz == 4 ? VK_INDEX_TYPE_UINT32 : VK_INDEX_TYPE_UINT16);
		D.vkCmdPushConstants(cb, g_vk.layout, VK_SHADER_STAGE_VERTEX_BIT, 0, 64, d.push);
		if (vq != UINT32_MAX) Ver::Antes(cb, d, vq + static_cast<uint32_t>(&d - s.dib.data()));
		D.vkCmdDrawIndexed(cb, d.cuenta, 1, d.inicio, 0, 0);
		if (vq != UINT32_MAX) Ver::Despues(cb, vq + static_cast<uint32_t>(&d - s.dib.data()));
	}
	// (12-09h) Los que muestrean (gpu_rn_sombras_uv.vert + gpu_rn_sombras_ps.frag). Profundidad con GREATER_OR_EQUAL y
	// escritura: el valor final de cada texel es el maximo de lo que pasa, igual en cualquier orden.
	int pipe_puesto = -1, tr_puesta = -2, ta_puesta = -2;
	for (const Dib& d: s.dib) {
		if (d.pipe_t < 0 || d.v2 >= 0 || d.tarde) continue;
		if (d.pipe_t != pipe_puesto) {
			pipe_puesto = d.pipe_t;
			D.vkCmdBindPipeline(cb, VK_PIPELINE_BIND_POINT_GRAPHICS, Pz(g_vk.pipe_t[d.pipe_t], nc));
		}
		const int tr = d.t_ruido >= 0 ? d.t_ruido : d.t_alfa, ta = d.t_alfa >= 0 ? d.t_alfa : d.t_ruido;
		if (tr != tr_puesta || ta != ta_puesta) {
			tr_puesta = tr, ta_puesta = ta;
			const TexCas&         xr = s.tex[static_cast<size_t>(tr)];
			const TexCas&         xa = s.tex[static_cast<size_t>(ta)];
			VkDescriptorImageInfo ii[2] {{reinterpret_cast<VkSampler>(xr.sampler), xr.vista, VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL},
			                             {reinterpret_cast<VkSampler>(xa.sampler), xa.vista, VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL}};
			VkWriteDescriptorSet  wt[3] {};
			wt[0]                 = w;
			for (uint32_t q = 1; q < 3; ++q) {
				wt[q].sType           = VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET;
				wt[q].dstBinding      = q;
				wt[q].descriptorCount = 1;
				wt[q].descriptorType  = VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER;
				wt[q].pImageInfo      = &ii[q - 1];
			}
			D.vkCmdPushDescriptorSetKHR(cb, VK_PIPELINE_BIND_POINT_GRAPHICS, g_vk.layout_t, 0, 3, wt);
		}
		uint32_t ct = 0, pd = 0;
		std::memcpy(&ct, &d.cte, 4);
		std::memcpy(&pd, &d.pend, 4);
		const uint64_t r = (uint64_t {d.cull} | uint64_t {d.cara} << 2u | uint64_t {d.bias} << 3u) ^ (uint64_t {ct} << 4u) ^ (uint64_t {pd} << 32u) ^ (uint64_t {std::bit_cast<uint32_t>(d.clamp)} * 0x9e3779b97f4a7c15ull);
		if (r != ras) {
			ras = r;
			D.vkCmdSetCullMode(cb, d.cull);
			D.vkCmdSetFrontFace(cb, static_cast<VkFrontFace>(d.cara));
			D.vkCmdSetDepthBiasEnable(cb, d.bias != 0 ? VK_TRUE : VK_FALSE);
			D.vkCmdSetDepthBias(cb, d.cte, d.clamp, d.pend);
		}
		const VkBuffer     bufs[2] = {d.vb, d.uvb};
		const VkDeviceSize offs[2] = {d.vo, d.uvo}, pasos[2] = {12, d.uvs};
		D.vkCmdBindVertexBuffers2(cb, 0, 2, bufs, offs, nullptr, pasos);
		D.vkCmdBindIndexBuffer(cb, d.ib, d.io, d.isz == 4 ? VK_INDEX_TYPE_UINT32 : VK_INDEX_TYPE_UINT16);
		D.vkCmdPushConstants(cb, g_vk.layout_t, VK_SHADER_STAGE_VERTEX_BIT | VK_SHADER_STAGE_FRAGMENT_BIT, 0, 112, d.push);
		if (vq != UINT32_MAX) Ver::Antes(cb, d, vq + static_cast<uint32_t>(&d - s.dib.data()));
		D.vkCmdDrawIndexed(cb, d.cuenta, 1, d.inicio, 0, 0);
		if (vq != UINT32_MAX) Ver::Despues(cb, vq + static_cast<uint32_t>(&d - s.dib.data()));
	}
	// (12-09k) VS2: su pipeline, camara + UBO por draw + un SSBO por flujo (la camara en los que no se leen: registros 0)
	int    v2_puesto = -1;
	size_t v2i       = 0;
	for (const Dib& d: s.dib) {
		if (d.v2 < 0) continue;
		if (d.v2 != v2_puesto) {
			v2_puesto = d.v2;
			D.vkCmdBindPipeline(cb, VK_PIPELINE_BIND_POINT_GRAPHICS, Pz(g_vk.pipe_v2[d.v2], nc));
		}
		const uint32_t        ub = (uint32_t {RnVs2::kProgs[d.v2].ubo_dw} * 4u + 15u) & ~15u;
		const RnEnvio::Subida su = v2s[v2i++];
		VkDescriptorBufferInfo bi[2 + RnVs2::MaxV] {};
		VkDescriptorImageInfo  iv[RnVs2::MaxT] {};
		VkWriteDescriptorSet   wv[2 + RnVs2::MaxV + RnVs2::MaxT] {};
		bi[0] = cbi;
		bi[1] = {su.bufer, su.offset, ub};
		uint32_t nw = 0;
		for (uint32_t q = 0; q < 2u + d.v2n; ++q) {
			if (q >= 2) {
				const uint32_t f = q - 2;
				bi[q]            = d.v2b[f] != VK_NULL_HANDLE ? VkDescriptorBufferInfo {d.v2b[f], d.v2o[f], VK_WHOLE_SIZE} : cbi;
			}
			wv[nw].sType           = VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET;
			wv[nw].dstBinding      = q == 0 ? 0u : q == 1 ? 3u : 4u + (q - 2u);
			wv[nw].descriptorCount = 1;
			wv[nw].descriptorType  = q < 2 ? VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER : VK_DESCRIPTOR_TYPE_STORAGE_BUFFER;
			wv[nw].pBufferInfo     = &bi[q];
			++nw;
		}
		for (uint32_t k = 0; k < RnVs2::kProgs[d.v2].nt && k < RnVs2::MaxT; ++k) { // (12-09p) texturas del VS en 12 + k
			const TexCas& xt       = s.tex[static_cast<size_t>(d.v2t[k])];
			iv[k]                  = {reinterpret_cast<VkSampler>(xt.sampler), xt.vista, VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL};
			wv[nw].sType           = VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET;
			wv[nw].dstBinding      = 12u + k;
			wv[nw].descriptorCount = 1;
			wv[nw].descriptorType  = VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER;
			wv[nw].pImageInfo      = &iv[k];
			++nw;
		}
		D.vkCmdPushDescriptorSetKHR(cb, VK_PIPELINE_BIND_POINT_GRAPHICS, g_vk.layout_v2, 0, nw, wv);
		uint32_t ct = 0, pd = 0;
		std::memcpy(&ct, &d.cte, 4);
		std::memcpy(&pd, &d.pend, 4);
		const uint64_t r = (uint64_t {d.cull} | uint64_t {d.cara} << 2u | uint64_t {d.bias} << 3u) ^ (uint64_t {ct} << 4u) ^ (uint64_t {pd} << 32u) ^ (uint64_t {std::bit_cast<uint32_t>(d.clamp)} * 0x9e3779b97f4a7c15ull);
		if (r != ras) {
			ras = r;
			D.vkCmdSetCullMode(cb, d.cull);
			D.vkCmdSetFrontFace(cb, static_cast<VkFrontFace>(d.cara));
			D.vkCmdSetDepthBiasEnable(cb, d.bias != 0 ? VK_TRUE : VK_FALSE);
			D.vkCmdSetDepthBias(cb, d.cte, d.clamp, d.pend);
		}
		D.vkCmdBindIndexBuffer(cb, d.ib, d.io, d.isz == 4 ? VK_INDEX_TYPE_UINT32 : VK_INDEX_TYPE_UINT16);
		if (vq != UINT32_MAX) Ver::Antes(cb, d, vq + static_cast<uint32_t>(&d - s.dib.data()));
		D.vkCmdDrawIndexed(cb, d.cuenta, 1, d.inicio, 0, 0);
		if (vq != UINT32_MAX) Ver::Despues(cb, vq + static_cast<uint32_t>(&d - s.dib.data()));
	}
	D.vkCmdEndRendering(cb);
	// (12-10zd) los skin_gpu DIFERIDOS: un paso Llamada que el hilo de render ejecuta en el ancla, detras de esta lista
	Tarde* ta = nullptr;
	for (const Dib& d: s.dib) {
		if (!d.tarde) continue;
		if (ta == nullptr) {
			ta        = new Tarde;
			ta->cbi   = cbi;
			ta->vista = vista;
			ta->ancho = dst.ancho, ta->alto = dst.alto;
			ta->c     = s.c;
			ta->cam_cpu = cam.cpu, ta->cam_src = bloque;
		}
		ta->dib.push_back(d);
		VkDescriptorImageInfo ii[2] {};
		if (d.pipe_t >= 0) {
			const int     tr = d.t_ruido >= 0 ? d.t_ruido : d.t_alfa, tb = d.t_alfa >= 0 ? d.t_alfa : d.t_ruido;
			const TexCas& xr = s.tex[static_cast<size_t>(tr)];
			const TexCas& xa = s.tex[static_cast<size_t>(tb)];
			ii[0]            = {reinterpret_cast<VkSampler>(xr.sampler), xr.vista, VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL};
			ii[1]            = {reinterpret_cast<VkSampler>(xa.sampler), xa.vista, VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL};
		}
		ta->ii.push_back(ii[0]);
		ta->ii.push_back(ii[1]);
	}
	if (ta != nullptr && g_vk.pipe_gd != VK_NULL_HANDLE && GdPosible()) {
		// (12-12 F1 GPU-driven) sitio en el anillo para las estaticas sin PS de esta lista (el ancla, en el hilo de render,
		// no puede tocar el anillo de este hilo): 96 B de registro + 16 B de argumentos por draw
		uint32_t n = 0;
		for (const Dib& d: ta->dib) n += (d.t_base == 0 && d.v2 < 0 && d.e_vb != 0 && d.e_ib != 0) ? 1u : 0u;
		g_gd_cand.fetch_add(n, std::memory_order_relaxed);
		if (n != 0) {
			ta->gd_regs = RnEnvio::Subir(l, uint64_t {n} * 144u, 16);
			ta->gd_args = RnEnvio::Subir(l, uint64_t {n} * 16u, 16);
			if (ta->gd_regs.cpu != nullptr && ta->gd_args.cpu != nullptr) ta->gd_cap = n;
			else g_gd_sin_anillo.fetch_add(1, std::memory_order_relaxed);
		}
	}
	if (ta != nullptr) {
		RnEnvio::AlReciclar(l, &TardeSoltar, ta); // (suelta los VkBuffer fijados en el render y libera; tambien si se descarta)
		RnEnvio::Llamada(l, &GrabarTarde, ta);
		t_ultima_tarde = ta;
	}
	RnEnvio::Cerrar(l);
	return l;
}

int LeerModo() {
	const char* v = std::getenv("KYTY_SOMBRAS_PURAS");
	if (v == nullptr) return 0;
	return v[0] == '2' ? 2 : v[0] == '1' ? 1 : 0;
}

void Informe() {
	for (int i = 0; i < 4; i++) {
		const Cuenta&  q = g_c[i];
		const double   L = q.llamadas.load() == 0 ? 1.0 : static_cast<double>(q.llamadas.load());
		std::printf("[sombras-puras] cascada %d (12-09c) por pase: PARPADEO evitado: vieja sin copia de la fuente (antes leida del destino "
		            "en la RAM, pose antigua) %.1f, fuente sin sitio %.1f | indices: cuenta 0 (nativo sin draw) %.1f | sin_malla: indices %.1f, "
		            "vertices %.1f\n",
		            i, static_cast<double>(q.parpadeo[PVieja].load()) / L, static_cast<double>(q.parpadeo[PSinSitio].load()) / L,
		            static_cast<double>(q.indices_cero.load()) / L, static_cast<double>(q.malla_ib.load()) / L,
		            static_cast<double>(q.malla_vb.load()) / L);
		char           mot[800];
		size_t         at = 0;
		for (uint32_t m = 0; m < MotivosN && at < sizeof(mot); ++m)
			at += static_cast<size_t>(std::snprintf(mot + at, sizeof(mot) - at, " %s %.1f", kMotivo[m], static_cast<double>(q.motivo[m].load()) / L));
		std::printf("[sombras-puras] cascada %d: pases %llu | draws de listas 0/1/3 por pase: NATIVOS %.1f, al juego %.1f (de %.1f) | "
		            "ms por pase (gancho entero) %.3f | listas %llu, anclas %llu, sin ancla (devueltas al juego) %llu, sin destino %llu, "
		            "sin lista %llu | sesgo pendiente %.3f constante %.3f | skin_gpu: bufer sustituido en vuelo %llu | al juego por "
		            "motivo y pase:%s\n",
		            i, static_cast<unsigned long long>(q.llamadas.load()), static_cast<double>(q.nativos.load()) / L,
		            static_cast<double>(q.juego.load()) / L, static_cast<double>(q.entradas.load()) / L,
		            static_cast<double>(q.grab_ns.load()) / 1e6 / L, static_cast<unsigned long long>(q.listas.load()),
		            static_cast<unsigned long long>(q.anclas.load()), static_cast<unsigned long long>(q.anclas_mal.load()),
		            static_cast<unsigned long long>(q.sin_destino.load()), static_cast<unsigned long long>(q.sin_lista.load()),
		            static_cast<double>(q.slope.load()), static_cast<double>(q.cte.load()),
		            static_cast<unsigned long long>(PielSombras::G().sustituidos.load(std::memory_order_relaxed)), mot);
		const double ms = 1e6 * L, tot = static_cast<double>(q.grab_ns.load()) / ms;
		const double an = static_cast<double>(q.anot_ns.load()) / ms, li = static_cast<double>(q.lista_ns.load()) / ms;
		const double vk = static_cast<double>(q.vk_ns.load()) / ms, de = static_cast<double>(q.devolver_ns.load()) / ms;
		std::printf("[sombras-puras] cascada %d desglose ms por pase: total %.3f = clasificar (gancho) %.3f + emision del juego listas "
		            "0/1/3 %.3f + grabado Vulkan (gancho) %.3f + devolver al juego %.3f + resto de 0xa13e60 (juego) %.3f | coste del "
		            "gancho %.3f | animadas viejas (no reescritas en 2 fotogramas) %.1f por pase, nativas %.1f | tabla, bits de "
		            "mat+0x3f4 distintos de 0x203: b0 %.1f b1 %.1f b2 %.1f b3 %.1f b4 %.1f b5 %.1f b6 %.1f b7 %.1f b8 %.1f b9 %.1f\n",
		            i, tot, an, li, vk, de, tot - an - li - vk - de, an + vk, static_cast<double>(q.anim_vieja.load()) / L,
		            static_cast<double>(q.anim_vieja_nat.load()) / L, q.bit_extra[0].load() / L, q.bit_extra[1].load() / L,
		            q.bit_extra[2].load() / L, q.bit_extra[3].load() / L, q.bit_extra[4].load() / L, q.bit_extra[5].load() / L,
		            q.bit_extra[6].load() / L, q.bit_extra[7].load() / L, q.bit_extra[8].load() / L, q.bit_extra[9].load() / L);
		{
			const double eg = static_cast<double>(q.espera_gpu_us.load()) / 1000.0 / L;
			std::printf("[cpu-sombras] cascada %d ms por pase: total %.3f | esperando los bits del culling de la GPU (0xab6080 -> 0xa1f290, "
			            "lectura de vuelta) %.3f | resto de 0xa13e60 sin esa espera %.3f (incluye la espera de la etiqueta 0x8351b0, que "
			            "ejecuta otros jobs mientras tanto)\n",
			            i, tot, eg, tot - an - li - vk - de - eg);
		}
		std::printf("[sombras-puras] cascada %d (12-09b) por pase: animadas recientes %.1f, nativas %.1f (sin fuente en la cola 0xb %.1f) | "
		            "PS: nulo o fundido APAGADO (nativo) %.1f, fundido ACTIVO %.1f, sin datos %.1f, desconocido %.1f | indices: cuenta "
		            "%.1f, fuera del IB %.1f, V# sin alinear %.1f\n",
		            i, static_cast<double>(q.anim_rec.load()) / L, static_cast<double>(q.anim_rec_nat.load()) / L,
		            static_cast<double>(q.anim_sin_fuente.load()) / L, static_cast<double>(q.ps_sin_fundido.load()) / L,
		            static_cast<double>(q.ps_fundido_activo.load()) / L, static_cast<double>(q.ps_sin_datos.load()) / L,
		            static_cast<double>(q.ps_desconocido.load()) / L, static_cast<double>(q.indices_cuenta.load()) / L,
		            static_cast<double>(q.indices_rango.load()) / L, static_cast<double>(q.indices_vb.load()) / L);
	}
	{
		uint64_t vivos = 0, n = 0;
		{
			std::lock_guard lk(g_cp.mx);
			vivos = g_cp.vivos, n = g_cp.por_base.size();
		}
		const uint64_t al = g_cp.altas.load();
		std::printf("[sombras-puras] copias por fotograma quietas (DynamicVertexData, VkBuffer propio): vivas %llu = %.1f MiB | "
		            "subidas %llu (%.1f MiB, %.3f ms de media), reusadas %llu, sin sitio (tope/fotograma) %llu, fallidas %llu, "
		            "bajas %llu\n",
		            static_cast<unsigned long long>(n), static_cast<double>(vivos) / 1048576.0, static_cast<unsigned long long>(al),
		            static_cast<double>(g_cp.altas_bytes.load()) / 1048576.0,
		            al == 0 ? 0.0 : static_cast<double>(g_cp.altas_ns.load()) / 1e6 / static_cast<double>(al),
		            static_cast<unsigned long long>(g_cp.aciertos.load()), static_cast<unsigned long long>(g_cp.sin_sitio.load()),
		            static_cast<unsigned long long>(g_cp.fallos.load()), static_cast<unsigned long long>(g_cp.bajas.load()));
		char     vsl[640] {};
		size_t   at = 0;
		for (const auto& e: g_vsd)
			if (e.h.load() != 0 && at < sizeof(vsl) - 48)
				at += static_cast<size_t>(std::snprintf(vsl + at, sizeof(vsl) - at, " %016llx(%u)=%llu", static_cast<unsigned long long>(e.h.load()),
				                                        e.dw.load(), static_cast<unsigned long long>(e.n.load())));
		std::printf("[sombras-puras] VS desconocidos (motivo VS, FNV hasta s_endpgm (dwords)=draws acumulados; 0 = ranura ilegible):%s\n",
		            at == 0 ? " ninguno" : vsl);
		at = 0, vsl[0] = 0;
		for (const auto& e: g_psd)
			if (e.h.load() != 0 && at < sizeof(vsl) - 48)
				at += static_cast<size_t>(std::snprintf(vsl + at, sizeof(vsl) - at, " %016llx(%u)=%llu", static_cast<unsigned long long>(e.h.load()),
				                                        e.dw.load(), static_cast<unsigned long long>(e.n.load())));
		{ // (12-09h) NATIVOS por clase de PS y fallos de los que muestrean
			char   cl[1400] {};
			size_t a2 = static_cast<size_t>(std::snprintf(cl, sizeof(cl), " nulo/fundido-apagado %llu",
			                                              static_cast<unsigned long long>(g_nat_clase[0].load())));
			for (uint32_t q = 0; q < kPsTexN && a2 < sizeof(cl) - 40; ++q)
				a2 += static_cast<size_t>(std::snprintf(cl + a2, sizeof(cl) - a2, " %s %llu", kPsTex[q].nombre,
				                                        static_cast<unsigned long long>(g_nat_clase[1 + q].load())));
			std::printf("[sombras-puras] (12-09h) NATIVOS por clase de PS (draws acumulados):%s\n", cl);
			{ // (12-09k) NATIVOS por VS nuevo (variantes con UV y VS2) y por que un VS2 va al juego
				char   nv[900] {};
				size_t a6 = 0;
				for (const auto& e: g_nat_vs)
					if (e.h.load() != 0 && a6 < sizeof(nv) - 48)
						a6 += static_cast<size_t>(std::snprintf(nv + a6, sizeof(nv) - a6, " %016llx(%u)=%llu", static_cast<unsigned long long>(e.h.load()),
						                                        e.dw.load(), static_cast<unsigned long long>(e.n.load())));
				a6 += static_cast<size_t>(std::snprintf(nv + a6, sizeof(nv) - a6, " | VS2 al juego:"));
				for (uint32_t m = 0; m < V2MotN && a6 < sizeof(nv) - 60; ++m)
					a6 += static_cast<size_t>(std::snprintf(nv + a6, sizeof(nv) - a6, " %s %llu", kV2Mot[m], static_cast<unsigned long long>(g_v2_mot[m].load())));
				for (uint32_t m = 1; m < RnVs2::MotivosN && a6 < sizeof(nv) - 60; ++m)
					a6 += static_cast<size_t>(std::snprintf(nv + a6, sizeof(nv) - a6, "%s%s %llu", m == 1 ? " (descripcion: " : ", ", RnVs2::MotivoNombre[m],
					                                        static_cast<unsigned long long>(g_v2_desc_mot[m].load())));
				std::printf("[sombras-puras] (12-09k) NATIVOS por VS nuevo (draws acumulados):%s)\n", a6 == 0 ? " ninguno" : nv);
				std::printf("[sombras-puras] (12-09l) VS2 flujo sin VkBuffer por flujo [fuera de bloque / mas largo / sin VkBuffer aun / "
				            "fallido / liberado / listo]: f0 %llu/%llu/%llu/%llu/%llu/%llu f1 %llu/%llu/%llu/%llu/%llu/%llu f2 "
				            "%llu/%llu/%llu/%llu/%llu/%llu f3+ %llu/%llu/%llu/%llu/%llu/%llu\n",
#define V2SB(f) static_cast<unsigned long long>(g_v2_sinbuf[f][0].load()), static_cast<unsigned long long>(g_v2_sinbuf[f][1].load()), \
	            static_cast<unsigned long long>(g_v2_sinbuf[f][2].load()), static_cast<unsigned long long>(g_v2_sinbuf[f][3].load()), \
	            static_cast<unsigned long long>(g_v2_sinbuf[f][4].load()), static_cast<unsigned long long>(g_v2_sinbuf[f][5].load())
				            V2SB(0), V2SB(1), V2SB(2), V2SB(3));
#undef V2SB
				std::printf("[sombras-puras] (12-09n) VS2 flujos de ranura alias (0x400) dados de alta como bloque: %llu (12-10f: de ellos "
				            "bufer POR DEFECTO global *(0x2f0a5f8)+0x600/+0x628, dueno 0, en toda la sesion: %llu) | (12-09o) "
				            "sin VkBuffer aun adelantados en su cola: %llu\n",
				            static_cast<unsigned long long>(g_v2_alias.load()),
				            static_cast<unsigned long long>(MallaNativa::g_alias_global.load()), static_cast<unsigned long long>(g_v2_urgente.load()));
				{ // (12-09o) pares "par VS/PS distinto": VS, PS, via (0 VS2 + PS que muestrea, 1 param0 distinto), lo que exporta el
				  // VS (LayDe) y lo que lee el PS (LayDeTipo), draws
					std::string l;
					char        t[160];
					for (const ParDet& p: g_pardet) {
						if (p.k.load() == 0) continue;
						const uint64_t vh = p.vh.load(), ph = p.ph.load();
						int            tx = -1;
						for (uint32_t i = 0; i < kPsTexN && tx < 0; ++i)
							if (kPsTex[i].h == ph) tx = static_cast<int>(i);
						std::snprintf(t, sizeof(t), " | VS %016llx PS %016llx via %u exporta %u lee %d: %llu", static_cast<unsigned long long>(vh),
						              static_cast<unsigned long long>(ph), p.via.load(), static_cast<unsigned>(LayDe(vh)),
						              tx < 0 ? -1 : static_cast<int>(LayDeTipo(kPsTex[tx].tipo)), static_cast<unsigned long long>(p.n.load()));
						l += t;
					}
					std::printf("[sombras-puras] (12-09o) par VS/PS distinto por par (fuera de tabla %llu)%s\n",
					            static_cast<unsigned long long>(g_pardet_fuera.load()), l.c_str());
				}
			}
			a2 = 0, cl[0] = 0;
			for (uint32_t q = 0; q < SombrasTex::FallosN && a2 < sizeof(cl) - 40; ++q)
				a2 += static_cast<size_t>(std::snprintf(cl + a2, sizeof(cl) - a2, " %s %llu", SombrasTex::kFallo[q],
				                                        static_cast<unsigned long long>(g_tex_fallo[q].load())));
			std::printf("[sombras-puras] (12-09h) PS que muestrean, al juego (draws acumulados): textura no encontrada por motivo:%s | "
			            "par VS/PS distinto %llu | sin datos %llu | UV (formato / tamano / sin pipeline) %llu | LOD sin tramado "
			            "(umbral > 1, nativo sin PS) %llu | tramos sin imagen al ejecutar (todos los pases) %llu\n",
			            cl, static_cast<unsigned long long>(g_tex_par.load()), static_cast<unsigned long long>(g_tex_datos.load()),
			            static_cast<unsigned long long>(g_tex_uv.load()), static_cast<unsigned long long>(g_tex_lod_sin.load()),
			            static_cast<unsigned long long>(RnEnvio::g_tramos_sin_transito.load(std::memory_order_relaxed)));
		}
		std::printf("[sombras-puras] (12-09m) DRAWS PERDIDOS (el juego no los emitio y el nativo no los dibujo; tiene que ser 0) %llu en %llu "
		            "listas%s\n",
		            static_cast<unsigned long long>(RnEnvio::g_draws_perdidos.load()), static_cast<unsigned long long>(RnEnvio::g_listas_perdidas.load()),
		            g_respaldo.load() ? " | RESPALDO AUTOMATICO ACTIVO: todo al juego" : "");
		{ // (12-09i) ALTERNANCIAS nativo <-> juego del mismo draw entre fotogramas seguidos (acumuladas, todas las cascadas)
			char   al[900] {};
			size_t a3 = 0;
			for (uint32_t m = 0; m < MotivosN && a3 < sizeof(al) - 40; ++m)
				a3 += static_cast<size_t>(std::snprintf(al + a3, sizeof(al) - a3, " %s %llu", kMotivo[m],
				                                        static_cast<unsigned long long>(g_es.alt[m].load())));
			std::printf("[sombras-puras] (12-09i) ALTERNANCIAS (draws que cambian respecto al fotograma anterior): a nativo %llu | al juego "
			            "por motivo:%s | caidas retenidas en el juego %llu (draws retenidos %llu) | textura ocupada reusada %llu\n",
			            static_cast<unsigned long long>(g_es.alt[MotivosN].load()), al, static_cast<unsigned long long>(g_es.caidas.load()),
			            static_cast<unsigned long long>(g_es.retenidos.load()), static_cast<unsigned long long>(g_tex_reusada.load()));
			// (12-10n) animada / skin_gpu que alternan, por SITIO exacto de la caida
			std::printf("[sombras-puras] (12-10n) ALTERNANCIAS animada/skin_gpu por sitio: animada sello de otro contador %llu, VS2 %llu, "
			            "sin fuente en la cola %llu, sin sitio para la copia %llu | skin_gpu:",
			            static_cast<unsigned long long>(g_alt_sitio[AsSello].load()), static_cast<unsigned long long>(g_alt_sitio[AsVs2].load()),
			            static_cast<unsigned long long>(g_alt_sitio[AsSinFuente].load()), static_cast<unsigned long long>(g_alt_sitio[AsSinSitio].load()));
			for (uint32_t m = 0; m < SkinMotN; ++m)
				std::printf(" %s %llu,", kSkinMot[m], static_cast<unsigned long long>(g_alt_sitio[AsSkin0 + m].load()));
			std::printf(" otro %llu\n", static_cast<unsigned long long>(g_alt_sitio[AsN].load()));
			// (12-10e) las de PS por su motivo y por PS (antes se contaban y no salian al log)
			a3 = 0, al[0] = 0;
			for (uint32_t m = 0; m < PsMotN && a3 < sizeof(al) - 40; ++m)
				a3 += static_cast<size_t>(std::snprintf(al + a3, sizeof(al) - a3, " %s %llu", kPsMot[m], static_cast<unsigned long long>(g_alt_ps[m].load())));
			a3 += static_cast<size_t>(std::snprintf(al + a3, sizeof(al) - a3, " | por PS:"));
			for (uint32_t q = 0; q < 16 && a3 < sizeof(al) - 40; ++q)
				if (g_alt_psh[q].h.load() != 0)
					a3 += static_cast<size_t>(std::snprintf(al + a3, sizeof(al) - a3, " %016llx=%llu", static_cast<unsigned long long>(g_alt_psh[q].h.load()),
					                                        static_cast<unsigned long long>(g_alt_psh[q].n.load())));
			std::printf("[sombras-puras] (12-10e) ALTERNANCIAS de PS por motivo:%s | dispersas con huecos (al juego) %llu\n", al,
			            static_cast<unsigned long long>(SombrasTex::g_huecos.load(std::memory_order_relaxed)));
			// (12-10z) PARPADEO = 0: cada clave cambia como mucho una vez desde nativo (y queda en el juego); vueltas y
			// cambios en estado estable tienen que ser 0; las cascadas devueltas enteras al juego tambien alternan (todas
			// sus draws): con la espera acotada del cerrojo del destino deben quedar en 0.
			a3 = 0, al[0] = 0;
			for (uint32_t m = 0; m < MotivosN && a3 < sizeof(al) - 40; ++m)
				if (g_es.fijadas[m].load() != 0)
					a3 += static_cast<size_t>(std::snprintf(al + a3, sizeof(al) - a3, " %s %llu", kMotivo[m], static_cast<unsigned long long>(g_es.fijadas[m].load())));
			const auto U = [](const std::atomic<uint64_t>& x) { return static_cast<unsigned long long>(x.load(std::memory_order_relaxed)); };
			std::printf("[sombras-puras] (12-10z) PARPADEO: ALTERNANCIAS EN ESTADO ESTABLE %llu (tiene que ser 0) | vueltas a nativo tras caer %llu "
			            "(0) | claves caidas desde nativo, fijas al juego (una vez en su vida) por motivo:%s | CASCADAS devueltas enteras al juego "
			            "%llu (draws %llu) | cerrojo del destino ocupado: esperado y conseguido %llu, no %llu | textura ocupada de un draw nativo: "
			            "esperada y conseguida %llu, no %llu | animadas sin fuente servidas con el bufer de la cache %llu | piel-sombras "
			            "repedidas al morir el bufer %llu | (12-10zg) caidas tras hueco fijadas al juego %llu\n",
			            U(g_es.estable), U(g_es.vueltas), a3 == 0 ? " ninguna" : al, U(g_es.cascada_n), U(g_es.cascada_draws),
			            U(SombrasPurasDestino::g_espera[0]), U(SombrasPurasDestino::g_espera[1]), U(g_tex_espera[0]), U(g_tex_espera[1]),
			            U(g_anim_por_cache), U(PielSombras::g_repedidas), U(g_es.tras_hueco));
			// (12-10za) promocion unica y esperas cortas de los motivos pasajeros
			std::printf("[sombras-puras] (12-10za) PROMOCIONES UNICAS juego -> nativo %llu (tras %u fotogramas seguidos listos; draws listos "
			            "aplazados %llu) | espera corta de un draw nativo: skin_gpu conseguida %llu, no %llu | sin_malla conseguida %llu, no "
			            "%llu | sin cupo %llu | sin_malla de un draw nativo por estado del bloque: fuera %llu, corto %llu, subiendose %llu, "
			            "fallido %llu, liberado %llu, indices %llu | piel-sombras: re-pedidas resueltas con ObtainBuffer %llu, cascadas "
			            "devueltas sin destino (ver arriba) %llu\n",
			            U(g_es.promos), static_cast<unsigned>(kListos), U(g_es.aplazados), U(g_esp_skin[0]), U(g_esp_skin[1]),
			            U(g_esp_malla[0]), U(g_esp_malla[1]), U(g_esp_sin_cupo), U(g_malla_era_nat[0]), U(g_malla_era_nat[1]),
			            U(g_malla_era_nat[2]), U(g_malla_era_nat[3]), U(g_malla_era_nat[4]), U(g_malla_era_nat[5]),
			            U(PielSombras::g_obtenidas), U(g_es.cascada_n));
		}
		std::printf("[sombras-puras] PS desconocidos (motivo PS, FNV hasta s_endpgm (dwords)=draws acumulados; buscar en E:\\dsdump):%s\n",
		            at == 0 ? " ninguno" : vsl);
		for (uint32_t q = 0; q < 16; ++q) { // (12-09e) codigo de cada PS desconocido, una vez
			uint32_t dos = 2;
			if (!g_psc[q].listo.compare_exchange_strong(dos, 3u, std::memory_order_acquire)) continue;
			const uint32_t n = g_psd[q].dw.load();
			std::printf("[sombras-puras] PS codigo %016llx (%u dwords):", static_cast<unsigned long long>(g_psd[q].h.load()), n);
			for (uint32_t j = 0; j < n && j < 1024u; ++j) std::printf(" %08x", g_psc[q].w[j]);
			std::printf("\n");
		}
		for (uint32_t q = 0; q < 16; ++q) { // (12-09g) codigo de cada VS desconocido, una vez (para hacer sus variantes)
			uint32_t dos = 2;
			if (!g_vsc[q].listo.compare_exchange_strong(dos, 3u, std::memory_order_acquire)) continue;
			const uint32_t n = g_vsd[q].dw.load();
			std::printf("[sombras-puras] VS codigo %016llx (%u dwords):", static_cast<unsigned long long>(g_vsd[q].h.load()), n);
			for (uint32_t j = 0; j < n && j < 1024u; ++j) std::printf(" %08x", g_vsc[q].w[j]);
			std::printf("\n");
		}
		std::printf("[sombras-puras] (12-09g) fuentes de la cola 0xabe120 (gancho en su entrada%s): entradas 0xb de posicion %llu, "
		            "copias propias %llu (%.1f MiB, sin sitio %llu, vivas %.1f MiB) | servidas: copia propia %llu, fuente viva %llu, "
		            "faltaban (pedidas) %llu\n",
		            g_original_cola != nullptr ? "" : ": NO PUESTO", static_cast<unsigned long long>(g_fu.vistas.load()),
		            static_cast<unsigned long long>(g_fu.copiadas.load()), static_cast<double>(g_fu.copiadas_bytes.load()) / 1048576.0,
		            static_cast<unsigned long long>(g_fu.sin_sitio.load()), static_cast<double>(g_fu.copia_vivos) / 1048576.0,
		            static_cast<unsigned long long>(g_fu.servidas_copia.load()), static_cast<unsigned long long>(g_fu.servidas_vivas.load()),
		            static_cast<unsigned long long>(g_fu.faltan.load()));
		std::printf("[sombras-puras] (12-09j) animada sin fuente: submalla nunca vista en la cola %llu, vista con otro fotograma %llu, "
		            "bytes distintos %llu | animadas que eran salida de skinning (a nativo por piel-sombras) %llu | (12-09p) de "
		            "skinning por la seleccion de 0xabbc90 %llu\n",
		            static_cast<unsigned long long>(g_fu_nunca.load()), static_cast<unsigned long long>(g_fu_otro_fot.load()),
		            static_cast<unsigned long long>(g_fu_bytes.load()), static_cast<unsigned long long>(g_skin_nat_por_tabla.load()),
		            static_cast<unsigned long long>(g_skin_por_sel.load()));
		char   sk[400] {};
		size_t a4 = 0;
		for (uint32_t m = 0; m < SkinMotN && a4 < sizeof(sk) - 60; ++m)
			a4 += static_cast<size_t>(std::snprintf(sk + a4, sizeof(sk) - a4, " %s %llu |", kSkinMot[m], static_cast<unsigned long long>(g_skin_mot[m].load())));
		std::printf("[sombras-puras] (12-09j) skin_gpu al juego por motivo (draws acumulados):%s nativas sin dispatch este fotograma (misma "
		            "pose que el juego) %llu | sustituidos en vuelo %llu | (12-09l) skin_gpu NATIVAS %llu\n",
		            sk, static_cast<unsigned long long>(g_skin_nat_sello_viejo.load()),
		            static_cast<unsigned long long>(PielSombras::G().sustituidos.load(std::memory_order_relaxed)),
		            static_cast<unsigned long long>(g_skin_nat_ok.load()));
		std::printf("[sombras-puras] (12-10zd) skin_gpu DIFERIDAS al hilo de render (salida resuelta en el ancla): anotadas %llu, "
		            "dibujadas %llu, PERDIDAS %llu (tiene que ser 0) | (12-10zf) perdidas por motivo: sin contexto %llu, sin bufer %llu, "
		            "no cubre %llu, sin alinear %llu | resueltas con el bufer de ObtainBuffer no registrado %llu, con bytes de la CPU %llu | "
		            "sin destino por motivo: objeto %llu, registros %llu, sin direccion %llu, imagen no encontrada %llu, capa/formato %llu\n",
		            static_cast<unsigned long long>(g_tarde_anot.load()), static_cast<unsigned long long>(g_tarde_ok.load()),
		            static_cast<unsigned long long>(g_tarde_perdidas.load()), static_cast<unsigned long long>(PielPuraResolverMotivo(0)),
		            static_cast<unsigned long long>(PielPuraResolverMotivo(1)), static_cast<unsigned long long>(PielPuraResolverMotivo(2)),
		            static_cast<unsigned long long>(PielPuraResolverMotivo(3)), static_cast<unsigned long long>(PielPuraResolverMotivo(4)),
		            static_cast<unsigned long long>(PielPuraResolverMotivo(5)), static_cast<unsigned long long>(g_dst_mot[0].load()),
		            static_cast<unsigned long long>(g_dst_mot[1].load()), static_cast<unsigned long long>(g_dst_mot[2].load()),
		            static_cast<unsigned long long>(g_dst_mot[3].load()), static_cast<unsigned long long>(g_dst_mot[4].load()));
		std::printf("[sombras-puras] (12-11) LIMPIO %s: diferidas sin copia (ObtainBuffer en el ancla) skinning %llu, animadas/recientes "
		            "%llu | copias propias vivas %.1f MB (con LIMPIO tiene que ser 0.0)\n",
		            NativoLimpio() ? "SI" : "no", static_cast<unsigned long long>(g_limpio_skin.load()),
		            static_cast<unsigned long long>(g_limpio_anim.load()), static_cast<double>(g_cp.vivos) / 1048576.0);
		std::printf("[sombras-puras] (12-11d) filas de instancia releidas en el ancla: iguales %llu, CAMBIADAS desde el gancho %llu "
		            "(cambiadas = el juego reescribio la fila entre su job y el draw: antes el nativo usaba la vieja)\n",
		            static_cast<unsigned long long>(g_filas_ancla[0].load()), static_cast<unsigned long long>(g_filas_ancla[1].load()));
		if (HiloOn()) {
			const auto C = [](int k, int j) { return static_cast<unsigned long long>(g_hilo_c[k][j].load()); };
			const uint64_t ce = g_hilo_con_envio.load();
			std::printf("[sombras-hilo] (12-11k) ENVIO -> ANCLA: listas fotografiadas al enviar %llu, sin foto %llu | de media %.0f us "
			            "entre envio y ancla | lectura al enviar %.3f ms en total | igual/CAMBIADO: filas %llu/%llu, PS %llu/%llu, "
			            "rango de indices %llu/%llu, base de indices %llu/%llu (CAMBIADO 0 = definitivo al enviar: se puede preparar "
			            "en otro hilo)\n",
			            static_cast<unsigned long long>(ce), static_cast<unsigned long long>(g_hilo_sin_envio.load()),
			            ce == 0 ? 0.0 : static_cast<double>(g_hilo_us_envio_ancla.load()) / static_cast<double>(ce),
			            static_cast<double>(g_hilo_ns_lectura.load()) / 1e6, C(0, 0), C(0, 1), C(1, 0), C(1, 1), C(2, 0), C(2, 1), C(3, 0),
			            C(3, 1));
		}
		std::printf("[sombras-puras] (12-11o) camara de la cascada (rc[0x20], 0x720 B) releida en el ancla: igual %llu / CAMBIADA %llu\n",
		            static_cast<unsigned long long>(g_cam_ancla[0].load()), static_cast<unsigned long long>(g_cam_ancla[1].load()));
		std::printf("[sombras-puras] (12-11m) T# del recorte cambiado en el ancla: misma textura %llu | otra, con la vista de AHORA %llu | "
		            "otra SIN vista publicada (queda la del anotar; tiene que ser ~0) %llu\n",
		            static_cast<unsigned long long>(g_rec_ancla[0].load()), static_cast<unsigned long long>(g_rec_ancla[1].load()),
		            static_cast<unsigned long long>(g_rec_ancla[2].load()));
		std::printf("[sombras-puras] (12-11l) T# releidos en el ancla (igual/CAMBIADO): ruido camara+0xa00 %llu/%llu, recorte %llu/%llu "
		            "(CAMBIADO = el nativo muestrea otra textura que el juego)\n",
		            static_cast<unsigned long long>(g_tex_ancla[0][0].load()), static_cast<unsigned long long>(g_tex_ancla[0][1].load()),
		            static_cast<unsigned long long>(g_tex_ancla[1][0].load()), static_cast<unsigned long long>(g_tex_ancla[1][1].load()));
		std::printf("[sombras-puras] (12-11i) VS 9c5f1fe2d67ef309 dibujado por el JUEGO (decision hasta hallar su causa): %llu draws\n",
		            static_cast<unsigned long long>(g_9c5f_al_juego.load()));
		if (SombrasPurasSesgo::On()) {
			const uint64_t pf = SombrasPurasSesgo::g_pof[2].load(std::memory_order_relaxed);
			std::printf("[sombras-puras] (12-12 sesgo-9c5f) KYTY_SOMBRAS_9C5F=1: 9c5f nativos con sesgo exacto %llu | al juego: registros "
			            "sin anotar %llu, cara de detras %llu | cascada 2: anotado %d neg_num_db_bits %d float %d clamp %g\n",
			            static_cast<unsigned long long>(g_sesgo9[0].load()), static_cast<unsigned long long>(g_sesgo9[1].load()),
			            static_cast<unsigned long long>(g_sesgo9[2].load()), static_cast<int>(pf >> 63u), static_cast<int>(static_cast<int8_t>(pf & 0xffu)),
			            static_cast<int>((pf >> 8u) & 1u), static_cast<double>(std::bit_cast<float>(static_cast<uint32_t>((pf >> 16u) & 0xffffffffull))));
			auto Zc = [](int c, int k) { return static_cast<unsigned long long>(SombrasPurasSesgo::g_zc[c][k].load(std::memory_order_relaxed)); };
			auto Nl = [](int c) { return static_cast<unsigned long long>(g_nc_listas[c].load(std::memory_order_relaxed)); };
			std::printf("[sombras-puras] (12-12 zclip-9c5f) draws del emulador con recorte Z / SIN recorte Z: c0 %llu/%llu c1 %llu/%llu "
			            "c2 %llu/%llu c3 %llu/%llu | listas nativas grabadas SIN recorte Z: c0 %llu c1 %llu c2 %llu c3 %llu | gemelos %u, "
			            "sin gemelo %llu | Z en [-1,1] (!dx_clip_space, el nativo NO lo hace; tiene que ser 0): c0 %llu c1 %llu c2 %llu c3 %llu\n",
			            Zc(0, 0), Zc(0, 1), Zc(1, 0), Zc(1, 1), Zc(2, 0), Zc(2, 1), Zc(3, 0), Zc(3, 1), Nl(0), Nl(1), Nl(2), Nl(3),
			            g_par_nc_n.load(std::memory_order_relaxed), static_cast<unsigned long long>(g_nc_sin_gemelo.load(std::memory_order_relaxed)),
			            static_cast<unsigned long long>(SombrasPurasSesgo::g_neg11[0].load()), static_cast<unsigned long long>(SombrasPurasSesgo::g_neg11[1].load()),
			            static_cast<unsigned long long>(SombrasPurasSesgo::g_neg11[2].load()), static_cast<unsigned long long>(SombrasPurasSesgo::g_neg11[3].load()));
		}
		std::printf("[sombras-puras] (12-11h) fundidos que el nativo no sabe tramar, dibujados por el JUEGO: %llu | saltados por datos "
		            "ilegibles en el ancla (tiene que ser ~0): %llu\n",
		            static_cast<unsigned long long>(g_fade_al_juego.load()), static_cast<unsigned long long>(g_ilegible_ancla.load()));
		std::printf("[sombras-puras] (12-11g) releido en el ancla: fundido del PS apagado %llu / ENCENDIDO %llu | "
		            "rango de indices igual %llu / CAMBIADO %llu | base de indices igual %llu / CAMBIADA %llu\n",
		            static_cast<unsigned long long>(g_fade_ancla[0].load()), static_cast<unsigned long long>(g_fade_ancla[1].load()),
		            static_cast<unsigned long long>(g_rango_ancla[0].load()), static_cast<unsigned long long>(g_rango_ancla[1].load()),
		            static_cast<unsigned long long>(g_ib_ancla[0].load()), static_cast<unsigned long long>(g_ib_ancla[1].load()));
		std::printf("[sombras-puras] (12-11f) estaticas con vertices/indices de la cache del emulador en el ancla: %llu, sin resolver "
		            "(quedan con MallasPuras) %llu\n",
		            static_cast<unsigned long long>(g_est_cache[0].load()), static_cast<unsigned long long>(g_est_cache[1].load()));
		std::printf("[sombras-puras] (12-11e) parametros del PS de recorte releidos en el ancla: iguales %llu, CAMBIADOS %llu\n",
		            static_cast<unsigned long long>(g_ps_ancla[0].load()), static_cast<unsigned long long>(g_ps_ancla[1].load()));
	}
	std::fflush(stdout);
}

// (=1) Lectura de una cascada: solo cuenta las entradas.
void Leer(const int64_t* rc) {
	const int c = static_cast<int>(rc[0x15]);
	if (c < 0 || c > 3) return;
	Cuenta& k = g_c[c];
	k.llamadas.fetch_add(1, std::memory_order_relaxed);
	const uint64_t cont = static_cast<uint64_t>(rc[0x10]);
	static constexpr int kListas[3] = {0, 1, 3};
	for (int l: kListas) {
		uint64_t be[2] {};
		if (!Lee(be, cont + 0x178 + static_cast<uint64_t>(l) * 0x28) || be[1] < be[0] || be[1] - be[0] > (1ull << 24u)) continue;
		k.entradas.fetch_add((be[1] - be[0]) / 0x20, std::memory_order_relaxed);
		k.juego.fetch_add((be[1] - be[0]) / 0x20, std::memory_order_relaxed);
	}
	if (c == 0 && (k.llamadas.load() == 1 || k.llamadas.load() % 600 == 0)) Informe();
}

// ---- (=2) gancho de 0xab57d0: solo decide y anota; ninguna llamada de Vulkan aqui ----
KYTY_SYSV_ABI uint64_t GanchoLista(uint64_t renderer, uint64_t cont, int64_t* rc, int32_t lista, int32_t cascada) {
	Cas* const sp = t_cas;
	if (sp == nullptr || sp->rc != rc || rc == nullptr || sp->no || (lista != 0 && lista != 1 && lista != 3) || cascada != sp->c)
		return g_original_lista(renderer, cont, rc, lista, cascada);
	Cas&     s    = *sp;
	uint32_t ctxf = 0;
	if (!Lee(ctxf, static_cast<uint64_t>(rc[0]) + 8) || (ctxf & 4u) != 0) return g_original_lista(renderer, cont, rc, lista, cascada);
	auto* const    be = reinterpret_cast<uint64_t*>(cont + 0x178 + static_cast<uint64_t>(lista) * 0x28);
	const uint64_t b = be[0], e = be[1];
	if (e <= b || (e - b) % 0x20 != 0 || (e - b) > (1ull << 22u)) return g_original_lista(renderer, cont, rc, lista, cascada);
	Cuenta&        k = g_c[s.c];
	const uint64_t n = (e - b) / 0x20;
	k.entradas.fetch_add(n, std::memory_order_relaxed);
	std::vector<uint8_t> resto;
	auto&                grab = s.grabadas[lista == 3 ? 1 : 0];
	uint64_t             nat  = 0;
	const uint64_t       ta   = RnEnvio::AhoraNs();
	for (uint64_t p = b; p < e; p += 0x20) {
		auto&        dst = Anotar(s, p) ? (++nat, grab) : resto;
		const size_t at  = dst.size();
		dst.resize(at + 0x20);
		std::memcpy(dst.data() + at, reinterpret_cast<const void*>(p), 0x20);
	}
	const uint64_t tb = RnEnvio::AhoraNs();
	k.anot_ns.fetch_add(tb - ta, std::memory_order_relaxed);
	k.nativos.fetch_add(nat, std::memory_order_relaxed);
	k.juego.fetch_add(n - nat, std::memory_order_relaxed);
	if (g_doble || Verifica() || nat == 0) { // (VERIFICA: el juego emite todo; lo nativo solo se compara)
		const uint64_t r = g_original_lista(renderer, cont, rc, lista, cascada);
		k.lista_ns.fetch_add(RnEnvio::AhoraNs() - tb, std::memory_order_relaxed);
		return r;
	}
	if (resto.empty()) return n; // (todas anotadas: el juego no emite nada de esta lista)
	// Lo no cubierto lo emite el juego EN SU SITIO: la lista del contenedor apunta un momento a las que quedan (en orden).
	be[0] = reinterpret_cast<uint64_t>(resto.data());
	be[1] = be[0] + resto.size();
	(void)g_original_lista(renderer, cont, rc, lista, cascada);
	k.lista_ns.fetch_add(RnEnvio::AhoraNs() - tb, std::memory_order_relaxed);
	be[0] = b, be[1] = e;
	return n;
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

// Sin ancla valida: lo grabado lo emite el juego en este mismo pase (nunca hueco).
void DevolverAlJuego(Cas& s, int64_t* rc, int c) {
	auto* const    be  = reinterpret_cast<uint64_t*>(static_cast<uint64_t>(rc[0x10]) + 0x178);
	const uint64_t b0  = be[0], e0 = be[1];
	const int32_t  p27 = static_cast<int32_t>(rc[0x27]);
	uint64_t       ren = 0;
	(void)Lee(ren, kEb + kRenderer);
	s.rc = nullptr; // (GanchoLista deja pasar)
	for (int g = 0; g < 2; ++g) {
		if (s.grabadas[g].empty()) continue;
		be[0] = reinterpret_cast<uint64_t>(s.grabadas[g].data());
		be[1] = be[0] + s.grabadas[g].size();
		*reinterpret_cast<int32_t*>(&rc[0x27]) = g == 0 ? 0 : 0xc; // (pase de las listas 0/1 y de la lista 3, 0xa13e60)
		(void)g_original_lista(ren, static_cast<uint64_t>(rc[0x10]), rc, 0, c);
	}
	be[0] = b0, be[1] = e0;
	*reinterpret_cast<int32_t*>(&rc[0x27]) = p27;
}

KYTY_SYSV_ABI void Gancho(int64_t* rc) {
	if (AbApagado()) { // (ventana A/B sin nativo: juego/emulador tal cual, sin lectura)
		g_original(rc);
		return;
	}
	if (g_modo != 2 || g_original_lista == nullptr || Respaldo()) {
		Leer(rc);
		g_original(rc);
		return;
	}
	const int c = static_cast<int>(rc[0x15]);
	if (c < 0 || c > 3) {
		g_original(rc);
		return;
	}
	Cas s; // (en la pila de ESTA llamada: un job anidado en el mismo hilo tiene la suya)
	s.rc = rc, s.c = c, s.t0 = RnEnvio::AhoraNs(), s.prev = t_cas;
	t_cas    = &s;
	Cuenta& k = g_c[c];
	k.llamadas.fetch_add(1, std::memory_order_relaxed);
	const uint64_t esp0 = Parpadeo6::t_espera_us;
	g_original(rc);
	k.espera_gpu_us.fetch_add(Parpadeo6::t_espera_us - esp0, std::memory_order_relaxed);
	t_cas = s.prev;
	if (Verifica() && c == 0) Ver::Leer();
	if (!s.dib.empty() && (!g_doble || Verifica())) {
		const uint64_t  tv = RnEnvio::AhoraNs();
		RnEnvio::Lista* l  = GrabarLista(s); // (Vulkan solo aqui, de un tiron)
		k.vk_ns.fetch_add(RnEnvio::AhoraNs() - tv, std::memory_order_relaxed);
		bool            ok = false;
		if (l != nullptr) {
			k.listas.fetch_add(1, std::memory_order_relaxed);
			// ANCLA: donde el juego escribira su siguiente paquete. Sin sitio en el bloque (el juego saltaria a otro y el
			// ancla no se alcanzaria) la lista se descarta y lo anotado lo emite el juego aqui mismo.
			auto*      cmd  = reinterpret_cast<AgcCommandBuffer*>(*reinterpret_cast<uint64_t*>(rc[0]));
			const bool cabe = cmd != nullptr && cmd->cursor_up != nullptr && cmd->cursor_down > cmd->cursor_up &&
			                  static_cast<uint64_t>(cmd->cursor_down - cmd->cursor_up) > uint64_t {cmd->reserved_dw} + 1024u;
			l->garantia = Verifica() ? 0u : static_cast<uint32_t>(s.dib.size()); // (12-09m: el juego no los emite; si no se ejecutan, perdidos)
			ok = cabe && RnEnvio::AsociarAncla(l, cmd->cursor_up); // (si falla, AsociarTramo ya la descarto, sin perdida)
			if (ok && HiloOn() && t_ultima_tarde != nullptr) { // (12-11k) a fotografiar al enviar su DCB
				std::lock_guard lk(g_hilo_mx);
				t_ultima_tarde->ancla = cmd->cursor_up;
				g_hilo_pend.push_back(t_ultima_tarde);
			}
			if (!cabe) l->garantia = 0;
			if (!cabe) RnEnvio::Descartar(l);
		}
		if (ok) {
			k.anclas.fetch_add(1, std::memory_order_relaxed);
		} else {
			k.anclas_mal.fetch_add(1, std::memory_order_relaxed);
			g_es.cascada_n.fetch_add(1, std::memory_order_relaxed);
			g_es.cascada_draws.fetch_add(s.dib.size(), std::memory_order_relaxed);
			const uint64_t td = RnEnvio::AhoraNs();
			if (!Verifica()) DevolverAlJuego(s, rc, c); // (VERIFICA: el juego ya lo emitio todo)
			k.devolver_ns.fetch_add(RnEnvio::AhoraNs() - td, std::memory_order_relaxed);
		}
	}
	SoltarTodas(s); // (lo fijado que no paso a una lista)
	k.grab_ns.fetch_add(RnEnvio::AhoraNs() - s.t0, std::memory_order_relaxed);
	if (c == 0 && (k.llamadas.load() == 1 || k.llamadas.load() % 600 == 0)) Informe();
}

bool Parchear(uint64_t at, const uint8_t* esperado, size_t n_cmp, size_t n_mov, void* destino, void** trampolin) {
	auto*   p = reinterpret_cast<uint8_t*>(kEb + at);
	uint8_t cur[64] {};
	if (n_cmp > sizeof(cur) || n_mov < 12 || n_mov > 16) return false;
	if (!Libs::LibKernel::Memory::NativeGuardedRead(cur, p, n_cmp) || std::memcmp(cur, esperado, n_cmp) != 0) return false;
	auto* t = static_cast<uint8_t*>(VirtualAlloc(nullptr, 64, MEM_COMMIT | MEM_RESERVE, PAGE_EXECUTE_READWRITE));
	if (t == nullptr) return false;
	std::memcpy(t, esperado, n_mov);
	const uint64_t vuelta = kEb + at + n_mov; // (rax libre ahi: lo siguiente lo vuelve a cargar)
	t[n_mov] = 0x48, t[n_mov + 1] = 0xb8;
	std::memcpy(t + n_mov + 2, &vuelta, 8);
	t[n_mov + 10] = 0xff, t[n_mov + 11] = 0xe0; // movabs rax; jmp rax
	*trampolin = t;
	uint8_t        nuevo[16];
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
}

} // namespace

// Se llama desde el hilo del juego (RnSombras::OnOpen) cuando el juego ya esta cargado. Una sola vez.
void Instalar() {
	static std::atomic<int> hecho {0};
	int                     esperado = 0;
	if (!hecho.compare_exchange_strong(esperado, 1)) return;
	AbMemGpu::g_muestra.store(&MuestraMem, std::memory_order_release);
	if (HiloOn()) SombrasPurasEnvio::g_fn.store(&AlEnviarDcb, std::memory_order_release); // (12-11k) // (12-11: RAM/VRAM por ventana de [convar-ab])
	g_modo = LeerModo();
	if (g_modo == 0) {
		std::printf("[sombras-puras] apagado (KYTY_SOMBRAS_PURAS=1 lectura, =2 dibujo nativo)\n");
		return;
	}
	g_doble = [] {
		const char* v = std::getenv("KYTY_SOMBRAS_PURAS_DOBLE");
		return v != nullptr && v[0] == '1';
	}();
	// (=2: primero 0xab57d0; sin el, todo queda en lectura)
	if (g_modo == 2) {
		void* t = nullptr;
		if (Parchear(kLista, kListaCod, sizeof(kListaCod), kListaMov, reinterpret_cast<void*>(&GanchoLista), &t)) {
			g_original_lista = reinterpret_cast<OriginalLista>(t);
		} else {
			std::printf("[sombras-puras] 0xab57d0: bytes distintos (otro gancho ahi: KYTY_NATIVO_PASE_SOMBRAS / PORT_R?): =2 queda en LECTURA\n");
			g_modo = 1;
		}
	}
	if (g_modo == 2 && NativoLimpio())
		std::printf("[sombras-puras] LIMPIO: sin gancho de la cola 0xabe120 ni copias propias de vertices (todo del BufferCache)\n");
	if (g_modo == 2 && !NativoLimpio()) { // (12-09g) la cola 0xabe120 leida en su entrada: fuentes de los vertices por fotograma
		void* tc = nullptr;
		if (Parchear(kCola, kColaCod, sizeof(kColaCod), kColaMov, reinterpret_cast<void*>(&GanchoCola), &tc)) {
			g_original_cola = reinterpret_cast<OriginalCola>(tc);
			// (12-10, rn-cola-fuentes.h) las fuentes de la cola tambien para escena-pura (animadas de CPU en nativo)
			RnColaFuentes::g_fuente.store(&FuenteDe, std::memory_order_release);
		} else
			std::printf("[sombras-puras] 0xabe120: bytes distintos (otro gancho ahi?): sin fuentes, las animadas siguen al juego\n");
	}
	void* t = nullptr;
	if (!Parchear(kDibujo, kPrologo, sizeof(kPrologo), sizeof(kPrologo), reinterpret_cast<void*>(&Gancho), &t)) {
		std::printf("[sombras-puras] 0xa13e60: bytes distintos (otra version del eboot?): gancho NO puesto\n");
		std::fflush(stdout);
		return; // (0xab57d0 sin 0xa13e60: GanchoLista deja pasar todo, t_cas.rc nunca coincide)
	}
	g_original = reinterpret_cast<Original>(t);
	std::printf("[sombras-puras] gancho PUESTO en FUN_00a13e60%s (modo %s%s)\n", g_modo == 2 ? " y FUN_00ab57d0" : "",
	            g_modo == 2 ? "DIBUJO NATIVO: listas 0/1/3 en Vulkan propio, lo demas lo emite el juego" : "LECTURA",
	            g_doble ? "; DOBLE de desarrollo: el juego emite tambien lo grabado" : "");
	std::fflush(stdout);
}

} // namespace SombrasPuras

// (12-12 censo-xpr) ¿Lo dibuja GD? (uno de kPsTex; el PS nulo lo decide quien llama)
bool SombrasPurasPsGd(uint64_t h, uint32_t dw) {
	return SombrasPuras::TexDe(h, dw) >= 0;
}
