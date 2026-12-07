#pragma once
// (RENDER-NATIVO F3a/F3b, 12-03) KYTY_RN_PREPASO=1 (APAGADO por defecto; "KYTY_RN_PREPASO_AB=1" en una ventana de
// KYTY_CONVAR_AB lo enciende solo ahi). La PROFUNDIDAD PREVIA ("DepthPrePass") descrita entera en el hilo del juego y
// GRABADA EN VULKAN en ese mismo hilo (el job de 0xa04ed0 que la graba, con su pool de rn-envio), como las cascadas de
// rn-sombras. Necesita KYTY_RENDER_NATIVO (la lista, con DepthPrePass en KYTY_RENDER_NATIVO_PASES) y KYTY_RN_ENVIO
// (HIBRIDO). Solo VERIFICAR: la lista dibuja en una imagen PROPIA (A) y el hilo de render la compara pixel a pixel con
// la profundidad del emulador al cerrarse el ambito (B). La imagen del juego NO cambia.
//
// Ghidra (projelf_par1, 01.007.000):
//  - 0xa0a370 RenderDepth (listas): ScopeBegin(0x999220, ctx, 3, "DepthPrePass"); SetRenderTargets 0x912080 desde
//    params[7]+0xc08..0xc50; ctx+0x1d8..0x200 = 3 descriptores (_DAT_02f0a5f8+0x188/0x198/0x1a8, o +0x168 / +0x128 por
//    vista); SetDepthStencil 0x911ab0(ctx, _DAT_02f0a5f8+0x218, 0xff); params[0x27] = 1 / 9 / 0xb (valor de stencil de
//    cada lista); 0xab57d0 listas 0, 1, 2, 3, 4 (draws DrawIndexOffset 0x914360 -> 0x1d0b070), VirtualGeo 0xa57af0 x2,
//    particulas 0xa9c7d0. 0xa0a630 = lo mismo con XPR 0xab6080 (0x28, 0x29, 0x2a: DrawIndexIndirect con argumentos e
//    indices escritos por la GPU (XPR Index Cull 0xab6540): NO descriptibles en esta fase). 0xa13110 / 0xa13320 = los
//    bloqueadores de particulas / lluvia (otros RT: params[7]+0x1388..0x13d0).
//  - La camara: el VS de profundidad lee lista[1] (bufer de camara de 0x720 B) que NO se rellena en la DCB del pase: la
//    copia lineal 0x912e60 que lo rellena la hace 0xa00eb0 en la DCB de la vista (0xa0eb80 en 0xa0eee4) ANTES de lanzar
//    los jobs de profundidad (0xa0eb80 -> 0xa090e0 en 0xa0f25f -> 0xa04ed0). Por eso hay un REGISTRO GLOBAL de copias
//    lineales (destino -> origen, lo anota el gancho del emulador de 0x912e60, loader/demonsSoulsCopy.cpp, hilo del
//    juego que graba la vista): el origen (la vista, memoria de CPU) se lee al grabar (Lee), como en las sombras.
//
// Descripcion F3a por draw (rn-prepaso.cpp, Describir): DrawIndexOffset con indices (INDEX_BASE + VGT_INDEX_TYPE) de
// su DCB; VS por CONTENIDO (los 4 VS de profundidad ya recompilados: gpu_ds_sombras.vert 121 dw y gpu_rn_sombras.vert
// instanciados); PS nulo o de fundido con su interruptor a 0 (no descarta); DB_DEPTH_CONTROL y PA_SU_SC_MODE_CNTL de
// su DCB (no heredados), sin poly offset ni stencil TEST (stencil de escritura: no se compara en esta fase); camara
// por el registro. El estado dinamico (viewport, scissor, depth test/write/compare, cull/cara) lo resuelve el emulador
// (renderDraw: lo publica por "variante" = clave de esos registros) y se usa el del fotograma anterior.
//
// Linea "[rn-prepaso]" cada 10 s (hilo de render): instancias, listas grabadas, draws descritos / omitidos por motivo,
// VERIFICAR (iguales %, nativo mas cerca = ERROR, emulado mas cerca = cobertura que falta), y el INVENTARIO por
// contenido de VS/PS de DepthPrePass y GBuffer (por tipo de draw) para las fases siguientes.
#include <atomic>
#include <cstdint>
#include <cstring>
#include <cstdlib>
#include <x86intrin.h>

namespace RenderNativo {
struct Shadow;
}

namespace RnPrepaso {

// ---- interruptor (rn-prepaso.cpp) ----
[[nodiscard]] int  Modo();   // 0 apagado, 1 verificar
[[nodiscard]] bool Activo(); // modo != 0, ventana A/B incluida, rn-envio listo e hibrido

// ---- hilo del juego (render-nativo.h; `cap` = indice de la captura) ----
// `gbuffer`: el pase es "GBuffer" (solo inventario de VS/PS); si no, "DepthPrePass" (descripcion + grabacion).
void OnOpen(uint32_t cap, bool gbuffer, const uint32_t* cmd_inicio);
void OnDraw(uint32_t cap, const RenderNativo::Shadow& s, const uint32_t* packet, uint32_t len);
void OnClose(uint32_t cap, const uint32_t* cmd_fin);
void OnAbort(uint32_t cap);

// (solo tools/rn/f3b-test.cpp, sin el codigo real de los .csdr: un VS de prueba que cuenta como gpu_ds_sombras.vert; 0 = nada)
inline uint64_t g_vs_prueba_fnv = 0;
inline uint32_t g_vs_prueba_dw  = 0;

// ---- registro global de copias lineales (0x912e60): destino -> origen ----
// Lo escribe el gancho del emulador de la copia lineal (hilo del juego que graba esa DCB), solo las de 0x720..0x1000 B
// (bufer de camara) y solo con KYTY_RN_PREPASO puesto; lo leen los hilos que graban los pases.
inline std::atomic<bool> g_copias_on {false};
struct Copia {
	std::atomic<uint64_t> dst {0};
	std::atomic<uint32_t> seq {0}; // (impar mientras se escribe)
	uint64_t              src   = 0;
	uint32_t              bytes = 0;
};
constexpr uint32_t CopiasN = 256;
inline std::atomic<uint64_t> g_copias_notas {0}; // (copias anotadas: si son muchas, el registro se pisa)
inline Copia       g_copias[CopiasN];
inline std::atomic_flag g_copias_lock = ATOMIC_FLAG_INIT; // (escritores: pocas copias de camara por fotograma)
[[nodiscard]] inline uint32_t CopiaSlot(uint64_t a) { return static_cast<uint32_t>(((a >> 4u) * 0x9E3779B97F4A7C15ull) >> 56u); }
inline void NotaCopia(uint64_t dst, uint64_t src, uint64_t bytes) {
	if (!g_copias_on.load(std::memory_order_relaxed) || bytes < 0x720u || bytes > 0x1000u || dst == 0 || src == 0) return;
	// (direccion abierta, 8 intentos; si no hay sitio se pisa la primera)
	g_copias_notas.fetch_add(1, std::memory_order_relaxed);
	while (g_copias_lock.test_and_set(std::memory_order_acquire)) _mm_pause();
	const uint32_t i0 = CopiaSlot(dst);
	uint32_t       i  = i0;
	for (uint32_t k = 0; k < 8; ++k) {
		const uint32_t j = (i0 + k) & (CopiasN - 1);
		const uint64_t d = g_copias[j].dst.load(std::memory_order_relaxed);
		if (d == dst || d == 0) {
			i = j;
			break;
		}
	}
	Copia&         c  = g_copias[i];
	const uint32_t s0 = c.seq.load(std::memory_order_relaxed);
	c.seq.store(s0 | 1u, std::memory_order_relaxed);
	std::atomic_thread_fence(std::memory_order_release);
	c.dst.store(dst, std::memory_order_relaxed);
	c.src   = src;
	c.bytes = static_cast<uint32_t>(bytes);
	std::atomic_thread_fence(std::memory_order_release);
	c.seq.store((s0 | 1u) + 1u, std::memory_order_release);
	g_copias_lock.clear(std::memory_order_release);
}
[[nodiscard]] inline bool BuscarCopia(uint64_t dst, uint64_t& src, uint32_t& bytes) {
	const uint32_t i0 = CopiaSlot(dst);
	for (uint32_t k = 0; k < 8; ++k) {
		const Copia& c = g_copias[(i0 + k) & (CopiasN - 1)];
		for (int t = 0; t < 3; ++t) {
			const uint32_t s0 = c.seq.load(std::memory_order_acquire);
			if ((s0 & 1u) != 0) continue;
			if (c.dst.load(std::memory_order_relaxed) != dst) break;
			src   = c.src;
			bytes = c.bytes;
			std::atomic_thread_fence(std::memory_order_acquire);
			if (c.seq.load(std::memory_order_relaxed) == s0) return true;
		}
	}
	return false;
}

// ---- las imagenes de profundidad de los pases (ranura = direccion DB_Z_WRITE_BASE) ----
constexpr uint32_t Slots = 4;
inline std::atomic<uint64_t> g_slot_z[Slots] {};
// La ranura de la profundidad `z` (la reserva si es nueva; Slots si no cabe).
[[nodiscard]] inline uint32_t SlotDeZ(uint64_t z) {
	if (z == 0) return Slots;
	for (uint32_t i = 0; i < Slots; ++i)
		if (g_slot_z[i].load(std::memory_order_acquire) == z) return i;
	for (uint32_t i = 0; i < Slots; ++i) {
		uint64_t libre = 0;
		if (g_slot_z[i].compare_exchange_strong(libre, z, std::memory_order_acq_rel)) return i;
		if (libre == z) return i;
	}
	return Slots;
}

// ---- lo que publica el hilo de render ----
struct Vk {
	std::atomic<uint64_t> pipeline {0}, pipeline_inst {0}, layout {0}; // (de la ranura: con su formato)
	std::atomic<uint64_t> a_view {0};                                   // (la imagen propia A, profundidad[+stencil])
	std::atomic<uint32_t> ancho {0}, alto {0}, stencil {0};
};
inline Vk g_vk[Slots];
// El estado dinamico que el emulador resolvio, por variante = clave de los registros que lo deciden (Clave).
[[nodiscard]] inline uint32_t Clave(bool stencil, bool z, bool zw, uint32_t zfunc, bool cf, bool cb, bool face, bool pf, bool pb) {
	return (stencil ? 1u : 0u) | (z ? 2u : 0u) | (zw ? 4u : 0u) | (zfunc & 7u) << 3u | (cf ? 1u << 6u : 0u) |
	       (cb ? 1u << 7u : 0u) | (face ? 1u << 8u : 0u) | (pf ? 1u << 9u : 0u) | (pb ? 1u << 10u : 0u) | 1u << 31u;
}
// La misma clave desde los registros en bruto de la DCB (pm4.h: DB_DEPTH_CONTROL bits 0..6, PA_SU_SC_MODE_CNTL 0..2, 11, 12).
[[nodiscard]] inline uint32_t ClaveRegs(uint32_t db_depth_control, uint32_t pa_su_sc_mode_cntl) {
	return Clave((db_depth_control & 1u) != 0, (db_depth_control >> 1u & 1u) != 0, (db_depth_control >> 2u & 1u) != 0,
	             db_depth_control >> 4u & 7u, (pa_su_sc_mode_cntl & 1u) != 0, (pa_su_sc_mode_cntl >> 1u & 1u) != 0,
	             (pa_su_sc_mode_cntl >> 2u & 1u) != 0, (pa_su_sc_mode_cntl >> 11u & 1u) != 0, (pa_su_sc_mode_cntl >> 12u & 1u) != 0);
}
struct Dyn {
	float    vp[6] {};
	int32_t  sc[4] {};
	uint32_t depth_test = 0, depth_write = 0, depth_compare = 0, bias_enable = 0;
	float    bias_constant = 0, bias_clamp = 0, bias_slope = 0;
	uint32_t cull = 0, face = 0; // (VkCullModeFlags / VkFrontFace)
};
constexpr uint32_t           Variantes = 4;
inline Dyn                   g_dyn[Slots][Variantes];
inline std::atomic<uint32_t> g_dyn_clave[Slots][Variantes] {};
inline std::atomic<uint32_t> g_dyn_seq[Slots][Variantes] {};
inline std::atomic<uint32_t> g_dyn_target {0xFFu}; // (ranura cuyos draws estan en curso en el hilo de render)
// renderDraw.cpp (hilo de render): el estado de un draw de la ranura en curso.
inline void PublicarDyn(uint32_t s, uint32_t clave, const Dyn& d) {
	if (s >= Slots) return;
	uint32_t v = Variantes;
	for (uint32_t i = 0; i < Variantes && v == Variantes; ++i)
		if (g_dyn_clave[s][i].load(std::memory_order_relaxed) == clave) v = i;
	for (uint32_t i = 0; i < Variantes && v == Variantes; ++i)
		if (g_dyn_clave[s][i].load(std::memory_order_relaxed) == 0) v = i;
	if (v == Variantes) return; // (mas de 4 variantes: las demas no se describen)
	const uint32_t s0 = g_dyn_seq[s][v].load(std::memory_order_relaxed);
	g_dyn_seq[s][v].store(s0 | 1u, std::memory_order_relaxed);
	std::atomic_thread_fence(std::memory_order_release);
	g_dyn[s][v] = d;
	std::atomic_thread_fence(std::memory_order_release);
	g_dyn_seq[s][v].store((s0 | 1u) + 1u, std::memory_order_release);
	g_dyn_clave[s][v].store(clave, std::memory_order_release);
}
[[nodiscard]] inline bool LeerDyn(uint32_t s, uint32_t clave, Dyn& out) {
	if (s >= Slots) return false;
	for (uint32_t v = 0; v < Variantes; ++v) {
		if (g_dyn_clave[s][v].load(std::memory_order_acquire) != clave) continue;
		for (int t = 0; t < 4; ++t) {
			const uint32_t s0 = g_dyn_seq[s][v].load(std::memory_order_acquire);
			if (s0 == 0) return false;
			if ((s0 & 1u) != 0) continue;
			out = g_dyn[s][v];
			std::atomic_thread_fence(std::memory_order_acquire);
			if (g_dyn_seq[s][v].load(std::memory_order_relaxed) == s0) return true;
		}
		return false;
	}
	return false;
}

// ---- puntos que el hilo de render acompana (direccion del paquete -> que es) ----
enum Tipo : uint32_t { TInicio = 0, TFin = 1 };
struct Punto {
	std::atomic<uint64_t> key {0}; // 0 libre, 1 ocupado
	uint32_t              slot = 0, tipo = 0, draws = 0, clave = 0;
	uint64_t              tsc = 0;
};
constexpr uint32_t           PuntosN = 64;
inline Punto                 g_puntos[PuntosN];
inline std::atomic<uint32_t> g_puntos_n {0};
[[nodiscard]] inline uint32_t PuntoSlot(uint64_t a) { return static_cast<uint32_t>(((a >> 2u) * 0x9E3779B97F4A7C15ull) >> 58u); }
inline bool Registrar(const uint32_t* paquete, uint32_t slot, uint32_t tipo, uint32_t draws, uint32_t clave) {
	const auto a = reinterpret_cast<uint64_t>(paquete);
	for (uint32_t k = 0, i = PuntoSlot(a); k < 8; ++k, i = (i + 1) & (PuntosN - 1)) {
		uint64_t libre = 0;
		bool     viejo = false;
		if (!g_puntos[i].key.compare_exchange_strong(libre, 1, std::memory_order_acquire)) {
			if (libre <= 1 || __rdtsc() - g_puntos[i].tsc < 3000000000ull) continue;
			if (!g_puntos[i].key.compare_exchange_strong(libre, 1, std::memory_order_acquire)) continue;
			viejo = true; // (su DCB no se recorrio: se pisa)
		}
		g_puntos[i].slot = slot, g_puntos[i].tipo = tipo, g_puntos[i].draws = draws, g_puntos[i].clave = clave;
		g_puntos[i].tsc = __rdtsc();
		if (!viejo) g_puntos_n.fetch_add(1, std::memory_order_relaxed);
		g_puntos[i].key.store(a, std::memory_order_release);
		return true;
	}
	return false;
}
[[nodiscard]] inline bool Mirar(const uint32_t* paquete, bool quitar, uint32_t* slot, uint32_t* tipo, uint32_t* draws, uint32_t* clave) {
	if (g_puntos_n.load(std::memory_order_relaxed) == 0) return false;
	const auto a = reinterpret_cast<uint64_t>(paquete);
	for (uint32_t k = 0, i = PuntoSlot(a); k < 8; ++k, i = (i + 1) & (PuntosN - 1)) {
		auto& p = g_puntos[i];
		if (p.key.load(std::memory_order_acquire) != a) continue;
		*slot = p.slot, *tipo = p.tipo, *draws = p.draws, *clave = p.clave;
		if (quitar) {
			g_puntos_n.fetch_sub(1, std::memory_order_relaxed);
			p.key.store(0, std::memory_order_release);
		}
		return true;
	}
	return false;
}

// ---- medida (hilos del juego; la linea la escribe el hilo de render) ----
enum Cuenta : uint32_t {
	CInstancias, CGrabadas, CDraws, CDescritos, COmitidos, CSinMalla, CSinDyn, CSinVk, CSinCamara, CSinLista, CDescartadas,
	CGrabNs, CSubidas, CSubidaBytes,
	Cuentas
};
inline constexpr const char* CuentaNombres[Cuentas] = {
    "instancias", "grabadas", "draws_grabados", "descritos", "omitidos", "sin_malla", "sin_estado_dinamico", "sin_vulkan",
    "sin_camara", "sin_lista", "descartadas", "grab_ns", "subidas", "subida_bytes"};
inline std::atomic<uint64_t> g_c[Cuentas] {};
// (12-07, KYTY_RN_PREPASO_RELEER=1, APAGADO) Leccion de rn-sombras (log 20261207-063336-447): el juego escribe las filas de
// objetos DESPUES del paquete del draw. Al cerrar el ambito se releen fila (+t3) y el interruptor de fundido de cada draw:
// [0] filas iguales, [1] cambiadas (se usa la de ahora), [2] ilegibles (el draw se omite), [3] fundido encendido al cerrar (se omite).
inline std::atomic<uint64_t> g_releer[4] {};
[[nodiscard]] inline bool Releer() {
	static const bool on = [] { const char* v = std::getenv("KYTY_RN_PREPASO_RELEER"); return v != nullptr && v[0] == '1'; }();
	return on;
}
inline void Suma(Cuenta k, uint64_t n = 1) { g_c[k].fetch_add(n, std::memory_order_relaxed); }
// Por que un draw de DepthPrePass no se describe (F3a).
enum Motivo : uint32_t {
	MOk, MNoIndexado, MVsOtro, MVsIlegible, MPsDesconocido, MPsFundido, MPsSinDatos, MSinTabla, MTablaIlegible, MSinIndices,
	MSinTipoIndice, MSinCamara, MEstadoHeredado, MStencilTest, MPolyOffset, MSinZ, MSlotLleno,
	Motivos
};
inline constexpr const char* MotivoNombres[Motivos] = {
    "COMPLETA",        "no_indexado (XPR/VirtualGeo)", "vs_otro",   "vs_ilegible", "ps_desconocido", "ps_fundido_activo",
    "ps_sin_datos",    "sin_tabla",                     "tabla_ilegible", "sin_indices", "sin_tipo_indice", "sin_camara",
    "estado_heredado", "stencil_test",                  "poly_offset", "sin_z",     "ranuras_llenas"};
inline std::atomic<uint64_t> g_motivo[Motivos] {};

// Inventario por contenido (FNV-1a 64 hasta s_endpgm + dwords) de los programas de DepthPrePass / GBuffer, por tipo de draw.
enum Inv : uint32_t { IPrepasoVs, IPrepasoPs, IGbufferVs, IGbufferPs, Invs };
inline constexpr const char* InvNombres[Invs] = {"DepthPrePass VS", "DepthPrePass PS", "GBuffer VS", "GBuffer PS"};
struct Visto {
	std::atomic<uint64_t> hash {0};
	std::atomic<uint64_t> n_offset {0}, n_xpr {0}, n_otro {0};
	uint32_t              dw = 0;
};
constexpr uint32_t VistosN = 128;
inline Visto       g_inv[Invs][VistosN];
inline std::atomic<uint64_t> g_inv_total[Invs] {}, g_inv_lleno[Invs] {};
inline void NotaInv(Inv t, uint64_t h, uint32_t dw, uint32_t kind /*0 offset, 1 xpr, 2 otro*/) {
	g_inv_total[t].fetch_add(1, std::memory_order_relaxed);
	for (uint32_t k = 0, i = static_cast<uint32_t>(h % VistosN); k < VistosN; ++k, i = (i + 1) % VistosN) {
		Visto&   v   = g_inv[t][i];
		uint64_t cur = v.hash.load(std::memory_order_acquire);
		if (cur == 0 && v.hash.compare_exchange_strong(cur, ~uint64_t {0}, std::memory_order_acq_rel)) {
			v.dw = dw;
			v.hash.store(h, std::memory_order_release);
			cur = h;
		}
		if (cur == h) {
			(kind == 0 ? v.n_offset : kind == 1 ? v.n_xpr : v.n_otro).fetch_add(1, std::memory_order_relaxed);
			return;
		}
	}
	g_inv_lleno[t].fetch_add(1, std::memory_order_relaxed);
}
// La linea del inventario y de las cuentas del hilo del juego (la llama el hilo de render en su informe).
void Informe();

} // namespace RnPrepaso
