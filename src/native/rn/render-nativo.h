#pragma once
// (RENDER-NATIVO fase 1, 12-03) KYTY_RENDER_NATIVO=1 (APAGADO por defecto; Demon's Souls 01.007.000). El MARCO del
// render nativo: la lista de draws de cada pase, completa y ya decodificada, construida en el HILO DEL JUEGO que graba
// ese pase (su job de RenderThread::RunFunctionAsRenderJob 0xa04ed0, con su DCB propia), sin que el hilo de render
// recorra el PM4 para saber que dibujar. En esta fase la lista solo se VERIFICA contra el camino de siempre: la imagen
// es siempre la del PM4 (nada cambia en lo que se dibuja). Es la entrada de la fase 2 (grabar Vulkan desde esta lista,
// un hilo por pase, cada uno con su VkCommandPool; un solo hilo envia en el orden del juego, 0xa18840 SubmitJob).
//
// Ghidra (projelf_par1, direcciones del juego 01.007.000):
//  - 0xa04ed0 RunFunctionAsRenderJob(entry, params, counter**, flags, wait): flags & 6 -> contexto propio de 0x148
//    bytes (0x80a510) con su DCB de bloques de 8 MiB (0x9038d0, flags & 4) o grafico (0x9035e0, flags & 2); el job se
//    lanza con 0x834c40 ("RenderThread.cpp" linea 0x58a). Cada pase = un job = una DCB propia => una lista propia.
//  - 0xa11220 CascadedShadows: ScopeBegin(0x999220, ctx, 4, "CascadedShadows"); por cascada i (0..3) ctx[0x15]=i+3,
//    ctx[0x10] = lista visible (render+0xe8b8 - i*0xae0); con el convar de cull de indices lanza
//    "IndexBufferCullShadowCascade" (0xa04ed0 flags 0x302, cuerpo 0xa135b0) y despues la cascada (0xa13650 ->
//    0xa13e60): cada cascada abre su ambito "RenderShadowCascade N" (nombre calculado, puntero dentro del eboot) en SU
//    DCB y dibuja con 0xab57d0 (cubos 0, 1, 3), cuyos draws salen por los envoltorios 0x1d0b070 / 0x1d0b110 hacia el
//    Agc del emulador (libs/agc.cpp: aqui esta el gancho, sin tocar el codigo del juego).
//  - Los ambitos del perfilador: 0x999220 ScopeBegin guarda categoria en registro+0x40 y nombre en +0x48 y escribe un
//    RELEASE_MEM (accion 0x28, data_sel 3) a registro; 0x999420 ScopeEnd a registro+0x20 (nombre en direccion+0x28).
//  - Los datos de cada draw (user data) los copia el binder del juego (0x1d0cfd0 bloque / 0x1d0dbc0 una palabra) en el
//    hueco reservado con SetShRegisterRangeDirect (0x1d0c450): se leen en el draw, cuando ya estan completos.
//
// Como se construye la lista (hilo del juego, AgcCbReleaseMem / CommandBuffer::AllocateDW):
//  - Al abrirse en una DCB un ambito cuyo nombre empieza por uno de KYTY_RENDER_NATIVO_PASES (por defecto
//    "RenderShadowCascade"), esa DCB abre una "captura": un estado de registros propio (SH, contexto, indices, bases) que
//    empieza vacio.
//  - En cada draw del Agc del emulador (justo antes de escribir su paquete) se decodifica lo que la DCB tiene desde la
//    ultima vez (incluido el draw anterior, ya completo): registros directos e indirectos (bloques del juego leidos en
//    su memoria), indices, bases; cada paquete de draw da un REGISTRO con el estado que lo dibuja: programas ES/GS/PS,
//    los 32 user data de GS y PS, profundidad, RT0, base de indices / argumentos y sus palabras. Si la DCB crece
//    (otro bloque) el trozo anterior se guarda y se decodifica en el draw siguiente (los huecos ya rellenos).
//  - Al cerrarse el ambito se decodifica el ultimo trozo y la captura se cierra.
// VERIFICAR (hilo de render, la misma DCB cuando la recorre como siempre): cada draw busca su registro por la direccion
// del paquete (con sus palabras: un registro de otro fotograma no vale) y compara campo a campo con el estado que el
// emulador tiene en ese momento. Solo se comparan los campos que la captura vio poner en su DCB: los demas se cuentan
// como "heredados" (estado que la lista no lleva dentro: lo que la fase 2 tiene que traer del pase anterior).
// Linea "[render-nativo]" cada 5 s: instancias, draws capturados, verificados, iguales, distintos por campo, perdidos,
// sin verificar (tandas), heredados por campo, paquetes desconocidos, coste de captura (us por instancia y por segundo
// en los hilos del juego), y las 8 primeras diferencias con sus valores.
// KYTY_CONVAR_AB con "KYTY_RENDER_NATIVO_AB=1" en una ventana: solo se captura en esas ventanas (A/B del coste).
// SALVAGUARDA: nada de esto cambia el PM4 ni lo que se dibuja; cualquier cosa que no se reconoce solo se cuenta.
//
// ===== API ESTABLE para los otros agentes (F3 profundidad/G-buffer, F6 compute, hilo que envia) =====
// No cambiar nombres ni significado sin avisar; anadir campos al final de Rec / nuevos enum al final de sus listas.
//  * Seleccion de pases: KYTY_RENDER_NATIVO_PASES="Prefijo1,Prefijo2" (nombres del perfilador, sin espacios ni '_',
//    en minusculas, por prefijo). PassOf(name_ptr) da el id (0..MaxPasses-1) y g_pass_name[id]. Un pase nuevo que
//    necesite su descripcion propia anade su bandera como g_pass_shadow y su Describe en Emit.
//  * Hilo del juego (lo llama libs/agc.cpp; no hace falta tocarlo): MarkDraw() antes del AllocateDW de cada draw /
//    dispatch, OnAlloc(buf, antes, ptr, draw) en AllocateDW, OnReleaseMem(...) en AgcCbReleaseMem.
//  * La captura de una DCB: Cap (pass, Shadow s = registros SH/CX con bits de "puesto", indices, bases, tipo de
//    indice, copias DMA). ScanRange() decodifica; Emit() escribe un Rec por draw en la tabla (clave = direccion del
//    paquete del draw en la DCB, con sus palabras y un seqlock gen).
//  * Hilo de render / el que envia: Lookup(packet, len, out) -> 1 = registro de ESTE paquete copiado en `out`
//    (Rec completo: estado + descripcion nativa F2a), 2 = de otro fotograma, 0 = nada. No tiene candados.
//  * Rec.desc == DOk (F2a, sombras): el draw esta descrito entero sin el emulador: VS = gpu_ds_sombras.vert
//    (ShadowVsFnv), vertices vbase/vstride/vrecords (32_32_32_FLOAT), indices ibase/index32/istart/icount, camara
//    cam_src (0x720 B, la vista de la cascada en memoria del juego), push constants obj[12] + t3[4] (orden de
//    gpu_ds_sombras.vert). Estado de rasterizado: de los registros CX de la captura (pendiente F2b).
//  * Contadores: Add(pass, Count) y la linea [render-nativo] (MaybeReport, cada 5 s, la llama el hilo de render).
//  * (F3, rn-depth-gbuffer.h) Estado de color/mezcla/MRT/viewport/depth-stencil de cada draw: tabla paralela RnF3::Ext
//    (mismo Slot y clave que Rec), escrita por RnF3::Capture al final de Emit; RnF3::Lookup(slot, packet, out) en el
//    hilo de render / el que envia; RnF3::Verify (rn-depth-gbuffer-verificar.h) la compara con el PM4. Un ejemplo de
//    DIFERENCIA de F3 va con field == Fields y slot = campo F3 * 100 + indice.
#include "native/rn/rn-pre-dcb.h" // (sombras27)
#include <algorithm>
#include <atomic>
#include <chrono>
#include <cmath>
#include <cstdint>
#include <new>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <x86intrin.h>
#include <vector>

#include "local/nativas-on.h"
#include "common/guardedCopy.h" // (12-07k: Lee directa)
#include "graphics/guest_gpu/graphicsRun.h" // (12-07k: GuestGpu::IsTranslatingThread)
#include "graphics/guest_gpu/pm4.h"
#include "local/ab-interruptores.h"
#include "native/rn/rn-depth-gbuffer.h" // (F3: estado de color/mezcla/MRT/viewport/depth-stencil por draw, RnF3)
#include "native/rn/rn-prepaso.h" // (F3a/F3b: DepthPrePass descrito y grabado en el hilo del juego, RnPrepaso)
#include "native/rn/rn-escena.h"  // (ESCENA NATIVA, KYTY_ESCENA_NATIVA=2/3: el GBuffer grabado en el hilo del juego)
#include "native/rn/rn-vs2.h"    // (sombras16: los VS "complejos" de las sombras traducidos, VS2)

namespace RenderNativo {

namespace P = Libs::Graphics::Pm4;

// ---- interruptor ----
inline std::atomic<int>  g_mode {-1};
inline std::atomic<int>* g_ab_slot = nullptr;
inline bool              g_ab      = false;
constexpr int            MaxNames  = 16; // (F6: 8 -> 16, los pases de compute se suman a la lista)
inline char              g_want[MaxNames][48] {};
inline int               g_want_n = 0;

// Nombre normalizado (sin espacios ni '_', en minusculas) para comparar por prefijo.
inline void Norm(const char* in, char* out, size_t cap) {
	size_t n = 0;
	for (size_t i = 0; in[i] != '\0' && n + 1 < cap; ++i) {
		const char c = in[i];
		if (c == ' ' || c == '_') continue;
		out[n++] = (c >= 'A' && c <= 'Z') ? static_cast<char>(c - 'A' + 'a') : c;
	}
	out[n] = '\0';
}

// (POST/UI NATIVOS) Ghidra (projelf_par1, 01.007.000): 0xa14886 fotograma -> 0xa15b50 AllViewsRender -> 0x9eb6a0
// ScopeBegin(0x999220, ctx, 0x15, "PostProcessing") { 0x9e8630 post (TemporalAA = PSSR), 0x9eb750 composicion,
// 0x912bc0 } y 0xaad840 R::Hud: 0x00a00eb0 vista, ScopeBegin(ctx, 0x1a, "R::Hud" @0x241b094) y la lista de capas de la
// UI (render+0x229740, 0x28 B por entrada: llamada virtual por capa). Ambos en las DCB de 0xa150fa (log 12-07: DCB#1
// 1,72 ms/f 157 draws + 184 dispatches; DCB#0 1,41 ms/f 779 draws). Coste del hilo de render por draw (techo):
// DRAW_INDEX_OFFSET_2 ~1,73 us, DRAW_INDEX_INDIRECT ~1,95 us.
// =1 VERIFICAR (la imagen es la de siempre). =2 queda reservado para SUSTITUIR (aun no hecho: hace falta el grabador
// generico de draws de rn-envio con los SPIR-V ya traducidos; ver informe).
[[nodiscard]] inline int PostUiOn(const char* name) {
	const char* e = std::getenv(name);
	return (e != nullptr && e[0] >= '1' && e[0] <= '2') ? e[0] - '0' : 0;
}
constexpr double PuNsDraw = 1800.0; // ns del hilo de render por draw traducido (techo 12-07, media OFFSET_2/INDIRECT)
constexpr double PuNsDisp = 2400.0; // ns por dispatch (ejecutor tabla 2435 ns)
[[gnu::noinline]] inline int ReadMode() {
	const char* v    = std::getenv("KYTY_RENDER_NATIVO");
	const char* ab   = std::getenv("KYTY_CONVAR_AB");
	const char* list = std::getenv("KYTY_RENDER_NATIVO_PASES");
	int         m    = (v != nullptr && v[0] == '1') ? 1 : 0;
	g_ab             = ab != nullptr && std::strstr(ab, "KYTY_RENDER_NATIVO_AB") != nullptr;
	if (m == 0 && g_ab) m = 1;
	// (12-08, ESCENA NATIVA fase 0) KYTY_ESCENA_NATIVA=1 enciende la lista con la escena principal (GBuffer + DepthPrePass)
	// ademas de las cascadas, para el censo de rn-prepaso (inventario VS/PS y tipos de draw del GBuffer). Imagen igual.
	const char* esc        = std::getenv("KYTY_ESCENA_NATIVA");
	const bool  escena     = esc != nullptr && esc[0] >= '1' && esc[0] <= '9';
	if (escena) m = 1;
	// (ESCENA NATIVA =2/=3, rn-escena.h) Solo el GBuffer (y las cascadas si las sombras nativas estan puestas): sin el
	// censo de DepthPrePass, que no se usa para sustituir.
	const bool escena_sust = esc != nullptr && esc[0] >= '2' && esc[0] <= '9';
	const bool sombras_on  = [] {
		const char* a = std::getenv("KYTY_RN_SOMBRAS");
		return (a != nullptr && a[0] >= '1' && a[0] <= '9') || NativasOn::Sombras();
	}();
	// (POST/UI NATIVOS, 12-08) KYTY_POST_NATIVO=1 / KYTY_UI_NATIVA=1 (VERIFICAR; apagados por defecto): suman a la lista
	// los ambitos "PostProcessing" (0x9eb6a0, cat 0x15) y "R::Hud" (0xaad840, cat 0x1a). Solos encienden la captura.
	const bool post_on = PostUiOn("KYTY_POST_NATIVO"), ui_on = PostUiOn("KYTY_UI_NATIVA");
	const bool solo_pu = m == 0 && (post_on || ui_on);
	if (solo_pu) m = 1;
	if (m != 0) {
		const char* src = (list != nullptr && list[0] != '\0') ? list
		                  : solo_pu                            ? ""
		                  : escena_sust                        ? (sombras_on ? "RenderShadowCascade,GBuffer" : "GBuffer")
		                  : escena                             ? "RenderShadowCascade,DepthPrePass,GBuffer"
		                                                       : "RenderShadowCascade";
		if (post_on && g_want_n < MaxNames) Norm("PostProcessing", g_want[g_want_n++], sizeof(g_want[0]));
		if (ui_on && g_want_n < MaxNames) Norm("R::Hud", g_want[g_want_n++], sizeof(g_want[0]));
		char        item[64];
		size_t      k = 0;
		for (const char* p = src;; ++p) {
			if (*p == ',' || *p == '\0') {
				item[k] = '\0';
				if (k > 0 && g_want_n < MaxNames) Norm(item, g_want[g_want_n++], sizeof(g_want[0]));
				k = 0;
				if (*p == '\0') break;
			} else if (k + 1 < sizeof(item)) {
				item[k++] = *p;
			}
		}
	}
	int expected = -1;
	if (g_mode.compare_exchange_strong(expected, m, std::memory_order_relaxed)) {
		if (m != 0) {
			std::printf("[render-nativo] KYTY_RENDER_NATIVO=1: fase 1, lista de draws por pase construida en el hilo del juego "
			            "+ VERIFICAR contra el PM4 (la imagen es la de siempre)%s; pases:",
			            g_ab ? "; solo en las ventanas KYTY_RENDER_NATIVO_AB de KYTY_CONVAR_AB" : "");
			for (int i = 0; i < g_want_n; ++i) std::printf(" %s*", g_want[i]);
			std::printf("\n");
			std::fflush(stdout);
		}
		if (m == 0) { // (12-11 solo-gancho) con PURAS: ni captura en el hilo del juego ni VERIFICAR en el render
			const char* sp = std::getenv("KYTY_SOMBRAS_PURAS");
			if (sp != nullptr && sp[0] == '2')
				std::printf("[rn-solo-gancho] KYTY_RENDER_NATIVO apagado con sombras PURAS: captura (hilo del juego) 0 us/fot, "
				            "VERIFICAR (hilo de render) 0 us/fot; sin lineas [render-nativo] RenderShadowCascade "
				            "(KYTY_RN_SOLO_GANCHO=0 = como antes)\n");
			std::fflush(stdout);
		}
		return m;
	}
	return expected;
}
[[nodiscard]] inline int Mode() {
	const int m = g_mode.load(std::memory_order_relaxed);
	return m < 0 ? ReadMode() : m;
}

// ---- el eboot (loader/demonsSoulsCopy.cpp Install) ----
inline std::atomic<uint64_t> g_eb_base {0}, g_eb_size {0};
inline std::atomic<int>      g_eb_ok {0}; // 0 sin mirar, 1 01.007.000, -1 otro
// "CascadedShadows" en eboot+0x248c8fa (pass-table.inc, Ghidra): la version exacta.
inline void Install(uint64_t base, uint64_t size, bool is_eboot) {
	if (Mode() == 0 || !is_eboot) return;
	constexpr uint64_t Off = 0x248c8fa;
	static const char  Name[] = "CascadedShadows";
	if (size > Off + sizeof(Name) && std::memcmp(reinterpret_cast<const void*>(base + Off), Name, sizeof(Name)) == 0) {
		g_eb_base.store(base, std::memory_order_relaxed);
		g_eb_size.store(size, std::memory_order_relaxed);
		g_eb_ok.store(1, std::memory_order_release);
		std::printf("[render-nativo] eboot 01.007.000 reconocido: capturas activas\n");
	} else {
		g_eb_ok.store(-1, std::memory_order_release);
		std::printf("[render-nativo] DESACTIVADO: el eboot no es el 01.007.000 de Demon's Souls\n");
	}
	std::fflush(stdout);
}
[[nodiscard]] inline bool InEboot(uint64_t p, uint64_t bytes) {
	const uint64_t b = g_eb_base.load(std::memory_order_relaxed);
	return p >= b && p + bytes <= b + g_eb_size.load(std::memory_order_relaxed);
}

// Encendido y con el eboot bueno (game threads: una carga relajada si esta apagado).
[[nodiscard]] inline bool Active() { return Mode() != 0 && g_eb_ok.load(std::memory_order_relaxed) == 1; }
// Capturando ahora (ventana A/B incluida).
[[nodiscard]] inline bool Capturing() {
	if (!Active()) return false;
	return !g_ab || AbInterruptores::Cached(g_ab_slot, "KYTY_RENDER_NATIVO_AB") != 0;
}

// ---- nombres de pase vistos (ids pequenos) ----
constexpr uint32_t MaxPasses = 32; // (F6: 16 -> 32, pases de compute y sus ambitos SSR*)
inline std::atomic<uint64_t> g_pass_ptr[MaxPasses] {};
inline char                  g_pass_name[MaxPasses][48] {};
inline std::atomic<uint32_t> g_pass_n {0};
inline std::atomic_flag      g_pass_lock = ATOMIC_FLAG_INIT;
inline bool                  g_pass_shadow[MaxPasses] {}; // (F2a) "RenderShadowCascade*": se describe cada draw
inline uint8_t               g_pass_f3[MaxPasses] {};     // (F3a/F3b, rn-prepaso.h) 1 "DepthPrePass", 2 "GBuffer"
inline uint8_t               g_pass_pu[MaxPasses] {};     // (POST/UI) 1 "PostProcessing", 2 "R::Hud"
// El id del pase con ese nombre (puntero al eboot), o MaxPasses si no es uno pedido.
[[nodiscard]] inline uint32_t PassOf(uint64_t name_ptr) {
	const uint32_t n = g_pass_n.load(std::memory_order_acquire);
	for (uint32_t i = 0; i < n; ++i)
		if (g_pass_ptr[i].load(std::memory_order_relaxed) == name_ptr) return i;
	if (name_ptr == 0 || !InEboot(name_ptr, 48)) return MaxPasses;
	char raw[48], norm[48];
	std::memcpy(raw, reinterpret_cast<const void*>(name_ptr), sizeof(raw));
	raw[47] = '\0';
	for (char& c: raw)
		if (c != '\0' && (c < 0x20 || c > 0x7e)) return MaxPasses;
	Norm(raw, norm, sizeof(norm));
	bool want = false;
	for (int i = 0; i < g_want_n && !want; ++i) want = std::strncmp(norm, g_want[i], std::strlen(g_want[i])) == 0;
	if (!want) return MaxPasses;
	while (g_pass_lock.test_and_set(std::memory_order_acquire)) _mm_pause();
	uint32_t id = g_pass_n.load(std::memory_order_relaxed);
	for (uint32_t i = 0; i < id; ++i)
		if (g_pass_ptr[i].load(std::memory_order_relaxed) == name_ptr) {
			g_pass_lock.clear(std::memory_order_release);
			return i;
		}
	if (id < MaxPasses) {
		std::memcpy(g_pass_name[id], raw, sizeof(raw));
		g_pass_shadow[id] = std::strncmp(norm, "rendershadowcascade", 19) == 0;
		g_pass_f3[id]     = std::strncmp(norm, "depthprepass", 12) == 0 ? 1 : std::strncmp(norm, "gbuffer", 7) == 0 ? 2 : 0;
		g_pass_pu[id]     = std::strncmp(norm, "postprocessing", 14) == 0 ? 1 : std::strncmp(norm, "r::hud", 6) == 0 ? 2 : 0;
		g_pass_ptr[id].store(name_ptr, std::memory_order_relaxed);
		g_pass_n.store(id + 1, std::memory_order_release);
	}
	g_pass_lock.clear(std::memory_order_release);
	return id < MaxPasses ? id : MaxPasses;
}

// ---- campos de un draw ----
enum Field : uint32_t { FEs, FGs, FPs, FUdGs, FUdPs, FZ, FRt0, FIdx, FArgs, FPaquete, Fields };
inline constexpr const char* FieldNames[Fields] = {"prog_es", "prog_gs", "prog_ps", "ud_gs", "ud_ps",
                                                   "z_base",  "rt0",     "indices", "args",  "paquete"};

// El registro de un draw (tabla por direccion del paquete; la escribe el hilo del juego, la lee el de render).
struct Rec {
	std::atomic<uint64_t> key {0};
	std::atomic<uint32_t> gen {0}; // (impar mientras se escribe)
	uint32_t              pass = 0;
	uint32_t              dw[6] {}; // las palabras del paquete del draw (cabecera incluida)
	uint32_t              set = 0;  // bit por Field: puesto en la DCB de la captura
	uint32_t              ud_gs_set = 0, ud_ps_set = 0;
	uint64_t              es = 0, gs = 0, ps = 0, z = 0, rt0 = 0, idx = 0, args = 0;
	uint32_t              ud_gs[32] {}, ud_ps[32] {};
	// (F2a) Descripcion NATIVA del draw (solo pases de sombras con el VS conocido): todo lo que el grabador de Vulkan
	// necesita sin leer nada mas del juego ni del emulador. desc = Desc (DOk: completa).
	uint32_t desc = 0;
	uint32_t vstride = 0, vrecords = 0, vword3 = 0, icount = 0, istart = 0, index32 = 0;
	uint64_t vbase = 0, ibase = 0, cam_src = 0, cam_dst = 0;
	float    obj[12] {}; // (tabla[2] V#+0x10: s24..s31 y s48..s51)
	// (12-07e) Los registros de los que Describe saca todo (programas ES/PS, listas GS/PS, indice de instancia s10), el
	// indice y la copia de la camara: para volver a describir el draw al cerrar el ambito (RnSombras, RELEER=2).
	uint32_t snap[9] {}, snap_mask = 0;
	int32_t  snap_i32 = -1;
	uint64_t t3_addr = 0;  // (12-07g) de donde se leyo t3 (lista[3]+0x14, VS no instanciado)
	uint64_t obj_addr = 0; // (12-07d) de donde se leyo obj (memoria por fotograma del juego): para volver a leerlo al cerrar
	float    t3[4] {};   // (tabla[3]+0x14: s36..s39)
	uint32_t vs = 0;     // (F2a) 0: gpu_ds_sombras.vert (obj[12] + t3); 1: gpu_rn_sombras.vert (obj = filas r0, r1, r2); 2: VS2 (rn-vs2.h)
	// (sombras16) VS2: el programa (indice de RnVs2::kProgs + 1; 0 no es VS2) y el motivo si no se pudo describir. Lo que
	// el draw lee (UBO, V#, T#/S#) va en t_vs2 (hilo del juego: Describe -> RnSombras::OnDraw, el mismo hilo y seguidos).
	uint32_t vs2 = 0, vs2_motivo = 0;
	// (12-08 sombras-ind) DRAW_INDEX_INDIRECT de las cascadas (los XPR de 0xad92f0 -> 0x1d0b110 con ranura*20): ind = 1,
	// args_addr = SET_BASE + desplazamiento (20 bytes: cuenta, instancias, primer indice, vertice base, primera instancia),
	// isize = INDEX_BUFFER_SIZE (el IB entero se enlaza: el primer indice y la cuenta los pone la GPU al ejecutar).
	uint32_t ind = 0, isize = 0;
	uint64_t args_addr = 0;
	uint32_t s10_asumido = 0; // (1: USER_DATA_GS_2 no estaba en la DCB: indice de instancia 0 asumido)
	// (F2c, 12-03) El PS que DESCARTA (fundido / tramado de LOD / recorte alfa), recompilado en gpu_rn_sombras_ps.frag con el
	// VS gpu_rn_sombras_uv.vert: todo lo que el PS lee de sus tablas, resuelto aqui (hilo del juego, Lee).
	uint32_t frag = 0;   // bits: 1 fundido, 2 tramado de LOD, 4 recorte alfa (0: el PS no descarta nada)
	float    fp[12] {};  // f0, f1, f2 del empuje (ver gpu_rn_sombras_ps.frag)
	uint32_t tn[8] {}, sn[4] {}; // T# del ruido (camara+0xa00) y S# (lista PS[5]+0xb0)
	uint32_t ta[8] {}, sa[4] {}; // T# del alfa ([3]+0x280 / [3]+0x140) y S# (lista PS[5]+0x170)
	uint64_t uvbase = 0;         // V# de la UV (lista[0]+0x40: buffer_load_format_xy del VS)
	uint32_t uvstride = 0, uvrecords = 0, uvword3 = 0;
	// (12-03, log 20261204-000615-013: "nativo mas cerca" con error max 0,006 = sesgo/cara de otro draw) El estado de
	// rasterizado de ESTE draw si esta en su DCB: PA_SU_SC_MODE_CNTL (cara, cull, poly offset) y PA_SU_POLY_OFFSET_*
	// (0x2DE..0x2E3: formato, clamp, escala/offset delante y detras). ras_ok: bit 0 modo, bit 1 poly offset.
	uint32_t ras_ok = 0, ras_modo = 0;
	uint32_t ras_pof[6] {};
	uint32_t ras_pof_mask = 0; // (12-07n) registros POLY_OFFSET propios de este draw (bit i: DB_FMT_CNTL + i), aunque falten otros
	// (sombras26) La palabra de memoria de la que salio cada uno (0..5: PA_SU_POLY_OFFSET_*, 6: PA_SU_SC_MODE_CNTL) y su tipo
	// (1: SET_CONTEXT_REG en la DCB, 2: bloque de SET_CONTEXT_REG_INDIRECT): para releerla al cerrar y al ejecutar.
	const uint32_t* ras_src[7] {};
	uint8_t         ras_kind[7] {};
	// (diagnostico 12-03, log 20261203-092534-604: prog_es/prog_ps DISTINTOS) De donde salio el programa ES / PS: la palabra
	// de memoria (en la DCB para SET_SH_REG directo, en el bloque del juego para SET_SH_REG_INDIRECT) y su tipo.
	const uint32_t* es_src = nullptr;
	const uint32_t* ps_src = nullptr;
	uint32_t        es_kind = 0, ps_kind = 0; // (1 directo, 2 indirecto)
	// (12-03, log 20261203-193606-127: ud_gs/ud_ps DISTINTOS en las ventanas de cambio A/B) La palabra de memoria de la que
	// salio USER_DATA_GS_0 / PS_0 (el puntero a la tabla del draw, nuevo en cada fotograma: arena 0x2f643f0). Si al verificar
	// ya no vale lo del registro, el registro es de OTRO fotograma (la DCB reutiliza la direccion): perdido, no distinto.
	const uint32_t* ud_gs0_src = nullptr;
	const uint32_t* ud_ps0_src = nullptr;
};
constexpr uint32_t        TableBits = 14; // 16K registros (~5,5 MiB, al primer uso)
inline Rec*               g_table   = nullptr;
inline std::atomic<bool>  g_table_ready {false};
[[nodiscard]] inline uint32_t Slot(uint64_t a) {
	return static_cast<uint32_t>(((a >> 2u) * 0x9E3779B97F4A7C15ull) >> (64u - TableBits));
}
[[nodiscard]] inline Rec* Table() {
	if (g_table_ready.load(std::memory_order_acquire)) return g_table;
	static const bool once = [] {
		g_table = new Rec[1u << TableBits];
		g_table_ready.store(true, std::memory_order_release);
		return true;
	}();
	(void)once;
	return g_table;
}

// ---- (F2a) descripcion nativa de un draw de sombras ----
// Ghidra / notas-sombras-nativas.md: el VS de profundidad de las cascadas es ES (NGG); s[8:9] = USER_DATA_GS_0/1 =
// puntero a la lista del draw (0x7f9cf0, memoria del fotograma, escrita por el hilo del juego ANTES del draw; 0x9819d0):
//   lista[0] = tabla de V#: V# de posicion en +0x10 (32_32_32_FLOAT, stride 12) -> buffer_load_format_xyz;
//   lista[1] = bufer de camara FIJO (0x720 B) que la propia DCB rellena con una copia (0xa00eb0 -> 0x9131c0) desde la
//              vista de la cascada (ctx+0x100, legible por la CPU): la captura busca esa copia (DMA_DATA) en su DCB;
//   lista[2] = V# en +0x10 -> 12 float del objeto (s_buffer_load x8 @0 y x4 @0x20);
//   lista[3] +0x14 = 4 float (s36..s39).
// Indices: 0x9142c0 -> SetIndexBuffer (INDEX_BASE) + SetIndexCount + 0xKRzWekV120 (SET_UCONFIG_REG_INDEX 0x243
// VGT_INDEX_TYPE: 1 = 32 bits); draw 0x914360 -> 0x1d0b070 DrawIndexOffset (DRAW_INDEX_OFFSET_2: inicio, cuenta).
// El VS se reconoce por su codigo (121 dwords, FNV-1a 64 = 0x8dfa4189bc0b0195, ES @26c92d600 en el log 20261124-211602):
// otro VS (skinning, recorte) = no descriptible en F2a (lo dibuja el camino de siempre).
enum Desc : uint32_t {
	DNada,          // (sin intentar: no es pase de sombras)
	DOk,            // descripcion completa
	DVsOtro,        // el ES no es el VS estatico de profundidad (skinning, otro)
	DVsIlegible,    // el codigo del ES no se pudo leer
	DSinTabla,      // USER_DATA_GS 0/1 (la lista del draw) no puestos en su DCB
	DTablaIlegible, // la lista o sus V# no son legibles
	DNoIndexado,    // no es DRAW_INDEX_OFFSET_2
	DSinIndices,    // sin INDEX_BASE en la DCB
	DSinTipoIndice, // sin VGT_INDEX_TYPE en la DCB
	DSinCamara,     // la copia de la vista de la cascada al bufer de camara no esta en la DCB
	DPsPuesto,      // hay un PS desconocido (recorte / fundido sin recompilar)
	DPsFundido,     // (12-03) PS de fundido conocido con su fundido ACTIVO (este objeto se esta fundiendo: puede descartar)
	DPsSinDatos,    // (12-03) PS de fundido conocido sin poder leer su interruptor (lista del PS)
	DVs2,           // (sombras16) VS2 que no se pudo describir (RnVs2::Motivo en Rec::vs2_motivo)
	Descs
};
inline constexpr const char* DescNames[Descs] = {"-",           "COMPLETA",      "vs_otro",        "vs_ilegible",
                                                 "sin_tabla",   "tabla_ilegible", "no_indexado",   "sin_indices",
                                                 "sin_tipo_indice", "sin_camara",  "ps_puesto",    "ps_fundido_activo",
                                                 "ps_sin_datos",    "vs2_no"};
// (12-03, log 20261203-103501-793: el 98 % de los draws indexados con VS conocido llevan PS) Los PS conocidos de las
// sombras (materials/!cookedshaders/.../*.csdr, llvm-mc gfx1013):
//  - 8c3e2137be9ee141 (3 dwords): `exp null ... done vm; s_endpgm`: no descarta nada = PS nulo.
//  - 8db9a74651efd128 (121): fundido por distancia por INSTANCIA: lee del bufer de instancias (V# de la lista del PS
//    [2]+0x10, indice = attr1.x = el de la instancia) el dword +152; si es 0 salta al final sin descartar (v_cmpx_ne_u32
//    0, v2; s_cbranch_execz); si no, compara un ruido (T# camara+0xa00, S# lista[5]+0xb0) con la distancia normalizada
//    (+128..+144) y descarta.
//  - c490792e53f3dbac (118): el mismo fundido por OBJETO: interruptor en (lista del PS)[3]+0x28 (s_cmp_lg_u32 0; si es 0,
//    s_cbranch_scc0 al final sin descartar); parametros en [3]+0x10..+0x40.
// Con el interruptor a 0 el PS no descarta nada: el draw es solo profundidad y se describe COMPLETO (sin PS). Con el
// fundido activo: DPsFundido (lo dibuja el camino de siempre hasta recompilar el fundido).
// (12-03, log 20261203-105934-167, volcados del log desensamblados) Mas: f792fc4f (121) = el fundido por instancia de
// 8db9a7; a6f0b136 (118) = el fundido por objeto con el interruptor en [3]+0x2c; bb2e200a (153) y 5595b3bc (154) = el
// fundido por instancia + un tramado de LOD SIN interruptor (umbral por instancia: ver Describe); b8807462 (134) y
// 8b353840 (136) = fundido + RECORTE ALFA de verdad (textura [3]+0x280 / [2]+0x140, umbral [3]+0x54 / [2]+0x34):
// quedan desconocidos (hay que recompilarlos con su textura).
enum PsClase : uint32_t { PsDesconocido = 0, PsNulo = 1, PsFundidoInstancia = 2, PsFundidoObjeto = 3, PsFundidoObjeto2C = 4,
	                      PsFundidoMasLod = 5, PsFundidoMasLod2C = 6, PsAlfaObjeto = 7, PsAlfaInstancia = 8,
	                      PsFundidoObjeto34 = 9, PsAlfaObjeto190 = 10, PsAlfaObjeto180 = 11, PsFundidoObjetoTope = 12,
	                      PsSoloLod = 13, PsAlfaSolo40Gt = 14, PsAlfaSoloA0 = 15, PsAlfaSolo90 = 16, PsAlfaSolo40 = 17, PsAlfaSolo50 = 18 };
// (12-08f, log 20261208-081312-400: ps_puesto c2 1663301 / c3 356156 / c1 94493 / c0 22859; volcados PS del log,
// llvm-mc -mcpu=gfx1013)
//  - 3d2033921df47dc2 (73) / 9697a2ad0e9761be (79): SOLO el tramado de LOD de bb2e200a (sin interruptor ni fundido): instancia
//    = attr1.x (p0), filas del V# (lista PS)[2]+0x10 (+0, +16, +32: e = sqrt((r0.x^2 + r1.x^2) + r2.x^2)), umbral = V#
//    [2]+0x20, elemento de la instancia, desplazamiento camara[0x6ac]*4 (offen); ruido T# [1]+0xa00, S# [5]+0xb0 en
//    (e*u*2, e*v*2) con la UV de attr0.y; v_cmp_ge ruido, umbral -> descarta (9697 repite el descarte: lo mismo).
//    attr0.y = UV y attr1.x = instancia: param0 = (instancia, UV) de 256bc396 / 801ac7ec.
//  - Recorte alfa SOLO (UV de attr0.x = param0.x de 6eae0a36 / bdce6da3): T# lista PS[3]+t, S# [5]+0x170, umbral [3]+u:
//    ead6f2482701774c (44) t 0x40 u 0x10 v_cmp_gt (ESTRICTO: descarta si umbral > a); 1082e1105cacffbf (49) 0xa0/0x24,
//    81857665af3942b3 (49) 0x90/0x18, 1ee6d4706d3426cf (49) 0x40/0x14, 8e5cee2c8510450f (49) 0x50/0x24, v_cmp_ge.
// (12-08e, log 20261208-074724-840: ps_puesto c0 60636 / c1 142950; volcados enteros del log, llvm-mc -mcpu=gfx1013)
//  - 7b39ef45baff6cf8 (118): el fundido por OBJETO con otros desplazamientos: interruptor [3]+0x2c (s_cmp_lg_u32 0; si
//    es 0, s_cbranch_scc0 +103 -> pc 114 = s_mov exec; exp null: no descarta), centro [3]+0x10/+0x14/+0x18, lo/hi
//    [3]+0x34/+0x38 (s_load_dwordx2 vcc, [3], 0x34), s/o de la UV [3]+0x44/+0x48. Mismas operaciones que c490792e.
//  - 66c883024a4abe91 (134) / df28393c0f2dee25 (134): fundido por OBJETO de c490792e (interruptor [3]+0x28, lo/hi +0x2c,
//    s/o +0x3c; si es 0, s_cbranch_scc0 +75 -> pc 111 = el bloque del alfa) MAS recorte alfa SIEMPRE: T# [3]+0x190
//    (df28: +0x180), S# lista PS[5]+0x170, umbral [3]+0x68 (df28: +0x64): v_cmp_ge umbral, a -> descarta (= b8807462).
//  - 35152e90bfc69c06 (130): el fundido de c490792e y ademas, haya o no fundido (pc 114), mata TODO el draw si
//    [3]+0x54 >= 1.0 (v_cmp_le 1.0, x). Con x >= 1 el draw no deja nada: lo hace el emulador (no se describe).
struct PsOffs {
	uint32_t sw, rango, uv; // fundido por objeto: interruptor, lo/hi, s/o de la UV (en la lista del PS [3])
	uint32_t tex, umbral;   // recorte alfa por objeto: T# y umbral en [3] (0: sin alfa)
};
[[nodiscard]] inline PsOffs OffsDePs(uint32_t c) {
	switch (c) {
		case PsAlfaSolo40Gt: return {0, 0, 0, 0x40u, 0x10u};
		case PsAlfaSoloA0: return {0, 0, 0, 0xa0u, 0x24u};
		case PsAlfaSolo90: return {0, 0, 0, 0x90u, 0x18u};
		case PsAlfaSolo40: return {0, 0, 0, 0x40u, 0x14u};
		case PsAlfaSolo50: return {0, 0, 0, 0x50u, 0x24u};
		case PsFundidoObjeto2C: return {0x2cu, 0x30u, 0x40u, 0, 0};
		case PsFundidoObjeto34: return {0x2cu, 0x34u, 0x44u, 0, 0};
		case PsAlfaObjeto: return {0x28u, 0x2cu, 0x3cu, 0x280u, 0x54u};
		case PsAlfaObjeto190: return {0x28u, 0x2cu, 0x3cu, 0x190u, 0x68u};
		case PsAlfaObjeto180: return {0x28u, 0x2cu, 0x3cu, 0x180u, 0x64u};
		default: return {0x28u, 0x2cu, 0x3cu, 0, 0}; // (PsFundidoObjeto, PsFundidoObjetoTope)
	}
}
[[nodiscard]] inline bool EsFundidoObjeto(uint32_t c) {
	return c == PsFundidoObjeto || c == PsFundidoObjeto2C || c == PsAlfaObjeto || c == PsFundidoObjeto34 || c == PsAlfaObjeto190 ||
	       c == PsAlfaObjeto180 || c == PsFundidoObjetoTope;
}
[[nodiscard]] inline bool EsAlfaSolo(uint32_t c) { return c >= PsAlfaSolo40Gt && c <= PsAlfaSolo50; }
[[nodiscard]] inline bool EsAlfaObjeto(uint32_t c) { return c == PsAlfaObjeto || c == PsAlfaObjeto190 || c == PsAlfaObjeto180 || EsAlfaSolo(c); }
// (F2c, 12-03, desensamblados: ver gpu_rn_sombras_ps.frag) 5595b3bc = bb2e200a con la UV del fundido en [3]+0x2c (bb2e:
// +0x28); b8807462 (134) = fundido por OBJETO ([3]+0x28) + recorte alfa (T# [3]+0x280, umbral [3]+0x54); 8b353840 (136) =
// fundido por INSTANCIA + recorte alfa (T# lista PS[3]+0x140, umbral [3]+0x34; no [2]); S# del alfa lista PS[5]+0x170.
[[nodiscard]] inline PsClase ClaseDePs(uint64_t h, uint32_t dw) {
	if (h == 0x8c3e2137be9ee141ull && dw == 3) return PsNulo;
	if ((h == 0x8db9a74651efd128ull || h == 0xf792fc4fcf3ba99cull) && dw == 121) return PsFundidoInstancia;
	if (h == 0xc490792e53f3dbacull && dw == 118) return PsFundidoObjeto;
	if (h == 0xa6f0b1369dcd5a88ull && dw == 118) return PsFundidoObjeto2C;
	if (h == 0xbb2e200a70a8bb34ull && dw == 153) return PsFundidoMasLod;
	if (h == 0x5595b3bc28256940ull && dw == 154) return PsFundidoMasLod2C;
	if (h == 0xb88074623c07e164ull && dw == 134) return PsAlfaObjeto;
	if (h == 0x8b353840aabdbc0bull && dw == 136) return PsAlfaInstancia;
	if (h == 0x7b39ef45baff6cf8ull && dw == 118) return PsFundidoObjeto34;
	if (h == 0x66c883024a4abe91ull && dw == 134) return PsAlfaObjeto190;
	if (h == 0xdf28393c0f2dee25ull && dw == 134) return PsAlfaObjeto180;
	if (h == 0x35152e90bfc69c06ull && dw == 130) return PsFundidoObjetoTope;
	// (12-08f) KYTY_RN_SOMBRAS_12F=0 quita lo de 12-08f (estos PS y el VS por cuaternion) si diera una sombra rara.
	static const bool nuevos = [] { const char* v = std::getenv("KYTY_RN_SOMBRAS_12F"); return !(v != nullptr && v[0] == '0'); }();
	if (!nuevos) return PsDesconocido;
	if ((h == 0x3d2033921df47dc2ull && dw == 73) || (h == 0x9697a2ad0e9761beull && dw == 79)) return PsSoloLod;
	if (h == 0xead6f2482701774cull && dw == 44) return PsAlfaSolo40Gt;
	if (h == 0x1082e1105cacffbfull && dw == 49) return PsAlfaSoloA0;
	if (h == 0x81857665af3942b3ull && dw == 49) return PsAlfaSolo90;
	if (h == 0x1ee6d4706d3426cfull && dw == 49) return PsAlfaSolo40;
	if (h == 0x8e5cee2c8510450full && dw == 49) return PsAlfaSolo50;
	return PsDesconocido;
}
constexpr uint64_t ShadowVsFnv = 0x8dfa4189bc0b0195ull;
constexpr uint32_t ShadowVsDw  = 121;
// (12-03, log 20261203-095710-310: el 93 % de los draws indexados de las cascadas) Los VS de profundidad instanciados de
// verdad, sacados de materials/!cookedshaders/version99/pbr/*/_ps5/*.csdr y recompilados en gpu_rn_sombras.vert (los tres
// dan la misma posicion con el mismo orden de operaciones). {FNV hasta s_endpgm, dwords}.
struct VsConocido {
	uint64_t fnv;
	uint32_t dw;
};
// (12-08e) 256bc396593a5d4d (83), 6eae0a36b904060b (82), 801ac7ec765c979a (91): sacados de pbr/00129e48, 555da789 y
// e9cc1ef0/_ps5/bundledshaders_*.csdr (FNV hasta s_endpgm igual que el log): la MISMA posicion que 9c5f1fe2, operacion por
// operacion (filas de lista[2]+0x10 por (s10 & 0xffff) + instancia, ((w + z*c) + y*b) + x*a sin fusionar, camara
// +0xc0..+0xfc y +0x1c0); solo cambia lo que exportan en param0 (indice de instancia, UV a 16 bits, un byte de lista[0]+0x38):
// sin rel (mundo - camara) no valen para gpu_rn_sombras_uv.vert (con un PS que descarta: el emulador).
inline constexpr VsConocido ShadowVsInst[] = {
    {0xe4c165dcd83b4abcull, 93}, {0x616745d3501f6db6ull, 95}, {0x9c5f1fe2d67ef309ull, 75},
    {0x256bc396593a5d4dull, 83}, {0x6eae0a36b904060bull, 82}, {0x801ac7ec765c979aull, 91}};
// (12-08f) VS instanciados por CUATERNION (no van en ShadowVsInst: otra fila, la usa solo rn-sombras con
// gpu_rn_sombras*.vert en modo pad.x = 1). bdce6da36e0d4c87 (142, volcado VS-ENTERO del log 20261208-081312-400): fila
// en el V# de lista[2]+0x30 con indice s10 + instancia (32 bits, sin & 0xffff), +0 posicion 3 float, +16 cuaternion 3
// half, +32 escala 3 half; vertice lista[0]+0x10, UV lista[0]+0x40 -> param0.x; camara lista[1]+0xc0 / +0x1c0.
inline constexpr VsConocido ShadowVsQuat[] = {{0xbdce6da36e0d4c87ull, 142}};
// Lo que el VS exporta en param0 para los PS que descartan (identidad attrN = paramN, comprobado con 6167 + 66c88302).
enum VsLay : uint32_t { LayNada = 0, LayRelUv, LayIdxUv, LayUv };
[[nodiscard]] inline VsLay LayDeVs(uint64_t h) {
	switch (h) {
		case 0xe4c165dcd83b4abcull:
		case 0x616745d3501f6db6ull: return LayRelUv; // (mundo - camara y UV)
		case 0x256bc396593a5d4dull:
		case 0x801ac7ec765c979aull: return LayIdxUv; // (instancia, UV)
		case 0x6eae0a36b904060bull:
		case 0xbdce6da36e0d4c87ull: return LayUv;    // (UV)
		default: return LayNada;
	}
}
// half (bits bajos) -> float, exacto (v_cvt_f32_f16 con denormales)
[[nodiscard]] inline float HalfAFloat(uint32_t w) {
	const uint32_t h = w & 0xffffu, sg = (h & 0x8000u) << 16u, e = (h >> 10u) & 0x1fu, m = h & 0x3ffu;
	uint32_t       b = 0;
	if (e == 0) {
		if (m == 0) b = sg;
		else {
			float f = static_cast<float>(m) * (1.0f / 16777216.0f); // m * 2^-24
			std::memcpy(&b, &f, 4);
			b |= sg;
		}
	} else if (e == 31) b = sg | 0x7f800000u | (m << 13u);
	else b = sg | ((e + 112u) << 23u) | (m << 13u);
	float f;
	std::memcpy(&f, &b, 4);
	return f;
}

}  // namespace RenderNativo
namespace Libs::LibKernel::Memory {
bool TryReadGpuCleanBackingToHost(uint64_t vaddr, void* data, uint64_t size); // (kernel/memory.h)
[[nodiscard]] bool TryReadbackRange(uint64_t vaddr, uint64_t size) noexcept; // (kernel/memory.h)
bool TryReadBackingToHost(uint64_t vaddr, void* data, uint64_t size);         // (kernel/memory.h)
}
namespace Libs::Graphics {
bool HostMemoryRangeIsReadable(uint64_t addr, uint64_t size); // (graphics/host_gpu/hostMemory.h)
}
namespace Libs::LibKernel::Memory {
bool NativeMemoryEnabled(); // (kernel/memory.h)
}
namespace RenderNativo {

// Legible desde la CPU: por trozos de 64 KiB ya comprobados (cache por hilo; la consulta es un VirtualQuery).
[[nodiscard]] inline bool Readable(uint64_t addr, uint64_t bytes) {
	if (addr < 0x10000 || addr >= (uint64_t {1} << 47u) || bytes == 0 || bytes > 0x10000) return false;
	thread_local uint64_t ok[256] {};
	const uint64_t        a = addr >> 16u, b = (addr + bytes - 1u) >> 16u;
	for (uint64_t g = a; g <= b; ++g) {
		uint64_t& slot = ok[g & 255u];
		if (slot == g + 1u) continue;
		if (!Libs::Graphics::HostMemoryRangeIsReadable(g << 16u, 0x10000)) return false;
		slot = g + 1u;
	}
	return true;
}
// El codigo del ES en `addr` es el VS estatico de profundidad (cache por direccion: el codigo de un shader no cambia).
// (12-03, log 20261203-092534-604: COMPLETA 0, vs_otro 455210) Cada copia de un shader tiene su direccion (0xb8ec80
// Shader::Factory copia cabecera y codigo por recurso a un bloque de 0x7f9cf0 y AgcCreateShader 0x1d0a530 apunta los
// registros ahi), asi que se identifica por CONTENIDO: FNV-1a 64 del programa hasta su s_endpgm (0xbf810000, como mucho
// 2048 dwords) y su longitud. Histograma de los ES vistos en los draws indexados de las sombras (linea [render-nativo]
// VS) para saber cuales son de verdad, con el volcado de los primeros dwords de los mas usados.
struct VsVisto {
	std::atomic<uint64_t> hash {0};
	std::atomic<uint64_t> n {0};
	uint64_t              addr = 0;
	uint32_t              dw = 0;
	uint32_t              head[24] {};
};
constexpr uint32_t VsVistosN = 64;
inline VsVisto     g_vs_vistos[VsVistosN];
inline void        NoteVs(uint64_t hash, uint32_t dw, uint64_t addr, uint64_t peso = 1) {
    for (uint32_t k = 0, i = static_cast<uint32_t>(hash % VsVistosN); k < VsVistosN; ++k, i = (i + 1) % VsVistosN) {
        auto&    v   = g_vs_vistos[i];
        uint64_t cur = v.hash.load(std::memory_order_acquire);
        if (cur == hash) {
            v.n.fetch_add(peso, std::memory_order_relaxed);
            return;
        }
        if (cur == 0 && v.hash.compare_exchange_strong(cur, ~uint64_t {0}, std::memory_order_acq_rel)) {
            v.addr = addr;
            v.dw   = dw;
            std::memcpy(v.head, reinterpret_cast<const void*>(addr), 4u * std::min<uint32_t>(dw, 24u));
            v.n.store(peso, std::memory_order_relaxed);
            v.hash.store(hash, std::memory_order_release);
            return;
        }
    }
}
inline VsVisto g_ps_vistos[VsVistosN];
inline void    NotePs(uint64_t hash, uint32_t dw, uint64_t addr, uint64_t peso = 1) {
    for (uint32_t k = 0, i = static_cast<uint32_t>(hash % VsVistosN); k < VsVistosN; ++k, i = (i + 1) % VsVistosN) {
        auto&    v   = g_ps_vistos[i];
        uint64_t cur = v.hash.load(std::memory_order_acquire);
        if (cur == hash) {
            v.n.fetch_add(peso, std::memory_order_relaxed);
            return;
        }
        if (cur == 0 && v.hash.compare_exchange_strong(cur, ~uint64_t {0}, std::memory_order_acq_rel)) {
            v.addr = addr;
            v.dw   = dw;
            v.n.store(peso, std::memory_order_relaxed);
            v.hash.store(hash, std::memory_order_release);
            return;
        }
    }
}
// Hash de contenido del programa en `addr` (hasta s_endpgm). false: ilegible o sin s_endpgm.
// (12-03, logs 20261203-105934-167 / 113339-008) Lectura de la memoria del juego para la lista nativa, como cull-nativo
// (renderCompute.cpp, CullNativo::AlTraducir): primero la copia "limpia" (TryReadGpuCleanBackingToHost: falla si la cache
// marca la REGION como escrita por la GPU) y si no, la copia directa del backing (TryReadBackingToHost). La marca de la
// cache es por region y no por byte: el arena por fotograma 0x2f643f0 (0x7f9cf0) reutiliza paginas que la GPU escribio
// en otro fotograma, y la lista del draw, los V# y los bloques los acaba de escribir la CPU del juego en ESTE fotograma,
// antes del draw (Ghidra 0x9819d0 / 0x7f9cf0): con solo la limpia, la lista no se leia nunca (lista=224797). Sin fallos de
// pagina: copia del backing, sea cual sea la proteccion de la pagina. Directas contadas (g_lee_directas).
inline std::atomic<uint64_t> g_lee_directas {0};
// (12-07k, captura 2 us/draw: cada Lee abria una transaccion del backing -CAS seq_cst de una ranura compartida, dos
// cargas seq_cst y la ventana NativeGuardedAccess- en cada lectura, 5-12 por draw) Con memoria nativa
// (KYTY_NATIVE_MEMORY: la memoria del juego ES la de sus direcciones) se copia directo con Common::GuardedCopy, que se
// para en la primera pagina sin acceso (vigilancia de escrituras, sin confirmar, sombra pendiente): entonces, y en las
// siguientes 4096 lecturas de esa pagina en este hilo, el camino de siempre. Mismo contenido: en memoria nativa la copia
// del backing lee estas mismas paginas. Hilo de traduccion (render): el camino de siempre (la copia limpia mira la cache
// de la GPU). KYTY_RN_LEE_DIRECTA=1 lo enciende (apagado por defecto hasta validar).
inline std::atomic<uint64_t> g_lee_total {0}, g_lee_rapidas {0};
[[nodiscard]] inline bool LeeDirectaOn() {
	static const bool on = [] {
		const char* v = std::getenv("KYTY_RN_LEE_DIRECTA");
		return v != nullptr && v[0] == '1' && Libs::LibKernel::Memory::NativeMemoryEnabled(); // apagado por defecto hasta validar
	}();
	return on;
}
[[nodiscard]] inline bool Lee(uint64_t addr, void* out, uint64_t n) {
	if (addr < 0x10000 || addr >= (uint64_t {1} << 47u) || n == 0) return false;
	thread_local uint32_t tot = 0, rap = 0;
	if (++tot >= 1024u) {
		g_lee_total.fetch_add(tot, std::memory_order_relaxed), g_lee_rapidas.fetch_add(rap, std::memory_order_relaxed);
		tot = rap = 0;
	}
	if (n <= 0x10000 && LeeDirectaOn() && !Libs::Graphics::GuestGpu::IsTranslatingThread()) {
		thread_local uint64_t malas[64] {};   // pagina (>>12) + 1 que fallo
		thread_local uint32_t malas_n[64] {}; // lecturas que le quedan por el camino de siempre
		const uint64_t        p0 = addr >> 12u, p1 = (addr + n - 1u) >> 12u;
		bool                  evitar = false;
		for (uint64_t pg = p0; pg <= p1; ++pg) {
			const uint32_t k = static_cast<uint32_t>(pg * 0x9E3779B1u) >> 26u;
			if (malas[k] == pg + 1u && malas_n[k] != 0) {
				--malas_n[k];
				evitar = true;
			}
		}
		if (!evitar) {
			const uint64_t falta = Common::GuardedCopy(out, reinterpret_cast<const void*>(addr), n);
			if (falta == 0) {
				++rap;
				return true;
			}
			const uint64_t pg = (addr + n - falta) >> 12u;
			const uint32_t k  = static_cast<uint32_t>(pg * 0x9E3779B1u) >> 26u;
			malas[k] = pg + 1u, malas_n[k] = 4096u;
		}
	}
	if (Libs::LibKernel::Memory::TryReadGpuCleanBackingToHost(addr, out, n)) return true;
	if (!Libs::LibKernel::Memory::TryReadBackingToHost(addr, out, n)) return false;
	thread_local uint32_t directas = 0; // (12-07j: volcado cada 256; era un atomico compartido por lectura)
	if (++directas >= 256u) g_lee_directas.fetch_add(directas, std::memory_order_relaxed), directas = 0;
	return true;
}
[[nodiscard]] inline bool ProgramHash(uint64_t addr, uint64_t& hash, uint32_t& dw) {
	hash = 0xcbf29ce484222325ull;
	dw   = 0;
	uint32_t buf[256];
	uint32_t base = 0, have = 0; // (trozos hasta el final de la pagina de 4 KiB: no leer pasado el final de la mapping)
	for (uint32_t k = 0; k < 2048u; ++k) {
		if (k >= base + have) {
			const uint64_t at = addr + 4ull * k;
			base              = k;
			have              = std::min<uint32_t>(256u, static_cast<uint32_t>((0x1000u - (at & 0xfffu)) / 4u));
			if (have == 0 || !Lee(at, buf, 4ull * have)) return false;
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
// (12-03) Dos direcciones de programa con el MISMO codigo (copias por recurso de 0xb8ec80): iguales para VERIFICAR.
inline std::atomic<uint64_t> g_copias {0};
[[nodiscard]] inline uint64_t HashCached(uint64_t addr) {
	thread_local uint64_t a[512] {}, h[512] {};
	const uint32_t        i = static_cast<uint32_t>((addr >> 8u) * 0x9E3779B1u) % 512u;
	if (a[i] != addr) {
		a[i] = addr, h[i] = 0;
		uint32_t dw = 0;
		if (!ProgramHash(addr, h[i], dw)) h[i] = 0;
		else h[i] ^= dw;
	}
	return h[i];
}
[[nodiscard]] inline bool SameProgram(uint64_t x, uint64_t y) {
	if (x == y) return true;
	if (x == 0 || y == 0) return false;
	const uint64_t hx = HashCached(x);
	if (hx == 0 || hx != HashCached(y)) return false;
	g_copias.fetch_add(1, std::memory_order_relaxed);
	return true;
}
// (12-03, coste: ventana B +1,67 ms/fot) VERIFICAR compara 1 de cada N draws (KYTY_RENDER_NATIVO_CADA, 64 por defecto desde el 08/12;
// 1 = todos). La lista se construye entera igual.
[[nodiscard]] inline uint32_t VerifCada() {
	static const uint32_t n = [] {
		const char* t = std::getenv("KYTY_RENDER_NATIVO_CADA");
		const long  v = t != nullptr ? std::strtol(t, nullptr, 10) : 64; // (08/12) 64 por defecto (antes 4): solo diagnostico, coste en el hilo de render
		return v >= 1 && v <= 1000 ? static_cast<uint32_t>(v) : 64u;
	}();
	return n;
}

// (sombras16) 4 = VS2 (RnVs2::kProgs; `prog` su indice). KYTY_RN_SOMBRAS_VS2=0: como antes (vs_otro).
[[nodiscard]] inline int IsShadowVs(uint64_t addr, uint64_t* hash = nullptr, int* prog = nullptr) { // 1 el de 121 dwords, 2 instanciado, 3 por cuaternion, 4 VS2, 0 otro, -1 ilegible
	constexpr uint32_t   N = 256;
	thread_local uint64_t seen[N] {};
	thread_local int8_t   res[N] {};
	thread_local uint64_t hs[N] {};
	thread_local uint32_t ds[N] {};
	thread_local int8_t   pg[N] {};
	const uint32_t       i = static_cast<uint32_t>((addr >> 8u) * 0x9E3779B1u) % N;
	if (seen[i] != addr || addr == 0) {
		uint64_t h  = 0;
		uint32_t dw = 0;
		int      r  = -1;
		if (ProgramHash(addr, h, dw)) {
			r = (dw == ShadowVsDw && h == ShadowVsFnv) ? 1 : 0;
			for (const auto& k: ShadowVsInst)
				if (h == k.fnv && dw == k.dw) r = 2;
			static const bool nuevos = [] { const char* v = std::getenv("KYTY_RN_SOMBRAS_12F"); return !(v != nullptr && v[0] == '0'); }();
			for (const auto& k: ShadowVsQuat)
				if (nuevos && h == k.fnv && dw == k.dw) r = 3;
		}
		pg[i] = -1;
		if (r == 0 && RnVs2::On()) {
			const int p = RnVs2::ProgDe(h, dw);
			if (p >= 0 && RnVs2::EnHibrido(p)) r = 4, pg[i] = static_cast<int8_t>(p); // (12-09k: los nuevos solo en sombras-puras)
		}
		seen[i] = addr, res[i] = static_cast<int8_t>(r), hs[i] = h, ds[i] = dw;
	}
	// (12-07j) histograma de diagnostico: 1 de cada 16 draws con peso 16 (era un atomico compartido por draw y por hilo)
	thread_local uint32_t muestra = 0;
	if (res[i] >= 0 && (++muestra & 15u) == 0) NoteVs(hs[i], ds[i], addr, 16);
	if (hash != nullptr) *hash = hs[i];
	if (prog != nullptr) *prog = pg[i];
	return res[i];
}

// ---- contadores (por pase) ----
enum Count : uint32_t {
	CInstancias,  // capturas abiertas (ambitos del pase)
	CCerradas,    // ... cerradas por su ambito
	CDraws,       // draws capturados
	CDispatches,  // dispatches vistos dentro del pase (fase 1 no los lleva)
	CPasos,       // pasos de sincronizacion / CP dentro (etiquetas, esperas, eventos, DMA)
	CDesconocidos, // paquetes que la captura no sabe leer
	CRotos,       // trozos con palabras que no son PM4 (se deja de leer el trozo)
	CTrozos,      // trozos de otro bloque (la DCB crecio)
	CTrozosPerdidos, // trozos pendientes que no cabian
	CCaducadas,   // capturas sin cierre soltadas por la salvaguarda
	CDescritos,   // (F2a) draws de sombras con descripcion nativa completa
	CDescComparados, // (F2a) descripciones completas comparadas en el hilo de render (indices: base, tipo, inicio, cuenta)
	CDescMal,        // ... con algo distinto
	CCiclos,      // ciclos TSC de la captura
	CVerificados, // draws del pase comparados en el hilo de render
	CIguales,     // ... con todos los campos puestos iguales
	CDistintos,   // ... con alguno distinto
	CPerdidos,    // draws del pase cuyo registro no estaba (o era de otro fotograma)
	CTanda,       // draws dentro de una tanda del hilo de render sin estado comparable
	CCicDescribe, // (12-07k) ciclos TSC de Describe dentro de la captura
	CCicPairs,    // (12-07k) ciclos TSC de los SET_*_REG_INDIRECT (Pairs) dentro de la captura
	Counts
};
static_assert(RnF3::MaxPasses == MaxPasses, "F3: mismos ids de pase"); // (rn-depth-gbuffer.h)
inline std::atomic<uint64_t> g_c[MaxPasses][Counts] {};
inline std::atomic<uint64_t> g_diff[MaxPasses][Fields] {};
inline std::atomic<uint64_t> g_herencia[MaxPasses][Fields] {};
inline std::atomic<uint64_t> g_unknown_op[256] {};
inline std::atomic<uint64_t> g_desc[MaxPasses][Descs] {};
inline std::atomic<uint64_t> g_copias_lineales {0}; // (copias lineales del juego vistas en las capturas)
// (diagnostico) prog_es/prog_ps distintos: [directo / indirecto / sin fuente][fuente ahora = PM4 / = lista / otra]
inline std::atomic<uint64_t> g_src[3][3] {};
// (12-07j, captura 0.55-2.6 ms/instancia en los hilos del juego) Los contadores por draw eran atomicos GLOBALES sumados
// desde los 10 hilos de grabacion a la vez (la misma linea de cache saltando entre nucleos en cada draw). Ahora se suman
// en el hilo y se vuelcan cada 64 sumas (el informe es cada 5 s: lo pendiente es despreciable). Mismo total.
struct AddLocal {
	uint64_t pend[MaxPasses][Counts] {};
	uint64_t desc[MaxPasses][Descs] {};
	uint32_t sucios = 0, n = 0;
	void     Volcar() {
		for (uint32_t m = sucios; m != 0; m &= m - 1u) {
			const uint32_t p = static_cast<uint32_t>(__builtin_ctz(m));
			for (uint32_t k = 0; k < Counts; ++k)
				if (pend[p][k] != 0) g_c[p][k].fetch_add(pend[p][k], std::memory_order_relaxed), pend[p][k] = 0;
			for (uint32_t k = 0; k < Descs; ++k)
				if (desc[p][k] != 0) g_desc[p][k].fetch_add(desc[p][k], std::memory_order_relaxed), desc[p][k] = 0;
		}
		sucios = 0, n = 0;
	}
	~AddLocal() { Volcar(); }
};
inline thread_local AddLocal t_add;
inline void Add(uint32_t pass, Count c, uint64_t n = 1) {
	if (pass >= MaxPasses) return;
	t_add.pend[pass][c] += n;
	t_add.sucios |= 1u << pass;
	if (++t_add.n >= 64u) t_add.Volcar();
}
inline void AddDesc(uint32_t pass, uint32_t d) {
	if (pass >= MaxPasses || d >= Descs) return;
	t_add.desc[pass][d] += 1;
	t_add.sucios |= 1u << pass;
	if (++t_add.n >= 64u) t_add.Volcar();
}

// (F2b, native/rn/rn-sombras.h; definidas en native/rn-sombras.cpp) Las cascadas de sombras grabadas en Vulkan.
// Viven en el espacio GLOBAL ::RnSombras (como en rn-sombras.h / rn-sombras.cpp): se cierra RenderNativo un momento.
struct Rec;
} // namespace RenderNativo
namespace RnSombras {
[[nodiscard]] bool Activo();
void OnOpen(uint32_t cap, const char* nombre, const uint32_t* cmd_inicio);
void OnDraw(uint32_t cap, const RenderNativo::Rec& r, const uint32_t* packet);
void OnClose(uint32_t cap, const uint32_t* cmd_fin, uint32_t raros, const uint32_t* tras_raro);
void OnAbort(uint32_t cap);
[[nodiscard]] bool Prepara(uint32_t cap);
[[nodiscard]] bool Vs2Quiere(uint32_t cap); // (sombras16: la instancia `cap` lleva VS2 -control del VS2 o VS2 validado-)
void Vaciar(const char* por, bool mundo);   // (sombras17: vacia la cache de mallas / tabla de texturas; agc.cpp al cambiar de mundo)
void CambioResolucion();                    // (sombras19: la resolucion 3D cambio en vivo: revalidar cascadas y vaciar)
} // namespace RnSombras
namespace RenderNativo {

// ---- la captura de una DCB (hilo del juego) ----
struct Shadow {
	uint32_t sh[P::SH_NUM];
	uint32_t cx[P::CX_NUM];
	uint64_t sh_set[P::SH_NUM / 64 + 1];
	uint64_t cx_set[P::CX_NUM / 64 + 1];
	uint64_t idx = 0, args = 0;
	bool     idx_set = false, args_set = false;
	uint64_t dargs = 0;        // (F6) base de argumentos de DISPATCH_INDIRECT (SET_BASE de compute)
	bool     dargs_set = false;
	int32_t  index32 = -1; // (VGT_INDEX_TYPE por SET_UCONFIG_REG_INDEX 0x243: -1 sin poner)
	// (F2a) Copias de memoria a memoria de la DCB (DMA_DATA), las ultimas: la de la vista de la cascada a la camara.
	static constexpr uint32_t Copies = 8;
	uint64_t copy_src[Copies] {}, copy_dst[Copies] {};
	uint32_t copy_bytes[Copies] {}, ncopies = 0;
	// (ESCENA NATIVA, rn-escena.h) Lo que un draw lee fuera de SH/CX: UCONFIG 0x240..0x27f (tipo de primitiva, tipo de
	// indice, GE_INDX_OFFSET, reinicio de primitiva...), y el estado del CP de NUM_INSTANCES / INDEX_TYPE /
	// INDEX_BUFFER_SIZE. Y una version por espacio (sube con cada cambio de un registro que no es user data): la clave
	// de estado de cada draw se rehace solo si algo cambio.
	static constexpr uint32_t UcBase = 0x240u, UcN = 64u;
	uint32_t uc[UcN] {};
	uint64_t uc_set   = 0;
	uint32_t ninst    = 1;
	bool     ninst_set = false;
	uint32_t isize    = 0;
	bool     isize_set = false;
	int32_t  itype    = -1; // (crudo: 0 16 bits, 1 32 bits, 2 8 bits; -1 sin poner)
	uint32_t cx_ver = 0, sh_ver = 0, uc_ver = 0;
	// (ESCENA NATIVA, 12-08c) Lo que la sombra no puede saber de valor tras un CLEAR / reset de contexto (los valores por
	// defecto): una firma que entra en la clave de estado (dos draws con los mismos registros puestos, uno antes y otro
	// despues de un clear, no comparten receta).
	uint64_t cx_firma = 0;
	void     SetUc(uint32_t r, uint32_t v) {
        if (r < UcBase || r >= UcBase + UcN) return;
        const uint32_t i = r - UcBase;
        if ((uc_set >> i & 1u) != 0 && uc[i] == v) return;
        uc[i] = v;
        uc_set |= 1ull << i;
        ++uc_ver;
        if (r == 0x243u) itype = static_cast<int32_t>(v & 3u);
	}
	[[nodiscard]] static bool ShUserData(uint32_t r) {
		return (r >= 0x0cu && r <= 0x2bu) || (r >= 0x8cu && r <= 0xabu) || (r >= 0x10cu && r <= 0x12bu) || r >= 0x200u;
	}
	void     Reset() {
        std::memset(sh_set, 0, sizeof(sh_set));
        std::memset(cx_set, 0, sizeof(cx_set));
        idx = args = dargs = 0;
        idx_set = args_set = dargs_set = false;
        index32 = -1;
        ncopies = 0;
        uc_set = 0;
        ninst = 1, ninst_set = false;
        isize = 0, isize_set = false;
        itype = -1;
        cx_firma = 0;
        ++cx_ver, ++sh_ver, ++uc_ver;
        es_src = ps_src = nullptr;
        ud_gs0_src = ud_ps0_src = nullptr;
        es_kind = ps_kind = 0;
        for (auto& x: ras_src) x = nullptr;
        for (auto& x: ras_kind) x = 0;
	}
	void SetSh(uint32_t r, uint32_t v) {
		if (r >= P::SH_NUM) return;
		if (!ShUserData(r) && (!HasSh(r) || sh[r] != v)) ++sh_ver;
		sh[r] = v;
		sh_set[r >> 6u] |= 1ull << (r & 63u);
	}
	// (diagnostico) la palabra de memoria de la que salio un registro de programa (LO_ES / LO_PS) y su tipo
	const uint32_t* es_src = nullptr;
	const uint32_t* ps_src = nullptr;
	uint32_t        es_kind = 0, ps_kind = 0;
	const uint32_t* ud_gs0_src = nullptr; // (la palabra de USER_DATA_GS_0 / PS_0: registro de otro fotograma al verificar)
	const uint32_t* ras_src[7] {};        // (sombras26) fuente de PA_SU_POLY_OFFSET_* (0..5) y PA_SU_SC_MODE_CNTL (6)
	uint8_t         ras_kind[7] {};
	void            NotaRas(uint32_t r, const uint32_t* src, uint8_t kind) {
        const uint32_t i = r >= P::PA_SU_POLY_OFFSET_DB_FMT_CNTL && r <= P::PA_SU_POLY_OFFSET_DB_FMT_CNTL + 5u ? r - P::PA_SU_POLY_OFFSET_DB_FMT_CNTL
                           : r == P::PA_SU_SC_MODE_CNTL                                                    ? 6u
                                                                                                           : 7u;
        if (i < 7u) ras_src[i] = src, ras_kind[i] = kind;
	}
	const uint32_t* ud_ps0_src = nullptr;
	void            SetShFrom(uint32_t r, uint32_t v, const uint32_t* src, uint32_t kind) {
        SetSh(r, v);
        if (r == P::SPI_SHADER_PGM_LO_ES) es_src = src, es_kind = kind;
        else if (r == P::SPI_SHADER_PGM_LO_PS) ps_src = src, ps_kind = kind;
        else if (r == P::SPI_SHADER_USER_DATA_GS_0) ud_gs0_src = src;
        else if (r == P::SPI_SHADER_USER_DATA_PS_0) ud_ps0_src = src;
	}
	void SetCx(uint32_t r, uint32_t v) {
		if (r >= P::CX_NUM) return;
		if (!HasCx(r) || cx[r] != v) ++cx_ver;
		cx[r] = v;
		cx_set[r >> 6u] |= 1ull << (r & 63u);
	}
	[[nodiscard]] bool HasSh(uint32_t r) const { return r < P::SH_NUM && (sh_set[r >> 6u] >> (r & 63u) & 1u) != 0; }
	[[nodiscard]] bool HasCx(uint32_t r) const { return r < P::CX_NUM && (cx_set[r >> 6u] >> (r & 63u) & 1u) != 0; }
	// lo << 8 | (hi & 0xff) << 40, como los manejadores del emulador (pm4Handlers.cpp)
	[[nodiscard]] static uint64_t Addr(uint32_t lo, uint32_t hi) { return uint64_t {lo} << 8u | (uint64_t {hi} & 0xffu) << 40u; }
};

constexpr uint32_t MaxRanges = 8;
struct Cap {
	std::atomic<const void*> buf {nullptr};
	uint32_t                 pass  = MaxPasses;
	uint32_t                 depth = 0;           // ambitos anidados dentro del pase
	const uint32_t*          scan  = nullptr;     // hasta donde se ha leido en el bloque actual
	const uint32_t*          ranges[MaxRanges][2] {}; // trozos de bloques anteriores sin leer
	uint32_t                 nranges = 0;
	uint64_t                 opened_tsc = 0;      // (salvaguarda: una captura sin cierre caduca)
	uint32_t                 raros = 0;           // (F2b) rotos, trozos (otro bloque): nada del ambito es sustituible
	const uint32_t*          tras_raro = nullptr; // (F2b) tras el ultimo paso / copia / dispatch / desconocido del ambito
	bool                     sombras = false;     // (F2b) rn-sombras sigue esta captura
	uint32_t                 esc_bloq = 0;        // (ESCENA NATIVA) paquetes que el escena nativa no puede dejar fuera de orden
	Shadow                   s;
	// (ESCENA NATIVA, 12-08c) R_CONTEXT_STATE Push / Pop del Agc (AgcDcbContextStateOp, CommandProcessor::
	// ApplyContextStateOperation): el contexto guardado, para que la sombra siga al emulador.
	struct EscPila {
		uint32_t cx[P::CX_NUM];
		uint64_t set[P::CX_NUM / 64 + 1];
		uint64_t firma;
	};
	EscPila                  esc_pila {};
	bool                     esc_pila_llena = false;
	// (sombras27) Rasterizado HEREDADO por el ambito, leido de la propia DCB del juego antes del ambito ([bottom del
	// CommandBuffer, paquete de apertura)): PA_SU_POLY_OFFSET_* (0..5) y PA_SU_SC_MODE_CNTL (6); bit i de pre_mask = conocido.
	uint32_t                 pre_ras[7] {};
	uint32_t                 pre_mask = 0;
	uint32_t                 pre_estado = 0; // 0 sin mirar, 1 leida entera, 2 paquete roto / indirecto ilegible (lo conocido vale)
};
// Una captura abierta mas de ~0,3 s (1e9 ciclos TSC) no se cerro con su ambito (DCB enviada sin el, otra cosa): se
// suelta sin mas (sus draws ya escritos quedan en la tabla; los que faltan salen como perdidos).
constexpr uint64_t StaleTsc = 1000000000ull;
constexpr uint32_t        MaxCaps = 64;
inline Cap                g_caps[MaxCaps];
inline std::atomic<int>   g_open {0};
inline std::atomic_flag   g_caps_lock = ATOMIC_FLAG_INIT;
inline bool              g_cap_f3[MaxCaps] {}; // (F3a/F3b) rn-prepaso sigue esta captura (DepthPrePass / GBuffer)
inline bool              g_cap_esc[MaxCaps] {}; // (ESCENA NATIVA) rn-escena sigue esta captura (GBuffer)

[[nodiscard]] inline Cap* Find(const void* buf) {
	if (g_open.load(std::memory_order_relaxed) == 0) return nullptr;
	for (auto& c: g_caps)
		if (c.buf.load(std::memory_order_relaxed) == buf) return &c;
	return nullptr;
}
[[nodiscard]] inline Cap* Open(const void* buf) {
	while (g_caps_lock.test_and_set(std::memory_order_acquire)) _mm_pause();
	Cap* got = nullptr;
	for (auto& c: g_caps)
		if (c.buf.load(std::memory_order_relaxed) == nullptr) {
			got = &c;
			c.buf.store(buf, std::memory_order_relaxed);
			g_open.fetch_add(1, std::memory_order_relaxed);
			break;
		}
	g_caps_lock.clear(std::memory_order_release);
	return got;
}
inline void Close(Cap* c) {
	c->buf.store(nullptr, std::memory_order_relaxed);
	g_open.fetch_sub(1, std::memory_order_relaxed);
}

[[nodiscard]] inline bool IsDrawOp(uint32_t op) {
	return op == P::IT_DRAW_INDEX_2 || op == P::IT_DRAW_INDEX_OFFSET_2 || op == P::IT_DRAW_INDEX_INDIRECT ||
	       op == P::IT_DRAW_INDIRECT || op == P::IT_DRAW_INDEX_INDIRECT_MULTI || op == P::IT_DRAW_INDEX_AUTO ||
	       op == P::IT_DRAW_INDIRECT_MULTI;
}

// (F2a) La descripcion nativa del draw `packet` con el estado de la captura (hilo del juego, en el draw siguiente: la
// lista y sus datos ya estan escritos). Solo lee memoria del juego legible (Readable).
[[nodiscard]] inline uint64_t Lee64(uint64_t addr, bool& ok) {
	uint64_t v = 0;
	ok         = ok && Lee(addr, &v, 8);
	return v & 0xffffffffffffull;
}
// Motivos de tabla_ilegible (diagnostico).
enum TablaWhy : uint32_t { TwLista, TwVs, TwStride, TwIndice, TwFilas, TwObj, TwN };
inline constexpr const char* TablaWhyNames[TwN] = {"lista", "V#", "stride", "indice", "filas", "objeto"};
inline std::atomic<uint64_t> g_tabla_why[TwN] {};
inline std::atomic<uint64_t> g_lod_umbral[3] {}; // (PS fundido+LOD: umbral > 1 / == 1 / < 1)
inline std::atomic<uint64_t> g_frag[8] {};       // (F2c) draws COMPLETOS con PS que descarta, por bits (1 fundido, 2 LOD, 4 alfa)
[[nodiscard]] inline Desc TablaMal(TablaWhy w) {
	g_tabla_why[w].fetch_add(1, std::memory_order_relaxed);
	return DTablaIlegible;
}

// (12-08 sombras-ind) KYTY_SOMBRAS_NATIVAS=1 (o KYTY_RN_SOMBRAS_IND=1): los DRAW_INDEX_INDIRECT de las cascadas tambien se
// describen (dibujados con vkCmdDrawIndexedIndirect y los 20 bytes de argumentos copiados GPU->GPU). Apagado: como antes.
[[nodiscard]] inline bool SombrasIndOn() {
	static const bool on = [] {
		const char* b = std::getenv("KYTY_RN_SOMBRAS_IND");
		if (b != nullptr && b[0] == '0') return false;
		return NativasOn::Sombras() || (b != nullptr && b[0] == '1');
	}();
	return on;
}
// [sombras-ind] motivos de los DRAW_INDEX_INDIRECT no descritos: 0 sin SET_BASE / INDEX_BUFFER_SIZE, 1 START_INST_LOC no es
// USER_DATA_GS_2, 2 args ilegibles, 3 instancias > 1, 4 descritos
inline std::atomic<uint64_t> g_ind_why[5] {};

// (sombras16) VS2: lo que el draw lee, para el hilo del juego (RnSombras::OnDraw lo copia en seguida, en este hilo).
inline thread_local RnVs2::Desc t_vs2;
inline std::atomic<uint64_t> g_vs2_motivo[RnVs2::MotivosN] {}; // (diagnostico: VS2 no descritos por motivo)
inline std::atomic<uint64_t> g_vs2_ps[3] {};                    // (VS2 con PS nulo / con recorte alfa / PS que no se puede con VS2)
// El resto de Describe para un VS2 (RnVs2::Describir con la tabla del programa). Solo con el PS nulo, con el fundido por
// objeto APAGADO (el encendido ya salio arriba como DPsFundido) o con un PS de SOLO recorte alfa si el VS exporta la UV.
[[nodiscard]] inline Desc DescribeVs2(const Cap& c, const uint32_t* packet, bool ind, const uint32_t* args, uint64_t list, const uint64_t* l, uint64_t cam,
                                      uint32_t cam_bytes, uint32_t prog, PsClase ps_clase, const uint64_t* ps_l, VsLay vs_lay, Rec& r) {
	const Shadow& s = c.s;
	r.vs2         = prog + 1u;
	// (sin leer nada si esta instancia no va a llevar VS2: VS2 vetado en la cascada, o sin validar y no es de control)
	if (!RnSombras::Vs2Quiere(static_cast<uint32_t>(&c - g_caps))) {
		r.vs2_motivo = 0xffu;
		return DVs2;
	}
	// (el fundido por objeto con su interruptor a 0 no descarta: va como PS nulo; los que ademas recortan alfa siempre
	// -b8807462, 66c88302, df28393c- necesitan la UV con el mundo - camara: no van con un VS2)
	if (!(ps_clase == PsNulo || EsAlfaSolo(ps_clase) || (EsFundidoObjeto(ps_clase) && !EsAlfaObjeto(ps_clase)))) {
		g_vs2_ps[2].fetch_add(1, std::memory_order_relaxed);
		return DPsFundido;
	}
	if (cam == 0) return DSinCamara;
	uint32_t s10  = 0;
	r.s10_asumido = 1;
	if (ind) {
		s10 = args[4], r.s10_asumido = 0;
	} else if (s.HasSh(P::SPI_SHADER_USER_DATA_GS_0 + 2u)) {
		s10 = s.sh[P::SPI_SHADER_USER_DATA_GS_0 + 2u], r.s10_asumido = 0;
	}
	if (EsAlfaSolo(ps_clase)) {
		if (vs_lay != LayUv) {
			g_vs2_ps[2].fetch_add(1, std::memory_order_relaxed);
			return DPsFundido;
		}
		const PsOffs po     = OffsDePs(ps_clase);
		float        umbral = 0.0f;
		if (!Lee(ps_l[3] + po.tex, r.ta, sizeof(r.ta)) || !Lee(ps_l[3] + po.umbral, &umbral, 4) || !Lee(ps_l[5] + 0x170, r.sa, sizeof(r.sa)))
			return DPsSinDatos;
		r.frag |= 4u;
		if (ps_clase == PsAlfaSolo40Gt) r.frag |= 8u; // (ead6f248: v_cmp_gt, estricto)
		r.fp[9] = umbral;
	}
	uint32_t motivo = 0;
	if (!RnVs2::Describir(prog, [](uint64_t a, void* o, uint64_t n) { return Lee(a, o, n); }, list, cam, cam_bytes, s10, t_vs2, motivo)) {
		r.vs2_motivo = motivo;
		g_vs2_motivo[motivo < RnVs2::MotivosN ? motivo : 0].fetch_add(1, std::memory_order_relaxed);
		return DVs2;
	}
	if (r.frag != 0) { // (el ruido del PS -T# camara+0xa00, del destino como en el camino de siempre- y su S#)
		if (!Lee(ps_l[1] + 0xa00, r.tn, sizeof(r.tn)) || !Lee(ps_l[5] + 0xb0, r.sn, sizeof(r.sn))) return DPsSinDatos;
		uint32_t bits = r.frag;
		std::memcpy(&r.fp[10], &bits, 4);
		g_frag[r.frag & 7u].fetch_add(1, std::memory_order_relaxed);
	}
	g_vs2_ps[r.frag != 0 ? 1 : 0].fetch_add(1, std::memory_order_relaxed);
	r.vs        = 2;
	r.vs2       = prog + 1u;
	r.vbase     = 0, r.vstride = 0, r.vrecords = 0, r.vword3 = 0;
	r.uvbase    = 0, r.uvstride = 0, r.uvrecords = 0, r.uvword3 = 0;
	r.obj_addr  = 0, r.t3_addr = 0;
	std::memset(r.obj, 0, sizeof(r.obj));
	std::memset(r.t3, 0, sizeof(r.t3));
	r.index32   = s.index32 > 0 ? 1u : 0u;
	r.istart    = ind ? args[2] : packet[2]; // (AgcDcbDrawIndexOffset: [1] tamano max, [2] inicio, [3] cuenta)
	r.icount    = ind ? args[0] : packet[3];
	r.isize     = s.isize_set ? s.isize : 0u;
	r.ibase     = s.idx;
	r.cam_src   = cam;
	r.cam_dst   = l[1];
	if (ind) g_ind_why[4].fetch_add(1, std::memory_order_relaxed);
	return DOk;
}

[[nodiscard]] inline Desc Describe(const Cap& c, const uint32_t* packet, uint32_t len, Rec& r) {
	const Shadow& s = c.s;
	r.vs2 = 0, r.vs2_motivo = 0; // (sombras16)
	const uint32_t op = (packet[0] >> 8u) & 0xffu;
	// (12-08 sombras-ind) Log 20261208-053425-995 [sombras-xpr-args], 768 muestras de las cascadas 0-3: instancias > 1 en 0,
	// IB siempre el original (escrito por la CPU, dentro de INDEX_BUFFER_SIZE), s10 = 0 en la DCB y la fila = primera
	// instancia (la escribe el CP en el SGPR START_INST_LOC = USER_DATA_GS_2: graphicsRun.cpp SetStartInstanceUserSgpr).
	// 66 % args de la CPU (tablas por pieza), 34 % de la GPU (cull, base 0x26a343000: solo instancias 0/1, primera 0x79c).
	uint32_t args[5] {};
	const bool ind = op == P::IT_DRAW_INDEX_INDIRECT && SombrasIndOn() && len >= 4u;
	if (ind) {
		if (!s.args_set || !s.isize_set || s.isize == 0) return g_ind_why[0].fetch_add(1, std::memory_order_relaxed), DNoIndexado;
		if ((packet[3] & 0xffffu) != P::SPI_SHADER_USER_DATA_GS_0 + 2u) return g_ind_why[1].fetch_add(1, std::memory_order_relaxed), DNoIndexado;
		const uint64_t a = s.args + packet[1];
		if ((a & 3u) != 0 || !Lee(a, args, sizeof(args))) return g_ind_why[2].fetch_add(1, std::memory_order_relaxed), DNoIndexado;
		if (args[1] > 1u) return g_ind_why[3].fetch_add(1, std::memory_order_relaxed), DNoIndexado;
		r.args_addr = a;
	} else if (op != P::IT_DRAW_INDEX_OFFSET_2 || len < 5u) {
		return DNoIndexado;
	}
	r.ind = ind ? 1u : 0u;
	if (!s.HasSh(P::SPI_SHADER_PGM_LO_ES) || !s.HasSh(P::SPI_SHADER_PGM_HI_ES)) return DVsOtro;
	uint64_t  vs_hash = 0;
	int       vs2_prog = -1;
	const int vs = IsShadowVs(Shadow::Addr(s.sh[P::SPI_SHADER_PGM_LO_ES], s.sh[P::SPI_SHADER_PGM_HI_ES]), &vs_hash, &vs2_prog);
	if (vs < 0) return DVsIlegible;
	if (vs == 0) return DVsOtro;
	// (F2c) Los VS instanciados que exportan param0 (mundo - camara y UV: gpu_rn_sombras_uv.vert); 9c5f1fe2 no exporta nada.
	// (12-08f) y que export lleva cada VS: el PS solo se hace en nativo si lee lo que su VS exporta (layout de LayDeVs).
	// (sombras16) VS2: los que exportan param0 = la UV a 16 bits (62823ff6 / 7e272ed2) = LayUv; fd43f583 nada.
	const VsLay vs_lay = vs == 4 ? (RnVs2::kProgs[vs2_prog].uv != 0 ? LayUv : LayNada) : vs >= 2 ? LayDeVs(vs_hash) : LayNada;
	PsClase ps_clase = PsNulo;
	if (s.HasSh(P::SPI_SHADER_PGM_LO_PS) && s.HasSh(P::SPI_SHADER_PGM_HI_PS)) {
		const uint64_t ps = Shadow::Addr(s.sh[P::SPI_SHADER_PGM_LO_PS], s.sh[P::SPI_SHADER_PGM_HI_PS]);
		if (ps != 0) {
			thread_local uint64_t pa[64] {}, ph[64] {};
			thread_local uint32_t pd[64] {};
			const uint32_t        pi = static_cast<uint32_t>((ps >> 8u) * 0x9E3779B1u) % 64u;
			if (pa[pi] != ps) {
				pa[pi] = ps, ph[pi] = 0, pd[pi] = 0;
				if (!ProgramHash(ps, ph[pi], pd[pi])) ph[pi] = 0;
			}
			thread_local uint32_t muestra_ps = 0; // (12-07j: 1 de cada 16, peso 16)
			if (ph[pi] != 0 && (++muestra_ps & 15u) == 0) NotePs(ph[pi], pd[pi], ps, 16); // (diagnostico: que PS de recorte llevan)
			ps_clase = ph[pi] != 0 ? ClaseDePs(ph[pi], pd[pi]) : PsDesconocido;
			if (ps_clase == PsDesconocido) return DPsPuesto;
		}
	}
	r.frag = 0;
	// La lista del PS (USER_DATA_PS_0/1): interruptores y parametros de los PS que descartan.
	uint64_t ps_l[6] {};
	if (ps_clase != PsNulo) {
		if (!s.HasSh(P::SPI_SHADER_USER_DATA_PS_0) || !s.HasSh(P::SPI_SHADER_USER_DATA_PS_0 + 1u)) return DPsSinDatos;
		const uint64_t ps_list = (s.sh[P::SPI_SHADER_USER_DATA_PS_0] | uint64_t {s.sh[P::SPI_SHADER_USER_DATA_PS_0 + 1u]} << 32u) &
		                         0xffffffffffffull;
		if (!Lee(ps_list, ps_l, sizeof(ps_l))) return DPsSinDatos;
		for (auto& x: ps_l) x &= 0xffffffffffffull;
	}
	// (F2c) Lo que solo puede dibujar gpu_rn_sombras_ps.frag necesita la UV del VS: sin ella, como antes (el camino de
	// siempre).
	const auto necesita_frag = [&]() {
		if (ps_clase == PsSoloLod) return vs_lay != LayIdxUv;
		if (EsAlfaSolo(ps_clase)) return vs_lay != LayUv;
		return vs_lay != LayRelUv;
	};
	// Fundido por OBJETO (c490792e / b8807462: [3]+0x28; a6f0b136: [3]+0x2c): interruptor g; centro [3]+0x10..0x18; lo, hi
	// = [3]+g+4, +8; UV: s, o = [3]+g+0x14, +0x18.
	if (EsFundidoObjeto(ps_clase)) {
		const PsOffs po = OffsDePs(ps_clase);
		uint32_t     g  = 0;
		if (ps_clase == PsFundidoObjetoTope) { // (35152e90: [3]+0x54 >= 1 mata todo el draw: lo hace el emulador)
			float x = 0.0f;
			if (!Lee(ps_l[3] + 0x54u, &x, 4)) return DPsSinDatos;
			if (1.0f <= x) return DPsFundido;
		}
		if (!Lee(ps_l[3] + po.sw, &g, 4)) return DPsSinDatos;
		if (g != 0) {
			if (necesita_frag()) return DPsFundido;
			float centro[3], rango[2], uvp[2];
			if (!Lee(ps_l[3] + 0x10, centro, sizeof(centro)) || !Lee(ps_l[3] + po.rango, rango, sizeof(rango)) ||
			    !Lee(ps_l[3] + po.uv, uvp, sizeof(uvp)))
				return DPsSinDatos;
			r.frag |= 1u;
			r.fp[0] = rango[0], r.fp[1] = rango[1], r.fp[2] = centro[0], r.fp[3] = centro[1];
			r.fp[4] = centro[2], r.fp[5] = uvp[0], r.fp[6] = uvp[1];
		}
	}
	if (!s.HasSh(P::SPI_SHADER_USER_DATA_GS_0) || !s.HasSh(P::SPI_SHADER_USER_DATA_GS_0 + 1u)) return DSinTabla;
	if (!s.idx_set) return DSinIndices;
	if (s.index32 < 0) return DSinTipoIndice;
	const uint64_t list = s.sh[P::SPI_SHADER_USER_DATA_GS_0] | uint64_t {s.sh[P::SPI_SHADER_USER_DATA_GS_0 + 1u]} << 32u;
	uint64_t       l[4];
	if (!Lee(list, l, sizeof(l))) return TablaMal(TwLista);
	for (auto& x: l) x &= 0xffffffffffffull;
	if (vs == 4) { // (sombras16: VS2, con su tabla; la camara como abajo)
		uint64_t cam2 = 0;
		uint32_t cam2_bytes = 0;
		for (uint32_t k = 0; k < Shadow::Copies && k < s.ncopies; ++k)
			if (s.copy_dst[k] == l[1] && s.copy_bytes[k] >= 0x720u) cam2 = s.copy_src[k], cam2_bytes = s.copy_bytes[k];
		return DescribeVs2(c, packet, ind, args, list, l, cam2, cam2_bytes, static_cast<uint32_t>(vs2_prog), ps_clase, ps_l, vs_lay, r);
	}
	uint32_t v[4], o[4];
	// (12-08f) el VS por cuaternion (bdce6da3) lee su V# de instancias en lista[2]+0x30
	if (!Lee(l[0] + 0x10, v, sizeof(v)) || !Lee(l[2] + (vs == 3 ? 0x30u : 0x10u), o, sizeof(o))) return TablaMal(TwVs);
	uint64_t obase = o[0] | uint64_t {o[1] & 0xffffu} << 32u;
	float    obj[12] {};
	// La camara: la ultima copia de la DCB a lista[1] (la vista de la cascada, 0xa00eb0 -> 0x9131c0: la copia lineal
	// del juego, un dispatch de cs_memset32, o un DMA_DATA), entera (0x720 bytes); se lee al grabar (Lee).
	uint64_t cam = 0;
	for (uint32_t k = 0; k < Shadow::Copies && k < s.ncopies; ++k)
		if (s.copy_dst[k] == l[1] && s.copy_bytes[k] >= 0x720u) cam = s.copy_src[k];
	if (vs == 2 || vs == 3) {
		// Instanciado (gpu_rn_sombras.vert): fila = V# de lista[2] + ((s10 & 0xffff) + instance_id) * stride; s10 =
		// USER_DATA_GS_2 (si no esta en la DCB: 0, como el gancho de DsNat exigia; VERIFICAR lo dira).
		const uint32_t ostride = (o[1] >> 16u) & 0x3fffu;
		uint32_t       idx     = 0;
		r.s10_asumido          = 1;
		// (12-08f) bdce6da3: v_add_nc_u32 v0, s10, v8 (los 32 bits de s10, sin & 0xffff)
		const uint32_t idx_mask = vs == 3 ? 0xffffffffu : 0xffffu;
		if (ind) { // (la primera instancia de los args: el CP la pone en s10)
			idx           = args[4] & idx_mask;
			r.s10_asumido = 0;
		} else if (s.HasSh(P::SPI_SHADER_USER_DATA_GS_0 + 2u)) {
			idx           = s.sh[P::SPI_SHADER_USER_DATA_GS_0 + 2u] & idx_mask;
			r.s10_asumido = 0;
		}
		if (ostride < (vs == 3 ? 44u : 48u)) return TablaMal(TwStride);
		if (idx >= o[2]) return TablaMal(TwIndice);
		if (ps_clase == PsFundidoInstancia || ps_clase == PsFundidoMasLod || ps_clase == PsFundidoMasLod2C ||
		    ps_clase == PsAlfaInstancia) {
			// (8db9a7 / f792fc4f / bb2e200a / 5595b3bc / 8b353840) el elemento de la instancia en el bufer del V# de
			// (lista del PS)[2]+0x10: +152 != 0 = fundido activo; lo, hi = +128, +132; centro +136..+144; UV: s, o =
			// [3]+0x28 (5595b3bc: +0x2c).
			uint32_t pv[8];
			if (!Lee(ps_l[2] + 0x10, pv, sizeof(pv))) return DPsSinDatos;
			const uint64_t pbase   = pv[0] | uint64_t {pv[1] & 0xffffu} << 32u;
			const uint32_t pstride = (pv[1] >> 16u) & 0x3fffu;
			uint32_t       g       = 0;
			if (pstride < 156u || idx >= pv[2] || !Lee(pbase + uint64_t {idx} * pstride + 152u, &g, 4)) return DPsSinDatos;
			if (g != 0) {
				if (necesita_frag()) return DPsFundido;
				float f[5], uvp[2];
				if (!Lee(pbase + uint64_t {idx} * pstride + 128u, f, sizeof(f)) ||
				    !Lee(ps_l[3] + (ps_clase == PsFundidoMasLod2C ? 0x2cu : 0x28u), uvp, sizeof(uvp)))
					return DPsSinDatos;
				r.frag |= 1u;
				for (int k = 0; k < 5; ++k) r.fp[k] = f[k];
				r.fp[5] = uvp[0], r.fp[6] = uvp[1];
			}
			if (ps_clase == PsFundidoMasLod || ps_clase == PsFundidoMasLod2C) {
				// (bb2e200a / 5595b3bc) ademas, SIN interruptor: ruido (UNORM, <= 1) >= umbral -> descarta, umbral = el dword
				// cam[0x6ac] del elemento de la instancia en el bufer del V# de (lista PS)[2]+0x20 (pv[4..7]). Con umbral > 1
				// seguro que no descarta nada (sin tramado). cam: la vista de la cascada (la fuente de la copia a lista[1]:
				// lo que lee el PS cuando corre; el destino aun tiene la del fotograma anterior).
				uint32_t sel = 0;
				float    umbral = 0.0f;
				const uint64_t b2 = pv[4] | uint64_t {pv[5] & 0xffffu} << 32u;
				const uint32_t st2 = (pv[5] >> 16u) & 0x3fffu;
				if (cam == 0 || !Lee(cam + 0x6ac, &sel, 4) || st2 == 0 || idx >= pv[6] || 4ull * sel + 4u > st2 ||
				    !Lee(b2 + uint64_t {idx} * st2 + 4ull * sel, &umbral, 4))
					return DPsSinDatos;
				g_lod_umbral[umbral > 1.0f ? 0 : umbral == 1.0f ? 1 : 2].fetch_add(1, std::memory_order_relaxed);
				if (!(umbral > 1.0f)) {
					if (necesita_frag()) return DPsFundido;
					// escala = |columna 0 de la instancia| (v_mul; v_mac; v_mac sin fusionar; v_sqrt), filas del bufer del PS
					float c0[3];
					if (!Lee(pbase + uint64_t {idx} * pstride, &c0[0], 4) || !Lee(pbase + uint64_t {idx} * pstride + 16u, &c0[1], 4) ||
					    !Lee(pbase + uint64_t {idx} * pstride + 32u, &c0[2], 4))
						return DPsSinDatos;
					volatile float e = c0[0] * c0[0];
					const float    e1 = c0[1] * c0[1];
					e = e + e1;
					const float e2 = c0[2] * c0[2];
					e = e + e2;
					r.frag |= 2u;
					r.fp[7] = umbral;
					r.fp[8] = std::sqrt(static_cast<float>(e));
				}
			}
		}
		if (ps_clase == PsSoloLod) {
			// (12-08f) 3d2033921df47dc2 / 9697a2ad0e9761be: SOLO el tramado de LOD (el bloque 2 de bb2e200a, sin interruptor
			// ni fundido): filas del V# (lista PS)[2]+0x10 (escala = |columna 0|), umbral = V# [2]+0x20, elemento de la
			// instancia, dword camara[0x6ac]. Umbral > 1: no descarta nada (sin PS).
			uint32_t pv[8];
			if (!Lee(ps_l[2] + 0x10, pv, sizeof(pv))) return DPsSinDatos;
			const uint64_t pbase   = pv[0] | uint64_t {pv[1] & 0xffffu} << 32u;
			const uint32_t pstride = (pv[1] >> 16u) & 0x3fffu;
			const uint64_t b2      = pv[4] | uint64_t {pv[5] & 0xffffu} << 32u;
			const uint32_t st2     = (pv[5] >> 16u) & 0x3fffu;
			uint32_t       sel     = 0;
			float          umbral  = 0.0f;
			if (pstride < 36u || idx >= pv[2] || cam == 0 || !Lee(cam + 0x6ac, &sel, 4) || st2 == 0 || idx >= pv[6] ||
			    4ull * sel + 4u > st2 || !Lee(b2 + uint64_t {idx} * st2 + 4ull * sel, &umbral, 4))
				return DPsSinDatos;
			g_lod_umbral[umbral > 1.0f ? 0 : umbral == 1.0f ? 1 : 2].fetch_add(1, std::memory_order_relaxed);
			if (!(umbral > 1.0f)) {
				if (necesita_frag()) return DPsFundido;
				float c0[3];
				if (!Lee(pbase + uint64_t {idx} * pstride, &c0[0], 4) || !Lee(pbase + uint64_t {idx} * pstride + 16u, &c0[1], 4) ||
				    !Lee(pbase + uint64_t {idx} * pstride + 32u, &c0[2], 4))
					return DPsSinDatos;
				volatile float e  = c0[0] * c0[0];
				const float    e1 = c0[1] * c0[1];
				e                 = e + e1;
				const float e2    = c0[2] * c0[2];
				e                 = e + e2;
				r.frag |= 2u;
				r.fp[7] = umbral;
				r.fp[8] = std::sqrt(static_cast<float>(e));
			}
		}
		if (EsAlfaObjeto(ps_clase) || ps_clase == PsAlfaInstancia) {
			// (b8807462: T# [3]+0x280, umbral [3]+0x54; 66c88302 / df28393c: +0x190 / +0x180, +0x68 / +0x64; 8b353840: T#
			// [3]+0x140, umbral [3]+0x34; S# lista PS[5]+0x170)
			if (necesita_frag()) return DPsFundido;
			const bool   obj_ps = EsAlfaObjeto(ps_clase);
			const PsOffs po     = OffsDePs(ps_clase);
			float        umbral = 0.0f;
			if (!Lee(ps_l[3] + (obj_ps ? po.tex : 0x140u), r.ta, sizeof(r.ta)) || !Lee(ps_l[3] + (obj_ps ? po.umbral : 0x34u), &umbral, 4) ||
			    !Lee(ps_l[5] + 0x170, r.sa, sizeof(r.sa)))
				return DPsSinDatos;
			r.frag |= 4u;
			if (ps_clase == PsAlfaSolo40Gt) r.frag |= 8u; // (ead6f248: v_cmp_gt, estricto)
			r.fp[9] = umbral;
		}
		obase += uint64_t {idx} * ostride;
		if (vs == 3) {
			// (12-08f) cuaternion: +0 posicion (3 float), +16 / +32 tres half en los bits bajos de cada dword -> float exacto.
			// r0 = posicion, r1 = cuaternion, r2 = escala; push[12] = 1 (modo cuaternion de gpu_rn_sombras*.vert).
			uint32_t raw[11];
			if (!Lee(obase, raw, sizeof(raw))) return TablaMal(TwFilas);
			std::memcpy(&obj[0], &raw[0], 12);
			for (uint32_t k = 0; k < 3; ++k) obj[4 + k] = HalfAFloat(raw[4 + k]), obj[8 + k] = HalfAFloat(raw[8 + k]);
			obj[3] = obj[7] = obj[11] = 0.0f;
		} else if (!Lee(obase, obj, sizeof(obj))) return TablaMal(TwFilas);
	} else {
		if (ps_clase != PsNulo) return DPsSinDatos; // (con el VS de 121 dwords solo sin PS)
		if (!Lee(obase, obj, sizeof(obj)) || !Lee(l[3] + 0x14, r.t3, sizeof(r.t3))) return TablaMal(TwObj);
		r.t3_addr = l[3] + 0x14;
	}
	r.obj_addr = vs == 3 ? 0 : obase; // (12-08f: las filas del cuaternion no son las 12 floats: no se releen en crudo)
	if (cam == 0) return DSinCamara;
	if (r.frag != 0) {
		// El ruido (T# camara+0xa00: fuera de lo que copia 0xa00eb0, lo escribe la CPU: se lee del destino) y su S#; la UV.
		uint32_t uvv[4];
		if (!Lee(ps_l[1] + 0xa00, r.tn, sizeof(r.tn)) || !Lee(ps_l[5] + 0xb0, r.sn, sizeof(r.sn)) || !Lee(l[0] + 0x40, uvv, sizeof(uvv)))
			return DPsSinDatos;
		if ((r.frag & 4u) == 0) std::memcpy(r.ta, r.tn, sizeof(r.ta)), std::memcpy(r.sa, r.sn, sizeof(r.sa));
		r.uvbase    = uvv[0] | uint64_t {uvv[1] & 0xffffu} << 32u;
		r.uvstride  = (uvv[1] >> 16u) & 0x3fffu;
		r.uvrecords = uvv[2];
		r.uvword3   = uvv[3];
		uint32_t bits = r.frag;
		std::memcpy(&r.fp[10], &bits, 4);
		g_frag[r.frag & 7u].fetch_add(1, std::memory_order_relaxed);
	}
	r.vbase    = v[0] | uint64_t {v[1] & 0xffffu} << 32u;
	r.vstride  = (v[1] >> 16u) & 0x3fffu;
	r.vrecords = v[2];
	r.vword3   = v[3];
	r.index32  = s.index32 > 0 ? 1u : 0u;
	r.istart   = ind ? args[2] : packet[2]; // (AgcDcbDrawIndexOffset: [1] tamano max, [2] inicio, [3] cuenta)
	r.icount   = ind ? args[0] : packet[3];
	r.isize    = s.isize_set ? s.isize : 0u;
	if (ind) g_ind_why[4].fetch_add(1, std::memory_order_relaxed);
	r.ibase    = s.idx;
	r.cam_src  = cam;
	r.cam_dst  = l[1];
	if (vs == 2 || vs == 3) {
		r.vs = 1;
		std::memcpy(r.obj, obj, sizeof(r.obj)); // filas r0 (+0), r1 (+16), r2 (+32)
		std::memset(r.t3, 0, sizeof(r.t3));
		if (vs == 3) {
			const uint32_t modo = 1u; // (pad.x = 1: cuaternion)
			std::memcpy(&r.t3[0], &modo, 4);
		}
		return DOk;
	}
	r.vs = 0;
	std::memcpy(r.obj, obj, 8 * sizeof(float));      // s24..s31
	std::memcpy(r.obj + 8, obj + 8, 4 * sizeof(float)); // s48..s51 (@0x20)
	return DOk;
}

// (12-07e) Los registros que lee Describe (instantanea por draw en Rec::snap).
inline constexpr uint32_t kSnapRegs[9] {P::SPI_SHADER_PGM_LO_ES, P::SPI_SHADER_PGM_HI_ES, P::SPI_SHADER_PGM_LO_PS, P::SPI_SHADER_PGM_HI_PS,
                                        P::SPI_SHADER_USER_DATA_GS_0, P::SPI_SHADER_USER_DATA_GS_0 + 1u, P::SPI_SHADER_USER_DATA_GS_0 + 2u,
                                        P::SPI_SHADER_USER_DATA_PS_0, P::SPI_SHADER_USER_DATA_PS_0 + 1u};
// (12-07e, hilo del juego, al cerrar el ambito) Vuelve a describir un draw con sus registros de entonces pero leyendo la
// memoria del juego AHORA: el juego escribe parte de lo que el draw lee (filas de la instancia, interruptores de fundido,
// umbrales de LOD) despues de emitir el paquete (log 20261207-064456-282: c1 24979 de 54139 draws con filas distintas
// al cerrar). Devuelve el Desc; `nuevo` solo vale con DOk.
[[nodiscard]] inline Desc Redescribir(uint32_t pass, const uint32_t* packet, const Rec& viejo, uint64_t cam_src, uint64_t cam_dst,
                                      Rec& nuevo) {
	thread_local Cap* scratch = new Cap;
	Cap& c = *scratch;
	c.pass = pass;
	c.s.Reset();
	for (uint32_t i = 0; i < 9; ++i)
		if ((viejo.snap_mask >> i & 1u) != 0) c.s.SetSh(kSnapRegs[i], viejo.snap[i]);
	c.s.idx = viejo.ibase, c.s.idx_set = true, c.s.index32 = viejo.snap_i32;
	if (viejo.ind != 0) c.s.args = viejo.args_addr - packet[1], c.s.args_set = true, c.s.isize = viejo.isize, c.s.isize_set = true;
	if (cam_src != 0) c.s.copy_src[0] = cam_src, c.s.copy_dst[0] = cam_dst, c.s.copy_bytes[0] = 0x720u, c.s.ncopies = 1;
	nuevo.~Rec();
	new (&nuevo) Rec {}; // (Rec lleva un atomico: no se asigna)
	const uint32_t len = ((packet[0] >> 16u) & 0x3fffu) + 2u;
	return Describe(c, packet, len, nuevo);
}

inline void Emit(Cap& c, const uint32_t* packet, uint32_t len) {
	Rec* const t = Table();
	if (t == nullptr) return;
	const Shadow& s   = c.s;
	Rec&          r   = t[Slot(reinterpret_cast<uint64_t>(packet))];
	const uint32_t g0 = r.gen.load(std::memory_order_relaxed);
	r.gen.store(g0 | 1u, std::memory_order_relaxed);
	std::atomic_thread_fence(std::memory_order_release);
	r.key.store(0, std::memory_order_relaxed);
	r.pass = c.pass;
	std::memset(r.dw, 0, sizeof(r.dw));
	std::memcpy(r.dw, packet, 4ull * std::min<uint32_t>(len, 6u));
	uint32_t set = 0;
	const auto both_sh = [&](uint32_t lo, uint32_t hi, Field f, uint64_t& out) {
		if (s.HasSh(lo) && s.HasSh(hi)) {
			out = Shadow::Addr(s.sh[lo], s.sh[hi]);
			set |= 1u << f;
		}
	};
	both_sh(P::SPI_SHADER_PGM_LO_ES, P::SPI_SHADER_PGM_HI_ES, FEs, r.es);
	both_sh(P::SPI_SHADER_PGM_LO_GS, P::SPI_SHADER_PGM_HI_GS, FGs, r.gs);
	both_sh(P::SPI_SHADER_PGM_LO_PS, P::SPI_SHADER_PGM_HI_PS, FPs, r.ps);
	if (s.HasCx(P::DB_Z_WRITE_BASE) && s.HasCx(P::DB_Z_WRITE_BASE_HI)) {
		r.z = Shadow::Addr(s.cx[P::DB_Z_WRITE_BASE], s.cx[P::DB_Z_WRITE_BASE_HI]);
		set |= 1u << FZ;
	}
	if (s.HasCx(P::CB_COLOR0_BASE) && s.HasCx(P::CB_COLOR0_BASE_EXT)) {
		r.rt0 = Shadow::Addr(s.cx[P::CB_COLOR0_BASE], s.cx[P::CB_COLOR0_BASE_EXT]);
		set |= 1u << FRt0;
	}
	if (s.idx_set) {
		r.idx = s.idx;
		set |= 1u << FIdx;
	}
	if (s.args_set) {
		r.args = s.args;
		set |= 1u << FArgs;
	}
	r.ud_gs_set = r.ud_ps_set = 0;
	for (uint32_t i = 0; i < 32; ++i) {
		if (s.HasSh(P::SPI_SHADER_USER_DATA_GS_0 + i)) {
			r.ud_gs[i] = s.sh[P::SPI_SHADER_USER_DATA_GS_0 + i];
			r.ud_gs_set |= 1u << i;
		}
		if (s.HasSh(P::SPI_SHADER_USER_DATA_PS_0 + i)) {
			r.ud_ps[i] = s.sh[P::SPI_SHADER_USER_DATA_PS_0 + i];
			r.ud_ps_set |= 1u << i;
		}
	}
	if (r.ud_gs_set != 0) set |= 1u << FUdGs;
	if (r.ud_ps_set != 0) set |= 1u << FUdPs;
	r.set  = set;
	r.es_src = s.es_src, r.ps_src = s.ps_src, r.es_kind = s.es_kind, r.ps_kind = s.ps_kind;
	r.ud_gs0_src = s.ud_gs0_src, r.ud_ps0_src = s.ud_ps0_src;
	r.ras_ok = 0;
	for (uint32_t i = 0; i < 7; ++i) r.ras_src[i] = s.ras_src[i], r.ras_kind[i] = s.ras_kind[i]; // (sombras26)
	if (s.HasCx(P::PA_SU_SC_MODE_CNTL)) r.ras_ok |= 1u, r.ras_modo = s.cx[P::PA_SU_SC_MODE_CNTL];
	{
		bool todos = true;
		r.ras_pof_mask = 0;
		for (uint32_t i = 0; i < 6; ++i) {
			const bool h = s.HasCx(P::PA_SU_POLY_OFFSET_DB_FMT_CNTL + i);
			todos = todos && h;
			if (h) r.ras_pof[i] = s.cx[P::PA_SU_POLY_OFFSET_DB_FMT_CNTL + i], r.ras_pof_mask |= 1u << i;
		}
		if (todos) {
			r.ras_ok |= 2u;
			for (uint32_t i = 0; i < 6; ++i) r.ras_pof[i] = s.cx[P::PA_SU_POLY_OFFSET_DB_FMT_CNTL + i];
		}
	}
	{ // (12-07e) instantanea para Redescribir
		r.snap_mask = 0;
		for (uint32_t i = 0; i < 9; ++i)
			if (s.HasSh(kSnapRegs[i])) r.snap[i] = s.sh[kSnapRegs[i]], r.snap_mask |= 1u << i;
		r.snap_i32 = s.index32;
	}
	// (12-08c, log 20261208-062049-166: 1,8 M indirectos descritos y 0 sustituidos) Solo se describe lo que rn-sombras va
	// a usar: captura de sombras con su instancia preparandose (no apagada, antes del corte).
	r.vs2 = 0, r.vs2_motivo = 0; // (sombras16: el registro se reutiliza; sin Describe no es VS2)
	if (c.pass < MaxPasses && g_pass_shadow[c.pass] && c.sombras && RnSombras::Prepara(static_cast<uint32_t>(&c - g_caps))) {
		const uint64_t td = __rdtsc();
		r.desc            = Describe(c, packet, len, r);
		Add(c.pass, CCicDescribe, __rdtsc() - td);
	} else {
		r.desc = DNada;
	}
	if (r.desc != DNada) {
		AddDesc(c.pass, r.desc);
		if (r.desc == DOk) Add(c.pass, CDescritos);
	}
	if (c.sombras) RnSombras::OnDraw(static_cast<uint32_t>(&c - g_caps), r, packet); // (F2b: a la lista de Vulkan del pase)
	if (g_cap_f3[&c - g_caps]) RnPrepaso::OnDraw(static_cast<uint32_t>(&c - g_caps), s, packet, len); // (F3a/F3b)
	if (g_cap_esc[&c - g_caps]) RnEscena::OnDraw(static_cast<uint32_t>(&c - g_caps), s, packet, len); // (ESCENA NATIVA)
	std::atomic_thread_fence(std::memory_order_release);
	r.key.store(reinterpret_cast<uint64_t>(packet), std::memory_order_relaxed);
	r.gen.store((g0 | 1u) + 1u, std::memory_order_release);
	// (F3, rn-depth-gbuffer.h) el estado de color/mezcla/MRT/viewport/depth-stencil del draw, en la tabla paralela RnF3
	// (mismo hueco y misma clave); lo verifica RnF3::Verify en el hilo de render.
	RnF3::Capture(s, c.pass, Slot(reinterpret_cast<uint64_t>(packet)), 1u << TableBits, packet);
	Add(c.pass, CDraws);
}

// (ESCENA NATIVA, 12-08c) Lectura de un bloque de registros indirecto desde el hilo del juego cuando Lee no puede (memoria
// sin backing de la GPU: la pila / el monton del juego): copia directa protegida (el propio hilo del juego lo escribio).
[[nodiscard]] inline bool LeeJuego(uint64_t addr, void* out, uint64_t n) {
	if (Lee(addr, out, n)) return true;
	if (addr < 0x10000 || addr >= (uint64_t {1} << 47u) || n == 0 || Libs::Graphics::GuestGpu::IsTranslatingThread()) return false;
	return Common::GuardedCopy(out, reinterpret_cast<const void*>(addr), n) == 0;
}

// Un bloque de registros (offset, valor) de la memoria del juego (SET_*_REG_INDIRECT). `juego` (escena nativa): si Lee no
// puede, copia directa protegida desde el hilo del juego (LeeJuego).
template <class F>
inline bool Pairs(const uint32_t* p, F&& set, bool juego = false) { // (lectura por Lee: copia del backing, sin fallos de pagina)
	const uint64_t addr = (uint64_t {p[1]} & 0xfffffffcu) | (uint64_t {p[2]} << 32u);
	const uint32_t num  = p[4] & 0x3fffu;
	if (num == 0) return true;
	if (addr == 0 || addr < 0x10000) return false;
	uint32_t buf[2 * 256];
	for (uint32_t i0 = 0; i0 < num; i0 += 256) {
		const uint32_t n = std::min<uint32_t>(256u, num - i0);
		if (!(juego ? LeeJuego(addr + 8ull * i0, buf, 8ull * n) : Lee(addr + 8ull * i0, buf, 8ull * n))) return false;
		for (uint32_t i = 0; i < n; ++i) {
			const uint32_t raw = buf[2u * i];
			if (raw == 0xffffffffu) continue;
			set(raw & ~0x70000000u, buf[2u * i + 1u]);
		}
	}
	return true;
}

// (F6, native/rn/rn-compute.h, incluido al final) un dispatch del pase a la lista nativa.
inline void EmitDispatch(Cap& c, const uint32_t* packet, uint32_t len);

// Como Pairs, con el puntero a cada valor (diagnostico de la fuente de los registros de programa).
template <class F>
inline bool PairsP(const uint32_t* p, F&& set, bool juego = false) { // como Pairs, con el puntero de cada valor en la memoria del juego
	const uint64_t addr = (uint64_t {p[1]} & 0xfffffffcu) | (uint64_t {p[2]} << 32u);
	const uint32_t num  = p[4] & 0x3fffu;
	if (num == 0) return true;
	if (addr == 0 || addr < 0x10000) return false;
	uint32_t buf[2 * 256];
	for (uint32_t i0 = 0; i0 < num; i0 += 256) {
		const uint32_t n = std::min<uint32_t>(256u, num - i0);
		if (!(juego ? LeeJuego(addr + 8ull * i0, buf, 8ull * n) : Lee(addr + 8ull * i0, buf, 8ull * n))) return false;
		for (uint32_t i = 0; i < n; ++i) {
			const uint32_t raw = buf[2u * i];
			if (raw == 0xffffffffu) continue;
			set(raw & ~0x70000000u, buf[2u * i + 1u], reinterpret_cast<const uint32_t*>(addr) + 2u * (i0 + i) + 1u);
		}
	}
	return true;
}

// (12-03) La copia lineal del juego (0x912e60: cs_memset32, dst[i] = src[i % periodo]) que 0xa00eb0 -> 0x9131c0 usa
// para copiar la vista de la cascada al bufer de camara: un DISPATCH_DIRECT con 12 user data de computo = V# origen,
// V# destino, V# parametros {cuenta, periodo} (las mismas comprobaciones que DemonsSouls::LinearCopyOf). Se apunta como
// una copia (origen, destino, bytes) igual que un DMA_DATA.
inline void CopiaLineal(Cap& c, const uint32_t* /*b*/, uint32_t len) {
	Shadow& s = c.s;
	if (len < 5u) return;
	uint32_t ud[12];
	for (uint32_t i = 0; i < 12; ++i) {
		if (!s.HasSh(P::COMPUTE_USER_DATA_0 + i)) return;
		ud[i] = s.sh[P::COMPUTE_USER_DATA_0 + i];
	}
	if (ud[3] != 0x00014004u || ud[7] != 0x00014004u || (ud[1] & 0xffff0000u) != 0x00040000u ||
	    (ud[5] & 0xffff0000u) != 0x00040000u || ud[11] != 0x0004dfacu || (ud[9] & 0xffff0000u) != 0x00100000u)
		return;
	const uint64_t src = ud[0] | uint64_t {ud[1] & 0xffffu} << 32u, dst = ud[4] | uint64_t {ud[5] & 0xffffu} << 32u;
	const uint64_t par = ud[8] | uint64_t {ud[9] & 0xffffu} << 32u;
	uint32_t       cp[2] {};
	if (src == 0 || dst == 0 || !Lee(par, cp, sizeof(cp)) || cp[0] == 0 ||
	    cp[1] < cp[0])
		return;
	const uint32_t k = s.ncopies % Shadow::Copies;
	s.copy_src[k]    = src;
	s.copy_dst[k]    = dst;
	s.copy_bytes[k]  = cp[0] * 4u;
	++s.ncopies;
	g_copias_lineales.fetch_add(1, std::memory_order_relaxed);
}

// (ESCENA NATIVA, 12-08b) Un paquete entre los draws del GBuffer que su lista no reproduce. Antes: ++esc_bloq y el pase
// ENTERO fuera ("bloqueo" en todos los pases, log 20261208-093731: 14 desconocidos por ambito, 0x37/0x3c/0x46 del XPR).
// Ahora el pase se CORTA ahi (RnEscena::OnCorte): el tramo de delante y el de detras son listas aparte y el paquete lo hace
// el emulador en su sitio entre las dos. `terminal`: cambia estado que la sombra no sigue (nada mas del ambito sustituible).
inline void EscCorte(Cap& c, const uint32_t* b, uint32_t len, RnEscena::Motivo m, bool terminal) {
	++c.esc_bloq;
	const auto i = static_cast<uint32_t>(&c - g_caps);
	if (g_cap_esc[i]) RnEscena::OnCorte(i, b, b + len, m, terminal);
}
// (ESCENA NATIVA, 12-08c) R_CONTEXT_STATE (Clear / Push / Pop / PushClear) y R_DISPATCH_RESET aplicados a la sombra como
// los aplica el emulador: estado puro, sin efecto de orden con los draws => ni corte ni terminal (el emulador lo hace en su
// sitio al recorrer el tramo; las recetas ya llevan el estado de cada draw). false: no se puede seguir (Pop sin Push en el
// ambito, Push con uno guardado, operacion desconocida) => terminal.
[[nodiscard]] inline bool EscContexto(Cap& c, uint32_t op) {
	Shadow&    s     = c.s;
	const auto clear = [&] {
		std::memset(s.cx_set, 0, sizeof(s.cx_set));
		s.cx_firma = RnEscena::Mezcla(s.cx_firma, 0xc1ea2u);
		++s.cx_ver;
	};
	const auto push = [&] {
		std::memcpy(c.esc_pila.cx, s.cx, sizeof(s.cx));
		std::memcpy(c.esc_pila.set, s.cx_set, sizeof(s.cx_set));
		c.esc_pila.firma = s.cx_firma;
		c.esc_pila_llena = true;
	};
	switch (op) {
		case 0: clear(); return true;
		case 1:
			if (c.esc_pila_llena) return false;
			push();
			return true;
		case 2:
			if (!c.esc_pila_llena) return false;
			std::memcpy(s.cx, c.esc_pila.cx, sizeof(s.cx));
			std::memcpy(s.cx_set, c.esc_pila.set, sizeof(s.cx_set));
			s.cx_firma       = c.esc_pila.firma;
			c.esc_pila_llena = false;
			++s.cx_ver;
			return true;
		case 3:
			if (c.esc_pila_llena) return false;
			push();
			clear();
			return true;
		default: return false;
	}
}
// (ESCENA NATIVA, 12-08c) Por que no se leyo un SET_*_REG_INDIRECT: 0 forma (len != 5), 1 direccion 0 / baja (sin parchear),
// 2 lectura (ni Lee ni copia directa).
inline void EscIndMotivo(const Cap& c, const uint32_t* b, uint32_t len) {
	if (!g_cap_esc[&c - g_caps]) return;
	const uint64_t addr = len >= 3u ? ((uint64_t {b[1]} & 0xfffffffcu) | (uint64_t {b[2]} << 32u)) : 0;
	RnEscena::g_ind[len != 5u ? 0 : addr < 0x10000 ? 1 : 2].fetch_add(1, std::memory_order_relaxed);
}
// (ESCENA NATIVA) Un paquete desconocido para la sombra: cortar (sin cambio de registros: memoria, esperas, eventos) o
// terminal (lo demas). El emulador (CpOpWriteData) escribe TODO WRITE_DATA en memoria del juego: no toca registros.
[[nodiscard]] inline bool EscCorteDesconocido(uint32_t op, RnEscena::Motivo* m) {
	switch (op) {
		case P::IT_WAIT_REG_MEM:
		case P::IT_WAIT_REG_MEM_64: *m = RnEscena::MEspera; return true;
		case P::IT_WRITE_DATA: *m = RnEscena::MEscritura; return true;
		case P::IT_EVENT_WRITE:
		case P::IT_EVENT_WRITE_EOP:
		case P::IT_EVENT_WRITE_EOS:
		case P::IT_RELEASE_MEM:
		case P::IT_ACQUIRE_MEM:
		case P::IT_PFP_SYNC_ME: *m = RnEscena::MEvento; return true;
		default: *m = RnEscena::MOtro; return false;
	}
}

// Lee [b, e) con el estado de la captura.
inline void ScanRange(Cap& c, const uint32_t* b, const uint32_t* e) {
	Shadow& s = c.s;
	while (b < e) {
		const uint32_t h = *b;
		if (h == 0x80000000u) { // (relleno de una palabra)
			++b;
			continue;
		}
		if ((h >> 30u) != 3u) {
			Add(c.pass, CRotos), ++c.raros;
			return;
		}
		const uint32_t len = ((h >> 16u) & 0x3fffu) + 2u;
		if (len > static_cast<uint64_t>(e - b)) {
			Add(c.pass, CRotos), ++c.raros;
			return;
		}
		const uint32_t op = (h >> 8u) & 0xffu;
		switch (op) {
			case P::IT_NOP: {
				const uint32_t r = (h >> 2u) & (P::R_NUM - 1u);
				if (r != P::R_ZERO) Add(c.pass, CPasos), c.tras_raro = b + len; // (RELEASE_MEM / ACQUIRE_MEM / ... del Agc: pasos)
				// (ESCENA NATIVA) Las etiquetas, barreras de cache y marcas del perfilador pueden ir despues de los draws del
				// pase; lo demas (escrituras del CP, DMA, estado de contexto, flip...) no.
				if (r != P::R_ZERO && r != P::R_RELEASE_MEM && r != P::R_ACQUIRE_MEM && r != P::R_PUSH_MARKER && r != P::R_POP_MARKER) {
					const auto ci = static_cast<uint32_t>(&c - g_caps);
					if (r == P::R_WRITE_DATA || r == P::R_DMA_DATA) { // (memoria: se corta)
						EscCorte(c, b, len, RnEscena::MEscritura, false);
					} else if (g_cap_esc[ci] && ((r == P::R_CONTEXT_STATE && len >= 2u && EscContexto(c, b[1])) ||
					                             r == P::R_DISPATCH_RESET)) {
						// (12-08c, log 20261208-095908-717: 2 por ambito, eran terminales) estado puro, en la sombra como
						// en el emulador: ni corte ni terminal (CpOpDispatchReset = CommandProcessor::Reset: todo a cero)
						if (r == P::R_DISPATCH_RESET) {
							const uint64_t f = RnEscena::Mezcla(s.cx_firma, 0xd15ull);
							s.Reset();
							s.cx_firma = f;
						}
						RnEscena::g_mot[RnEscena::MNopHle].fetch_add(1, std::memory_order_relaxed);
					} else { // (flip, PSSR, Pop sin Push en el ambito...: terminal)
						EscCorte(c, b, len, RnEscena::MOtro, true);
					}
				}
				break;
			}
			case P::IT_SET_SH_REG:
				if (len >= 3u)
					for (uint32_t i = 0; i < len - 2u; ++i) s.SetShFrom((b[1] & ~0x70000000u) + i, b[2u + i], b + 2u + i, 1u);
				break;
			case P::IT_SET_CONTEXT_REG:
				if (len >= 3u)
					for (uint32_t i = 0; i < len - 2u; ++i) {
						s.SetCx((b[1] & ~0x70000000u) + i, b[2u + i]);
						s.NotaRas((b[1] & ~0x70000000u) + i, b + 2u + i, 1u);
					}
				break;
			case P::IT_SET_SH_REG_INDIRECT: {
				const uint64_t tp = __rdtsc();
				if (len != 5u || !PairsP(b, [&](uint32_t r, uint32_t v, const uint32_t* src) { s.SetShFrom(r, v, src, 2u); }, g_cap_esc[&c - g_caps]))
					Add(c.pass, CDesconocidos), c.tras_raro = b + len, EscCorte(c, b, len, RnEscena::MIndirecto, true), EscIndMotivo(c, b, len);
				Add(c.pass, CCicPairs, __rdtsc() - tp);
				break;
			}
			case P::IT_SET_CONTEXT_REG_INDIRECT: {
				const uint64_t tp = __rdtsc();
				if (len != 5u || !PairsP(b, [&](uint32_t r, uint32_t v, const uint32_t* src) { s.SetCx(r, v), s.NotaRas(r, src, 2u); }, g_cap_esc[&c - g_caps]))
					Add(c.pass, CDesconocidos), c.tras_raro = b + len, EscCorte(c, b, len, RnEscena::MIndirecto, true), EscIndMotivo(c, b, len);
				Add(c.pass, CCicPairs, __rdtsc() - tp);
				break;
			}
			case P::IT_INDEX_BASE:
				if (len >= 3u) {
					s.idx     = b[1] | uint64_t {b[2]} << 32u;
					s.idx_set = true;
				}
				break;
			case P::IT_SET_BASE:
				if (len == 4u && (b[1] & 0xfu) == 1u && ((h >> 1u) & 3u) == 0u) {
					s.args     = (b[2] & ~0x7ull) | (uint64_t {b[3] & 0xffffu} << 32u);
					s.args_set = true;
				} else if (len == 4u && (b[1] & 0xfu) == 1u && ((h >> 1u) & 3u) == 1u) { // (F6: base de compute)
					s.dargs     = (b[2] & ~0x7ull) | (uint64_t {b[3] & 0xffffu} << 32u);
					s.dargs_set = true;
				}
				break;
			case P::IT_SET_UCONFIG_REG_INDEX:
				if (len == 3u && (b[1] & 0xffffu) == 0x243u) s.index32 = (b[2] & 3u) == 1u ? 1 : 0; // (VGT_INDEX_TYPE)
				if (len >= 3u)
					for (uint32_t i = 0; i < len - 2u; ++i) s.SetUc((b[1] & 0xffffu) + i, b[2u + i]); // (ESCENA NATIVA)
				break;
			case P::IT_SET_UCONFIG_REG:
				if (len >= 3u)
					for (uint32_t i = 0; i < len - 2u; ++i) s.SetUc((b[1] & 0xffffu) + i, b[2u + i]); // (ESCENA NATIVA)
				break;
			case P::IT_SET_UCONFIG_REG_INDIRECT:
				if (len != 5u || !Pairs(b, [&](uint32_t r, uint32_t v) { s.SetUc(r & 0xffffu, v); }, g_cap_esc[&c - g_caps]))
					EscCorte(c, b, len, RnEscena::MIndirecto, true), EscIndMotivo(c, b, len); // (ESCENA NATIVA)
				break;
			case P::IT_INDEX_TYPE: // (ESCENA NATIVA: como CommandProcessor::SetIndexType)
				if (len >= 2u) {
					s.itype   = static_cast<int32_t>(b[1] & 3u);
					s.index32 = (b[1] & 3u) == 1u ? 1 : 0;
					++s.uc_ver;
				}
				break;
			case P::IT_INDEX_BUFFER_SIZE:
				if (len >= 2u) s.isize = b[1], s.isize_set = true;
				break;
			case P::IT_NUM_INSTANCES:
				if (len >= 2u) s.ninst = b[1], s.ninst_set = true;
				break;
			case P::IT_DMA_DATA:
				// (AgcDcbDmaData: src/dst de memoria = modo 0; la cuenta en los 26 bits bajos de la ultima palabra)
				if (len == 7u && ((b[1] >> 29u) & 3u) == 0u && ((b[1] >> 20u) & 3u) == 0u) {
					const uint32_t k   = s.ncopies % Shadow::Copies;
					s.copy_src[k]      = b[2] | uint64_t {b[3]} << 32u;
					s.copy_dst[k]      = b[4] | uint64_t {b[5]} << 32u;
					s.copy_bytes[k]    = b[6] & 0x03ffffffu;
					++s.ncopies;
					c.tras_raro = b + len; // (F2b: una copia de la DCB no la reproduce la lista)
					EscCorte(c, b, len, RnEscena::MDma, false); // (ESCENA NATIVA: memoria a memoria, en su sitio)
				} else {
					Add(c.pass, CPasos), c.tras_raro = b + len;
					EscCorte(c, b, len, RnEscena::MDma, true); // (ESCENA NATIVA: otro destino / origen)
				}
				break;
			case P::IT_DISPATCH_DIRECT:
				CopiaLineal(c, b, len); // (la copia de la vista de la cascada a la camara: dispatch de cs_memset32)
				[[fallthrough]];
			case P::IT_DISPATCH_INDIRECT:
				Add(c.pass, CDispatches), c.tras_raro = b + len;
				EscCorte(c, b, len, RnEscena::MDispatch, false); // (ESCENA NATIVA: un dispatch entre los draws, en su sitio)
				EmitDispatch(c, b, len); // (F6: a la lista, VERIFICAR en el hilo de render)
				break;
			default:
				if (IsDrawOp(op)) {
					Emit(c, b, len);
				} else {
					Add(c.pass, CDesconocidos), c.tras_raro = b + len;
					RnEscena::Motivo m  = RnEscena::MOtro;
					const bool       ct = EscCorteDesconocido(op, &m);
					EscCorte(c, b, len, m, !ct); // (ESCENA NATIVA)
					g_unknown_op[op].fetch_add(1, std::memory_order_relaxed);
				}
				break;
		}
		b += len;
	}
}

inline void ScanTo(Cap& c, const uint32_t* end) {
	const uint64_t t0 = __rdtsc();
	for (uint32_t i = 0; i < c.nranges; ++i) ScanRange(c, c.ranges[i][0], c.ranges[i][1]);
	c.nranges = 0;
	if (c.scan != nullptr && end >= c.scan) ScanRange(c, c.scan, end);
	c.scan = end;
	Add(c.pass, CCiclos, __rdtsc() - t0);
}

// ---- ganchos del Agc del emulador (hilos del juego) ----
inline thread_local bool t_draw = false;
inline void MarkDraw() {
	if (g_open.load(std::memory_order_relaxed) != 0) t_draw = true;
}
[[nodiscard]] inline bool TakeDraw() {
	const bool d = t_draw;
	t_draw       = false;
	return d;
}
// CommandBuffer::AllocateDW: `before` = cursor antes de pedir sitio, `ptr` = donde va el paquete nuevo.
inline void OnAlloc(const void* buf, const uint32_t* before, const uint32_t* ptr, bool draw) {
	Cap* c = Find(buf);
	if (c == nullptr) return;
	if (draw && __rdtsc() - c->opened_tsc > StaleTsc) {
		Add(c->pass, CCaducadas);
		if (c->sombras) RnSombras::OnAbort(static_cast<uint32_t>(c - g_caps));
		if (g_cap_f3[c - g_caps]) RnPrepaso::OnAbort(static_cast<uint32_t>(c - g_caps));
		if (g_cap_esc[c - g_caps]) RnEscena::OnAbort(static_cast<uint32_t>(c - g_caps));
		Close(c);
		return;
	}
	if (ptr != before) { // (la DCB crecio: otro bloque; el trozo anterior se lee en el draw siguiente)
		if (c->scan != nullptr && before > c->scan) {
			if (c->nranges < MaxRanges) {
				c->ranges[c->nranges][0] = c->scan;
				c->ranges[c->nranges][1] = before;
				++c->nranges;
				Add(c->pass, CTrozos), ++c->raros;
			} else {
				Add(c->pass, CTrozosPerdidos), ++c->raros;
			}
		}
		c->scan = ptr;
	}
	if (draw) ScanTo(*c, ptr);
}
// AgcCbReleaseMem (ya escrito en `cmd`, 8 palabras): ambitos del perfilador.
// (sombras27, log 20261209-030929-226: [rn-sombras-ras] c2 "pendiente distinta" 1.044.861 draws, TODOS en los registros
// HEREDADOS -escala delante- y 0 en los propios) Los PA_SU_POLY_OFFSET_* / PA_SU_SC_MODE_CNTL que el ambito no pone los puso
// el juego ANTES del ambito en la misma DCB. La base que se usaba era el estado publicado por el primer draw del emulador
// que pasa por renderDraw tras el punto de inicio (g_dyn_primero): en c2 casi ningun draw pasa por ahi (733 de millones:
// van por las tablas) y ese "primero" podia ser de otra cascada (g_dyn_target sigue puesto tras el tramo sustituido / el
// fin sin comparar): c2 heredaba la pendiente -2 de c3 en vez de su -7,5. Ahora: se lee la DCB desde su principio
// (CommandBuffer::bottom, Agc escribe hacia arriba) hasta el ambito, con la misma semantica que el emulador
// (SET_CONTEXT_REG, SET_CONTEXT_REG_INDIRECT, R_CONTEXT_STATE Clear/Push/Pop/PushClear, CLEAR_STATE: valores por defecto
// de HW::Context). Lo que la DCB no pone antes del ambito sigue saliendo de la base publicada.
inline void PreEscanear(Cap& c, const void* buf, const uint32_t* cmd) {
	c.pre_mask = 0, c.pre_estado = 0;
	if (buf == nullptr || cmd == nullptr) return;
	const uint64_t t0 = __rdtsc();
	const uint32_t* b = *reinterpret_cast<const uint32_t* const*>(buf); // (CommandBuffer::bottom)
	if (b == nullptr || b > cmd || cmd - b > (64ll << 20)) return;
	constexpr uint32_t kDef[7] {0x1e9u, 0, 0, 0, 0, 0, 0}; // (HW::PolyOffset / HW::ModeControl por defecto: neg -23, float)
	// (sin picos) Las cascadas siguientes de la misma DCB siguen donde se quedo la anterior: la DCB se lee una vez.
	struct Memo {
		const void*     buf = nullptr;
		const uint32_t* bottom = nullptr;
		const uint32_t* pos = nullptr;
		uint32_t        v[7] {}, m = 0, gv[7] {}, gm = 0;
		bool            guardado = false, roto = false;
		uint64_t        tsc = 0;
	};
	thread_local Memo memo;
	// (la misma DCB en el mismo fotograma: menos de ~5 ms desde la cascada anterior; si no, desde el principio)
	if (memo.buf != buf || memo.bottom != b || memo.pos == nullptr || memo.pos > cmd || memo.roto || t0 - memo.tsc > 15000000ull)
		memo = Memo {buf, b, b};
	memo.tsc = t0;
	uint32_t(&v)[7] = memo.v;
	uint32_t(&gv)[7] = memo.gv;
	uint32_t& m = memo.m;
	uint32_t& gm = memo.gm;
	bool&     guardado = memo.guardado;
	bool&     roto = memo.roto;
	b = memo.pos;
	const auto pon = [&](uint32_t r, uint32_t x) {
		const uint32_t i = r >= P::PA_SU_POLY_OFFSET_DB_FMT_CNTL && r <= P::PA_SU_POLY_OFFSET_DB_FMT_CNTL + 5u ? r - P::PA_SU_POLY_OFFSET_DB_FMT_CNTL
		                   : r == P::PA_SU_SC_MODE_CNTL                                                    ? 6u
		                                                                                                   : 7u;
		if (i < 7u) v[i] = x, m |= 1u << i;
	};
	const auto limpia = [&] {
		for (uint32_t i = 0; i < 7; ++i) v[i] = kDef[i];
		m = 0x7fu;
	};
	while (b < cmd) {
		const uint32_t h = *b;
		if (h == 0x80000000u) {
			++b;
			continue;
		}
		if ((h >> 30u) != 3u) {
			roto = true;
			break;
		}
		const uint32_t len = ((h >> 16u) & 0x3fffu) + 2u;
		if (len > static_cast<uint64_t>(cmd - b)) {
			roto = true;
			break;
		}
		const uint32_t op = (h >> 8u) & 0xffu;
		if (op == P::IT_SET_CONTEXT_REG && len >= 3u) {
			const uint32_t r0 = b[1] & ~0x70000000u;
			if (r0 <= P::PA_SU_POLY_OFFSET_DB_FMT_CNTL + 5u && r0 + (len - 2u) > P::PA_SU_SC_MODE_CNTL)
				for (uint32_t i = 0; i < len - 2u; ++i) pon(r0 + i, b[2u + i]);
		} else if (op == P::IT_SET_CONTEXT_REG_INDIRECT) {
			if (len != 5u || !Pairs(b, [&](uint32_t r, uint32_t x) { pon(r, x); })) roto = true;
		} else if (op == P::IT_CLEAR_STATE) {
			limpia();
		} else if (op == P::IT_NOP && ((h >> 2u) & (P::R_NUM - 1u)) == P::R_CONTEXT_STATE && len >= 2u) {
			switch (b[1]) {
				case 0: limpia(); break;
				case 1: std::memcpy(gv, v, sizeof(v)), gm = m, guardado = true; break;
				case 2:
					if (guardado) std::memcpy(v, gv, sizeof(v)), m = gm, guardado = false;
					else m = 0, roto = true; // (Pop sin Push en la DCB: el contexto viene de antes)
					break;
				case 3: std::memcpy(gv, v, sizeof(v)), gm = m, guardado = true, limpia(); break;
				default: roto = true; break;
			}
		}
		b += len;
	}
	memo.pos = b;
	std::memcpy(c.pre_ras, v, sizeof(v));
	c.pre_mask   = m;
	c.pre_estado = roto ? 2u : 1u;
	RnPreDcb::g_listas.fetch_add(1, std::memory_order_relaxed);
	if (roto) RnPreDcb::g_rotas.fetch_add(1, std::memory_order_relaxed);
	for (uint32_t i = 0; i < 7; ++i)
		if ((m >> i & 1u) != 0) RnPreDcb::g_conocidos[i].fetch_add(1, std::memory_order_relaxed);
	RnPreDcb::g_ciclos.fetch_add(__rdtsc() - t0, std::memory_order_relaxed);
}

inline void OnReleaseMem(const void* buf, const uint32_t* cmd, uint64_t address, uint32_t action, uint32_t data_sel) {
	if (data_sel != 3u || (action & 0x3fu) != 0x28u || address < 0x30) return;
	if (!Capturing() && g_open.load(std::memory_order_relaxed) == 0) return;
	uint64_t ne = 0, nb = 0;
	std::memcpy(&ne, reinterpret_cast<const void*>(address + 0x28), sizeof(ne));
	const bool is_end = InEboot(ne, 1);
	if (!is_end) std::memcpy(&nb, reinterpret_cast<const void*>(address + 0x48), sizeof(nb));
	Cap* c = Find(buf);
	if (c != nullptr && __rdtsc() - c->opened_tsc > StaleTsc) {
		Add(c->pass, CCaducadas);
		if (c->sombras) RnSombras::OnAbort(static_cast<uint32_t>(c - g_caps));
		if (g_cap_f3[c - g_caps]) RnPrepaso::OnAbort(static_cast<uint32_t>(c - g_caps));
		if (g_cap_esc[c - g_caps]) RnEscena::OnAbort(static_cast<uint32_t>(c - g_caps));
		Close(c);
		c = nullptr;
	}
	if (c != nullptr) {
		if (!is_end) {
			++c->depth;
			return;
		}
		if (c->depth > 0) {
			--c->depth;
			return;
		}
		ScanTo(*c, cmd); // (el ultimo draw ya esta completo)
		Add(c->pass, CCerradas);
		if (c->sombras) RnSombras::OnClose(static_cast<uint32_t>(c - g_caps), cmd, c->raros, c->tras_raro); // (F2b: grabar y asociar)
		if (g_cap_f3[c - g_caps]) RnPrepaso::OnClose(static_cast<uint32_t>(c - g_caps), cmd); // (F3b: grabar y asociar)
		if (g_cap_esc[c - g_caps]) RnEscena::OnClose(static_cast<uint32_t>(c - g_caps), cmd, c->raros); // (ESCENA NATIVA; esc_bloq: tramos, OnCorte)
		Close(c);
		return;
	}
	if (is_end || !InEboot(nb, 1) || !Capturing()) return;
	const uint32_t pass = PassOf(nb);
	if (pass >= MaxPasses) return;
	c = Open(buf);
	if (c == nullptr) return;
	c->pass    = pass;
	c->depth   = 0;
	c->nranges = 0;
	c->scan    = cmd + 8;
	c->opened_tsc = __rdtsc();
	c->raros      = 0;
	c->tras_raro  = nullptr;
	c->esc_bloq   = 0;
	c->esc_pila_llena = false;
	c->s.Reset();
	// (F2b) Una cascada de sombras con rn-sombras activo: su lista de Vulkan se abre con el ambito (rn-envio).
	c->sombras = g_pass_shadow[pass] && RnSombras::Activo();
	c->pre_mask = 0, c->pre_estado = 0;
	if (c->sombras && RnPreDcb::On()) PreEscanear(*c, buf, cmd); // (sombras27: rasterizado heredado de la propia DCB)
	if (c->sombras) RnSombras::OnOpen(static_cast<uint32_t>(c - g_caps), g_pass_name[pass], cmd);
	// (F3a/F3b) DepthPrePass / GBuffer con rn-prepaso activo: descripcion, inventario y lista de Vulkan del ambito.
	g_cap_f3[c - g_caps] = g_pass_f3[pass] != 0 && RnPrepaso::Activo();
	if (g_cap_f3[c - g_caps]) RnPrepaso::OnOpen(static_cast<uint32_t>(c - g_caps), g_pass_f3[pass] == 2, cmd);
	// (ESCENA NATIVA, rn-escena.h) El GBuffer con KYTY_ESCENA_NATIVA=2/3: su lista de Vulkan se graba al cerrarse.
	g_cap_esc[c - g_caps] = g_pass_f3[pass] == 2 && RnEscena::Activo();
	if (g_cap_esc[c - g_caps]) RnEscena::OnOpen(static_cast<uint32_t>(c - g_caps), cmd + 8);
	Add(pass, CInstancias);
}

// ---- hilo de render: el registro de un draw (copia coherente) ----
// 0: no hay; 1: copiado en `out`; 2: hay uno de esa direccion pero de otro paquete (otro fotograma / pisado).
[[nodiscard]] inline int Lookup(const uint32_t* packet, uint32_t len, Rec& out) {
	if (!g_table_ready.load(std::memory_order_acquire)) return 0;
	const Rec& r = g_table[Slot(reinterpret_cast<uint64_t>(packet))];
	for (int tries = 0; tries < 3; ++tries) {
		const uint32_t g0 = r.gen.load(std::memory_order_acquire);
		if ((g0 & 1u) != 0) continue;
		if (r.key.load(std::memory_order_relaxed) != reinterpret_cast<uint64_t>(packet)) return 0;
		out.pass = r.pass;
		std::memcpy(out.dw, r.dw, sizeof(out.dw));
		out.set       = r.set;
		out.ud_gs_set = r.ud_gs_set;
		out.ud_ps_set = r.ud_ps_set;
		out.es = r.es, out.gs = r.gs, out.ps = r.ps, out.z = r.z, out.rt0 = r.rt0, out.idx = r.idx, out.args = r.args;
		std::memcpy(out.ud_gs, r.ud_gs, sizeof(out.ud_gs));
		std::memcpy(out.ud_ps, r.ud_ps, sizeof(out.ud_ps));
		out.desc = r.desc, out.vstride = r.vstride, out.vrecords = r.vrecords, out.vword3 = r.vword3;
		out.icount = r.icount, out.istart = r.istart, out.index32 = r.index32;
		out.vbase = r.vbase, out.ibase = r.ibase, out.cam_src = r.cam_src, out.cam_dst = r.cam_dst;
		std::memcpy(out.obj, r.obj, sizeof(out.obj));
		std::memcpy(out.t3, r.t3, sizeof(out.t3));
		out.es_src = r.es_src, out.ps_src = r.ps_src, out.es_kind = r.es_kind, out.ps_kind = r.ps_kind;
		out.ud_gs0_src = r.ud_gs0_src, out.ud_ps0_src = r.ud_ps0_src;
		out.vs = r.vs, out.s10_asumido = r.s10_asumido;
		std::atomic_thread_fence(std::memory_order_acquire);
		if (r.gen.load(std::memory_order_relaxed) != g0) continue;
		const uint32_t n = std::min<uint32_t>(len, 6u);
		return std::memcmp(out.dw, packet, 4ull * n) == 0 ? 1 : 2;
	}
	return 2;
}

// ---- informe ----
struct Example {
	uint32_t pass, field, slot;
	uint64_t want, got;
};
inline Example           g_ex[8];
inline std::atomic<uint32_t> g_ex_n {0};
inline void NoteExample(uint32_t pass, uint32_t field, uint32_t slot, uint64_t want, uint64_t got) {
	const uint32_t i = g_ex_n.load(std::memory_order_relaxed);
	if (i >= 8) return;
	g_ex[i] = {pass, field, slot, want, got};
	g_ex_n.store(i + 1, std::memory_order_relaxed);
}
inline uint64_t g_last_report_ms = 0;
inline uint64_t g_prev[MaxPasses][Counts] {};
inline void MaybeReport() {
	using Clock      = std::chrono::steady_clock;
	const uint64_t now = static_cast<uint64_t>(
	    std::chrono::duration_cast<std::chrono::milliseconds>(Clock::now().time_since_epoch()).count());
	if (g_last_report_ms == 0) g_last_report_ms = now;
	if (now - g_last_report_ms < 5000) return;
	const double secs = static_cast<double>(now - g_last_report_ms) / 1000.0;
	g_last_report_ms  = now;
	static double tsc_per_us = [] {
		const auto     t0 = Clock::now();
		const uint64_t c0 = __rdtsc();
		while (Clock::now() - t0 < std::chrono::milliseconds(20)) {}
		const uint64_t c1 = __rdtsc();
		return static_cast<double>(c1 - c0) /
		       static_cast<double>(std::chrono::duration_cast<std::chrono::microseconds>(Clock::now() - t0).count());
	}();
	const uint32_t n = g_pass_n.load(std::memory_order_acquire);
	for (uint32_t p = 0; p < n; ++p) {
		uint64_t d[Counts];
		for (uint32_t k = 0; k < Counts; ++k) {
			const uint64_t v = g_c[p][k].load(std::memory_order_relaxed);
			d[k]             = v - g_prev[p][k];
			g_prev[p][k]     = v;
		}
		if (d[CInstancias] == 0 && d[CVerificados] == 0 && d[CPerdidos] == 0) continue;
		const double us = static_cast<double>(d[CCiclos]) / tsc_per_us;
		std::printf("[render-nativo] %s: instancias %llu (cerradas %llu) | draws capturados %llu, por instancia %.1f | "
		            "VERIFICAR: comparados %llu, IGUALES %llu, DISTINTOS %llu, perdidos %llu, en tanda sin comparar %llu | "
		            "dispatches %llu, pasos CP %llu, desconocidos %llu, rotos %llu, trozos %llu (perdidos %llu), caducadas %llu | captura "
		            "en hilos del juego %.1f us/instancia, %.2f ms/s\n",
		            g_pass_name[p], static_cast<unsigned long long>(d[CInstancias]),
		            static_cast<unsigned long long>(d[CCerradas]), static_cast<unsigned long long>(d[CDraws]),
		            d[CInstancias] ? static_cast<double>(d[CDraws]) / static_cast<double>(d[CInstancias]) : 0.0,
		            static_cast<unsigned long long>(d[CVerificados]), static_cast<unsigned long long>(d[CIguales]),
		            static_cast<unsigned long long>(d[CDistintos]), static_cast<unsigned long long>(d[CPerdidos]),
		            static_cast<unsigned long long>(d[CTanda]), static_cast<unsigned long long>(d[CDispatches]),
		            static_cast<unsigned long long>(d[CPasos]), static_cast<unsigned long long>(d[CDesconocidos]),
		            static_cast<unsigned long long>(d[CRotos]), static_cast<unsigned long long>(d[CTrozos]),
		            static_cast<unsigned long long>(d[CTrozosPerdidos]), static_cast<unsigned long long>(d[CCaducadas]),
		            d[CInstancias] ? us / static_cast<double>(d[CInstancias]) : 0.0, us / 1000.0 / secs);
		if (g_pass_shadow[p] && d[CInstancias] != 0) {
			const double ni = static_cast<double>(d[CInstancias]);
			const double ud = static_cast<double>(d[CCicDescribe]) / tsc_per_us, up = static_cast<double>(d[CCicPairs]) / tsc_per_us;
			static uint64_t lt0 = 0, lr0 = 0;
			const uint64_t  lt = g_lee_total.load(std::memory_order_relaxed), lr = g_lee_rapidas.load(std::memory_order_relaxed);
			std::printf("[render-nativo] %s: captura por partes (us/instancia): describe %.1f, registros indirectos %.1f, resto "
			            "(paquetes, registro del draw, rn-sombras) %.1f | lecturas de memoria del juego (todas las capturas) %llu, "
			            "directas %.1f %% (KYTY_RN_LEE_DIRECTA %s)\n",
			            g_pass_name[p], ud / ni, up / ni, (us - ud - up) / ni, static_cast<unsigned long long>(lt - lt0),
			            lt > lt0 ? 100.0 * static_cast<double>(lr - lr0) / static_cast<double>(lt - lt0) : 0.0,
			            LeeDirectaOn() ? "SI" : "no");
			if (p + 1u == n) lt0 = lt, lr0 = lr;
		}
		if (g_pass_shadow[p])
			std::printf("[render-nativo] %s: F2a draws con descripcion nativa COMPLETA %llu de %llu (%.1f %%); indices "
			            "comparados con el PM4 %llu, distintos %llu\n",
			            g_pass_name[p], static_cast<unsigned long long>(d[CDescritos]),
			            static_cast<unsigned long long>(d[CDraws]),
			            d[CDraws] ? 100.0 * static_cast<double>(d[CDescritos]) / static_cast<double>(d[CDraws]) : 0.0,
			            static_cast<unsigned long long>(d[CDescComparados]), static_cast<unsigned long long>(d[CDescMal]));
		std::printf("[render-nativo] %s: distintos por campo (acumulado):", g_pass_name[p]);
		for (uint32_t f = 0; f < Fields; ++f)
			std::printf(" %s=%llu", FieldNames[f], static_cast<unsigned long long>(g_diff[p][f].load(std::memory_order_relaxed)));
		if (g_pass_shadow[p]) {
			std::printf(" | F2a descripcion nativa (acumulado):");
			for (uint32_t k = 1; k < Descs; ++k)
				std::printf(" %s=%llu", DescNames[k], static_cast<unsigned long long>(g_desc[p][k].load(std::memory_order_relaxed)));
		}
		std::printf(" | heredados (no puestos en su DCB, acumulado):");
		for (uint32_t f = 0; f < Fields; ++f)
			std::printf(" %s=%llu", FieldNames[f], static_cast<unsigned long long>(g_herencia[p][f].load(std::memory_order_relaxed)));
		std::printf("\n");
		if (g_pass_pu[p] != 0 && d[CInstancias] != 0) {
			// (POST/UI) lo que el hilo de render dejaria de traducir si este ambito pasa a nativo: draws y dispatches por
			// instancia (= por fotograma) x el coste medido por paquete, solo la parte con VERIFICAR iguales.
			const double ni = static_cast<double>(d[CInstancias]);
			const double dr = static_cast<double>(d[CDraws]) / ni, di = static_cast<double>(d[CDispatches]) / ni;
			const double ok = d[CVerificados] ? static_cast<double>(d[CIguales]) / static_cast<double>(d[CVerificados]) : 0.0;
			const double ms = (dr * PuNsDraw + di * PuNsDisp) / 1.0e6;
			std::printf("[%s] VERIFICAR %s: %.1f draws + %.1f dispatches por fotograma | iguales %.2f %% (%llu de %llu), "
			            "distintos %llu, perdidos %llu, heredados ver arriba | ms/f traducidos hoy %.2f -> ahorrables ya "
			            "verificados %.2f (estimado con el techo; SUSTITUIR aun no activo)\n",
			            g_pass_pu[p] == 1 ? "post-nativo" : "ui-nativa", g_pass_name[p], dr, di, 100.0 * ok,
			            static_cast<unsigned long long>(d[CIguales]), static_cast<unsigned long long>(d[CVerificados]),
			            static_cast<unsigned long long>(d[CDistintos]), static_cast<unsigned long long>(d[CPerdidos]), ms, ms * ok);
		}
		RnF3::Report(p, g_pass_name[p]); // (F3)
	}
	bool any = false;
	for (uint32_t op = 0; op < 256; ++op) {
		const uint64_t v = g_unknown_op[op].load(std::memory_order_relaxed);
		if (v == 0) continue;
		if (!any) std::printf("[render-nativo] paquetes desconocidos por opcode (acumulado):");
		any = true;
		std::printf(" 0x%02x=%llu", op, static_cast<unsigned long long>(v));
	}
	if (any) std::printf("\n");
	{ // (diagnostico) los ES de los draws indexados de las sombras, por contenido
		uint32_t idx[VsVistosN], m = 0;
		for (uint32_t i = 0; i < VsVistosN; ++i) {
			const uint64_t h = g_vs_vistos[i].hash.load(std::memory_order_acquire);
			if (h != 0 && h != ~uint64_t {0}) idx[m++] = i;
		}
		std::sort(idx, idx + m, [](uint32_t a, uint32_t b) {
			return g_vs_vistos[a].n.load(std::memory_order_relaxed) > g_vs_vistos[b].n.load(std::memory_order_relaxed);
		});
		if (m != 0) {
			std::printf("[render-nativo] VS de sombras por contenido (acumulado, FNV hasta s_endpgm / dwords / usos):");
			for (uint32_t k = 0; k < m && k < 10; ++k) {
				const auto& v = g_vs_vistos[idx[k]];
				std::printf(" %016llx/%u/%llu", static_cast<unsigned long long>(v.hash.load(std::memory_order_relaxed)), v.dw,
				            static_cast<unsigned long long>(v.n.load(std::memory_order_relaxed)));
			}
			std::printf(" (esperado %016llx/%u)\n", static_cast<unsigned long long>(ShadowVsFnv), ShadowVsDw);
			// (12-08e) El codigo ENTERO de los VS DESCONOCIDOS mas usados (p. ej. 62823ff67d74aee2, 917 dwords: el vs_otro
			// de las cascadas 0/1, correlacion 0,98-1,00 en 20261208-074724-840), una vez cada uno, como los PS: para
			// recompilarlos sin buscarlos en los .csdr. Se relee con Lee (copia comprobada) y se comprueba su hash.
			// (12-08f) Log 20261208-081312-400: 1394 lineas porque con las 8 casillas llenas un VS nuevo se volcaba en CADA
			// informe (9fbd434d 550 lineas). Ahora 64 casillas y un VS sin casilla no se vuelca (una vez cada uno, de verdad).
			static uint64_t vs_enteros[64] {};
			for (uint32_t k = 0, hechos = 0; k < m && hechos < 8; ++k) {
				const auto&    v = g_vs_vistos[idx[k]];
				const uint64_t h = v.hash.load(std::memory_order_relaxed);
				bool           conocido = h == ShadowVsFnv && v.dw == ShadowVsDw;
				for (const auto& c: ShadowVsInst) conocido = conocido || (h == c.fnv && v.dw == c.dw);
				for (const auto& c: ShadowVsQuat) conocido = conocido || (h == c.fnv && v.dw == c.dw);
				if (conocido || v.dw == 0 || v.dw > 2048u) continue;
				++hechos;
				bool ya = false, sitio = false;
				for (auto x: vs_enteros) ya = ya || x == h, sitio = sitio || x == 0;
				if (ya || !sitio) continue;
				std::vector<uint32_t> cod(v.dw);
				if (!Lee(v.addr, cod.data(), 4ull * v.dw)) continue;
				uint64_t hh = 0xcbf29ce484222325ull;
				for (uint32_t w: cod)
					for (uint32_t b = 0; b < 4; ++b) hh = (hh ^ ((w >> (8u * b)) & 0xffu)) * 0x100000001b3ull;
				if (hh != h || cod.back() != 0xbf810000u) continue;
				for (auto& x: vs_enteros)
					if (x == 0) {
						x = h;
						break;
					}
				for (uint32_t i = 0; i < v.dw; i += 16) {
					std::printf("[render-nativo] VS-ENTERO %016llx +%04x:", static_cast<unsigned long long>(h), i * 4u);
					for (uint32_t j = i; j < i + 16 && j < v.dw; ++j) std::printf(" %08x", cod[j]);
					std::printf("\n");
				}
			}
			static uint64_t dumped[4] {};
			for (uint32_t k = 0; k < m && k < 4; ++k) {
				const auto& v = g_vs_vistos[idx[k]];
				const uint64_t h = v.hash.load(std::memory_order_relaxed);
				bool done = false;
				for (auto d: dumped) done = done || d == h;
				if (done) continue;
				for (auto& d: dumped)
					if (d == 0) {
						d = h;
						break;
					}
				std::printf("[render-nativo] VS %016llx (%u dwords, ej. @%llx) primeros dwords:", static_cast<unsigned long long>(h),
				            v.dw, static_cast<unsigned long long>(v.addr));
				for (uint32_t w = 0; w < 24 && w < v.dw; ++w) std::printf(" %08x", v.head[w]);
				std::printf("\n");
			}
		}
		{ // PS de los draws de sombras con VS conocido y PS puesto
			uint32_t pidx[VsVistosN], pm = 0;
			for (uint32_t i = 0; i < VsVistosN; ++i) {
				const uint64_t h = g_ps_vistos[i].hash.load(std::memory_order_acquire);
				if (h != 0 && h != ~uint64_t {0}) pidx[pm++] = i;
			}
			std::sort(pidx, pidx + pm, [](uint32_t a, uint32_t b) {
				return g_ps_vistos[a].n.load(std::memory_order_relaxed) > g_ps_vistos[b].n.load(std::memory_order_relaxed);
			});
			if (pm != 0) {
				// (12-03) El codigo ENTERO de los 6 PS desconocidos mas usados, una vez cada uno (para recompilarlos sin
				// buscarlos en los .csdr): se relee de su direccion de ejemplo y se comprueba su hash antes de volcarlo.
				static uint64_t volcados[6] {};
				for (uint32_t k = 0, hechos = 0; k < pm && hechos < 6; ++k) {
					const auto&    v = g_ps_vistos[pidx[k]];
					const uint64_t h = v.hash.load(std::memory_order_relaxed);
					if (ClaseDePs(h, v.dw) != PsDesconocido) continue;
					++hechos;
					bool ya = false;
					for (auto x: volcados) ya = ya || x == h;
					if (ya) continue;
					uint64_t h2 = 0;
					uint32_t d2 = 0;
					if (!ProgramHash(v.addr, h2, d2) || h2 != h || d2 != v.dw) continue;
					for (auto& x: volcados)
						if (x == 0) {
							x = h;
							break;
						}
					const auto* w = reinterpret_cast<const uint32_t*>(v.addr);
					for (uint32_t i = 0; i < d2; i += 16) {
						std::printf("[render-nativo] PS %016llx +%04x:", static_cast<unsigned long long>(h), i * 4u);
						for (uint32_t j = i; j < i + 16 && j < d2; ++j) std::printf(" %08x", w[j]);
						std::printf("\n");
					}
				}
				std::printf("[render-nativo] PS de los draws de sombras con VS conocido (acumulado, FNV/dwords/usos):");
				for (uint32_t k = 0; k < pm && k < 8; ++k)
					std::printf(" %016llx/%u/%llu", static_cast<unsigned long long>(g_ps_vistos[pidx[k]].hash.load(std::memory_order_relaxed)),
					            g_ps_vistos[pidx[k]].dw, static_cast<unsigned long long>(g_ps_vistos[pidx[k]].n.load(std::memory_order_relaxed)));
				std::printf("\n");
			}
		}
		std::printf("[render-nativo] F2a tabla_ilegible por motivo (acumulado):");
		for (uint32_t w = 0; w < TwN; ++w)
			std::printf(" %s=%llu", TablaWhyNames[w], static_cast<unsigned long long>(g_tabla_why[w].load(std::memory_order_relaxed)));
		std::printf(" | lecturas directas del backing (region marcada GPU) %llu",
		            static_cast<unsigned long long>(g_lee_directas.load(std::memory_order_relaxed)));
		std::printf(" | copias lineales vistas %llu | PS fundido+LOD umbral >1 %llu, ==1 %llu, <1 %llu\n",
		            static_cast<unsigned long long>(g_copias_lineales.load(std::memory_order_relaxed)),
		            static_cast<unsigned long long>(g_lod_umbral[0].load(std::memory_order_relaxed)),
		            static_cast<unsigned long long>(g_lod_umbral[1].load(std::memory_order_relaxed)),
		            static_cast<unsigned long long>(g_lod_umbral[2].load(std::memory_order_relaxed)));
		{
			const auto f = [](uint32_t k) { return static_cast<unsigned long long>(g_frag[k].load(std::memory_order_relaxed)); };
			std::printf("[render-nativo] F2c PS que descartan, COMPLETOS para gpu_rn_sombras_ps.frag (acumulado): fundido %llu, "
			            "tramado LOD %llu, fundido+LOD %llu, alfa %llu, fundido+alfa %llu, otros %llu\n",
			            f(1), f(2), f(3), f(4), f(5), f(6) + f(7));
		}
		std::printf("[render-nativo] VERIFICAR 1 de cada %u draws; programas en otra direccion con el MISMO codigo (copias por "
		            "recurso, cuentan como iguales): %llu\n", VerifCada(),
		            static_cast<unsigned long long>(g_copias.load(std::memory_order_relaxed)));
		std::printf("[render-nativo] prog_es/prog_ps DISTINTOS por fuente (acumulado): directo: fuente_cambio_despues %llu, "
		            "fuente_igual_a_lista %llu, otro %llu | indirecto: fuente_cambio_despues %llu, fuente_igual_a_lista %llu, "
		            "otro %llu | sin_fuente %llu\n",
		            static_cast<unsigned long long>(g_src[0][0].load(std::memory_order_relaxed)),
		            static_cast<unsigned long long>(g_src[0][1].load(std::memory_order_relaxed)),
		            static_cast<unsigned long long>(g_src[0][2].load(std::memory_order_relaxed)),
		            static_cast<unsigned long long>(g_src[1][0].load(std::memory_order_relaxed)),
		            static_cast<unsigned long long>(g_src[1][1].load(std::memory_order_relaxed)),
		            static_cast<unsigned long long>(g_src[1][2].load(std::memory_order_relaxed)),
		            static_cast<unsigned long long>(g_src[2][0].load(std::memory_order_relaxed)));
	}
	if (RnPrepaso::Modo() != 0) RnPrepaso::Informe(); // (F3a/F3b: descripcion, cuentas e inventario de DepthPrePass / GBuffer)
	const uint32_t ex = g_ex_n.load(std::memory_order_relaxed);
	static uint32_t printed = 0;
	for (; printed < ex; ++printed) {
		const auto& e = g_ex[printed];
		// (F3: field == Fields => campo RnF3 = slot / 100, indice = slot % 100)
		const bool f3 = e.field >= Fields && e.slot / 100u < RnF3::Fields;
		std::printf("[render-nativo] DIFERENCIA %s: %s[%u] lista 0x%llx, PM4 0x%llx\n",
		            e.pass < MaxPasses ? g_pass_name[e.pass] : "?",
		            f3 ? RnF3::FieldNames[e.slot / 100u] : (e.field < Fields ? FieldNames[e.field] : "?"), f3 ? e.slot % 100u : e.slot,
		            static_cast<unsigned long long>(e.want), static_cast<unsigned long long>(e.got));
	}
	std::fflush(stdout);
}

} // namespace RenderNativo

#include "native/rn/rn-compute.h" // (F6: los dispatches de compute en la lista nativa)
