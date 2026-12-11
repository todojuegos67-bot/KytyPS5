#pragma once
// (cull-nativo, 12-03) KYTY_CULL_NATIVO_VERIFICAR=1 (APAGADO por defecto; solo mide, no cambia nada de lo que se dibuja).
// Primer paso para sacar de la GPU el cull del XPR (la causa n.o 1 de tirones del hilo del juego: "bits 0xa1f290", 45-57
// tirones por partida y 218 en la pelea del Penetrador): el mismo calculo hecho en la CPU, de forma nativa, al traducir
// el dispatch, y comparado bit a bit con lo que la GPU escribio cuando el juego lo lee.
//
// GHIDRA (projelf_par1) + ISA (E:\dsdump\cs_f133d4a008c3259d.rdna2):
//   - 0xa1f930 (por objeto XPR, desde 0xa0b020 <- job 0xa0a980 "XPRPreRender"): 4 buffers de bits de
//     ceil(trozos/32) u32 del arena 0x2f64408 (V# 0x909460 flags 0x805), un CB de 0x160 bytes (arena 0x2f643f0):
//       +0 trozos (malla+100), +4 mascara de pase (0x1e | (vista+0x24 != 0) << 5), +8 n.o de planos (param_4),
//       +12 vista (0..4), +16.. planos (16 B cada uno, signo invertido con 0x237e7ec), +272/+276 ancho/alto de la HiZ
//       (0x900e10/0x900e20 de param_2[7]+0xe8), +280 modo (iStack_320: (vista+0xce3)*4+2 en juego normal), +288 matriz
//       4x4 (filas X,Y,Z,W ya en UV de la HiZ); entradas: malla+0x48 (LOD por instancia, 2 floats), +0x70 (trozo, 64 B:
//       caja orientada 3x4 en +0/+16/+32, instancia/LOD en +48, mascaras en +56/+60), la tabla global
//       (0x2f0a5f8+0x578)+0xa0 (instancia: valor por vista en +vista*4, fundido en +24) y la HiZ (T# param_2[7]+0xe8
//       +0xbc). Dispatch (ceil(trozos/32), 1, 1) de 32 hilos; los punteros quedan en param_2[0xb] + objeto*0x2d0 + 0..0x18.
//   - El shader (pc 0x0..0x97c): trozo vivo si i < trozos, (+56 & cb4), (+60 & cb280), LOD (fundido < 1 y lod_prev ==
//     lod_trozo, o lod_act == lod_trozo); segmento de la caja recortado contra los planos (|n.c1| + |n.c2|); valor de la
//     instancia en la vista > 0.01; 8 esquinas proyectadas: si alguna con W < 0 -> visible sin HiZ; si no, HiZ (4 muestras
//     del mip ceil(log2(max lado en texeles))) y visible si z max > min de la HiZ. Salidas (una palabra por grupo, bit =
//     carril): 0 = visible, 1 = visible y valor > 0.99 y sin fundido, 2 = visible y ((valor <= 0.99 y sin fundido) o
//     (fundido y lod_prev != lod)), 3 = visible y fundido y lod_prev == lod.
//   - Lectores: 0xa1f290 -> 0xad8bc0 (un draw indirecto por bit, args fijos del trozo) y 0xad92f0 (dos mascaras: draw
//     por bit de A y B con indice = rango en A: AHI una mascara distinta de la de la GPU descuadraria los args).
//
// Lo que hace (solo con KYTY_CULL_NATIVO_VERIFICAR=1):
//   - al traducir cada dispatch del shader del cull (aprendido por su hash f133d4a008c3259d), lee de la memoria del juego
//     la tabla, el CB, los trozos, el LOD y las instancias SOLO si la GPU no los escribio (TryReadGpuCleanBackingToHost:
//     sin esperar a nada) y calcula en la CPU las 4 mascaras tal cual el shader, SIN la prueba de HiZ (la HiZ es un
//     resultado de la GPU): donde el shader haria la HiZ, la CPU da "visible";
//   - cuando el juego lee los bits (0xa1f290, tras el asentado), compara los de la GPU con los de la CPU:
//       iguales / sobran por HiZ (CPU 1, GPU 0, con HiZ: lo que quita la oclusion) / sobran otros (CPU 1, GPU 0, sin HiZ:
//       error de la replica) / FALTAN (GPU 1, CPU 0: error de la replica; agujeros si se usara).
//   - Linea "[cull-nativo]" cada 5 s: dispatches calculados y rechazados (por que entrada era de la GPU), tiempo de CPU
//     por dispatch y por fotograma, y la comparacion por salida. Es la medida que decide si el cull puede ir nativo
//     (FALTAN = 0, entradas de CPU, coste de los bits de mas).
#include <algorithm>
#include <array>
#include <atomic>
#include <bit>
#include <chrono>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <functional>
#include <memory>
#include <condition_variable>
#include <deque>
#include <set>
#include <mutex>
#include <shared_mutex>
#include <thread>
#include <string>
#include <unordered_map>
#include <vector>
#include <immintrin.h>
#if defined(_MSC_VER)
#include <intrin.h>
#else
#include <cpuid.h>
#endif

#include "local/ab-interruptores.h"
#include "local/local-platform.h" // (paso 2d: hilos de fondo)
#include "local/sim-cpus.h"       // (12-08 cull-rapido: hilos del grupo segun los hilos simulados)
#include "local/scene-tags.h"     // (12-08 cull6: nombre del mapa en [cull-mixto], reinicio en cada mundo)

#if defined(_WIN32)
// (cull14) Prioridad del hilo del grupo que calcula un cull PRINCIPAL (normal) o solo cascadas (minima).
extern "C" __declspec(dllimport) void* __stdcall GetCurrentThread();
extern "C" __declspec(dllimport) int __stdcall SetThreadPriority(void*, int);
#endif

namespace CullNativo {

constexpr uint64_t HashCull = 0xf133d4a008c3259dull; // 01.007.000 (E:\dsdump)

// (12-04) Encendido por defecto (prueba 566cbaa: 17 ciclos A/B, nunca APAGADO, vigia 0, -0,16 ms media / -0,69 p99):
// modo nativo + HiZ + HiZ en CPU + LOD unico, con la verificacion barata (1 de 64 DCB) y el vigia. KYTY_CULL_NATIVO=0 lo
// apaga. Si KYTY_CONVAR_AB nombra alguno de sus interruptores, manda el A/B (apagado en las ventanas que no lo ponen).
[[nodiscard]] inline bool AbLosNombra() noexcept {
	static const bool r = [] {
		const char* ab = std::getenv("KYTY_CONVAR_AB");
		if (ab == nullptr) return false;
		for (const char* n: {"KYTY_CULL_NATIVO_AB", "KYTY_CULL_NATIVO_HIZ_AB", "KYTY_CULL_HIZ_CPU", "KYTY_CULL_NATIVO_LOD_AB"})
			if (std::strstr(ab, n) != nullptr) return true;
		return false;
	}();
	return r;
}
inline bool g_solo_cascadas = false; // (12-10 cascadas) lo fija Defecto()
[[nodiscard]] inline bool Defecto() noexcept {
	static const bool r = [] {
		if (AbLosNombra()) return false;
		const char* v = std::getenv("KYTY_CULL_NATIVO");
		// (12-08) KYTY_CULL_CPU=1 es el mismo interruptor (cull del XPRPreRender en la CPU, bits escritos en la memoria del
		// juego); KYTY_CULL_CPU=2 = solo verificacion (ver Verificar()).
		if (v == nullptr) { const char* c = std::getenv("KYTY_CULL_CPU"); if (c != nullptr && c[0] == '1') v = c; }
		// (08/12 c) Crash con KYTY_CULL_CPU=1 (log 032537-732, 85be51b): AV leyendo 0x1c8 (puntero nulo + campo 0x1c8) con
		// pc 0x7ffd47309248 FUERA del exe (DLL del sistema/driver; marcos del emulador 0x14168056a / 0x14146ce8b) y con la
		// RAM del sistema casi agotada (1417 MiB libres, commit del proceso 82 GB). runtimeLinker.cpp:1076 es solo el
		// manejador generico de excepciones, no la causa. Sin PDB no se puede atar a una linea: sigue APAGADO.
		// (04/12 08:38) APAGADO por defecto: se colgo tras volver de Boss Rush (log 20261204-082154-306) y otra vez
		// con 1eafede75. Solo con KYTY_CULL_NATIVO=1 o en A/B.
		// (12-10 cascadas) ENCENDIDO por defecto en modo SOLO CASCADAS (0xa20750, CS 8a7314e3c98ff22e: frustum por planos,
		// sin imagenes, exacto en CPU): el cull de camara 0xa1f930 (HiZ) y el LOD 0xa1f600 siguen en la GPU. El AV 0x1c8 de
		// 032537-732 era el de las sombras nativas (vista muerta en vkCmdPushDescriptorSetKHR, pc del driver; arreglado en
		// b9acc5fb1) y el cuelgue tras el Boss Rush lo daba ReiniciarMundo (LOD de la cola borrados sin contar como hechos:
		// cada cull nativo esperaba 20 ms y la etiqueta 100 ms para siempre). KYTY_CULL_NATIVO=0 lo apaga; =1 modo completo;
		// KYTY_CULL_CPU=2 / KYTY_CULL_NATIVO_VERIFICAR=1 = diagnostico (todo a la GPU, CPU vs GPU bit a bit).
		const char* ve = std::getenv("KYTY_CULL_NATIVO_VERIFICAR");
		const char* cc = std::getenv("KYTY_CULL_CPU");
		const bool  diag = (ve != nullptr && ve[0] == '1') || (cc != nullptr && cc[0] == '2');
		const bool  on = v != nullptr && v[0] == '1'; // (12-11) APAGADO por defecto: las cascadas nativas dejaban la etiqueta del render sin escribir 100 ms (picos de ~115 ms, log 20261211-092519)
		g_solo_cascadas = on && v == nullptr;
		std::printf(!on ? "[cull-nativo] apagado (KYTY_CULL_NATIVO=0 o diagnostico)\n"
		            : g_solo_cascadas ? "[cull-nativo] encendido por defecto: SOLO CASCADAS de sombra (0xa20750) en la CPU; cull de camara "
		                                "0xa1f930 y LOD en la GPU (KYTY_CULL_NATIVO=0 lo apaga, =1 modo completo)\n"
		                              : "[cull-nativo] encendido (KYTY_CULL_NATIVO=1, modo completo)\n");
		std::fflush(stdout);
		return on;
	}();
	return r;
}
// (12-10 cascadas) Modo por defecto: solo las cascadas nativas (sin cull principal ni LOD unico de la CPU).
[[nodiscard]] inline bool SoloCascadas() noexcept { return Defecto() && g_solo_cascadas; }
// Cull principal 0xa1f930 nativo: no en SOLO CASCADAS; KYTY_CULL_NATIVO_PRINCIPAL=0/1 manda.
[[nodiscard]] inline bool PrincipalNativo() noexcept {
	static const bool r = [] {
		const char* e = std::getenv("KYTY_CULL_NATIVO_PRINCIPAL");
		return e != nullptr ? e[0] != '0' : !SoloCascadas();
	}();
	return r;
}
// Interruptor del A/B o, sin A/B de estos interruptores, el valor por defecto.
[[nodiscard]] inline bool Interruptor(std::atomic<int>*& slot, const char* name) noexcept {
	return AbLosNombra() ? AbInterruptores::Cached(slot, name) != 0 : Defecto();
}

[[nodiscard]] inline bool Verificar() noexcept {
	static const bool on = [] {
		const char* v  = std::getenv("KYTY_CULL_NATIVO_VERIFICAR");
		if (v == nullptr) { const char* c = std::getenv("KYTY_CULL_CPU"); if (c != nullptr && c[0] == '2') v = "1"; } // (12-08)
		const char* ab = std::getenv("KYTY_CONVAR_AB");
		// (paso 2) Una ventana KYTY_CULL_NATIVO_AB lo enciende tambien: el LOD nativo se lleva siempre y la verificacion
		// barata (1 de cada N enviado a la GPU y comparado) sigue en todas las ventanas.
		const bool r = Defecto() || (v != nullptr && v[0] == '1') || (ab != nullptr && std::strstr(ab, "KYTY_CULL_NATIVO_AB") != nullptr) ||
		               (ab != nullptr && std::strstr(ab, "KYTY_CULL_NATIVO_HIZ_AB") != nullptr); // (HiZ: captura / volcado)
		if (r && !(v != nullptr && v[0] == '1') && Defecto()) {
			// (12-08 b) Con KYTY_CULL_NATIVO=1 / KYTY_CULL_CPU=1 esto es solo el gancho del modo nativo, no la verificacion.
			std::printf("[cull-nativo] gancho del modo nativo activo (verificacion completa solo con KYTY_CULL_CPU=2 o "
			            "KYTY_CULL_NATIVO_VERIFICAR=1)\n");
		} else if (r) {
			std::printf("[cull-nativo] KYTY_CULL_NATIVO_VERIFICAR: encendido (solo mide: cull del XPR calculado en la CPU sin HiZ "
			            "y comparado con la GPU; no cambia lo que se dibuja)\n");
			std::fflush(stdout);
		}
		return r;
	}();
	return on;
}

// (12-08 b) Verificacion pedida a mano (KYTY_CULL_NATIVO_VERIFICAR=1 o KYTY_CULL_CPU=2), no solo el gancho del modo nativo.
[[nodiscard]] inline bool VerificarExplicito() noexcept {
	static const bool on = [] {
		const char* v = std::getenv("KYTY_CULL_NATIVO_VERIFICAR");
		const char* c = std::getenv("KYTY_CULL_CPU");
		return (v != nullptr && v[0] == '1') || (c != nullptr && c[0] == '2');
	}();
	return on;
}

// Direcciones de codigo del shader del cull (aprendidas en la ruta normal, donde se conoce el hash).
inline std::array<std::atomic<uint64_t>, 8> g_dirs {};
inline void Aprender(uint64_t data_addr, uint64_t hash) noexcept;
inline void AprenderEn(std::array<std::atomic<uint64_t>, 8>& dirs, uint64_t data_addr) noexcept {
	for (auto& d: dirs) {
		uint64_t v = d.load(std::memory_order_relaxed);
		if (v == data_addr) return;
		if (v == 0 && d.compare_exchange_strong(v, data_addr, std::memory_order_relaxed)) return;
	}
}
[[nodiscard]] inline bool EsCull(uint64_t data_addr) noexcept {
	for (auto& d: g_dirs) {
		const uint64_t v = d.load(std::memory_order_relaxed);
		if (v == 0) return false;
		if (v == data_addr) return true;
	}
	return false;
}

struct Vs {
	uint32_t f[4] {};
	[[nodiscard]] uint64_t Base() const { return (f[0] | (uint64_t {f[1]} << 32u)) & 0xFFFFFFFFFFFFull; }
	[[nodiscard]] uint32_t Stride() const { return (f[1] >> 16u) & 0x3FFFu; }
	[[nodiscard]] uint32_t Records() const { return f[2]; }
};

// Resultado de un dispatch: 4 salidas, una palabra por grupo de 32 trozos, mas los trozos en que el shader haria la HiZ.
// (v10) Volcados de FALTA: hasta kVolcados por ventana de 5 s (antes 20 en toda la partida: solo salia el arranque).
constexpr uint32_t            kVolcados = 6;
inline std::atomic<uint32_t> g_volcados {0};
inline int64_t AhoraNs() noexcept {
	return std::chrono::duration_cast<std::chrono::nanoseconds>(std::chrono::steady_clock::now().time_since_epoch()).count();
}
inline std::atomic<uint64_t> g_calc_ns[4] {}; // [2] lectura de trozos, [3] lecturas de estado del LOD (paso 3u)
 // (paso 3t) en Calcular: planos (lote), HiZ en la CPU (Ocluido), resto
inline std::atomic<uint64_t> g_est_viejo {0}, g_inst_dudosas {0}, g_bits_ajenos {0}, g_ev_fallo[4] {}; // (paso 3k / 3m)
inline thread_local bool     t_comparable = false; // (paso 3o) calculo de la muestra (se compara): hash de los trozos
inline thread_local int64_t  t_ev_ahora = 0; inline thread_local uint64_t t_ev_key = ~0ull; inline thread_local const void* t_ev_b = nullptr; // (paso 3o) cache de EstVale por calculo
inline thread_local bool     t_verif_calc = false; // (paso 3n) calculo de un DCB de verificacion: guardar trozos para el volcado
inline thread_local bool     t_tibio = false, t_frontera = false;
inline thread_local bool     t_no_unico = false; // (paso 3v) algun estado leido no es de la fuente unica (LOD escrito por la CPU)
inline thread_local bool     t_reciente = false; // (paso 3u) estado joven o con un cambio de LOD reciente: la GPU puede ir por detras // (hilo aparte: el estado del LOD leido estaba tibio / en frontera)
// (cull13) Pista para TomarEstado (ver alli).
inline thread_local int      t_pista_mapa = 0; // 0 sin pista, 1 registro, 2 par, 3 no es estado
inline thread_local uint32_t t_pista_off  = 0;
inline std::atomic<uint64_t> g_pista_falla {0};
// (cull16) Grabacion para la cache por objeto (CalcularConCache): bloques de estado leidos y lecturas de A (cascadas) de un
// calculo; t_rec_no = algun estado salio de la memoria del juego (no cacheable). Memo de TomarEstado: el ultimo registro /
// par leido (las 2 lecturas de cada uno por instancia son 1 busqueda), valido dentro de un calculo (EstValeNuevo).
inline thread_local bool     t_rec = false, t_rec_no = false;
inline thread_local uint64_t t_rec_bl[8] {};
inline thread_local uint32_t t_rec_n = 0;
inline thread_local bool     t_memo_ok = false, t_memo_nu = false;
inline thread_local int      t_memo_mapa = 0;
inline thread_local uint64_t t_memo_base = 0;
inline thread_local uint32_t t_memo_idx  = 0;
inline std::atomic<uint64_t> g_memo_aciertos {0};
struct Pista {
	Pista(int m, uint32_t o) noexcept { t_pista_mapa = m, t_pista_off = o; }
	~Pista() { t_pista_mapa = 0; }
};
// (paso 3j) FNV-1a de 64 bits.
inline uint64_t HashBytes(const void* d, uint64_t n) noexcept {
	const auto* b = static_cast<const uint8_t*>(d);
	uint64_t    h = 0xcbf29ce484222325ull;
	for (uint64_t i = 0; i < n; ++i) h = (h ^ b[i]) * 0x100000001b3ull;
	return h;
}
struct Resultado {
	uint64_t              seq = 0;
	int64_t               ns  = 0; // cuando se calculo (una entrada vieja de un arena reutilizado no cuenta)
	uint32_t              palabras = 0;
	// (v5) Para saber por que la CPU descarta un trozo que la GPU ve: motivo por trozo (0 visible, 1 mascara +56,
	// 2 modo +60, 3 fuera de rango, 10 + k plano k) y dp/dq de ese plano; el CB con el que se calculo (si al comparar
	// el del juego ya es otro, el arena reutilizo la direccion: obsoleto, no se compara).
	std::vector<uint8_t>     motivo;
	std::vector<float>       dpq;
	uint64_t                 cb_at = 0;
	std::vector<uint32_t>    trozos; // (v7) copia de los trozos para el volcado (solo mientras quedan volcados)
	uint32_t                 sw = 0;
	bool                     completo = false;
	bool                     cascada  = false; // (cascadas) 2 salidas
	bool                     verif    = false; // (paso 3j)
	uint64_t                 tro_at = 0, tro_n = 0, tro_hash = 0; // (paso 3j) para ver si los trozos cambiaron (carga)
	uint64_t                 reg = 0; // (paso 3j) s8 del cull, para el volcado de la camara
	uint64_t                 tabla = 0; // (paso 3x) s12:s13 (tabla de V#) del dispatch: quien escribio la salida en la GPU
	uint64_t                 lod_at = 0; uint32_t lod_st = 0;
	uint64_t                 sal_at[4] {}; // (paso 3m) las 4 salidas de este dispatch
	uint32_t                 sal_n = 0;
	uint32_t                 volc_verif = 0; // (paso 3n) // (paso 3k) V# del par (tabla+0), para el volcado
	std::atomic<bool>        resumido {false};
	std::vector<uint8_t>     frontera; // (v9) por trozo: su instancia estuvo cerca de un umbral (LOD/vista) hace poco
	std::vector<float>       det;      // (v9) por trozo, para el volcado: par actual, par anterior, fundido, valor de vista // (v6) con LOD e instancias del LOD nativo: las 4 salidas comparables
	std::array<uint32_t, 88> cb {};
	uint32_t                 cb_bytes = 352; // (paso 2d) 284 en las cascadas: comparar solo esos bytes
	uint64_t                 trozos_base = 0; // (paso 2g) el objeto (su bufer de trozos), para la cuenta de HiZ por objeto
	std::vector<uint32_t> bits[4];
	std::vector<uint32_t> hiz;
	std::vector<uint32_t> ocl; // (hiz-cpu) trozos que quito la HiZ en la CPU (vacio si no se uso)
	std::vector<float>    ocl_det; // (hiz-cpu 3) por trozo: zmax, min de la HiZ, mip, edad (fotogramas)
};

enum Rechazo : int { RForma, RTabla, RCb, RTrozos, RLod, RInst, RSalidas, RN };
inline const char* const kRechazo[RN] = {"forma", "tabla", "CB", "trozos", "LOD", "instancias", "salidas"};

// (paso 3x) Procedencia de los bits que lee el juego. Log 20261204-044441-942: el modo nativo se APAGO por una "FALTA REAL en
// un DCB de verificacion" (dispatch 2207, salida 0, trozos 8 y 9) que no era del cull: la GPU tenia 2 bits y la CPU 10, sin
// ninguno en comun (trozo 8 fuera del plano 3 por dp -5.78, trozo 9 de LOD 3 con la instancia en LOD 1/1 y camara igual), y
// en el dispatch 2436 el volcado dice "bits de la GPU = los de la CPU para OTRO dispatch 2406". El arena del juego reutiliza
// la direccion de salida entre fotogramas/objetos: por_dir tiene el calculo MAS NUEVO en esa direccion, pero el juego puede
// estar leyendo los bits de un dispatch anterior (u otro objeto no muestreado). Ahora el hilo de render anota, al traducir
// cada cull/cascada, que tabla (s12:s13) escribe cada salida; Comparar solo cuenta FALTAN si la ultima traduccion en esa
// direccion es la de ESTE calculo, y ademas descarta (como ajenos) bits imposibles para este dispatch (un trozo que la mascara
// +56 / el modo +60 / el rango quitan: no dependen de la camara) o iguales a los de otro calculo / el anterior.
inline std::mutex&                                 g_trad_m = *new std::mutex;
inline std::unordered_map<uint64_t, uint64_t>&     g_trad   = *new std::unordered_map<uint64_t, uint64_t>; // salida -> tabla
inline std::atomic<uint64_t> g_prov_otra {0}, g_prov_sin {0}, g_prov_imposible {0}, g_prov_copia {0};
inline void NotaTraducida(uint64_t salida, uint64_t tabla) {
	if (salida < 0x10000) return;
	std::lock_guard lock(g_trad_m);
	if (g_trad.size() > 16384) g_trad.clear();
	g_trad[salida] = tabla;
}
[[nodiscard]] inline uint64_t TablaTraducida(uint64_t salida) {
	std::lock_guard lock(g_trad_m);
	const auto      it = g_trad.find(salida);
	return it == g_trad.end() ? 0 : it->second;
}

struct Estado {
	std::mutex                                   m;
	std::unordered_map<uint64_t, std::pair<std::shared_ptr<Resultado>, int>> por_dir; // salida -> (resultado, n.o salida)
	std::unordered_map<uint64_t, std::shared_ptr<Resultado>> anterior; // (v10) salida -> el calculo previo en esa direccion
	uint64_t                                     seq = 0;
};
inline Estado g_e;

struct Cont {
	std::atomic<uint64_t> calc {0}, ns {0}, trozos {0}, rech[RN] {};
	std::atomic<uint64_t> cmp {0}, sin_entrada {0}, ilegible {0}, iguales {0}, sobran_hiz {0}, sobran_otros {0}, faltan {0};
	std::atomic<uint64_t> vis_gpu {0}, vis_cpu {0}, por_salida_faltan[4] {}, por_salida_sobran[4] {};
	std::atomic<uint64_t> hiz_base {0}, hiz_gpu {0}, no_comparables {0}, obsoletos {0};
	std::atomic<int64_t>  ultimo {0};
	std::atomic<uint64_t> frames0 {0};
};
inline Cont g_c;

inline float F(uint32_t u) noexcept {
	float f;
	std::memcpy(&f, &u, 4);
	return f;
}

// Lectura de un dword de un V# por indice (idxen) y desplazamiento; fuera de rango = 0 (como el hardware).
template <typename Leer>
inline bool Dword(const Vs& v, uint64_t index, uint32_t offset, uint32_t* out, Leer&& leer) {
	const uint32_t stride = v.Stride();
	if (stride != 0 ? index >= v.Records() : uint64_t {offset} + 4u > v.Records()) {
		*out = 0;
		return true;
	}
	return leer(v.Base() + index * stride + offset, out, 4);
}

// Replica del shader sin la HiZ. `leer(addr, out, bytes)`: false si la GPU escribio esos bytes.
// Segmento de la caja recortado contra los planos del CB (pc 0x13c..0x2f0); true = dentro.
inline bool Dentro(const uint32_t* cb, float a0, float a1, float a2, float a3, float b0, float b1, float b2, float b3, float c0, float c1,
                   float c2, float c3, int* plano = nullptr, float* dp_out = nullptr, float* dq_out = nullptr) {
#if defined(__clang__)
#pragma clang fp contract(off)
#endif
	float px = a0 + a3, py = b0 + b3, pz = c0 + c3, pw = 1.0f;
	float qx = a3 - a0, qy = b3 - b0, qz = c3 - c0, qw = 1.0f;
	bool  dentro = true;
	for (uint32_t k = 0; k < cb[2]; ++k) {
		const float nx = F(cb[4 + 4 * k]), ny = F(cb[5 + 4 * k]), nz = F(cb[6 + 4 * k]), nw = F(cb[7 + 4 * k]);
		const float ox = qx, oy = qy, oz = qz, ow = qw;
		float       d  = nx * (px - qx);
		float       e2 = nx * a2;
		float       e1 = nx * a1;
		e2             = ny * b2 + e2;
		e1             = ny * b1 + e1;
		d              = d + ny * (py - qy);
		e2             = e2 + nz * c2;
		e1             = e1 + nz * c1;
		d              = d + nz * (pz - qz);
		const float rr = std::fabs(e1) + std::fabs(e2);
		d              = d + nw * (pw - qw);
		float dq       = nx * qx + rr;
		float dp       = rr + nx * px;
		dq             = dq + ny * qy;
		dp             = ny * py + dp;
		dq             = nz * qz + dq;
		dp             = dp + nz * pz;
		dq             = dq + nw * qw;
		dp             = dp + nw * pw;
		const bool q_in = 0.0f <= dq, p_in = 0.0f <= dp;
		float      tt   = (1.0f / d) * dp;
		tt              = std::isnan(tt) ? 0.0f : std::min(1.0f, std::max(0.0f, tt));
		const bool cruza  = p_in != q_in;
		const bool keep_p = cruza && dp >= dq;
		if (dentro && !(p_in || q_in) && plano != nullptr) {
			*plano  = static_cast<int>(k);
			*dp_out = dp;
			*dq_out = dq;
		}
		dentro            = dentro && (p_in || q_in);
		tt                = (cruza ? 1.0f : 0.0f) * tt;
		qx                = tt * (qx - px) + px;
		qy                = tt * (qy - py) + py;
		qz                = tt * (qz - pz) + pz;
		qw                = tt * (qw - pw) + pw;
		px                = keep_p ? px : ox;
		py                = keep_p ? py : oy;
		pz                = keep_p ? pz : oz;
		pw                = keep_p ? pw : ow;
	}
	return dentro;
}

// (paso 3t) Dentro() de 8 trozos a la vez (AVX2), bit a bit igual que el escalar: las mismas operaciones IEEE en el mismo
// orden y asociacion (sin FMA), max/min con la misma semantica que std::max(0,x) / std::min(1,x) y el mismo NaN.
// Precalcula para los n trozos de td (stride sw dwords): dentro, plano del primer fallo y su dp/dq.
[[nodiscard]] inline bool CpuAvx2() noexcept {
	static const bool si = [] {
		if (const char* v = std::getenv("KYTY_CULL_NATIVO_SIMD"); v != nullptr && v[0] == '0') return false;
#if defined(_MSC_VER)
		int r1[4] {}, r7[4] {};
		__cpuid(r1, 1);
		__cpuidex(r7, 7, 0);
		const unsigned ecx1 = static_cast<unsigned>(r1[2]), ebx7 = static_cast<unsigned>(r7[1]);
#else
		unsigned a = 0, b = 0, c = 0, d = 0, ecx1 = 0, ebx7 = 0;
		if (__get_cpuid(1, &a, &b, &c, &d)) ecx1 = c;
		if (__get_cpuid_count(7, 0, &a, &b, &c, &d)) ebx7 = b;
#endif
		return (ecx1 & (1u << 27u)) != 0 && (ecx1 & (1u << 28u)) != 0 && (ebx7 & (1u << 5u)) != 0;
	}();
	return si;
}
#if defined(__clang__) || defined(__GNUC__)
__attribute__((target("avx2")))
#endif
inline void DentroLoteAvx2(const uint32_t* cb, const uint32_t* td, uint32_t sw, uint32_t n, uint8_t* dentro_o, int8_t* plano_o, float* dp_o,
                           float* dq_o) {
#if defined(__clang__)
#pragma clang fp contract(off)
#endif
	const __m256 zero = _mm256_setzero_ps(), one = _mm256_set1_ps(1.0f);
	const __m256 absm = _mm256_castsi256_ps(_mm256_set1_epi32(0x7fffffff));
	const uint32_t planos = cb[2];
	for (uint32_t i0 = 0; i0 < n; i0 += 8) {
		alignas(32) float f[12][8];
		const uint32_t m = std::min<uint32_t>(8u, n - i0);
		for (uint32_t l = 0; l < 8; ++l)
			for (int j = 0; j < 12; ++j) f[j][l] = l < m ? F(td[uint64_t {i0 + l} * sw + j]) : 0.0f;
		const __m256 a0 = _mm256_load_ps(f[0]), a1 = _mm256_load_ps(f[1]), a2 = _mm256_load_ps(f[2]), a3 = _mm256_load_ps(f[3]);
		const __m256 b0 = _mm256_load_ps(f[4]), b1 = _mm256_load_ps(f[5]), b2 = _mm256_load_ps(f[6]), b3 = _mm256_load_ps(f[7]);
		const __m256 c0 = _mm256_load_ps(f[8]), c1 = _mm256_load_ps(f[9]), c2 = _mm256_load_ps(f[10]), c3 = _mm256_load_ps(f[11]);
		__m256 px = _mm256_add_ps(a0, a3), py = _mm256_add_ps(b0, b3), pz = _mm256_add_ps(c0, c3), pw = one;
		__m256 qx = _mm256_sub_ps(a3, a0), qy = _mm256_sub_ps(b3, b0), qz = _mm256_sub_ps(c3, c0), qw = one;
		__m256 dentro = _mm256_castsi256_ps(_mm256_set1_epi32(-1));
		__m256i plano = _mm256_set1_epi32(-1);
		__m256 dpo = zero, dqo = zero;
		for (uint32_t k = 0; k < planos; ++k) {
			const __m256 nx = _mm256_set1_ps(F(cb[4 + 4 * k])), ny = _mm256_set1_ps(F(cb[5 + 4 * k])), nz = _mm256_set1_ps(F(cb[6 + 4 * k])),
			             nw = _mm256_set1_ps(F(cb[7 + 4 * k]));
			const __m256 ox = qx, oy = qy, oz = qz, ow = qw;
			__m256 d  = _mm256_mul_ps(nx, _mm256_sub_ps(px, qx));
			__m256 e2 = _mm256_mul_ps(nx, a2);
			__m256 e1 = _mm256_mul_ps(nx, a1);
			e2        = _mm256_add_ps(_mm256_mul_ps(ny, b2), e2);
			e1        = _mm256_add_ps(_mm256_mul_ps(ny, b1), e1);
			d         = _mm256_add_ps(d, _mm256_mul_ps(ny, _mm256_sub_ps(py, qy)));
			e2        = _mm256_add_ps(e2, _mm256_mul_ps(nz, c2));
			e1        = _mm256_add_ps(e1, _mm256_mul_ps(nz, c1));
			d         = _mm256_add_ps(d, _mm256_mul_ps(nz, _mm256_sub_ps(pz, qz)));
			const __m256 rr = _mm256_add_ps(_mm256_and_ps(e1, absm), _mm256_and_ps(e2, absm));
			d         = _mm256_add_ps(d, _mm256_mul_ps(nw, _mm256_sub_ps(pw, qw)));
			__m256 dq = _mm256_add_ps(_mm256_mul_ps(nx, qx), rr);
			__m256 dp = _mm256_add_ps(rr, _mm256_mul_ps(nx, px));
			dq        = _mm256_add_ps(dq, _mm256_mul_ps(ny, qy));
			dp        = _mm256_add_ps(_mm256_mul_ps(ny, py), dp);
			dq        = _mm256_add_ps(_mm256_mul_ps(nz, qz), dq);
			dp        = _mm256_add_ps(dp, _mm256_mul_ps(nz, pz));
			dq        = _mm256_add_ps(dq, _mm256_mul_ps(nw, qw));
			dp        = _mm256_add_ps(dp, _mm256_mul_ps(nw, pw));
			const __m256 q_in = _mm256_cmp_ps(zero, dq, _CMP_LE_OQ), p_in = _mm256_cmp_ps(zero, dp, _CMP_LE_OQ);
			__m256 tt = _mm256_mul_ps(_mm256_div_ps(one, d), dp);
			tt        = _mm256_blendv_ps(tt, zero, _mm256_cmp_ps(tt, tt, _CMP_UNORD_Q));
			tt        = _mm256_min_ps(_mm256_max_ps(tt, zero), one);
			const __m256 cruza  = _mm256_xor_ps(p_in, q_in);
			const __m256 keep_p = _mm256_and_ps(cruza, _mm256_cmp_ps(dp, dq, _CMP_GE_OQ));
			const __m256 alguno = _mm256_or_ps(p_in, q_in);
			const __m256 nuevo  = _mm256_andnot_ps(alguno, dentro); // dentro && !(p_in || q_in)
			plano = _mm256_castps_si256(_mm256_blendv_ps(_mm256_castsi256_ps(plano), _mm256_castsi256_ps(_mm256_set1_epi32(static_cast<int>(k))), nuevo));
			dpo   = _mm256_blendv_ps(dpo, dp, nuevo);
			dqo   = _mm256_blendv_ps(dqo, dq, nuevo);
			dentro = _mm256_and_ps(dentro, alguno);
			tt     = _mm256_mul_ps(_mm256_blendv_ps(zero, one, cruza), tt);
			qx     = _mm256_add_ps(_mm256_mul_ps(tt, _mm256_sub_ps(qx, px)), px);
			qy     = _mm256_add_ps(_mm256_mul_ps(tt, _mm256_sub_ps(qy, py)), py);
			qz     = _mm256_add_ps(_mm256_mul_ps(tt, _mm256_sub_ps(qz, pz)), pz);
			qw     = _mm256_add_ps(_mm256_mul_ps(tt, _mm256_sub_ps(qw, pw)), pw);
			px     = _mm256_blendv_ps(ox, px, keep_p);
			py     = _mm256_blendv_ps(oy, py, keep_p);
			pz     = _mm256_blendv_ps(oz, pz, keep_p);
			pw     = _mm256_blendv_ps(ow, pw, keep_p);
		}
		alignas(32) int32_t dm[8], pl[8];
		alignas(32) float   dpa[8], dqa[8];
		_mm256_store_si256(reinterpret_cast<__m256i*>(dm), _mm256_castps_si256(dentro));
		_mm256_store_si256(reinterpret_cast<__m256i*>(pl), plano);
		_mm256_store_ps(dpa, dpo);
		_mm256_store_ps(dqa, dqo);
		for (uint32_t l = 0; l < m; ++l) {
			dentro_o[i0 + l] = dm[l] != 0 ? 1 : 0;
			plano_o[i0 + l]  = static_cast<int8_t>(pl[l]);
			dp_o[i0 + l]     = dpa[l];
			dq_o[i0 + l]     = dqa[l];
		}
	}
}
inline void DentroLote(const uint32_t* cb, const uint32_t* td, uint32_t sw, uint32_t n, uint8_t* dentro_o, int8_t* plano_o, float* dp_o,
                       float* dq_o) {
	if (CpuAvx2()) {
		DentroLoteAvx2(cb, td, sw, n, dentro_o, plano_o, dp_o, dq_o);
		return;
	}
	for (uint32_t i = 0; i < n; ++i) {
		const uint32_t* c  = td + uint64_t {i} * sw;
		int             pl = -1;
		float           dp = 0.0f, dq = 0.0f;
		dentro_o[i] = Dentro(cb, F(c[0]), F(c[1]), F(c[2]), F(c[3]), F(c[4]), F(c[5]), F(c[6]), F(c[7]), F(c[8]), F(c[9]), F(c[10]), F(c[11]), &pl, &dp,
		                     &dq) ? 1 : 0;
		plano_o[i] = static_cast<int8_t>(pl), dp_o[i] = dp, dq_o[i] = dq;
	}
}
// Si el shader haria la HiZ (las 8 esquinas con W >= 0; NaN pasa).
inline bool Hiz(const float* m, float a0, float a1, float a2, float a3, float b0, float b1, float b2, float b3, float c0, float c1,
                float c2, float c3) {
	for (int e = 0; e < 8; ++e) {
		const float s0 = (e & 1) ? 1.0f : -1.0f, s1 = (e & 2) ? 1.0f : -1.0f, s2 = (e & 4) ? 1.0f : -1.0f;
		const float x = a3 + s0 * a0 + s1 * a1 + s2 * a2, y = b3 + s0 * b0 + s1 * b1 + s2 * b2, z = c3 + s0 * c0 + s1 * c1 + s2 * c2;
		if (m[14] * z + m[15] + m[13] * y + m[12] * x < 0.0f) return false;
	}
	return true;
}

// ===== (hiz-cpu, 12-03) KYTY_CULL_HIZ_CPU=1 (APAGADO por defecto; tambien desde una ventana de KYTY_CONVAR_AB) =====
// La prueba de oclusion del shader del cull, en la CPU. ISA de cs_f133d4a008c3259d (E:\dsdump), pc 0x5xx..0x888:
//   - por cada una de las 8 esquinas de la caja: X = fila s16..19, Y = s20..23, Z = s24..27, W = s28..31 del CB +288;
//     x = X/W, y = Y/W (min/max), z = Z/W (max) (v_rcp_f32 + v_mul); si alguna W < 0 -> visible sin HiZ (V_CMPX_NLT);
//   - min/max de x,y saturados a [0,1] (0x7d0..0x7e8, .clamp);
//   - mip = ceil(log2(max((xmax-xmin)*ancho, (ymax-ymin)*alto))) con ancho/alto del CB +272/+276 (0x808..0x840);
//   - 4 image_sample_l en (xmin,ymax), (xmin,ymin), (xmax,ymax), (xmax,ymin) de ese mip; visible si zmax > min de las 4
//     (V_MIN3 + V_CMP_GT, 0x874..0x884): profundidad invertida (1 = cerca), la HiZ guarda lo mas lejano.
// Version CONSERVADORA (la HiZ de la CPU es la del fotograma N-1): el rectangulo es la union del proyectado con la matriz
// de N (CB) y con la de N-1 (HizCpu::vista_proy, con la que se hizo esa HiZ), ampliado 1 texel por lado en el mip elegido, y
// se toma el MINIMO de TODOS los texeles que cubre (no solo 4 muestras); zmax es el mayor de las dos proyecciones; se
// descarta solo si zmax * (1 + margen) < ese minimo (margen KYTY_CULL_HIZ_CPU_MARGEN %, 5 por defecto). Cualquier NaN,
// W <= 0, tamanos distintos o matriz de N-1 vacia -> visible (como sin HiZ).
// Red: con la verificacion (muestra comparada con la GPU), a la primera FALTA en un trozo que quito la HiZ de la CPU se
// apaga para el resto de la partida (todo vuelve a la GPU con su HiZ).
// Interfaz para el test conservador (otro modulo): la ultima HiZ copiada, sin tileado, en floats por nivel, con la
// matriz de vista-proyeccion (filas X, Y, Z, W en UV de la HiZ, la del CB del cull, +288) del fotograma en que se pidio.
// El puntero de CullHiz_Obtener() vale al menos hasta 3 copias despues (anillo de 4); nullptr si aun no hay.
struct HizCpu {
	uint32_t           ancho = 0, alto = 0, mips = 0;
	const float*       nivel[16] {};
	uint32_t           ancho_mip[16] {}, alto_mip[16] {}, fila[16] {}; // fila = floats por fila del nivel
	float              vista_proy[16] {};
	uint64_t           numero = 0, address = 0;
	int64_t            t_copia = 0; // (hiz-cpu 2) hora del ENVIO (hilo del juego) del cull que pidio la copia: su fotograma
	std::vector<float> datos;
};
struct HizCaptura {
	std::mutex                         m;
	std::array<std::shared_ptr<HizCpu>, 4> anillo {};
	std::atomic<const HizCpu*>         actual {nullptr};
	std::array<float, 16>              vp_pedido {};
	int64_t                            t_pedido = 0; // (hiz-cpu 2)
	uint64_t                           copias = 0;
	int64_t                            ultimo_pedido = 0;
	int                                volcados = 0, culls_volcados = 0;
	FILE*                              f_culls = nullptr;
	FILE*                              f_bits  = nullptr;
	std::atomic<uint64_t>              pedidas {0}, recogidas {0}, rechazadas {0};
};
inline HizCaptura& g_hizc = *new HizCaptura;
[[nodiscard]] inline const HizCpu* CullHiz_Obtener() noexcept { return g_hizc.actual.load(std::memory_order_acquire); }
inline std::atomic<bool>     g_hiz_cpu_off {false};
inline std::atomic<uint64_t> g_hiz_cpu_quitados {0}, g_hiz_cpu_probados {0}, g_hiz_cpu_faltan {0};
inline std::atomic<int>*     g_slot_hiz_cpu = nullptr;
[[nodiscard]] inline bool HizCpuActivo() noexcept {
	static const bool env = [] {
		const char* v = std::getenv("KYTY_CULL_HIZ_CPU");
		const bool  r = v != nullptr && v[0] == '1';
		if (r) {
			std::printf("[cull-hiz-cpu] KYTY_CULL_HIZ_CPU: encendido (oclusion HiZ del cull calculada en la CPU, conservadora; "
			            "se apaga sola a la primera FALTA)\n");
			std::fflush(stdout);
		}
		return r;
	}();
	if (g_hiz_cpu_off.load(std::memory_order_relaxed)) return false;
	// (12-08 cull-rapido) Ya no sigue a KYTY_CULL_NATIVO=1: solo KYTY_CULL_HIZ_CPU=1 o su ventana A/B. Log 20261208-035644-235:
	// con ella el modo nativo tomaba los objetos que la HiZ de la GPU recorta mucho (visibles GPU 375 / CPU 3890, +937 %) y el
	// render tenia que dibujar +40 % de draws de tabla por fotograma (4730 frente a 3383).
	return env || (AbLosNombra() && Interruptor(g_slot_hiz_cpu, "KYTY_CULL_HIZ_CPU"));
}
// HiZ disponible y encendida: nullptr si no.
[[nodiscard]] inline const HizCpu* HizCpuUsable() noexcept {
	if (!HizCpuActivo()) return nullptr;
	const HizCpu* h = CullHiz_Obtener();
	if (h == nullptr || h->ancho == 0 || h->alto == 0 || h->mips == 0 || h->mips > 16 || h->nivel[0] == nullptr) return nullptr;
	bool vp = false;
	for (float f: h->vista_proy) vp = vp || f != 0.0f;
	return vp ? h : nullptr;
}
[[nodiscard]] inline float HizCpuMargen() noexcept {
	static const float v = [] {
		const char* e = std::getenv("KYTY_CULL_HIZ_CPU_MARGEN");
		const float f = e != nullptr ? static_cast<float>(std::atof(e)) / 100.0f : 0.10f; // (hiz-cpu 2: 10 %, antes 5)
		return f >= 0.0f ? f : 0.10f;
	}();
	return v;
}

// ===== (hiz-cpu 2, log 20261203-221021-391: 5 FALTAN tras ~10 s con 44,8 % quitado) =====
// CAUSA: la matriz del CB +288 es vista-proyeccion x MUNDO DEL OBJETO (los trozos son datos fijos de la malla: cajas en
// espacio del objeto). vista_proy de la copia era la del objeto que pidio la copia y se usaba con las cajas de TODOS los
// objetos: la "reproyeccion a N-1" era basura (sin proteccion contra el movimiento de la camara ni de objetos), y la copia
// puede tener varios fotogramas (se pide al traducir, el cull nativo se calcula al enviar, por delante del render).
// AHORA: en el envio (hilo del juego) se apunta, por objeto (bufer de trozos) y vista (CB +12), la matriz de cada
// fotograma con su hora y la HiZ que usa (T# s0..s1); la copia guarda la hora de envio del cull que la pidio. Para el
// objeto Y se usa SU PROPIA matriz del fotograma de la copia (hora a <= 4 ms de la de la copia, misma HiZ): rectangulo
// union de esa (donde esta Y en la HiZ copiada, aunque Y o la camara se movieran) y la actual. Sin esa matriz, HiZ
// distinta o copia de mas de KYTY_CULL_HIZ_CPU_FOTOS fotogramas del objeto (3; hiz-cpu 3, antes 34 ms) respecto al calculo de Y ->
// visible. Margen 10 % (antes 5).
struct MatHist {
	int64_t  t[8] {};
	uint64_t hiz[8] {};
	float    m[8][16] {};
	uint32_t n = 0;
};
inline std::mutex& g_mat_m  = *new std::mutex;
inline auto&       g_mat    = *new std::unordered_map<uint64_t, MatHist>;
inline std::atomic<uint64_t> g_hz_sin_mat {0}, g_hz_vieja {0}, g_hz_otra {0};
// (hiz-cpu 3) Edad de la copia en FOTOGRAMAS DEL OBJETO (entradas de su historial entre la de la copia y la del calculo)
// y en ms: histograma 0..7 (7 = 7 o mas / sin la entrada del calculo).
inline std::atomic<uint64_t> g_hz_edad[8] {}, g_hz_edad_ms {0}, g_hz_edad_n {0};
[[nodiscard]] inline int64_t RelojNs() noexcept {
	return std::chrono::duration_cast<std::chrono::nanoseconds>(std::chrono::steady_clock::now().time_since_epoch()).count();
}
[[nodiscard]] inline uint64_t ClaveMat(uint64_t objeto, uint32_t vista) noexcept { return objeto ^ (uint64_t {vista & 7u} << 56u); }
[[nodiscard]] inline uint64_t HizBase(const uint32_t* sgpr) noexcept {
	return ((sgpr[0] | (uint64_t {sgpr[1]} << 32u)) & 0xFFFFFFFFFFull) << 8u;
}
// Envio (hilo del juego), cada cull principal: su matriz, vista, HiZ y hora. `crudo(at, out, n)`.
template <typename Crudo>
inline void NotaMatriz(const uint32_t* sgpr, Crudo&& crudo) {
	const uint64_t ta = (sgpr[12] | (uint64_t {sgpr[13]} << 32u)) & 0xFFFFFFFFFFFFull;
	uint32_t       t8[32] {};
	if (ta < 0x10000 || !crudo(ta, t8, sizeof(t8))) return;
	const uint64_t objeto = (t8[4] | (uint64_t {t8[5]} << 32u)) & 0xFFFFFFFFFFFFull; // t[1] (trozos)
	const uint64_t cb_at  = (t8[28] | (uint64_t {t8[29]} << 32u)) & 0xFFFFFFFFFFFFull; // t[7] (CB)
	uint32_t       vista = 0;
	float          m[16];
	if (objeto < 0x10000 || cb_at < 0x10000 || !crudo(cb_at + 12, &vista, 4) || !crudo(cb_at + 288, m, 64)) return;
	const int64_t   ahora = RelojNs();
	std::lock_guard lock(g_mat_m);
	if (g_mat.size() > 65536) g_mat.clear();
	auto&          h = g_mat[ClaveMat(objeto, vista)];
	const uint32_t i = h.n++ % 8u;
	h.t[i] = ahora, h.hiz[i] = HizBase(sgpr);
	std::memcpy(h.m[i], m, 64);
}
// (hiz-cpu 3, log 20261203-223048-037: "copia vieja (> 34 ms)" 3383 y 5303 dispatches: en el modo nativo el cull de N se
// calcula al ENVIAR y la copia mas nueva es la que la GPU ya termino: el envio va por delante del render y la copia
// tiene siempre 2-3 fotogramas; pedirla antes no es posible, la HiZ de N no existe al enviar N.) La edad se mide ahora en
// fotogramas DEL OBJETO (entradas de su historial desde la de la copia hasta la del calculo: la que tiene la matriz de
// este CB) y se aceptan hasta KYTY_CULL_HIZ_CPU_FOTOS (3). Para cubrir lo que pasa entre medias, el rectangulo es la
// union de TODAS las matrices del objeto desde la copia hasta ahora, y se amplia 1 texel mas por fotograma de edad.
struct MatsCopia {
	float    m[8][16];
	uint32_t n    = 0;
	uint32_t edad = 0; // fotogramas
};
[[nodiscard]] inline uint32_t HizCpuFotos() noexcept {
	static const uint32_t v = [] {
		const char* e = std::getenv("KYTY_CULL_HIZ_CPU_FOTOS");
		const int   f = e != nullptr ? std::atoi(e) : 3;
		return static_cast<uint32_t>(std::clamp(f, 0, 6));
	}();
	return v;
}
// Para el calculo de Y (matriz actual `m_ahora`): sus matrices desde el fotograma de la copia; false = visible.
[[nodiscard]] inline bool MatrizCopia(const HizCpu& h, uint64_t objeto, uint32_t vista, uint64_t hiz_y, const float* m_ahora, MatsCopia& out) {
	if (h.t_copia == 0 || hiz_y != h.address) {
		g_hz_otra.fetch_add(1, std::memory_order_relaxed);
		return false;
	}
	std::lock_guard lock(g_mat_m);
	const auto      it = g_mat.find(ClaveMat(objeto, vista));
	if (it == g_mat.end()) {
		g_hz_sin_mat.fetch_add(1, std::memory_order_relaxed);
		return false;
	}
	const MatHist& mh = it->second;
	const uint32_t nn = std::min<uint32_t>(mh.n, 8u);
	int64_t        mejor = INT64_MAX, t_ahora = 0;
	int            k = -1;
	for (uint32_t i = 0; i < nn; ++i) {
		const int64_t d = mh.t[i] > h.t_copia ? mh.t[i] - h.t_copia : h.t_copia - mh.t[i];
		if (mh.hiz[i] == h.address && d < mejor) mejor = d, k = static_cast<int>(i);
		if (std::memcmp(mh.m[i], m_ahora, 64) == 0) t_ahora = std::max(t_ahora, mh.t[i]);
	}
	if (k < 0 || mejor > 4'000'000) {
		g_hz_sin_mat.fetch_add(1, std::memory_order_relaxed);
		return false;
	}
	const int64_t t_copia = mh.t[k];
	if (t_ahora == 0) { // (la entrada de este calculo no esta: la mas nueva)
		for (uint32_t i = 0; i < nn; ++i) t_ahora = std::max(t_ahora, mh.t[i]);
	}
	uint32_t edad = 0;
	out.n         = 0;
	for (uint32_t i = 0; i < nn; ++i) {
		if (mh.t[i] < t_copia || mh.t[i] > t_ahora) continue;
		if (mh.t[i] > t_copia) ++edad;
		std::memcpy(out.m[out.n++], mh.m[i], 64);
	}
	out.edad = edad;
	g_hz_edad[std::min<uint32_t>(edad, 7u)].fetch_add(1, std::memory_order_relaxed);
	g_hz_edad_ms.fetch_add(static_cast<uint64_t>(std::max<int64_t>(0, t_ahora - t_copia) / 1000), std::memory_order_relaxed);
	g_hz_edad_n.fetch_add(1, std::memory_order_relaxed);
	// Si en el historial no caben todos los fotogramas intermedios (8 entradas), no se sabe lo que paso: visible.
	if (edad > HizCpuFotos() || t_ahora < t_copia || out.n == 0 || out.n >= 8) {
		g_hz_vieja.fetch_add(1, std::memory_order_relaxed);
		return false;
	}
	return true;
}
// Proyecta las 8 esquinas con `m`: false si alguna W <= 0 o NaN (visible).
inline bool Rect(const float* m, float a0, float a1, float a2, float a3, float b0, float b1, float b2, float b3, float c0, float c1,
                 float c2, float c3, float& x0, float& y0, float& x1, float& y1, float& zmax) {
	for (int e = 0; e < 8; ++e) {
		const float s0 = (e & 1) ? 1.0f : -1.0f, s1 = (e & 2) ? 1.0f : -1.0f, s2 = (e & 4) ? 1.0f : -1.0f;
		const float x = a3 + s0 * a0 + s1 * a1 + s2 * a2, y = b3 + s0 * b0 + s1 * b1 + s2 * b2, z = c3 + s0 * c0 + s1 * c1 + s2 * c2;
		const float w = m[12] * x + m[13] * y + m[14] * z + m[15];
		if (!(w > 0.0f)) return false;
		const float px = (m[0] * x + m[1] * y + m[2] * z + m[3]) / w;
		const float py = (m[4] * x + m[5] * y + m[6] * z + m[7]) / w;
		const float pz = (m[8] * x + m[9] * y + m[10] * z + m[11]) / w;
		if (std::isnan(px) || std::isnan(py) || std::isnan(pz)) return false;
		x0 = std::min(x0, px), x1 = std::max(x1, px), y0 = std::min(y0, py), y1 = std::max(y1, py), zmax = std::max(zmax, pz);
	}
	return true;
}
// true = la caja queda CLARAMENTE detras de la HiZ (se puede quitar). `m` = matriz del CB (N), `cb_w/cb_h` = CB +272/+276.
inline bool Ocluido(const HizCpu& h, const float* m, const MatsCopia& mc, float cb_w, float cb_h, float a0, float a1, float a2, float a3, float b0,
                    float b1, float b2, float b3, float c0, float c1, float c2, float c3, float* det = nullptr) {
	if (cb_w != static_cast<float>(h.ancho) || cb_h != static_cast<float>(h.alto)) return false; // (CB +272/+276 son floats: v_mul_f32)
	float x0 = 1e30f, y0 = 1e30f, x1 = -1e30f, y1 = -1e30f, zmax = -1e30f;
	if (!Rect(m, a0, a1, a2, a3, b0, b1, b2, b3, c0, c1, c2, c3, x0, y0, x1, y1, zmax)) return false;
	for (uint32_t q = 0; q < mc.n; ++q)
		if (!Rect(mc.m[q], a0, a1, a2, a3, b0, b1, b2, b3, c0, c1, c2, c3, x0, y0, x1, y1, zmax)) return false;
	const int64_t pad = 1 + static_cast<int64_t>(mc.edad); // (hiz-cpu 3) 1 texel + 1 por fotograma de edad
	x0 = std::clamp(x0, 0.0f, 1.0f), x1 = std::clamp(x1, 0.0f, 1.0f), y0 = std::clamp(y0, 0.0f, 1.0f), y1 = std::clamp(y1, 0.0f, 1.0f);
	const float lado = std::max((x1 - x0) * static_cast<float>(h.ancho), (y1 - y0) * static_cast<float>(h.alto));
	uint32_t    k    = lado > 1.0f ? static_cast<uint32_t>(std::ceil(std::log2(lado))) : 0u;
	for (;; ++k) {
		if (k >= h.mips || h.nivel[k] == nullptr || h.ancho_mip[k] == 0 || h.alto_mip[k] == 0) return false;
		const int64_t wk = h.ancho_mip[k], hk = h.alto_mip[k], fk = h.fila[k] != 0 ? h.fila[k] : h.ancho_mip[k];
		const int64_t i0 = std::max<int64_t>(0, static_cast<int64_t>(std::floor(x0 * static_cast<float>(wk))) - pad);
		const int64_t i1 = std::min<int64_t>(wk - 1, static_cast<int64_t>(std::floor(x1 * static_cast<float>(wk))) + pad);
		const int64_t j0 = std::max<int64_t>(0, static_cast<int64_t>(std::floor(y0 * static_cast<float>(hk))) - pad);
		const int64_t j1 = std::min<int64_t>(hk - 1, static_cast<int64_t>(std::floor(y1 * static_cast<float>(hk))) + pad);
		if ((i1 - i0 + 1) * (j1 - j0 + 1) > 64) continue; // (rectangulo grande: un mip mas grueso)
		float mn = 1e30f;
		for (int64_t j = j0; j <= j1; ++j)
			for (int64_t i = i0; i <= i1; ++i) {
				const float v = h.nivel[k][j * fk + i];
				if (std::isnan(v)) return false;
				mn = std::min(mn, v);
			}
		if (det != nullptr) det[0] = zmax, det[1] = mn, det[2] = static_cast<float>(k), det[3] = static_cast<float>(mc.edad);
		return zmax * (1.0f + HizCpuMargen()) < mn;
	}
}

// (v2, log 20261203-085035-340: los 5.415 dispatches rechazados por "CB escrito por la GPU": el arena por fotograma
// 0x2f643f0 reutiliza paginas que la GPU escribio antes, y la marca de la cache es por region, no por byte.) Ghidra:
// 0xa1f930 pide el CB al arena (0x7f9cf0(0x160, 0x2f643f0)) y lo llena con memcpy (Q3VBxCXhUHs) desde la pila ANTES de
// grabar el dispatch: solo la CPU lo escribe. Se lee directo de la memoria del juego. Las demas entradas: primero sin
// GPU; si la marca dice GPU, directo tambien, contado por entrada ("directas": si la replica coincide al bit con ellas,
// la marca era de paginas compartidas; si no, esa entrada la escribe de verdad la GPU).
inline std::atomic<uint64_t> g_directas[8] {};
// (v3) Motivo exacto de cada rechazo (log 20261203-093059-404: 2.638 "CB" con el CB ya leido directo). La causa: el V#
// del CB lo hace 0xa1f930 con FUN_00909460(&v, 0x1e, 0x160, 1, 0x800, cb, 0) = stride 0x160 y 1 registro: NumRecords = 1,
// no 352 bytes (la comprobacion "Records() < 352" lo rechazaba siempre). El tamano es stride * registros si stride != 0.
enum Motivo : int {
	MSgpr, MGrupos0, MTablaDir, MTablaLeer, MCbDir, MCbTam, MCbLeer, MTrozos0, MGrupos, MTroStride, MTroDir, MPlanos, MTroLeer,
	MLodLeer, MInstLeer, MHilos, MSalidaDir, MN
};
inline const char* const kMotivo[MN] = {"sgpr<14", "grupos=0", "tabla dir", "tabla lectura", "CB dir", "CB tamano", "CB lectura",
                                        "trozos=0", "grupos!=trozos/32", "stride trozo<64", "trozos dir", "planos>16",
                                        "trozos lectura", "LOD lectura", "instancias lectura", "hilos/indirecto", "salida dir"};
inline std::atomic<uint64_t> g_motivo[MN] {};
inline std::atomic<uint32_t> g_cb_stride {0}, g_cb_regs {0};
inline int Rech(int r, int m) noexcept {
	g_motivo[m].fetch_add(1, std::memory_order_relaxed);
	return r;
}
template <typename Leer, typename Crudo>
[[nodiscard]] inline int Calcular(const uint32_t* sgpr, uint32_t nsgpr, uint32_t grupos, Resultado* r, Vs salidas[4], Leer&& limpio,
                                  Crudo&& crudo, bool superconjunto = false) {
#if defined(__clang__)
#pragma clang fp contract(off)
#endif
	if (nsgpr < 14) return Rech(RForma, MSgpr);
	if (grupos == 0) return Rech(RForma, MGrupos0);
	bool       marcado[RN] {};
	const auto leer_k = [&](int k, uint64_t at, void* out, uint64_t n) {
		if (limpio(at, out, n)) return true;
		if (!crudo(at, out, n)) return false;
		if (!marcado[k]) {
			marcado[k] = true;
			g_directas[k].fetch_add(1, std::memory_order_relaxed);
		}
		return true;
	};
	const auto leer_lod  = [&](uint64_t at, void* out, uint64_t n) { return leer_k(RLod, at, out, n); };
	const auto leer_inst = [&](uint64_t at, void* out, uint64_t n) { return leer_k(RInst, at, out, n); };
	Vs inst;
	std::memcpy(inst.f, sgpr + 8, 16);
	const uint64_t tabla_at = (sgpr[12] | (uint64_t {sgpr[13]} << 32u)) & 0xFFFFFFFFFFFFull;
	std::array<Vs, 8> t {};
	if (tabla_at < 0x10000) return Rech(RTabla, MTablaDir);
	if (!leer_k(RTabla, tabla_at, t.data(), sizeof(t))) return Rech(RTabla, MTablaLeer);
	const Vs& lod = t[0];
	const Vs& tro = t[1];
	const Vs& cbv = t[7];
	for (int k = 0; k < 4; ++k) salidas[k] = t[2 + k];
	for (int k = 0; k < 4; ++k) r->sal_at[k] = t[2 + k].Base();
	r->sal_n = 4;
	std::array<uint32_t, 88> cb {};
	g_cb_stride.store(cbv.Stride(), std::memory_order_relaxed);
	g_cb_regs.store(cbv.Records(), std::memory_order_relaxed);
	const uint64_t cb_tam = cbv.Stride() != 0 ? uint64_t {cbv.Stride()} * cbv.Records() : uint64_t {cbv.Records()};
	if (cbv.Base() < 0x10000) return Rech(RCb, MCbDir);
	if (cb_tam < 352) return Rech(RCb, MCbTam);
	if (!crudo(cbv.Base(), cb.data(), sizeof(cb))) return Rech(RCb, MCbLeer);
	const uint32_t trozos = cb[0];
	if (trozos == 0) return Rech(RForma, MTrozos0);
	if ((trozos + 31u) / 32u != grupos) return Rech(RForma, MGrupos);
	if (tro.Stride() < 64) return Rech(RForma, MTroStride);
	if (tro.Base() < 0x10000) return Rech(RForma, MTroDir);
	if (cb[2] > 16) return Rech(RForma, MPlanos);
	// Los trozos, de una vez.
	thread_local std::vector<uint32_t> td;
	const uint64_t n_leer = std::min<uint64_t>(trozos, tro.Records());
	td.assign(n_leer * tro.Stride() / 4u, 0);
	{
		const int64_t tlt = AhoraNs();
		const bool    okt = n_leer == 0 || leer_k(RTrozos, tro.Base(), td.data(), n_leer * tro.Stride());
		g_calc_ns[2].fetch_add(static_cast<uint64_t>(AhoraNs() - tlt), std::memory_order_relaxed);
		if (!okt) return Rech(RTrozos, MTroLeer);
	}
	const uint32_t sw = tro.Stride() / 4u;
	if ((t_verif_calc && td.size() * 4u <= (8u << 20u)) || (g_volcados.load(std::memory_order_relaxed) < kVolcados && td.size() * 4u <= 262144u)) {
		r->trozos = td;
		r->sw     = sw;
	}
	const float*   m  = reinterpret_cast<const float*>(&cb[72]); // +288
	r->palabras       = grupos;
	for (auto& b: r->bits) b.assign(grupos, 0);
	r->hiz.assign(grupos, 0);
	r->motivo.assign(uint64_t {grupos} * 32u, 3);
	r->dpq.assign(uint64_t {grupos} * 64u, 0.0f);
	r->cb_at    = cbv.Base();
	r->trozos_base = tro.Base();
	r->tro_at      = tro.Base();
	r->lod_at      = lod.Base();
	r->lod_st      = lod.Stride();
	r->tro_n       = td.size() * 4u;
	r->tro_hash    = t_comparable ? HashBytes(td.data(), td.size() * 4u) : 0; // (paso 3o) solo si se va a comparar (no en el modo nativo)
	r->cb       = cb;
	r->completo = !superconjunto;
	if (!superconjunto) {
		r->frontera.assign(uint64_t {grupos} * 32u, 0);
		if (g_volcados.load(std::memory_order_relaxed) < kVolcados) r->det.assign(uint64_t {grupos} * 128u, 0.0f);
	}
	bool     fr      = false, recien = false, unico = false;
	uint64_t ult_idx = ~uint64_t {0};
	const HizCpu* hz = superconjunto ? nullptr : HizCpuUsable(); // (hiz-cpu)
	thread_local MatsCopia mc; // (hiz-cpu 3) las matrices de ESTE objeto desde el fotograma de la copia
	if (hz != nullptr && !MatrizCopia(*hz, tro.Base(), cb[3], HizBase(sgpr), reinterpret_cast<const float*>(&cb[72]), mc)) hz = nullptr;
	if (hz != nullptr) r->ocl.assign(grupos, 0), r->ocl_det.assign(uint64_t {grupos} * 128u, 0.0f);
	uint32_t l0 = 0, l1 = 0, fundido = 0, valor = 0;
	// (paso 3t) La prueba de planos de todos los trozos de una vez (AVX2, igual bit a bit que Dentro()).
	thread_local std::vector<uint8_t> pre_d;
	thread_local std::vector<int8_t>  pre_p;
	thread_local std::vector<float>   pre_dp, pre_dq;
	{
		const int64_t tpl = AhoraNs();
		pre_d.resize(n_leer), pre_p.resize(n_leer), pre_dp.resize(n_leer), pre_dq.resize(n_leer);
		if (n_leer != 0) DentroLote(cb.data(), td.data(), sw, static_cast<uint32_t>(n_leer), pre_d.data(), pre_p.data(), pre_dp.data(), pre_dq.data());
		g_calc_ns[0].fetch_add(static_cast<uint64_t>(AhoraNs() - tpl), std::memory_order_relaxed);
	}
	const auto dentro_pre = [&](uint32_t i, int* plano) {
		if (pre_d[i] != 0) return true;
		*plano               = pre_p[i];
		r->dpq[2u * i]      = pre_dp[i];
		r->dpq[2u * i + 1u] = pre_dq[i];
		return false;
	};
	for (uint32_t i = 0; i < trozos; ++i) {
		if (i >= n_leer) break; // fuera de rango: dwords 0 -> mascaras 0 -> no vivo
		const uint32_t* c = td.data() + uint64_t {i} * sw;
		if ((c[14] & cb[1]) == 0 || (c[15] & cb[70]) == 0) { // +56 & cb4, +60 & cb280
			r->motivo[i] = (c[14] & cb[1]) == 0 ? 1 : 2;
			continue;
		}
		const uint32_t ii = c[12], lodt = c[13];
		if (superconjunto) {
			// (v4) Sin LOD ni instancias (los escribe la GPU, CS 62e514c79526925a): esas pruebas pasan; solo la salida 0.
			const uint32_t bit = 1u << (i & 31u), w = i >> 5u;
			(void)lodt;
			const float a0 = F(c[0]), a1 = F(c[1]), a2 = F(c[2]), a3 = F(c[3]);
			const float b0 = F(c[4]), b1 = F(c[5]), b2 = F(c[6]), b3 = F(c[7]);
			const float c0 = F(c[8]), c1 = F(c[9]), c2 = F(c[10]), c3 = F(c[11]);
			int plano = -1;
			if (!dentro_pre(i, &plano)) {
				r->motivo[i] = static_cast<uint8_t>(10 + (plano < 0 ? 0 : plano));
				continue;
			}
			r->motivo[i] = 0;
			if (Hiz(m, a0, a1, a2, a3, b0, b1, b2, b3, c0, c1, c2, c3)) r->hiz[w] |= bit;
			r->bits[0][w] |= bit;
			continue;
		}
		if (ii != ult_idx) {
			t_frontera = false;
			t_reciente = false;
			t_no_unico = false;
			const int64_t tle = AhoraNs();
			{ // (cull13) pista: par (s4) en +0/+4, registro (s8) en +24 y en el valor de vista
				bool ok_l;
				{ Pista p0(2, 0); ok_l = Dword(lod, ii, 0, &l0, leer_lod); }
				if (ok_l) { Pista p1(2, 4); ok_l = Dword(lod, ii, 4, &l1, leer_lod); }
				if (!ok_l) return Rech(RLod, MLodLeer);
				bool ok_i;
				{ Pista p2(1, 24); ok_i = Dword(inst, ii, 24, &fundido, leer_inst); }
				if (ok_i) { Pista p3(1, cb[3] << 2u); ok_i = Dword(inst, ii, cb[3] << 2u, &valor, leer_inst); }
				if (!ok_i) return Rech(RInst, MInstLeer);
			}
			g_calc_ns[3].fetch_add(static_cast<uint64_t>(AhoraNs() - tle), std::memory_order_relaxed);
			ult_idx = ii;
			fr      = t_frontera;
			recien  = t_reciente;
			unico   = !t_no_unico;
		}
		if (!r->frontera.empty()) r->frontera[i] = fr ? 1 : 0;
		if (!r->det.empty()) {
			r->det[4u * i] = F(l0), r->det[4u * i + 1u] = F(l1), r->det[4u * i + 2u] = F(fundido), r->det[4u * i + 3u] = F(valor);
		}
		const float v16 = static_cast<float>(lodt);
		const bool  s34 = F(l1) == v16;
		const bool  fund = 1.0f > F(fundido);
		// (paso 3k) Instancia dudosa (fundido en curso, par actual != anterior o cerca de un umbral): superconjunto por
		// instancia, visibles los trozos de los dos LOD del par (y los vecinos del actual si esta en la frontera), en todas
		// las salidas que cualquiera de los dos estados de fundido daria. SOBRAN si; FALTAN no.
		// (paso 3u) Tambien dudosa si su estado es joven o cambio de LOD hace poco (log 20261204-025208: FALTA REAL de
		// verificacion con la CPU estable en LOD 5 / 3 y la GPU dibujando el 4: la GPU aun en el fundido). Vecinos +-1.
		// (paso 3v) Con el LOD de la fuente unica (lo escribio la CPU y la GPU lee eso mismo) el calculo es exacto: sin
		// superconjunto.
		const bool cerca  = !unico && (fr || recien);
		const bool dudosa = !unico && (fund || l0 != l1 || cerca);
		const bool lod_ok = (fund && s34) || F(l0) == v16 ||
		                    (dudosa && (s34 || (cerca && std::fabs(F(l0) - v16) <= 1.0f) || (cerca && std::fabs(F(l1) - v16) <= 1.0f)));
		if (!lod_ok) {
			r->motivo[i] = 4;
			continue;
		}
		if (dudosa) g_inst_dudosas.fetch_add(1, std::memory_order_relaxed);
		const float a0 = F(c[0]), a1 = F(c[1]), a2 = F(c[2]), a3 = F(c[3]);
		const float b0 = F(c[4]), b1 = F(c[5]), b2 = F(c[6]), b3 = F(c[7]);
		const float c0 = F(c[8]), c1 = F(c[9]), c2 = F(c[10]), c3 = F(c[11]);
		int plano = -1;
		if (!dentro_pre(i, &plano)) {
			r->motivo[i] = static_cast<uint8_t>(10 + (plano < 0 ? 0 : plano));
			continue;
		}
		if (!(0.01f < F(valor)) && !dudosa) { // (paso 3l) dudosa: el valor de vista tambien puede estar del otro lado
			r->motivo[i] = 5;
			continue;
		}
		r->motivo[i]   = 0;
		const bool hiz = Hiz(m, a0, a1, a2, a3, b0, b1, b2, b3, c0, c1, c2, c3);
		const uint32_t bit = 1u << (i & 31u), w = i >> 5u;
		bool           vis = true; // sin HiZ: visible
		if (hiz && hz != nullptr) { // (hiz-cpu) la oclusion, conservadora
			g_hiz_cpu_probados.fetch_add(1, std::memory_order_relaxed);
			const int64_t toc = AhoraNs();
			const bool    oc  = Ocluido(*hz, m, mc, F(cb[68]), F(cb[69]), a0, a1, a2, a3, b0, b1, b2, b3, c0, c1, c2, c3, &r->ocl_det[4u * i]);
			g_calc_ns[1].fetch_add(static_cast<uint64_t>(AhoraNs() - toc), std::memory_order_relaxed);
			if (oc) {
				vis = false;
				r->ocl[w] |= bit;
				g_hiz_cpu_quitados.fetch_add(1, std::memory_order_relaxed);
			}
		}
		const bool alto = 0.99f < F(valor);
		if (hiz) r->hiz[w] |= bit;
		if (vis) r->bits[0][w] |= bit;
		if (dudosa) { // (paso 3k) union de lo que darian los dos estados (con y sin fundido) para este trozo
			if (vis) r->bits[1][w] |= bit;
			if (vis) r->bits[2][w] |= bit;
			if (vis) r->bits[3][w] |= bit;
			continue;
		}
		if (vis && alto && !fund) r->bits[1][w] |= bit;
		if (vis && ((!alto && !fund) || (fund && F(l1) != v16))) r->bits[2][w] |= bit;
		if (vis && fund && s34) r->bits[3][w] |= bit;
	}
	return -1;
}


// ===== (v6) LOD nativo, paso 1 (VERIFICAR): el CS de LOD 62e514c79526925a calculado en la CPU, en el emulador. =====
// GHIDRA: 0xa0ac90 (job XPRPreRender, antes del cull) -> 0xa1f600 por objeto: CB 0x30 (instancias = malla+0x58,
// paso de fundido, forzado, 4 tamanos de vista, ...), tabla global 0x2f0a5f8+0x678 (768 B: camara +720, escala +748,
// tamano forzado +752, LOD forzado +764) y por instancia: A = objeto+0xc0 (64 B: flags +0, n.o de LODs u16 +4, +8/+12,
// umbrales +16.., centro y radio +48), y lee y escribe objeto+0xe8 (registro de 32 B: valores por vista +0..+16, LOD +20,
// fundido +24, tamano +28) y objeto+0x70 (par de LOD actual/anterior, 8 B). Grupos de 64 hilos.
// ISA (E:\dsdump\cs_62e514c79526925a.rdna2, pc 0x0..0x320) replicada abajo, mismo orden de operaciones sin FMA.
// El estado (par de LOD y fundido) solo existe en la GPU: la CPU lleva el SUYO desde el primer LOD que ve (un par
// desconocido = -1, como lo deja el juego al crear la instancia: el shader entonces arranca sin fundido). Las entradas
// del estado con menos de kTibio actualizaciones no se usan para comparar ("tibios").
// Verificacion: el cull calculado con este LOD (salidas 0-3 completas) contra los bits de la GPU, como siempre.
constexpr uint64_t HashLod = 0x62e514c79526925aull; // 01.007.000 (E:\dsdump)
// (cascadas) El cull de cascadas de sombra 0xa20750 (5 por objeto desde 0xa0b120): CS 8a7314e3c98ff22e.
constexpr uint64_t HashCasc = 0x8a7314e3c98ff22eull;
inline std::array<std::atomic<uint64_t>, 8> g_dirs_casc {};
constexpr uint32_t kTibio  = 60;
// (paso 3b) Objeto caliente para el modo nativo: 30 LOD calculados (antes max(60, duracion del fundido) = hasta 600
// fotogramas: 7.049 culls a la GPU por "LOD frio" en el log 20261203-211711-683). El estado arranca sin fundido.
constexpr uint32_t kCaliente = 30;
// (paso 3l) Instancias a menos de 0,1 unidades de camara de un umbral: dudosas (superconjunto), fuera de la tolerancia del bloque.
constexpr float kTolMin = 0.1f;
inline std::array<std::atomic<uint64_t>, 8> g_dirs_lod {};
[[nodiscard]] inline bool EsLod(uint64_t data_addr) noexcept {
	for (auto& d: g_dirs_lod) {
		const uint64_t v = d.load(std::memory_order_relaxed);
		if (v == 0) return false;
		if (v == data_addr) return true;
	}
	return false;
}
struct Valor {
	uint32_t v = 0, edad = 0;
};
// (v7) El LOD no se veia nunca (log 20261203-111427-518: 0 dispatches): su hash no es el del volcado (0xa1f600 elige entre
// 4 programas 0x10b..0x10e de la tabla de shaders segun vista+0xc74). Se reconoce por lo que escribe: un dispatch de 64
// hilos cuyos V# s4 (par) y s8 (registro) son los que lee un cull ya visto (tabla+0 y s8 del cull). Su hash se busca en
// el mapa direccion -> hash que llena la ruta normal; solo la variante 62e514c79526925a se calcula (la ISA replicada);
// las otras se nombran una vez ("variante") para traer su ISA.
inline std::array<std::atomic<uint64_t>, 64> g_par_cull {}, g_reg_cull {};
inline uint32_t Ranura(uint64_t b) noexcept { return static_cast<uint32_t>((b >> 4u) ^ (b >> 12u)) & 63u; }
inline void NotarCull(uint64_t par, uint64_t reg) noexcept {
	if (par < 0x10000 || reg < 0x10000) return;
	g_par_cull[Ranura(par)].store(par, std::memory_order_relaxed);
	g_reg_cull[Ranura(reg)].store(reg, std::memory_order_relaxed);
}
inline std::mutex&                              g_hash_m = *new std::mutex;
inline std::unordered_map<uint64_t, uint64_t>& g_hash   = *new std::unordered_map<uint64_t, uint64_t>;
inline std::array<std::atomic<uint64_t>, 8>     g_dirs_lod_otros {};
inline std::atomic<uint64_t>                    g_lod_otros {0}, g_tro_gpu {0}, g_tro_grande {0};
inline bool EnLista(const std::array<std::atomic<uint64_t>, 8>& dirs, uint64_t a) noexcept {
	for (const auto& d: dirs) {
		const uint64_t v = d.load(std::memory_order_relaxed);
		if (v == 0) return false;
		if (v == a) return true;
	}
	return false;
}
// (v8) Volcado, una vez por programa de LOD reconocido: su codigo, su user data y sus entradas (lo hace renderCompute.cpp,
// que tiene el registro de shaders), para replicar una variante con el siguiente log.
struct Volcado {
	std::mutex               m;
	uint64_t                 addr = 0, hash = 0;
	std::array<uint32_t, 14> sgpr {};
};
inline Volcado& g_volcado = *new Volcado;
inline bool TomarVolcado(uint64_t* addr, uint64_t* hash, std::array<uint32_t, 14>* sgpr) {
	std::lock_guard lock(g_volcado.m);
	if (g_volcado.addr == 0) return false;
	*addr            = g_volcado.addr;
	*hash            = g_volcado.hash;
	*sgpr            = g_volcado.sgpr;
	g_volcado.addr   = 0;
	return true;
}
// (v9) Un dispatch traducido por la especulacion (no pasa por aqui): si es un LOD, su estado se pierde (contado).
inline std::atomic<uint64_t> g_lod_spec {0};
inline void NotaSpec(uint64_t data_addr) noexcept {
	if (EnLista(g_dirs_lod, data_addr)) g_lod_spec.fetch_add(1, std::memory_order_relaxed);
}
// Al principio de cada dispatch (solo con VERIFICAR): true = es un LOD (aprendido ahora o antes). `hash_de(addr)` = el
// hash del programa registrado en addr (0 si no se sabe).
template <typename HashDe>
inline bool ReconocerLod(uint64_t data_addr, const uint32_t* sgpr, uint32_t nsgpr, uint32_t hilos_x, HashDe&& hash_de) noexcept {
	if (EnLista(g_dirs_lod, data_addr)) return true;
	if (nsgpr < 14 || hilos_x != 64) return false;
	if (EnLista(g_dirs_lod_otros, data_addr)) {
		g_lod_otros.fetch_add(1, std::memory_order_relaxed);
		return false;
	}
	const uint64_t par = (sgpr[4] | (uint64_t {sgpr[5]} << 32u)) & 0xFFFFFFFFFFFFull;
	const uint64_t reg = (sgpr[8] | (uint64_t {sgpr[9]} << 32u)) & 0xFFFFFFFFFFFFull;
	if (par < 0x10000 || g_par_cull[Ranura(par)].load(std::memory_order_relaxed) != par ||
	    g_reg_cull[Ranura(reg)].load(std::memory_order_relaxed) != reg)
		return false;
	uint64_t hash = hash_de(data_addr);
	if (hash == 0) {
		std::lock_guard lock(g_hash_m);
		if (const auto it = g_hash.find(data_addr); it != g_hash.end()) hash = it->second;
	}
	{
		std::lock_guard lock(g_volcado.m);
		if (g_volcado.addr == 0) {
			g_volcado.addr = data_addr;
			g_volcado.hash = hash;
			std::memcpy(g_volcado.sgpr.data(), sgpr, 14 * 4);
		}
	}
	const bool nuestro = hash == HashLod;
	AprenderEn(nuestro ? g_dirs_lod : g_dirs_lod_otros, data_addr);
	std::printf("[cull-nativo] LOD reconocido por sus salidas: programa 0x%llx hash %016llx -> %s\n", static_cast<unsigned long long>(data_addr),
	            static_cast<unsigned long long>(hash),
	            nuestro ? "replica 62e514c79526925a" : "VARIANTE sin replica (falta su ISA: E:\\dsdump\\cs_<hash>.rdna2)");
	std::fflush(stdout);
	return nuestro;
}
// (v9) Estado nativo del LOD por instancia (solo el hilo aparte): mapa plano direccion del registro -> indice, y
// direccion del par -> el mismo indice (antes un unordered_map por dword: 1,1-3,8 ms/fot).
struct Est {
	uint32_t rec[8] {};
	uint32_t par[2] {};
	float    pos[4] {}; // (paso 3n) centro y radio de la instancia con que se calculo su LOD (A +48)
	uint64_t bloque = 0; // (paso 3k) registro (s8) del bloque duenno: una entrada del mapa solo vale si ese bloque la sigue cubriendo
	uint32_t edad = 0, frontera = 0xffffffffu, ventana = 120;
	uint32_t cambio = 0xffffffffu; // (paso 3u) edad del ultimo cambio de LOD (incluido el primero)
};
struct Mapa {
	std::vector<uint64_t> k;
	std::vector<uint32_t> v;
	uint64_t              n = 0;
	[[nodiscard]] static uint64_t H(uint64_t x) noexcept { return (x >> 3u) * 0x9e3779b97f4a7c15ull; }
	[[nodiscard]] const uint32_t* Buscar(uint64_t key) const noexcept {
		if (k.empty()) return nullptr;
		const uint64_t m = k.size() - 1u;
		for (uint64_t i = H(key) >> 20u & m;; i = (i + 1u) & m) {
			if (k[i] == key) return &v[i];
			if (k[i] == 0) return nullptr;
		}
	}
	void Poner(uint64_t key, uint32_t val) {
		if ((n + 1u) * 2u > k.size()) Crecer();
		const uint64_t m = k.size() - 1u;
		for (uint64_t i = H(key) >> 20u & m;; i = (i + 1u) & m) {
			if (k[i] == key) {
				v[i] = val;
				return;
			}
			if (k[i] == 0) {
				k[i] = key;
				v[i] = val;
				++n;
				return;
			}
		}
	}
	void Crecer() {
		std::vector<uint64_t> ok = std::move(k);
		std::vector<uint32_t> ov = std::move(v);
		const uint64_t        c  = ok.empty() ? (uint64_t {1} << 16u) : ok.size() * 2u;
		k.assign(c, 0);
		v.assign(c, 0);
		n = 0;
		for (uint64_t i = 0; i < ok.size(); ++i)
			if (ok[i] != 0) Poner(ok[i], ov[i]);
	}
	void Vaciar() {
		k.clear();
		v.clear();
		n = 0;
	}
};
inline std::vector<Est>& g_est     = *new std::vector<Est>;
inline Mapa&             g_por_reg = *new Mapa;
inline Mapa&             g_por_par = *new Mapa;
// (v9) Bloques: base del registro del dispatch (s8) -> primer indice; las instancias de un objeto son contiguas.
struct Bloque {
	uint32_t primero = 0, n = 0;
	uint64_t par     = 0;
	uint32_t transicion = 0;
	uint32_t rs = 32, ps = 8; // (paso 3k) strides del registro y del par
	int64_t  ult_ns = 0;      // (paso 3k) ultimo LOD calculado
	float    tol = 0.0f;
	int64_t  unico_ns = 0; // (paso 3v) su LOD lo calculo la CPU en el envio y lo escribio en la memoria del juego (fuente unica)
	uint32_t as = 64; // (paso 3n) stride de A      // (paso 3l) cuanto puede moverse la camara sin cambiar el LOD ni el valor de vista de ninguna instancia no dudosa // (paso 3j) instancias con fundido en curso, par actual != anterior o cerca de un umbral
	uint64_t a       = 0; // (paso 3g) V# A del LOD (s0 = objeto+0xc0): lo escribe la CPU del juego; la GPU solo lo lee
	uint32_t actualizaciones = 0; // (paso 2) LOD de este objeto calculados (todas sus instancias a la vez)
	uint32_t ventana         = 120;
	uint64_t version         = 0; // (cull16) cambia cuando cambia algo que un cull lee de sus Est (rec 0-6, par, banderas)
};
// (cull16) Version global de los bloques y epoca de los mapas direccion -> Est (un bloque nuevo o vaciado la sube: las
// entradas de la cache por objeto dejan de valer todas).
inline std::atomic<uint64_t> g_ver_seq {0}, g_mapa_epoca {1};
// (paso 2) El estado del LOD lo escribe el hilo aparte (exclusivo) y lo leen los culls (compartido).
inline std::shared_mutex& g_estado_sm = *new std::shared_mutex;
inline std::atomic<uint64_t> g_lod_enviados {0}, g_lod_hechos {0};
inline std::unordered_map<uint64_t, Bloque>& g_bloques = *new std::unordered_map<uint64_t, Bloque>;
// (paso 3d) Par del LOD (V# s4 = objeto+0x70) -> registro (s8 = objeto+0xe8) del LOD que lo escribe. El cull lee el par en
// tabla+0 y el registro en s8 (cs_f133d4a008c3259d pc 0xc4/0xd0 y 0xd8); log 20261203-214241: en 6783 culls el par de tabla+0
// NO es el s4 del LOD de su s8 (otro objeto con el mismo registro): hay que mirar el LOD duenno de CADA bufer.
inline std::unordered_map<uint64_t, uint64_t>& g_reg_de_par = *new std::unordered_map<uint64_t, uint64_t>;
inline std::atomic<uint64_t> g_par_ajeno_ok {0}, g_s8_es_a {0};
// (paso 3j) Camara del LOD (tabla global 0x2f0a5f8+0x678: +720 posicion, +748 escala y forzado, +764 LOD forzado) al ENVIAR
// (la replica de la CPU) frente a al TRADUCIR (lo que lee la GPU), por registro (s8) del LOD. Log 233158 y anteriores:
// FALTAN REALES "LOD [completo]" con par N/N y fundido 1 (la CPU sin transicion y la GPU en otro LOD). Regla segura: un
// objeto va a nativo solo si en los ultimos 300 ms su camara no cambio entre envios ni entre envio y traduccion.
struct CamLod {
	float   envio[6] {}, render[6] {};
	int64_t t_cambio = 0, inseguro_hasta = 0; // (escala / forzado / LOD forzado distintos: duro)
	bool    hay_envio = false;
	// (paso 3l) Lo que se movio la posicion (entre envios y entre envio y traduccion), maximo en la ventana actual y la previa
	// de 300 ms: con la camara quieta el juego la balancea ~1 cm por fotograma (log 20261204-000615).
	float   dmax_cur = 0.0f, dmax_prev = 0.0f;
	uint64_t a_hash = 0; int64_t a_inseguro = 0; // (paso 3n) A (instancias) al enviar; distinta al traducir: inseguro 300 ms
	int64_t t_ventana = 0;
	void Mov(float d, int64_t ahora) {
		if (ahora - t_ventana > 300'000'000ll) {
			dmax_prev = dmax_cur, dmax_cur = 0.0f, t_ventana = ahora;
		}
		dmax_cur = std::max(dmax_cur, d);
	}
};
inline float DistCam(const float* a, const float* b) noexcept {
	const float dx = a[0] - b[0], dy = a[1] - b[1], dz = a[2] - b[2];
	return std::sqrt(dx * dx + dy * dy + dz * dz);
}
inline bool DuroCam(const float* a, const float* b) noexcept { return std::memcmp(a + 3, b + 3, 12) != 0; }
inline std::mutex&                               g_cam_m = *new std::mutex;
inline std::unordered_map<uint64_t, CamLod>&      g_cam   = *new std::unordered_map<uint64_t, CamLod>;
inline std::atomic<uint64_t>                     g_cam_carrera {0}, g_cam_mov {0}, g_no_seguro {0}, g_cam_fuera_tol {0};
inline void CamDe(const uint8_t* g768, float c[6]) noexcept {
	std::memcpy(c, g768 + 720, 12);
	std::memcpy(c + 3, g768 + 748, 8);
	std::memcpy(c + 5, g768 + 764, 4);
}
// (paso 3n) Hash rapido de A (lo que cambia si el juego mueve una instancia entre el envio y la ejecucion).
inline uint64_t HashA(const uint8_t* d, uint64_t n) noexcept {
	uint64_t h = n, w = 0;
	for (uint64_t i = 0; i + 8 <= n; i += 8) {
		std::memcpy(&w, d + i, 8);
		h = (h ^ w) * 0x9e3779b97f4a7c15ull;
	}
	return h;
}
inline std::atomic<uint64_t> g_a_movida {0};
inline void AEnvio(uint64_t reg, uint64_t h) {
	std::lock_guard lock(g_cam_m);
	g_cam[reg].a_hash = h;
}
inline void ARender(uint64_t reg, uint64_t h) {
	std::lock_guard lock(g_cam_m);
	const auto it = g_cam.find(reg);
	if (it == g_cam.end() || it->second.a_hash == 0) return;
	if (it->second.a_hash != h) {
		it->second.a_inseguro = AhoraNs() + 300'000'000ll;
		g_a_movida.fetch_add(1, std::memory_order_relaxed);
	}
}
inline void CamEnvio(uint64_t reg, const uint8_t* g768) {
	float c[6];
	CamDe(g768, c);
	std::lock_guard lock(g_cam_m);
	if (g_cam.size() > 65536) g_cam.clear();
	auto&         e     = g_cam[reg];
	const int64_t ahora = AhoraNs();
	if (e.hay_envio) {
		if (DuroCam(e.envio, c)) e.t_cambio = ahora;
		const float d = DistCam(e.envio, c);
		e.Mov(d, ahora);
		if (d > 0.0f) g_cam_mov.fetch_add(1, std::memory_order_relaxed);
	}
	std::memcpy(e.envio, c, sizeof(c));
	e.hay_envio = true;
}
inline void CamRender(uint64_t reg, const uint8_t* g768) {
	float c[6];
	CamDe(g768, c);
	std::lock_guard lock(g_cam_m);
	const auto it = g_cam.find(reg);
	if (it == g_cam.end()) return;
	std::memcpy(it->second.render, c, sizeof(c));
	const int64_t ahora = AhoraNs();
	if (DuroCam(it->second.envio, c)) it->second.inseguro_hasta = ahora + 300'000'000ll;
	const float d = DistCam(it->second.envio, c);
	it->second.Mov(d, ahora);
	if (d > 0.0f) g_cam_carrera.fetch_add(1, std::memory_order_relaxed);
}
// true = el LOD de este registro no puede diferir del de la GPU (camara quieta y la misma al enviar y al traducir).
// (paso 3l) Y lo que se movio la posicion en los ultimos 300-600 ms es menor que la tolerancia del bloque (`tol`: ninguna
// instancia no dudosa cambia de LOD ni de valor de vista con ese movimiento).
[[nodiscard]] inline bool LodSeguro(uint64_t reg, float tol) {
	std::lock_guard lock(g_cam_m);
	const auto it = g_cam.find(reg);
	if (it == g_cam.end() || !it->second.hay_envio) return false;
	const int64_t ahora = AhoraNs();
	const float   d     = std::max(it->second.dmax_cur, it->second.dmax_prev);
	const bool    ok    = ahora >= it->second.inseguro_hasta && ahora - it->second.t_cambio >= 300'000'000ll && d < tol &&
	                ahora >= it->second.a_inseguro;
	if (!ok && d >= tol) g_cam_fuera_tol.fetch_add(1, std::memory_order_relaxed);
	return ok;
}
// (cull17) Bloque listo para el modo nativo: caliente (kCaliente LOD replicados) o con su LOD UNICO reciente (< 100 ms): la CPU
// calculo su estado en el envio, lo escribio en la memoria del juego y el render salto el dispatch de la GPU, asi que GPU y
// CPU leen el MISMO estado desde el primer LOD (el "frio" solo protegia la replica de un estado que llevaba la GPU).
// (cull17) Culls que ya no esperan a calentarse (su LOD es el unico de la CPU: el mismo estado lo lee la GPU).
inline std::atomic<uint64_t> g_frio_unico {0};
[[nodiscard]] inline bool Templado(const Bloque& b, bool contar) noexcept {
	if (b.actualizaciones >= kCaliente) return true;
	if (b.unico_ns == 0 || AhoraNs() - b.unico_ns >= 100'000'000ll) return false;
	if (contar) g_frio_unico.fetch_add(1, std::memory_order_relaxed);
	return true;
}
// (paso 3c) Por que un objeto esta "frio": volcado de los primeros por ventana.
inline std::atomic<uint32_t> g_frio_volc {0};
inline std::atomic<uint64_t> g_frio_sin_bloque {0}, g_frio_par {0}, g_frio_pocas {0}, g_bloque_reinicios {0};
inline void NotaFrio(uint64_t reg, uint64_t par_cull, const Bloque* bl, bool par_sin_lod = false, const Bloque* bp = nullptr,
                     uint64_t reg_bp = 0) {
	if (bp == nullptr && par_sin_lod && g_frio_volc.load(std::memory_order_relaxed) < 5)
		std::printf("[cull-nativo-ab] FRIO par: el par 0x%llx no es el s4 de ningun LOD visto (registro 0x%llx: par 0x%llx, A 0x%llx)\n",
		            static_cast<unsigned long long>(par_cull), static_cast<unsigned long long>(reg),
		            static_cast<unsigned long long>(bl ? bl->par : 0), static_cast<unsigned long long>(bl ? bl->a : 0));
	if (bp != nullptr && g_frio_volc.load(std::memory_order_relaxed) < 5)
		std::printf("[cull-nativo-ab] FRIO par: el par 0x%llx (tabla+0) lo escribe el LOD del registro 0x%llx (%s): instancias %u, "
		            "LOD calculados %u (minimo %u)\n",
		            static_cast<unsigned long long>(par_cull), static_cast<unsigned long long>(reg_bp), reg_bp == reg ? "el mismo" : "OTRO",
		            bp->n, bp->actualizaciones, kCaliente);
	(bl == nullptr ? g_frio_sin_bloque : par_sin_lod ? g_frio_par : g_frio_pocas).fetch_add(1, std::memory_order_relaxed);
	if (g_frio_volc.fetch_add(1, std::memory_order_relaxed) < 5)
		std::printf("[cull-nativo-ab] FRIO: registro 0x%llx (s8 del cull), par 0x%llx (tabla+0) | LOD visto: %s, par del LOD 0x%llx, "
		            "instancias %u, LOD calculados %u\n",
		            static_cast<unsigned long long>(reg), static_cast<unsigned long long>(par_cull), bl ? "si" : "NUNCA",
		            static_cast<unsigned long long>(bl ? bl->par : 0), bl ? bl->n : 0u, bl ? bl->actualizaciones : 0u);
}
inline std::atomic<uint64_t> g_casc_calc {0}, g_casc_rech {0}, g_casc_ns {0}, g_casc_faltan {0}, g_casc_cmp {0}, g_casc_s8_cpu {0},
    g_casc_s8_gpu {0}, g_muestreo_c {0};
inline std::atomic<uint64_t> g_lod_disp {0}, g_lod_inst {0}, g_lod_ns {0}, g_lod_rech {0}, g_cull_completo {0}, g_cull_tibio {0},
    g_cull_super {0}, g_faltan_frontera {0}, g_faltan_reales {0}, g_tro_obsoletos {0};
// Lectura del cull de un registro o un par (n bytes en `at`) desde el estado nativo.
// (paso 3k) Una entrada del mapa (direccion -> Est) solo vale si el bloque duenno de ese Est sigue existiendo, lo cubre en
// esa misma direccion (el arena del juego reutiliza direcciones: quedaban entradas de objetos viejos, un LOD "estable" de
// OTRO objeto: las FALTAN "LOD [completo]" par N/N fundido 1 de los logs 3c-3h) y calculo su LOD hace menos de 250 ms.
[[nodiscard]] inline bool EstVale(uint32_t idx, uint64_t base_entrada, bool es_par) {
	if (idx >= g_est.size()) return false;
	// (paso 3o) Cache del ultimo bloque y una sola lectura del reloj por calculo (log 20261204-011709: el grupo de hilos
	// paso de 0,087 a 0,236 ms por cull nativo con una busqueda en g_bloques y un reloj por lectura de estado).
	const uint64_t key = g_est[idx].bloque;
	const Bloque*  bp  = nullptr;
	if (key == t_ev_key && t_ev_b != nullptr) bp = static_cast<const Bloque*>(t_ev_b);
	else {
		const auto it = g_bloques.find(key);
		if (it == g_bloques.end()) {
			g_ev_fallo[0].fetch_add(1, std::memory_order_relaxed);
			return false;
		}
		bp = &it->second, t_ev_key = key, t_ev_b = bp;
	}
	const Bloque& b = *bp;
	if (idx < b.primero || idx - b.primero >= b.n) {
		g_ev_fallo[1].fetch_add(1, std::memory_order_relaxed);
		return false;
	}
	const uint64_t k = idx - b.primero;
	const uint64_t esperado = es_par ? b.par + k * b.ps : g_est[idx].bloque + k * b.rs;
	if (esperado != base_entrada) {
		g_ev_fallo[2].fetch_add(1, std::memory_order_relaxed);
		return false;
	}
	// (paso 3r) Vivo: su LOD calculado en los ultimos 5 s (antes 250 ms). Log 20261204-021343: el objeto grande de cada
	// fotograma fallaba siempre la lectura del LOD en la muestra ("LOD lectura" 247 = sus 247 DCB) y nunca se media su
	// HiZ: 0 DCB limpios. La seguridad la da que el bloque siga cubriendo esa direccion (el arena reutilizado reescribe las
	// entradas); el modo nativo ademas exige sus bloques calientes al decidir.
	if (t_ev_ahora == 0) t_ev_ahora = AhoraNs();
	if (t_ev_ahora - b.ult_ns >= 5'000'000'000ll) {
		g_ev_fallo[3].fetch_add(1, std::memory_order_relaxed);
		return false;
	}
	if (t_ev_ahora - b.unico_ns >= 100'000'000ll) t_no_unico = true;
	if (t_rec) { // (cull16) el bloque, para la cache por objeto
		bool ya = false;
		for (uint32_t q = 0; q < t_rec_n && !ya; ++q) ya = t_rec_bl[q] == key;
		if (!ya) {
			if (t_rec_n < 8) t_rec_bl[t_rec_n++] = key;
			else t_rec_no = true;
		}
	}
	return true;
}
// (paso 3o) Al empezar cada calculo (con g_estado_sm tomado): la cache de EstVale no sobrevive entre calculos.
inline void EstValeNuevo() noexcept { t_ev_ahora = 0, t_ev_key = ~0ull, t_ev_b = nullptr, t_memo_ok = false; }
// (cull13) Pista del llamador: en que mapa y a que desplazamiento del registro/par cae la lectura (Calcular y
// CalcularCascada lo saben: indice * stride + desplazamiento). Log 20261208-060019: "estado del LOD" 875 ms / 5 s en el
// grupo (65 % del calculo principal) por probar hasta 8 + 2 claves en mapas de 64 K+ entradas (fallos de cache) en cada
// dword. Con la pista: 1 sola busqueda; si falla, la busqueda completa de siempre. 3 = no es estado (A de la cascada).
// (cull13: t_pista_mapa / Pista, arriba)
inline bool TomarEstadoDe(const Est& e, const uint32_t* src, uint64_t o, void* out, uint64_t n) {
	std::memcpy(out, reinterpret_cast<const uint8_t*>(src) + o, n);
	if (e.edad < std::max(kTibio, e.ventana)) t_tibio = true;
	if (e.frontera != 0xffffffffu && e.edad - e.frontera < e.ventana) t_frontera = true;
	if (e.edad < std::max(kTibio, e.ventana) + 8u || (e.cambio != 0xffffffffu && e.edad - e.cambio < 2u * e.ventana + 8u)) t_reciente = true;
	return true;
}
inline bool TomarEstado(uint64_t at, void* out, uint64_t n) {
	if (t_pista_mapa == 3) return false;
	if (t_pista_mapa == 1 || t_pista_mapa == 2) {
		const bool     es_par = t_pista_mapa == 2;
		const uint64_t o      = t_pista_off;
		if (o + n <= (es_par ? 8u : 32u) && at >= o) {
			// (cull16) Memo: la segunda lectura del mismo registro / par (misma instancia) sin otra busqueda ni EstVale.
			if (t_memo_ok && t_memo_mapa == t_pista_mapa && t_memo_base == at - o) {
				g_memo_aciertos.fetch_add(1, std::memory_order_relaxed);
				if (t_memo_nu) t_no_unico = true;
				const Est& e = g_est[t_memo_idx];
				return TomarEstadoDe(e, es_par ? e.par : e.rec, o, out, n);
			}
			if (const uint32_t* i = (es_par ? g_por_par : g_por_reg).Buscar(at - o)) {
				const bool nu0 = t_no_unico;
				t_no_unico     = false;
				if (!EstVale(*i, at - o, es_par)) {
					t_no_unico = nu0;
					g_est_viejo.fetch_add(1, std::memory_order_relaxed);
					return false;
				}
				t_memo_ok = true, t_memo_mapa = t_pista_mapa, t_memo_base = at - o, t_memo_idx = *i, t_memo_nu = t_no_unico;
				t_no_unico = nu0 || t_no_unico;
				const Est& e = g_est[*i];
				return TomarEstadoDe(e, es_par ? e.par : e.rec, o, out, n);
			}
		}
		g_pista_falla.fetch_add(1, std::memory_order_relaxed);
	}
	for (uint64_t o = 0; o + n <= 32u; o += 4u)
		if (const uint32_t* i = g_por_reg.Buscar(at - o)) {
			if (!EstVale(*i, at - o, false)) {
				g_est_viejo.fetch_add(1, std::memory_order_relaxed);
				return false;
			}
			const Est& e = g_est[*i];
			std::memcpy(out, reinterpret_cast<const uint8_t*>(e.rec) + o, n);
			if (e.edad < std::max(kTibio, e.ventana)) t_tibio = true;
			if (e.frontera != 0xffffffffu && e.edad - e.frontera < e.ventana) t_frontera = true;
			if (e.edad < std::max(kTibio, e.ventana) + 8u || (e.cambio != 0xffffffffu && e.edad - e.cambio < 2u * e.ventana + 8u)) t_reciente = true;
			return true;
		}
	for (uint64_t o = 0; o + n <= 8u; o += 4u)
		if (const uint32_t* i = g_por_par.Buscar(at - o)) {
			if (!EstVale(*i, at - o, true)) {
				g_est_viejo.fetch_add(1, std::memory_order_relaxed);
				return false;
			}
			const Est& e = g_est[*i];
			std::memcpy(out, reinterpret_cast<const uint8_t*>(e.par) + o, n);
			if (e.edad < std::max(kTibio, e.ventana)) t_tibio = true;
			if (e.frontera != 0xffffffffu && e.edad - e.frontera < e.ventana) t_frontera = true;
			if (e.edad < std::max(kTibio, e.ventana) + 8u || (e.cambio != 0xffffffffu && e.edad - e.cambio < 2u * e.ventana + 8u)) t_reciente = true;
			return true;
		}
	return false;
}
inline float Margen(float a, float b) noexcept {
	const float d = std::fabs(a - b), m = std::max(std::fabs(a), std::fabs(b));
	return m > 0.0f ? d / m : d;
}
inline uint32_t U(float f) noexcept {
	uint32_t u;
	std::memcpy(&u, &f, 4);
	return u;
}
// (cull16) Las 3 banderas que TomarEstadoDe saca de un Est (tibio, frontera, reciente): lo que ve un cull, ademas de rec / par.
[[nodiscard]] inline uint32_t BanderasEst(const Est& e) noexcept {
	uint32_t f = 0;
	if (e.edad < std::max(kTibio, e.ventana)) f |= 1u;
	if (e.frontera != 0xffffffffu && e.edad - e.frontera < e.ventana) f |= 2u;
	if (e.edad < std::max(kTibio, e.ventana) + 8u || (e.cambio != 0xffffffffu && e.edad - e.cambio < 2u * e.ventana + 8u)) f |= 4u;
	return f;
}
// La replica del shader de LOD sobre una instantanea (sgpr: s0-3 A, s4-7 par, s8-11 registro, s12-13 tabla).
template <typename Leer, typename Puntero>
inline bool Lod(const uint32_t* sgpr, uint32_t grupos, Leer&& leer, Puntero&& puntero) {
#if defined(__clang__)
#pragma clang fp contract(off)
#endif
	Vs A, P, R;
	std::memcpy(A.f, sgpr + 0, 16);
	std::memcpy(P.f, sgpr + 4, 16);
	std::memcpy(R.f, sgpr + 8, 16);
	const uint64_t    tabla_at = (sgpr[12] | (uint64_t {sgpr[13]} << 32u)) & 0xFFFFFFFFFFFFull;
	std::array<Vs, 2> t {};
	std::array<uint32_t, 10>  cb {};
	std::array<uint32_t, 192> g {};
	if (tabla_at < 0x10000 || !leer(tabla_at, t.data(), sizeof(t)) || !leer(t[0].Base(), cb.data(), sizeof(cb)) ||
	    !leer(t[1].Base(), g.data(), sizeof(g)))
		return false;
	const uint32_t n = cb[0];
	if (n > uint64_t {grupos} * 64u || A.Stride() < 64 || R.Stride() < 32 || P.Stride() < 8 || R.Base() < 0x10000 || P.Base() < 0x10000)
		return false;
	// A de una vez (antes una busqueda en la instantanea por dword).
	const uint64_t  na = std::min<uint64_t>(n, A.Records());
	const uint32_t  aw = A.Stride() / 4u;
	const uint32_t* ad = na != 0 ? static_cast<const uint32_t*>(puntero(A.Base(), na * A.Stride())) : nullptr;
	if (na != 0 && ad == nullptr) return false;
	const uint64_t ad_n = na * aw;
	const auto     a    = [&](uint32_t i, uint32_t off) -> uint32_t {
        if (i >= na) return 0;
        const uint64_t w = uint64_t {i} * aw + off / 4u;
        return w < ad_n ? ad[w] : 0u;
	};
	// Bloque del objeto: n registros contiguos de Est (los indices por registro y por par, solo al crearlo).
	Bloque& bl    = g_bloques[R.Base()];
	bl.a          = A.Base();
	bl.as         = A.Stride();
	bool    nuevo_bloque = false;
	if (bl.n != n || bl.par != P.Base()) {
		bl.primero = static_cast<uint32_t>(g_est.size());
		bl.n       = n;
		if (bl.par != 0) g_reg_de_par.erase(bl.par);
		bl.par     = P.Base();
		g_reg_de_par[bl.par] = R.Base();
		bl.rs = R.Stride(), bl.ps = P.Stride();
		g_est.resize(g_est.size() + n);
		for (uint32_t i = 0; i < n; ++i) {
			g_est[bl.primero + i].bloque = R.Base();
			g_por_reg.Poner(R.Base() + uint64_t {i} * R.Stride(), bl.primero + i);
			g_por_par.Poner(P.Base() + uint64_t {i} * P.Stride(), bl.primero + i);
		}
		nuevo_bloque = true;
		g_mapa_epoca.fetch_add(1, std::memory_order_relaxed); // (cull16) direcciones -> Est cambiadas
		if (bl.actualizaciones != 0) g_bloque_reinicios.fetch_add(1, std::memory_order_relaxed);
		bl.actualizaciones = 0;
	}
	++bl.actualizaciones;
	bl.ult_ns = AhoraNs();
	uint32_t trans = 0;
	bool     cambio_bl = nuevo_bloque; // (cull16)
	float    tol_min = 1e30f, tol_i = 1e30f;
	const float   cx = F(g[180]), cy = F(g[181]), cz = F(g[182]), esc = F(g[187]), forz = F(g[188]);
	const int32_t lod_forz = static_cast<int32_t>(g[191]);
	const float   paso     = F(cb[1]);
	const uint32_t ventana = paso > 0.0f ? static_cast<uint32_t>(std::min(600.0f, 1.0f / paso + 3.0f)) : 600u;
	bl.ventana             = ventana;
	const float inv4 = 1.0f / F(cb[4]), inv5 = 1.0f / F(cb[5]), inv6 = 1.0f / F(cb[6]), inv7 = 1.0f / F(cb[7]), inv8 = 1.0f / F(cb[8]);
	for (uint32_t i = 0; i < n; ++i) {
		const float    x = F(a(i, 48)), y = F(a(i, 52)), z = F(a(i, 56)), rad = F(a(i, 60));
		const uint32_t nl = a(i, 4) & 0xffffu;
		const float    dx = x - cx, dy = y - cy, dz = z - cz, v1 = esc * rad;
		float          d2 = dx * dx;
		d2              = d2 + dy * dy;
		d2              = d2 + dz * dz;
		const float tam = forz > 0.0f ? forz : v1 * (1.0f / std::sqrt(d2));
		const uint32_t nm1 = (nl + 0xffffu) & 0xffffu;
		uint32_t       k = 0;
		float          margen = 1.0f; // (v9) lo cerca que estuvo cada comparacion de cambiar (V_RSQ/V_RCP de la GPU son aproximados)
		for (;; ++k) {
			if (!(k < nm1)) break;
			const float thr = F(a(i, 16 + 4 * k));
			margen          = std::min(margen, Margen(tam, thr));
			if (tam >= thr) break;
		}
		const float dist  = std::sqrt(d2);
		const float cb2   = F(cb[2]);
		const float w0    = cb2 > 0.0f ? cb2 : F(a(i, 8));
		const float a12   = F(a(i, 12));
		float       r10   = rad * inv4;
		float       r11   = rad * inv5;
		float       r12   = rad * inv6;
		float       r13   = rad * inv7;
		r10 = 1080.0f * r10, r11 = 1080.0f * r11, r12 = 1080.0f * r12, r13 = 1080.0f * r13;
		margen = std::min({margen, Margen(r10, a12), Margen(r11, a12), Margen(r12, a12), Margen(r13, a12)});
		const float v1b = r10 < a12 ? 0.0f : 1.0f, v11 = r11 < a12 ? 0.0f : 1.0f, v10 = r12 < a12 ? 0.0f : 1.0f,
		            v12 = r13 < a12 ? 0.0f : 1.0f;
		float w = 1.0f / w0;
		w       = esc * w;
		uint32_t lod = lod_forz >= 0 ? static_cast<uint32_t>(lod_forz) : k;
		lod          = std::min<uint32_t>(lod, nl - 1u);
		float t2     = -rad * w + dist;
		float tt     = inv8 * t2;
		tt           = std::isnan(tt) ? 0.0f : std::min(1.0f, std::max(0.0f, tt));
		const float v0  = -tt * F(cb[9]) + F(cb[9]);
		margen = std::min({margen, Margen(v0, 0.01f), Margen(v0, 0.99f)}); // (los umbrales del cull)
		// (paso 3l) Distancia que puede moverse la camara sin cruzar ningun umbral (cota inferior): el tamano va con 1/dist
		// (umbral de LOD a margen relativo -> margen*dist) y el valor de vista v0 con pendiente cb9*inv8 por unidad.
		{
			float ti = 1e30f;
			if (forz <= 0.0f) {
				float ml = 1.0f;
				for (uint32_t q = 0; q < nm1; ++q) ml = std::min(ml, Margen(tam, F(a(i, 16 + 4 * q))));
				ti = std::min(ti, ml * dist);
			}
			const float pend = std::fabs(F(cb[9]) * inv8);
			if (pend > 0.0f) ti = std::min(ti, std::min(std::fabs(v0 - 0.01f), std::fabs(v0 - 0.99f)) / pend);
			tol_i = ti;
		}
		const float lodf = static_cast<float>(lod);
		const bool nuevo = nuevo_bloque;
		Est&       e     = g_est[bl.primero + i];
		uint32_t   ant_rec[7], ant_par[2]; // (cull16) para la version del bloque
		std::memcpy(ant_rec, e.rec, sizeof(ant_rec));
		std::memcpy(ant_par, e.par, sizeof(ant_par));
		const uint32_t ant_band = BanderasEst(e);
		e.pos[0] = x, e.pos[1] = y, e.pos[2] = z, e.pos[3] = rad;
		e.rec[0]   = U(v0);
		e.rec[1]   = U(std::fmin(v1b, v0));
		e.rec[2]   = U(std::fmin(v11, v0));
		e.rec[3]   = U(std::fmin(v10, v0));
		e.rec[4]   = U(std::fmin(v12, v0));
		if ((a(i, 0) & 1u) != 0) {
			const float cur  = nuevo ? -1.0f : F(e.par[0]);
			const float fade = nuevo ? 1.0f : F(e.rec[6]);
			if (cur != lodf) {
				e.cambio = e.edad;
				if (cur != -1.0f) {
					e.par[0] = U(lodf);
					e.par[1] = U(cur);
					e.rec[6] = U(1.0f - fade);
				} else {
					e.rec[6] = U(1.0f);
					e.par[0] = e.par[1] = U(lodf);
				}
			} else {
				e.rec[6] = U(std::fmin(1.0f, paso + fade));
			}
			e.rec[7] = U(tam);
			e.rec[5] = U(lodf);
		} else {
			e.rec[5] = U(lodf);
			e.rec[6] = U(1.0f);
			e.rec[7] = U(tam);
			e.par[0] = e.par[1] = U(lodf);
		}
		++e.edad;
		e.ventana = ventana;
		if (margen < 1e-4f || tol_i < kTolMin) e.frontera = e.edad; // (paso 3l) cerca de un umbral: dudosa (superconjunto)
		else tol_min = std::min(tol_min, tol_i);
		if (F(e.rec[6]) < 1.0f || e.par[0] != e.par[1] || (e.frontera != 0xffffffffu && e.edad - e.frontera < e.ventana)) ++trans;
		if (!cambio_bl && (std::memcmp(ant_rec, e.rec, sizeof(ant_rec)) != 0 || std::memcmp(ant_par, e.par, sizeof(ant_par)) != 0 || ant_band != BanderasEst(e)))
			cambio_bl = true;
	}
	if (cambio_bl || bl.version == 0) bl.version = g_ver_seq.fetch_add(1, std::memory_order_relaxed) + 1; // (cull16)
	bl.transicion = trans;
	bl.tol        = 0.5f * tol_min;
	g_lod_inst.fetch_add(n, std::memory_order_relaxed);
	if (g_est.size() > 2'000'000) { // (tope de memoria: se vuelve a calentar)
		g_mapa_epoca.fetch_add(1, std::memory_order_relaxed); // (cull16)
		g_est.clear();
		g_bloques.clear();
		g_reg_de_par.clear();
		g_por_reg.Vaciar();
		g_por_par.Vaciar();
	}
	return true;
}
inline void Aprender(uint64_t data_addr, uint64_t hash) noexcept {
	if (data_addr == 0 || !Verificar()) return;
	if (hash == HashCasc) AprenderEn(g_dirs_casc, data_addr);
	{
		std::lock_guard lock(g_hash_m);
		if (g_hash.size() < 65536) g_hash[data_addr] = hash;
	}
	if (hash == HashCull) AprenderEn(g_dirs, data_addr);
	else if (hash == HashLod) AprenderEn(g_dirs_lod, data_addr);
}

// ===== (cascadas) Replica de cs_8a7314e3c98ff22e (0xa20750), ISA E:\dsdump pc 0x0..0x308. =====
// GHIDRA 0xa20750: 2 salidas de ceil(trozos/32) u32 del arena 0x2f64408 -> fila objeto*0x2d0: slot 4+cascada (+0x20) y
// 0x18+cascada (+0xc0); CB 0x160 (lee 284 B: +0 trozos, +4 mascara de pase, +8 planos, +12 vista, +16.. planos, +280 modo);
// enlaza +0x48 (instancia 160 B), +0x70 (registro del LOD), +0xe8 (par del LOD), +0x98 (trozos), +0xc0 (A).
// User data: s0-3 = registro (valor de la vista en +vista*4), s4-7 = trozos (64 B), s8-11 = bufer del u16 en +6 por
// instancia comparado con el LOD del trozo (+52), s12-13 = tabla (+0 salida 0, +16 salida 1, +32 CB). Sin HiZ.
// Por trozo: mascaras +56/+60, u16 == LOD, segmento de la caja contra los planos (el mismo calculo que el principal,
// Dentro), y valor > 0.01: salida 0 = valor > 0.99, salida 1 = valor <= 0.99.
// El bufer de s8 se lee de la memoria del juego si la GPU no lo escribio; si si, del estado del LOD nativo (si es el par).
template <typename Leer>
[[nodiscard]] inline int CalcularCascada(const uint32_t* sgpr, uint32_t grupos, Resultado* r, uint64_t sal[2], Leer&& leer) {
#if defined(__clang__)
#pragma clang fp contract(off)
#endif
	Vs reg, tro, s8;
	std::memcpy(reg.f, sgpr + 0, 16);
	std::memcpy(tro.f, sgpr + 4, 16);
	std::memcpy(s8.f, sgpr + 8, 16);
	const uint64_t    tabla_at = (sgpr[12] | (uint64_t {sgpr[13]} << 32u)) & 0xFFFFFFFFFFFFull;
	std::array<Vs, 3> t {};
	if (tabla_at < 0x10000 || !leer(tabla_at, t.data(), sizeof(t))) return RTabla;
	sal[0] = t[0].Base();
	sal[1] = t[1].Base();
	std::array<uint32_t, 88> cb {};
	if (t[2].Base() < 0x10000 || !leer(t[2].Base(), cb.data(), 284)) return RCb;
	const uint32_t trozos = cb[0];
	if (trozos == 0 || (trozos + 31u) / 32u != grupos || tro.Stride() < 64 || cb[2] > 16) return RForma;
	r->palabras = grupos;
	for (auto& b: r->bits) b.assign(grupos, 0);
	r->hiz.assign(grupos, 0);
	r->motivo.assign(uint64_t {grupos} * 32u, 3);
	r->dpq.assign(uint64_t {grupos} * 64u, 0.0f);
	r->frontera.assign(uint64_t {grupos} * 32u, 0);
	r->cb_at    = t[2].Base();
	r->cb       = cb;
	r->cb_bytes = 284;
	r->completo = true;
	r->cascada  = true;
	const uint64_t n_leer = std::min<uint64_t>(trozos, tro.Records());
	thread_local std::vector<uint32_t> td;
	td.assign(n_leer * tro.Stride() / 4u, 0);
	if (n_leer != 0 && !leer(tro.Base(), td.data(), n_leer * tro.Stride())) return RTrozos;
	const uint32_t sw = tro.Stride() / 4u;
	// (cull13) Planos de todos los trozos de una vez (AVX2, igual bit a bit que Dentro()), como en el principal.
	thread_local std::vector<uint8_t> cpre_d;
	thread_local std::vector<int8_t>  cpre_p;
	thread_local std::vector<float>   cpre_dp, cpre_dq;
	cpre_d.resize(n_leer), cpre_p.resize(n_leer), cpre_dp.resize(n_leer), cpre_dq.resize(n_leer);
	if (n_leer != 0) DentroLote(cb.data(), td.data(), sw, static_cast<uint32_t>(n_leer), cpre_d.data(), cpre_p.data(), cpre_dp.data(), cpre_dq.data());
	uint64_t ult = ~uint64_t {0};
	uint32_t u16 = 0, valor = 0;
	bool     fr  = false;
	for (uint32_t i = 0; i < n_leer; ++i) {
		const uint32_t* c = td.data() + uint64_t {i} * sw;
		if ((c[14] & cb[1]) == 0 || (c[15] & cb[70]) == 0) {
			r->motivo[i] = (c[14] & cb[1]) == 0 ? 1 : 2;
			continue;
		}
		const uint32_t ii = c[12];
		if (ii != ult) {
			uint32_t d = 0;
			t_frontera = false;
			bool ok_d; // (cull13) A no es estado (sin busquedas); el registro con pista
			{ Pista p0(3, 0); ok_d = Dword(s8, ii, 4, &d, leer); }
			if (!ok_d) return RLod; // (u16 en +6 = mitad alta del dword de +4)
			u16 = d >> 16u;
			{ Pista p1(1, cb[3] << 2u); ok_d = Dword(reg, ii, cb[3] << 2u, &valor, leer); }
			if (!ok_d) return RInst;
			fr  = t_frontera;
			ult = ii;
		}
		r->frontera[i] = fr ? 1 : 0;
		if (u16 != c[13]) {
			r->motivo[i] = 4;
			continue;
		}
		const int plano = cpre_p[i];
		r->dpq[2u * i] = cpre_dp[i], r->dpq[2u * i + 1u] = cpre_dq[i];
		if (cpre_d[i] == 0) {
			r->motivo[i] = static_cast<uint8_t>(10 + (plano < 0 ? 0 : plano));
			continue;
		}
		if (!(0.01f < F(valor)) && !fr) { // (paso 3l) cerca de un umbral: las dos salidas (superconjunto)
			r->motivo[i] = 5;
			continue;
		}
		r->motivo[i]       = 0;
		const uint32_t bit = 1u << (i & 31u), w = i >> 5u;
		if (fr) {
			r->bits[0][w] |= bit;
			r->bits[1][w] |= bit;
		} else if (0.99f < F(valor)) r->bits[0][w] |= bit;
		else r->bits[1][w] |= bit;
	}
	return -1;
}
[[nodiscard]] inline bool EsCasc(uint64_t a) noexcept {
	for (auto& d: g_dirs_casc) {
		const uint64_t v = d.load(std::memory_order_relaxed);
		if (v == 0) return false;
		if (v == a) return true;
	}
	return false;
}

// (v4) Log 20261203-101708-342: calcular en el hilo de render costaba 6-7,5 ms/fot (de ~70 a ~40 fps) y el LOD y las
// instancias salian SIEMPRE marcados GPU (2.244 de 2.244): los escribe el CS de LOD 62e514c79526925a en la misma cadena
// (E:\dsdump: BUFFER_STORE x2 por s4 = el par LOD, y +0/+16/+20/+24/+28 por s8 = valores por vista y fundido), asi que
// la memoria del juego tenia bytes viejos -> CPU 0 visibles donde la GPU veia (FALTAN 1,4 M). Ahora:
//   - solo 1 de cada KYTY_CULL_NATIVO_CADA dispatches (32 por defecto); el hilo de render solo copia la tabla (128 B),
//     el CB (352 B) y los trozos (hasta 1 MiB) a una instantanea; el calculo va en un hilo aparte;
//   - la comparacion es la de lo que la CPU puede calcular sola: la salida 0 SIN las pruebas de LOD e instancias (un
//     superconjunto: cada bit de la GPU tiene que estar; FALTAN debe ser 0). Las salidas 1-3 dependen solo del LOD de
//     la GPU: no se comparan ("no comparables").
struct Instantanea {
	std::array<uint32_t, 14>                                   sgpr {};
	uint32_t                                                   grupos = 0;
	std::vector<std::pair<uint64_t, std::vector<uint8_t>>>      rangos;
	int64_t                                                    ns = 0;
	bool                                                       lod = false;
	uint64_t                                                   salidas[4] {};
	uint64_t                                                   trozos_at = 0, trozos_n = 0; // (paso 2b) los lee el grupo de hilos
	bool                                                       cascada = false;  // (cascadas) 0xa20750
	bool                                                       verif   = false;  // (paso 3j) DCB de verificacion: FALTA REAL apaga
	uint64_t                                                   lod_seq = 0;      // (paso 2c) LOD enviados antes que el
	uint64_t                                                   seq     = 0;      // (cull14) orden de encolado (barrera de la etiqueta)
	uint64_t                                                   mundo   = 0;      // (12-10) g_reinicios al encolar: de otro mundo no se escribe
	uint64_t                                                   s8_at = 0, s8_n = 0; // (cascadas) bufer del u16 +6, si es de la CPU
	// (paso 2e) Tabla y CB del modo nativo en sitio (antes dos vectores por dispatch en el hilo de render).
	uint64_t                 tab_at = 0, cb_at = 0;
	uint32_t                 tab_n = 0, cb_n = 0;
	std::array<uint8_t, 128> tab {};
	std::array<uint8_t, 352> cbb {};
	[[nodiscard]] const void* Ptr(uint64_t at, uint64_t n) const {
		for (const auto& [base, v]: rangos)
			if (at >= base && at + n <= base + v.size()) return v.data() + (at - base);
		return nullptr;
	}
	[[nodiscard]] bool Leer(uint64_t at, void* out, uint64_t n) const {
		if (tab_n != 0 && at >= tab_at && at + n <= tab_at + tab_n) {
			std::memcpy(out, tab.data() + (at - tab_at), n);
			return true;
		}
		if (cb_n != 0 && at >= cb_at && at + n <= cb_at + cb_n) {
			std::memcpy(out, cbb.data() + (at - cb_at), n);
			return true;
		}
		for (const auto& [base, v]: rangos)
			if (at >= base && at + n <= base + v.size()) {
				std::memcpy(out, v.data() + (at - base), n);
				return true;
			}
		return false;
	}
};
struct Cola {
	std::mutex                       m;
	std::condition_variable          cv;
	std::vector<Instantanea>         q;
	bool                             hilo = false;
};
// En el monton y nunca destruida: un hilo esperando en ella al cerrar el proceso no lo cuelga.
inline Cola& g_cola = *new Cola;
[[nodiscard]] inline uint32_t Cada() noexcept {
	static const uint32_t n = [] {
		const char* v = std::getenv("KYTY_CULL_NATIVO_CADA");
		const long  x = v != nullptr ? std::strtol(v, nullptr, 10) : 32;
		return static_cast<uint32_t>(x < 1 ? 1 : x > 4096 ? 4096 : x);
	}();
	return n;
}
inline std::atomic<uint64_t> g_muestreo {0}, g_cola_llena {0}, g_render_ns {0};

// (paso 3i) Lectura de la memoria del juego y "pagina vigilada" para el hilo de la muestra (los pone renderCompute.cpp).
inline bool (*g_crudo_hilo)(uint64_t at, void* out, uint64_t n) = nullptr;
inline bool (*g_vig_hilo)(uint64_t at, uint64_t n)              = nullptr;
inline std::atomic<uint64_t> g_tro_grande_leidos {0}, g_tro_grande_gpu {0};
// (vigia) Hasta cuando (AhoraNs) el modo nativo queda en la GPU tras disparar el vigia (0 = libre).
inline std::atomic<int64_t> g_vigia_gpu_hasta {0};
inline std::atomic<uint64_t> g_reinicios {0}; // (12-08 recarga) cambios de mundo vistos (ReiniciarMundo)
inline std::atomic<uint64_t> g_mundo_viejo {0}; // (12-10) culls nativos encolados en el mundo anterior: no se escriben
inline std::atomic<uint64_t> g_vigia_disparos {0}, g_vigia_etiquetas {0}, g_vigia_antes {0};
// (vigia) Por donde va cada hilo (para el volcado si el juego deja de enviar): fase y cuando entro.
inline std::atomic<int>     g_fase_envio {0}, g_fase_render {0}, g_fase_verif {0};
inline std::atomic<int64_t> g_fase_envio_ns {0}, g_fase_render_ns {0}, g_fase_verif_ns {0};
inline void Trabajar(Instantanea& ins) {
	// (paso 3i) Trozos de mas de 1 MiB (hasta 8, como el modo nativo): los lee este hilo, no el del juego al enviar. Log
	// 20261203-233158: "de mas de 1 MiB" 284 en 284 fotogramas = 1 objeto por fotograma que la muestra nunca calculaba, asi
	// que su HiZ nunca se media ("objeto sin medir su HiZ" en todos los DCB: 0 DCB limpios).
	if (!ins.lod && !ins.cascada && ins.trozos_n != 0 && ins.trozos_at >= 0x10000) {
		std::vector<uint8_t> v(ins.trozos_n);
		if (g_crudo_hilo != nullptr && (g_vig_hilo == nullptr || !g_vig_hilo(ins.trozos_at, ins.trozos_n)) &&
		    g_crudo_hilo(ins.trozos_at, v.data(), v.size())) {
			ins.rangos.emplace_back(ins.trozos_at, std::move(v));
			g_tro_grande_leidos.fetch_add(1, std::memory_order_relaxed);
		} else g_tro_grande_gpu.fetch_add(1, std::memory_order_relaxed);
		ins.trozos_n = 0;
	}
	const int64_t t0   = AhoraNs();
	const auto    leer = [&](uint64_t at, void* out, uint64_t n) { return ins.Leer(at, out, n); };
	if (ins.lod) {
		{
			g_fase_verif.store(1, std::memory_order_relaxed), g_fase_verif_ns.store(AhoraNs(), std::memory_order_relaxed); // (vigia)
			std::unique_lock lock(g_estado_sm);
			g_fase_verif.store(2, std::memory_order_relaxed);
			{ // (paso 3t) hash de la foto de A (antes en el hilo del juego al enviar)
				Vs A;
				std::memcpy(A.f, ins.sgpr.data(), 16);
				const uint64_t na = std::min<uint64_t>(uint64_t {ins.grupos} * 64u, A.Records()) * A.Stride();
				if (na != 0)
					if (const auto* pa = static_cast<const uint8_t*>(ins.Ptr(A.Base(), na)))
						AEnvio(Vs {{ins.sgpr[8], ins.sgpr[9], ins.sgpr[10], ins.sgpr[11]}}.Base(), HashA(pa, na));
			}
			if (Lod(ins.sgpr.data(), ins.grupos, leer, [&](uint64_t at, uint64_t n) { return ins.Ptr(at, n); }))
				g_lod_disp.fetch_add(1, std::memory_order_relaxed);
			else g_lod_rech.fetch_add(1, std::memory_order_relaxed);
		}
		g_fase_verif.store(0, std::memory_order_relaxed); // (vigia)
		g_lod_hechos.fetch_add(1, std::memory_order_release);
		g_lod_ns.fetch_add(static_cast<uint64_t>(AhoraNs() - t0), std::memory_order_relaxed);
		return;
	}
	if (ins.cascada) { // (cascadas) VERIFICAR: s8 de la instantanea si era de la CPU, si no el estado del LOD nativo
		auto       rc_r   = std::make_shared<Resultado>();
		uint64_t   sal2[2] {};
		const auto estado = [&](uint64_t at, void* out, uint64_t n) { return ins.Leer(at, out, n) || TomarEstado(at, out, n); };
		t_tibio           = false;
		int rc            = -1;
		{
			std::shared_lock lock(g_estado_sm);
			EstValeNuevo();
			rc = CalcularCascada(ins.sgpr.data(), ins.grupos, rc_r.get(), sal2, estado);
		}
		if (rc >= 0 || t_tibio) {
			g_casc_rech.fetch_add(1, std::memory_order_relaxed);
			return;
		}
		g_casc_calc.fetch_add(1, std::memory_order_relaxed);
		g_casc_ns.fetch_add(static_cast<uint64_t>(AhoraNs() - t0), std::memory_order_relaxed);
		std::lock_guard lock(g_e.m);
		rc_r->seq = ++g_e.seq;
		rc_r->ns  = ins.ns;
		rc_r->tabla = (ins.sgpr[12] | (uint64_t {ins.sgpr[13]} << 32u)) & 0xFFFFFFFFFFFFull; // (paso 3x)
		if (g_e.por_dir.size() > 512) g_e.por_dir.clear();
		for (int k = 0; k < 2; ++k)
			if (sal2[k] >= 0x10000) g_e.por_dir[sal2[k]] = {rc_r, k};
		return;
	}
	auto r = std::make_shared<Resultado>();
	Vs   sal[4];
	// (v6) Completo: LOD e instancias del estado nativo; si falta alguna o esta tibia, superconjunto como en v4.
	const auto estado = [&](uint64_t at, void* out, uint64_t n) {
		// (paso 3d) Primero el estado nativo del LOD: la instantanea de un par/registro que escribe la GPU es vieja
		// (las 750 FALTAN "LOD [completo]" del log 20261203-214241 leian el par de tabla+0, ajeno a su LOD, de ahi).
		if (TomarEstado(at, out, n)) return true;
		return ins.Leer(at, out, n);
	};
	t_tibio         = false;
	int rc          = -1;
	{
		std::shared_lock lock(g_estado_sm);
		EstValeNuevo();
		t_verif_calc = ins.verif;
		t_comparable = true;
		rc = Calcular(ins.sgpr.data(), 14, ins.grupos, r.get(), sal, estado, leer, false); // (CB: de la instantanea)
		t_verif_calc = false;
		t_comparable = false;
	}
	if (rc < 0 && !t_tibio) {
		g_cull_completo.fetch_add(1, std::memory_order_relaxed);
	} else {
		if (rc < 0) g_cull_tibio.fetch_add(1, std::memory_order_relaxed);
		g_cull_super.fetch_add(1, std::memory_order_relaxed);
		r  = std::make_shared<Resultado>();
		t_comparable = true;
		rc = Calcular(ins.sgpr.data(), 14, ins.grupos, r.get(), sal, leer, leer, true);
		t_comparable = false;
	}
	if (rc >= 0) {
		g_c.rech[rc].fetch_add(1, std::memory_order_relaxed);
		return;
	}
	if (sal[0].Base() < 0x10000) {
		g_c.rech[RSalidas].fetch_add(1, std::memory_order_relaxed);
		g_motivo[MSalidaDir].fetch_add(1, std::memory_order_relaxed);
		return;
	}
	g_c.calc.fetch_add(1, std::memory_order_relaxed);
	g_c.trozos.fetch_add(uint64_t {ins.grupos} * 32u, std::memory_order_relaxed);
	g_c.ns.fetch_add(static_cast<uint64_t>(AhoraNs() - t0), std::memory_order_relaxed);
	std::lock_guard lock(g_e.m);
	r->seq = ++g_e.seq;
	r->ns  = ins.ns;
	r->verif = ins.verif;
	r->reg   = Vs {{ins.sgpr[8], ins.sgpr[9], ins.sgpr[10], ins.sgpr[11]}}.Base();
	r->tabla = (ins.sgpr[12] | (uint64_t {ins.sgpr[13]} << 32u)) & 0xFFFFFFFFFFFFull; // (paso 3x)
	if (g_e.por_dir.size() > 512) g_e.por_dir.clear();
	if (g_e.anterior.size() > 512) g_e.anterior.clear();
	for (int k = 0; k < 4; ++k) {
		auto& hueco = g_e.por_dir[sal[k].Base()];
		if (hueco.first) g_e.anterior[sal[k].Base()] = hueco.first;
		hueco = {r, k};
	}
}
inline void Hilo() {
	LocalPlatform::SetThreadName("Kyty.CullVerifica");
	LocalPlatform::MakeBackgroundThread(std::getenv("KYTY_RENDER_CPUS"));
	for (;;) {
		std::vector<Instantanea> lote;
		{
			std::unique_lock lock(g_cola.m);
			g_cola.cv.wait(lock, [] { return !g_cola.q.empty(); });
			lote.swap(g_cola.q);
		}
		for (auto& ins: lote) Trabajar(ins);
	}
}

// ===== (paso 2) Modo nativo: KYTY_CULL_NATIVO_AB=1 en una ventana de KYTY_CONVAR_AB (apagado por defecto). =====
// GHIDRA (antes de escribir nada en la memoria del juego):
//   - +0x70 (registro 32 B) y +0xe8 (par 8 B) de StaticModelSection (Init 0xa1ed10: V# 0x909460 con stride 0x20 y 1)
//     los escribe el LOD 0xa1f600 (RW) y los LEEN en la GPU el cull principal 0xa1f930 y los culls de cascada 0xa20750
//     (0xa0b120, 5 llamadas). Por eso el modo nativo NO escribe +0x70/+0xe8: el LOD sigue en la GPU tal cual (las
//     cascadas lo leen de ahi) y la CPU lleva su propia copia, verificada (VERIFICAR v9/v10).
//   - Los bits (fila param_2[0xb] + objeto*0x2d0) solo los leen funciones de CPU: 0xa1f020, 0xa1f290 (-> 0xad8bc0 /
//     0xad92f0), 0xa1f3xx (0xa1f462), 0xa1f5cb (decide el index cull, apagado por convar) y 0xa20ca0 (-> 0xadabb0, slot
//     0x2c). Ningun dispatch de la GPU los enlaza.
//   - 0xad92f0 (ruta B): indice del draw = rango del bit en la mascara A sobre un bufer de args del pase (config+0x28)
//     cuyo escritor no esta confirmado: con otros bits A se descuadraria. SALVAGUARDA: si el juego lee alguna vez por
//     la ruta B (gancho de 0xa1f290 del emulador, ya existente), el modo nativo se apaga para toda la partida.
//   - Etiqueta del XPR: WRITE_DATA (0x912960 -> 0x1d18830 ramal 2), escrita al traducir: el emulador espera aqui a que
//     los culls nativos pendientes esten escritos antes de escribirla (AntesDeEtiqueta).
// Lo que hace: un dispatch del cull principal (no el muestreado para verificar) con todo listo (tabla, CB, trozos de la
// CPU de <= 1 MiB, salidas sin bytes de la GPU, LOD de su objeto caliente y el hilo aparte al dia) NO se envia a Vulkan:
// sus 4 mascaras (sin HiZ: superconjunto, ~1,3 % de trozos de mas) se calculan en un grupo de hilos y se escriben en la
// memoria del juego (TryWriteCpuBacking: bytes que la GPU no posee, sin esperar). Cualquier otra cosa: a la GPU como hoy.
inline std::atomic<int>* g_slot_ab = nullptr;
[[nodiscard]] inline bool VentanaNativa() noexcept { return Interruptor(g_slot_ab, "KYTY_CULL_NATIVO_AB"); }
inline std::atomic<bool>     g_ruta_b {false};
inline std::atomic<uint64_t> g_ruta_b_n {0};
inline void NotaRutaB() noexcept {
	g_ruta_b_n.fetch_add(1, std::memory_order_relaxed);
	if (!g_ruta_b.exchange(true, std::memory_order_relaxed)) {
		std::printf("[cull-nativo-ab] el juego leyo bits por la ruta B (0xad92f0): modo nativo APAGADO para toda la partida "
		            "(salvaguarda: sus args van por rango de bit)\n");
		std::fflush(stdout);
	}
}
// Salidas del cull principal vistas (direccion -> marca), para clasificar los asentados de 0xa1f290.
inline std::array<std::atomic<uint64_t>, 4096> g_principal {};
inline void RegistrarPrincipal(uint64_t a) noexcept {
	if (a >= 0x10000) g_principal[(a >> 4u) * 0x9e3779b97f4a7c15ull >> 52u].store(a, std::memory_order_relaxed);
}
[[nodiscard]] inline bool EsPrincipal(uint64_t a) noexcept {
	return g_principal[(a >> 4u) * 0x9e3779b97f4a7c15ull >> 52u].load(std::memory_order_relaxed) == a;
}
// (HiZ) Salidas de culls volcados (para guardar sus bits de la GPU cuando el juego los lea).
inline std::array<std::atomic<uint64_t>, 1024> g_volcadas_sal {};
inline void RegistrarVolcado(uint64_t a) noexcept {
	if (a >= 0x10000) g_volcadas_sal[(a >> 4u) * 0x9e3779b97f4a7c15ull >> 54u].store(a, std::memory_order_relaxed);
}
[[nodiscard]] inline bool EsVolcado(uint64_t a) noexcept {
	return a >= 0x10000 && g_volcadas_sal[(a >> 4u) * 0x9e3779b97f4a7c15ull >> 54u].load(std::memory_order_relaxed) == a;
}
// (paso 2b) Salidas que escribio la CPU (este fotograma o los anteriores): el asentado de 0xa1f290 no tiene nada que
// traer de la GPU ahi (sin lectura de vuelta ni espera), salvo que la pagina este vigilada por otros bytes de la GPU.
inline std::array<std::atomic<uint64_t>, 4096> g_nativas {};
// (12-08 b) Cuando la CPU escribio cada salida nativa. Log 20261208-032537-732: una salida escrita por la CPU hace 501 ms
// seguia marcada nativa (un cull de esa salida fue a la GPU por la ruta de la especulacion, que no pasaba por QuitarNativa):
// el asentado se saltaba la lectura de vuelta y la red de PISADA apago el modo nativo para toda la partida (al principio:
// linea 2025 de 40197), dejando solo la muestra de verificacion (1-1,5 ms/fot de CPU) y todo el cull en la GPU.
// Ahora una marca de mas de KYTY_CULL_NATIVO_CADUCA_MS (100) ya no es nativa: vuelve al camino normal (seguro).
inline std::array<std::atomic<int64_t>, 4096> g_nativas_ns {};
inline std::atomic<uint64_t>                  g_nativas_caducas {0};
[[nodiscard]] inline int64_t CaducaNs() noexcept {
	static const int64_t r = [] {
		const char* e = std::getenv("KYTY_CULL_NATIVO_CADUCA_MS");
		const long  x = e != nullptr ? std::strtol(e, nullptr, 10) : 100;
		return static_cast<int64_t>(x < 20 ? 20 : x > 2000 ? 2000 : x) * 1'000'000ll;
	}();
	return r;
}
inline void RegistrarNativa(uint64_t a) noexcept {
	if (a < 0x10000) return;
	const uint64_t i = (a >> 4u) * 0x9e3779b97f4a7c15ull >> 52u;
	g_nativas_ns[i].store(AhoraNs(), std::memory_order_relaxed);
	g_nativas[i].store(a, std::memory_order_relaxed);
}
inline void QuitarNativa(uint64_t a) noexcept {
	auto&    e = g_nativas[(a >> 4u) * 0x9e3779b97f4a7c15ull >> 52u];
	uint64_t v = a;
	(void)e.compare_exchange_strong(v, 0, std::memory_order_relaxed);
}
[[nodiscard]] inline bool EsNativa(uint64_t a) noexcept {
	if (a < 0x10000) return false;
	const uint64_t i = (a >> 4u) * 0x9e3779b97f4a7c15ull >> 52u;
	if (g_nativas[i].load(std::memory_order_relaxed) != a) return false;
	if (AhoraNs() - g_nativas_ns[i].load(std::memory_order_relaxed) > CaducaNs()) {
		QuitarNativa(a);
		g_nativas_caducas.fetch_add(1, std::memory_order_relaxed);
		return false;
	}
	return true;
}
// (12-08 b) Un cull que va a la GPU por una ruta sin el gancho (especulacion): sus 4 salidas dejan de ser nativas.
template <typename Crudo>
inline void QuitarSalidasCull(const uint32_t* sgpr, Crudo&& crudo) {
	const uint64_t ta = (sgpr[12] | (uint64_t {sgpr[13]} << 32u)) & 0xFFFFFFFFFFFFull;
	uint32_t       tt[8 * 4] {};
	if (ta < 0x10000 || !crudo(ta, tt, sizeof(tt))) return;
	for (int k = 2; k < 6; ++k) QuitarNativa((tt[k * 4] | (uint64_t {tt[k * 4 + 1]} << 32u)) & 0xFFFFFFFFFFFFull);
}
inline void NotaSaltado(bool saltado) noexcept;
// Por lado (0 = GPU como hoy, 1 = ventana nativa): asentados de 0xa1f290 con lectura de vuelta, su tiempo y el mayor.
struct LadoAb {
	std::atomic<uint64_t> asent[2] {}, lect[2] {}, us[2] {}, max_us[2] {}, ventanas {0}, fot0 {0}, fot {0};
};
inline LadoAb g_lado[2];
inline thread_local bool t_muestreado = false;
// (paso 3h) Primera pasada del envio (en seco): solo decidir si el cull PODRIA ir a nativo, sin efectos; motivo si no.
inline thread_local bool t_seco        = false;
inline thread_local bool t_en_envio = false; // (cull12: arriba, lo mira SalidaLista)
inline thread_local bool t_forzar_muestra = false; // (paso 3j) DCB de verificacion: muestrear todos sus culls
inline thread_local int  t_seco_motivo = -1;
inline void NotaAsentado(uint64_t bits_at, bool lectura, uint64_t us) noexcept {
	if (!Verificar()) return;
	auto&     l = g_lado[VentanaNativa() ? 1 : 0];
	const int c = EsPrincipal(bits_at) ? 0 : 1;
	l.asent[c].fetch_add(1, std::memory_order_relaxed);
	if (lectura) l.lect[c].fetch_add(1, std::memory_order_relaxed);
	l.us[c].fetch_add(us, std::memory_order_relaxed);
	uint64_t m = l.max_us[c].load(std::memory_order_relaxed);
	while (us > m && !l.max_us[c].compare_exchange_weak(m, us, std::memory_order_relaxed)) {}
}
// (paso 2g) Cuanto quita la HiZ de la GPU en cada objeto (medido en VERIFICAR): sin HiZ la CPU daba +8 % a +77 % de trozos
// visibles segun la vista (log 20261203-205912-171: SOBRAN con HiZ 50.097 de 103.005), y esos draws de mas los traduce el
// hilo de render. El modo nativo solo toma objetos donde la HiZ casi no quita nada (<= KYTY_CULL_NATIVO_HIZ_MAX %, 3 por
// defecto); los demas siguen en la GPU con su HiZ.
struct HizObj {
	float    frac = 0.0f; // media movil de (trozos que quita la HiZ / trozos visibles CPU)
	uint32_t n    = 0;
};
inline std::mutex& g_hiz_m = *new std::mutex;
inline auto&       g_hiz   = *new std::unordered_map<uint64_t, HizObj>;
// (12-08 cull5) Mixto (definido aqui para que lo vea ConsumirPrincipal).
[[nodiscard]] inline bool MixtoOn() noexcept {
	static const bool on = [] {
		const char* v = std::getenv("KYTY_CULL_NATIVO_MIXTO");
		return !(v != nullptr && v[0] == '0'); // (cull8) el mixto es el modo normal
	}();
	return on;
}
// (12-08 cull5) Aceptar el resultado conservador cuando la HiZ de la GPU recorta mucho: encendido con el mixto.
[[nodiscard]] inline bool HizAceptar() noexcept {
	static const bool on = [] {
		const char* v = std::getenv("KYTY_CULL_NATIVO_HIZ_ACEPTAR");
		return MixtoOn() && !(v != nullptr && v[0] == '0');
	}();
	return on;
}
struct Mixto {
	std::atomic<uint64_t> dcbs {0}, nativos {0}, gpu {0}, gpu_no_puede {0}, gpu_pagina {0}, gpu_lod {0}, desfase {0};
	std::atomic<uint64_t> no_por[24] {}, no_otro {0}, hiz_aceptados {0}, hiz_frac_milesimas {0}, hiz_sin_medir {0};
};
inline Mixto g_mixto;
// (cull11) Cobertura: TODOS los culls XPR (principal y cascadas) de la segunda pasada del envio, y por que no fueron nativos.
// Antes solo se contaban los de los DCB mixtos: los DCB "100 % nativos" cuyo lote se rompia (muestra de la HiZ sin medir)
// iban enteros a la GPU sin aparecer (log 20261208-053425: vuelta a m02 con 13006 rotos/5 s y "DCB mixtos 4-8").
enum CobPor : int { CParado, CVerif, CLoteMuestra, CLoteLod, CLoteCambio, CMixtoNo, CMixtoPagina, CConsumir, CN };
inline const char* const kCobPor[CN] = {"modo nativo parado (pisada/vigia/ventana)", "DCB de verificacion (1 de 64)",
                                        "lote roto por la muestra (HiZ sin medir)", "lote roto por LOD fallido",
                                        "lote roto (cambio entre pasadas)", "mixto: no podia", "mixto: pagina con uno de la GPU",
                                        "calculo nativo fallido"};
struct Cobertura {
	std::atomic<uint64_t> total {0}, nativos {0}, no_por[CN] {};
};
inline Cobertura g_cob;
// (cull12) Lo mismo solo en los 10 s posteriores a cada carga (ReiniciarMundo), acumulado de la partida.
inline std::atomic<int64_t>  g_carga_ns {-1};
inline std::atomic<uint64_t> g_cob_tc_total {0}, g_cob_tc_nat {0};
[[nodiscard]] inline bool TrasCarga() noexcept {
	const int64_t c = g_carga_ns.load(std::memory_order_relaxed);
	return c >= 0 && AhoraNs() - c < 10'000'000'000ll;
}
inline void CobTotal(uint64_t n) noexcept {
	g_cob.total.fetch_add(n, std::memory_order_relaxed);
	if (TrasCarga()) g_cob_tc_total.fetch_add(n, std::memory_order_relaxed);
}
inline void CobNativos(uint64_t n) noexcept {
	g_cob.nativos.fetch_add(n, std::memory_order_relaxed);
	if (TrasCarga()) g_cob_tc_nat.fetch_add(n, std::memory_order_relaxed);
}
[[nodiscard]] inline float HizMax() noexcept {
	static const float v = [] {
		const char* e = std::getenv("KYTY_CULL_NATIVO_HIZ_MAX");
		return e != nullptr ? static_cast<float>(std::atof(e)) / 100.0f : 0.08f; // (paso 3b: 8 %; antes 3)
	}();
	return v;
}
inline void NotaHizObjeto(uint64_t objeto, uint64_t quita, uint64_t visibles_cpu) {
	if (objeto == 0) return;
	// (cull11) Sin visibles en la CPU tampoco los hay en la GPU (FALTAN 0): medido con 0, no "sin medir" para siempre.
	const float     f = visibles_cpu == 0 ? 0.0f : static_cast<float>(quita) / static_cast<float>(visibles_cpu);
	std::lock_guard lock(g_hiz_m);
	if (g_hiz.size() > 65536) g_hiz.clear();
	auto& o = g_hiz[objeto];
	o.frac  = o.n == 0 ? f : std::max(f, 0.7f * o.frac + 0.3f * f); // (sube en seguida, baja despacio: conservador)
	if (o.n < 1000) ++o.n;
}
// -1 sin medir; si no, la fraccion.
[[nodiscard]] inline float HizObjeto(uint64_t objeto) {
	std::lock_guard lock(g_hiz_m);
	const auto      it = g_hiz.find(objeto);
	return it == g_hiz.end() ? -1.0f : it->second.frac;
}
// (cull11) En la ventana nativa, un objeto sin HiZ medida se muestreaba en CADA dispatch (va a la GPU y rompe el lote de su
// DCB entero). Si nunca llega a medirse (sin culls comparables, o la CPU no ve nada) todos sus DCB iban a la GPU para siempre
// (Nexo y vuelta a m02 tras la recarga). Con la HiZ aceptada como superconjunto basta una muestra por objeto cada 2 s.
inline auto&                 g_hiz_muestra = *new std::unordered_map<uint64_t, int64_t>;
inline std::atomic<uint64_t> g_hiz_muestra_saltadas {0};
[[nodiscard]] inline bool MuestraHizToca(uint64_t objeto, int64_t ahora) {
	std::lock_guard lock(g_hiz_m);
	if (g_hiz_muestra.size() > 65536) g_hiz_muestra.clear();
	auto [it, nuevo] = g_hiz_muestra.try_emplace(objeto, ahora);
	if (nuevo) return true;
	if (ahora - it->second < 2'000'000'000) return false;
	it->second = ahora;
	return true;
}
// (12-08 cull7) LOD que la CPU no pudo calcular en el envio (leer() rechaza: A/tabla/CB con bytes de la GPU): SOLO los culls
// que leen el estado de ESE objeto (registro s8 o par tabla+0) van a la GPU; antes lod_fallo mandaba todos los culls del DCB
// (log 20261208-051648: un objeto de 13-29 k instancias falla 1 vez/fot -> 0,0 nativos/fot en m06 y m01).
inline std::mutex& g_lodf_m = *new std::mutex;
inline auto&       g_lodf   = *new std::unordered_map<uint64_t, int64_t>; // registro o par -> ultimo fallo (AhoraNs)
inline std::atomic<uint32_t> g_lodf_n {0};
inline void LodFalloNota(uint64_t r, uint64_t p) {
	std::lock_guard l(g_lodf_m);
	if (g_lodf.size() > 4096) g_lodf.clear();
	const int64_t t = AhoraNs();
	g_lodf[r] = t, g_lodf[p] = t;
	g_lodf_n.store(static_cast<uint32_t>(g_lodf.size()), std::memory_order_relaxed);
}
inline void LodFalloQuitar(uint64_t r, uint64_t p) {
	if (g_lodf_n.load(std::memory_order_relaxed) == 0) return;
	std::lock_guard l(g_lodf_m);
	g_lodf.erase(r), g_lodf.erase(p);
	g_lodf_n.store(static_cast<uint32_t>(g_lodf.size()), std::memory_order_relaxed);
}
// true = el LOD de este registro / par fallo en el ultimo segundo (su estado en la memoria del juego es el de la GPU).
[[nodiscard]] inline bool LodFalloReciente(uint64_t a, uint64_t b) {
	if (g_lodf_n.load(std::memory_order_relaxed) == 0) return false;
	std::lock_guard l(g_lodf_m);
	const int64_t t = AhoraNs();
	for (const uint64_t k: {a, b})
		if (const auto it = g_lodf.find(k); k != 0 && it != g_lodf.end() && t - it->second < 1'000'000'000ll) return true;
	return false;
}
enum MotNat : int { NRutaB, NForma, NTabla, NCb, NTrozos, NSalidas, NFrio, NLodAtrasado, NMuestra, NGrandes, NHizDesc, NHizMucho, NLote, NLodInseguro, NVerif, NPisada, NLento, NN };
inline const char* const kMotNat[NN] = {"ruta B vista", "forma", "tabla", "CB", "trozos escritos por la GPU", "salidas con bytes de la GPU (o put-in)",
                                        "LOD frio/desconocido", "LOD del hilo aparte atrasado", "muestra de verificacion", "trozos de mas de 8 MiB",
                                        "objeto sin medir su HiZ", "la HiZ quita mucho en el objeto", "DCB con alguno a la GPU (todo o nada)",
                                        "LOD que puede diferir de la GPU (camara movida o en transicion)", "DCB de verificacion (1 de 64)",
                                        "salida PISADA antes (por pagina, 30 s)", "objeto lento antes (vigia por objeto, 2 s)"};
// (cull9 a) Vigia POR OBJETO (antes global: todo el modo nativo a la GPU 2 s). Cuando una etiqueta espera > 30 ms, la
// escritura del LOD en el render aborta / es lenta, o AntesDeEtiqueta llega a 100 ms, solo los objetos (tabla s12-13)
// encolados en ese momento (o el del LOD) van a la GPU 2 s; el resto del DCB y de la escena sigue nativo.
inline std::mutex& g_lento_m = *new std::mutex;
inline auto&       g_lento   = *new std::unordered_map<uint64_t, int64_t>; // tabla -> hasta (AhoraNs)
inline std::atomic<uint32_t> g_lento_n {0};
inline std::atomic<uint64_t> g_lento_marcas {0};
// Anillo de las tablas encoladas ultimamente (las "en vuelo" cuando dispara el vigia).
inline std::atomic<uint64_t> g_vuelo_ta[64] {};
inline std::atomic<int64_t>  g_vuelo_t[64] {};
inline std::atomic<uint32_t> g_vuelo_i {0};
inline void NotaEnVuelo(uint64_t ta) noexcept {
	const uint32_t i = g_vuelo_i.fetch_add(1, std::memory_order_relaxed) & 63u;
	g_vuelo_ta[i].store(ta, std::memory_order_relaxed), g_vuelo_t[i].store(AhoraNs(), std::memory_order_relaxed);
}
inline void MarcarLento(uint64_t ta, int64_t ms = 2000) {
	if (ta < 0x10000) return;
	std::lock_guard l(g_lento_m);
	if (g_lento.size() > 4096) g_lento.clear();
	g_lento[ta] = AhoraNs() + ms * 1'000'000ll;
	g_lento_n.store(static_cast<uint32_t>(g_lento.size()), std::memory_order_relaxed);
	g_lento_marcas.fetch_add(1, std::memory_order_relaxed);
}
// Los objetos encolados en los ultimos `ventana_ns` (los que hacian esperar).
inline void MarcarLentosEnVuelo(int64_t ventana_ns) {
	const int64_t t = AhoraNs();
	for (uint32_t i = 0; i < 64; ++i) {
		const uint64_t ta = g_vuelo_ta[i].load(std::memory_order_relaxed);
		if (ta != 0 && t - g_vuelo_t[i].load(std::memory_order_relaxed) <= ventana_ns) MarcarLento(ta);
	}
}
[[nodiscard]] inline bool ObjetoLento(uint64_t ta) {
	if (g_lento_n.load(std::memory_order_relaxed) == 0) return false;
	std::lock_guard l(g_lento_m);
	const auto it = g_lento.find(ta);
	if (it == g_lento.end()) return false;
	if (AhoraNs() < it->second) return true;
	g_lento.erase(it);
	g_lento_n.store(static_cast<uint32_t>(g_lento.size()), std::memory_order_relaxed);
	return false;
}
// (paso 2f) Pagina vigilada por la GPU (Memory::ReadFaults), puesto por renderCompute.cpp.
inline bool (*g_vigilada)(uint64_t at, uint64_t n) = nullptr;
// (cull12) Poseer una pagina de salida (lectura de vuelta de lo que la GPU escribio ahi; agc.cpp: Mem::TryReadbackRange).
inline bool (*g_poseer)(uint64_t at, uint64_t n) = nullptr;
// (cull17) Bytes EXACTOS escritos por la GPU en [at, at+n) (BufferCache::HasGpuDirtyBytes, cualquier hilo; agc.cpp:
// Mem::GpuDirtyBytesAnyThread). Para leer A del LOD en una pagina vigilada por bytes VECINOS de la GPU.
inline bool (*g_bytes_gpu)(uint64_t at, uint64_t n) = nullptr;
[[nodiscard]] inline int64_t PoseerMs() noexcept {
	static const int64_t v = [] {
		const char* e = std::getenv("KYTY_CULL_NATIVO_POSEER_MS");
		return e != nullptr ? static_cast<int64_t>(std::atoll(e)) : int64_t {40};
	}();
	return v;
}
// (paso 2f) Una salida PISADA (lo escrito por la CPU cambio antes de que el juego lo leyera) apaga el modo nativo para
// toda la partida: todo vuelve al camino de la GPU.
inline std::atomic<bool> g_pisado {false}; // (cull8) ya no se pone: la PISADA es por pagina (ver MarcarPisada)
// (cull8) PISADA / FALTA REAL por pagina de 4 KiB: solo esas paginas van a la GPU durante 30 s; el resto sigue nativo.
inline std::mutex& g_pis_m = *new std::mutex;
inline std::unordered_map<uint64_t, int64_t>& g_pis = *new std::unordered_map<uint64_t, int64_t>;
inline std::atomic<uint64_t> g_pis_n {0}, g_pis_marcas {0};
inline void MarcarPisada(uint64_t at, uint64_t n) {
	if (at < 0x10000) return;
	if (n == 0) n = 4;
	const int64_t t = AhoraNs();
	std::lock_guard l(g_pis_m);
	for (uint64_t pg = at >> 12u; pg <= (at + n - 1u) >> 12u; ++pg) g_pis[pg] = t;
	g_pis_n.store(g_pis.size(), std::memory_order_relaxed);
	g_pis_marcas.fetch_add(1, std::memory_order_relaxed);
}
[[nodiscard]] inline bool PaginaPisada(uint64_t at, uint64_t n) {
	if (g_pis_n.load(std::memory_order_relaxed) == 0 || at < 0x10000) return false;
	if (n == 0) n = 4;
	const int64_t t = AhoraNs();
	std::lock_guard l(g_pis_m);
	for (uint64_t pg = at >> 12u; pg <= (at + n - 1u) >> 12u; ++pg)
		if (const auto it = g_pis.find(pg); it != g_pis.end()) {
			if (t - it->second < 30'000'000'000ll) return true;
			g_pis.erase(it);
			g_pis_n.store(g_pis.size(), std::memory_order_relaxed);
		}
	return false;
}
struct Nat {
	std::atomic<uint64_t> nativos {0}, rech[NN] {}, calc_ns {0}, espera_ns {0}, espera_max_ns {0}, escritos {0}, escritos_lentos {0},
	    fallo_escritura {0}, tibios_tarde {0}, aplazadas {0}, fallo_etiqueta {0}, etiq_ns {0}, asent_nativo_saltado {0},
	    asent_nativo_vigilado {0}, casc_nativos {0}, casc_gpu {0}, lod_espera_ns {0}, lod_tarde {0}, intactos {0}, pisados {0},
	    etiq_no[8] {}, etiq_eop_espera {0}, grupo_ns[4] {}, grupo_n[2] {}, hook_ns[2] {}, hook_n[2] {}, fase_ns[8] {}, pag_cache {0}, pag_comprobadas {0}, pag_vigiladas {0}, pag_poseidas {0};
	// (cull14) Aplazadas: direccion, valor y su barrera (el ultimo cull nativo que el render salto antes de ella), bajo m.
	struct Etiq {
		uint64_t at, valor, barrera;
	};
	std::vector<Etiq> etiquetas;
	// (cull14) Culls encolados y aun sin escribir (por orden), bajo m; hecho_hasta: todos los <= ya escritos.
	uint64_t                seq_sig = 1;
	std::set<uint64_t>      vivos;
	std::atomic<uint64_t>   hecho_hasta {0}, barrera_ns {0}, barrera_n {0}, prio_cambios {0};
	int64_t                                    etiq_t0 = 0; // (paso 2d) cuando se aplazo la primera pendiente (bajo m)
	std::atomic<uint64_t>                      etiq_lat_ns {0}, etiq_lat_max {0}, eop_pendientes {0};
	std::atomic<int64_t> pendientes {0};
	unsigned             n_hilos = 0; // (paso 3q)
	std::mutex           m;
	std::condition_variable cv;      // el render espera aqui a que no haya pendientes (AntesDeEtiqueta)
	std::condition_variable cv_trabajo; // (paso 2e) los hilos del grupo esperan aqui trabajo
	int                     dormidos = 0; // hilos del grupo esperando (bajo m)
	std::deque<Instantanea>  q; // (cull14) FIFO: primero el mas antiguo (el que espera la etiqueta del render)
	std::vector<std::thread> hilos;
	bool                     arrancado = false;
	// (cull10) Medida: hilos del grupo que trabajaron en la ventana (bits) y su CPU real (us), y culls hechos por quien
	// esperaba la etiqueta (ayuda) en vez de dormir.
	std::atomic<uint64_t> activos_bits {0}, cpu_us {0}, ayudados {0};
};
inline Nat& g_nat = *new Nat;
// (cull14) Barrera del render: el mayor seq de los culls nativos cuyo dispatch ya salto el render (TomarReclamo) o encolo
// el mismo. Una etiqueta del XPR solo espera a esos, no a los que el juego ya encolo para pases / DCB posteriores.
inline std::atomic<uint64_t> g_barrera {0};
inline void SubirBarrera(uint64_t s) noexcept {
	uint64_t b = g_barrera.load(std::memory_order_relaxed);
	while (s > b && !g_barrera.compare_exchange_weak(b, s, std::memory_order_acq_rel)) {}
}
inline thread_local uint64_t t_ultimo_seq = 0; // (cull14) seq del ultimo cull encolado por este hilo
// Bajo g_nat.m: asigna el seq y lo marca vivo.
inline void Encolar(Instantanea&& ins) {
	ins.seq   = g_nat.seq_sig++;
	ins.mundo = g_reinicios.load(std::memory_order_acquire); // (12-10)
	g_nat.vivos.insert(ins.seq);
	t_ultimo_seq = ins.seq;
	g_nat.q.push_back(std::move(ins));
}
inline uint64_t HechoHastaBajoM() noexcept { return g_nat.vivos.empty() ? g_nat.seq_sig - 1 : *g_nat.vivos.begin() - 1; }
// (vigia) Quien escribe las etiquetas aplazadas fuera del grupo de hilos (el vigia), puesto al arrancar el grupo.
inline std::function<int(uint64_t, const void*, uint64_t)>& g_escribir_etiq = *new std::function<int(uint64_t, const void*, uint64_t)>;
// (cull16) Escritura de las ETIQUETAS aplazadas (grupo / vigia) si el envio da una propia (agc.cpp: la de siempre, con la
// proteccion del emulador); los BITS van por `escribir` (sin fallo de pagina en paginas con bytes de la GPU: ver agc.cpp).
inline int (*g_escribir_etiq_crudo)(uint64_t at, const void* data, uint64_t n) = nullptr;
// (cull16) Esperas cortadas por su plazo, por sitio (meta: 0). 0 etiqueta del render (100 ms), 1 vigia de aplazadas (30 ms),
// 2 grupo esperando al LOD (20 ms), 3 envio esperando culls antes del LOD (20 ms), 4 ayuda del render cortada (20 ms).
inline std::atomic<uint64_t> g_plazo[5] {};
// (cull16) Escrituras de bits del grupo: sin fallo por el backing (pagina con bytes de la GPU), normales, no escritas (bytes de
// la GPU en la salida misma: su resultado es mas nuevo), con espera (put-in en curso).
inline std::atomic<uint64_t> g_esc_backing {0}, g_esc_normal {0}, g_esc_gpu {0}, g_esc_espera {0};
inline std::mutex& g_m_estado0 = *new std::mutex; // (vigia) el estado de registros del envio (DCB), visible para el volcado
inline std::mutex& g_m_estado1 = *new std::mutex; // (vigia) el de las ACB
// (paso 2c) Medida por partes del coste en el hilo de render de Consumir (por dispatch del cull en la ventana D).
enum FaseN : int { FTablaCb, FTrozos, FSalidas, FBloque, FEncolar, FN };
inline const char* const kFase[FN] = {"tabla+CB", "trozos", "salidas (limpias + put-in)", "objeto caliente", "encolar"};
inline thread_local int64_t t_fase0 = 0;
inline void Fase(int f) noexcept {
	const int64_t a = AhoraNs();
	if (t_fase0 != 0 && f >= 0 && f < FN) g_nat.fase_ns[f].fetch_add(static_cast<uint64_t>(a - t_fase0), std::memory_order_relaxed);
	t_fase0 = a;
}
// (12-08 cull-rapido) Coste total del cull nativo en el hilo de render (todo el gancho de renderCompute, cualquier dispatch).
inline std::atomic<uint64_t> g_render_total_ns {0}, g_render_total_n {0}, g_render_total_max {0};
inline void NotaRenderTotal(uint64_t ns) noexcept {
	g_render_total_ns.fetch_add(ns, std::memory_order_relaxed);
	g_render_total_n.fetch_add(1, std::memory_order_relaxed);
	uint64_t m = g_render_total_max.load(std::memory_order_relaxed);
	while (ns > m && !g_render_total_max.compare_exchange_weak(m, ns, std::memory_order_relaxed)) {}
}
inline void NotaHook(uint64_t ns) noexcept {
	const int l = VentanaNativa() ? 1 : 0;
	g_nat.hook_ns[l].fetch_add(ns, std::memory_order_relaxed);
	g_nat.hook_n[l].fetch_add(1, std::memory_order_relaxed);
}
// (paso 2c) Lo que escribio la CPU en cada salida nativa (ultimo), para comprobar tras el asentado que nadie lo piso.
inline std::mutex& g_escritos_m = *new std::mutex;
inline auto&       g_escritos   = *new std::unordered_map<uint64_t, std::vector<uint32_t>>;
inline std::unordered_map<uint64_t, int64_t>& g_esc_ns  = *new std::unordered_map<uint64_t, int64_t>;
inline void GuardarEscrito(uint64_t at, const std::vector<uint32_t>& v) {
	std::lock_guard lock(g_escritos_m);
	if (g_escritos.size() > 8192) g_escritos.clear();
	g_escritos[at] = v;
	if (g_esc_ns.size() > 8192) g_esc_ns.clear();
	g_esc_ns[at] = AhoraNs();
}
// (paso 3o) Para demostrar quien pisa una salida nativa: salidas de culls/cascadas que fueron a la GPU (direccion, bytes,
// cuando, cascada?) y cuando escribio la CPU cada salida nativa.
struct SalGpu {
	uint64_t at, n;
	int64_t  ns;
	bool     casc, render = false; // render: el hilo de render lo corrio en la GPU (no estaba reclamado)
};
inline std::mutex&                          g_salgpu_m = *new std::mutex;
inline std::vector<SalGpu>&                 g_salgpu   = *new std::vector<SalGpu>;
// (cull12) Ultima escritura de un cull en la GPU por pagina de 4 KiB (para poseer la pagina: SalidaLista).
inline std::array<std::atomic<uint64_t>, 8192>& g_pag_gpu_p  = *new std::array<std::atomic<uint64_t>, 8192>;
inline std::array<std::atomic<int64_t>, 8192>&  g_pag_gpu_ns = *new std::array<std::atomic<int64_t>, 8192>;
inline void NotaPagGpu(uint64_t at, uint64_t n) noexcept {
	if (at < 0x10000 || n == 0) return;
	const int64_t ahora = AhoraNs();
	for (uint64_t p = at >> 12u; p <= (at + n - 1u) >> 12u; ++p) {
		const size_t i = (p * 0x9e3779b97f4a7c15ull) >> 51u;
		g_pag_gpu_p[i].store(p, std::memory_order_relaxed);
		g_pag_gpu_ns[i].store(ahora, std::memory_order_relaxed);
	}
}
// -1: la pagina no la escribio un cull en la GPU que se sepa (otra cosa: copia, put-in...); si no, ns de la ultima.
[[nodiscard]] inline int64_t PagGpuNs(uint64_t p) noexcept {
	const size_t i = (p * 0x9e3779b97f4a7c15ull) >> 51u;
	return g_pag_gpu_p[i].load(std::memory_order_relaxed) == p ? g_pag_gpu_ns[i].load(std::memory_order_relaxed) : -1;
}
inline void NotaSalGpu(uint64_t at, uint64_t n, bool casc, bool render = false) {
	if (at < 0x10000 || n == 0) return;
	NotaPagGpu(at, n);
	std::lock_guard lock(g_salgpu_m);
	if (g_salgpu.size() >= 8192) g_salgpu.erase(g_salgpu.begin(), g_salgpu.begin() + 4096);
	g_salgpu.push_back({at, n, AhoraNs(), casc, render});
}
// Tras el asentado de una salida nativa (hilo del juego): los bytes que va a leer el juego == los escritos?
template <typename LeerJuego>
inline void ComprobarNativa(uint64_t at, uint64_t bytes, LeerJuego&& leer_juego) {
	std::vector<uint32_t> esc;
	{
		std::lock_guard lock(g_escritos_m);
		const auto it = g_escritos.find(at);
		if (it == g_escritos.end()) return;
		esc = it->second;
	}
	const uint64_t n = std::min<uint64_t>(esc.size() * 4u, bytes);
	thread_local std::vector<uint32_t> g;
	g.resize((n + 3u) / 4u);
	if (n == 0 || !leer_juego(at, g.data(), n)) return;
	const bool igual = std::memcmp(g.data(), esc.data(), n) == 0;
	(igual ? g_nat.intactos : g_nat.pisados).fetch_add(1, std::memory_order_relaxed);
	if (!igual) MarcarPisada(at, n);
	if (!igual && g_pis_marcas.load() <= 20) {
		std::printf("[cull-nativo-ab] salida PISADA 0x%llx: solo sus paginas a la GPU 30 s (el resto sigue nativo)\n", static_cast<unsigned long long>(at));
		std::fflush(stdout);
	}
	if (!igual) {
		static std::atomic<int> avisos {0};
		if (avisos.fetch_add(1) < 10) {
			uint32_t w = 0;
			while (w + 1u < (n + 3u) / 4u && g[w] == esc[w]) ++w;
			int64_t t_esc = 0;
			{
				std::lock_guard lock(g_escritos_m);
				if (const auto it = g_esc_ns.find(at); it != g_esc_ns.end()) t_esc = it->second;
			}
			const int64_t ahora = AhoraNs();
			std::printf("[cull-nativo-ab] PISADO: salida nativa 0x%llx (%llu bytes) cambio entre la escritura de la CPU (hace %.2f ms) y la lectura "
			            "del juego: palabra %u (+0x%x) CPU 0x%08x memoria 0x%08x | ultima tabla traducida en esa salida 0x%llx (paso 3x)\n",
			            static_cast<unsigned long long>(at), static_cast<unsigned long long>(n), t_esc ? (ahora - t_esc) / 1e6 : -1.0, w, w * 4u, esc[w], g[w],
			            static_cast<unsigned long long>(TablaTraducida(at)));
			// Salidas de culls a la GPU que se solapan con esta (en los ultimos 2 s): quien la escribe.
			std::lock_guard lock(g_salgpu_m);
			int impresas = 0;
			for (auto it = g_salgpu.rbegin(); it != g_salgpu.rend() && impresas < 4; ++it)
				if (it->at < at + n && at < it->at + it->n && ahora - it->ns < 2'000'000'000ll) {
					std::printf("[cull-nativo-ab]   la solapa un %s que fue a la GPU (%s): 0x%llx (%llu bytes) hace %.2f ms\n", it->casc ? "cascada" : "cull",
					            it->render ? "corrido por el render" : "decidido en el envio", static_cast<unsigned long long>(it->at),
					            static_cast<unsigned long long>(it->n), (ahora - it->ns) / 1e6);
					++impresas;
				}
			if (impresas == 0) std::printf("[cull-nativo-ab]   ningun cull/cascada a la GPU la solapa en 2 s (otra cola o la CPU del juego)\n");
			std::fflush(stdout);
		}
	}
}
// (paso 2c) Por que no se aplazo una etiqueta con culls pendientes (la primera condicion que fallo).
enum EtiqNo : int { ENoForma, ENoEtiqLote, ENoSombra, ENoDiferidas, ENoE1, ENoParColas, ENoEspec, ENoNada };
inline const char* const kEtiqNo[8] = {"no es un 1 de 64 bits", "etiq-lote", "sombra de etiquetas (WatchPolled/NativeAllOn)", "etiquetas diferidas (P7)",
                                       "E1 pendiente", "colas paralelas", "especulacion", "sin pendientes al aplazar"};
inline void NotaEtiqNo(int m) noexcept {
	if (m >= 0 && m < 8) g_nat.etiq_no[m].fetch_add(1, std::memory_order_relaxed);
}
// Quien anota la etiqueta para los WAIT_REG_MEM (sombra de etiquetas), puesta por graphicsRun.cpp.
inline void (*g_nota_etiqueta)(uint64_t at, uint64_t valor) = nullptr;
// ===== (cull16) Cache EXACTA por objeto entre fotogramas (grupo de hilos) =====
// Log 20261208-065201-601 ([cull-mixto] cull13 desglose, quieto): GRUPO estado LOD 2,92 ms/fot + planos 0,46 + resto principal
// 1,54 + cascadas 4,09 = ~9,1 ms/fot de CPU para 17,7 culls principales y sus cascadas, con la camara y los objetos QUIETOS:
// las mismas entradas, el mismo resultado, cada fotograma. Un cull nativo solo depende de: su firma (user data s0-s11, grupos,
// los V# de la tabla que lee, el CB entero), los trozos, los Est de sus bloques del LOD (rec 0-6, par, banderas: la version
// del bloque, que Lod() sube SOLO si algo de eso cambia) y, en las cascadas, los u16 de A (s8) leidos por instancia. Si todo
// es igual BIT A BIT (memcmp, sin hash que pueda colisionar) se reutilizan sus bits; las salidas son las de la tabla de ahora.
// No se cachea: un estado leido de la memoria del juego (no del estado nativo), la HiZ en la CPU, un calculo rechazado.
// Red: 1 de cada 64 aciertos se recalcula y se compara; una diferencia apaga la cache para toda la partida (MAL, en [cull14]).
// KYTY_CULL_NATIVO_CACHE=0 la apaga.
struct CacheCull {
	uint64_t                                    epoca = 0;
	bool                                        casc  = false;
	std::vector<uint32_t>                       firma, td;
	std::vector<std::pair<uint64_t, uint64_t>>  bl;  // (bloque, version)
	std::vector<uint8_t>                        bl_nu; // su t_no_unico (unico_ns >= 100 ms) al calcular
	std::vector<std::pair<uint64_t, uint32_t>>  a;   // (cascadas) lecturas de A (direccion, valor)
	std::array<std::vector<uint32_t>, 4>        bits;
	bool                                        tibio = false;
};
inline std::mutex& g_cc_m = *new std::mutex;
inline std::unordered_map<uint64_t, std::shared_ptr<const CacheCull>>& g_cc = *new std::unordered_map<uint64_t, std::shared_ptr<const CacheCull>>;
inline std::atomic<bool>     g_cc_apagada {false};
inline uint64_t              g_cc_bytes = 0; // (bajo g_cc_m)
inline std::atomic<uint64_t> g_cc_acierto[2] {}, g_cc_fallo[2] {}, g_cc_no[2] {}, g_cc_comprob {0}, g_cc_mal {0};
inline thread_local std::vector<std::pair<uint64_t, uint32_t>> t_rec_a;
[[nodiscard]] inline bool CacheOn() noexcept {
	static const bool on = [] { const char* e = std::getenv("KYTY_CULL_NATIVO_CACHE"); return e == nullptr || e[0] != '0'; }();
	return on && !g_cc_apagada.load(std::memory_order_relaxed);
}
// Lectura que hace el `estado` del grupo cuando el estado nativo no la tiene (cull16: grabada para la cache).
inline void NotaLecturaMem(uint64_t at, const void* out, uint64_t n, bool ok) {
	if (!t_rec) return;
	if (t_pista_mapa == 3) { // A de la cascada (memoria del juego / instantanea): se vuelve a leer y comparar
		if (ok && n == 4 && t_rec_a.size() < 65536) {
			uint32_t v;
			std::memcpy(&v, out, 4);
			t_rec_a.emplace_back(at, v);
		} else t_rec_no = true;
	} else if (t_pista_mapa == 1 || t_pista_mapa == 2) t_rec_no = true; // un estado de la memoria del juego: no cacheable
}
// Las entradas del calculo (las mismas lecturas que Calcular / CalcularCascada). False: no se pudo (sin cache).
template <typename Leer>
inline bool CcReunir(bool casc, const Instantanea& ins, Leer&& leer, std::vector<uint32_t>& firma, std::vector<uint32_t>& td,
                     std::array<Vs, 8>& t) {
	const uint32_t* sg       = ins.sgpr.data();
	const uint64_t  tabla_at = (sg[12] | (uint64_t {sg[13]} << 32u)) & 0xFFFFFFFFFFFFull;
	if (tabla_at < 0x10000 || ins.grupos == 0) return false;
	std::array<uint32_t, 88> cb {};
	Vs                       tro;
	firma.clear();
	if (!casc) {
		if (!leer(tabla_at, t.data(), sizeof(Vs) * 8)) return false;
		const Vs&      cbv    = t[7];
		const uint64_t cb_tam = cbv.Stride() != 0 ? uint64_t {cbv.Stride()} * cbv.Records() : uint64_t {cbv.Records()};
		if (cbv.Base() < 0x10000 || cb_tam < 352 || !leer(cbv.Base(), cb.data(), sizeof(cb))) return false;
		tro = t[1];
		firma.insert(firma.end(), sg + 8, sg + 12);
		firma.insert(firma.end(), t[0].f, t[0].f + 4);
		firma.insert(firma.end(), t[1].f, t[1].f + 4);
		firma.push_back(cbv.Stride()), firma.push_back(cbv.Records());
		firma.insert(firma.end(), cb.begin(), cb.end());
	} else {
		if (!leer(tabla_at, t.data(), sizeof(Vs) * 3)) return false;
		if (t[2].Base() < 0x10000 || !leer(t[2].Base(), cb.data(), 284)) return false;
		std::memcpy(tro.f, sg + 4, 16);
		firma.insert(firma.end(), sg, sg + 12);
		firma.insert(firma.end(), cb.begin(), cb.begin() + 71);
	}
	firma.push_back(ins.grupos), firma.push_back(casc ? 1u : 0u);
	const uint32_t trozos = cb[0];
	if (trozos == 0 || tro.Stride() < 64 || (tro.Stride() & 3u) != 0 || tro.Base() < 0x10000) return false;
	const uint64_t n_leer = std::min<uint64_t>(trozos, tro.Records());
	const uint64_t bytes  = n_leer * tro.Stride();
	if (bytes > (uint64_t {8} << 20u)) return false;
	td.resize(bytes / 4u);
	return bytes == 0 || leer(tro.Base(), td.data(), bytes);
}
[[nodiscard]] inline uint64_t CcClave(const std::vector<uint32_t>& firma, bool casc) noexcept {
	// Principal: s8-s11 (registro) + V# del LOD y de los trozos; cascada: s0-s11 + el CB (sus 5 cascadas solo difieren ahi).
	uint64_t       h = casc ? 0x9e3779b97f4a7c15ull : 0xc2b2ae3d27d4eb4full;
	const size_t   n = casc ? firma.size() : std::min<size_t>(firma.size(), 12);
	for (size_t i = 0; i < n; ++i) h = (h ^ firma[i]) * 0x100000001b3ull, h ^= h >> 29u;
	return h;
}
// Con g_estado_sm tomado (compartido): los bloques grabados siguen como estaban.
[[nodiscard]] inline bool CcBloquesIguales(const CacheCull& e) {
	if (e.epoca != g_mapa_epoca.load(std::memory_order_relaxed)) return false;
	const int64_t ahora = AhoraNs();
	for (size_t q = 0; q < e.bl.size(); ++q) {
		const auto it = g_bloques.find(e.bl[q].first);
		if (it == g_bloques.end() || it->second.version != e.bl[q].second) return false;
		if (ahora - it->second.ult_ns >= 5'000'000'000ll - 50'000'000ll) return false; // (EstVale: vivo; con margen)
		if ((ahora - it->second.unico_ns >= 100'000'000ll) != (e.bl_nu[q] != 0)) return false;
	}
	return true;
}
// El calculo del grupo con la cache (con g_estado_sm tomado y EstValeNuevo hecho). Mismo contrato que Calcular /
// CalcularCascada: -1 = calculado (r->bits), >= 0 = rechazado.
template <typename Estado, typename Leer>
inline int CalcularConCache(bool casc, const Instantanea& ins, Resultado& r, Vs* sal, uint64_t* sal2, Estado&& estado, Leer&& leer) {
	const auto calc = [&](Resultado& rr) -> int {
		return casc ? CalcularCascada(ins.sgpr.data(), ins.grupos, &rr, sal2, estado) : Calcular(ins.sgpr.data(), 14, ins.grupos, &rr, sal, estado, leer, false);
	};
	const int ci = casc ? 1 : 0;
	if (!CacheOn() || (!casc && HizCpuUsable() != nullptr)) return calc(r);
	thread_local std::vector<uint32_t> firma, td, firma2, td2;
	std::array<Vs, 8>                  t {};
	if (!CcReunir(casc, ins, leer, firma, td, t)) {
		g_cc_no[ci].fetch_add(1, std::memory_order_relaxed);
		return calc(r);
	}
	const uint64_t                   clave = CcClave(firma, casc);
	std::shared_ptr<const CacheCull> e;
	{
		std::lock_guard l(g_cc_m);
		if (const auto it = g_cc.find(clave); it != g_cc.end()) e = it->second;
	}
	const int nb = casc ? 2 : 4;
	if (e != nullptr && e->casc == casc && e->firma == firma && e->td == td && CcBloquesIguales(*e)) {
		bool a_igual = true;
		for (const auto& [at, v]: e->a) {
			uint32_t x = 0;
			if (!leer(at, &x, 4) || x != v) {
				a_igual = false;
				break;
			}
		}
		if (a_igual) {
			const uint64_t n = g_cc_acierto[ci].fetch_add(1, std::memory_order_relaxed) + 1;
			if (n % 64 != 0) {
				for (int k = 0; k < nb; ++k) r.bits[k] = e->bits[k];
				r.palabras = ins.grupos;
				t_tibio    = e->tibio;
				if (!casc)
					for (int k = 0; k < 4; ++k) sal[k] = t[2 + k];
				else sal2[0] = t[0].Base(), sal2[1] = t[1].Base();
				return -1;
			}
			// Comprobacion (1 de 64): se calcula y se compara al bit.
			g_cc_comprob.fetch_add(1, std::memory_order_relaxed);
			const int rc = calc(r);
			bool      ok = rc == -1 && t_tibio == e->tibio;
			for (int k = 0; ok && k < nb; ++k) ok = r.bits[k] == e->bits[k];
			if (!ok) {
				g_cc_mal.fetch_add(1, std::memory_order_relaxed);
				if (!g_cc_apagada.exchange(true, std::memory_order_relaxed)) {
					std::printf("[cull14] AVISO: la cache por objeto (%s) dio bits distintos al recalcular: cache APAGADA para toda la partida\n",
					            casc ? "cascada" : "principal");
					std::fflush(stdout);
				}
			}
			return rc;
		}
	}
	g_cc_fallo[ci].fetch_add(1, std::memory_order_relaxed);
	// Fallo: se calcula grabando lo que lee.
	t_rec = true, t_rec_no = false, t_rec_n = 0;
	t_rec_a.clear();
	const int rc = calc(r);
	t_rec        = false;
	if (rc != -1 || t_rec_no) {
		g_cc_no[ci].fetch_add(1, std::memory_order_relaxed);
		return rc;
	}
	// Las entradas no cambiaron mientras se calculaba (los trozos y el CB se leen otra vez): si no, no se guarda.
	std::array<Vs, 8> t2 {};
	if (!CcReunir(casc, ins, leer, firma2, td2, t2) || firma2 != firma || td2 != td) return rc;
	auto n   = std::make_shared<CacheCull>();
	n->epoca = g_mapa_epoca.load(std::memory_order_relaxed);
	n->casc  = casc;
	n->firma = firma;
	n->td    = td;
	n->tibio = t_tibio;
	n->a     = t_rec_a;
	const int64_t ahora = AhoraNs();
	for (uint32_t q = 0; q < t_rec_n; ++q) {
		const auto it = g_bloques.find(t_rec_bl[q]);
		if (it == g_bloques.end()) return rc;
		n->bl.emplace_back(t_rec_bl[q], it->second.version);
		n->bl_nu.push_back(ahora - it->second.unico_ns >= 100'000'000ll ? 1 : 0);
	}
	for (int k = 0; k < nb; ++k) n->bits[k] = r.bits[k];
	const uint64_t bytes = (n->firma.size() + n->td.size() + uint64_t {ins.grupos} * nb) * 4u + n->a.size() * 16u + 256u;
	std::lock_guard l(g_cc_m);
	// Tope de RAM: 48 MiB (quieto: ~50 objetos x ~40 KB = ~2 MiB); al pasarlo se vacia y se vuelve a llenar.
	uint64_t& s_bytes = g_cc_bytes;
	if (s_bytes + bytes > (uint64_t {48} << 20u) || g_cc.size() > 8192) g_cc.clear(), s_bytes = 0;
	if (const auto it = g_cc.find(clave); it != g_cc.end()) {
		const uint64_t viejo = (it->second->firma.size() + it->second->td.size()) * 4u;
		s_bytes -= std::min(s_bytes, viejo);
	}
	s_bytes += bytes;
	g_cc[clave] = std::move(n);
	return rc;
}
template <typename Escribir, typename LeerCrudo>
inline void HacerNativo(Instantanea& ins, Escribir&& escribir, LeerCrudo&& leer_crudo) {
	// (12-10) Encolado antes de un cambio de mundo: sus salidas son memoria que la carga libera/reutiliza. Ni se calcula ni
	// se escribe (el dispatch ya no existe en la GPU: el mundo nuevo vuelve a pedir sus culls).
	if (ins.mundo != g_reinicios.load(std::memory_order_acquire)) {
		g_mundo_viejo.fetch_add(1, std::memory_order_relaxed);
		return;
	}
	{
		const int64_t e0 = AhoraNs();
		while (g_lod_hechos.load(std::memory_order_acquire) < ins.lod_seq) {
			if (AhoraNs() - e0 > 20'000'000) {
				g_nat.lod_tarde.fetch_add(1, std::memory_order_relaxed);
				g_plazo[2].fetch_add(1, std::memory_order_relaxed); // (cull16)
				break;
			}
			std::this_thread::yield();
		}
		g_nat.lod_espera_ns.fetch_add(static_cast<uint64_t>(AhoraNs() - e0), std::memory_order_relaxed);
	}
	const int64_t t0   = AhoraNs();
	// (paso 3s) Los trozos ya no se copian aqui y otra vez en Calcular: Calcular los lee una vez de la memoria del juego
	// directamente a su vector (log 20261204-022736: copias 220-340 ms / 5 s en el grupo de hilos).
	const auto    leer = [&](uint64_t at, void* out, uint64_t n) {
		if (ins.Leer(at, out, n)) return true;
		return ins.trozos_n != 0 && at >= ins.trozos_at && at + n <= ins.trozos_at + ins.trozos_n && leer_crudo(at, out, n);
	};
	const auto    estado = [&](uint64_t at, void* out, uint64_t n) {
		if (TomarEstado(at, out, n)) return true;
		const bool ok = leer(at, out, n);
		NotaLecturaMem(at, out, n, ok); // (cull16: grabacion de la cache)
		return ok;
	};
	if (ins.cascada) { // (cascadas)
		if (ins.s8_n != 0) {
			// (paso 3p) A (hasta 1 MiB) se copiaba entera en cada una de las 5 cascadas de un objeto: una copia por hilo,
			// reutilizada 2 ms (las cascadas de un objeto llegan seguidas; A la escribe la CPU del juego entre fotogramas).
			const int64_t ts = AhoraNs();
			thread_local uint64_t             c_at = 0, c_n = 0;
			thread_local int64_t              c_ns = 0;
			thread_local std::vector<uint8_t> c_v;
			if (!(c_at == ins.s8_at && c_n == ins.s8_n && ts - c_ns < 2'000'000)) {
				c_v.resize(ins.s8_n);
				if (leer_crudo(ins.s8_at, c_v.data(), c_v.size())) c_at = ins.s8_at, c_n = ins.s8_n, c_ns = ts;
				else c_at = 0;
			} else g_nat.grupo_n[1].fetch_add(1, std::memory_order_relaxed);
			if (c_at == ins.s8_at) ins.rangos.emplace_back(ins.s8_at, c_v);
			g_nat.grupo_ns[0].fetch_add(static_cast<uint64_t>(AhoraNs() - ts), std::memory_order_relaxed);
		}
		const int64_t tc = AhoraNs();
		Resultado rc_r;
		uint64_t  sal2[2] {};
		t_tibio = false;
		int rc  = -1;
		{
			std::shared_lock lock(g_estado_sm);
			EstValeNuevo();
			rc = CalcularConCache(true, ins, rc_r, nullptr, sal2, estado, leer); // (cull16: cache por objeto)
		}
		g_nat.grupo_ns[2].fetch_add(static_cast<uint64_t>(AhoraNs() - tc), std::memory_order_relaxed);
		if (rc >= 0) {
			// (No deberia. Visible en las dos = cada trozo en una de las dos ramas de valor: dibujar de mas, sin huecos.)
			for (int k = 0; k < 2; ++k) rc_r.bits[k].assign(ins.grupos, ~0u);
			g_nat.tibios_tarde.fetch_add(1, std::memory_order_relaxed);
		}
		for (int k = 0; k < 2; ++k) {
			const int e = escribir(ins.salidas[k], rc_r.bits[k].data(), uint64_t {ins.grupos} * 4u);
			if (e == 1) GuardarEscrito(ins.salidas[k], rc_r.bits[k]);
			if (e == 1) g_nat.escritos.fetch_add(1, std::memory_order_relaxed);
			else g_nat.fallo_escritura.fetch_add(1, std::memory_order_relaxed);
		}
		g_nat.calc_ns.fetch_add(static_cast<uint64_t>(AhoraNs() - t0), std::memory_order_relaxed);
		return;
	}
	Resultado     r;
	Vs            sal[4];
	t_tibio = false;
	int rc  = -1;
	const int64_t tc = AhoraNs();
	{
		std::shared_lock lock(g_estado_sm);
		EstValeNuevo();
		rc = CalcularConCache(false, ins, r, sal, nullptr, estado, leer); // (cull16: cache por objeto)
	}
	g_nat.grupo_ns[1].fetch_add(static_cast<uint64_t>(AhoraNs() - tc), std::memory_order_relaxed);
	g_nat.grupo_n[0].fetch_add(1, std::memory_order_relaxed);
	if (rc >= 0) {
		// (No deberia: todo se comprobo al decidir. Bits todos a 1 = dibujar todo, lo seguro en la ruta A.)
		for (auto& b: r.bits) b.assign(ins.grupos, ~0u);
		g_nat.tibios_tarde.fetch_add(1, std::memory_order_relaxed);
	} else if (t_tibio) {
		g_nat.tibios_tarde.fetch_add(1, std::memory_order_relaxed);
	}
	for (int k = 0; k < 4; ++k) {
		const uint64_t dst = sal[k].Base() >= 0x10000 ? sal[k].Base() : ins.salidas[k];
		const int      e   = escribir(dst, r.bits[k].data(), uint64_t {ins.grupos} * 4u);
		if (e == 1) GuardarEscrito(dst, r.bits[k]);
		if (e == 1) g_nat.escritos.fetch_add(1, std::memory_order_relaxed);
		else if (e == 2) g_nat.escritos_lentos.fetch_add(1, std::memory_order_relaxed);
		else g_nat.fallo_escritura.fetch_add(1, std::memory_order_relaxed);
	}
	g_nat.calc_ns.fetch_add(static_cast<uint64_t>(AhoraNs() - t0), std::memory_order_relaxed);
}
// El que llama da `escribir(addr, data, bytes)`: 1 = sin esperar, 2 = esperando escrituras de la GPU, 0 = no pudo.
inline std::atomic<bool> g_grupo_listo {false};
inline std::function<bool()>& g_ayudar = *new std::function<bool()>; // (cull10)
template <typename Escribir, typename LeerCrudo>
inline void ArrancarGrupoLento(Escribir escribir, LeerCrudo leer_crudo);
template <typename Escribir, typename LeerCrudo>
inline void ArrancarGrupo(Escribir escribir, LeerCrudo leer_crudo) {
	if (g_grupo_listo.load(std::memory_order_acquire)) return; // (paso 2e: sin cerrojo por dispatch)
	ArrancarGrupoLento(escribir, leer_crudo);
	g_grupo_listo.store(true, std::memory_order_release);
}
template <typename Escribir, typename LeerCrudo>
inline void ArrancarGrupoLento(Escribir escribir, LeerCrudo leer_crudo) {
	std::lock_guard lock(g_nat.m);
	if (g_nat.arrancado) return;
	g_nat.arrancado = true;
	// (paso 2d) 2 hilos por debajo de la prioridad normal (y fuera de KYTY_RENDER_CPUS): no compiten con el render ni con
	// los hilos del juego (log 20261203-204042-517: +459 ms/s de CPU del proceso en la ventana D).
	// (paso 3q) 3-4 hilos si hay nucleos (log 20261204-013857: 2 hilos al 65 % y el juego esperando la etiqueta ~2 ms/fot).
	// KYTY_CULL_NATIVO_HILOS=n lo fija (1-12).
	// (12-08 cull6) Hilos logicos - 3 (minimo 2, maximo 9): log 20261208-044623 (12 hilos simulados, 3 en el grupo): el
	// grupo 2002 ms / 5 s y la etiqueta del XPR esperando 41,9 ms / 5 s, con ~7 hilos libres. Quedan fuera el render, el
	// hilo del juego que envia y uno de margen; por debajo de normal y fuera de KYTY_RENDER_CPUS (no les quitan CPU).
	// (cull10) Logs 20261208-044623 (3 hilos: fotograma 14,1 ms, juego y resto 3100-3500 ms/s) y 20261208-053425 (9 hilos:
	// 16,4 ms, grupo 2826 ms / 5 s, juego y resto 3792-3836 ms/s, [fps] idle 2,7 ms = el render espera al juego): los 9
	// hilos le quitaban CPU a los JobWorkers. Ahora min(3, logicos/4) (12 hilos: 3; 8: 2), a prioridad minima, y quien
	// espera la etiqueta ayuda a terminar la cola (AntesDeEtiqueta) en vez de dormir.
	const unsigned n = [] {
		if (const char* v = std::getenv("KYTY_CULL_NATIVO_HILOS"); v != nullptr && std::atoi(v) >= 1) return std::min(12u, static_cast<unsigned>(std::atoi(v)));
		const unsigned hw = SimCpus::Logical(std::thread::hardware_concurrency());
		return std::clamp(hw / 4u, 1u, 3u);
	}();
	g_nat.n_hilos = n;
	g_escribir_etiq = [escribir](uint64_t at, const void* d, uint64_t b) -> int {
		return g_escribir_etiq_crudo != nullptr ? g_escribir_etiq_crudo(at, d, b) : escribir(at, d, b); // (cull16)
	};
	// (cull10) Tras cada lote (grupo o ayudante): el ultimo escribe las etiquetas aplazadas.
	// (cull14) Tras cada lote (grupo o ayudante): fuera sus seq; se escriben las etiquetas aplazadas cuya barrera ya esta
	// hecha (antes: solo cuando no quedaba NINGUN cull pendiente, tambien los encolados despues para otros pases).
	static auto terminar = [escribir](const uint64_t* seqs, size_t hechos) {
		std::lock_guard lock(g_nat.m);
		for (size_t k = 0; k < hechos; ++k) g_nat.vivos.erase(seqs[k]);
		g_nat.pendientes.fetch_sub(static_cast<int64_t>(hechos), std::memory_order_acq_rel);
		const uint64_t hh = HechoHastaBajoM();
		g_nat.hecho_hasta.store(hh, std::memory_order_release);
		if (g_nat.etiquetas.empty()) {
			g_nat.cv.notify_all();
			return;
		}
		size_t quedan = 0;
		for (size_t k = 0; k < g_nat.etiquetas.size(); ++k) {
			const auto& e = g_nat.etiquetas[k];
			if (e.barrera > hh) {
				g_nat.etiquetas[quedan++] = e;
				continue;
			}
			// (paso 2b) Las etiquetas del XPR aplazadas: escritas ahora, detras de los bits (el hilo de render no espero).
			const int64_t t_et = AhoraNs();
			if ((g_escribir_etiq_crudo != nullptr ? g_escribir_etiq_crudo(e.at, &e.valor, 8) : escribir(e.at, &e.valor, 8)) == 0)
				g_nat.fallo_etiqueta.fetch_add(1, std::memory_order_relaxed);
			else if (g_nota_etiqueta != nullptr) g_nota_etiqueta(e.at, e.valor);
			g_nat.etiq_ns.fetch_add(static_cast<uint64_t>(AhoraNs() - t_et), std::memory_order_relaxed);
		}
		if (quedan != g_nat.etiquetas.size() && g_nat.etiq_t0 != 0) {
			const uint64_t lat = static_cast<uint64_t>(AhoraNs() - g_nat.etiq_t0);
			g_nat.etiq_lat_ns.fetch_add(lat, std::memory_order_relaxed);
			uint64_t m = g_nat.etiq_lat_max.load(std::memory_order_relaxed);
			while (lat > m && !g_nat.etiq_lat_max.compare_exchange_weak(m, lat, std::memory_order_relaxed)) {}
			g_nat.etiq_t0 = quedan != 0 ? AhoraNs() : 0;
		}
		g_nat.etiquetas.resize(quedan);
		g_nat.cv.notify_all();
	};
	// (cull10) El que espera la etiqueta hace un cull de la cola (true) en vez de dormir; false: cola vacia.
	g_ayudar = [escribir, leer_crudo]() -> bool {
		Instantanea ins;
		{
			std::lock_guard lock(g_nat.m);
			if (g_nat.q.empty() || g_lod_hechos.load(std::memory_order_acquire) < g_nat.q.front().lod_seq) return false; // (sin esperar al LOD)
			ins = std::move(g_nat.q.front());
			g_nat.q.pop_front();
		}
		const bool tib = t_tibio, fro = t_frontera;
		HacerNativo(ins, escribir, leer_crudo);
		t_tibio = tib, t_frontera = fro;
		g_nat.ayudados.fetch_add(1, std::memory_order_relaxed);
		terminar(&ins.seq, 1);
		return true;
	};
	for (unsigned i = 0; i < n; ++i)
		std::thread([escribir, leer_crudo, i] {
			LocalPlatform::SetThreadName("Kyty.CullNativo");
			LocalPlatform::MakeBackgroundThread(std::getenv("KYTY_RENDER_CPUS"));
			// (cull10) Prioridad minima (Windows THREAD_PRIORITY_LOWEST; los JobWorkers del juego van a normal y les ganan
			// siempre la CPU), fuera del nucleo del render.
			LocalPlatform::ShaderWorkerOffCores(0);
			// (cull14) Un lote con algun cull PRINCIPAL se calcula a prioridad normal (el render y el juego esperan su
			// etiqueta: log 20261208-060019, 400-476 ms/5 s a prioridad minima); solo cascadas, a la minima.
			// KYTY_CULL_NATIVO_PRIO_PRINCIPAL=0 lo deja todo a la minima.
			static const bool prio_pri = [] { const char* e = std::getenv("KYTY_CULL_NATIVO_PRIO_PRINCIPAL"); return e == nullptr || e[0] != '0'; }();
			bool normal = false;
			std::vector<Instantanea> lote;
			std::vector<uint64_t>    seqs;
			for (;;) {
				lote.clear();
				{
					std::unique_lock lock(g_nat.m);
					++g_nat.dormidos;
					g_nat.cv_trabajo.wait(lock, [] { return !g_nat.q.empty(); });
					--g_nat.dormidos;
					const size_t parte = std::clamp<size_t>((g_nat.q.size() + g_nat.n_hilos - 1) / std::max(1u, g_nat.n_hilos), 1, 4);
					if (g_nat.q.size() > parte && g_nat.dormidos > 0) g_nat.cv_trabajo.notify_one(); // (el resto para otro)
					for (size_t k = 0; k < parte && !g_nat.q.empty(); ++k) {
						lote.push_back(std::move(g_nat.q.front()));
						g_nat.q.pop_front();
					}
				}
				if (lote.empty()) continue; // (cull10: el ayudante se lo llevo)
#if defined(_WIN32)
				if (prio_pri) {
					bool pri = false;
					for (const auto& l: lote) pri = pri || !l.cascada;
					if (pri != normal) {
						SetThreadPriority(GetCurrentThread(), pri ? 0 : -2); // (THREAD_PRIORITY_NORMAL / LOWEST)
						normal = pri;
						g_nat.prio_cambios.fetch_add(1, std::memory_order_relaxed);
					}
				}
#endif
				seqs.clear();
				for (const auto& l: lote) seqs.push_back(l.seq);
				const double c0 = LocalPlatform::CurrentThreadCpuMs();
				for (auto& ins: lote) HacerNativo(ins, escribir, leer_crudo);
				g_nat.cpu_us.fetch_add(static_cast<uint64_t>(std::max(0.0, LocalPlatform::CurrentThreadCpuMs() - c0) * 1000.0), std::memory_order_relaxed);
				g_nat.activos_bits.fetch_or(uint64_t {1} << (i & 63u), std::memory_order_relaxed);
				terminar(seqs.data(), seqs.size());
			}
		}).detach();
}
// Hilo de render, con el cerrojo del render tomado: true = este dispatch del cull lo hace la CPU (no enviarlo).
// (paso 2b) Etiqueta del XPR (un 1 de 64 bits) con culls nativos pendientes: la escribe el ultimo del grupo de hilos al
// terminar, en vez de esperar en el hilo de render (0,47 ms/fot en el log 20261203-201555-900). False: no hay pendientes
// (se escribe ya, como siempre).
inline bool AplazarEtiqueta(uint64_t at, uint64_t valor) {
	const uint64_t  barrera = g_barrera.load(std::memory_order_acquire);
	std::lock_guard lock(g_nat.m);
	if (g_nat.pendientes.load(std::memory_order_acquire) == 0 || HechoHastaBajoM() >= barrera) { // (cull14: los suyos ya escritos)
		NotaEtiqNo(ENoNada);
		return false;
	}
	g_nat.etiquetas.push_back({at, valor, barrera});
	if (g_nat.etiq_t0 == 0) g_nat.etiq_t0 = AhoraNs();
	g_nat.aplazadas.fetch_add(1, std::memory_order_relaxed);
	return true;
}
[[nodiscard]] inline bool HayPendientes() noexcept { return g_nat.pendientes.load(std::memory_order_acquire) != 0; }
// (paso 2e) Cache por pagina de 4 KiB de "salida lista" (sin bytes de la GPU ni put-in), valida 1 s y mientras ningun cull
// o cascada que escriba en esa pagina vaya a la GPU (InvalidarPaginas): la comprobacion completa una vez por pagina, no
// por dispatch (0,10 ms/fot en el log 20261203-204042-517). La red sigue: intactas / PISADAS tras el asentado.
struct PaginaLista {
	std::atomic<uint64_t> pagina {0};
	std::atomic<int64_t>  hasta {0};
};
inline std::array<PaginaLista, 8192>& g_paginas = *new std::array<PaginaLista, 8192>;
inline PaginaLista& Pag(uint64_t p) noexcept { return g_paginas[(p * 0x9e3779b97f4a7c15ull) >> 51u]; }
inline void InvalidarPaginas(uint64_t at, uint64_t n) noexcept {
	if (at < 0x10000 || n == 0) return;
	for (uint64_t p = at >> 12u; p <= (at + n - 1u) >> 12u; ++p) {
		auto& e = Pag(p);
		if (e.pagina.load(std::memory_order_relaxed) == p) e.hasta.store(0, std::memory_order_relaxed);
	}
}
template <typename Limpio, typename Ocupada>
inline bool SalidaLista(uint64_t at, uint64_t n, Limpio&& limpio, Ocupada&& ocupada) {
	// (paso 2f) Log 20261203-205912-171: 14 salidas PISADAS (paginas enteras, 0x200c12000...) al permitir paginas vigiladas
	// por bytes vecinos de la GPU: la lectura de vuelta / put-in de esa pagina trajo bytes viejos encima de los de la CPU.
	// Vuelve la regla de v2b: nunca en una pagina vigilada (se mira SIEMPRE, tambien con la cache: es barato).
	if (g_vigilada != nullptr && g_vigilada(at, n)) {
		// (cull12) La pagina esta vigilada porque un cull de la GPU de un fotograma anterior escribio ahi (ese cull ahora
		// va a nativo): la salida nativa POSEE la pagina. Solo si TODAS sus paginas las escribio por ultima vez un cull en
		// la GPU hace >= KYTY_CULL_NATIVO_POSEER_MS (40: el juego ya espero esa GPU en 0xab6080, sin espera aqui): se traen
		// sus bytes (la lectura de vuelta que haria un fallo de lectura) y la pagina deja de estar vigilada. Si la escribio
		// otra cosa (copia/put-in del juego, otro dispatch) o es reciente: a la GPU como antes.
		const int64_t ahora0 = AhoraNs();
		bool          poseible = t_en_envio && g_poseer != nullptr && PoseerMs() > 0; // (solo el hilo del juego, en el envio)
		for (uint64_t p = at >> 12u; poseible && p <= (at + n - 1u) >> 12u; ++p) {
			const int64_t w = PagGpuNs(p);
			if (w < 0 || ahora0 - w < PoseerMs() * 1'000'000ll) poseible = false;
		}
		const uint64_t pa = at & ~0xfffull, pn = ((at + n + 0xfffu) & ~0xfffull) - pa;
		if (!poseible || !g_poseer(pa, pn) || g_vigilada(at, n)) {
			g_nat.pag_vigiladas.fetch_add(1, std::memory_order_relaxed);
			return false;
		}
		g_nat.pag_poseidas.fetch_add(1, std::memory_order_relaxed);
	}
	const int64_t ahora = AhoraNs();
	bool          todas = true;
	for (uint64_t p = at >> 12u; p <= (at + n - 1u) >> 12u && todas; ++p) {
		auto& e = Pag(p);
		if (e.pagina.load(std::memory_order_relaxed) != p || e.hasta.load(std::memory_order_relaxed) < ahora) todas = false;
	}
	if (todas) {
		g_nat.pag_cache.fetch_add(1, std::memory_order_relaxed);
		return true;
	}
	g_nat.pag_comprobadas.fetch_add(1, std::memory_order_relaxed);
	if (!limpio(at, n) || ocupada(at, n)) return false;
	for (uint64_t p = at >> 12u; p <= (at + n - 1u) >> 12u; ++p) {
		auto& e = Pag(p);
		e.pagina.store(p, std::memory_order_relaxed);
		e.hasta.store(ahora + 1'000'000'000ll, std::memory_order_relaxed);
	}
	return true;
}
// Las salidas del cull / cascada que se esta traduciendo (las pone AlTraducir), para invalidar si va a la GPU.
inline thread_local uint64_t t_salidas[4] {};
inline thread_local int      t_n_salidas = 0;
// Trozos sin bytes de la GPU vistos hace < 1 s (por base y tamano).
template <typename Limpio>
inline bool TrozosLimpios(uint64_t at, uint64_t n, Limpio&& limpio) {
	static std::mutex                                                     m;
	static auto&                                                          vistos = *new std::unordered_map<uint64_t, std::pair<uint64_t, int64_t>>;
	const int64_t                                                         ahora  = AhoraNs();
	{
		std::lock_guard lock(m);
		const auto it = vistos.find(at);
		if (it != vistos.end() && it->second.first == n && ahora - it->second.second < 1'000'000'000ll) return true;
	}
	if (!limpio(at, n)) return false; // (paso 2e: sin copiar; antes hasta 8 MiB por bufer y segundo en el render)
	std::lock_guard lock(m);
	if (vistos.size() > 65536) vistos.clear();
	vistos[at] = {n, ahora};
	return true;
}
// (cascadas) El mismo modo nativo para un cull de cascada (0xa20750): 2 salidas, sin HiZ.
// (paso 3t) Lo que la primera pasada dejo listo (instantanea hecha): si el DCB va entero a nativo se encola tal cual.
struct LoteNat {
	Instantanea ins;
	bool        casc = false;
};
inline thread_local std::vector<LoteNat> t_lote;
template <typename Leer, typename Crudo, typename Escribir, typename Ocupada, typename Limpio>
inline bool ConsumirCascada(const uint32_t* sgpr, uint32_t nsgpr, uint32_t hilos_x, uint32_t gx, uint32_t gy, uint32_t gz, uint64_t indirecto,
                            Leer&& leer, Crudo&& crudo, Escribir escribir, Ocupada&& ocupada, Limpio&& limpio) {
	const auto no = [](MotNat m) {
		if (t_seco) {
			t_seco_motivo = m;
			return false;
		}
		g_nat.rech[m].fetch_add(1, std::memory_order_relaxed);
		g_nat.casc_gpu.fetch_add(1, std::memory_order_relaxed);
		return false;
	};
	if (t_muestreado) return no(NMuestra);
	if (g_ruta_b.load(std::memory_order_relaxed)) return no(NRutaB);
	if (indirecto != 0 || hilos_x != 32 || gy != 1 || gz != 1 || nsgpr < 14 || gx == 0) return no(NForma);
	Instantanea ins;
	ins.cascada = true;
	std::memcpy(ins.sgpr.data(), sgpr, 14 * 4);
	ins.grupos = gx;
	ins.ns     = AhoraNs();
	const uint64_t    tabla_at = (sgpr[12] | (uint64_t {sgpr[13]} << 32u)) & 0xFFFFFFFFFFFFull;
	std::array<Vs, 3> t {};
	{
		// (La tabla la escribe la CPU al grabar: lectura directa, sin la comprobacion de GPU.)
		if (tabla_at < 0x10000 || !crudo(tabla_at, ins.tab.data(), sizeof(t))) return no(NTabla);
		if (ObjetoLento(tabla_at)) return no(NLento); // (cull9 a)
		std::memcpy(t.data(), ins.tab.data(), sizeof(t));
		ins.tab_at = tabla_at, ins.tab_n = sizeof(t);
	}
	if (t[2].Base() < 0x10000 || !crudo(t[2].Base(), ins.cbb.data(), 284)) return no(NCb);
	uint32_t trozos = 0;
	std::memcpy(&trozos, ins.cbb.data(), 4);
	ins.cb_at = t[2].Base(), ins.cb_n = 284;
	Vs reg, tro, s8v;
	std::memcpy(reg.f, sgpr + 0, 16);
	std::memcpy(tro.f, sgpr + 4, 16);
	std::memcpy(s8v.f, sgpr + 8, 16);
	if (trozos == 0 || (trozos + 31u) / 32u != gx || tro.Stride() < 64 || tro.Base() < 0x10000) return no(NForma);
	{
		const uint64_t n = std::min<uint64_t>(trozos, tro.Records()) * tro.Stride();
		if (n > (uint64_t {8} << 20u)) return no(NGrandes);
		if (n == 0 || !TrozosLimpios(tro.Base(), n, limpio)) return no(NTrozos);
		ins.trozos_at = tro.Base();
		ins.trozos_n  = n;
	}
	for (int k = 0; k < 2; ++k) {
		ins.salidas[k] = t[k].Base();
		if (ins.salidas[k] < 0x10000 || !SalidaLista(ins.salidas[k], uint64_t {gx} * 4u, limpio, ocupada)) return no(NSalidas);
		if (PaginaPisada(ins.salidas[k], uint64_t {gx} * 4u)) return no(NPisada); // (cull8) por objeto/pagina
	}
	// El u16: bufer de la CPU (comprobado sin GPU, leido por el grupo de hilos) o el par del LOD nativo.
	const uint64_t n8     = std::min<uint64_t>(s8v.Records(), (uint64_t {1} << 20u) / std::max<uint32_t>(1u, s8v.Stride())) * s8v.Stride();
	bool           s8_cpu = s8v.Base() >= 0x10000 && n8 != 0 && TrozosLimpios(s8v.Base(), n8, limpio);
	// (paso 3g) Log 20261203-230331: TODO el FRIO (7961 / 5 s) era de cascadas con "par sin LOD": su s8 esta justo detras
	// del registro (s8 - registro = n*32+16) y el par del LOD justo detras de el (+n*64+16): es A (objeto+0xc0, 64 B por
	// instancia; el CS 8a7314e3c98ff22e lee su u16 +6, pc 0x9c), que escribe la CPU del juego y la GPU solo lee (el LOD lo
	// carga en s0, pc 0x2c/0x34). Si s8 es la A de su LOD: de la memoria del juego, aunque la pagina este vigilada.
	if (!s8_cpu && s8v.Base() >= 0x10000 && n8 != 0) {
		std::shared_lock lock(g_estado_sm);
		EstValeNuevo();
		const auto it = g_bloques.find(reg.Base());
		if (it != g_bloques.end() && it->second.a == s8v.Base()) {
			s8_cpu = true;
			if (!t_seco) g_s8_es_a.fetch_add(1, std::memory_order_relaxed);
		}
	}
	if (s8_cpu) {
		ins.s8_at = s8v.Base();
		ins.s8_n  = n8;
	}
	// (paso 2c) El hilo de render ya no espera al hilo aparte del LOD: lo espera el grupo de hilos antes de calcular.
	ins.lod_seq = g_lod_enviados.load(std::memory_order_relaxed);
	{
		std::shared_lock lock(g_estado_sm);
		EstValeNuevo();
		const auto it = g_bloques.find(reg.Base());
		// (paso 3f) Ghidra 0xa20750: pasa objeto+0x48/+0x70/+0xe8/+0x98/+0xc0 como el cull principal; el CS 8a7314e3c98ff22e
		// lee el u16 +6 de s8 (pc 0x9c) = la mitad alta del LOD anterior del PAR (objeto+0x70). Ese par puede ser de otro LOD
		// que el del registro (log 20261203-223048: TODO el FRIO restante era de aqui): su LOD duenno, caliente.
		const Bloque* bp = nullptr;
		if (it != g_bloques.end() && !s8_cpu) {
			if (it->second.par == s8v.Base()) bp = &it->second;
			else if (const auto ip = g_reg_de_par.find(s8v.Base()); ip != g_reg_de_par.end())
				if (const auto ib = g_bloques.find(ip->second); ib != g_bloques.end() && ib->second.par == s8v.Base()) bp = &ib->second;
		}
		if (it == g_bloques.end() || !Templado(it->second, !t_seco) ||
		    (!s8_cpu && (bp == nullptr || !Templado(*bp, !t_seco && bp != &it->second)))) { // (cull17)
			if (!t_seco) NotaFrio(reg.Base(), s8v.Base(), it == g_bloques.end() ? nullptr : &it->second, it != g_bloques.end() && !s8_cpu && bp == nullptr,
			         bp, bp == nullptr ? 0 : g_reg_de_par.count(s8v.Base()) ? g_reg_de_par.at(s8v.Base()) : reg.Base());
			return no(NFrio);
		}
		if (LodFalloReciente(reg.Base(), s8_cpu ? 0 : s8v.Base())) return no(NLodInseguro); // (12-08 cull7) por objeto
		if (!t_seco && !s8_cpu && bp != &it->second) g_par_ajeno_ok.fetch_add(1, std::memory_order_relaxed);
		if (!(AhoraNs() - it->second.unico_ns < 100'000'000ll || LodSeguro(reg.Base(), it->second.tol)) || // (paso 3k: la transicion ya no manda el DCB a la GPU: superconjunto por instancia)
		    (bp != nullptr && bp != &it->second && !(AhoraNs() - bp->unico_ns < 100'000'000ll || LodSeguro(g_reg_de_par.at(s8v.Base()), bp->tol))))
			return no(NLodInseguro); // (paso 3j)
	}
	if (t_seco) { // (paso 3h) primera pasada: podria; (paso 3t) y deja el trabajo hecho para encolarlo sin recalcular
		t_lote.push_back({std::move(ins), true});
		return true;
	}
	ArrancarGrupo(escribir, crudo);
	g_nat.nativos.fetch_add(1, std::memory_order_relaxed);
	g_nat.casc_nativos.fetch_add(1, std::memory_order_relaxed);
	for (int k = 0; k < 2; ++k) RegistrarNativa(ins.salidas[k]);
	{
		std::lock_guard lock(g_nat.m);
		g_nat.pendientes.fetch_add(1, std::memory_order_acq_rel);
		NotaEnVuelo(ins.tab_at); // (cull9 a)
		Encolar(std::move(ins));
		// (paso 2e) Despertar solo si hay un hilo del grupo dormido (un despertar cuesta ~1-2 us en el render).
		if (g_nat.dormidos > 0) g_nat.cv_trabajo.notify_one();
	}
	return true;
}
// `ocupada(at, n)`: hay bytes de la GPU guardados o metiendose ahi (put-in): una escritura de la CPU podria quedar debajo.
template <typename Leer, typename Crudo, typename Escribir, typename Ocupada, typename Limpio>
inline bool ConsumirPrincipal(const uint32_t* sgpr, uint32_t nsgpr, uint32_t hilos_x, uint32_t gx, uint32_t gy, uint32_t gz,
                              uint64_t indirecto, Leer&& leer, Crudo&& crudo, Escribir escribir, Ocupada&& ocupada, Limpio&& limpio) {
	const auto no = [](MotNat m) {
		if (t_seco) {
			t_seco_motivo = m;
			return false;
		}
		g_nat.rech[m].fetch_add(1, std::memory_order_relaxed);
		return false;
	};
	if (t_muestreado) return no(NMuestra);
	if (g_ruta_b.load(std::memory_order_relaxed)) return no(NRutaB);
	if (indirecto != 0 || hilos_x != 32 || gy != 1 || gz != 1 || nsgpr < 14 || gx == 0) return no(NForma);
	t_fase0 = AhoraNs();
	Instantanea ins;
	std::memcpy(ins.sgpr.data(), sgpr, 14 * 4);
	ins.grupos = gx;
	ins.ns     = AhoraNs();
	const uint64_t    tabla_at = (sgpr[12] | (uint64_t {sgpr[13]} << 32u)) & 0xFFFFFFFFFFFFull;
	std::array<Vs, 8> t {};
	{
		if (tabla_at < 0x10000 || !crudo(tabla_at, ins.tab.data(), sizeof(t))) return no(NTabla);
		if (ObjetoLento(tabla_at)) return no(NLento); // (cull9 a)
		std::memcpy(t.data(), ins.tab.data(), sizeof(t));
		ins.tab_at = tabla_at, ins.tab_n = sizeof(t);
	}
	if (t[7].Base() < 0x10000 || !crudo(t[7].Base(), ins.cbb.data(), 352)) return no(NCb);
	uint32_t trozos = 0;
	std::memcpy(&trozos, ins.cbb.data(), 4);
	ins.cb_at = t[7].Base(), ins.cb_n = 352;
	if (trozos == 0 || (trozos + 31u) / 32u != gx || t[1].Stride() < 64 || t[1].Base() < 0x10000) return no(NForma);
	Fase(FTablaCb);
	{
		const uint64_t n = std::min<uint64_t>(trozos, t[1].Records()) * t[1].Stride();
		if (n == 0) return no(NTrozos);
		if (n > (uint64_t {8} << 20u)) return no(NGrandes); // (paso 2d: antes 1 MiB; los copia el grupo de hilos)
		// (paso 2b) Los trozos son datos fijos de la malla: comprobados sin GPU una vez por segundo y por bufer (antes una
		// copia de hasta 1 MiB por dispatch en el hilo de render), leidos por el grupo de hilos.
		if (!TrozosLimpios(t[1].Base(), n, limpio)) return no(NTrozos);
		ins.trozos_at = t[1].Base();
		ins.trozos_n  = n;
	}
	Fase(FTrozos);
	{
		const float h = HizObjeto(t[1].Base()); // (paso 2g)
		// (paso 3f) Vuelve el rechazo SIEMPRE: en 3e (log 20261203-223048) dejarlos pasar con la HiZ de la CPU dio una PISADA
		// (salidas 0x200c92000/0x200c27180/0x200c94390) y el grupo de hilos de 270 a 710 ms por 5 s.
		// (12-08 cull5) Con el mixto, la HiZ que recorta mucho (o sin medir) ya no manda el cull a la GPU: un solo cull del
		// pase en la GPU hace que 0xa1f290 espere la vuelta entera (log 20261208-044623: 326 de 354 DCB por "la HiZ quita
		// mucho", picos 26-49 ms). Se acepta el resultado conservador (superconjunto: sin la HiZ de la GPU, dibuja de mas,
		// nunca de menos). KYTY_CULL_NATIVO_HIZ_ACEPTAR=0 vuelve al rechazo.
		if (HizAceptar() && (h < 0.0f || h > HizMax())) {
			if (!t_seco) {
				g_mixto.hiz_aceptados.fetch_add(1, std::memory_order_relaxed);
				if (h > 0.0f) g_mixto.hiz_frac_milesimas.fetch_add(static_cast<uint64_t>(h * 1000.0f), std::memory_order_relaxed);
				else g_mixto.hiz_sin_medir.fetch_add(1, std::memory_order_relaxed);
			}
		} else {
		if (h < 0.0f) return no(NHizDesc);
		// (12-08 cull-rapido) Sin excepcion por la HiZ de la CPU: quita mucho menos que la de la GPU (log 035644-235: SOBRAN con
		// HiZ 86 % de lo visible en la CPU) y esos trozos de mas los dibuja el render. Nativo solo si la GPU casi no recorta.
		if (h > HizMax()) return no(NHizMucho);
		}
	}
	// Las salidas: sin bytes de la GPU (si no, la escritura de la CPU chocaria con lo que la GPU posee ahi).
	for (int k = 0; k < 4; ++k) {
		ins.salidas[k] = t[2 + k].Base();
		if (ins.salidas[k] < 0x10000 || !SalidaLista(ins.salidas[k], uint64_t {gx} * 4u, limpio, ocupada)) return no(NSalidas);
		if (PaginaPisada(ins.salidas[k], uint64_t {gx} * 4u)) return no(NPisada); // (cull8) por objeto/pagina
	}
	Fase(FSalidas);
	// El LOD de su objeto: el hilo aparte al dia con lo traducido hasta aqui, y el objeto caliente.
	// (paso 2c) El hilo de render ya no espera al hilo aparte del LOD: lo espera el grupo de hilos antes de calcular.
	ins.lod_seq = g_lod_enviados.load(std::memory_order_relaxed);
	{
		Vs reg;
		std::memcpy(reg.f, sgpr + 8, 16);
		std::shared_lock lock(g_estado_sm);
		EstValeNuevo();
		const auto it = g_bloques.find(reg.Base());
		// El par (tabla+0) puede ser de OTRO LOD que el registro (s8): los dos buferes, cada uno con su LOD, calientes.
		const Bloque* bp = nullptr;
		if (it != g_bloques.end()) {
			if (it->second.par == t[0].Base()) bp = &it->second;
			else if (const auto ip = g_reg_de_par.find(t[0].Base()); ip != g_reg_de_par.end())
				if (const auto ib = g_bloques.find(ip->second); ib != g_bloques.end() && ib->second.par == t[0].Base()) bp = &ib->second;
		}
		if (it == g_bloques.end() || bp == nullptr || !Templado(it->second, !t_seco) || !Templado(*bp, !t_seco && bp != &it->second)) { // (cull17)
			if (!t_seco) NotaFrio(reg.Base(), t[0].Base(), it == g_bloques.end() ? nullptr : &it->second, it != g_bloques.end() && bp == nullptr, bp,
			         bp == nullptr ? 0 : g_reg_de_par.at(t[0].Base()));
			return no(NFrio);
		}
		if (LodFalloReciente(reg.Base(), t[0].Base())) return no(NLodInseguro); // (12-08 cull7) por objeto
		if (!t_seco && bp != &it->second) g_par_ajeno_ok.fetch_add(1, std::memory_order_relaxed);
		// (paso 3j) Solo si su LOD no puede diferir del de la GPU: sin transicion y camara quieta e igual al traducir.
		if (!(AhoraNs() - it->second.unico_ns < 100'000'000ll || LodSeguro(reg.Base(), it->second.tol)) || // (paso 3k)
		    (bp != &it->second && !(AhoraNs() - bp->unico_ns < 100'000'000ll || LodSeguro(g_reg_de_par.at(t[0].Base()), bp->tol))))
			return no(NLodInseguro);
	}
	Fase(FBloque);
	if (t_seco) { // (paso 3h) primera pasada: podria; (paso 3t) y deja el trabajo hecho para encolarlo sin recalcular
		t_lote.push_back({std::move(ins), false});
		return true;
	}
	ArrancarGrupo(escribir, crudo);
	g_nat.nativos.fetch_add(1, std::memory_order_relaxed);
	for (int k = 0; k < 4; ++k) RegistrarNativa(ins.salidas[k]);
	{
		std::lock_guard lock(g_nat.m);
		g_nat.pendientes.fetch_add(1, std::memory_order_acq_rel);
		NotaEnVuelo(ins.tab_at); // (cull9 a)
		Encolar(std::move(ins));
		// (paso 2e) Despertar solo si hay un hilo del grupo dormido (un despertar cuesta ~1-2 us en el render).
		if (g_nat.dormidos > 0) g_nat.cv_trabajo.notify_one();
	}
	Fase(FEncolar);
	return true;
}
// ===== (HiZ en la CPU, paso A) Copia de la HiZ de la GPU a memoria propia del emulador, sin esperar. =====
// KYTY_CULL_NATIVO_HIZ_AB=1 en una ventana de KYTY_CONVAR_AB (o KYTY_CULL_NATIVO_HIZ=1 siempre); apagado por defecto.
// Al traducir un cull principal (hilo de render, T# de la HiZ en s0..s7) se pide como mucho una copia cada 8 ms
// (TextureCache::CopiaHostPedir: la imagen a un bufer propio de descarga, sin escribir en la memoria del juego) y se
// recoge cuando la GPU la acabo (sin esperar). Es la HiZ del fotograma en curso o del anterior, en la disposicion del juego.
// Volcado (KYTY_CULL_NATIVO_HIZ_VOLCAR=n, APAGADO por defecto: escribe a disco en el hilo de render): n HiZ a disco (cull-hiz-K.bin: "HIZ1", T# 8 dwords,
// bytes) y, para cada una, los culls principales que se traducen despues (hasta 64: sgpr, tabla, CB, trozos) en
// cull-hiz-K-culls.bin y sus bits de la GPU cuando el juego los lee (cull-hiz-K-bits.bin): datos para simular el test.
inline std::atomic<int>* g_slot_hiz = nullptr;
// (paso 3v) LOD nativo como unica fuente de verdad: KYTY_CULL_NATIVO_LOD_AB=1 en la ventana del modo nativo.
inline std::atomic<int>* g_slot_lod_unico = nullptr;
// (paso 3w) Antes de escribir desde la CPU un bufer que la GPU va a LEER (par / registro del LOD): la cache de buferes del
// render descarta su copia (BufferCache::InvalidateMemoryForWrite, cualquier hilo). Lo pone renderCompute.cpp.
// (12-04) Sin esperas: false = no se pudo sin esperar a otro hilo, o el rango ya no esta mapeado (mapa cambiado).
inline bool (*g_inval_escritura)(uint64_t at, uint64_t n) = nullptr;
inline std::atomic<uint64_t> g_esclod_abortos {0}, g_esclod_lentas {0};
// (paso 3w) Lo que el LOD nativo escribe se guarda aqui (por reclamo) y lo escribe el render al llegar a su dispatch: en el
// orden de la GPU, ni antes (los culls de la GPU del fotograma anterior aun lo leerian) ni despues.
struct EscrituraLod {
	uint64_t             r = 0, p = 0;
	std::vector<uint8_t> wr, wp;
};
inline std::mutex&                                        g_esclod_m = *new std::mutex;
inline std::unordered_map<uint64_t, EscrituraLod>&        g_esclod   = *new std::unordered_map<uint64_t, EscrituraLod>;
inline std::atomic<uint64_t>                              g_esclod_ok {0}, g_esclod_falta {0}, g_lodu_espera_ns {0}, g_lodu_espera_tarde {0};
[[nodiscard]] inline bool LodUnicoOn() noexcept { return !SoloCascadas() && Interruptor(g_slot_lod_unico, "KYTY_CULL_NATIVO_LOD_AB"); } // (12-10: LOD en la GPU en solo cascadas)
// (cull9) Como elige el LOD el shader (replica Lod(), eboot 0xa1f290 / 0xa23020; tabla s12-13: +0 CB, +16 constantes de 0x2d0 B):
//   tam = forz (g[188]) > 0 ? forz : esc (g[187]) * radio (A+60) / dist(A+48..56, camara g[180..182]);
//   LOD = primer k < n_lod-1 (A+4 & 0xffff) con tam >= umbral k (A+16+4k); g[191] >= 0 lo fuerza; tope n_lod-1.
//   Valor de vista v0 = cb9 * (1 - clamp((dist - radio*esc/w0) * 1/cb8)) (w0 = cb2 o A+8), comparado con 0,01 / 0,99.
// (cull9 c) Por que falla el LOD del envio: la lectura que rechaza leer() (bytes escritos por la GPU / sin mapear).
enum LodFalloPor : int { LFEspera, LFTabla, LFCb, LFConst, LFA, LFForma, LFN };
inline const char* const kLodFalloPor[LFN] = {"espera a culls anteriores (20 ms)", "tabla (s12-13)", "CB (tabla+0)", "constantes (tabla+16)",
                                              "A instancias (s0-3)", "forma / relleno R-P"};
inline std::atomic<uint64_t> g_lodf_por[LFN] {};
// (cull17) A del LOD leida por el backing en una pagina vigilada sin bytes propios de la GPU / con bytes de la GPU (a la GPU).
inline std::atomic<uint64_t> g_lodu_a_vecina {0}, g_lodu_a_gpu {0};
inline std::atomic<uint64_t> g_lodu_hechos {0}, g_lodu_fallos {0}, g_lodu_saltados {0}, g_lodu_inst {0}, g_lodu_ns {0}, g_lodu_lotes_rotos {0};
[[nodiscard]] inline bool HizActiva() noexcept {
	static const bool siempre = [] { const char* v = std::getenv("KYTY_CULL_NATIVO_HIZ"); return v != nullptr && v[0] == '1'; }();
	// (12-08 cull-rapido) Ya no con KYTY_CULL_NATIVO=1: la copia de la HiZ a la CPU (descarga de toda la cadena de mips cada
	// 8 ms, dos EndRendering + barrera AllCommands->Host, un bufer Vulkan nuevo y dos memcpy enteros) iba en el hilo de render.
	return siempre || (AbLosNombra() && Interruptor(g_slot_hiz, "KYTY_CULL_NATIVO_HIZ_AB"));
}
[[nodiscard]] inline int HizVolcar() noexcept {
	static const int n = [] { const char* v = std::getenv("KYTY_CULL_NATIVO_HIZ_VOLCAR"); return v != nullptr ? std::atoi(v) : 0; }(); // (12-04: 0 por defecto, sin E/S a disco en el hilo de render)
	return n;
}
// Hilo de render, en cada cull principal traducido (sgpr: s0..s7 = T# de la HiZ, s12..s13 = tabla, +112 = CB).
// `pedir(addr)` / `recoger(bytes, addr, mips)`: TextureCache (mips: {mip, ancho, alto, fila, offset}); `crudo`: lectura.
template <typename Pedir, typename Recoger, typename Crudo>
inline void HizPorDispatch(const uint32_t* sgpr, Pedir&& pedir, Recoger&& recoger, Crudo&& crudo) {
	if (!Verificar() || !HizActiva()) return;
	thread_local std::vector<uint8_t> v;
	uint64_t                          addr = 0;
	thread_local std::vector<std::array<uint64_t, 5>> mips;
	if (recoger(v, addr, mips)) {
		g_hizc.recogidas.fetch_add(1, std::memory_order_relaxed);
		auto h = std::make_shared<HizCpu>();
		h->datos.resize(v.size() / 4u);
		std::memcpy(h->datos.data(), v.data(), h->datos.size() * 4u);
		h->address = addr;
		for (const auto& m: mips) { // {mip, ancho, alto, fila, offset}
			if (m[0] >= 16 || h->nivel[m[0]] != nullptr || m[4] / 4u + m[3] * m[2] > h->datos.size()) continue;
			h->nivel[m[0]]     = h->datos.data() + m[4] / 4u;
			h->ancho_mip[m[0]] = static_cast<uint32_t>(m[1]);
			h->alto_mip[m[0]]  = static_cast<uint32_t>(m[2]);
			h->fila[m[0]]      = static_cast<uint32_t>(m[3]);
			h->mips            = std::max<uint32_t>(h->mips, static_cast<uint32_t>(m[0]) + 1u);
		}
		h->ancho = h->ancho_mip[0];
		h->alto  = h->alto_mip[0];
		std::lock_guard lock(g_hizc.m);
		std::memcpy(h->vista_proy, g_hizc.vp_pedido.data(), 64);
		h->t_copia = g_hizc.t_pedido;
		h->numero = ++g_hizc.copias;
		g_hizc.anillo[h->numero % 4] = h;
		g_hizc.actual.store(h.get(), std::memory_order_release);
		if (g_hizc.volcados < HizVolcar()) {
			const int k = g_hizc.volcados++;
			char      nombre[64];
			std::snprintf(nombre, sizeof(nombre), "cull-hiz-%d.bin", k);
			if (FILE* f = std::fopen(nombre, "wb")) { // "HIZ2", T#, direccion, matriz, mips {mip, ancho, alto, fila}, floats
				std::fwrite("HIZ2", 1, 4, f);
				std::fwrite(sgpr, 4, 8, f);
				std::fwrite(&addr, 8, 1, f);
				std::fwrite(h->vista_proy, 4, 16, f);
				std::fwrite(&h->mips, 4, 1, f);
				for (uint32_t m = 0; m < h->mips; ++m) {
					const uint64_t off = h->nivel[m] ? static_cast<uint64_t>(h->nivel[m] - h->datos.data()) : 0;
					const uint32_t d[4] = {m, h->ancho_mip[m], h->alto_mip[m], h->fila[m]};
					std::fwrite(d, 4, 4, f);
					std::fwrite(&off, 8, 1, f);
				}
				const uint64_t n = h->datos.size();
				std::fwrite(&n, 8, 1, f);
				std::fwrite(h->datos.data(), 4, n, f);
				std::fclose(f);
			}
			if (g_hizc.f_culls != nullptr) std::fclose(g_hizc.f_culls);
			if (g_hizc.f_bits != nullptr) std::fclose(g_hizc.f_bits);
			std::snprintf(nombre, sizeof(nombre), "cull-hiz-%d-culls.bin", k);
			g_hizc.f_culls = std::fopen(nombre, "wb");
			std::snprintf(nombre, sizeof(nombre), "cull-hiz-%d-bits.bin", k);
			g_hizc.f_bits         = std::fopen(nombre, "wb");
			g_hizc.culls_volcados = 0;
			std::printf("[cull-nativo] HiZ volcada (%d): 0x%llx, %ux%u, %u niveles\n", k, static_cast<unsigned long long>(addr), h->ancho,
			            h->alto, h->mips);
			std::fflush(stdout);
		}
	}
	const int64_t ahora = AhoraNs();
	if (ahora - g_hizc.ultimo_pedido < 8'000'000) return; // (como mucho una copia cada 8 ms: ~una por fotograma)
	const uint64_t base = ((sgpr[0] | (uint64_t {sgpr[1]} << 32u)) & 0xFFFFFFFFFFull) << 8u;
	if (base == 0) return;
	g_hizc.ultimo_pedido = ahora;
	std::array<float, 16> vp {};
	const uint64_t        ta = (sgpr[12] | (uint64_t {sgpr[13]} << 32u)) & 0xFFFFFFFFFFFFull;
	std::array<Vs, 8>     t {};
	if (ta < 0x10000 || !crudo(ta, t.data(), sizeof(t)) || t[7].Base() < 0x10000 || !crudo(t[7].Base() + 288, vp.data(), 64)) return;
	// (hiz-cpu 2) Hora de envio de ESTE cull (su fotograma): la entrada del historial de su objeto con la MISMA matriz que
	// lee ahora la GPU (el arena del CB se reutiliza: la direccion sola podria ser de otro fotograma). Sin ella, t = 0 y la
	// copia no se usa para quitar nada.
	int64_t  t_env = 0;
	uint32_t vista = 0;
	if (crudo(t[7].Base() + 12, &vista, 4)) {
		std::lock_guard lm(g_mat_m);
		if (const auto it = g_mat.find(ClaveMat(t[1].Base(), vista)); it != g_mat.end())
			for (uint32_t i = 0; i < std::min<uint32_t>(it->second.n, 8u); ++i)
				if (std::memcmp(it->second.m[i], vp.data(), 64) == 0 && it->second.hiz[i] == base) t_env = std::max(t_env, it->second.t[i]);
	}
	if (pedir(base)) {
		g_hizc.pedidas.fetch_add(1, std::memory_order_relaxed);
		std::lock_guard lock(g_hizc.m);
		g_hizc.vp_pedido = vp;
		g_hizc.t_pedido  = t_env;
	} else {
		g_hizc.rechazadas.fetch_add(1, std::memory_order_relaxed);
	}
}
// Hilo de render: un cull principal traducido mientras se vuelca (sgpr, tabla, CB, trozos). `crudo`: lectura directa.
template <typename Crudo>
inline void HizVolcarCull(const uint32_t* sgpr, uint32_t gx, Crudo&& crudo) {
	if (!HizActiva()) return;
	std::lock_guard lock(g_hizc.m);
	if (g_hizc.f_culls == nullptr || g_hizc.culls_volcados >= 64) return;
	const uint64_t    ta = (sgpr[12] | (uint64_t {sgpr[13]} << 32u)) & 0xFFFFFFFFFFFFull;
	std::array<Vs, 8> t {};
	std::array<uint32_t, 88> cb {};
	if (ta < 0x10000 || !crudo(ta, t.data(), sizeof(t)) || !crudo(t[7].Base(), cb.data(), sizeof(cb))) return;
	const uint64_t n = std::min<uint64_t>(cb[0], t[1].Records()) * t[1].Stride();
	if (n == 0 || n > (uint64_t {4} << 20u)) return;
	std::vector<uint8_t> tro(n);
	if (!crudo(t[1].Base(), tro.data(), n)) return;
	FILE* f = g_hizc.f_culls;
	std::fwrite("CUL1", 1, 4, f);
	std::fwrite(sgpr, 4, 14, f);
	std::fwrite(&gx, 4, 1, f);
	std::fwrite(t.data(), 1, sizeof(t), f);
	std::fwrite(cb.data(), 4, 88, f);
	std::fwrite(&n, 8, 1, f);
	std::fwrite(tro.data(), 1, n, f);
	++g_hizc.culls_volcados;
	for (int k = 2; k < 6; ++k) RegistrarVolcado(t[k].Base());
}
// Hilo del juego, tras el asentado: los bits de la GPU de una salida volcada.
inline void HizVolcarBits(uint64_t at, const void* bytes, uint64_t n) {
	if (!EsVolcado(at)) return;
	std::lock_guard lock(g_hizc.m);
	if (g_hizc.f_bits == nullptr) return;
	std::fwrite("BIT1", 1, 4, g_hizc.f_bits);
	std::fwrite(&at, 8, 1, g_hizc.f_bits);
	std::fwrite(&n, 8, 1, g_hizc.f_bits);
	std::fwrite(bytes, 1, n, g_hizc.f_bits);
	std::fflush(g_hizc.f_bits);
}
// ===== (paso 3) Diseno en el envio (hilo del juego). =====
// En AgcDriverSubmitDcb / SubmitMultiDcbs (codigo del emulador, hilo del juego que envia; sin ganchos en el juego) se
// recorre la DCB (SET_SH_REG, SET_SH_REG_INDIRECT, INDIRECT_BUFFER, DISPATCH_DIRECT) siguiendo los registros de compute
// (programa, hilos, user data). Para cada dispatch del LOD / cull / cascada:
//   - lo mismo que antes al traducir (AlTraducir: LOD a la cola del hilo aparte, muestra de verificacion), aqui;
//   - en la ventana D, el cull (con el mismo filtro de HiZ, salvaguardas y red de PISADA) se calcula en el grupo de
//     hilos y se escribe con escrituras NORMALES de la CPU (memcpy a la memoria del juego: la proteccion y el seguimiento
//     del emulador la ven como cualquier escritura del juego); su tabla queda "reclamada";
//   - al traducir, el hilo de render solo mira si la tabla esta reclamada (una carga) y salta el dispatch; nada mas.
// Comprobaciones de "sin GPU" aqui: pagina no vigilada (Memory::ReadFaults): un rango que la GPU escribio esta vigilado.
inline std::atomic<int>* g_slot_env = nullptr;
[[nodiscard]] inline bool EnvioActivo() noexcept { return VentanaNativa(); } // (la ventana D usa ya este diseno)
struct Env {
	std::atomic<uint64_t> ns_trad_k[4] {}; // (paso 3s) traduccion en el envio: LOD, cascadas, culls (muestra), matriz de la HiZ en la CPU
	std::atomic<uint64_t> dcbs {0}, dispatches {0}, vistos {0}, reclamados {0}, saltados {0}, no_reclamados {0}, ns {0}, lod {0}, ns_trad {0},
	    ns_cons {0}, ns_tablas {0}, tablas_leidas {0};
};
inline Env g_env;
// (vigia) Hilo que vigila que ninguna etiqueta aplazada se quede sin escribir (el juego la espera: ticket / bits del XPR)
// y que, si el juego deja de enviar DCB 3 s, vuelca donde esta cada hilo y que cerrojos estan tomados.
// Etiqueta aplazada mas de KYTY_CULL_NATIVO_VIGIA_MS (30 ms por defecto): se escribe aqui, se cuenta y el modo nativo
// pasa 2 s a la GPU. Coste: un hilo que duerme 5 ms entre miradas (lecturas atomicas).
inline const char* const kFaseEnvio[7] = {"fuera", "esperando el estado de registros", "primera pasada (en seco)",
                                          "esperando culls nativos antes del LOD", "LOD en la CPU (estado tomado)", "segunda pasada", "lote/reclamos"};
template <typename M>
inline const char* Tomado(M& m) {
	if (m.try_lock()) {
		m.unlock();
		return "libre";
	}
	return "TOMADO";
}
inline void VigiaVolcado(int64_t sin_envio_ms) {
	const int64_t ahora = AhoraNs();
	const auto    edad  = [&](const std::atomic<int64_t>& t) { return static_cast<long long>((ahora - t.load()) / 1'000'000); };
	size_t        etiq = 0, cola_nat = 0;
	int64_t       etiq_ms = -1;
	int           dormidos = -1;
	const char*   nat_m = "TOMADO";
	if (g_nat.m.try_lock()) {
		nat_m = "libre", etiq = g_nat.etiquetas.size(), cola_nat = g_nat.q.size(), dormidos = g_nat.dormidos;
		if (g_nat.etiq_t0 != 0) etiq_ms = (ahora - g_nat.etiq_t0) / 1'000'000;
		g_nat.m.unlock();
	}
	const char* sm = "TOMADO";
	if (g_estado_sm.try_lock()) {
		g_estado_sm.unlock();
		sm = "libre";
	} else if (g_estado_sm.try_lock_shared()) {
		g_estado_sm.unlock_shared();
		sm = "TOMADO (compartido)";
	}
	const int fe = g_fase_envio.load();
	std::printf("[cull-nativo-vigia] el juego no envia DCB desde hace %lld ms: envio fase %d (%s, %lld ms) | render escribiendo LOD %d (%lld ms) | "
	            "verificacion LOD %d (%lld ms) | pendientes %lld, cola %zu, hilos dormidos %d/%u, etiquetas aplazadas %zu (%lld ms) | "
	            "cerrojos: grupo %s, estado %s, registros DCB %s ACB %s, LOD escrito %s, cola de verificacion %s | ventana nativa %d, apagado %d\n",
	            static_cast<long long>(sin_envio_ms), fe, kFaseEnvio[fe >= 0 && fe < 7 ? fe : 0], fe != 0 ? edad(g_fase_envio_ns) : 0LL,
	            g_fase_render.load(), g_fase_render.load() != 0 ? edad(g_fase_render_ns) : 0LL, g_fase_verif.load(),
	            g_fase_verif.load() != 0 ? edad(g_fase_verif_ns) : 0LL, static_cast<long long>(g_nat.pendientes.load()), cola_nat, dormidos,
	            g_nat.n_hilos, etiq, static_cast<long long>(etiq_ms), nat_m, sm, Tomado(g_m_estado0), Tomado(g_m_estado1), Tomado(g_esclod_m),
	            Tomado(g_cola.m), VentanaNativa() ? 1 : 0, g_pisado.load() ? 1 : 0);
	std::fflush(stdout);
}
inline void Vigia() {
	LocalPlatform::SetThreadName("Kyty.CullVigia");
	const int64_t tope = [] {
		const char* v = std::getenv("KYTY_CULL_NATIVO_VIGIA_MS");
		return int64_t {v != nullptr && std::atoi(v) > 0 ? std::atoi(v) : 30} * 1'000'000;
	}();
	uint64_t dcbs_ant = g_env.dcbs.load();
	int64_t  t_ultimo = AhoraNs();
	bool     volcado = false;
	for (;;) {
		std::this_thread::sleep_for(std::chrono::milliseconds(5));
		const int64_t ahora = AhoraNs();
		// 1) Etiquetas aplazadas demasiado tiempo: se escriben ya (detras de lo que haya; el juego deja de esperar).
		{
			std::unique_lock lock(g_nat.m, std::try_to_lock);
			if (lock.owns_lock() && !g_nat.etiquetas.empty() && g_nat.etiq_t0 != 0 && ahora - g_nat.etiq_t0 > tope && g_escribir_etiq) {
				const size_t n  = g_nat.etiquetas.size();
				const auto   ms = static_cast<long long>((ahora - g_nat.etiq_t0) / 1'000'000);
				for (const auto& [at, valor, barrera_]: g_nat.etiquetas) {
					if (g_escribir_etiq(at, &valor, 8) == 0) g_nat.fallo_etiqueta.fetch_add(1, std::memory_order_relaxed);
					else if (g_nota_etiqueta != nullptr) g_nota_etiqueta(at, valor);
				}
				g_nat.etiquetas.clear();
				g_nat.etiq_t0 = 0;
				g_nat.cv.notify_all();
				g_vigia_etiquetas.fetch_add(n, std::memory_order_relaxed);
				g_plazo[1].fetch_add(1, std::memory_order_relaxed); // (cull16)
				const uint64_t d = g_vigia_disparos.fetch_add(1, std::memory_order_relaxed);
				MarcarLentosEnVuelo(int64_t {ms} * 1'000'000 + 5'000'000); // (cull9 a) solo los objetos en vuelo, no todo
				if (d < 50 || d % 100 == 0) {
					std::printf("[cull-nativo-vigia] %zu etiqueta(s) aplazada(s) sin escribir tras %lld ms (pendientes %lld): escritas por el vigia; "
					            "sus objetos en vuelo a la GPU 2 s, el resto sigue nativo (disparos %llu)\n",
					            n, ms, static_cast<long long>(g_nat.pendientes.load()), static_cast<unsigned long long>(d + 1));
					std::fflush(stdout);
				}
			}
		}
		// 2) El juego dejo de enviar: volcado (una vez por parada).
		const uint64_t dcbs = g_env.dcbs.load(std::memory_order_relaxed);
		if (dcbs != dcbs_ant) {
			dcbs_ant = dcbs, t_ultimo = ahora;
			if (volcado) {
				std::printf("[cull-nativo-vigia] el juego vuelve a enviar DCB\n");
				std::fflush(stdout);
			}
			volcado = false;
		} else if (!volcado && dcbs != 0 && ahora - t_ultimo > 3'000'000'000) {
			volcado = true;
			VigiaVolcado((ahora - t_ultimo) / 1'000'000);
		}
	}
}
inline void ArrancarVigia() {
	static std::once_flag una;
	std::call_once(una, [] { std::thread(Vigia).detach(); });
}
// (12-08 mixto) KYTY_CULL_NATIVO_MIXTO=1 (APAGADO por defecto; se lee una vez): por objeto, no todo o nada por DCB.
// Por que existia el todo o nada (paso 3h, log 20261203-230331): la etiqueta del XPR (WRITE_DATA, AntesDeEtiqueta) es UNA
// por pase; 0xab6080 la espera (0x8351b0) y luego 0xa1f290 lee los bits de cada objeto (fila param_2[0xb] + obj*0x2d0) con
// su asentado: el primer objeto del pase con bytes de la GPU espera la vuelta de la GPU y los demas ya la tienen, asi que
// saltar el 57 % de los asentados bajo la espera solo un 2 %. Ademas, una salida nativa y otra de la GPU en la MISMA pagina
// harian que la lectura de vuelta de esa pagina trajera bytes viejos de la GPU encima de los de la CPU.
// Log 20261208-041344-592 (b0f19f8): con la HiZ de la GPU decidiendo, TODOS los DCB tienen alguno a la GPU (14735/5 s) y
// el todo o nada deja 0 nativos. Aqui: en la primera pasada se evaluan TODOS los culls del DCB; los que pueden y cuyas
// paginas de salida (4 KiB) no comparte ningun cull que va a la GPU en ese DCB, a nativo; el resto a la GPU como siempre.
// Las paginas nativas no estan vigiladas por la GPU: su asentado en 0xa1f290 no trae nada ni espera (NotaSaltado).
// Paginas de 4 KiB de las salidas de un cull (principal: tabla+0x20.., 4 salidas; cascada: tabla+0, 2), gx*4 bytes cada una.
template <typename Crudo>
inline void PaginasSalida(uint64_t ta, bool casc, uint32_t gx, Crudo&& crudo, std::vector<uint64_t>& out) {
	std::array<Vs, 6> tt {};
	if (ta < 0x10000 || gx == 0 || !crudo(ta, tt.data(), casc ? 32u : 96u)) {
		out.push_back(~0ull); // (sin leer la tabla: comodin, choca con todo)
		return;
	}
	for (int k = casc ? 0 : 2; k < (casc ? 2 : 6); ++k) {
		const uint64_t a = tt[k].Base();
		if (a < 0x10000) continue;
		for (uint64_t pg = a >> 12u; pg <= (a + uint64_t {gx} * 4u - 1u) >> 12u; ++pg) out.push_back(pg);
	}
}
// (paso 3h) DCB con culls: 100 % nativos frente a alguno en la GPU, y por que (el primero que no pudo, por MotNat).
struct Lote {
	std::atomic<uint64_t> limpios {0}, sucios {0}, rotos_2a {0}, ns_seco {0}, motivo[NN + 1] {}, verif_n {0}, verificados {0};
};
inline Lote g_lote;
inline std::array<std::atomic<uint64_t>, 8192>& g_reclamos = *new std::array<std::atomic<uint64_t>, 8192>;
inline std::array<std::atomic<uint64_t>, 8192>& g_vistos   = *new std::array<std::atomic<uint64_t>, 8192>;
inline size_t Hueco(uint64_t a) noexcept { return static_cast<size_t>((a >> 4u) * 0x9e3779b97f4a7c15ull >> 51u); }
// (paso 3q) Reclamo exacto: (tabla, primera salida) con cuenta, no un hueco por la tabla. Antes el hueco de 8192 entradas
// por la direccion de la tabla podia confundir dos dispatches (tabla reutilizada o hueco compartido): uno reclamado que el
// render corria tambien en la GPU (bits de la GPU encima de los de la CPU: la PISADA "memoria con menos bits" del log
// 20261204-013857, sin ningun cull a la GPU decidido en el envio) y otro de la GPU saltado (bits viejos: parpadeo).
inline std::mutex&                                g_recl_m = *new std::mutex;
struct Recl {
	uint64_t first = 0;  // tabla
	uint32_t second = 0; // cuenta
	uint64_t seq = 0;    // (cull14) mayor seq de sus culls nativos (barrera del render al saltarlo)
};
inline std::unordered_map<uint64_t, Recl>& g_recl = *new std::unordered_map<uint64_t, Recl>; // clave -> (tabla, cuenta, seq)
inline std::atomic<uint64_t>                      g_recl_otro {0};
inline uint64_t ClaveRecl(uint64_t ta, uint64_t sal0) noexcept { return ta * 0x9e3779b97f4a7c15ull ^ sal0; }
inline void Reclamar(uint64_t ta, uint64_t sal0, uint64_t seq = 0) {
	std::lock_guard lock(g_recl_m);
	if (g_recl.size() > 65536) g_recl.clear();
	auto& e = g_recl[ClaveRecl(ta, sal0)];
	e.first = ta;
	++e.second;
	e.seq = std::max(e.seq, seq);
}
[[nodiscard]] inline bool TomarReclamo(uint64_t ta, uint64_t sal0) {
	if (ta == 0) return false;
	std::lock_guard lock(g_recl_m);
	const auto it = g_recl.find(ClaveRecl(ta, sal0));
	if (it == g_recl.end() || it->second.first != ta) return false;
	SubirBarrera(it->second.seq); // (cull14) la etiqueta que siga espera a este cull
	if (--it->second.second == 0) g_recl.erase(it);
	return true;
}
inline void MarcarVisto(uint64_t ta) noexcept { g_vistos[Hueco(ta)].store(ta, std::memory_order_release); }
[[nodiscard]] inline bool VistoEnEnvio(uint64_t ta) noexcept {
	if (ta == 0) return false;
	uint64_t v = ta;
	return g_vistos[Hueco(ta)].compare_exchange_strong(v, 0, std::memory_order_acq_rel);
}
// `crudo(at, out, n)`: lectura de la memoria del juego; `vigilada(at, n)`: pagina vigilada (posibles bytes de la GPU);
// `ocupada(at, n)`: put-in; `escribir(at, data, n)`: escritura normal (1 = hecha).
template <typename Crudo, typename Vigilada, typename Ocupada, typename Escribir>
inline void EnEnvio(const uint32_t* dcb, uint32_t dw, Crudo crudo, Vigilada vigilada, Ocupada ocupada, Escribir escribir, int cola = 0) {
	ArrancarVigia(); // (vigia: una vez)
	if (!Verificar() || dcb == nullptr) return;
	// (12-08 b) Modo nativo apagado por una PISADA y sin verificacion pedida: nada que hacer (antes seguia la muestra).
	if (g_pisado.load(std::memory_order_relaxed) && !VerificarExplicito()) return;
	if (g_dirs[0].load(std::memory_order_relaxed) == 0 && g_dirs_casc[0].load(std::memory_order_relaxed) == 0 &&
	    g_dirs_lod[0].load(std::memory_order_relaxed) == 0)
		return; // (nada aprendido aun)
	const int64_t t0 = AhoraNs();
	// (paso 3b) Las tablas SET_SH_REG_INDIRECT se leen solo al llegar a un DISPATCH (las de los draws, la gran mayoria,
	// nunca): se guardan en orden y se aplican antes de cada dispatch (antes ~0,7 ms/fot en el hilo del juego).
	thread_local std::vector<std::pair<uint64_t, uint32_t>> tablas;
	tablas.clear();
	g_env.dcbs.fetch_add(1, std::memory_order_relaxed);
	// (paso 3c) El estado de registros de compute sigue de un envio al siguiente (como en la GPU): antes empezaba a 0 en cada
	// DCB y un dispatch cuyo programa / hilos / user data se pusieron en un envio anterior no se reconocia.
	// (cola 0 = DCB grafica, 1 = ACB de compute: cada una con su estado.)
	cola                       = cola == 1 ? 1 : 0;
	g_fase_envio.store(1, std::memory_order_relaxed), g_fase_envio_ns.store(AhoraNs(), std::memory_order_relaxed); // (vigia)
	std::lock_guard            lock_estado(cola == 1 ? g_m_estado1 : g_m_estado0);
	g_fase_envio.store(2, std::memory_order_relaxed), g_fase_envio_ns.store(AhoraNs(), std::memory_order_relaxed);
	static uint64_t            pgm_c[2] {};
	static uint32_t            hilos_c[2] {}, ud_c[2][16] {};
	uint64_t&                  pgm   = pgm_c[cola];
	uint32_t&                  hilos = hilos_c[cola];
	uint32_t*                  ud    = ud_c[cola];
	const auto leer = [&](uint64_t at, void* out, uint64_t n) { return !vigilada(at, n) && crudo(at, out, n); };
	const auto limpio = [&](uint64_t at, uint64_t n) { return !vigilada(at, n); };
	const auto hash0  = [](uint64_t) { return uint64_t {0}; };
	const auto reg = [&](uint32_t off, uint32_t v) {
		off &= ~0x70000000u;
		if (off == 0x20C) pgm = (pgm & 0xFFFFFF00000000FFull) | (uint64_t {v} << 8u);
		else if (off == 0x20D) pgm = (pgm & 0xFFFF00FFFFFFFFFFull) | ((uint64_t {v} & 0xffu) << 40u);
		else if (off == 0x207) hilos = v & 0x3ffu;
		else if (off >= 0x240 && off < 0x250) ud[off - 0x240] = v;
	};
	t_en_envio = true;
	// (paso 3h) Todo o nada por DCB. Log 20261203-230331: con el 57 % de los asentados saltados (23 817 de 41 596) la espera
	// de 0xa1f290 bajo solo un 2 % (5183 frente a 5292 ms / 5 s; por asentado no saltado 0,29 frente a 0,127 ms): el primer
	// cull que queda en la GPU espera a la GPU por todos. Primera pasada en seco (sin efectos): si TODOS los culls y cascadas
	// del DCB pueden ir a nativo, la segunda los hace; si no, el DCB entero a la GPU (motivo del primero que no pudo).
	bool fase_seco = false, todos = true, hay = false, hacer_nativo = false, dcb_verif = false, usar_lote = false, lote_roto = false,
	     lod_fallo = false;
	thread_local std::vector<std::pair<uint64_t, uint64_t>> lod_reclamos;
	lod_reclamos.clear();
	thread_local std::vector<std::pair<uint64_t, uint64_t>> reclamos;
	reclamos.clear();
	int  motivo_dcb = -1;
	// (12-08 mixto) Decision por cull de la primera pasada (en orden) y paginas de salida de los que van a la GPU.
	const bool mixto = MixtoOn();
	thread_local std::vector<uint8_t>  mx_puede;
	thread_local std::vector<uint64_t> mx_pag_gpu, mx_pag;
	thread_local std::vector<int8_t> mx_mot;
	mx_puede.clear(), mx_pag_gpu.clear(), mx_mot.clear();
	size_t mx_i = 0;
	bool   mixto_dcb = false;
	struct EstReg {
		uint64_t pgm;
		uint32_t hilos, ud[16];
	};
	thread_local std::vector<EstReg> est_seco; // (cull13) estado de registros de cada dispatch en la primera pasada
	est_seco.clear();
	size_t est_i      = 0;
	bool   est_seco_ok = false;
	std::function<void(const uint32_t*, uint32_t, int)> recorrer = [&](const uint32_t* b, uint32_t n, int prof) {
		for (uint32_t i = 0; i < n;) {
			const uint32_t h = b[i];
			if ((h >> 30u) != 3u) {
				++i;
				continue;
			}
			const uint32_t len = ((h >> 16u) & 0x3fffu) + 2u, op = (h >> 8u) & 0xffu;
			if (i + len > n) break;
			const uint32_t* p = b + i + 1;
			if (op == 0x76 && len >= 3) {
				for (uint32_t k = 0; k + 2 < len; ++k) reg(p[0] + k, p[1 + k]);
			} else if (op == 0x63 && len == 5) {
				const uint64_t at = (uint64_t {p[0]} & 0xfffffffcu) | (uint64_t {p[1]} << 32u);
				const uint32_t m  = p[3] & 0x3fffu;
				if (at >= 0x10000 && m != 0 && m <= 4096) {
					if (tablas.size() > 4096) tablas.erase(tablas.begin(), tablas.begin() + 2048); // (solo cuenta lo ultimo)
					tablas.emplace_back(at, m);
				}
			} else if (op == 0x3F && len == 4 && prof < 4) {
				const auto* sub = reinterpret_cast<const uint32_t*>(uint64_t {p[0]} | (uint64_t {p[1]} << 32u));
				const uint32_t m = p[2] & 0xfffffu;
				if (sub != nullptr && m != 0) recorrer(sub, m, prof + 1);
			} else if (op == 0x15 && len >= 5) {
				if (!fase_seco) g_env.dispatches.fetch_add(1, std::memory_order_relaxed);
				const int64_t tt0 = AhoraNs();
				// (cull13) Segunda pasada: el estado de registros de este dispatch ya salio de la primera (mismas tablas,
				// mismo DCB): sin releer las tablas de la memoria del juego (log 20261208-060019: 78,9 ms / 5 s, la mitad
				// repetida).
				const bool de_seco = !fase_seco && est_seco_ok && est_i < est_seco.size();
				if (de_seco) {
					const EstReg& er = est_seco[est_i++];
					pgm = er.pgm, hilos = er.hilos;
					std::memcpy(ud, er.ud, sizeof(er.ud));
					tablas.clear();
				} else g_env.tablas_leidas.fetch_add(tablas.size(), std::memory_order_relaxed);
				for (const auto& [at, m]: tablas) {
					thread_local std::vector<uint32_t> pares;
					pares.resize(uint64_t {m} * 2u);
					if (crudo(at, pares.data(), uint64_t {m} * 8u))
						for (uint32_t k = 0; k < m; ++k)
							if (pares[2 * k] != 0xffffffffu) reg(pares[2 * k], pares[2 * k + 1]);
				}
				tablas.clear();
				if (fase_seco) {
					EstReg er;
					er.pgm = pgm, er.hilos = hilos;
					std::memcpy(er.ud, ud, sizeof(er.ud));
					est_seco.push_back(er);
				}
				g_env.ns_tablas.fetch_add(static_cast<uint64_t>(AhoraNs() - tt0), std::memory_order_relaxed);
				const bool lod = EnLista(g_dirs_lod, pgm), cull = EsCull(pgm), casc = EsCasc(pgm);
				const uint64_t ta = (ud[12] | (uint64_t {ud[13]} << 32u)) & 0xFFFFFFFFFFFFull;
				if (fase_seco) {
					if ((cull || casc) && ta >= 0x10000 && (todos || mixto)) {
						hay           = true;
						t_seco        = true;
						t_seco_motivo = -1;
						t_muestreado  = false;
						// (reg-render) El cull PRINCIPAL nativo (desde cull11/12) dejaba al hilo de render esperando la etiqueta del grupo
						// de 3 hilos a prioridad minima (log 20261208-060019: 'espera en la etiqueta' 400-476 ms/5 s, calculo principal
						// 3780/5 s, region_syncs 340->810/fot, 64 fps frente a 71 en c2ace87 con el principal en la GPU). Vuelve a la
						// GPU como en c2ace87; las cascadas siguen nativas (mixto). KYTY_CULL_NATIVO_PRINCIPAL=1 lo devuelve a nativo.
						// (cull14) Otra vez nativo por defecto: cola FIFO, barrera por etiqueta y prioridad normal para el principal.
						// KYTY_CULL_NATIVO_PRINCIPAL=0 lo manda a la GPU.
						const bool principal_nat = PrincipalNativo(); // (12-10 cascadas)
						if (!casc && !principal_nat) t_seco_motivo = NMuestra;
						const bool puede = casc ? ConsumirCascada(ud, 14, hilos, p[0], p[1], p[2], 0, leer, crudo, escribir, ocupada, limpio)
						                        : (principal_nat && ConsumirPrincipal(ud, 14, hilos, p[0], p[1], p[2], 0, leer, crudo, escribir, ocupada, limpio));
						t_seco = false;
						if (!puede) {
							if (todos) motivo_dcb = t_seco_motivo;
							todos = false;
							if (mixto) PaginasSalida(ta, casc, p[0], crudo, mx_pag_gpu);
						}
						if (mixto) mx_puede.push_back(puede ? 1 : 0), mx_mot.push_back(static_cast<int8_t>(puede ? -1 : t_seco_motivo));
					}
				} else if (lod && ta >= 0x10000 && hacer_nativo && LodUnicoOn() && g_inval_escritura != nullptr && hilos == 64 && p[1] == 1 && p[2] == 1) {
					// (paso 3v) El LOD lo calcula la CPU aqui (antes de pasar la DCB al render) y lo escribe en el par (s4) y el
					// registro (s8) del juego; el render salta su dispatch. Todos los culls (nativos y de la GPU) leen ese estado.
					g_env.vistos.fetch_add(1, std::memory_order_relaxed);
					g_env.lod.fetch_add(1, std::memory_order_relaxed);
					const int64_t tl0 = AhoraNs();
					thread_local std::vector<uint8_t> abuf;
					// (cull17) A (s0-3 = objeto+0xc0) la escribe solo la CPU del juego: Ghidra 0xa1f600 la enlaza como bufer de SOLO
					// LECTURA del CS 62e514c79526925a (0x1d0d740, slot 0; registro +0xe8 y par +0x70 son los RW de 0x1d0d840). En la
					// pelea sus paginas quedan vigiladas por bytes VECINOS que escribe la GPU (log 084719: "A instancias" 1400-1900
					// LOD/5 s fallidos -> LodFalloReciente 1 s y camara movida -> 0-5 % nativo). Si en los bytes de A no hay nada de
					// la GPU (por bytes, no por pagina), la memoria del juego ES lo que la GPU leeria: se lee por el backing.
					const auto ptr = [&](uint64_t at, uint64_t n) -> const void* {
						abuf.resize(n);
						if (!vigilada(at, n)) return crudo(at, abuf.data(), n) ? abuf.data() : nullptr;
						if (g_bytes_gpu == nullptr || g_bytes_gpu(at, n)) {
							g_lodu_a_gpu.fetch_add(1, std::memory_order_relaxed);
							return nullptr;
						}
						if (!crudo(at, abuf.data(), n)) return nullptr;
						g_lodu_a_vecina.fetch_add(1, std::memory_order_relaxed);
						return abuf.data();
					};
					// (paso 3w) Los culls nativos ya encolados (de fotogramas anteriores) usan el estado de ANTES de este LOD:
					// se espera a que terminen (tope 20 ms; si no, este LOD va a la GPU).
					bool espera_ok = true;
					g_fase_envio.store(3, std::memory_order_relaxed), g_fase_envio_ns.store(AhoraNs(), std::memory_order_relaxed); // (vigia)
					{
						const int64_t e0 = AhoraNs();
						while (g_nat.pendientes.load(std::memory_order_acquire) != 0) {
							if (AhoraNs() - e0 > 20'000'000) {
								espera_ok = false;
								g_lodu_espera_tarde.fetch_add(1, std::memory_order_relaxed);
								g_plazo[3].fetch_add(1, std::memory_order_relaxed); // (cull16)
								break;
							}
							std::this_thread::yield();
						}
						g_lodu_espera_ns.fetch_add(static_cast<uint64_t>(AhoraNs() - e0), std::memory_order_relaxed);
					}
					bool ok = false;
					Vs   Pv, Rv;
					std::memcpy(Pv.f, ud + 4, 16);
					std::memcpy(Rv.f, ud + 8, 16);
					{
						std::unique_lock lock(g_estado_sm);
						g_fase_envio.store(4, std::memory_order_relaxed), g_fase_envio_ns.store(AhoraNs(), std::memory_order_relaxed); // (vigia)
						int lf_paso = 0, lf_fallo = LFForma; // (cull9 c) lecturas de Lod() en orden: tabla, CB, constantes; luego A
						const auto leer_c = [&](uint64_t at, void* out, uint64_t n) {
							const bool r = leer(at, out, n);
							if (!r && ++lf_paso <= 3) lf_fallo = lf_paso; else if (r) ++lf_paso;
							return r;
						};
						const auto ptr_c = [&](uint64_t at, uint64_t n) -> const void* {
							const void* r = ptr(at, n);
							if (r == nullptr) lf_fallo = LFA;
							return r;
						};
						ok = espera_ok && Lod(ud, p[0], leer_c, ptr_c);
						if (!ok) {
							const int lf = !espera_ok ? LFEspera : lf_fallo;
							g_lodf_por[lf].fetch_add(1, std::memory_order_relaxed);
						}
						if (ok) {
							Bloque& bl = g_bloques[Rv.Base()];
							thread_local std::vector<uint8_t> wr, wp;
							wr.assign(uint64_t {bl.n} * bl.rs, 0), wp.assign(uint64_t {bl.n} * bl.ps, 0);
							// Lo que hay entre registros / pares (si el stride es mayor) se conserva: se lee primero.
							if ((bl.rs != 32 && !crudo(Rv.Base(), wr.data(), wr.size())) || (bl.ps != 8 && !crudo(Pv.Base(), wp.data(), wp.size()))) ok = false, g_lodf_por[LFForma].fetch_add(1, std::memory_order_relaxed);
							for (uint32_t i = 0; ok && i < bl.n; ++i) {
								const Est& e = g_est[bl.primero + i];
								std::memcpy(wr.data() + uint64_t {i} * bl.rs, e.rec, 32);
								std::memcpy(wp.data() + uint64_t {i} * bl.ps, e.par, 8);
							}
							// (paso 3w) Log 20261204-034002: la memoria del juego tenia el par de la CPU (2/2) y la GPU dibujo trozos
							// del LOD 1: leyo su copia vieja del bufer (el LOD de la GPU ya no corre y nadie la invalidaba).
							if (ok) {
								std::lock_guard lk(g_esclod_m);
								if (g_esclod.size() > 4096) g_esclod.clear();
								auto& e = g_esclod[ClaveRecl(ta, Pv.Base())];
								e.r = Rv.Base(), e.p = Pv.Base(), e.wr = wr, e.wp = wp;
							}
							if (ok) bl.unico_ns = AhoraNs(), g_lodu_inst.fetch_add(bl.n, std::memory_order_relaxed);
						}
					}
					g_lodu_ns.fetch_add(static_cast<uint64_t>(AhoraNs() - tl0), std::memory_order_relaxed);
					if (ok) {
						lod_reclamos.emplace_back(ta, Pv.Base());
						LodFalloQuitar(Rv.Base(), Pv.Base());
						g_lodu_hechos.fetch_add(1, std::memory_order_relaxed);
						MarcarVisto(ta);
					} else {
						// No se pudo: a la GPU como siempre (y su replica en el hilo aparte), y los culls de este DCB tambien.
						g_lodu_fallos.fetch_add(1, std::memory_order_relaxed);
						LodFalloNota(Rv.Base(), Pv.Base());
						// (12-08 cull7) Con el mixto, los culls de este objeto los rechaza ConsumirX (LodFalloReciente); el resto sigue nativo.
						lod_fallo = !mixto_dcb;
						{
							std::unique_lock lock(g_estado_sm);
							if (const auto it = g_bloques.find(Rv.Base()); it != g_bloques.end()) it->second.unico_ns = 0; // vuelve a haber dos estados
						}
						AlTraducir(pgm, ud, 14, hilos, p[0], p[1], p[2], 0, leer, crudo, hash0);
						MarcarVisto(ta);
					}
				} else if ((lod || cull || casc) && ta >= 0x10000) {
					g_env.vistos.fetch_add(1, std::memory_order_relaxed);
					if (lod) g_env.lod.fetch_add(1, std::memory_order_relaxed);
					// Lo de siempre (LOD a la cola, muestra de verificacion, registros), aqui.
					const int64_t ta0 = AhoraNs();
					t_forzar_muestra = dcb_verif && cull && !casc;
					AlTraducir(pgm, ud, 14, hilos, p[0], p[1], p[2], 0, leer, crudo, hash0);
					t_forzar_muestra = false;
					const int64_t ta1 = AhoraNs();
					g_env.ns_trad_k[lod ? 0 : casc ? 1 : 2].fetch_add(static_cast<uint64_t>(ta1 - ta0), std::memory_order_relaxed);
					if (cull && !casc && HizCpuActivo()) NotaMatriz(ud, crudo); // (hiz-cpu 2) matriz por objeto y fotograma
					g_env.ns_trad_k[3].fetch_add(static_cast<uint64_t>(AhoraNs() - ta1), std::memory_order_relaxed);
					g_env.ns_trad.fetch_add(static_cast<uint64_t>(AhoraNs() - ta0), std::memory_order_relaxed);
					MarcarVisto(ta);
					if (cull || casc) {
						CobTotal(1);
						if (!hacer_nativo) g_cob.no_por[CParado].fetch_add(1, std::memory_order_relaxed);
					}
					bool mx_nat = false;
					if ((cull || casc) && mixto_dcb) {
						// (12-08 mixto) Nativo solo si la primera pasada pudo, ningun LOD de este DCB fallo y ninguna de sus
						// paginas de salida la escribe un cull de la GPU de este DCB. Si no, a la GPU (la rama de abajo).
						const size_t i_mx = mx_i++;
						if (i_mx >= mx_puede.size()) g_mixto.desfase.fetch_add(1, std::memory_order_relaxed), g_cob.no_por[CMixtoNo].fetch_add(1, std::memory_order_relaxed);
						else if (mx_puede[i_mx] == 0) {
							g_mixto.gpu_no_puede.fetch_add(1, std::memory_order_relaxed);
							g_cob.no_por[CMixtoNo].fetch_add(1, std::memory_order_relaxed);
							const int mm = i_mx < mx_mot.size() ? mx_mot[i_mx] : -1;
							if (mm >= 0 && mm < NN) g_mixto.no_por[mm].fetch_add(1, std::memory_order_relaxed);
							else g_mixto.no_otro.fetch_add(1, std::memory_order_relaxed);
						}
						else if (lod_fallo) g_mixto.gpu_lod.fetch_add(1, std::memory_order_relaxed); // (solo sin el mixto: ver cull7)
						else {
							mx_pag.clear();
							PaginasSalida(ta, casc, p[0], crudo, mx_pag);
							bool choca = false;
							for (const uint64_t pg: mx_pag) {
								for (const uint64_t pq: mx_pag_gpu)
									if (pg == pq || pq == ~0ull || pg == ~0ull) {
										choca = true;
										break;
									}
								if (choca) break;
							}
							if (choca) g_mixto.gpu_pagina.fetch_add(1, std::memory_order_relaxed), g_cob.no_por[CMixtoPagina].fetch_add(1, std::memory_order_relaxed);
							else mx_nat = true;
						}
					}
					if ((cull || casc) && mixto_dcb && mx_nat) {
						const int64_t tc0 = AhoraNs();
						const bool hecho = casc ? ConsumirCascada(ud, 14, hilos, p[0], p[1], p[2], 0, leer, crudo, escribir, ocupada, limpio)
						                        : (PrincipalNativo() && ConsumirPrincipal(ud, 14, hilos, p[0], p[1], p[2], 0, leer, crudo, escribir, ocupada, limpio));
						g_env.ns_cons.fetch_add(static_cast<uint64_t>(AhoraNs() - tc0), std::memory_order_relaxed);
						if (hecho) {
							Reclamar(ta, t_n_salidas > 0 ? t_salidas[0] : 0, t_ultimo_seq);
							g_env.reclamados.fetch_add(1, std::memory_order_relaxed);
							g_mixto.nativos.fetch_add(1, std::memory_order_relaxed);
							CobNativos(1);
						} else {
							g_cob.no_por[CConsumir].fetch_add(1, std::memory_order_relaxed);
							g_lote.rotos_2a.fetch_add(1, std::memory_order_relaxed);
							g_env.no_reclamados.fetch_add(1, std::memory_order_relaxed);
							g_mixto.gpu.fetch_add(1, std::memory_order_relaxed);
							PaginasSalida(ta, casc, p[0], crudo, mx_pag_gpu); // (los siguientes de este DCB no comparten pagina con el)
							for (int k = 0; k < t_n_salidas; ++k) {
								InvalidarPaginas(t_salidas[k], uint64_t {p[0]} * 4u);
								NotaSalGpu(t_salidas[k], uint64_t {p[0]} * 4u, casc);
							}
						}
					} else if ((cull || casc) && hacer_nativo && (!todos || dcb_verif)) { // (paso 3h) el DCB entero a la GPU
						if (mixto_dcb) g_mixto.gpu.fetch_add(1, std::memory_order_relaxed);
						else g_cob.no_por[dcb_verif ? CVerif : CMixtoNo].fetch_add(1, std::memory_order_relaxed);
						g_nat.rech[dcb_verif ? NVerif : NLote].fetch_add(1, std::memory_order_relaxed);
						if (casc) g_nat.casc_gpu.fetch_add(1, std::memory_order_relaxed);
						g_env.no_reclamados.fetch_add(1, std::memory_order_relaxed);
						for (int k = 0; k < t_n_salidas; ++k) {
							InvalidarPaginas(t_salidas[k], uint64_t {p[0]} * 4u);
							NotaSalGpu(t_salidas[k], uint64_t {p[0]} * 4u, casc);
						}
					} else if ((cull || casc) && hacer_nativo && usar_lote) {
						// (paso 3t) Ya calculado en la primera pasada: solo su reclamo (se aplican todos al final, con el lote).
						if (t_muestreado) lote_roto = true;
						reclamos.emplace_back(ta, t_n_salidas > 0 ? t_salidas[0] : 0);
					} else if ((cull || casc) && hacer_nativo) {
						const int64_t tc0 = AhoraNs();
						const bool hecho = casc ? ConsumirCascada(ud, 14, hilos, p[0], p[1], p[2], 0, leer, crudo, escribir, ocupada, limpio)
						                        : (PrincipalNativo() && ConsumirPrincipal(ud, 14, hilos, p[0], p[1], p[2], 0, leer, crudo, escribir, ocupada, limpio));
						g_env.ns_cons.fetch_add(static_cast<uint64_t>(AhoraNs() - tc0), std::memory_order_relaxed);
						if (hecho) {
							Reclamar(ta, t_n_salidas > 0 ? t_salidas[0] : 0, t_ultimo_seq);
							g_env.reclamados.fetch_add(1, std::memory_order_relaxed);
							CobNativos(1);
						} else {
							g_cob.no_por[CConsumir].fetch_add(1, std::memory_order_relaxed);
							g_lote.rotos_2a.fetch_add(1, std::memory_order_relaxed);
							g_env.no_reclamados.fetch_add(1, std::memory_order_relaxed);
							for (int k = 0; k < t_n_salidas; ++k) {
								InvalidarPaginas(t_salidas[k], uint64_t {p[0]} * 4u);
								NotaSalGpu(t_salidas[k], uint64_t {p[0]} * 4u, casc);
							}
						}
					}
				}
			}
			i += len;
		}
	};
	const bool hacer_nativo_0 = VentanaNativa() && !g_pisado.load(std::memory_order_relaxed) &&
	                            AhoraNs() >= g_vigia_gpu_hasta.load(std::memory_order_acquire); // (vigia)
	if (hacer_nativo_0) {
		// Primera pasada con una copia del estado de registros (la segunda parte del mismo estado).
		const uint64_t pgm0 = pgm;
		const uint32_t hilos0 = hilos;
		uint32_t       ud0[16];
		std::memcpy(ud0, ud, sizeof(ud0));
		const int64_t s0 = AhoraNs();
		fase_seco        = true;
		t_lote.clear();
		recorrer(dcb, dw, 0);
		fase_seco = false;
		pgm = pgm0, hilos = hilos0;
		std::memcpy(ud, ud0, sizeof(ud0));
		tablas.clear();
		g_lote.ns_seco.fetch_add(static_cast<uint64_t>(AhoraNs() - s0), std::memory_order_relaxed);
		if (hay) {
			if (todos) g_lote.limpios.fetch_add(1, std::memory_order_relaxed);
			else {
				g_lote.sucios.fetch_add(1, std::memory_order_relaxed);
				g_lote.motivo[motivo_dcb >= 0 && motivo_dcb < NN ? motivo_dcb : NN].fetch_add(1, std::memory_order_relaxed);
			}
		}
	}
	hacer_nativo = hacer_nativo_0;
	// (paso 3j) 1 de cada 64 DCB limpios: a la GPU con todos sus culls en la muestra; una FALTA REAL apaga el modo nativo.
	if (hacer_nativo && hay && todos && g_lote.verif_n.fetch_add(1, std::memory_order_relaxed) % 64u == 63u) {
		dcb_verif = true;
		g_lote.verificados.fetch_add(1, std::memory_order_relaxed);
	}
	usar_lote = hacer_nativo && hay && todos && !dcb_verif;
	// (12-08 mixto) DCB con alguno a la GPU: por objeto (lo de la primera pasada se descarta; la segunda encola lo nativo).
	mixto_dcb = mixto && hacer_nativo && hay && !todos && !dcb_verif;
	if (mixto_dcb) {
		t_lote.clear();
		g_mixto.dcbs.fetch_add(1, std::memory_order_relaxed);
	}
	est_seco_ok = hacer_nativo_0, est_i = 0; // (cull13)
	g_fase_envio.store(5, std::memory_order_relaxed), g_fase_envio_ns.store(AhoraNs(), std::memory_order_relaxed); // (vigia)
	recorrer(dcb, dw, 0);
	g_fase_envio.store(6, std::memory_order_relaxed), g_fase_envio_ns.store(AhoraNs(), std::memory_order_relaxed);
	// (paso 3v) Los LOD calculados aqui: el render los salta.
	for (const auto& [ta_r, pb]: lod_reclamos) Reclamar(ta_r, pb);
	// (paso 3t) El lote de la primera pasada: reclamos y cola juntos (o nada, si algo cambio en la segunda pasada o un LOD
	// de este DCB no se pudo calcular en la CPU).
	if (usar_lote) {
		if (lod_fallo) g_lodu_lotes_rotos.fetch_add(1, std::memory_order_relaxed);
		if (lote_roto || lod_fallo || reclamos.size() != t_lote.size()) {
			g_cob.no_por[lote_roto ? CLoteMuestra : lod_fallo ? CLoteLod : CLoteCambio].fetch_add(reclamos.size(), std::memory_order_relaxed);
			g_lote.rotos_2a.fetch_add(t_lote.size(), std::memory_order_relaxed);
			g_env.no_reclamados.fetch_add(t_lote.size(), std::memory_order_relaxed);
			for (auto& l: t_lote)
				for (int k = 0; k < (l.casc ? 2 : 4); ++k) {
					InvalidarPaginas(l.ins.salidas[k], uint64_t {l.ins.grupos} * 4u);
					NotaSalGpu(l.ins.salidas[k], uint64_t {l.ins.grupos} * 4u, l.casc);
				}
		} else if (!t_lote.empty()) {
			const uint64_t seq = g_lod_enviados.load(std::memory_order_relaxed); // los LOD de este DCB ya en la cola
			CobNativos(reclamos.size());
			g_env.reclamados.fetch_add(reclamos.size(), std::memory_order_relaxed);
			ArrancarGrupo(escribir, crudo);
			std::unique_lock lock(g_nat.m);
			for (auto& l: t_lote) {
				l.ins.lod_seq = seq;
				g_nat.nativos.fetch_add(1, std::memory_order_relaxed);
				if (l.casc) g_nat.casc_nativos.fetch_add(1, std::memory_order_relaxed);
				for (int k = 0; k < (l.casc ? 2 : 4); ++k) RegistrarNativa(l.ins.salidas[k]);
				g_nat.pendientes.fetch_add(1, std::memory_order_acq_rel);
				NotaEnVuelo(l.ins.tab_at); // (cull9 a)
				Encolar(std::move(l.ins));
			}
			if (g_nat.dormidos > 0) g_nat.cv_trabajo.notify_all();
			lock.unlock();
			for (const auto& [ta_r, s0]: reclamos) Reclamar(ta_r, s0, t_ultimo_seq); // (cull14) con la barrera del lote
		}
		t_lote.clear();
	}
	t_lote.clear();
	t_en_envio = false;
	g_fase_envio.store(0, std::memory_order_relaxed); // (vigia)
	g_env.ns.fetch_add(static_cast<uint64_t>(AhoraNs() - t0), std::memory_order_relaxed);
}
// `limpio(at, n)`: sin bytes de la GPU (sin copiar). Si el dispatch va a la GPU, sus salidas dejan de valer como limpias
// en la cache de paginas (la GPU las escribira).
template <typename Leer, typename Crudo, typename Escribir, typename Ocupada, typename Limpio>
inline bool Consumir(uint64_t data_addr, const uint32_t* sgpr, uint32_t nsgpr, uint32_t hilos_x, uint32_t gx, uint32_t gy, uint32_t gz,
                     uint64_t indirecto, Leer&& leer, Crudo&& crudo, Escribir escribir, Ocupada&& ocupada, Limpio&& limpio) {
	if (!Verificar()) return false;
	const bool casc = EsCasc(data_addr);
	if (!casc && !EsCull(data_addr)) {
		// (paso 3v) Un LOD calculado y escrito por la CPU en el envio: el render no lo corre.
		if (EnvioActivo() && nsgpr >= 14 && EsLod(data_addr)) {
			const uint64_t ta = (sgpr[12] | (uint64_t {sgpr[13]} << 32u)) & 0xFFFFFFFFFFFFull;
			const uint64_t pb = (sgpr[4] | (uint64_t {sgpr[5]} << 32u)) & 0xFFFFFFFFFFFFull;
			if (TomarReclamo(ta, pb)) {
				g_lodu_saltados.fetch_add(1, std::memory_order_relaxed);
				// (paso 3w) Aqui, en el orden de la GPU: el par y el registro que calculo la CPU, con la copia de la GPU descartada.
				EscrituraLod e;
				bool         hay = false;
				{
					std::lock_guard lk(g_esclod_m);
					if (const auto it = g_esclod.find(ClaveRecl(ta, pb)); it != g_esclod.end()) e = std::move(it->second), g_esclod.erase(it), hay = true;
				}
				if (!hay || g_inval_escritura == nullptr || e.wr.empty() || e.wp.empty()) {
					// (12-04) Sin lo calculado (borrado al cambiar de mapa, o no llego): a la GPU, que lo calcula ella.
					g_esclod_falta.fetch_add(1, std::memory_order_relaxed);
					return false;
				}
				const int64_t t0 = AhoraNs();
				g_fase_render.store(1, std::memory_order_relaxed), g_fase_render_ns.store(t0, std::memory_order_relaxed); // (vigia)
				// (12-04, cuelgue 20261204-082154-306) Nada que espere a otro hilo: si no se puede invalidar sin esperar (lectura
				// de vuelta de un hilo del juego en esas paginas) o el rango ya no esta mapeado, se aborta y va a la GPU.
				const bool inv = g_inval_escritura(e.r, e.wr.size()) && g_inval_escritura(e.p, e.wp.size());
				const bool w   = inv && escribir(e.r, e.wr.data(), e.wr.size()) != 0 && escribir(e.p, e.wp.data(), e.wp.size()) != 0;
				const int64_t dt = AhoraNs() - t0;
				g_fase_render.store(0, std::memory_order_relaxed);
				if (!w || dt >= 50'000'000) {
					(w ? g_esclod_lentas : g_esclod_abortos).fetch_add(1, std::memory_order_relaxed);
					MarcarLento(ta); // (cull9 a) solo este objeto (antes todo el modo nativo)
					LodFalloNota(e.r, e.p);
					std::printf("[cull-nativo-vigia] escritura del LOD en el render %s (%.2f ms, %s): ese objeto a la GPU 2 s "
					            "(abortadas %llu, lentas %llu)\n",
					            w ? "LENTA" : "ABORTADA", static_cast<double>(dt) / 1e6,
					            !inv ? "lectura de vuelta pendiente en esas paginas" : (w ? "hecha" : "escritura fallida"),
					            static_cast<unsigned long long>(g_esclod_abortos.load()), static_cast<unsigned long long>(g_esclod_lentas.load()));
					std::fflush(stdout);
				}
				(w ? g_esclod_ok : g_esclod_falta).fetch_add(1, std::memory_order_relaxed);
				// Si no se escribio entero, el dispatch de la GPU lo recalcula y lo escribe (mismo resultado).
				return w;
			}
		}
		return false;
	}
	// (paso 3) Diseno en el envio: el hilo del juego ya decidio y calculo; el render solo salta lo reclamado.
	if (EnvioActivo()) {
		const uint64_t ta = nsgpr >= 14 ? ((sgpr[12] | (uint64_t {sgpr[13]} << 32u)) & 0xFFFFFFFFFFFFull) : 0;
		// (paso 3q) Las salidas que lee AHORA la GPU de la tabla: la primera identifica el dispatch (con la tabla).
		std::array<Vs, 6> tt {};
		const bool        lt   = ta >= 0x10000 && crudo(ta, tt.data(), casc ? 32u : 96u);
		const uint64_t    sal0 = lt ? (casc ? tt[0].Base() : tt[2].Base()) : 0;
		if (TomarReclamo(ta, sal0)) {
			g_env.saltados.fetch_add(1, std::memory_order_relaxed);
			return true;
		}
		// A la GPU: sus salidas, para el volcado de la PISADA (quien la escribe).
		if (lt)
			for (int k = casc ? 0 : 2; k < (casc ? 2 : 6); ++k) NotaSalGpu(tt[k].Base(), uint64_t {gx} * 4u, casc, true);
		return false;
	}
	const bool hecho = VentanaNativa() && !g_pisado.load(std::memory_order_relaxed) &&
	                   (casc ? ConsumirCascada(sgpr, nsgpr, hilos_x, gx, gy, gz, indirecto, leer, crudo, escribir, ocupada, limpio)
	                         : (PrincipalNativo() && ConsumirPrincipal(sgpr, nsgpr, hilos_x, gx, gy, gz, indirecto, leer, crudo, escribir, ocupada, limpio)));
	if (!hecho)
		for (int k = 0; k < t_n_salidas; ++k) InvalidarPaginas(t_salidas[k], uint64_t {gx} * 4u);
	else SubirBarrera(t_ultimo_seq); // (cull14) encolado por el propio render
	return hecho;
}
// Antes de escribir una etiqueta (WRITE_DATA / fin de pipe) en el hilo que traduce: los culls nativos pendientes,
// escritos (el juego lee los bits en cuanto ve la etiqueta). Con tope de seguridad: avisa si pasa de 50 ms.
inline void AntesDeEtiqueta(bool fin_de_pipe = false) {
	if (g_nat.pendientes.load(std::memory_order_acquire) == 0) return;
	if (fin_de_pipe) { // (paso 2d) un fin de pipe no espera: solo la CPU lee los bits, detras de la etiqueta del XPR (aplazada)
		g_nat.eop_pendientes.fetch_add(1, std::memory_order_relaxed);
		return;
	}
	// (cull14) Solo los culls que el render ya salto (barrera), no los encolados despues para otros pases.
	const uint64_t barrera = g_barrera.load(std::memory_order_acquire);
	if (g_nat.hecho_hasta.load(std::memory_order_acquire) >= barrera) return;
	const auto    listo = [barrera] { return g_nat.pendientes.load(std::memory_order_acquire) == 0 || g_nat.hecho_hasta.load(std::memory_order_acquire) >= barrera; };
	const int64_t t0 = AhoraNs();
	// (cull10) Antes de dormir, ayuda: los culls que siguen en la cola los hace este hilo (sin esperar a que el grupo, a
	// prioridad minima, consiga CPU). Con tope de 20 ms (luego espera como siempre, con el vigia). (cull14: FIFO, los suyos primero)
	if (g_ayudar) {
		while (!listo() && AhoraNs() - t0 < 20'000'000 && g_ayudar()) {}
		if (!listo() && AhoraNs() - t0 >= 20'000'000) g_plazo[4].fetch_add(1, std::memory_order_relaxed); // (cull16)
	}
	std::unique_lock lock(g_nat.m);
	// (vigia) Nunca sin tope: a los 100 ms la etiqueta se escribe igual (el juego no se queda esperando para siempre) y el
	// modo nativo pasa 2 s a la GPU.
	bool avisado = false;
	while (!listo()) {
		// (cull16) Tramos de 10 ms (antes 50: el tope de 100 ms llegaba a 150 en el log 20261208-065201, 'la mayor 135 ms').
		if (g_nat.cv.wait_for(lock, std::chrono::milliseconds(10)) == std::cv_status::timeout && !listo()) {
			if (!avisado && AhoraNs() - t0 >= 50'000'000) {
				avisado = true;
				std::printf("[cull-nativo-ab] AVISO: culls nativos sin terminar tras %lld ms en la etiqueta (%lld pendientes)\n",
				            static_cast<long long>((AhoraNs() - t0) / 1'000'000), static_cast<long long>(g_nat.pendientes.load()));
				std::fflush(stdout);
			}
			if (AhoraNs() - t0 >= 100'000'000) {
				g_vigia_antes.fetch_add(1, std::memory_order_relaxed);
				g_plazo[0].fetch_add(1, std::memory_order_relaxed); // (cull16)
				MarcarLentosEnVuelo(AhoraNs() - t0 + 5'000'000); // (cull9 a) solo los objetos en vuelo
				std::printf("[cull-nativo-vigia] la etiqueta del render no espera mas (100 ms): se escribe ya; sus objetos en vuelo a la GPU 2 s\n");
				std::fflush(stdout);
				break;
			}
		}
	}
	const uint64_t ns = static_cast<uint64_t>(AhoraNs() - t0);
	g_nat.espera_ns.fetch_add(ns, std::memory_order_relaxed);
	g_nat.barrera_ns.fetch_add(ns, std::memory_order_relaxed), g_nat.barrera_n.fetch_add(1, std::memory_order_relaxed);
	uint64_t m = g_nat.espera_max_ns.load(std::memory_order_relaxed);
	while (ns > m && !g_nat.espera_max_ns.compare_exchange_weak(m, ns, std::memory_order_relaxed)) {}
}
inline void NotaSaltado(bool saltado) noexcept {
	(saltado ? g_nat.asent_nativo_saltado : g_nat.asent_nativo_vigilado).fetch_add(1, std::memory_order_relaxed);
}
inline void InformeAb(double fot_total) {
	// (12-08 cull-rapido) Tambien con KYTY_CULL_NATIVO=1 (antes solo en A/B: la prueba 035644-235 salio sin REPARTO ni esperas).
	if (!Verificar() || (g_slot_ab == nullptr && !Defecto())) return;
	const auto x = [](std::atomic<uint64_t>& a) { return a.exchange(0, std::memory_order_relaxed); };
	std::string mot;
	for (int i = 0; i < NN; ++i)
		if (const uint64_t v = x(g_nat.rech[i]); v != 0) mot += std::string(mot.empty() ? "" : ", ") + kMotNat[i] + " " + std::to_string(v);
	const uint64_t nat = x(g_nat.nativos), cns = x(g_nat.calc_ns), ens = x(g_nat.espera_ns), emax = x(g_nat.espera_max_ns),
	               esc = x(g_nat.escritos), escl = x(g_nat.escritos_lentos), fe = x(g_nat.fallo_escritura), tt = x(g_nat.tibios_tarde),
	               apl = x(g_nat.aplazadas), fet = x(g_nat.fallo_etiqueta), ens2 = x(g_nat.etiq_ns), sal = x(g_nat.asent_nativo_saltado),
	               vig = x(g_nat.asent_nativo_vigilado);
	{ // (12-10 cascadas) La medida pedida: cascadas de sombra sin la GPU y lo que cuesta/ahorra (cada 5 s).
		const double   f  = fot_total > 0 ? fot_total : 1.0;
		const uint64_t cn = g_nat.casc_nativos.load(std::memory_order_relaxed), cg = g_nat.casc_gpu.load(std::memory_order_relaxed);
		std::printf("[cull-cascadas] %s: cascadas 0xa20750 nativas %.1f/fot (dispatches que la GPU ya no hace), a la GPU %.1f/fot (%.1f %% "
		            "nativo) | esperas del juego a la GPU evitadas (asentados sin lectura de vuelta) %.1f/fot, con pagina vigilada %.1f/fot | "
		            "coste: espera del render en la etiqueta %.3f ms/fot (max %.2f ms), calculo en otros hilos %.3f ms/fot | mundo viejo "
		            "descartados %llu, reinicios %llu\n",
		            SoloCascadas() ? "SOLO CASCADAS (defecto)" : "modo completo", static_cast<double>(cn) / f, static_cast<double>(cg) / f,
		            cn + cg ? 100.0 * static_cast<double>(cn) / static_cast<double>(cn + cg) : 0.0, static_cast<double>(sal) / f,
		            static_cast<double>(vig) / f, static_cast<double>(ens) / 1e6 / f, static_cast<double>(emax) / 1e6,
		            static_cast<double>(cns) / 1e6 / f, static_cast<unsigned long long>(g_mundo_viejo.load()),
		            static_cast<unsigned long long>(g_reinicios.load()));
	}
	if (MixtoOn()) {
		const uint64_t md = x(g_mixto.dcbs), mn = x(g_mixto.nativos), mg = x(g_mixto.gpu), mnp = x(g_mixto.gpu_no_puede),
		               mpg = x(g_mixto.gpu_pagina), ml = x(g_mixto.gpu_lod), mde = x(g_mixto.desfase);
		const double f = fot_total > 0 ? fot_total : 1.0;
		std::printf("[cull-mixto] 5 s: DCB mixtos %llu | culls por fotograma: nativos %.1f, a la GPU %.1f (no podian %llu, pagina "
		            "compartida con uno de la GPU %llu, LOD fallido %llu, desfase %llu) | esperas evitadas (asentados 0xa1f290 sin "
		            "lectura de vuelta) %llu (%.1f/fot), con pagina vigilada %llu\n",
		            static_cast<unsigned long long>(md), static_cast<double>(mn) / f, static_cast<double>(mg) / f,
		            static_cast<unsigned long long>(mnp), static_cast<unsigned long long>(mpg), static_cast<unsigned long long>(ml),
		            static_cast<unsigned long long>(mde), static_cast<unsigned long long>(sal), static_cast<double>(sal) / f,
		            static_cast<unsigned long long>(vig));
		// (12-08 cull6) Por mapa (m01..m07, Nexo, Boss Rush): lo de estos 5 s y lo acumulado en el mapa.
		{
			struct PorMapa { uint64_t nat = 0, gpu = 0; double fot = 0; };
			static std::unordered_map<uint32_t, PorMapa> por_mapa; // (solo este hilo: el del informe de 5 s)
			const uint32_t esc = SceneTags::Current();
			auto& pm = por_mapa[esc];
			pm.nat += mn, pm.gpu += mg, pm.fot += fot_total;
			const double fm = pm.fot > 0 ? pm.fot : 1.0;
			std::printf("[cull-mixto] mapa %s: 5 s nativos %.1f/fot, GPU %.1f/fot (%.1f %% nativo) | acumulado en el mapa (%.0f fot): nativos "
			            "%.1f/fot, GPU %.1f/fot (%.1f %% nativo) | reinicios de mundo %llu\n",
			            esc == 0 ? "?" : SceneTags::Name(esc).c_str(), static_cast<double>(mn) / f, static_cast<double>(mg) / f,
			            mn + mg ? 100.0 * static_cast<double>(mn) / static_cast<double>(mn + mg) : 0.0, pm.fot, static_cast<double>(pm.nat) / fm,
			            static_cast<double>(pm.gpu) / fm, pm.nat + pm.gpu ? 100.0 * static_cast<double>(pm.nat) / static_cast<double>(pm.nat + pm.gpu) : 0.0,
			            static_cast<unsigned long long>(g_reinicios.load(std::memory_order_relaxed)));
		}
		// (cull11) Cobertura de TODOS los culls XPR (no solo los de DCB mixtos) y por que no fueron nativos.
		{
			const uint64_t ct = x(g_cob.total), cn = x(g_cob.nativos), hm = x(g_hiz_muestra_saltadas);
			std::string    cp;
			uint64_t       cno = 0;
			for (int k = 0; k < CN; ++k)
				if (const uint64_t c = x(g_cob.no_por[k]); c != 0) cno += c, cp += std::string(cp.empty() ? "" : ", ") + kCobPor[k] + " " + std::to_string(c);
			std::printf("[cull-mixto] TODOS los culls XPR: %.1f/fot, nativos %.1f/fot (%.1f %%), NO nativos %.1f/fot por: %s | muestras de HiZ sin "
			            "medir saltadas (1 por objeto cada 2 s) %llu\n",
			            static_cast<double>(ct) / f, static_cast<double>(cn) / f, ct ? 100.0 * static_cast<double>(cn) / static_cast<double>(ct) : 0.0,
			            static_cast<double>(cno) / f, cp.empty() ? "ninguno" : cp.c_str(), static_cast<unsigned long long>(hm));
			// (cull12) % nativo en los 10 s tras cada carga (acumulado), paginas de salida poseidas y coste del cull por fotograma
			// (load, sin consumir: las otras lineas los vacian): render = gancho del emulador (A+D); juego = envio (EnEnvio);
			// grupo = hilos del calculo nativo (prioridad minima).
			const uint64_t tt = g_cob_tc_total.load(std::memory_order_relaxed), tn = g_cob_tc_nat.load(std::memory_order_relaxed);
			const double   rr = static_cast<double>(g_nat.hook_ns[0].load(std::memory_order_relaxed) + g_nat.hook_ns[1].load(std::memory_order_relaxed)) / 1e6 / f;
			const double   ee = static_cast<double>(g_env.ns.load(std::memory_order_relaxed)) / 1e6 / f;
			const double   gg = static_cast<double>(g_nat.grupo_ns[0].load(std::memory_order_relaxed) + g_nat.grupo_ns[1].load(std::memory_order_relaxed) +
			                                        g_nat.grupo_ns[2].load(std::memory_order_relaxed)) / 1e6 / f;
			std::printf("[cull-mixto] tras carga (10 s, acumulado): %.1f %% nativo (%llu de %llu) | paginas de salida poseidas %llu | coste ms/fot: "
			            "render %.3f, envio (juego) %.3f, grupo %.3f, CPU total %.3f\n",
			            tt ? 100.0 * static_cast<double>(tn) / static_cast<double>(tt) : 0.0, static_cast<unsigned long long>(tn),
			            static_cast<unsigned long long>(tt), static_cast<unsigned long long>(g_nat.pag_poseidas.exchange(0, std::memory_order_relaxed)),
			            rr, ee, gg, rr + ee + gg);
			// (cull13) Desglose del coste por fase (ms/fot, ultimos 5 s): grupo = estado del LOD (busquedas en los mapas),
			// planos (AVX2), lectura de trozos, HiZ en la CPU, resto del principal, cascadas, copias de A; envio = tablas
			// indirectas, primera pasada (en seco), LOD unico en la CPU, resto.
			{
				const auto ld = [&](const std::atomic<uint64_t>& a) { return static_cast<double>(a.load(std::memory_order_relaxed)) / 1e6 / f; };
				const double lodst = ld(g_calc_ns[3]), pla = ld(g_calc_ns[0]), tro = ld(g_calc_ns[2]), hz = ld(g_calc_ns[1]);
				const double pri = ld(g_nat.grupo_ns[1]), cas = ld(g_nat.grupo_ns[2]), cop = ld(g_nat.grupo_ns[0]);
				const double tab = ld(g_env.ns_tablas), sec = ld(g_lote.ns_seco), lu = ld(g_lodu_ns);
				std::printf("[cull-mixto] cull13 desglose ms/fot: GRUPO estado LOD %.3f, planos %.3f, trozos %.3f, HiZ CPU %.3f, resto principal %.3f, "
				            "cascadas %.3f, copias A %.3f | ENVIO tablas %.3f, primera pasada %.3f, LOD unico %.3f, segunda pasada y resto %.3f | pista de estado fallida "
				            "%llu (busqueda completa)\n",
				            lodst, pla, tro, hz, std::max(0.0, pri - lodst - pla - tro - hz), cas, cop, tab, sec, lu, std::max(0.0, ee - sec - lu),
				            static_cast<unsigned long long>(g_pista_falla.exchange(0, std::memory_order_relaxed)));
			}
		}
		// (12-08 cull5) Por que no podian (motivo de cada cull de la primera pasada) y lo aceptado de la HiZ.
		std::string des;
		for (int k = 0; k < NN; ++k)
			if (const uint64_t c = x(g_mixto.no_por[k]); c != 0) des += std::string(des.empty() ? "" : ", ") + kMotNat[k] + " " + std::to_string(c);
		if (const uint64_t c = x(g_mixto.no_otro); c != 0) des += std::string(des.empty() ? "" : ", ") + "otro " + std::to_string(c);
		const uint64_t ha = x(g_mixto.hiz_aceptados), hf = x(g_mixto.hiz_frac_milesimas), hs = x(g_mixto.hiz_sin_medir);
		std::printf("[cull-mixto] no podian por: %s | HiZ de la GPU aceptada como superconjunto (nativo igual): %llu culls (%.1f/fot; sin medir "
		            "%llu), trozos de mas dibujados ~%.0f %% de lo visible en esos culls\n",
		            des.empty() ? "ninguno" : des.c_str(), static_cast<unsigned long long>(ha), static_cast<double>(ha) / f,
		            static_cast<unsigned long long>(hs), ha > hs ? static_cast<double>(hf) / 10.0 / static_cast<double>(ha - hs) : 0.0);
	}
	{
		std::string lm;
		for (int i = 0; i <= NN; ++i)
			if (const uint64_t v = x(g_lote.motivo[i]); v != 0)
				lm += std::string(lm.empty() ? "" : ", ") + (i < NN ? kMotNat[i] : "otro") + " " + std::to_string(v);
		std::printf("[cull-nativo-ab] DCB 100 %% nativos %llu, con alguno en la GPU %llu (por el primero que no pudo: %s) | cambiaron entre "
		            "las 2 pasadas %llu | primera pasada %.2f ms | DCB de verificacion %llu | camara del LOD: distinta al traducir %llu, "
		            "movida entre envios %llu | trozos cambiados (obsoletos) %llu | Est viejos/ajenos rechazados %llu, instancias dudosas "
		            "(superconjunto) %llu | camara movida mas que la tolerancia del objeto %llu | salidas 1-3 con bits que no estan en la 0 "
		            "(de otro dispatch, no comparadas) %llu | instancias (A) distintas al traducir %llu | Est rechazado por: sin bloque %llu, fuera de "
		            "su bloque %llu, otra direccion %llu, bloque muerto (>5 s) %llu\n",
		            static_cast<unsigned long long>(x(g_lote.limpios)), static_cast<unsigned long long>(x(g_lote.sucios)),
		            lm.empty() ? "-" : lm.c_str(), static_cast<unsigned long long>(x(g_lote.rotos_2a)), x(g_lote.ns_seco) / 1e6,
		            static_cast<unsigned long long>(x(g_lote.verificados)), static_cast<unsigned long long>(x(g_cam_carrera)),
		            static_cast<unsigned long long>(x(g_cam_mov)), static_cast<unsigned long long>(x(g_tro_obsoletos)),
		            static_cast<unsigned long long>(x(g_est_viejo)), static_cast<unsigned long long>(x(g_inst_dudosas)),
		            static_cast<unsigned long long>(x(g_cam_fuera_tol)), static_cast<unsigned long long>(x(g_bits_ajenos)),
		            static_cast<unsigned long long>(x(g_a_movida)), static_cast<unsigned long long>(x(g_ev_fallo[0])),
		            static_cast<unsigned long long>(x(g_ev_fallo[1])), static_cast<unsigned long long>(x(g_ev_fallo[2])),
		            static_cast<unsigned long long>(x(g_ev_fallo[3])));
	}
	std::printf("[cull-nativo] HiZ a memoria propia: pedidas %llu, recogidas %llu, no se pudo %llu, volcadas %d\n",
	            static_cast<unsigned long long>(g_hizc.pedidas.exchange(0)), static_cast<unsigned long long>(g_hizc.recogidas.exchange(0)),
	            static_cast<unsigned long long>(g_hizc.rechazadas.exchange(0)), g_hizc.volcados);
	std::printf("[cull-nativo-ab] envio (hilo del juego): DCB %llu, dispatches %llu, del cull/LOD %llu (LOD %llu), calculados en el envio %llu, "
	            "a la GPU %llu, saltados por el render %llu, coste en el hilo del juego %.2f ms\n",
	            static_cast<unsigned long long>(x(g_env.dcbs)), static_cast<unsigned long long>(x(g_env.dispatches)),
	            static_cast<unsigned long long>(x(g_env.vistos)), static_cast<unsigned long long>(x(g_env.lod)),
	            static_cast<unsigned long long>(x(g_env.reclamados)), static_cast<unsigned long long>(x(g_env.no_reclamados)),
	            static_cast<unsigned long long>(x(g_env.saltados)), x(g_env.ns) / 1e6);
	std::printf("[cull-nativo-ab] LOD nativo unico (KYTY_CULL_NATIVO_LOD_AB): calculados y escritos en el envio %llu (%llu instancias, %.2f ms), "
	            "no se pudo (a la GPU, su DCB tambien) %llu, saltados por el render %llu, lotes de culls a la GPU por un LOD fallido %llu | escritos en el "
	            "render %llu, sin escribir %llu | espera a los culls anteriores %.2f ms (tarde %llu)\n",
	            static_cast<unsigned long long>(x(g_lodu_hechos)), static_cast<unsigned long long>(x(g_lodu_inst)), x(g_lodu_ns) / 1e6,
	            static_cast<unsigned long long>(x(g_lodu_fallos)), static_cast<unsigned long long>(x(g_lodu_saltados)),
	            static_cast<unsigned long long>(x(g_lodu_lotes_rotos)), static_cast<unsigned long long>(x(g_esclod_ok)),
	            static_cast<unsigned long long>(x(g_esclod_falta)), x(g_lodu_espera_ns) / 1e6, static_cast<unsigned long long>(x(g_lodu_espera_tarde)));
	std::printf("[cull-nativo-ab] LOD fallido por lectura (cull9):");
	for (int k = 0; k < LFN; ++k) std::printf(" %s %llu%s", kLodFalloPor[k], static_cast<unsigned long long>(g_lodf_por[k].load()), k + 1 < LFN ? "," : "\n");
	std::printf("[cull17] 5 s: A del LOD en pagina vigilada leida por el backing (sin bytes de la GPU) %llu, con bytes de la GPU (a la GPU) %llu | "
	            "culls sin esperar a calentarse (LOD unico de la CPU) %llu\n",
	            static_cast<unsigned long long>(x(g_lodu_a_vecina)), static_cast<unsigned long long>(x(g_lodu_a_gpu)),
	            static_cast<unsigned long long>(x(g_frio_unico)));
	std::printf("[cull-nativo-ab] lentos por objeto (cull9, vigia por objeto en vez de global 2 s): marcados %llu, culls a la GPU por eso %llu\n",
	            static_cast<unsigned long long>(g_lento_marcas.load()), static_cast<unsigned long long>(g_nat.rech[NLento].load()));
	std::printf("[cull-nativo-ab] traduccion en el envio por partes ms: LOD (copias para la replica) %.2f, cascadas %.2f, culls (muestra y salidas) "
	            "%.2f, matriz de la HiZ en la CPU %.2f\n",
	            x(g_env.ns_trad_k[0]) / 1e6, x(g_env.ns_trad_k[1]) / 1e6, x(g_env.ns_trad_k[2]) / 1e6, x(g_env.ns_trad_k[3]) / 1e6);
	std::printf("[cull-nativo-ab] envio por partes ms: tablas indirectas %.2f (%llu leidas), lo de la traduccion (LOD/muestra) %.2f, calculo "
	            "y encolado nativo %.2f | FRIO: sin LOD visto nunca %llu, par de tabla+0 sin LOD %llu, pocas actualizaciones %llu; bloques reiniciados "
	            "%llu; nativos con el par de otro LOD %llu; cascadas con s8 = A del LOD (de la CPU) %llu\n",
	            x(g_env.ns_tablas) / 1e6, static_cast<unsigned long long>(x(g_env.tablas_leidas)), x(g_env.ns_trad) / 1e6,
	            x(g_env.ns_cons) / 1e6, static_cast<unsigned long long>(x(g_frio_sin_bloque)), static_cast<unsigned long long>(x(g_frio_par)),
	            static_cast<unsigned long long>(x(g_frio_pocas)), static_cast<unsigned long long>(x(g_bloque_reinicios)),
	            static_cast<unsigned long long>(x(g_par_ajeno_ok)), static_cast<unsigned long long>(x(g_s8_es_a)));
	g_frio_volc.store(0, std::memory_order_relaxed);
	std::printf("[cull-nativo-ab] cascadas nativas %llu, a la GPU %llu | salidas: por la cache de paginas %llu, comprobadas %llu, en pagina "
	            "vigilada (a la GPU) %llu%s\n",
	            static_cast<unsigned long long>(x(g_nat.casc_nativos)), static_cast<unsigned long long>(x(g_nat.casc_gpu)),
	            static_cast<unsigned long long>(x(g_nat.pag_cache)), static_cast<unsigned long long>(x(g_nat.pag_comprobadas)),
	            static_cast<unsigned long long>(x(g_nat.pag_vigiladas)), g_pisado.load() ? " | APAGADO por una salida PISADA" : "");
	{
		std::string et, fa;
		for (int i = 0; i < 8; ++i)
			if (const uint64_t v = x(g_nat.etiq_no[i]); v != 0) et += std::string(et.empty() ? "" : ", ") + kEtiqNo[i] + " " + std::to_string(v);
		for (int i = 0; i < FN; ++i) {
			char b[80];
			std::snprintf(b, sizeof(b), "%s%s %.3f", fa.empty() ? "" : ", ", kFase[i], fot_total > 0 ? x(g_nat.fase_ns[i]) / 1e6 / fot_total : 0.0);
			fa += b;
		}
		const uint64_t h0 = x(g_nat.hook_ns[0]), h1 = x(g_nat.hook_ns[1]), n0 = x(g_nat.hook_n[0]), n1 = x(g_nat.hook_n[1]);
		std::printf("[cull-nativo-ab] hilo de render: gancho del emulador en A %.3f ms (%llu dispatches), en D %.3f ms (%llu) en la ventana; "
		            "Consumir por partes ms/fot: %s | etiquetas sin aplazar por: %s; esperas en fin de pipe %llu | grupo de hilos esperando "
		            "al LOD %.2f ms (tarde %llu) | salidas nativas tras el asentado: intactas %llu, PISADAS %llu, caducadas (>100 ms, al camino normal) %llu\n",
		            h0 / 1e6, static_cast<unsigned long long>(n0), h1 / 1e6, static_cast<unsigned long long>(n1), fa.c_str(),
		            et.empty() ? "nada" : et.c_str(), static_cast<unsigned long long>(x(g_nat.etiq_eop_espera)),
		            x(g_nat.lod_espera_ns) / 1e6, static_cast<unsigned long long>(x(g_nat.lod_tarde)),
		            static_cast<unsigned long long>(x(g_nat.intactos)), static_cast<unsigned long long>(x(g_nat.pisados)),
		            static_cast<unsigned long long>(g_nativas_caducas.exchange(0, std::memory_order_relaxed)));
	}
	std::printf("[cull-nativo-ab] etiqueta aplazada -> escrita (lo que el juego la espera de mas): %.2f ms en total, la mayor %.2f ms | fin de "
	            "pipe con culls pendientes (ya no se espera: la GPU no lee esos bits) %llu\n",
	            x(g_nat.etiq_lat_ns) / 1e6, x(g_nat.etiq_lat_max) / 1e6, static_cast<unsigned long long>(x(g_nat.eop_pendientes)));
	std::printf("[cull-nativo-vigia] total: etiquetas escritas por el vigia %llu en %llu disparos, etiquetas del render sin esperar mas (100 ms) %llu (0 = sano)\n",
	            static_cast<unsigned long long>(g_vigia_etiquetas.load()), static_cast<unsigned long long>(g_vigia_disparos.load()),
	            static_cast<unsigned long long>(g_vigia_antes.load()));
	std::printf("[cull-nativo-ab] etiquetas del XPR escritas por el grupo de hilos (sin esperar en el render) %llu, FALLOS %llu, %.2f ms | "
	            "asentados de salidas nativas sin nada que traer (saltados) %llu, en pagina vigilada por otros bytes de la GPU (asentados como "
	            "siempre) %llu\n",
	            static_cast<unsigned long long>(apl), static_cast<unsigned long long>(fet), ens2 / 1e6, static_cast<unsigned long long>(sal),
	            static_cast<unsigned long long>(vig));
	std::string lados;
	for (int l = 0; l < 2; ++l) {
		auto&          L = g_lado[l];
		const uint64_t a0 = x(L.asent[0]), r0 = x(L.lect[0]), u0 = x(L.us[0]), m0 = x(L.max_us[0]);
		const uint64_t a1 = x(L.asent[1]), r1 = x(L.lect[1]), u1 = x(L.us[1]), m1 = x(L.max_us[1]);
		char           b[400];
		std::snprintf(b, sizeof(b),
		              "%s: principal %llu asentados (%llu con lectura de vuelta) %.1f ms, la mayor %.2f ms; cascadas/otros %llu (%llu) %.1f ms, "
		              "la mayor %.2f ms",
		              l == 0 ? "A (GPU)" : "B (nativo)", static_cast<unsigned long long>(a0), static_cast<unsigned long long>(r0), u0 / 1e3,
		              m0 / 1e3, static_cast<unsigned long long>(a1), static_cast<unsigned long long>(r1), u1 / 1e3, m1 / 1e3);
		lados += std::string(lados.empty() ? "" : " || ") + b;
	}
	{
		const uint64_t n0 = x(g_nat.grupo_n[0]), nr = x(g_nat.grupo_n[1]);
		const uint64_t c0 = x(g_nat.grupo_ns[0]), c1 = x(g_nat.grupo_ns[1]), c2 = x(g_nat.grupo_ns[2]);
		{
			const uint64_t bits = g_nat.activos_bits.exchange(0, std::memory_order_relaxed);
			int            act  = 0;
			for (uint64_t b = bits; b != 0; b &= b - 1u) ++act;
			std::printf("[cull-nativo-ab] cull10: hilos activos %d de %u (prioridad minima), CPU del grupo %.1f ms/s, culls hechos por quien "
			            "esperaba la etiqueta %llu\n",
			            act, g_nat.n_hilos, static_cast<double>(g_nat.cpu_us.exchange(0, std::memory_order_relaxed)) / 1000.0 / 5.0,
			            static_cast<unsigned long long>(g_nat.ayudados.exchange(0, std::memory_order_relaxed)));
		}
		std::printf("[cull-nativo-ab] grupo de hilos (%u hilos) por partes: copias %.2f ms (A de cascada reutilizada %llu veces), calculo principal "
		            "%.2f ms (%llu, %.3f ms cada uno; dentro: lectura de trozos %.2f ms, planos %.2f ms con %s, estado del LOD %.2f ms, HiZ en la CPU "
		            "%.2f ms), calculo cascadas %.2f ms\n",
		            g_nat.n_hilos, c0 / 1e6, static_cast<unsigned long long>(nr), c1 / 1e6, static_cast<unsigned long long>(n0),
		            n0 ? c1 / 1e6 / static_cast<double>(n0) : 0.0, x(g_calc_ns[2]) / 1e6, x(g_calc_ns[0]) / 1e6, CpuAvx2() ? "AVX2" : "escalar",
		            x(g_calc_ns[3]) / 1e6, x(g_calc_ns[1]) / 1e6,
		            c2 / 1e6);
		const double f14 = fot_total > 0 ? fot_total : 1.0;
		std::printf("[cull14] principal %.3f ms/f (%.1f culls/f), cascadas %.3f ms/f | render esperando su barrera en la etiqueta %.2f ms / 5 s "
		            "(%llu veces) | cambios de prioridad %llu | cola FIFO\n",
		            c1 / 1e6 / f14, static_cast<double>(n0) / f14, c2 / 1e6 / f14,
		            static_cast<double>(g_nat.barrera_ns.exchange(0, std::memory_order_relaxed)) / 1e6,
		            static_cast<unsigned long long>(g_nat.barrera_n.exchange(0, std::memory_order_relaxed)),
		            static_cast<unsigned long long>(g_nat.prio_cambios.exchange(0, std::memory_order_relaxed)));
		// (cull16) Esperas cortadas por plazo por sitio (meta 0), escrituras de bits y cache por objeto.
		const auto xx = [](std::atomic<uint64_t>& a) { return static_cast<unsigned long long>(a.exchange(0, std::memory_order_relaxed)); };
		const unsigned long long ap = xx(g_cc_acierto[0]), fp = xx(g_cc_fallo[0]), np = xx(g_cc_no[0]), ac = xx(g_cc_acierto[1]),
		                         fc = xx(g_cc_fallo[1]), nc = xx(g_cc_no[1]);
		std::printf("[cull14] cull16: esperas cortadas por plazo (meta 0): etiqueta del render 100 ms %llu, vigia de aplazadas 30 ms %llu, "
		            "grupo esperando al LOD 20 ms %llu, envio esperando culls antes del LOD 20 ms %llu, ayuda del render 20 ms %llu | "
		            "escrituras de bits: sin fallo de pagina (pagina con bytes de la GPU) %llu, normales %llu, no escritas (la GPU escribio "
		            "esa salida despues) %llu, con espera (put-in) %llu | cache por objeto: principal %llu aciertos / %llu fallos / %llu sin "
		            "cache (%.0f %%), cascadas %llu / %llu / %llu (%.0f %%), comprobadas %llu, MAL %llu%s | memo de estado %llu\n",
		            xx(g_plazo[0]), xx(g_plazo[1]), xx(g_plazo[2]), xx(g_plazo[3]), xx(g_plazo[4]), xx(g_esc_backing), xx(g_esc_normal),
		            xx(g_esc_gpu), xx(g_esc_espera), ap, fp, np, ap + fp + np ? 100.0 * static_cast<double>(ap) / static_cast<double>(ap + fp + np) : 0.0,
		            ac, fc, nc, ac + fc + nc ? 100.0 * static_cast<double>(ac) / static_cast<double>(ac + fc + nc) : 0.0, xx(g_cc_comprob),
		            static_cast<unsigned long long>(g_cc_mal.load(std::memory_order_relaxed)), g_cc_apagada.load() ? " (APAGADA)" : "",
		            xx(g_memo_aciertos));
	}
	std::printf("[cull-nativo-ab] 5 s (%.0f fot): nativos %llu (grupo de hilos %.2f ms en total; espera en la etiqueta %.2f ms, la mayor %.2f ms; "
	            "escritos %llu, esperando a la GPU %llu, FALLOS %llu, tibios tarde %llu) | a la GPU por: %s | ruta B vista %llu%s | esperas de "
	            "bits 0xa1f290 por lado: %s\n",
	            fot_total, static_cast<unsigned long long>(nat), cns / 1e6, ens / 1e6, emax / 1e6, static_cast<unsigned long long>(esc),
	            static_cast<unsigned long long>(escl), static_cast<unsigned long long>(fe), static_cast<unsigned long long>(tt),
	            mot.empty() ? "nada" : mot.c_str(), static_cast<unsigned long long>(g_ruta_b_n.exchange(0)),
	            g_ruta_b.load() ? " (APAGADO)" : "", lados.c_str());
	std::fflush(stdout);
}

// Hilo de render, al traducir un dispatch: 1 de cada Cada(), solo copias. `leer` = sin GPU, `crudo` = directo.
template <typename Leer, typename Crudo, typename HashDe>
inline void AlTraducir(uint64_t data_addr, const uint32_t* sgpr, uint32_t nsgpr, uint32_t hilos_x, uint32_t gx, uint32_t gy,
                       uint32_t gz, uint64_t indirecto, Leer&& leer, Crudo&& crudo, HashDe&& hash_de) {
	if (!Verificar()) return;
	if (g_pisado.load(std::memory_order_relaxed) && !VerificarExplicito()) { // (12-08 b) sin muestra tras una PISADA
		if (nsgpr >= 14 && EsCull(data_addr)) QuitarSalidasCull(sgpr, crudo);
		return;
	}
	// (paso 3) Lo que ya vio el envio (LOD en cola, cull calculado o muestreado) no se vuelve a ver al traducir.
	// (paso 3j) Al traducir un LOD: su camara (la que leera la GPU) frente a la del envio.
	if (!t_en_envio && nsgpr >= 14 && EnLista(g_dirs_lod, data_addr)) {
		const uint64_t    ta = (sgpr[12] | (uint64_t {sgpr[13]} << 32u)) & 0xFFFFFFFFFFFFull;
		std::array<Vs, 2> tl {};
		thread_local std::array<uint8_t, 768> gc {};
		if (ta >= 0x10000 && crudo(ta, tl.data(), sizeof(tl)) && tl[1].Base() >= 0x10000 && crudo(tl[1].Base(), gc.data(), gc.size()))
			CamRender(Vs {{sgpr[8], sgpr[9], sgpr[10], sgpr[11]}}.Base(), gc.data());
		Vs A0;
		std::memcpy(A0.f, sgpr, 16);
		const uint64_t na0 = std::min<uint64_t>(uint64_t {gx} * 64u, A0.Records()) * A0.Stride();
		if (A0.Base() >= 0x10000 && na0 != 0 && na0 <= (uint64_t {4} << 20u)) {
			thread_local std::vector<uint8_t> av;
			av.resize(na0);
			if (crudo(A0.Base(), av.data(), na0)) ARender(Vs {{sgpr[8], sgpr[9], sgpr[10], sgpr[11]}}.Base(), HashA(av.data(), na0));
		}
	}
	// (paso 3x) Al traducir (va a la GPU o lo consume el nativo): que tabla escribe cada salida de este cull/cascada.
	if (!t_en_envio && nsgpr >= 14 && (EsCull(data_addr) || EsCasc(data_addr))) {
		const uint64_t    ta = (sgpr[12] | (uint64_t {sgpr[13]} << 32u)) & 0xFFFFFFFFFFFFull;
		std::array<Vs, 6> tt {};
		if (ta >= 0x10000 && crudo(ta, tt.data(), sizeof(tt))) {
			if (EsCasc(data_addr)) NotaTraducida(tt[0].Base(), ta), NotaTraducida(tt[1].Base(), ta);
			else for (int k = 2; k < 6; ++k) NotaTraducida(tt[k].Base(), ta);
		}
	}
	if (!t_en_envio && nsgpr >= 14 && VistoEnEnvio((sgpr[12] | (uint64_t {sgpr[13]} << 32u)) & 0xFFFFFFFFFFFFull)) return;
	if (ReconocerLod(data_addr, sgpr, nsgpr, hilos_x, hash_de)) { // (v6/v7) todos: el estado del LOD se lleva fotograma a fotograma
		if (indirecto != 0 || hilos_x != 64 || gy != 1 || gz != 1 || nsgpr < 14) {
			g_lod_rech.fetch_add(1, std::memory_order_relaxed);
			return;
		}
		const int64_t t0 = AhoraNs();
		Instantanea   ins;
		ins.lod = true;
		std::memcpy(ins.sgpr.data(), sgpr, 14 * 4);
		ins.grupos = gx;
		ins.ns     = t0;
		const auto copiar = [&](uint64_t at, uint64_t n) {
			std::vector<uint8_t> v(n);
			if (!(leer(at, v.data(), n) || crudo(at, v.data(), n))) return false;
			ins.rangos.emplace_back(at, std::move(v));
			return true;
		};
		const uint64_t    tabla_at = (sgpr[12] | (uint64_t {sgpr[13]} << 32u)) & 0xFFFFFFFFFFFFull;
		std::array<Vs, 2> t {};
		Vs                A;
		std::memcpy(A.f, sgpr, 16);
		bool ok = tabla_at >= 0x10000 && copiar(tabla_at, sizeof(t)) && ins.Leer(tabla_at, t.data(), sizeof(t)) && t[0].Base() >= 0x10000 &&
		          t[1].Base() >= 0x10000 && copiar(t[0].Base(), 40) && copiar(t[1].Base(), 768);
		const uint64_t na = std::min<uint64_t>(uint64_t {gx} * 64u, A.Records()) * A.Stride();
		ok                = ok && A.Base() >= 0x10000 && na <= (uint64_t {4} << 20u) && (na == 0 || copiar(A.Base(), na));
		g_render_ns.fetch_add(static_cast<uint64_t>(AhoraNs() - t0), std::memory_order_relaxed);
		if (!ok) {
			g_lod_rech.fetch_add(1, std::memory_order_relaxed);
			return;
		}
		if (t_en_envio) { // (paso 3j) la camara del envio, la de la replica
			thread_local std::array<uint8_t, 768> gc {};
			if (ins.Leer(t[1].Base(), gc.data(), gc.size())) CamEnvio(Vs {{sgpr[8], sgpr[9], sgpr[10], sgpr[11]}}.Base(), gc.data());
			// (paso 3t) El hash de A se calcula en el hilo aparte, con esta misma foto (Trabajar).
		}
		std::lock_guard lock(g_cola.m);
		if (!g_cola.hilo) {
			g_cola.hilo = true;
			std::thread(Hilo).detach();
		}
		if (g_cola.q.size() >= 4096) {
			g_cola_llena.fetch_add(1, std::memory_order_relaxed);
			return;
		}
		g_cola.q.push_back(std::move(ins));
		g_lod_enviados.fetch_add(1, std::memory_order_relaxed);
		g_cola.cv.notify_one();
		return;
	}
	t_muestreado = false;
	t_n_salidas  = 0;
	if (EsCasc(data_addr)) { // (cascadas)
		if (nsgpr < 14 || indirecto != 0 || hilos_x != 32 || gy != 1 || gz != 1) return;
		const uint64_t    ta = (sgpr[12] | (uint64_t {sgpr[13]} << 32u)) & 0xFFFFFFFFFFFFull;
		std::array<Vs, 3> tt {};
		if (ta < 0x10000 || !crudo(ta, tt.data(), sizeof(tt))) return;
		QuitarNativa(tt[0].Base());
		QuitarNativa(tt[1].Base());
		t_salidas[0] = tt[0].Base(), t_salidas[1] = tt[1].Base(), t_n_salidas = 2;
		if (VentanaNativa()) return; // (paso 3h) en la ventana nativa las cascadas no se muestrean (irian a la GPU)
		if (g_muestreo_c.fetch_add(1, std::memory_order_relaxed) % Cada() != 0) return;
		t_muestreado = true;
		Instantanea ins;
		ins.cascada = true;
		std::memcpy(ins.sgpr.data(), sgpr, 14 * 4);
		ins.grupos = gx;
		ins.ns     = AhoraNs();
		const auto copiar = [&](uint64_t at, uint64_t n, bool limpio_solo) {
			if (at < 0x10000 || n == 0 || n > (uint64_t {1} << 20u)) return false;
			std::vector<uint8_t> v(n);
			if (!(leer(at, v.data(), n) || (!limpio_solo && crudo(at, v.data(), n)))) return false;
			ins.rangos.emplace_back(at, std::move(v));
			return true;
		};
		Vs tro, s8v;
		std::memcpy(tro.f, sgpr + 4, 16);
		std::memcpy(s8v.f, sgpr + 8, 16);
		uint32_t trozos = 0;
		if (!copiar(ta, sizeof(tt), false) || !copiar(tt[2].Base(), 284, false) || !ins.Leer(tt[2].Base(), &trozos, 4) || trozos == 0) {
			g_casc_rech.fetch_add(1, std::memory_order_relaxed);
			return;
		}
		if (!copiar(tro.Base(), std::min<uint64_t>(trozos, tro.Records()) * tro.Stride(), true)) {
			g_casc_rech.fetch_add(1, std::memory_order_relaxed);
			return;
		}
		// El bufer del u16: de la memoria del juego si la GPU no lo escribio (si no, el estado del LOD nativo).
		if (!copiar(s8v.Base(), std::min<uint64_t>(s8v.Records(), (uint64_t {1} << 20u) / std::max<uint32_t>(1u, s8v.Stride())) * s8v.Stride(), true))
			g_casc_s8_gpu.fetch_add(1, std::memory_order_relaxed);
		else g_casc_s8_cpu.fetch_add(1, std::memory_order_relaxed);
		std::lock_guard lock(g_cola.m);
		if (!g_cola.hilo) {
			g_cola.hilo = true;
			std::thread(Hilo).detach();
		}
		if (g_cola.q.size() < 4096) {
			g_cola.q.push_back(std::move(ins));
			g_cola.cv.notify_one();
		}
		return;
	}
	if (!EsCull(data_addr)) return;
	// (paso 2) Las salidas de todo cull, para clasificar las esperas de 0xa1f290 (principal / resto).
	if (nsgpr >= 14) {
		const uint64_t    ta = (sgpr[12] | (uint64_t {sgpr[13]} << 32u)) & 0xFFFFFFFFFFFFull;
		std::array<Vs, 8> tt {};
		if (ta >= 0x10000 && crudo(ta, tt.data(), sizeof(tt))) {
			for (int k = 2; k < 6; ++k) {
				RegistrarPrincipal(tt[k].Base());
				QuitarNativa(tt[k].Base()); // (paso 2b: si va a la GPU deja de ser nativa; Consumir la vuelve a poner)
				t_salidas[k - 2] = tt[k].Base();
			}
			t_n_salidas = 4;
		}
	}
	// (paso 2d) En la ventana nativa la muestra (que va a la GPU y trae lecturas de vuelta) es 8 veces mas rara.
	// (paso 3h) En la ventana nativa solo se muestrea (va a la GPU y se compara) el objeto sin medir su HiZ: ese DCB ya va
	// entero a la GPU por eso, y una vez medido no vuelve a la muestra.
	if (t_forzar_muestra) {
		// (paso 3j) DCB de verificacion: todos sus culls, a la GPU y comparados
	} else if (VentanaNativa()) {
		if (t_n_salidas != 4 || nsgpr < 14) return;
		const uint64_t    ta = (sgpr[12] | (uint64_t {sgpr[13]} << 32u)) & 0xFFFFFFFFFFFFull;
		std::array<Vs, 2> t2 {};
		if (ta < 0x10000 || !crudo(ta, t2.data(), sizeof(t2)) || HizObjeto(t2[1].Base()) >= 0.0f) return;
		// (cull12) Con la HiZ aceptada (superconjunto) la muestra de un objeto sin HiZ medida ya NO va a la GPU por defecto:
		// rompia el lote de su DCB (tras cada carga todos los objetos estan sin medir). KYTY_CULL_NATIVO_MUESTRA_HIZ=1 la vuelve.
		static const bool muestra_hiz = [] { const char* e = std::getenv("KYTY_CULL_NATIVO_MUESTRA_HIZ"); return e != nullptr && e[0] == '1'; }();
		if (HizAceptar() && (!muestra_hiz || !MuestraHizToca(t2[1].Base(), AhoraNs()))) {
			g_hiz_muestra_saltadas.fetch_add(1, std::memory_order_relaxed);
			return;
		}
	} else if (g_muestreo.fetch_add(1, std::memory_order_relaxed) % Cada() != 0) return;
	t_muestreado = true; // (este va a la GPU y se compara: el modo nativo no lo toma)
	if (indirecto != 0 || hilos_x != 32 || gy != 1 || gz != 1) {
		g_c.rech[RForma].fetch_add(1, std::memory_order_relaxed);
		g_motivo[MHilos].fetch_add(1, std::memory_order_relaxed);
		return;
	}
	if (nsgpr < 14) {
		g_c.rech[RForma].fetch_add(1, std::memory_order_relaxed);
		g_motivo[MSgpr].fetch_add(1, std::memory_order_relaxed);
		return;
	}
	const int64_t t0 = AhoraNs();
	Instantanea   ins;
	std::memcpy(ins.sgpr.data(), sgpr, 14 * 4);
	ins.grupos = gx;
	ins.ns     = t0;
	ins.verif  = t_forzar_muestra;
	const auto copiar = [&](uint64_t at, uint64_t n, bool directo) {
		std::vector<uint8_t> v(n);
		if (!(directo ? crudo(at, v.data(), n) : (leer(at, v.data(), n) || crudo(at, v.data(), n)))) return false;
		ins.rangos.emplace_back(at, std::move(v));
		return true;
	};
	const uint64_t    tabla_at = (sgpr[12] | (uint64_t {sgpr[13]} << 32u)) & 0xFFFFFFFFFFFFull;
	std::array<Vs, 8> t {};
	bool              ok = tabla_at >= 0x10000 && copiar(tabla_at, sizeof(t), false) && ins.Leer(tabla_at, t.data(), sizeof(t));
	uint32_t          trozos = 0;
	if (ok) ok = t[7].Base() >= 0x10000 && copiar(t[7].Base(), 352, true) && ins.Leer(t[7].Base(), &trozos, 4);
	if (ok && trozos != 0 && t[1].Base() >= 0x10000 && t[1].Stride() >= 64) {
		// (v7) Los trozos SOLO si la GPU no los escribio: el log 20261203-111427-518 dio FALTAN "plano" con dp/dq de -8 a
		// -24 (no es precision) al principio de la partida (carga: la malla llega por copias de la GPU y la memoria del
		// juego tenia la caja vieja). Marcados GPU: no se calcula (contado).
		const uint64_t n = std::min<uint64_t>(trozos, t[1].Records()) * t[1].Stride();
		if (n > (uint64_t {8} << 20u)) {
			g_tro_grande.fetch_add(1, std::memory_order_relaxed);
		} else if (n > (uint64_t {1} << 20u)) { // (paso 3i) los lee el hilo de la muestra
			g_tro_grande.fetch_add(1, std::memory_order_relaxed);
			ins.trozos_at = t[1].Base();
			ins.trozos_n  = n;
		} else if (n != 0) {
			std::vector<uint8_t> v(n);
			if (leer(t[1].Base(), v.data(), n)) ins.rangos.emplace_back(t[1].Base(), std::move(v));
			else g_tro_gpu.fetch_add(1, std::memory_order_relaxed);
		}
	}
	if (ok) NotarCull(t[0].Base(), Vs {{sgpr[8], sgpr[9], sgpr[10], sgpr[11]}}.Base());
	g_render_ns.fetch_add(static_cast<uint64_t>(AhoraNs() - t0), std::memory_order_relaxed);
	if (!ok) {
		g_c.rech[RTabla].fetch_add(1, std::memory_order_relaxed);
		g_motivo[MTablaLeer].fetch_add(1, std::memory_order_relaxed);
		return;
	}
	std::lock_guard lock(g_cola.m);
	if (!g_cola.hilo) {
		g_cola.hilo = true;
		std::thread(Hilo).detach();
	}
	if (g_cola.q.size() >= 4096) {
		g_cola_llena.fetch_add(1, std::memory_order_relaxed);
		return;
	}
	g_cola.q.push_back(std::move(ins));
	g_cola.cv.notify_one();
}

// HiZ: base del T# (s0..s7) y si la GPU la escribio (lo dice el que llama).
inline void NotaHiz(uint64_t base, bool gpu) noexcept {
	g_c.hiz_base.store(base, std::memory_order_relaxed);
	if (gpu) g_c.hiz_gpu.fetch_add(1, std::memory_order_relaxed);
}

// Hilo del juego, tras el asentado de 0xa1f290: `bytes` de bits (palabras de 64) en `at`, ya legibles.
template <typename LeerJuego, typename Crudo>
inline void Comparar(uint64_t at, uint64_t bytes, LeerJuego&& leer_juego, Crudo&& crudo) {
	if (!Verificar() || at < 0x10000 || bytes == 0 || bytes > 8192) return;
	std::shared_ptr<Resultado> r;
	int                        k = 0;
	{
		std::lock_guard lock(g_e.m);
		const auto      it = g_e.por_dir.find(at);
		if (it == g_e.por_dir.end()) {
			g_c.sin_entrada.fetch_add(1, std::memory_order_relaxed);
			return;
		}
		r = it->second.first;
		k = it->second.second;
	}
	if (k != 0 && !r->completo) { // salidas 1-3: sin el LOD nativo no se pueden calcular (v4)
		g_c.no_comparables.fetch_add(1, std::memory_order_relaxed);
		return;
	}
	if (AhoraNs() - r->ns > 200'000'000ll) { // > 200 ms: de otro fotograma (la direccion la reutilizo el arena)
		g_c.sin_entrada.fetch_add(1, std::memory_order_relaxed);
		return;
	}
	if (r->cb_at != 0) { // (v5) el CB del juego sigue siendo el de este calculo?
		std::array<uint32_t, 88> ahora {};
		if (!crudo(r->cb_at, ahora.data(), r->cb_bytes) || std::memcmp(ahora.data(), r->cb.data(), r->cb_bytes) != 0) {
			g_c.obsoletos.fetch_add(1, std::memory_order_relaxed);
			return;
		}
	}
	thread_local std::array<uint32_t, 2048> g {};
	if (!leer_juego(at, g.data(), bytes)) {
		g_c.ilegible.fetch_add(1, std::memory_order_relaxed);
		return;
	}
	const uint32_t n = std::min<uint32_t>(r->palabras, static_cast<uint32_t>(bytes / 4u));
	// (paso 3m) Las salidas 1-3 del CS f133d4a008c3259d son subconjuntos de la 0 (pc 0x8d0-0x8dc: todas con "vis", s0;
	// las 4 se guardan juntas en pc 0x95c-0x974). Si en la memoria del juego la salida k tiene un trozo que la salida 0 del
	// MISMO dispatch no tiene, esos bits no son de este dispatch (el arena reutilizo la direccion): no se comparan. Log
	// 20261204-003103: la FALTA REAL de verificacion (dispatch 2259, salida 1, LOD) con el par de la GPU = el de la CPU.
	if (k != 0 && !r->cascada && r->sal_n == 4 && r->sal_at[0] >= 0x10000) {
		thread_local std::array<uint32_t, 2048> g0 {};
		bool ajeno = !leer_juego(r->sal_at[0], g0.data(), uint64_t {n} * 4u);
		for (uint32_t w = 0; w < n && !ajeno; ++w) ajeno = (g[w] & ~g0[w]) != 0;
		if (ajeno) {
			g_c.obsoletos.fetch_add(1, std::memory_order_relaxed);
			g_bits_ajenos.fetch_add(1, std::memory_order_relaxed);
			return;
		}
	}
	// (paso 3j) Con FALTAN: los trozos del juego siguen siendo los del calculo? Si no (la carga: la malla llega por copias
	// de la GPU), obsoleto, no FALTA (log 233158: "plano [superconjunto]" dp -14 al empezar, dispatch 18).
	{
		bool hay_falta = false;
		for (uint32_t w = 0; w < n && !hay_falta; ++w) hay_falta = (g[w] & ~r->bits[k][w]) != 0;
		if (hay_falta && r->tro_n != 0 && r->tro_n <= (uint64_t {1} << 20u)) { // (hasta 1 MiB: es el hilo del juego)
			thread_local std::vector<uint8_t> tv;
			tv.resize(r->tro_n);
			if (!crudo(r->tro_at, tv.data(), r->tro_n) || HashBytes(tv.data(), r->tro_n) != r->tro_hash) {
				g_c.obsoletos.fetch_add(1, std::memory_order_relaxed);
				g_tro_obsoletos.fetch_add(1, std::memory_order_relaxed);
				return;
			}
		}
		// (paso 3x) Procedencia: con FALTAN, los bits que lee el juego son de ESTE dispatch?
		if (hay_falta) {
			const uint64_t tr  = r->tabla != 0 ? TablaTraducida(at) : 0;
			const char*    por = nullptr;
			if (r->tabla != 0 && tr == 0) {
				por = "sin traduccion anotada en esta direccion";
				g_prov_sin.fetch_add(1, std::memory_order_relaxed);
			} else if (r->tabla != 0 && tr != r->tabla) {
				por = "la ultima traduccion en esta direccion es de otra tabla";
				g_prov_otra.fetch_add(1, std::memory_order_relaxed);
			}
			if (por == nullptr && !r->motivo.empty()) // bits en trozos que la mascara/modo/rango quitan (sin camara): imposibles
				for (uint32_t w = 0; w < n && por == nullptr; ++w)
					for (uint32_t f = g[w] & ~r->bits[k][w]; f != 0; f &= f - 1u) {
						const uint32_t i = w * 32u + static_cast<uint32_t>(std::countr_zero(f));
						if (i < r->motivo.size() && r->motivo[i] >= 1 && r->motivo[i] <= 3) {
							por = "trozo quitado por mascara/modo/rango (imposible para este dispatch)";
							g_prov_imposible.fetch_add(1, std::memory_order_relaxed);
							break;
						}
					}
			if (por == nullptr) { // iguales a los de otro calculo de la CPU (u el anterior en esta direccion)
				std::lock_guard lock(g_e.m);
				if (const auto it = g_e.anterior.find(at); it != g_e.anterior.end() && it->second != r && it->second->bits[k].size() >= n &&
				                                         std::memcmp(it->second->bits[k].data(), g.data(), n * 4u) == 0)
					por = "iguales al calculo anterior en esta direccion";
				for (auto it = g_e.por_dir.begin(); it != g_e.por_dir.end() && por == nullptr; ++it) {
					const auto& r2 = it->second.first;
					if (r2 == r || r2->bits[it->second.second].size() < n) continue;
					bool cero = true;
					for (uint32_t w = 0; w < n && cero; ++w) cero = g[w] == 0;
					if (!cero && std::memcmp(r2->bits[it->second.second].data(), g.data(), n * 4u) == 0) por = "iguales a los de otro dispatch";
				}
				if (por != nullptr) g_prov_copia.fetch_add(1, std::memory_order_relaxed);
			}
			if (por != nullptr) {
				static std::atomic<int> avisos {0};
				if (r->verif && avisos.fetch_add(1, std::memory_order_relaxed) < 6) {
					std::printf("[cull-nativo] procedencia: bits ajenos en 0x%llx (dispatch %llu, salida %d, %s, tabla 0x%llx, traducida 0x%llx): %s -> no "
					            "comparados\n",
					            static_cast<unsigned long long>(at), static_cast<unsigned long long>(r->seq), k, r->cascada ? "cascada" : "cull",
					            static_cast<unsigned long long>(r->tabla), static_cast<unsigned long long>(tr), por);
					std::fflush(stdout);
				}
				g_c.obsoletos.fetch_add(1, std::memory_order_relaxed);
				g_bits_ajenos.fetch_add(1, std::memory_order_relaxed);
				return;
			}
		}
	}
	g_c.cmp.fetch_add(1, std::memory_order_relaxed);
	uint64_t       igual = 0, s_hiz = 0, s_otro = 0, falta = 0, vg = 0, vc = 0;
	for (uint32_t w = 0; w < n; ++w) {
		const uint32_t gpu = g[w], cpu = r->bits[k][w], h = r->hiz[w];
		const uint32_t sobra = cpu & ~gpu;
		s_hiz += std::popcount(sobra & h);
		s_otro += std::popcount(sobra & ~h);
		falta += std::popcount(gpu & ~cpu);
		if (!r->ocl.empty() && w < r->ocl.size() && (gpu & ~cpu & r->ocl[w]) != 0) { // (hiz-cpu) red
			g_hiz_cpu_faltan.fetch_add(std::popcount(gpu & ~cpu & r->ocl[w]), std::memory_order_relaxed);
			for (uint32_t f = gpu & ~cpu & r->ocl[w]; f != 0; f &= f - 1u) { // (hiz-cpu 3) por que la quito
				const uint32_t i = w * 32u + static_cast<uint32_t>(std::countr_zero(f));
				if (4u * i + 3u < r->ocl_det.size())
					std::printf("[cull-hiz-cpu] FALTA trozo %u (dispatch %llu): zmax caja %.7g, min HiZ %.7g (zmax/min %.4f), mip %.0f, edad %.0f fotogramas\n", i,
					            static_cast<unsigned long long>(r->seq), r->ocl_det[4u * i], r->ocl_det[4u * i + 1u],
					            r->ocl_det[4u * i + 1u] != 0.0f ? r->ocl_det[4u * i] / r->ocl_det[4u * i + 1u] : 0.0f, r->ocl_det[4u * i + 2u],
					            r->ocl_det[4u * i + 3u]);
			}
			if (!g_hiz_cpu_off.exchange(true)) {
				std::printf("[cull-hiz-cpu] FALTA: la GPU ve un trozo que quito la HiZ de la CPU (dispatch %llu, salida %d): HiZ en la CPU "
				            "APAGADA para el resto de la partida (todo vuelve a la GPU con su HiZ)\n",
				            static_cast<unsigned long long>(r->seq), k);
				std::fflush(stdout);
			}
		}
		if (!r->frontera.empty())
			for (uint32_t f = gpu & ~cpu; f != 0; f &= f - 1u) {
				const uint32_t i = w * 32u + static_cast<uint32_t>(std::countr_zero(f));
				const bool real = !(i < r->frontera.size() && r->frontera[i]);
				(real ? g_faltan_reales : g_faltan_frontera).fetch_add(1, std::memory_order_relaxed);
				if (real && r->verif && r->completo) { // (paso 3j; cull8: por pagina, no global)
					MarcarPisada(at, uint64_t {n} * 4u);
					if (r->tabla != 0) MarcarPisada(r->tabla, 96);
					std::printf("[cull-nativo-ab] FALTA REAL en un DCB de verificacion (dispatch %llu, salida %d, trozo %u): modo nativo APAGADO "
					            "para toda la partida\n",
					            static_cast<unsigned long long>(r->seq), k, i);
					// (paso 3x) Todo lo necesario para diagnosticarla en una sola partida.
					const int mo = i < r->motivo.size() ? r->motivo[i] : -1;
					std::printf("[cull-nativo-ab]   APAGADO por: pase %s (CS %s), salida 0x%llx (+0x%x bytes, palabra %u bit %u), tabla 0x%llx (traducida en esa "
					            "direccion: 0x%llx), CB 0x%llx, trozos 0x%llx, s8 0x%llx, motivo de la CPU %d, calculado hace %.2f ms, palabras GPU 0x%08x CPU 0x%08x\n",
					            r->cascada ? "cascada" : "cull principal", r->cascada ? "8a7314e3c98ff22e" : "f133d4a008c3259d",
					            static_cast<unsigned long long>(at), w * 4u, w, i & 31u, static_cast<unsigned long long>(r->tabla),
					            static_cast<unsigned long long>(TablaTraducida(at)), static_cast<unsigned long long>(r->cb_at),
					            static_cast<unsigned long long>(r->tro_at), static_cast<unsigned long long>(r->reg), mo, (AhoraNs() - r->ns) / 1e6, gpu, cpu);
					std::fflush(stdout);
				}
			}
		for (uint32_t f = gpu & ~cpu; f != 0 && !r->motivo.empty(); f &= f - 1u) {
			const uint32_t i = w * 32u + static_cast<uint32_t>(std::countr_zero(f));
			if (g_volcados.fetch_add(1, std::memory_order_relaxed) >= kVolcados && !(r->verif && (r->volc_verif++ < 8))) break;
			if (k != 0) std::printf("[cull-nativo] (salida %d)\n", k);
			const int   mo = r->motivo[i];
			const int   k2 = mo >= 10 ? mo - 10 : -1;
			const float* pl = k2 >= 0 ? reinterpret_cast<const float*>(&r->cb[4 + 4 * k2]) : nullptr;
			std::printf("[cull-nativo] FALTA dispatch %llu trozo %u: motivo %s%s (plano %d de %u: n %.9g %.9g %.9g %.9g dp %.9g dq %.9g) "
			            "cb4 0x%x cb280 0x%x\n",
			            static_cast<unsigned long long>(r->seq), i,
			            mo == 1 ? "mascara +56" : mo == 2 ? "modo +60" : mo == 3 ? "fuera de rango/no leido" : mo == 4 ? "LOD" : mo == 5 ? "valor de vista <= 0.01" : mo >= 10 ? "plano" : "visible?",
			            r->completo ? " [completo]" : " [superconjunto]", k2, r->cb[2], pl ? pl[0] : 0.0f, pl ? pl[1] : 0.0f, pl ? pl[2] : 0.0f, pl ? pl[3] : 0.0f,
			            r->dpq[2u * i], r->dpq[2u * i + 1u], r->cb[1], r->cb[70]);
			if (!r->det.empty() && 4u * i + 3u < r->det.size())
				std::printf("[cull-nativo]   LOD CPU: par actual %g anterior %g fundido %g valor de vista %g | frontera de precision %s\n",
				            r->det[4u * i], r->det[4u * i + 1u], r->det[4u * i + 2u], r->det[4u * i + 3u],
				            i < r->frontera.size() && r->frontera[i] ? "SI (umbral a < 1e-4 hace poco)" : "no");
			if (mo == 4 && !r->trozos.empty() && uint64_t {i} * r->sw + 16u <= r->trozos.size() && r->lod_at >= 0x10000) {
				// (paso 3k) El par que escribio la GPU frente al Est que uso la CPU (y su bloque duenno).
				const uint32_t ii = r->trozos[uint64_t {i} * r->sw + 12u];
				const uint64_t pa = r->lod_at + uint64_t {ii} * r->lod_st;
				float          gp[2] {};
				const bool     lg = crudo(pa, gp, 8);
				uint64_t       dueno = 0, base = 0;
				uint32_t       bn = 0, idx = 0xffffffffu;
				int64_t        edad_ms = -1;
				bool           vale = false;
				{
					std::shared_lock lock(g_estado_sm);
					EstValeNuevo();
					if (const uint32_t* e = g_por_par.Buscar(pa)) {
						idx   = *e;
						dueno = idx < g_est.size() ? g_est[idx].bloque : 0;
						if (const auto it = g_bloques.find(dueno); it != g_bloques.end()) {
							base    = it->second.par, bn = it->second.n;
							edad_ms = (AhoraNs() - it->second.ult_ns) / 1'000'000;
						}
						vale = EstVale(idx, pa, true);
					}
				}
				std::printf("[cull-nativo]   par de la GPU en 0x%llx (instancia %u): %s %g %g | Est %s: bloque 0x%llx (par 0x%llx, %u instancias, LOD hace "
				            "%lld ms) %s\n",
				            static_cast<unsigned long long>(pa), ii, lg ? "leido" : "ilegible", gp[0], gp[1], idx == 0xffffffffu ? "NINGUNO" : "encontrado",
				            static_cast<unsigned long long>(dueno), static_cast<unsigned long long>(base), bn, static_cast<long long>(edad_ms),
				            vale ? "VALE" : "VIEJO/AJENO");
				// (paso 3n) La instancia: centro y radio con que la CPU calculo su LOD frente a los de A ahora (lo que leyo la GPU
				// si no cambio despues), y sus umbrales; tamano y LOD recalculados con la camara del envio.
				if (idx != 0xffffffffu) {
					float    cpu_pos[4] {}, cam[6] {};
					uint64_t a_at = 0;
					uint32_t a_st = 64;
					float    esc = 0.0f;
					{
						std::shared_lock lock(g_estado_sm);
						EstValeNuevo();
						if (idx < g_est.size()) std::memcpy(cpu_pos, g_est[idx].pos, sizeof(cpu_pos));
						if (const auto it = g_bloques.find(dueno); it != g_bloques.end()) a_at = it->second.a, a_st = it->second.as;
					}
					{
						std::lock_guard lock(g_cam_m);
						if (const auto it = g_cam.find(dueno); it != g_cam.end()) std::memcpy(cam, it->second.envio, sizeof(cam)), esc = cam[3];
					}
					std::array<uint32_t, 16> av {};
					const uint64_t k_inst = base != 0 && pa >= base ? (pa - base) / 8u : ii;
					const bool     la     = a_at >= 0x10000 && crudo(a_at + k_inst * a_st, av.data(), 64);
					const float    ax = F(av[12]), ay = F(av[13]), az = F(av[14]), ar = F(av[15]);
					const float    dxa = ax - cam[0], dya = ay - cam[1], dza = az - cam[2];
					const float    dist = std::sqrt(dxa * dxa + dya * dya + dza * dza), tam = dist > 0.0f ? esc * ar / dist : 0.0f;
					const uint32_t nl = av[1] & 0xffffu;
					std::printf("[cull-nativo]   instancia %llu: A CPU %g %g %g r %g | A ahora %s %g %g %g r %g (%s) | dist %g tam %g, LODs %u, umbrales %g %g %g "
					            "%g %g %g, flags 0x%x\n",
					            static_cast<unsigned long long>(k_inst), cpu_pos[0], cpu_pos[1], cpu_pos[2], cpu_pos[3], la ? "" : "ILEGIBLE", ax, ay, az, ar,
					            la && std::memcmp(cpu_pos, &av[12], 16) == 0 ? "igual" : "DISTINTA", dist, tam, nl, F(av[4]), F(av[5]), F(av[6]), F(av[7]),
					            F(av[8]), F(av[9]), av[0]);
				}
			}
			if (mo == 4) { // (paso 3j) camara del LOD de su registro: al enviar (CPU) y al traducir (GPU)
				CamLod c {};
				bool   hay = false;
				{
					std::lock_guard lock(g_cam_m);
					if (const auto it = g_cam.find(r->reg); it != g_cam.end()) c = it->second, hay = true;
				}
				if (hay)
					std::printf("[cull-nativo]   camara del LOD (registro 0x%llx): envio %.6g %.6g %.6g esc %.6g forz %.6g lod %d | traduccion %.6g %.6g "
					            "%.6g esc %.6g forz %.6g lod %d | %s, movida hace %.0f ms\n",
					            static_cast<unsigned long long>(r->reg), c.envio[0], c.envio[1], c.envio[2], c.envio[3], c.envio[4],
					            static_cast<int>(U(c.envio[5])), c.render[0], c.render[1], c.render[2], c.render[3], c.render[4],
					            static_cast<int>(U(c.render[5])), std::memcmp(c.envio, c.render, sizeof(c.envio)) != 0 ? "DISTINTAS" : "iguales",
					            c.t_cambio != 0 ? (AhoraNs() - c.t_cambio) / 1e6 : -1.0);
				else std::printf("[cull-nativo]   camara del LOD (registro 0x%llx): sin datos\n", static_cast<unsigned long long>(r->reg));
			}
			if (!r->trozos.empty() && uint64_t {i} * r->sw + 16u <= r->trozos.size()) {
				const uint32_t* c = r->trozos.data() + uint64_t {i} * r->sw;
				std::printf("[cull-nativo]   caja %.6g %.6g %.6g %.6g | %.6g %.6g %.6g %.6g | %.6g %.6g %.6g %.6g; inst %u lod %u m56 0x%x m60 0x%x\n",
				            F(c[0]), F(c[1]), F(c[2]), F(c[3]), F(c[4]), F(c[5]), F(c[6]), F(c[7]), F(c[8]), F(c[9]), F(c[10]), F(c[11]),
				            c[12], c[13], c[14], c[15]);
			}
		}
		igual += std::popcount(~(gpu ^ cpu));
		vg += std::popcount(gpu);
		vc += std::popcount(cpu);
	}
	// (v10) Con FALTAN: los bits de la GPU, son los que la CPU calculo para OTRO dispatch (la GPU corrio con las entradas o
	// la salida de otro objeto)? Y el resumen del dispatch (una vez por resultado).
	if (falta != 0 && g_volcados.load(std::memory_order_relaxed) <= kVolcados && !r->resumido.exchange(true)) {
		uint64_t otro = 0, otro_cb = 0;
		int      otro_k = -1;
		bool     igual_anterior = false;
		{
			std::lock_guard lock(g_e.m);
			if (const auto it = g_e.anterior.find(at); it != g_e.anterior.end() && it->second->bits[k].size() >= n)
				igual_anterior = std::memcmp(it->second->bits[k].data(), g.data(), n * 4u) == 0;
			for (const auto& [dir, par]: g_e.por_dir) {
				const auto& r2 = par.first;
				if (r2 == r || r2->palabras != r->palabras || r2->bits[par.second].size() < n) continue;
				if (std::memcmp(r2->bits[par.second].data(), g.data(), n * 4u) == 0) {
					otro    = r2->seq;
					otro_cb = r2->cb_at;
					otro_k  = par.second;
					break;
				}
			}
		}
		std::printf("[cull-nativo] dispatch %llu (%s, salida %d, %u trozos, CB 0x%llx): FALTAN %llu, visibles GPU %llu CPU %llu | bits de la GPU = "
		            "%s",
		            static_cast<unsigned long long>(r->seq), r->completo ? "completo" : "superconjunto", k, r->palabras * 32u,
		            static_cast<unsigned long long>(r->cb_at), static_cast<unsigned long long>(falta), static_cast<unsigned long long>(vg),
		            static_cast<unsigned long long>(vc), otro != 0 ? "los de la CPU para OTRO dispatch " : "ningun otro calculo de la CPU");
		if (otro != 0) std::printf("%llu (salida %d, CB 0x%llx)", static_cast<unsigned long long>(otro), otro_k, static_cast<unsigned long long>(otro_cb));
		std::printf(" | = el calculo anterior en esta direccion (entradas viejas en la GPU): %s\n", igual_anterior ? "SI" : "no");
	}
	// (paso 3r) Tambien con el superconjunto (sin el LOD de la CPU): la fraccion que quita la HiZ de la GPU entre lo que la
	// CPU deja pasar. Si no, un objeto cuyo LOD la CPU no puede leer en la muestra nunca se mide y todos sus DCB van a la GPU.
	if (k == 0 && !r->cascada) NotaHizObjeto(r->trozos_base, s_hiz, vc); // (paso 2g)
	if (r->cascada) {
		g_casc_cmp.fetch_add(1, std::memory_order_relaxed);
		g_casc_faltan.fetch_add(falta, std::memory_order_relaxed);
	}
	g_c.iguales.fetch_add(igual, std::memory_order_relaxed);
	g_c.sobran_hiz.fetch_add(s_hiz, std::memory_order_relaxed);
	g_c.sobran_otros.fetch_add(s_otro, std::memory_order_relaxed);
	g_c.faltan.fetch_add(falta, std::memory_order_relaxed);
	g_c.vis_gpu.fetch_add(vg, std::memory_order_relaxed);
	g_c.vis_cpu.fetch_add(vc, std::memory_order_relaxed);
	g_c.por_salida_faltan[k].fetch_add(falta, std::memory_order_relaxed);
	g_c.por_salida_sobran[k].fetch_add(s_hiz + s_otro, std::memory_order_relaxed);
}

// Cada 5 s (hilo del juego). `frames` = contador de fotogramas del que llama (o 0).
inline void Informe(uint64_t frames) {
	if (!Verificar()) return;
	const int64_t now  = AhoraNs();
	int64_t       last = g_c.ultimo.load(std::memory_order_relaxed);
	if (last == 0) {
		g_c.ultimo.compare_exchange_strong(last, now, std::memory_order_relaxed);
		g_c.frames0.store(frames, std::memory_order_relaxed);
		return;
	}
	if (now - last < 5'000'000'000ll || !g_c.ultimo.compare_exchange_strong(last, now, std::memory_order_relaxed)) return;
	const uint64_t f0 = g_c.frames0.exchange(frames, std::memory_order_relaxed);
	g_volcados.store(0, std::memory_order_relaxed); // (v10) otra tanda de volcados en la ventana siguiente
	{ // (12-08 cull-rapido) lo que cuesta el cull nativo en el hilo de render, por fotograma
		const double   fr = frames > f0 ? static_cast<double>(frames - f0) : 0.0;
		const uint64_t rn = g_render_total_ns.exchange(0, std::memory_order_relaxed), rc = g_render_total_n.exchange(0, std::memory_order_relaxed),
		               rm = g_render_total_max.exchange(0, std::memory_order_relaxed);
		std::printf("[cull-nativo-render] 5 s, %.0f fot: coste del cull nativo en el hilo de render %.3f ms/fot (%llu ganchos, %.2f us cada uno, "
		            "el mayor %.3f ms) | HiZ a la CPU %s | grupo de hilos %u\n",
		            fr, fr > 0 ? static_cast<double>(rn) / 1e6 / fr : 0.0, static_cast<unsigned long long>(rc),
		            rc ? static_cast<double>(rn) / 1e3 / static_cast<double>(rc) : 0.0, static_cast<double>(rm) / 1e6,
		            HizActiva() ? "ENCENDIDA" : "apagada", g_nat.n_hilos);
		std::fflush(stdout);
	}
	InformeAb(frames > f0 ? static_cast<double>(frames - f0) : 0.0); // (paso 2)
	const double   fot = frames > f0 ? static_cast<double>(frames - f0) : 0.0;
	auto           x   = [](std::atomic<uint64_t>& a) { return a.exchange(0, std::memory_order_relaxed); };
	const uint64_t calc = x(g_c.calc), ns = x(g_c.ns), trozos = x(g_c.trozos);
	uint64_t       rech[RN];
	for (int i = 0; i < RN; ++i) rech[i] = x(g_c.rech[i]);
	const uint64_t cmp = x(g_c.cmp), sin = x(g_c.sin_entrada), ile = x(g_c.ilegible), ig = x(g_c.iguales), sh = x(g_c.sobran_hiz),
	               so = x(g_c.sobran_otros), fa = x(g_c.faltan), vg = x(g_c.vis_gpu), vc = x(g_c.vis_cpu), hg = x(g_c.hiz_gpu);
	uint64_t dir[RN];
	for (int i = 0; i < RN; ++i) dir[i] = g_directas[i].exchange(0, std::memory_order_relaxed);
	uint64_t pf[4], ps[4];
	for (int k = 0; k < 4; ++k) pf[k] = x(g_c.por_salida_faltan[k]), ps[k] = x(g_c.por_salida_sobran[k]);
	std::printf("[cull-nativo] 5 s%s%.0f fot: CPU (hilo aparte, muestra) calcula %llu dispatches (%.1f/fot, %llu trozos), %.3f ms/fot (%.1f us/dispatch) | "
	            "rechazados: forma %llu, tabla %llu, CB %llu, trozos %llu, LOD %llu, instancias %llu, salidas %llu (= escritos por la GPU) | "
	            "HiZ 0x%llx escrita por la GPU en %llu | comparados %llu (sin entrada %llu, ilegibles %llu): bits iguales %llu, "
	            "SOBRAN con HiZ %llu, sobran sin HiZ %llu (los quitan LOD/instancias/HiZ de la GPU), FALTAN %llu (debe ser 0) | visibles GPU %llu CPU %llu (+%.1f%%) | por salida faltan "
	            "%llu/%llu/%llu/%llu sobran %llu/%llu/%llu/%llu | entradas marcadas GPU leidas directas: tabla %llu, trozos %llu, LOD %llu, "
	            "instancias %llu (CB siempre directo: solo lo escribe la CPU)\n",
	            fot > 0 ? ", " : "", fot, static_cast<unsigned long long>(calc), fot > 0 ? calc / fot : 0.0,
	            static_cast<unsigned long long>(trozos), fot > 0 ? ns / 1e6 / fot : 0.0, calc ? ns / 1e3 / calc : 0.0,
	            static_cast<unsigned long long>(rech[RForma]), static_cast<unsigned long long>(rech[RTabla]),
	            static_cast<unsigned long long>(rech[RCb]), static_cast<unsigned long long>(rech[RTrozos]),
	            static_cast<unsigned long long>(rech[RLod]), static_cast<unsigned long long>(rech[RInst]),
	            static_cast<unsigned long long>(rech[RSalidas]), static_cast<unsigned long long>(g_c.hiz_base.load()),
	            static_cast<unsigned long long>(hg), static_cast<unsigned long long>(cmp), static_cast<unsigned long long>(sin),
	            static_cast<unsigned long long>(ile), static_cast<unsigned long long>(ig), static_cast<unsigned long long>(sh),
	            static_cast<unsigned long long>(so), static_cast<unsigned long long>(fa), static_cast<unsigned long long>(vg),
	            static_cast<unsigned long long>(vc), vg ? 100.0 * (static_cast<double>(vc) - static_cast<double>(vg)) / vg : 0.0,
	            static_cast<unsigned long long>(pf[0]), static_cast<unsigned long long>(pf[1]), static_cast<unsigned long long>(pf[2]),
	            static_cast<unsigned long long>(pf[3]), static_cast<unsigned long long>(ps[0]), static_cast<unsigned long long>(ps[1]),
	            static_cast<unsigned long long>(ps[2]), static_cast<unsigned long long>(ps[3]),
	            static_cast<unsigned long long>(dir[RTabla]), static_cast<unsigned long long>(dir[RTrozos]),
	            static_cast<unsigned long long>(dir[RLod]), static_cast<unsigned long long>(dir[RInst]));
	std::string mot;
	for (int i = 0; i < MN; ++i)
		if (const uint64_t v = g_motivo[i].exchange(0, std::memory_order_relaxed); v != 0) {
			char b[64];
			std::snprintf(b, sizeof(b), "%s%s %llu", mot.empty() ? "" : ", ", kMotivo[i], static_cast<unsigned long long>(v));
			mot += b;
		}
	const uint64_t rn = g_render_ns.exchange(0, std::memory_order_relaxed), cl = g_cola_llena.exchange(0, std::memory_order_relaxed),
	               nc = g_c.no_comparables.exchange(0, std::memory_order_relaxed), ob = g_c.obsoletos.exchange(0, std::memory_order_relaxed);
	{
		const uint64_t ld = g_lod_disp.exchange(0, std::memory_order_relaxed), li = g_lod_inst.exchange(0, std::memory_order_relaxed),
		               lns = g_lod_ns.exchange(0, std::memory_order_relaxed), lr = g_lod_rech.exchange(0, std::memory_order_relaxed),
		               cc = g_cull_completo.exchange(0, std::memory_order_relaxed), ct = g_cull_tibio.exchange(0, std::memory_order_relaxed),
		               cs = g_cull_super.exchange(0, std::memory_order_relaxed);
		const uint64_t ff = g_faltan_frontera.exchange(0, std::memory_order_relaxed), fre = g_faltan_reales.exchange(0, std::memory_order_relaxed);
		{
			const uint64_t cc = g_casc_calc.exchange(0), cr = g_casc_rech.exchange(0), cn = g_casc_ns.exchange(0), cf = g_casc_faltan.exchange(0),
			               cm = g_casc_cmp.exchange(0), c8 = g_casc_s8_cpu.exchange(0), g8 = g_casc_s8_gpu.exchange(0);
			std::printf("[cull-nativo] cascadas (CS 8a7314e3c98ff22e, 0xa20750; muestra, hilo aparte): calculadas %llu, %.1f us cada una, "
			            "rechazadas %llu | bufer del u16 +6: de la CPU %llu, de la GPU (estado del LOD) %llu | comparadas %llu salidas, FALTAN %llu\n",
			            static_cast<unsigned long long>(cc), cc ? cn / 1e3 / cc : 0.0, static_cast<unsigned long long>(cr),
			            static_cast<unsigned long long>(c8), static_cast<unsigned long long>(g8), static_cast<unsigned long long>(cm),
			            static_cast<unsigned long long>(cf));
		}
		const uint64_t lo = g_lod_otros.exchange(0, std::memory_order_relaxed), tg = g_tro_gpu.exchange(0, std::memory_order_relaxed),
		               tgr = g_tro_grande.exchange(0, std::memory_order_relaxed);
		std::printf("[cull-nativo] LOD nativo (CS 62e514c79526925a, hilo aparte): %llu dispatches (%.1f/fot, %llu instancias), %.3f ms/fot, "
		            "rechazados %llu, traducidos por la especulacion (perdidos) %llu, de variantes sin replica %llu | trozos escritos por la GPU (no calculados) %llu, de mas de 1 MiB %llu (leidos en el hilo %llu, vigilados %llu) | "
		            "cull: completos con el LOD nativo %llu, superconjunto %llu (de ellos tibios %llu) | FALTAN de culls completos: por frontera de "
		            "precision %llu (la GPU anfitriona usa rsq/rcp/fma aproximados: no se puede igualar al bit), REALES %llu\n",
		            static_cast<unsigned long long>(ld), fot > 0 ? ld / fot : 0.0, static_cast<unsigned long long>(li),
		            fot > 0 ? lns / 1e6 / fot : 0.0, static_cast<unsigned long long>(lr),
		            static_cast<unsigned long long>(g_lod_spec.exchange(0, std::memory_order_relaxed)), static_cast<unsigned long long>(lo),
		            static_cast<unsigned long long>(tg), static_cast<unsigned long long>(tgr),
		            static_cast<unsigned long long>(g_tro_grande_leidos.exchange(0)), static_cast<unsigned long long>(g_tro_grande_gpu.exchange(0)),
		            static_cast<unsigned long long>(cc),
		            static_cast<unsigned long long>(cs), static_cast<unsigned long long>(ct), static_cast<unsigned long long>(ff),
		            static_cast<unsigned long long>(fre));
	}
	std::printf("[cull-nativo] motivos de rechazo: %s | V# del CB: stride %u, registros %u | muestra 1 de %u; hilo de render %.3f ms/fot "
	            "(solo copias); cola llena %llu; salidas 1-3 no comparables %llu (dependen del LOD de la GPU, CS 62e514c79526925a); obsoletos %llu (CB ya reescrito: no comparados)\n",
	            mot.empty() ? "ninguno" : mot.c_str(), g_cb_stride.load(std::memory_order_relaxed), g_cb_regs.load(std::memory_order_relaxed),
	            Cada(), fot > 0 ? rn / 1e6 / fot : 0.0, static_cast<unsigned long long>(cl), static_cast<unsigned long long>(nc),
	            static_cast<unsigned long long>(ob));
	std::printf("[cull-nativo] procedencia (paso 3x): FALTAN descartadas por bits ajenos: ultima traduccion de otra tabla %llu, sin traduccion %llu, "
	            "trozo imposible (mascara/modo/rango) %llu, iguales a otro calculo %llu\n",
	            static_cast<unsigned long long>(g_prov_otra.load(std::memory_order_relaxed)), static_cast<unsigned long long>(g_prov_sin.load(std::memory_order_relaxed)),
	            static_cast<unsigned long long>(g_prov_imposible.load(std::memory_order_relaxed)),
	            static_cast<unsigned long long>(g_prov_copia.load(std::memory_order_relaxed)));
	if (HizCpuActivo() || g_hiz_cpu_off.load(std::memory_order_relaxed)) { // (hiz-cpu)
		const uint64_t hp = g_hiz_cpu_probados.exchange(0, std::memory_order_relaxed), hq = g_hiz_cpu_quitados.exchange(0, std::memory_order_relaxed);
		std::printf("[cull-hiz-cpu] %s | HiZ en la CPU %s | trozos probados %llu, quitados %llu (%.1f %%) | FALTAN por la HiZ de la CPU %llu (debe ser 0)\n",
		            g_hiz_cpu_off.load(std::memory_order_relaxed) ? "APAGADA (hubo una FALTA)" : "encendida",
		            CullHiz_Obtener() != nullptr ? "disponible" : "NO disponible (sin copia: todo como antes)", static_cast<unsigned long long>(hp),
		            static_cast<unsigned long long>(hq), hp ? 100.0 * static_cast<double>(hq) / static_cast<double>(hp) : 0.0,
		            static_cast<unsigned long long>(g_hiz_cpu_faltan.load(std::memory_order_relaxed)));
		std::printf("[cull-hiz-cpu] dispatches sin quitar nada: sin matriz del objeto en el fotograma de la copia %llu, copia de mas de %u "
		            "fotogramas (o historial corto) %llu, otra HiZ / copia sin hora %llu | margen %.0f %%\n",
		            static_cast<unsigned long long>(g_hz_sin_mat.exchange(0)), HizCpuFotos(),
		            static_cast<unsigned long long>(g_hz_vieja.exchange(0)), static_cast<unsigned long long>(g_hz_otra.exchange(0)),
		            100.0 * HizCpuMargen());
		{
			uint64_t e[8];
			for (int q = 0; q < 8; ++q) e[q] = g_hz_edad[q].exchange(0);
			const uint64_t en = g_hz_edad_n.exchange(0), ems = g_hz_edad_ms.exchange(0);
			std::printf("[cull-hiz-cpu] edad de la copia (fotogramas del objeto, del envio de la copia al del calculo): 0:%llu 1:%llu 2:%llu 3:%llu "
			            "4:%llu 5:%llu 6:%llu 7+:%llu | media %.1f ms | se aceptan <= %u\n",
			            (unsigned long long)e[0], (unsigned long long)e[1], (unsigned long long)e[2], (unsigned long long)e[3],
			            (unsigned long long)e[4], (unsigned long long)e[5], (unsigned long long)e[6], (unsigned long long)e[7],
			            en ? static_cast<double>(ems) / 1e3 / static_cast<double>(en) : 0.0, HizCpuFotos());
		}
	}
	std::fflush(stdout);
}

// (12-08 recarga) Cambio de mundo / recarga de partida (cp11_gameLoad del Boss Rush, la recarga de muerte, viajes): todo lo
// aprendido del cull nativo apunta a objetos, tablas, registros y bufferes del mundo anterior (direcciones del juego que
// la carga libera y reutiliza). Se vacia TODO y el modo nativo queda en la GPU 3 s (el vigia: los culls van por la ruta
// normal) para volver a calentar con el mundo nuevo. Lo llama el hilo que pide la carga (agc.cpp: CullNativoReiniciarMundo).
inline void ReiniciarMundo(const char* por) {
	// (12-08 cull7) Sin los 3 s en la GPU: con el estado vacio cada objeto es FRIO y va a la GPU por objeto (NFrio) hasta
	// kCaliente LOD; lo demas sigue nativo desde el primer fotograma del mapa nuevo.
	size_t n_est = 0, n_bl = 0;
	{
		std::unique_lock lock(g_estado_sm);
		n_est = g_est.size(), n_bl = g_bloques.size();
		g_mapa_epoca.fetch_add(1, std::memory_order_relaxed); // (cull16)
		g_est.clear();
		g_est.shrink_to_fit(); // (memoria de verdad devuelta: hasta 2 M de entradas)
		g_bloques.clear();
		g_reg_de_par.clear();
		g_por_reg.Vaciar();
		g_por_par.Vaciar();
	}
	{ std::lock_guard l(g_e.m); g_e.por_dir.clear(); g_e.anterior.clear(); }
	{ std::lock_guard l(g_trad_m); g_trad.clear(); }
	{ std::lock_guard l(g_mat_m); g_mat.clear(); }
	{ std::lock_guard l(g_hash_m); g_hash.clear(); }
	{ std::lock_guard l(g_cam_m); g_cam.clear(); }
	{ std::lock_guard l(g_hiz_m); g_hiz.clear(); g_hiz_muestra.clear(); }
	{ std::lock_guard l(g_escritos_m); g_escritos.clear(); g_esc_ns.clear(); }
	{ std::lock_guard l(g_salgpu_m); g_salgpu.clear(); }
	{ std::lock_guard l(g_esclod_m); g_esclod.clear(); }
	{ std::lock_guard l(g_recl_m); g_recl.clear(); }
	{ std::lock_guard l(g_lodf_m); g_lodf.clear(); g_lodf_n.store(0, std::memory_order_relaxed); }
	{ std::lock_guard l(g_hizc.m); g_hizc.actual.store(nullptr, std::memory_order_release); } // (la HiZ del mundo anterior)
	size_t n_cola = 0;
	{
		// (12-10 CUELGUE tras el Boss Rush) Los LOD de esta cola ya contaban en g_lod_enviados: borrarlos sin sumarlos a
		// g_lod_hechos dejaba hechos < enviados PARA SIEMPRE -> cada cull nativo esperaba 20 ms al LOD (HacerNativo), el
		// ayudante no ayudaba nunca y cada etiqueta del render llegaba a su tope de 100 ms: el juego casi parado tras la
		// primera carga de mundo. Ahora cuentan como hechos (su estado se vacia igual aqui abajo).
		std::lock_guard l(g_cola.m);
		n_cola = g_cola.q.size();
		uint64_t lods = 0;
		for (const auto& i: g_cola.q) lods += i.lod ? 1 : 0;
		g_cola.q.clear();
		if (lods != 0) g_lod_hechos.fetch_add(lods, std::memory_order_release);
	} // (muestras aun sin calcular: del mundo viejo)
	const uint64_t k = g_reinicios.fetch_add(1, std::memory_order_relaxed) + 1;
	g_carga_ns.store(AhoraNs(), std::memory_order_relaxed); // (cull12)
	std::printf("[cull-nativo] REINICIO por cambio de mundo (%s, n.o %llu): vaciado estado del LOD (%zu instancias, %zu objetos), "
	            "mapas de salidas/traducciones/HiZ/camara/escritos, cola de la muestra (%zu); cada objeto vuelve a nativo al calentar\n",
	            por != nullptr ? por : "?", static_cast<unsigned long long>(k), n_est, n_bl, n_cola);
	std::fflush(stdout);
}

} // namespace CullNativo
