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
//            item[4]+0x38, inicio item[4]+0x3c) (DrawIndexOffset).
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
#include "local/mallas-puras.h"
#include "local/piel-sombras.h"
#include "native/piel-pura-hecho.h"
#include "native/rn/rn-envio.h"
#include "native/rn/rn-sombras-puras.h"

#if __has_include("gpu_blit_shaders/gpu_rn_sombras_spv.h")
#include "gpu_blit_shaders/gpu_rn_sombras_spv.h"
#define SOMBRAS_PURAS_SPV 1
#endif

#include <algorithm>
#include <atomic>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <memory>
#include <mutex>
#include <unordered_map>
#include <vector>

#if defined(_WIN32)
#include <windows.h>
#endif

#ifndef KYTY_SYSV_ABI
#define KYTY_SYSV_ABI __attribute__((sysv_abi))
#endif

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

template <class T>
bool Lee(T& out, uint64_t addr) {
	return addr != 0 && Libs::LibKernel::Memory::NativeGuardedRead(&out, reinterpret_cast<const void*>(addr), sizeof(T));
}
bool LeeN(void* out, uint64_t addr, uint64_t n) {
	return addr != 0 && Libs::LibKernel::Memory::NativeGuardedRead(out, reinterpret_cast<const void*>(addr), n);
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

// ---- clasificacion de programas por direccion del sce::Agc::Shader (cabecera leida una vez por direccion) ----
// (12-09b) PS de fundido por distancia (render-nativo.h ClaseDePs, desensamblados llvm-mc gfx1013): con su interruptor a 0
// el PS no descarta nada (s_cbranch_scc0 / v_cmpx_ne_u32 + s_cbranch_execz al final: exp null sin kill) = solo profundidad.
enum Clase : int8_t { CNo = 0, CMatriz = 1, CCuat = 2, CPsNulo = 3, CPsFObj28 = 4, CPsFObj2C = 5, CPsFTope = 6, CPsFInst = 7, CPsFTope2 = 8 };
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
			    {0x256bc396593a5d4dull, 83}, {0x6eae0a36b904060bull, 82}, {0x801ac7ec765c979aull, 91}};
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
};
Vk g_vk;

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
	const VkResult r = D.vkCreateGraphicsPipelines(dev, VK_NULL_HANDLE, 1, &pc, nullptr, &g_vk.pipe);
	D.vkDestroyShaderModule(dev, vs, nullptr);
	if (r != VK_SUCCESS) g_vk.pipe = VK_NULL_HANDLE;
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
	float        push[16] {};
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
	std::vector<uint8_t> grabadas[2]; // (copias de las entradas grabadas: [0] listas 0/1 (pase 0), [1] lista 3 (pase 0xc))
	Cas*                 prev = nullptr;
};
thread_local Cas* t_cas = nullptr; // (la cascada en curso de este hilo; las anidadas se apilan por prev)

// Destino de la cascada desde el RT que 0xa13650 pasa a 0x912080 [Ghidra 0xa13650 / 0x912080].
bool Destino(const Cas& s, SombrasPurasDestino::Destino& d, uint32_t& capa) {
	uint64_t       robj = 0;
	const uint64_t rt   = static_cast<uint64_t>(s.rc[7]) + 0x758 + static_cast<uint64_t>(s.c + 0x29) * 0x50;
	if (!Lee(robj, rt + 8 * 8) || robj == 0) return false;
	uint32_t regs[34] {};
	if (!LeeN(regs, robj + 0x1dc, sizeof(regs))) return false;
	uint64_t lo = 0, hi = 0;
	uint32_t vista = 0;
	bool     hay_lo = false;
	for (uint32_t k = 0; k < 17; ++k) {
		const uint32_t r = regs[2 * k] & 0x3ffu, v = regs[2 * k + 1];
		if (r == 0x12) lo = v, hay_lo = true;
		else if (r == 0x1a) hi = v & 0xffu;
		else if (r == 0x02) vista = v;
	}
	if (!hay_lo) return false;
	const uint64_t dir = (lo << 8u) | (hi << 40u);
	capa               = (vista & 0x7ffu) + (((vista >> 11u) & 3u) << 11u);
	return SombrasPurasDestino::Buscar(dir, &d) && capa < d.capas && d.formato == static_cast<uint32_t>(VK_FORMAT_D32_SFLOAT) &&
	       d.ancho != 0 && d.alto != 0 && d.imagen != 0;
}

// Rasterizado del material (bloque ctx+0x1d8/+0x1e8/+0x1f8 segun mat+0x3e0) [Ghidra 0xa84de0 / 0x911900 / 0x902350].
bool Rasterizado(const Cas& s, uint32_t sel, Dib& d) {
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
	g_c[s.c].slope.store(d.pend, std::memory_order_relaxed);
	g_c[s.c].cte.store(desp, std::memory_order_relaxed);
	return true;
}

// Una entrada: true = anotada para el dibujo nativo (el juego no la emite). Solo lecturas de la RAM del juego.
bool Anotar(Cas& s, uint64_t e) {
	Cuenta&    k   = g_c[s.c];
	const auto mal = [&](Motivo m) {
		k.motivo[m].fetch_add(1, std::memory_order_relaxed);
		return false;
	};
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
	int      modo_v = 0; // 0 estatica (MallasPuras), 1 vieja (CopiaDe del destino), 2 reciente (anillo desde la fuente),
	                     // 3 skinning de GPU hecho en NATIVO este fotograma (salida de piel-sombras.h)
	uint32_t sello = 0, fot = 0;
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
			}
			if (ult > fot) return mal(modo_v == 3 ? MSkinGpu : MAnimada); // (sello de otro contador: al juego)
			uint64_t copias = 0;
			if (!Lee(copias, sub + 0x30) || copias == 0) return mal(MOtro);
			vtab   = copias + (st[0] < st[1] ? 0x60u : 0u);
			sello  = ult;
			if (modo_v == 3) {
				// (skinning) la salida nativa del compute de ESTE fotograma (0x9f8930 sube el sello a fot al encolarlo)
				if (ult != fot) return mal(MSkinGpu);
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
	if (cv != CMatriz && cv != CCuat) {
		NotaVsDesc(vh, vdw, vcode);
		return mal(MVs);
	}
	uint64_t vt = 0;
	uint32_t v[4] {};
	if (!Lee(vt, vtab + 0x58) || !LeeN(v, (vt & M48) + 0x10, sizeof(v))) return mal(MVert);
	uint64_t    ph = 0, pcode = 0;
	uint32_t    pdw = 0;
	const Clase cp = ClaseDe(ps, true, &ph, &pdw, &pcode);
	if (cp != CPsNulo) {
		if (cp < CPsFObj28) {
			NotaPsDesc(ph, pdw, pcode);
			k.ps_desconocido.fetch_add(1, std::memory_order_relaxed);
			return mal(MPs);
		}
		// [Ghidra 0x9819d0] la MISMA tabla empaquetada va a todas las etapas (FUN_01d0cfd0 por etapa, param_2 igual): la
		// "lista del PS" es la del VS. Por cada bit de mat+0x3f4 su valor de rc, como lo deja 0xab57d0 para este draw:
		// b0 = la tabla de vertices (0x9f80a0: *(vtab+0x58)), b3 = *(mesh+0xa8) (0xabc100), b4 = *(u48)(mat+0x4e8) si
		// mat+0x510 != 0 (0xa84ee0; si es 0, rc[0x1a] es el de otro draw: al juego), b6 = *(u48)(*(sub+0x40 o
		// *(0x2f0a5f8)+0x580)+8) (0x9f80a0 -> 0x9f6c10), b9 = *(item[5]+8) (0xa2c160); b1 b2 b5 b7 b8 no los toca ningun
		// draw (0xab57d0/0xabc4b0/0xa84ee0): los del pase, ya en rc.
		uint64_t pk[10] {};
		uint32_t np = 0;
		for (uint32_t b = 0; b < 10 && np < 4; ++b) {
			if (((bits >> b) & 1u) == 0) continue;
			uint64_t x = static_cast<uint64_t>(s.rc[0x16 + b]);
			if (b == 0) x = vt;
			else if (b == 3) {
				if (!Lee(x, mesh + 0xa8)) return mal(MPs);
			} else if (b == 4) {
				int32_t m510 = 0;
				if (!Lee(m510, mat + 0x510) || m510 == 0 || !Lee(x, mat + 0x4e8)) {
					k.ps_sin_datos.fetch_add(1, std::memory_order_relaxed);
					return mal(MPs);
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
		bool activo = true;
		if (cp == CPsFInst) {
			// (render-nativo.h, 8db9a746: v_cmpx_ne_u32 0, +152 del elemento de la instancia en el V# de (lista PS)[2]+0x10;
			// instancia = s10 + instance_id = 0, como las filas del VS aqui)
			uint32_t pv[4] {}, g = 0;
			if (np < 3 || !LeeN(pv, pk[2] + 0x10, sizeof(pv)) || ((pv[1] >> 16u) & 0x3fffu) < 156u || pv[2] == 0 ||
			    !Lee(g, (pv[0] | (uint64_t {pv[1] & 0xffffu} << 32u)) + 152u)) {
				k.ps_sin_datos.fetch_add(1, std::memory_order_relaxed);
				return mal(MPs);
			}
			activo = g != 0;
		} else {
			// (c490792e / 35152e90: s_cmp_lg_u32 0, [3]+0x28; a6f0b136 / 7b39ef45: [3]+0x2c; 35152e90 ademas v_cmp_le 1.0, [3]+0x54)
			uint32_t g = 0;
			float    tope = 0.0f;
			const bool con_tope = cp == CPsFTope || cp == CPsFTope2;
			if (np < 4 || !Lee(g, pk[3] + (cp == CPsFObj2C ? 0x2cu : 0x28u)) ||
			    (con_tope && !Lee(tope, pk[3] + (cp == CPsFTope2 ? 0x5cu : 0x54u)))) {
				k.ps_sin_datos.fetch_add(1, std::memory_order_relaxed);
				return mal(MPs);
			}
			activo = g != 0 || (cp == CPsFTope && 1.0f <= tope) || (cp == CPsFTope2 && tope >= 2.0f); // (todo muerto: al juego)
		}
		if (activo) {
			k.ps_fundido_activo.fetch_add(1, std::memory_order_relaxed);
			return mal(MPs);
		}
		k.ps_sin_fundido.fetch_add(1, std::memory_order_relaxed);
	}
	const uint64_t vbase   = v[0] | (uint64_t {v[1] & 0xffffu} << 32u);
	const uint32_t vstride = (v[1] >> 16u) & 0x3fffu;
	if (vstride != 12 || ((v[3] >> 12u) & 0x7fu) != 74u || (v[3] & 0x1ffu) != (4u | 5u << 3u | 6u << 6u) || v[2] == 0) return mal(MVert);
	uint32_t o[4] {};
	if (!LeeN(o, (itab & M48) + (cv == CCuat ? 0x30u : 0x10u), sizeof(o))) return mal(MInst);
	const uint64_t obase = o[0] | (uint64_t {o[1] & 0xffffu} << 32u);
	if (((o[1] >> 16u) & 0x3fffu) < (cv == CCuat ? 44u : 48u) || o[2] == 0) return mal(MInst);
	Dib d;
	if (cv == CCuat) {
		uint32_t raw[11];
		if (!LeeN(raw, obase, sizeof(raw))) return mal(MInst);
		std::memcpy(&d.push[0], &raw[0], 12);
		for (uint32_t q = 0; q < 3; ++q) d.push[4 + q] = HalfAFloat(raw[4 + q]), d.push[8 + q] = HalfAFloat(raw[8 + q]);
		const uint32_t uno = 1; // (pad.x = 1: modo cuaternion de gpu_rn_sombras.vert)
		std::memcpy(&d.push[12], &uno, 4);
	} else if (!LeeN(d.push, obase, 48)) {
		return mal(MInst);
	}
	uint32_t iv1 = 0, m3e0 = 0;
	if (!Lee(iv1, cmesh + 8 + 4) || !Lee(d.cuenta, drw + 0x38) || !Lee(d.inicio, drw + 0x3c)) {
		g_c[s.c].indices_cuenta.fetch_add(1, std::memory_order_relaxed);
		return mal(MIndice);
	}
	if (d.cuenta == 0) {
		// [Ghidra 0xaba900 -> 0xac3580 -> 0x914360(ctx, 4, *(item[4]+0x38), *(item[4]+0x3c))]: con cuenta 0 el juego
		// emite un DrawIndexOffset de 0 indices (nada en la profundidad). Nativo = no dibujar nada; lo demas de la
		// entrada (estado del material) no deja rastro en la cascada. Lo que 0xab57d0 hace con el objeto, igual.
		k.indices_cero.fetch_add(1, std::memory_order_relaxed);
		*reinterpret_cast<volatile uint8_t*>(obj + 0x6d) = 1;
		*reinterpret_cast<volatile uint8_t*>(obj + 0xa3) &= 0xfdu;
		return true;
	}
	d.isz = (iv1 & 0x3fff0000u) == 0x40000u ? 4u : 2u;
	if (!Lee(m3e0, mat + 0x3e0)) return mal(MOtro);
	if (!Rasterizado(s, m3e0 == 2 ? 2u : m3e0 == 1 ? 1u : 0u, d)) return mal(MRas);
	uint64_t                 ibytes = 0;
	const MallasPuras::Vista vi     = MallasPuras::BuscarRanura(cmesh, 0, &ibytes);
	if (!vi) {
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
	const uint64_t vbytes = uint64_t {v[2]} * 12u;
	if (modo_v == 0) {
		const MallasPuras::Vista vv = MallasPuras::Buscar(vbase, vbytes); // (posicion estatica de la CMesh)
		if (!vv) {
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
	} else if (modo_v == 3) { // (skinning nativo de este fotograma: piel-sombras.h; si no hubo Alta, al juego)
		// Gate 1 (native/piel-pura-hecho.h, 71a30a437): la submalla (clave = base48 del V# de posicion de salida = vbase)
		// tuvo su skinning en el compute PROPIO en el ultimo fotograma del render o en el actual. Gate 2 (local/piel-sombras.h):
		// el skinning publico en ESTE fotograma del juego el VkBuffer estable que su dispatch escribe; ese dispatch va en la
		// DCB antes del ancla de la cascada (0xabe120 antes de 0xa13e60) y la barrera compute -> vertex esta al abrir la
		// lista. Sin los dos: al juego (nunca la pose de otro fotograma: sin parpadeo).
		PielPuraHechoInfo pi;
		const uint64_t    fr    = PielPuraFotogramaRender();
		uint64_t          clave = 0;
		// (12-09f) Gate 2 = el VkBuffer REAL de la cache donde el compute escribe (via b de piel-sombras.h, sin copia); el
		// sello == fot de arriba asegura que el compute de ESTE fotograma esta encolado antes del ancla.
		if (!PielPuraHecho(vbase, &pi) || pi.fotograma == 0 || pi.fotograma + 1 < fr || pi.nverts < v[2] ||
		    !PielSombras::Buscar(vbase, fr, vbytes, d.vb, d.vo, clave))
			return mal(MSkinGpu);
		s.pieles.push_back(clave);
		if (d.vo % 4 != 0) return mal(MIndice);
	} else { // (12-09c) vieja o reciente: Copia propia subida desde la FUENTE de la cola (nunca del destino en la RAM)
		// (12-09g) la fuente del fotograma `sello` anotada en GanchoCola (viva si es de este fotograma, o la copia propia
		// hecha entonces si una cascada la habia pedido); nunca el destino
		std::shared_ptr<std::vector<uint8_t>> hold;
		const uint64_t src = FuenteDe(sub, sello, fot, vbytes, hold);
		Copia* const   cp2 = CopiaDe(vbase, vbytes, anim, sello, fot, src, hold != nullptr);
		if (cp2 == nullptr) {
			if (src != 0) k.parpadeo[PSinSitio].fetch_add(1, std::memory_order_relaxed);
			k.anim_sin_fuente.fetch_add(1, std::memory_order_relaxed);
			if (src == 0) k.parpadeo[PVieja].fetch_add(1, std::memory_order_relaxed);
			return mal(MAnimada);
		}
		s.copias.push_back(cp2);
		d.vb = cp2->buf;
		d.vo = 0;
	}
	if (d.vb == VK_NULL_HANDLE || d.ib == VK_NULL_HANDLE) return mal(MMalla);
	s.dib.push_back(d);
	if (modo_v == 1) k.anim_vieja_nat.fetch_add(1, std::memory_order_relaxed);
	if (modo_v == 2) k.anim_rec_nat.fetch_add(1, std::memory_order_relaxed);
	// lo que 0xab57d0 hace con el objeto de una entrada que dibuja (sin carga: decidido arriba)
	*reinterpret_cast<volatile uint8_t*>(obj + 0x6d) = 1;
	*reinterpret_cast<volatile uint8_t*>(obj + 0xa3) &= 0xfdu;
	return true;
}

void SoltarTodas(Cas& s) {
	for (void* b: s.fijadas) MallasPuras::Soltar(b);
	s.fijadas.clear();
	for (void* c: s.copias) CopiaSoltar(c);
	s.copias.clear();
	for (uint64_t c: s.pieles) PielSombras::Soltar(c);
	s.pieles.clear();
}
void PielSoltar(void* p) { PielSombras::Soltar(reinterpret_cast<uint64_t>(p)); }

// Graba la lista ENTERA de un tiron (como el hibrido en OnClose). nullptr: no se pudo (nada grabado; lo dibuja el juego).
RnEnvio::Lista* GrabarLista(Cas& s) {
	if (s.dib.empty() || !IniciarVk() || g_vk.pipe == VK_NULL_HANDLE || g_vk.layout == VK_NULL_HANDLE) return nullptr;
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
	const VkImageView vista = VistaDe(l, dst.imagen, capa); // (VkResult comprobado dentro; destruida al reciclar la lista)
	const RnEnvio::Subida cam = RnEnvio::Subir(l, 0x720, 256);
	const uint64_t bloque = static_cast<uint64_t>(s.rc[0x20]) & M48; // [Ghidra 0xa04801: la vista de esta cascada]
	if (vista == VK_NULL_HANDLE || cam.cpu == nullptr || !LeeN(cam.cpu, bloque, 0x720)) {
		RnEnvio::Descartar(l);
		return nullptr;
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
	D.vkCmdBeginRendering(cb, &ri);
	D.vkCmdBindPipeline(cb, VK_PIPELINE_BIND_POINT_GRAPHICS, g_vk.pipe);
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
		D.vkCmdBindVertexBuffers(cb, 0, 1, &d.vb, &d.vo);
		D.vkCmdBindIndexBuffer(cb, d.ib, d.io, d.isz == 4 ? VK_INDEX_TYPE_UINT32 : VK_INDEX_TYPE_UINT16);
		D.vkCmdPushConstants(cb, g_vk.layout, VK_SHADER_STAGE_VERTEX_BIT, 0, 64, d.push);
		D.vkCmdDrawIndexed(cb, d.cuenta, 1, d.inicio, 0, 0);
	}
	D.vkCmdEndRendering(cb);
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
	if (g_doble || nat == 0) {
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
	if (g_modo != 2 || g_original_lista == nullptr) {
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
	g_original(rc);
	t_cas = s.prev;
	if (!s.dib.empty() && !g_doble) {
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
			ok = cabe && RnEnvio::AsociarAncla(l, cmd->cursor_up); // (si falla, AsociarTramo ya la descarto)
			if (!cabe) RnEnvio::Descartar(l);
		}
		if (ok) {
			k.anclas.fetch_add(1, std::memory_order_relaxed);
		} else {
			k.anclas_mal.fetch_add(1, std::memory_order_relaxed);
			const uint64_t td = RnEnvio::AhoraNs();
			DevolverAlJuego(s, rc, c);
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
	if (g_modo == 2) { // (12-09g) la cola 0xabe120 leida en su entrada: fuentes de los vertices por fotograma
		void* tc = nullptr;
		if (Parchear(kCola, kColaCod, sizeof(kColaCod), kColaMov, reinterpret_cast<void*>(&GanchoCola), &tc))
			g_original_cola = reinterpret_cast<OriginalCola>(tc);
		else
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
