// (RENDER-NATIVO F2b) Las cascadas de sombras grabadas en Vulkan en el hilo del juego. Ver native/rn/rn-sombras.h.
// Este archivo: la parte del hilo del juego (captura -> lista de rn-envio -> punto o tramo) y la linea [rn-sombras]
// de la grabacion. La parte del hilo de render (imagenes A/B, comparacion, sustitucion) esta en
// graphics/host_gpu/renderer/dsSombrasNativas.inc (reutiliza DsNatInit: pipeline de gpu_ds_sombras.vert y compute de
// comparacion).
#include "native/rn/rn-sombras.h"
#include "native/rn/rn-sombras-puras.h" // (sombras-puras =2)

#include "native/rn/render-nativo.h"
#include "native/rn/rn-envio.h"
#include "native/rn/rn-escritas-gpu.h" // (sombras24)
#include "local/malla-nativa.h"
#include "local/sombras-ab-real.h" // (12-08f: ahorro real CON/SIN)
#include "local/port-live.h"       // (sombras-ajustes: texturas / filtrado del emulador, vigilados)
#include "kernel/memory.h"         // (sombras-ajustes: NativeGuardedRead del objeto de ajustes)

#include <algorithm>
#include <array>
#include <chrono>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <vector>
#include <unordered_map>
#include <condition_variable>
#include <memory>
#include <type_traits>
#include <mutex>
#include <thread>

namespace SombrasPuras { void Instalar(); } // (rn-sombras-puras.cpp)
namespace Libs::Graphics::Gen5 { uint32_t* SombrasPurasMarca(void* cb, const uint32_t* body, uint32_t n); } // (agc.cpp)
namespace RnSombras {

namespace {
std::atomic<int>  g_modo {-1};
std::atomic<int>* g_ab_slot = nullptr;
bool              g_ab      = false;

[[gnu::noinline]] int LeerModo() {
	const char* v  = std::getenv("KYTY_RN_SOMBRAS");
	const char* ab = std::getenv("KYTY_CONVAR_AB");
	int         m  = (v != nullptr && (v[0] == '1' || v[0] == '2')) ? v[0] - '0' : 0;
	// (12-08) KYTY_SOMBRAS_NATIVAS=1: el interruptor unico de la prueba = modo 2 (VERIFICAR hasta validar, luego SUSTITUIR
	// con control 1/16..1/128 y firma por lista). Apagado por defecto.
	if (NativasOn::Sombras()) m = 2; // (12-08e: encendidas por defecto desde el lanzador; =0 las apaga: local/nativas-on.h)
	// (12-03) KYTY_RN_SOMBRAS_SUSTITUIR=1: modo 2 (SUSTITUIR en las cascadas validadas; las demas VERIFICAR)
	if (const char* sv = std::getenv("KYTY_RN_SOMBRAS_SUSTITUIR"); sv != nullptr && sv[0] == '1' && (m != 0 || (ab != nullptr && std::strstr(ab, "KYTY_RN_SOMBRAS_AB") != nullptr))) m = 2;
	g_ab           = ab != nullptr && std::strstr(ab, "KYTY_RN_SOMBRAS_AB") != nullptr;
	if (m == 0 && g_ab) m = 1;
	int esperado = -1;
	if (g_modo.compare_exchange_strong(esperado, m, std::memory_order_relaxed)) {
		if (m != 0) {
			std::printf("[rn-sombras] KYTY_RN_SOMBRAS=%d: cascadas de sombras grabadas en Vulkan en el hilo del juego (rn-envio) "
			            "%s%s\n",
			            m, m == 1 ? "+ VERIFICAR contra la capa del emulador (la imagen es la de siempre)"
			                      : "+ SUSTITUIR el tramo en las cascadas validadas (experimental)",
			            g_ab ? "; solo en las ventanas KYTY_RN_SOMBRAS_AB de KYTY_CONVAR_AB" : "");
			std::fflush(stdout);
		}
		return m;
	}
	return esperado;
}

// Lo de cada captura abierta (indice de render-nativo; la toca solo el hilo que graba esa DCB).
struct Dibujo {
	const uint32_t* paquete; // (su paquete en la DCB: en =2 solo van en la lista los del tramo)
	uint64_t vbase, ibase;
	uint32_t vbytes, icount, istart, index32, vs;
	float    push[16];
	uint64_t obj_addr; // (12-07d) direccion de las 12 floats de push[0..11] en la memoria del juego
	uint64_t t3_addr;  // (12-07g) direccion de push[12..15] (VS no instanciado: lista[3]+0x14)
	uint32_t snap[9], snap_mask; // (12-07e) registros de Describe (RenderNativo::Redescribir)
	int32_t  snap_i32;
	uint64_t cam_src, cam_dst;
	uint32_t ras_ok, ras_modo, ras_pof[6], ras_pof_mask; // (12-03: rasterizado de este draw; ver RenderNativo::Rec)
	const uint32_t* ras_src[7]; // (sombras26) de donde salio cada registro de rasterizado (RenderNativo::Rec)
	uint8_t         ras_kind[7];
	// (F2c) PS que descarta (gpu_rn_sombras_ps.frag): ver RenderNativo::Rec
	uint32_t frag;
	float    fp[12];
	uint32_t tn[8], sn[4], ta[8], sa[4];
	uint64_t uvbase;
	uint32_t uvstride, uvrecords, uvword3;
	uint32_t ind, isize; // (12-08 sombras-ind) DRAW_INDEX_INDIRECT: IB entero (isize indices), args en args_addr
	uint64_t args_addr;
	uint32_t corta;  // (12-08d TRAMOS) entre el draw descrito anterior y este hubo un hueco (draw del emulador o paquete raro)
	uint32_t pegado; // (12-08d) DRAW_INDEX_INDIRECT justo detras de otro: el emulador los junta en una tanda (no abre tramo)
	int32_t  vs2;    // (sombras16) VS2: su indice en Estado::vs2v (vs == 2); -1 si no
	uint32_t puras;  // (sombras-puras =2) 1: draw que el juego NO emitio (lo pone el gancho de 0xab57d0); paquete = su marca NOP
};

// (F2c) Media precision -> float (IEEE 754 binary16).
[[nodiscard]] float Media(uint16_t h) {
	const uint32_t sg = (h & 0x8000u) << 16u, e = (h >> 10u) & 0x1fu, m = h & 0x3ffu;
	uint32_t       f  = 0;
	if (e == 0) {
		if (m == 0) {
			f = sg;
		} else { // (subnormal: m * 2^-24)
			float v = static_cast<float>(m) * (1.0f / 16777216.0f);
			std::memcpy(&f, &v, 4);
			f |= sg;
		}
	} else if (e == 31) {
		f = sg | 0x7f800000u | (m << 13u);
	} else {
		f = sg | ((e + 112u) << 23u) | (m << 13u);
	}
	float r;
	std::memcpy(&r, &f, 4);
	return r;
}
// (F2c) buffer_load_format_xy del VS con el V# de la UV: el elemento `i` (x, y) en float; false si el formato no se sabe
// leer (el draw se omite). Formatos unificados de GFX10 (gpu_defs.h BufferFormat), DST_SEL x = X, y = Y.
// (12-08 nativas) La posicion del VS de sombras: el emulado la lee con el formato de SU V# (buffer_load_format) y el
// nativo como R32G32B32_SFLOAT. Solo es exacto si el V# es 32_32_32 Float (74) con dst_sel x,y,z. Logs 20261208-023813-458
// y -025925-814: [rn-sombras-diag] con posiciones 5.9e-24 / -5.4e+23 / 3.8e+06 (datos de otro formato o pasados del V#)
// y "geometria" de ~1 M px por comparacion fallida. Lo demas: draw no descrito (corta la lista: lo hace el emulador).
inline std::atomic<uint64_t> g_pos_formato_mal {0};
[[nodiscard]] bool PosFormato(uint32_t word3) {
	return ((word3 >> 12u) & 0x7fu) == 74u && (word3 & 0x1ffu) == (4u | 5u << 3u | 6u << 6u);
}
[[nodiscard]] bool UvFormato(uint32_t word3, uint32_t& bytes) {
	if ((word3 & 0x3fu) != (4u | 5u << 3u)) return false;
	switch ((word3 >> 12u) & 0x7fu) {
		case 29: bytes = 4; return true;  // 16_16 Float
		case 23: bytes = 4; return true;  // 16_16 UNorm
		case 24: bytes = 4; return true;  // 16_16 SNorm
		case 64: bytes = 8; return true;  // 32_32 Float
		case 71: bytes = 8; return true;  // 16_16_16_16 Float
		case 74: bytes = 12; return true; // 32_32_32 Float
		case 77: bytes = 16; return true; // 32_32_32_32 Float
		default: return false;
	}
}
void UvLeer(uint32_t word3, const uint8_t* p, float& x, float& y) {
	uint16_t h[2];
	switch ((word3 >> 12u) & 0x7fu) {
		case 29:
		case 71:
			std::memcpy(h, p, 4);
			x = Media(h[0]), y = Media(h[1]);
			return;
		case 23:
			std::memcpy(h, p, 4);
			x = static_cast<float>(h[0]) / 65535.0f, y = static_cast<float>(h[1]) / 65535.0f;
			return;
		case 24: {
			int16_t q[2];
			std::memcpy(q, p, 4);
			x = std::max(static_cast<float>(q[0]) / 32767.0f, -1.0f), y = std::max(static_cast<float>(q[1]) / 32767.0f, -1.0f);
			return;
		}
		default:
			std::memcpy(&x, p, 4);
			std::memcpy(&y, p + 4, 4);
			return;
	}
}
struct Estado {
	bool                 activo = false, sustituir = false, mezcla_camara = false;
	uint32_t             cascada = 0, omitidos = 0;
	const uint32_t*      ultimo_omitido = nullptr;
	uint64_t             cam = 0;
	uint64_t             cam_dst = 0; // (diagnostico: el destino de la copia, lista[1])
	RnEnvio::Lista*      l_inicio = nullptr; // (12-03: la lista vacia del punto de inicio, asociada en el PRIMER draw)
	const uint32_t*      inicio = nullptr; // (primer paquete tras el RELEASE_MEM de inicio del ambito)
	// (12-03, XPR) El CORTE: el primer draw que la lista NO describe despues del primero que si (Ghidra: 0xa13e60 hace los
	// cubos 0xab57d0 y al final 0xab6080 -> 0xa1f290 -> 0xad92f0, que emite por cada trozo visible un DrawIndexIndirect
	// 0x1d0b110 con argumentos de 20 bytes que escribe el cull). La lista cubre [primer draw descrito, corte): ahi se compara
	// (punto de fin) y ahi acaba el tramo sustituido; lo de detras (los XPR) lo dibuja siempre el emulador encima.
	const uint32_t*      primero = nullptr;
	const uint32_t*      corte   = nullptr;
	const uint32_t*      tras_ultimo = nullptr; // (el paquete siguiente al ultimo draw descrito)
	const uint32_t*      tras_raro_corte = nullptr; // (lo ultimo no reproducible antes del corte)
	uint32_t             raros_corte = 0;
	// (12-08d TRAMOS) en las instancias que se sustituyen no hay corte: lo no descrito es un hueco y la lista sigue
	bool                 hueco = false;
	const uint32_t*      raro_visto = nullptr;
	uint32_t             raros_visto = 0;
	const uint32_t*      prev_ind = nullptr; // (el draw anterior si era DRAW_INDEX_INDIRECT 0xc0032500)
	RnEnvio::Lista*      lista  = nullptr;
	uint64_t             t0     = 0;
	std::vector<Dibujo>  dibujos;
	std::vector<RnVs2::Desc> vs2v;    // (sombras16) lo de cada draw VS2 (Dibujo::vs2)
	bool                 vs2_control = false; // (sombras16) instancia de control para validar el VS2 (cascada ya validada)
	bool                 ctl_esp     = false; // (sombras19) instancia de control espaciado (cascada validada, 1 cada 10 s)
	bool                 ctl_bloq    = false; // (sombras23) control de una cascada bloqueada: compara SIN mostrar (revalidar / CULPABLE)
	uint32_t             ep = 0; // (sombras-ajustes) epoca de eventos al abrir (leida ANTES que g_proven / g_emu_view)
	bool                 ev_control = false; // (sombras-ajustes) control tras un evento con la cascada ya validada (no cuenta para el tope)
	uint32_t             puras = 0; // (sombras-puras =2) draws que el juego no emitio: esta instancia no se puede abandonar
};
Estado g_est[RenderNativo::MaxCaps];

// (12-08d TRAMOS, log 20261208-072242-664) Con un solo tramo por cascada la lista acababa en el PRIMER draw no descrito
// (render-nativo F2a acumulado, c1: COMPLETA 203883, ps_puesto 4397 ~ 1 por instancia; Describe no mira nada despues del
// corte) o sin malla (recortadas 145-417 / 10 s): 9-38 % nativo. Ahora, en las instancias que se SUSTITUYEN, cada hueco
// (draw no descrito, sin malla/textura/args, otra camara, paquete raro u otro bloque) corta un tramo y abre otro: cada
// tramo es su lista y su punto en la DCB; el emulador dibuja el hueco en su sitio (mismo orden que el juego). El control
// (1 de cada 16/128) sigue igual: un tramo, comparado con la capa del emulador. KYTY_RN_SOMBRAS_TRAMOS=0 lo apaga.
[[nodiscard]] bool TramosOn() {
	static const bool on = [] {
		const char* v = std::getenv("KYTY_RN_SOMBRAS_TRAMOS");
		return v == nullptr || v[0] != '0';
	}();
	return on;
}
constexpr size_t kMaxTramos = 24; // (por instancia; lo de detras lo dibuja el emulador)

// (12-08) VALIDACION BARATA POR LISTA. El control completo (comparar la capa) es 1 de cada 16/128 instancias; las demas se
// sustituian a ciegas. Ahora cada draw lleva una FIRMA de su estado (VS, PS que descarta, PGM ES/PS, lista GS, mascara de
// registros, rasterizado, indices 16/32): una lista solo se sustituye si TODAS sus firmas salieron antes en instancias
// VERIFICADAS cuyo resultado fue bueno (g_ok_seguidas sube). Una firma nueva (otro shader, otro estado, otra malla rara)
// -> esa instancia la dibuja el emulador y la siguiente verificacion la aprueba o apaga la cascada. Coste: un hash de 12
// palabras por draw y una busqueda en una tabla de 1024 entradas sin bloqueos (~20-40 ns/draw, ~0,01 ms/f).
constexpr uint32_t FirmaSlots = 1024;
std::atomic<uint64_t> g_firma_ok[4][FirmaSlots] {};   // aprobadas
std::atomic<uint64_t> g_firma_pend[4][FirmaSlots] {}; // vistas en VERIFICAR, a la espera de una comparacion buena
std::atomic<uint32_t> g_firma_ok_visto[4] {};          // g_ok_seguidas cuando se promovio por ultima vez

[[nodiscard]] uint64_t FirmaDe(const Dibujo& d) {
	uint64_t h = 0xcbf29ce484222325ull;
	const auto mx = [&](uint64_t x) { h = (h ^ x) * 0x100000001b3ull; h ^= h >> 29u; };
	mx(d.vs), mx(d.frag), mx(d.index32), mx(d.ras_modo), mx(d.ras_ok), mx(d.snap_mask), mx(d.ind);
	// (12-08b, log 20261208-043103-978: "firmas aprobadas 1024" = tabla LLENA y "NO sustituidas por firma nueva" 9119 de
	// 9147 en la cascada 3) snap[4..5] (lista GS) y snap[6] (s10, desplazamiento de instancia) son direcciones de la memoria
	// POR FOTOGRAMA (anillo): cada fotograma una firma nueva -> nunca aprobada. Solo el estado estable: PGM ES/PS hi/lo.
	for (uint32_t i = 0; i < 4; ++i) mx(d.snap[i]);
	return h | 1u; // (0 = hueco)
}
bool FirmaEsta(std::atomic<uint64_t>* t, uint64_t f) {
	for (uint32_t i = 0, k = static_cast<uint32_t>(f) & (FirmaSlots - 1); i < 64; ++i, k = (k + 1) & (FirmaSlots - 1)) {
		const uint64_t v = t[k].load(std::memory_order_relaxed);
		if (v == f) return true;
		if (v == 0) return false;
	}
	return false;
}
void FirmaPon(std::atomic<uint64_t>* t, uint64_t f) {
	for (uint32_t i = 0, k = static_cast<uint32_t>(f) & (FirmaSlots - 1); i < 64; ++i, k = (k + 1) & (FirmaSlots - 1)) {
		uint64_t v = t[k].load(std::memory_order_relaxed);
		if (v == f) return;
		if (v == 0 && (t[k].compare_exchange_strong(v, f, std::memory_order_relaxed) || v == f)) return;
	}
}
// (hilo del juego, al abrir) Promover pendientes si hubo comparaciones buenas nuevas; borrar todo si la cascada cayo.
void FirmaPromover(uint32_t c) {
	const uint32_t ok = g_ok_seguidas[c].load(std::memory_order_relaxed);
	uint32_t       visto = g_firma_ok_visto[c].load(std::memory_order_relaxed);
	if (ok == visto) return;
	if (!g_firma_ok_visto[c].compare_exchange_strong(visto, ok)) return;
	if (ok < visto) { // (una comparacion mala: g_ok_seguidas vuelve a 0) nada aprobado sobrevive
		for (auto& x: g_firma_ok[c]) x.store(0, std::memory_order_relaxed);
		for (auto& x: g_firma_pend[c]) x.store(0, std::memory_order_relaxed);
		return;
	}
	for (auto& x: g_firma_pend[c])
		if (const uint64_t f = x.exchange(0, std::memory_order_relaxed); f != 0) FirmaPon(g_firma_ok[c], f);
}

[[nodiscard]] uint32_t CascadaDe(const char* nombre) {
	// "RenderShadowCascade N": el ultimo digito del nombre del perfilador.
	uint32_t c = 0xFFu;
	for (const char* p = nombre; p != nullptr && *p != '\0'; ++p)
		if (*p >= '0' && *p <= '9') c = static_cast<uint32_t>(*p - '0');
	return c;
}
} // namespace

// (sombras-puras =2; definidas al final del archivo)
void PurasAprender(Estado& e, const Dibujo& d, const RenderNativo::Rec& r);
void PurasHueco(uint32_t c, uint64_t n = 1);

// (sombras17) VACIADO de la cache de mallas (60 MiB, solo se anadia) y de la tabla de texturas (2048, no se liberaba).
// Log 20261208-093731-159 (2bd06f9: Boletaria, Nexo, Boletaria): tras la 3a carga [rn-mallas] "listas 2644" quieta y "sin
// sitio" 0 -> 1168, y "texturas resueltas 2048" (LLENA desde el primer minuto, "omitidos sin textura" c2 302 K -> 918 K):
// cada malla / textura nueva = hueco ("sin malla/textura/args" c2 3,07 M, c1 2,12 M) -> la instancia se parte en > 24 tramos
// ("tras el tope" c2 540 K -> 8,07 M, c1 10 -> 434 K, c3 162 -> 1,23 M) -> % nativo c0 70 -> 48, c1 84 -> 43, c2 80 -> 40,
// c3 85 -> 44. En b244314 (log 092304-778) la tabla ya estaba llena y la cache empezaba a llenarse al final ("sin sitio 30").
// Ademas, tras un cambio de mundo la cache guardaba mallas por DIRECCION del mundo anterior (la carga reutiliza la memoria).
// Ahora se vacian las dos: en cada cambio de mundo (CullNativoReiniciarMundo) y si se llenan (como mucho cada 60 s).
// Sin carreras con la GPU: (1) congelado: ningun OnClose nuevo usa la cache (los que estan dentro se esperan: g_en_uso);
// (2) el hilo rn-mallas espera a que la GPU haya acabado TODO lo grabado hasta ese fotograma (RnEnvio::TodoHecho), a que no
// quede ninguna copia GPU->GPU de malla en vuelo (estado 4) y 4 fotogramas / 100 ms mas (puntos rezagados); (3) vacia.
// Mientras, las instancias las dibuja el emulador (con un punto vacio: el hilo de render sigue acabando las copias).
namespace Vac {
std::atomic<uint32_t>    g_pedido {0};   // 1: congelado (pedido un vaciado)
std::atomic<int32_t>     g_en_uso {0};   // OnClose usando la cache ahora mismo
std::atomic<uint64_t>    g_t0 {0};       // ns del pedido
std::atomic<uint64_t>    g_ult {0};      // ns del ultimo vaciado hecho
std::atomic<uint64_t>    g_hechos {0}, g_por_mundo {0}, g_por_llena {0}, g_ms_total {0};
std::atomic<const char*> g_por {nullptr};
std::atomic<uint64_t>    g_lleno_base {0}, g_tex_llena_base {0}; // (los contadores de "sin sitio" en el ultimo vaciado)
// (hilo del juego, OnClose) Mientras exista, la cache se puede usar si `ok` (si no, hay un vaciado en marcha).
// (sombras18) y por epoca (retirada gradual de segmentos: el hilo rn-mallas cambia de epoca y espera a que los de la vieja salgan)
std::atomic<uint64_t> g_epoca {0};
std::atomic<int32_t>  g_en_uso_ep[2] {};
struct Uso {
	bool     ok;
	uint32_t ep;
	Uso() {
		for (;;) {
			ep = static_cast<uint32_t>(g_epoca.load(std::memory_order_seq_cst) & 1u);
			g_en_uso_ep[ep].fetch_add(1, std::memory_order_seq_cst);
			if ((g_epoca.load(std::memory_order_seq_cst) & 1u) == ep) break;
			g_en_uso_ep[ep].fetch_sub(1, std::memory_order_seq_cst);
		}
		g_en_uso.fetch_add(1, std::memory_order_seq_cst);
		ok = g_pedido.load(std::memory_order_seq_cst) == 0;
	}
	~Uso() {
		g_en_uso.fetch_sub(1, std::memory_order_seq_cst);
		g_en_uso_ep[ep].fetch_sub(1, std::memory_order_seq_cst);
	}
	Uso(const Uso&)            = delete;
	Uso& operator=(const Uso&) = delete;
};
void Pedir(const char* por, bool mundo); // (despues de Mallas)
} // namespace Vac

// ---- (sombras-ajustes) EVENTOS (rn-sombras.h: EvTipo). Lo que las sombras nativas guardan entre fotogramas y quien lo
// invalida:
//   hilo del juego: g_proven / g_emu_view / g_verif_listas / g_ok_seguidas / g_apagada (validacion y vista aprendida),
//   firmas (g_firma_ok/pend), VS2 validado (g_vs2_proven y rachas), puntos/tramos registrados (g_puntos, con su epoca),
//   cache de mallas y tabla de texturas (Vac: cambio de mundo; la vista de cada textura se vuelve a resolver en cada
//   lista: RnSombrasTexturas), refrescos por paquete (g_rf_por_paquete: van con su punto);
//   hilo de render (dsSombrasNativas.inc RnsEvento): imagen/direccion/capa de cada cascada (R.img/addr/layer), punto de
//   inicio preparado (begun), rachas, clear pendiente, comparaciones en vuelo (Pend::ep), estado dinamico publicado
//   (g_dyn / g_cara / g_dyn_primero: se vuelve a aprender de los draws del emulador).
// Evento(): 1) todo a "sin validar" (el emulador dibuja y se compara de nuevo: 8 buenas seguidas), 2) sube la epoca (lo
// grabado antes no se usa), 3) un rato de control 1/16 tras validar (g_ev_ctrl_hasta), 4) linea [rn-sombras-evento] y, al
// volver a validar, otra con lo que tardo y cuantas instancias dibujo el emulador mientras.
namespace Ev {
std::mutex            g_mx;
uint32_t              g_tipo = 0;
char                  g_det[192] {};
uint64_t              g_t0 = 0, g_inval_ns = 0;
std::atomic<bool>     g_pend {false};
std::atomic<uint64_t> g_inst[4] {}, g_emu[4] {}, g_n[EvTipos] {};
constexpr uint64_t    kCtrlNs[EvTipos] = {60'000'000'000ull, 20'000'000'000ull, 20'000'000'000ull, 20'000'000'000ull};

// (hilo del juego, OnOpen) Cierra el evento en curso cuando todas las cascadas vistas desde el estan validadas (o apagadas),
// o a los 120 s.
void Cerrar(uint64_t ahora) {
	if (!g_pend.load(std::memory_order_acquire)) return;
	static std::atomic<uint64_t> prox {0};
	uint64_t                     p = prox.load(std::memory_order_relaxed);
	if (ahora < p || !prox.compare_exchange_strong(p, ahora + 20'000'000ull)) return; // (como mucho cada 20 ms)
	bool listo = true, alguna = false;
	for (uint32_t c = 0; c < 4; ++c) {
		if (g_inst[c].load(std::memory_order_relaxed) == 0) continue;
		alguna = true;
		if (!g_proven[c].load(std::memory_order_relaxed) && !g_apagada[c].load(std::memory_order_relaxed)) listo = false;
	}
	std::lock_guard lk(g_mx);
	// (sombras19, log 20261208-215509-693 linea 25003: "sin cascadas dibujadas desde el evento en 18446744073709.6 ms" y c1 0/0) `ahora`
	// se toma en OnOpen ANTES del cerrojo; si otro hilo lanzo un evento entretanto, g_t0 > ahora y la resta sin signo daba
	// la vuelta: "tarde" -> el evento recien abierto se cerraba al instante sin cascadas. La hora, aqui dentro y sin pasarse.
	ahora = std::max(ahora, RnEnvio::AhoraNs());
	const uint64_t dt    = ahora > g_t0 ? ahora - g_t0 : 0u;
	const bool     tarde = dt > 120'000'000'000ull;
	if (!(alguna && listo) && !tarde) return;
	if (!g_pend.exchange(false)) return;
	// (revalidado: el control 1/16 sigue kCtrlNs desde AHORA, no desde el evento -una carga larga se lo comeria-)
	if (alguna && listo)
		for (uint32_t c = 0; c < 4; ++c) g_ev_ctrl_hasta[c].store(ahora + kCtrlNs[g_tipo], std::memory_order_relaxed);
	const auto w = [](uint64_t x) { return static_cast<unsigned long long>(x); };
	std::printf("[rn-sombras-evento] %s (%s): %s en %.1f ms | instancias desde el evento (al emulador / total): c0 %llu/%llu c1 %llu/%llu "
	            "c2 %llu/%llu c3 %llu/%llu | validadas: c0 %s c1 %s c2 %s c3 %s | listas de antes del evento no usadas %llu, comparaciones "
	            "de antes tiradas %llu, tramos con otro destino en el DCB %llu, con otro tamano %llu\n",
	            EvNombre[g_tipo], g_det, !alguna ? "sin cascadas dibujadas desde el evento" : !listo ? "SIN REVALIDAR (sigue el emulador)" : "REVALIDADO",
	            double(dt) / 1e6, w(g_emu[0].load()), w(g_inst[0].load()), w(g_emu[1].load()), w(g_inst[1].load()),
	            w(g_emu[2].load()), w(g_inst[2].load()), w(g_emu[3].load()), w(g_inst[3].load()),
	            g_proven[0].load() ? "SI" : g_apagada[0].load() ? "apagada" : "no", g_proven[1].load() ? "SI" : g_apagada[1].load() ? "apagada" : "no",
	            g_proven[2].load() ? "SI" : g_apagada[2].load() ? "apagada" : "no", g_proven[3].load() ? "SI" : g_apagada[3].load() ? "apagada" : "no",
	            w(g_ev_viejas.load()), w(g_ev_cmp_viejas.load()), w(g_ev_destino_mal.load()), w(g_ev_tamano_mal.load()));
	std::fflush(stdout);
}
// (hilo del juego, OnOpen) Instancia de la cascada `c` con un evento en curso: nativa (sustituida) o al emulador.
inline void Cuenta(uint32_t c, bool nativa) {
	if (c >= 4 || !g_pend.load(std::memory_order_relaxed)) return;
	g_inst[c].fetch_add(1, std::memory_order_relaxed);
	if (!nativa) g_emu[c].fetch_add(1, std::memory_order_relaxed);
}

// (hilo del juego, OnOpen de la cascada 0, cada 250 ms) VIGILANCIA DE LOS AJUSTES: los huecos del objeto de ajustes del
// juego que cambian lo que dibujan las cascadas (los escriben el menu F1, el menu del juego, el lanzador en vivo, el
// propio juego al cargar zona, lod-3d-real) y los del emulador que cambian las texturas (PortLive). Cualquier cambio ->
// Evento(EvAjustes). Un hueco que cambia mas de 6 veces en 10 s deja de vigilarse (no es un ajuste: lo mueve algo cada
// fotograma) y se dice en el log.
struct Hueco {
	uint16_t    off, n;
	const char* nombre;
};
constexpr uint64_t ConfigPointer = 0x900000000ull + 0x26d22f0ull; // eboot 01.007.000 [Ghidra] (= local/rtx1-convars.h)
constexpr Hueco    kHuecos[] = {
    {0xa00, 4, "r_virtualGeometryNumShadowCascades"}, {0xcd, 1, "r_enableCascadeShadows"},
    {0xce, 1, "r_EnableOptimizedFrustumCulling"},    {0xd8, 4, "sunShadowMaxDistance"},
    {0xdc, 4, "sunShadowCascadeDistance0"},          {0xe0, 4, "sunShadowCascadeDistance1"},
    {0xe4, 4, "sunShadowCascadeDistance2"},          {0xe8, 4, "sunShadowCascadeDistance3"},
    {0xec, 4, "sunShadowLightDistance"},             {0x91, 1, "r_contactShadowsEnabled"},
    {0xf0, 1, "r_enableSpotShadows"},                {0x10c, 1, "r_enableAmbientShadowing"},
    {0xc54, 4, "r_forceViewportHeightForPixelSizeCalc (LOD)"}, {0xc6c, 4, "r_fadeOutInstanceOverDistance"},
    {0x968, 1, "r_tessellationEnable"},              {0x978, 4, "r_tessellationDisplacementScale"},
    {0x988, 4, "r_tessellationDensity"},             {0x990, 4, "r_tessellationSmallestEdgeLength"},
    {0x994, 4, "r_tessellationFadeOutStart"},        {0x998, 4, "r_tessellationFadeOutRange"},
};
constexpr uint32_t kN = sizeof(kHuecos) / sizeof(kHuecos[0]);
constexpr uint32_t kBloque = 0xc80;
void Vigilar(uint64_t ahora) {
	static std::atomic<uint64_t> prox {0};
	static std::atomic<bool>     ocupado {false};
	uint64_t                     p = prox.load(std::memory_order_relaxed);
	if (ahora < p || !prox.compare_exchange_strong(p, ahora + 250'000'000ull) || ocupado.exchange(true)) return;
	struct Suelta {
		~Suelta() { ocupado.store(false, std::memory_order_release); }
	} suelta;
	static uint64_t                      cfg_visto = 0;
	static std::array<uint32_t, kN + 3>  antes {};
	static bool                          hay = false;
	static std::array<uint32_t, kN + 3>  cambios {};
	static std::array<uint64_t, kN + 3>  ventana {};
	static std::array<bool, kN + 3>      fuera {};
	uint64_t cfg = 0;
	if (!Libs::LibKernel::Memory::NativeGuardedRead(&cfg, reinterpret_cast<const void*>(ConfigPointer), 8) || cfg < 0x10000) return;
	static std::array<uint8_t, kBloque> b {};
	if (!Libs::LibKernel::Memory::NativeGuardedRead(b.data(), reinterpret_cast<const void*>(cfg), kBloque)) return;
	std::array<uint32_t, kN + 3> ahora_v {};
	for (uint32_t i = 0; i < kN; ++i) std::memcpy(&ahora_v[i], b.data() + kHuecos[i].off, kHuecos[i].n);
	float af = PortLive::force_af.load(std::memory_order_relaxed);
	std::memcpy(&ahora_v[kN], &af, 4);
	ahora_v[kN + 1] = static_cast<uint32_t>(PortLive::tex_sharp.load(std::memory_order_relaxed));
	ahora_v[kN + 2] = static_cast<uint32_t>(PortLive::tex_reduce.load(std::memory_order_relaxed));
	if (!hay || cfg != cfg_visto) { // (la primera lectura, u otro objeto: solo se toma)
		antes = ahora_v, cfg_visto = cfg, hay = true;
		return;
	}
	char     det[192];
	int      n = 0;
	uint32_t distintos = 0;
	for (uint32_t i = 0; i < kN + 3; ++i) {
		if (ahora_v[i] == antes[i] || fuera[i]) continue;
		const char* nombre = i < kN ? kHuecos[i].nombre : i == kN ? "filtrado anisotropico (emulador)" : i == kN + 1 ? "nitidez de texturas (emulador)" : "texturas (emulador)";
		if (ahora - ventana[i] > 10'000'000'000ull) ventana[i] = ahora, cambios[i] = 0;
		if (++cambios[i] > 6u) {
			fuera[i] = true;
			std::printf("[rn-sombras-evento] %s cambia mas de 6 veces en 10 s: no es un ajuste, deja de vigilarse\n", nombre);
			std::fflush(stdout);
			continue;
		}
		++distintos;
		if (n < static_cast<int>(sizeof(det)) - 48) n += std::snprintf(det + n, sizeof(det) - static_cast<size_t>(n), "%s%s", distintos == 1 ? "" : ", ", nombre);
	}
	antes = ahora_v;
	if (distintos != 0) Evento(EvAjustes, det);
}
} // namespace Ev

void Evento(uint32_t tipo, const char* detalle) {
	if (tipo >= EvTipos) tipo = EvAjustes;
	if (Modo() == 0) return; // (sombras nativas apagadas: no hay nada guardado)
	const uint64_t t0 = RnEnvio::AhoraNs();
	if (tipo == EvImagen) { // (mas de 3 en 10 s: no es un mapa rehecho sino varios destinos; solo se rechaza y se reaprende)
		static std::atomic<uint64_t> ini {0};
		static std::atomic<uint32_t> n {0};
		static std::atomic<bool>     dicho {false};
		if (t0 - ini.load(std::memory_order_relaxed) > 10'000'000'000ull) ini.store(t0, std::memory_order_relaxed), n.store(0, std::memory_order_relaxed);
		if (n.fetch_add(1, std::memory_order_relaxed) >= 3u) {
			if (!dicho.exchange(true)) {
				std::printf("[rn-sombras-evento] el destino de las cascadas cambia mas de 3 veces en 10 s: no se tratan como mapa rehecho (cada "
				            "tramo con otro destino lo dibuja el emulador y la vista se vuelve a aprender)\n");
				std::fflush(stdout);
			}
			return;
		}
	}
	// 1) Todo a "sin validar" ANTES de subir la epoca (OnOpen lee la epoca y despues g_proven / g_emu_view: si ve la nueva,
	// ve ya esto).
	for (uint32_t c = 0; c < 4; ++c) {
		g_proven[c].store(false, std::memory_order_seq_cst);
		g_emu_view[c].store(0, std::memory_order_seq_cst);
		g_verif_listas[c].store(0, std::memory_order_relaxed);
		g_ok_seguidas[c].store(0, std::memory_order_relaxed);
		g_firma_ok_visto[c].store(0, std::memory_order_relaxed);
		for (auto& x: g_firma_ok[c]) x.store(0, std::memory_order_relaxed);
		for (auto& x: g_firma_pend[c]) x.store(0, std::memory_order_relaxed);
		g_vs2_proven[c].store(false, std::memory_order_relaxed);
		g_vs2_ok_run[c].store(0, std::memory_order_relaxed);
		g_vs2_mal_run[c].store(0, std::memory_order_relaxed);
		g_reintento[c].fetch_add(1, std::memory_order_relaxed); // (el hilo de render pone sus rachas a cero)
		g_bloqueo[c].store(false, std::memory_order_release); // (sombras22: fallo tras validada -> otra oportunidad tras el evento)
		g_rev_bloqueo[c].store(false, std::memory_order_release); // (sombras23: la vuelta tras un fallo, otra vez disponible)
		g_reintento_ev[c].store(true, std::memory_order_release);
		// (apagada en lo de antes: se vuelve a probar ya, dentro del limite de reintentos de siempre)
		if (g_apagada[c].load(std::memory_order_relaxed) && g_apagada_ns[c].load(std::memory_order_relaxed) != 0)
			g_apagada_ns[c].store(t0 > 61'000'000'000ull ? t0 - 61'000'000'000ull : 1u, std::memory_order_relaxed);
		g_ev_ctrl_hasta[c].store(t0 + Ev::kCtrlNs[tipo], std::memory_order_relaxed);
	}
	// 2) La epoca: toda lista / punto / comparacion de antes deja de valer (dsSombrasNativas.inc: RnSombrasAntes / RnsPoll).
	const uint32_t ep = g_ev_epoca.fetch_add(1, std::memory_order_seq_cst) + 1u;
	const uint64_t t1 = RnEnvio::AhoraNs();
	Ev::g_n[tipo].fetch_add(1, std::memory_order_relaxed);
	std::lock_guard lk(Ev::g_mx);
	if (Ev::g_pend.load(std::memory_order_relaxed)) {
		std::printf("[rn-sombras-evento] %s (%s): sin cerrar, le sigue otro evento a los %.1f ms\n", EvNombre[Ev::g_tipo], Ev::g_det,
		            double(t0 - Ev::g_t0) / 1e6);
	}
	Ev::g_tipo = tipo;
	std::snprintf(Ev::g_det, sizeof(Ev::g_det), "%s", detalle != nullptr ? detalle : "");
	Ev::g_t0 = t0, Ev::g_inval_ns = t1 - t0;
	for (uint32_t c = 0; c < 4; ++c) Ev::g_inst[c].store(0, std::memory_order_relaxed), Ev::g_emu[c].store(0, std::memory_order_relaxed);
	Ev::g_pend.store(true, std::memory_order_release);
	std::printf("[rn-sombras-evento] %s (%s): epoca %u; invalidado en %.1f us: validacion de las 4 cascadas (vuelven al emulador y se "
	            "comparan otra vez: 8 buenas seguidas), vista e imagen aprendidas, estado dinamico, firmas, VS2 validado, apagadas (se "
	            "reintentan ya); listas y comparaciones de antes no se usan; control 1/16 los %llu s siguientes%s | eventos: mundo %llu, "
	            "resolucion %llu, ajustes %llu, mapa rehecho %llu\n",
	            EvNombre[tipo], Ev::g_det, ep, double(t1 - t0) / 1e3, static_cast<unsigned long long>(Ev::kCtrlNs[tipo] / 1'000'000'000ull),
	            tipo == EvMundo ? "; cache de mallas y tabla de texturas: vaciado pedido (rn-mallas, sin esperar a la GPU en ningun hilo)" : "",
	            static_cast<unsigned long long>(Ev::g_n[0].load()), static_cast<unsigned long long>(Ev::g_n[1].load()),
	            static_cast<unsigned long long>(Ev::g_n[2].load()), static_cast<unsigned long long>(Ev::g_n[3].load()));
	std::fflush(stdout);
}

int Modo() {
	const int m = g_modo.load(std::memory_order_relaxed);
	return m < 0 ? LeerModo() : m;
}
bool Activo() {
	const int m = Modo();
	if (m == 0 || RnEnvio::Modo() == 0 || !RnEnvio::g_listo.load(std::memory_order_acquire) || !RnEnvio::Hibrido())
		return false;
	return !g_ab || AbInterruptores::Cached(g_ab_slot, "KYTY_RN_SOMBRAS_AB") != 0;
}

void OnOpen(uint32_t cap, const char* nombre, const uint32_t* cmd_inicio) {
	SombrasPuras::Instalar(); // (sombras-puras: una vez; KYTY_SOMBRAS_PURAS=0 no toca nada)
	if (cap >= RenderNativo::MaxCaps) return;
	Estado& e = g_est[cap];
	if (e.activo && e.puras != 0) PurasHueco(e.cascada, e.puras); // (sombras-puras: una captura anterior sin cierre con draws que el juego no emitio)
	if (e.lista != nullptr) RnEnvio::Descartar(e.lista); // (una captura anterior sin cierre)
	if (e.l_inicio != nullptr) RnEnvio::Descartar(e.l_inicio);
	e = Estado {};
	e.dibujos.reserve(512);
	e.vs2v.reserve(64);
	if (!Activo()) return;
	const uint32_t c = CascadaDe(nombre);
	if (c >= 4) return;
	e.cascada = c;
	Suma(c, CInstancias);
	{ // (sombras-ajustes) ajustes vigilados (cascada 0, cada 250 ms) y cierre del evento en curso; la epoca ANTES que lo validado
		const uint64_t ahora = RnEnvio::AhoraNs();
		if (c == 0) Ev::Vigilar(ahora);
		Ev::Cerrar(ahora);
		e.ep = EvEpoca();
	}
	FirmaPromover(c);
	{ // (12-08) linea [rn-sombras-firma] cada 10 s
		static std::atomic<uint64_t> prox {0};
		const uint64_t ahora = RnEnvio::AhoraNs();
		uint64_t       p     = prox.load(std::memory_order_relaxed);
		if (c == 0 && ahora >= p && prox.compare_exchange_strong(p, ahora + 10000000000ull)) {
			for (uint32_t k = 0; k < 4; ++k) {
				uint32_t n = 0;
				for (auto& x: g_firma_ok[k]) n += x.load(std::memory_order_relaxed) != 0 ? 1u : 0u;
				std::printf("[rn-sombras-firma] cascada %u: firmas aprobadas %u, listas sustituidas con firma valida %llu, "
				            "NO sustituidas por firma nueva %llu (las dibujo el emulador)\n",
				            k, n, static_cast<unsigned long long>(g_c[k][CFirmaOk].load()),
				            static_cast<unsigned long long>(g_c[k][CFirmaNueva].load()));
			}
			// (12-08 [sombras-cascadas]) por cascada, en los ultimos 10 s: % de draws hechos por la lista nativa (tramos
			// sustituidos: el traductor no los toca) sobre todos los draws del ambito, indirectos descritos/grabados, y el hilo de
			// render por tramo (emulado vs sustituido) -> ms/f ahorrados = (emulado - sustituido) x tramos sustituidos / fotogramas.
			static uint64_t prev_v[4] {}, prev_s[4] {}, prev_ns_sus[4] {}, prev_n_sus[4] {}, prev_fot = 0;
			const uint64_t  fot = RnEnvio::g_fot.load(std::memory_order_relaxed);
			const double    nf  = fot > prev_fot ? double(fot - prev_fot) : 1.0;
			const auto      w   = [](uint64_t x) { return static_cast<unsigned long long>(x); };
			std::printf("[sombras-cascadas] nativas (KYTY_SOMBRAS_NATIVAS): fotogramas %.0f | indirectos: descritos %llu (motivos no: sin base/tamano %llu, "
			            "START_INST no GS_2 %llu, args ilegibles %llu, instancias>1 %llu), anillo de args: copias %llu, %.1f KB, sin sitio %llu\n",
			            nf, w(RenderNativo::g_ind_why[4].load()), w(RenderNativo::g_ind_why[0].load()), w(RenderNativo::g_ind_why[1].load()),
			            w(RenderNativo::g_ind_why[2].load()), w(RenderNativo::g_ind_why[3].load()), w(g_args_copias.load()),
			            double(g_args_bytes.load()) / 1e3, w(g_c[0][CIndSinArgs].load() + g_c[1][CIndSinArgs].load() + g_c[2][CIndSinArgs].load() + g_c[3][CIndSinArgs].load()));
			for (uint32_t k = 0; k < 4; ++k) {
				const uint64_t v = g_c[k][CDrawsVistos].load(), sd = g_c[k][CDrawsSus].load();
				const uint64_t ne = g_n_emu[k].load(), nse = g_ns_emu[k].load(), nsu = g_ns_sus[k].load(), nu = g_n_sus[k].load();
				const uint64_t de = g_draws_emu[k].load();
				const double   me = ne != 0 ? double(nse) / 1e6 / double(ne) : 0.0;
				const double   mu = nu > prev_n_sus[k] ? double(nsu - prev_ns_sus[k]) / 1e6 / double(nu - prev_n_sus[k]) : 0.0;
				const double   tf = double(nu - prev_n_sus[k]) / nf;
				// (12-08f) El AHORRO ya no se estima: el de 12-08e (coste por draw de las listas de CONTROL x draws nativos/f)
				// daba 1746 ms/f en c3 (log 20261208-081312-400: las listas de control emulan Y comparan con la capa nativa
				// esperando a la GPU, 4,1 ms por tramo). Ahora sale de medir el hilo de render CON y SIN la cascada en la misma
				// partida (local/sombras-ab-real.h, ventanas cortas en las que esa cascada la dibuja el emulador).
				const double   nat_df      = double(sd - prev_s[k]) / nf;
				const double   nat_msf     = double(nsu - prev_ns_sus[k]) / 1e6 / nf;
				char           ab[320];
				SombrasAbReal::Texto(k, ab, sizeof(ab));
				(void)me, (void)de;
				const uint32_t por = g_apagada_por[k].load(), veces = g_apagada_veces[k].load();
				char           ap[200];
				if (g_apagada[k].load())
					std::snprintf(ap, sizeof(ap), "SI (por %s; %u vez/veces; %s)",
					              por == 1 ? "8 comparaciones malas seguidas: nativo mas cerca en >1 % px" : "tope de listas de control sin validar",
					              veces, veces <= 4u ? "se vuelve a probar a los 60 s" : "ya no se reintenta");
				else if (veces != 0)
					std::snprintf(ap, sizeof(ap), "no (se apago %u vez/veces, la ultima por %s; reintentando)", veces,
					              por == 1 ? "8 comparaciones malas" : "tope de control");
				else
					std::snprintf(ap, sizeof(ap), "no");
				std::printf("[sombras-cascadas] cascada %u: draws %llu, nativos sin traducir %llu = %.1f %% | indirectos en listas %llu, grabados "
				            "%llu | hilo de render: tramos nativos %.3f ms/f (%.3f ms por tramo, %.2f tramos/f, %.0f draws/f) | %s | control: "
				            "validada %s, listas de control %u, apagada %s, recortadas %llu | TRAMOS (12-08d, %s): de mas %llu (%.2f por instancia); "
				            "huecos (los dibuja el emulador): sin describir %llu, raro/bloque %llu, otra camara %llu, sin malla/textura/args %llu, "
				            "indirecto pegado %llu, tras el tope %llu\n",
				            k, w(v - prev_v[k]), w(sd - prev_s[k]), v > prev_v[k] ? 100.0 * double(sd - prev_s[k]) / double(v - prev_v[k]) : 0.0,
				            w(g_c[k][CIndDescritos].load()), w(g_c[k][CIndGrabados].load()), nat_msf, mu, tf, nat_df, ab,
				            g_proven[k].load() ? "SI" : "no", g_verif_listas[k].load(), ap, w(g_c[k][CRecortadas].load()),
				            TramosOn() ? "SI" : "no", w(g_c[k][CTramosExtra].load()),
				            g_c[k][CTramos].load() ? double(g_c[k][CTramosExtra].load()) / double(std::max<uint64_t>(1, g_c[k][CTramos].load() - g_c[k][CTramosExtra].load())) : 0.0,
				            w(g_c[k][CHuecoDesc].load()), w(g_c[k][CHuecoRaro].load()), w(g_c[k][CHuecoCam].load()), w(g_c[k][CHuecoMalla].load()),
				            w(g_c[k][CHuecoPegado].load()), w(g_c[k][CHuecoTope].load()));
				prev_v[k] = v, prev_s[k] = sd, prev_ns_sus[k] = nsu, prev_n_sus[k] = nu;
			}
			{
				char ab[320];
				SombrasAbReal::Texto(4, ab, sizeof(ab));
				std::printf("[sombras-cascadas] LAS CUATRO (TOTAL, las cuatro al emulador a la vez): %s | ventanas SIN de esta partida: "
				            "instancias dejadas al emulador c0 %llu c1 %llu c2 %llu c3 %llu\n",
				            ab, w(g_c[0][CAbSin].load()), w(g_c[1][CAbSin].load()), w(g_c[2][CAbSin].load()), w(g_c[3][CAbSin].load()));
			}
			prev_fot = fot;
			std::fflush(stdout);
		}
	}
	// (12-08f) Ventana SIN del A/B del ahorro real (local/sombras-ab-real.h): esta instancia la dibuja el emulador entera,
	// como una cascada no sustituida; no cuenta para validar ni apagar.
	if (SombrasAbReal::Sin(c)) return Suma(c, CAbSin);
	if (g_apagada[c].load(std::memory_order_relaxed)) {
		// (12-08e) Reintento: a los 60 s de apagarse, hasta 4 veces por partida, la cascada vuelve a VERIFICAR (sin tocar la
		// imagen del juego hasta 8 comparaciones buenas seguidas). Un apagado al cargar (log 074724-840: c2 en el Nexo)
		// ya no la deja fuera toda la partida; si sigue mal, se vuelve a apagar con su motivo.
		const uint64_t ahora = RnEnvio::AhoraNs(), t = g_apagada_ns[c].load(std::memory_order_relaxed);
		// (sombras22) Solo tras un evento (g_reintento_ev, Evento) y sin el bloqueo de la partida: a los 60 s sola volvia a
		// nativo y, si fallaba otra vez, otro salto (parpadeo).
		if (Modo() == 2 && !VerificarOn() && t != 0 && ahora - t > 60'000'000'000ull && g_apagada_veces[c].load(std::memory_order_relaxed) <= 4u &&
		    g_reintento_ev[c].load(std::memory_order_acquire) && !g_bloqueo_sesion[c].load(std::memory_order_acquire)) {
			uint64_t esperado = t;
			if (g_apagada_ns[c].compare_exchange_strong(esperado, 0, std::memory_order_relaxed)) {
				g_reintento_ev[c].store(false, std::memory_order_relaxed);
				g_verif_listas[c].store(0, std::memory_order_relaxed);
				g_proven[c].store(false, std::memory_order_relaxed);
				g_reintento[c].fetch_add(1, std::memory_order_relaxed);
				g_apagada[c].store(false, std::memory_order_release);
				std::printf("[rn-sombras] cascada %u: se vuelve a PROBAR (intento %u; se apago por %s): compara con el emulador "
				            "sin tocar la imagen hasta 8 comparaciones buenas seguidas\n",
				            c, g_apagada_veces[c].load(), g_apagada_por[c].load() == 1 ? "8 comparaciones malas seguidas" : "no validarse en las listas de control");
				std::fflush(stdout);
			}
		}
		if (g_apagada[c].load(std::memory_order_relaxed)) return Ev::Cuenta(c, false), Suma(c, CApagadas); // (imagen distinta: ni lista ni GPU)
	}
	// (sombras22) Fallo despues de validada: el emulador hasta el proximo evento (o hasta reiniciar), sin controles (nada que
	// comparar: no va a volver a nativo hasta entonces).
	// (sombras23, log 20261208-230932-695: tras la carga las 4 fallaron una vez y "SIN REVALIDAR en 120009 ms", 0 lineas
	// [rn-sombras-culpable]; log 231332-495: nativas casi apagadas toda la partida) Bloqueada sin NINGUNA instancia de control
	// no podia ni revalidarse ni dar el draw culpable. Ahora sigue comparando SIN MOSTRAR (la lista dibuja en la imagen propia
	// A, la del juego es la del emulador: ningun salto): 1 de cada 4 instancias (bloqueada hasta el evento) o 1 de cada 32
	// (bloqueada en la partida: solo diagnostico). Volver a nativo exige 32 buenas seguidas y solo una vez por evento
	// (dsSombrasNativas.inc RnsPoll).
	if (g_bloqueo[c].load(std::memory_order_acquire) || g_bloqueo_sesion[c].load(std::memory_order_acquire)) {
		static std::atomic<uint32_t> n_bl[4] {};
		const uint32_t mask = g_bloqueo_sesion[c].load(std::memory_order_relaxed) ? 31u : 3u;
		if ((n_bl[c].fetch_add(1, std::memory_order_relaxed) & mask) != 0) return Ev::Cuenta(c, false), Suma(c, CBloqueada);
		e.ctl_bloq = true;
	}
	// (12-03) Sustituida, pero 1 de cada 16 instancias sigue VERIFICANDO: un error la devuelve a la emulada (g_proven = false).
	static std::atomic<uint32_t> n_sus[4] {};
	if (Modo() == 2 && !VerificarOn()) {
		// (12-08c, log 20261208-062049-166: "comparadas 1", validada no, firmas 0) CONTROL AUTOMATICO: cada cascada se compara
		// con la capa del emulador las primeras veces (instancias de control) hasta 8 comparaciones buenas seguidas
		// (g_proven, dsSombrasNativas.inc); desde ahi se SUSTITUYE siempre que se conozca la vista de su capa, sin control ni
		// firmas. 8 malas seguidas la apagan (ya existia); y si tras kVerifTope listas de control no se valido, tambien se
		// apaga: una cascada que no se va a sustituir no prepara nada (ni descripcion, ni mallas, ni listas).
		constexpr uint32_t kVerifTope = 96;
		const bool         probada    = g_proven[c].load(std::memory_order_acquire);
		// (sombras19) Control ESPACIADO con la cascada validada: 1 instancia cada 10 s por cascada se compara con el emulador
		// (antes, una vez validada no se comparaba nada mas: log 20261208-211203-913, "VERIFICAR comparadas" quieto y los errores
		// tras rehacer el juego sus render targets sin verse). Una mala la devuelve a control hasta 8 buenas seguidas.
		static std::atomic<uint64_t> prox_ctl[4] {};
		bool control_espaciado = false;
		if (probada) {
			const uint64_t ahora = RnEnvio::AhoraNs();
			uint64_t       pc    = prox_ctl[c].load(std::memory_order_relaxed);
			if (pc == 0) prox_ctl[c].compare_exchange_strong(pc, ahora + 10'000'000'000ull);
			else if (ahora >= pc && prox_ctl[c].compare_exchange_strong(pc, ahora + 10'000'000'000ull)) control_espaciado = true;
		}
		e.ctl_esp = control_espaciado;
		if (probada && g_emu_view[c].load(std::memory_order_acquire) != 0 && !control_espaciado && !e.ctl_bloq) {
			e.sustituir = true;
			// (sombras16) Cascada ya validada y VS2 sin validar (ni vetado) con draws VS2 vistos en los ultimos ~4 s: 1 de cada
			// 8 instancias es de CONTROL (compara con la capa del emulador sin tocar la imagen del juego) para validar el VS2;
			// en las que se sustituyen, los VS2 los dibuja el emulador (huecos) hasta que este validado.
			// (sombras17, log 20261208-093731-159: "instancias de control del VS2" c2 2630 / c3 3016 con "comparaciones de
			// control con VS2: buenas 0, malas 0" y nunca vetado) Esas instancias no se sustituyen: si el VS2 no llega a
			// compararse (Describir lo rechazaba entero: MTamano) eran 1 de cada 8 instancias de c2/c3 dibujadas por el
			// emulador PARA SIEMPRE (el tope de 160 estaba detras de un return: no se alcanzaba nunca). Ahora: 1 de cada 4 (se
			// valida antes: 8 buenas seguidas) y un tope AQUI de 64 instancias de control sin validarlo -> VS2 vetado en la
			// cascada (lo dibuja el emulador como en b244314; se vuelve a probar tras un cambio de mundo, hasta 3 veces). Lo
			// que cuesta como mucho: 64 instancias de la cascada sin sustituir, unos segundos, una vez.
			constexpr uint64_t kVs2TopeControl = 64;
			static std::atomic<uint32_t> n_vs2c[4] {};
			const uint64_t fot = RnEnvio::g_fot.load(std::memory_order_relaxed), visto = g_vs2_visto_fot[c].load(std::memory_order_relaxed);
			if (RnVs2::On() && !g_vs2_proven[c].load(std::memory_order_relaxed) && !g_vs2_veto[c].load(std::memory_order_relaxed) && visto != 0 &&
			    fot + 1u - visto < 240u) {
				if (g_c[c][CVs2Control].load(std::memory_order_relaxed) - g_vs2_control_base[c].load(std::memory_order_relaxed) >= kVs2TopeControl) {
					if (!g_vs2_veto[c].exchange(true)) {
						g_vs2_veto_por[c].store(2, std::memory_order_relaxed);
						std::printf("[rn-sombras-vs2] cascada %u: VS2 VETADO (%llu instancias de control sin validarlo: buenas %llu, malas %llu; "
						            "racha buena %u): lo dibuja el emulador; se vuelve a probar tras un cambio de mundo\n",
						            c, static_cast<unsigned long long>(kVs2TopeControl), static_cast<unsigned long long>(g_vs2_cmp_ok[c].load()),
						            static_cast<unsigned long long>(g_vs2_cmp_mal[c].load()), g_vs2_ok_run[c].load());
						std::fflush(stdout);
					}
				} else if ((n_vs2c[c].fetch_add(1, std::memory_order_relaxed) & 3u) == 0) {
					e.sustituir   = false;
					e.vs2_control = true;
					Suma(c, CVs2Control);
				}
			}
		} else {
			if (!probada && g_verif_listas[c].load(std::memory_order_relaxed) >= kVerifTope && !g_apagada[c].exchange(true)) {
				Apagar(c, 2);
				std::printf("[rn-sombras] cascada %u APAGADA: %u listas de control sin 8 comparaciones buenas seguidas (la dibuja el emulador, sin coste)\n",
				            c, kVerifTope);
				std::fflush(stdout);
			}
			if (g_apagada[c].load(std::memory_order_relaxed)) return Ev::Cuenta(c, false), Suma(c, CApagadas);
			e.sustituir = false;
		}
		// (sombras-ajustes) Tras un evento, ya validada otra vez: 1 de cada 16 instancias sigue siendo de control durante
		// g_ev_ctrl_hasta (lo que se valido justo al cambiar -antes de que el juego rehaga su mapa o termine de cargar- se
		// vuelve a comprobar; una mala la devuelve al emulador: dsSombrasNativas.inc RnsPoll).
		static std::atomic<uint32_t> n_ev[4] {};
		if (e.sustituir && !e.vs2_control && RnEnvio::AhoraNs() < g_ev_ctrl_hasta[c].load(std::memory_order_relaxed) &&
		    (n_ev[c].fetch_add(1, std::memory_order_relaxed) & 15u) == 0)
			e.sustituir = false, e.ev_control = true;
	} else
		e.sustituir = Modo() == 2 && g_proven[c].load(std::memory_order_acquire) &&
		              (n_sus[c].fetch_add(1, std::memory_order_relaxed) & (g_ok_seguidas[c].load(std::memory_order_relaxed) >= 64u ? 127u : 15u)) != 0;
	// (12-07i) con 64 comparaciones buenas seguidas el control pasa de 1 de cada 16 a 1 de cada 128 (un error lo devuelve a 16)
	Ev::Cuenta(c, e.sustituir);
	if (!e.sustituir) {
		// VERIFICAR: un punto vacio al inicio del ambito (el hilo de render prepara ahi la imagen propia A[c]).
		RnEnvio::Lista* l0 = RnEnvio::Abrir(nombre);
		if (l0 == nullptr) return Suma(c, CSinLista);
		RnEnvio::Cerrar(l0);
		// (12-03, log 20261203-212958-644: pixel central de A 4003.77 / 1.49 / 3.36, B 0.04-0.28) El punto de inicio va en el
		// PRIMER DRAW del ambito, no en su apertura: entre la apertura y el primer draw el juego limpia la capa (y antes de
		// limpiarla esa memoria guarda otra cosa: A copiaba eso). Ahi el emulador ya hizo todo lo de antes (o tiene el clear
		// HTILE pendiente, que RnSombrasDespues aplica a A).
		e.l_inicio = l0;
	}
	e.lista = RnEnvio::Abrir(nombre); // (la lista del pase, abierta al abrirse su ambito: rn-envio)
	if (e.lista == nullptr) return Suma(c, CSinLista);
	e.inicio = cmd_inicio + 8;
	e.t0     = RnEnvio::AhoraNs();
	e.activo = true;
}

bool Prepara(uint32_t cap) {
	if (cap >= RenderNativo::MaxCaps) return false;
	const Estado& e = g_est[cap];
	return e.activo && e.corte == nullptr;
}

// (sombras16) Un VS2 en la instancia `cap`: anota que la cascada tiene VS2 (para las instancias de control del VS2) y dice si
// esta instancia los lleva (no vetado y: de control del VS2, o VS2 ya validado). Si no, Describe no lee nada (hueco).
bool Vs2Quiere(uint32_t cap) {
	if (cap >= RenderNativo::MaxCaps) return false;
	const Estado&  e = g_est[cap];
	const uint32_t c = e.cascada;
	if (!e.activo || c >= 4) return false;
	g_vs2_visto_fot[c].store(RnEnvio::g_fot.load(std::memory_order_relaxed) + 1u, std::memory_order_relaxed); // (+1: 0 = nunca)
	// (solo con la cascada validada: mientras se valida -o se vuelve a probar tras apagarse- los VS2 son huecos y sus
	// comparaciones son las de la cascada)
	return !g_vs2_veto[c].load(std::memory_order_relaxed) && g_proven[c].load(std::memory_order_relaxed) &&
	       (e.vs2_control || g_vs2_proven[c].load(std::memory_order_relaxed));
}

void OnDraw(uint32_t cap, const RenderNativo::Rec& r, const uint32_t* packet) {
	if (cap >= RenderNativo::MaxCaps) return;
	Estado& e = g_est[cap];
	if (!e.activo) return;
	// (12-03, log 20261203-214241-693: cascadas 0/1 con B > A en TODOS los pixeles y "nativo mas cerca" 0: los draws que la
	// lista no reproduce y van antes -p. ej. el que pone el fondo de la capa- no estaban en A) El punto de inicio va antes
	// del primer draw que la lista SI dibuja: lo de antes ya esta en la capa que se copia a A.
	Suma(e.cascada, CDrawsVistos);
	if (e.corte != nullptr) return; // (despues del corte: todo es del emulador)
	const bool pos_ok   = PosFormato(r.vword3);
	if (r.desc == RenderNativo::DOk && r.vs != 2 && r.vstride == 12u && !pos_ok) g_pos_formato_mal.fetch_add(1, std::memory_order_relaxed);
	// (sombras16) VS2: sin V# de posicion (el VS lee sus flujos). Va en la lista si su cascada no lo veto y: en una instancia
	// de control del VS2 (OnOpen, cascada ya validada) o con el VS2 ya validado. En las demas (control de la cascada aun sin
	// validar, o se sustituye sin VS2 validado) es un hueco: lo dibuja el emulador; asi el VS2 nunca retrasa ni apaga la
	// validacion de la cascada.
	bool       descrito = r.desc == RenderNativo::DOk && (r.vs == 2 || (r.vstride == 12u && pos_ok));
	if (r.vs2 != 0) { // (VS2 descrito; o sin describir porque esta instancia no lo lleva: Vs2Quiere)
		Suma(e.cascada, CVs2Vistos);
		if (r.desc == RenderNativo::DVs2 && r.vs2_motivo == 0xffu) Suma(e.cascada, CVs2Fuera);
	}
	// (sombras16) En una instancia de control del VS2 la lista EMPIEZA en el primer VS2 descrito (lo de antes lo hace el
	// emulador y ya esta en la capa que se copia a la imagen propia): asi cada comparacion de control lleva VS2.
	if (e.vs2_control && e.primero == nullptr && !(descrito && r.vs == 2)) descrito = false;
	const bool tramos   = e.sustituir && TramosOn();
	const bool es_ind   = packet[0] == 0xc0032500u;
	const bool pegado   = es_ind && e.prev_ind != nullptr && packet >= e.prev_ind + 5 && packet - (e.prev_ind + 5) <= 8;
	e.prev_ind          = es_ind ? packet : nullptr;
	if (tramos) {
		const auto& cp = RenderNativo::g_caps[cap];
		if (cp.tras_raro != e.raro_visto || cp.raros != e.raros_visto) { // (un paquete raro u otro bloque desde el draw anterior)
			if (e.primero != nullptr) Suma(e.cascada, CHuecoRaro);
			e.raro_visto = cp.tras_raro, e.raros_visto = cp.raros, e.hueco = true;
		}
		if (descrito && e.cam != 0 && r.cam_src != e.cam) {
			descrito = false;
			Suma(e.cascada, CHuecoCam);
		} else if (!descrito) {
			Suma(e.cascada, CHuecoDesc);
		}
		if (!descrito) {
			++e.omitidos;
			e.ultimo_omitido = packet;
			e.hueco          = true;
			return;
		}
	}
	if (!descrito && e.primero != nullptr) { // (el corte: aqui acaba la lista)
		// (12-04, fatal "m_draw_indirect_args_base_addr == 0" en DrawIndirect con 29f194f) El punto ya no va EN el draw no
		// descrito (un DRAW_INDIRECT / DRAW_INDEX_INDIRECT, cuyo SET_BASE va justo antes y que el emulador procesa en tandas
		// con los siguientes) sino justo DETRAS del ultimo draw descrito: ningun punto de rn-envio cae en un draw indirecto.
		e.corte           = e.tras_ultimo != nullptr ? e.tras_ultimo : packet;
		e.tras_raro_corte = RenderNativo::g_caps[cap].tras_raro;
		e.raros_corte     = RenderNativo::g_caps[cap].raros;
		return;
	}
	if (descrito) e.tras_ultimo = packet + (((packet[0] >> 16u) & 0x3fffu) + 2u);
	if (descrito && e.primero == nullptr) {
		e.primero = packet;
		e.inicio  = packet; // (el tramo sustituible empieza en el primer draw descrito)
	}
	if (e.l_inicio != nullptr && descrito) { // (el punto de inicio)
		RnEnvio::Lista* l0 = e.l_inicio;
		e.l_inicio         = nullptr;
		if (!RnSombras::Registrar(packet, e.cascada, TInicio, 0, nullptr, 0, e.ep)) {
			RnEnvio::Descartar(l0);
			Suma(e.cascada, CSinLista);
		} else if (!RnEnvio::AsociarPunto(l0, packet)) {
			Suma(e.cascada, CSinLista);
		}
	}
	if (!descrito) {
		++e.omitidos;
		e.ultimo_omitido = packet;
		return;
	}
	if (e.cam == 0) e.cam = r.cam_src, e.cam_dst = r.cam_dst;
	else if (e.cam != r.cam_src) e.mezcla_camara = true;
	Dibujo d {};
	d.paquete = packet;
	d.vbase   = r.vbase;
	d.ibase   = r.ibase;
	d.vbytes  = r.vrecords * 12u;
	d.icount  = r.icount;
	d.istart  = r.istart;
	d.index32 = r.index32;
	d.vs      = r.vs;
	d.ras_ok  = r.ras_ok, d.ras_modo = r.ras_modo, d.ras_pof_mask = r.ras_pof_mask;
	std::memcpy(d.ras_pof, r.ras_pof, sizeof(d.ras_pof));
	for (uint32_t i = 0; i < 7; ++i) d.ras_src[i] = r.ras_src[i], d.ras_kind[i] = r.ras_kind[i];
	std::memcpy(d.push, r.obj, sizeof(r.obj));
	d.obj_addr = r.obj_addr;
	d.t3_addr  = r.t3_addr;
	std::memcpy(d.snap, r.snap, sizeof(d.snap));
	d.snap_mask = r.snap_mask, d.snap_i32 = r.snap_i32, d.cam_src = r.cam_src, d.cam_dst = r.cam_dst;
	std::memcpy(d.push + 12, r.t3, sizeof(r.t3));
	d.frag = r.frag;
	d.ind = r.ind, d.isize = r.isize, d.args_addr = r.args_addr;
	d.corta  = tramos && e.hueco ? 1u : 0u;
	d.pegado = pegado ? 1u : 0u;
	d.vs2    = -1;
	if (r.vs == 2) { // (sombras16: lo que Describe dejo en este hilo para este draw)
		d.vs2 = static_cast<int32_t>(e.vs2v.size());
		e.vs2v.push_back(RenderNativo::t_vs2);
	}
	e.hueco  = false;
	if (d.ind != 0) Suma(e.cascada, CIndDescritos);
	d.puras = 0;
	if (d.frag != 0) {
		std::memcpy(d.fp, r.fp, sizeof(d.fp));
		std::memcpy(d.tn, r.tn, sizeof(d.tn));
		std::memcpy(d.sn, r.sn, sizeof(d.sn));
		std::memcpy(d.ta, r.ta, sizeof(d.ta));
		std::memcpy(d.sa, r.sa, sizeof(d.sa));
		d.uvbase = r.uvbase, d.uvstride = r.uvstride, d.uvrecords = r.uvrecords, d.uvword3 = r.uvword3;
	}
	e.dibujos.push_back(d);
	PurasAprender(e, d, r); // (sombras-puras: el draw del PM4 que corresponde a una entrada del juego -> plantilla)
}

void OnAbort(uint32_t cap) {
	if (cap >= RenderNativo::MaxCaps) return;
	Estado& e = g_est[cap];
	if (e.puras != 0) PurasHueco(e.cascada, e.puras), e.puras = 0; // (sombras-puras)
	if (e.lista != nullptr) RnEnvio::Descartar(e.lista);
	if (e.l_inicio != nullptr) RnEnvio::Descartar(e.l_inicio);
	e.lista    = nullptr;
	e.l_inicio = nullptr;
	e.activo   = false;
}

// (12-08f) push[12] = 1 (bits): fila por cuaternion (bdce6da3), no las 3 filas de una matriz.
[[nodiscard]] inline bool PushQuat(const float* push) {
	uint32_t m = 0;
	std::memcpy(&m, &push[12], 4);
	return m == 1u;
}
// (12-03, log 20261203-205912-171: VERIFICAR iguales 0 %, "nativo mas cerca" en todo) Cada 5 s por cascada, el primer
// draw instanciado de la lista transformado EN LA CPU con lo mismo que recibe gpu_rn_sombras.vert (filas, camara+0xc0 /
// +0x1c0 del anillo): 3 vertices -> clip, NDC y pixel con el viewport; y la camara de origen frente al destino (lista[1],
// la copia del fotograma anterior: con la camara quieta deberian coincidir).
template <typename E, typename En, typename Dy>
void Diagnostico(uint32_t c, const E& e, const void* cam, const En* enl, const Dy& d) {
	static std::atomic<uint64_t> proximo[4] {};
	const uint64_t ahora = RnEnvio::AhoraNs();
	uint64_t       p     = proximo[c].load(std::memory_order_relaxed);
	if (ahora < p || !proximo[c].compare_exchange_strong(p, ahora + 5000000000ull)) return;
	const auto* C = static_cast<const float*>(cam);
	const auto  Cf = [&](uint32_t off) { return C[off / 4u]; };
	// origen frente a destino
	float dst[0x720 / 4];
	float max_d = 0;
	uint32_t distintos = 0;
	const bool dst_ok = e.cam_dst != 0 && RenderNativo::Lee(e.cam_dst, dst, sizeof(dst));
	if (dst_ok)
		for (uint32_t i = 0; i < 0x720 / 4; ++i)
			if (dst[i] != C[i]) ++distintos, max_d = std::max(max_d, std::fabs(dst[i] - C[i]));
	std::printf("[rn-sombras-diag] cascada %u: camara origen 0x%llx destino 0x%llx: %s %u de 456 floats distintos (max %g) | "
	            "matriz +0xc0: %g %g %g %g / %g %g %g %g / %g %g %g %g / %g %g %g %g | +0x1c0: %g %g | viewport %g %g %g %g "
	            "[%g, %g] tijera %d %d %d %d, prueba %u escritura %u op %u, sesgo %u (%g %g %g), cara %u/%u\n",
	            c, static_cast<unsigned long long>(e.cam), static_cast<unsigned long long>(e.cam_dst), dst_ok ? "" : "(destino ilegible)",
	            distintos, double(max_d), Cf(0xc0), Cf(0xc4), Cf(0xc8), Cf(0xcc), Cf(0xd0), Cf(0xd4), Cf(0xd8), Cf(0xdc), Cf(0xe0),
	            Cf(0xe4), Cf(0xe8), Cf(0xec), Cf(0xf0), Cf(0xf4), Cf(0xf8), Cf(0xfc), Cf(0x1c0), Cf(0x1c4), d.vp[0], d.vp[1],
	            d.vp[2], d.vp[3], d.vp[4], d.vp[5], d.sc[0], d.sc[1], d.sc[2], d.sc[3], d.depth_test, d.depth_write,
	            d.depth_compare, d.bias_enable, d.bias_constant, d.bias_clamp, d.bias_slope, d.cull, d.face);
	for (size_t k = 0; k < e.dibujos.size(); ++k) {
		const auto& dr = e.dibujos[k];
		if (dr.vs != 1 || PushQuat(dr.push) || enl[k].vb == VK_NULL_HANDLE) continue; // (12-08f: el cuaternion no se transforma aqui)
		const uint32_t isz = dr.index32 != 0 ? 4u : 2u;
		uint32_t       idx[3] {};
		for (uint32_t j = 0; j < 3 && j < dr.icount; ++j) {
			uint32_t v = 0;
			if (!RenderNativo::Lee(dr.ibase + (uint64_t {dr.istart} + j) * isz, &v, isz)) return;
			idx[j] = isz == 2u ? (v & 0xffffu) : v;
		}
		std::printf("[rn-sombras-diag] cascada %u draw %zu de %zu: indices %u (inicio %u), V# base 0x%llx, filas %g %g %g %g / %g %g "
		            "%g %g / %g %g %g %g, PS %u\n",
		            c, k, e.dibujos.size(), dr.icount, dr.istart, static_cast<unsigned long long>(dr.vbase), dr.push[0], dr.push[1],
		            dr.push[2], dr.push[3], dr.push[4], dr.push[5], dr.push[6], dr.push[7], dr.push[8], dr.push[9], dr.push[10],
		            dr.push[11], dr.frag);
		for (uint32_t j = 0; j < 3; ++j) {
			float q[3] {};
			if (!RenderNativo::Lee(dr.vbase + uint64_t {idx[j]} * 12u, q, sizeof(q))) return;
			const float* r = dr.push;
			const float wx = r[3] + r[2] * q[2] + r[1] * q[1] + r[0] * q[0];
			const float wy = r[7] + r[6] * q[2] + r[5] * q[1] + r[4] * q[0];
			const float wz = r[11] + r[10] * q[2] + r[9] * q[1] + r[8] * q[0];
			const float X = Cf(0xc0) * wx + Cf(0xc4) * wy + Cf(0xc8) * wz + Cf(0xcc);
			const float Y = Cf(0xd0) * wx + Cf(0xd4) * wy + Cf(0xd8) * wz + Cf(0xdc);
			const float Z = Cf(0xe0) * wx + Cf(0xe4) * wy + Cf(0xe8) * wz + Cf(0xec);
			const float W = Cf(0xf0) * wx + Cf(0xf4) * wy + Cf(0xf8) * wz + Cf(0xfc);
			const float Xf = X + Cf(0x1c0) * W, Yf = Y + Cf(0x1c4) * W;
			const float nx = Xf / W, ny = Yf / W, nz = Z / W;
			std::printf("[rn-sombras-diag]   v%u (indice %u): pos %g %g %g -> mundo %g %g %g -> clip %g %g %g %g -> NDC %g %g %g -> "
			            "pixel %g %g, profundidad %g\n",
			            j, idx[j], q[0], q[1], q[2], wx, wy, wz, Xf, Yf, Z, W, nx, ny, nz, d.vp[0] + (nx + 1.0f) * 0.5f * d.vp[2],
			            d.vp[1] + (ny + 1.0f) * 0.5f * d.vp[3], d.vp[4] + nz * (d.vp[5] - d.vp[4]));
		}
		break;
	}
	std::fflush(stdout);
}

// (12-03, log 20261203-223048-037: +3,7 ms/fot con la lectura de mallas en el hilo del juego) CACHE DE MALLAS en un hilo
// aparte: el hilo del juego solo BUSCA (sin leer nada); lo que falta lo pide y ese draw se omite este fotograma. El hilo
// "rn-mallas" lee de la memoria del juego (Lee) indices + vertices [min, max] (+ la UV en float) y los deja en un bufer
// propio persistente (64 MiB, visible por la CPU, VERTEX|INDEX) para todos los fotogramas siguientes. Lleno: no se anade.
namespace Mallas {
struct Clave {
	uint64_t vbase, ibase, uvbase;
	uint32_t istart, icount, index32, vbytes, uvstride, uvrecords, uvword3;
	uint32_t ind; // (12-08 sombras-ind: IB entero; vertices desde el 0 -> voff = 0, el vertice base lo ponen los args)
	// (sombras16) VS2: copia EN CRUDO de [vbase, vbase + vbytes): 1 un flujo de vertices (su V# entero), 2 los indices de un
	// draw (index32 dice el tamano: con 32 bits se mira si hay indices negativos, el camino de descompresion de fd43f583).
	uint32_t crudo;
	bool     operator==(const Clave&) const = default;
};
struct Entrada {
	std::atomic<uint64_t> hk {0};     // 0 libre; si no, hash | 1 (se reserva antes de escribir k)
	std::atomic<uint32_t> estado {0}; // 0 escribiendose, 1 pedida, 2 lista, 3 no se puede
	Clave                 k {};
	uint64_t              io = 0, vo = 0, uvo = 0;
	int32_t               voff = 0;
	uint32_t              motivo = 0; // (3: 1 vertices a cero/basura, 2 UV ilegible)
	// (12-07, log 20261204-004939-438: cascada 3 con sin_malla 13013 y 0 listas, [rn-mallas] "no se pueden 240" todas por
	// vertices a cero/basura; en 20261204-003103-906 la misma cascada si grababa) Un fallo por vertices a cero/basura (1) o
	// por lectura (3) puede ser una malla que aun no estaba cargada cuando se leyo (streaming): antes quedaba imposible para
	// toda la partida. Ahora se vuelve a pedir pasado un tiempo (2 s, 4 s, ... hasta 6 intentos).
	std::atomic<int64_t>  reintento_ms {0}; // (0 = nunca; si no, instante steady en ms a partir del que se vuelve a pedir)
	uint32_t              intentos = 0;     // (solo el hilo rn-mallas)
	uint64_t              gpu_va = 0, gpu_bytes = 0, gpu_dst = 0; // (12-07h: malla escrita por la GPU; se escriben antes de estado 4)
	uint32_t              neg = 0; // (sombras16, crudo 2 de 32 bits: algun indice con el bit 31, v5 negativo en el VS)
	uint32_t              lo = 0, hi = 0; // (sombras17, crudo 2: el menor y el mayor indice; lo > hi sin indices)
	std::atomic<uint8_t>  seg {0xff};     // (sombras18) segmento del bufer donde esta su sitio (0xff: sin sitio)
	// (sombras24) sus bytes se copiaron de la GPU (region escrita por la GPU); gpu_va/gpu_bytes/gpu_dst ahora siempre (tambien
	// las copiadas de la CPU): con ellos se recopia GPU->GPU si la GPU la reescribe en su sitio (RnEscritasGpu)
	uint8_t               de_gpu = 0;
	uint64_t              sitio = 0, tam = 0; // (sombras18) su sitio entero en el bufer (indices + vertices + UV / crudo)
	std::atomic<uint32_t> uso {0};        // (sombras18) ultimo fotograma (bits bajos) en que Buscar la devolvio
	std::atomic<uint32_t> mud {0};        // (sombras18) 1: mudandose (copia GPU->GPU de su sitio a mud_dst en vuelo)
	uint64_t              mud_dst = 0;
	uint8_t               mud_seg = 0xff;
	// (sombras18) cerrojo de secuencia: +2 cada vez que el hilo rn-mallas la (re)prepara; +1 / +1 alrededor de una mudanza
	// (impar = cambiando sus campos). Quien la uso comprueba al acabar que sigue igual y par (Sigue): una retirada / vuelta a
	// pedir / mudanza mientras un hilo leia sus campos no se cuela.
	std::atomic<uint32_t> gen {0};
};
constexpr uint32_t   N = 1u << 15u;
constexpr uint64_t   Bytes = 60ull << 20u; // (12-08: los ultimos 4 MiB del bufer de 64 son el anillo de args indirectos, RnSombras::ArgsOff)
inline Entrada       g_e[N];
inline VkBuffer      g_buf = VK_NULL_HANDLE;
inline VmaAllocation g_mem = nullptr;
inline uint8_t* volatile g_cpu = nullptr; // (escrito una vez dentro de call_once)
inline uint64_t      g_usado = 0; // (solo el hilo rn-mallas)
// (nunca se destruyen: el hilo sigue esperando al salir del proceso; destruirlos colgaba la salida)
inline std::mutex&              g_mx   = *new std::mutex;
inline std::condition_variable& g_cv   = *new std::condition_variable;
inline std::vector<uint32_t>&   g_cola = *new std::vector<uint32_t>;
inline std::once_flag          g_once;
inline std::atomic<uint64_t>   g_listas {0}, g_fallos {0}, g_bytes {0}, g_lleno {0};
inline std::atomic<uint64_t>   g_reintentos {0}, g_recuperadas {0}; // (12-07: re-pedidas tras fallo 1/3 y las que luego salieron)
inline std::atomic<uint64_t>   g_motivos[6] {};
// (12-07b) Motivo 1 desglosado para saber la causa: [0] todo a cero y la region la escribio la GPU (la copia limpia
// falla: los bytes buenos estan en la GPU, no en el backing), [1] todo a cero con region limpia (aun no cargada:
// streaming), [2] basura con region GPU, [3] basura con region limpia (formato/V# mal interpretado). Muestras: 4.
inline std::atomic<uint64_t>   g_m1[4] {};
inline std::atomic<uint32_t>   g_m1_muestras {0}; // (no se pueden: 0 otro/tamano, 1 vertices cero/basura, 2 UV, 3 lectura, 4 rango V#, 5 sin sitio)
inline std::atomic<uint64_t>   g_vs2_gpu {0}, g_vs2_bytes {0}; // (sombras16: copias en crudo de regiones escritas por la GPU -> no; bytes copiados)
inline std::atomic<uint64_t>   g_vs2_porgpu {0}; // (sombras18: copias en crudo hechas GPU->GPU -regiones escritas por la GPU-)

// (sombras18) EXPULSION GRADUAL sin parar nada. Log 20261208-111729-334: "vaciado n.o 3 (cache de mallas llena)" en pleno
// juego (2627 mallas / 62,9 MB fuera de golpe, 105 ms con las sombras del emulador y despues todas las mallas pedidas otra
// vez = tiron). Ahora el bufer de mallas son 4 SEGMENTOS de 15 MiB en anillo: se reserva en el actual; al pasar su mitad
// empieza a RETIRARSE el siguiente (el mas viejo): las usadas en los ultimos 300 fotogramas se MUDAN al actual (copia
// GPU->GPU dentro del bufer en el hilo de render; siguen sirviendo desde el sitio viejo hasta que acaba: sin huecos), las
// demas pasan a estado 5 (si vuelven a hacer falta, Buscar las pide otra vez), y su sitio queda libre cuando (a) ningun OnClose
// que pudo leerlas sigue dentro (epoca: Vac::Uso) y (b) la GPU acabo todo lo grabado hasta entonces (RnEnvio::TodoHecho) y
// 4 fotogramas mas. Todo lo hace el hilo rn-mallas preguntando, sin esperar: ni el hilo del juego ni el de render paran. Si
// el siguiente aun no esta libre cuando hace falta, esa malla falla 100 ms (hueco de un fotograma) y se vuelve a pedir.
constexpr uint32_t Segs     = 4;
constexpr uint64_t SegBytes = Bytes / Segs;
inline uint32_t    g_seg = 0;       // (solo el hilo rn-mallas) segmento donde se reserva
inline uint64_t    g_seg_off = 0;   // (solo el hilo rn-mallas) bytes usados de g_seg
inline std::atomic<uint32_t> g_seg_estado[Segs] {}; // 0 libre, 1 en uso, 2 retirandose
inline uint32_t    g_ret_fase = 0, g_ret_seg = 0; // (solo el hilo rn-mallas) 0 nada; 1 marcando; 2 OnClose de antes; 3 GPU
inline uint64_t    g_ret_epoca = 0, g_ret_fot = 0, g_ret_t = 0;
inline std::atomic<uint64_t> g_retiros {0}, g_retiradas {0}, g_repedidas {0}, g_espera_seg {0};
inline std::atomic<uint64_t> g_mudadas {0}, g_mud_mal {0}; // (sombras18) mallas recientes MUDADAS (copia GPU->GPU) / mudanzas fallidas
inline std::atomic<int32_t>  g_mud_pend {0};               // mudanzas en vuelo
constexpr uint32_t           MudBit = 0x80000000u;          // (en MallaGpu::entrada: es una mudanza, no una malla nueva)
constexpr uint64_t           VaPropia = 1ull << 63u;        // (en MallaGpu::va: el origen es el propio bufer de mallas, desplazamiento)
constexpr uint32_t           Reciente = 300;               // (fotogramas: usada hace menos -> se muda; si no, se retira)
[[nodiscard]] inline uint64_t BytesEnUso() { // (aprox.: segmentos ocupados enteros + lo usado del actual)
	uint64_t n = 0;
	for (uint32_t s = 0; s < Segs; ++s)
		if (s != g_seg && g_seg_estado[s].load(std::memory_order_relaxed) != 0u) n += SegBytes;
	return n + g_seg_off;
}
inline void RetirarPedir(uint32_t r) {
	if (g_ret_fase != 0 || r >= Segs || g_seg_estado[r].load(std::memory_order_relaxed) != 1u) return;
	g_ret_seg = r;
	g_seg_estado[r].store(2, std::memory_order_relaxed);
	g_ret_fase = 1;
}
// El sitio de n bytes (alineado a 16) en el segmento actual o el siguiente si esta libre. ~0: demasiado grande; ~1: sin sitio
// ahora (el siguiente aun se retira).
inline uint64_t Reservar(uint64_t n, uint8_t& seg) {
	if (n == 0 || n > SegBytes) return ~0ull;
	uint64_t a = (g_seg_off + 15u) & ~15ull;
	if (a + n > SegBytes) {
		const uint32_t sig = (g_seg + 1u) % Segs;
		if (g_seg_estado[sig].load(std::memory_order_acquire) != 0u) {
			RetirarPedir(sig);
			g_espera_seg.fetch_add(1, std::memory_order_relaxed);
			return ~1ull;
		}
		g_seg = sig, g_seg_off = 0, a = 0;
	}
	g_seg_estado[g_seg].store(1, std::memory_order_relaxed);
	g_seg_off = a + n;
	if (g_seg_off > SegBytes / 2u) RetirarPedir((g_seg + 1u) % Segs); // (el mas viejo, con tiempo de sobra)
	seg = static_cast<uint8_t>(g_seg);
	return uint64_t {g_seg} * SegBytes + a;
}

[[nodiscard]] inline uint64_t Hash(const Clave& k) {
	uint64_t h = 0xcbf29ce484222325ull;
	const auto m = [&](uint64_t v) { h = (h ^ v) * 0x100000001b3ull; };
	m(k.vbase), m(k.ibase), m(k.uvbase), m(k.istart), m(k.icount), m(k.index32), m(k.uvword3), m(k.ind);
	if (k.crudo != 0) m(k.crudo), m(k.vbytes); // (sombras16; las de siempre, la clave de siempre)
	return h;
}

inline bool VaciarSiSePuede(); // (sombras17, abajo; solo este hilo)
inline void RetirarPaso();     // (sombras18, abajo; solo este hilo)

// (sombras32) Prepara la entrada i (copia a su sitio del bufer). La llaman el hilo rn-mallas y, para las mallas pequenas en su
// primer uso, el hilo del juego (Sitio, abajo). Siempre con g_prep_mx: el sitio (Reservar: g_seg/g_seg_off/g_usado), la
// retirada y el vaciado son de quien lo tiene; i ya salio de g_cola (nadie mas la prepara).
inline std::mutex& g_prep_mx = *new std::mutex;
inline void Preparar(uint32_t i, std::vector<uint8_t>& crudo, std::vector<uint8_t>& indices) {
	Entrada&     e = g_e[i];
	const Clave& k = e.k;
	e.gen.fetch_add(2, std::memory_order_acq_rel); // (sombras18: antes de tocar sus campos)
	const auto   falla = [&](uint32_t m) {
            e.motivo = m;
            int64_t cuando = 0;
            const int64_t ahora_ms = std::chrono::duration_cast<std::chrono::milliseconds>(std::chrono::steady_clock::now().time_since_epoch()).count();
            if ((m == 1u || m == 3u) && e.intentos < 6u) {
            ++e.intentos;
            cuando = ahora_ms + 2000 * int64_t {e.intentos};
            } else if (m == 5u) {
            cuando = ahora_ms + 100; // (sombras18: sin sitio AHORA -el segmento siguiente aun se retira-: otra vez en 100 ms)
            }
            e.seg = 0xff;
            e.reintento_ms.store(cuando, std::memory_order_relaxed);
            g_motivos[m < 6 ? m : 0].fetch_add(1, std::memory_order_relaxed);
            g_fallos.fetch_add(1, std::memory_order_relaxed);
            e.estado.store(3, std::memory_order_release);
	};
	if (k.crudo != 0) {
		// (sombras16, VS2) [vbase, vbase + vbytes) tal cual. Solo de regiones LIMPIAS (escritas por la CPU del juego: una
		// escrita por la GPU puede estar vieja en el backing -> el VS2 la deja al emulador) y que no sean todo ceros (malla
		// aun sin cargar: se vuelve a intentar).
		const uint64_t n = k.vbytes;
		if (g_cpu == nullptr || n == 0 || n > RnVs2::MaxFlujo) {
			falla(0);
			return;
		}
		uint8_t        seg = 0xff;
		const uint64_t a   = Reservar(n, seg);
		if (a == ~0ull) {
			falla(0);
			return;
		}
		if (a == ~1ull) {
			g_lleno.fetch_add(1, std::memory_order_relaxed);
			falla(5);
			return;
		}
		if (!Libs::LibKernel::Memory::TryReadGpuCleanBackingToHost(k.vbase, g_cpu + a, n)) {
			g_vs2_gpu.fetch_add(1, std::memory_order_relaxed);
			// (sombras18, log 20261208-111729-334: "cache de mallas en crudo 0.0 MB copiados", "regiones escritas por la GPU
			// rechazadas 3", VS2 "sin malla" 234 y 0 comparaciones: los indices / flujos de los VS2 de las listas de control
			// estan en regiones que escribio la GPU -subidas por DMA/copia de la GPU-: el backing no vale y se rechazaban
			// para siempre -falla(1), 6 reintentos-. Como las mallas de siempre con MALLAS_GPU: copia GPU->GPU desde la
			// cache de buferes del emulador en el hilo de render, estado 4 hasta que acaba.) Sin poder leer los indices en
			// la CPU: rango desconocido (los flujos grandes no van) y, con 32 bits, "puede haber negativos" (el camino de
			// la camara de fd43f583 no va): lo seguro.
			if (RnSombras::MallasGpuOn()) {
				e.seg = seg, e.sitio = a, e.tam = n;
				e.neg = k.crudo == 2u && k.index32 != 0 ? 1u : 0u;
				e.lo = 1, e.hi = 0;
				e.io = e.vo = a, e.uvo = 0, e.voff = 0;
				e.gpu_va = k.vbase, e.gpu_bytes = n, e.gpu_dst = a, e.de_gpu = 1;
				e.estado.store(4, std::memory_order_release);
				{
					std::lock_guard lk(RnSombras::g_mg_mx);
					RnSombras::g_mg_cola.push_back({i, k.vbase, n, a});
				}
				RnSombras::g_mg_pedidas.fetch_add(1, std::memory_order_relaxed);
				g_vs2_porgpu.fetch_add(1, std::memory_order_relaxed);
				g_vs2_bytes.fetch_add(n, std::memory_order_relaxed);
				return;
			}
			falla(1);
			return;
		}
		e.seg = seg, e.sitio = a, e.tam = n;
		bool cero = true;
		for (uint64_t j = 0; j + 4u <= n && cero; j += 4u) {
			uint32_t w;
			std::memcpy(&w, g_cpu + a + j, 4);
			cero = w == 0;
		}
		if (cero && k.crudo == 1u) {
			g_m1[1].fetch_add(1, std::memory_order_relaxed);
			falla(1);
			return;
		}
		e.neg = 0;
		e.lo = 1, e.hi = 0;
		if (k.crudo == 2u) { // (sombras17: y el rango de indices -los flujos grandes se copian solo en ese rango-)
			uint32_t lo = ~0u, hi = 0;
			if (k.index32 != 0) {
				for (uint64_t j = 0; j + 4u <= n; j += 4u) {
					uint32_t w;
					std::memcpy(&w, g_cpu + a + j, 4);
					if ((w >> 31u) != 0) e.neg = 1;
					lo = w < lo ? w : lo, hi = w > hi ? w : hi;
				}
			} else {
				for (uint64_t j = 0; j + 2u <= n; j += 2u) {
					uint16_t w;
					std::memcpy(&w, g_cpu + a + j, 2);
					lo = w < lo ? w : lo, hi = w > hi ? w : hi;
				}
			}
			if (lo <= hi) e.lo = lo, e.hi = hi;
		}
		g_usado += n;
		e.io = e.vo = a, e.uvo = 0, e.voff = 0;
		e.gpu_va = k.vbase, e.gpu_bytes = n, e.gpu_dst = a, e.de_gpu = 0; // (sombras24: recopiable si la GPU la reescribe)
		g_vs2_bytes.fetch_add(n, std::memory_order_relaxed);
		g_listas.fetch_add(1, std::memory_order_relaxed);
		if (e.intentos != 0) g_recuperadas.fetch_add(1, std::memory_order_relaxed);
		g_bytes.store(BytesEnUso(), std::memory_order_relaxed);
		e.estado.store(2, std::memory_order_release);
		return;
	}
	const uint32_t isz = k.index32 != 0 ? 4u : 2u;
	const uint64_t ib  = uint64_t {k.icount} * isz;
	if (g_cpu == nullptr || k.icount == 0 || k.icount > (1u << 20u)) {
		falla(0);
		return;
	}
	// (sombras18) los indices primero a un bufer propio: el sitio (indices + vertices + UV, contiguo) se reserva cuando
	// se sabe el total
	indices.resize(ib);
	if (!RenderNativo::Lee(k.ibase + uint64_t {k.istart} * isz, indices.data(), ib)) {
		falla(3);
		return;
	}
	uint32_t lo = ~0u, hi = 0;
	for (uint32_t j = 0; j < k.icount; ++j) {
		const uint32_t v = isz == 4u ? reinterpret_cast<const uint32_t*>(indices.data())[j]
		                             : reinterpret_cast<const uint16_t*>(indices.data())[j];
		lo = std::min(lo, v), hi = std::max(hi, v);
	}
	if (k.ind != 0 && lo <= hi) lo = 0; // (indirecto: el draw usa vertexOffset de los args, no -lo)
	// (12-08c, log 20261208-062049-166: "indices fuera del V#" 11, para siempre) El IB de un indirecto lleva varias mallas /
	// LOD: su maximo puede pasar del V#, pero el draw (vertice base + indices de los args) solo lee dentro del V# (fuera,
	// el emulado lee 0). Se copian los vertices del V# entero y el enlace se limita a vbytes (robustez).
	if (k.ind != 0 && lo <= hi && k.vbytes >= 12u && uint64_t {hi} * 12u + 12u > uint64_t {k.vbytes}) hi = k.vbytes / 12u - 1u;
	const uint64_t vb  = uint64_t {hi - lo + 1u} * 12u;
	const uint64_t uvb = k.uvbase != 0 ? uint64_t {hi - lo + 1u} * 8u : 0u;
	if (lo > hi || uint64_t {hi} * 12u + 12u > uint64_t {k.vbytes} || vb > (16ull << 20u)) {
		falla(4u);
		return;
	}
	const uint64_t r_v = (ib + 15u) & ~15ull, r_u = (r_v + vb + 15u) & ~15ull; // (relativos al sitio)
	uint8_t        seg = 0xff;
	const uint64_t a_i = Reservar(r_u + uvb, seg);
	if (a_i == ~0ull) {
		falla(0);
		return;
	}
	if (a_i == ~1ull) {
		g_lleno.fetch_add(1, std::memory_order_relaxed);
		falla(5);
		return;
	}
	e.seg = seg, e.sitio = a_i, e.tam = r_u + uvb;
	std::memcpy(g_cpu + a_i, indices.data(), ib);
	const uint64_t a_v = a_i + r_v, a_u = a_i + r_u;
	bool v_gpu = false; // (la copia limpia fallo: region marcada como escrita por la GPU)
	if (!Libs::LibKernel::Memory::TryReadGpuCleanBackingToHost(k.vbase + uint64_t {lo} * 12u, g_cpu + a_v, vb)) {
		v_gpu = true;
		if (!RenderNativo::Lee(k.vbase + uint64_t {lo} * 12u, g_cpu + a_v, vb)) {
			falla(3);
			return;
		}
	}
	// (12-07c) Region de vertices escrita por la GPU: el backing puede estar a cero, con basura o VIEJO aunque parezca
	// valido (geometria de otro momento). Con KYTY_RN_SOMBRAS_MALLAS_GPU=1 se copia SIEMPRE desde la GPU.
	const bool por_gpu = v_gpu && RnSombras::MallasGpuOn();
	if (!por_gpu) { // (vertices a cero = escritos por la GPU; no finitos o > 1e5 = basura: no se dibujan)
		const auto* q = reinterpret_cast<const uint32_t*>(g_cpu + a_v);
		const auto* f = reinterpret_cast<const float*>(g_cpu + a_v);
		bool        cero = true, basura = false;
		for (uint64_t j = 0; j < vb / 4u; ++j) cero = cero && (q[j] & 0x7fffffffu) == 0, basura = basura || !(std::fabs(f[j]) < 1.0e5f);
		if (cero || basura) {
			const uint32_t sub = (cero ? 0u : 2u) + (v_gpu ? 0u : 1u);
			g_m1[sub].fetch_add(1, std::memory_order_relaxed);
			if (g_m1_muestras.fetch_add(1, std::memory_order_relaxed) < 4u) {
				uint64_t j0 = 0;
				while (j0 < vb / 4u && std::fabs(f[j0]) < 1.0e5f && (q[j0] & 0x7fffffffu) == 0) ++j0;
				std::printf("[rn-mallas-m1] %s, region %s: V# base 0x%llx vbytes %u, indices %u (inicio %u, %s) rango %u..%u, primer "
				            "float raro [%llu] = %g (0x%08x), primeros %g %g %g\n",
				            cero ? "todo a cero" : "basura", v_gpu ? "ESCRITA POR LA GPU" : "limpia",
				            static_cast<unsigned long long>(k.vbase), k.vbytes, k.icount, k.istart, k.index32 != 0 ? "32 bits" : "16 bits",
				            lo, hi, static_cast<unsigned long long>(j0), j0 < vb / 4u ? f[j0] : 0.0f, j0 < vb / 4u ? q[j0] : 0u,
				            f[0], vb >= 8u ? f[1] : 0.0f, vb >= 12u ? f[2] : 0.0f);
				std::fflush(stdout);
			}
			falla(1);
			return;
		}
	}
	if (uvb != 0) {
		uint32_t eb = 0;
		if (!UvFormato(k.uvword3, eb) || k.uvstride < eb) {
			falla(2);
			return;
		}
		auto*          out   = reinterpret_cast<float*>(g_cpu + a_u);
		const uint32_t hasta = std::min(hi + 1u, k.uvrecords);
		std::memset(out, 0, uvb);
		if (hasta > lo) {
			crudo.resize(uint64_t {hasta - lo - 1u} * k.uvstride + eb);
			if (!RenderNativo::Lee(k.uvbase + uint64_t {lo} * k.uvstride, crudo.data(), crudo.size())) {
				falla(2);
				return;
			}
			for (uint32_t j = 0; j < hasta - lo; ++j) UvLeer(k.uvword3, crudo.data() + uint64_t {j} * k.uvstride, out[2 * j], out[2 * j + 1]);
		}
	}
	g_usado += r_u + uvb;
	e.io = a_i, e.vo = a_v, e.uvo = a_u, e.voff = -static_cast<int32_t>(lo);
	e.gpu_va = k.vbase + uint64_t {lo} * 12u, e.gpu_bytes = vb, e.gpu_dst = a_v; // (sombras24: tambien las de la CPU)
	e.de_gpu = por_gpu ? 1u : 0u;
	if (por_gpu) { // (los vertices los copia el hilo de render GPU->GPU en a_v; estado 4 hasta que acabe)
		e.estado.store(4, std::memory_order_release);
		{
			std::lock_guard lk(RnSombras::g_mg_mx);
			RnSombras::g_mg_cola.push_back({i, k.vbase + uint64_t {lo} * 12u, vb, a_v});
		}
		RnSombras::g_mg_pedidas.fetch_add(1, std::memory_order_relaxed);
		return;
	}
	g_listas.fetch_add(1, std::memory_order_relaxed);
	if (e.intentos != 0) g_recuperadas.fetch_add(1, std::memory_order_relaxed);
	g_bytes.store(BytesEnUso(), std::memory_order_relaxed);
	e.estado.store(2, std::memory_order_release);
}

inline void Hilo() {
	std::vector<uint8_t> crudo, indices;
	for (;;) {
		uint32_t i = 0;
		{
			std::unique_lock lk(g_mx);
			const auto hay = [] { return !g_cola.empty() || Vac::g_pedido.load(std::memory_order_acquire) != 0; };
			if (g_ret_fase != 0) {
				g_cv.wait_for(lk, std::chrono::milliseconds(5), hay);
				lk.unlock();
				{
					std::lock_guard pl(g_prep_mx); // (sombras32)
					RetirarPaso();
				}
				(void)0; // (sombras18: sin esperar; se mira otra vez en 5 ms o con la siguiente peticion)
				lk.lock();
				if (!hay()) continue;
			} else {
				g_cv.wait(lk, hay);
			}
			if (Vac::g_pedido.load(std::memory_order_acquire) != 0) {
				// (sombras17) congelado: no se copia nada nuevo (sitio y copias GPU->GPU que se van a tirar); se vacia en
				// cuanto se pueda
				lk.unlock();
				bool hecho = false;
				{
					std::lock_guard pl(g_prep_mx); // (sombras32)
					hecho = VaciarSiSePuede();
				}
				if (!hecho) std::this_thread::sleep_for(std::chrono::milliseconds(5));
				continue;
			}
			i = g_cola.back();
			g_cola.pop_back();
		}
		std::lock_guard pl(g_prep_mx);
		Preparar(i, crudo, indices);
	}
}

// (sombras17) El vaciado (ver Vac): solo el hilo rn-mallas (dueno de g_usado). true si se vacio.
inline uint32_t g_vac_fase = 0; // 0 esperando a que ningun OnClose use la cache; 1 esperando a la GPU
inline uint64_t g_vac_fot  = 0; // fotograma a partir del que nada nuevo usa la cache
inline bool     g_vac_aviso = false;
inline bool VaciarSiSePuede() {
	const uint64_t ahora = RnEnvio::AhoraNs(), t0 = Vac::g_t0.load(std::memory_order_relaxed);
	if (g_vac_fase == 0) {
		if (Vac::g_en_uso.load(std::memory_order_seq_cst) != 0) return false;
		g_vac_fot = RnEnvio::g_fot.load(std::memory_order_acquire);
		{ // (copias GPU->GPU de mallas aun sin grabar: no se hacen; esas entradas se borran al vaciar)
			std::lock_guard lk(RnSombras::g_mg_mx);
			for (const auto& m: RnSombras::g_mg_cola) {
				if ((m.entrada & MudBit) != 0) { // (sombras18: mudanza aun sin grabar: no se hace)
					const uint32_t j = m.entrada & ~MudBit;
					if (j < N && g_e[j].mud.exchange(0, std::memory_order_acq_rel) != 0) g_mud_pend.fetch_sub(1, std::memory_order_relaxed);
				} else if (m.entrada < N) {
					g_e[m.entrada].estado.store(3, std::memory_order_release);
				}
			}
			RnSombras::g_mg_cola.clear();
		}
		g_vac_fase  = 1;
		g_vac_aviso = false;
	}
	// (las ya grabadas por el hilo de render acaban en RnsPoll -estado 4 -> 2/3-: que ninguna escriba sobre lo nuevo)
	uint32_t en_vuelo = 0;
	for (const auto& e: g_e) en_vuelo += e.estado.load(std::memory_order_acquire) == 4u || e.mud.load(std::memory_order_acquire) != 0 ? 1u : 0u;
	const uint64_t fot  = RnEnvio::g_fot.load(std::memory_order_acquire);
	// (una lista abierta y nunca enviada ni descartada -fuga de otro pase- dejaria TodoHecho en false para siempre: pasados
	// 120 fotogramas y 5 s desde el congelado, lo grabado antes ya no puede estar en la GPU -K = 3 en vuelo-; se sigue)
	const bool     gpu  = RnEnvio::TodoHecho(g_vac_fot) || (fot >= g_vac_fot + 120u && ahora - t0 > 5'000'000'000ull);
	if (en_vuelo != 0 || fot < g_vac_fot + 4u || ahora - t0 < 100'000'000ull || !gpu) {
		if (!g_vac_aviso && ahora - t0 > 10'000'000'000ull) {
			g_vac_aviso = true;
			std::printf("[rn-sombras-vaciado] AVISO: vaciado pedido hace 10 s (%s) aun sin hacer: copias GPU->GPU de mallas en vuelo %u, "
			            "fotogramas desde el congelado %lld, GPU acabada con lo de antes %s (mientras, las sombras las dibuja el emulador)\n",
			            Vac::g_por.load() != nullptr ? Vac::g_por.load() : "?", en_vuelo, static_cast<long long>(fot - g_vac_fot), gpu ? "si" : "NO");
			std::fflush(stdout);
		}
		return false;
	}
	uint32_t mallas = 0, texturas = 0;
	for (auto& e: g_e) {
		if (e.hk.load(std::memory_order_relaxed) != 0) ++mallas;
		e.estado.store(0, std::memory_order_relaxed);
		e.k = {};
		e.io = e.vo = e.uvo = 0, e.voff = 0, e.motivo = 0, e.intentos = 0, e.neg = 0, e.lo = e.hi = 0, e.seg = 0xff;
		e.sitio = e.tam = 0, e.mud_dst = 0, e.mud_seg = 0xff, e.de_gpu = 0;
		e.mud.store(0, std::memory_order_relaxed);
		e.gen.fetch_add(2, std::memory_order_relaxed);
		e.gpu_va = e.gpu_bytes = e.gpu_dst = 0;
		e.reintento_ms.store(0, std::memory_order_relaxed);
		e.hk.store(0, std::memory_order_release);
	}
	{
		std::lock_guard lk(g_mx);
		g_cola.clear();
	}
	const uint64_t usado = BytesEnUso();
	g_usado = 0;
	g_seg = 0, g_seg_off = 0, g_ret_fase = 0; // (sombras18: el anillo de segmentos, vacio)
	for (auto& x: g_seg_estado) x.store(0, std::memory_order_relaxed);
	g_bytes.store(0, std::memory_order_relaxed);
	for (auto& t: RnSombras::g_tex) {
		if (t.clave.load(std::memory_order_relaxed) >= 2u) ++texturas;
		t.clave.store(0, std::memory_order_relaxed);
		t.estado.store(0, std::memory_order_relaxed);
		t.vista.store(0, std::memory_order_relaxed);
		t.muestreador.store(0, std::memory_order_release);
	}
	RnSombras::g_tex_pedidas.store(0, std::memory_order_release);
	{
		std::lock_guard lk(RnSombras::g_rf_mx);
		RnSombras::g_rf_por_paquete.clear();
	}
	Vac::g_lleno_base.store(g_lleno.load(std::memory_order_relaxed), std::memory_order_relaxed);
	Vac::g_tex_llena_base.store(RnSombras::g_tex_llena.load(std::memory_order_relaxed), std::memory_order_relaxed);
	const uint64_t fin = RnEnvio::AhoraNs();
	Vac::g_ult.store(fin, std::memory_order_relaxed);
	Vac::g_hechos.fetch_add(1, std::memory_order_relaxed);
	Vac::g_ms_total.fetch_add((fin - t0) / 1'000'000ull, std::memory_order_relaxed);
	g_vac_fase = 0;
	std::printf("[rn-sombras-vaciado] n.o %llu (%s): cache de mallas %llu entradas / %.1f MB y tabla de texturas %u entradas vaciadas "
	            "en %.0f ms (%llu fotogramas con las sombras del emulador); se vuelven a pedir las que se usen\n",
	            static_cast<unsigned long long>(Vac::g_hechos.load()), Vac::g_por.load() != nullptr ? Vac::g_por.load() : "?",
	            static_cast<unsigned long long>(mallas), double(usado) / 1e6, texturas, double(fin - t0) / 1e6,
	            static_cast<unsigned long long>(RnEnvio::g_fot.load() - g_vac_fot));
	std::fflush(stdout);
	Vac::g_pedido.store(0, std::memory_order_seq_cst);
	return true;
}

// (sombras18) Un paso de la retirada del segmento g_ret_seg (ver Reservar). Nunca espera: si algo no esta, vuelve luego.
inline void RetirarPaso() {
	const uint32_t r = g_ret_seg;
	if (g_ret_fase == 1) {
		// Las mallas del segmento: las usadas en los ultimos Reciente fotogramas se MUDAN (sitio nuevo en el segmento actual y
		// copia GPU->GPU de su sitio viejo en el hilo de render; mientras, siguen sirviendo desde el viejo: ni un hueco); las
		// demas pasan a "retiradas" (estado 5: si vuelven a hacer falta, Buscar las pide otra vez). Sin sitio para mudarla:
		// retirada.
		uint32_t       en_vuelo = 0, n = 0;
		const uint32_t f        = static_cast<uint32_t>(RnEnvio::g_fot.load(std::memory_order_relaxed));
		std::vector<MallaGpu> mudar;
		for (auto& e: g_e) {
			if (e.seg.load(std::memory_order_acquire) != r) continue;
			if (e.mud.load(std::memory_order_acquire) != 0) {
				++en_vuelo;
				continue;
			}
			uint32_t st = e.estado.load(std::memory_order_acquire);
			if (st == 4u) {
				++en_vuelo; // (copia GPU->GPU aun en vuelo hacia su sitio: se decide cuando acabe)
				continue;
			}
			if (st != 2u) continue;
			if (RnSombras::MallasGpuOn() && f - e.uso.load(std::memory_order_relaxed) < Reciente && e.tam != 0) { // (la copia la hace RnsMallasGpu)
				uint8_t        sg = 0xff;
				const uint64_t a  = Reservar(e.tam, sg);
				if (a < (~1ull) && sg != r) {
					e.mud_dst = a, e.mud_seg = sg;
					e.mud.store(1, std::memory_order_release);
					g_mud_pend.fetch_add(1, std::memory_order_relaxed);
					mudar.push_back({static_cast<uint32_t>(&e - g_e) | MudBit, VaPropia | e.sitio, e.tam, a});
					++en_vuelo;
					continue;
				}
			}
			if (e.estado.compare_exchange_strong(st, 5u, std::memory_order_acq_rel)) ++n;
			else ++en_vuelo;
		}
		if (!mudar.empty()) {
			std::lock_guard lk(RnSombras::g_mg_mx);
			RnSombras::g_mg_cola.insert(RnSombras::g_mg_cola.end(), mudar.begin(), mudar.end());
		}
		g_retiradas.fetch_add(n, std::memory_order_relaxed);
		if (en_vuelo != 0) return;
		g_ret_epoca = Vac::g_epoca.fetch_add(1, std::memory_order_seq_cst); // (los OnClose que pudieron verlas: esta epoca)
		g_ret_fase  = 2;
	}
	if (g_ret_fase == 2) { // ningun OnClose de la epoca vieja sigue dentro (pudo leer un sitio del segmento y grabarlo)
		if (Vac::g_en_uso_ep[g_ret_epoca & 1u].load(std::memory_order_seq_cst) != 0) return;
		g_ret_fot  = RnEnvio::g_fot.load(std::memory_order_acquire);
		g_ret_t    = RnEnvio::AhoraNs();
		g_ret_fase = 3;
	}
	if (g_ret_fase == 3) { // la GPU acabo con todo lo grabado hasta entonces (+4 fotogramas por puntos rezagados)
		const uint64_t fot = RnEnvio::g_fot.load(std::memory_order_acquire), ahora = RnEnvio::AhoraNs();
		if (fot < g_ret_fot + 4u || ahora - g_ret_t < 50'000'000ull) return;
		if (!RnEnvio::TodoHecho(g_ret_fot) && !(fot >= g_ret_fot + 120u && ahora - g_ret_t > 5'000'000'000ull)) return;
		g_seg_estado[r].store(0, std::memory_order_release);
		g_retiros.fetch_add(1, std::memory_order_relaxed);
		g_ret_fase = 0;
	}
}

inline void Iniciar() {
	// (el bufer lo crea y publica el hilo de render; el hilo rn-mallas arranca cuando ya existe)
	if (g_cpu != nullptr) return;
	uint8_t* cpu = RnSombras::g_vk.mallas_cpu.load(std::memory_order_acquire);
	if (cpu == nullptr) return;
	std::call_once(g_once, [cpu] {
		g_buf = reinterpret_cast<VkBuffer>(RnSombras::g_vk.mallas_buf.load(std::memory_order_acquire));
		if (g_buf == VK_NULL_HANDLE) return;
		g_cpu = cpu;
		std::thread(Hilo).detach();
	});
}

// (hilo del juego) La malla de `k` si ya esta en el bufer; si no, la pide. Sin leer memoria del juego.
[[nodiscard]] inline const Entrada* Buscar(const Clave& k, bool& pedida, uint32_t* gen = nullptr, uint32_t* pend = nullptr, bool acepta4 = false) {
	if (pend != nullptr) *pend = ~0u; // (sombras32: la entrada pedida -estado 1-, para Sitio)
	pedida = false;
	Iniciar();
	if (g_cpu == nullptr || g_buf == VK_NULL_HANDLE) return nullptr; // (sin bufer: ningun draw con handle nulo)
	if (Vac::g_pedido.load(std::memory_order_acquire) != 0) return nullptr; // (sombras17: vaciado en marcha)
	const uint64_t h = Hash(k);
	const uint64_t hk = h | 1u;
	for (uint32_t n = 0, i = static_cast<uint32_t>(h) & (N - 1u); n < 32; ++n, i = (i + 1u) & (N - 1u)) {
		Entrada& e = g_e[i];
		uint64_t c = e.hk.load(std::memory_order_acquire);
		if (c == 0) {
			if (!e.hk.compare_exchange_strong(c, hk, std::memory_order_acq_rel)) {
				if (c != hk) continue;
			} else {
				e.k = k;
				e.estado.store(1, std::memory_order_release);
				{
					std::lock_guard lk(g_mx);
					g_cola.push_back(i);
				}
				g_cv.notify_one();
				pedida = true;
				if (pend != nullptr) *pend = i;
				return nullptr;
			}
		}
		if (c != hk) continue;
		// (misma clave: pedida, lista o imposible; e.k solo vale con estado >= 1)
		const uint32_t g0 = e.gen.load(std::memory_order_acquire); // (sombras18: antes del estado; ver Sigue)
		const uint32_t st = e.estado.load(std::memory_order_acquire);
		if (st == 2 && e.k == k) {
			if (gen != nullptr) *gen = g0;
			const auto f = static_cast<uint32_t>(RnEnvio::g_fot.load(std::memory_order_relaxed));
			if (e.uso.load(std::memory_order_relaxed) != f) const_cast<Entrada&>(e).uso.store(f, std::memory_order_relaxed);
			return &e;
		}
		// (sombras33) Copia GPU->GPU aun en vuelo (estado 4): quien la acepta la recopia en el punto de SU lista (refresco,
		// antes de ejecutarla) -> nativa desde el primer fotograma, sin esperar a RnsPoll. Su sitio ya es suyo (Preparar).
		if (st == 4 && acepta4 && e.k == k && e.gpu_bytes != 0 && e.mud.load(std::memory_order_acquire) == 0) {
			if (gen != nullptr) *gen = g0;
			return &e;
		}
		if (st == 5 && e.k == k) { // (sombras18) retirada (su segmento se libera): se pide otra vez, a un sitio nuevo
			uint32_t cinco = 5;
			if (e.estado.compare_exchange_strong(cinco, 1, std::memory_order_acq_rel)) {
				{
					std::lock_guard lk(g_mx);
					g_cola.push_back(static_cast<uint32_t>(&e - g_e));
				}
				g_cv.notify_one();
				g_repedidas.fetch_add(1, std::memory_order_relaxed);
				pedida = true;
				if (pend != nullptr) *pend = static_cast<uint32_t>(&e - g_e);
			}
			return nullptr;
		}
		if (st == 1 && e.k == k && pend != nullptr) *pend = static_cast<uint32_t>(&e - g_e); // (sombras32: aun en cola)
		if (st == 3 && e.k == k) { // (12-07) fallo que puede ser temporal: se vuelve a pedir cuando toca
			const int64_t r = e.reintento_ms.load(std::memory_order_relaxed);
			if (r != 0 && std::chrono::duration_cast<std::chrono::milliseconds>(std::chrono::steady_clock::now().time_since_epoch()).count() >= r) {
				uint32_t tres = 3;
				if (e.estado.compare_exchange_strong(tres, 1, std::memory_order_acq_rel)) {
					{
						std::lock_guard lk(g_mx);
						g_cola.push_back(static_cast<uint32_t>(&e - g_e));
					}
					g_cv.notify_one();
					g_reintentos.fetch_add(1, std::memory_order_relaxed);
					pedida = true;
					if (pend != nullptr) *pend = static_cast<uint32_t>(&e - g_e);
				}
			}
		}
		return nullptr;
	}
	return nullptr;
}
// (sombras18) Tras copiar sus campos: ¿sigue siendo la entrada que devolvio Buscar (lista y sin re-preparar)? Si no, el draw
// se trata como sin malla (este fotograma lo hace el emulador).
[[nodiscard]] inline bool Sigue(const Entrada* e, uint32_t gen) {
	if (e == nullptr) return false;
	const uint32_t st = e->estado.load(std::memory_order_acquire);
	return (gen & 1u) == 0 && (st == 2u || st == 4u || st == 5u) && e->gen.load(std::memory_order_acquire) == gen; // (5: retirada despues; su sitio sigue protegido)
}
// (sombras32b) Copia EN EL SITIO desde el hilo del juego de la entrada i (estado 1, aun en g_cola) si su malla es pequena
// (<= 256 KiB estimados): la misma Preparar que rn-mallas, con g_prep_mx (try_lock: si rn-mallas esta preparando otra, no se
// espera aqui -lo cubre la espera-). Si no se copia, se pone la primera de la cola (rn-mallas saca por detras). bytes: los
// estimados; true si se preparo (estado 2, 3 o 4).
constexpr uint64_t SitioMax = 256u << 10u;
[[nodiscard]] inline uint64_t Estimar(const Clave& k) {
	if (k.crudo != 0) return k.vbytes;
	const uint64_t ib = uint64_t {k.icount} * (k.index32 != 0 ? 4u : 2u);
	return ib + k.vbytes + (k.uvbase != 0 ? uint64_t {k.vbytes} / 12u * 8u : 0u);
}
[[nodiscard]] inline bool Sitio(uint32_t i, uint64_t& bytes) {
	bytes = 0;
	if (i >= N || g_cpu == nullptr) return false;
	Entrada& e = g_e[i];
	if (e.estado.load(std::memory_order_acquire) != 1u) return false;
	bytes = Estimar(e.k);
	const auto priorizar = [i] {
		std::lock_guard lk(g_mx);
		const auto it = std::find(g_cola.begin(), g_cola.end(), i);
		if (it != g_cola.end() && it + 1 != g_cola.end()) {
			g_cola.erase(it);
			g_cola.push_back(i);
		}
	};
	if (bytes == 0 || bytes > SitioMax) {
		priorizar();
		return false;
	}
	std::unique_lock pl(g_prep_mx, std::try_to_lock);
	if (!pl.owns_lock()) {
		priorizar();
		return false;
	}
	if (Vac::g_pedido.load(std::memory_order_acquire) != 0) return false; // (vaciado en marcha: nada nuevo)
	{
		std::lock_guard lk(g_mx);
		const auto it = std::find(g_cola.begin(), g_cola.end(), i);
		if (it == g_cola.end()) return false; // (ya la saco rn-mallas: la prepara el, tras soltar g_prep_mx)
		g_cola.erase(it);
	}
	thread_local std::vector<uint8_t> crudo, indices;
	Preparar(i, crudo, indices);
	if (indices.capacity() > (1u << 20u)) std::vector<uint8_t>().swap(indices);
	return true;
}
} // namespace Mallas

// (sombras17) Pide un vaciado (ver Vac). `mundo`: cambio de mundo (siempre); si no, por cache/tabla llena (OnClose: cada 60 s como
// mucho). Sin la cache creada no hay nada que vaciar.
void Vac::Pedir(const char* por, bool mundo) {
	if (Mallas::g_cpu == nullptr) return;
	const uint64_t ahora = RnEnvio::AhoraNs(), ult = g_ult.load(std::memory_order_relaxed);
	if (!mundo && ult != 0 && ahora - ult < 30'000'000'000ull) return;
	uint32_t libre = 0;
	if (!g_pedido.compare_exchange_strong(libre, 1, std::memory_order_seq_cst)) return;
	g_t0.store(ahora, std::memory_order_relaxed);
	g_por.store(por, std::memory_order_relaxed);
	(mundo ? g_por_mundo : g_por_llena).fetch_add(1, std::memory_order_relaxed);
	{ std::lock_guard lk(Mallas::g_mx); } // (el hilo rn-mallas no se pierde el aviso entre mirar y esperar)
	Mallas::g_cv.notify_one();
}
// (sombras19) La resolucion 3D cambio en vivo (demonsSoulsRenderSize.cpp SetRenderHeightLive: el juego rehace sus render
// targets en el proximo fotograma; ResVivoGc libera los del tamano viejo). Todo lo aprendido de esas imagenes se olvida: cache
// de mallas y tabla de texturas vaciadas (como en un cambio de mundo, en el fotograma de la reconstruccion), y cada cascada
// vuelve a aprender su capa y a VALIDARSE (8 comparaciones buenas seguidas con el emulador) antes de sustituir otra vez.
void CambioResolucion() {
	Vac::Pedir("cambio de la resolucion 3D", true); // (cache de mallas y tabla de texturas, como en un cambio de mundo)
	// (sombras-ajustes) Evento: las 4 cascadas a "sin validar" (vista, imagen, rachas, firmas, VS2, estado dinamico) y epoca
	// nueva: ninguna lista grabada antes del cambio se usa (dsSombrasNativas.inc RnSombrasAntes).
	Evento(EvResolucion, "resolucion 3D / calidad del reescalado en vivo (SetRenderHeightLive)");
	std::printf("[rn-sombras] resolucion 3D cambiada: cascadas a validar otra vez (8 comparaciones buenas seguidas) y cache de mallas / "
	            "texturas vaciada\n");
	std::fflush(stdout);
}
void Vaciar(const char* por, bool mundo) {
	Vac::Pedir(por, mundo);
	if (!mundo) return;
	Evento(EvMundo, por); // (sombras-ajustes: todo lo aprendido del mundo anterior a "sin validar"; epoca nueva)
	// (sombras17) Tras un cambio de mundo el VS2 vetado por no llegar a validarse (no por comparaciones malas) se vuelve a
	// probar (hasta 3 veces por partida): con la cache vacia y el mundo nuevo puede que ya se compare.
	for (uint32_t c = 0; c < 4; ++c) {
		if (!g_vs2_veto[c].load(std::memory_order_relaxed) || g_vs2_veto_por[c].load(std::memory_order_relaxed) != 2u) continue;
		if (g_vs2_reintentos[c].fetch_add(1, std::memory_order_relaxed) >= 3u) continue;
		g_vs2_control_base[c].store(g_c[c][CVs2Control].load(std::memory_order_relaxed), std::memory_order_relaxed);
		g_vs2_ok_run[c].store(0, std::memory_order_relaxed);
		g_vs2_mal_run[c].store(0, std::memory_order_relaxed);
		g_vs2_veto[c].store(false, std::memory_order_release);
	}
}

bool MallaEnVuelo(uint32_t entrada) {
	return entrada < Mallas::N && Mallas::g_e[entrada].estado.load(std::memory_order_acquire) == 4u;
}
// (12-07c, hilo de render) La copia GPU->GPU de los vertices de la entrada termino (ok) o no se pudo (sin bufer).
void MallaGpuLista(uint32_t entrada, bool ok) {
	if ((entrada & Mallas::MudBit) != 0) { // (sombras18) una mudanza acabo: la malla pasa a su sitio nuevo (cerrojo de secuencia)
		const uint32_t i = entrada & ~Mallas::MudBit;
		if (i >= Mallas::N) return;
		Mallas::Entrada& e = Mallas::g_e[i];
		if (e.mud.load(std::memory_order_acquire) == 0) return;
		if (ok && e.estado.load(std::memory_order_acquire) == 2u) {
			const uint64_t d = e.mud_dst - e.sitio; // (mod 2^64: los campos son desplazamientos dentro del mismo sitio)
			e.gen.fetch_add(1, std::memory_order_acq_rel); // (impar: cambiando)
			e.io += d, e.vo += d;
			if (e.k.crudo == 0) e.uvo += d;
			if (e.gpu_bytes != 0) e.gpu_dst += d;
			e.sitio = e.mud_dst;
			e.seg.store(e.mud_seg, std::memory_order_relaxed);
			e.gen.fetch_add(1, std::memory_order_acq_rel); // (par otra vez)
			Mallas::g_mudadas.fetch_add(1, std::memory_order_relaxed);
		} else {
			uint32_t dos = 2; // (no se pudo copiar: retirada; si se vuelve a usar se pide otra vez)
			(void)e.estado.compare_exchange_strong(dos, 5u, std::memory_order_acq_rel);
			Mallas::g_mud_mal.fetch_add(1, std::memory_order_relaxed);
		}
		e.mud.store(0, std::memory_order_release);
		Mallas::g_mud_pend.fetch_sub(1, std::memory_order_relaxed);
		return;
	}
	if (entrada >= Mallas::N) return;
	Mallas::Entrada& e = Mallas::g_e[entrada];
	if (e.estado.load(std::memory_order_acquire) != 4u) return;
	if (ok) {
		RnSombras::g_mg_copiadas.fetch_add(1, std::memory_order_relaxed);
		Mallas::g_listas.fetch_add(1, std::memory_order_relaxed);
		e.estado.store(2, std::memory_order_release);
	} else {
		RnSombras::g_mg_sin_bufer.fetch_add(1, std::memory_order_relaxed);
		e.motivo = 1;
		e.reintento_ms.store(0, std::memory_order_relaxed);
		Mallas::g_motivos[1].fetch_add(1, std::memory_order_relaxed);
		Mallas::g_fallos.fetch_add(1, std::memory_order_relaxed);
		e.estado.store(3, std::memory_order_release);
	}
}

template <typename Dr>
[[nodiscard]] double r_(const Dr& dr, int i) { return double(dr.push[i]); }
// (12-07g, KYTY_RN_SOMBRAS_CULPABLE=1, solo diagnostico) El draw del primer pixel con el "nativo mas cerca" que vio el
// hilo de render (g_px_mal: x, y y A). Aqui, cada 5 s por cascada, se proyectan EN LA CPU todos los triangulos de la lista
// (VS instanciado gpu_rn_sombras.vert: filas + camara +0xc0/+0x1c0; los no instanciados solo se cuentan) desde el bufer
// de mallas (visible por la CPU) y se saca el que cubre el centro del pixel con la mayor profundidad (op GEQUAL: el que
// gana), con todo lo necesario para Ghidra.
template <typename E, typename En, typename Dy>
void CulpableNucleo(uint32_t c, const E& e, const void* cam, const En* enl, const Dy& d, uint64_t obj);
std::atomic<uint64_t> g_culp_sin_lista {0}; // (sombras25) pixel malo de una lista de la que ya no hay copia
// (sombras24, log 20261209-013642-527: picos de 149-483 ms justo en las lineas [rn-sombras-culpable] -lineas 5024 / 5055,
// 5228 / 5246, 7650 / 7654, 13691 / 13695-) La proyeccion en la CPU (hasta 200 K triangulos leyendo el bufer de mallas,
// memoria de escritura combinada: lentisima de leer) iba en el hilo del juego. Ahora: copia de lo necesario (draws, enlaces,
// camara, estado) y un hilo aparte; el hilo del juego solo copia (microsegundos).
// (sombras25, log 20261209-020304-526: casi todas las lineas "triangulos que lo cubren 0") El pixel malo era de la lista
// COMPARADA, pero se buscaba en la lista de la instancia siguiente (otro fotograma: otra pose / otra camara). Ahora cada lista
// de control (punto de fin `fin`) deja una copia (draws, enlaces, camara, estado) en un anillo de 16 por cascada, el hilo de
// render dice de que punto era el pixel (g_px_mal_paq) y se proyecta en ESA lista, en un hilo aparte.
template <typename E, typename En, typename Dy>
void Culpable(uint32_t c, const E& e, const void* cam, const En* enl, const Dy& d, const uint32_t* fin, bool control) {
	static const bool on = [] { const char* v = std::getenv("KYTY_RN_SOMBRAS_CULPABLE"); return v != nullptr && v[0] == '1'; }();
	if (!on || c >= 4 || Mallas::g_cpu == nullptr) return;
	struct Copia {
		uint64_t                                                      paquete = 0;
		std::remove_cv_t<std::remove_reference_t<decltype(e.dibujos)>> dibujos;
		std::vector<En>                                               enl;
		alignas(16) uint8_t                                           cam[0x720];
		Dy                                                            d;
	};
	static std::mutex                     mx;
	static std::shared_ptr<Copia>         anillo[4][16];
	static uint32_t                       sig[4] {};
	if (control) {
		auto x     = std::make_shared<Copia>();
		x->paquete = reinterpret_cast<uint64_t>(fin);
		x->dibujos = e.dibujos;
		x->enl.assign(enl, enl + e.dibujos.size());
		std::memcpy(x->cam, cam, sizeof(x->cam));
		x->d = d;
		std::lock_guard lk(mx);
		anillo[c][sig[c]++ & 15u] = std::move(x);
	}
	static std::atomic<bool> ocupado {false};
	if (g_px_mal[c].load(std::memory_order_relaxed) == 0 || ocupado.load(std::memory_order_relaxed)) return;
	const uint64_t paq = g_px_mal_paq[c].load(std::memory_order_relaxed);
	const uint64_t obj = g_px_mal[c].exchange(0, std::memory_order_acq_rel);
	if (obj == 0) return;
	std::shared_ptr<Copia> x;
	{
		std::lock_guard lk(mx);
		for (auto& a: anillo[c])
			if (a != nullptr && a->paquete == paq) x = a;
	}
	if (x == nullptr) {
		g_culp_sin_lista.fetch_add(1, std::memory_order_relaxed);
		return;
	}
	if (ocupado.exchange(true)) return;
	std::thread([x, c, obj] {
		CulpableNucleo(c, *x, x->cam, x->enl.data(), x->d, obj);
		ocupado.store(false, std::memory_order_release);
	}).detach();
}
template <typename E, typename En, typename Dy>
void CulpableNucleo(uint32_t c, const E& e, const void* cam, const En* enl, const Dy& d, uint64_t obj) {
	const float px = float(obj & 0xffffu) + 0.5f, py = float((obj >> 16u) & 0xffffu) + 0.5f;
	float       A  = 0;
	{
		const uint32_t ab = static_cast<uint32_t>(obj >> 32u);
		std::memcpy(&A, &ab, 4);
	}
	const auto* C  = static_cast<const float*>(cam);
	const auto  Cf = [&](uint32_t off) { return C[off / 4u]; };
	struct Hit {
		size_t k;
		float  z;
		uint32_t tri;
	};
	Hit      mejor {~size_t {0}, -1e30f, 0}, cerca {~size_t {0}, 1e30f, 0};
	uint32_t no_inst = 0, no_cpu = 0, cubren = 0, presupuesto = 200000;
	for (size_t k = 0; k < e.dibujos.size(); ++k) {
		const auto& dr = e.dibujos[k];
		if (enl[k].vb == VK_NULL_HANDLE) continue;
		if (dr.vs != 1 || PushQuat(dr.push)) {
			++no_inst;
			continue;
		}
		if (enl[k].vb != Mallas::g_buf) {
			++no_cpu;
			continue;
		}
		const uint8_t* ib = Mallas::g_cpu + enl[k].io;
		const uint8_t* vb = Mallas::g_cpu + enl[k].vo;
		const float*   r  = dr.push;
		const auto     P  = [&](uint32_t idx, float& sx, float& sy, float& sz) {
            float q[3];
            std::memcpy(q, vb + (int64_t {idx} + enl[k].voff) * 12, sizeof(q));
            const float wx = r[3] + r[2] * q[2] + r[1] * q[1] + r[0] * q[0];
            const float wy = r[7] + r[6] * q[2] + r[5] * q[1] + r[4] * q[0];
            const float wz = r[11] + r[10] * q[2] + r[9] * q[1] + r[8] * q[0];
            const float X = Cf(0xc0) * wx + Cf(0xc4) * wy + Cf(0xc8) * wz + Cf(0xcc);
            const float Y = Cf(0xd0) * wx + Cf(0xd4) * wy + Cf(0xd8) * wz + Cf(0xdc);
            const float Z = Cf(0xe0) * wx + Cf(0xe4) * wy + Cf(0xe8) * wz + Cf(0xec);
            const float W = Cf(0xf0) * wx + Cf(0xf4) * wy + Cf(0xf8) * wz + Cf(0xfc);
            const float nx = (X + Cf(0x1c0) * W) / W, ny = (Y + Cf(0x1c4) * W) / W, nz = Z / W;
            sx = d.vp[0] + (nx + 1.0f) * 0.5f * d.vp[2];
            sy = d.vp[1] + (ny + 1.0f) * 0.5f * d.vp[3];
            sz = d.vp[4] + nz * (d.vp[5] - d.vp[4]);
		};
		for (uint32_t t = 0; t + 2 < dr.icount && presupuesto != 0; t += 3, --presupuesto) {
			float x[3], y[3], z[3];
			for (uint32_t j = 0; j < 3; ++j) {
				const uint32_t idx = dr.index32 != 0 ? reinterpret_cast<const uint32_t*>(ib)[t + j] : reinterpret_cast<const uint16_t*>(ib)[t + j];
				P(idx, x[j], y[j], z[j]);
			}
			const float ar = (x[1] - x[0]) * (y[2] - y[0]) - (x[2] - x[0]) * (y[1] - y[0]);
			if (!(std::fabs(ar) > 1e-12f)) continue;
			const float b0 = ((x[1] - px) * (y[2] - py) - (x[2] - px) * (y[1] - py)) / ar;
			const float b1 = ((x[2] - px) * (y[0] - py) - (x[0] - px) * (y[2] - py)) / ar;
			const float b2 = 1.0f - b0 - b1;
			if (b0 < 0 || b1 < 0 || b2 < 0) continue;
			const float zz = b0 * z[0] + b1 * z[1] + b2 * z[2];
			++cubren;
			if (zz > mejor.z) mejor = {k, zz, t / 3u};
			if (std::fabs(zz - A) < std::fabs(cerca.z - A)) cerca = {k, zz, t / 3u};
		}
	}
	std::printf("[rn-sombras-culpable] cascada %u pixel (%.0f, %.0f) A %.9g: triangulos que lo cubren %u, draws no instanciados (no "
	            "proyectados) %u, sin copia en la CPU %u\n",
	            c, double(px - 0.5f), double(py - 0.5f), double(A), cubren, no_inst, no_cpu);
	for (const Hit* h: {&mejor, &cerca}) {
		if (h->k == ~size_t {0}) continue;
		const auto& dr = e.dibujos[h->k];
		std::printf("[rn-sombras-culpable]   %s: draw %zu de %zu (triangulo %u) profundidad %.9g | paquete %p, lista GS 0x%08x%08x (s10 %s0x%x), "
		            "PGM ES hi/lo 0x%x/0x%08x, PGM PS hi/lo 0x%x/0x%08x, V# base 0x%llx indices %u (inicio %u, %s), filas %g %g %g %g / %g %g %g %g / %g %g %g %g "
		            "(de 0x%llx), PS que descarta %u (fundido %g..%g, LOD umbral %g, alfa umbral %g), rasterizado propio %u modo 0x%x, malla %s\n",
		            h == &mejor ? "el que gana (mayor profundidad)" : "el mas cercano a A", h->k, e.dibujos.size(), h->tri, double(h->z),
		            static_cast<const void*>(dr.paquete), dr.snap[5], dr.snap[4], (dr.snap_mask & 64u) != 0 ? "" : "asumido ",
		            dr.snap[6] & 0xffffu, dr.snap[1], dr.snap[0], dr.snap[3], dr.snap[2], static_cast<unsigned long long>(dr.vbase),
		            dr.icount, dr.istart, dr.index32 != 0 ? "32" : "16", r_(dr, 0), r_(dr, 1), r_(dr, 2), r_(dr, 3), r_(dr, 4),
		            r_(dr, 5), r_(dr, 6), r_(dr, 7), r_(dr, 8), r_(dr, 9), r_(dr, 10), r_(dr, 11),
		            static_cast<unsigned long long>(dr.obj_addr), dr.frag, double(dr.fp[0]), double(dr.fp[1]), double(dr.fp[7]), double(dr.fp[9]),
		            dr.ras_ok, dr.ras_modo, enl[h->k].vb == Mallas::g_buf ? "cache (subida/dinamica/alias)" : "MALLA-NATIVA");
	}
	std::fflush(stdout);
}

// (sombras19) Volcado de los primeros draws VS2 de las listas de control (6 por cascada y partida): para saber, si una
// comparacion sale distinta, que llevaba (programa, indirecto y args de la CPU, IB y flujos: de la CPU o recopiados de la GPU).
void Vs2Volcado(uint32_t c, const Dibujo& dr, const RnVs2::Desc& vd, const MallaGpu& ib, const MallaGpu* rf, uint32_t nrf) {
	static std::atomic<uint32_t> n[4] {};
	if (c >= 4 || n[c].fetch_add(1, std::memory_order_relaxed) >= 6u) return;
	uint32_t args[5] {};
	const bool args_ok = dr.ind != 0 && RenderNativo::Lee(dr.args_addr, args, sizeof(args));
	char flujos[640];
	int  w = 0;
	for (uint32_t f = 0; f < vd.nv && w < static_cast<int>(sizeof(flujos)) - 120; ++f) {
		const uint64_t b = RnVs2::FlujoBase(vd, f);
		bool gpu = false;
		for (uint32_t j = 0; j < nrf; ++j) gpu = gpu || rf[j].va == b;
		w += std::snprintf(flujos + w, sizeof(flujos) - static_cast<size_t>(w), " [%u] base 0x%llx stride %u reg %u w3 0x%08x%s%s%s", f,
		                   static_cast<unsigned long long>(b), RnVs2::FlujoStride(vd, f), vd.vsh[f][2], vd.vsh[f][3], vd.vol[f] ? " camara" : "",
		                   vd.grande[f] ? " grande" : "", gpu ? " GPU" : "");
	}
	std::printf("[rn-sombras-vs2-volcado] cascada %u: VS2 %016llx, %s, IB 0x%llx %s inicio %u cuenta %u (IB entero %u) %s, args CPU %s %u %u %u %d %u, "
	            "s10 %u | flujos:%s | UBO[0..7] %08x %08x %08x %08x %08x %08x %08x %08x\n",
	            c, static_cast<unsigned long long>(vd.prog < RnVs2::ProgsN ? RnVs2::kProgs[vd.prog].fnv : 0), dr.ind != 0 ? "INDIRECTO" : "directo",
	            static_cast<unsigned long long>(dr.ibase), dr.index32 != 0 ? "32" : "16", dr.istart, dr.icount, dr.isize,
	            ib.bytes != 0 ? "de la GPU" : "de la CPU", args_ok ? "" : "(ilegibles)", args[0], args[1], args[2], static_cast<int32_t>(args[3]), args[4],
	            vd.prog < RnVs2::ProgsN ? vd.ubo[RnVs2::kProgs[vd.prog].ubo_s10] : 0u, flujos, vd.ubo[0], vd.ubo[1], vd.ubo[2], vd.ubo[3],
	            vd.ubo[4], vd.ubo[5], vd.ubo[6], vd.ubo[7]);
	std::fflush(stdout);
}

// Al cerrarse el ambito: graba la lista (este hilo, su pool) y la asocia a su punto de fin (=1) o a su tramo (=2).
// (sombras32, KYTY_RN_SOMBRAS_ESPERA_MALLA, ENCENDIDO; =0 lo apaga) Una malla en su primer uso (log 20261209-042715-090: los
// 120 huecos, todos "malla no lista") se pidio a rn-mallas; en vez de dejar el draw al emulador ESTE fotograma, el hilo del
// juego espera a que este lista como mucho 0,3 ms por malla y 0,5 ms por fotograma (por hilo); lo que pase del tope sigue
// siendo hueco como antes.
// (sombras33) Aceptar mallas con su copia GPU->GPU en vuelo (recopiadas en el punto de la lista). Con MALLAS_GPU=2 y
// MALLA_SITIO (ENCENDIDO; =0 lo apaga).
[[nodiscard]] inline bool Acepta4() {
	static const bool on = [] { const char* v = std::getenv("KYTY_RN_SOMBRAS_MALLA_SITIO"); return v == nullptr || v[0] != '0'; }();
	return on && MallasGpuRefresco();
}
[[nodiscard]] const Mallas::Entrada* EsperarMalla(uint32_t c, const Mallas::Clave& k, uint32_t& gen) {
	static const bool on = [] { const char* v = std::getenv("KYTY_RN_SOMBRAS_ESPERA_MALLA"); return v == nullptr || v[0] != '0'; }();
	if (!on || c >= 4) return nullptr;
	thread_local uint64_t fot = ~0ull, gastado_ns = 0;
	const uint64_t f = RnEnvio::g_fot.load(std::memory_order_relaxed);
	if (f != fot) {
		if (fot != ~0ull) {
			uint64_t prev = g_esp_max_ns[c].load(std::memory_order_relaxed);
			while (gastado_ns > prev && !g_esp_max_ns[c].compare_exchange_weak(prev, gastado_ns)) {}
		}
		fot = f, gastado_ns = 0;
	}
	if (gastado_ns >= 500000u) {
		g_esp_tope[c].fetch_add(1, std::memory_order_relaxed);
		return nullptr;
	}
	const auto t0 = std::chrono::steady_clock::now();
	const Mallas::Entrada* m = nullptr;
	uint64_t ns = 0;
	// (sombras32b, KYTY_RN_SOMBRAS_MALLA_SITIO, ENCENDIDO; =0 lo apaga) Primero, si es pequena (<= 256 KiB), se copia aqui
	// mismo con la preparacion de rn-mallas (Mallas::Sitio); si no, se prioriza en su cola y se espera como antes.
	static const bool sitio_on = [] { const char* v = std::getenv("KYTY_RN_SOMBRAS_MALLA_SITIO"); return v == nullptr || v[0] != '0'; }();
	if (sitio_on) {
		bool     pedida = false;
		uint32_t pend   = ~0u;
		m = Mallas::Buscar(k, pedida, &gen, &pend, Acepta4());
		uint64_t bytes = 0;
		if (m == nullptr && pend != ~0u && Mallas::Sitio(pend, bytes)) {
			m = Mallas::Buscar(k, pedida, &gen, nullptr, Acepta4());
			const uint64_t sn = static_cast<uint64_t>(std::chrono::duration_cast<std::chrono::nanoseconds>(std::chrono::steady_clock::now() - t0).count());
			g_sit_n[c].fetch_add(1, std::memory_order_relaxed);
			g_sit_bytes[c].fetch_add(bytes, std::memory_order_relaxed);
			g_sit_ns[c].fetch_add(sn, std::memory_order_relaxed);
			if (m != nullptr) g_sit_ok[c].fetch_add(1, std::memory_order_relaxed);
		}
		if (m != nullptr) {
			const uint64_t sn = static_cast<uint64_t>(std::chrono::duration_cast<std::chrono::nanoseconds>(std::chrono::steady_clock::now() - t0).count());
			gastado_ns += sn;
			return m;
		}
	}
	ns = static_cast<uint64_t>(std::chrono::duration_cast<std::chrono::nanoseconds>(std::chrono::steady_clock::now() - t0).count());
	if (gastado_ns + ns >= 500000u) {
		gastado_ns += ns;
		g_esp_tope[c].fetch_add(1, std::memory_order_relaxed);
		return nullptr;
	}
	const uint64_t lim = std::min<uint64_t>(300000u, 500000u - gastado_ns);
	for (;;) {
		bool pedida = false;
		m  = Mallas::Buscar(k, pedida, &gen, nullptr, Acepta4());
		ns = static_cast<uint64_t>(std::chrono::duration_cast<std::chrono::nanoseconds>(std::chrono::steady_clock::now() - t0).count());
		if (m != nullptr || ns >= lim) break;
		std::this_thread::yield();
	}
	gastado_ns += ns;
	g_esp_n[c].fetch_add(1, std::memory_order_relaxed);
	g_esp_ns[c].fetch_add(ns, std::memory_order_relaxed);
	(m != nullptr ? g_esp_ok[c] : g_esp_no[c]).fetch_add(1, std::memory_order_relaxed);
	return m;
}

void OnClose(uint32_t cap, const uint32_t* cmd_fin_ambito, uint32_t raros, const uint32_t* tras_raro) {
	if (cap >= RenderNativo::MaxCaps) return;
	Estado& e = g_est[cap];
	// (12-03, XPR) Con corte, la lista acaba en el corte (comparacion y tramo); lo de detras es del emulador.
	const uint32_t* cmd_fin = e.corte != nullptr ? e.corte : cmd_fin_ambito;
	if (e.corte != nullptr) tras_raro = e.tras_raro_corte, raros = e.raros_corte;
	if (!e.activo || e.lista == nullptr) return;
	const uint32_t c       = e.cascada;
	const bool     tramos  = e.sustituir && TramosOn(); // (12-08d: varios tramos; lo raro ya corto tramos en OnDraw)
	if (e.l_inicio != nullptr) { // (ambito sin draws: sin punto de inicio)
		RnEnvio::Descartar(e.l_inicio);
		e.l_inicio = nullptr;
	}
	RnEnvio::Lista* l      = e.lista;
	// (12-03) La lista usa el pool de la ranura del hilo que la ABRIO (RnEnvio::Abrir -> MiRanura: un pool por hilo y
	// fotograma, no compartible entre hilos). OnOpen y OnClose los llama render-nativo desde AgcCbReleaseMem (agc.cpp: el
	// hilo que escribe el RELEASE_MEM de inicio / fin del ambito); si el ambito se cierra en OTRO hilo, la lista se cambia
	// aqui por una nueva de ESTE hilo (su pool) antes de subir ni grabar nada; la vieja (vacia) se descarta.
	if (l != nullptr && (l->ran == nullptr || l->ran->hilo != std::this_thread::get_id())) {
		Suma(c, COtroHilo);
		RnEnvio::Descartar(l);
		l       = RnEnvio::Abrir("RenderShadowCascade (cerrada en otro hilo)");
		e.lista = nullptr;
		if (l == nullptr) {
			e.activo = false;
			return Suma(c, CSinLista);
		}
	}
	e.lista                = nullptr;
	e.activo               = false;
	// (12-03, log 20261203-205912-171) Lo que cuesta AL HILO DEL JUEGO es solo esto (grabar al cerrar); el ambito entero
	// (apertura -> cierre) es el trabajo del propio juego y sus esperas: se cuenta aparte (CAmbitoNs). Tope: si grabar
	// pasa de KYTY_RN_SOMBRAS_TOPE_US (1000 us), la lista se abandona (el PM4 la dibuja como siempre).
	const uint64_t t_cierre = RnEnvio::AhoraNs();
	{ // (linea [rn-mallas] cada 10 s)
		static std::atomic<uint64_t> prox {0};
		uint64_t p = prox.load(std::memory_order_relaxed);
		if (t_cierre >= p && prox.compare_exchange_strong(p, t_cierre + 10000000000ull)) {
			size_t cola = 0;
			{
				std::lock_guard lk(Mallas::g_mx);
				cola = Mallas::g_cola.size();
			}
			std::printf("[rn-mallas] cache de mallas (hilo aparte): listas %llu, no se pueden %llu, %.1f de %llu MB usados, sin sitio "
			            "%llu, en cola %zu | no se pueden por motivo: tamano %llu, vertices a cero/basura %llu, UV %llu, lectura %llu, "
			            "indices fuera del V# %llu, sin sitio %llu | REINTENTOS %llu, recuperadas %llu | motivo vertices: cero+GPU %llu, "
			            "cero+limpia(streaming) %llu, basura+GPU %llu, basura+limpia(formato) %llu | lectura de vuelta de la GPU (=MALLAS_GPU, copia GPU->GPU) "
			            "pedidas %llu copiadas %llu sin bufer en la cache %llu, recopiadas por fotograma (=2) %llu, mallas dinamicas %llu, recopias por escritura de la GPU en su sitio (sombras24) %llu (escrituras apuntadas %llu) | ALIAS (draws dinamicos servidos con su V# de este fotograma) %llu, choques %llu\n",
			            static_cast<unsigned long long>(Mallas::g_listas.load()), static_cast<unsigned long long>(Mallas::g_fallos.load()),
			            double(Mallas::g_bytes.load()) / 1e6, static_cast<unsigned long long>(Mallas::Bytes >> 20u),
			            static_cast<unsigned long long>(Mallas::g_lleno.load()), cola,
			            static_cast<unsigned long long>(Mallas::g_motivos[0].load()), static_cast<unsigned long long>(Mallas::g_motivos[1].load()),
			            static_cast<unsigned long long>(Mallas::g_motivos[2].load()), static_cast<unsigned long long>(Mallas::g_motivos[3].load()),
			            static_cast<unsigned long long>(Mallas::g_motivos[4].load()), static_cast<unsigned long long>(Mallas::g_motivos[5].load()),
			            static_cast<unsigned long long>(Mallas::g_reintentos.load()), static_cast<unsigned long long>(Mallas::g_recuperadas.load()),
			            static_cast<unsigned long long>(Mallas::g_m1[0].load()), static_cast<unsigned long long>(Mallas::g_m1[1].load()),
			            static_cast<unsigned long long>(Mallas::g_m1[2].load()), static_cast<unsigned long long>(Mallas::g_m1[3].load()),
			            static_cast<unsigned long long>(RnSombras::g_mg_pedidas.load()), static_cast<unsigned long long>(RnSombras::g_mg_copiadas.load()),
			            static_cast<unsigned long long>(RnSombras::g_mg_sin_bufer.load()), static_cast<unsigned long long>(RnSombras::g_rf_copias.load()), static_cast<unsigned long long>(RnSombras::g_rf_dinamicas.load()), static_cast<unsigned long long>(RnSombras::g_rf_reescritas.load()), static_cast<unsigned long long>(RnEscritasGpu::g_notas.load()),
			            static_cast<unsigned long long>(RnSombras::g_alias_usadas.load()), static_cast<unsigned long long>(RnSombras::g_alias_choque.load()));
			std::printf("[rn-sombras-formato] draws de sombra con posicion que NO es 32_32_32 Float xyz (los hace el emulador, cortan la lista): %llu\n",
			            static_cast<unsigned long long>(g_pos_formato_mal.load(std::memory_order_relaxed)));
			{ // (sombras16) VS2: por cascada (acumulado) y por que no se describen
				const auto w = [](uint64_t x) { return static_cast<unsigned long long>(x); };
				char mot[512];
				int  n = 0;
				for (uint32_t m = 1; m < RnVs2::MotivosN && n < static_cast<int>(sizeof(mot)) - 40; ++m)
					n += std::snprintf(mot + n, sizeof(mot) - static_cast<size_t>(n), "%s%s %llu", m == 1 ? "" : ", ", RnVs2::MotivoNombre[m],
					                   w(RenderNativo::g_vs2_motivo[m].load(std::memory_order_relaxed)));
				std::printf("[rn-sombras-vs2] VS2 (KYTY_RN_SOMBRAS_VS2=%s; 62823ff6 / 7e272ed2 / fd43f583 traducidos): no descritos por: %s | con PS nulo %llu, "
				            "con recorte alfa %llu, PS que no va con VS2 %llu | cache de mallas en crudo: %.1f MB copiados, regiones escritas por la GPU "
				            "rechazadas %llu\n",
				            RnVs2::On() ? "1" : "0", mot, w(RenderNativo::g_vs2_ps[0].load()), w(RenderNativo::g_vs2_ps[1].load()),
				            w(RenderNativo::g_vs2_ps[2].load()), double(Mallas::g_vs2_bytes.load()) / 1e6, w(Mallas::g_vs2_gpu.load()));
				for (uint32_t k = 0; k < 4; ++k)
					std::printf("[rn-sombras-vs2] cascada %u: VS2 %s%s (comparaciones de control con VS2: buenas %llu, malas %llu; racha buena %u, mala %u) | "
					            "descritos %llu, dejados al emulador %llu, grabados %llu, en tramos sustituidos %llu | sin malla %llu, sin textura %llu, "
					            "indices negativos (descompresion) %llu, flujo grande sin acotar %llu, recopias GPU->GPU %llu, datos releidos al cerrar distintos %llu (no releibles %llu) | instancias de control del "
					            "VS2 %llu (tope 64 desde el ultimo reintento: %llu)\n",
					            k, g_vs2_veto[k].load() ? "VETADO (lo dibuja el emulador)" : g_vs2_proven[k].load() ? "VALIDADO" : "sin validar",
					            g_vs2_veto[k].load() ? (g_vs2_veto_por[k].load() == 1u ? " por comparaciones malas" : " por no validarse") : "",
					            w(g_vs2_cmp_ok[k].load()), w(g_vs2_cmp_mal[k].load()), g_vs2_ok_run[k].load(),
					            g_vs2_mal_run[k].load(), w(g_c[k][CVs2Vistos].load()), w(g_c[k][CVs2Fuera].load()), w(g_c[k][CVs2Grabados].load()),
					            w(g_c[k][CVs2Sus].load()), w(g_c[k][CVs2SinMalla].load()), w(g_c[k][CVs2SinTex].load()), w(g_c[k][CVs2Neg].load()),
					            w(g_c[k][CVs2Grande].load()), w(g_c[k][CVs2Recopia].load()), w(g_c[k][CVs2Releido].load()), w(g_c[k][CVs2ReleerMal].load()), w(g_c[k][CVs2Control].load()),
					            w(g_c[k][CVs2Control].load() - g_vs2_control_base[k].load()));
				std::printf("[rn-sombras-vaciado] cache de mallas + tabla de texturas: vaciados %llu (cambio de mundo %llu, llenas %llu; %llu ms en "
				            "total)%s | sin sitio: mallas %llu, texturas %llu | instancias dibujadas por el emulador mientras se vaciaba: c0 %llu c1 %llu "
				            "c2 %llu c3 %llu | EXPULSION GRADUAL (sombras18): segmentos retirados %llu, mallas mudadas %llu (fallidas %llu), retiradas %llu, vueltas a pedir %llu, "
				            "esperas por segmento aun no libre %llu, segmento actual %u (%.1f MB), %.1f de %llu MB en uso | VS2 en crudo copiados GPU->GPU %llu\n",
				            w(Vac::g_hechos.load()), w(Vac::g_por_mundo.load()), w(Vac::g_por_llena.load()), w(Vac::g_ms_total.load()),
				            Vac::g_pedido.load() != 0 ? " (UNO EN MARCHA)" : "", w(Mallas::g_lleno.load()), w(g_tex_llena.load()),
				            w(g_c[0][CVaciando].load()), w(g_c[1][CVaciando].load()), w(g_c[2][CVaciando].load()), w(g_c[3][CVaciando].load()),
				            w(Mallas::g_retiros.load()), w(Mallas::g_mudadas.load()), w(Mallas::g_mud_mal.load()), w(Mallas::g_retiradas.load()), w(Mallas::g_repedidas.load()), w(Mallas::g_espera_seg.load()),
				            Mallas::g_seg, double(Mallas::g_seg_off) / 1e6, double(Mallas::g_bytes.load()) / 1e6,
				            static_cast<unsigned long long>(Mallas::Bytes >> 20u), w(Mallas::g_vs2_porgpu.load()));
			}
			std::fflush(stdout);
		}
	}
	Suma(c, CAmbitoNs, t_cierre - e.t0);
	static const uint64_t tope_ns = [] {
		const char* v = std::getenv("KYTY_RN_SOMBRAS_TOPE_US");
		return (v != nullptr ? std::strtoull(v, nullptr, 10) : 1000ull) * 1000ull;
	}();
	// (12-03, log 20261203-211711-683: abandonadas 2575 de 2577 -> sin comparaciones ni diagnostico) 1 de cada 32 instancias
	// por cascada se graba SIN tope (para VERIFICAR y [rn-sombras-diag]).
	static std::atomic<uint32_t> n_inst[4] {};
	// (12-03, log 20261203-221021-391: las sin tope costaban hasta 27 ms) 1 de cada 128, con tope x3 (no ilimitado).
	const bool sin_tope = (n_inst[c].fetch_add(1, std::memory_order_relaxed) & 127u) == 0;
	const auto tarde = [&] { return e.puras == 0 && RnEnvio::AhoraNs() - t_cierre > (sin_tope ? 3u : 1u) * tope_ns; };
	// Medida por partes (ns): antes de los draws, mallas (Lee + anillo), grabar, cerrar/asociar.
	uint64_t t_parte = t_cierre;
	const auto parte = [&](Cuenta k) {
		const uint64_t a = RnEnvio::AhoraNs();
		Suma(c, k, a - t_parte);
		t_parte = a;
	};
	struct Medida {
		uint32_t c;
		uint64_t t;
		~Medida() { Suma(c, CGrabNs, RnEnvio::AhoraNs() - t); }
	} medida {c, t_cierre};
	bool       falta_malla = false; // (12-08c) alguna malla aun no lista (pedida / copia GPU->GPU pendiente)
	const auto descartar = [&](Cuenta k) {
		Suma(c, k);
		if (e.puras != 0) PurasHueco(c, e.puras); // (sombras-puras: draws que el juego no emitio y no se dibujan: se cuentan)
		Suma(c, CDescartadas);
		RnEnvio::Descartar(l);
		// (12-03, log 20261203-120006-237: F2b no grabo nada) Aunque esta instancia no se grabe, en VERIFICAR el hilo de
		// render tiene que pasar por el FIN del ambito: alli aprende la imagen de la cascada (para el punto de inicio del
		// fotograma siguiente) y deja de publicar su estado dinamico. Sin esto: sin imagen -> sin punto de inicio -> sin
		// estado dinamico -> todas las listas descartadas (sin_estado_dinamico) para siempre. Un punto de fin con una lista
		// vacia (0 draws: no se compara nada).
		// (12-08c, log 20261208-062049-166: [rn-mallas] copias GPU->GPU pedidas 287, hechas 3; sin_malla 80551; listas 70 y
		// quietas) Las copias de mallas de la GPU (RnsMallasGpu) y su fin (RnsPoll) solo corren en RnSombrasDespues, es decir,
		// en un PUNTO de rn-sombras. En =2 sin control una instancia sustituible a la que le faltaba una malla se descartaba
		// SIN punto: nadie vaciaba la cola -> mallas en estado 4 para siempre -> sin_malla -> nada sustituido (bloqueo). Con
		// una malla pendiente se deja el punto vacio (0 draws, no compara) para que el hilo de render haga las copias.
		if (e.sustituir && !falta_malla && k != CSinMalla) return;
		RnEnvio::Lista* l2 = RnEnvio::Abrir("RenderShadowCascade (aprender)");
		if (l2 == nullptr) return;
		RnEnvio::Cerrar(l2);
		if (!Registrar(cmd_fin, c, TFin, 0, nullptr, 0, e.ep)) {
			RnEnvio::Descartar(l2);
			return;
		}
		(void)RnEnvio::AsociarPunto(l2, cmd_fin);
	};
	if (e.dibujos.empty()) return descartar(COmitidos);
	// (12-07d, KYTY_RN_SOMBRAS_RELEER=1, APAGADO) Log 20261207-063336-447: con las mallas ya correctas, "nativo mas cerca" y
	// "emulado mas cerca" salen en cantidades parecidas en cada cascada (c1 3.61 M / 3.24 M, c3 1.93 M / 2.06 M) y muchos
	// pixeles con A > 0 y B = 0: la misma geometria DESPLAZADA, no draws que falten. Las filas de cada objeto (push[0..11])
	// se leen en OnDraw, cuando el juego escribe el paquete del draw; si el juego las escribe (o reescribe) en la memoria
	// por fotograma DESPUES del paquete, el nativo usa las de otro momento. Al cerrar el ambito se vuelven a leer: cuenta
	// cuantas cambiaron y, con =1, se usan las nuevas (las que vera el emulador al ejecutar).
	{
		// (12-07f, log 20261207-065217-640) =2 (redescribir entero) EMPEORA todas las cascadas (c0 de 28 K px a 1,4 M; c1 3,1 M
		// -> 5,4 M) y casi nunca cambia el PS ("con el PS cambiado" 0-2): lo que cambia tras el paquete son las filas, y lo
		// que =2 anade es re-resolver los punteros (lista del draw, V# de las instancias) con la memoria del cierre, que ya
		// no son los del draw. Ahora =2 hace lo mismo que =1 (base buena); el redescribir entero queda en =3 (experimental).
		static const int releer = [] {
			const char* v = std::getenv("KYTY_RN_SOMBRAS_RELEER");
			if (v == nullptr) return 0;
			return v[0] == '3' ? 3 : (v[0] == '1' || v[0] == '2') ? 1 : 0;
		}();
		if (releer == 3) {
			// (12-07e, =2) Log 20261207-064456-282: con =1 (solo las 12 floats) c0 valida, pero c1-c3 no (c1: 24979 de 54139
			// draws con filas distintas al cerrar). Las filas no son lo unico que el juego escribe despues del paquete: con la
			// instancia van el interruptor de fundido (+152), lo/hi/centro (+128..), el umbral de LOD (V# PS[2]+0x20) y la
			// escala. Aqui se vuelve a describir el draw ENTERO (mismos registros, memoria de ahora) y se toma todo lo nuevo.
			const uint32_t pass = RenderNativo::g_caps[cap].pass;
			RenderNativo::Rec& r2 = *[] { thread_local auto* x = new RenderNativo::Rec; return x; }();
			for (auto& dr: e.dibujos) {
				RenderNativo::Rec viejo_snap {};
				std::memcpy(viejo_snap.snap, dr.snap, sizeof(dr.snap));
				viejo_snap.snap_mask = dr.snap_mask, viejo_snap.snap_i32 = dr.snap_i32, viejo_snap.ibase = dr.ibase;
				const auto res = RenderNativo::Redescribir(pass, dr.paquete, viejo_snap, dr.cam_src, dr.cam_dst, r2);
				if (res != RenderNativo::DOk || r2.vstride != 12u || r2.vbase != dr.vbase || r2.icount != dr.icount || r2.istart != dr.istart ||
				    r2.vs != dr.vs) {
					g_releer[c][2].fetch_add(1, std::memory_order_relaxed); // (ya no se describe igual: se deja lo de antes)
					continue;
				}
				float push2[16];
				std::memcpy(push2, r2.obj, sizeof(r2.obj));
				std::memcpy(push2 + 12, r2.t3, sizeof(r2.t3));
				bool cambio = std::memcmp(push2, dr.push, sizeof(push2)) != 0 || r2.frag != dr.frag;
				if (r2.frag != 0) cambio = cambio || std::memcmp(r2.fp, dr.fp, sizeof(dr.fp)) != 0;
				if (!cambio) {
					g_releer[c][0].fetch_add(1, std::memory_order_relaxed);
					continue;
				}
				g_releer[c][1].fetch_add(1, std::memory_order_relaxed);
				if (r2.frag != dr.frag) g_releer_frag[c].fetch_add(1, std::memory_order_relaxed);
				std::memcpy(dr.push, push2, sizeof(push2));
				dr.obj_addr = r2.obj_addr;
				dr.frag     = r2.frag;
				if (dr.frag != 0) {
					std::memcpy(dr.fp, r2.fp, sizeof(dr.fp));
					std::memcpy(dr.tn, r2.tn, sizeof(dr.tn));
					std::memcpy(dr.sn, r2.sn, sizeof(dr.sn));
					std::memcpy(dr.ta, r2.ta, sizeof(dr.ta));
					std::memcpy(dr.sa, r2.sa, sizeof(dr.sa));
					dr.uvbase = r2.uvbase, dr.uvstride = r2.uvstride, dr.uvrecords = r2.uvrecords, dr.uvword3 = r2.uvword3;
				}
			}
		} else if (releer == 1) {
			for (auto& dr: e.dibujos) {
				float nuevo[12];
				if (dr.obj_addr == 0 || !RenderNativo::Lee(dr.obj_addr, nuevo, sizeof(nuevo))) {
					g_releer[c][2].fetch_add(1, std::memory_order_relaxed);
					continue;
				}
				float t3n[4];
				const bool t3_ok = dr.vs == 0 && dr.t3_addr != 0 && RenderNativo::Lee(dr.t3_addr, t3n, sizeof(t3n));
				if (t3_ok && std::memcmp(t3n, dr.push + 12, sizeof(t3n)) != 0) { // (12-07g: el VS no instanciado usa tambien t3)
					std::memcpy(dr.push + 12, t3n, sizeof(t3n));
					g_releer_t3[c].fetch_add(1, std::memory_order_relaxed);
				}
				if (std::memcmp(nuevo, dr.push, sizeof(nuevo)) != 0) {
					std::memcpy(dr.push, nuevo, sizeof(nuevo));
					g_releer[c][1].fetch_add(1, std::memory_order_relaxed);
				} else {
					g_releer[c][0].fetch_add(1, std::memory_order_relaxed);
				}
			}
		}
	}
	{ // (12-07d) muestra de filas para comparar en el punto de fin (hilo de render); solo VERIFICAR
		FilasMuestra&  m  = g_filas[c];
		const uint32_t s0 = m.seq.load(std::memory_order_relaxed);
		uint32_t       esperado = s0;
		if ((s0 & 1u) == 0 && m.seq.compare_exchange_strong(esperado, s0 | 1u, std::memory_order_acquire)) {
			m.n = 0;
			for (const auto& dr: e.dibujos) {
				if (m.n >= MuestraFilas) break;
				if (dr.obj_addr == 0) continue;
				m.addr[m.n] = dr.obj_addr;
				std::memcpy(m.filas[m.n], dr.push, sizeof(m.filas[0]));
				++m.n;
			}
			m.seq.store((s0 | 1u) + 1u, std::memory_order_release);
		}
	}
	if (e.mezcla_camara || e.cam == 0) return descartar(CSinCamara);
	Dyn d {};
	if (!LeerDyn(c, d)) return descartar(CSinDyn);
	// (sombras26, log 20261209-023229-015) c2: el sesgo de pendiente del emulador es 3,75 veces el nativo (-7,5 frente a -2:
	// A - z y B - z del mismo triangulo, CULPABLE) en los draws que fallan. Los registros de rasterizado de cada draw se
	// leyeron al pasar por su paquete; al cerrar el ambito se vuelven a leer de su palabra (DCB o bloque indirecto): lo que
	// el juego haya escrito despues es lo que leera el CP. Se cuenta siempre; KYTY_RN_SOMBRAS_RAS_RELEER=0 no lo aplica.
	{
		static const bool aplica = [] { const char* v = std::getenv("KYTY_RN_SOMBRAS_RAS_RELEER"); return v == nullptr || v[0] != '0'; }();
		for (auto& dr: e.dibujos) {
			for (uint32_t i = 0; i < 7; ++i) {
				const bool propio = i < 6 ? (dr.ras_pof_mask >> i & 1u) != 0 : (dr.ras_ok & 1u) != 0;
				if (!propio || dr.ras_src[i] == nullptr) continue;
				uint32_t w = 0;
				if (!RenderNativo::Lee(reinterpret_cast<uint64_t>(dr.ras_src[i]), &w, 4)) continue;
				uint32_t& v = i < 6 ? dr.ras_pof[i] : dr.ras_modo;
				if (w == v) continue;
				g_ras_cerrar[c][dr.ras_kind[i] == 2u ? 1 : 0].fetch_add(1, std::memory_order_relaxed);
				if (aplica) v = w;
			}
		}
	}
	if (RasDrawOn()) { // (12-07c) base = estado heredado por la cascada (primer draw), no el del ultimo draw
		uint32_t cu = 0, fa = 0, be = 0;
		float    bc = 0, bcl = 0, bs = 0;
		if (LeerDynPrimero(c, cu, fa, be, bc, bcl, bs, &d)) {
			if (d.cull != cu || d.face != fa || d.bias_enable != be || d.bias_constant != bc || d.bias_clamp != bcl || d.bias_slope != bs) {
				g_base_distinta[c].fetch_add(1, std::memory_order_relaxed); // (12-07d: la base heredada no es la del ultimo draw)
				if (d.bias_slope != bs || d.bias_constant != bc || d.bias_enable != be) g_base_sesgo_distinto[c].fetch_add(1, std::memory_order_relaxed);
			}
			d.cull = cu, d.face = fa, d.bias_enable = be, d.bias_constant = bc, d.bias_clamp = bcl, d.bias_slope = bs;
			g_ras_heredado.fetch_add(1, std::memory_order_relaxed);
		} else {
			g_ras_heredado_no.fetch_add(1, std::memory_order_relaxed);
		}
	}
	// (sombras27) La base de rasterizado heredada: la que la propia DCB del juego puso antes del ambito
	// (RenderNativo::PreEscanear al abrirlo); lo que la DCB no puso, la publicada. Ver render-nativo.h.
	// (sombras28) Y por encima: el contexto real del CP en el punto de la ultima instancia de esta cascada (g_her, hilo de
	// render). La lista guarda con que base se grabo; antes de ejecutarla el hilo de render la compara con el contexto.
	uint32_t her[7] {};
	const bool usa_her = HeredadoOn() && g_her_ok[c].load(std::memory_order_acquire) != 0;
	if (usa_her) {
		for (uint32_t i = 0; i < 7; ++i) her[i] = g_her[c][i].load(std::memory_order_relaxed);
		g_her_usadas[c].fetch_add(1, std::memory_order_relaxed);
	}
	const bool usa_pre = !usa_her && PreDcbOn() && cap < RenderNativo::MaxCaps && RenderNativo::g_caps[cap].pre_mask != 0;
	if (usa_her || usa_pre) {
		const uint32_t  pm      = usa_her ? 0x7fu : RenderNativo::g_caps[cap].pre_mask;
		const uint32_t* pre_ras = usa_her ? her : RenderNativo::g_caps[cap].pre_ras;
		uint32_t       p[6];
		uint32_t       modo = d.raw_ok != 0 ? d.raw_modo : 0u;
		for (uint32_t i = 0; i < 6; ++i) p[i] = d.raw_pof[i];
		for (uint32_t i = 0; i < 7; ++i) {
			if ((pm >> i & 1u) == 0) continue;
			const uint32_t nuevo = i < 6 ? pre_ras[i] : (pre_ras[6] & 0x1807u);
			const uint32_t viejo = i < 6 ? p[i] : (modo & 0x1807u);
			if (d.raw_ok == 0 || nuevo != viejo) g_pre_difiere[c][i].fetch_add(1, std::memory_order_relaxed);
			if (i < 6) p[i] = nuevo;
			else modo = nuevo;
		}
		if ((pm & 0x40u) == 0 && d.raw_ok == 0) {
			// (sin el modo de la DCB ni el publicado: cull / cara del estado resuelto)
			modo = ((d.cull & VK_CULL_MODE_FRONT_BIT) != 0 ? 1u : 0u) | ((d.cull & VK_CULL_MODE_BACK_BIT) != 0 ? 2u : 0u) |
			       (d.face == VK_FRONT_FACE_CLOCKWISE ? 4u : 0u) | (d.bias_enable != 0 ? 0x1800u : 0u);
		}
		d.raw_ok = 1, d.raw_modo = modo;
		for (uint32_t i = 0; i < 6; ++i) d.raw_pof[i] = p[i];
		// el estado resuelto de la base, como renderDraw.cpp (ResolveGraphicsDynamicParams) con estos registros
		const bool cf = (modo & 1u) != 0, cbk = (modo & 2u) != 0;
		d.cull = (cf ? uint32_t {VK_CULL_MODE_FRONT_BIT} : 0u) | (cbk ? uint32_t {VK_CULL_MODE_BACK_BIT} : 0u);
		d.face = (modo & 4u) != 0 ? uint32_t {VK_FRONT_FACE_CLOCKWISE} : uint32_t {VK_FRONT_FACE_COUNTER_CLOCKWISE};
		const bool uf = (modo >> 11u & 1u) != 0 && !cf, ub = (modo >> 12u & 1u) != 0 && !cbk;
		d.bias_enable = uf || ub ? 1u : 0u;
		if (d.bias_enable != 0) {
			float f[6];
			std::memcpy(f, p, sizeof(f));
			const int8_t neg  = static_cast<int8_t>(p[0] & 0xffu);
			const bool   flot = (p[0] >> 8u & 1u) != 0;
			const float  off  = uf ? f[3] : f[5];
			d.bias_constant = flot ? off : std::ldexp(off, 24 + neg);
			d.bias_clamp    = f[1];
			d.bias_slope    = (uf ? f[2] : f[4]) / 16.0f;
		}
		if (usa_pre) g_pre_usadas[c].fetch_add(1, std::memory_order_relaxed);
		for (uint32_t i = 0; i < 6; ++i) g_pre_base[c][i].store(p[i], std::memory_order_relaxed);
		g_pre_base[c][6].store(modo, std::memory_order_relaxed);
		g_pre_base_mask[c].store(1u, std::memory_order_release);
	}
	// (12-07m) Sin recorte en Z si el emulador no recorta (ZCLIP desactivado en los draws de la cascada): variantes _nc.
	const bool sin_zclip = ZclipOn() && d.zclip == 0;
	if (sin_zclip) g_listas_sin_zclip[c].fetch_add(1, std::memory_order_relaxed);
	const auto pipe   = static_cast<VkPipeline>(reinterpret_cast<void*>((sin_zclip ? g_vk.pipeline_nc : g_vk.pipeline).load(std::memory_order_acquire)));
	const auto pipe_i = static_cast<VkPipeline>(reinterpret_cast<void*>((sin_zclip ? g_vk.pipeline_inst_nc : g_vk.pipeline_inst).load(std::memory_order_acquire)));
	const auto layout = static_cast<VkPipelineLayout>(reinterpret_cast<void*>(g_vk.layout.load(std::memory_order_acquire)));
	const auto pipe_f = static_cast<VkPipeline>(reinterpret_cast<void*>((sin_zclip ? g_vk.pipeline_frag_nc : g_vk.pipeline_frag).load(std::memory_order_acquire)));
	const auto lay_f  = static_cast<VkPipelineLayout>(reinterpret_cast<void*>(g_vk.layout_frag.load(std::memory_order_acquire)));
	const auto vs2_lay = static_cast<VkPipelineLayout>(reinterpret_cast<void*>(g_vk.vs2_layout.load(std::memory_order_acquire))); // (sombras16)
	const uint32_t ancho = g_vk.ancho.load(std::memory_order_relaxed), alto = g_vk.alto.load(std::memory_order_relaxed);
	// Sustituir solo si el tramo es entero nuestro: empieza tras lo ultimo que la lista no reproduce (la copia de la
	// camara de 0xa00eb0, etiquetas, ...), todos sus draws descritos, mismo bloque. Los draws de antes: el PM4.
	if (!tramos && tras_raro != nullptr && tras_raro > e.inicio && tras_raro <= cmd_fin) e.inicio = tras_raro;
	bool sustituir = tramos ? cmd_fin > e.inicio
	                        : e.sustituir && raros == 0 && cmd_fin > e.inicio &&
	                              (e.ultimo_omitido == nullptr || e.ultimo_omitido < e.inicio);
	if (sustituir) // (en la lista solo los draws del tramo)
		e.dibujos.erase(std::remove_if(e.dibujos.begin(), e.dibujos.end(),
		                               [&](const Dibujo& dr) { return dr.paquete < e.inicio || dr.paquete >= cmd_fin; }),
		                e.dibujos.end());
	if (sustituir && e.dibujos.empty()) sustituir = false;
	// (12-08) Firma por lista: VERIFICAR anota las firmas; SUSTITUIR exige que todas esten aprobadas.
	if (!VerificarOn()) {
		// (12-08b) sin control no hay firmas: nada que anotar ni que exigir
	} else if (!e.sustituir) {
		for (const Dibujo& dr: e.dibujos) FirmaPon(g_firma_pend[c], FirmaDe(dr));
	} else if (sustituir) {
		for (const Dibujo& dr: e.dibujos)
			if (!FirmaEsta(g_firma_ok[c], FirmaDe(dr))) {
				sustituir = false;
				Suma(c, CFirmaNueva);
				break;
			}
		if (sustituir) Suma(c, CFirmaOk);
	}
	// (12-08b) En =2 una instancia que no se puede sustituir no se prepara (ni mallas ni comandos): sin doble coste.
	if (e.sustituir && !sustituir) return descartar(COmitidos);
	const uint64_t vista = sustituir ? g_emu_view[c].load(std::memory_order_acquire)
	                                 : g_vk.a_view[c].load(std::memory_order_acquire);
	if (pipe == VK_NULL_HANDLE || layout == VK_NULL_HANDLE || vista == 0 || ancho == 0) return descartar(CSinVk);
	// Vertices e indices: MALLA-NATIVA (VkBuffer ya hecho); lo que no este, omitido (y entonces no se sustituye).
	struct Enlace {
		VkBuffer     vb, ib;
		VkDeviceSize vo, io;
		int32_t      voff  = 0; // (subida: vertexOffset = -indice minimo)
		uint32_t     first = 0; // (primer indice: istart con MALLA-NATIVA, 0 con la subida)
		VkDeviceSize vsz   = VK_WHOLE_SIZE; // (12-08: MALLA-NATIVA: solo los vrecords del V#; fuera, robustez = 0 como el emulado)
		VkBuffer     uvb   = VK_NULL_HANDLE; // (F2c: la UV en float, enlace 1)
		VkDeviceSize uvo   = 0;
		uint64_t     vista_n = 0, mu_n = 0, vista_a = 0, mu_a = 0; // (F2c: ruido y alfa)
		int32_t      ti_n = -1, ti_a = -1; // (12-08d: sus entradas de g_tex, para la mascara de cada tramo)
		int32_t      rf = -1, rango_args = -1; // (12-08d: su copia GPU->GPU de malla / su rango de args)
		// (sombras16) VS2: texturas del VS (vista, muestreador, entrada de g_tex) y su pipeline
		uint64_t     v2_vista[RnVs2::MaxT] {}, v2_mu[RnVs2::MaxT] {};
		int32_t      v2_ti[RnVs2::MaxT] {-1, -1, -1, -1};
		VkPipeline   v2_pipe = VK_NULL_HANDLE;
		int32_t      v2_rf0 = -1, v2_rfn = 0; // (sombras19: sus recopias GPU->GPU -indices y flujos de la GPU- en `refresco`)
	};
	// (12-03, log 20261203-193606-127: sin_malla 43570, listas grabadas 0) MALLA-NATIVA solo tiene VkBuffer de los bloques
	// que el hilo de render ya envolvio (y nada si esta apagada). Lo que no tenga: los indices del draw y SOLO los vertices
	// que usan ([min, max] de sus indices) se copian de la memoria del juego (Lee: copia del backing) al anillo de subida de
	// este hilo (rn-envio), una vez por malla y lista; el draw usa vertexOffset = -min. Lo que no quepa: omitido.
	struct Subido {
		uint64_t     vbase, ibase;
		uint32_t     istart, icount;
		VkBuffer     buf;
		VkDeviceSize vo, io;
		int32_t      voff;
		uint64_t     uvbase;
		VkDeviceSize uvo;
	};
	// (12-03, log 20261203-221021-391: "mallas" 2-27 ms por instancia EN EL HILO DEL JUEGO -> fotograma +30 ms y picos de
	// 300 ms) Leer las mallas de la memoria del juego (Lee) es lo caro: presupuesto por lista de 512 KiB leidos (tambien en
	// las instancias sin tope) y por draw 16 K indices / 64 KiB de vertices; lo que no quepa se omite (cobertura).
	std::vector<MallaGpu> refresco; // (12-07h, MALLAS_GPU=2)
	const auto subir = [&](const Dibujo& dr, Enlace& en) -> bool {
		Mallas::Clave k {};
		k.vbase = dr.vbase, k.ibase = dr.ibase, k.uvbase = dr.frag != 0 ? dr.uvbase : 0, k.istart = dr.istart, k.icount = dr.icount;
		k.index32 = dr.index32, k.vbytes = dr.vbytes;
		if (dr.ind != 0) k.istart = 0, k.icount = dr.isize, k.ind = 1; // (12-08 sombras-ind: el IB entero, vertices desde el 0)
		if (dr.frag != 0) k.uvstride = dr.uvstride, k.uvrecords = dr.uvrecords, k.uvword3 = dr.uvword3;
		bool                  pedida = false;
		uint32_t               m_gen = 0;
		const Mallas::Entrada* m     = Mallas::Buscar(k, pedida, &m_gen, nullptr, Acepta4());
		if (m == nullptr) m = EsperarMalla(c, k, m_gen); // (sombras32: espera acotada a rn-mallas en vez de hueco)
		// (12-07j) Draw DINAMICO: los mismos indices (ibase, inicio, cuenta) con otro V# base que la vez anterior (mallas que la
		// GPU reescribe cada fotograma en un anillo: cada V# nuevo era una clave nueva -> pedida -> "sin_malla" ESE fotograma
		// -> instancia descartada entera; log 20261207-084427-401: sin_malla c0 193, c1 504, c2 292, c3 317 con "mallas
		// dinamicas 53"). Con MALLAS_GPU=2: si la clave exacta no esta lista, se usa la entrada lista de los mismos indices
		// (ALIAS: mismos indices -> mismo rango [lo, hi] y mismo sitio de vertices) y sus vertices se recopian GPU->GPU desde
		// el V# de ESTE draw antes de ejecutar la lista (refresco). La misma entrada con dos V# distintos en una lista: no.
		struct Alias {
			std::atomic<uint64_t> clave {0};
			std::atomic<uint32_t> entrada {0}; // (indice + 1)
		};
		static Alias   alias[1u << 14u];
		const uint64_t ca = ((dr.ibase * 0x9E3779B97F4A7C15ull) ^ (uint64_t {dr.istart} << 20u) ^ dr.icount ^ (uint64_t {k.index32} << 63u) ^
		                     (k.uvbase * 0xC2B2AE3D27D4EB4Full) ^ (uint64_t {k.vbytes} << 40u)) | 1u;
		Alias&         al = alias[(ca >> 18u) & ((1u << 14u) - 1u)];
		bool           por_alias = false, empujado = false;
		if (m != nullptr && m->gpu_bytes != 0 && MallasGpuRefresco()) {
			al.entrada.store(static_cast<uint32_t>(m - Mallas::g_e) + 1u, std::memory_order_relaxed);
			al.clave.store(ca, std::memory_order_release);
		} else if (m == nullptr && MallasGpuRefresco() && AliasOn() && al.clave.load(std::memory_order_acquire) == ca) {
			const uint32_t ie = al.entrada.load(std::memory_order_relaxed);
			if (ie != 0 && ie <= Mallas::N) {
				const Mallas::Entrada& a = Mallas::g_e[ie - 1u];
				const Mallas::Clave&   ak = a.k;
				const uint32_t         a_gen = a.gen.load(std::memory_order_acquire);
				if (a.estado.load(std::memory_order_acquire) == 2u && a.gpu_bytes != 0 && ak.ibase == k.ibase && ak.istart == k.istart &&
				    ak.icount == k.icount && ak.index32 == k.index32 && ak.vbytes == k.vbytes && ak.uvbase == k.uvbase &&
				    ak.uvstride == k.uvstride && ak.uvrecords == k.uvrecords && ak.uvword3 == k.uvword3) {
					m = &a, por_alias = true, m_gen = a_gen;
				}
			}
		}
		if (m == nullptr) {
			if (pedida) Suma(c, CSubidas); // (pedidas al hilo rn-mallas)
			return false;
		}
		if (m->gpu_bytes != 0 && MallasGpuRefresco()) {
			// (el V# de ESTE draw: con alias la entrada guarda el de otro fotograma; lo = -voff)
			const uint64_t va = dr.vbase + uint64_t(-int64_t {m->voff}) * 12u;
			const uint32_t ie = static_cast<uint32_t>(m - Mallas::g_e);
			for (const auto& r: refresco)
				if (r.entrada == ie && r.va != va) {
					g_alias_choque.fetch_add(1, std::memory_order_relaxed);
					return false; // (otro draw de esta lista ya la usa con otro V#)
				}
			// (12-07i) solo las dinamicas: este draw (ibase, inicio, cuenta) visto antes con otro V# base
			struct Visto {
				std::atomic<uint64_t> clave {0}, vbase {0};
				std::atomic<uint8_t>  dinamica {0};
			};
			static Visto   vistos[1u << 14u];
			const uint64_t cl = (dr.ibase * 0x9E3779B97F4A7C15ull) ^ (uint64_t {dr.istart} << 20u) ^ dr.icount;
			Visto&         v  = vistos[(cl >> 18u) & ((1u << 14u) - 1u)];
			if (v.clave.load(std::memory_order_relaxed) != cl) {
				v.clave.store(cl, std::memory_order_relaxed), v.vbase.store(dr.vbase, std::memory_order_relaxed), v.dinamica.store(0, std::memory_order_relaxed);
			} else if (v.vbase.exchange(dr.vbase, std::memory_order_relaxed) != dr.vbase && v.dinamica.exchange(1, std::memory_order_relaxed) == 0) {
				g_rf_dinamicas.fetch_add(1, std::memory_order_relaxed);
			}
			// (sombras24) o la GPU la escribio hace poco EN SU SITIO (mismo V#: skinning/animacion): recopia en el punto
			const bool reescrita = RnEscritasGpu::Reciente(va, m->gpu_bytes);
			if (reescrita) g_rf_reescritas.fetch_add(1, std::memory_order_relaxed);
			const bool en_vuelo = m->estado.load(std::memory_order_acquire) == 4u; // (sombras33: su copia aun no se hizo)
			if (en_vuelo) g_sit4[c].fetch_add(1, std::memory_order_relaxed);
			if (en_vuelo || por_alias || reescrita || v.dinamica.load(std::memory_order_relaxed) != 0) refresco.push_back({ie, va, m->gpu_bytes, m->gpu_dst}), empujado = true;
			if (por_alias) g_alias_usadas.fetch_add(1, std::memory_order_relaxed);
		}
		en.vb = en.ib = Mallas::g_buf;
		en.vo = m->vo, en.io = m->io, en.voff = m->voff, en.first = 0;
		if (dr.ind != 0) { // (diagnostico; el draw indirecto toma el primer indice de los args)
			en.first = dr.istart;
			en.vsz   = dr.vbytes; // (12-08c: los vertices del V#; fuera, robustez = 0 como el emulado)
		}
		if (dr.frag != 0) en.uvb = Mallas::g_buf, en.uvo = m->uvo;
		if (!Mallas::Sigue(m, m_gen)) { // (sombras18: re-preparada mientras se leia: sin malla este fotograma)
			if (empujado) refresco.pop_back();
			en = {};
			return false;
		}
		return true;
	};
	// (sombras17) La cache de mallas y la tabla de texturas: llenas -> vaciado (cada 60 s como mucho; en cada cambio de mundo
	// siempre, agc.cpp). Mientras se vacia, nadie las usa (Vac::Uso): esta instancia la dibuja el emulador, con un punto vacio
	// para que el hilo de render siga acabando las copias de mallas en vuelo.
	// (sombras18, log 20261208-111729-334: el vaciado "por llena" en pleno juego = tiron) Ya no: la cache de mallas expulsa
	// poco a poco lo mas viejo (Mallas::Reservar / RetirarPaso) y la tabla de texturas (8192) solo se vacia al cambiar de mundo.
	Vac::Uso uso_cache;
	if (!uso_cache.ok) {
		falta_malla = true;
		return descartar(CVaciando);
	}
	std::vector<Enlace> enl(e.dibujos.size());
	uint32_t            listos = 0;
	uint64_t            tex_usadas[TexW] {};
	uint32_t            sin_tex = 0;
	for (size_t k = 0; k < e.dibujos.size(); ++k) {
		const auto& dr = e.dibujos[k];
		if (k == 0) parte(CNsAntes);
		if (tarde()) {
			parte(CNsMallas);
			return descartar(CTarde);
		}
		if (dr.vs == 2) {
			// (sombras16) VS2: su pipeline (por programa; con el PS si descarta; sin recorte en Z si el emulador no recorta),
			// las texturas del VS y del PS ya resueltas por el hilo de render, y sus mallas EN CRUDO en la cache de mallas (los
			// indices del draw y cada flujo entero). Lo que falte: hueco (este fotograma lo dibuja el emulador; queda pedido).
			enl[k] = {};
			if (dr.vs2 < 0 || static_cast<size_t>(dr.vs2) >= e.vs2v.size() || vs2_lay == VK_NULL_HANDLE) continue;
			RnVs2::Desc&   vd = e.vs2v[static_cast<size_t>(dr.vs2)];
			const uint32_t pg = vd.prog;
			{
				// (sombras19, log 20261208-215509-693 [rn-sombras-vs2-volcado]: fd43f583 en c3 con la fila de su instancia
				// -UBO[6..]- distinta en cada fotograma -0x3f5368bb, 0x3f12c538, 0xb362444b: un objeto que gira- y la comparacion de
				// control corrida 9,8e-5) Los datos del VS2 (filas, datos escalares, V#, T#) se leian al DESCRIBIR el draw; el
				// juego los escribe despues del paquete y el emulador lee los de cuando ejecuta. Al cerrar el ambito se vuelven a
				// leer con lo mismo (lista, camara, s10) y se usan los de ahora si los flujos y texturas siguen siendo los mismos.
				// KYTY_RN_SOMBRAS_VS2_RELEER=0 lo apaga.
				// (APAGADO por defecto, =1 lo enciende: en el mismo log las filas de los VS de siempre al EJECUTAR el emulador son
				// las de describir -c0 iguales 17522 / cambiadas 126; c1-c3 0 cambiadas- mientras que al cerrar el ambito
				// difieren en el 4-20 %: lo leido al cerrar NO es lo que ve el emulador)
				static const bool releer_vs2 = [] { const char* v = std::getenv("KYTY_RN_SOMBRAS_VS2_RELEER"); return v != nullptr && v[0] == '1'; }();
				if (releer_vs2 && pg < RnVs2::ProgsN) {
					RnVs2::Desc& d2 = *[] { thread_local auto* x = new RnVs2::Desc; return x; }();
					uint32_t     mot = 0;
					if (RnVs2::Describir(pg, [](uint64_t a, void* o, uint64_t n) { return RenderNativo::Lee(a, o, n); }, vd.lista, vd.cam_src,
					                     vd.cam_bytes, vd.s10, d2, mot) &&
					    d2.nv == vd.nv && d2.nt == vd.nt && std::memcmp(d2.vsh, vd.vsh, sizeof(vd.vsh)) == 0 &&
					    std::memcmp(d2.tsh, vd.tsh, sizeof(vd.tsh)) == 0 && std::memcmp(d2.ssh, vd.ssh, sizeof(vd.ssh)) == 0) {
						if (std::memcmp(d2.ubo, vd.ubo, sizeof(vd.ubo)) != 0) {
							std::memcpy(vd.ubo, d2.ubo, sizeof(vd.ubo));
							Suma(c, CVs2Releido);
						}
					} else {
						Suma(c, CVs2ReleerMal);
					}
				}
			}
			if (pg >= RnVs2::ProgsN || pg >= Vk::Vs2Max) continue;
			const auto pp = static_cast<VkPipeline>(reinterpret_cast<void*>(g_vk.vs2_pipe[pg][(dr.frag != 0 ? 1u : 0u) + (sin_zclip ? 2u : 0u)].load(std::memory_order_acquire)));
			if (pp == VK_NULL_HANDLE) continue;
			bool tex_ok = true;
			for (uint32_t t = 0; t < vd.nt && tex_ok; ++t) {
				enl[k].v2_ti[t] = BuscarTex(vd.tsh[t], vd.ssh[t], enl[k].v2_vista[t], enl[k].v2_mu[t], vd.dim[t]);
				tex_ok = enl[k].v2_ti[t] >= 0;
			}
			if (tex_ok && dr.frag != 0) {
				enl[k].ti_n = BuscarTex(dr.tn, dr.sn, enl[k].vista_n, enl[k].mu_n);
				enl[k].ti_a = BuscarTex(dr.ta, dr.sa, enl[k].vista_a, enl[k].mu_a);
				tex_ok      = enl[k].ti_n >= 0 && enl[k].ti_a >= 0;
			}
			if (!tex_ok) {
				enl[k] = {};
				++sin_tex;
				Suma(c, CSinTextura);
				Suma(c, CVs2SinTex);
				continue;
			}
			const uint32_t isz = dr.index32 != 0 ? 4u : 2u;
			Mallas::Clave  ki {};
			ki.crudo   = 2;
			ki.index32 = dr.index32;
			ki.vbase   = dr.ibase + (dr.ind != 0 ? 0ull : uint64_t {dr.istart} * isz);
			ki.vbytes  = (dr.ind != 0 ? dr.isize : dr.icount) * isz;
			bool                   pedida = false, falta = false;
			uint32_t               mi_gen = 0;
			const Mallas::Entrada* mi     = ki.vbytes != 0 ? Mallas::Buscar(ki, pedida, &mi_gen, nullptr, Acepta4()) : nullptr;
			if (mi == nullptr) falta = true;
			// (sombras19, log 20261208-211203-913: VS2 comparado por fin y DISTINTO -c3 "iguales 1048066 de 1048576, nativo mas
			// cerca 490 px", A-B 9,8e-5 en el primero; c2 51 px-: geometria casi igual pero corrida) Los indices / flujos que
			// escribio la GPU ("regiones escritas por la GPU" 10 en c3) se copiaban UNA vez (sombras18) y la GPU los reescribe
			// (vegetacion con viento): como las mallas dinamicas de siempre (MALLAS_GPU=2), se vuelven a copiar GPU->GPU en el
			// punto de la lista, con los datos que la GPU acaba de escribir, antes de ejecutarla. Sin recopia (=1): no van.
			MallaGpu v2rf[1 + RnVs2::MaxV];
			uint32_t n_v2rf = 0;
			for (uint32_t f = 0; f < vd.nv && !falta; ++f) {
				const uint32_t rec = RnVs2::FlujoUbo(vd, f);
				if (vd.vol[f] != 0) {
					// (flujo en la camara: la tabla de descompresion de fd43f583, que solo se lee con indices negativos; no se
					// copia -registros 0- y el draw solo va si su IB no tiene ninguno; los indirectos, con el vertice base de los
					// args de la CPU >= 0)
					int32_t vb = 0;
					if (mi->neg != 0 || (dr.ind != 0 && (!RenderNativo::Lee(dr.args_addr + 12u, &vb, 4) || vb < 0))) {
						falta = true;
						Suma(c, CVs2Neg);
						break;
					}
					vd.ubo[rec + 0] = 0, vd.ubo[rec + 2] = 0;
					continue;
				}
				uint64_t fb = RnVs2::FlujoBytes(vd, f);
				if (fb == 0) { // (V# sin registros: todo fuera de rango, = 0)
					vd.ubo[rec + 0] = 0;
					continue;
				}
				uint64_t fbase = RnVs2::FlujoBase(vd, f);
				uint32_t lo_rec = 0;
				if (vd.grande[f] != 0) {
					// (sombras17) Flujo de > 16 MiB (V# de un bufer comun con todos sus registros; solo 62823ff6 / 7e272ed2, que
					// leen sus flujos por el indice de vertice): se copian solo los registros [min, max] de los indices del draw
					// (+ vertice base de los args en los indirectos) y el desplazamiento del UBO se corre -min x stride.
					int32_t    vbase   = 0;
					const bool args_ok = dr.ind == 0 || RenderNativo::Lee(dr.args_addr + 12u, &vbase, 4);
					const int64_t  lo = int64_t {mi->lo} + vbase, hi = int64_t {mi->hi} + vbase;
					const uint32_t nrec = vd.vsh[f][2];
					if (!args_ok || mi->lo > mi->hi || lo < 0) {
						Suma(c, CVs2Grande);
						falta = true;
						break;
					}
					if (lo >= int64_t {nrec}) { // (todo fuera del V#: el shader no lee -indice >= registros-, = 0)
						vd.ubo[rec + 0] = 0;
						continue;
					}
					const auto hi2 = static_cast<uint32_t>(std::min<int64_t>(hi, int64_t {nrec} - 1));
					fb = RnVs2::FlujoBytesRango(vd, f, static_cast<uint32_t>(lo), hi2);
					if (fb == 0 || fb > RnVs2::MaxFlujo) {
						Suma(c, CVs2Grande);
						falta = true;
						break;
					}
					lo_rec = static_cast<uint32_t>(lo);
					fbase += uint64_t {lo_rec} * RnVs2::FlujoStride(vd, f);
				}
				Mallas::Clave kf {};
				kf.crudo  = 1;
				kf.vbase  = fbase;
				kf.vbytes = static_cast<uint32_t>(fb);
				bool                   p2 = false;
				uint32_t               mf_gen = 0;
				const Mallas::Entrada* mf = Mallas::Buscar(kf, p2, &mf_gen, nullptr, Acepta4());
				pedida                   = pedida || p2;
				if (mf == nullptr) {
					falta = true;
					break;
				}
				const uint64_t mf_vo = mf->vo;
				MallaGpu mf_rf {static_cast<uint32_t>(mf - Mallas::g_e), mf->gpu_va, mf->gpu_bytes, mf->gpu_dst};
				const bool mf4 = mf->estado.load(std::memory_order_acquire) == 4u; // (sombras33: copia en vuelo: recopia en el punto)
				if (mf4) g_sit4[c].fetch_add(1, std::memory_order_relaxed);
				if (!mf4 && mf->de_gpu == 0 && !RnEscritasGpu::Reciente(mf_rf.va, mf_rf.bytes)) mf_rf.bytes = 0; // (sombras24: de la CPU y quieta: sin recopia)
				if (!Mallas::Sigue(mf, mf_gen)) { // (sombras18)
					falta = true;
					break;
				}
				if (mf_rf.bytes != 0) { // (sombras19: flujo copiado de la GPU: se recopia en el punto de la lista, ver abajo)
					if (!MallasGpuRefresco() || n_v2rf >= std::size(v2rf)) {
						falta = true;
						break;
					}
					v2rf[n_v2rf++] = mf_rf;
				}
				// (sombras17: con rango, corrido -min x stride; el shader suma indice x stride en 32 bits: mod 2^32 da lo mismo)
				vd.ubo[rec + 0] = static_cast<uint32_t>(mf_vo - uint64_t {lo_rec} * RnVs2::FlujoStride(vd, f));
			}
			const uint64_t mi_vo = mi != nullptr ? mi->vo : 0u;
			MallaGpu mi_rf = mi != nullptr ? MallaGpu {static_cast<uint32_t>(mi - Mallas::g_e), mi->gpu_va, mi->gpu_bytes, mi->gpu_dst}
			                               : MallaGpu {0, 0, 0, 0};
			const bool mi4 = mi != nullptr && mi->estado.load(std::memory_order_acquire) == 4u; // (sombras33)
			if (mi4) g_sit4[c].fetch_add(1, std::memory_order_relaxed);
			if (mi != nullptr && !mi4 && mi->de_gpu == 0 && !RnEscritasGpu::Reciente(mi_rf.va, mi_rf.bytes)) mi_rf.bytes = 0; // (sombras24)
			if (!falta && !Mallas::Sigue(mi, mi_gen)) falta = true; // (sombras18: el IB re-preparado mientras se leia)
			if (!falta && mi_rf.bytes != 0) { // (sombras19: indices copiados de la GPU: recopia en el punto)
				if (!MallasGpuRefresco()) falta = true;
				else v2rf[n_v2rf++] = mi_rf;
			}
			if (falta) {
				enl[k] = {};
				if (pedida) Suma(c, CSubidas);
				Suma(c, CSinMalla);
				Suma(c, CVs2SinMalla);
				falta_malla = true;
				continue;
			}
			enl[k].v2_pipe = pp;
			for (uint32_t t = 0; t < RnVs2::MaxT; ++t) {
				if (t >= vd.nt) enl[k].v2_ti[t] = -1;
				else tex_usadas[enl[k].v2_ti[t] >> 6] |= 1ull << (enl[k].v2_ti[t] & 63);
			}
			if (dr.frag != 0) {
				tex_usadas[enl[k].ti_n >> 6] |= 1ull << (enl[k].ti_n & 63);
				tex_usadas[enl[k].ti_a >> 6] |= 1ull << (enl[k].ti_a & 63);
			}
			if (n_v2rf != 0) {
				enl[k].v2_rf0 = static_cast<int32_t>(refresco.size());
				enl[k].v2_rfn = static_cast<int32_t>(n_v2rf);
				refresco.insert(refresco.end(), v2rf, v2rf + n_v2rf);
				Suma(c, CVs2Recopia, n_v2rf);
			}
			if (e.vs2_control) Vs2Volcado(c, dr, vd, mi_rf, v2rf, n_v2rf); // (sombras19: las primeras listas de control, al log)
			enl[k].vb = enl[k].ib = Mallas::g_buf;
			enl[k].vo = 0, enl[k].io = mi_vo;
			enl[k].first = dr.ind != 0 ? dr.istart : 0u; // (directo: el IB copiado empieza en su primer indice; vertice base 0)
			enl[k].voff  = 0;
			++listos;
			continue;
		}
		if (dr.vs == 1 && pipe_i == VK_NULL_HANDLE) { // (sin el pipeline de los VS instanciados)
			enl[k] = {};
			continue;
		}
		if (dr.frag != 0) {
			// (F2c) El PS que descarta: su pipeline, sus dos texturas ya resueltas por el hilo de render y la malla con su UV
			// (siempre por el anillo: la UV va convertida a float).
			enl[k] = {};
			if (pipe_f == VK_NULL_HANDLE || lay_f == VK_NULL_HANDLE) continue;
			const int tn = BuscarTex(dr.tn, dr.sn, enl[k].vista_n, enl[k].mu_n);
			const int ta = BuscarTex(dr.ta, dr.sa, enl[k].vista_a, enl[k].mu_a);
			if (tn < 0 || ta < 0) {
				enl[k] = {};
				++sin_tex;
				Suma(c, CSinTextura);
				continue;
			}
			const size_t rf0 = refresco.size();
			if (!subir(dr, enl[k])) {
				enl[k] = {};
				Suma(c, CSinMalla);
				falta_malla = true;
				continue;
			}
			if (refresco.size() > rf0) enl[k].rf = static_cast<int32_t>(refresco.size() - 1u);
			enl[k].ti_n = tn, enl[k].ti_a = ta;
			tex_usadas[tn >> 6] |= 1ull << (tn & 63);
			tex_usadas[ta >> 6] |= 1ull << (ta & 63);
			++listos;
			continue;
		}
		uint64_t    vlo = 0, ilo = 0;
		const uint32_t isz = dr.index32 != 0 ? 4u : 2u;
		void* vg = MallaNativa::LeerListo(dr.vbase, dr.vbytes, &vlo);
		void* ig = MallaNativa::LeerListo(dr.ibase, (dr.ind != 0 ? uint64_t {dr.isize} : uint64_t {dr.istart} + dr.icount) * isz, &ilo);
		// (12-08) LeerListo los deja FIJADOS: la fosa de MALLA-NATIVA no los destruye hasta que el trozo de esta lista se
		// recicle (lista enviada o descartada y GPU pasada de su marca). Se sueltan entonces, se usen o no.
		if (vg != nullptr) RnEnvio::AlReciclar(l, &MallaNativa::SoltarCb, vg);
		if (ig != nullptr) RnEnvio::AlReciclar(l, &MallaNativa::SoltarCb, ig);
		enl[k]   = {};
		if (vg == nullptr || ig == nullptr || (dr.vbase - vlo) % 4u != 0 || (dr.ibase - ilo) % isz != 0) {
			const size_t rf0 = refresco.size();
			if (!subir(dr, enl[k])) {
				enl[k] = {};
				Suma(c, CSinMalla);
				falta_malla = true;
				continue;
			}
			if (refresco.size() > rf0) enl[k].rf = static_cast<int32_t>(refresco.size() - 1u);
			++listos;
			continue;
		}
		enl[k].vb    = reinterpret_cast<VkBuffer>(BufferHandle(vg));
		enl[k].ib    = reinterpret_cast<VkBuffer>(BufferHandle(ig));
		enl[k].vo    = dr.vbase - vlo;
		enl[k].vsz   = dr.vbytes; // (indices mas alla de vrecords: el emulado lee 0; sin esto leia la malla vecina del bloque)
		enl[k].io    = dr.ibase - ilo;
		enl[k].first = dr.istart;
		++listos;
	}
	// (12-08c) TRAMO HASTA EL PRIMER DRAW SIN MALLA. Antes una sola malla que faltara (pedida, copia pendiente, textura del PS
	// sin resolver) tiraba la instancia ENTERA (log 20261208-062049-166: cascada 3, 60207 indirectos en listas y 140
	// grabados). Ahora la lista (y su comparacion, o el tramo sustituido) acaba justo detras del ultimo draw listo antes del
	// primero que falta; desde ahi dibuja el emulador, como con el corte de OnDraw (el punto cae tras un draw descrito,
	// nunca en un indirecto).
	{
		size_t k0 = 0;
		while (k0 < e.dibujos.size() && enl[k0].vb != VK_NULL_HANDLE) ++k0;
		if (!tramos && k0 != 0 && k0 < e.dibujos.size()) {
			const uint32_t* p  = e.dibujos[k0 - 1u].paquete;
			const uint32_t* tr = p + (((p[0] >> 16u) & 0x3fffu) + 2u);
			if (tr > e.inicio && tr <= cmd_fin) {
				cmd_fin = tr;
				e.dibujos.resize(k0);
				enl.resize(k0);
				listos = static_cast<uint32_t>(k0);
				Suma(c, CRecortadas);
			}
		}
	}
	// (12-08 sombras-ind) Los args de los indirectos: rangos contiguos (huecos < 4 KiB) -> un sitio del anillo y una copia
	// GPU->GPU por rango en el punto de la lista (hilo de render); el sitio de cada draw = sitio del rango + (args - inicio).
	// En el sitio quedan ya los args leidos de la memoria (copia de la CPU): si el hilo de render no hiciera la copia, el
	// draw usaria los de la CPU (exactos en el 66 % de tablas de la CPU; los del cull, los del backing).
	std::vector<MallaGpu> copias_args;
	std::vector<uint64_t> args_off(e.dibujos.size(), ~0ull);
	{
		std::vector<uint32_t> ii;
		for (size_t k = 0; k < e.dibujos.size(); ++k)
			if (e.dibujos[k].ind != 0 && enl[k].vb != VK_NULL_HANDLE) ii.push_back(static_cast<uint32_t>(k));
		std::sort(ii.begin(), ii.end(), [&](uint32_t a, uint32_t b) { return e.dibujos[a].args_addr < e.dibujos[b].args_addr; });
		uint8_t* const cpu = RnSombras::g_vk.mallas_cpu.load(std::memory_order_acquire);
		for (size_t a = 0; a < ii.size();) {
			const uint64_t lo = e.dibujos[ii[a]].args_addr;
			uint64_t       hi = lo + 20u;
			size_t         b  = a + 1;
			while (b < ii.size() && e.dibujos[ii[b]].args_addr <= hi + 4096u && e.dibujos[ii[b]].args_addr + 20u - lo <= (256u << 10u))
				hi = std::max(hi, e.dibujos[ii[b]].args_addr + 20u), ++b;
			const uint64_t sitio = cpu != nullptr ? ArgsReservar(hi - lo) : ~0ull;
			if (sitio != ~0ull) {
				copias_args.push_back({ArgsEntrada, lo, hi - lo, sitio});
				g_args_bytes.fetch_add(hi - lo, std::memory_order_relaxed);
				for (size_t j = a; j < b; ++j) {
					const Dibujo& dr = e.dibujos[ii[j]];
					args_off[ii[j]]  = sitio + (dr.args_addr - lo);
					enl[ii[j]].rango_args = static_cast<int32_t>(copias_args.size() - 1u);
					const uint32_t ar[5] {dr.icount, 1u, dr.istart, 0u, 0u};
					uint32_t       cpu_args[5];
					std::memcpy(cpu + args_off[ii[j]], RenderNativo::Lee(dr.args_addr, cpu_args, 20) ? cpu_args : ar, 20);
				}
			} else {
				for (size_t j = a; j < b; ++j) {
					enl[ii[j]] = {};
					--listos;
					Suma(c, CIndSinArgs);
				}
			}
			a = b;
		}
	}
	if (listos == 0) return descartar(sin_tex != 0 ? CSinTextura : CSinMalla);
	if (e.vs2_control) {
		// (sombras16) Una instancia de control del VS2 sin ningun VS2 en su lista, o con algun draw sin malla / textura aun
		// (pedidos: van en fotogramas siguientes), no se compara: su resultado no diria nada del VS2 (o saldria "cobertura
		// que falta"). La cascada ya esta validada y las de control del VS2 nunca cuentan para ella. La dibuja el emulador.
		size_t n2 = 0;
		for (size_t k = 0; k < e.dibujos.size(); ++k) n2 += enl[k].vb != VK_NULL_HANDLE && e.dibujos[k].vs == 2 ? 1u : 0u;
		if (n2 == 0 || listos != e.dibujos.size()) return descartar(COmitidos);
		// (sombras17: el tope de instancias de control sin validar va en OnOpen; aqui no se llegaba)
	}
	if (!tramos && listos != e.dibujos.size()) sustituir = false;
	if (e.sustituir && !sustituir) return descartar(COmitidos); // (sin tramos: la cascada validada, o entera o como siempre)
	// (12-08d TRAMOS) Los tramos de esta instancia: [k0, k1) de draws seguidos con todo listo y sin hueco entre ellos. Un
	// DRAW_INDEX_INDIRECT pegado al anterior no abre tramo (el emulador los dibuja en una tanda: no pasaria por su punto).
	struct Run {
		size_t k0, k1;
	};
	std::vector<Run> runs;
	// (sombras30, parpadeo del edificio del fondo -c3/c2-, log 20261209-041340-082) Con huecos (draws sin malla / textura /
	// args este fotograma) el mismo objeto sale un fotograma de la lista y otro del emulador: en las cascadas lejanas eso se
	// ve. KYTY_RN_SOMBRAS_SIN_HUECOS (ENCENDIDO; =0 lo apaga): en c2/c3 una instancia con algun hueco la dibuja ENTERA el
	// emulador. Con CULPABLE se dice cada hueco (que draw y que le falta).
	if (tramos) {
		static const bool sin_huecos = [] { const char* v = std::getenv("KYTY_RN_SOMBRAS_SIN_HUECOS"); return v != nullptr && v[0] == '1'; }(); // (sombras31: APAGADO, log 042715: c2 698 / c3 568 instancias enteras al emulador -> c3 0,5 %)
		static const bool culp       = [] { const char* v = std::getenv("KYTY_RN_SOMBRAS_CULPABLE"); return v != nullptr && v[0] == '1'; }();
		static std::atomic<uint32_t> dichos[4] {};
		uint32_t huecos = 0;
		for (size_t k = 0; k < e.dibujos.size(); ++k) {
			if (enl[k].vb != VK_NULL_HANDLE) continue;
			++huecos;
			if (culp && dichos[c].fetch_add(1, std::memory_order_relaxed) < 30u) {
				const Dibujo& dr = e.dibujos[k];
				std::printf("[rn-sombras-hueco] cascada %u draw %zu de %zu: paquete %p vs %u frag %u V# 0x%llx indices 0x%llx (%u, inicio %u) "
				            "ind %u vbytes %u (%.1f KiB) | malla %s, textura n/a %d/%d\n",
				            c, k, e.dibujos.size(), static_cast<const void*>(dr.paquete), dr.vs, dr.frag, static_cast<unsigned long long>(dr.vbase),
				            static_cast<unsigned long long>(dr.ibase), dr.icount, dr.istart, dr.ind, dr.vbytes, static_cast<double>(dr.vbytes) / 1024.0, enl[k].vb == VK_NULL_HANDLE ? "no lista" : "si",
				            enl[k].ti_n, enl[k].ti_a);
				std::fflush(stdout);
			}
		}
		if (huecos != 0 && sin_huecos && c >= 2) {
			g_inst_con_huecos[c].fetch_add(1, std::memory_order_relaxed);
			return descartar(COmitidos);
		}
		const size_t n = e.dibujos.size();
		for (size_t k = 0; k < n;) {
			if (enl[k].vb == VK_NULL_HANDLE) {
				Suma(c, CHuecoMalla);
				if (e.dibujos[k].puras != 0) PurasHueco(c); // (el juego no lo emitio: un draw sin dibujar este fotograma)
				++k;
				continue;
			}
			if (e.dibujos[k].pegado != 0) {
				Suma(c, CHuecoPegado);
				++k;
				continue;
			}
			if (runs.size() >= kMaxTramos && e.dibujos[k].puras == 0) { // (sombras-puras: los del gancho nunca se quedan fuera)
				Suma(c, CHuecoTope);
				++k;
				continue;
			}
			size_t j = k + 1;
			while (j < n && enl[j].vb != VK_NULL_HANDLE && e.dibujos[j].corta == 0) ++j;
			runs.push_back({k, j});
			k = j;
		}
		if (runs.empty()) return descartar(COmitidos);
		Suma(c, CTramosExtra, runs.size() - 1u);
	} else {
		runs.push_back({0, e.dibujos.size()});
	}
	// La camara de la cascada (0x720 bytes de la vista en la memoria del juego); cada lista la sube a su anillo.
	alignas(16) uint8_t cam_datos[0x720];
	// (lectura segura del backing, como la descripcion: la vista de la cascada la escribio la CPU del juego)
	if (!RenderNativo::Lee(e.cam, cam_datos, 0x720)) return descartar(CSinCamara);
	parte(CNsMallas);
	if (tarde()) return descartar(CTarde);
	if (VerificarOn()) Diagnostico(c, e, cam_datos, enl.data(), d); // (12-08b: diagnostico solo con el control)
	Culpable(c, e, cam_datos, enl.data(), d, cmd_fin, true); // toda lista: tambien las sustituidas se comparan
	const auto&     D  = RnEnvio::Vk();
	// (12-03, crash 470bfb676 en RnEnvio::Comandos <- OnClose, escritura en nulo+0x35d0 dentro del driver) El pool de la lista
	// es el de la ranura del hilo que la ABRIO (OnOpen); si el ambito se cierra en OTRO hilo del juego, grabar aqui usaria
	// ese pool a la vez que su dueno (los pools no admiten dos hilos: el driver se rompe). Tampoco sin pool valido.
	// (sin pool valido en la ranura de este hilo -vkCreateCommandPool fallo en MiRanura, que no mira el VkResult-: no se graba)
	if (l->ran == nullptr || l->ran->hilo != std::this_thread::get_id()) return descartar(CSinLista);
	if (l->idx >= RnEnvio::K || l->ran->f[l->idx].pool == VK_NULL_HANDLE) return descartar(CSinLista);
	// (12-03) Rasterizado POR DRAW desde su DCB, como renderDraw.cpp (cull/cara de PA_SU_SC_MODE_CNTL; sesgo: activo si
	// poly offset delante sin cull delante o detras sin cull detras; constante = offset (formato float) o
	// ldexp(offset, 24 + neg_num_db_bits) en fijo -KYTY_SHADOW_FIX-; pendiente = escala / 16; clamp). Lo que no este en la
	// DCB del draw: el estado publicado (arriba).
	struct Ras {
		uint32_t cull, face, be;
		float    bc, bcl, bs;
		bool     operator==(const Ras&) const = default;
	};
	// (12-07n, KYTY_RN_SOMBRAS_POF_DRAW) Con los crudos de la base: modo = el propio o el heredado; POLY_OFFSET = cada
	// registro propio del draw sobre los heredados (el emulador, pm4Handlers.cpp HwCtxSetPolyOffsetRegister, cambia uno a
	// uno); sesgo como renderDraw.cpp. Exactamente lo que resuelve el emulador para ese draw.
	const bool pof_draw = PofDrawOn() && d.raw_ok != 0;
	const auto ras_crudo = [&](const Dibujo& dr) {
		const uint32_t m = (dr.ras_ok & 1u) != 0 ? dr.ras_modo : d.raw_modo;
		uint32_t       p[6];
		for (uint32_t i = 0; i < 6; ++i) p[i] = (dr.ras_pof_mask >> i & 1u) != 0 ? dr.ras_pof[i] : d.raw_pof[i];
		if (dr.ras_pof_mask != 0 && dr.ras_pof_mask != 0x3fu) g_pof_parcial[c].fetch_add(1, std::memory_order_relaxed);
		const bool cf = (m & 1u) != 0, cbk = (m & 2u) != 0;
		Ras x {};
		x.cull = (cf ? uint32_t {VK_CULL_MODE_FRONT_BIT} : 0u) | (cbk ? uint32_t {VK_CULL_MODE_BACK_BIT} : 0u);
		x.face = (m & 4u) != 0 ? uint32_t {VK_FRONT_FACE_CLOCKWISE} : uint32_t {VK_FRONT_FACE_COUNTER_CLOCKWISE};
		if ((dr.ras_ok & 1u) == 0) x.cull = d.cull, x.face = d.face; // (cull/cara heredados: los ya resueltos)
		const bool uf = (m >> 11u & 1u) != 0 && !cf, ub = (m >> 12u & 1u) != 0 && !cbk;
		x.be = uf || ub ? 1u : 0u;
		if (x.be != 0) {
			float f[6];
			std::memcpy(f, p, sizeof(f));
			const int8_t neg  = static_cast<int8_t>(p[0] & 0xffu);
			const bool   flot = (p[0] >> 8u & 1u) != 0;
			const float  off  = uf ? f[3] : f[5];
			x.bc  = flot ? off : std::ldexp(off, 24 + neg);
			x.bcl = f[1];
			x.bs  = (uf ? f[2] : f[4]) / 16.0f;
		}
		return x;
	};
	const auto ras_de = [&](const Dibujo& dr) {
		if (pof_draw) return ras_crudo(dr);
		Ras x = {d.cull, d.face, d.bias_enable, d.bias_constant, d.bias_clamp, d.bias_slope};
		const uint32_t m = dr.ras_modo;
		const bool cf = (m & 1u) != 0, cbk = (m & 2u) != 0;
		if ((dr.ras_ok & 1u) != 0) {
			x.cull = (cf ? uint32_t {VK_CULL_MODE_FRONT_BIT} : 0u) | (cbk ? uint32_t {VK_CULL_MODE_BACK_BIT} : 0u);
			x.face = (m & 4u) != 0 ? uint32_t {VK_FRONT_FACE_CLOCKWISE} : uint32_t {VK_FRONT_FACE_COUNTER_CLOCKWISE};
			if ((dr.ras_ok & 2u) != 0) {
				const bool uf = (m >> 11u & 1u) != 0 && !cf, ub = (m >> 12u & 1u) != 0 && !cbk;
				x.be = uf || ub ? 1u : 0u;
				if (x.be != 0) {
					float f[6];
					std::memcpy(f, dr.ras_pof, sizeof(f));
					const int8_t neg   = static_cast<int8_t>(dr.ras_pof[0] & 0xffu);
					const bool   flot  = (dr.ras_pof[0] >> 8u & 1u) != 0;
					const float  off   = uf ? f[3] : f[5];
					x.bc  = flot ? off : std::ldexp(off, 24 + neg);
					x.bcl = f[1];
					x.bs  = (uf ? f[2] : f[4]) / 16.0f;
				} else {
					x.bc = x.bcl = x.bs = 0;
				}
			} else if (SesgoDrawOn()) {
				// (12-07m, KYTY_RN_SOMBRAS_SESGO_DRAW) PA_SU_SC_MODE_CNTL propio sin PA_SU_POLY_OFFSET_* propios: el emulador
				// (renderDraw.cpp: use_front/use_back de ESTE modo) activa o no el sesgo con los bits 11/12 de este modo y los
				// valores heredados de POLY_OFFSET. Antes se ignoraban esos bits (se quedaba el activado de la base).
				const bool uf = (m >> 11u & 1u) != 0 && !cf, ub = (m >> 12u & 1u) != 0 && !cbk;
				const uint32_t be = uf || ub ? 1u : 0u;
				if (be != x.be) g_sesgo_modo[c].fetch_add(1, std::memory_order_relaxed);
				if (be != 0 && d.bias_enable == 0) g_sesgo_sin_valores[c].fetch_add(1, std::memory_order_relaxed); // (la base no trae valores)
				x.be = be;
				if (be == 0) x.bc = x.bcl = x.bs = 0;
			}
		}
		return x;
	};
	// (sombras28) la base con que se graba cada lista (punto de tramo / fin) y los registros que sus draws toman de ella
	const auto guardar_base = [&](const uint32_t* paq, size_t a, size_t b, bool primero) {
		if (!HeredadoOn() || d.raw_ok == 0) return;
		uint32_t usa = 0;
		for (size_t k = a; k < b; ++k) {
			if (enl[k].vb == VK_NULL_HANDLE) continue;
			const Dibujo& dr = e.dibujos[k];
			usa |= ~dr.ras_pof_mask & 0x3fu;
			if ((dr.ras_ok & 1u) == 0) usa |= 0x40u;
		}
		uint32_t v[7];
		for (uint32_t i = 0; i < 6; ++i) v[i] = d.raw_pof[i];
		v[6] = d.raw_modo;
		GuardarBase(c, paq, v, usa, primero);
	};
	uint32_t hechos_tot = 0;
	for (size_t nr = 0; nr < runs.size(); ++nr) {
	const size_t    k0 = runs[nr].k0, k1 = runs[nr].k1;
	RnEnvio::Lista* lr = nr == 0 ? l : RnEnvio::Abrir("RenderShadowCascade (tramo)");
	if (lr == nullptr) break;
	const auto      fallo = [&](Cuenta k) {
		if (nr == 0) return descartar(k);
		RnEnvio::Descartar(lr);
		Suma(c, CDescartadas);
	};
	if (lr->ran == nullptr || lr->ran->hilo != std::this_thread::get_id() || lr->idx >= RnEnvio::K ||
	    lr->ran->f[lr->idx].pool == VK_NULL_HANDLE) {
		fallo(CSinLista);
		break;
	}
	const RnEnvio::Subida cam = RnEnvio::Subir(lr, 0x720, 256);
	if (cam.cpu == nullptr) {
		fallo(CSinVk);
		break;
	}
	std::memcpy(cam.cpu, cam_datos, 0x720);
	// (sombras16) Los UBO por draw de los VS2 del tramo, de una vez (256 bytes cada uno: el alineamiento de UBO) ANTES de
	// grabar: un tramo sustituido no puede quedarse sin un draw a medias.
	uint32_t n_vs2 = 0;
	for (size_t k = k0; k < k1; ++k)
		if (enl[k].vb != VK_NULL_HANDLE && e.dibujos[k].vs == 2) ++n_vs2;
	RnEnvio::Subida v2u {};
	if (n_vs2 != 0) {
		v2u = RnEnvio::Subir(lr, uint64_t {n_vs2} * 256u, 256);
		if (v2u.cpu == nullptr) {
			fallo(CSinVk);
			break;
		}
		uint32_t j = 0;
		for (size_t k = k0; k < k1; ++k)
			if (enl[k].vb != VK_NULL_HANDLE && e.dibujos[k].vs == 2)
				std::memcpy(static_cast<uint8_t*>(v2u.cpu) + 256u * j++, e.vs2v[static_cast<size_t>(e.dibujos[k].vs2)].ubo, sizeof(RnVs2::Desc::ubo));
	}
	VkCommandBuffer cb = RnEnvio::Comandos(lr);
	if (cb == VK_NULL_HANDLE) {
		fallo(CSinLista);
		break;
	}
	Ras ras_ahora {d.cull, d.face, d.bias_enable, d.bias_constant, d.bias_clamp, d.bias_slope};
	uint64_t              tex_run[TexW] {};
	std::vector<MallaGpu> rf_run;
	std::vector<int32_t>  rangos_run;
	VkRenderingAttachmentInfo depth {};
	depth.sType       = VK_STRUCTURE_TYPE_RENDERING_ATTACHMENT_INFO;
	depth.imageView   = reinterpret_cast<VkImageView>(vista);
	depth.imageLayout = VK_IMAGE_LAYOUT_DEPTH_ATTACHMENT_OPTIMAL;
	depth.loadOp      = VK_ATTACHMENT_LOAD_OP_LOAD;
	depth.storeOp     = VK_ATTACHMENT_STORE_OP_STORE;
	VkRenderingInfo ri {};
	ri.sType             = VK_STRUCTURE_TYPE_RENDERING_INFO;
	ri.renderArea.extent = {ancho, alto};
	ri.layerCount        = 1;
	ri.pDepthAttachment  = &depth;
	D.vkCmdBeginRendering(cb, &ri);
	D.vkCmdBindPipeline(cb, VK_PIPELINE_BIND_POINT_GRAPHICS, pipe);
	uint32_t ligado = 0; // (0: gpu_ds_sombras.vert; 1: gpu_rn_sombras.vert; mismo layout: el descriptor empujado vale)
	VkDescriptorBufferInfo cbi {cam.bufer, cam.offset, 0x720};
	VkWriteDescriptorSet   w {};
	w.sType           = VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET;
	w.dstBinding      = 0;
	w.descriptorCount = 1;
	w.descriptorType  = VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER;
	w.pBufferInfo     = &cbi;
	D.vkCmdPushDescriptorSetKHR(cb, VK_PIPELINE_BIND_POINT_GRAPHICS, layout, 0, 1, &w);
	const VkViewport vp {d.vp[0], d.vp[1], d.vp[2], d.vp[3], d.vp[4], d.vp[5]};
	const VkRect2D   sc {{d.sc[0], d.sc[1]}, {static_cast<uint32_t>(d.sc[2]), static_cast<uint32_t>(d.sc[3])}};
	D.vkCmdSetViewport(cb, 0, 1, &vp);
	D.vkCmdSetScissor(cb, 0, 1, &sc);
	D.vkCmdSetDepthTestEnable(cb, d.depth_test);
	D.vkCmdSetDepthWriteEnable(cb, d.depth_write);
	D.vkCmdSetDepthCompareOp(cb, static_cast<VkCompareOp>(d.depth_compare));
	D.vkCmdSetDepthBiasEnable(cb, d.bias_enable);
	D.vkCmdSetDepthBias(cb, d.bias_constant, d.bias_clamp, d.bias_slope);
	D.vkCmdSetCullMode(cb, d.cull);
	D.vkCmdSetFrontFace(cb, static_cast<VkFrontFace>(d.face));
	uint32_t hechos = 0, con_ps = 0;
	uint64_t tex_puestas[4] {~0ull, ~0ull, ~0ull, ~0ull}; // (F2c: vista/muestreador de ruido y alfa empujados)
	// (sombras16) VS2: pipeline ligado, texturas del VS empujadas (vista, muestreador), siguiente UBO, draws VS2 grabados
	VkPipeline v2_pipe = VK_NULL_HANDLE;
	uint64_t   v2_tex[2 * RnVs2::MaxT];
	for (auto& t: v2_tex) t = ~0ull;
	uint32_t v2_j = 0, hechos_vs2 = 0;
	for (size_t k = k0; k < k1; ++k) {
		if (enl[k].vb == VK_NULL_HANDLE) continue;
		const auto& dr = e.dibujos[k];
		if (enl[k].ti_n >= 0) tex_run[enl[k].ti_n >> 6] |= 1ull << (enl[k].ti_n & 63);
		if (enl[k].ti_a >= 0) tex_run[enl[k].ti_a >> 6] |= 1ull << (enl[k].ti_a & 63);
		for (const int32_t ti: enl[k].v2_ti) // (sombras16: las texturas del VS2, a lectura antes del tramo como las del PS)
			if (ti >= 0) tex_run[ti >> 6] |= 1ull << (ti & 63);
		if (enl[k].rf >= 0 && MallasGpuRefresco() &&
		    std::none_of(rf_run.begin(), rf_run.end(), [&](const MallaGpu& x) { return x.entrada == refresco[size_t(enl[k].rf)].entrada; }))
			rf_run.push_back(refresco[size_t(enl[k].rf)]);
		for (int32_t j = 0; j < enl[k].v2_rfn; ++j) { // (sombras19: VS2, sus indices / flujos de la GPU)
			const MallaGpu& x = refresco[size_t(enl[k].v2_rf0 + j)];
			if (std::none_of(rf_run.begin(), rf_run.end(), [&](const MallaGpu& y) { return y.entrada == x.entrada; })) rf_run.push_back(x);
		}
		if (enl[k].rango_args >= 0 && std::find(rangos_run.begin(), rangos_run.end(), enl[k].rango_args) == rangos_run.end())
			rangos_run.push_back(enl[k].rango_args);
		if (dr.vs == 2) {
			// (sombras16) VS2: su layout (camara 0, ruido/alfa 1/2, UBO por draw 3, bufer de mallas 4, texturas del VS 5..)
			if (ligado != 3u) {
				ligado = 3u;
				v2_pipe = VK_NULL_HANDLE;
				for (auto& t: v2_tex) t = ~0ull;
				for (auto& t: tex_puestas) t = ~0ull;
				VkDescriptorBufferInfo mbi {Mallas::g_buf, 0, Mallas::Bytes};
				VkWriteDescriptorSet   ws[2] {w, w};
				ws[1].dstBinding     = 4;
				ws[1].descriptorType = VK_DESCRIPTOR_TYPE_STORAGE_BUFFER;
				ws[1].pBufferInfo    = &mbi;
				D.vkCmdPushDescriptorSetKHR(cb, VK_PIPELINE_BIND_POINT_GRAPHICS, vs2_lay, 0, 2, ws);
			}
			if (enl[k].v2_pipe != v2_pipe) {
				v2_pipe = enl[k].v2_pipe;
				D.vkCmdBindPipeline(cb, VK_PIPELINE_BIND_POINT_GRAPHICS, v2_pipe);
			}
			const RnVs2::Desc&     vd = e.vs2v[static_cast<size_t>(dr.vs2)];
			const uint32_t         ub = (uint32_t {RnVs2::kProgs[vd.prog].ubo_dw} * 4u + 15u) & ~15u;
			VkDescriptorBufferInfo ubi {v2u.bufer, v2u.offset + VkDeviceSize {256u} * v2_j++, ub};
			VkWriteDescriptorSet   ws[1 + RnVs2::MaxT + 2] {};
			VkDescriptorImageInfo  ii[RnVs2::MaxT + 2] {};
			uint32_t               nw = 0;
			ws[nw]             = w;
			ws[nw].dstBinding  = 3;
			ws[nw].pBufferInfo = &ubi;
			++nw;
			for (uint32_t t = 0; t < vd.nt; ++t) {
				if (v2_tex[2 * t] == enl[k].v2_vista[t] && v2_tex[2 * t + 1] == enl[k].v2_mu[t]) continue;
				v2_tex[2 * t] = enl[k].v2_vista[t], v2_tex[2 * t + 1] = enl[k].v2_mu[t];
				ii[t].sampler      = reinterpret_cast<VkSampler>(enl[k].v2_mu[t]);
				ii[t].imageView    = reinterpret_cast<VkImageView>(enl[k].v2_vista[t]);
				ii[t].imageLayout  = VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL;
				ws[nw]             = w;
				ws[nw].dstBinding  = 5u + t;
				ws[nw].descriptorType = VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER;
				ws[nw].pBufferInfo = nullptr;
				ws[nw].pImageInfo  = &ii[t];
				++nw;
			}
			if (dr.frag != 0 && (tex_puestas[0] != enl[k].vista_n || tex_puestas[1] != enl[k].mu_n || tex_puestas[2] != enl[k].vista_a ||
			                     tex_puestas[3] != enl[k].mu_a)) {
				tex_puestas[0] = enl[k].vista_n, tex_puestas[1] = enl[k].mu_n, tex_puestas[2] = enl[k].vista_a, tex_puestas[3] = enl[k].mu_a;
				for (uint32_t j = 0; j < 2; ++j) {
					VkDescriptorImageInfo& q = ii[RnVs2::MaxT + j];
					q.sampler                = reinterpret_cast<VkSampler>(j == 0 ? enl[k].mu_n : enl[k].mu_a);
					q.imageView              = reinterpret_cast<VkImageView>(j == 0 ? enl[k].vista_n : enl[k].vista_a);
					q.imageLayout            = VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL;
					ws[nw]                   = w;
					ws[nw].dstBinding        = 1u + j;
					ws[nw].descriptorType    = VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER;
					ws[nw].pBufferInfo       = nullptr;
					ws[nw].pImageInfo        = &q;
					++nw;
				}
			}
			D.vkCmdPushDescriptorSetKHR(cb, VK_PIPELINE_BIND_POINT_GRAPHICS, vs2_lay, 0, nw, ws);
			float pc[28];
			std::memcpy(pc, dr.push, sizeof(dr.push));
			std::memcpy(pc + 16, dr.fp, sizeof(dr.fp));
			D.vkCmdPushConstants(cb, vs2_lay, VK_SHADER_STAGE_VERTEX_BIT | VK_SHADER_STAGE_FRAGMENT_BIT, 0, sizeof(pc), pc);
			if (dr.frag != 0) ++con_ps;
			++hechos_vs2;
		} else {
		const uint32_t quiero = dr.frag != 0 ? 2u : dr.vs;
		if (quiero != ligado) {
			// (0 y 1 comparten layout; 2 tiene el suyo: al cambiar de layout se vuelve a empujar el descriptor de la camara)
			// (sombras16: viniendo del VS2 -ligado 3-, otro layout siempre)
			const bool otro_layout = (quiero == 2u) != (ligado == 2u) || ligado == 3u;
			ligado = quiero;
			D.vkCmdBindPipeline(cb, VK_PIPELINE_BIND_POINT_GRAPHICS, ligado == 2u ? pipe_f : ligado == 1u ? pipe_i : pipe);
			if (otro_layout) {
				if (ligado != 2u) D.vkCmdPushDescriptorSetKHR(cb, VK_PIPELINE_BIND_POINT_GRAPHICS, layout, 0, 1, &w);
				for (auto& t: tex_puestas) t = ~0ull;
			}
		}
		if (ligado == 2u) {
			if (tex_puestas[0] != enl[k].vista_n || tex_puestas[1] != enl[k].mu_n || tex_puestas[2] != enl[k].vista_a ||
			    tex_puestas[3] != enl[k].mu_a) {
				VkDescriptorImageInfo ii[2] {};
				ii[0].sampler     = reinterpret_cast<VkSampler>(enl[k].mu_n);
				ii[0].imageView   = reinterpret_cast<VkImageView>(enl[k].vista_n);
				ii[0].imageLayout = VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL;
				ii[1].sampler     = reinterpret_cast<VkSampler>(enl[k].mu_a);
				ii[1].imageView   = reinterpret_cast<VkImageView>(enl[k].vista_a);
				ii[1].imageLayout = VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL;
				VkWriteDescriptorSet ws[3] {w, w, w};
				for (uint32_t j = 1; j < 3; ++j) {
					ws[j].dstBinding     = j;
					ws[j].descriptorType = VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER;
					ws[j].pBufferInfo    = nullptr;
					ws[j].pImageInfo     = &ii[j - 1];
				}
				D.vkCmdPushDescriptorSetKHR(cb, VK_PIPELINE_BIND_POINT_GRAPHICS, lay_f, 0, 3, ws);
				tex_puestas[0] = enl[k].vista_n, tex_puestas[1] = enl[k].mu_n;
				tex_puestas[2] = enl[k].vista_a, tex_puestas[3] = enl[k].mu_a;
			}
			const VkBuffer     vbs[2] {enl[k].vb, enl[k].uvb};
			const VkDeviceSize vos[2] {enl[k].vo, enl[k].uvo};
			const VkDeviceSize vsz[2] {enl[k].vsz, VK_WHOLE_SIZE};
			if (D.vkCmdBindVertexBuffers2 != nullptr) D.vkCmdBindVertexBuffers2(cb, 0, 2, vbs, vos, vsz, nullptr);
			else D.vkCmdBindVertexBuffers(cb, 0, 2, vbs, vos);
			float pc[28];
			std::memcpy(pc, dr.push, sizeof(dr.push));
			std::memcpy(pc + 16, dr.fp, sizeof(dr.fp));
			D.vkCmdPushConstants(cb, lay_f, VK_SHADER_STAGE_VERTEX_BIT | VK_SHADER_STAGE_FRAGMENT_BIT, 0, sizeof(pc), pc);
			++con_ps;
		} else {
			if (D.vkCmdBindVertexBuffers2 != nullptr) D.vkCmdBindVertexBuffers2(cb, 0, 1, &enl[k].vb, &enl[k].vo, &enl[k].vsz, nullptr);
			else D.vkCmdBindVertexBuffers(cb, 0, 1, &enl[k].vb, &enl[k].vo);
			D.vkCmdPushConstants(cb, layout, VK_SHADER_STAGE_VERTEX_BIT, 0, sizeof(dr.push), dr.push);
		}
		} // (sombras16: fin del camino de siempre; el VS2 va arriba)
		if ((dr.ras_ok & 1u) == 0) Suma(c, CRasSinModo);
		if ((dr.ras_ok & 2u) == 0) Suma(c, CRasSinSesgo);
		if (const Ras x = ras_de(dr); !(x == ras_ahora)) {
			if (x.cull != ras_ahora.cull) D.vkCmdSetCullMode(cb, x.cull);
			if (x.face != ras_ahora.face) D.vkCmdSetFrontFace(cb, static_cast<VkFrontFace>(x.face));
			if (x.be != ras_ahora.be) D.vkCmdSetDepthBiasEnable(cb, x.be);
			if (x.be != 0 && (x.bc != ras_ahora.bc || x.bcl != ras_ahora.bcl || x.bs != ras_ahora.bs)) D.vkCmdSetDepthBias(cb, x.bc, x.bcl, x.bs);
			ras_ahora = x;
			Suma(c, CRasPorDraw);
		}
		D.vkCmdBindIndexBuffer(cb, enl[k].ib, enl[k].io, dr.index32 != 0 ? VK_INDEX_TYPE_UINT32 : VK_INDEX_TYPE_UINT16);
		if (dr.ind != 0) {
			// (12-08 sombras-ind) cuenta, instancias (0/1 del cull), primer indice, vertice base y primera instancia: los de la
			// GPU, copiados al anillo antes de ejecutar la lista. Las filas (empuje) son las de la primera instancia.
			D.vkCmdDrawIndexedIndirect(cb, Mallas::g_buf != VK_NULL_HANDLE ? Mallas::g_buf : reinterpret_cast<VkBuffer>(g_vk.mallas_buf.load(std::memory_order_acquire)),
			                           args_off[k], 1, 20);
			Suma(c, CIndGrabados);
		} else {
			D.vkCmdDrawIndexed(cb, dr.icount, 1, enl[k].first, enl[k].voff, 0);
		}
		++hechos;
	}

	Suma(c, CFrag, con_ps);
	Suma(c, CVs2Grabados, hechos_vs2);
	D.vkCmdEndRendering(cb);
	parte(CNsGrabar);
	RnEnvio::Cerrar(lr);
	Suma(c, CDraws, hechos);
	hechos_tot += hechos;
	for (const int32_t ra: rangos_run) rf_run.push_back(copias_args[size_t(ra)]);
	if (sustituir) {
		const uint32_t* ini = tramos ? e.dibujos[k0].paquete : e.inicio;
		const uint32_t* ul  = e.dibujos[k1 - 1u].paquete;
		const uint32_t* fin = tramos ? ul + (((ul[0] >> 16u) & 0x3fffu) + 2u) : cmd_fin;
		const auto      dw  = static_cast<uint32_t>(fin - ini);
		guardar_base(ini, k0, k1, nr == 0);
		if (!Registrar(ini, c, TSustituir, hechos, tex_run, hechos_vs2, e.ep, e.cam, static_cast<uint8_t*>(cam.cpu))) {
			if (nr == 0) return descartar(CSinLista);
			RnEnvio::Descartar(lr);
			Suma(c, CDescartadas);
			continue;
		}
		if (MallasGpuRefresco() || !rf_run.empty()) RfGuardar(ini, std::move(rf_run));
		if (!RnEnvio::AsociarTramo(lr, ini, dw)) {
			Suma(c, CDescartadas);
			continue;
		}
		Suma(c, CSustituibles);
		Suma(c, CDrawsSus, hechos); // (los draws del tramo: la lista los hace, el traductor los salta)
		Suma(c, CVs2Sus, hechos_vs2);
		Suma(c, CTramos);
	} else {
		guardar_base(cmd_fin, k0, k1, false);
		if (!Registrar(cmd_fin, c, TFin, hechos, tex_run, hechos_vs2, e.ep, e.cam, static_cast<uint8_t*>(cam.cpu))) return descartar(CSinLista);
		// (12-08c: tope de control; sombras16: las de control del VS2 con la cascada ya validada no cuentan)
		if (Modo() == 2 && !VerificarOn() && !e.vs2_control && !e.ctl_esp && !e.ev_control && !e.ctl_bloq) g_verif_listas[c].fetch_add(1, std::memory_order_relaxed);
		if (MallasGpuRefresco() || !rf_run.empty()) RfGuardar(cmd_fin, std::move(rf_run));
		if (!RnEnvio::AsociarPunto(lr, cmd_fin)) return Suma(c, CDescartadas);
	}
	}
	Suma(c, COmitidos, e.omitidos + (e.dibujos.size() - hechos_tot));
	Suma(c, CGrabadas);
}

// ======================================================================================================================
// (sombras-puras =2, KYTY_SOMBRAS_PURAS=2) Draws de las listas 0/1/3 de cada cascada que el JUEGO NO EMITE: el gancho de
// 0xab57d0 (rn-sombras-puras.cpp) pregunta aqui cuales se dibujan nativas, escribe una marca NOP en la DCB en su sitio y
// estos draws entran en la captura de la cascada como un tramo que sustituye a la marca (OnClose los graba con el mismo
// codigo, pipelines, mallas y rasterizado que el hibrido). Lo que falte (sin plantilla, sin malla lista, VS2, PS que
// descarta, indirectos) lo emite el juego en su sitio y de ahi se aprende (PurasAprender).
//
// PLANTILLA por draw estable (malla, submalla, banderas, material, cascada, lista): lo que el hibrido describio del PM4 de
// ese draw (V#, IB, inicio/cuenta, VS, rasterizado, registros) + donde estan sus datos por instancia RELATIVOS a la tabla R
// del juego: filas = rc[0x1f] + obj_off (rc[0x1f] = [inst[5]+8], Ghidra 0xabc100 -> 0xa2c160), t3 = rc[0x1f] + t3_off,
// camara = rc[0x17] + cam_off. Se usa cuando 3 emisiones seguidas del juego dieron lo mismo (si no, el juego la sigue
// emitiendo: nunca hueco). Las filas se leen de la memoria del juego en el momento (la de este fotograma).
// ======================================================================================================================
namespace {
struct Plantilla {
	Dibujo   d {};
	int64_t  obj_off = 0, t3_off = 0, cam_off = 0, dst_off = 0;
	uint32_t ok = 0;
};
std::mutex                              g_pl_mx;
std::unordered_map<uint64_t, Plantilla> g_pl;
std::atomic<uint64_t>                   g_pl_aprendidas {0}, g_pl_cambios {0}, g_pl_rechazos[6] {}; // (vs2, frag, ind, sin filas, sin r1f, cuaternion)
std::atomic<uint64_t>                   g_pu_nat[4] {}, g_pu_juego[4] {}, g_pu_hueco[4] {}, g_pu_sinpl[4] {}, g_pu_sinmalla[4] {},
    g_pu_otra_cam[4] {}, g_pu_no_sus[4] {}, g_pu_lectura[4] {}, g_pu_marcas[4] {};
std::atomic<uint32_t>                   g_pu_cmp {0}; // (KYTY_SOMBRAS_PURAS_COMPARA: lineas volcadas)

struct Rango {
	const void*     cb = nullptr;
	const uint32_t* lo = nullptr;
	const uint32_t* hi = nullptr;
	PurasEnt        e {};
};
constexpr uint32_t        kRangos = 256;
thread_local Rango        t_rangos[kRangos];
thread_local uint32_t     t_rango_n = 0;

[[nodiscard]] bool CompararOn() {
	static const bool on = [] { const char* v = std::getenv("KYTY_SOMBRAS_PURAS_COMPARA"); return v != nullptr && v[0] == '1'; }();
	return on;
}
[[nodiscard]] bool PurasModo2() {
	static const bool on = [] { const char* v = std::getenv("KYTY_SOMBRAS_PURAS"); return v != nullptr && v[0] == '2'; }();
	return on;
}
[[nodiscard]] bool IgualPlantilla(const Plantilla& a, const Plantilla& b) {
	const Dibujo &x = a.d, &y = b.d;
	return x.vbase == y.vbase && x.ibase == y.ibase && x.vbytes == y.vbytes && x.icount == y.icount && x.istart == y.istart &&
	       x.index32 == y.index32 && x.vs == y.vs && x.ras_ok == y.ras_ok && x.ras_modo == y.ras_modo && x.ras_pof_mask == y.ras_pof_mask &&
	       std::memcmp(x.ras_pof, y.ras_pof, sizeof(x.ras_pof)) == 0 && std::memcmp(x.snap, y.snap, 4 * sizeof(x.snap[0])) == 0 &&
	       a.obj_off == b.obj_off && a.t3_off == b.t3_off && a.cam_off == b.cam_off && a.dst_off == b.dst_off;
}
} // namespace

void PurasRango(const void* cb, const uint32_t* lo, const uint32_t* hi, const PurasEnt& e) {
	if (lo == nullptr || hi <= lo) return;
	Rango& r = t_rangos[t_rango_n++ % kRangos];
	r.cb = cb, r.lo = lo, r.hi = hi, r.e = e;
}

void PurasHueco(uint32_t c, uint64_t n) {
	if (c < 4) g_pu_hueco[c].fetch_add(n, std::memory_order_relaxed);
}

// (OnDraw, hilo que escribe la DCB) Un draw descrito del PM4: si cae en el rango de una entrada que el juego acaba de
// emitir, se compara/guarda su plantilla. Sin modo 2 no hace nada (ni busca).
void PurasAprender(Estado& e, const Dibujo& d, const RenderNativo::Rec& r) {
	if (!PurasModo2() || t_rango_n == 0) return;
	const Rango* hit = nullptr;
	const uint32_t n = std::min(t_rango_n, kRangos);
	for (uint32_t k = 0; k < n; ++k) {
		const Rango& x = t_rangos[(t_rango_n - 1u - k) % kRangos];
		if (d.paquete >= x.lo && d.paquete < x.hi) {
			hit = &x;
			break;
		}
	}
	if (hit == nullptr || hit->e.cascada != e.cascada) return;
	const PurasEnt& en = hit->e;
	if (CompararOn() && g_pu_cmp.fetch_add(1, std::memory_order_relaxed) < 64u) {
		// (desarrollo) lo que el gancho lee del juego frente a lo que el hibrido saco del PM4 del mismo draw
		std::printf("[sombras-puras-cmp] c%u l%u | juego: inst %llx malla %llx sub %u flags %x mat %llx r1f %llx r17 %llx | PM4: vs %u "
		            "V# %llx (%u B) IB %llx inicio %u cuenta %u i32 %u filas %llx t3 %llx camara %llx->%llx frag %u ind %u vs2 %d | "
		            "filas-r1f %lld camara-r17 %lld\n",
		            en.cascada, en.lista, (unsigned long long)en.inst, (unsigned long long)en.mesh, en.sub, en.flags,
		            (unsigned long long)en.mat, (unsigned long long)en.r1f, (unsigned long long)en.r17, d.vs, (unsigned long long)d.vbase,
		            d.vbytes, (unsigned long long)d.ibase, d.istart, d.icount, d.index32, (unsigned long long)d.obj_addr,
		            (unsigned long long)d.t3_addr, (unsigned long long)d.cam_src, (unsigned long long)d.cam_dst, d.frag, d.ind, d.vs2,
		            (long long)(d.obj_addr - en.r1f), (long long)(d.cam_src - en.r17));
		std::fflush(stdout);
	}
	int mot = -1;
	if (d.vs2 >= 0 || r.vs2 != 0) mot = 0;
	else if (d.frag != 0) mot = 1;
	else if (d.ind != 0) mot = 2;
	else if (d.obj_addr == 0) mot = d.push[12] != 0.0f ? 5 : 3;
	else if (en.r1f == 0 || en.r17 == 0) mot = 4;
	else if (d.vs == 0 && d.t3_addr == 0) mot = 3;
	if (mot >= 0) return (void)g_pl_rechazos[mot].fetch_add(1, std::memory_order_relaxed);
	Plantilla p {};
	p.d          = d;
	p.d.paquete  = nullptr;
	p.d.puras    = 0;
	p.d.corta    = 0;
	p.d.pegado   = 0;
	for (auto& x: p.d.ras_src) x = nullptr;
	p.obj_off = static_cast<int64_t>(d.obj_addr - en.r1f);
	p.t3_off  = d.vs == 0 ? static_cast<int64_t>(d.t3_addr - en.r1f) : 0;
	p.cam_off = static_cast<int64_t>(d.cam_src - en.r17);
	p.dst_off = static_cast<int64_t>(d.cam_dst - en.r17);
	const uint64_t clave = PurasClave(en);
	std::lock_guard lk(g_pl_mx);
	auto [it, nueva] = g_pl.try_emplace(clave, p);
	if (nueva) {
		it->second.ok = 1;
		g_pl_aprendidas.fetch_add(1, std::memory_order_relaxed);
	} else if (IgualPlantilla(it->second, p)) {
		if (it->second.ok < 1000000u) ++it->second.ok;
	} else {
		p.ok       = 1;
		it->second = p;
		g_pl_cambios.fetch_add(1, std::memory_order_relaxed);
	}
}

uint32_t PurasInyectar(void* cb, uint32_t c, const PurasEnt* ents, uint32_t n, bool* nativa) {
	for (uint32_t i = 0; i < n; ++i) nativa[i] = false;
	if (c >= 4 || n == 0 || cb == nullptr || !PurasModo2() || Modo() != 2 || !Activo()) return 0;
	RenderNativo::Cap* cp = RenderNativo::Find(cb);
	if (cp == nullptr || !cp->sombras) return g_pu_no_sus[c].fetch_add(n, std::memory_order_relaxed), 0u;
	const auto cap = static_cast<uint32_t>(cp - RenderNativo::g_caps);
	Estado&    e   = g_est[cap];
	// Solo en una instancia que el hibrido va a SUSTITUIR por tramos (las de control las dibuja el juego entero: nada que
	// comparar se pierde) y con todo lo que OnClose necesita ya puesto: si no, el juego las emite.
	Dyn dy {};
	if (!e.activo || !e.sustituir || !TramosOn() || e.cascada != c || e.corte != nullptr || e.lista == nullptr ||
	    Vac::g_pedido.load(std::memory_order_acquire) != 0 || g_emu_view[c].load(std::memory_order_acquire) == 0 ||
	    g_vk.pipeline.load(std::memory_order_acquire) == 0 || g_vk.layout.load(std::memory_order_acquire) == 0 || !LeerDyn(c, dy))
		return g_pu_no_sus[c].fetch_add(n, std::memory_order_relaxed), 0u;
	const bool hay_inst = g_vk.pipeline_inst.load(std::memory_order_acquire) != 0;
	thread_local std::vector<Dibujo> nuevos;
	nuevos.clear();
	uint64_t cam = 0, dst = 0;
	for (uint32_t i = 0; i < n; ++i) {
		const PurasEnt& en = ents[i];
		if (en.inst == 0 || en.mesh == 0) { // (lectura mala o malla no residente: el juego)
			g_pu_sinpl[c].fetch_add(1, std::memory_order_relaxed);
			continue;
		}
		Plantilla       p {};
		{
			std::lock_guard lk(g_pl_mx);
			const auto      it = g_pl.find(PurasClave(en));
			if (it == g_pl.end() || it->second.ok < 3u) {
				g_pu_sinpl[c].fetch_add(1, std::memory_order_relaxed);
				continue;
			}
			p = it->second;
		}
		if (p.d.vs == 1 && !hay_inst) {
			g_pu_sinpl[c].fetch_add(1, std::memory_order_relaxed);
			continue;
		}
		const uint64_t mi_cam = en.r17 + static_cast<uint64_t>(p.cam_off);
		const uint64_t ref    = cam != 0 ? cam : e.cam;
		if (ref != 0 && mi_cam != ref) { // (otra camara en la misma instancia: OnClose no la mezcla)
			g_pu_otra_cam[c].fetch_add(1, std::memory_order_relaxed);
			continue;
		}
		Dibujo d   = p.d;
		d.obj_addr = en.r1f + static_cast<uint64_t>(p.obj_off);
		if (!RenderNativo::Lee(d.obj_addr, d.push, 12 * sizeof(float))) {
			g_pu_lectura[c].fetch_add(1, std::memory_order_relaxed);
			continue;
		}
		if (d.vs == 0) {
			d.t3_addr = en.r1f + static_cast<uint64_t>(p.t3_off);
			if (!RenderNativo::Lee(d.t3_addr, d.push + 12, 4 * sizeof(float))) {
				g_pu_lectura[c].fetch_add(1, std::memory_order_relaxed);
				continue;
			}
		}
		// La malla tiene que estar lista YA (MALLA-NATIVA o la cache de rn-sombras): si no, la emite el juego.
		bool lista = false;
		{
			const uint32_t isz = d.index32 != 0 ? 4u : 2u;
			uint64_t       vlo = 0, ilo = 0;
			void*          vg  = MallaNativa::LeerListo(d.vbase, d.vbytes, &vlo);
			void*          ig  = MallaNativa::LeerListo(d.ibase, (uint64_t {d.istart} + d.icount) * isz, &ilo);
			lista              = vg != nullptr && ig != nullptr && (d.vbase - vlo) % 4u == 0 && (d.ibase - ilo) % isz == 0;
			if (vg != nullptr) MallaNativa::Soltar(vg);
			if (ig != nullptr) MallaNativa::Soltar(ig);
			if (!lista) {
				Mallas::Clave k {};
				k.vbase = d.vbase, k.ibase = d.ibase, k.istart = d.istart, k.icount = d.icount, k.index32 = d.index32, k.vbytes = d.vbytes;
				bool pedida = false;
				uint32_t gen = 0;
				const Mallas::Entrada* m = Mallas::Buscar(k, pedida, &gen, nullptr, Acepta4());
				lista = m != nullptr && m->estado.load(std::memory_order_acquire) == 2u;
			}
		}
		if (!lista) {
			g_pu_sinmalla[c].fetch_add(1, std::memory_order_relaxed);
			continue;
		}
		cam = mi_cam;
		dst = en.r17 + static_cast<uint64_t>(p.dst_off);
		d.cam_src = mi_cam, d.cam_dst = dst;
		d.puras   = 1;
		d.vs2     = -1;
		nuevos.push_back(d);
		nativa[i] = true;
	}
	if (nuevos.empty()) return 0;
	// Lo anterior de la DCB a la captura (orden de e.dibujos = orden de los paquetes), luego la marca en su sitio.
	const uint32_t* cursor = reinterpret_cast<uint32_t* const*>(cb)[2]; // (CommandBuffer::cursor_up)
	RenderNativo::ScanTo(*cp, cursor);
	static std::atomic<uint32_t> seq {0};
	const uint32_t cuerpo[5] = {0x52555053u /* "SPUR" */, c, static_cast<uint32_t>(nuevos.size()), seq.fetch_add(1, std::memory_order_relaxed), 0u};
	const uint32_t* marca = Libs::Graphics::Gen5::SombrasPurasMarca(cb, cuerpo, 6);
	if (marca == nullptr || !e.activo || e.corte != nullptr) {
		for (uint32_t i = 0; i < n; ++i) nativa[i] = false;
		g_pu_no_sus[c].fetch_add(n, std::memory_order_relaxed);
		return 0;
	}
	if (e.cam == 0) e.cam = cam, e.cam_dst = dst;
	for (size_t k = 0; k < nuevos.size(); ++k) {
		nuevos[k].paquete = marca;
		nuevos[k].corta   = k == 0 ? 1u : 0u;
		e.dibujos.push_back(nuevos[k]);
	}
	if (e.primero == nullptr) e.primero = marca, e.inicio = marca;
	e.tras_ultimo = marca + 6;
	e.hueco       = true; // (lo siguiente del PM4 abre otro tramo)
	e.prev_ind    = nullptr;
	e.puras += static_cast<uint32_t>(nuevos.size());
	g_pu_marcas[c].fetch_add(1, std::memory_order_relaxed);
	g_pu_nat[c].fetch_add(nuevos.size(), std::memory_order_relaxed);
	g_pu_juego[c].fetch_add(n - nuevos.size(), std::memory_order_relaxed);
	return static_cast<uint32_t>(nuevos.size());
}

void PurasInforme() {
	const auto w = [](uint64_t x) { return static_cast<unsigned long long>(x); };
	size_t np = 0, nu = 0;
	{
		std::lock_guard lk(g_pl_mx);
		np = g_pl.size();
		for (const auto& [k, p]: g_pl) nu += p.ok >= 3u ? 1u : 0u;
	}
	std::printf("[sombras-puras-2] plantillas %zu (usables %zu), aprendidas %llu, cambiadas %llu | no aprendibles (las emite siempre el juego): "
	            "VS2 %llu, PS que descarta %llu, indirecto %llu, sin filas %llu, sin R %llu, cuaternion %llu\n",
	            np, nu, w(g_pl_aprendidas.load()), w(g_pl_cambios.load()), w(g_pl_rechazos[0].load()), w(g_pl_rechazos[1].load()),
	            w(g_pl_rechazos[2].load()), w(g_pl_rechazos[3].load()), w(g_pl_rechazos[4].load()), w(g_pl_rechazos[5].load()));
	for (uint32_t c = 0; c < 4; ++c)
		std::printf("[sombras-puras-2] cascada %u: draws NATIVOS (el juego no los emite) %llu en %llu marcas | al juego %llu (sin plantilla %llu, "
		            "sin malla lista %llu, otra camara %llu, lectura %llu, instancia no sustituible %llu) | HUECOS (nativos no dibujados) %llu\n",
		            c, w(g_pu_nat[c].load()), w(g_pu_marcas[c].load()), w(g_pu_juego[c].load() + g_pu_no_sus[c].load()), w(g_pu_sinpl[c].load()),
		            w(g_pu_sinmalla[c].load()), w(g_pu_otra_cam[c].load()), w(g_pu_lectura[c].load()), w(g_pu_no_sus[c].load()),
		            w(g_pu_hueco[c].load()));
	std::fflush(stdout);
}

} // namespace RnSombras
