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
#include <algorithm>
#include <atomic>
#include <chrono>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <x86intrin.h>

#include "graphics/guest_gpu/pm4.h"
#include "local/ab-interruptores.h"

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

[[gnu::noinline]] inline int ReadMode() {
	const char* v    = std::getenv("KYTY_RENDER_NATIVO");
	const char* ab   = std::getenv("KYTY_CONVAR_AB");
	const char* list = std::getenv("KYTY_RENDER_NATIVO_PASES");
	int         m    = (v != nullptr && v[0] == '1') ? 1 : 0;
	g_ab             = ab != nullptr && std::strstr(ab, "KYTY_RENDER_NATIVO_AB") != nullptr;
	if (m == 0 && g_ab) m = 1;
	if (m != 0) {
		const char* src = (list != nullptr && list[0] != '\0') ? list : "RenderShadowCascade";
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
	CCiclos,      // ciclos TSC de la captura
	CVerificados, // draws del pase comparados en el hilo de render
	CIguales,     // ... con todos los campos puestos iguales
	CDistintos,   // ... con alguno distinto
	CPerdidos,    // draws del pase cuyo registro no estaba (o era de otro fotograma)
	CTanda,       // draws dentro de una tanda del hilo de render sin estado comparable
	Counts
};
inline std::atomic<uint64_t> g_c[MaxPasses][Counts] {};
inline std::atomic<uint64_t> g_diff[MaxPasses][Fields] {};
inline std::atomic<uint64_t> g_herencia[MaxPasses][Fields] {};
inline std::atomic<uint64_t> g_unknown_op[256] {};
inline void Add(uint32_t pass, Count c, uint64_t n = 1) {
	if (pass < MaxPasses) g_c[pass][c].fetch_add(n, std::memory_order_relaxed);
}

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
	void     Reset() {
        std::memset(sh_set, 0, sizeof(sh_set));
        std::memset(cx_set, 0, sizeof(cx_set));
        idx = args = dargs = 0;
        idx_set = args_set = dargs_set = false;
	}
	void SetSh(uint32_t r, uint32_t v) {
		if (r >= P::SH_NUM) return;
		sh[r] = v;
		sh_set[r >> 6u] |= 1ull << (r & 63u);
	}
	void SetCx(uint32_t r, uint32_t v) {
		if (r >= P::CX_NUM) return;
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
	Shadow                   s;
};
// Una captura abierta mas de ~0,3 s (1e9 ciclos TSC) no se cerro con su ambito (DCB enviada sin el, otra cosa): se
// suelta sin mas (sus draws ya escritos quedan en la tabla; los que faltan salen como perdidos).
constexpr uint64_t StaleTsc = 1000000000ull;
constexpr uint32_t        MaxCaps = 64;
inline Cap                g_caps[MaxCaps];
inline std::atomic<int>   g_open {0};
inline std::atomic_flag   g_caps_lock = ATOMIC_FLAG_INIT;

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
	r.set = set;
	std::atomic_thread_fence(std::memory_order_release);
	r.key.store(reinterpret_cast<uint64_t>(packet), std::memory_order_relaxed);
	r.gen.store((g0 | 1u) + 1u, std::memory_order_release);
	Add(c.pass, CDraws);
}

// Un bloque de registros (offset, valor) de la memoria del juego (SET_*_REG_INDIRECT).
template <class F>
inline bool Pairs(const uint32_t* p, F&& set) {
	const uint64_t addr = (uint64_t {p[1]} & 0xfffffffcu) | (uint64_t {p[2]} << 32u);
	const uint32_t num  = p[4] & 0x3fffu;
	if (num == 0) return true;
	if (addr == 0 || addr < 0x10000) return false;
	const auto* pairs = reinterpret_cast<const uint32_t*>(addr);
	for (uint32_t i = 0; i < num; ++i) {
		const uint32_t raw = pairs[2u * i];
		if (raw == 0xffffffffu) continue;
		set(raw & ~0x70000000u, pairs[2u * i + 1u]);
	}
	return true;
}

// (F6, native/rn/rn-compute.h, incluido al final) un dispatch del pase a la lista nativa.
inline void EmitDispatch(Cap& c, const uint32_t* packet, uint32_t len);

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
			Add(c.pass, CRotos);
			return;
		}
		const uint32_t len = ((h >> 16u) & 0x3fffu) + 2u;
		if (len > static_cast<uint64_t>(e - b)) {
			Add(c.pass, CRotos);
			return;
		}
		const uint32_t op = (h >> 8u) & 0xffu;
		switch (op) {
			case P::IT_NOP: {
				const uint32_t r = (h >> 2u) & (P::R_NUM - 1u);
				if (r != P::R_ZERO) Add(c.pass, CPasos); // (RELEASE_MEM / ACQUIRE_MEM / ... del Agc: pasos)
				break;
			}
			case P::IT_SET_SH_REG:
				if (len >= 3u)
					for (uint32_t i = 0; i < len - 2u; ++i) s.SetSh((b[1] & ~0x70000000u) + i, b[2u + i]);
				break;
			case P::IT_SET_CONTEXT_REG:
				if (len >= 3u)
					for (uint32_t i = 0; i < len - 2u; ++i) s.SetCx((b[1] & ~0x70000000u) + i, b[2u + i]);
				break;
			case P::IT_SET_SH_REG_INDIRECT:
				if (len != 5u || !Pairs(b, [&](uint32_t r, uint32_t v) { s.SetSh(r, v); })) Add(c.pass, CDesconocidos);
				break;
			case P::IT_SET_CONTEXT_REG_INDIRECT:
				if (len != 5u || !Pairs(b, [&](uint32_t r, uint32_t v) { s.SetCx(r, v); })) Add(c.pass, CDesconocidos);
				break;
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
			case P::IT_SET_UCONFIG_REG:
			case P::IT_SET_UCONFIG_REG_INDEX:
			case P::IT_SET_UCONFIG_REG_INDIRECT:
			case P::IT_INDEX_TYPE:
			case P::IT_INDEX_BUFFER_SIZE:
			case P::IT_NUM_INSTANCES: break;
			case P::IT_DISPATCH_DIRECT:
			case P::IT_DISPATCH_INDIRECT:
				Add(c.pass, CDispatches);
				EmitDispatch(c, b, len); // (F6: a la lista, VERIFICAR en el hilo de render)
				break;
			default:
				if (IsDrawOp(op)) {
					Emit(c, b, len);
				} else {
					Add(c.pass, CDesconocidos);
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
		Close(c);
		return;
	}
	if (ptr != before) { // (la DCB crecio: otro bloque; el trozo anterior se lee en el draw siguiente)
		if (c->scan != nullptr && before > c->scan) {
			if (c->nranges < MaxRanges) {
				c->ranges[c->nranges][0] = c->scan;
				c->ranges[c->nranges][1] = before;
				++c->nranges;
				Add(c->pass, CTrozos);
			} else {
				Add(c->pass, CTrozosPerdidos);
			}
		}
		c->scan = ptr;
	}
	if (draw) ScanTo(*c, ptr);
}
// AgcCbReleaseMem (ya escrito en `cmd`, 8 palabras): ambitos del perfilador.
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
	c->s.Reset();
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
		std::printf("[render-nativo] %s: distintos por campo (acumulado):", g_pass_name[p]);
		for (uint32_t f = 0; f < Fields; ++f)
			std::printf(" %s=%llu", FieldNames[f], static_cast<unsigned long long>(g_diff[p][f].load(std::memory_order_relaxed)));
		std::printf(" | heredados (no puestos en su DCB, acumulado):");
		for (uint32_t f = 0; f < Fields; ++f)
			std::printf(" %s=%llu", FieldNames[f], static_cast<unsigned long long>(g_herencia[p][f].load(std::memory_order_relaxed)));
		std::printf("\n");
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
	const uint32_t ex = g_ex_n.load(std::memory_order_relaxed);
	static uint32_t printed = 0;
	for (; printed < ex; ++printed) {
		const auto& e = g_ex[printed];
		std::printf("[render-nativo] DIFERENCIA %s: %s[%u] lista 0x%llx, PM4 0x%llx\n",
		            e.pass < MaxPasses ? g_pass_name[e.pass] : "?", FieldNames[e.field], e.slot,
		            static_cast<unsigned long long>(e.want), static_cast<unsigned long long>(e.got));
	}
	std::fflush(stdout);
}

} // namespace RenderNativo

#include "native/rn/rn-compute.h" // (F6: los dispatches de compute en la lista nativa)
