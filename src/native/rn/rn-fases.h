#pragma once
// (RENDER-NATIVO F6e, 12-03) Fases del coste por dispatch en el hilo de render (solo medida, con KYTY_RENDER_NATIVO: lo
// enciende rn-compute.h al verificar un dispatch de un pase capturado; apagado = una carga de un bool global por marca).
// Para saber, en ParticleUpdate (~1,0 ms/fot, 1,50 us/dispatch) y UpdateSkinningGPUData (1,40 us/dispatch), que parte de
// cada dispatch se lleva el tiempo antes de quitar nada del prologo (log 20261203-103501-793):
//   Manejador  handler() -> CommandProcessor::DispatchDirect (CpOpDispatchDirect / Indirect, argumentos)
//   Cp         CommandProcessor::DispatchDirect hasta la llamada al ejecutor (CheckBuffer, OnFrame, censos)
//   Prologo    RenderExecutor::DispatchDirect hasta TableDispatch (PopPendingOperations, censos, cerrojo, Envio1,
//              Juego3, SkipShader, validez del shader)
//   TablaCab   TableDispatch: catalogo, busqueda del par, comprobaciones, programa/pipeline
//   Evaluar    TableEvaluate + TableGather (las tablas SRT de la memoria del juego)
//   Set        TableSet (el descriptor set)
//   (F6f: "bufs" partido, log 20261203-105934-167: 0,78 us en ParticleUpdate, 0,98 en skinning)
//   Bda        TablePrepareBda + TableWatchBegin (plan de lecturas por puntero y su sincronia de region)
//   BloqPrep   TableBlocks antes del primer V# (TableGather si hace falta, epocas)
//   BloqEscrito  V# que el shader escribe (memo de escritos / trad1 / ObtainBuffer)
//   BloqLeido    V# de solo lectura ya resuelto (comprobaciones de epoca, reprueba)
//   BloqResolver V# de solo lectura resuelto de nuevo (copia al anillo de subida / busqueda en la cache)
//   Args       argumentos indirectos (EnsureBufferContents + FindBuffer) y la comprobacion de registro
//   Emitir     barreras, push constants, bindPipeline, vkCmdDispatch
//   Resto      desde que vuelve TableDispatch (o el camino normal entero si no la tomo) hasta el fin del manejador
// Cada marca atribuye a su fase el tiempo desde la marca anterior (hilo actual).
#include <atomic>
#include <cstdint>
#include <x86intrin.h>

namespace RnFases {

enum Fase : uint32_t {
	Manejador, Cp, Prologo, TablaCab, Evaluar, Set, Bda, BloqPrep, BloqEscrito, BloqLeido, BloqResolver, Args, Emitir, Resto,
	Fases
};
inline constexpr const char* Nombres[Fases] = {"manejador", "cp",          "prologo",    "tabla_cab",  "evaluar",
                                               "set",       "bda",         "bloq_prep",  "bloq_escrito",
                                               "bloq_leido", "bloq_resolver", "args",     "emitir",     "resto"};

inline std::atomic<bool>     g_on {false};       // (alguna vez encendido: si no, las marcas no miran nada mas)
inline thread_local uint32_t t_pase = 0;         // pase + 1 del dispatch medido ahora en este hilo (0: ninguno)
inline thread_local uint64_t t_ultimo = 0;       // TSC de la marca anterior
inline thread_local bool     t_tabla  = false;   // (este dispatch lo hizo TableDispatch)
constexpr uint32_t           MaxPases = 32;
inline std::atomic<uint64_t> g_ciclos[MaxPases][Fases] {};
inline std::atomic<uint64_t> g_n[MaxPases] {}, g_tabla[MaxPases] {};
inline std::atomic<uint64_t> g_vsharp[MaxPases][Fases] {}; // (F6f) V# por categoria
inline thread_local Fase     t_cat = BloqPrep;            // (F6f) la categoria del V# en curso en TableBlocks

inline void Empezar(uint32_t pase_mas_1, uint64_t tsc) {
	g_on.store(true, std::memory_order_relaxed);
	t_pase   = pase_mas_1;
	t_ultimo = tsc;
	t_tabla  = false;
}
inline void Marca(Fase f) {
	if (!g_on.load(std::memory_order_relaxed) || t_pase == 0 || t_pase > MaxPases) return;
	const uint64_t now = __rdtsc();
	g_ciclos[t_pase - 1u][f].fetch_add(now - t_ultimo, std::memory_order_relaxed);
	t_ultimo = now;
}
// (F6f) TableBlocks: el tiempo desde la marca anterior a la categoria del V# anterior; empieza uno de `cat`.
inline void Vsharp(Fase cat) {
	if (!g_on.load(std::memory_order_relaxed) || t_pase == 0 || t_pase > MaxPases) return;
	Marca(t_cat);
	t_cat = cat;
	g_vsharp[t_pase - 1u][cat].fetch_add(1, std::memory_order_relaxed);
}
// (F6f) Al entrar / salir de TableBlocks.
inline void BloquesEmpieza() {
	if (!g_on.load(std::memory_order_relaxed) || t_pase == 0) return;
	Marca(Bda);
	t_cat = BloqPrep;
}
inline void BloquesTermina() {
	if (!g_on.load(std::memory_order_relaxed) || t_pase == 0) return;
	Marca(t_cat);
	t_cat = BloqPrep;
}
inline void Tabla() {
	if (g_on.load(std::memory_order_relaxed) && t_pase != 0) t_tabla = true;
}
inline void Terminar() {
	if (t_pase == 0 || t_pase > MaxPases) return;
	Marca(Resto);
	g_n[t_pase - 1u].fetch_add(1, std::memory_order_relaxed);
	if (t_tabla) g_tabla[t_pase - 1u].fetch_add(1, std::memory_order_relaxed);
	t_pase = 0;
}

} // namespace RnFases
