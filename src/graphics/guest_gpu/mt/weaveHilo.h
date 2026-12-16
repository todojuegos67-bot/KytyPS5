#ifndef EMULATOR_SRC_GRAPHICS_GUEST_GPU_MT_WEAVEHILO_H_
#define EMULATOR_SRC_GRAPHICS_GUEST_GPU_MT_WEAVEHILO_H_
// (int-weave-fix2, docs §48) Lo que un hilo del weave sabe de si mismo, sin dependencias (lo leen native-xpr.inc,
// table-xpr.inc y mt/weaveKyty.cpp).
//
// El bloqueo del log 20261216-103716-510: un worker (Kyty.Weave1/2) leia una palabra de la tabla de la draw en una pagina
// VIGILADA (escrita por la GPU, protegida contra lectura) con memcpy (NativeXprReadGuestWord: el worker no es hilo
// "traductor" -> TryReadGpuCleanBackingOnWatchedPage da false -> memcpy). Falta -> HandleGpuFault -> lectura de vuelta que
// espera a la GPU/al hilo de render (WaitOnAddress). El worker tenia el catalogo en lectura (TableTry, BrLock); el render
// esperaba ese catalogo para escribir (CatalogWrite -> BrLock::lock, girando con yield) y los otros workers esperaban al
// escritor (lock_shared). Nadie avanzaba: 0 flips/s sin excepcion.
// Regla nueva: un worker NUNCA lee una pagina vigilada (la lectura se rechaza y la draw es hueco) y, si aun asi falla
// (carrera: la pagina paso a vigilada entre la consulta y la lectura), el manejador NO la resuelve en su hilo (la recoge su
// __except y el weave se apaga, el juego sigue): ningun hilo del weave espera nunca al hilo de render.
#include <atomic>
#include <cstdint>

namespace Libs::Graphics::Mt::WeaveHilo {

// true en los hilos Kyty.Weave<i> (lo pone su bucle al empezar). Con KYTY_MT_WEAVE sin poner nadie lo pone: false.
inline thread_local bool t_worker = false;
// Lecturas de memoria del juego rechazadas en la draw actual del worker (pagina vigilada: leerla fallaria y la falta
// esperaria al render). El worker lo pone a 0 al empezar cada draw; TableDrawWeave no acepta la draw si no es 0.
inline thread_local uint32_t t_vigiladas = 0;

// Contadores de la linea [mt-weave] fix2 (los escriben los workers y la serie; solo informe).
inline std::atomic<uint64_t> g_vigiladas_draws {0};  // draws del worker con alguna lectura vigilada rechazada (hueco)
inline std::atomic<uint64_t> g_limpio_mh {0};        // V# de solo lectura limpios resueltos por el indice MH (antes: hueco)
inline std::atomic<uint64_t> g_limpio_fallos {0};    // ... que no se pudieron probar (sucio, GPU, sin indice): hueco
inline std::atomic<uint64_t> g_adjuntos_dif {0};     // draws con los adjuntos sin probar por la serie aun: prueba diferida
inline std::atomic<uint64_t> g_adjuntos_rech {0};    // ... que la serie, en orden, rechazo (la draw la hizo ella)
// Esperas de la serie a los hilos del weave (lo que antes era una espera sin tope).
inline std::atomic<uint64_t> g_cat_esperas {0}, g_cat_ns {0}, g_cat_max_ns {0}; // render esperando el catalogo >= 50 us
inline std::atomic<uint64_t> g_atascos {0};          // esperas >= 1 ms: el weave se apago

} // namespace Libs::Graphics::Mt::WeaveHilo

#endif // EMULATOR_SRC_GRAPHICS_GUEST_GPU_MT_WEAVEHILO_H_
