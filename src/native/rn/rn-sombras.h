#pragma once
#include <chrono>
#include <thread>
#include "native/rn/rn-pre-dcb.h" // (sombras27)
#include "native/rn/rn-sombras-tex.h" // (12-10m) texturas al momento
#include <atomic>
#include <cstdint>
extern std::atomic<uint64_t> g_kyty_pof_tras_alpha;
extern std::atomic<uint64_t> g_kyty_ras_quien[7][3]; // (sombras29, pm4Handlers.cpp)
extern std::atomic<uint64_t> g_kyty_ras_envio; // (sombras26, pm4Handlers.cpp: POLY_OFFSET tras DB_ALPHA_TO_MASK)
// (RENDER-NATIVO F2b, 12-03) KYTY_RN_SOMBRAS=1|2 (APAGADO por defecto; "KYTY_RN_SOMBRAS_AB=1" en una ventana de
// KYTY_CONVAR_AB lo enciende solo ahi). Las cascadas de sombras del sol GRABADAS EN VULKAN EN EL HILO DEL JUEGO que las
// graba (el job de 0xa04ed0 de cada "RenderShadowCascade N"), con su propio pool (rn-envio.h), desde la lista nativa
// de render-nativo.h (F2a: cada draw descrito entero), y ejecutadas por el hilo de render en su sitio del DCB.
// Necesita KYTY_RENDER_NATIVO (la lista) y KYTY_RN_ENVIO (el envio, modo HIBRIDO).
//
//   =1 VERIFICAR: la lista nativa dibuja la cascada en una imagen PROPIA (A[c]) y se compara pixel a pixel con la capa
//      que dibujo el emulador (compute de dsSombrasNativas, gpu_ds_sombras_cmp.comp). Nada cambia en la imagen del juego.
//      Al abrirse el ambito (punto de inicio) el hilo de render prepara A[c] con la capa de antes (o el valor de su clear
//      HTILE pendiente, como DsNatStart); al cerrarse (punto de fin) ejecuta la lista y compara.
//   =2 SUSTITUIR (experimental): en una cascada que ya dio en =1 >= 99,9 % iguales y 0 pixeles "nativo mas cerca" en 30
//      comparaciones seguidas, la lista dibuja DIRECTAMENTE en la capa del juego y se SALTA el tramo del DCB [tras el
//      ultimo paquete que la lista no reproduce (la copia de la vista de la cascada de 0xa00eb0, etiquetas, esperas,
//      dispatches, desconocidos), fin del ambito): solo si TODOS los draws de ese tramo estan descritos y no hay otro
//      bloque. Los draws anteriores al tramo los sigue haciendo el PM4 (y no van en la lista). Si algo no cuadra en el momento (otra imagen, clear HTILE pendiente, ...) la lista se
//      descarta y el tramo se traduce como siempre. Las demas cascadas, como =1.
//      RIESGO conocido: los registros que el tramo deja en el CP para lo de DETRAS no se aplican (rn-envio). Antes de
//      usarlo por defecto hay que ver en el log que lo de detras no hereda nada (lineas "heredados" de render-nativo).
//
// Ghidra (projelf_par1, 01.007.000): 0xa11220 CascadedShadows -> por cascada 0xa04ed0(flags 0x302) -> 0xa13650 ->
// 0xa13e60: 0xa00eb0 (vista de la cascada: 0x9131c0 la copia dentro de la DCB al bufer de camara fijo, ctx+0x100 = la
// vista legible por la CPU), 0xab57d0 x3 (cubos 0/1/3: 0x9142c0 indices, 0x914360 -> 0x1d0b070 DrawIndexOffset), 0xa57af0
// VirtualGeo, 0xa9c9a0 particulas, 0xab6080 XPR x2. El VS de profundidad (ES 121 dwords, FNV 0x8dfa4189bc0b0195) esta
// recompilado operacion por operacion en gpu_ds_sombras.vert (notas-sombras-nativas.md §3). Lo que no se describe (XPR,
// VirtualGeo, particulas, skinning, recorte alfa) queda "omitido": en =1 sale como "emulado mas cerca" (cobertura que
// falta), nunca como error; en =2 impide sustituir esa instancia.
#include "local/nativas-on.h"

#include <atomic>
#include <chrono>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <cstdlib>
#include <mutex>
#include <unordered_map>
#include <vector>
#include <vector>
#include <x86intrin.h>

namespace RenderNativo {
struct Rec;
}

namespace RnSombras {

// ---- interruptor (rn-sombras.cpp) ----
[[nodiscard]] int  Modo();   // 0 apagado, 1 verificar, 2 sustituir
[[nodiscard]] bool Activo(); // modo != 0, ventana A/B incluida, y rn-envio listo
// (12-08b) KYTY_RN_SOMBRAS_VERIFICAR=1 (APAGADO por defecto): en modo 2 vuelve el control de antes (1 de cada 16/128
// instancias comparadas con la capa del emulador, firmas por lista, g_proven) y las lineas [rn-sombras-diag]. Apagado: una
// cascada SUSTITUYE en cuanto el hilo de render conoce la vista de su capa (g_emu_view; una sola instancia que la aprende
// al empezar o si la imagen cambia), sin comparar, sin firmas y sin preparar nada en paralelo.
[[nodiscard]] inline bool VerificarOn() {
	static const bool on = [] { const char* v = std::getenv("KYTY_RN_SOMBRAS_VERIFICAR"); return v != nullptr && v[0] == '1'; }();
	return on;
}

// ---- hilo del juego (los llama render-nativo.h; `cap` = indice de la captura) ----
void OnOpen(uint32_t cap, const char* nombre, const uint32_t* cmd_inicio);
void OnDraw(uint32_t cap, const RenderNativo::Rec& r, const uint32_t* packet);
void OnClose(uint32_t cap, const uint32_t* cmd_fin, uint32_t raros, const uint32_t* tras_raro);
void OnAbort(uint32_t cap);
// (12-08c) ¿Necesita la captura `cap` la descripcion de sus draws? Solo si su instancia se esta preparando (activa y antes
// del corte). Si no (cascada apagada, sin lista, despues del corte) render-nativo no describe: cero coste.
[[nodiscard]] bool Prepara(uint32_t cap);
// (sombras17) Vacia la cache de mallas y la tabla de texturas de las sombras (sin carreras con la GPU: rn-sombras.cpp Vac).
// `mundo`: cambio de mundo (agc.cpp CullNativoReiniciarMundo); si no, por llena (como mucho cada 60 s).
void Vaciar(const char* por, bool mundo);

// ---- lo que publica el hilo de render para los hilos del juego ----
struct Vk {
	std::atomic<uint64_t> pipeline {0}, layout {0}; // (VkPipeline / VkPipelineLayout de gpu_ds_sombras.vert, DsNatInit)
	std::atomic<uint64_t> pipeline_inst {0};        // (gpu_rn_sombras.vert: los VS instanciados reales, mismo layout)
	// (F2c) gpu_rn_sombras_uv.vert + gpu_rn_sombras_ps.frag: los PS que descartan. Su propio layout: UBO de camara (VS+FS),
	// ruido (1) y alfa (2) como combined image sampler empujados, 112 bytes de empuje (VS+FS); UV en el enlace 1 (vec2 float).
	std::atomic<uint64_t> pipeline_frag {0}, layout_frag {0};
	std::atomic<uint64_t> pipeline_nc {0}, pipeline_inst_nc {0}, pipeline_frag_nc {0}; // (12-07m: sin recorte en Z)
	// (12-03, crash a1ebabbe1: el bufer de la cache de mallas creado desde un hilo del juego) El bufer persistente de la
	// cache de mallas (64 MiB, VERTEX|INDEX, mapeado), creado por el HILO DE RENDER (RnsInit, como los de DsNat).
	std::atomic<uint64_t> mallas_buf {0};
	std::atomic<uint8_t*> mallas_cpu {nullptr};
	std::atomic<uint64_t> a_view[4] {};             // (VERIFICAR: la imagen propia de cada cascada)
	// (sombras16) VS2 (rn-vs2.h): por programa, [0] solo profundidad, [1] con gpu_rn_sombras_ps.frag, [2]/[3] lo mismo sin
	// recorte en Z; su layout: 0 camara (VS+FS), 1/2 ruido y alfa del PS (FS), 3 UBO por draw (VS), 4 bufer de mallas (VS,
	// almacenamiento), 5..8 texturas del VS; 112 bytes de empuje (VS+FS, los del PS).
	static constexpr uint32_t Vs2Max = 8;
	std::atomic<uint64_t> vs2_pipe[Vs2Max][4] {};
	std::atomic<uint64_t> vs2_layout {0};
	std::atomic<uint32_t> ancho {0}, alto {0};
};
inline Vk g_vk;
struct Dyn {
	float    vp[6] {};
	int32_t  sc[4] {};
	uint32_t depth_test = 0, depth_write = 0, depth_compare = 0, bias_enable = 0;
	float    bias_constant = 0, bias_clamp = 0, bias_slope = 0;
	uint32_t cull = 0, face = 0; // (VkCullModeFlags / VkFrontFace)
	uint32_t zclip = 1;          // (12-07m: PA_CL_CLIP_CNTL IsZClipEnabled del draw emulado; 0 = el emulador no recorta en Z)
	// (12-07n) registros crudos que resolvio el emulador (PA_SU_SC_MODE_CNTL bits 0/1/2/11/12 y PA_SU_POLY_OFFSET_*): base
	// para mezclar los registros sueltos que traiga cada draw (antes: o los 6 POLY_OFFSET o nada)
	uint32_t raw_ok = 0, raw_modo = 0, raw_pof[6] {};
};
// (12-07n) KYTY_RN_SOMBRAS_POF_DRAW (ENCENDIDO; =0 lo apaga): sesgo por draw con los PA_SU_POLY_OFFSET_* propios de cada
// draw aunque solo traiga algunos (el resto, los heredados crudos), como ctx.GetPolyOffset() del emulador.
[[nodiscard]] inline bool PofDrawOn() {
	static const bool on = [] { const char* v = std::getenv("KYTY_RN_SOMBRAS_POF_DRAW"); return v == nullptr || v[0] != '0'; }();
	return on;
}
inline std::atomic<uint64_t> g_pof_parcial[4] {}; // (draws con POLY_OFFSET propio incompleto, mezclado con la base)
inline void PublicarRaw(Dyn& d, uint32_t modo, const uint32_t pof[6]) {
	d.raw_ok = 1, d.raw_modo = modo;
	for (int i = 0; i < 6; ++i) d.raw_pof[i] = pof[i];
}
inline Dyn                   g_dyn[4];
// (12-07l) diagnostico (renderDraw.cpp, draws emulados de cada cascada): sin recorte en Z / sin recorte, cambios de sesgo
// (12-07m) KYTY_RN_SOMBRAS_ZCLIP (ENCENDIDO; =0 lo apaga): el recorte en Z del pipeline nativo, el del emulador.
[[nodiscard]] inline bool ZclipOn() {
	static const bool on = [] { const char* v = std::getenv("KYTY_RN_SOMBRAS_ZCLIP"); return v == nullptr || v[0] != '0'; }();
	return on;
}
inline std::atomic<uint64_t> g_listas_sin_zclip[4] {};
// (12-07m) KYTY_RN_SOMBRAS_SESGO_DRAW (ENCENDIDO; =0 lo apaga): sesgo activado por los bits del modo propio de cada draw.
[[nodiscard]] inline bool SesgoDrawOn() {
	static const bool on = [] { const char* v = std::getenv("KYTY_RN_SOMBRAS_SESGO_DRAW"); return v == nullptr || v[0] != '0'; }();
	return on;
}
inline std::atomic<uint64_t> g_sesgo_modo[4] {}, g_sesgo_sin_valores[4] {};
inline std::atomic<uint64_t> g_diag_draws[4] {}, g_diag_sin_zclip[4] {}, g_diag_sin_clip[4] {}, g_diag_bias_cambios[4] {}, g_diag_bias_ult[4] {};
inline std::atomic<uint32_t> g_dyn_seq[4] {};      // (seqlock: impar mientras se escribe; 0 = nunca)
inline std::atomic<uint32_t> g_dyn_target {0xFFu}; // (cascada cuyos draws estan en curso en el hilo de render)
inline std::atomic<uint32_t> g_cara[4] {};         // (cull | face << 8 | 1 << 16 si conocido; del punto de fin)
// renderDraw.cpp: el estado dinamico que el emulador resolvio para un draw de la cascada en curso.
inline void PublicarDyn(uint32_t c, const float vp[6], const int32_t sc[4], uint32_t dt, uint32_t dw, uint32_t dc,
                        uint32_t be, float bc, float bcl, float bs, uint32_t zclip = 1, uint32_t modo = 0,
                        const uint32_t* pof = nullptr) {
	if (c >= 4) return;
	auto&          d  = g_dyn[c];
	const uint32_t s0 = g_dyn_seq[c].load(std::memory_order_relaxed);
	g_dyn_seq[c].store(s0 | 1u, std::memory_order_relaxed);
	std::atomic_thread_fence(std::memory_order_release);
	for (int i = 0; i < 6; ++i) d.vp[i] = vp[i];
	for (int i = 0; i < 4; ++i) d.sc[i] = sc[i];
	d.depth_test = dt, d.depth_write = dw, d.depth_compare = dc, d.bias_enable = be;
	d.bias_constant = bc, d.bias_clamp = bcl, d.bias_slope = bs;
	d.zclip = zclip;
	if (pof != nullptr) PublicarRaw(d, modo, pof); else d.raw_ok = 0;
	std::atomic_thread_fence(std::memory_order_release);
	g_dyn_seq[c].store((s0 | 1u) + 1u, std::memory_order_release);
}
// (12-07c, KYTY_RN_SOMBRAS_RAS_DRAW=1, APAGADO) El estado de rasterizado HEREDADO por la cascada. Log 20261207-054312-100:
// draws sin PA_SU_SC_MODE_CNTL propio 1609..14950 y sin POLY_OFFSET propio 6502..29302 por cascada. La captura del hilo
// del juego (render-nativo.h, Shadow::Reset al abrir el ambito) solo ve los registros escritos DENTRO del ambito: un draw
// sin el registro antes que el tiene el valor que traia la cascada al empezar (lo que se puso antes del ambito), y antes
// se le daba el del ULTIMO draw del emulador (PublicarDyn / g_cara del punto de fin), que el juego cambia por draw (c1 sale
// con cull 2 y con cull 0). El valor heredado es exactamente el estado resuelto del PRIMER draw tras el punto de inicio
// si ese draw no trae el suyo, y si lo trae, el nativo usa el del draw (ras_ok). Lo publica renderDraw.cpp (el primer
// draw tras g_dyn_ord = 0, que pone el punto de inicio) y el hilo del juego lo usa como base en vez del ultimo.
struct DynDraw {
	std::atomic<uint32_t> seq {0}; // (seqlock: impar escribiendo; 0 nunca)
	uint32_t              cull = 0, face = 0, be = 0;
	float                 bc = 0, bcl = 0, bs = 0;
	uint32_t              raw_ok = 0, raw_modo = 0, raw_pof[6] {}; // (12-07n)
};
inline DynDraw               g_dyn_primero[4];
inline std::atomic<uint32_t> g_dyn_ord[4] {}; // (draws vistos desde el punto de inicio; lo pone a 0 el punto de inicio)
inline std::atomic<uint64_t> g_ras_heredado {0}, g_ras_heredado_no {0};
inline std::atomic<uint64_t> g_releer[4][3] {};
inline std::atomic<uint64_t> g_releer_frag[4] {};
inline std::atomic<uint64_t> g_releer_t3[4] {}; // (12-07g, =RELEER: t3 (VS no instanciado) cambiado al cerrar)
inline std::atomic<uint64_t> g_px_mal_paq[4] {};
// (sombras27, KYTY_RN_SOMBRAS_PRE_DCB, ENCENDIDO; =0 lo apaga) rasterizado heredado leido de la DCB antes del ambito
// (RenderNativo::PreEscanear) en vez del estado publicado por el emulador. Contadores: listas que lo usan; por registro,
// listas en que difiere de la base publicada; y la ultima base usada por cascada (para el diagnostico de CULPABLE).
[[nodiscard]] inline bool PreDcbOn() { return RnPreDcb::On(); }
inline std::atomic<uint64_t> g_pre_usadas[4] {}, g_pre_difiere[4][7] {};
// (sombras28) El rasterizado HEREDADO de verdad: PA_SU_POLY_OFFSET_* (0..5) y PA_SU_SC_MODE_CNTL (6, bits 0/1/2/11/12) del
// contexto del CP en el punto de inicio / tramo de la cascada (hilo de render, RnSombrasAntes), la ultima instancia. Es la
// base de las listas siguientes (lo que la lista no pone en su ambito lo pone el contexto que trae la GPU: log
// 20261209-035252-160, la DCB antes del ambito no los pone nunca -conocidos 0-).
inline std::atomic<uint32_t> g_her[4][7] {};
inline std::atomic<uint32_t> g_her_ok[4] {};
inline std::atomic<uint64_t> g_her_usadas[4] {}, g_her_rech[4] {}, g_her_neutras[4] {}, g_her_reg_mal[4][7] {};
inline std::atomic<uint64_t> g_inst_con_huecos[4] {};
inline std::atomic<uint64_t> g_sit4[4] {}, g_sit_n[4] {}, g_sit_ok[4] {}, g_sit_bytes[4] {}, g_sit_ns[4] {}; // (sombras32b) copias en el sitio
inline std::atomic<uint64_t> g_esp_n[4] {}, g_esp_ns[4] {}, g_esp_ok[4] {}, g_esp_no[4] {}, g_esp_tope[4] {}, g_esp_max_ns[4] {}; // (sombras32) // (sombras30) instancias de c2/c3 dejadas enteras al emulador por un hueco
inline std::atomic<uint64_t> g_her_inst[4] {}, g_her_cambios[4] {}, g_her_cambios_reg[4][7] {}; // (sombras29, opcion A)
// La base con que se grabo cada lista (por su punto: tramo o fin) y los registros que sus draws toman de ella (bit i: algun
// draw no trae el registro i). El hilo de render la compara con el contexto real antes de ejecutarla: distinta -> esa
// instancia la dibuja el emulador (sin fallo, sin bloqueo); igual -> la lista dibuja lo que dibujaria la GPU.
struct BaseLista {
	const uint32_t* paq = nullptr;
	uint32_t        v[7] {};
	uint32_t        usa = 0;
	bool            primero = false; // (el primer punto de la instancia: su contexto es el heredado por todo el ambito)
};
inline std::mutex g_bl_mx;
inline BaseLista  g_bl[4][64];
inline uint32_t   g_bl_sig[4] {};
inline void GuardarBase(uint32_t c, const uint32_t* paq, const uint32_t v[7], uint32_t usa, bool primero) {
	if (c >= 4) return;
	std::lock_guard lk(g_bl_mx);
	BaseLista& b = g_bl[c][g_bl_sig[c]++ & 63u];
	b.paq = paq, b.usa = usa, b.primero = primero;
	for (uint32_t i = 0; i < 7; ++i) b.v[i] = v[i];
}
[[nodiscard]] inline bool TomarBase(uint32_t c, const uint32_t* paq, uint32_t v[7], uint32_t& usa, bool& primero) {
	if (c >= 4) return false;
	std::lock_guard lk(g_bl_mx);
	for (auto& b: g_bl[c])
		if (b.paq == paq) {
			for (uint32_t i = 0; i < 7; ++i) v[i] = b.v[i];
			usa     = b.usa;
			primero = b.primero;
			b.paq   = nullptr;
			return true;
		}
	return false;
}
[[nodiscard]] inline uint32_t RasMascara(uint32_t i) { return i == 0 ? 0x1ffu : i == 6 ? 0x1807u : ~0u; }
// KYTY_RN_SOMBRAS_HEREDADO (ENCENDIDO; =0 lo apaga)
[[nodiscard]] inline bool HeredadoOn() {
	static const bool on = [] { const char* v = std::getenv("KYTY_RN_SOMBRAS_HEREDADO"); return v == nullptr || v[0] != '0'; }();
	return on;
}
inline std::atomic<uint32_t> g_pre_base[4][7] {}, g_pre_base_mask[4] {};
// (sombras26) registros de rasterizado propios cuya palabra (DCB / bloque indirecto) cambio entre el paquete y el cierre
inline std::atomic<uint64_t> g_ras_cerrar[4][2] {};
// (sombras26, KYTY_RN_SOMBRAS_CULPABLE=1, hilo de render) el sesgo / modo de cada draw de la cascada frente al del emulador
inline std::atomic<uint64_t> g_ras_vist[4] {}, g_ras_mal_propio[4][7] {}, g_ras_mal_base[4][7] {}, g_ras_mal_pend[4] {}, g_ras_ahora_emu[4] {}; // (sombras25) el paquete del punto de fin de la lista de ese pixel malo
inline std::atomic<uint64_t> g_px_mal[4] {};    // (12-07g, CULPABLE: x | y << 16 | bits de A << 32 del primer pixel malo) // (12-07e, =RELEER 2: draws cuyo PS que descarta (fundido/LOD/alfa) cambio al cerrar)
inline std::atomic<uint64_t> g_base_distinta[4] {}, g_base_sesgo_distinto[4] {}; // (12-07d, =RAS_DRAW: listas cuya base heredada difiere de la del ultimo draw / en el sesgo)
// (12-07d) Muestra para saber si las filas de los objetos cambian entre que se graba la lista (hilo del juego, cierre) y
// que el emulador ejecuta ese punto (hilo de render, punto de fin). Ghidra: 0xab57d0 -> 0xabc100 -> 0x9f80a0 elige el
// bufer de transformadas del objeto entre VARIOS (indice por contadores del objeto frente al fotograma: +0x1c/+0x20 y
// param_2[0x10]+0x78, paso 0x60) y deja su V# en param_2+0xb0; el draw (0xac3580 -> 0x914360) va despues. Si el juego
// reescribe ese bufer para el fotograma siguiente antes de que el emulador ejecute, el emulador dibuja otras posiciones.
constexpr uint32_t MuestraFilas = 32;
struct FilasMuestra {
	std::atomic<uint32_t> seq {0};
	uint32_t              n = 0;
	uint64_t              addr[MuestraFilas] {};
	float                 filas[MuestraFilas][12] {};
};
inline FilasMuestra          g_filas[4];
inline std::atomic<uint64_t> g_filas_cmp[4][3] {}; // (en el punto de fin: draws iguales / cambiados / ilegibles) // (12-07d, =RELEER: filas iguales al cerrar / cambiadas / ilegibles) // (listas grabadas con la base heredada / sin ella)
[[nodiscard]] inline bool RasDrawOn() {
	static const bool on = [] { const char* v = std::getenv("KYTY_RN_SOMBRAS_RAS_DRAW"); return v != nullptr && v[0] == '1'; }();
	return on;
}
inline void PublicarDynPrimero(uint32_t c, uint32_t cull, uint32_t face, uint32_t be, float bc, float bcl, float bs,
                               uint32_t modo = 0, const uint32_t* pof = nullptr) {
	if (c >= 4 || g_dyn_ord[c].fetch_add(1, std::memory_order_relaxed) != 0) return;
	DynDraw&       d  = g_dyn_primero[c];
	const uint32_t s0 = d.seq.load(std::memory_order_relaxed);
	d.seq.store(s0 | 1u, std::memory_order_relaxed);
	std::atomic_thread_fence(std::memory_order_release);
	d.cull = cull, d.face = face, d.be = be, d.bc = bc, d.bcl = bcl, d.bs = bs;
	d.raw_ok = pof != nullptr ? 1u : 0u, d.raw_modo = modo;
	if (pof != nullptr) for (int i = 0; i < 6; ++i) d.raw_pof[i] = pof[i];
	std::atomic_thread_fence(std::memory_order_release);
	d.seq.store((s0 | 1u) + 1u, std::memory_order_release);
}
[[nodiscard]] inline bool LeerDynPrimero(uint32_t c, uint32_t& cull, uint32_t& face, uint32_t& be, float& bc, float& bcl, float& bs,
                                         Dyn* raw = nullptr) {
	if (c >= 4) return false;
	const DynDraw& d = g_dyn_primero[c];
	for (int i = 0; i < 4; ++i) {
		const uint32_t s0 = d.seq.load(std::memory_order_acquire);
		if (s0 == 0) return false;
		if ((s0 & 1u) != 0) continue;
		cull = d.cull, face = d.face, be = d.be, bc = d.bc, bcl = d.bcl, bs = d.bs;
		if (raw != nullptr) {
			raw->raw_ok = d.raw_ok, raw->raw_modo = d.raw_modo;
			for (int k = 0; k < 6; ++k) raw->raw_pof[k] = d.raw_pof[k];
		}
		std::atomic_thread_fence(std::memory_order_acquire);
		if (d.seq.load(std::memory_order_relaxed) == s0) return true;
	}
	return false;
}
[[nodiscard]] inline bool LeerDyn(uint32_t c, Dyn& out) {
	if (c >= 4) return false;
	for (int i = 0; i < 4; ++i) {
		const uint32_t s0 = g_dyn_seq[c].load(std::memory_order_acquire);
		if (s0 == 0) return false;
		if ((s0 & 1u) != 0) continue;
		out = g_dyn[c];
		std::atomic_thread_fence(std::memory_order_acquire);
		if (g_dyn_seq[c].load(std::memory_order_relaxed) == s0) {
			const uint32_t cara = g_cara[c].load(std::memory_order_relaxed);
			if ((cara >> 16u) == 0) return false;
			out.cull = cara & 0xffu;
			out.face = (cara >> 8u) & 0xffu;
			return true;
		}
	}
	return false;
}
// (12-03, log 20261203-205912-171: iguales 0 %) Cascada apagada por el hilo de render: 8 comparaciones seguidas con menos
// del 50 % de pixeles iguales (la imagen nativa esta mal: no se sigue grabando ni gastando GPU en ella esta partida).
inline std::atomic<bool> g_apagada[4] {};
// (12-08e, log 20261208-074724-840: la cascada 2 se apago al cargar el Nexo (m01) con 8 comparaciones malas y siguio
// apagada TODA la partida -"draws 0" en Boletaria-) Por que se apago (0 nunca, 1 = 8 comparaciones seguidas con el nativo
// mas cerca, 2 = tope de listas de control sin validar), cuantas veces y cuando (ns de RnEnvio::AhoraNs). El hilo del juego
// la vuelve a PROBAR (solo comparando: la imagen del juego no cambia hasta 8 buenas seguidas) a los 60 s, hasta 4 veces
// por partida; g_reintento sube en cada intento y el hilo de render pone a 0 sus rachas (mal_run / ok_run) al verlo.
inline std::atomic<uint32_t> g_apagada_por[4] {}, g_apagada_veces[4] {}, g_reintento[4] {};
inline std::atomic<uint64_t> g_apagada_ns[4] {};
// (sombras22, PARPADEOS: log 20261208-221214-598, c0 y c2 ~50 cambios validada <-> control/APAGADA) Una cascada que falla una
// comparacion de control DESPUES de validada queda en el emulador hasta el proximo evento (mundo / resolucion / ajustes / mapa
// rehecho: Evento); con 3 fallos asi en la partida, en el emulador hasta reiniciar. Una apagada solo se vuelve a probar tras un
// evento (antes: a los 60 s, sola). Sin ida y vuelta nativo <-> emulador entre eventos.
inline std::atomic<bool>     g_bloqueo[4] {}, g_bloqueo_sesion[4] {};
inline std::atomic<uint32_t> g_fallos_val[4] {};
inline std::atomic<bool>     g_reintento_ev[4] {}; // (lo pone Evento: una apagada puede volver a probar una vez)
inline std::atomic<bool>     g_rev_bloqueo[4] {};  // (sombras23) ya volvio a nativo tras un fallo en este evento (solo una vez)
inline void FalloValidada(uint32_t c) { // (hilo de render: comparacion mala con la cascada validada)
	if (c >= 4) return;
	const uint32_t n = g_fallos_val[c].fetch_add(1, std::memory_order_relaxed) + 1u;
	g_bloqueo[c].store(true, std::memory_order_release);
	if (n >= 3u) g_bloqueo_sesion[c].store(true, std::memory_order_release);
	std::printf("[rn-sombras] cascada %u: comparacion de control MALA con la cascada validada (fallo %u de la partida): la dibuja el "
	            "emulador %s (sin ida y vuelta: parpadeo)\n",
	            c, n, n >= 3u ? "HASTA REINICIAR (3 fallos)" : "hasta el proximo evento (mundo / resolucion / ajustes / mapa rehecho)");
	std::fflush(stdout);
}
inline void Apagar(uint32_t c, uint32_t por) {
	if (c >= 4) return;
	const uint64_t ahora_ns = static_cast<uint64_t>(std::chrono::duration_cast<std::chrono::nanoseconds>(
	                                                    std::chrono::steady_clock::now().time_since_epoch()).count()); // (= RnEnvio::AhoraNs)
	g_apagada_por[c].store(por, std::memory_order_relaxed);
	g_apagada_ns[c].store(ahora_ns, std::memory_order_relaxed);
	g_apagada_veces[c].fetch_add(1, std::memory_order_relaxed);
}
inline std::atomic<uint32_t> g_verif_listas[4] {}; // (12-08c) listas de control grabadas en modo automatico (tope -> apagar)
// SUSTITUIR: la vista de la capa de la imagen del juego de cada cascada (la del ultimo punto de fin) y si esta validada.
inline std::atomic<uint64_t> g_emu_view[4] {};
inline std::atomic<bool>     g_proven[4] {};

// ---- (sombras-ajustes) EVENTOS: lo que invalida lo que las sombras nativas guardan entre fotogramas ----
// [Ghidra 01.007.000] Cambiar la resolucion 3D / el reescalado (SetRenderHeightLive -> renderer+0x3c) hace que FUN_0090a600
// (cada fotograma desde FUN_009fe5b0) llame a FUN_0090c430 -> FUN_00917c30 "ViewSharedRenderTargets::Resize": con el bit
// 0x10 de las banderas (0x80ffffff) vuelve a crear kRTT_CascadedShadow (FUN_00aa3940(.., 1024, 1024, 4 capas, fmt 3) y
// FUN_00919fd0(.., 99, ..)): el mapa de sombras del sol se REHACE (otra memoria) aunque su tamano (param_2[7] = 0x400)
// sea fijo. Los ajustes (menu F1 / menu del juego / lanzador en vivo) escriben el objeto de ajustes q[eboot+0x26d22f0]:
// +0xa00 cascadas VirtualGeometry (FUN_00a13e60 / FUN_00a54c10), +0xd8..+0xec distancias y luz del sol (FUN_009e15c0 cada
// fotograma: matrices de las cascadas), +0xc54 altura del LOD (FUN_00a11940: otras mallas), +0xc6c fundido
// (FUN_00a1f600: otros parametros del PS), +0x91 / +0xf0 / +0x10c contacto / focos / ambiente, +0x968.. teselado.
// Cada evento: vuelve todo a "sin validar" (las cascadas las dibuja el emulador y se comparan otra vez: 8 buenas seguidas),
// sube la epoca (toda lista grabada antes NO se usa: la dibuja el emulador en su sitio), y el hilo de render olvida la
// imagen, la vista y el estado dinamico aprendidos (RnsEvento). Durante un rato despues (EvControlNs) 1 de cada 16
// instancias de una cascada ya validada sigue siendo de control (una mala la devuelve al emulador).
enum EvTipo : uint32_t { EvMundo = 0, EvResolucion = 1, EvAjustes = 2, EvImagen = 3, EvTipos = 4 };
inline constexpr const char* EvNombre[EvTipos] = {"cambio de mundo", "resolucion 3D / reescalado", "ajustes graficos",
                                                  "mapa de sombras del juego rehecho"};
inline std::atomic<uint32_t> g_ev_epoca {0};
[[nodiscard]] inline uint32_t EvEpoca() { return g_ev_epoca.load(std::memory_order_seq_cst); }
// (cualquier hilo) Invalida y rearma la verificacion; linea [rn-sombras-evento]. `detalle` puede ser temporal (se copia).
void Evento(uint32_t tipo, const char* detalle);
inline std::atomic<uint64_t> g_ev_ctrl_hasta[4] {};    // (ns de RnEnvio::AhoraNs: control 1/16 tras el evento hasta aqui)
inline std::atomic<uint64_t> g_ev_viejas {0};          // (hilo de render) listas/puntos de una epoca anterior no usados
inline std::atomic<uint64_t> g_ev_cmp_viejas {0};      // (hilo de render) comparaciones de una epoca anterior tiradas
inline std::atomic<uint64_t> g_ev_destino_mal {0};     // (hilo de render) tramos con otro destino de profundidad en el DCB
inline std::atomic<uint64_t> g_ev_tamano_mal {0};      // (hilo de render) tramos con el mapa de otro tamano que las listas

// ---- puntos y tramos que el hilo de render tiene que acompanar (direccion del paquete -> que es) ----
enum Tipo : uint32_t { TInicio = 0, TFin = 1, TSustituir = 2 };
// (12-07j) Log 20261207-084427-401: "texturas resueltas 255" en todas las cascadas = la tabla de 256 LLENA (las entradas no
// se liberan); toda textura nueva despues -> BuscarTex -1 para siempre -> "omitidos sin textura" (c0 3964, c1 7658, c2
// 4382) -> la lista no lleva esos draws: "cobertura que falta" en VERIFICAR y la instancia descartada en SUSTITUIR.
// 2048 entradas (y 16 -> 64 sondeos).
// (sombras17, log 20261208-093731-159: "texturas resueltas 2048" en el primer minuto de Boletaria -LLENA- y "omitidos sin
// textura" c2 918 K) 8192 entradas (la mascara por punto pasa de 256 a 1024 bytes; 512 puntos = 512 KiB), y se vacia con la
// cache de mallas en cada cambio de mundo (rn-sombras.cpp Vac).
constexpr uint32_t TexN = 16384; // (sombras19, log 20261208-211203-913: con 8192 "sin sitio: texturas" 547 antes del cambio de resolucion y 4606 despues, 7234 resueltas: 64 sondeos llenos con la tabla al ~90 %)
constexpr uint32_t TexW = TexN / 64u; // (palabras de 64 bits de la mascara de texturas de una lista)
struct Punto {
	std::atomic<uint64_t> key {0}; // 0 libre, 1 ocupado
	uint32_t              cascada = 0, tipo = 0, draws = 0;
	uint64_t              tsc = 0; // (uno que nunca llego -DCB no recorrido- se reutiliza pasado ~1 s)
	uint64_t              tex[TexW] {}; // (F2c) las texturas de g_tex que usa su lista (bit por entrada)
	uint32_t              vs2 = 0;      // (sombras16) draws VS2 de su lista (la comparacion de control valida o veta el VS2)
	uint32_t              ep  = 0;      // (sombras-ajustes) epoca de eventos al abrir su instancia (otra al ejecutar: no se usa)
	// (sombras24) la camara de su lista: de donde la copia el juego y donde esta la de la lista (anillo de subida, visible por la
	// CPU): el hilo de render la vuelve a leer al ejecutar (lo que lee el emulador en ese punto) y la corrige si cambio
	uint64_t              cam_src = 0;
	uint8_t*              cam_cpu = nullptr;
};
constexpr uint32_t PuntosN = 512; // (12-08d: varios tramos por cascada)
inline Punto       g_puntos[PuntosN];
inline std::atomic<uint32_t> g_puntos_n {0};
[[nodiscard]] inline uint32_t PuntoSlot(uint64_t a) {
	return static_cast<uint32_t>(((a >> 2u) * 0x9E3779B97F4A7C15ull) >> 55u);
}
inline bool Registrar(const uint32_t* paquete, uint32_t cascada, uint32_t tipo, uint32_t draws, const uint64_t* tex = nullptr, uint32_t vs2 = 0,
                      uint32_t ep = ~0u, uint64_t cam_src = 0, uint8_t* cam_cpu = nullptr) {
	if (ep == ~0u) ep = EvEpoca();
	const auto a = reinterpret_cast<uint64_t>(paquete);
	for (uint32_t k = 0, i = PuntoSlot(a); k < 8; ++k, i = (i + 1) & (PuntosN - 1)) {
		uint64_t libre = 0;
		bool     viejo = false;
		if (!g_puntos[i].key.compare_exchange_strong(libre, 1, std::memory_order_acquire)) {
			if (libre <= 1 || __rdtsc() - g_puntos[i].tsc < 3000000000ull) continue;
			if (!g_puntos[i].key.compare_exchange_strong(libre, 1, std::memory_order_acquire)) continue;
			viejo = true; // (el viejo se pisa: su DCB no se recorrio)
		}
		g_puntos[i].cascada = cascada, g_puntos[i].tipo = tipo, g_puntos[i].draws = draws;
		g_puntos[i].tsc = __rdtsc();
		g_puntos[i].vs2 = vs2;
		g_puntos[i].ep  = ep;
		g_puntos[i].cam_src = cam_src, g_puntos[i].cam_cpu = cam_cpu;
		for (uint32_t k = 0; k < TexW; ++k) g_puntos[i].tex[k] = tex != nullptr ? tex[k] : 0;
		if (!viejo) g_puntos_n.fetch_add(1, std::memory_order_relaxed);
		g_puntos[i].key.store(a, std::memory_order_release);
		return true;
	}
	return false;
}
// (hilo de render) El punto de `paquete`; `quitar`: se libera.
[[nodiscard]] inline bool Mirar(const uint32_t* paquete, bool quitar, uint32_t* cascada, uint32_t* tipo, uint32_t* draws,
                                uint64_t* tex = nullptr, uint32_t* vs2 = nullptr, uint32_t* ep = nullptr, uint64_t* cam_src = nullptr,
                                uint8_t** cam_cpu = nullptr) {
	if (g_puntos_n.load(std::memory_order_relaxed) == 0) return false;
	const auto a = reinterpret_cast<uint64_t>(paquete);
	for (uint32_t k = 0, i = PuntoSlot(a); k < 8; ++k, i = (i + 1) & (PuntosN - 1)) {
		auto& p = g_puntos[i];
		if (p.key.load(std::memory_order_acquire) != a) continue;
		*cascada = p.cascada, *tipo = p.tipo, *draws = p.draws;
		if (vs2 != nullptr) *vs2 = p.vs2;
		if (ep != nullptr) *ep = p.ep;
		if (cam_src != nullptr) *cam_src = p.cam_src;
		if (cam_cpu != nullptr) *cam_cpu = p.cam_cpu;
		if (tex != nullptr)
			for (uint32_t k = 0; k < TexW; ++k) tex[k] = p.tex[k];
		if (quitar) {
			g_puntos_n.fetch_sub(1, std::memory_order_relaxed);
			p.key.store(0, std::memory_order_release);
		}
		return true;
	}
	return false;
}

// ---- (F2c) texturas de los PS que descartan: T# + S# -> VkImageView + VkSampler ----
// El hilo del juego pide (BuscarTex: si no esta lista, la deja PEDIDA y ese draw se omite: cobertura en VERIFICAR); el
// hilo de render la resuelve con la cache de texturas del emulador (dsSombrasNativas.inc RnsTexturas: ResolveTexture +
// FindTexture + SamplerCache, como un draw) y la publica. Antes de ejecutar una lista, el hilo de render vuelve a
// resolver las suyas (Punto::tex): si la vista ya no es la grabada, la lista se descarta; si es, Transit a lectura.
struct Tex {
	std::atomic<uint64_t> clave {0}; // 0 libre, 1 reservandose; si no, hash(T#, S#, dimension) | 2
	uint32_t              t[8] {}, s[4] {};
	uint32_t              dim = 2;   // (sombras16) 2 o 3 (texturas 3D de los VS2)
	std::atomic<uint32_t> estado {0}; // 0 nada, 1 pedida, 2 lista, 3 no se puede (nula, formato, ...)
	std::atomic<uint64_t> vista {0}, muestreador {0};
	std::atomic<uint32_t> reintento {0}; // (12-10k) busquedas con estado 3: cada 512 se vuelve a pedir
	std::atomic<uint64_t> uso {0};       // (12-10n) __rdtsc del ultimo uso (reemplazo de las que llevan ~10 s sin usarse)
};
inline Tex           g_tex[TexN];
inline std::atomic<uint32_t> g_tex_pedidas {0};
inline std::atomic<uint64_t> g_tex_llena {0}; // (sombras17) BuscarTex sin hueco libre (64 sondeos ocupados): pide un vaciado
inline std::atomic<uint64_t> g_tex_reemplazos {0}; // (12-10n) entradas viejas (sin uso ~10 s) reutilizadas con la tabla llena
[[nodiscard]] inline uint64_t TexClave(const uint32_t t[8], const uint32_t s[4], uint32_t dim = 2) {
	uint64_t h = 0xcbf29ce484222325ull;
	for (int i = 0; i < 8; ++i) h = (h ^ t[i]) * 0x100000001b3ull;
	for (int i = 0; i < 4; ++i) h = (h ^ s[i]) * 0x100000001b3ull;
	if (dim != 2) h = (h ^ dim) * 0x100000001b3ull; // (las 2D, la clave de siempre)
	return h | 2u;
}
// (12-07, cierre Boss Rush 'unknown format: fmt = 0', log 20261207-105247-016) El T# lo lee el hilo del juego de la memoria
// del material al describir el draw (render-nativo.h: ps_l[1] + 0xa00); con un objeto liberado o a medio escribir (cambio
// de zona) es basura, y ResolveTexture del emulador hace EXIT con formatos, mezclas de canales o tipos que un draw real nunca
// trae. Se exige lo que el emulador necesita para no cerrarse: base, formato != 0, tipo 2D (el recurso es Dim2D), selectores
// de canal validos (TextureGetComponentMapping: 0, 1, 4..7), niveles en orden y tamano razonable. Lo que no: ni entra en la
// tabla (el draw se omite: la lista vuelve al emulador).
inline std::atomic<uint64_t> g_tex_rechazadas {0};
[[nodiscard]] inline bool TexSana(const uint32_t t[8], uint32_t dim = 2) {
	const uint64_t base = ((t[0] | uint64_t {t[1]} << 32u) & 0xFFFFFFFFFFull) << 8u;
	if (base == 0) return false;
	if (((t[1] >> 20u) & 0x1FFu) == 0) return false;      // formato
	if (((t[3] >> 28u) & 0xFu) != (dim == 3 ? 10u : 9u)) return false; // ImageType kColor2D (kColor3D con dim 3: sombras16)
	if (dim == 3 && (t[4] & 0x1FFFu) + 1u > 2048u) return false;       // (profundidad del 3D)
	for (uint32_t i = 0; i < 4; ++i) {
		const uint32_t sel = (t[3] >> (3u * i)) & 7u;
		if (sel == 2u || sel == 3u) return false;           // CompSwizzle sin valor: EXIT en TextureGetComponentMapping
	}
	if (((t[3] >> 12u) & 0xFu) > ((t[3] >> 16u) & 0xFu)) return false; // BaseLevel > LastLevel
	const uint32_t w = (((t[1] >> 30u) & 0x3u) | ((t[2] & 0xFFFu) << 2u)) + 1u, h = ((t[2] >> 14u) & 0x3FFFu) + 1u;
	return w <= 8192u && h <= 8192u;
}
// (12-10m) TEXTURA AL MOMENTO (hilo del juego): la entrada `e` (pedida, sin resolver o 'no se puede') se resuelve YA con la
// vista que la cache del emulador publico sin cerrojo (SombrasTex::VistaYa) y el muestreador de su cache (solo acierto: el
// mismo S# sin comparacion que RnSombrasTexturas). Orden frente a ~Image: VistasQuitar (tabla) va ANTES del barrido de g_tex
// en VistasMuertas; aqui se publica en g_tex y DESPUES se comprueba que el hueco de la tabla sigue igual (seq_cst): o el
// barrido ve la entrada en estado 2 y la vuelve a pedir, o aqui se ve el hueco cambiado y se deshace.
inline std::atomic<uint64_t> g_tex_al_momento {0}, g_tex_al_momento_no {0};
[[nodiscard]] inline bool TexAlMomento(Tex& e, const uint32_t t[8], const uint32_t s[4], uint32_t dim, uint64_t k) {
	if (dim != 2) return false;
	uint32_t hueco = 0;
	uint64_t seq   = 0;
	const uint64_t v = SombrasTex::VistaYa(t, &hueco, &seq);
	if (v == 0) return false;
	const uint64_t mu = SombrasTex::Sampler(s, false);
	if (mu == 0) return g_tex_al_momento_no.fetch_add(1, std::memory_order_relaxed), false;
	uint32_t es = e.estado.load(std::memory_order_acquire);
	if (es == 2) return true;
	e.vista.store(v, std::memory_order_relaxed);
	e.muestreador.store(mu, std::memory_order_relaxed);
	if (!e.estado.compare_exchange_strong(es, 2u, std::memory_order_seq_cst)) return e.estado.load(std::memory_order_acquire) == 2;
	// (12-10n) la entrada pudo reemplazarse (TexReemplazar) entre la busqueda y aqui: si ya no es la de esta clave, se deshace
	if (!SombrasTex::VistaSigue(hueco, seq) || e.clave.load(std::memory_order_seq_cst) != k) {
		uint32_t dos = 2;
		if (e.estado.compare_exchange_strong(dos, 1u, std::memory_order_seq_cst)) g_tex_pedidas.fetch_add(1, std::memory_order_release);
		return false;
	}
	g_tex_al_momento.fetch_add(1, std::memory_order_relaxed);
	return true;
}
// (12-10n) marca de uso (solo si la anterior tiene mas de ~30 ms: una escritura de vez en cuando, no por draw)
inline void TexUsada(Tex& e) {
	const uint64_t ahora = __rdtsc();
	if (ahora - e.uso.load(std::memory_order_relaxed) > 100'000'000ull) e.uso.store(ahora, std::memory_order_relaxed);
}
// (12-10n) Reemplazo con la tabla llena: de los 64 sondeos de `k`, la entrada mas vieja sin uso desde hace ~10 s (3e10 ciclos
// del TSC) y que no este PEDIDA (estado 1: el hilo de render podria estar leyendo su T#) pasa a ser la de (T#, S#). Orden:
// clave vieja -> 1 (nadie la encuentra), estado 2/3 -> 0 (el hilo de render no la vuelve a resolver ni la da por buena al
// ejecutar), T#/S#, estado 1, clave nueva. TexAlMomento comprueba la clave despues de dar la entrada por lista.
[[nodiscard]] inline bool TexReemplazar(const uint32_t t[8], const uint32_t s[4], uint32_t dim, uint64_t k, uint64_t& vista, uint64_t& mu,
                                        int* por, uint32_t i0, int& i_out) {
	const uint64_t ahora = __rdtsc();
	uint32_t       mejor = ~0u;
	uint64_t       viejo = ahora;
	for (uint32_t n = 0, i = i0; n < 64; ++n, i = (i + 1) & (TexN - 1)) {
		Tex&           e = g_tex[i];
		const uint64_t c = e.clave.load(std::memory_order_acquire), u = e.uso.load(std::memory_order_relaxed);
		const uint32_t es = e.estado.load(std::memory_order_acquire);
		if (c < 2 || es == 1 || ahora - u < 30'000'000'000ull || u >= viejo) continue;
		mejor = i, viejo = u;
	}
	if (mejor == ~0u) return false;
	Tex&     e = g_tex[mejor];
	uint64_t c = e.clave.load(std::memory_order_acquire);
	if (c < 2 || !e.clave.compare_exchange_strong(c, 1, std::memory_order_seq_cst)) return false;
	uint32_t es = e.estado.load(std::memory_order_acquire);
	if (es == 1 || !e.estado.compare_exchange_strong(es, 0u, std::memory_order_seq_cst)) {
		e.clave.store(c, std::memory_order_release); // (la acaban de pedir: se queda como estaba)
		return false;
	}
	std::memcpy(e.t, t, sizeof(e.t));
	std::memcpy(e.s, s, sizeof(e.s));
	e.dim = dim;
	e.vista.store(0, std::memory_order_relaxed);
	e.muestreador.store(0, std::memory_order_relaxed);
	e.reintento.store(0, std::memory_order_relaxed);
	e.uso.store(ahora, std::memory_order_relaxed);
	e.estado.store(1, std::memory_order_seq_cst);
	e.clave.store(k, std::memory_order_seq_cst);
	g_tex_reemplazos.fetch_add(1, std::memory_order_relaxed);
	if (TexAlMomento(e, t, s, dim, k)) {
		vista = e.vista.load(std::memory_order_relaxed);
		mu    = e.muestreador.load(std::memory_order_relaxed);
		i_out = static_cast<int>(mejor);
		return true;
	}
	g_tex_pedidas.fetch_add(1, std::memory_order_release);
	if (por != nullptr) *por = 2;
	i_out = -1;
	return true;
}
// (hilo del juego) La entrada de (T#, S#) si esta lista (vista, muestreador); -1 si no (queda pedida) o no se puede.
// (12-10k) por que -1 (por != nullptr): 1 T#/S# no sano, 2 recien pedida, 3 pedida aun sin resolver, 4 no se puede (el
// hilo de render no la resolvio: formato, profundidad, sin imagen), 5 tabla llena
[[nodiscard]] inline int BuscarTex(const uint32_t t[8], const uint32_t s[4], uint64_t& vista, uint64_t& mu, uint32_t dim = 2, int* por = nullptr) {
	if (!TexSana(t, dim) || ((s[0] >> 9u) & 7u) > 4u) { // (S#: MaxAnisoRatio > 4 hace EXIT en SamplerCache)
		g_tex_rechazadas.fetch_add(1, std::memory_order_relaxed);
		if (por != nullptr) *por = 1;
		return -1;
	}
	const uint64_t k = TexClave(t, s, dim);
	int            i_out = -1;
	for (uint32_t n = 0, i = static_cast<uint32_t>(k >> 40u) & (TexN - 1); n < 64; ++n, i = (i + 1) & (TexN - 1)) { // (sombras17: 13+ bits; >> 53 solo daba 2048 sitios)
		Tex&     e = g_tex[i];
		uint64_t c = e.clave.load(std::memory_order_acquire);
		if (c == 0) {
			if (!e.clave.compare_exchange_strong(c, 1, std::memory_order_acquire)) {
				if (c != k) continue;
			} else {
				std::memcpy(e.t, t, sizeof(e.t));
				std::memcpy(e.s, s, sizeof(e.s));
				e.dim = dim;
				e.estado.store(1, std::memory_order_relaxed);
				TexUsada(e);
				e.clave.store(k, std::memory_order_release);
				if (TexAlMomento(e, t, s, dim, k)) { // (12-10m) resuelta en el mismo fotograma
					vista = e.vista.load(std::memory_order_relaxed);
					mu    = e.muestreador.load(std::memory_order_relaxed);
					return static_cast<int>(i);
				}
				g_tex_pedidas.fetch_add(1, std::memory_order_release);
				if (por != nullptr) *por = 2;
				return -1;
			}
		}
		if (c != k || std::memcmp(e.t, t, sizeof(e.t)) != 0 || std::memcmp(e.s, s, sizeof(e.s)) != 0 || e.dim != dim) continue;
		if (const uint32_t es = e.estado.load(std::memory_order_acquire); es != 2 && !TexAlMomento(e, t, s, dim, k)) {
			if (por != nullptr) *por = es == 3 ? 4 : 3;
			TexUsada(e);
			// (12-10k) 'no se puede' no es para siempre: la imagen puede no estar aun en la cache del emulador cuando se
			// resolvio (primer uso de la textura en este fotograma) -> cada 512 busquedas se vuelve a pedir.
			if (es == 3 && (e.reintento.fetch_add(1, std::memory_order_relaxed) & 511u) == 511u) {
				uint32_t tres = 3;
				if (e.estado.compare_exchange_strong(tres, 1u, std::memory_order_acq_rel)) g_tex_pedidas.fetch_add(1, std::memory_order_release);
			}
			return -1;
		}
		vista = e.vista.load(std::memory_order_relaxed);
		mu    = e.muestreador.load(std::memory_order_relaxed);
		TexUsada(e);
		return static_cast<int>(i);
	}
	// (12-10n) TABLA LLENA: log 20261210-080233-151 'tabla llena 63517' (88 de 110 draws por pase al juego): las entradas no
	// se soltaban nunca (sin cambio de mundo no hay vaciado) y la tabla de 16384 se llenaba con (T#, S#) de hace minutos
	// (16347 resueltas para 3794 vistas). Ahora la mas vieja de los 64 sondeos que lleve ~10 s sin usarse (ninguna lista en
	// vuelo la nombra: se ejecutan en pocos fotogramas) se reutiliza para esta clave.
	if (TexReemplazar(t, s, dim, k, vista, mu, por, static_cast<uint32_t>(k >> 40u) & (TexN - 1), i_out)) return i_out;
	g_tex_llena.fetch_add(1, std::memory_order_relaxed);
	if (por != nullptr) *por = 5;
	return -1;
}

// ---- (12-10j) VIDA DE LAS VISTAS DE TEXTURA (crash del driver en vkCmdPushDescriptorSetKHR, logs 20261210-053926-396 y
// 20261210-062234-521: GrabarDraws+0x660 lee obj->+0xf8 nulo y +0x1c8 = una VkImageView ya destruida). g_tex guarda la vista
// que la cache del emulador dio al resolver; si el emulador destruye esa imagen (Image::~Image -> destroyImageView), la
// entrada seguia "lista" y el hilo del juego grababa el descriptor empujado con la vista muerta (el driver la lee al GRABAR).
// Ahora ~Image llama a VistasMuertas ANTES de destruir sus vistas: las entradas que la usan vuelven a pedirse, sube g_tex_gen
// y espera (como mucho 20 ms) a que ningun hilo este grabando con vistas de g_tex. El hilo del juego marca g_grabando de la
// lectura de la vista hasta el final de la grabacion y, si g_tex_gen cambio, descarta sus listas sin asociarlas.
inline std::atomic<uint32_t> g_grabando {0};
inline std::atomic<uint64_t> g_tex_gen {0}, g_vistas_muertas {0}, g_vistas_espera_agotada {0};
inline void VistasMuertas(const uint64_t* v, size_t n) {
	if (n == 0) return;
	SombrasTex::VistasQuitar(v, n); // (12-10m) primero fuera de la tabla al momento; luego g_tex (orden: ver TexAlMomento)
	bool alguna = false;
	for (auto& e: g_tex) {
		if (e.estado.load(std::memory_order_acquire) != 2) continue;
		const uint64_t x = e.vista.load(std::memory_order_relaxed);
		for (size_t i = 0; i < n; ++i)
			if (v[i] != 0 && v[i] == x) {
				e.estado.store(1, std::memory_order_release);
				alguna = true;
				break;
			}
	}
	if (!alguna) return;
	g_vistas_muertas.fetch_add(1, std::memory_order_relaxed);
	g_tex_gen.fetch_add(1, std::memory_order_acq_rel);
	g_tex_pedidas.fetch_add(1, std::memory_order_release);
	for (uint32_t k = 0; g_grabando.load(std::memory_order_acquire) != 0; ++k) {
		if (k > 20000) {
			g_vistas_espera_agotada.fetch_add(1, std::memory_order_relaxed);
			break;
		}
		std::this_thread::sleep_for(std::chrono::microseconds(1));
	}
}

// ---- MALLA-NATIVA: el VkBuffer de un bloque ya preparado (dsSombrasNativas.inc: Buffer::Handle) ----
[[nodiscard]] uint64_t BufferHandle(void* gpu);

// ---- (12-07c) MALLAS ESCRITAS POR LA GPU (KYTY_RN_SOMBRAS_MALLAS_GPU=1, APAGADO) ----
// Log 20261207-054312-100: el 100 % de "vertices a cero/basura" son regiones que escribio la GPU (cero+GPU 665,
// basura+GPU 323, limpia 0): los vertices buenos estan en el VkBuffer de la cache de buferes del emulador, no en el
// backing. El hilo rn-mallas deja la malla en estado 4 (indices y UV ya en el bufer de mallas, sitio de los vertices
// reservado) y pide aqui la copia; el hilo de render (dsSombrasNativas.inc, RnsMallasGpu) la hace GPU->GPU con
// vkCmdCopyBuffer desde ObtainBuffer (sin pasar por la CPU ni esperar a la GPU) y, cuando ese tick termina, la da por
// lista (MallaGpuLista). Sin bufer en la cache: falla (motivo 1, sin reintento).
struct MallaGpu {
	uint32_t entrada;
	uint64_t va, bytes, dst;
};
[[nodiscard]] inline bool MallasGpuOn() {
	static const bool on = [] { const char* v = std::getenv("KYTY_RN_SOMBRAS_MALLAS_GPU"); return v != nullptr && (v[0] == '1' || v[0] == '2'); }();
	return on;
}
// (12-07h, KYTY_RN_SOMBRAS_MALLAS_GPU=2) Log 20261207-070348-399 ([rn-sombras-culpable], c3): los draws culpables tienen
// filas identidad + traslacion (vertices ya en el mundo) y su V# base ALTERNA entre fotogramas (0x3b968fe60 /
// 0x3b96482a0, mismo draw, mismos indices): mallas que la GPU reescribe en CADA fotograma (doble bufer). La cache las
// copiaba UNA vez: el nativo dibujaba la forma de otro momento. Con =2, las mallas escritas por la GPU que usa la lista
// se vuelven a copiar GPU->GPU en el punto de la lista (antes de ejecutarla, en su sitio del DCB: con los datos que la GPU
// acaba de escribir para este fotograma).
[[nodiscard]] inline bool MallasGpuRefresco() {
	static const bool on = [] { const char* v = std::getenv("KYTY_RN_SOMBRAS_MALLAS_GPU"); return v != nullptr && v[0] == '2'; }();
	return on;
}
// (12-08 sombras-ind) Los DRAW_INDEX_INDIRECT de las cascadas: KYTY_SOMBRAS_NATIVAS=1 (RenderNativo::SombrasIndOn). Sus 20
// bytes de argumentos se copian GPU->GPU (ObtainBuffer, como el refresco de mallas: por rangos contiguos, uno por tabla)
// al ANILLO DE ARGS, los ultimos 4 MiB del bufer de mallas (64 MiB, INDIRECT), en el punto de la lista antes de ejecutarla; la
// lista los dibuja con vkCmdDrawIndexedIndirect (cuenta, primer indice y vertice base de la GPU: el mismo LOD que el
// juego). El hilo del juego deja ademas en el sitio los args leidos de la memoria (CPU) por si la copia no se hace.
// Los MallaGpu de args llevan entrada = ArgsEntrada.
[[nodiscard]] inline bool IndOn() { // (lo mismo que RenderNativo::SombrasIndOn, para el hilo de render)
	static const bool on = [] {
		const char* b = std::getenv("KYTY_RN_SOMBRAS_IND");
		if (b != nullptr && b[0] == '0') return false;
		return NativasOn::Sombras() || (b != nullptr && b[0] == '1');
	}();
	return on;
}
constexpr uint32_t ArgsEntrada = 0xFFFFFFFFu;
constexpr uint64_t ArgsOff = 60ull << 20u, ArgsBytes = 4ull << 20u;
inline std::atomic<uint64_t> g_args_pos {0};
inline std::atomic<uint64_t> g_args_copias {0}, g_args_bytes {0};
// Reserva `bytes` (alineado a 16) en el anillo; devuelve el desplazamiento en el bufer de mallas.
[[nodiscard]] inline uint64_t ArgsReservar(uint64_t bytes) {
	bytes = (bytes + 15u) & ~15ull;
	if (bytes > ArgsBytes / 8u) return ~0ull;
	uint64_t p = g_args_pos.load(std::memory_order_relaxed);
	for (;;) {
		uint64_t ini = p % ArgsBytes;
		if (ini + bytes > ArgsBytes) ini = 0; // (no cabe al final: vuelta al principio)
		const uint64_t sig = p - (p % ArgsBytes) + (ini == 0 && p % ArgsBytes != 0 ? ArgsBytes : 0) + ini + bytes;
		if (g_args_pos.compare_exchange_weak(p, sig, std::memory_order_relaxed)) return ArgsOff + ini;
	}
}
inline std::mutex&            g_rf_mx = *new std::mutex;
inline std::vector<MallaGpu>* g_rf    = new std::vector<MallaGpu>[4]; // (por cascada: las de la ultima lista grabada)
inline std::atomic<uint64_t>  g_rf_copias {0};
// (12-07k) Log 20261207-092700-427 (c0 APAGADA tras el ALIAS: choques 1488 de 1960): g_rf[c] guardaba el refresco de la
// ULTIMA lista grabada de la cascada, no el de la lista que se ejecuta. c0 tiene varias instancias por fotograma (18906
// instancias, 4909 listas) y las descartadas tambien lo pisaban: la lista ejecutada recopiaba los vertices de OTRA
// instancia (con ALIAS, otro V# en el mismo sitio del bufer de mallas) -> geometria/cobertura/"sesgo" en c0. Ahora el
// refresco va con el PAQUETE de su lista (el del punto/tramo registrado) y el hilo de render toma exactamente el suyo.
inline std::unordered_map<uint64_t, std::vector<MallaGpu>>& g_rf_por_paquete = *new std::unordered_map<uint64_t, std::vector<MallaGpu>>;
inline void RfGuardar(const uint32_t* paquete, std::vector<MallaGpu>&& v) {
	std::lock_guard lk(g_rf_mx);
	if (g_rf_por_paquete.size() > 2048u) g_rf_por_paquete.clear(); // (puntos que nunca llegaron)
	if (v.empty()) g_rf_por_paquete.erase(reinterpret_cast<uint64_t>(paquete));
	else g_rf_por_paquete[reinterpret_cast<uint64_t>(paquete)] = std::move(v);
}
[[nodiscard]] inline std::vector<MallaGpu> RfTomar(const uint32_t* paquete) {
	std::lock_guard lk(g_rf_mx);
	auto it = g_rf_por_paquete.find(reinterpret_cast<uint64_t>(paquete));
	if (it == g_rf_por_paquete.end()) return {};
	return it->second; // (copia: el mismo punto puede mirarse otra vez; RfGuardar lo reemplaza con la lista siguiente)
}
// (12-07i) Log 20261207-071255-462: 76.889 recopias con =2 (todas las mallas escritas por la GPU, cada fotograma, con un
// ObtainBuffer cada una en el hilo de render). Solo hay que recopiar las DINAMICAS: el mismo draw (indices: ibase, inicio,
// cuenta) con un V# base distinto al de la vez anterior (doble bufer que la GPU reescribe, c3: 0x3b968fe60 / 0x3b96482a0).
// Las escritas una vez (carga) se quedan con la primera copia.
inline std::atomic<uint64_t>  g_rf_dinamicas {0};
inline std::atomic<uint64_t>  g_rf_reescritas {0}; // (sombras24) mallas recopiadas por escritura reciente de la GPU en su sitio
// (12-07j) Alias de mallas dinamicas (KYTY_RN_SOMBRAS_ALIAS, APAGADO por defecto hasta validar; =1 lo enciende, requiere MALLAS_GPU=2): draws
// servidos con la entrada de los mismos indices y su V# de este fotograma; choques = misma entrada con dos V# en una lista.
inline std::atomic<uint64_t>  g_alias_usadas {0}, g_alias_choque {0};
[[nodiscard]] inline bool AliasOn() {
	static const bool on = [] { const char* v = std::getenv("KYTY_RN_SOMBRAS_ALIAS"); return v != nullptr && v[0] == '1'; }();
	return on;
}
// (12-07i) Comparaciones buenas seguidas por cascada (hilo de render): con muchas, el control de SUSTITUIR se espacia.
inline std::atomic<uint32_t>  g_ok_seguidas[4] {};
// (12-07i) Ahorro: ns del hilo de render por tramo emulado (de inicio a fin, al verificar) y por tramo sustituido.
inline std::atomic<uint64_t>  g_ns_emu[4] {}, g_n_emu[4] {}, g_ns_sus[4] {}, g_n_sus[4] {};
// (12-08e) draws de los tramos emulados medidos (los de su lista de control: del primer draw descrito al corte, todos
// descritos): coste del emulador POR DRAW = g_ns_emu / g_draws_emu (el ahorro de [sombras-cascadas] sale de ahi).
inline std::atomic<uint64_t>  g_draws_emu[4] {};
inline std::mutex&            g_mg_mx   = *new std::mutex;
inline std::vector<MallaGpu>& g_mg_cola = *new std::vector<MallaGpu>;
inline std::atomic<uint64_t>  g_mg_pedidas {0}, g_mg_copiadas {0}, g_mg_sin_bufer {0};
void MallaGpuLista(uint32_t entrada, bool ok); // (rn-sombras.cpp)
[[nodiscard]] bool MallaEnVuelo(uint32_t entrada); // (sombras33, rn-sombras.cpp: estado 4)

// ---- medida (hilo del juego) ----
enum Cuenta : uint32_t {
	CInstancias, CGrabadas, CDraws, COmitidos, CSinMalla, CSinDyn, CSinVk, CSinCamara, CSinLista, CDescartadas,
	CSustituibles, CTramos, CGrabNs,
	CSubidas,     // (12-03) mallas sin MALLA-NATIVA subidas al anillo del hilo (indices + vertices usados)
	CSubidaBytes,
	CFrag,        // (F2c) draws grabados con gpu_rn_sombras_ps.frag (PS que descarta)
	CSinTextura,  // (F2c) draws omitidos: su textura aun no la resolvio el hilo de render (o no se puede)
	CSinUv,       // (F2c) draws omitidos: la UV en un formato que no se sabe leer
	CTarde,       // (12-03) listas abandonadas: grabarlas pasaba del tope (KYTY_RN_SOMBRAS_TOPE_US, 1000 us)
	CAmbitoNs,    // (12-03) apertura -> cierre del ambito (el trabajo del propio juego; CGrabNs es solo lo nuestro al cerrar)
	CApagadas,    // (12-03) instancias no grabadas: su cascada esta apagada (imagen distinta)
	CRasPorDraw,  // (12-03) cambios de rasterizado (cull/cara/sesgo) por draw tomados de su DCB
		COtroHilo,    // (12-03) ambito cerrado en otro hilo que el que abrio la lista: no se graba (su pool es de otro hilo)
		CVertCero,    // (12-03) mallas con todos los vertices a cero en la memoria del juego (escritos por la GPU): no se dibujan
		CRasSinModo,  // (12-07b) draws grabados sin PA_SU_SC_MODE_CNTL en su DCB: cull/cara del estado publicado (otro draw)
		CRasSinSesgo, // (12-07b) draws grabados sin los 6 PA_SU_POLY_OFFSET_*: sesgo del estado publicado (otro draw)
		CNsAntes, CNsMallas, CNsGrabar, // (12-03) grabar al cerrar por partes (ns): hasta el 1er draw, mallas, comandos
		CFirmaNueva,  // (12-08) listas NO sustituidas: algun draw con estado (VS/PS/rasterizado/indices) nunca comparado bien
		CFirmaOk,     // (12-08) listas sustituidas con todas las firmas de draw ya aprobadas por una comparacion buena
		CIndDescritos, // (12-08 sombras-ind) DRAW_INDEX_INDIRECT descritos (van a la lista)
		CIndGrabados,  // (12-08 sombras-ind) grabados con vkCmdDrawIndexedIndirect
		CIndSinArgs,   // (12-08 sombras-ind) omitidos: sin sitio en el anillo de args
		CDrawsVistos,  // (12-08 [sombras-cascadas]) todos los draws del ambito (descritos o no)
		CDrawsSus,     // (12-08 [sombras-cascadas]) draws dentro de tramos sustituidos (nativos, sin traducir)
		CRecortadas,   // (12-08c) listas acortadas hasta el primer draw sin malla (antes: descartadas enteras)
		// (12-08d TRAMOS) varios tramos por cascada: lo que corta un tramo (hueco: ese draw lo hace el emulador en su sitio)
		CTramosExtra,  // tramos de mas (2o, 3o, ...) por instancia
		CHuecoDesc,    // draw no descrito (PS desconocido, VS de skinning, tabla ilegible, posicion no float3)
		CHuecoRaro,    // paquete no reproducible (copia, paso, dispatch) u otro bloque de la DCB entre dos draws
		CHuecoCam,     // draw con otra camara que el primero
		CHuecoMalla,   // draw descrito sin malla / textura / args listos este fotograma (pedidos al hilo rn-mallas)
		CHuecoPegado,  // DRAW_INDEX_INDIRECT pegado a otro (el emulador los junta en una tanda: no puede abrir tramo)
		CHuecoTope,    // draws tras el tope de tramos por instancia
		CAbSin,        // (12-08f) instancias dejadas al emulador por una ventana SIN del A/B del ahorro real (sombras-ab-real.h)
		// (sombras16) VS2
		CVs2Vistos,    // draws VS2 descritos que llegan a OnDraw
		CVs2Fuera,     // VS2 dejados al emulador: VS2 vetado en la cascada, o sin validar en una instancia que se sustituye
		CVs2Grabados,  // VS2 grabados en una lista (control o tramo)
		CVs2Sus,       // VS2 dentro de tramos sustituidos
		CVs2SinMalla,  // VS2 sin sus flujos / indices en la cache de mallas este fotograma (pedidos)
		CVs2SinTex,    // VS2 sin sus texturas del VS resueltas
		CVs2Neg,       // VS2 con flujo de la camara (fd43f583, descompresion) e indices negativos en su IB: el emulador
		CVs2Control,   // instancias de control para validar el VS2 (cascada ya validada)
		CVs2Grande,    // (sombras17) VS2 con un flujo de > 16 MiB que no se pudo acotar a sus indices (args ilegibles, > 16 MiB aun)
		CVaciando,     // (sombras17) instancias dibujadas por el emulador mientras se vacia la cache de mallas / texturas
		CBloqueada,    // (sombras22) instancias al emulador por fallo despues de validada (hasta el proximo evento / reiniciar)
		CVs2Recopia,   // (sombras19) recopias GPU->GPU pedidas para indices / flujos VS2 escritos por la GPU
		CVs2Releido,   // (sombras19) VS2 cuyos datos (UBO) cambiaron entre describir y cerrar el ambito (se usan los de cerrar)
		CVs2ReleerMal, // (sombras19) VS2 que al cerrar ya no se describen igual (flujos/texturas distintos): se quedan los de antes
	Cuentas
};
inline std::atomic<uint64_t> g_c[4][Cuentas] {};
// ---- (sombras16) validacion del VS2 por cascada (hilo de render: RnsPoll con las comparaciones de control cuya lista
// llevaba draws VS2; esas comparaciones NO cuentan para apagar la cascada, solo para el VS2):
//   validado tras 8 buenas seguidas con VS2 (desde ahi los VS2 van tambien en los tramos sustituidos);
//   vetado (toda la partida en esa cascada; el resto sigue igual) tras 3 malas seguidas con VS2. Una mala con el VS2 ya
//   validado lo devuelve a "sin validar" (vuelve a necesitar 8 buenas).
inline std::atomic<bool>     g_vs2_proven[4] {}, g_vs2_veto[4] {};
// (sombras17) por que se veto (1: 3 comparaciones malas seguidas, para toda la partida; 2: tope de instancias de control sin
// validarse -se vuelve a probar tras un cambio de mundo, hasta 3 veces-), y el contador de control desde el ultimo reintento
inline std::atomic<uint32_t> g_vs2_veto_por[4] {}, g_vs2_reintentos[4] {};
inline std::atomic<uint64_t> g_vs2_control_base[4] {};
inline std::atomic<uint32_t> g_vs2_ok_run[4] {}, g_vs2_mal_run[4] {};
inline std::atomic<uint64_t> g_vs2_cmp_ok[4] {}, g_vs2_cmp_mal[4] {}, g_vs2_visto_fot[4] {};
inline void Suma(uint32_t c, Cuenta k, uint64_t n = 1) {
	if (c < 4) g_c[c][k].fetch_add(n, std::memory_order_relaxed);
}

} // namespace RnSombras
