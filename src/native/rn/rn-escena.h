#pragma once
// (ESCENA NATIVA, 12-08) KYTY_ESCENA_NATIVA=2 (APAGADO por defecto; =1 es el censo de la fase 0, imagen igual; =3 es
// =2 + VERIFICAR 1 de cada KYTY_ESCENA_VERIFICAR_N pases). La escena principal ("GBuffer", RenderGBuffer 0xa05430)
// grabada en Vulkan EN EL HILO DEL JUEGO que la graba (su job de 0xa04ed0), con "recetas" que publica el hilo de render;
// el hilo de render ya no traduce sus draws: ejecuta la lista (un secundario) en el sitio del pase.
//
// Ghidra (projelf_par1, eboot 01.007.000; agentes anteriores, ver rn-depth-gbuffer.h / serie1.h):
//  - 0xa05430 RenderGBuffer: ScopeBegin(0x999220, ctx, 6, "GBuffer") (cadena 0x24b27d3), SetRenderTargets 0x912080 desde
//    params[7]+0xc58..0xca0, SetDepthStencil 0x911ab0(estado+0x298, 0x40), listas 6 y 5 de 0xab57d0 (DrawIndexOffset
//    0x914360 -> 0x1d0b070), VirtualGeo 0xa57af0 x2, XPR 0xab6080(0x2b) (DRAW_INDEX_INDIRECT con argumentos e indices
//    de la GPU; el hilo del juego espera la etiqueta del cull 0x8351b0 y lee sus bits 0xa1f290 ANTES de grabar).
//    TODO el estado se pone DENTRO del ambito => la captura (render-nativo.h) lo ve en su DCB.
//  - 0xa04ed0 RunFunctionAsRenderJob: cada pase un job con su DCB; 0xa18840 SubmitJob envia las DCB en orden.
//  - Por draw, 0x9819d0 copia el puntero de 8 B de la tabla de recursos R al hueco de user data de cada etapa: los
//    V#/T#/S# viven detras de ese puntero (la "traza" de la SRT de abajo los relee desde el puntero nuevo).
//
// QUE HACE (todo apagado sin KYTY_ESCENA_NATIVA>=2):
//  (1) HILO DE RENDER, al traducir un GBuffer (APRENDER): por cada draw, una RECETA = lo que solo el hilo de render sabe:
//      VkPipeline (+ layout, sets), programas y su TRAZA lineal de la SRT (PipelineCache::TraceStage: que palabras lee,
//      desde que puntero de user data, cuales van a que descriptor), los descriptores resueltos (imagen/vista/
//      disposicion, samplers), entrada de vertices, formato y vistas de los RT, estado dinamico, topologia. Clave =
//      clave de ESTADO (la calcula el hilo del juego con los registros en bruto de su DCB: CX/UC/SH no user data
//      puestos en el ambito, opcode) + los valores que la traza lee y no son punteros (un objeto). Tabla sin cerrojo
//      (un escritor: el hilo de render; los viejos se liberan 8 fotogramas despues).
//  (2) HILO DEL JUEGO, al cerrarse el ambito GBuffer: por cada draw, la receta por clave; la traza se vuelve a correr
//      con SU user data (lee la memoria del juego: punteros nuevos, mismas palabras de estructura); buferes (copia de
//      la memoria del juego al anillo de rn-envio para los pequenos de la CPU, o el VkBuffer de la cache), indices,
//      argumentos indirectos (VkBuffer real), descriptores (set propio o push), y lo graba en un secundario de rn-envio.
//      Un draw sin receta o que no se puede = el TRAMO entero vuelve al emulador (y ese fotograma aprende lo que falta).
//      (12-08b) TRAMOS: el GBuffer lleva paquetes entre sus draws que una lista no puede adelantar (el XPR 0xab6080:
//      WAIT_REG_MEM de la etiqueta del cull antes de cada tanda, WRITE_DATA de su etiqueta y EVENT_WRITE detras; log
//      20261208-093731: 14 por ambito, todos los pases "bloqueo"). El pase se CORTA en cada uno (OnCorte): cada tramo es
//      su propia lista y el paquete lo hace el emulador en su sitio entre dos tramos.
//  (3) HILO DE RENDER, al llegar al inicio del tramo (graphicsRun.cpp): ANTES valida lo que la lista da por hecho
//      (estado heredado igual que cuando se aprendieron las recetas, pipelines vivos, buferes sincronizados con su
//      VkBuffer, texturas al dia y en su disposicion, RT con las mismas vistas) y ejecuta la lista; despues recorre el
//      tramo aplicando SOLO los registros (el estado que dejan para lo de detras) y salta los draws. Si algo no vale,
//      la lista se descarta y el tramo se traduce como siempre.
// Linea "[escena-nativa]" cada 5 s: pases, % sustituidos, recetas, motivos de descarte, draws nativos, ms/f del hilo
// del juego (grabar) y del hilo de render (validar + enviar), ms/f de traduccion ahorrados. =3: "[escena-nativa-verif]".
#include <atomic>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <memory>
#include <mutex>
#include <vector>

namespace RenderNativo {
struct Shadow;
}

namespace RnEscena {

// ---- interruptor (rn-escena.cpp) ----
[[nodiscard]] int      Modo();       // 0 apagado (o 1, el censo de la fase 0), 2 sustituir, 3 sustituir + verificar
[[nodiscard]] bool     Activo();     // modo >= 2 y rn-envio listo en hibrido
[[nodiscard]] uint32_t VerificarN(); // =3: 1 de cada N pases se verifica (no se sustituye)

// ---- cuentas ----
enum Cuenta : uint32_t {
	CPases,        // ambitos GBuffer cerrados
	CSustituidos,  // listas ejecutadas en lugar del tramo
	CAprender,     // tramos traducidos (sin lista o lista descartada): el hilo de render publica recetas
	CVerificados,  // =3
	// descartes en el hilo del juego
	CJBloqueo, CJSinGrabador, CJSinLista, CJSinEstructura, CJSinReceta, CJTraza, CJUserData, CJVertices, CJIndices,
	CJBuferes, CJImagenes, CJDescriptores, CJDraw, CJTramo, CJVacio, CJAnillo,
	// descartes en el hilo de render (ANTES)
	CAPrehash, CAPipeline, CABufer, CAImagen, CART, CAArgs, CAAnillo, CAEnviar,
	// publicacion de recetas
	CPRecetas, CPEstructuras, CPYaEstaba, CPSinNota, CPNoValida, CPTraza, CPReemplazos, CPLlena,
	// draws
	CDNativos, CDSaltados,
	// tiempos (ns)
	CNsJuego, CNsAntes, CNsEnviar,
	// fotogramas
	CFot,
	// (12-08b) cortes: ambitos GBuffer, tramos cortados por un paquete que la lista no reproduce (el emulador lo hace en
	// su sitio, entre dos listas), cortes terminales (lo de detras del ambito no es sustituible), draws de los ambitos
	CAmbitos, CCortes, CCortesFin, CDJuego,
	// (12-08c) huecos: un draw que la lista no puede llevar (no valida / indices / buferes / imagenes / descriptores /
	// user data / draw) parte el tramo: el emulador lo traduce en su sitio entre dos listas. Tramos barridos sin llegar.
	CHuecos, CHuecosNoValida, CHuecosCortos, CBarridos,
	// =3 VERIFICAR: draws comparados, iguales, distintos por grupo
	CVDraws, CVIguales, CVP, CVV, CVI, CVA, CVR, CVT, CVS, CVB, CVD, CVPerdidos,
	// (12-08d) huecos por lo que falta (sin estructura / receta / traza: el draw se aprende en un trozo de 1 draw) y por
	// user data heredado; trozos de aprender registrados; tablas rotadas (llenas: se vacian, lo viejo se libera a los 8
	// fotogramas); draws indirectos con los argumentos leidos por la CPU en el emulador (ahora validos: la lista los lee en
	// la GPU como TryGpuIndirectDraw); argumentos que son de una imagen (ANTES)
	CHuecosFalta, CHuecosUd, CTrozosAprender, CPRotaciones, CPIndCpu, CAArgsImagen,
	// (12-08e) ANTES: el tipo de indice heredado (no puesto en el ambito) que la lista dio por hecho no es el del procesador
	CAIndexTipo,
	// (12-08e4) indices / argumentos / buferes del VkBuffer de MALLA-NATIVA (el que ObtainBuffer da al emulador); ambitos
	// que el hilo del juego no graba porque la escena no sustituye nada (freno: 1 de cada 8)
	CJMalla, CJFreno,
	// (12-08e6) VERIFICAR: recetas marcadas malas (algun draw distinto del emulador) y draws suyos que el grabador deja al
	// emulador (hueco: nunca se sustituyen)
	CVMalas, CJMala,
	// (12-08e7) ANTES: palabras de datos del SRT aplanado releidas al ejecutar (como el emulador al traducir); fallos al
	// releer; draws de recetas aun sin una verificacion IGUAL (=3: no se sustituyen hasta tenerla); recetas verificadas
	CARelee, CAReleeFallo, CJSinVerificar, CVBuenas,
	// (12-08e9) palabras releidas que CAMBIARON entre el cierre del ambito y ANTES (escritas despues de grabar); T# que
	// son destino de render o generales (hueco sin aprender); ambitos que llegaron al tope de trozos
	CAReleeCambio, CJTexDestino, CJTopeTrozos,
	// (12-08e10) grabacion en el hilo trabajador de la escena: ns, lotes, lotes tirados (cola llena)
	CNsTrabajador, CTrabLotes, CTrabTirados,
	// (12-08e11) descriptores y SRT aplanado evaluados con el plan del emulador en el grabador: draws, fallos de la
	// evaluacion, palabras de descriptor que cambiaron respecto a la reconstruccion por traza (la causa de "sin entrada");
	// "sin receta" por motivo: ninguna receta con esa clave, otra clave en el hueco, otra forma/etapas, otro programa
	CPlanEval, CPlanFallo, CPlanCorrige, CSrNinguna, CSrOtraClave, CSrForma, CSrPrograma,
	// (12-09b) coste: lotes que el trabajador no graba por pasar de su presupuesto por fotograma (se traducen como siempre);
	// trozos de aprender que no ensenaron nada (receta ya estaba, nada publicado: esa posicion pasa a hueco sin aprender);
	// tramos de VERIFICAR (=3) que pasan del presupuesto por fotograma (se traducen por el camino rapido, sin comparar)
	CTrabPresupuesto, CTrozoInutil, CVerifPresupuesto,
	CN
};
inline std::atomic<uint64_t> g_c[CN] {};
// (12-08b) Por que se corta un pase (paquete de la DCB entre sus draws que la lista no reproduce).
enum Motivo : uint32_t {
	MEspera,    // WAIT_REG_MEM(_64): la espera de la etiqueta del cull antes de cada tanda del XPR (0xab6080)
	MEscritura, // WRITE_DATA: la etiqueta del XPR tras su tanda (0x912960 -> 0x1d18830(cb, 0, 0x53, 2, ...))
	MEvento,    // EVENT_WRITE(_EOP/_EOS), RELEASE_MEM / ACQUIRE_MEM reales, PFP_SYNC_ME
	MDma,       // DMA_DATA
	MDispatch,  // DISPATCH_DIRECT / DISPATCH_INDIRECT
	MNopHle,    // (12-08c) R_CONTEXT_STATE / R_DISPATCH_RESET aplicados a la sombra: NI corte NI terminal (solo se cuentan)
	MIndirecto, // SET_*_REG_INDIRECT que la sombra no pudo leer: terminal
	MOtro,      // cualquier otro paquete (y NOP del HLE que no se sigue: flip, PSSR, Pop sin Push): terminal
	MN
};
inline std::atomic<uint64_t> g_mot[MN] {};
inline std::atomic<uint64_t> g_ind[3] {}; // (12-08c) SET_*_REG_INDIRECT sin leer: forma, direccion 0 (sin parchear), lectura
// (12-08c) Por que un draw no puede llevar receta (APRENDER, hilo de render): su clave de estado va a la tabla de "no
// valida" y en adelante el draw es un hueco (lo traduce el emulador) en vez de tumbar el tramo entero.
enum NoValida : uint32_t {
	NvMeshFlip, NvDirecto, NvIndicesCpu, NvVertices, NvForma, NvClear, NvFeedback, NvGdsTablaUniforme, NvBuferEscrito,
	NvImagen, NvImagenRt, NvN
};
inline std::atomic<uint64_t> g_nv[NvN] {};
// (12-08d) Desglose de "forma": no indexado, opcode que la lista no hace, indirecto con varios argumentos (run), y los
// indirectos que el emulador dibujo con los argumentos leidos en la CPU (desde 12-08d validos: no cuentan como forma).
enum Forma : uint32_t { FNoIndexado, FOpcode, FVarios, FIndCpu, FN };
inline std::atomic<uint64_t> g_forma[FN] {};
// (12-08d) CLAVE INESTABLE: al aprender, una estructura conocida cuya clave completa no tiene receta; contra la ultima
// clave de esa estructura, que parte cambio: V# palabra 0..3, T# palabra 0..7, S#, lectura fija / sin descriptor, user
// data (no puntero). Para demostrar en el log que parte de la clave cambia cada fotograma.
enum KDif : uint32_t { KdV0, KdV1, KdV2, KdV3, KdT0, KdT1, KdT2, KdT3, KdT4, KdT5, KdT6, KdT7, KdS, KdFija, KdUd, KdN };
inline std::atomic<uint64_t> g_kdif[KdN] {};
inline std::atomic<uint64_t> g_kdif_casos {0};
// (12-08e) Desglose de "indices" en el grabador: tipo de indice, sin direccion/tamano, bufer de indices (ninguno en la
// pagina / no cubre el rango / desplazamiento sin alinear), bufer de argumentos (ninguno / no cubre), y los que se usan
// con una lectura de vuelta pendiente (antes FindStorageBufferMt los rechazaba: indices / argumentos).
// (12-08e2) "tipo": 8 bits / otro valor (huecos), heredado (no puesto en el ambito: ahora se graba con el de la receta y
// ANTES lo comprueba con el del procesador), heredado con dos valores distintos en un tramo (hueco).
enum IdxWhy : uint32_t {
	IwTipo8, IwTipoOtro, IwTipoHeredado, IwTipoMezcla, IwSinDir, IwIdxSinBufer, IwIdxFuera, IwIdxAlin, IwArgSinBufer, IwArgFuera,
	IwPendIdx, IwPendArg, IwN
};
inline std::atomic<uint64_t> g_idx[IwN] {};
// (12-08e) Desglose de "imagenes": T# que no se resuelve, textura que es RT de la lista, una imagen en dos disposiciones
// (textura / RT), y los que antes tiraban el trozo entero al final y ahora son un hueco en su draw.
// (12-08e2) T# sin resolver por motivo (ResolveTextureMt): no muestreada, sin estado, sin entrada publicada (nunca la
// resolvio el camino normal del hilo de render, o otro T# en su hueco), epoca (registros sobre sus paginas desde
// entonces), la imagen ya no vale, y resuelta pero no utilizable (sin imagen / disposicion / almacenamiento).
enum ImgWhy : uint32_t { ImNoMuestreada, ImSinEstado, ImSinEntrada, ImEpoca, ImImagenMal, ImNoUsable, ImRtLista, ImDosDisp, ImN };
inline std::atomic<uint64_t> g_img[ImN] {};
// (12-08e3) T# / S# de la tabla propia de la escena (la publica APRENDER): encontrados, encontrados pero la imagen ya no
// vale; S# encontrados. Trozos de aprender: traducidos, sin presupuesto este fotograma.
enum EscTex : uint32_t { EtTexHit, EtTexMal, EtSmpHit, EtTexPub, EtSmpPub, EtTrozoHecho, EtTrozoSinPresupuesto, EtTexIdentidad,
                         // (12-09c) ANTES "bufer" por que: ObtainBuffer nulo, otro VkBuffer (grabado de la malla / ahora de la cache
                         // o al reves), mismo VkBuffer y otro desplazamiento, epoca de la cache movida al validar; ns perdidos en ANTES fallidos
                         EtBufNulo, EtBufOtroVkMalla, EtBufOtroVkCache, EtBufOtroOff, EtBufEpoca, EtNsAntesFallo, EtN };
inline std::atomic<uint64_t> g_et[EtN] {};
// (12-08e3) "descriptores": desplazamiento de memoria fuera del shader data, sampler sin resolver, SRT aplanado vacio,
// shader data vacio, Build (pool / disposicion). "buferes": desplazamiento >= 256 tras alinear, lectura de la CPU fallida
// (copia al anillo), bufer > 4 KiB sin registrar, bufer de mas de maxStorageBufferRange.
enum DescWhy : uint32_t {
	DwMemOff, DwSampler, DwFlat, DwSd, DwBuild, DwBufAlin, DwBufLee, DwBufSinReg, DwBufGrande, DwBufDup, DwBufNoCubre, DwN
};
inline std::atomic<uint64_t> g_amb_sin_sust {0}; // (12-08e4) ambitos cerrados desde el ultimo tramo sustituido
// (12-08e5) freno por exito real: cada 256 ambitos, % de tramos registrados que ANTES sustituyo; < 25 % -> el hilo del
// juego graba 1 de cada g_freno_div ambitos (8), si no todos.
inline std::atomic<uint32_t> g_freno_div {1};
inline std::atomic<uint32_t> g_freno_pct {0};
inline std::atomic<uint32_t> g_freno_aprende {2}; // (12-08e6) ventanas de aprendizaje que quedan sin freno
// (12-08e6) "datos" distintos en VERIFICAR, por palabra: SRT aplanado, shader data de user data, de LOD stats, palabra
// de bufer, otra.
enum GdWhy : uint32_t { GdFlat, GdUd, GdLod, GdBufWord, GdOtro, GdN };
inline std::atomic<uint64_t> g_gd[GdN] {};
inline std::atomic<uint64_t> g_dw[DwN] {};
inline void                  Suma(Cuenta c, uint64_t n = 1) { g_c[c].fetch_add(n, std::memory_order_relaxed); }

[[nodiscard]] inline uint64_t Mezcla(uint64_t h, uint64_t v) {
	h ^= v + 0x9E3779B97F4A7C15ull + (h << 6u) + (h >> 2u);
	h *= 0xff51afd7ed558ccdull;
	return h ^ (h >> 33u);
}

// ======================================================================================================================
// Hilo del juego (render-nativo.h, captura del ambito GBuffer)
// ======================================================================================================================
// Un draw del pase, con lo que el hilo del juego sabe de el (registros en bruto de su DCB).
struct DrawJ {
	const uint32_t* paquete = nullptr;
	uint32_t        len = 0, op = 0;
	uint32_t        pk[5] {};      // las palabras del paquete (hasta 5)
	uint64_t        clave = 0;     // clave de ESTADO
	uint32_t        ud_gs[32] {}, ud_ps[32] {};
	uint32_t        ud_gs_set = 0, ud_ps_set = 0;
	uint64_t        idx = 0, args = 0;
	bool            idx_set = false, args_set = false, ninst_set = false, isize_set = false, geoff_set = false;
	int32_t         itype = -1;
	uint32_t        ninst = 1, isize = 0, geoff = 0;
};
// Un pase (una instancia del ambito GBuffer). Del hilo del juego hasta Registrar; despues del hilo de render.
struct Pase {
	const uint32_t*    inicio = nullptr; // primer paquete tras el RELEASE_MEM de apertura
	const uint32_t*    fin    = nullptr; // el RELEASE_MEM de cierre (no incluido)
	uint64_t           seq    = 0;       // identidad (las notas por paquete la llevan)
	bool               verificar = false;
	bool               aprender  = true; // (el grabador fallo por algo que la traduccion ensena: recetas, estructuras...)
	int32_t            hueco     = -1;   // (12-08c) el grabador paro en este draw (hueco): lo de detras es otro tramo
	int32_t            idx_base  = 0;    // (12-08c) indice de draws[0] en las notas (un trozo de un tramo partido)
	bool               hueco_aprender = false; // (12-08d) el hueco es por algo que la traduccion ensena (receta / estructura)
	uint64_t           ambito = 0;       // (12-08d) la instancia del ambito GBuffer (todos sus tramos y trozos)
	std::vector<DrawJ> draws;
	void*              datos = nullptr;  // (el grabador del renderer: lista, comprobaciones, huellas)
	uint64_t           t0 = 0;
};
void OnOpen(uint32_t cap, const uint32_t* inicio);
void OnDraw(uint32_t cap, const RenderNativo::Shadow& s, const uint32_t* packet, uint32_t len);
// `raros`: rotos / trozos (otro bloque) del ambito: nada del ambito es sustituible.
void OnClose(uint32_t cap, const uint32_t* cmd_fin, uint32_t raros);
void OnAbort(uint32_t cap);
// (12-08b) Un paquete [fin, sigue) entre los draws del pase que la lista no reproduce (WAIT_REG_MEM, WRITE_DATA,
// EVENT_WRITE... del XPR): el tramo de delante se cierra en `fin` (se graba al cerrarse el ambito, como siempre) y otro
// empieza en `sigue`; el paquete lo hace el emulador EN SU SITIO entre las dos listas (el orden del juego se mantiene).
// `terminal`: el paquete cambia estado que la sombra no sigue: lo de detras del ambito se traduce como siempre.
void OnCorte(uint32_t cap, const uint32_t* fin, const uint32_t* sigue, Motivo m, bool terminal);

// El grabador (renderer, rnEscena.inc): graba la lista del pase en el hilo del juego. false: el pase vuelve al
// emulador (y aprende). `liberar`: los datos del grabador de un pase (cualquier hilo).
inline std::atomic<void*> g_ex {nullptr};
inline bool (*g_grabar)(void* ex, Pase& p) = nullptr;
inline void (*g_liberar_datos)(void* datos) = nullptr;
void Liberar(Pase* p); // (rn-escena.cpp) devuelve el pase a la reserva

// ======================================================================================================================
// Notas por paquete: el hilo del juego deja la clave de estado (y la huella para =3) de cada draw; el hilo de render la
// lee al traducir ese paquete (APRENDER / VERIFICAR). Seqlock por hueco; `seq` = el pase (no vale una nota de otro).
// ======================================================================================================================
struct Nota {
	std::atomic<uint64_t> paquete {0};
	std::atomic<uint32_t> gen {0};
	uint32_t              w0 = 0, w1 = 0;
	uint64_t              clave = 0, seq = 0;
	int32_t               idx   = -1; // indice del draw en el pase (huella de =3)
};
// (12-08d) 1 << 16 (antes 1 << 14): ~3200 draws del GBuffer por fotograma y el hilo del juego hasta 2 fotogramas por
// delante pisaban notas que el hilo de render aun no habia leido (log 20261208-110402: "sin nota" ~58 por tramo).
constexpr uint32_t NotasN = 1u << 16u;
inline Nota        g_notas[NotasN];
[[nodiscard]] inline uint32_t NotaSlot(const uint32_t* p) {
	return static_cast<uint32_t>(((reinterpret_cast<uint64_t>(p) >> 2u) * 0x9E3779B97F4A7C15ull) >> 48u) & (NotasN - 1u);
}
inline void Anotar(const uint32_t* p, uint32_t len, uint64_t clave, uint64_t seq, int32_t idx) {
	Nota&          n  = g_notas[NotaSlot(p)];
	const uint32_t g0 = n.gen.load(std::memory_order_relaxed);
	n.gen.store(g0 | 1u, std::memory_order_relaxed);
	std::atomic_thread_fence(std::memory_order_release);
	n.w0    = p[0];
	n.w1    = len > 1 ? p[1] : 0;
	n.clave = clave;
	n.seq   = seq;
	n.idx   = idx;
	n.paquete.store(reinterpret_cast<uint64_t>(p), std::memory_order_relaxed);
	n.gen.store((g0 | 1u) + 1u, std::memory_order_release);
}
[[nodiscard]] inline bool LeerNota(const uint32_t* p, uint64_t seq, uint64_t* clave, int32_t* idx) {
	const Nota& n = g_notas[NotaSlot(p)];
	for (int t = 0; t < 3; ++t) {
		const uint32_t g0 = n.gen.load(std::memory_order_acquire);
		if ((g0 & 1u) != 0) continue;
		if (n.paquete.load(std::memory_order_relaxed) != reinterpret_cast<uint64_t>(p)) return false;
		const uint64_t c = n.clave, s = n.seq;
		const int32_t  i = n.idx;
		const uint32_t w0 = n.w0;
		std::atomic_thread_fence(std::memory_order_acquire);
		if (n.gen.load(std::memory_order_relaxed) != g0) continue;
		if (s != seq || w0 != p[0]) return false;
		*clave = c;
		*idx   = i;
		return true;
	}
	return false;
}

// ======================================================================================================================
// Tramos: el pase registrado por su primer paquete; el hilo de render lo toma al llegar ahi.
// ======================================================================================================================
struct Tramo {
	std::atomic<uint64_t> clave {0}; // direccion del primer paquete; 0 libre, 1 ocupado
	Pase*                 pase = nullptr;
	uint32_t              dw = 0, w0 = 0, wfin = 0;
	uint64_t              fot = 0;
};
constexpr uint32_t           TramosN = 4096; // (12-08c: tramos partidos por huecos y cortes; 12-08d: y trozos de aprender)
inline Tramo                 g_tramos[TramosN];
inline std::atomic<uint32_t> g_tramos_n {0};
inline std::atomic<uint64_t> g_fot {0}; // fotograma del hilo de render (NuevoFotograma)
[[nodiscard]] inline uint32_t TramoSlot(uint64_t a) { return static_cast<uint32_t>(((a >> 2u) * 0x9E3779B97F4A7C15ull) >> 52u) & (TramosN - 1u); }
// (hilo del juego) false: no cabe; el pase sigue siendo del que llama.
[[nodiscard]] inline bool Registrar(Pase* p) {
	if (p == nullptr || p->inicio == nullptr || p->fin == nullptr || p->fin <= p->inicio) return false;
	const auto     a  = reinterpret_cast<uint64_t>(p->inicio);
	const uint32_t dw = static_cast<uint32_t>(p->fin - p->inicio);
	for (uint32_t k = 0, i = TramoSlot(a); k < 16; ++k, i = (i + 1) & (TramosN - 1)) {
		uint64_t libre = 0;
		if (!g_tramos[i].clave.compare_exchange_strong(libre, 1, std::memory_order_acquire)) continue;
		Tramo& t = g_tramos[i];
		t.pase   = p;
		t.dw     = dw;
		t.w0     = p->inicio[0];
		t.wfin   = p->inicio[dw - 1];
		t.fot    = g_fot.load(std::memory_order_relaxed);
		g_tramos_n.fetch_add(1, std::memory_order_relaxed);
		t.clave.store(a, std::memory_order_release);
		return true;
	}
	return false;
}
// (hilo de render) El pase del tramo que empieza en `paquete` (con `quedan` palabras en su bloque); nulo: ninguno.
[[nodiscard]] inline Pase* Tomar(const uint32_t* paquete, uint32_t quedan, uint32_t* dw_out) {
	if (g_tramos_n.load(std::memory_order_relaxed) == 0) return nullptr;
	const auto a = reinterpret_cast<uint64_t>(paquete);
	for (uint32_t k = 0, i = TramoSlot(a); k < 16; ++k, i = (i + 1) & (TramosN - 1)) {
		Tramo&   t = g_tramos[i];
		uint64_t c = a;
		if (t.clave.load(std::memory_order_relaxed) != a) continue;
		if (!t.clave.compare_exchange_strong(c, 1, std::memory_order_acquire)) continue;
		Pase*          p    = t.pase;
		const uint32_t dw   = t.dw;
		const bool     vale = dw <= quedan && dw != 0 && paquete[0] == t.w0 && paquete[dw - 1] == t.wfin;
		t.pase              = nullptr;
		g_tramos_n.fetch_sub(1, std::memory_order_relaxed);
		t.clave.store(0, std::memory_order_release);
		if (!vale) {
			Suma(CJTramo);
			Liberar(p);
			return nullptr;
		}
		*dw_out = dw;
		return p;
	}
	return nullptr;
}
// (hilo de render, cada fotograma) Tramos de hace mas de 2 fotogramas que nunca llegaron.
inline void BarrerTramos(uint64_t fot) {
	if (g_tramos_n.load(std::memory_order_relaxed) == 0) return;
	for (auto& t: g_tramos) {
		const uint64_t c = t.clave.load(std::memory_order_acquire);
		if (c <= 1 || t.fot + 2 > fot) continue;
		uint64_t esp = c;
		if (!t.clave.compare_exchange_strong(esp, 1, std::memory_order_acquire)) continue;
		Pase* p = t.pase;
		t.pase  = nullptr;
		g_tramos_n.fetch_sub(1, std::memory_order_relaxed);
		t.clave.store(0, std::memory_order_release);
		Suma(CBarridos); // (su primer paquete nunca llego al hilo de render: saltado por un camino rapido u otro DCB)
		Liberar(p);
	}
}

// ======================================================================================================================
// Tablas sin cerrojo (un escritor: el hilo de render; lectores: cualquier hilo). clave -> objeto inmutable. Reemplazar
// una clave retira el objeto viejo: se libera 8 fotogramas despues (ninguna lista vive tanto: BarrerTramos a los 2).
// ======================================================================================================================
class Tabla {
public:
	explicit Tabla(uint32_t log2) : m_mask((1u << log2) - 1u), m_k(new std::atomic<uint64_t>[1u << log2]),
	                                m_v(new std::atomic<const void*>[1u << log2]) {
		for (uint32_t i = 0; i <= m_mask; ++i) m_k[i].store(0, std::memory_order_relaxed), m_v[i].store(nullptr, std::memory_order_relaxed);
	}
	Tabla(const Tabla&)            = delete;
	Tabla& operator=(const Tabla&) = delete;
	[[nodiscard]] const void* Buscar(uint64_t k) const {
		if (k == 0) return nullptr;
		for (uint32_t i = Hash(k) & m_mask, n = 0; n < 64; i = (i + 1) & m_mask, ++n) {
			const uint64_t c = m_k[i].load(std::memory_order_acquire);
			if (c == k) return m_v[i].load(std::memory_order_acquire);
			if (c == 0) return nullptr;
		}
		return nullptr;
	}
	// (solo el escritor) Pone `v` en `k`; devuelve el anterior (a retirar) o nulo. `lleno`: no cupo.
	const void* Poner(uint64_t k, const void* v, bool* lleno) {
		*lleno = false;
		if (k == 0) return nullptr;
		for (uint32_t i = Hash(k) & m_mask, n = 0; n < 64; i = (i + 1) & m_mask, ++n) {
			const uint64_t c = m_k[i].load(std::memory_order_relaxed);
			if (c == k) return m_v[i].exchange(v, std::memory_order_acq_rel);
			if (c == 0) {
				m_v[i].store(v, std::memory_order_release);
				m_k[i].store(k, std::memory_order_release);
				m_n.fetch_add(1, std::memory_order_relaxed);
				return nullptr;
			}
		}
		*lleno = true;
		return nullptr;
	}
	[[nodiscard]] uint32_t Tamano() const { return m_n.load(std::memory_order_relaxed); }
	[[nodiscard]] uint32_t Capacidad() const { return m_mask + 1u; }
	// (solo el escritor, o cuando ya nadie la lee) cada valor puesto.
	template <typename F>
	void ParaCada(F&& f) const {
		for (uint32_t i = 0; i <= m_mask; ++i)
			if (m_k[i].load(std::memory_order_relaxed) != 0)
				if (const void* v = m_v[i].load(std::memory_order_relaxed); v != nullptr) f(v);
	}

private:
	[[nodiscard]] static uint32_t Hash(uint64_t k) { return static_cast<uint32_t>((k * 0x9E3779B97F4A7C15ull) >> 32u); }
	uint32_t                                m_mask;
	std::unique_ptr<std::atomic<uint64_t>[]>    m_k;
	std::unique_ptr<std::atomic<const void*>[]> m_v;
	std::atomic<uint32_t>                   m_n {0};
};

// Hilo de render: el estado del tramo GBuffer que se esta traduciendo (APRENDER / VERIFICAR): el paquete del draw en
// curso y su pase (ExecutePreparedDraw lo consume).
inline thread_local const uint32_t* t_paquete = nullptr;
inline thread_local Pase*           t_pase    = nullptr;
inline thread_local uint64_t        t_prehash = 0;
// Hilo de render: el tramo en curso. t_saltar: su lista ya se envio (los draws se saltan, los registros se aplican);
// t_pase: se traduce (APRENDER / VERIFICAR). t_fin: el paquete de cierre (el RELEASE_MEM del ambito).
inline thread_local Pase*           t_saltar = nullptr;
inline thread_local const uint32_t* t_fin    = nullptr;
// (renderer) Una vez por fotograma desde el flip del hilo de render (graphicsRun.cpp RnEnvioGlue::Flip).
inline void (*g_fotograma)(void* ex) = nullptr;

// Informe (rn-escena.cpp), cada 5 s desde el hilo de render.
void Informe(uint32_t recetas, uint32_t estructuras);

} // namespace RnEscena
